/*
 * tutor-10-flags-4cpu -- lesson 10, four CPUs (see ../README.md).
 *
 * Part A, phases started by flags: four `generate` threads each build 18
 * samples and raise their own bit of an event flags object; a `sort` thread
 * waits for all four bits (mode all | clear), merges and sorts, then raises
 * a thread flag of the `max` thread, which computes the maximum and the
 * checksum. `sort` and `max` run above the generators, so without the flags
 * they would run first: every phase must start only after its inputs.
 *
 * Part B, the semantics: any vs all, the auto-clear, timed_wait; one raise
 * and two waiters -- with mode::clear only one takes it, without it both.
 *
 * Part C, from an interrupt: the second timer's ISR raises a thread flag 20
 * times, every 2 ms; the thread takes every one, each within a bound.
 *
 * With four CPUs the phases run on different cores: the generators on cores
 * 1, 2, 3 and 0, `sort` on core 2, `max` on core 3; the two waiters of part B
 * on cores 1 and 2; the ISR on core 0 and its waiter on core 2. A flag raised
 * on one core starts a phase on another.
 *
 * Part D (µOS++ 8.1): two flags with one deadline: event_flags::wait_until (); and
 * this_thread::flags_wait_until ().
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("10 flags");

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
  return r == result::ok ? "ok" : r == EWOULDBLOCK ? "EWOULDBLOCK" : r == ETIMEDOUT ? "ETIMEDOUT" : "other";
}

// The order of events: every phase records when it started and ended.
static volatile std::uint32_t g_seq = 0;

static std::uint32_t
next_seq (void)
{
  return __atomic_add_fetch (&g_seq, 1, __ATOMIC_RELAXED);
}

// ---- Part A: generate -> sort -> max, started by flags ---------------------

static constexpr unsigned n_gen = 4;
static constexpr unsigned per_gen = 18;
static constexpr unsigned n_samples = n_gen * per_gen;

static sample g_data[n_gen][per_gen]; // the data segment
static sample_list g_lists[n_gen];    // one per generator
static sample_list g_sorted;

static event_flags g_phases{ "phases" };
static constexpr flags::mask_t all_generated = (1u << n_gen) - 1u;

static std::uint32_t g_gen_end[n_gen];
static std::uint32_t g_sort_start, g_sort_end, g_max_start, g_max_end;
static flags::mask_t g_sort_got = 0;
static unsigned g_gen_core[n_gen], g_sort_core, g_max_core;

static const sample* g_max = nullptr;
static std::uint32_t g_checksum = 0;

static thread* g_max_thread = nullptr;

static void*
generator (void* arg)
{
  const unsigned w = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  g_gen_core[w] = port_cpu_id ();
  for (unsigned i = 0; i < per_gen; ++i)
    {
      const std::uint32_t id = w * per_gen + i;
      g_data[w][i].init (id, generate (seed, id), region::data);
      g_lists[w].push (&g_data[w][i]);
    }
  g_gen_end[w] = next_seq ();
  g_phases.raise (1u << w); // this input is ready
  return nullptr;
}

static void*
sorter (void*)
{
  g_sort_core = port_cpu_id ();
  // All four inputs, and consume them (clear), whatever order they come in.
  g_phases.wait (all_generated, &g_sort_got, flags::mode::all | flags::mode::clear);
  g_sort_start = next_seq ();
  for (auto& l : g_lists)
    while (l.head != nullptr)
      {
        sample* s = l.head;
        l.unlink (s);
        g_sorted.push (s);
      }
  sort_list (g_sorted);
  g_sort_end = next_seq ();
  g_max_thread->flags_raise (1u); // the next phase's input is ready
  return nullptr;
}

static void*
maxer (void*)
{
  g_max_core = port_cpu_id ();
  this_thread::flags_wait (1u); // all | clear by default
  g_max_start = next_seq ();
  g_max = max_of (g_sorted);
  g_checksum = checksum (g_sorted);
  g_max_end = next_seq ();
  return nullptr;
}

// ---- Part B: two waiters on one bit ---------------------------------------------

static constexpr flags::mask_t bit_b = 0x8u;
static volatile unsigned g_b_taken = 0;
static flags::mode_t g_b_mode = flags::mode::all; // set by b_run()

static void*
b_waiter (void* arg)
{
  event_flags* ef = static_cast<event_flags*> (arg);
  if (ef->wait (bit_b, nullptr, g_b_mode) == result::ok)
    g_b_taken = g_b_taken + 1;
  return nullptr;
}

// Two waiters for bit_b in `mode`; one raise; how many took it.
static unsigned
b_run (event_flags& ef, flags::mode_t mode, int core0, int core1, unsigned* second)
{
  g_b_mode = mode;
  g_b_taken = 0;
  thread* t0 = spawn ("bw0", b_waiter, &ef, thread::priority::above_normal, core0);
  thread* t1 = spawn ("bw1", b_waiter, &ef, thread::priority::above_normal, core1);
  sysclock.sleep_for (5); // both waiting
  ef.raise (bit_b);
  sysclock.sleep_for (5);
  const unsigned first = g_b_taken;
  if (first < 2)
    {
      ef.raise (bit_b); // the other one
      sysclock.sleep_for (5);
    }
  *second = g_b_taken;
  t0->join ();
  t1->join ();
  delete t0;
  delete t1;
  return first;
}

// ---- Part C: a thread flag raised from an interrupt ---------------------------

static constexpr unsigned n_irq = 20;
static constexpr std::uint32_t irq_period_us = 2000;

static thread* g_irq_thread = nullptr;
static volatile unsigned g_irq_raised = 0;
static volatile std::uint32_t g_irq_us = 0;
static volatile unsigned g_irq_taken = 0;
static std::uint32_t g_irq_lat_max = 0;
static volatile unsigned g_irq_waiter_core = 99;

static void
on_irq (void*)
{
  // A flag is one bit, not a count: raised again before it is taken, the two
  // are one. So the next is raised only when the last was taken.
  if (g_irq_raised < n_irq && g_irq_raised == g_irq_taken && g_irq_thread != nullptr)
    {
      g_irq_us = second_timer::now_us ();
      g_irq_raised = g_irq_raised + 1;
      g_irq_thread->flags_raise (1u); // allowed in an ISR
    }
}

static void*
irq_waiter (void*)
{
  g_irq_waiter_core = port_cpu_id ();
  for (unsigned i = 0; i < n_irq; ++i)
    {
      this_thread::flags_wait (1u);
      const std::uint32_t lat = second_timer::now_us () - g_irq_us;
      g_irq_lat_max = lat > g_irq_lat_max ? lat : g_irq_lat_max;
      g_irq_taken = g_irq_taken + 1; // last: the ISR may raise the next
    }
  return nullptr;
}

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr clock::duration_t late_max = on_hardware ? 1 : 10;

// ---- Part D: one deadline for two waits -----------------------------------------

static void*
raise_late (void* arg)
{
  sysclock.sleep_for (10);
  static_cast<event_flags*> (arg)->raise (0x1u);
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 10, four CPUs: event flags (any/all, auto-clear) and thread flags.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();
  const std::uint32_t lat_bound_us = on_hardware ? 1000 : 20000;

  // ---- Part A.
  console ("\n-- part A: %u generators (cores 1, 2, 3, 0) -> sort (core 2) -> max (core 3), each phase started by "
           "flags\n",
           n_gen);
  {
    // `max` and `sort` first, and above the generators: only the flags hold
    // them back.
    g_max_thread = spawn ("max", maxer, nullptr, thread::priority::high, 3);
    thread* ts = spawn ("sort", sorter, nullptr, thread::priority::above_normal, 2);
    static const int gen_core[n_gen] = { 1, 2, 3, 0 };
    thread* tg[n_gen];
    for (unsigned w = 0; w < n_gen; ++w)
      tg[w] = spawn ("generate", generator, reinterpret_cast<void*> (static_cast<std::uintptr_t> (w)),
                     thread::priority::normal, gen_core[w]);
    for (auto* t : tg)
      {
        t->join ();
        delete t;
      }
    ts->join ();
    g_max_thread->join ();
    delete ts;
    delete g_max_thread;
  }
  std::uint32_t last_gen = 0;
  for (auto e : g_gen_end)
    last_gen = e > last_gen ? e : last_gen;
  const expected e = reference (seed, 0, n_samples);
  console ("  order: generators ended at %lu %lu %lu %lu; sort %lu..%lu (flags 0x%lx); max %lu..%lu\n",
           static_cast<unsigned long> (g_gen_end[0]), static_cast<unsigned long> (g_gen_end[1]),
           static_cast<unsigned long> (g_gen_end[2]), static_cast<unsigned long> (g_gen_end[3]),
           static_cast<unsigned long> (g_sort_start), static_cast<unsigned long> (g_sort_end),
           static_cast<unsigned long> (g_sort_got), static_cast<unsigned long> (g_max_start),
           static_cast<unsigned long> (g_max_end));
  console ("  %u samples sorted, max %ld (#%lu), checksum %08lx\n", static_cast<unsigned> (g_sorted.count ()),
           static_cast<long> (g_max != nullptr ? g_max->value : -1),
           static_cast<unsigned long> (g_max != nullptr ? g_max->id : 0), static_cast<unsigned long> (g_checksum));
  check (g_sort_start > last_gen && g_sort_got == all_generated,
         "sort started after all %u generators had raised their bit", n_gen);
  check (g_max_start > g_sort_end, "max started after sort had raised its thread flag");
  check (g_gen_core[0] == 1 && g_gen_core[1] == 2 && g_gen_core[2] == 3 && g_gen_core[3] == 0 && g_sort_core == 2
             && g_max_core == 3,
         "the generators on cores 1, 2, 3, 0, sort on core 2, max on core 3");
  check (g_sorted.count () == n_samples && g_checksum == e.sorted_checksum && g_max != nullptr
             && g_max->value == e.max_value && g_max->id == e.max_id,
         "%u samples sorted; checksum and max equal the reference", n_samples);

  // ---- Part B.
  console ("\n-- part B: any and all, the auto-clear, timed_wait, one raise and two waiters\n");
  {
    event_flags ef{ "b" };
    ef.raise (0x1u);
    flags::mask_t got = 0;
    const result_t r_all = ef.try_wait (0x3u, &got, flags::mode::all);
    const result_t r_any = ef.try_wait (0x3u, &got, flags::mode::any);
    const flags::mask_t got_any = got;
    const flags::mask_t kept = ef.get (0x3u, 0); // read, do not clear
    const result_t r_clr = ef.try_wait (0x1u, nullptr, flags::mode::any | flags::mode::clear);
    const flags::mask_t after = ef.get (0x3u, 0);
    console ("  0x1 raised: try_wait(0x3, all) %s; try_wait(0x3, any) %s, got 0x%lx, still set 0x%lx; with clear %s, "
             "then 0x%lx\n",
             name_of (r_all), name_of (r_any), static_cast<unsigned long> (got_any),
             static_cast<unsigned long> (kept), name_of (r_clr), static_cast<unsigned long> (after));
    check (r_all == EWOULDBLOCK && r_any == result::ok && got_any == 0x1u,
           "all waits for every bit, any for one of them");
    check (kept == 0x1u && r_clr == result::ok && after == 0u, "without clear the flags stay; with clear they are taken");

    const clock::timestamp_t t0 = sysclock.now ();
    const result_t tw = ef.timed_wait (0x4u, 10);
    const clock::timestamp_t waited = sysclock.now () - t0;
    console ("  timed_wait(0x4, 10): %s after %lu ticks\n", name_of (tw), static_cast<unsigned long> (waited));
    check (tw == ETIMEDOUT && waited >= 10 && waited <= 10 + late_max, "timed_wait: ETIMEDOUT after 10 ticks");

    unsigned c_second = 0, k_second = 0;
    const unsigned c_first = b_run (ef, flags::mode::all | flags::mode::clear, 1, 2, &c_second);
    const flags::mask_t c_left = ef.get (bit_b, 0);
    event_flags ek{ "keep" };
    const unsigned k_first = b_run (ek, flags::mode::all, 1, 2, &k_second);
    const flags::mask_t k_left = ek.get (bit_b, 0);
    console ("  two waiters, one raise: with clear %u took it (%u after a second raise, 0x%lx left); without clear "
             "%u (0x%lx left)\n",
             c_first, c_second, static_cast<unsigned long> (c_left), k_first, static_cast<unsigned long> (k_left));
    check (c_first == 1 && c_second == 2 && c_left == 0u, "with clear one raise wakes one taker: the flag is consumed");
    check (k_first == 2 && k_left == bit_b, "without clear one raise wakes both, and the flag stays set");

    const result_t own = this_thread::flags_try_wait (1u);
    console ("  thread flags are per thread: main's own try_wait(1) %s\n", name_of (own));
    check (own == EWOULDBLOCK, "a thread flag raised for another thread is not seen by main");
  }

  // ---- Part C.
  console ("\n-- part C: the second timer's ISR raises a thread flag %u times, every %lu us, ISR on core 0, waiter on "
           "core 2\n",
           n_irq,
           static_cast<unsigned long> (irq_period_us));
  {
    g_irq_thread = spawn ("waiter", irq_waiter, nullptr, thread::priority::high, 2);
    second_timer::start (irq_period_us, on_irq, nullptr); // on this core, core 0
    g_irq_thread->join ();
    second_timer::stop ();
    delete g_irq_thread;
    g_irq_thread = nullptr;
  }
  console ("  raised %u, taken %u; ISR on core mask %lx, waiter on core %u; ISR -> waiter max %lu us\n", g_irq_raised,
           g_irq_taken, static_cast<unsigned long> (second_timer::cpus_seen ()), g_irq_waiter_core,
           static_cast<unsigned long> (g_irq_lat_max));
  check (g_irq_taken == n_irq && g_irq_raised == n_irq, "every flag raised by the ISR taken (%u)", n_irq);
  check (g_irq_lat_max <= lat_bound_us, "each within %lu us of its interrupt", static_cast<unsigned long> (lat_bound_us));
  check (second_timer::cpus_seen () == 1u && g_irq_waiter_core == 2,
         "the ISR on core 0, the waiter woken on core 2 (cross-core)");

  // ---- Part D: wait_until () (µOS++ 8.1).
  console ("\n-- part D: two flags wanted within 30 ticks; one comes after 10, the other never\n");
  {
    event_flags ed{ "deadline" };
    const clock::timestamp_t t0 = sysclock.now ();
    const clock::timestamp_t deadline = t0 + 30;
    thread* t = spawn ("late", raise_late, &ed, thread::priority::above_normal, 1);
    const result_t r1 = ed.wait_until (0x1u, deadline);
    const clock::timestamp_t at1 = sysclock.now () - t0;
    const result_t r2 = ed.wait_until (0x2u, deadline); // what is left of the 30
    const clock::timestamp_t at2 = sysclock.now () - t0;
    t->join ();
    delete t;
    console ("  0x1: %s after %lu ticks; 0x2: %s after %lu ticks in all\n", name_of (r1),
             static_cast<unsigned long> (at1), name_of (r2), static_cast<unsigned long> (at2));
    check (r1 == result::ok && at1 < 30, "the first flag came within the deadline");
    check (r2 == ETIMEDOUT && at2 >= 30 && at2 - 30 <= late_max, "both waits end by the one deadline");

    const clock::timestamp_t t1 = sysclock.now ();
    const result_t r3 = this_thread::flags_wait_until (0x4u, t1 + 10);
    const clock::timestamp_t at3 = sysclock.now () - t1;
    console ("  a thread flag: flags_wait_until (now + 10) %s after %lu ticks\n", name_of (r3),
             static_cast<unsigned long> (at3));
    check (r3 == ETIMEDOUT && at3 >= 10 && at3 - 10 <= late_max, "thread flags: flags_wait_until the same");
  }

  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));
  finish ("generate -> sort -> max in order across cores, started by flags; any/all, clear, timed_wait; ISR flags "
          "taken across cores; four CPUs");
}
