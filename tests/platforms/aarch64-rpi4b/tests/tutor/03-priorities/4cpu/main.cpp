/*
 * tutor-03-priorities-4cpu -- lesson 03, four CPUs (see ../README.md).
 *
 * The one-CPU lesson on four cores, where priorities mean something else.
 *
 * Part A, priorities: the three workers at low, normal and high priority are
 * pinned to cores 1, 2 and 3. Each is the highest-priority thread *of its
 * core*, so all three run at the same time: priority orders the threads
 * competing for one CPU, it does not serialize threads on different CPUs.
 * Each waits at a barrier until all three are running -- with one CPU none
 * would ever pass it -- and the test checks they overlap (each started
 * before any finished).
 *
 * Part B, preemption by an interrupt, on core 1: the busy thread (low) and
 * the responder (high) are both pinned to core 1, and the responder arms the
 * second interrupt (its core's virtual timer, every 5 ms) there, so every
 * interrupt runs on core 1 and the preemption happens on core 1 while the
 * main thread waits on core 0.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("03 priorities");

using namespace tutor;
using namespace os::rtos;

static constexpr std::uint32_t seed = 2026;
static constexpr unsigned per_round = 18;

// ---- One round of work: lesson 02's steps on the caller's stack ---------------

// Builds `per_round` samples with ids first.. on the stack, sorts them and
// returns the sorted checksum.
static std::uint32_t
one_round (std::uint32_t first)
{
  sample local[per_round];
  sample_list list;
  for (unsigned i = 0; i < per_round; ++i)
    {
      local[i].init (first + i, generate (seed, first + i), region::stack);
      list.push (&local[i]);
    }
  sort_list (list);
  return checksum (list);
}

// ---- Part A: three priorities ---------------------------------------------------

static constexpr unsigned n_workers = 3;
static constexpr unsigned rounds_a = 400;
static constexpr thread::priority_t prio_of[n_workers]
    = { thread::priority::low, thread::priority::normal, thread::priority::high };
static const char* const name_of[n_workers] = { "low", "normal", "high" };

struct worker_record
{
  std::uint32_t start_us;
  std::uint32_t end_us;
  unsigned start_seq;
  unsigned end_seq;
  unsigned bad_rounds;
  unsigned core;
};
static worker_record g_rec[n_workers];
static unsigned g_seq = 0;
static std::uint32_t g_ref_a[n_workers];
static volatile bool g_go = false;
static unsigned g_running = 0; // the start barrier

static void*
worker (void* arg)
{
  const unsigned w = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  worker_record& r = g_rec[w];
  while (!g_go)
    {
    }
  r.start_us = second_timer::now_us ();
  r.start_seq = __atomic_fetch_add (&g_seq, 1, __ATOMIC_RELAXED);
  // The barrier: wait until all three are running. Only possible because
  // they run at the same time, each on its core; with one CPU it would
  // never be passed (no worker gives the CPU away).
  __atomic_fetch_add (&g_running, 1, __ATOMIC_ACQ_REL);
  while (__atomic_load_n (&g_running, __ATOMIC_ACQUIRE) < n_workers)
    {
    }
  for (unsigned k = 0; k < rounds_a; ++k)
    if (one_round (100 * w) != g_ref_a[w])
      ++r.bad_rounds;
  r.end_us = second_timer::now_us ();
  r.end_seq = __atomic_fetch_add (&g_seq, 1, __ATOMIC_RELAXED);
  r.core = port_cpu_id ();
  return nullptr;
}

// ---- Part B: an interrupt preempts a busy thread ------------------------------

static constexpr unsigned n_irq = 100;
static constexpr std::uint32_t period_us = 5000;
// The board must answer within 1 ms; under QEMU the bound is loose (its
// cores are host threads, not real-time).
static constexpr std::uint32_t latency_bound_us = on_hardware ? 1000 : 20000;

static semaphore_counting* g_sem;
static semaphore_binary* g_done;
static volatile unsigned g_resp_core = 99; // the responder -> main: all handled
static volatile std::uint32_t g_isr_us = 0; // when the last interrupt ran
static volatile unsigned g_fired = 0;
static volatile bool g_stop = false;
static volatile unsigned g_busy_rounds = 0;
static std::uint32_t g_t0, g_t1; // the responder's first and last interrupt
static unsigned g_busy_bad = 0;
static std::uint32_t g_ref_b;

struct response
{
  std::uint32_t latency_us;
  unsigned busy_rounds; // the busy thread's progress when the responder woke
};
static response g_resp[n_irq];

// Interrupt context: stamp the time, wake the responder.
static void
on_second_timer (void*)
{
  g_isr_us = second_timer::now_us ();
  if (g_fired < n_irq)
    {
      g_fired = g_fired + 1;
      g_sem->post ();
    }
}

static void*
busy (void*)
{
  // Never blocks, never yields: only a higher-priority thread made ready
  // by an interrupt can take the CPU from it.
  while (!g_stop)
    {
      if (one_round (900) != g_ref_b)
        ++g_busy_bad;
      g_busy_rounds = g_busy_rounds + 1;
    }
  return nullptr;
}

static void*
responder (void*)
{
  // The timer is the core's own: armed here, it interrupts this core.
  g_t0 = second_timer::now_us ();
  second_timer::start (period_us, on_second_timer, nullptr);
  g_resp_core = port_cpu_id ();
  for (unsigned i = 0; i < n_irq; ++i)
    {
      g_sem->wait ();
      g_resp[i].latency_us = second_timer::now_us () - g_isr_us;
      g_resp[i].busy_rounds = g_busy_rounds;
    }
  g_t1 = second_timer::now_us ();
  second_timer::stop ();
  g_done->post ();
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 03, four CPUs: priorities, and preemption by a second interrupt.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  const std::size_t heap0 = heap_bytes ();

  // The references, computed once here (reference() is not reentrant).
  for (unsigned w = 0; w < n_workers; ++w)
    g_ref_a[w] = reference (seed, 100 * w, per_round).sorted_checksum;
  g_ref_b = reference (seed, 900, per_round).sorted_checksum;

  // ---- Part A.
  //
  // The main thread runs at realtime, above all three, while it creates them
  // (lowest first), so that none runs before all exist; then it releases them
  // and blocks in join().
  console ("\n-- part A: three workers, low on core 1, normal on core 2, high on core 3\n");
  this_thread::thread ().priority (thread::priority::realtime);
  thread* th[n_workers];
  for (unsigned w = 0; w < n_workers; ++w)
    {
      thread::attributes attr = thread::initializer;
      attr.th_priority = prio_of[w];
      attr.th_stack_size_bytes = 8 * 1024;
      attr.th_cpu_affinity = 1u << (w + 1); // new with four CPUs: one core each
      th[w] = new thread (name_of[w], worker, reinterpret_cast<void*> (static_cast<std::uintptr_t> (w)),
                          attr);
    }
  g_go = true;
  for (auto* t : th)
    t->join ();

  std::uint32_t base = g_rec[0].start_us; // the earliest start
  for (const auto& r : g_rec)
    if (static_cast<std::int32_t> (r.start_us - base) < 0)
      base = r.start_us;
  bool exact = true;
  for (unsigned w = 0; w < n_workers; ++w)
    {
      const worker_record& r = g_rec[w];
      console ("  %-6s core %u, started #%u, finished #%u, ran %lu us .. %lu us (%lu us), %u bad rounds\n",
               name_of[w], r.core, r.start_seq, r.end_seq, static_cast<unsigned long> (r.start_us - base),
               static_cast<unsigned long> (r.end_us - base),
               static_cast<unsigned long> (r.end_us - r.start_us), r.bad_rounds);
      if (r.bad_rounds != 0)
        exact = false;
    }
  check (exact, "every worker's %u rounds exact", rounds_a);
  // Run at the same time: every start (sequence 0, 1, 2) before any end.
  bool overlap = true;
  bool on_core = true;
  for (unsigned w = 0; w < n_workers; ++w)
    {
      if (g_rec[w].start_seq > 2)
        overlap = false;
      if (g_rec[w].core != w + 1)
        on_core = false;
    }
  check (on_core, "each worker ran on its own core (low 1, normal 2, high 3)");
  check (overlap, "four CPUs: the three priorities ran at the same time (all started before any finished)");
  for (auto* t : th)
    delete t;

  // ---- Part B.
  //
  // The busy thread at low, the responder at high; main at normal now, so
  // that it does not compete with the responder, and blocked on `done`.
  //
  // Not in join(): in µOS++ a thread that returns is only queued as
  // terminated; the *idle thread* destroys it and wakes its joiner. The busy
  // thread never blocks, so the idle thread never runs and a join() on the
  // responder would never return while the busy thread computes. The
  // responder posts `done` instead; main, above the busy thread, wakes,
  // stops it, and joins both once the CPU can go idle.
  console ("\n-- part B: on core 1, a busy thread at low, a responder at high, the virtual timer every %lu us\n",
           static_cast<unsigned long> (period_us));
  semaphore_counting sem{ "irq", n_irq, 0 };
  semaphore_binary done{ "done", 0 };
  g_sem = &sem;
  g_done = &done;

  thread::attributes attr_busy = thread::initializer;
  attr_busy.th_priority = thread::priority::low;
  attr_busy.th_stack_size_bytes = 8 * 1024;
  attr_busy.th_cpu_affinity = 1u << 1;
  thread::attributes attr_resp = thread::initializer;
  attr_resp.th_priority = thread::priority::high;
  attr_resp.th_stack_size_bytes = 8 * 1024;
  attr_resp.th_cpu_affinity = 1u << 1;
  thread* tb = new thread ("busy", busy, nullptr, attr_busy);
  thread* tr = new thread ("responder", responder, nullptr, attr_resp);
  this_thread::thread ().priority (thread::priority::normal);

  done.wait ();
  g_stop = true;
  tb->join ();
  tr->join ();
  delete tr;
  delete tb;

  std::uint32_t lat_max = 0;
  std::uint32_t lat_sum = 0;
  unsigned progressed = 0; // pairs of interrupts with busy rounds in between
  for (unsigned i = 0; i < n_irq; ++i)
    {
      lat_max = g_resp[i].latency_us > lat_max ? g_resp[i].latency_us : lat_max;
      lat_sum += g_resp[i].latency_us;
      if (i > 0 && g_resp[i].busy_rounds > g_resp[i - 1].busy_rounds)
        ++progressed;
    }
  console ("  %u interrupts in %lu us (ISR count %lu, on cores mask %lx)\n", g_fired,
           static_cast<unsigned long> (g_t1 - g_t0), static_cast<unsigned long> (second_timer::count ()),
           static_cast<unsigned long> (second_timer::cpus_seen ()));
  console ("  latency ISR -> responder: max %lu us, mean %lu us\n", static_cast<unsigned long> (lat_max),
           static_cast<unsigned long> (lat_sum / n_irq));
  console ("  busy thread: %u rounds, %u bad; at the responder's wakes: %u, %u, ..., %u\n", g_busy_rounds,
           g_busy_bad, g_resp[0].busy_rounds, g_resp[1].busy_rounds, g_resp[n_irq - 1].busy_rounds);

  check (g_fired == n_irq && second_timer::count () >= n_irq, "the second interrupt fired %u times", n_irq);
  check (g_resp_core == 1 && second_timer::cpus_seen () == (1u << 1),
         "the responder and every interrupt ran on core 1");
  check (lat_max <= latency_bound_us, "every interrupt handled by the responder within %lu us (max %lu us)",
         static_cast<unsigned long> (latency_bound_us), static_cast<unsigned long> (lat_max));
  // Every pair on the board; under QEMU a host hiccup may deliver two
  // interrupts back to back, so 90% of the pairs.
  check (progressed == n_irq - 1 || (!on_hardware && progressed >= (n_irq - 1) * 9 / 10),
         "the busy thread progressed between %u of %u pairs of interrupts (preempted, then resumed)",
         progressed, n_irq - 1);
  check (g_busy_rounds > 0 && g_busy_bad == 0, "every busy round exact");
  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));

  finish ("priorities run in parallel on separate cores; a timer interrupt preempts a busy thread on core 1; four CPUs");
}
