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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_TIMER_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_TIMER_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <signal.h>
#include <sys/types.h>
#include <time.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  int __attribute__ ((weak, alias ("__posix_nanosleep")))
  nanosleep (const struct timespec* rqtp, struct timespec* rmtp);

  int __attribute__ ((weak, alias ("__posix_clock_nanosleep")))
  clock_nanosleep (clockid_t clock_id, int flags, const struct timespec* rqtp,
                   struct timespec* rmtp);

  int __attribute__ ((weak, alias ("__posix_timer_create")))
  timer_create (clockid_t clock_id, struct sigevent* evp, timer_t* timerid);

  int __attribute__ ((weak, alias ("__posix_timer_delete")))
  timer_delete (timer_t timerid);

  int __attribute__ ((weak, alias ("__posix_timer_settime")))
  timer_settime (timer_t timerid, int flags, const struct itimerspec* value,
                 struct itimerspec* ovalue);

  int __attribute__ ((weak, alias ("__posix_timer_gettime")))
  timer_gettime (timer_t timerid, struct itimerspec* value);

  int __attribute__ ((weak, alias ("__posix_timer_getoverrun")))
  timer_getoverrun (timer_t timerid);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_TIMER_ALIASES_H_ */

// ----------------------------------------------------------------------------
