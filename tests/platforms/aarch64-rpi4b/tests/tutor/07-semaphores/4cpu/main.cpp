/*
 * tutor-07-semaphores-4cpu -- lesson 07, four CPUs (see ../README.md).
 *
 * Part A, the pipeline: a producer passes 400 samples (ids 0 .. 399) to a consumer through a bounded buffer of 8 slots --
 * the classic pair of counting semaphores, `slots` (free, starting at 8) and
 * `items` (filled, starting at 0), and a binary semaphore guarding the ring's
 * indices. Every sample must arrive, in order, and never more than 8 be in
 * flight.
 *
 * Part B, the semantics: a counting semaphore (max 3) takes 3 posts and
 * refuses the 4th (EAGAIN); 3 try_waits succeed, the 4th returns
 * EWOULDBLOCK; timed_wait(10) returns ETIMEDOUT after 10 ticks; a binary
 * semaphore refuses a second post before a wait.
 *
 * Part C, from an interrupt: the second timer's ISR posts a counting
 * semaphore 50 times, every 2 ms; a waiter takes every post, each within a
 * bound of its interrupt. A semaphore may be posted from an ISR, a mutex not.
 *
 * With four CPUs the producer runs on core 1 and the consumer on core 2:
 * every post wakes a thread on the other core. In part C the ISR runs on
 * core 0 (the main thread's) and the waiter on core 2.
 *
 * Part D (µOS++ 8.1): post () gives the token to the waiting thread itself, so nobody
 * can take it first; and ten periods with timed_wait (), which drift, against
 * ten with wait_until (), which do not.
 */

#include "tutor.hpp"
#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("07 semaphores");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr std::uint32_t seed = 2026;

// ---- Part A: producer -> bounded buffer -> consumer --------------------------

static constexpr unsigned n_items = 400;
static constexpr unsigned n_slots = 8; // the bounded buffer

static sample g_items[n_items]; // the data segment

// The ring: n_slots pointers, written by the producer, read by the consumer.
static sample* g_ring[n_slots];
static unsigned g_head = 0; // next slot to fill
static unsigned g_tail = 0; // next slot to empty

static semaphore_counting g_slots{ "slots", n_slots, n_slots }; // free slots
static semaphore_counting g_full{ "items", n_slots, 0 };         // filled slots
static semaphore_binary g_ring_lock{ "ring", 1 };                // the indices

static volatile int g_in_flight = 0; // produced, not yet consumed
static int g_max_in_flight = 0;
static unsigned g_producer_blocked = 0; // times the buffer was full
static unsigned g_out_of_order = 0;
static sample_list g_consumed;

static void*
producer (void*)
{
  for (unsigned i = 0; i < n_items; ++i)
    {
      sample& s = g_items[i];
      s.init (i, generate (seed, i), region::data);
      // A free slot: at once if there is one, otherwise wait for the
      // consumer to make one (back-pressure).
      if (g_slots.try_wait () != result::ok)
        {
          ++g_producer_blocked;
          g_slots.wait ();
        }
      g_ring_lock.wait ();
      g_ring[g_head] = &s;
      g_head = (g_head + 1) % n_slots;
      const int n = __atomic_add_fetch (&g_in_flight, 1, __ATOMIC_RELAXED);
      if (n > g_max_in_flight)
        g_max_in_flight = n;
      g_ring_lock.post ();
      g_full.post ();
    }
  return nullptr;
}

static void*
consumer (void*)
{
  for (unsigned i = 0; i < n_items; ++i)
    {
      g_full.wait ();
      g_ring_lock.wait ();
      sample* s = g_ring[g_tail];
      g_tail = (g_tail + 1) % n_slots;
      __atomic_sub_fetch (&g_in_flight, 1, __ATOMIC_RELAXED);
      g_ring_lock.post ();
      g_slots.post ();
      if (s->id != i || !s->valid ())
        ++g_out_of_order;
      g_consumed.push (s);
    }
  return nullptr;
}

// ---- Part C: posted from an interrupt -------------------------------------------

static constexpr unsigned n_irq = 50;
static constexpr std::uint32_t irq_period_us = 2000;

static semaphore_counting g_irq_sem{ "irq", n_irq, 0 };
static volatile unsigned g_irq_posted = 0;
static volatile std::uint32_t g_irq_us = 0;
static unsigned g_irq_taken = 0;
static std::uint32_t g_irq_lat_max = 0;
static volatile unsigned g_waiter_core = 99;

