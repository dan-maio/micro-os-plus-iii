/*
 * tutor-15-thread-control-4cpu -- lesson 15, four CPUs (see ../README.md).
 *
 * Part A, a thread's states and the calls that move it between them: a
 * worker pauses itself (this_thread::suspend) and is resumed five times;
 * its wait on a semaphore and then its long sleep are cut short by
 * interrupt() (EINTR; the flag stays set until cleared); waiting forever, it
 * is killed -- kill() unlinks it from the semaphore, so a later post stays.
 * A thread that never ran (ready) is killed too, and one that returned is
 * seen terminated, then joined.
 *
 * Part B, the stack: every stack is filled with a magic word when the
 * thread is created, and stack().available() counts the words never
 * written -- the high-water mark. A recursion of 0, 4, 8 and 16 frames of 256
 * bytes each shows the cost per frame; a shallow thread that is interrupted
 * many times shows that an interrupt's frame lands on the thread's own stack.
 *
 * Part C, statistics: per-thread context switches and CPU time. A `pulse`
 * thread works 2 ms and sleeps 2 ticks, 50 times: 100 ms of CPU; a lower
 * `hog` takes the rest. The CPU time of all threads adds up to the elapsed
 * time of every CPU.
 *
 * With four CPUs the worker, the pulses and the hogs run on cores 1-3, and
 * part D kills a thread while it is running on another core.
 */

#define FOUR 1

#include "tutor.hpp"

#if FOUR
#include <smp.hpp>
#include <test-smp-boot.hpp>
#endif

TUTOR_LESSON ("15 thread control");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr unsigned ncpu = FOUR ? 4 : 1;

static thread*
spawn (const char* name, thread::func_t f, void* arg, thread::priority_t prio, int core)
{
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  attr.th_priority = prio;
#if FOUR
  if (core >= 0)
    attr.th_cpu_affinity = 1u << core;
#else
  (void)core;
#endif
  return new thread (name, f, arg, attr);
}

static const char*
state_name (thread::state_t s)
{
  switch (s)
    {
    case thread::state::undefined:
      return "undefined";
    case thread::state::ready:
      return "ready";
    case thread::state::running:
      return "running";
    case thread::state::suspended:
      return "suspended";
    case thread::state::terminated:
      return "terminated";
    case thread::state::destroyed:
      return "destroyed";
    default:
      return "other";
    }
}

static const char*
result_name (result_t r)
{
  return r == result::ok ? "ok" : r == EINTR ? "EINTR" : "other";
}

// Busy for `us` microseconds, on the System Timer's clock.
static void
spin_us (std::uint32_t us)
{
  const std::uint32_t t0 = second_timer::now_us ();
  while (second_timer::now_us () - t0 < us)
    ;
}

// Wait, busy, until `cond` holds (at most 200 ms); with one CPU it already does.
template <typename F>
static bool
until (F cond)
{
  const std::uint32_t t0 = second_timer::now_us ();
  while (!cond ())
    if (second_timer::now_us () - t0 > 200000)
      return false;
  return true;
}

// ---- Part A: states, suspend/resume, interrupt, kill -------------------------

static constexpr unsigned n_pauses = 5;
static constexpr int worker_core = FOUR ? 1 : -1;

static volatile unsigned g_runs = 0;
static volatile unsigned g_phase = 0; // 1 waiting, 2 sleeping, 3 waiting forever
static volatile unsigned g_worker_core = 99;
static volatile thread::state_t g_own_state = thread::state::undefined;
static semaphore_binary g_never{ "never", 0 };
static volatile result_t g_wait_res = 0, g_sleep_res = 0;
static volatile bool g_wait_flag = false, g_wait_cleared = false, g_sleep_flag = false;
static volatile clock::duration_t g_slept = 0;

