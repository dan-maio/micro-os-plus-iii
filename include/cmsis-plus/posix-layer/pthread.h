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

#ifndef CMSIS_PLUS_POSIX_LAYER_PTHREAD_H_
#define CMSIS_PLUS_POSIX_LAYER_PTHREAD_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

#include <sched.h>
#include <stdio.h>
#include <sys/types.h>
#include <time.h>

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief Declarations of the thread functions of the POSIX layer.
 *
 * @details
 * The functions have the names of the POSIX functions, prefixed with
 * `__posix_`; see `types.h` for the reasons. The documentation of a
 * function lists its differences from the standard.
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
   * @name Mutex attributes
   * @{
   */

  int
  __posix_pthread_mutexattr_init (__posix_pthread_mutexattr_t* attr);

  int
  __posix_pthread_mutexattr_destroy (__posix_pthread_mutexattr_t* attr);

  int
  __posix_pthread_mutexattr_gettype (const __posix_pthread_mutexattr_t* attr,
                                     int* type);

  int
  __posix_pthread_mutexattr_settype (__posix_pthread_mutexattr_t* attr,
                                     int type);

  int
  __posix_pthread_mutexattr_getprotocol (
      const __posix_pthread_mutexattr_t* attr, int* protocol);

  int
  __posix_pthread_mutexattr_setprotocol (__posix_pthread_mutexattr_t* attr,
                                         int protocol);

  /**
   * @}
   */

  /**
   * @name Mutexes
   * @{
   */

  int
  __posix_pthread_mutexattr_getrobust (const __posix_pthread_mutexattr_t* attr,
                                       int* robust);

  int
  __posix_pthread_mutexattr_setrobust (__posix_pthread_mutexattr_t* attr,
                                       int robust);

  int
  __posix_pthread_mutexattr_getprioceiling (
      const __posix_pthread_mutexattr_t* attr, int* prioceiling);

  int
  __posix_pthread_mutexattr_setprioceiling (__posix_pthread_mutexattr_t* attr,
                                            int prioceiling);

  int
  __posix_pthread_mutex_getprioceiling (const __posix_pthread_mutex_t* mutex,
                                        int* prioceiling);

  int
  __posix_pthread_mutex_setprioceiling (__posix_pthread_mutex_t* mutex,
                                        int prioceiling, int* old_ceiling);

  int
  __posix_pthread_mutex_consistent (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_init (__posix_pthread_mutex_t* mutex,
                              const __posix_pthread_mutexattr_t* attr);

  int
  __posix_pthread_mutex_destroy (__posix_pthread_mutex_t* mutex);

  /*
   * The locks of the streams, declared by `<stdio.h>`; where the streams
   * have no locks, as on a host, they are not implemented, set `errno` to
   * `ENOSYS`, and do not lock.
   */

  void
  __posix_flockfile (FILE* file);

  int
  __posix_ftrylockfile (FILE* file);

  void
  __posix_funlockfile (FILE* file);

  int
  __posix_pthread_mutex_lock (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_trylock (__posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_mutex_unlock (__posix_pthread_mutex_t* mutex);

  /**
   * @brief Lock a mutex, waiting until an absolute `CLOCK_REALTIME` time.
   * @param [in,out] mutex Pointer to the mutex.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The mutex was locked.
   * @retval ETIMEDOUT The mutex could not be locked before the deadline.
   * @retval EINVAL A pointer is null, the mutex was destroyed, or the
   *  deadline is not valid and the mutex could not be locked at once.
   * @retval EDEADLK The mutex is error-checking, and is already owned by
   *  the calling thread.
   *
   * @details
   * Same as `__posix_pthread_mutex_clocklock()` with `CLOCK_REALTIME`.
   */
  int
  __posix_pthread_mutex_timedlock (__posix_pthread_mutex_t* mutex,
                                   const struct timespec* abstime);

  /**
   * @brief Lock a mutex, waiting until an absolute time of a clock.
   * @param [in,out] mutex Pointer to the mutex.
   * @param [in] clock_id The clock of the deadline, `CLOCK_REALTIME` or
   *  `CLOCK_MONOTONIC`.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The mutex was locked.
   * @retval ETIMEDOUT The mutex could not be locked before the deadline.
   * @retval EINVAL A pointer is null, the mutex was destroyed, the clock
   *  is not supported, or the deadline is not valid and the mutex could
   *  not be locked at once.
   * @retval EDEADLK The mutex is error-checking, and is already owned by
   *  the calling thread.
   *
   * @details
   * The mutex is tried first, so the deadline is not checked when it can be
   * locked at once. Otherwise the deadline is converted to the time stamp
   * of `sysclock`, rounded up to a whole tick, and the function waits
   * until it, without returning `EINTR`.
   */
  int
  __posix_pthread_mutex_clocklock (__posix_pthread_mutex_t* mutex,
                                   clockid_t clock_id,
                                   const struct timespec* abstime);

  /**
   * @}
   */

  /**
   * @name Thread attributes
   * @{
   */

  int
  __posix_pthread_attr_init (__posix_pthread_attr_t* attr);

  int
  __posix_pthread_attr_destroy (__posix_pthread_attr_t* attr);

  int
  __posix_pthread_attr_getdetachstate (const __posix_pthread_attr_t* attr,
                                       int* detachstate);

  int
  __posix_pthread_attr_setdetachstate (__posix_pthread_attr_t* attr,
                                       int detachstate);

  int
  __posix_pthread_attr_getschedparam (const __posix_pthread_attr_t* attr,
                                      struct sched_param* param);

  int
  __posix_pthread_attr_setschedparam (__posix_pthread_attr_t* attr,
                                      const struct sched_param* param);

  int
  __posix_pthread_attr_getschedpolicy (const __posix_pthread_attr_t* attr,
                                       int* policy);

  int
  __posix_pthread_attr_setschedpolicy (__posix_pthread_attr_t* attr,
                                       int policy);

  int
  __posix_pthread_attr_getinheritsched (const __posix_pthread_attr_t* attr,
                                        int* inheritsched);

  int
  __posix_pthread_attr_setinheritsched (__posix_pthread_attr_t* attr,
                                        int inheritsched);

  int
  __posix_pthread_attr_getscope (const __posix_pthread_attr_t* attr,
                                 int* scope);

  int
  __posix_pthread_attr_setscope (__posix_pthread_attr_t* attr, int scope);

  int
  __posix_pthread_attr_getstacksize (const __posix_pthread_attr_t* attr,
                                     size_t* stacksize);

  int
  __posix_pthread_attr_setstacksize (__posix_pthread_attr_t* attr,
                                     size_t stacksize);

  int
  __posix_pthread_attr_getstack (const __posix_pthread_attr_t* attr,
                                 void** stackaddr, size_t* stacksize);

  int
  __posix_pthread_attr_setstack (__posix_pthread_attr_t* attr, void* stackaddr,
                                 size_t stacksize);

  int
  __posix_pthread_attr_getguardsize (const __posix_pthread_attr_t* attr,
                                     size_t* guardsize);

  int
  __posix_pthread_attr_setguardsize (__posix_pthread_attr_t* attr,
                                     size_t guardsize);

  /**
   * @}
   */

  /**
   * @name Threads
   * @{
   */

  int
  __posix_pthread_create (__posix_pthread_t* thread,
                          const __posix_pthread_attr_t* attr,
                          void* (*start_routine) (void*), void* arg);

  int
  __posix_pthread_detach (__posix_pthread_t thread);

  int
  __posix_pthread_equal (__posix_pthread_t thread1, __posix_pthread_t thread2);

  void
  __posix_pthread_exit (void* value_ptr) __attribute__ ((noreturn));

  int
  __posix_pthread_join (__posix_pthread_t thread, void** value_ptr);

  __posix_pthread_t
  __posix_pthread_self (void);

  int
  __posix_pthread_getschedparam (__posix_pthread_t thread, int* policy,
                                 struct sched_param* param);

  int
  __posix_pthread_getcpuclockid (__posix_pthread_t thread,
                                 clockid_t* clock_id);

  int
  __posix_pthread_setschedparam (__posix_pthread_t thread, int policy,
                                 const struct sched_param* param);

  int
  __posix_pthread_setschedprio (__posix_pthread_t thread, int prio);

  int
  __posix_pthread_getconcurrency (void);

  int
  __posix_pthread_setconcurrency (int new_level);

  int
  __posix_pthread_once (__posix_pthread_once_t* once_control,
                        void (*init_routine) (void));

  int
  __posix_pthread_atfork (void (*prepare) (void), void (*parent) (void),
                          void (*child) (void));

  /**
   * @}
   */

  /**
   * @name Condition variable attributes
   * @{
   */

  int
  __posix_pthread_condattr_init (__posix_pthread_condattr_t* attr);

  int
  __posix_pthread_condattr_destroy (__posix_pthread_condattr_t* attr);

  int
  __posix_pthread_condattr_getclock (const __posix_pthread_condattr_t* attr,
                                     clockid_t* clock_id);

  int
  __posix_pthread_condattr_setclock (__posix_pthread_condattr_t* attr,
                                     clockid_t clock_id);

  /**
   * @}
   */

  /**
   * @name Condition variables
   * @{
   */

  int
  __posix_pthread_cond_init (__posix_pthread_cond_t* cond,
                             const __posix_pthread_condattr_t* attr);

  int
  __posix_pthread_cond_destroy (__posix_pthread_cond_t* cond);

  int
  __posix_pthread_cond_signal (__posix_pthread_cond_t* cond);

  int
  __posix_pthread_cond_broadcast (__posix_pthread_cond_t* cond);

  int
  __posix_pthread_cond_wait (__posix_pthread_cond_t* cond,
                             __posix_pthread_mutex_t* mutex);

  int
  __posix_pthread_cond_timedwait (__posix_pthread_cond_t* cond,
                                  __posix_pthread_mutex_t* mutex,
                                  const struct timespec* abstime);

  int
  __posix_pthread_cond_clockwait (__posix_pthread_cond_t* cond,
                                  __posix_pthread_mutex_t* mutex,
                                  clockid_t clock_id,
                                  const struct timespec* abstime);

  /**
   * @}
   */

  /**
   * @name Thread-specific data, barriers, read-write locks, and spin locks
   * @{
   */

  int
  __posix_pthread_key_create (__posix_pthread_key_t* key,
                              void (*destructor) (void*));

  int
  __posix_pthread_key_delete (__posix_pthread_key_t key);

  void*
  __posix_pthread_getspecific (__posix_pthread_key_t key);

  int
  __posix_pthread_setspecific (__posix_pthread_key_t key, const void* value);

  int
  __posix_pthread_barrierattr_init (__posix_pthread_barrierattr_t* attr);

  int
  __posix_pthread_barrierattr_destroy (__posix_pthread_barrierattr_t* attr);

  int
  __posix_pthread_barrierattr_getpshared (
      const __posix_pthread_barrierattr_t* attr, int* pshared);

  int
  __posix_pthread_barrierattr_setpshared (__posix_pthread_barrierattr_t* attr,
                                          int pshared);

  int
  __posix_pthread_barrier_init (__posix_pthread_barrier_t* barrier,
                                const __posix_pthread_barrierattr_t* attr,
                                unsigned int count);

  int
  __posix_pthread_barrier_destroy (__posix_pthread_barrier_t* barrier);

  int
  __posix_pthread_barrier_wait (__posix_pthread_barrier_t* barrier);

  int
  __posix_pthread_rwlockattr_init (__posix_pthread_rwlockattr_t* attr);

  int
  __posix_pthread_rwlockattr_destroy (__posix_pthread_rwlockattr_t* attr);

  int
  __posix_pthread_rwlockattr_getpshared (
      const __posix_pthread_rwlockattr_t* attr, int* pshared);

  int
  __posix_pthread_rwlockattr_setpshared (__posix_pthread_rwlockattr_t* attr,
                                         int pshared);

  int
  __posix_pthread_rwlock_init (__posix_pthread_rwlock_t* rwlock,
                               const __posix_pthread_rwlockattr_t* attr);

  int
  __posix_pthread_rwlock_destroy (__posix_pthread_rwlock_t* rwlock);

  int
  __posix_pthread_rwlock_rdlock (__posix_pthread_rwlock_t* rwlock);

  int
  __posix_pthread_rwlock_tryrdlock (__posix_pthread_rwlock_t* rwlock);

  int
  __posix_pthread_rwlock_timedrdlock (__posix_pthread_rwlock_t* rwlock,
                                      const struct timespec* abstime);

  int
  __posix_pthread_rwlock_clockrdlock (__posix_pthread_rwlock_t* rwlock,
                                      clockid_t clock_id,
                                      const struct timespec* abstime);

  int
  __posix_pthread_rwlock_wrlock (__posix_pthread_rwlock_t* rwlock);

  int
  __posix_pthread_rwlock_trywrlock (__posix_pthread_rwlock_t* rwlock);

  int
  __posix_pthread_rwlock_timedwrlock (__posix_pthread_rwlock_t* rwlock,
                                      const struct timespec* abstime);

  int
  __posix_pthread_rwlock_clockwrlock (__posix_pthread_rwlock_t* rwlock,
                                      clockid_t clock_id,
                                      const struct timespec* abstime);

  int
  __posix_pthread_rwlock_unlock (__posix_pthread_rwlock_t* rwlock);

  int
  __posix_pthread_spin_init (__posix_pthread_spinlock_t* lock, int pshared);

  int
  __posix_pthread_spin_destroy (__posix_pthread_spinlock_t* lock);

  int
  __posix_pthread_spin_lock (__posix_pthread_spinlock_t* lock);

  int
  __posix_pthread_spin_trylock (__posix_pthread_spinlock_t* lock);

  int
  __posix_pthread_spin_unlock (__posix_pthread_spinlock_t* lock);

  /**
   * @name Cancellation and cleanup handlers
   * @{
   */

  int
  __posix_pthread_cancel (__posix_pthread_t thread);

  int
  __posix_pthread_setcancelstate (int state, int* oldstate);

  int
  __posix_pthread_setcanceltype (int type, int* oldtype);

  void
  __posix_pthread_testcancel (void);

  void
  __posix_pthread_cleanup_push (__posix_pthread_cleanup_t* node,
                                void (*routine) (void*), void* arg);

  void
  __posix_pthread_cleanup_pop (__posix_pthread_cleanup_t* node, int execute);

  /**
   * @}
   */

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

#endif /* CMSIS_PLUS_POSIX_LAYER_PTHREAD_H_ */

// ----------------------------------------------------------------------------
