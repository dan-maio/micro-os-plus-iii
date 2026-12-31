/*
 * tutor-17-parallel-4cpu -- lesson 17, four CPUs (see ../README.md).
 *
 * The course's work at its full size: 4096 samples on the heap, sorted
 * (insertion sort on the list, O(n^2)) and their maximum found.
 *
 * Part A, the reference: the whole set as one list, sorted by one thread.
 *
 * Part B, the work split: four workers each link, sort and take the maximum
 * of a quarter of the set; then the main thread merges the four sorted
 * lists into one (by relinking, O(n)) and reduces the four maxima to one.
 * All four workers on one core: whatever is gained here is the algorithm's
 * (four sorts of n/4 cost a quarter of one sort of n), not the CPUs'.
 *
 * With four CPUs, part C: the same four workers, one on each core. Against
 * part B this is the speed-up of running in parallel; the merge stays
 * serial, and bounds it (Amdahl).
 *
 * Every part's sorted order, checksum and maximum must be those of the
 * independent reference (tutor::reference()).
 */

#define FOUR 1

#include "tutor.hpp"

#if FOUR
#include <smp.hpp>
#include <test-smp-boot.hpp>
#endif

TUTOR_LESSON ("17 parallel");

using namespace tutor;
using namespace os::rtos;

extern "C" unsigned port_cpu_id (void);

static constexpr std::uint32_t seed = 17;
static constexpr std::uint32_t first_id = 1;
static constexpr std::uint32_t n = 4096;
static constexpr unsigned n_workers = 4;
static constexpr std::uint32_t quarter = n / n_workers;

static sample* g_set = nullptr; // the data set, on the heap

// The set's order: by value, then by id (as tutor::sort_list()).
static bool
before (const sample* a, const sample* b)
{
  return a->value < b->value || (a->value == b->value && a->id < b->id);
}

// Link samples [first, first + count) into `list`.
static void
link (sample_list& list, std::uint32_t first, std::uint32_t count)
{
  list.head = nullptr;
  for (std::uint32_t i = first + count; i-- > first;)
    list.push (&g_set[i]); // pushed from the end: the list in index order
}

// ---- The workers -------------------------------------------------------------------

struct job
{
  std::uint32_t first;
  sample_list list;
  const sample* max;
  unsigned ran_on;
  std::uint32_t start; // the System Timer's us, common to all cores
  std::uint32_t end;
};

// The start signal: the workers are created first and wait here, so that
// the work is timed apart from creating and joining the threads.
static semaphore_counting g_go{ "go", n_workers, 0 };

static void*
worker (void* arg)
{
  auto* j = static_cast<job*> (arg);
  j->ran_on = port_cpu_id ();
  g_go.wait ();
  j->start = second_timer::now_us ();
  link (j->list, j->first, quarter);
  sort_list (j->list);
  j->max = max_of (j->list);
  j->end = second_timer::now_us ();
  return nullptr;
}

// Merge the workers' sorted lists into one, by relinking: each step takes
// the smallest of the four heads.
static void
merge (job* jobs, sample_list& out)
{
  sample* heads[n_workers];
  for (unsigned k = 0; k < n_workers; ++k)
    heads[k] = jobs[k].list.head;
  sample** tail = &out.head;
  for (;;)
    {
      int best = -1;
      for (unsigned k = 0; k < n_workers; ++k)
        if (heads[k] != nullptr && (best < 0 || before (heads[k], heads[best])))
          best = static_cast<int> (k);
      if (best < 0)
        break;
      *tail = heads[best];
      tail = &heads[best]->next;
      heads[best] = heads[best]->next;
    }
  *tail = nullptr;
}

// The maxima reduced to one: the largest value, of equals the lowest id.
static const sample*
reduce (const job* jobs)
{
  const sample* m = nullptr;
  for (unsigned k = 0; k < n_workers; ++k)
    {
      const sample* s = jobs[k].max;
      if (s != nullptr && (m == nullptr || s->value > m->value || (s->value == m->value && s->id < m->id)))
        m = s;
    }
  return m;
}

struct split_result
{
  std::uint32_t sort_us;    // from the start signal to the last worker's end
  std::uint32_t threads_us; // creating the four threads, and joining them after the work
  std::uint32_t merge_us;   // the merge and the reduction
  bool cores_ok;
  bool ok;
};