static void*
worker (void*)
{
  g_worker_core = port_cpu_id ();
  g_own_state = this_thread::thread ().state ();
  for (unsigned i = 0; i < n_pauses; ++i)
    {
      g_runs = g_runs + 1;
      this_thread::suspend (); // until someone resumes it
    }
  g_runs = g_runs + 1;

  // A wait that nobody will end with a post.
  g_phase = 1;
  g_wait_res = g_never.wait ();
  g_wait_flag = this_thread::thread ().interrupted ();
  this_thread::thread ().interrupt (false); // the flag stays set until cleared
  g_wait_cleared = !this_thread::thread ().interrupted ();

  // A sleep of 100 s.
  g_phase = 2;
  const clock::timestamp_t t0 = sysclock.now ();
  g_sleep_res = sysclock.sleep_for (100000);
  g_slept = static_cast<clock::duration_t> (sysclock.now () - t0);
  g_sleep_flag = this_thread::thread ().interrupted ();
  this_thread::thread ().interrupt (false);

  // Forever: only kill() ends it.
  g_phase = 3;
  g_never.wait ();
  g_phase = 4;
  return nullptr;
}

static volatile unsigned g_low_ran = 0;

static void*
low_body (void*)
{
  g_low_ran = 1;
  for (;;)
    ;
  return nullptr;
}

static void*
quick (void*)
{
  return reinterpret_cast<void*> (42);
}

// ---- Part B: the stack's high-water mark ------------------------------------

static constexpr unsigned frame_bytes = 256;
static constexpr unsigned n_depths = 4;
static constexpr unsigned depths[n_depths] = { 0, 4, 8, 16 };
static std::size_t g_used[n_depths], g_size[n_depths];
static std::size_t g_used_irq = 0;
static clock::timestamp_t g_tick_in[n_depths];
static volatile unsigned g_sink = 0;

static __attribute__ ((noinline)) unsigned
dig (unsigned depth)
{
  volatile std::uint8_t buf[frame_bytes];
  for (unsigned i = 0; i < frame_bytes; ++i)
    buf[i] = static_cast<std::uint8_t> (depth + i);
  if (depth == 0)
    return buf[0];
  return dig (depth - 1) + buf[frame_bytes - 1];
}

static std::size_t
used_of (thread& th)
{
  return th.stack ().size () - th.stack ().available ();
}

static void*
digger (void* arg)
{
  const unsigned k = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  // No interrupt in here: its frame would land on the thread's stack too.
  interrupts::critical_section ics;
  g_tick_in[k] = sysclock.now ();
  g_sink = g_sink + dig (depths[k]);
  g_size[k] = this_thread::thread ().stack ().size ();
  g_used[k] = used_of (this_thread::thread ());
  return nullptr;
}

// Shallow, but interrupted by the tick 20 times.
static void*
shallow (void*)
{
  g_sink = g_sink + dig (0);
  spin_us (20000);
  g_used_irq = used_of (this_thread::thread ());
  return nullptr;
}

// ---- Part C: statistics -------------------------------------------------------

static constexpr unsigned n_pulse = 50;
static constexpr std::uint32_t pulse_work_us = 2000;
static constexpr unsigned n_pairs = FOUR ? 3 : 1; // on cores 1-3

static volatile bool g_hog_stop = false;
static semaphore_counting g_pulse_done{ "done", n_pairs, 0 };

static void*
pulse (void*)
{
  for (unsigned i = 0; i < n_pulse; ++i)
    {
      spin_us (pulse_work_us);
      sysclock.sleep_for (2);
    }
  g_pulse_done.post ();
  return nullptr;
}

static void*
hog (void*)
{
  while (!g_hog_stop)
    ;
  return nullptr;
}

static std::uint64_t
us_of (std::uint64_t cycles)
{
  return cycles * 1000000ull / hrclock.input_clock_frequency_hz ();
}

#if FOUR
// ---- Part D: kill a thread running on another core ---------------------------

static volatile std::uint32_t g_spins = 0;
static volatile unsigned g_spin_core = 99;

