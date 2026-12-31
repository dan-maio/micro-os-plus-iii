/*
 * tutor-13-timers-4cpu -- lesson 13, four CPUs (see ../README.md).
 *
 * Part A, sampling driven by a periodic timer: a timer of 5 ticks calls back
 * 40 times; each callback records its tick and its time in microseconds and
 * hands the next sample id to a worker through a message queue (try_send:
 * the callback runs in the tick interrupt and must not block). The worker
 * builds the samples. 40 periods must take exactly 200 ticks, every period
 * 5; every callback runs in handler mode, and none of its sends is refused.
 *
 * Part B, one-shot and stop: a one-shot of 10 ticks calls back once, and is
 * then no longer running (stop() returns EAGAIN); one stopped before it
 * expires (stop() returns ok) never calls back; a periodic timer restarted
 * with another period keeps the new one.
 *
 * Part C, the cost: the jitter of the periodic callbacks, in microseconds of
 * the System Timer, around their 5 ms period.
 *
 * With four CPUs the callbacks run in core 0's tick interrupt and feed three
 * workers, on cores 1, 2 and 3: every id crosses a core, and the three share
 * the work.
 *
 * Part D (µOS++ 8.1): start (first, interval): a first expiration different from the
 * period; an interval of 0 makes a periodic timer expire once.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("13 timers");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr std::uint32_t seed = 2026;

static thread*
spawn (const char* name, thread::func_t f, void* arg, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
  if (core >= 0)
    attr.th_cpu_affinity = 1u << core;
  return new thread (name, f, arg, attr);
}

static const char*
name_of (result_t r)
{
  return r == result::ok ? "ok" : r == EAGAIN ? "EAGAIN (not running)" : "other";
}

// ---- Part A: a periodic timer feeds the worker(s) -----------------------------

static constexpr unsigned n_ticks = 40;
static constexpr clock::duration_t period = 5; // ticks (1 ms each)
static constexpr unsigned n_workers = 3; // on cores 1, 2, 3

// Ids as uintptr_t: a queue's messages are at least the size of a pointer.
static message_queue_inclusive<std::uintptr_t, 8> g_ids{ "ids" };

static volatile unsigned g_calls = 0;
static volatile unsigned g_in_handler = 0; // callbacks that ran in handler mode
static volatile unsigned g_refused = 0;    // try_send found the queue full
static volatile unsigned g_cb_core_mask = 0;
static clock::timestamp_t g_tick_at[n_ticks];
static std::uint32_t g_us_at[n_ticks];

static sample g_items[n_ticks]; // the data segment
static sample_list g_built;
static mutex g_built_mx{ "built" };
static unsigned g_got[n_workers];
static unsigned g_worker_core[n_workers];

static void
on_tick (void*)
{
  const unsigned n = g_calls;
  if (n >= n_ticks)
    return;
  g_tick_at[n] = sysclock.now ();
  g_us_at[n] = second_timer::now_us ();
  if (interrupts::in_handler_mode ())
    g_in_handler = g_in_handler + 1;
  g_cb_core_mask = g_cb_core_mask | (1u << port_cpu_id ());
  const std::uintptr_t id = n;
  if (g_ids.try_send (&id) != result::ok) // never block in a callback
    g_refused = g_refused + 1;
  g_calls = n + 1;
}

static constexpr std::uintptr_t stop_id = ~std::uintptr_t{ 0 };

static void*
worker (void* arg)
{
  const unsigned w = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  g_worker_core[w] = port_cpu_id ();
  for (;;)
    {
      std::uintptr_t id;
      g_ids.receive (&id);
      if (id == stop_id)
        break;
      if (id >= n_ticks)
        continue;
      sample& s = g_items[id];
      const std::uint32_t id32 = static_cast<std::uint32_t> (id);
      s.init (id32, generate (seed, id32), region::data);
      g_built_mx.lock ();
      g_built.push (&s);
      g_built_mx.unlock ();
      ++g_got[w];
    }
  return nullptr;
}

// ---- Part B ------------------------------------------------------------------

static volatile unsigned g_b_calls = 0;
static volatile clock::timestamp_t g_b_at = 0;

static void
on_b (void*)
{
  g_b_at = sysclock.now ();
  g_b_calls = g_b_calls + 1;
}

// ---- Part D ------------------------------------------------------------------

static volatile unsigned g_c_calls = 0;
static clock::timestamp_t g_c_at[8];

static void
on_c (void*)
{
  const unsigned n = g_c_calls;
  if (n < 8)
    g_c_at[n] = sysclock.now ();
  g_c_calls = n + 1;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 13, four CPUs: software timers, one-shot and periodic, their callbacks.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t jitter_bound_us = on_hardware ? 100 : 20000;

  // ---- Part A.
  console ("\n-- part A: a periodic timer of %lu ticks, %u callbacks, each handing a sample id to %u worker(s)\n",
           static_cast<unsigned long> (period), n_ticks, n_workers);
  {
    thread* tw[n_workers];
    for (unsigned w = 0; w < n_workers; ++w)
      tw[w] = spawn ("worker", worker, reinterpret_cast<void*> (static_cast<std::uintptr_t> (w)),
                     thread::priority::normal, static_cast<int> (w + 1));
    timer tm{ "sampler", on_tick, nullptr, timer::periodic_initializer };
    // Read the clock and start the timer in the same tick: with interrupts
    // enabled a tick could come between the two, and every callback would then
    // seem one tick late.
    clock::timestamp_t t0;
    {
      interrupts::critical_section ics;
      t0 = sysclock.now ();
      tm.start (period);
    }
    while (g_calls < n_ticks)
      sysclock.sleep_for (period);
    tm.stop ();
    for (unsigned w = 0; w < n_workers; ++w)
      g_ids.send (&stop_id);
    for (auto* t : tw)
      {
        t->join ();
        delete t;
      }
    bool exact = true;
    for (unsigned i = 1; i < n_ticks; ++i)
      if (g_tick_at[i] - g_tick_at[i - 1] != period)
        exact = false;
    const clock::timestamp_t total = g_tick_at[n_ticks - 1] - t0;
    console ("  %u callbacks, first at tick +%lu, last at +%lu (%u periods of %lu); in handler mode %u; refused sends "
             "%u; callbacks on core mask %x\n",
             g_calls, static_cast<unsigned long> (g_tick_at[0] - t0), static_cast<unsigned long> (total), n_ticks,
             static_cast<unsigned long> (period), g_in_handler, g_refused, g_cb_core_mask);
    check (g_calls == n_ticks && exact && total == n_ticks * period,
           "%u callbacks, every one %lu ticks after the last, %lu ticks in all", n_ticks,
           static_cast<unsigned long> (period), static_cast<unsigned long> (n_ticks * period));
    check (g_in_handler == n_ticks && g_refused == 0,
           "every callback ran in the tick interrupt (handler mode) and never had to wait");

    const std::size_t n_built = g_built.count ();
    sort_list (g_built);
    const expected e = reference (seed, 0, n_ticks);
    console ("  the workers built %u samples: %u on core %u, %u on core %u, %u on core %u\n",
             static_cast<unsigned> (n_built), g_got[0], g_worker_core[0], g_got[1], g_worker_core[1], g_got[2],
             g_worker_core[2]);
    check (g_cb_core_mask == 1u && g_worker_core[0] == 1 && g_worker_core[1] == 2 && g_worker_core[2] == 3
               && g_got[0] > 0 && g_got[1] > 0 && g_got[2] > 0,
           "the callbacks on core 0 fed the workers on cores 1, 2 and 3, each of them");
    check (n_built == n_ticks && checksum (g_built) == e.sorted_checksum,
           "every sample built once; the sorted checksum equals the reference (%08lx)",
           static_cast<unsigned long> (e.sorted_checksum));

    // ---- Part C (the same run): the jitter, in microseconds.
    std::int32_t dmin = 1 << 30, dmax = -(1 << 30);
    for (unsigned i = 1; i < n_ticks; ++i)
      {
        const std::int32_t d = static_cast<std::int32_t> (g_us_at[i] - g_us_at[i - 1]) - 5000;
        dmin = d < dmin ? d : dmin;
        dmax = d > dmax ? d : dmax;
      }
    console ("\n-- part C: the callbacks' period in microseconds: 5000 %+ld .. %+ld us\n", static_cast<long> (dmin),
             static_cast<long> (dmax));
    check (dmax <= static_cast<std::int32_t> (jitter_bound_us) && -dmin <= static_cast<std::int32_t> (jitter_bound_us),
           "the period within %lu us of 5 ms", static_cast<unsigned long> (jitter_bound_us));
  }

  // ---- Part B.
  console ("\n-- part B: one-shot, stop, restart\n");
  {
    timer once{ "once", on_b, nullptr };
    g_b_calls = 0;
    clock::timestamp_t t0;
    {
      interrupts::critical_section ics; // the same tick, as above
      t0 = sysclock.now ();
      once.start (10);
    }
    sysclock.sleep_for (20);
    const unsigned c1 = g_b_calls;
    const clock::timestamp_t after = g_b_at - t0;
    const result_t s1 = once.stop (); // completed: no longer running
    console ("  one-shot of 10 ticks: %u callback, %lu ticks after start; then stop () %s\n", c1,
             static_cast<unsigned long> (after), name_of (s1));
    check (c1 == 1 && after == 10 && s1 == EAGAIN, "a one-shot calls back once, at its time, and completes");

    g_b_calls = 0;
    once.start (10);
    sysclock.sleep_for (3);
    const result_t s2 = once.stop (); // still running: stopped now
    sysclock.sleep_for (20);
    console ("  started, stopped after 3 ticks (stop () %s): %u callbacks\n", name_of (s2), g_b_calls);
    check (g_b_calls == 0 && s2 == result::ok, "a timer stopped before its time never calls back");

    timer per{ "per", on_b, nullptr, timer::periodic_initializer };
    g_b_calls = 0;
    per.start (4);
    sysclock.sleep_for (14); // 3 callbacks at 4, 8, 12
    const unsigned c4 = g_b_calls;
    per.stop ();
    g_b_calls = 0;
    per.start (7);
    sysclock.sleep_for (22); // 3 callbacks at 7, 14, 21
    per.stop ();
    console ("  periodic of 4 ticks for 14: %u callbacks; restarted with 7 for 22: %u\n", c4, g_b_calls);
    check (c4 == 3 && g_b_calls == 3, "a periodic timer restarted with another period keeps the new one");
  }

  // ---- Part D: start (first, interval) (µOS++ 8.1).
  console ("\n-- part D: a first expiration different from the interval\n");
  {
    timer tc{ "first", on_c, nullptr, timer::periodic_initializer };
    clock::timestamp_t t0;
    {
      interrupts::critical_section ics; // the same tick, as above
      t0 = sysclock.now ();
      tc.start (3, 10);
    }
    sysclock.sleep_for (28); // 3 callbacks, at 3, 13, 23
    const result_t s1 = tc.stop ();
    const unsigned c1 = g_c_calls;
    console ("  start (3, 10): %u callbacks, at +%lu +%lu +%lu; stop () %s\n", c1,
             static_cast<unsigned long> (g_c_at[0] - t0), static_cast<unsigned long> (g_c_at[1] - t0),
             static_cast<unsigned long> (g_c_at[2] - t0), name_of (s1));
    check (c1 == 3 && g_c_at[0] - t0 == 3 && g_c_at[1] - t0 == 13 && g_c_at[2] - t0 == 23 && s1 == result::ok,
           "start (3, 10): the first after 3 ticks, then every 10, exact to the tick");

    g_c_calls = 0;
    tc.start (4, 0);
    sysclock.sleep_for (20);
    const unsigned c2 = g_c_calls;
    const result_t s2 = tc.stop ();
    console ("  start (4, 0): %u callback; then stop () %s\n", c2, name_of (s2));
    check (c2 == 1 && s2 == EAGAIN, "an interval of 0: a periodic timer expires once and completes");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("a periodic timer, exact to the tick, its callbacks on core 0 feeding workers on cores 1-3; one-shot, stop, "
          "restart; four CPUs");
}