// Part B (all workers on `cores[k] = core`) or C (one per core).
static split_result
run_split (const char* what, const int* cores, const expected& want)
{
  job jobs[n_workers] = {};
  thread* th[n_workers] = {};
  const std::uint32_t t_create = second_timer::now_us ();
  for (unsigned k = 0; k < n_workers; ++k)
    {
      jobs[k].first = k * quarter;
      jobs[k].ran_on = 99;
      thread::attributes attr = thread::initializer;
      attr.th_stack_size_bytes = 8 * 1024;
      // Below the main thread, which starts them all before any runs on its
      // core: a thread that makes one of its own priority ready on its own
      // core gives it the CPU (as a yield does).
      attr.th_priority = thread::priority::below_normal;
#if FOUR
      attr.th_cpu_affinity = 1u << cores[k];
#else
      (void)cores;
#endif
      th[k] = new thread ("worker", worker, &jobs[k], attr);
    }
  const std::uint32_t t_go = second_timer::now_us ();
  for (unsigned k = 0; k < n_workers; ++k)
    g_go.post ();
  for (unsigned k = 0; k < n_workers; ++k)
    {
      th[k]->join ();
      delete th[k];
    }
  const std::uint32_t t1 = second_timer::now_us ();
  std::uint32_t t_end = t_go;
  for (unsigned k = 0; k < n_workers; ++k)
    if (static_cast<std::int32_t> (jobs[k].end - t_end) > 0)
      t_end = jobs[k].end;
  sample_list all;
  merge (jobs, all);
  const sample* m = reduce (jobs);
  const std::uint32_t t2 = second_timer::now_us ();

  split_result r{ t_end - t_go, (t_go - t_create) + (t1 - t_end), t2 - t1, true, false };
  for (unsigned k = 0; k < n_workers; ++k)
    {
#if FOUR
      r.cores_ok = r.cores_ok && jobs[k].ran_on == static_cast<unsigned> (cores[k]);
#endif
      console ("  worker %u: samples %4lu..%4lu, core %u, ran %6lu .. %6lu us after the start, its max %ld (id %lu)\n",
               k, static_cast<unsigned long> (jobs[k].first + first_id),
               static_cast<unsigned long> (jobs[k].first + first_id + quarter - 1), jobs[k].ran_on,
               static_cast<unsigned long> (jobs[k].start - t_go), static_cast<unsigned long> (jobs[k].end - t_go),
               static_cast<long> (jobs[k].max->value),
               static_cast<unsigned long> (jobs[k].max->id));
    }
  const std::uint32_t sum = checksum (all);
  r.ok = all.count () == n && sum == want.sorted_checksum && m != nullptr && m->value == want.max_value
         && m->id == want.max_id && max_of (all) == m;
  console ("  %s: sorts %lu us, merge + reduction %lu us (the threads' creation and join: %lu us more);\n", what,
           static_cast<unsigned long> (r.sort_us), static_cast<unsigned long> (r.merge_us),
           static_cast<unsigned long> (r.threads_us));
  console ("  %lu samples, checksum %08lx, max %ld (id %lu)\n",
           static_cast<unsigned long> (all.count ()), static_cast<unsigned long> (sum),
           static_cast<long> (m->value), static_cast<unsigned long> (m->id));
  return r;
}

// a / b with two decimals, as "x.yy" (integers only).
static void
ratio (char* buf, std::size_t size, std::uint32_t a, std::uint32_t b)
{
  const std::uint32_t r = b != 0 ? static_cast<std::uint32_t> ((100ull * a + b / 2) / b) : 0;
  std::snprintf (buf, size, "%lu.%02lu", static_cast<unsigned long> (r / 100), static_cast<unsigned long> (r % 100));
}

