/*
 * tutor-08-critical-sections-1cpu -- lesson 08, one CPU (see ../README.md).
 *
 * Part A, lost updates: a thread and the second timer's ISR both add one to
 * a shared counter. The thread's update is a read, a 30 us window, a write;
 * an ISR that runs in the window is overwritten. 400 updates, once with no
 * lock, once under the scheduler lock, once under the interrupt lock: the
 * first two lose updates (the scheduler lock stops threads, not
 * interrupts), the interrupt lock none.
 *
 * Part B, what each excludes: inside a scheduler critical section the ISR
 * keeps running but a high thread made ready does not run until the
 * section ends; a scheduler uncritical section inside it lets it run at
 * once. Inside an interrupt critical section the ISR does not run; it runs
 * as the section ends; an interrupt uncritical section inside lets it in.
 *
 * Part C, what each costs: the ISR's lateness (the longest gap between two
 * of its runs, period 100 us) and a high thread's wake-up latency (posted by
 * the ISR, period 2 ms), with no lock, under 1 ms scheduler sections and
 * under 1 ms (2.5 ms) interrupt sections. The scheduler lock delays the
 * thread, the interrupt lock the interrupt.
 */

#include "tutor.hpp"


TUTOR_LESSON ("08 critical sections");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

// Busy for `us` microseconds, on the System Timer's clock.
static void
spin_us (std::uint32_t us)
{
  const std::uint32_t t0 = second_timer::now_us ();
  while (second_timer::now_us () - t0 < us)
    ;
}

static thread*
spawn (const char* name, thread::func_t f, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
  (void)core;
  return new thread (name, f, nullptr, attr);
}

// ---- Part A: a counter updated by a thread and by an ISR ---------------------

static constexpr unsigned n_updates = 400;
static constexpr std::uint32_t window_us = 30; // between the read and the write
static constexpr std::uint32_t count_period_us = 100;

static volatile std::uint32_t g_counter = 0;
static volatile std::uint32_t g_isr_adds = 0; // written by the ISR only

static void
on_count (void*)
{
  g_counter = g_counter + 1;
  g_isr_adds = g_isr_adds + 1;
}

enum class lock_kind
{
  none,
  scheduler,
  interrupts
};

static const char*
kind_name (lock_kind k)
{
  return k == lock_kind::none ? "no lock" : k == lock_kind::scheduler ? "scheduler lock" : "interrupt lock";
}

static void
update (void)
{
  const std::uint32_t v = g_counter;
  spin_us (window_us);
  g_counter = v + 1;
}

// The thread's 400 updates under `k`, with the ISR adding meanwhile; the
// updates lost.
static std::uint32_t
race (lock_kind k)
{
  g_counter = 0;
  g_isr_adds = 0;
  second_timer::start (count_period_us, on_count, nullptr);
  for (unsigned i = 0; i < n_updates; ++i)
    {
      if (k == lock_kind::scheduler)
        {
          scheduler::critical_section scs;
          update ();
        }
      else if (k == lock_kind::interrupts)
        {
          interrupts::critical_section ics;
          update ();
        }
      else
        update ();
      // A gap of 13 .. 35 us: a fixed one would lock the loop to the ISR's
      // period, and the ISR would always fall in the same place.
      spin_us (13 + (i * 7) % 23);
    }
  second_timer::stop ();
  const std::uint32_t isr = g_isr_adds;
  const std::uint32_t lost = n_updates + isr - g_counter;
  console ("  %-14s: thread %u + ISR %lu = %lu expected, counter %lu, lost %lu\n", kind_name (k), n_updates,
           static_cast<unsigned long> (isr), static_cast<unsigned long> (n_updates + isr),
           static_cast<unsigned long> (g_counter), static_cast<unsigned long> (lost));
  return lost;
}

// ---- Part B: a high thread made ready inside a section -------------------------

static semaphore_counting g_h_sem{ "h", 10, 0 };
static volatile unsigned g_h_runs = 0;
static volatile bool g_h_stop = false;

static void*
high_thread (void*)
{
  for (;;)
    {
      g_h_sem.wait ();
      if (g_h_stop)
        break;
      g_h_runs = g_h_runs + 1;
    }
  return nullptr;
}

// ---- Part C: the ISR's lateness, and a woken thread's latency ------------------

static volatile std::uint32_t g_last_us = 0;
static volatile std::uint32_t g_gap_max = 0;
static volatile bool g_gap_armed = false;

static void
on_gap (void*)
{
  const std::uint32_t t = second_timer::now_us ();
  if (g_gap_armed)
    {
      const std::uint32_t gap = t - g_last_us;
      if (gap > g_gap_max)
        g_gap_max = gap;
    }
  g_last_us = t;
  g_gap_armed = true;
}

