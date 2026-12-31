/*
 * tutor.hpp -- the shared base of the µOS++ tutorial (tutor/README.md).
 *
 * Written once, used unchanged by every lesson, so that a lesson's own code
 * is only the RTOS behaviour it teaches:
 *
 *   - `sample`, the one node type of the course: an intrusive `next` link,
 *     an id, a value, the region it lives in, and a seal word that detects a
 *     field changed behind its owner's back;
 *   - `intrusive_list<T>`, generic over any node with a `T* next` member: it
 *     never allocates, so where a node lives is its owner's choice;
 *   - the three storage regions (a thread's stack, the data segment, the
 *     heap) and the checks that a node lies where it claims;
 *   - the work: a fixed data generator, a stable sort of the list, its
 *     maximum and an order-sensitive checksum, and an independent
 *     array-based reference that gives the exact expected results;
 *   - the console (`console()`, one locked line at a time, integers only:
 *     newlib's %f shares state between cores and keeps heap) and the
 *     verdict (`check()`, `finish()`).
 *
 * The start-up code every rpi4b test repeats (the hardware init, main(),
 * the main thread) is tutor.cpp's; a lesson writes only os_main() and names
 * itself with TUTOR_LESSON().
 */

#ifndef UOS_TUTOR_HPP_
#define UOS_TUTOR_HPP_

#include <cmsis-plus/rtos/os.h>
#include <test-console.hpp>

#include <cstddef>
#include <cstdint>

// The lesson's banner line, printed at start-up before the kernel runs.
#define TUTOR_LESSON(text) extern "C" const char tutor_lesson_banner[] = text

namespace tutor
{
  // ---- The regions ----------------------------------------------------------

  enum class region : std::uint8_t
  {
    stack,
    data,
    heap
  };

  const char*
  region_name (region r);

  // Where a node's address is: in the data segment (__data_start ..
  // __data_end), in the free store (__heap_start .. __heap_end), or in the
  // stack of thread `th`. False when it is in none of them.
  bool
  in_data (const void* p);
  bool
  in_heap (const void* p);
  bool
  in_stack_of (const void* p, os::rtos::thread& th);

  struct sample;

  // A sample is in the region it claims (a stack sample in the stack of
  // `owner`, the thread that made it) and its seal is intact.
  bool
  placed (const sample& s, os::rtos::thread& owner);

  // ---- The node ---------------------------------------------------------------

  struct sample
  {
    sample* next = nullptr;
    std::uint32_t id = 0xD47A; // not zero: a static array of samples is in .data
    std::int32_t value = 0;
    region where = region::data;
    std::uint64_t seal_word = 0;

    void
    init (std::uint32_t id_, std::int32_t value_, region where_);

    void
    seal (void);

    bool
    valid (void) const;
  };

  // ---- The generic intrusive list -----------------------------------------------

  template <typename T>
  struct intrusive_list
  {
    T* head = nullptr;

    void
    push (T* node)
    {
      node->next = head;
      head = node;
    }

    bool
    unlink (T* node)
    {
      T** link = &head;
      while (*link != nullptr)
        {
          if (*link == node)
            {
              *link = node->next;
              node->next = nullptr;
              return true;
            }
          link = &(*link)->next;
        }
      return false;
    }

    std::size_t
    count (void) const
    {
      std::size_t n = 0;
      for (T* it = head; it != nullptr; it = it->next)
        ++n;
      return n;
    }
  };

  using sample_list = intrusive_list<sample>;

  // ---- The work ------------------------------------------------------------------

  // The value of sample `i` of a data set (a fixed LCG): the same on every run
  // and in every lesson.
  std::int32_t
  generate (std::uint32_t seed, std::uint32_t i);

  // Sort the list by value, then by id (stable and deterministic); an
  // insertion sort on the links, no allocation.
  void
  sort_list (sample_list& list);

  // The sample with the largest value (the first of equals), or nullptr.
  const sample*
  max_of (const sample_list& list);

  // An order-sensitive checksum of (id, value) along the list.
  std::uint32_t
  checksum (const sample_list& list);

  // The expected results of `n` samples with ids first_id .. first_id + n - 1
  // and values generate(seed, id), computed on a plain array, independently
  // of the list code: the checksum of the sorted order and the maximum.
  struct expected
  {
    std::uint32_t sorted_checksum;
    std::int32_t max_value;
    std::uint32_t max_id;
  };

  expected
  reference (std::uint32_t seed, std::uint32_t first_id, std::uint32_t n);

  // ---- The verdict -------------------------------------------------------------------

  // Print "  [ok] what" or "  [BAD] what" and count a failure.
  bool
  check (bool cond, const char* fmt, ...) __attribute__ ((format (printf, 2, 3)));

  std::uint32_t
  failures (void);

  // Where check () prints its lines: the console when nullptr (the default),
  // else `out` (from lesson 16, the SD log's logger thread).
  using output_t = void (*) (const char* text);

  void
  set_output (output_t out);

  // Print the verdict line and end the run (semihosting SYS_EXIT).
  [[noreturn]] void
  finish (const char* summary);

  // The heap's allocated bytes (the default memory resource).
  std::size_t
  heap_bytes (void);

  // The banner and the three regions' ranges.
  void
  print_regions (void);

  // True in the `hwd` images (the board), false under QEMU, whose emulated
  // cores are not real-time: timing bounds are checked only on the board.
#if defined(HW_BUILD)
  inline constexpr bool on_hardware = true;
#else
  inline constexpr bool on_hardware = false;
#endif

  // ---- The second interrupt ---------------------------------------------------
  //
  // The core's ARM generic *virtual* timer (CNTV), PPI INTID 27: an interrupt
  // source independent of the kernel's 1 ms tick, which is the *physical*
  // timer (CNTP, INTID 30). Every `period_us` it calls `callback(arg)` in
  // interrupt context; the callback may only use the kernel's ISR-safe calls
  // (a semaphore's post(), ...).
  //
  // The timer and its PPI are private to a core (banked): start() arms them
  // on the core that calls it, and the interrupts run there; stop() must run
  // on the same core. (The BCM2711's own System Timer, an SPI the GIC could
  // route to any core, is not wired to the GIC by QEMU's raspi4b, so the
  // course uses CNTV, the same on QEMU and on the board.)
  namespace second_timer
  {
    inline constexpr unsigned intid = 27;

    using callback_t = void (*) (void* arg);

    void
    start (std::uint32_t period_us, callback_t callback, void* arg);

    void
    stop (void);

    // The BCM2711 System Timer's free-running 1 MHz counter, in microseconds
    // (wraps every ~71 minutes): a clock common to all cores.
    std::uint32_t
    now_us (void);

    // Interrupts handled since start(), and the cores they ran on (a bit
    // mask).
    std::uint32_t
    count (void);
    std::uint32_t
    cpus_seen (void);
  } // namespace second_timer
} // namespace tutor

#endif /* UOS_TUTOR_HPP_ */
