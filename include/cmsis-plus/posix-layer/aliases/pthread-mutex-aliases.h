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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_MUTEX_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_MUTEX_ALIASES_H_

// ----------------------------------------------------------------------------

// The aliases must be in the same compilation unit as the names they
// alias, so this header is included at the end of the source file, for
// the cross builds with a hosted C library.

#include <cmsis-plus/posix-layer/standard/pthread.h>

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_init")))
  pthread_mutex_init (pthread_mutex_t* mutex, const pthread_mutexattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_destroy")))
  pthread_mutex_destroy (pthread_mutex_t* mutex);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_lock")))
  pthread_mutex_lock (pthread_mutex_t* mutex);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_trylock")))
  pthread_mutex_trylock (pthread_mutex_t* mutex);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_timedlock")))
  pthread_mutex_timedlock (pthread_mutex_t* mutex,
                           const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_clocklock")))
  pthread_mutex_clocklock (pthread_mutex_t* mutex, clockid_t clock_id,
                           const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_getprioceiling")))
  pthread_mutex_getprioceiling (const pthread_mutex_t* mutex,
                                int* prioceiling);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_setprioceiling")))
  pthread_mutex_setprioceiling (pthread_mutex_t* mutex, int prioceiling,
                                int* old_ceiling);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_consistent")))
  pthread_mutex_consistent (pthread_mutex_t* mutex);

  int __attribute__ ((weak, alias ("__posix_pthread_mutex_unlock")))
  pthread_mutex_unlock (pthread_mutex_t* mutex);
  void __attribute__ ((weak, alias ("__posix_flockfile")))
  flockfile (FILE* file);

  int __attribute__ ((weak, alias ("__posix_ftrylockfile")))
  ftrylockfile (FILE* file);

  void __attribute__ ((weak, alias ("__posix_funlockfile")))
  funlockfile (FILE* file);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_MUTEX_ALIASES_H_ */

// ----------------------------------------------------------------------------
