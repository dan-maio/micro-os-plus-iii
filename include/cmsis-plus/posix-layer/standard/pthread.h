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

#ifndef CMSIS_PLUS_POSIX_LAYER_STANDARD_PTHREAD_H_
#define CMSIS_PLUS_POSIX_LAYER_STANDARD_PTHREAD_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

/**
 * @file
 * @brief The `<pthread.h>` header of the POSIX layer.
 *
 * @details
 * Newlib declares no `pthread_*` function, so, when the layer is enabled,
 * this header declares the supported ones under the standard names, which
 * are weak aliases of the prefixed functions of the layer. When the layer
 * is not enabled, it forwards to the header of the toolchain.
 */

#include <cmsis-plus/os-versions.h>

// On a host, the C library defines the standard names, and the tests use
// `posix-layer/redefinitions.h`, so the header of the host is used.
#if defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------

#include <sched.h>
#include <sys/_pthreadtypes.h>
#include <sys/types.h>
#include <time.h>

#include <cmsis-plus/posix-layer/types.h>

#ifndef _POSIX_THREAD_PRIO_INHERIT
#define _POSIX_THREAD_PRIO_INHERIT 200809L
#endif

#define PTHREAD_MUTEX_INITIALIZER __POSIX_PTHREAD_MUTEX_INITIALIZER
#undef PTHREAD_NULL
#undef PTHREAD_CANCELED
#undef PTHREAD_CANCEL_ENABLE
#undef PTHREAD_CANCEL_DISABLE
#undef PTHREAD_CANCEL_DEFERRED
#undef PTHREAD_CANCEL_ASYNCHRONOUS
#define PTHREAD_NULL __POSIX_PTHREAD_NULL
#define PTHREAD_CANCELED __POSIX_PTHREAD_CANCELED
#define PTHREAD_CANCEL_ENABLE __POSIX_PTHREAD_CANCEL_ENABLE
#define PTHREAD_CANCEL_DISABLE __POSIX_PTHREAD_CANCEL_DISABLE
#define PTHREAD_CANCEL_DEFERRED __POSIX_PTHREAD_CANCEL_DEFERRED
#define PTHREAD_CANCEL_ASYNCHRONOUS __POSIX_PTHREAD_CANCEL_ASYNCHRONOUS

// The handler is on the stack of the caller; the two macros must be used in
// the same block, as required by POSIX.
#define pthread_cleanup_push(routine, arg) \
  do \
    { \
      _Pragma ("GCC diagnostic push") \
          _Pragma ("GCC diagnostic ignored \"-Wshadow\"") \
              __posix_pthread_cleanup_t posix_cleanup_node_; \
      _Pragma ("GCC diagnostic pop") __posix_pthread_cleanup_push ( \
          &posix_cleanup_node_, (routine), (arg))
#define pthread_cleanup_pop(execute) \
  __posix_pthread_cleanup_pop (&posix_cleanup_node_, (execute)); \
  } \
  while (0)

#define PTHREAD_RWLOCK_INITIALIZER __POSIX_PTHREAD_RWLOCK_INITIALIZER
#undef PTHREAD_BARRIER_SERIAL_THREAD
#define PTHREAD_BARRIER_SERIAL_THREAD __POSIX_PTHREAD_BARRIER_SERIAL_THREAD
#undef PTHREAD_PROCESS_PRIVATE
#undef PTHREAD_PROCESS_SHARED
#define PTHREAD_PROCESS_PRIVATE __POSIX_PTHREAD_PROCESS_PRIVATE
#define PTHREAD_PROCESS_SHARED __POSIX_PTHREAD_PROCESS_SHARED

#define PTHREAD_MUTEX_NORMAL __POSIX_PTHREAD_MUTEX_NORMAL
#define PTHREAD_MUTEX_ERRORCHECK __POSIX_PTHREAD_MUTEX_ERRORCHECK
#define PTHREAD_MUTEX_RECURSIVE __POSIX_PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_DEFAULT __POSIX_PTHREAD_MUTEX_DEFAULT