static void*
spinner (void*)
{
  g_spin_core = port_cpu_id ();
  for (;;)
    g_spins = g_spins + 1;
  return nullptr;
}
#endif

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 15, %s: a thread's states, suspend/resume, interrupt, kill; its stack; its statistics.\n",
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

  // ---- Part A.
  console ("\n-- part A: a worker (above_normal%s) paused and resumed %u times, interrupted twice, killed\n",
           FOUR ? ", on core 1" : "", n_pauses);
  {
    thread* w = spawn ("worker", worker, nullptr, thread::priority::above_normal, worker_core);
    unsigned seen_suspended = 0;
    for (unsigned i = 1; i <= n_pauses; ++i)
      {
        if (until ([&] { return g_runs == i && w->state () == thread::state::suspended; }))
          ++seen_suspended;
        w->resume ();
      }
    until ([&] { return g_phase == 1 && w->state () == thread::state::suspended; });
    console ("  the worker saw itself %s (core %u); it paused %u times, each time %s until resumed\n",
             state_name (g_own_state), g_worker_core, g_runs - 1,
             seen_suspended == n_pauses ? "suspended" : "NOT suspended");
    check (g_own_state == thread::state::running, "a thread sees itself running");
    check (seen_suspended == n_pauses && g_runs == n_pauses + 1,
           "suspended after each pause, it ran again only when resumed (%u times)", n_pauses);
#if FOUR
    check (g_worker_core == 1, "the worker ran on core 1");
#endif

    const thread::state_t st_wait = w->state ();
    w->interrupt ();
    until ([&] { return g_phase == 2 && w->state () == thread::state::suspended; });
    sysclock.sleep_for (5);
    w->interrupt ();
    until ([&] { return g_phase == 3 && w->state () == thread::state::suspended; });
    console ("  waiting (%s): interrupt() -> %s, flag %s, cleared %s; sleeping 100 s: interrupt() after 5 ticks -> "
             "%s after %lu ticks\n",
             state_name (st_wait), result_name (g_wait_res), g_wait_flag ? "set" : "clear",
             g_wait_cleared ? "yes" : "no", result_name (g_sleep_res), static_cast<unsigned long> (g_slept));
    check (st_wait == thread::state::suspended && g_wait_res == EINTR && g_wait_flag && g_wait_cleared,
           "a wait interrupted returns EINTR; the flag stays set until cleared");
    check (g_sleep_res == EINTR && g_sleep_flag && g_slept >= 5 && g_slept < 50,
           "a sleep interrupted returns EINTR at once");

    const result_t kr = w->kill ();
    const thread::state_t st_killed = w->state ();
    g_never.post ();
    const bool post_stays = g_never.value () == 1;
    console ("  waiting forever: kill() -> %s, state %s; a post then stays (value %u), phase %u\n", result_name (kr),
             state_name (st_killed), static_cast<unsigned> (g_never.value ()), g_phase);
    check (kr == result::ok && st_killed == thread::state::destroyed && post_stays && g_phase == 3,
           "a waiting thread killed: destroyed, and no longer on the semaphore's list");
    (void)g_never.try_wait ();
    delete w;

    // Ready, never run: below main on main's core.
    thread* lo = spawn ("low", low_body, nullptr, thread::priority::below_normal, 0);
    const thread::state_t st_ready = lo->state ();
    const result_t kr_lo = lo->kill ();
    console ("  a lower thread just created: %s; kill() -> %s, state %s, ran %u\n", state_name (st_ready),
             result_name (kr_lo), state_name (lo->state ()), g_low_ran);
    check (st_ready == thread::state::ready && kr_lo == result::ok && lo->state () == thread::state::destroyed
               && g_low_ran == 0,
           "a ready thread killed before it ran");
    delete lo;

    // Returned, not yet joined.
    thread* q = spawn ("quick", quick, nullptr, thread::priority::high, 0);
    const thread::state_t st_term = q->state ();
    void* ret = nullptr;
    q->join (&ret);
    const thread::state_t st_joined = q->state ();
    console ("  a higher thread that returned: %s; joined: %s, its result %lu\n", state_name (st_term),
             state_name (st_joined), static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (ret)));
    // (Four CPUs: an idle core may reap it before it is looked at.)
    check ((st_term == thread::state::terminated || (FOUR && st_term == thread::state::destroyed))
               && st_joined == thread::state::destroyed && ret == reinterpret_cast<void*> (42),
           "a returned thread is terminated until reaped; join gives its result");
    delete q;
  }

  // ---- Part B.
  console ("\n-- part B: the stack's high-water mark: recursion of 0, 4, 8, 16 frames of %u B; interrupts\n",
           frame_bytes);
  {
    // A tick between a digger's creation and its critical section may have
    // left its frame on the digger's stack: run that depth again.
    unsigned again = 0;
    for (unsigned k = 0; k < n_depths; ++k)
      for (unsigned attempt = 0; attempt < 5; ++attempt)
        {
          const clock::timestamp_t t0 = sysclock.now ();
          thread* t = spawn ("digger", digger, reinterpret_cast<void*> (static_cast<std::uintptr_t> (k)),
                             thread::priority::high, FOUR ? static_cast<int> (1 + k % 3) : -1);
          t->join ();
          delete t;
          if (g_tick_in[k] == t0)
            break;
          ++again;
        }
    thread* s = spawn ("shallow", shallow, nullptr, thread::priority::high, FOUR ? 1 : -1);
    s->join ();
    delete s;
    const std::size_t per1 = (g_used[2] - g_used[1]) / 4;
    const std::size_t per2 = (g_used[3] - g_used[2]) / 8;
    console ("  of %u B: depth 0 used %u B (the frame the thread started from), depth 4 %u B, 8 %u B, 16 %u B -> %u "
             "and %u B per frame; shallow but interrupted: %u B (+%u B); %u run(s) again after a tick\n",
             static_cast<unsigned> (g_size[0]), static_cast<unsigned> (g_used[0]),
             static_cast<unsigned> (g_used[1]), static_cast<unsigned> (g_used[2]), static_cast<unsigned> (g_used[3]),
             static_cast<unsigned> (per1), static_cast<unsigned> (per2), static_cast<unsigned> (g_used_irq),
             static_cast<unsigned> (g_used_irq - g_used[0]), again);
    thread& me = this_thread::thread ();
    console ("  the main thread: %u B of %u B used\n", static_cast<unsigned> (used_of (me)),
             static_cast<unsigned> (me.stack ().size ()));
    check (g_used[0] < g_used[1] && g_used[1] < g_used[2] && g_used[2] < g_used[3] && g_used[3] < g_size[3],
           "the high-water mark grows with the depth, within the stack");
    check (per1 >= frame_bytes && per1 <= frame_bytes + 64 && per2 == per1,
           "each frame costs its %u B array plus a few words, the same at every depth", frame_bytes);
    check (g_used_irq > g_used[0] + 200, "an interrupt's frame lands on the interrupted thread's stack");
  }

  // ---- Part C.
  console ("\n-- part C: statistics: %u pulse%s (%u x %lu us of work, 2-tick sleeps) above %u hog%s%s\n", n_pairs,
           n_pairs > 1 ? "s" : "", n_pulse, static_cast<unsigned long> (pulse_work_us), n_pairs,
           n_pairs > 1 ? "s" : "", FOUR ? ", one of each on cores 1, 2, 3" : "");
  {
    thread* hogs[n_pairs];
    thread* pulses[n_pairs];
    const std::uint64_t tot0 = scheduler::statistics::cpu_cycles ();
    const std::uint64_t t0 = hrclock.now ();
    for (unsigned i = 0; i < n_pairs; ++i)
      {
        hogs[i] = spawn ("hog", hog, nullptr, thread::priority::below_normal, FOUR ? static_cast<int> (1 + i) : -1);
        pulses[i]
            = spawn ("pulse", pulse, nullptr, thread::priority::above_normal, FOUR ? static_cast<int> (1 + i) : -1);
      }
    // Not join (): a terminated thread is destroyed -- and its joiner woken --
    // by the idle thread, which the hog below keeps from running.
    for (unsigned i = 0; i < n_pairs; ++i)
      g_pulse_done.wait ();
    const std::uint64_t t1 = hrclock.now ();
    const std::uint64_t tot1 = scheduler::statistics::cpu_cycles ();
    std::uint64_t hog_us[n_pairs];
    for (unsigned i = 0; i < n_pairs; ++i)
      hog_us[i] = us_of (hogs[i]->statistics ().cpu_cycles ());
    g_hog_stop = true;
    for (unsigned i = 0; i < n_pairs; ++i)
      {
        hogs[i]->join ();
        pulses[i]->join ();
      }

    const std::uint64_t elapsed_us = us_of (t1 - t0);
    const std::uint64_t total_us = us_of (tot1 - tot0);
    const std::uint32_t lo_us = n_pulse * pulse_work_us;
    const std::uint32_t hi_us = lo_us + (on_hardware ? lo_us / 10 : lo_us / 2);
    bool pulses_ok = true, hogs_ok = true;
    for (unsigned i = 0; i < n_pairs; ++i)
      {
        const std::uint64_t p_us = us_of (pulses[i]->statistics ().cpu_cycles ());
        const unsigned p_sw = static_cast<unsigned> (pulses[i]->statistics ().context_switches ());
        console ("  pulse %u: %llu us of CPU, scheduled %u times; hog %u: %llu us\n", i,
                 static_cast<unsigned long long> (p_us), p_sw, i, static_cast<unsigned long long> (hog_us[i]));
        pulses_ok = pulses_ok && p_us >= lo_us * 95ull / 100 && p_us <= hi_us && p_sw >= n_pulse;
        // The hog had the rest of its core, but for the pulse's ticks.
        hogs_ok = hogs_ok && hog_us[i] + p_us >= elapsed_us * 90 / 100;
      }
    console ("  elapsed %llu us; all threads' CPU time %llu us = %llu.%02llu x elapsed\n",
             static_cast<unsigned long long> (elapsed_us), static_cast<unsigned long long> (total_us),
             static_cast<unsigned long long> (total_us / elapsed_us),
             static_cast<unsigned long long> (total_us * 100 / elapsed_us % 100));
    check (pulses_ok, "each pulse used about %lu us of CPU and was scheduled at least %u times",
           static_cast<unsigned long> (lo_us), n_pulse);
    check (hogs_ok, "each hog had the rest of its core");
    check (total_us * 100 >= elapsed_us * ncpu * 97 && total_us * 100 <= elapsed_us * ncpu * 103,
           "the CPU time of all threads adds up to %u x the elapsed time", ncpu);
    for (unsigned i = 0; i < n_pairs; ++i)
      {
        delete hogs[i];
        delete pulses[i];
      }
  }

