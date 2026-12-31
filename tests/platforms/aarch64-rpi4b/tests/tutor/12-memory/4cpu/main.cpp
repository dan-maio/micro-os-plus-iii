/*
 * tutor-12-memory-4cpu -- lesson 12, four CPUs (see ../README.md).
 *
 * Part A, samples from a pool instead of `new`: four workers, 20 rounds
 * each; every round takes 4 samples from a memory_pool of 13 blocks (a yield
 * after each, so the workers interleave and the pool runs dry), fills,
 * checks and frees them. 13 = 4 x (4 - 1) + 1, the least that cannot
 * deadlock while each worker holds its blocks and waits for the next. A worker that finds the pool empty blocks in
 * alloc() until another frees a block. The pool must never overflow, every
 * block must lie in the pool, and it must end with nothing in use.
 *
 * Part B, memory resources and their statistics, each over a static arena:
 * first_fit_top (a hole after freeing the middle block, coalesced back into
 * one chunk at the end), lifo (freeing in reverse order never fragments),
 * block_pool (the 9th of 8 blocks is refused), an out-of-memory handler
 * that frees a reserve so the allocation succeeds, and an empty
 * memory_pool's try_alloc and timed_alloc. Every resource back to zero.
 *
 * With four CPUs the four workers run on cores 0, 1, 2 and 3: the pool is
 * shared by four cores, its alloc() and free() racing in parallel.
 *
 * Part C (µOS++ 8.1): free () gives the block to the waiting thread itself; and
 * alloc_until ().
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>
#include <cmsis-plus/memory/block-pool.h>
#include <cmsis-plus/memory/first-fit-top.h>
#include <cmsis-plus/memory/lifo.h>


TUTOR_LESSON ("12 memory");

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

// ---- Part A: four workers share one pool of samples ------------------------

static constexpr unsigned n_workers = 4;
static constexpr unsigned n_rounds = 20;
static constexpr unsigned per_round = 4;
// Each worker keeps the blocks it has while it waits for the next one (hold
// and wait). With fewer than workers x (per_round - 1) + 1 blocks, all four
// could hold 3 and wait for ever: a deadlock. 13 is the least that is safe,
// and still less than the 16 asked for at once, so the pool runs dry.
static constexpr unsigned pool_blocks = n_workers * (per_round - 1) + 1;

static memory_pool_inclusive<sample, pool_blocks> g_pool{ "samples" };

static volatile unsigned g_in_use = 0;      // blocks allocated now
static volatile unsigned g_in_use_max = 0;  // the most at once
static volatile unsigned g_waits = 0;       // allocations that found the pool empty
static volatile unsigned g_outside = 0;     // blocks not inside the pool
static volatile unsigned g_bad_rounds = 0;  // rounds whose samples did not check
static volatile unsigned g_allocs = 0;
static unsigned g_core_of[n_workers];
static mutex g_count_mx{ "count" };

static bool
in_pool (const void* p)
{
  const char* lo = reinterpret_cast<const char*> (g_pool.pool ());
  const char* hi = lo + pool_blocks * g_pool.block_size ();
  const char* c = static_cast<const char*> (p);
  return c >= lo && c < hi;
}

static void
count (int delta)
{
  g_count_mx.lock ();
  g_in_use = g_in_use + delta;
  if (g_in_use > g_in_use_max)
    g_in_use_max = g_in_use;
  g_count_mx.unlock ();
}

static void*
worker (void* arg)
{
  const unsigned w = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (arg));
  g_core_of[w] = port_cpu_id ();
  for (unsigned r = 0; r < n_rounds; ++r)
    {
      sample* got[per_round];
      for (unsigned i = 0; i < per_round; ++i)
        {
          sample* s = g_pool.try_alloc ();
          if (s == nullptr)
            {
              __atomic_add_fetch (&g_waits, 1, __ATOMIC_RELAXED);
              s = g_pool.alloc (); // blocks until a block is freed
            }
          __atomic_add_fetch (&g_allocs, 1, __ATOMIC_RELAXED);
          if (!in_pool (s))
            __atomic_add_fetch (&g_outside, 1, __ATOMIC_RELAXED);
          count (+1);
          const std::uint32_t id = (w * n_rounds + r) * per_round + i;
          s->init (id, generate (seed, id), region::data);
          got[i] = s;
          this_thread::yield (); // let the others take blocks too
        }
      bool ok = true;
      for (unsigned i = 0; i < per_round; ++i)
        {
          const std::uint32_t id = (w * n_rounds + r) * per_round + i;
          if (!got[i]->valid () || got[i]->id != id || got[i]->value != generate (seed, id))
            ok = false;
        }
      if (!ok)
        __atomic_add_fetch (&g_bad_rounds, 1, __ATOMIC_RELAXED);
      this_thread::yield (); // hold all of them a moment: the next worker finds the pool dry
      for (auto* s : got)
        {
          count (-1);
          g_pool.free (s);
        }
    }
  return nullptr;
}

// ---- Part B: the out-of-memory handler ---------------------------------------

static os::memory::first_fit_top_inclusive<1024> g_oom{ "oom" };
static void* g_reserve = nullptr;
static unsigned g_oom_calls = 0;

static void
on_out_of_memory (void)
{
  ++g_oom_calls;
  if (g_reserve != nullptr)
    {
      g_oom.deallocate (g_reserve, 600); // give the reserve back; the allocation is retried
      g_reserve = nullptr;
    }
  else
    g_oom.out_of_memory_handler (nullptr); // nothing left to give: let it fail
}

static void
stats (const char* what, os::rtos::memory::memory_resource& m)
{
  console ("  %-28s allocated %4u B in %u chunks, free %4u B in %u chunks, max %4u B\n", what,
           static_cast<unsigned> (m.allocated_bytes ()), static_cast<unsigned> (m.allocated_chunks ()),
           static_cast<unsigned> (m.free_bytes ()), static_cast<unsigned> (m.free_chunks ()),
           static_cast<unsigned> (m.max_allocated_bytes ()));
}

// A deadline is met to the tick on the board; QEMU's cores are not real-time.
static constexpr clock::duration_t late_max = on_hardware ? 1 : 10;

// ---- Part C: the block handed over ----------------------------------------------

static memory_pool_inclusive<sample, 1> g_one{ "one" };
static sample* volatile g_one_got = nullptr;

static void*
one_waiter (void*)
{
  g_one_got = g_one.alloc ();
  return nullptr;
}

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 12, four CPUs: memory pools and memory resources, their statistics.\n");
  print_regions ();

  // ---- Release cores 1-3 (as in lesson 01).
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int joined_ms = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", joined_ms, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);

  const std::size_t heap0 = heap_bytes ();

  // ---- Part A.
  console ("\n-- part A: %u workers (cores 0-3) x %u rounds x %u samples from a pool of %u blocks (%u B each)\n",
           n_workers,
           n_rounds, per_round, pool_blocks, static_cast<unsigned> (g_pool.block_size ()));
  {
    thread* tw[n_workers];
    for (unsigned w = 0; w < n_workers; ++w)
      tw[w] = spawn ("worker", worker, reinterpret_cast<void*> (static_cast<std::uintptr_t> (w)),
                     thread::priority::normal, static_cast<int> (w));
    for (auto* t : tw)
      {
        t->join ();
        delete t;
      }
  }
  console ("  %u allocations, %u found the pool empty and waited; at most %u of %u in use; %u outside the pool, %u bad "
           "rounds; now %u in use (pool count %u)\n",
           g_allocs, g_waits, g_in_use_max, pool_blocks, g_outside, g_bad_rounds, g_in_use,
           static_cast<unsigned> (g_pool.count ()));
  check (g_allocs == n_workers * n_rounds * per_round && g_bad_rounds == 0,
         "%u samples allocated, filled and checked", n_workers * n_rounds * per_round);
  check (g_in_use_max <= pool_blocks && g_outside == 0, "never more than %u blocks, all inside the pool", pool_blocks);
  check (g_waits > 0, "the pool ran dry and allocations waited for a free block");
  check (g_in_use == 0 && g_pool.count () == 0 && g_pool.empty (), "the pool ends with nothing in use");
  check (g_core_of[0] == 0 && g_core_of[1] == 1 && g_core_of[2] == 2 && g_core_of[3] == 3,
         "the pool shared by four cores (workers on cores 0, 1, 2, 3)");

  // ---- Part B.
  console ("\n-- part B: memory resources over static arenas, and their statistics\n");
  {
    os::memory::first_fit_top_inclusive<2048> fft{ "fft" };
    void* a = fft.allocate (100);
    void* b = fft.allocate (200);
    void* c = fft.allocate (300);
    stats ("first_fit_top, 3 blocks:", fft);
    const std::size_t free_chunks_3 = fft.free_chunks ();
    fft.deallocate (b, 200);
    stats ("first_fit_top, middle freed:", fft);
    const std::size_t free_chunks_hole = fft.free_chunks ();
    fft.deallocate (a, 100);
    fft.deallocate (c, 300);
    stats ("first_fit_top, all freed:", fft);
    check (free_chunks_hole == free_chunks_3 + 1, "first_fit_top: freeing the middle block leaves a hole (one more free chunk)");
    check (fft.allocated_bytes () == 0 && fft.allocated_chunks () == 0 && fft.free_chunks () == 1,
           "first_fit_top: all freed, the arena is one free chunk again");

    os::memory::lifo_inclusive<2048> lf{ "lifo" };
    void* p[4];
    for (unsigned i = 0; i < 4; ++i)
      p[i] = lf.allocate (64 * (i + 1));
    stats ("lifo, 4 blocks:", lf);
    std::size_t max_free_chunks = 0;
    for (int i = 3; i >= 0; --i)
      {
        lf.deallocate (p[i], 64 * (i + 1));
        if (lf.free_chunks () > max_free_chunks)
          max_free_chunks = lf.free_chunks ();
      }
    stats ("lifo, freed in reverse:", lf);
    check (max_free_chunks == 1 && lf.allocated_bytes () == 0,
           "lifo: freed in reverse order the arena never fragments (one free chunk throughout)");

    os::memory::block_pool_typed_inclusive<sample, 8> bp{ "bp" };
    void* blk[9];
    unsigned taken = 0;
    for (auto& x : blk)
      {
        x = bp.allocate (sizeof (sample));
        if (x != nullptr)
          ++taken;
      }
    stats ("block_pool, 9 asked of 8:", bp);
    const std::size_t bp_chunks = bp.allocated_chunks ();
    for (auto* x : blk)
      if (x != nullptr)
        bp.deallocate (x, sizeof (sample));
    stats ("block_pool, all freed:", bp);
    check (taken == 8 && blk[8] == nullptr && bp_chunks == 8, "block_pool: 8 blocks given, the 9th refused (nullptr)");
    check (bp.allocated_chunks () == 0 && bp.allocated_bytes () == 0, "block_pool: all back");

    g_reserve = g_oom.allocate (600);
    g_oom.out_of_memory_handler (on_out_of_memory);
    void* big = g_oom.allocate (500); // does not fit while the reserve is held
    const unsigned calls_ok = g_oom_calls;
    void* huge = g_oom.allocate (4096); // never fits
    console ("  out of memory: 500 B with a 600 B reserve held -> %s after %u handler call; 4096 B -> %s after %u "
             "calls\n",
             big != nullptr ? "ok" : "nullptr", calls_ok, huge != nullptr ? "ok" : "nullptr", g_oom_calls);
    check (big != nullptr && calls_ok == 1, "the handler freed the reserve and the allocation succeeded");
    check (huge == nullptr, "an allocation larger than the arena fails (nullptr)");
    if (big != nullptr)
      g_oom.deallocate (big, 500);
    check (g_oom.allocated_bytes () == 0, "the handler's arena back to zero");

    memory_pool_inclusive<sample, 2> mp{ "two" };
    sample* m1 = mp.alloc ();
    sample* m2 = mp.alloc ();
    sample* m3 = mp.try_alloc ();
    const clock::timestamp_t t0 = sysclock.now ();
    sample* m4 = mp.timed_alloc (10);
    const clock::timestamp_t waited = sysclock.now () - t0;
    console ("  memory_pool of 2: two taken, try_alloc %s, timed_alloc(10) %s after %lu ticks\n",
             m3 ? "a block" : "nullptr", m4 ? "a block" : "nullptr", static_cast<unsigned long> (waited));
    check (m3 == nullptr && m4 == nullptr && waited >= 10 && waited <= 10 + late_max,
           "an empty pool: try_alloc nullptr, timed_alloc nullptr after 10 ticks");
    mp.free (m1);
    mp.free (m2);
    check (mp.count () == 0, "the small pool back to zero");
  }

  // ---- Part C: the hand-off and alloc_until () (µOS++ 8.1).
  console ("\n-- part C: free () hands the block to the waiter; alloc_until ()\n");
  {
    sample* mine = g_one.alloc ();
    // Below the main thread: it cannot run before the try_alloc on one CPU.
    thread* t = spawn ("one", one_waiter, nullptr, thread::priority::below_normal, 1);
    while (t->state () != thread::state::suspended)
      sysclock.sleep_for (1); // until it waits for the only block
    g_one.free (mine);
    sample* steal = g_one.try_alloc ();
    t->join ();
    delete t;
    console ("  free (), then try_alloc () by the same thread: %s; the waiter has %s\n",
             steal != nullptr ? "a block" : "nullptr", g_one_got == mine ? "that block" : "ANOTHER RESULT");
    check (steal == nullptr && g_one_got == mine, "the block goes to the waiting thread; nobody can take it first");

    const clock::timestamp_t t0 = sysclock.now ();
    sample* none = g_one.alloc_until (t0 + 10);
    const clock::timestamp_t at = sysclock.now () - t0;
    g_one.free (g_one_got);
    sample* late = g_one.alloc_until (t0); // the deadline is past, but there is a block
    console ("  empty: alloc_until (now + 10) %s after %lu ticks; a block free, the deadline past: %s\n",
             none != nullptr ? "a block" : "nullptr", static_cast<unsigned long> (at),
             late != nullptr ? "a block" : "nullptr");
    check (none == nullptr && at >= 10 && at - 10 <= late_max, "alloc_until: nullptr at the deadline");
    check (late == mine, "a free block is given even after the deadline");
    if (late != nullptr)
      g_one.free (late);
    check (g_one.count () == 0, "the pool of one back to zero");
  }

  check (heap_bytes () == heap0, "heap back to %u B (no `new` behind the pools)", static_cast<unsigned> (heap0));
  finish ("samples from a pool shared by four cores, never over capacity, all freed; first_fit_top, lifo, "
          "block_pool, out-of-memory handler; every resource back to zero; four CPUs");
}
