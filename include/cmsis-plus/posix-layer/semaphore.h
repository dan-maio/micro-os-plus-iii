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

#ifndef CMSIS_PLUS_POSIX_LAYER_SEMAPHORE_H_
#define CMSIS_PLUS_POSIX_LAYER_SEMAPHORE_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

#include <time.h>

/**
 * @file
 * @brief The semaphore functions of the POSIX layer.
 *
 * @details
 * The semaphores are unnamed; `sem_open()`, `sem_close()`, and
 * `sem_unlink()` are not implemented, and fail with `ENOSYS`. A semaphore
 * holds an `os::rtos::semaphore`, and its maximum value is
 * `SEM_VALUE_MAX`. The functions return zero, or -1 with `errno` set.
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

  __posix_sem_t*
  __posix_sem_open (const char* name, int oflag, ...);

  int
  __posix_sem_close (__posix_sem_t* sem);

  int
  __posix_sem_unlink (const char* name);

  int
  __posix_sem_init (__posix_sem_t* sem, int pshared, unsigned int value);

  int
  __posix_sem_destroy (__posix_sem_t* sem);

  int
  __posix_sem_wait (__posix_sem_t* sem);

  int
  __posix_sem_trywait (__posix_sem_t* sem);

  int
  __posix_sem_post (__posix_sem_t* sem);

  int
  __posix_sem_getvalue (__posix_sem_t* sem, int* sval);

  int
  __posix_sem_timedwait (__posix_sem_t* sem, const struct timespec* abstime);

  int
  __posix_sem_clockwait (__posix_sem_t* sem, clockid_t clock_id,
                         const struct timespec* abstime);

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

#endif /* CMSIS_PLUS_POSIX_LAYER_SEMAPHORE_H_ */

// ----------------------------------------------------------------------------
