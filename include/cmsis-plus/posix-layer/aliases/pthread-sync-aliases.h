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

#ifndef CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_SYNC_ALIASES_H_
#define CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_SYNC_ALIASES_H_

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

  int __attribute__ ((weak, alias ("__posix_pthread_barrierattr_init")))
  pthread_barrierattr_init (pthread_barrierattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_barrierattr_destroy")))
  pthread_barrierattr_destroy (pthread_barrierattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_barrierattr_getpshared")))
  pthread_barrierattr_getpshared (const pthread_barrierattr_t* attr,
                                  int* pshared);

  int __attribute__ ((weak, alias ("__posix_pthread_barrierattr_setpshared")))
  pthread_barrierattr_setpshared (pthread_barrierattr_t* attr, int pshared);

  int __attribute__ ((weak, alias ("__posix_pthread_barrier_init")))
  pthread_barrier_init (pthread_barrier_t* barrier,
                        const pthread_barrierattr_t* attr, unsigned int count);

  int __attribute__ ((weak, alias ("__posix_pthread_barrier_destroy")))
  pthread_barrier_destroy (pthread_barrier_t* barrier);

  int __attribute__ ((weak, alias ("__posix_pthread_barrier_wait")))
  pthread_barrier_wait (pthread_barrier_t* barrier);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlockattr_init")))
  pthread_rwlockattr_init (pthread_rwlockattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlockattr_destroy")))
  pthread_rwlockattr_destroy (pthread_rwlockattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlockattr_getpshared")))
  pthread_rwlockattr_getpshared (const pthread_rwlockattr_t* attr,
                                 int* pshared);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlockattr_setpshared")))
  pthread_rwlockattr_setpshared (pthread_rwlockattr_t* attr, int pshared);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_init")))
  pthread_rwlock_init (pthread_rwlock_t* rwlock,
                       const pthread_rwlockattr_t* attr);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_destroy")))
  pthread_rwlock_destroy (pthread_rwlock_t* rwlock);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_rdlock")))
  pthread_rwlock_rdlock (pthread_rwlock_t* rwlock);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_tryrdlock")))
  pthread_rwlock_tryrdlock (pthread_rwlock_t* rwlock);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_timedrdlock")))
  pthread_rwlock_timedrdlock (pthread_rwlock_t* rwlock,
                              const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_clockrdlock")))
  pthread_rwlock_clockrdlock (pthread_rwlock_t* rwlock, clockid_t clock_id,
                              const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_wrlock")))
  pthread_rwlock_wrlock (pthread_rwlock_t* rwlock);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_trywrlock")))
  pthread_rwlock_trywrlock (pthread_rwlock_t* rwlock);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_timedwrlock")))
  pthread_rwlock_timedwrlock (pthread_rwlock_t* rwlock,
                              const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_clockwrlock")))
  pthread_rwlock_clockwrlock (pthread_rwlock_t* rwlock, clockid_t clock_id,
                              const struct timespec* abstime);

  int __attribute__ ((weak, alias ("__posix_pthread_rwlock_unlock")))
  pthread_rwlock_unlock (pthread_rwlock_t* rwlock);

  int __attribute__ ((weak, alias ("__posix_pthread_spin_init")))
  pthread_spin_init (pthread_spinlock_t* lock, int pshared);

  int __attribute__ ((weak, alias ("__posix_pthread_spin_destroy")))
  pthread_spin_destroy (pthread_spinlock_t* lock);

  int __attribute__ ((weak, alias ("__posix_pthread_spin_lock")))
  pthread_spin_lock (pthread_spinlock_t* lock);

  int __attribute__ ((weak, alias ("__posix_pthread_spin_trylock")))
  pthread_spin_trylock (pthread_spinlock_t* lock);

  int __attribute__ ((weak, alias ("__posix_pthread_spin_unlock")))
  pthread_spin_unlock (pthread_spinlock_t* lock);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_ALIASES_PTHREAD_SYNC_ALIASES_H_ */

// ----------------------------------------------------------------------------
