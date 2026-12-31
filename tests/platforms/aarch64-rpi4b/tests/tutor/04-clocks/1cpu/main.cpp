/*
 * tutor-04-clocks-1cpu -- lesson 04, one CPU (see ../README.md).
 *
 * Part A, the three clocks: sysclock (the 1 kHz tick), hrclock (the
 * generic timer's cycles) and rtclock (seconds) are read against an
 * independent reference, the BCM2711 System Timer (1 MHz): each must be
 * monotonic and advance at its nominal rate, and hrclock's now() must agree
 * with the timestamps its own sleeps are measured against.
 *
 * Part B, measuring with hrclock: the insertion sort of 18, 72 and 288
 * samples, timed in cycles; the results exact and the times growing with
 * the size (an insertion sort is quadratic).
 *
 * Part C, periodic threads: two samplers, each doing 2 ms of work per period
 * of 100 ms, 20 periods, over a low-priority background load. The absolute
 * one sleeps until `next += 100` (sleep_until): its period stays 100 ticks
 * and its 20th wake is exactly 1900 ticks after its first. The relative one
 * sleeps for 100 after its work (sleep_for): its period becomes 102 ticks,
 * and it drifts by the work's length every period.
 */

#include "tutor.hpp"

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
static sampler_record g_abs;
static sampler_record g_rel;
static semaphore_counting* g_samplers_done;
static volatile bool g_stop = false;
static volatile unsigned g_load_rounds = 0;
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
sampler_absolute (void*)
{
  clock::timestamp_t next = g_start;
  for (unsigned i = 0; i < n_periods; ++i)
    {
      sysclock.sleep_until (next);
      g_abs.tick[i] = sysclock.now ();
      g_abs.us[i] = second_timer::now_us ();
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
load (void*)
{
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
      g_load_rounds = g_load_rounds + 1;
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

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 04, one CPU: the three clocks, timing with hrclock, periodic threads.\n");
  print_regions ();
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
  semaphore_counting done{ "samplers", 2, 0 };
  g_samplers_done = &done;
  // The samplers' first wake, set before any of them exists: with four CPUs
  // a sampler starts at once on its own core and reads it.
  g_start = sysclock.now () + 50;
  this_thread::thread ().priority (thread::priority::realtime);
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = thread::priority::low;
  thread* tl = new thread ("load", load, nullptr, attr);
  attr.th_priority = thread::priority::high;
  thread* ta = new thread ("absolute", sampler_absolute, nullptr, attr);
  attr.th_priority = thread::priority::above_normal;
  thread* tr = new thread ("relative", sampler_relative, nullptr, attr);
  // Main waits on `done`, not in join(): the load never blocks, so the idle
  // thread -- which completes join() -- cannot run while it computes (lesson 03).
  this_thread::thread ().priority (thread::priority::normal);
  done.wait ();
  done.wait ();
  g_stop = true;
  tl->join ();
  ta->join ();
  tr->join ();
  delete ta;
  delete tr;
  delete tl;

  bool abs_exact = true;
  for (unsigned i = 0; i < n_periods; ++i)
    // Exactly on the tick on the board; under QEMU a host hiccup may make a
    // wake one tick late.
    if (g_abs.tick[i] < g_start + i * period_ticks || g_abs.tick[i] > g_start + i * period_ticks + (on_hardware ? 0 : 1))
      abs_exact = false;
  const clock::timestamp_t abs_span = g_abs.tick[n_periods - 1] - g_abs.tick[0];
  const clock::timestamp_t rel_span = g_rel.tick[n_periods - 1] - g_rel.tick[0];
  const std::uint32_t abs_jit = jitter_us (g_abs);
  console ("  absolute: wakes at +%lu, +%lu, ..., +%lu ticks; span %lu ticks; jitter %lu us\n",
           static_cast<unsigned long> (g_abs.tick[0] - g_start), static_cast<unsigned long> (g_abs.tick[1] - g_start),
           static_cast<unsigned long> (g_abs.tick[n_periods - 1] - g_start), static_cast<unsigned long> (abs_span),
           static_cast<unsigned long> (abs_jit));
  console ("  relative: wakes at +%lu, +%lu, ..., +%lu ticks; span %lu ticks (drift %lu ticks)\n",
           static_cast<unsigned long> (g_rel.tick[0] - g_start), static_cast<unsigned long> (g_rel.tick[1] - g_start),
           static_cast<unsigned long> (g_rel.tick[n_periods - 1] - g_start), static_cast<unsigned long> (rel_span),
           static_cast<unsigned long> (rel_span - (n_periods - 1) * period_ticks));
  console ("  the load: %u rounds in the gaps\n", g_load_rounds);
  check (abs_exact, "sleep_until: every wake exactly on its tick (start + 100 i)");
  // Exactly on the board; under QEMU one tick either way.
  check (abs_span <= (n_periods - 1) * period_ticks + (on_hardware ? 0 : 1)
             && abs_span + (on_hardware ? 0 : 1) >= (n_periods - 1) * period_ticks,
         "sleep_until: 20 wakes span exactly 1900 ticks");
  check (abs_jit <= tol_us, "sleep_until: every wake within %lu us of the ideal period (%lu us)",
         static_cast<unsigned long> (tol_us), static_cast<unsigned long> (abs_jit));
  // The work adds about 2 ticks to every period (102 on the board); at
  // least one, whatever the phase of the work against the tick.
  check (rel_span >= (n_periods - 1) * (period_ticks + 1),
         "sleep_for: the period grew by the work (span >= 19 x 101 ticks): it drifts");
  check (g_load_rounds > 0, "the load ran in the gaps");
  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));

  finish ("three clocks consistent, sort timed, sleep_until exact, sleep_for drifts; one CPU");
}
