/*
 * tutor-02-threads-4cpu -- lesson 02, four CPUs (see ../README.md).
 *
 * Lesson 01's work split over four worker threads. Each worker builds its
 * own 18 samples -- 6 on its own stack, 6 in its own slice of the data
 * segment, 6 on the heap -- in its own list, checks them, sorts them, finds
 * its maximum and checksum, frees its heap samples and returns a pointer to
 * its result. Two workers run on static stacks, two on stacks the kernel
 * allocates from the heap. The main thread collects the results with
 * join(), checks each against its reference and the merged maximum, then
 * deletes the threads and checks the heap is back to its level.
 *
 * With four CPUs the workers run at the same time: worker w is pinned to
 * core w from its creation (th_cpu_affinity), cores 1-3 having been
 * released first. The trace records the core each step ran on: every
 * worker's steps must have run on its own core. The order across workers
 * now depends on timing and is only printed.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("02 threads");

using namespace tutor;
using namespace os::rtos;

static constexpr std::uint32_t seed = 2026;
static constexpr unsigned n_workers = 4;
static constexpr unsigned per_region = 6;
static constexpr unsigned per_worker = 3 * per_region;
static constexpr unsigned n_steps = 4; // built, checked, sorted, measured

// The data segment: each worker's slice (non-zero default ids: .data).
static sample g_data[n_workers][per_region];

// Two workers run on static stacks (in .bss); the other two on stacks the
// kernel allocates from the heap.
static thread::stack::element_t g_stacks[2][4096];

struct worker_result
{
  std::uint32_t checksum;
  std::int32_t max_value;
  std::uint32_t max_id;
  unsigned count;
  bool placed_ok;
  bool heap_ok;
};
static worker_result g_results[n_workers];

// The order in which the workers' steps ran.
struct event
{
  std::uint8_t worker;
  std::uint8_t step;
  std::uint8_t cpu;
};
static event g_trace[n_workers * n_steps];
static unsigned g_trace_len = 0;

static void
trace (unsigned w, unsigned step)
{
  const unsigned i = __atomic_fetch_add (&g_trace_len, 1, __ATOMIC_RELAXED);
  if (i < n_workers * n_steps)
    g_trace[i] = { static_cast<std::uint8_t> (w), static_cast<std::uint8_t> (step),
                   static_cast<std::uint8_t> (cpu_slot ()) };
}

static void*
worker (void* arg)
{
  const unsigned w = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  thread& self = this_thread::thread ();
  worker_result& r = g_results[w];
  const std::uint32_t first = 100 * w;

  // Step 0: build 6 samples in each region, in this worker's own list.
  sample local[per_region]; // this thread's stack
  sample* heap[per_region] = {};
  sample_list list;
  std::uint32_t id = first;
  for (auto& s : local)
    {
      s.init (id, generate (seed, id), region::stack);
      list.push (&s);
      ++id;
    }
  for (auto& s : g_data[w])
    {
      s.init (id, generate (seed, id), region::data);
      list.push (&s);
      ++id;
    }
  for (auto& p : heap)
    {
      p = new sample;
      p->init (id, generate (seed, id), region::heap);
      list.push (p);
      ++id;
    }
  trace (w, 0);
  this_thread::yield ();

  // Step 1: every sample where it claims, in this worker's stack for the
  // stack ones.
  r.placed_ok = true;
  for (const sample* s = list.head; s != nullptr; s = s->next)
    if (!placed (*s, self))
      r.placed_ok = false;
  r.count = static_cast<unsigned> (list.count ());
  trace (w, 1);
  this_thread::yield ();

  // Step 2: sort.
  sort_list (list);
  trace (w, 2);
  this_thread::yield ();

  // Step 3: the maximum and the checksum; the heap samples freed.
  const sample* m = max_of (list);
  r.checksum = checksum (list);
  r.max_value = m != nullptr ? m->value : -1;
  r.max_id = m != nullptr ? m->id : 0;
  for (auto* p : heap)
    {
      list.unlink (p);
      delete p;
    }
  r.heap_ok = list.count () == 2 * per_region;
  trace (w, 3);

  return &r; // join() hands this back to the main thread
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 02, four CPUs: %u worker threads, %u samples each in 3 regions.\n", n_workers,
           per_worker);
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  const std::size_t heap0 = heap_bytes ();

  // ---- Create the workers: two on static stacks, two on heap stacks.
  //
  // The main thread runs above the workers' priority while it creates them,
  // so that none starts before all four exist; at the workers' own priority
  // each would take its turn as soon as it was created, the main thread
  // being one more participant in the round-robin. It blocks in join()
  // afterwards, so it never competes with them.
  this_thread::thread ().priority (thread::priority::above_normal);
  console ("\n-- creating the workers (main at above_normal, workers at normal)\n");
  thread* th[n_workers];
  static char names[n_workers][4];
  for (unsigned w = 0; w < n_workers; ++w)
    {
      names[w][0] = 'w';
      names[w][1] = static_cast<char> ('0' + w);
      names[w][2] = '\0';
      thread::attributes attr = thread::initializer;
      if (w < 2)
        {
          attr.th_stack_address = g_stacks[w];
          attr.th_stack_size_bytes = sizeof (g_stacks[w]);
        }
      else
        {
          attr.th_stack_size_bytes = 32 * 1024; // allocated from the heap
        }
      attr.th_cpu_affinity = 1u << w; // new with four CPUs: worker w on core w
      th[w] = new thread (names[w], worker, reinterpret_cast<void*> (static_cast<std::uintptr_t> (w)),
                          attr);
      console ("  %s on core %u: stack %08lx .. %08lx (%s)\n", names[w], w,
               static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (th[w]->stack ().bottom ())),
               static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (th[w]->stack ().top ())),
               w < 2 ? "static, .bss" : "allocated, heap");
    }

  // ---- Wait for each, and take its result.
  bool joined = true;
  bool returned = true;
  for (unsigned w = 0; w < n_workers; ++w)
    {
      void* ret = nullptr;
      if (th[w]->join (&ret) != result::ok)
        joined = false;
      if (ret != &g_results[w])
        returned = false;
    }
  check (joined, "the 4 workers joined");
  check (returned, "each join() returned its worker's result");

  // ---- Where the steps ran: each worker on its own core.
  console ("\n-- the trace (worker:step@core)\n ");
  bool on_own_core = g_trace_len == n_workers * n_steps;
  for (unsigned i = 0; i < g_trace_len && i < n_workers * n_steps; ++i)
    {
      console (" w%u:%u@c%u", g_trace[i].worker, g_trace[i].step, g_trace[i].cpu);
      if (g_trace[i].cpu != g_trace[i].worker)
        on_own_core = false;
    }
  console ("\n");
  check (on_own_core, "every worker ran all its steps on its own core");

  // ---- The results.
  console ("\n-- the results\n");
  std::int32_t merged_value = -1;
  std::uint32_t merged_id = 0;
  std::int32_t want_value = -1;
  std::uint32_t want_id = 0;
  bool all_exact = true;
  for (unsigned w = 0; w < n_workers; ++w)
    {
      const worker_result& r = g_results[w];
      const expected e = reference (seed, 100 * w, per_worker);
      const bool exact = r.count == per_worker && r.placed_ok && r.heap_ok
                         && r.checksum == e.sorted_checksum && r.max_value == e.max_value
                         && r.max_id == e.max_id;
      console ("  w%u: %u samples, checksum %08lx, max %ld (#%lu) %s\n", w, r.count,
               static_cast<unsigned long> (r.checksum), static_cast<long> (r.max_value),
               static_cast<unsigned long> (r.max_id), exact ? "ok" : "BAD");
      if (!exact)
        all_exact = false;
      if (r.max_value > merged_value || (r.max_value == merged_value && r.max_id < merged_id))
        {
          merged_value = r.max_value;
          merged_id = r.max_id;
        }
      if (e.max_value > want_value || (e.max_value == want_value && e.max_id < want_id))
        {
          want_value = e.max_value;
          want_id = e.max_id;
        }
    }
  check (all_exact, "every worker's samples placed, sorted, checksum and max exact");
  check (merged_value == want_value && merged_id == want_id, "merged max %ld (#%lu), expected %ld (#%lu)",
         static_cast<long> (merged_value), static_cast<unsigned long> (merged_id),
         static_cast<long> (want_value), static_cast<unsigned long> (want_id));

  // ---- The threads deleted: their objects and the heap stacks returned.
  for (auto* t : th)
    delete t;
  check (heap_bytes () == heap0, "heap back to %u B (threads, heap stacks, samples)",
         static_cast<unsigned> (heap0));

  finish ("4 threads, 72 samples in 3 regions, joined, one per core, results exact, four CPUs");
}
