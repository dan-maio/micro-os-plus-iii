/*
 * tutor-14-interrupts-1cpu -- lesson 14, one CPU (see ../README.md).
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
 */

#include "tutor.hpp"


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
  (void)core;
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

  console ("Lesson 14, one CPU: interrupt handlers, what they may call, the latency they see.\n");
  print_regions ();

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 30 : 20000;

  // ---- Part A.
  console ("\n-- part A: the tick (a 2-tick timer, %u calls) and the second timer (%lu us, %u calls) update one "
           "counter, the main thread adds %u\n",
           n_tick, static_cast<unsigned long> (cntv_period_us), n_cntv, n_thread_adds);
  {
    thread* t1 = spawn ("tick-waiter", tick_waiter, nullptr, thread::priority::high, -1);
    thread* t2 = spawn ("cntv-waiter", cntv_waiter, nullptr, thread::priority::high, -1);
    timer tm{ "tick", on_tick_timer, nullptr, timer::periodic_initializer };
    tm.start (2);
    second_timer::start (cntv_period_us, on_cntv_a, nullptr);
    for (unsigned i = 0; i < n_thread_adds; ++i)
      {
        {
          interrupts::critical_section ics;
          g_counter = g_counter + 1;
        }
        spin_us (50);
      }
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

  // ---- Part B.
  console ("\n-- part B: the second timer every %lu us, %u times; its latency against exact due times\n",
           static_cast<unsigned long> (lat_period_us), n_lat);
  const latency free = measure (false, -1);
  const latency held = measure (true, -1);
  console ("  free: interrupt late by at most %ld us, thread %lu us after it; a 0.8 ms interrupt section covering "
           "each due time by 0.3 ms: interrupt late by %ld us, thread %lu us after it\n",
           static_cast<long> (free.isr_max), static_cast<unsigned long> (free.thread_max),
           static_cast<long> (held.isr_max), static_cast<unsigned long> (held.thread_max));
  check (free.isr_max <= static_cast<std::int32_t> (lat_bound_us) && free.thread_max <= lat_bound_us,
         "free: the interrupt on time and the thread right after it (within %lu us)",
         static_cast<unsigned long> (lat_bound_us));
  check (held.isr_max >= 250 && held.isr_max <= 300 + static_cast<std::int32_t> (lat_bound_us),
         "held: the interrupt late by the rest of the critical section (about 300 us)");
  check (held.thread_max <= lat_bound_us, "held: the thread still right after its interrupt");

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("the tick and a second interrupt update one counter, nothing lost, every post taken; interrupt latency "
          "longer by the critical section held; one CPU");
}