static void
on_irq (void*)
{
  if (g_irq_posted < n_irq)
    {
      g_irq_us = second_timer::now_us ();
      g_irq_posted = g_irq_posted + 1;
      g_irq_sem.post (); // a semaphore may be posted from an ISR (a mutex may not)
    }
}

static void*
irq_waiter (void*)
{
  g_waiter_core = port_cpu_id ();
  for (unsigned i = 0; i < n_irq; ++i)
    {
      g_irq_sem.wait ();
      const std::uint32_t lat = second_timer::now_us () - g_irq_us;
      g_irq_lat_max = lat > g_irq_lat_max ? lat : g_irq_lat_max;
      ++g_irq_taken;
    }
  return nullptr;
}

static thread*
spawn (const char* name, thread::func_t f, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
  if (core >= 0)
    attr.th_cpu_affinity = 1u << core;
  return new thread (name, f, nullptr, attr);
}

// (newlib's EWOULDBLOCK is EAGAIN: try_wait's result is named where it is
// printed.)
static const char*
name_of (result_t r)
{
  return r == result::ok ? "ok" : r == EAGAIN ? "EAGAIN" : r == EWOULDBLOCK ? "EWOULDBLOCK"
         : r == ETIMEDOUT ? "ETIMEDOUT" : "other";
}

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr clock::duration_t late_max = on_hardware ? 1 : 10;

// ---- Part D: the token handed over ----------------------------------------------

static semaphore_counting g_hand{ "hand", 4, 0 };
static volatile bool g_hand_got = false;

