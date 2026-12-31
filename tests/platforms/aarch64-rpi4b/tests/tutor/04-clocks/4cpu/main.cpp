/*
 * tutor-04-clocks-4cpu -- lesson 04, four CPUs (see ../README.md).
 *
 * The one-CPU lesson on four cores. The kernel's clocks are global -- one
 * tick, core 0's, advances sysclock, hrclock and rtclock -- while every core
 * has its own timer (its tick only reschedules it) and reads the clocks for
 * itself.
 *
 * Part A, the three clocks, as with one CPU, then again from a thread on
 * core 1: monotonic there too, and hrclock's sleeps as exact.
 *
 * Part B, the sort timed with hrclock, as with one CPU.
 *
 * Part C, periodic threads: three absolute samplers (sleep_until), one on
 * each of cores 1-3, all on the same 100 ms grid, and the relative one
 * (sleep_for) on core 0, over a low-priority load on every core. Core 0's
 * tick must wake threads on the other cores: every absolute sampler wakes
 * exactly on its tick, all three on the same ticks.
 */

#include "tutor.hpp"
#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("04 clocks");

using namespace tutor;
using namespace os::rtos;

static constexpr std::uint32_t seed = 2026;

// ---- Part A: one clock against the System Timer -------------------------------

// What part A measures on one core; the measuring thread may be on any
// core, the main thread prints and checks it (only core 0's console lines
// reach the board's semihosting log).
struct clock_probe
{
  bool mono_sys;           // 20000 reads in a row: sysclock never back
  bool mono_hr;            // nor hrclock
  std::uint32_t sleep_us;  // hrclock.sleep_until (now () + 100 ms), System Timer
  clock::timestamp_t gap;  // hrclock.now () - hrclock.steady_now () after it
};

static void
measure_clocks (clock_probe& p)
{
  p.mono_sys = true;
  p.mono_hr = true;
  clock::timestamp_t ps = sysclock.now ();
  clock::timestamp_t ph = hrclock.now ();
  for (unsigned i = 0; i < 20000; ++i)
    {
      const clock::timestamp_t s = sysclock.now ();
      const clock::timestamp_t h = hrclock.now ();
      if (s < ps)
        p.mono_sys = false;
      if (h < ph)
        p.mono_hr = false;
      ps = s;
      ph = h;
    }
  const std::uint64_t f = hrclock.input_clock_frequency_hz ();
  const std::uint32_t u0 = second_timer::now_us ();
  hrclock.sleep_until (hrclock.now () + f / 10);
  p.sleep_us = second_timer::now_us () - u0;
  p.gap = hrclock.now () - hrclock.steady_now ();
}

// hrclock.sleep_until (now () + 100 ms) must last 100 ms of the System
// Timer (within one tick and the tolerance): now() and the timestamps
// hrclock's sleeps are measured against have the same origin.
static void
report_clocks (const clock_probe& p, const char* where, std::uint32_t tol_us)
{
  console ("  %s: monotonic sysclock %s, hrclock %s; hrclock.sleep_until(now + 100 ms) %lu us; "
           "now - steady_now = %lu cycles\n",
           where, p.mono_sys ? "yes" : "NO", p.mono_hr ? "yes" : "NO", static_cast<unsigned long> (p.sleep_us),
           static_cast<unsigned long> (p.gap));
  check (p.mono_sys && p.mono_hr, "sysclock and hrclock monotonic over 20000 reads (%s)", where);
  check (p.sleep_us + tol_us >= 100000 && p.sleep_us <= 101000 + tol_us,
         "hrclock.sleep_until(now + 100 ms) lasted 100 ms (+1 tick) (%s)", where);
  check (p.gap <= 2 * port::clock_highres::cycles_per_tick (),
         "hrclock.now() within two ticks of its steady count (%s)", where);
}

// ---- Part B: the samples to sort (the data segment) ---------------------------

static constexpr unsigned max_sort = 288;
static sample g_sort[max_sort];

