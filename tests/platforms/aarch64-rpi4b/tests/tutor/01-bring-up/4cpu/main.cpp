/*
 * tutor-01-bring-up-4cpu -- lesson 01, four CPUs (see ../README.md).
 *
 * The kernel is built for four CPUs (OS_NCPU 4, the SMP scheduler). The main
 * thread starts on core 0, pinned there; the lesson then releases cores 1-3,
 * waits for each to join the scheduler, and checks each has its own idle
 * thread. The work is the one-CPU version's, unchanged, still in the main
 * thread on core 0: the same 24 samples in the same 3 regions, the same
 * sorted order, maximum and checksum -- the secondary cores only idle.
 */

#include "tutor.hpp"

#include <smp.hpp>
#include <test-smp-boot.hpp>

TUTOR_LESSON ("01 bring-up");

using namespace tutor;
using namespace os::rtos;

static constexpr std::uint32_t seed = 2026;
static constexpr unsigned per_region = 8;
static constexpr unsigned total = 3 * per_region;

// The data segment: `sample`'s non-zero default id puts the array in .data.
static sample g_data[per_region];

int
os_main (int, char*[])
{
  (void)interrupts::uncritical_section::enter ();
  thread& self = this_thread::thread ();

  console ("Lesson 01, four CPUs: %u samples in 3 regions, one list, sort and max.\n", total);
  print_regions ();
  const std::size_t heap0 = heap_bytes ();

  // ---- New with four CPUs: release cores 1-3 and see them join.
  console ("\n-- SMP bring-up\n");
  console ("  main thread on core %u\n", cpu_slot ());
  smp_install_boot_threads ();
  smp::start_secondary_cores ();
  const int waited = test_wait_secondaries (3000);
  console ("  cores joined after %d ms: %s\n", waited, test_join_summary ());
  check (test_secondaries_joined (), "cores 1-%u joined the scheduler", OS_NCPU - 1);
  bool idles = true;
  for (unsigned c = 0; c < OS_NCPU; ++c)
    {
      thread* idle = scheduler::os_idle_thread_core[c];
      console ("  core %u idle thread: %s\n", c, idle != nullptr ? idle->name () : "(none)");
      if (idle == nullptr)
        idles = false;
    }
  check (idles, "every core has its idle thread");
  const std::size_t heap1 = heap_bytes (); // the boot threads are the cores' own

  // ---- 8 samples in each region, all in one list (as with one CPU).
  sample local[per_region]; // this thread's stack
  sample* heap[per_region] = {};
  sample_list list;
  std::uint32_t id = 0;
  for (auto& s : local)
    {
      s.init (id, generate (seed, id), region::stack);
      list.push (&s);
      ++id;
    }
  for (auto& s : g_data)
    {
      s.init (id, generate (seed, id), region::data);
      list.push (&s);
      ++id;
    }
  for (auto& p : heap)
    {
      p = new sample;
      p->init (id, generate (seed, id), region::heap);
      list.push (p);
      ++id;
    }

  console ("\n-- the list (built on core %u)\n", cpu_slot ());
  unsigned per[3] = {};
  bool all_placed = true;
  for (const sample* s = list.head; s != nullptr; s = s->next)
    {
      if (placed (*s, self))
        ++per[static_cast<unsigned> (s->where)];
      else
        all_placed = false;
    }
  check (list.count () == total, "%u samples in the list", static_cast<unsigned> (list.count ()));
  check (per[0] == per_region && per[1] == per_region && per[2] == per_region,
         "%u on the stack, %u in .data, %u on the heap", per[0], per[1], per[2]);
  check (all_placed, "every sample lies in the region it claims, seal intact");

  // ---- The work.
  sort_list (list);
  const sample* m = max_of (list);
  const std::uint32_t c = checksum (list);
  const expected e = reference (seed, 0, total);

  console ("\n-- sorted (value id region)\n");
  bool ascending = true;
  const sample* prev = nullptr;
  for (const sample* s = list.head; s != nullptr; s = s->next)
    {
      console ("  %4ld  #%-2lu %s\n", static_cast<long> (s->value),
               static_cast<unsigned long> (s->id), region_name (s->where));
      if (prev != nullptr && prev->value > s->value)
        ascending = false;
      prev = s;
    }
  check (ascending, "the list is in ascending order");
  check (c == e.sorted_checksum, "checksum %08lx, expected %08lx", static_cast<unsigned long> (c),
         static_cast<unsigned long> (e.sorted_checksum));
  check (m != nullptr && m->value == e.max_value && m->id == e.max_id,
         "max %ld (#%lu), expected %ld (#%lu)", m != nullptr ? static_cast<long> (m->value) : -1L,
         m != nullptr ? static_cast<unsigned long> (m->id) : 0UL, static_cast<long> (e.max_value),
         static_cast<unsigned long> (e.max_id));

  // ---- Release the heap samples (out of the list first).
  for (auto* p : heap)
    {
      list.unlink (p);
      delete p;
    }
  check (heap_bytes () == heap1, "heap back to %u B", static_cast<unsigned> (heap1));
  (void)heap0;

  finish ("24 samples in 3 regions, sorted, max and checksum exact, four CPUs");
}
