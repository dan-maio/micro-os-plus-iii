/*
 * tutor.cpp -- the shared base of the µOS++ tutorial: see tutor.hpp.
 *
 * Also the start-up every rpi4b test repeats: the hardware init (UART, the
 * free store, the exception vectors), main() and the main thread pinned to
 * core 0. A lesson supplies os_main() and its banner (TUTOR_LESSON()).
 */

#include "tutor.hpp"

#include <uart.hpp>
#include <exception_handler.hpp>
#include <hw_result.hpp>
#include <test-smp-boot.hpp> // TEST_NCPU_STR
#include <bcm2711.hpp>
#include <gic400.hpp>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

using namespace os::rtos;

extern "C"
{
  extern char __data_start[];
  extern char __data_end[];
  extern char __heap_start[];
  extern char __heap_end[];
  extern char __fiq_stack_top[];
  extern char __irq_stack_top[];
  extern const char tutor_lesson_banner[];
}

namespace tutor
{
  // ---- The regions ----------------------------------------------------------

  const char*
  region_name (region r)
  {
    switch (r)
      {
      case region::stack:
        return "stack";
      case region::data:
        return ".data";
      default:
        return "heap";
      }
  }

  static bool
  in_range (const void* p, const void* lo, const void* hi)
  {
    const auto a = reinterpret_cast<std::uintptr_t> (p);
    return a >= reinterpret_cast<std::uintptr_t> (lo) && a < reinterpret_cast<std::uintptr_t> (hi);
  }

  bool
  in_data (const void* p)
  {
    return in_range (p, __data_start, __data_end);
  }

  bool
  in_heap (const void* p)
  {
    return in_range (p, __heap_start, __heap_end);
  }

  bool
  in_stack_of (const void* p, thread& th)
  {
    return in_range (p, th.stack ().bottom (), th.stack ().top ());
  }

  bool
  placed (const sample& s, thread& owner)
  {
    if (!s.valid ())
      return false;
    switch (s.where)
      {
      case region::stack:
        return in_stack_of (&s, owner);
      case region::data:
        return in_data (&s);
      default:
        return in_heap (&s);
      }
  }

  // ---- The node ---------------------------------------------------------------

  void
  sample::init (std::uint32_t id_, std::int32_t value_, region where_)
  {
    next = nullptr;
    id = id_;
    value = value_;
    where = where_;
    seal ();
  }

  static std::uint64_t
  hash (const sample& s)
  {
    std::uint64_t h = 0xcbf29ce484222325ull;
    const std::uint64_t parts[] = { s.id, static_cast<std::uint32_t> (s.value),
                                    static_cast<std::uint64_t> (s.where) };
    for (auto x : parts)
      h = (h ^ x) * 0x00000100000001b3ull;
    return h;
  }

  void
  sample::seal (void)
  {
    seal_word = hash (*this);
  }

  bool
  sample::valid (void) const
  {
    return seal_word == hash (*this);
  }

  // ---- The work ------------------------------------------------------------------

  std::int32_t
  generate (std::uint32_t seed, std::uint32_t i)
  {
    std::uint32_t x = seed ^ (i * 0x9E3779B9u);
    for (int k = 0; k < 3; ++k)
      x = x * 1664525u + 1013904223u;
    return static_cast<std::int32_t> (x >> 16) % 10000; // 0 .. 9999
  }

  static bool
  before (const sample* a, const sample* b)
  {
    return a->value < b->value || (a->value == b->value && a->id < b->id);
  }

  void
  sort_list (sample_list& list)
  {
    sample* sorted = nullptr;
    sample* it = list.head;
    while (it != nullptr)
      {
        sample* node = it;
        it = it->next;
        sample** link = &sorted;
        while (*link != nullptr && !before (node, *link))
          link = &(*link)->next;
        node->next = *link;
        *link = node;
      }
    list.head = sorted;
  }

  const sample*
  max_of (const sample_list& list)
  {
    const sample* best = nullptr;
    for (const sample* s = list.head; s != nullptr; s = s->next)
      if (best == nullptr || s->value > best->value)
        best = s;
    return best;
  }

  static std::uint32_t
  mix (std::uint32_t c, std::uint32_t id, std::int32_t value)
  {
    c = (c ^ id) * 16777619u;
    c = (c ^ static_cast<std::uint32_t> (value)) * 16777619u;
    return c;
  }

