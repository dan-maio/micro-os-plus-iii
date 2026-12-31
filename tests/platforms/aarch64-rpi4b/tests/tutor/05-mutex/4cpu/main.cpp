/*
 * tutor-05-mutex-4cpu -- lesson 05, four CPUs (see ../README.md).
 *
 * The one-CPU lesson with the four workers pinned one per core: real
 * contention, no yield needed.
 *
 * Part A, the race: four workers push 200 samples each (ids 0 .. 799) on one
 * shared intrusive list, with no lock, at the same time on four cores. A
 * push reads the head and writes it back, with a short spin between the
 * two; the other cores push in the meantime, and the write-back throws their
 * nodes away. How many are lost depends on timing. *
 * Part B, the fix: the same pushes, each under one mutex: all 800 nodes in
 * the list, each once, and the sorted list's checksum equals the reference.
 *
 * Part C, the three types: a normal mutex's owner calling try_lock gets
 * EWOULDBLOCK (lock would deadlock); an errorcheck mutex reports EDEADLK on a
 * relock and EPERM on an extra unlock; a recursive mutex locks 5 deep, is
 * busy for another thread meanwhile, and refuses a 6th unlock with EPERM.
 *
 * Part D, waiting: a holder keeps a mutex for 50 ticks; try_lock returns
 * EWOULDBLOCK at once, timed_lock(10) ETIMEDOUT after 10 ticks, and
 * timed_lock(200) gets the mutex as soon as the holder releases it.
 *
 * Part E (µOS++ 8.1): lock_until () with one absolute deadline for several steps; and
 * mx_interruptible: by default an interrupted lock () returns EINTR, with
 * false it keeps waiting for the mutex.
 */

#include "tutor.hpp"
#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("05 mutex");

using namespace tutor;
using namespace os::rtos;

static constexpr std::uint32_t seed = 2026;
static constexpr unsigned n_workers = 4;
static constexpr unsigned per_worker = 200;
static constexpr unsigned n_total = n_workers * per_worker;

// ---- Parts A and B: four workers, one shared list ------------------------------

// The nodes, in the data segment: worker w owns g_nodes[w][], ids
// w * 200 .. w * 200 + 199, so the 800 together are ids 0 .. 799.
static sample g_nodes[n_workers][per_worker];

// The one list every worker pushes on.
static sample_list g_list;
static mutex g_list_mx{ "list" };

static bool g_protected = false; // part B: the pushes hold g_list_mx

// The window between reading the head and writing it back: with one CPU a
// yield -- another worker runs in it, as an unlucky preemption would let it;
// with four a short spin, while the other cores do the same.
static void
window (void)
{
  for (volatile unsigned i = 0; i < 200; i = i + 1)
    {
    }
}

// A push in two steps with the window between them: what `head = node`
// costs is a load and a store, and a thread that is stopped between the two
// overwrites the pushes made in the meantime.
static void
push_slow (sample* s)
{
  sample* h = g_list.head;
  window ();
  s->next = h;
  g_list.head = s;
}

static void*
worker (void* arg)
{
  const unsigned w = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  for (unsigned i = 0; i < per_worker; ++i)
    {
      const std::uint32_t id = w * per_worker + i;
      sample& s = g_nodes[w][i];
      s.init (id, generate (seed, id), region::data);
      if (g_protected)
        {
          g_list_mx.lock ();
          push_slow (&s);
          g_list_mx.unlock ();
        }
      else
        {
          push_slow (&s);
        }
    }
  return nullptr;
}

// Runs the four workers to their end and returns how many nodes are in the
// list; `once` tells whether each of the 800 is there exactly once.
static std::size_t
run_workers (bool& once)
{
  g_list.head = nullptr;
  thread* th[n_workers];
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 8 * 1024;
  for (unsigned w = 0; w < n_workers; ++w)
    {
      attr.th_cpu_affinity = 1u << w; // one worker per core
      th[w] = new thread ("w", worker, reinterpret_cast<void*> (static_cast<std::uintptr_t> (w)), attr);
    }
  for (auto* t : th)
    {
      t->join ();
      delete t;
    }
  static std::uint8_t seen[n_total];
  for (auto& b : seen)
    b = 0;
  once = true;
  std::size_t n = 0;
  for (sample* s = g_list.head; s != nullptr && n <= n_total; s = s->next)
    {
      ++n;
      if (s->id >= n_total || seen[s->id]++ != 0)
        once = false;
    }
  if (n != n_total)
    once = false;
  return n;
}

// ---- Part D: a holder keeps the mutex for 50 ticks -----------------------------

static mutex g_held_mx{ "held" };
static volatile bool g_holding = false;
static volatile clock::timestamp_t g_released_at = 0;

static void*
holder (void*)
{
  g_held_mx.lock ();
  g_holding = true;
  sysclock.sleep_for (50);
  g_released_at = sysclock.now ();
  g_holding = false;
  g_held_mx.unlock ();
  return nullptr;
}

