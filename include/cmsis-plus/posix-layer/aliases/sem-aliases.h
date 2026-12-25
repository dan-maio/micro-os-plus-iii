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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_SEM_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_SEM_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <cmsis-plus/posix-layer/standard/semaphore.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  sem_t* __attribute__ ((weak, alias ("__posix_sem_open")))
  sem_open (const char* name, int oflag, ...);

  int __attribute__ ((weak, alias ("__posix_sem_close")))
  sem_close (sem_t* sem);

  int __attribute__ ((weak, alias ("__posix_sem_unlink")))
  sem_unlink (const char* name);

  int __attribute__ ((weak, alias ("__posix_sem_init")))
  sem_init (sem_t* sem, int pshared, unsigned int value);

  int __attribute__ ((weak, alias ("__posix_sem_destroy")))
  sem_destroy (sem_t* sem);

  int __attribute__ ((weak, alias ("__posix_sem_wait")))
  sem_wait (sem_t* sem);

  int __attribute__ ((weak, alias ("__posix_sem_trywait")))
  sem_trywait (sem_t* sem);

  int __attribute__ ((weak, alias ("__posix_sem_post")))
  sem_post (sem_t* sem);

  int __attribute__ ((weak, alias ("__posix_sem_getvalue")))
  sem_getvalue (sem_t* sem, int* sval);

  int __attribute__ ((weak, alias ("__posix_sem_timedwait")))
  sem_timedwait (sem_t* sem, const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_sem_clockwait")))
  sem_clockwait (sem_t* sem, clockid_t clock_id,
                 const struct timespec* abstime);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_SEM_ALIASES_H_ */

// ----------------------------------------------------------------------------