// The longest gap between the ISR's runs while main spends 20 ms, in 1 ms
// sections of kind `k`.
static std::uint32_t
isr_gap (lock_kind k)
{
  g_gap_max = 0;
  g_gap_armed = false;
  second_timer::start (count_period_us, on_gap, nullptr);
  spin_us (500);
  g_gap_max = 0;
  for (unsigned i = 0; i < 20; ++i)
    {
      if (k == lock_kind::scheduler)
        {
          scheduler::critical_section scs;
          spin_us (1000);
        }
      else if (k == lock_kind::interrupts)
        {
          interrupts::critical_section ics;
          spin_us (1000);
        }
      else
        spin_us (1000);
    }
  second_timer::stop ();
  return g_gap_max;
}

static constexpr std::uint32_t wake_period_us = 2000;
static constexpr unsigned n_wakes = 5;

static semaphore_counting g_wake{ "wake", 20, 0 };
static volatile std::uint32_t g_wake_isr_us = 0; // when the ISR posted
static volatile unsigned g_wake_isrs = 0;
static volatile unsigned g_wakes = 0;
static volatile std::uint32_t g_wake_lat_max = 0;
static volatile bool g_wake_stop = false;

static void
on_wake (void*)
{
  g_wake_isr_us = second_timer::now_us ();
  g_wake_isrs = g_wake_isrs + 1;
  g_wake.post ();
}

static void*
woken_thread (void*)
{
  for (;;)
    {
      g_wake.wait ();
      if (g_wake_stop)
        break;
      const std::uint32_t lat = second_timer::now_us () - g_wake_isr_us;
      if (lat > g_wake_lat_max)
        g_wake_lat_max = lat;
      g_wakes = g_wakes + 1;
    }
  return nullptr;
}

struct wake_result
{
  std::uint32_t lat_max;  // ISR -> thread
  std::uint32_t isr_late; // interrupt section: from its end to the ISR, max
};

