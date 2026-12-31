/*
 * tutor-09-condvar-4cpu -- lesson 09, four CPUs (see ../README.md).
 *
 * Part A, the pipeline with several consumers: a producer on core 1 passes
 * 400 samples through 8 slots to three consumers on cores 2, 3 and 0, with
 * one mutex around the ring and two condition variables, `not_full` and
 * `not_empty`, each waited on in a loop over its predicate. At the end the
 * producer sets `done` and broadcasts: every consumer must see it and
 * leave (no lost wake-up). Every sample must arrive exactly once, each
 * consumer's in increasing order, and never more than 8 be in flight.
 *
 * Part B, signal and broadcast: three waiters, on cores 1, 2 and 3, wait
 * for a token. signal()
 * with one token wakes one of them; broadcast() with two tokens wakes all
 * three, two take a token and the third finds none: it must check its
 * predicate again and wait again.
 *
 * Part C, a condition variable has no memory: a signal with nobody waiting
 * is lost (a later timed_wait times out), unlike a semaphore's post. The
 * predicate, set under the mutex before the signal, is what is remembered:
 * a waiter that comes later finds it true and does not wait at all. Every
 * wait returns with the mutex locked again by the waiter.
 *
 * Part D (µOS++ 8.1): a wait in a loop with a relative timeout starts again at every
 * wake-up; with wait_until () the whole loop has one deadline.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("09 condvar");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr std::uint32_t seed = 2026;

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

static const char*
name_of (result_t r)
{
  return r == result::ok ? "ok" : r == ETIMEDOUT ? "ETIMEDOUT" : r == EPERM ? "EPERM" : "other";
}

// ---- Part A: producer -> bounded buffer -> consumer --------------------------

static constexpr unsigned n_items = 400;
static constexpr unsigned n_slots = 8; // the bounded buffer

static sample g_items[n_items]; // the data segment

// The ring and its count, all under g_ring_mx.
static sample* g_ring[n_slots];
static unsigned g_head = 0; // next slot to fill
static unsigned g_tail = 0; // next slot to empty
static unsigned g_count = 0; // filled slots

static mutex g_ring_mx{ "ring" };
static condition_variable g_not_full{ "not_full" };
static condition_variable g_not_empty{ "not_empty" };

static constexpr unsigned n_consumers = 3;
static bool g_done = false; // under g_ring_mx

static unsigned g_max_in_flight = 0;
static unsigned g_producer_waits = 0; // times the buffer was full
static unsigned g_consumer_waits = 0; // times it was empty
static unsigned g_out_of_order = 0;   // a consumer got an id below its last
static unsigned g_got[n_consumers];
static unsigned g_core_of[n_consumers];
static sample_list g_consumed; // under g_ring_mx

static void*
producer (void*)
{
  for (unsigned i = 0; i < n_items; ++i)
    {
      sample& s = g_items[i];
      s.init (i, generate (seed, i), region::data);
      g_ring_mx.lock ();
      // The predicate, in a loop: woken does not mean "not full".
      while (g_count == n_slots)
        {
          ++g_producer_waits;
          g_not_full.wait (g_ring_mx); // unlocks, waits, locks again
        }
      g_ring[g_head] = &s;
      g_head = (g_head + 1) % n_slots;
      ++g_count;
      if (g_count > g_max_in_flight)
        g_max_in_flight = g_count;
      g_not_empty.signal ();
      g_ring_mx.unlock ();
    }
  // The end: every consumer must learn it, wherever it waits.
  g_ring_mx.lock ();
  g_done = true;
  g_not_empty.broadcast ();
  g_ring_mx.unlock ();
  return nullptr;
}

static void*
consumer (void* arg)
{
  const unsigned c = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  g_core_of[c] = port_cpu_id ();
  std::int64_t last = -1;
  g_ring_mx.lock ();
  for (;;)
    {
      while (g_count == 0 && !g_done)
        {
          ++g_consumer_waits;
          g_not_empty.wait (g_ring_mx);
        }
      if (g_count == 0)
        break; // done, and nothing left
      sample* s = g_ring[g_tail];
      g_tail = (g_tail + 1) % n_slots;
      --g_count;
      g_not_full.signal ();
      if (static_cast<std::int64_t> (s->id) <= last || !s->valid ())
        ++g_out_of_order;
      last = s->id;
      ++g_got[c];
      g_consumed.push (s);
    }
  g_ring_mx.unlock ();
  return nullptr;
}

// ---- Part B: three waiters for tokens ------------------------------------------

static constexpr unsigned n_waiters = 3;

static mutex g_tok_mx{ "tokens" };
static condition_variable g_tok_cv{ "tokens" };
static unsigned g_tokens = 0;
static bool g_tok_stop = false;
static volatile unsigned g_wakes = 0;    // returns from wait()
static volatile unsigned g_taken = 0;    // tokens taken
static volatile unsigned g_rechecks = 0; // woken, and the predicate still false
static volatile unsigned g_waiting = 0;  // in wait() now

static void*
waiter (void*)
{
  g_tok_mx.lock ();
  for (;;)
    {
      while (g_tokens == 0 && !g_tok_stop)
        {
          g_waiting = g_waiting + 1;
          g_tok_cv.wait (g_tok_mx);
          g_waiting = g_waiting - 1;
          g_wakes = g_wakes + 1;
          if (g_tokens == 0 && !g_tok_stop)
            g_rechecks = g_rechecks + 1;
        }
      if (g_tokens == 0)
        break; // stop
      --g_tokens;
      g_taken = g_taken + 1;
    }
  g_tok_mx.unlock ();
  return nullptr;
}

// Wait (sleeping) until `n` waiters are in wait().
static void
wait_waiting (unsigned n)
{
  for (unsigned i = 0; i < 1000 && g_waiting != n; ++i)
    sysclock.sleep_for (1);
}

// ---- Part C: a late waiter, and the predicate -------------------------------

static mutex g_flag_mx{ "flag" };
static condition_variable g_flag_cv{ "flag" };
static bool g_flag = false;
static unsigned g_late_waits = 0;
static bool g_late_owned = false;

static void*
late_waiter (void*)
{
  g_flag_mx.lock ();
  while (!g_flag)
    {
      ++g_late_waits;
      g_flag_cv.wait (g_flag_mx);
    }
  g_late_owned = g_flag_mx.owner () == &this_thread::thread ();
  g_flag_mx.unlock ();
  return nullptr;
}

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr clock::duration_t late_max = on_hardware ? 1 : 10;

// ---- Part D: a deadline for the whole loop --------------------------------------

static mutex g_dl_mx{ "deadline" };
static condition_variable g_dl_cv{ "deadline" };
static bool g_dl_ready = false; // the predicate: never true here

// Ten signals, one every 5 ticks, that do not make the predicate true.
static void*
nagger (void*)
{
  for (unsigned i = 0; i < 10; ++i)
    {
      sysclock.sleep_for (5);
      g_dl_mx.lock ();
      g_dl_cv.signal ();
      g_dl_mx.unlock ();
    }
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 09, four CPUs: condition variables, predicates, signal and broadcast.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();

  // ---- Part A.
  console ("\n-- part A: a producer on core 1 passes %u samples through %u slots to %u consumers on cores 2, 3 and 0: a "
           "mutex and two condition variables\n",
           n_items, n_slots, n_consumers);
  {
    static const int cores[n_consumers] = { 2, 3, 0 };
    thread* tp = spawn ("producer", producer, nullptr, thread::priority::above_normal, 1);
    thread* tc[n_consumers];
    for (unsigned c = 0; c < n_consumers; ++c)
      tc[c] = spawn ("consumer", consumer, reinterpret_cast<void*> (static_cast<std::uintptr_t> (c)),
                     thread::priority::normal, cores[c]);
    tp->join ();
    for (auto* t : tc)
      {
        t->join (); // each saw `done`: no lost wake-up
        delete t;
      }
    delete tp;
  }
  const std::size_t n_consumed = g_consumed.count ();
  sort_list (g_consumed);
  const expected e = reference (seed, 0, n_items);
  console ("  consumed %u (%u on core %u, %u on core %u, %u on core %u), out of order %u; at most %u in flight; the "
           "producer waited %u times, the consumers %u\n",
           static_cast<unsigned> (n_consumed), g_got[0], g_core_of[0], g_got[1], g_core_of[1], g_got[2], g_core_of[2],
           g_out_of_order, g_max_in_flight, g_producer_waits, g_consumer_waits);
  check (n_consumed == n_items && g_out_of_order == 0,
         "every sample consumed once (%u), each consumer's in increasing order", n_items);
  check (g_core_of[0] == 2 && g_core_of[1] == 3 && g_core_of[2] == 0,
         "all %u consumers joined after the broadcast of `done` (no lost wake-up)", n_consumers);
  check (checksum (g_consumed) == e.sorted_checksum, "the consumed samples' sorted checksum equals the reference (%08lx)",
         static_cast<unsigned long> (e.sorted_checksum));
  check (g_max_in_flight >= 1 && g_max_in_flight <= n_slots, "never more than %u in flight", n_slots);

  // ---- Part B.
  console ("\n-- part B: %u waiters on cores 1, 2 and 3 wait for a token; signal () with one, broadcast () with two\n",
           n_waiters);
  {
    thread* tw[n_waiters];
    for (unsigned i = 0; i < n_waiters; ++i)
      tw[i] = spawn ("waiter", waiter, nullptr, thread::priority::above_normal, static_cast<int> (i + 1));
    wait_waiting (n_waiters);
    const unsigned waiting0 = g_waiting;

    g_tok_mx.lock ();
    g_tokens = 1;
    g_tok_cv.signal ();
    g_tok_mx.unlock ();
    sysclock.sleep_for (5);
    const unsigned s_wakes = g_wakes, s_taken = g_taken, s_rechecks = g_rechecks;
    wait_waiting (n_waiters);

    g_tok_mx.lock ();
    g_tokens = 2;
    g_tok_cv.broadcast ();
    g_tok_mx.unlock ();
    sysclock.sleep_for (5);
    wait_waiting (n_waiters);
    const unsigned b_wakes = g_wakes - s_wakes, b_taken = g_taken - s_taken, b_rechecks = g_rechecks - s_rechecks;

    console ("  %u waiting; signal (): %u woken, %u token taken, %u re-checks; broadcast (): %u woken, %u tokens taken, "
             "%u re-checks\n",
             waiting0, s_wakes, s_taken, s_rechecks, b_wakes, b_taken, b_rechecks);
    check (waiting0 == n_waiters, "%u waiters in wait ()", n_waiters);
    check (s_wakes == 1 && s_taken == 1 && s_rechecks == 0, "signal () wakes one waiter");
    check (b_wakes == n_waiters && b_taken == 2, "broadcast () wakes all %u; two take a token", n_waiters);
    check (b_rechecks >= 1, "a waiter woken with no token left finds its predicate false and waits again");

    g_tok_mx.lock ();
    g_tok_stop = true;
    g_tok_cv.broadcast ();
    g_tok_mx.unlock ();
    for (auto* t : tw)
      {
        t->join ();
        delete t;
      }
  }

  // ---- Part C.
  console ("\n-- part C: a condition variable has no memory; the predicate has\n");
  {
    g_flag_mx.lock ();
    g_flag_cv.signal (); // nobody waits: lost
    const clock::timestamp_t t0 = sysclock.now ();
    const result_t tw = g_flag_cv.timed_wait (g_flag_mx, 10);
    const clock::timestamp_t waited = sysclock.now () - t0;
    const bool owned = g_flag_mx.owner () == &this_thread::thread ();
    g_flag_mx.unlock ();

    semaphore_binary sem{ "sem", 0 };
    sem.post (); // nobody waits: kept
    const result_t sw = sem.timed_wait (10);

    console ("  signal () with nobody waiting, then timed_wait (10): %s after %lu ticks, mutex %s; a semaphore posted "
             "first: timed_wait %s\n",
             name_of (tw), static_cast<unsigned long> (waited), owned ? "locked again" : "NOT locked",
             name_of (sw));
    check (tw == ETIMEDOUT && waited >= 10 && waited <= 10 + late_max, "a signal with nobody waiting is lost (ETIMEDOUT)");
    check (owned, "timed_wait () returns with the mutex locked again");
    check (sw == result::ok, "a semaphore's post is kept");

    g_flag_mx.lock ();
    g_flag = true; // the predicate, under the mutex
    g_flag_cv.signal ();
    g_flag_mx.unlock ();
    thread* tl = spawn ("late", late_waiter, nullptr, thread::priority::above_normal, 2);
    tl->join ();
    delete tl;
    console ("  the predicate set and signalled before the waiter came: it waited %u times, owned the mutex: %s\n",
             g_late_waits, g_late_owned ? "yes" : "no");
    check (g_late_waits == 0 && g_late_owned, "a late waiter finds the predicate true and does not wait (no lost wake-up)");
  }

  // ---- Part D: wait_until () (µOS++ 8.1).
  console ("\n-- part D: 10 signals, 5 ticks apart, and the predicate stays false: when does a 30-tick wait end?\n");
  {
    clock::timestamp_t took[2];
    unsigned wakes[2] = { 0, 0 };
    for (unsigned k = 0; k < 2; ++k)
      {
        thread* t = spawn ("nagger", nagger, nullptr, thread::priority::above_normal, 1);
        g_dl_mx.lock ();
        const clock::timestamp_t t0 = sysclock.now ();
        while (!g_dl_ready)
          {
            const result_t r = k == 0 ? g_dl_cv.timed_wait (g_dl_mx, 30) : g_dl_cv.wait_until (g_dl_mx, t0 + 30);
            if (r == ETIMEDOUT)
              break;
            ++wakes[k];
          }
        took[k] = sysclock.now () - t0;
        g_dl_mx.unlock ();
        t->join ();
        delete t;
      }
    console ("  timed_wait (30) in the loop: %lu ticks, %u wake-ups; wait_until (t0 + 30): %lu ticks, %u wake-ups\n",
             static_cast<unsigned long> (took[0]), wakes[0], static_cast<unsigned long> (took[1]), wakes[1]);
    check (took[0] >= 75 && (wakes[0] == 10 || !on_hardware), "relative: every wake-up starts the 30 ticks again");
    check (took[1] >= 30 && took[1] - 30 <= late_max && wakes[1] >= 3,
           "absolute: the loop ends at its deadline, however often it is woken");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("400 samples through 8 slots to 3 consumers on 3 cores, done broadcast to all; signal one, broadcast all, "
          "predicates; four CPUs");
}
