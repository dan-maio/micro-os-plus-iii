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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_SIGNAL_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_SIGNAL_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief Replacement of the `<sys/signal.h>` header of newlib.
 *
 * @details
 * Newlib adds the members `sigev_notify_function` and
 * `sigev_notify_attributes` to `struct sigevent` only if `_POSIX_THREADS`
 * is defined, which the timers with the notification by thread need. When
 * the layer is enabled, this header defines it for the duration of the
 * header of the toolchain; otherwise it only forwards to it.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

#if !defined(_POSIX_THREADS)
#define _POSIX_THREADS 200809L
#define CMSIS_PLUS_POSIX_LAYER_UNDEF_POSIX_THREADS
#endif

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <sys/signal.h>
#pragma GCC diagnostic pop

#if defined(CMSIS_PLUS_POSIX_LAYER_UNDEF_POSIX_THREADS)
#undef _POSIX_THREADS
#undef CMSIS_PLUS_POSIX_LAYER_UNDEF_POSIX_THREADS
#endif

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// Newlib declares these functions, but its library does not have them, and
// the layer has no signals. Without this, only the linker reports it.

#include <cmsis-plus/posix-layer/missing.h>

#define __POSIX_NO_SIGNALS __POSIX_MISSING ("there are no signals")

#pragma GCC diagnostic push
#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__)

#ifdef __cplusplus
extern "C"
{
#endif

#if __POSIX_VISIBLE
  int
  sigprocmask (int, const sigset_t*, sigset_t*) __POSIX_NO_SIGNALS;
  int
  sigaction (int, const struct sigaction*,
             struct sigaction*) __POSIX_NO_SIGNALS;
  int
  sigpending (sigset_t*) __POSIX_NO_SIGNALS;
  int
  sigsuspend (const sigset_t*) __POSIX_NO_SIGNALS;
  int
  sigwait (const sigset_t*, int*) __POSIX_NO_SIGNALS;
#endif
#if __POSIX_VISIBLE >= 199506
  int
  pthread_sigmask (int, const sigset_t*, sigset_t*) __POSIX_NO_SIGNALS;
  int
  pthread_kill (pthread_t, int) __POSIX_NO_SIGNALS;
#endif
#if __POSIX_VISIBLE >= 199309
  int
  sigwaitinfo (const sigset_t*, siginfo_t*) __POSIX_NO_SIGNALS;
  int
  sigtimedwait (const sigset_t*, siginfo_t*,
                const struct timespec*) __POSIX_NO_SIGNALS;
  int
  sigqueue (pid_t, int, const union sigval) __POSIX_NO_SIGNALS;
#endif

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SYS_SIGNAL_H_ */

// ----------------------------------------------------------------------------