// Sorts n samples with ids first.. five times and returns the shortest
// time, in hrclock cycles (the first run also pays for cold caches);
// `exact` tells whether every sorted checksum equals the reference.
static std::uint64_t
timed_sort (unsigned n, std::uint32_t first, bool& exact)
{
  const std::uint32_t want = reference (seed, first, n).sorted_checksum;
  std::uint64_t best = ~std::uint64_t{ 0 };
  exact = true;
  for (unsigned run = 0; run < 5; ++run)
    {
      sample_list list;
      for (unsigned i = 0; i < n; ++i)
        {
          g_sort[i].init (first + i, generate (seed, first + i), region::data);
          list.push (&g_sort[i]);
        }
      const clock::timestamp_t t0 = hrclock.now ();
      sort_list (list);
      const clock::timestamp_t t1 = hrclock.now ();
      if (checksum (list) != want)
        exact = false;
      if (t1 - t0 < best)
        best = t1 - t0;
    }
  return best;
}

// ---- Part C: two samplers and a background load -------------------------------

static constexpr unsigned n_periods = 20;
static constexpr clock::duration_t period_ticks = 100; // 100 ms
static constexpr std::uint32_t work_us = 2000;

struct sampler_record
{
  clock::timestamp_t tick[n_periods]; // sysclock at each wake
  std::uint32_t us[n_periods];        // the System Timer at each wake
};
static constexpr unsigned n_abs = 3; // on cores 1, 2, 3
static sampler_record g_abs[n_abs];
static volatile unsigned g_abs_core[n_abs];
static sampler_record g_rel;
static semaphore_counting* g_samplers_done;
static constexpr unsigned n_loads = 4; // one per core
static volatile bool g_stop = false;
static volatile unsigned g_load_rounds[n_loads];
static clock::timestamp_t g_start; // the samplers' common first wake

// The sampler's work: 2 ms of computing.
static void
work (void)
{
  const std::uint32_t t = second_timer::now_us ();
  while (second_timer::now_us () - t < work_us)
    {
    }
}

static void*
sampler_absolute (void* arg)
{
  const unsigned k = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  sampler_record& r = g_abs[k];
  g_abs_core[k] = port_cpu_id ();
  clock::timestamp_t next = g_start;
  for (unsigned i = 0; i < n_periods; ++i)
    {
      sysclock.sleep_until (next);
      r.tick[i] = sysclock.now ();
      r.us[i] = second_timer::now_us ();
      work ();
      next += period_ticks; // the next period starts 100 ticks after this one
    }
  g_samplers_done->post ();
  return nullptr;
}

static void*
sampler_relative (void*)
{
  sysclock.sleep_until (g_start);
  for (unsigned i = 0; i < n_periods; ++i)
    {
      g_rel.tick[i] = sysclock.now ();
      g_rel.us[i] = second_timer::now_us ();
      work ();
      sysclock.sleep_for (period_ticks); // 100 ticks after the work ends
    }
  g_samplers_done->post ();
  return nullptr;
}

static void*
load (void* arg)
{
  const unsigned c = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  while (!g_stop)
    {
      sample local[18];
      sample_list list;
      for (unsigned i = 0; i < 18; ++i)
        {
          local[i].init (900 + i, generate (seed, 900 + i), region::stack);
          list.push (&local[i]);
        }
      sort_list (list);
      g_load_rounds[c] = g_load_rounds[c] + 1;
    }
  return nullptr;
}

// The largest distance, in µs, of a wake from where period i of an ideal
// 100 ms clock started at the first wake would be.
static std::uint32_t
jitter_us (const sampler_record& r)
{
  std::uint32_t worst = 0;
  for (unsigned i = 0; i < n_periods; ++i)
    {
      const std::int32_t d = static_cast<std::int32_t> (r.us[i] - r.us[0])
                             - static_cast<std::int32_t> (i * period_ticks * 1000);
      const std::uint32_t a = static_cast<std::uint32_t> (d < 0 ? -d : d);
      worst = a > worst ? a : worst;
    }
  return worst;
}

