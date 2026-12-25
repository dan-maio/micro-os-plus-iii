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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_CLOCK_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_CLOCK_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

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

  int __attribute__ ((weak, alias ("__posix_clock_gettime")))
  clock_gettime (clockid_t clock_id, struct timespec* tp);

  int __attribute__ ((weak, alias ("__posix_clock_getres")))
  clock_getres (clockid_t clock_id, struct timespec* res);

  int __attribute__ ((weak, alias ("__posix_clock_settime")))
  clock_settime (clockid_t clock_id, const struct timespec* tp);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_CLOCK_ALIASES_H_ */

// ----------------------------------------------------------------------------
