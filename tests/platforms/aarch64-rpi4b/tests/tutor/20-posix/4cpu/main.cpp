/*
 * tutor-20-posix-4cpu -- lesson 20, four CPUs (see ../README.md).
 *
 * The one-CPU lesson with the four workers of part A pinned one per core.
 * POSIX has no portable name for that: each worker pins itself with the
 * native API.
 *
 * The course's work written once more against the POSIX names only: pthreads,
 * semaphores, condition variables and timers of <pthread.h>, <semaphore.h>
 * and <time.h>, which µOS++ 8.1 provides over its own objects (the POSIX
 * layer, OS_INCLUDE_POSIX_LAYER). The console and the checks stay the course's.
 *
 * Part A, threads and a mutex: four pthreads push 100 samples each on one
 * list under a pthread mutex, and return their count through pthread_join.
 *
 * Part B, semaphores: a bounded buffer of 8 slots with sem_wait and sem_post;
 * then sem_clockwait, whose timeout is an absolute time.
 *
 * Part C, a condition variable on CLOCK_MONOTONIC: a predicate that comes true
 * in time, and one that does not (ETIMEDOUT at the deadline).
 *
 * Part D, a timer: timer_settime with a first expiration of 5 ms and an
 * interval of 10 ms; its function runs in a thread, not in the interrupt.
 *
 * Part E, cancellation: a thread blocked in sem_wait is cancelled; its cleanup
 * handler and the destructor of its thread-specific value run.
 *
 * Part F, what is not there: the message queues return ENOSYS; and a pthread
 * is a µOS++ thread, so the native API works on it.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <mqueue.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

TUTOR_LESSON ("20 posix");

using namespace tutor;

extern "C" unsigned port_cpu_id (void);

static constexpr std::uint32_t seed = 2026;
static constexpr long ms = 1000000L; // nanoseconds

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr long late_max_ms = on_hardware ? 2 : 20;

static timespec
now_mono (void)
{
  timespec t;
  clock_gettime (CLOCK_MONOTONIC, &t);
  return t;
}

static timespec
plus_ms (timespec t, long add)
{
  t.tv_nsec += (add % 1000) * ms;
  t.tv_sec += add / 1000 + t.tv_nsec / 1000000000L;
  t.tv_nsec %= 1000000000L;
  return t;
}

static long
diff_ms (const timespec& a, const timespec& b) // a - b
{
  return static_cast<long> (a.tv_sec - b.tv_sec) * 1000 + (a.tv_nsec - b.tv_nsec) / ms;
}

// ---- A pthread of the course: 8 KiB of stack, a priority --------------------------

static int
spawn (pthread_t* th, void* (*f) (void*), void* arg, int prio)
{
  pthread_attr_t attr;
  pthread_attr_init (&attr);
  pthread_attr_setstacksize (&attr, 8 * 1024);
  // Without this the scheduling attributes are ignored and the new thread
  // gets its creator's.
  pthread_attr_setinheritsched (&attr, PTHREAD_EXPLICIT_SCHED);
  sched_param sp{};
  sp.sched_priority = prio;
  pthread_attr_setschedparam (&attr, &sp);
  const int r = pthread_create (th, &attr, f, arg);
  pthread_attr_destroy (&attr);
  return r;
}

// µOS++'s own priorities are the POSIX ones: normal is 128.
static constexpr int prio_normal = os::rtos::thread::priority::normal;
static constexpr int prio_above = os::rtos::thread::priority::above_normal;

// ---- Part A ------------------------------------------------------------------------

static constexpr unsigned n_workers = 4;
static constexpr unsigned per_worker = 100;
static constexpr unsigned n_total = n_workers * per_worker;

static sample g_nodes[n_total]; // the data segment
static sample_list g_list;
static pthread_mutex_t g_list_mx = PTHREAD_MUTEX_INITIALIZER;
static unsigned g_core_of[n_workers];

static void*
worker (void* arg)
{
  const std::uintptr_t w = reinterpret_cast<std::uintptr_t> (arg);
  // Not in POSIX: the thread's own affinity, through the native API. The yield
  // is where it moves.
  os::rtos::this_thread::thread ().cpu_affinity (1u << w);
  while (port_cpu_id () != w)
    sched_yield ();
  g_core_of[w] = port_cpu_id ();
  std::uintptr_t pushed = 0;
  for (unsigned i = 0; i < per_worker; ++i)
    {
      const std::uint32_t id = static_cast<std::uint32_t> (w) * per_worker + i;
      g_nodes[id].init (id, generate (seed, id), region::data);
      if (pthread_mutex_lock (&g_list_mx) == 0)
        {
          g_list.push (&g_nodes[id]);
          ++pushed;
          pthread_mutex_unlock (&g_list_mx);
        }
      sched_yield ();
    }
  return reinterpret_cast<void*> (pushed);
}

// ---- Part B ------------------------------------------------------------------------

static constexpr unsigned n_items = 200;
static constexpr unsigned n_slots = 8;

static sem_t g_free, g_full;
static std::uint32_t g_ring[n_slots]; // one producer, one consumer: no lock

static void*
producer (void*)
{
  for (std::uint32_t i = 0; i < n_items; ++i)
    {
      sem_wait (&g_free);
      g_ring[i % n_slots] = i;
      sem_post (&g_full);
    }
  return nullptr;
}

static void*
consumer (void*)
{
  std::uintptr_t in_order = 0;
  for (std::uint32_t i = 0; i < n_items; ++i)
    {
      sem_wait (&g_full);
      if (g_ring[i % n_slots] == i)
        ++in_order;
      sem_post (&g_free);
    }
  return reinterpret_cast<void*> (in_order);
}

// ---- Part C ------------------------------------------------------------------------

static pthread_mutex_t g_cv_mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cv;
static bool g_ready = false; // the predicate, under g_cv_mx

static void*
make_ready (void*)
{
  const timespec d{ 0, 10 * ms };
  nanosleep (&d, nullptr);
  pthread_mutex_lock (&g_cv_mx);
  g_ready = true;
  pthread_cond_signal (&g_cv);
  pthread_mutex_unlock (&g_cv_mx);
  return nullptr;
}

// Waits for the predicate until `deadline`: 0 or ETIMEDOUT.
static int
wait_ready (const timespec& deadline)
{
  int r = 0;
  pthread_mutex_lock (&g_cv_mx);
  while (!g_ready && r == 0)
    r = pthread_cond_timedwait (&g_cv, &g_cv_mx, &deadline);
  pthread_mutex_unlock (&g_cv_mx);
  return r;
}

// ---- Part D ------------------------------------------------------------------------

static constexpr unsigned n_fires = 4;
static volatile unsigned g_fires = 0;
static volatile unsigned g_fires_in_handler = 0;
static timespec g_fire_at[n_fires];

static void
on_timer (sigval v)
{
  const unsigned n = g_fires;
  if (n < n_fires)
    g_fire_at[n] = now_mono ();
  if (os::rtos::interrupts::in_handler_mode ())
    g_fires_in_handler = g_fires_in_handler + 1;
  g_fires = n + 1;
  sem_post (static_cast<sem_t*> (v.sival_ptr)); // allowed to block, too: it is a thread
}

// ---- Part E ------------------------------------------------------------------------

static sem_t g_never;
static pthread_key_t g_key;
static volatile unsigned g_cleanups = 0;
static volatile unsigned g_destructors = 0;

static void
on_cleanup (void*)
{
  g_cleanups = g_cleanups + 1;
}

static void
on_key (void*)
{
  g_destructors = g_destructors + 1;
}

static void*
blocked (void*)
{
  static int value;
  pthread_setspecific (g_key, &value);
  pthread_cleanup_push (on_cleanup, nullptr);
  sem_wait (&g_never); // a cancellation point
  pthread_cleanup_pop (0);
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)os::rtos::interrupts::uncritical_section::enter ();

  console ("Lesson 20, four CPUs: the POSIX layer: pthreads, semaphores, condition variables, timers.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  // What the layer makes once and keeps: a record of the main thread, and the
  // one thread that runs the timers' functions. Made here, so that everything
  // below must be given back.
  (void)pthread_equal (pthread_self (), pthread_self ());
  sem_t fired;
  sem_init (&fired, 0, 0);
  sigevent ev{};
  ev.sigev_notify = SIGEV_THREAD;
  ev.sigev_notify_function = on_timer;
  ev.sigev_value.sival_ptr = &fired;
  timer_t tm;
  const std::size_t before = heap_bytes ();
  const int rt = timer_create (CLOCK_MONOTONIC, &ev, &tm);
  check (rt == 0 && timer_delete (tm) == 0, "a timer created and deleted");
  pthread_mutex_lock (&g_cv_mx);
  pthread_mutex_unlock (&g_cv_mx);
  const std::size_t heap0 = heap_bytes ();
  console ("  the layer keeps %u B for the thread of its timers\n", static_cast<unsigned> (heap0 - before));

  // ---- Part A.
  console ("\n-- part A: %u pthreads push %u samples each, under a pthread mutex\n", n_workers, per_worker);
  {
    pthread_t th[n_workers];
    int created = 0;
    for (std::uintptr_t w = 0; w < n_workers; ++w)
      if (spawn (&th[w], worker, reinterpret_cast<void*> (w), prio_normal) == 0)
        ++created;
    check (created == static_cast<int> (n_workers), "pthread_create: %d threads", created);
    std::uintptr_t sum = 0;
    for (int w = 0; w < created; ++w)
      {
        void* ret = nullptr;
        pthread_join (th[w], &ret);
        sum += reinterpret_cast<std::uintptr_t> (ret);
      }
    sort_list (g_list);
    const expected e = reference (seed, 0, n_total);
    const sample* m = max_of (g_list);
    console ("  the threads returned %u pushes in all; on cores %u %u %u %u\n", static_cast<unsigned> (sum),
             g_core_of[0], g_core_of[1], g_core_of[2], g_core_of[3]);
    check (sum == n_total && g_list.count () == n_total, "all %u samples in the list", n_total);
    check (checksum (g_list) == e.sorted_checksum && m != nullptr && m->value == e.max_value && m->id == e.max_id,
           "sorted: checksum and maximum equal the reference (%08lx)", static_cast<unsigned long> (e.sorted_checksum));
    check (g_core_of[0] == 0 && g_core_of[1] == 1 && g_core_of[2] == 2 && g_core_of[3] == 3,
           "one pthread per core, pinned with the native API");

    pthread_mutexattr_t ma;
    pthread_mutexattr_init (&ma);
    pthread_mutexattr_settype (&ma, PTHREAD_MUTEX_ERRORCHECK);
    pthread_mutex_t mx;
    pthread_mutex_init (&mx, &ma);
    pthread_mutexattr_destroy (&ma);
    const int r1 = pthread_mutex_lock (&mx);
    const int r2 = pthread_mutex_lock (&mx);
    const int r3 = pthread_mutex_unlock (&mx);
    const int r4 = pthread_mutex_unlock (&mx);
    pthread_mutex_destroy (&mx);
    check (r1 == 0 && r2 == EDEADLK && r3 == 0 && r4 == EPERM,
           "errorcheck: relock EDEADLK, extra unlock EPERM (returned, not in errno)");
  }

  // ---- Part B.
  console ("\n-- part B: %u items through %u slots, sem_wait and sem_post\n", n_items, n_slots);
  {
    sem_init (&g_free, 0, n_slots);
    sem_init (&g_full, 0, 0);
    pthread_t tp, tc;
    const int c1 = spawn (&tc, consumer, nullptr, prio_normal);
    const int c2 = spawn (&tp, producer, nullptr, prio_normal);
    check (c1 == 0 && c2 == 0, "producer and consumer created");
    void* ret = nullptr;
    pthread_join (tp, nullptr);
    pthread_join (tc, &ret);
    int nfree = -1, nfull = -1;
    sem_getvalue (&g_free, &nfree);
    sem_getvalue (&g_full, &nfull);
    check (reinterpret_cast<std::uintptr_t> (ret) == n_items, "%u items, all in order", n_items);
    check (nfree == static_cast<int> (n_slots) && nfull == 0, "at the end %d free slots, %d filled", nfree, nfull);

    errno = 0;
    const int r1 = sem_trywait (&g_full);
    const int e1 = errno;
    const timespec t0 = now_mono ();
    const timespec deadline = plus_ms (t0, 20);
    errno = 0;
    const int r2 = sem_clockwait (&g_full, CLOCK_MONOTONIC, &deadline);
    const int e2 = errno;
    const long took = diff_ms (now_mono (), t0);
    console ("  empty: sem_trywait %d, errno %s; sem_clockwait (now + 20 ms) %d, errno %s after %ld ms\n", r1,
             e1 == EAGAIN ? "EAGAIN" : "other", r2, e2 == ETIMEDOUT ? "ETIMEDOUT" : "other", took);
    check (r1 == -1 && e1 == EAGAIN, "sem_trywait: -1, errno EAGAIN");
    check (r2 == -1 && e2 == ETIMEDOUT && took >= 19 && took <= 20 + late_max_ms,
           "sem_clockwait: -1, errno ETIMEDOUT at the absolute time");
    sem_destroy (&g_free);
    sem_destroy (&g_full);
  }

  // ---- Part C.
  console ("\n-- part C: a condition variable on CLOCK_MONOTONIC\n");
  {
    pthread_condattr_t ca;
    pthread_condattr_init (&ca);
    pthread_condattr_setclock (&ca, CLOCK_MONOTONIC);
    pthread_cond_init (&g_cv, &ca);
    pthread_condattr_destroy (&ca);

    pthread_t th;
    const int c = spawn (&th, make_ready, nullptr, prio_above);
    const timespec t0 = now_mono ();
    const int r1 = wait_ready (plus_ms (t0, 1000));
    const long took1 = diff_ms (now_mono (), t0);
    if (c == 0)
      pthread_join (th, nullptr);
    g_ready = false;
    const timespec t1 = now_mono ();
    const int r2 = wait_ready (plus_ms (t1, 20));
    const long took2 = diff_ms (now_mono (), t1);
    pthread_cond_destroy (&g_cv);
    console ("  made true after 10 ms: %d after %ld ms; never made true: %s after %ld ms\n", r1, took1,
             r2 == ETIMEDOUT ? "ETIMEDOUT" : "other", took2);
    check (c == 0 && r1 == 0 && took1 < 1000, "the predicate came true: no timeout");
    check (r2 == ETIMEDOUT && took2 >= 19 && took2 <= 20 + late_max_ms, "ETIMEDOUT at the absolute time");
  }

  // ---- Part D.
  console ("\n-- part D: a timer, first after 5 ms, then every 10\n");
  {
    const int r1 = timer_create (CLOCK_MONOTONIC, &ev, &tm);
    itimerspec its{};
    its.it_value.tv_nsec = 5 * ms;
    its.it_interval.tv_nsec = 10 * ms;
    const timespec t0 = now_mono ();
    const int r2 = timer_settime (tm, 0, &its, nullptr);
    for (unsigned i = 0; i < n_fires; ++i)
      sem_wait (&fired);
    const int r3 = timer_delete (tm);
    const long first = diff_ms (g_fire_at[0], t0);
    const long last = diff_ms (g_fire_at[n_fires - 1], t0);
    console ("  the function ran at +%ld +%ld +%ld +%ld ms, %u times in handler mode\n", first,
             diff_ms (g_fire_at[1], t0), diff_ms (g_fire_at[2], t0), last, g_fires_in_handler);
    check (r1 == 0 && r2 == 0 && r3 == 0, "timer_create, timer_settime, timer_delete: 0");
    check (first >= 4 && first <= 5 + late_max_ms && last >= 34 && last <= 35 + late_max_ms,
           "the first after 5 ms, the 4th after 5 + 3 x 10");
    check (g_fires_in_handler == 0, "SIGEV_THREAD: the function runs in a thread, it may block");
    sem_destroy (&fired);
  }

  // ---- Part E.
  console ("\n-- part E: pthread_cancel of a thread blocked in sem_wait\n");
  {
    sem_init (&g_never, 0, 0);
    const int k = pthread_key_create (&g_key, on_key);
    pthread_t th;
    const int c = spawn (&th, blocked, nullptr, prio_above);
    const timespec d{ 0, 5 * ms };
    nanosleep (&d, nullptr); // it blocks
    const int r = pthread_cancel (th);
    void* ret = nullptr;
    const int j = pthread_join (th, &ret);
    pthread_key_delete (g_key);
    sem_destroy (&g_never);
    console ("  joined: %s; cleanup handlers run %u, destructors %u\n",
             ret == PTHREAD_CANCELED ? "PTHREAD_CANCELED" : "other", g_cleanups, g_destructors);
    check (k == 0 && c == 0 && r == 0 && j == 0 && ret == PTHREAD_CANCELED, "cancelled at the cancellation point");
    check (g_cleanups == 1 && g_destructors == 1, "its cleanup handler and its key's destructor ran, once each");
  }

  // ---- Part F.
  console ("\n-- part F: the limits, and the native API underneath\n");
  {
    errno = 0;
    const mqd_t q = mq_open ("/tutor", O_CREAT | O_RDWR, 0600, nullptr);
    const int e = errno;
    console ("  mq_open: %d, errno %s\n", static_cast<int> (q), e == ENOSYS ? "ENOSYS" : "other");
    check (q == static_cast<mqd_t> (-1) && e == ENOSYS,
           "the POSIX message queues are not implemented (ENOSYS): use os::rtos::message_queue (lesson 11)");

    int policy = -1;
    sched_param sp{};
    const int r = pthread_getschedparam (pthread_self (), &policy, &sp);
    const int native = os::rtos::this_thread::thread ().priority_assigned ();
    console ("  the main thread, not made by the layer: POSIX priority %d, native %d\n", sp.sched_priority, native);
    check (r == 0 && sp.sched_priority == native, "one thread, two APIs: the same priority seen from both");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("pthreads, semaphores, a condition variable, a timer and a cancellation by their POSIX names; four CPUs");
}