#define PTHREAD_MUTEX_STALLED __POSIX_PTHREAD_MUTEX_STALLED
#define PTHREAD_MUTEX_ROBUST __POSIX_PTHREAD_MUTEX_ROBUST

#ifndef SCHED_OTHER
#define SCHED_OTHER __POSIX_SCHED_OTHER
#endif
#ifndef SCHED_FIFO
#define SCHED_FIFO __POSIX_SCHED_FIFO
#endif
#ifndef SCHED_RR
#define SCHED_RR __POSIX_SCHED_RR
#endif

#define PTHREAD_COND_INITIALIZER __POSIX_PTHREAD_COND_INITIALIZER
#define PTHREAD_ONCE_INIT __POSIX_PTHREAD_ONCE_INIT

#undef PTHREAD_CREATE_JOINABLE
#undef PTHREAD_CREATE_DETACHED
#undef PTHREAD_INHERIT_SCHED
#undef PTHREAD_EXPLICIT_SCHED
#undef PTHREAD_SCOPE_SYSTEM
#undef PTHREAD_SCOPE_PROCESS
#define PTHREAD_CREATE_JOINABLE __POSIX_PTHREAD_CREATE_JOINABLE
#define PTHREAD_CREATE_DETACHED __POSIX_PTHREAD_CREATE_DETACHED
#define PTHREAD_INHERIT_SCHED __POSIX_PTHREAD_INHERIT_SCHED
#define PTHREAD_EXPLICIT_SCHED __POSIX_PTHREAD_EXPLICIT_SCHED
#define PTHREAD_SCOPE_SYSTEM __POSIX_PTHREAD_SCOPE_SYSTEM
#define PTHREAD_SCOPE_PROCESS __POSIX_PTHREAD_SCOPE_PROCESS

#define PTHREAD_PRIO_NONE __POSIX_PTHREAD_PRIO_NONE
#define PTHREAD_PRIO_INHERIT __POSIX_PTHREAD_PRIO_INHERIT
#define PTHREAD_PRIO_PROTECT __POSIX_PTHREAD_PRIO_PROTECT

