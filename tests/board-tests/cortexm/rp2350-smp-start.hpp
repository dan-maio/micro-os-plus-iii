/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

// ----------------------------------------------------------------------------
//
// Runs a portable SMP test (tests/sources/<test>/) on an RP2350 board, where
// the second core is started by the test: a board test's main.cpp includes
// this file, then the portable source with its os_main() renamed:
//
//   #include <rp2350-smp-start.hpp>
//   #define os_main uos_portable_test_main
//   #include "../../../../sources/<test>/main.cpp"
//
// It installs core 1's idle thread, starts core 1, runs the test and ends the
// run with its verdict, on the UART and on semihosting.

#pragma once

#include <cmsis-plus/rtos/os.h>

#include <bsp/multicore.hpp>
#include <bsp/uart.hpp>

#include <hw_result.hpp>

static_assert (OS_NCPU == 2, "the RP2350 has two cores");

extern "C"
{
  // The RP2350 SMP port.
  void
  port_smp_secondary_start (void);
  unsigned
  port_core1_stack_top (void);
  void
  port_smp_core0_ipi_enable (void);
}

namespace os::rtos::scheduler
{
  extern thread* os_idle_thread_core[OS_NCPU]; // os-core.cpp
}

int
uos_portable_test_main (int argc, char* argv[]);

namespace
{
  void*
  uos_core1_idle (void*)
  {
    os::rtos::this_thread::thread ().priority (os::rtos::thread::priority::idle);
    for (;;)
      {
        __asm__ volatile ("dsb" ::: "memory");
        __asm__ volatile ("wfi");
        os::rtos::this_thread::yield ();
      }
    return nullptr;
  }
} // namespace

int
os_main (int argc, char* argv[])
{
  using namespace os::rtos;

  // The thread that starts core 1 stays on core 0.
  this_thread::thread ().cpu_affinity (1u << 0);

  // The kernel ties this thread to core 1 by its name.
  static thread::stack::element_t stack[512];
  thread::attributes attr = thread::initializer;
  attr.th_stack_address = stack;
  attr.th_stack_size_bytes = sizeof (stack);
  scheduler::os_idle_thread_core[1]
      = new thread ("idle1", uos_core1_idle, nullptr, attr);

  // The boot ROM uses the FIFO of the core-to-core interrupt: enable that
  // interrupt after the start only.
  multicore::launch_core1 (port_smp_secondary_start, port_core1_stack_top ());
  port_smp_core0_ipi_enable ();

  const bool pass = uos_portable_test_main (argc, argv) == 0;

  uart::write (pass ? "\nRESULT: PASS\n" : "\nRESULT: FAIL\n");
  if (pass)
    {
      hw_result::ok ();
    }
  else
    {
      hw_result::fail ();
    }
  for (;;)
    {
      sysclock.sleep_for (1000);
    }
}
