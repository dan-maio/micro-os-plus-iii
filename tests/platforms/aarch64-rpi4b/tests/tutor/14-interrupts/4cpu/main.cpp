/*
 * tutor-14-interrupts-4cpu -- lesson 14, four CPUs (see ../README.md).
 *
 * Part A, two interrupt sources and one counter: a software timer of 2
 * ticks (its callback runs in the tick interrupt, 100 times) and the second
 * timer's interrupt (every 1.5 ms, 130 times) both add one to a shared
 * counter in an interrupt critical section and post their own semaphore;
 * meanwhile the main thread adds 2000, also in interrupt critical sections.
 * No update may be lost, and the two waiters take every post. Only ISR-safe
 * calls in the handlers: post, try_send, raise -- never a wait.
 *
 * Part B, the interrupt latency, with and without a critical section held:
 * the second timer interrupts every 1 ms at exact due times, so each
 * handler's latency is its time minus its due time. First free; then the
 * main thread holds an interrupt critical section of 0.8 ms that covers each
 * due time by 0.3 ms: the interrupt waits for its end, about 300 us late,
 * and the thread it wakes follows at once.
 *
 * With four CPUs the interrupts run on core 0, the thread that adds on
 * core 3 (its critical sections exclude the handlers across cores), the
 * waiters on cores 1 and 2. And part C: the second timer routed to cores 1,
 * 2 and 3 in turn (its handler runs on the core that armed it); while core 0
 * holds a short interrupt critical section (0.5 ms, between two ticks),
 * core 1's interrupts keep running -- the lock masks one core only -- but a
 * handler on core 1 that takes the critical section itself, and with it the
 * kernel spinlock, waits. A long one (2.5 ms) stalls core 1 too, at its next
 * tick: every core's scheduler needs the kernel spinlock. (Core 1 runs a
 * busy thread meanwhile: idle, it would reschedule after every interrupt,
 * and stall at the first.)
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("14 interrupts");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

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

// Busy for `us` microseconds, on the System Timer's clock.
static void
spin_us (std::uint32_t us)
{
  const std::uint32_t t0 = second_timer::now_us ();
  while (second_timer::now_us () - t0 < us)
    ;
}

// ---- Part A: the tick and the second timer update one counter ---------------

static constexpr unsigned n_tick = 100;
static constexpr unsigned n_cntv = 130;
static constexpr std::uint32_t cntv_period_us = 1500;
static constexpr unsigned n_thread_adds = 2000;

static volatile std::uint32_t g_counter = 0;
static volatile unsigned g_tick_adds = 0, g_cntv_adds = 0;
static volatile unsigned g_tick_in_handler = 0, g_cntv_in_handler = 0;
static semaphore_counting g_tick_sem{ "tick", n_tick, 0 };
static semaphore_counting g_cntv_sem{ "cntv", n_cntv, 0 };
static unsigned g_tick_taken = 0, g_cntv_taken = 0;
static unsigned g_waiter_core[2] = { 99, 99 };

static void
add_one (volatile unsigned& own, volatile unsigned& in_handler)
{
  if (interrupts::in_handler_mode ())
    in_handler = in_handler + 1;
  interrupts::critical_section ics; // the counter is shared with the thread and the other ISR
  g_counter = g_counter + 1;
  own = own + 1;
}

static void
on_tick_timer (void*) // the tick interrupt
{
  if (g_tick_adds < n_tick)
    {
      add_one (g_tick_adds, g_tick_in_handler);
      g_tick_sem.post (); // ISR-safe: never blocks
    }
}

static void
on_cntv_a (void*) // the second timer's interrupt
{
  if (g_cntv_adds < n_cntv)
    {
      add_one (g_cntv_adds, g_cntv_in_handler);
      g_cntv_sem.post ();
    }
}

static void*
tick_waiter (void*)
{
  g_waiter_core[0] = port_cpu_id ();
  for (unsigned i = 0; i < n_tick; ++i)
    {
      g_tick_sem.wait ();
      ++g_tick_taken;
    }
  return nullptr;
}

static unsigned g_adder_core = 99;

static void*
adder (void*)
{
  g_adder_core = port_cpu_id ();
  for (unsigned i = 0; i < n_thread_adds; ++i)
    {
      {
        interrupts::critical_section ics; // excludes the handlers on core 0 too: the kernel spinlock
        g_counter = g_counter + 1;
      }
      spin_us (50);
    }
  return nullptr;
}

static void*
cntv_waiter (void*)
{
  g_waiter_core[1] = port_cpu_id ();
  for (unsigned i = 0; i < n_cntv; ++i)
    {
      g_cntv_sem.wait ();
      ++g_cntv_taken;
    }
  return nullptr;
}

// ---- Part C: the second timer routed to each core --------------------------------

enum class route_mode
{
  count,
  locked
};

static volatile route_mode g_route_mode = route_mode::count;
static volatile unsigned g_route_plain = 0, g_route_locked = 0;
static volatile bool g_route_armed = false, g_route_stop = false;
static volatile std::uint32_t g_route_seen = 0;
static volatile std::uint32_t g_route_period_us = 500;

static void
on_route (void*)
{
  if (g_route_mode == route_mode::count)
    g_route_plain = g_route_plain + 1;
  else
    {
      interrupts::critical_section ics; // the kernel spinlock: waits while another core holds it
      g_route_locked = g_route_locked + 1;
    }
}

// Arms the second timer on its own core (start() arms the calling core's
// timer), and stops it there when told. It waits busy, without a kernel
// call: an idle core reschedules after every interrupt, and rescheduling
// takes the kernel spinlock -- core 1 would stall at the first interrupt.
static void*
router (void*)
{
  second_timer::start (g_route_period_us, on_route, nullptr);
  g_route_armed = true;
  while (!g_route_stop)
    ;
  g_route_seen = second_timer::cpus_seen ();
  second_timer::stop ();
  return nullptr;
}

// ---- Part B: latency against exact due times ----------------------------------

static constexpr unsigned n_lat = 50;
static constexpr std::uint32_t lat_period_us = 1000;

static volatile unsigned g_lat_n = 0;
static std::uint32_t g_isr_us[n_lat];
static std::uint32_t g_thread_us[n_lat];
static semaphore_counting g_lat_sem{ "lat", n_lat, 0 };
static volatile unsigned g_lat_waiter_core = 99;

static void
on_cntv_b (void*)
{
  const unsigned n = g_lat_n;
  if (n < n_lat)
    {
      g_isr_us[n] = second_timer::now_us ();
      g_lat_n = n + 1;
      g_lat_sem.post ();
    }
}

static void*
lat_waiter (void*)
{
  g_lat_waiter_core = port_cpu_id ();
  for (unsigned i = 0; i < n_lat; ++i)
    {
      g_lat_sem.wait ();
      g_thread_us[i] = second_timer::now_us ();
    }
  return nullptr;
}

struct latency
{
  std::int32_t isr_max;    // ISR time minus its due time
  std::uint32_t thread_max; // ISR -> woken thread
};

// n_lat interrupts every lat_period_us; with `hold`, the main thread holds an
// interrupt critical section from 0.5 ms to 1.3 ms after each interrupt, so
// the next one (due at +1.0 ms) waits 0.3 ms for its end.
static latency
measure (bool hold, int waiter_core)
{
  g_lat_n = 0;
  thread* tw = spawn ("lat", lat_waiter, nullptr, thread::priority::high, waiter_core);
  second_timer::start (lat_period_us, on_cntv_b, nullptr);
  while (g_lat_n < n_lat)
    {
      const unsigned n0 = g_lat_n;
      while (g_lat_n == n0)
        ;
      if (hold && g_lat_n < n_lat)
        {
          spin_us (500);
          interrupts::critical_section ics;
          spin_us (800);
        }
    }
  tw->join ();
  second_timer::stop ();
  delete tw;
  // The first interrupt is the reference: its due times follow exactly.
  latency r{ 0, 0 };
  for (unsigned i = 1; i < n_lat; ++i)
    {
      const std::int32_t due = static_cast<std::int32_t> (g_isr_us[0] + i * lat_period_us);
      const std::int32_t late = static_cast<std::int32_t> (g_isr_us[i]) - due;
      r.isr_max = late > r.isr_max ? late : r.isr_max;
      const std::uint32_t t = g_thread_us[i] - g_isr_us[i];
      r.thread_max = t > r.thread_max ? t : r.thread_max;
    }
  return r;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 14, four CPUs: interrupt handlers, what they may call, the latency they see.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 30 : 20000;

  // ---- Part A.
  console ("\n-- part A: the tick (a 2-tick timer, %u calls) and the second timer (%lu us, %u calls) update one "
           "counter, a thread on core 3 adds %u\n",
           n_tick, static_cast<unsigned long> (cntv_period_us), n_cntv, n_thread_adds);
  {
    thread* t1 = spawn ("tick-waiter", tick_waiter, nullptr, thread::priority::high, 1);
    thread* t2 = spawn ("cntv-waiter", cntv_waiter, nullptr, thread::priority::high, 2);
    timer tm{ "tick", on_tick_timer, nullptr, timer::periodic_initializer };
    tm.start (2);
    second_timer::start (cntv_period_us, on_cntv_a, nullptr); // on core 0
    thread* ta = spawn ("adder", adder, nullptr, thread::priority::normal, 3);
    ta->join ();
    delete ta;
    while (g_tick_adds < n_tick || g_cntv_adds < n_cntv)
      sysclock.sleep_for (1);
    tm.stop ();
    second_timer::stop ();
    t1->join ();
    t2->join ();
    delete t1;
    delete t2;
  }
  const std::uint32_t expect = n_tick + n_cntv + n_thread_adds;
  console ("  counter %lu (expected %lu: tick %u + second timer %u + thread %u); in handler mode %u and %u; posts "
           "taken %u and %u\n",
           static_cast<unsigned long> (g_counter), static_cast<unsigned long> (expect), g_tick_adds, g_cntv_adds,
           n_thread_adds, g_tick_in_handler, g_cntv_in_handler, g_tick_taken, g_cntv_taken);
  check (g_counter == expect, "no update lost (%lu)", static_cast<unsigned long> (expect));
  check (g_tick_in_handler == n_tick && g_cntv_in_handler == n_cntv,
         "both callbacks ran in handler mode: the timer's in the tick interrupt");
  check (g_tick_taken == n_tick && g_cntv_taken == n_cntv, "every post from both interrupts woke its waiter");
  check (g_adder_core == 3 && g_waiter_core[0] == 1 && g_waiter_core[1] == 2,
         "the interrupts on core 0, the adder on core 3, the waiters on cores 1 and 2");

  // ---- Part B.
  console ("\n-- part B: the second timer every %lu us, %u times; its latency against exact due times\n",
           static_cast<unsigned long> (lat_period_us), n_lat);
  const latency free = measure (false, 2);
  const latency held = measure (true, 2);
  console ("  free: interrupt late by at most %ld us, thread %lu us after it; a 0.8 ms interrupt section covering "
           "each due time by 0.3 ms: interrupt late by %ld us, thread %lu us after it\n",
           static_cast<long> (free.isr_max), static_cast<unsigned long> (free.thread_max),
           static_cast<long> (held.isr_max), static_cast<unsigned long> (held.thread_max));
  check (free.isr_max <= static_cast<std::int32_t> (lat_bound_us) && free.thread_max <= lat_bound_us,
         "free: the interrupt on time and the thread right after it (within %lu us)",
         static_cast<unsigned long> (lat_bound_us));
  check (held.isr_max >= 250 && held.isr_max <= 300 + static_cast<std::int32_t> (lat_bound_us),
         "held: the interrupt late by the rest of the critical section (about 300 us)");
  check (held.thread_max <= lat_bound_us && g_lat_waiter_core == 2,
         "held: the thread (on core 2) still right after its interrupt");

  // ---- Part C.
  console ("\n-- part C: the second timer routed to cores 1, 2, 3; core 0's interrupt section and core 1's handler\n");
  {
    std::uint32_t seen[4] = {};
    unsigned counts[4] = {};
    for (unsigned k = 1; k <= 3; ++k)
      {
        g_route_mode = route_mode::count;
        g_route_plain = 0;
        thread* tr = spawn ("router", router, nullptr, thread::priority::normal, static_cast<int> (k));
        while (!g_route_armed)
          sysclock.sleep_for (1);
        sysclock.sleep_for (20);
        g_route_stop = true;
        tr->join ();
        delete tr;
        seen[k] = g_route_seen;
        counts[k] = g_route_plain;
        g_route_stop = false;
        g_route_armed = false;
      }
    console ("  armed on core 1: %u interrupts, core mask %lx; on core 2: %u, %lx; on core 3: %u, %lx\n", counts[1],
             static_cast<unsigned long> (seen[1]), counts[2], static_cast<unsigned long> (seen[2]), counts[3],
             static_cast<unsigned long> (seen[3]));
    check (seen[1] == 0x2u && seen[2] == 0x4u && seen[3] == 0x8u && counts[1] > 0 && counts[2] > 0 && counts[3] > 0,
           "the handler ran on the core that armed the timer, each in turn");

    // Core 0's interrupt section, `hold_us` long, starting 0.3 ms after a
    // tick, while the second timer interrupts core 1 every 100 us; the
    // handler's runs inside it, and after it.
    g_route_period_us = 100;
    struct run
    {
      unsigned in, after;
    };
    auto hold = [] (route_mode m, std::uint32_t hold_us) {
      g_route_mode = m;
      g_route_plain = 0;
      g_route_locked = 0;
      thread* tr = spawn ("router", router, nullptr, thread::priority::normal, 1);
      while (!g_route_armed)
        sysclock.sleep_for (1);
      sysclock.sleep_for (3); // returns just after a tick
      spin_us (300);
      volatile unsigned& c = (m == route_mode::count) ? g_route_plain : g_route_locked;
      unsigned c0, c1;
      {
        interrupts::critical_section ics; // core 0: IRQs masked, the kernel spinlock held
        c0 = c;
        spin_us (hold_us);
        c1 = c;
      }
      sysclock.sleep_for (3);
      const run r{ c1 - c0, c - c1 };
      g_route_stop = true;
      tr->join ();
      delete tr;
      g_route_stop = false;
      g_route_armed = false;
      return r;
    };
    const run short_plain = hold (route_mode::count, 500);
    const run long_plain = hold (route_mode::count, 2500);
    const run short_locked = hold (route_mode::locked, 500);
    console ("  core 0 in an interrupt section, core 1's handler every 100 us: plain, 0.5 ms section: %u runs inside; "
             "plain, 2.5 ms: %u inside (of 25); taking the section itself, 0.5 ms: %u inside, %u after\n",
             short_plain.in, long_plain.in, short_locked.in, short_locked.after);
    check (short_plain.in > 0, "core 0's interrupt lock does not mask core 1's interrupts");
    check (short_locked.in == 0 && short_locked.after > 0,
           "but a handler on core 1 that takes the section waits for core 0's (the kernel spinlock)");
    if (on_hardware)
      check (long_plain.in < 20,
             "a long section stalls core 1 as well, at its next tick (its scheduler needs the kernel spinlock)");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("two interrupts and a thread on another core: no update lost; latency longer by the section held; routed "
          "to each core; one core's lock does not mask another's interrupts; four CPUs");
}
