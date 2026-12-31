/*
 * tutor-18-balancing-4cpu -- lesson 18, four CPUs (see ../README.md).
 *
 * Threads of one priority, with no affinity: who runs them, and where.
 * The unit of work is a chunk: 100 us busy on the System Timer's clock; a
 * worker records, for every chunk, the core it ran on.
 *
 * Part A, eight workers of 100 chunks each. On one CPU they share it by time
 * slices -- at every tick the running one goes to the end of its priority's
 * ready list -- so all eight are under way before any ends. With four CPUs
 * they float: any core takes the next ready one, so the eight spread over
 * the four cores, and move between them.
 *
 * Part B, fairness: the eight count chunks for 400 ms; each gets its share.
 *
 * With four CPUs, part C: a thread's affinity changed while it runs. A
 * `mover` floats among four other workers; the main thread pins it to core
 * 2, then to core 3, then frees it again. A new affinity is only a mask: it
 * takes effect at the next scheduling decision of a core -- the mover leaves
 * its old core at that core's next switch, and is taken by its new one at
 * that core's next.
 */

#define FOUR 1

#include "tutor.hpp"

#if FOUR
#include <smp.hpp>
#include <test-smp-boot.hpp>
#endif

#include <atomic>

TUTOR_LESSON ("18 balancing");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr unsigned ncpu = FOUR ? 4 : 1;
static constexpr unsigned n_workers = 8;
static constexpr unsigned chunk_us = 100;

// One chunk of work: a fixed number of loop iterations, about chunk_us on
// a core of its own (calibrated at start). Not "busy until chunk_us have
// passed": a chunk preempted half-way would then count the other threads'
// time as its own.
static std::uint32_t g_iters = 1;

// In registers only: a counter in memory (a volatile on the thread's stack)
// made the same chunk up to 12 % slower on some threads than on others on
// the board, as their stacks fell in memory. Not inlined: the calibration
// and the chunks run the same code (an inlined copy, placed elsewhere, ran
// the loop twice as fast as the chunks did).
__attribute__ ((noinline)) static void
spin (std::uint32_t iters)
{
  std::uint32_t x = 0;
  for (std::uint32_t i = 0; i < iters; ++i)
    asm volatile ("add %w0, %w0, %w1" : "+r"(x) : "r"(i));
}

static void
chunk (void)
{
  spin (g_iters);
}

static void
calibrate (void)
{
  static constexpr std::uint32_t probe = 200000;
  std::uint32_t best = 0xFFFFFFFFu;
  for (int k = 0; k < 3; ++k) // the fastest of three
    {
      // With the interrupts masked: a tick inside the probe would make the
      // loop look slower than it is.
      interrupts::critical_section ics;
      const std::uint32_t t0 = second_timer::now_us ();
      spin (probe);
      const std::uint32_t us = second_timer::now_us () - t0;
      best = us < best ? us : best;
    }
  g_iters = static_cast<std::uint32_t> (static_cast<std::uint64_t> (probe) * chunk_us / (best != 0 ? best : 1));
}

struct worker_ctx
{
  unsigned id;
  unsigned chunks;     // part A: how many to do; done
  unsigned cores;      // the cores it ran on (a mask)
  unsigned migrations; // chunks on another core than the previous one
  unsigned last_core;
  std::uint32_t start, end;
};

static std::atomic<unsigned> g_last_id{ 99 };
static std::atomic<unsigned> g_slices{ 0 };
static std::atomic<bool> g_stop{ false };

static void
note (worker_ctx* w)
{
  const unsigned core = port_cpu_id ();
  if (w->cores != 0 && core != w->last_core)
    ++w->migrations;
  w->cores |= 1u << core;
  w->last_core = core;
  if (g_last_id.exchange (w->id) != w->id)
    g_slices.fetch_add (1);
}

