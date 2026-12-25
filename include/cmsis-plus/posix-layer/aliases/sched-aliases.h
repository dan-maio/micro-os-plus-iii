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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_SCHED_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_SCHED_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <cmsis-plus/posix-layer/standard/sched.h>
#include <cmsis-plus/posix-layer/standard/sys/mman.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  int __attribute__ ((weak, alias ("__posix_sched_yield")))
  sched_yield (void);

  int __attribute__ ((weak, alias ("__posix_sched_get_priority_max")))
  sched_get_priority_max (int policy);

  int __attribute__ ((weak, alias ("__posix_sched_get_priority_min")))
  sched_get_priority_min (int policy);

  int __attribute__ ((weak, alias ("__posix_sched_rr_get_interval")))
  sched_rr_get_interval (pid_t pid, struct timespec* interval);
  int __attribute__ ((weak, alias ("__posix_mlock")))
  mlock (const void* addr, size_t len);

  int __attribute__ ((weak, alias ("__posix_munlock")))
  munlock (const void* addr, size_t len);

  int __attribute__ ((weak, alias ("__posix_mlockall")))
  mlockall (int flags);

  int __attribute__ ((weak, alias ("__posix_munlockall")))
  munlockall (void);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_SCHED_ALIASES_H_ */

// ----------------------------------------------------------------------------