#pragma GCC diagnostic push
#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic ignored "-Wredundant-decls"
#if defined(__cplusplus) // The option is known only to the C++ compiler.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__cplusplus)
#endif // defined(__GNUC__) && !defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  int
  pthread_mutexattr_init (pthread_mutexattr_t* attr);

  int
  pthread_mutexattr_destroy (pthread_mutexattr_t* attr);

  int
  pthread_mutexattr_gettype (const pthread_mutexattr_t* attr, int* type);

  int
  pthread_mutexattr_settype (pthread_mutexattr_t* attr, int type);

  int
  pthread_mutexattr_getprotocol (const pthread_mutexattr_t* attr,
                                 int* protocol);

  int
  pthread_mutexattr_setprotocol (pthread_mutexattr_t* attr, int protocol);

  int
  pthread_mutexattr_getrobust (const pthread_mutexattr_t* attr, int* robust);

  int
  pthread_mutexattr_setrobust (pthread_mutexattr_t* attr, int robust);

  int
  pthread_mutexattr_getprioceiling (const pthread_mutexattr_t* attr,
                                    int* prioceiling);

  int
  pthread_mutexattr_setprioceiling (pthread_mutexattr_t* attr,
                                    int prioceiling);

  int
  pthread_mutex_getprioceiling (const pthread_mutex_t* mutex,
                                int* prioceiling);

  int
  pthread_mutex_setprioceiling (pthread_mutex_t* mutex, int prioceiling,
                                int* old_ceiling);

  int
  pthread_mutex_consistent (pthread_mutex_t* mutex);

  int
  pthread_attr_init (pthread_attr_t* attr);

  int
  pthread_attr_destroy (pthread_attr_t* attr);

  int
  pthread_attr_getdetachstate (const pthread_attr_t* attr, int* detachstate);

  int
  pthread_attr_setdetachstate (pthread_attr_t* attr, int detachstate);

  int
  pthread_attr_getschedparam (const pthread_attr_t* attr,
                              struct sched_param* param);

  int
  pthread_attr_setschedparam (pthread_attr_t* attr,
                              const struct sched_param* param);

  int
  pthread_attr_getschedpolicy (const pthread_attr_t* attr, int* policy);

  int
  pthread_attr_setschedpolicy (pthread_attr_t* attr, int policy);

  int
  pthread_attr_getinheritsched (const pthread_attr_t* attr, int* inheritsched);

  int
  pthread_attr_setinheritsched (pthread_attr_t* attr, int inheritsched);

  int
  pthread_attr_getscope (const pthread_attr_t* attr, int* scope);

  int
  pthread_attr_setscope (pthread_attr_t* attr, int scope);

  int
  pthread_attr_getstacksize (const pthread_attr_t* attr, size_t* stacksize);

  int
  pthread_attr_setstacksize (pthread_attr_t* attr, size_t stacksize);

  int
  pthread_attr_getstack (const pthread_attr_t* attr, void** stackaddr,
                         size_t* stacksize);

  int
  pthread_attr_setstack (pthread_attr_t* attr, void* stackaddr,
                         size_t stacksize);

  int
  pthread_attr_getguardsize (const pthread_attr_t* attr, size_t* guardsize);

  int
  pthread_attr_setguardsize (pthread_attr_t* attr, size_t guardsize);

  int
  pthread_create (pthread_t* thread, const pthread_attr_t* attr,
                  void* (*start_routine) (void*), void* arg);

  int
  pthread_detach (pthread_t thread);

  int
  pthread_equal (pthread_t thread1, pthread_t thread2);

  void
  pthread_exit (void* value_ptr) __attribute__ ((noreturn));

  int
  pthread_join (pthread_t thread, void** value_ptr);

  pthread_t
  pthread_self (void);

  int
  pthread_getschedparam (pthread_t thread, int* policy,
                         struct sched_param* param);

  int
  pthread_getcpuclockid (pthread_t thread, clockid_t* clock_id);

  int
  pthread_setschedparam (pthread_t thread, int policy,
                         const struct sched_param* param);

  int
  pthread_setschedprio (pthread_t thread, int prio);

  int
  pthread_getconcurrency (void);

  int
  pthread_setconcurrency (int new_level);

  int
  pthread_once (pthread_once_t* once_control, void (*init_routine) (void));

  int
  pthread_atfork (void (*prepare) (void), void (*parent) (void),
                  void (*child) (void));

  int
  pthread_condattr_init (pthread_condattr_t* attr);

  int
  pthread_condattr_destroy (pthread_condattr_t* attr);

  int
  pthread_condattr_getclock (const pthread_condattr_t* attr,
                             clockid_t* clock_id);

  int
  pthread_condattr_setclock (pthread_condattr_t* attr, clockid_t clock_id);

  int
  pthread_cond_init (pthread_cond_t* cond, const pthread_condattr_t* attr);

  int
  pthread_cond_destroy (pthread_cond_t* cond);

  int
  pthread_cond_signal (pthread_cond_t* cond);

  int
  pthread_cond_broadcast (pthread_cond_t* cond);

  int
  pthread_cond_wait (pthread_cond_t* cond, pthread_mutex_t* mutex);

  int
  pthread_cond_timedwait (pthread_cond_t* cond, pthread_mutex_t* mutex,
                          const struct timespec* abstime);

  int
  pthread_cond_clockwait (pthread_cond_t* cond, pthread_mutex_t* mutex,
                          clockid_t clock_id, const struct timespec* abstime);

  int
  pthread_mutex_init (pthread_mutex_t* mutex, const pthread_mutexattr_t* attr);

  int
  pthread_mutex_destroy (pthread_mutex_t* mutex);

  int
  pthread_mutex_lock (pthread_mutex_t* mutex);

  int
  pthread_mutex_trylock (pthread_mutex_t* mutex);

  int
  pthread_mutex_unlock (pthread_mutex_t* mutex);

  int
  pthread_mutex_timedlock (pthread_mutex_t* mutex,
                           const struct timespec* abstime);

  int
  pthread_mutex_clocklock (pthread_mutex_t* mutex, clockid_t clock_id,
                           const struct timespec* abstime);

  int
  pthread_key_create (pthread_key_t* key, void (*destructor) (void*));

  int
  pthread_key_delete (pthread_key_t key);

  void*
  pthread_getspecific (pthread_key_t key);

  int
  pthread_setspecific (pthread_key_t key, const void* value);

  int
  pthread_barrierattr_init (pthread_barrierattr_t* attr);

  int
  pthread_barrierattr_destroy (pthread_barrierattr_t* attr);

  int
  pthread_barrierattr_getpshared (const pthread_barrierattr_t* attr,
                                  int* pshared);

  int
  pthread_barrierattr_setpshared (pthread_barrierattr_t* attr, int pshared);

  int
  pthread_barrier_init (pthread_barrier_t* barrier,
                        const pthread_barrierattr_t* attr, unsigned int count);

  int
  pthread_barrier_destroy (pthread_barrier_t* barrier);

  int
  pthread_barrier_wait (pthread_barrier_t* barrier);

  int
  pthread_rwlockattr_init (pthread_rwlockattr_t* attr);

  int
  pthread_rwlockattr_destroy (pthread_rwlockattr_t* attr);

  int
  pthread_rwlockattr_getpshared (const pthread_rwlockattr_t* attr,
                                 int* pshared);

  int
  pthread_rwlockattr_setpshared (pthread_rwlockattr_t* attr, int pshared);

  int
  pthread_rwlock_init (pthread_rwlock_t* rwlock,
                       const pthread_rwlockattr_t* attr);

  int
  pthread_rwlock_destroy (pthread_rwlock_t* rwlock);

  int
  pthread_rwlock_rdlock (pthread_rwlock_t* rwlock);

  int
  pthread_rwlock_tryrdlock (pthread_rwlock_t* rwlock);

  int
  pthread_rwlock_timedrdlock (pthread_rwlock_t* rwlock,
                              const struct timespec* abstime);

  int
  pthread_rwlock_clockrdlock (pthread_rwlock_t* rwlock, clockid_t clock_id,
                              const struct timespec* abstime);

  int
  pthread_rwlock_wrlock (pthread_rwlock_t* rwlock);

  int
  pthread_rwlock_trywrlock (pthread_rwlock_t* rwlock);

  int
  pthread_rwlock_timedwrlock (pthread_rwlock_t* rwlock,
                              const struct timespec* abstime);

  int
  pthread_rwlock_clockwrlock (pthread_rwlock_t* rwlock, clockid_t clock_id,
                              const struct timespec* abstime);

  int
  pthread_rwlock_unlock (pthread_rwlock_t* rwlock);

  int
  pthread_spin_init (pthread_spinlock_t* lock, int pshared);

  int
  pthread_spin_destroy (pthread_spinlock_t* lock);

  int
  pthread_spin_lock (pthread_spinlock_t* lock);

  int
  pthread_spin_trylock (pthread_spinlock_t* lock);

  int
  pthread_spin_unlock (pthread_spinlock_t* lock);

  int
  pthread_cancel (pthread_t thread);

  int
  pthread_setcancelstate (int state, int* oldstate);

  int
  pthread_setcanceltype (int type, int* oldtype);

  void
  pthread_testcancel (void);

  void
  __posix_pthread_cleanup_push (__posix_pthread_cleanup_t* node,
                                void (*routine) (void*), void* arg);

  void
  __posix_pthread_cleanup_pop (__posix_pthread_cleanup_t* node, int execute);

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
#include_next <pthread.h>
#pragma GCC diagnostic pop

#endif /* defined(OS_INCLUDE_POSIX_LAYER) && defined(OS_IS_CROSS_BUILD) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_STANDARD_PTHREAD_H_ */

// ----------------------------------------------------------------------------
