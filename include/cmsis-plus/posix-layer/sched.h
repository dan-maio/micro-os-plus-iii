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

#ifndef CMSIS_PLUS_POSIX_LAYER_SCHED_H_
#define CMSIS_PLUS_POSIX_LAYER_SCHED_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

#include <stddef.h>
#include <sys/types.h>
#include <time.h>

/**
 * @file
 * @brief The scheduling functions of the POSIX layer.
 *
 * @details
 * The policies `SCHED_OTHER`, `SCHED_FIFO`, and `SCHED_RR` are accepted;
 * the threads of `SCHED_FIFO` have no time slices, the others share their
 * priority in time slices. The functions return zero or
 * the value, or -1 with `errno` set.
 */

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) && defined(__cplusplus) // GCC C++ only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @name The functions of the layer
   * @{
   */

  int
  __posix_sched_yield (void);

  int
  __posix_sched_get_priority_max (int policy);

  int
  __posix_sched_get_priority_min (int policy);

  /*
   * The memory locking functions, declared by `<sys/mman.h>`; not
   * implemented, they fail with `ENOSYS`.
   */

  int
  __posix_mlock (const void* addr, size_t len);

  int
  __posix_munlock (const void* addr, size_t len);

  int
  __posix_mlockall (int flags);

  int
  __posix_munlockall (void);

  int
  __posix_sched_rr_get_interval (pid_t pid, struct timespec* interval);

  /**
   * @}
   */

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_SCHED_H_ */

// ----------------------------------------------------------------------------
