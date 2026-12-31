/*
 * tutor-08-critical-sections-4cpu -- lesson 08, four CPUs (see ../README.md).
 *
 * Part A, lost updates across cores: threads on cores 1 and 2 (200 updates
 * each: a read, a 30 us window, a write) and the second timer's ISR on
 * core 0 add one to a shared counter; the ISR under an interrupt critical
 * section. With no lock and under the scheduler lock (which is per core)
 * updates are lost; under the interrupt lock, which on several CPUs also
 * takes the kernel spinlock, none.
 *
 * Part B, what each excludes on four cores: core 0's scheduler section does
 * not stop a high thread made ready on core 1, only the one on core 0. Core
 * 0's interrupt section stops core 0's ISR and a thread on core 1 that
 * enters an interrupt section (at the spinlock), not a thread on core 2 that
 * does not; an interrupt uncritical section inside lets core 0's ISR in but
 * keeps the spinlock.
 *
 * Part C, what each costs: the ISR's lateness on core 0, and the wake-up
 * latency of a high thread on core 2 posted by core 0's ISR, with no lock
 * and under core 0's sections: the scheduler lock of core 0 does not delay
 * core 2's thread.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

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
spawn (const char* name, thread::func_t f, void* arg, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
  if (core >= 0)
    attr.th_cpu_affinity = 1u << core;
  return new thread (name, f, arg, attr);
}

// ---- Part A: a counter updated by two cores and an ISR ------------------------

static constexpr unsigned n_updates = 200; // per thread
static constexpr std::uint32_t window_us = 30; // between the read and the write
static constexpr std::uint32_t count_period_us = 100;

static volatile std::uint32_t g_counter = 0;
static volatile std::uint32_t g_isr_adds = 0; // written by the ISR only

// On several CPUs an ISR must lock too: masking interrupts on core 0 does
// nothing to the threads on cores 1 and 2.
static void
on_count (void*)
{
  interrupts::critical_section ics;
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

static void*
updater (void* arg)
{
  const lock_kind k = *static_cast<const lock_kind*> (arg);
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
  return nullptr;
}

// 2 x 200 updates on cores 1 and 2 under `k`, the ISR adding on core 0
// meanwhile; the updates lost.
static std::uint32_t
race (lock_kind k)
{
  g_counter = 0;
  g_isr_adds = 0;
  second_timer::start (count_period_us, on_count, nullptr); // on core 0
  lock_kind kk = k;
  thread* t1 = spawn ("upd1", updater, &kk, thread::priority::normal, 1);
  thread* t2 = spawn ("upd2", updater, &kk, thread::priority::normal, 2);
  t1->join ();
  t2->join ();
  delete t1;
  delete t2;
  second_timer::stop ();
  const std::uint32_t isr = g_isr_adds;
  const std::uint32_t expect = 2 * n_updates + isr;
  const std::uint32_t lost = expect - g_counter;
  console ("  %-14s: threads 2 x %u + ISR %lu = %lu expected, counter %lu, lost %lu\n", kind_name (k), n_updates,
           static_cast<unsigned long> (isr), static_cast<unsigned long> (expect),
           static_cast<unsigned long> (g_counter), static_cast<unsigned long> (lost));
  return lost;
}

// ---- Part B: what a section on core 0 stops on the other cores ------------------

static semaphore_counting g_h0_sem{ "h0", 10, 0 };
static semaphore_counting g_h1_sem{ "h1", 10, 0 };
static volatile unsigned g_h0_runs = 0;
static volatile unsigned g_h1_runs = 0;
static volatile bool g_stop = false;

struct high_args
{
  semaphore_counting* sem;
  volatile unsigned* runs;
};

static void*
high_thread (void* arg)
{
  const high_args* a = static_cast<const high_args*> (arg);
  for (;;)
    {
      a->sem->wait ();
      if (g_stop)
        break;
      *a->runs = *a->runs + 1;
    }
  return nullptr;
}

static volatile std::uint32_t g_c_locked = 0; // core 1, inside interrupt sections
static volatile std::uint32_t g_c_free = 0;   // core 2, no lock

static void*
locker (void*)
{
  while (!g_stop)
    {
      {
        interrupts::critical_section ics;
        g_c_locked = g_c_locked + 1;
      }
      spin_us (5);
    }
  return nullptr;
}

static void*
free_runner (void*)
{
  while (!g_stop)
    {
      g_c_free = g_c_free + 1;
      spin_us (5);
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

// The longest gap between the ISR's runs on core 0 while main spends 20 ms
// there, in 1 ms sections of kind `k`.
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
static volatile unsigned g_woken_core = 99;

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
  g_woken_core = port_cpu_id ();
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

// n_wakes interrupts on core 0, each posting the high thread on core 2,
// while main holds a section of kind `k` on core 0: a scheduler section
// from just after the interrupt for 1 ms; an interrupt section of 2.5 ms,
// longer than the period, so that one interrupt falls due inside it.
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

  console ("Lesson 08, four CPUs: scheduler and interrupt critical sections, what each excludes and costs.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 100 : 20000;

  // ---- Part A.
  console ("\n-- part A: threads on cores 1 and 2 and an ISR on core 0 (every %lu us) update one counter; "
           "2 x %u updates, a %lu us window each\n",
           static_cast<unsigned long> (count_period_us), n_updates, static_cast<unsigned long> (window_us));
  const std::uint32_t lost_none = race (lock_kind::none);
  const std::uint32_t lost_sched = race (lock_kind::scheduler);
  const std::uint32_t lost_irq = race (lock_kind::interrupts);
  check (lost_none > 0, "no lock: updates are lost (%lu)", static_cast<unsigned long> (lost_none));
  check (lost_sched > 0, "scheduler lock: still lost (%lu): it holds one core only",
         static_cast<unsigned long> (lost_sched));
  check (lost_irq == 0, "interrupt lock (and the kernel spinlock): none lost");

  // ---- Part B.
  console ("\n-- part B: core 0 in a section; high threads on cores 0 and 1, an interrupt-section loop on core 1, a "
           "free loop on core 2\n");
  {
    high_args a0{ &g_h0_sem, &g_h0_runs };
    high_args a1{ &g_h1_sem, &g_h1_runs };
    thread* th0 = spawn ("high0", high_thread, &a0, thread::priority::high, 0);
    thread* th1 = spawn ("high1", high_thread, &a1, thread::priority::high, 1);
    second_timer::start (count_period_us, on_count, nullptr); // on core 0

    unsigned h0_in, h1_in, h0_after;
    std::uint32_t isr_in;
    {
      const unsigned r00 = g_h0_runs;
      const unsigned r10 = g_h1_runs;
      const std::uint32_t n0 = g_isr_adds;
      {
        scheduler::critical_section scs;
        g_h0_sem.post ();
        g_h1_sem.post ();
        spin_us (2000);
        h0_in = g_h0_runs - r00;
        h1_in = g_h1_runs - r10;
        isr_in = g_isr_adds - n0;
      }
      h0_after = g_h0_runs - r00;
    }
    console ("  core 0 scheduler section, 2 ms: core 0's ISR ran %lu times; inside, the high thread on core 1 ran %u, "
             "on core 0 %u (%u after)\n",
             static_cast<unsigned long> (isr_in), h1_in, h0_in, h0_after);
    check (isr_in > 0, "scheduler section: core 0's interrupts keep running");
    check (h1_in == 1 && h0_in == 0 && h0_after == 1,
           "scheduler section: core 1 switches at once, core 0 only as the section ends");

    thread* tl = spawn ("locker", locker, nullptr, thread::priority::normal, 1);
    thread* tf = spawn ("free", free_runner, nullptr, thread::priority::normal, 2);
    spin_us (1000);
    std::uint32_t l_in, f_in, i_in, l_after, l_uncrit, i_uncrit;
    {
      std::uint32_t l0, f0, n0;
      {
        interrupts::critical_section ics;
        l0 = g_c_locked;
        f0 = g_c_free;
        n0 = g_isr_adds;
        spin_us (2000);
        l_in = g_c_locked - l0;
        f_in = g_c_free - f0;
        i_in = g_isr_adds - n0;
      }
      spin_us (200);
      l_after = g_c_locked - l0;
    }
    {
      interrupts::critical_section ics;
      const std::uint32_t l0 = g_c_locked;
      const std::uint32_t n0 = g_isr_adds;
      {
        interrupts::uncritical_section iucs;
        spin_us (1000);
      }
      l_uncrit = g_c_locked - l0;
      i_uncrit = g_isr_adds - n0;
      spin_us (1000);
    }
    second_timer::stop ();
    console ("  core 0 interrupt section, 2 ms: core 0's ISR ran %lu, core 1's locked loop %lu, core 2's free loop %lu "
             "(core 1 %lu just after)\n",
             static_cast<unsigned long> (i_in), static_cast<unsigned long> (l_in), static_cast<unsigned long> (f_in),
             static_cast<unsigned long> (l_after));
    console ("  inside an interrupt uncritical section of 1 ms: core 0's ISR ran %lu, core 1's locked loop %lu\n",
             static_cast<unsigned long> (i_uncrit), static_cast<unsigned long> (l_uncrit));
    check (i_in == 0 && l_in == 0 && f_in > 0,
           "interrupt section: core 0's ISR and core 1's locked loop stop, core 2's free loop runs");
    check (l_after > 0, "core 1 enters as the section ends");
    check (i_uncrit > 0 && l_uncrit == 0,
           "interrupt uncritical section: core 0's ISR runs, the spinlock is kept (core 1 still waits)");

    g_stop = true;
    g_h0_sem.post ();
    g_h1_sem.post ();
    th0->join ();
    th1->join ();
    tl->join ();
    tf->join ();
    delete th0;
    delete th1;
    delete tl;
    delete tf;
  }

  // ---- Part C.
  console ("\n-- part C: the cost: core 0's ISR's longest gap (period %lu us), main in 1 ms sections on core 0\n",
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

  console ("-- part C: a high thread on core 2 woken by core 0's ISR (every %lu us), %u times under each\n",
           static_cast<unsigned long> (wake_period_us), n_wakes);
  {
    thread* tw = spawn ("woken", woken_thread, nullptr, thread::priority::high, 2);
    const wake_result w_none = wake_latency (lock_kind::none);
    const wake_result w_sched = wake_latency (lock_kind::scheduler);
    const wake_result w_irq = wake_latency (lock_kind::interrupts);
    console ("  ISR -> thread max: no lock %lu us, core 0 scheduler section (1 ms) %lu us, interrupt section %lu us "
             "(the ISR itself %lu us after the section's end); thread on core %u\n",
             static_cast<unsigned long> (w_none.lat_max), static_cast<unsigned long> (w_sched.lat_max),
             static_cast<unsigned long> (w_irq.lat_max), static_cast<unsigned long> (w_irq.isr_late), g_woken_core);
    check (w_none.lat_max <= lat_bound_us, "no lock: the thread within %lu us", static_cast<unsigned long> (lat_bound_us));
    check (w_sched.lat_max <= lat_bound_us && g_woken_core == 2,
           "core 0's scheduler section does not delay the thread on core 2 (within %lu us)",
           static_cast<unsigned long> (lat_bound_us));
    check (w_irq.isr_late <= lat_bound_us && w_irq.lat_max <= lat_bound_us,
           "interrupt section: the ISR waits for its end, then the thread at once");
    g_wake_stop = true;
    g_wake.post ();
    tw->join ();
    delete tw;
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("updates lost under the per-core scheduler lock, none under the interrupt lock and spinlock; core 0's "
          "sections and the other cores; four CPUs");
}