  std::uint32_t
  checksum (const sample_list& list)
  {
    std::uint32_t c = 2166136261u;
    for (const sample* s = list.head; s != nullptr; s = s->next)
      c = mix (c, s->id, s->value);
    return c;
  }

  expected
  reference (std::uint32_t seed, std::uint32_t first_id, std::uint32_t n)
  {
    // A plain insertion sort of (value, id) pairs on an array: no list code.
    static constexpr std::uint32_t max_n = 4096;
    static std::int32_t values[max_n];
    static std::uint32_t ids[max_n];
    if (n > max_n)
      n = max_n;
    for (std::uint32_t i = 0; i < n; ++i)
      {
        std::int32_t v = generate (seed, first_id + i);
        std::uint32_t id = first_id + i;
        std::uint32_t j = i;
        while (j > 0 && (values[j - 1] > v || (values[j - 1] == v && ids[j - 1] > id)))
          {
            values[j] = values[j - 1];
            ids[j] = ids[j - 1];
            --j;
          }
        values[j] = v;
        ids[j] = id;
      }
    expected e { 2166136261u, 0, 0 };
    bool have_max = false;
    for (std::uint32_t i = 0; i < n; ++i)
      {
        e.sorted_checksum = mix (e.sorted_checksum, ids[i], values[i]);
        // Strictly greater: of equal maxima the first in sorted order, the
        // lowest id -- what max_of() returns on the sorted list.
        if (!have_max || values[i] > e.max_value)
          {
            e.max_value = values[i];
            e.max_id = ids[i];
            have_max = true;
          }
      }
    return e;
  }

  // ---- The verdict -------------------------------------------------------------------

  static std::uint32_t g_failures = 0;
  static output_t volatile g_output = nullptr;

  void
  set_output (output_t out)
  {
    g_output = out;
  }

  bool
  check (bool cond, const char* fmt, ...)
  {
    char what[200];
    std::va_list args;
    va_start (args, fmt);
    std::vsnprintf (what, sizeof (what), fmt, args);
    va_end (args);
    if (!cond)
      __atomic_add_fetch (&g_failures, 1, __ATOMIC_RELAXED);
    const output_t out = g_output;
    if (out != nullptr)
      {
        char line[220];
        std::snprintf (line, sizeof (line), "  [%s] %s\n", cond ? "ok" : "BAD", what);
        out (line);
      }
    else
      console ("  [%s] %s\n", cond ? "ok" : "BAD", what);
    return cond;
  }

  std::uint32_t
  failures (void)
  {
    return __atomic_load_n (&g_failures, __ATOMIC_RELAXED);
  }

  void
  finish (const char* summary)
  {
    const std::uint32_t n = failures ();
    if (n == 0)
      {
        console ("RESULT: PASS (%s)\n", summary);
        hw_result::ok ();
      }
    console ("RESULT: FAIL (%lu failed checks)\n", static_cast<unsigned long> (n));
    hw_result::fail ();
    for (;;)
      sysclock.sleep_for (10000);
  }

  std::size_t
  heap_bytes (void)
  {
    return memory::get_default_resource ()->allocated_bytes ();
  }

