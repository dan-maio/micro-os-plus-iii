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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_UNISTD_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_UNISTD_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief Replacement of the `<unistd.h>` header of the toolchain.
 *
 * @details
 * Newlib defines no option of the layer. When the layer is enabled, this
 * header defines the macros of the options which it provides; some of
 * them are not complete, see the documentation. The options which are
 * missing, or only have stubs, like `_POSIX_MEMLOCK`, remain undefined.
 */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <unistd.h>
#pragma GCC diagnostic pop

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

#if !defined(_CS_PATH)
// Newlib defines it only for Cygwin and RTEMS.
#define _CS_PATH 0
#endif

#if !defined(_POSIX_THREADS)
#define _POSIX_THREADS 200809L
#endif
#if !defined(_POSIX_THREAD_ATTR_STACKADDR)
#define _POSIX_THREAD_ATTR_STACKADDR 200809L
#endif
#if !defined(_POSIX_THREAD_ATTR_STACKSIZE)
#define _POSIX_THREAD_ATTR_STACKSIZE 200809L
#endif
#if !defined(_POSIX_THREAD_PRIORITY_SCHEDULING)
#define _POSIX_THREAD_PRIORITY_SCHEDULING 200809L
#endif
#if !defined(_POSIX_THREAD_PRIO_INHERIT)
#define _POSIX_THREAD_PRIO_INHERIT 200809L
#endif
#if !defined(_POSIX_THREAD_PRIO_PROTECT)
#define _POSIX_THREAD_PRIO_PROTECT 200809L
#endif
#if !defined(_POSIX_SEMAPHORES)
#define _POSIX_SEMAPHORES 200809L
#endif
#if !defined(_POSIX_TIMERS)
#define _POSIX_TIMERS 200809L
#endif
#if !defined(_POSIX_TIMEOUTS)
#define _POSIX_TIMEOUTS 200809L
#endif
#if !defined(_POSIX_CLOCK_SELECTION)
#define _POSIX_CLOCK_SELECTION 200809L
#endif
#if !defined(_POSIX_MONOTONIC_CLOCK)
#define _POSIX_MONOTONIC_CLOCK 200809L
#endif
#if !defined(_POSIX_BARRIERS)
#define _POSIX_BARRIERS 200809L
#endif
#if !defined(_POSIX_SPIN_LOCKS)
#define _POSIX_SPIN_LOCKS 200809L
#endif
#if !defined(_POSIX_READER_WRITER_LOCKS)
#define _POSIX_READER_WRITER_LOCKS 200809L
#endif
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) \
    && !defined(_POSIX_THREAD_CPUTIME)
#define _POSIX_THREAD_CPUTIME 200809L
#endif

// Newlib declares these functions, but its library does not have them.

#include <cmsis-plus/posix-layer/missing.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__)

#ifdef __cplusplus
extern "C"
{
#endif

  unsigned
  alarm (unsigned) __POSIX_MISSING ("there are no signals");
  int
  pause (void) __POSIX_MISSING ("there are no signals");

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_UNISTD_H_ */

// ----------------------------------------------------------------------------