static const char*
name_of (result_t r)
{
  switch (r)
    {
    case result::ok:
      return "ok";
    case EWOULDBLOCK:
      return "EWOULDBLOCK";
    case ETIMEDOUT:
      return "ETIMEDOUT";
    case EDEADLK:
      return "EDEADLK";
    case EPERM:
      return "EPERM";
    default:
      return "other";
    }
}

// Part C, on another thread: try_lock on a mutex the caller does not own.
static mutex_recursive* g_rec;
static volatile result_t g_other_try = result::ok;
static void*
other_try (void*)
{
  g_other_try = g_rec->try_lock ();
  if (g_other_try == result::ok)
    g_rec->unlock ();
  return nullptr;
}

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr clock::duration_t late_max = on_hardware ? 1 : 10;

// ---- Part E: absolute deadlines, and a lock () that nothing interrupts --------

struct lock_try
{
  mutex* mx;
  volatile bool done;
  volatile result_t res;
  volatile bool still_interrupted; // the thread's flag after lock () returned
};

static void*
lock_once (void* arg)
{
  lock_try* t = static_cast<lock_try*> (arg);
  t->res = t->mx->lock ();
  t->still_interrupted = this_thread::thread ().interrupted ();
  if (t->res == result::ok)
    t->mx->unlock ();
  t->done = true;
  return nullptr;
}