  void
  print_regions (void)
  {
    thread& self = this_thread::thread ();
    console ("  .data   %08lx .. %08lx\n",
             static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (__data_start)),
             static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (__data_end)));
    console ("  heap    %08lx .. %08lx\n",
             static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (__heap_start)),
             static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (__heap_end)));
    console ("  stack   %08lx .. %08lx (thread %s)\n",
             static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (self.stack ().bottom ())),
             static_cast<unsigned long> (reinterpret_cast<std::uintptr_t> (self.stack ().top ())),
             self.name ());
  }
  // ---- The second interrupt ---------------------------------------------------

  namespace second_timer
  {
    static constexpr std::uint32_t ST_CLO = bcm::SYSTIMER_BASE + 0x04u; // System Timer counter, low 32 bits

    static volatile std::uint64_t s_ticks = 0; // the period, in CNTV ticks
    static volatile std::uint32_t s_count = 0;
    static volatile std::uint32_t s_cpus = 0;
    static callback_t volatile s_callback = nullptr;
    static void* volatile s_arg = nullptr;

    static inline std::uint64_t
    cntvct (void)
    {
      std::uint64_t v;
      __asm__ volatile ("isb; mrs %0, cntvct_el0" : "=r"(v));
      return v;
    }

    static inline void
    set_cval (std::uint64_t v)
    {
      __asm__ volatile ("msr cntv_cval_el0, %0; isb" : : "r"(v));
    }

    static inline void
    set_ctl (std::uint64_t v)
    {
      __asm__ volatile ("msr cntv_ctl_el0, %0; isb" : : "r"(v));
    }

    std::uint32_t
    now_us (void)
    {
      return bcm::mmio_read (ST_CLO);
    }

    std::uint32_t
    count (void)
    {
      return s_count;
    }

    std::uint32_t
    cpus_seen (void)
    {
      return s_cpus;
    }

    void
    start (std::uint32_t period_us, callback_t callback, void* arg)
    {
      std::uint64_t freq;
      __asm__ volatile ("mrs %0, cntfrq_el0" : "=r"(freq));
      s_ticks = freq * period_us / 1000000u;
      s_callback = callback;
      s_arg = arg;
      s_count = 0;
      s_cpus = 0;

      // The first compare one period ahead; enabled, not masked (CTL = ENABLE).
      set_cval (cntvct () + s_ticks);
      set_ctl (1u);
      gic::enable (intid); // this core's banked PPI: priority, enable
    }

    void
    stop (void)
    {
      set_ctl (2u); // IMASK: the timer's output no longer asserts the PPI
      bcm::mmio_write (gic::GICD_ICENABLER0, 1u << intid);
      bcm::dsb ();
      s_callback = nullptr;
    }

    void
    handle (void)
    {
      // The PPI is level-sensitive: moving the compare into the future
      // de-asserts it. The next compare is one period after the last, or --
      // when the handler is late -- one period from now (no burst of
      // catch-up interrupts).
      std::uint64_t cval;
      __asm__ volatile ("mrs %0, cntv_cval_el0" : "=r"(cval));
      std::uint64_t next = cval + s_ticks;
      const std::uint64_t now = cntvct ();
      if (next <= now)
        next = now + s_ticks;
      set_cval (next);

      s_count = s_count + 1;
      s_cpus = s_cpus | (1u << port_cpu_id ());
      callback_t cb = s_callback;
      if (cb != nullptr)
        cb (s_arg);
    }
  } // namespace second_timer
} // namespace tutor

// Any other interrupt than the second timer's: the lesson's, if it has one
// (lesson 19: the USB core's, bcm::INTID_USB). The default does nothing.
extern "C" [[gnu::weak]] void
tutor_external_irq (std::uint32_t)
{
}

// The board's dispatcher (test/boards/rpi4b/src/rtos/port_isr.cpp) hands every
// interrupt it does not own to this function (a weak default there).
extern "C" void
port_external_irq_handler (std::uint32_t intid)
{
  if (intid == tutor::second_timer::intid)
    tutor::second_timer::handle ();
  else
    tutor_external_irq (intid);
}

// ---- Start-up (the same in every lesson) ----------------------------------------

extern "C"
{
  void
  os_startup_initialize_hardware_early (void)
  {
  }

  void
  os_startup_initialize_hardware (void)
  {
    uart::uart1.init ();
    uart::uart1 << "\n\n+== " PORT_BANNER_SHORT " µOS++ tutorial : " << tutor_lesson_banner
                << " (" TEST_NCPU_STR " CPU) ==+\n\n";
    os_startup_initialize_free_store (__heap_start,
                                      static_cast<std::size_t> (__heap_end - __heap_start));
    exception::init ();
  }

  [[noreturn]] static void
  tutor_main_trampoline (void)
  {
    int code = os_main (0, nullptr);
    std::exit (code);
  }

  extern void
  os_startup_create_thread_idle (void);
  extern os::rtos::thread* os_main_thread;

  int
  main (int, char*[])
  {
#if defined(OS_HAS_INTERRUPTS_STACK)
    os::rtos::interrupts::stack ()->set (
        reinterpret_cast<os::rtos::thread::stack::element_t*> (__fiq_stack_top),
        __irq_stack_top - __fiq_stack_top);
    os::rtos::interrupts::stack ()->initialize ();
#endif
    scheduler::initialize ();

    static thread::stack::element_t main_stack[8192];
    thread::attributes attr = thread::initializer;
    attr.th_stack_address = main_stack;
    attr.th_stack_size_bytes = sizeof (main_stack);
#if defined(OS_USE_SMP_SCHEDULER)
    attr.th_cpu_affinity = 1u << 0;
#endif
    static thread main_thread { "main", reinterpret_cast<thread::func_t> (tutor_main_trampoline),
                                nullptr, attr };
    os_main_thread = &main_thread;

    os_startup_create_thread_idle ();
    scheduler::start ();
    return 0;
  }
}
