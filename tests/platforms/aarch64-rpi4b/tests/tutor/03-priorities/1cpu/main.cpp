/*
 * tutor-03-priorities-1cpu -- lesson 03, one CPU (see ../README.md).
 *
 * Part A, priorities: three workers at low, normal and high priority do the
 * same work (rounds of lesson 02's build-sort-checksum on their own stacks)
 * without ever yielding. With one CPU the scheduler always runs the highest
 * ready one, so they run one after the other, highest first, each to its
 * end: the order they start and finish in is high, normal, low, whatever
 * order they were created in.
 *
 * Part B, preemption by an interrupt: a low-priority thread computes without
 * ever blocking or yielding; a high-priority responder waits on a semaphore
 * that the second interrupt (the core's virtual timer, every 5 ms)
 * posts. Each post makes the responder ready, and because it outranks the
 * running thread the kernel switches to it on the way out of the interrupt:
 * the responder handles all 100 interrupts, each within a bounded latency,
 * while the busy thread -- which never gave the CPU away -- still makes
 * progress between them and its every round is exact.
 */

#include "tutor.hpp"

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
};
static worker_record g_rec[n_workers];
static unsigned g_seq = 0;
static std::uint32_t g_ref_a[n_workers];
static volatile bool g_go = false;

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
  for (unsigned k = 0; k < rounds_a; ++k)
    if (one_round (100 * w) != g_ref_a[w])
      ++r.bad_rounds;
  r.end_us = second_timer::now_us ();
  r.end_seq = __atomic_fetch_add (&g_seq, 1, __ATOMIC_RELAXED);
  return nullptr;
}

// ---- Part B: an interrupt preempts a busy thread ------------------------------

static constexpr unsigned n_irq = 100;
static constexpr std::uint32_t period_us = 5000;
// The board must answer within 1 ms; under QEMU the bound is loose (its
// cores are host threads, not real-time).
static constexpr std::uint32_t latency_bound_us = on_hardware ? 1000 : 20000;

static semaphore_counting* g_sem;
static semaphore_binary* g_done; // the responder -> main: all handled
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

  console ("Lesson 03, one CPU: priorities, and preemption by a second interrupt.\n");
  print_regions ();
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
  console ("\n-- part A: three workers, created low, normal, high; main at realtime\n");
  this_thread::thread ().priority (thread::priority::realtime);
  thread* th[n_workers];
  for (unsigned w = 0; w < n_workers; ++w)
    {
      thread::attributes attr = thread::initializer;
      attr.th_priority = prio_of[w];
      attr.th_stack_size_bytes = 8 * 1024;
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
      console ("  %-6s started #%u, finished #%u, ran %lu us .. %lu us (%lu us), %u bad rounds\n",
               name_of[w], r.start_seq, r.end_seq, static_cast<unsigned long> (r.start_us - base),
               static_cast<unsigned long> (r.end_us - base),
               static_cast<unsigned long> (r.end_us - r.start_us), r.bad_rounds);
      if (r.bad_rounds != 0)
        exact = false;
    }
  check (exact, "every worker's %u rounds exact", rounds_a);
  // Sequence numbers: high 0,1; normal 2,3; low 4,5.
  check (g_rec[2].start_seq == 0 && g_rec[2].end_seq == 1 && g_rec[1].start_seq == 2
             && g_rec[1].end_seq == 3 && g_rec[0].start_seq == 4 && g_rec[0].end_seq == 5,
         "one CPU: high ran to its end, then normal, then low (no overlap)");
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
  console ("\n-- part B: a busy thread at low, a responder at high, the virtual timer every %lu us\n",
           static_cast<unsigned long> (period_us));
  semaphore_counting sem{ "irq", n_irq, 0 };
  semaphore_binary done{ "done", 0 };
  g_sem = &sem;
  g_done = &done;

  thread::attributes attr_busy = thread::initializer;
  attr_busy.th_priority = thread::priority::low;
  attr_busy.th_stack_size_bytes = 8 * 1024;
  thread::attributes attr_resp = thread::initializer;
  attr_resp.th_priority = thread::priority::high;
  attr_resp.th_stack_size_bytes = 8 * 1024;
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
  check (second_timer::cpus_seen () == 1u, "every interrupt ran on core 0");
  check (lat_max <= latency_bound_us, "every interrupt handled by the responder within %lu us (max %lu us)",
         static_cast<unsigned long> (latency_bound_us), static_cast<unsigned long> (lat_max));
  // Every pair on the board; under QEMU a host hiccup may deliver two
  // interrupts back to back, so 90% of the pairs.
  check (progressed == n_irq - 1 || (!on_hardware && progressed >= (n_irq - 1) * 9 / 10),
         "the busy thread progressed between %u of %u pairs of interrupts (preempted, then resumed)",
         progressed, n_irq - 1);
  check (g_busy_rounds > 0 && g_busy_bad == 0, "every busy round exact");
  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));

  finish ("priorities run highest first; a timer interrupt preempts a busy thread; one CPU");
}
