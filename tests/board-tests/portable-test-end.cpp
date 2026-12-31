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
// The end of a portable test (tests/sources/<test>/).
//
// A portable test is os_main() and nothing else: it uses the µOS++ interfaces
// only and returns its verdict (0 = pass). The platform's start-up
// (platforms/<P>/src/platform-support.cpp) brings the board up, releases the
// secondary cores and calls os_main(); the test is linked with
// -Wl,--wrap=os_main, so that call lands here.
//
// This prints the RESULT line the runners look for and ends the run: on the
// board's UART, then, on a SEMIHOST build, semihosting::report_result (),
// which writes the same line to the semihosting console (what the runners
// read) and stops the run with SYS_EXIT. On the host, hw_result gives the
// process exit status; a plain image idles. The verdict reaches semihosting
// even when the board keeps its console on the UART (UOS_CONSOLE_UART_ONLY:
// on a probe where every semihosting call is slow, the Luckfox Lyra's).

#include <cmsis-plus/rtos/os.h>

#include <cstdio>

#include <uart.hpp>
#include <hw_result.hpp>
#if defined(SEMIHOST)
#include <semihosting.hpp>
#endif

#if defined(__APPLE__)
// No --wrap on Mach-O: the native platform's main() calls __wrap_os_main()
// directly, and the test's own os_main() is reached from here.
extern "C" int
__real_os_main (int argc, char* argv[]);

extern "C" int
__real_os_main (int argc, char* argv[])
{
  return os_main (argc, argv);
}
#else
extern "C" int
__real_os_main (int argc, char* argv[]);
#endif

extern "C" int
__wrap_os_main (int argc, char* argv[]);

// A test that uses the SD card (UOS_TESTS_STORAGE) links
// portable-test-storage.cpp, which mounts the card at /sd/ before the test
// runs; for the others this stays undefined.
extern "C" void
uos_test_storage_start (void) __attribute__ ((weak));

// What every test needs from the platform before it runs, beyond the board's
// start-up: the platform's start-up (src/platform-support.cpp) defines it
// where there is something (the VisionFive 2 starts its other three harts);
// elsewhere this stays undefined.
extern "C" void
uos_platform_prologue (void) __attribute__ ((weak));

// What a test needs from the platform right before it runs: the platform's
// support file for that test defines it (cmsis-os-validator pins the main
// thread to core 0); for the others this stays undefined.
extern "C" void
uos_test_prologue (void) __attribute__ ((weak));

#if defined(__APPLE__)
// A static Mach-O link does not resolve an undefined weak reference to null,
// as ELF does: on macOS the three hooks get empty weak definitions, which a
// definition elsewhere replaces. Calling an empty one is the same as not
// calling it.
extern "C" void
uos_test_storage_start (void)
{
}

extern "C" void
uos_platform_prologue (void)
{
}

extern "C" void
uos_test_prologue (void)
{
}
#endif

#if defined(OS_USE_SMP_SCHEDULER) && (OS_NCPU > 1)
extern "C" unsigned
port_cpu_id (void);

// The main thread may wake on any CPU, but a debugger may serve semihosting
// on CPU 0 only (the Luckfox Lyra's), or leave another CPU halted after a
// call (the Raspberry Pi 4's): the verdict is reported from CPU 0.
static void
uos_end_on_cpu0 (void)
{
  using namespace os::rtos;

  this_thread::thread ().cpu_affinity (1u << 0);
  while (port_cpu_id () != 0)
    {
      this_thread::yield ();
    }
}
#endif

extern "C" int
__wrap_os_main (int argc, char* argv[])
{
  if (uos_platform_prologue != nullptr)
    {
      uos_platform_prologue ();
    }
  if (uos_test_storage_start != nullptr)
    {
      uos_test_storage_start ();
    }
  if (uos_test_prologue != nullptr)
    {
      uos_test_prologue ();
    }

  const int code = __real_os_main (argc, argv);

#if defined(OS_USE_SMP_SCHEDULER) && (OS_NCPU > 1)
  uos_end_on_cpu0 ();
#endif

  // The test printed through the C library (printf); its buffered output
  // must reach the console before the run ends.
  std::fflush (nullptr);

#if defined(UOS_TEST_END_HW_RESULT)
  // The platform's hw_result reports the verdict and ends the run itself (the
  // MangoPi MQ-Pro has no debugger: it prints the RESULT line, leaves the
  // verdict for its loader and resets into FEL).
  if (code == 0)
    {
      hw_result::ok ();
    }
  hw_result::fail ();
#else
  uart::uart1.puts_uart (code == 0 ? "\nRESULT: PASS\n" : "\nRESULT: FAIL\n");
#if defined(SEMIHOST)
  // One semihosted write of the whole line, then SYS_EXIT.
  semihosting::report_result (code == 0);
#else
  if (code == 0)
    {
      hw_result::ok ();
    }
  else
    {
      hw_result::fail ();
    }
#endif
#endif // defined(UOS_TEST_END_HW_RESULT)

  // Reached only on a plain image (no SEMIHOST): idle.
  for (;;)
    {
      os::rtos::sysclock.sleep_for (1000);
    }
}