// Part A: a fixed number of chunks.
static void*
fixed_worker (void* arg)
{
  auto* w = static_cast<worker_ctx*> (arg);
  w->start = second_timer::now_us ();
  for (unsigned i = 0; i < 100; ++i)
    {
      chunk ();
      note (w);
      ++w->chunks;
    }
  w->end = second_timer::now_us ();
  return nullptr;
}

// Part B (and C's companions): chunks until told to stop.
static void*
window_worker (void* arg)
{
  auto* w = static_cast<worker_ctx*> (arg);
  while (!g_stop.load ())
    {
      chunk ();
      note (w);
      ++w->chunks;
    }
  return nullptr;
}

// The workers float: no affinity. Below the main thread, which starts them
// all before any runs on its core (lesson 17).
static thread*
spawn (const char* name, thread::func_t f, worker_ctx* w)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = thread::priority::below_normal;
  return new thread (name, f, w, attr);
}

static void
join_all (thread** th, unsigned n)
{
  for (unsigned k = 0; k < n; ++k)
    {
      th[k]->join ();
      delete th[k];
    }
}

static void
print_cores (char* buf, std::size_t size, unsigned mask)
{
  std::size_t n = 0;
  for (unsigned c = 0; c < ncpu && n + 2 < size; ++c)
    if (mask & (1u << c))
      buf[n++] = static_cast<char> ('0' + c);
  buf[n] = '\0';
}

// ---- Part C: the mover -------------------------------------------------------------

#if FOUR
static constexpr unsigned max_log = 8192;

struct move_log
{
  std::uint32_t t[max_log]; // a chunk's end, us
  std::uint8_t core[max_log];
  std::atomic<unsigned> n{ 0 };
};

static move_log g_log;

static void*
mover (void*)
{
  while (!g_stop.load ())
    {
      chunk ();
      const unsigned i = g_log.n.load ();
      if (i < max_log)
        {
          g_log.t[i] = second_timer::now_us ();
          g_log.core[i] = static_cast<std::uint8_t> (port_cpu_id ());
          g_log.n.store (i + 1);
        }
    }
  return nullptr;
}

struct move_result
{
  std::uint32_t latency_us; // from the change to the first chunk on the new core(s)
  unsigned after_ok;        // chunks after that, all where asked
  unsigned after_bad;       // chunks after that, elsewhere
};

// The mover's chunks from `from` (an index in the log) to `to`, seen against
// the affinity `mask` set at time `t_set`.
static move_result
judge (unsigned from, unsigned to, std::uint32_t t_set, unsigned mask)
{
  move_result r{ 0xFFFFFFFFu, 0, 0 };
  bool arrived = false;
  for (unsigned i = from; i < to; ++i)
    {
      const bool there = (mask & (1u << g_log.core[i])) != 0;
      if (!arrived)
        {
          if (there && static_cast<std::int32_t> (g_log.t[i] - t_set) > 0)
            {
              arrived = true;
              r.latency_us = g_log.t[i] - t_set;
              ++r.after_ok;
            }
          continue;
        }
      if (there)
        ++r.after_ok;
      else
        ++r.after_bad;
    }
  return r;
}
#endif

// ---- The lesson ------------------------------------------------------------------

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 18, %s: threads without affinity, where they run, and moving one.\n",
           FOUR ? "four CPUs" : "one CPU");
  print_regions ();

#if FOUR
  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