// n_wakes interrupts, each posting the high thread, while main holds a
// section of kind `k`: a scheduler section from just after the interrupt
// for 1 ms; an interrupt section of 2.5 ms, longer than the period, so that
// one interrupt falls due inside it.
static wake_result
wake_latency (lock_kind k)
{
  wake_result r{ 0, 0 };
  g_wake_lat_max = 0;
  g_wake_isrs = 0;
  g_wakes = 0;
  second_timer::start (wake_period_us, on_wake, nullptr);
  for (unsigned i = 0; i < n_wakes; ++i)
    {
      if (k == lock_kind::scheduler)
        {
          scheduler::critical_section scs;
          const unsigned n0 = g_wake_isrs;
          while (g_wake_isrs == n0) // interrupts run inside
            ;
          spin_us (1000);
        }
      else if (k == lock_kind::interrupts)
        {
          std::uint32_t end;
          const unsigned n0 = g_wake_isrs;
          {
            interrupts::critical_section ics;
            spin_us (2500);
            end = second_timer::now_us ();
          }
          while (g_wake_isrs == n0)
            ;
          const std::uint32_t late = g_wake_isr_us - end;
          if (late > r.isr_late)
            r.isr_late = late;
        }
      else
        {
          const unsigned n0 = g_wake_isrs;
          while (g_wake_isrs == n0)
            ;
        }
      spin_us (100); // the thread has run
    }
  second_timer::stop ();
  r.lat_max = g_wake_lat_max;
  return r;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 08, one CPU: scheduler and interrupt critical sections, what each excludes and costs.\n");
  print_regions ();

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 100 : 20000;

  // ---- Part A.
  console ("\n-- part A: a thread and an ISR (every %lu us) update one counter; %u updates, a %lu us window each\n",
           static_cast<unsigned long> (count_period_us), n_updates, static_cast<unsigned long> (window_us));
  const std::uint32_t lost_none = race (lock_kind::none);
  const std::uint32_t lost_sched = race (lock_kind::scheduler);
  const std::uint32_t lost_irq = race (lock_kind::interrupts);
  check (lost_none > 0, "no lock: the ISR's updates in the window are lost (%lu)", static_cast<unsigned long> (lost_none));
  check (lost_sched > 0, "scheduler lock: still lost (%lu): it does not stop interrupts",
         static_cast<unsigned long> (lost_sched));
  check (lost_irq == 0, "interrupt lock: none lost");

  // ---- Part B.
  console ("\n-- part B: inside each section, the ISR (every %lu us) and a high thread made ready\n",
           static_cast<unsigned long> (count_period_us));
  {
    thread* th = spawn ("high", high_thread, thread::priority::high, -1);
    second_timer::start (count_period_us, on_count, nullptr);

    unsigned h_in, h_after, h_uncrit;
    std::uint32_t isr_in;
    bool locked_in;
    {
      const unsigned r0 = g_h_runs;
      const std::uint32_t n0 = g_isr_adds;
      {
        scheduler::critical_section scs;
        g_h_sem.post ();
        spin_us (2000);
        h_in = g_h_runs - r0;
        isr_in = g_isr_adds - n0;
        locked_in = scheduler::locked ();
      }
      h_after = g_h_runs - r0;
    }
    const bool locked_after = scheduler::locked ();
    {
      scheduler::critical_section scs;
      const unsigned r0 = g_h_runs;
      {
        scheduler::uncritical_section sucs;
        g_h_sem.post ();
        h_uncrit = g_h_runs - r0;
      }
    }
    console ("  scheduler section, 2 ms: ISR ran %lu times, high thread %u times inside, %u after; locked() %s inside, "
             "%s after; inside an uncritical section the thread ran %u\n",
             static_cast<unsigned long> (isr_in), h_in, h_after, locked_in ? "true" : "false",
             locked_after ? "true" : "false", h_uncrit);
    check (isr_in > 0, "scheduler section: interrupts keep running");
    check (h_in == 0 && h_after == 1, "scheduler section: no switch inside, the high thread runs as it ends");
    check (locked_in && !locked_after, "scheduler::locked () true inside, false after");
    check (h_uncrit == 1, "scheduler uncritical section: the high thread runs at once");

    std::uint32_t irq_in, irq_after, irq_uncrit;
    {
      const std::uint32_t n0 = g_isr_adds;
      {
        interrupts::critical_section ics;
        spin_us (2000);
        irq_in = g_isr_adds - n0;
      }
      irq_after = g_isr_adds - n0;
    }
    {
      interrupts::critical_section ics;
      const std::uint32_t n0 = g_isr_adds;
      {
        interrupts::uncritical_section iucs;
        spin_us (1000);
      }
      irq_uncrit = g_isr_adds - n0;
      spin_us (1000);
    }
    second_timer::stop ();
    console ("  interrupt section, 2 ms: ISR ran %lu times inside, %lu just after; inside an uncritical section of "
             "1 ms it ran %lu\n",
             static_cast<unsigned long> (irq_in), static_cast<unsigned long> (irq_after),
             static_cast<unsigned long> (irq_uncrit));
    check (irq_in == 0 && irq_after >= 1, "interrupt section: the ISR waits, and runs as it ends");
    check (irq_uncrit > 0, "interrupt uncritical section: the ISR runs inside");

    g_h_stop = true;
    g_h_sem.post ();
    th->join ();
    delete th;
  }

  // ---- Part C.
  console ("\n-- part C: the cost: the ISR's longest gap (period %lu us), main in 1 ms sections\n",
           static_cast<unsigned long> (count_period_us));
  const std::uint32_t gap_none = isr_gap (lock_kind::none);
  const std::uint32_t gap_sched = isr_gap (lock_kind::scheduler);
  const std::uint32_t gap_irq = isr_gap (lock_kind::interrupts);
  console ("  ISR gap max: no lock %lu us, scheduler lock %lu us, interrupt lock %lu us\n",
           static_cast<unsigned long> (gap_none), static_cast<unsigned long> (gap_sched),
           static_cast<unsigned long> (gap_irq));
  if (on_hardware)
    check (gap_none <= count_period_us + 50 && gap_sched <= count_period_us + 50,
           "the scheduler lock does not delay the ISR (gap <= %lu us)",
           static_cast<unsigned long> (count_period_us + 50));
  check (gap_irq >= 900, "the interrupt lock delays it by the section (gap >= 900 us)");

  console ("-- part C: a high thread woken by the ISR (every %lu us), %u times under each\n",
           static_cast<unsigned long> (wake_period_us), n_wakes);
  {
    thread* tw = spawn ("woken", woken_thread, thread::priority::high, -1);
    const wake_result w_none = wake_latency (lock_kind::none);
    const wake_result w_sched = wake_latency (lock_kind::scheduler);
    const wake_result w_irq = wake_latency (lock_kind::interrupts);
    console ("  ISR -> thread max: no lock %lu us, scheduler section (1 ms) %lu us, interrupt section %lu us (the "
             "ISR itself %lu us after the section's end)\n",
             static_cast<unsigned long> (w_none.lat_max), static_cast<unsigned long> (w_sched.lat_max),
             static_cast<unsigned long> (w_irq.lat_max), static_cast<unsigned long> (w_irq.isr_late));
    check (w_none.lat_max <= lat_bound_us, "no lock: the thread within %lu us", static_cast<unsigned long> (lat_bound_us));
    check (w_sched.lat_max >= 1000 && w_sched.lat_max <= 1000 + lat_bound_us,
           "scheduler section: the thread waits for its end (>= 1000 us)");
    check (w_irq.isr_late <= lat_bound_us && w_irq.lat_max <= lat_bound_us,
           "interrupt section: the ISR waits for its end, then the thread at once");
    g_wake_stop = true;
    g_wake.post ();
    tw->join ();
    delete tw;
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("the scheduler lock loses ISR updates and delays threads, the interrupt lock loses none and delays the ISR; "
          "one CPU");
}