#if FOUR
  // ---- Part D.
  console ("\n-- part D: kill a thread while it runs on core 2\n");
  {
    thread* sp = spawn ("spinner", spinner, nullptr, thread::priority::normal, 2);
    until ([&] { return g_spins > 1000; });
    const thread::state_t st = sp->state ();
    const std::uint32_t t0 = second_timer::now_us ();
    const result_t kr = sp->kill ();
    const std::uint32_t dt = second_timer::now_us () - t0;
    const std::uint32_t s1 = g_spins;
    spin_us (2000);
    const std::uint32_t s2 = g_spins;
    console ("  spinner on core %u: %s; kill() -> %s in %lu us, state %s; it spun %lu more times after\n",
             g_spin_core, state_name (st), result_name (kr), static_cast<unsigned long> (dt),
             state_name (sp->state ()), static_cast<unsigned long> (s2 - s1));
    check (st == thread::state::running && g_spin_core == 2, "the spinner was running on core 2");
    check (kr == result::ok && sp->state () == thread::state::destroyed && s2 == s1,
           "killed while running on another core: it stopped there, at once");
    delete sp;
  }
#endif

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
#if FOUR
  finish ("states, suspend/resume, interrupt and kill across cores; stack high-water marks; CPU time adding up "
          "over four CPUs; a running thread killed; four CPUs");
#else
  finish ("states, suspend/resume, interrupt and kill; stack high-water marks; CPU time adding up; one CPU");
#endif
}