// A thread waits for a mutex the main thread holds, and is interrupted. True
// in `early` when its lock () returned before the mutex was released.
static result_t
interrupted_lock (bool interruptible, bool& early, bool& flag)
{
  mutex::attributes ma;
  ma.mx_interruptible = interruptible;
  mutex mx{ "intr", ma };
  lock_try t{ &mx, false, result::ok, false };
  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = 4 * 1024;
  attr.th_priority = thread::priority::above_normal;
  attr.th_cpu_affinity = 1u << 1; // another core
  mx.lock ();
  thread* th = new thread ("locker", lock_once, &t, attr);
  while (th->state () != thread::state::suspended)
    sysclock.sleep_for (1); // until it waits for the mutex
  th->interrupt ();
  sysclock.sleep_for (5);
  early = t.done;
  mx.unlock ();
  th->join ();
  delete th;
  flag = t.still_interrupted;
  return t.res;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 05, four CPUs: mutex, normal, errorcheck, recursive, try_lock, timed_lock.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  const std::size_t heap0 = heap_bytes ();

  // ---- Part A: no lock.
  console ("\n-- part A: %u workers push %u nodes each on one list, no lock\n", n_workers, per_worker);
  g_protected = false;
  bool once_a = false;
  const std::size_t n_a = run_workers (once_a);
  console ("  the list holds %u of %u nodes: %u lost\n", static_cast<unsigned> (n_a), n_total,
           static_cast<unsigned> (n_total - n_a));
  // Four cores race for real: the losses depend on timing (the spin makes
  // them very likely); a count above 800 or a node twice would be worse.
  check (n_a <= n_total, "without the lock: no more than %u nodes (lost ones are printed above)", n_total);

  // ---- Part B: the same pushes under a mutex.
  console ("\n-- part B: the same, each push under one mutex\n");
  g_protected = true;
  bool once_b = false;
  const std::size_t n_b = run_workers (once_b);
  console ("  the list holds %u of %u nodes\n", static_cast<unsigned> (n_b), n_total);
  check (n_b == n_total && once_b, "with the mutex: all %u nodes in the list, each once", n_total);
  {
    sort_list (g_list);
    const expected e = reference (seed, 0, n_total);
    check (checksum (g_list) == e.sorted_checksum, "the sorted list's checksum equals the reference (%08lx)",
           static_cast<unsigned long> (e.sorted_checksum));
  }

  // ---- Part C: the three types.
  console ("\n-- part C: normal, errorcheck, recursive\n");
  {
    mutex mx{ "normal" };
    mx.lock ();
    const result_t r = mx.try_lock (); // a lock() here would deadlock
    console ("  normal: lock, then try_lock by the owner: %s\n", name_of (r));
    check (r == EWOULDBLOCK, "normal: the owner's try_lock does not deadlock, returns EWOULDBLOCK");
    mx.unlock ();
  }
  {
    mutex::attributes attr;
    attr.mx_type = mutex::type::errorcheck;
    mutex mx{ "errorcheck", attr };
    mx.lock ();
    const result_t r1 = mx.lock ();
    const result_t r2 = mx.unlock ();
    const result_t r3 = mx.unlock ();
    console ("  errorcheck: lock, lock again: %s; unlock: %s; unlock again: %s\n", name_of (r1), name_of (r2),
             name_of (r3));
    check (r1 == EDEADLK && r2 == result::ok && r3 == EPERM,
           "errorcheck: relock EDEADLK, extra unlock EPERM");
  }
  {
    mutex_recursive mx{ "recursive" };
    g_rec = &mx;
    bool all_ok = true;
    for (unsigned i = 0; i < 5; ++i)
      if (mx.lock () != result::ok)
        all_ok = false;
    // Another thread, while this one holds it 5 deep.
    thread::attributes attr = thread::initializer;
    attr.th_stack_size_bytes = 4 * 1024;
    attr.th_cpu_affinity = 1u << 2; // another core
    thread* t = new thread ("other", other_try, nullptr, attr);
    t->join ();
    delete t;
    for (unsigned i = 0; i < 5; ++i)
      if (mx.unlock () != result::ok)
        all_ok = false;
    const result_t r6 = mx.unlock ();
    console ("  recursive: 5 locks and 5 unlocks %s; another thread's try_lock: %s; a 6th unlock: %s\n",
             all_ok ? "ok" : "BAD", name_of (g_other_try), name_of (r6));
    check (all_ok && g_other_try == EWOULDBLOCK && r6 == EPERM,
           "recursive: 5 deep, busy for another thread, the 6th unlock EPERM");
  }

  // ---- Part D: try_lock and timed_lock against a holder.
  console ("\n-- part D: a holder keeps the mutex 50 ticks, on core 1\n");
  {
    thread::attributes attr = thread::initializer;
    attr.th_stack_size_bytes = 4 * 1024;
    attr.th_priority = thread::priority::above_normal; // it takes the mutex at once
    attr.th_cpu_affinity = 1u << 1; // the holder on core 1, main on core 0
    thread* t = new thread ("holder", holder, nullptr, attr);
    while (!g_holding)
      sysclock.sleep_for (1);
    const result_t r1 = g_held_mx.try_lock ();
    clock::timestamp_t t0 = sysclock.now ();
    const result_t r2 = g_held_mx.timed_lock (10);
    const clock::timestamp_t waited2 = sysclock.now () - t0;
    t0 = sysclock.now ();
    const result_t r3 = g_held_mx.timed_lock (200);
    const clock::timestamp_t got_at = sysclock.now ();
    if (r3 == result::ok)
      g_held_mx.unlock ();
    t->join ();
    delete t;
    console ("  try_lock: %s; timed_lock(10): %s after %lu ticks; timed_lock(200): %s after %lu ticks, "
             "%lu ticks after the release\n",
             name_of (r1), name_of (r2), static_cast<unsigned long> (waited2), name_of (r3),
             static_cast<unsigned long> (got_at - t0), static_cast<unsigned long> (got_at - g_released_at));
    check (r1 == EWOULDBLOCK, "try_lock on a held mutex: EWOULDBLOCK at once");
    check (r2 == ETIMEDOUT && waited2 >= 10 && waited2 <= 10 + late_max, "timed_lock(10): ETIMEDOUT after 10 ticks");
    check (r3 == result::ok && got_at - g_released_at <= late_max,
           "timed_lock(200): the mutex as soon as the holder released it");
  }

  // ---- Part E: lock_until () and mx_interruptible (µOS++ 8.1).
  console ("\n-- part E: lock_until (), and a mutex whose lock () is not interruptible\n");
  {
    thread::attributes attr = thread::initializer;
    attr.th_stack_size_bytes = 4 * 1024;
    attr.th_priority = thread::priority::above_normal;
    attr.th_cpu_affinity = 1u << 1; // another core
    thread* t = new thread ("holder", holder, nullptr, attr);
    while (!g_holding)
      sysclock.sleep_for (1);
    // One deadline for two steps: the first uses part of the time.
    const clock::timestamp_t deadline = sysclock.now () + 20;
    sysclock.sleep_for (8);
    const result_t r1 = g_held_mx.lock_until (deadline);
    const clock::timestamp_t at = sysclock.now ();
    const result_t r2 = g_held_mx.lock_until (deadline); // already passed
    const clock::timestamp_t at2 = sysclock.now ();
    t->join ();
    delete t;
    const result_t r3 = g_held_mx.lock_until (deadline); // passed, but the mutex is free
    if (r3 == result::ok)
      g_held_mx.unlock ();
    console ("  held: lock_until (deadline) %s, %lu ticks after the deadline; again: %s after %lu ticks; "
             "free, the deadline long past: %s\n",
             name_of (r1), static_cast<unsigned long> (at - deadline), name_of (r2),
             static_cast<unsigned long> (at2 - at), name_of (r3));
    check (r1 == ETIMEDOUT && at >= deadline && at - deadline <= late_max,
           "lock_until: ETIMEDOUT at the deadline, whatever was spent before it");
    check (r2 == ETIMEDOUT && at2 - at <= late_max, "a deadline already past: ETIMEDOUT without waiting");
    check (r3 == result::ok, "a free mutex is locked even after the deadline");
  }
  {
    bool early_y = false, early_n = false, flag_y = false, flag_n = false;
    const result_t ry = interrupted_lock (true, early_y, flag_y);
    const result_t rn = interrupted_lock (false, early_n, flag_n);
    console ("  interrupted while waiting: by default lock () %s; with mx_interruptible false %s, %s\n",
             ry == EINTR ? "EINTR" : name_of (ry), name_of (rn), early_n ? "TOO EARLY" : "once released");
    check (ry == EINTR && early_y, "by default an interrupted lock () gives up: EINTR, the mutex not locked");
    check (rn == result::ok && !early_n && flag_n,
           "mx_interruptible false: lock () waits for the mutex, the interrupt still pending afterwards");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("no node lost under the mutex across 4 cores; types, try_lock and timed_lock as specified; four CPUs");
}