// Part A on core 1.
static clock_probe g_p1;
static void*
clocks_on_core1 (void*)
{
  measure_clocks (g_p1);
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 04, four CPUs: the three clocks, timing with hrclock, periodic threads.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  const std::size_t heap0 = heap_bytes ();
  // The bounds: tight on the board, loose under QEMU (not real-time).
  const std::uint32_t tol_us = on_hardware ? 200 : 20000;

  // ---- Part A: the three clocks against the System Timer.
  console ("\n-- part A: the clocks (sysclock %lu Hz, hrclock %lu Hz, rtclock 1 Hz)\n",
           static_cast<unsigned long> (clock_systick::frequency_hz),
           static_cast<unsigned long> (hrclock.input_clock_frequency_hz ()));

  // The rates, over 5000 ticks.
  sysclock.sleep_for (1);
  const clock::timestamp_t s0 = sysclock.now ();
  const clock::timestamp_t h0 = hrclock.now ();
  const std::uint32_t u0 = second_timer::now_us ();
  sysclock.sleep_for (5000);
  const clock::timestamp_t s1 = sysclock.now ();
  const clock::timestamp_t h1 = hrclock.now ();
  const std::uint32_t u1 = second_timer::now_us ();
  const std::uint32_t sys_us = static_cast<std::uint32_t> (s1 - s0) * 1000u;
  const std::uint32_t hr_us
      = static_cast<std::uint32_t> ((h1 - h0) * 1000000u / hrclock.input_clock_frequency_hz ());
  const std::uint32_t st_us = u1 - u0;
  console ("  sleep_for(5000): sysclock +%lu ticks = %lu us, hrclock %lu us, System Timer %lu us\n",
           static_cast<unsigned long> (s1 - s0), static_cast<unsigned long> (sys_us),
           static_cast<unsigned long> (hr_us), static_cast<unsigned long> (st_us));
  check (s1 - s0 == 5000, "sleep_for(5000) slept 5000 ticks");
  check (sys_us + tol_us >= st_us && st_us + tol_us >= sys_us,
         "sysclock keeps the System Timer's time (within %lu us in 5 s)", static_cast<unsigned long> (tol_us));
  check (hr_us + tol_us >= st_us && st_us + tol_us >= hr_us,
         "hrclock keeps the System Timer's time (within %lu us in 5 s)", static_cast<unsigned long> (tol_us));
  clock_probe p0;
  measure_clocks (p0);
  report_clocks (p0, "core 0", tol_us);

  // rtclock: from the start of a second, 2.5 s of sysclock is 2 seconds.
  rtclock.sleep_for (1); // wakes as the next second begins
  const clock::timestamp_t r0 = rtclock.now ();
  sysclock.sleep_for (2500);
  const clock::timestamp_t r1 = rtclock.now ();
  console ("  rtclock: %lu s, then %lu s after sysclock.sleep_for(2500)\n", static_cast<unsigned long> (r0),
           static_cast<unsigned long> (r1));
  check (r1 - r0 == 2, "rtclock advanced 2 s in 2.5 s from the start of a second");

  // The same clocks, read from core 1.
  {
    thread::attributes a1 = thread::initializer;
    a1.th_stack_size_bytes = 8 * 1024;
    a1.th_priority = thread::priority::normal;
    a1.th_cpu_affinity = 1u << 1;
    thread* t1 = new thread ("core1", clocks_on_core1, nullptr, a1);
    t1->join ();
    delete t1;
    report_clocks (g_p1, "core 1", tol_us);
  }

  // ---- Part B: timing the sort with hrclock.
  console ("\n-- part B: the insertion sort timed with hrclock (the best of 5 runs)\n");
  static constexpr unsigned sizes[3] = { 18, 72, 288 };
  std::uint64_t cyc[3];
  bool sorted_exact = true;
  for (unsigned k = 0; k < 3; ++k)
    {
      bool exact = false;
      cyc[k] = timed_sort (sizes[k], 1000, exact);
      if (!exact)
        sorted_exact = false;
      console ("  %3u samples: %7lu cycles = %5lu us, checksum %s\n", sizes[k],
               static_cast<unsigned long> (cyc[k]),
               static_cast<unsigned long> (cyc[k] * 1000000u / hrclock.input_clock_frequency_hz ()),
               exact ? "exact" : "BAD");
    }
  check (sorted_exact, "the three sorts exact");
  // On the board only: QEMU's counter follows the host's clock, and a sort
  // of a few microseconds is below what it can resolve.
  if (on_hardware)
    check (cyc[0] > 0 && cyc[1] > cyc[0] && cyc[2] > cyc[1], "the time grows with the size");

  // ---- Part C: two samplers over a background load.
  console ("\n-- part C: samplers every %lu ticks, %lu us of work each, over a load at low\n",
           static_cast<unsigned long> (period_ticks), static_cast<unsigned long> (work_us));
  semaphore_counting done{ "samplers", n_abs + 1, 0 };
  g_samplers_done = &done;
  // The samplers' first wake, set before any of them exists: with four CPUs
  // a sampler starts at once on its own core and reads it.
  g_start = sysclock.now () + 50;
  this_thread::thread ().priority (thread::priority::realtime);
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  thread* tl[n_loads];
  for (unsigned c = 0; c < n_loads; ++c)
    {
      attr.th_priority = thread::priority::low;
      attr.th_cpu_affinity = 1u << c;
      tl[c] = new thread ("load", load, reinterpret_cast<void*> (static_cast<std::uintptr_t> (c)), attr);
    }
  thread* ta[n_abs];
  for (unsigned k = 0; k < n_abs; ++k)
    {
      attr.th_priority = thread::priority::high;
      attr.th_cpu_affinity = 1u << (k + 1);
      ta[k] = new thread ("absolute", sampler_absolute, reinterpret_cast<void*> (static_cast<std::uintptr_t> (k)),
                          attr);
    }
  attr.th_priority = thread::priority::above_normal;
  attr.th_cpu_affinity = 1u << 0;
  thread* tr = new thread ("relative", sampler_relative, nullptr, attr);
  // Main waits on `done`, not in join(): the loads never block, so the idle
  // threads -- which complete join() -- cannot run while they compute
  // (lesson 03).
  this_thread::thread ().priority (thread::priority::normal);
  for (unsigned k = 0; k < n_abs + 1; ++k)
    done.wait ();
  g_stop = true;
  for (auto* t : tl)
    t->join ();
  for (auto* t : ta)
    t->join ();
  tr->join ();
  for (auto* t : ta)
    delete t;
  for (auto* t : tl)
    delete t;
  delete tr;

  bool abs_exact = true;
  bool on_core = true;
  std::uint32_t abs_jit = 0;
  for (unsigned k = 0; k < n_abs; ++k)
    {
      const sampler_record& r = g_abs[k];
      for (unsigned i = 0; i < n_periods; ++i)
        // Exactly on the tick on the board; under QEMU a host hiccup may make a
        // wake one tick late.
        if (r.tick[i] < g_start + i * period_ticks || r.tick[i] > g_start + i * period_ticks + (on_hardware ? 0 : 1))
          abs_exact = false;
      if (g_abs_core[k] != k + 1)
        on_core = false;
      const std::uint32_t j = jitter_us (r);
      abs_jit = j > abs_jit ? j : abs_jit;
      console ("  absolute on core %u: wakes at +%lu, +%lu, ..., +%lu ticks; span %lu ticks; jitter %lu us\n",
               g_abs_core[k], static_cast<unsigned long> (r.tick[0] - g_start),
               static_cast<unsigned long> (r.tick[1] - g_start),
               static_cast<unsigned long> (r.tick[n_periods - 1] - g_start),
               static_cast<unsigned long> (r.tick[n_periods - 1] - r.tick[0]), static_cast<unsigned long> (j));
    }
  const clock::timestamp_t rel_span = g_rel.tick[n_periods - 1] - g_rel.tick[0];
  console ("  relative on core 0: wakes at +%lu, +%lu, ..., +%lu ticks; span %lu ticks (drift %lu ticks)\n",
           static_cast<unsigned long> (g_rel.tick[0] - g_start), static_cast<unsigned long> (g_rel.tick[1] - g_start),
           static_cast<unsigned long> (g_rel.tick[n_periods - 1] - g_start), static_cast<unsigned long> (rel_span),
           static_cast<unsigned long> (rel_span - (n_periods - 1) * period_ticks));
  console ("  the loads: %u, %u, %u, %u rounds in the gaps (cores 0-3)\n", g_load_rounds[0], g_load_rounds[1],
           g_load_rounds[2], g_load_rounds[3]);
  check (on_core, "the absolute samplers ran on cores 1, 2, 3");
  check (abs_exact, "sleep_until: every wake on every core exactly on its tick (start + 100 i): same ticks on all three");
  check (abs_jit <= tol_us, "sleep_until: every wake within %lu us of the ideal period (worst %lu us)",
         static_cast<unsigned long> (tol_us), static_cast<unsigned long> (abs_jit));
  // The work adds about 2 ticks to every period (102 on the board); at
  // least one, whatever the phase of the work against the tick.
  check (rel_span >= (n_periods - 1) * (period_ticks + 1),
         "sleep_for: the period grew by the work (span >= 19 x 101 ticks): it drifts");
  bool loads = true;
  for (unsigned c = 0; c < n_loads; ++c)
    if (g_load_rounds[c] == 0)
      loads = false;
  check (loads, "every core's load ran in the gaps");
  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));

  finish ("three clocks consistent on cores 0 and 1, sort timed, sleep_until exact on cores 1-3, sleep_for drifts; four CPUs");
}