#endif

  const std::size_t heap0 = heap_bytes ();
  char cs[8];
  calibrate ();
  console ("  a chunk: %lu loop iterations, about %u us\n", static_cast<unsigned long> (g_iters), chunk_us);

  // ---- Part A.
  console ("\n-- part A: %u workers of 100 chunks of %u us, no affinity, %s\n", n_workers, chunk_us,
           FOUR ? "four CPUs" : "one CPU");
  {
    worker_ctx w[n_workers] = {};
    thread* th[n_workers] = {};
    g_slices.store (0);
    g_last_id.store (99);
    const std::uint32_t t0 = second_timer::now_us ();
    for (unsigned k = 0; k < n_workers; ++k)
      {
        w[k].id = k;
        th[k] = spawn ("worker", fixed_worker, &w[k]);
      }
    join_all (th, n_workers);
    const std::uint32_t elapsed = second_timer::now_us () - t0;
    unsigned all_cores = 0, migrations = 0, done = 0;
    std::uint32_t last_start = 0, first_end = 0xFFFFFFFFu;
    for (unsigned k = 0; k < n_workers; ++k)
      {
        print_cores (cs, sizeof (cs), w[k].cores);
        console ("  worker %u: %u chunks, ran %5lu .. %5lu us, on cores %s, %u migrations\n", k, w[k].chunks,
                 static_cast<unsigned long> (w[k].start - t0), static_cast<unsigned long> (w[k].end - t0), cs,
                 w[k].migrations);
        all_cores |= w[k].cores;
        migrations += w[k].migrations;
        done += w[k].chunks == 100 ? 1 : 0;
        if (static_cast<std::int32_t> (w[k].start - last_start) > 0 || k == 0)
          last_start = w[k].start;
        if (static_cast<std::int32_t> (w[k].end - first_end) < 0 || k == 0)
          first_end = w[k].end;
      }
    const std::uint32_t work = n_workers * 100 * chunk_us;
    char sp[16];
    const std::uint32_t r = static_cast<std::uint32_t> ((100ull * work + elapsed / 2) / elapsed);
    std::snprintf (sp, sizeof (sp), "%lu.%02lu", static_cast<unsigned long> (r / 100),
                   static_cast<unsigned long> (r % 100));
    print_cores (cs, sizeof (cs), all_cores);
#if FOUR
    console ("  %lu us of work in %lu us: %s x; cores used %s; %u migrations\n", static_cast<unsigned long> (work),
             static_cast<unsigned long> (elapsed), sp, cs, migrations);
#else
    console ("  %lu us of work in %lu us: %s x; %u time slices\n", static_cast<unsigned long> (work),
             static_cast<unsigned long> (elapsed), sp, g_slices.load ());
#endif
    check (done == n_workers, "every worker did its 100 chunks");
    check (static_cast<std::int32_t> (last_start - first_end) < 0,
           "all %u were under way before the first one ended", n_workers);
#if FOUR
    check (all_cores == 0xFu, "the eight floating workers ran on all four cores");
    check (migrations > 0, "floating workers moved between cores");
    const std::uint32_t min_x100 = on_hardware ? 350 : 150;
    check (r >= min_x100, "four cores did the work at least %lu.%02lux as fast as one",
           static_cast<unsigned long> (min_x100 / 100), static_cast<unsigned long> (min_x100 % 100));
#else
    check (g_slices.load () >= 4 * n_workers, "the CPU went round the eight in time slices (at least 32)");
    check (r >= (on_hardware ? 95u : 50u) && r <= (on_hardware ? 101u : 150u), "one CPU: the work took its own time");
#endif
  }

  // ---- Part B.
  console ("\n-- part B: fairness: the %u count chunks for 400 ms\n", n_workers);
  {
    worker_ctx w[n_workers] = {};
    thread* th[n_workers] = {};
    g_stop.store (false);
    for (unsigned k = 0; k < n_workers; ++k)
      {
        w[k].id = k;
        th[k] = spawn ("worker", window_worker, &w[k]);
      }
    sysclock.sleep_for (400);
    g_stop.store (true);
    join_all (th, n_workers);
    unsigned lo = 0xFFFFFFFFu, hi = 0, total = 0;
    for (unsigned k = 0; k < n_workers; ++k)
      {
        lo = w[k].chunks < lo ? w[k].chunks : lo;
        hi = w[k].chunks > hi ? w[k].chunks : hi;
        total += w[k].chunks;
      }
    console ("  chunks: %u %u %u %u %u %u %u %u\n", w[0].chunks, w[1].chunks, w[2].chunks, w[3].chunks, w[4].chunks,
             w[5].chunks, w[6].chunks, w[7].chunks);
    console ("  chunks per worker: %u .. %u, %u in all (%u cores x 400 ms = %u chunks of %u us)\n", lo, hi, total,
             ncpu, ncpu * 400 * 1000 / chunk_us, chunk_us);
    check (10 * lo >= (on_hardware ? 9u : 5u) * hi, "each got its share: the fewest at least %u0 %% of the most",
           on_hardware ? 9u : 5u);
    if (on_hardware)
      check (100 * total >= 95 * (ncpu * 400 * 1000 / chunk_us), "the cores were busy all the time (at least 95 %%)");
  }

