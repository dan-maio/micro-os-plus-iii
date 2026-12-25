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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_SEMAPHORE_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_SEMAPHORE_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/os-versions.h>

/**
 * @file
 * @brief The `<semaphore.h>` header of the POSIX layer.
 *
 * @details
 * Newlib has no such header, so, when the layer is enabled, this header
 * defines the type and the functions, which are weak aliases of the
 * prefixed functions of the layer. On a host, the header of the host is
 * used.
 */

#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------

#include <sys/types.h>
#include <time.h>

#include <cmsis-plus/posix-layer/types.h>

#define SEM_VALUE_MAX __POSIX_SEM_VALUE_MAX
#if defined(__cplusplus)
#define SEM_FAILED (static_cast<sem_t*> (nullptr))
#else
#define SEM_FAILED ((sem_t*)0)
#endif // defined(__cplusplus)

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#if defined(__cplusplus) // The option is known only to the C++ compiler.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__cplusplus)
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  typedef __posix_sem_t sem_t;

  sem_t*
  sem_open (const char* name, int oflag, ...);

  int
  sem_close (sem_t* sem);

  int
  sem_unlink (const char* name);

  int
  sem_init (sem_t* sem, int pshared, unsigned int value);

  int
  sem_destroy (sem_t* sem);

  int
  sem_wait (sem_t* sem);

  int
  sem_trywait (sem_t* sem);

  int
  sem_post (sem_t* sem);

  int
  sem_getvalue (sem_t* sem, int* sval);

  int
  sem_timedwait (sem_t* sem, const struct timespec* abstime);

  int
  sem_clockwait (sem_t* sem, clockid_t clock_id,
                 const struct timespec* abstime);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-include-next"
#endif
#include_next <semaphore.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_SEMAPHORE_H_ */

// ----------------------------------------------------------------------------