// ---- The lesson ------------------------------------------------------------------

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();

  console ("Lesson 17, %s: the work split, merged, measured.\n", FOUR ? "four CPUs" : "one CPU");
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
  const expected want = reference (seed, first_id, n);
  console ("\n  the reference (an array, no list code): checksum %08lx, max %ld (id %lu)\n",
           static_cast<unsigned long> (want.sorted_checksum), static_cast<long> (want.max_value),
           static_cast<unsigned long> (want.max_id));

  g_set = new sample[n];
  unsigned placed_ok = 0;
  for (std::uint32_t i = 0; i < n; ++i)
    {
      g_set[i].init (first_id + i, generate (seed, first_id + i), region::heap);
      g_set[i].seal ();
      placed_ok += placed (g_set[i], this_thread::thread ()) ? 1 : 0;
    }
  console ("  %lu samples on the heap, %u in place\n", static_cast<unsigned long> (n), placed_ok);
  check (placed_ok == n, "every sample is on the heap, sealed");

  // ---- Part A.
  console ("\n-- part A: the reference time: %lu samples, one list, one thread\n", static_cast<unsigned long> (n));
  std::uint32_t t_a = 0;
  {
    sample_list list;
    link (list, 0, n);
    const std::uint32_t t0 = second_timer::now_us ();
    sort_list (list);
    const sample* m = max_of (list);
    t_a = second_timer::now_us () - t0;
    const std::uint32_t sum = checksum (list);
    console ("  sort + max %lu us; checksum %08lx, max %ld (id %lu)\n", static_cast<unsigned long> (t_a),
             static_cast<unsigned long> (sum), static_cast<long> (m->value), static_cast<unsigned long> (m->id));
    check (list.count () == n && sum == want.sorted_checksum && m->value == want.max_value && m->id == want.max_id,
           "one list: sorted order and max are the reference's");
  }

  // ---- Part B.
  console ("\n-- part B: split in four, the workers all on %s; merged, maxima reduced\n",
           FOUR ? "core 0" : "the one CPU");
  static const int one_core[n_workers] = { 0, 0, 0, 0 };
  const split_result b = run_split ("split", one_core, want);
  char rb[16];
  ratio (rb, sizeof (rb), t_a, b.sort_us + b.merge_us);
  console ("  part A / part B = %s: four sorts of %lu cost about a quarter of one of %lu (the algorithm, not the CPUs)\n",
           rb, static_cast<unsigned long> (quarter), static_cast<unsigned long> (n));
  check (b.ok, "split and merged: the reference's order, checksum and max");
#if FOUR
  check (b.cores_ok, "the four workers ran on core 0");
#endif
  // n^2 / (4 (n/4)^2) = 4; the bound leaves room for the merge and the threads.
  const std::uint32_t b_min = on_hardware ? 300 : 150; // in hundredths
  check (100ull * t_a >= static_cast<std::uint64_t> (b_min) * (b.sort_us + b.merge_us),
         "the split alone is at least %lu.%02lux faster (O(n^2) sort)", static_cast<unsigned long> (b_min / 100),
         static_cast<unsigned long> (b_min % 100));

#if FOUR
  // ---- Part C.
  console ("\n-- part C: the same four workers, one on each core\n");
  static const int each_core[n_workers] = { 0, 1, 2, 3 };
  const split_result c = run_split ("parallel", each_core, want);
  char rc[16], rs[16], ra[16];
  ratio (rc, sizeof (rc), b.sort_us, c.sort_us);
  ratio (rs, sizeof (rs), b.sort_us + b.merge_us, c.sort_us + c.merge_us);
  ratio (ra, sizeof (ra), b.sort_us + b.merge_us, b.sort_us / n_workers + b.merge_us);
  console ("  the sorts: %s x faster on four cores; with the merge: %s x (Amdahl's bound for this merge: %s x)\n", rc,
           rs, ra);
  char rt[16], rw[16];
  ratio (rt, sizeof (rt), t_a, c.sort_us + c.merge_us);
  ratio (rw, sizeof (rw), b.sort_us + b.merge_us + b.threads_us, c.sort_us + c.merge_us + c.threads_us);
  console ("  counting the threads' creation and join too: %s x; part A / part C = %s\n", rw, rt);
  check (c.ok, "in parallel: the reference's order, checksum and max");
  check (c.cores_ok, "worker k ran on core k");
  const std::uint32_t c_min = on_hardware ? 300 : 120;
  check (100ull * b.sort_us >= static_cast<std::uint64_t> (c_min) * c.sort_us,
         "the four sorts at least %lu.%02lux faster on four cores", static_cast<unsigned long> (c_min / 100),
         static_cast<unsigned long> (c_min % 100));
#endif

  delete[] g_set;
  g_set = nullptr;
  const std::size_t heap1 = heap_bytes ();
  console ("\n  heap: %u B before the set, %u B after\n", static_cast<unsigned> (heap0),
           static_cast<unsigned> (heap1));
  check (heap1 == heap0, "the heap is back to its level");

  finish (FOUR ? "4096 samples sorted split and in parallel, as the reference; the speed-ups measured; four CPUs"
               : "4096 samples sorted whole and split, as the reference; one CPU");
}