static void*
hand_waiter (void*)
{
  g_hand_got = g_hand.wait () == result::ok;
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 07, four CPUs: binary and counting semaphores, a bounded buffer, a post from an ISR.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 1000 : 20000;

  // ---- Part A.
  console ("\n-- part A: a producer passes %u samples to a consumer through %u slots, producer on core 1, consumer on core 2\n", n_items,
           n_slots);
  {
    thread* tp = spawn ("producer", producer, thread::priority::above_normal, 1);
    thread* tc = spawn ("consumer", consumer, thread::priority::normal, 2);
    tp->join ();
    tc->join ();
    delete tp;
    delete tc;
  }
  const std::size_t n_consumed = g_consumed.count ();
  sort_list (g_consumed);
  const expected e = reference (seed, 0, n_items);
  console ("  consumed %u, out of order %u; at most %d in flight; the producer found the buffer full %u times\n",
           static_cast<unsigned> (n_consumed), g_out_of_order, g_max_in_flight, g_producer_blocked);
  check (n_consumed == n_items && g_out_of_order == 0, "every sample consumed, in order (%u)", n_items);
  check (checksum (g_consumed) == e.sorted_checksum, "the consumed samples' sorted checksum equals the reference (%08lx)",
         static_cast<unsigned long> (e.sorted_checksum));
  check (g_max_in_flight >= 1 && g_max_in_flight <= static_cast<int> (n_slots),
         "never more than %u in flight", n_slots);

  // ---- Part B: the semantics.
  console ("\n-- part B: counting (max 3) and binary semaphores\n");
  {
    semaphore_counting sc{ "count3", 3, 0 };
    bool posts_ok = true;
    for (unsigned i = 0; i < 3; ++i)
      if (sc.post () != result::ok)
        posts_ok = false;
    const result_t r4 = sc.post ();
    const unsigned v = static_cast<unsigned> (sc.value ());
    bool waits_ok = true;
    for (unsigned i = 0; i < 3; ++i)
      if (sc.try_wait () != result::ok)
        waits_ok = false;
    const result_t w4 = sc.try_wait ();
    const clock::timestamp_t t0 = sysclock.now ();
    const result_t tw = sc.timed_wait (10);
    const clock::timestamp_t waited = sysclock.now () - t0;
    console ("  counting: 3 posts %s, a 4th %s, value %u; 3 try_waits %s, a 4th %s; timed_wait(10) %s after %lu ticks\n",
             posts_ok ? "ok" : "BAD", name_of (r4), v, waits_ok ? "ok" : "BAD",
             w4 == EWOULDBLOCK ? "EWOULDBLOCK" : name_of (w4), name_of (tw),
             static_cast<unsigned long> (waited));
    check (posts_ok && r4 == EAGAIN && v == 3, "counting: up to its maximum, then EAGAIN");
    check (waits_ok && w4 == EWOULDBLOCK, "counting: 3 taken, then try_wait EWOULDBLOCK");
    check (tw == ETIMEDOUT && waited >= 10 && waited <= 10 + late_max, "timed_wait(10): ETIMEDOUT after 10 ticks");

    semaphore_binary sb{ "binary", 0 };
    const result_t b1 = sb.post ();
    const result_t b2 = sb.post ();
    console ("  binary: post %s, post again %s (it is a flag: one pending at most)\n", name_of (b1), name_of (b2));
    check (b1 == result::ok && b2 == EAGAIN, "binary: a second post before a wait is refused (EAGAIN)");
  }

  // ---- Part C: from an interrupt.
  console ("\n-- part C: the second timer's ISR posts %u times, every %lu us, ISR on core 0, waiter on core 2\n", n_irq,
           static_cast<unsigned long> (irq_period_us));
  {
    thread* tw = spawn ("waiter", irq_waiter, thread::priority::high, 2);
    second_timer::start (irq_period_us, on_irq, nullptr); // on this core, core 0
    tw->join ();
    second_timer::stop ();
    delete tw;
  }
  console ("  posted %u, taken %u; ISR on core mask %lx, waiter on core %u; ISR -> waiter max %lu us\n", g_irq_posted,
           g_irq_taken, static_cast<unsigned long> (second_timer::cpus_seen ()), g_waiter_core,
           static_cast<unsigned long> (g_irq_lat_max));
  check (g_irq_taken == n_irq && g_irq_posted == n_irq, "every post from the ISR taken (%u)", n_irq);
  check (g_irq_lat_max <= lat_bound_us, "each within %lu us of its interrupt", static_cast<unsigned long> (lat_bound_us));
  check (second_timer::cpus_seen () == 1u && g_waiter_core == 2,
         "the ISR on core 0, the waiter woken on core 2 (cross-core)");

  // ---- Part D: the hand-off and wait_until () (µOS++ 8.1).
  console ("\n-- part D: post () hands the token to the waiter; wait_until () does not drift\n");
  {
    // The waiter is below the main thread: it cannot run before the try_wait
    // on one CPU, and does not have to on several.
    thread* t = spawn ("hand", hand_waiter, thread::priority::below_normal, 1);
    while (t->state () != thread::state::suspended)
      sysclock.sleep_for (1); // until it waits
    g_hand.post ();
    const result_t steal = g_hand.try_wait ();
    const unsigned v = static_cast<unsigned> (g_hand.value ());
    t->join ();
    delete t;
    console ("  post (), then try_wait () by the poster: %s, value %u; the waiter %s\n",
             steal == EWOULDBLOCK ? "EWOULDBLOCK" : name_of (steal), v, g_hand_got ? "has the token" : "has NOTHING");
    check (steal == EWOULDBLOCK && v == 0 && g_hand_got, "the token goes to the waiting thread; nobody can take it first");

    // Ten rounds of 10 ticks, 3 of them spent working. Nobody posts.
    semaphore_binary never{ "never", 0 };
    unsigned timeouts = 0;
    clock::timestamp_t t0 = sysclock.now ();
    for (unsigned i = 0; i < 10; ++i)
      {
        sysclock.sleep_for (3); // the work
        if (never.timed_wait (10) == ETIMEDOUT)
          ++timeouts;
      }
    const clock::timestamp_t rel = sysclock.now () - t0;
    t0 = sysclock.now ();
    for (unsigned i = 1; i <= 10; ++i)
      {
        sysclock.sleep_for (3);
        if (never.wait_until (t0 + i * 10) == ETIMEDOUT)
          ++timeouts;
      }
    const clock::timestamp_t abs = sysclock.now () - t0;
    console ("  10 rounds of 3 ticks of work: with timed_wait (10) %lu ticks, with wait_until (t0 + i * 10) %lu\n",
             static_cast<unsigned long> (rel), static_cast<unsigned long> (abs));
    check (timeouts == 20 && rel >= 130, "relative: the work adds to every period (at least 130 ticks)");
    check (abs >= 100 && abs - 100 <= late_max, "absolute: 10 periods are 100 ticks, the work included");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("400 samples through 8 slots across cores in order, semaphore semantics, every ISR post taken across cores; four CPUs");
}
