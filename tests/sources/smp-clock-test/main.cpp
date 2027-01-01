/*
 * smp-clock-test (RISC-V, two harts) -- hrclock never goes back.
 *
 * One thread per hart reads hrclock.now(): 2 s both harts together, then 2 s
 * each hart alone, with a pause of changing length between two readings. The
 * port used to derive the clock from the tick count plus the time since the last
 * tick, which hart 0 changed one after the other: hart 1, reading between the
 * two, saw the clock go back by almost one tick.
 *
 * The gap is some 30 instructions long. On QEMU any reader finds it; on the
 * RP2350 two harts that read together wait for the same kernel lock and run
 * in step, and can miss it at every tick: hence the readings alone, and the
 * changing pause.
 *
 *   1. on each hart, no reading is lower than the one before it
 *   2. on each hart, hrclock keeps the platform timer's time (+-1 tick),
 *      the timer being read directly, never through the kernel
 *   3. hrclock.sleep_until (now + 100 ms) does not end early (-1 tick), nor
 *      much too late
 *
 * It starts hart 1 itself (riscv-smp.hpp).
 *
 * Copyright (c) 2027 Dan. MIT license.
 */

#include <cmsis-plus/rtos/os.h>

#include <cinttypes>
#include <cstdint>
#include <cstdio>

#include <clint.hpp>
#include <hw_result.hpp>
#include <multicore.hpp>
#include <riscv-board.hpp>
#include <riscv-smp.hpp>
#include <uart.hpp>

using namespace os::rtos;

namespace os
{
  namespace rtos
  {
    namespace scheduler
    {
      extern thread* os_idle_thread_core[OS_NCPU];
    }
  }
}

namespace
{
  constexpr std::uint64_t HZ = riscv_board::TIMEBASE_HZ;
  constexpr unsigned HARTS = 2;

  struct reading
  {
    unsigned hart;
    std::uint32_t reads;
    std::uint32_t back;
    std::uint64_t worst;
    std::int64_t drift;
    volatile bool done;
  };
  reading results[HARTS];

  thread::stack::element_t idle1_stack[1024];
  thread::stack::element_t reader_stacks[HARTS][1024];

  // The common start of the readings (clint::now ()), set before go.
  std::uint64_t start;
  volatile bool go = false;

  constexpr unsigned TOGETHER = HARTS;

  bool all_ok = true;

  void
  check (bool ok, const char* what)
  {
    char b[96];
    std::snprintf (b, sizeof (b), "  [%s] %s\n", ok ? "ok" : "FAIL", what);
    uart::write (b);
    all_ok = all_ok && ok;
  }

  void*
  idle1 (void*)
  {
    this_thread::thread ().priority (thread::priority::idle);
    for (;;)
      {
        __asm__ volatile ("wfi");
        this_thread::yield ();
      }
    return nullptr;
  }

  void*
  reader (void* arg)
  {
    reading& r = *static_cast<reading*> (arg);
    const unsigned hart = static_cast<unsigned> (&r - results);
    this_thread::thread ().cpu_affinity (1u << hart);
    while (port_cpu_id () != hart)
      {
        this_thread::yield ();
      }
    r.hart = port_cpu_id ();
    while (!go)
      {
        sysclock.sleep_for (1);
      }
    __atomic_thread_fence (__ATOMIC_ACQUIRE);

    const std::uint64_t t0 = clint::now ();
    const std::uint64_t h0 = hrclock.now ();
    std::uint64_t previous = h0;

    // 2 s each: both harts, hart 0 alone, hart 1 alone.
    constexpr unsigned who[] = { TOGETHER, 0, 1 };
    for (unsigned pass = 0; pass < 3; ++pass)
      {
        const std::uint64_t begin = start + pass * 2 * HZ;
        if (who[pass] != TOGETHER && who[pass] != hart)
          {
            continue;
          }
        while (clint::now () < begin)
          {
            sysclock.sleep_for (1);
          }
        while (clint::now () < begin + 2 * HZ)
          {
            const std::uint64_t t = hrclock.now ();
            ++r.reads;
            if (t < previous)
              {
                ++r.back;
                if (previous - t > r.worst)
                  {
                    r.worst = previous - t;
                  }
              }
            previous = t;
            for (unsigned i = r.reads % 61; i > 0; --i)
              {
                __asm__ volatile ("nop");
              }
          }
      }
    const std::uint64_t h = hrclock.now () - h0;
    r.drift = static_cast<std::int64_t> (h - (clint::now () - t0));
    r.done = true;
    return nullptr;
  }
} // namespace

int
os_main (int, char*[])
{
  this_thread::thread ().cpu_affinity (1u << 0);
  uart::write ("\nsmp-clock-test on " PORT_GREETING "\n");

  thread::attributes attr = thread::initializer;
  attr.th_stack_address = idle1_stack;
  attr.th_stack_size_bytes = sizeof (idle1_stack);
  scheduler::os_idle_thread_core[1]
      = new thread ("idle1", idle1, nullptr, attr);

  for (unsigned i = 0; i < HARTS; ++i)
    {
      attr.th_stack_address = reader_stacks[i];
      attr.th_stack_size_bytes = sizeof (reader_stacks[i]);
      thread* t
          = new thread (i == 0 ? "rd0" : "rd1", reader, &results[i], attr);
      t->cpu_affinity (1u << i);
    }

  multicore::launch_core1 (port_smp_secondary_start, port_core1_stack_top ());
  port_smp_core0_ipi_enable ();

  sysclock.sleep_for (20);
  start = clint::now ();
  __atomic_thread_fence (__ATOMIC_RELEASE);
  go = true;

  // 6 s of readings; a hart that never ends is a failure, not a hang.
  for (unsigned i = 0; i < 600 && !(results[0].done && results[1].done); ++i)
    {
      sysclock.sleep_for (50);
    }

  const std::int64_t tick = port::clock_highres::cycles_per_tick ();
  for (unsigned i = 0; i < HARTS; ++i)
    {
      const reading& r = results[i];
      char b[160];
      std::snprintf (b, sizeof (b),
                     "hart %u: %" PRIu32 " reads, went back %" PRIu32
                     " times, worst %" PRIu64 " of %" PRId64
                     " counts a tick, drift %" PRId64 "\n",
                     i, r.reads, r.back, r.worst, tick, r.drift);
      uart::write (b);
      check (r.done && r.hart == i && r.reads > 1000, "the reader ran here");
      check (r.back == 0, "hrclock never goes back");
      check (r.drift >= -tick && r.drift <= tick,
             "hrclock keeps the platform timer's time");
    }

  {
    const std::uint64_t t0 = clint::now ();
    hrclock.sleep_until (hrclock.now () + HZ / 10);
    const std::uint64_t us = (clint::now () - t0) * 1000000u / HZ;
    char b[80];
    std::snprintf (b, sizeof (b), "sleep_until (now + 100 ms): %" PRIu64
                                  " us\n", us);
    uart::write (b);
    check (us >= 99000 && us <= 200000, "hrclock.sleep_until lasts 100 ms");
  }

  // The counts in the RESULT line: some boards copy only that one to the
  // debugger.
  {
    char b[160];
    std::snprintf (b, sizeof (b),
                   "RESULT: %s (smp-clock-test: hrclock went back %" PRIu32
                   " times on hart 0, %" PRIu32 " on hart 1)\n",
                   all_ok ? "PASS" : "FAIL", results[0].back,
                   results[1].back);
    uart::write (b);
  }
  if (all_ok)
    {
      hw_result::ok ();
    }
  hw_result::fail ();
  for (;;)
    {
      sysclock.sleep_for (1000);
    }
}
