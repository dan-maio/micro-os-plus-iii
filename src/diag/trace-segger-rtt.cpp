/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2016-2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wempty-translation-unit"
#endif

// ----------------------------------------------------------------------------

#include <cmsis-plus/os-bare-metal.h>

#if defined(OS_BARE_METAL)

// ----------------------------------------------------------------------------

#if defined(TRACE)

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_USE_TRACE_SEGGER_RTT)

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/trace.h>

#include <cmsis_device.h>

#include "SEGGER_RTT.h"

// ----------------------------------------------------------------------------

namespace os
{
  namespace trace
  {
    // --------------------------------------------------------------------

    void
    initialize (void)
    {
      SEGGER_RTT_Init ();

      // Clear the SLEEPDEEP.
      // This does not guarantee that the WFI will not prevent
      // the J-Link to read the RTT buffer, but it is the best it
      // can be done at this level.
#if defined(__GNUC__)
#pragma GCC diagnostic push
#if defined(__clang__)
#else
#pragma GCC diagnostic ignored "-Wold-style-cast"
#endif
#endif
      SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
    }

    // --------------------------------------------------------------------

    ssize_t
    write (const void* buf, std::size_t nbyte)
    {
      if (buf == nullptr || nbyte == 0)
        {
          return 0;
        }

      if (nbyte > BUFFER_SIZE_UP)
        {
          return 0;
        }

      ssize_t ret;

      // SEGGER provides a `SEGGER_RTT_Write()` which implements locking
      // with its own `SEGGER_RTT_MAX_INTERRUPT_PRIORITY`.
      // For consistency with µOS++ interrupt handling, a µOS++ critical
      // section is preferred.
      // rtos::interrupts::critical_section ics;
      // ret = static_cast<ssize_t> (SEGGER_RTT_WriteNoLock (0, buf, nbyte));
      ret = static_cast<ssize_t> (SEGGER_RTT_Write (0, buf, nbyte));

      return ret;
    }

    /**
     * @details
     * Wait for the debugger to read the buffer. If nothing is read for a
     * while, there is probably no debugger, or it does not use RTT, so do
     * not wait any longer, otherwise an application which runs without a
     * debugger would hang. The limit is a number of tests, not a duration,
     * since this function can be called with the interrupts disabled,
     * when the clocks do not advance; it corresponds to some tenths
     * of a second on the common microcontrollers, while a debugger reads
     * the buffer every few milliseconds.
     */
    void
    flush (void)
    {
      constexpr unsigned int max_tests = 1000000;

      unsigned int previous = 0;
      unsigned int tests = 0;
      while (tests < max_tests)
        {
          // The difference between the write and the read positions; 0 if
          // all was read. It is not the number of bytes not yet read, since
          // it wraps around when the write position is the lower one, but
          // any change means that the debugger is reading.
          unsigned int remaining = SEGGER_RTT_HasDataUp (0);
          if (remaining == 0)
            {
              break;
            }
          if (remaining != previous)
            {
              previous = remaining;
              tests = 0;
            }
          else
            {
              ++tests;
            }
        }
    }

  } /* namespace trace */
} /* namespace os */

#endif /* defined(OS_USE_TRACE_SEGGER_RTT) */
#endif /* defined(TRACE) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_BARE_METAL) */
