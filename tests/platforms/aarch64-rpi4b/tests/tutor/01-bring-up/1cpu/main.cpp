/*
 * tutor-01-bring-up-1cpu -- lesson 01, one CPU (see ../README.md).
 *
 * The kernel is built for one CPU (OS_NCPU 1, the non-SMP scheduler); cores
 * 1-3 are never started. os_main() runs in the main thread, the only
 * application thread of this lesson. It builds 24 samples, 8 in each storage
 * region -- its own stack, the data segment, the heap -- links them in one
 * intrusive list, checks every node lies where it claims, sorts the list,
 * finds the maximum and the checksum, and compares them with the reference
 * computed independently on an array. Then it releases the heap samples and
 * checks the heap is back to its starting level.
 */

#include "tutor.hpp"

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

  console ("Lesson 01, one CPU: %u samples in 3 regions, one list, sort and max.\n", total);
  print_regions ();
  const std::size_t heap0 = heap_bytes ();

  // ---- 8 samples in each region, all in one list.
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

  console ("\n-- the list\n");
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
  check (heap_bytes () == heap0, "heap back to %u B", static_cast<unsigned> (heap0));

  finish ("24 samples in 3 regions, sorted, max and checksum exact, one CPU");
}