#if FOUR
  // ---- Part C.
  console ("\n-- part C: a floating mover among 4 floating workers; pinned to core 2, then 3, then free\n");
  {
    worker_ctx w[4] = {};
    thread* th[5] = {};
    g_stop.store (false);
    g_log.n.store (0);
    for (unsigned k = 0; k < 4; ++k)
      {
        w[k].id = k;
        th[k] = spawn ("worker", window_worker, &w[k]);
      }
    thread* mv = spawn ("mover", mover, nullptr);
    th[4] = mv;

    static constexpr unsigned masks[3] = { 1u << 2, 1u << 3, 0xFu };
    unsigned marks[4];
    std::uint32_t t_set[3];
    sysclock.sleep_for (100);
    marks[0] = g_log.n.load ();
    for (unsigned s = 0; s < 3; ++s)
      {
        t_set[s] = second_timer::now_us ();
        mv->cpu_affinity (masks[s]);
        sysclock.sleep_for (100);
        marks[s + 1] = g_log.n.load ();
      }
    g_stop.store (true);
    join_all (th, 5);

    unsigned before = 0;
    for (unsigned i = 0; i < marks[0]; ++i)
      before |= 1u << g_log.core[i];
    print_cores (cs, sizeof (cs), before);
    console ("  free, 100 ms: %u chunks, on cores %s\n", marks[0], cs);
    check ((before & (before - 1)) != 0, "free, the mover ran on more than one core");
    move_result r[3];
    for (unsigned s = 0; s < 3; ++s)
      {
        r[s] = judge (marks[s], marks[s + 1], t_set[s], masks[s]);
        unsigned seen = 0;
        for (unsigned i = marks[s]; i < marks[s + 1]; ++i)
          seen |= 1u << g_log.core[i];
        print_cores (cs, sizeof (cs), seen);
        console ("  %s: first chunk there %lu us after the change; then %u chunks there, %u elsewhere (cores %s)\n",
                 s == 0 ? "pinned to core 2" : s == 1 ? "pinned to core 3" : "free again",
                 static_cast<unsigned long> (r[s].latency_us), r[s].after_ok, r[s].after_bad, cs);
      }
    const std::uint32_t lat_max = on_hardware ? 3000 : 50000;
    for (unsigned s = 0; s < 2; ++s)
      check (r[s].latency_us <= lat_max && r[s].after_bad == 0 && r[s].after_ok > 0,
             "pinned to core %u: there within %lu us, and nowhere else after", s + 2,
             static_cast<unsigned long> (lat_max));
    unsigned free_seen = 0;
    for (unsigned i = marks[2]; i < marks[3]; ++i)
      free_seen |= 1u << g_log.core[i];
    check ((free_seen & ~(1u << 3)) != 0, "freed again, it left core 3");
  }
#endif

  const std::size_t heap1 = heap_bytes ();
  console ("\n  heap: %u B before, %u B after\n", static_cast<unsigned> (heap0), static_cast<unsigned> (heap1));
  check (heap1 == heap0, "the heap is back to its level");

  finish (FOUR ? "eight floating workers over four cores, fair shares; a thread moved at run time; four CPUs"
               : "eight workers time-sliced on one CPU, fair shares; one CPU");
}
