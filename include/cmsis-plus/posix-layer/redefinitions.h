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

#ifndef CMSIS_PLUS_POSIX_LAYER_REDEFINITIONS_H_
#define CMSIS_PLUS_POSIX_LAYER_REDEFINITIONS_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/mqueue.h>
#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/posix-layer/sched.h>
#include <cmsis-plus/posix-layer/semaphore.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/posix-layer/types.h>

#include <sys/mman.h>
#include <stdio.h>
#include <sys/utsname.h>
#include <unistd.h>
#include <cmsis-plus/posix-layer/unistd.h>

/**
 * @file
 * @brief Standard names mapped to the prefixed names of the POSIX layer.
 *
 * @details
 * For the tests on a host, whose C library defines the standard names with
 * other sizes and values, this header must be included **after** the
 * system headers. It defines macros that map the standard types,
 * functions, constants, and initialisers to the prefixed ones, so that
 * the code written with the standard names uses the layer.
 */

#define pthread_mutex_t __posix_pthread_mutex_t
#define pthread_mutexattr_t __posix_pthread_mutexattr_t
#define pthread_t __posix_pthread_t
#define pthread_attr_t __posix_pthread_attr_t
#define pthread_cond_t __posix_pthread_cond_t
#define pthread_condattr_t __posix_pthread_condattr_t
#define pthread_once_t __posix_pthread_once_t

#undef PTHREAD_NULL
#define PTHREAD_NULL __POSIX_PTHREAD_NULL

#undef PTHREAD_COND_INITIALIZER
#undef PTHREAD_ONCE_INIT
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

// The identifiers of the policies have other values on some hosts.
#undef SCHED_OTHER
#undef SCHED_FIFO
#undef SCHED_RR
#define SCHED_OTHER __POSIX_SCHED_OTHER
#define SCHED_FIFO __POSIX_SCHED_FIFO
#define SCHED_RR __POSIX_SCHED_RR

#undef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER __POSIX_PTHREAD_MUTEX_INITIALIZER

#undef PTHREAD_MUTEX_NORMAL
#undef PTHREAD_MUTEX_ERRORCHECK
#undef PTHREAD_MUTEX_RECURSIVE
#undef PTHREAD_MUTEX_DEFAULT
#define PTHREAD_MUTEX_NORMAL __POSIX_PTHREAD_MUTEX_NORMAL
#define PTHREAD_MUTEX_ERRORCHECK __POSIX_PTHREAD_MUTEX_ERRORCHECK
#define PTHREAD_MUTEX_RECURSIVE __POSIX_PTHREAD_MUTEX_RECURSIVE
#define PTHREAD_MUTEX_DEFAULT __POSIX_PTHREAD_MUTEX_DEFAULT

// Some hosts (macOS) do not define the robust mutex constants.
#undef PTHREAD_MUTEX_STALLED
#undef PTHREAD_MUTEX_ROBUST
#define PTHREAD_MUTEX_STALLED __POSIX_PTHREAD_MUTEX_STALLED
#define PTHREAD_MUTEX_ROBUST __POSIX_PTHREAD_MUTEX_ROBUST

#undef PTHREAD_PRIO_NONE
#undef PTHREAD_PRIO_INHERIT
#undef PTHREAD_PRIO_PROTECT
#define PTHREAD_PRIO_NONE __POSIX_PTHREAD_PRIO_NONE
#define PTHREAD_PRIO_INHERIT __POSIX_PTHREAD_PRIO_INHERIT
#define PTHREAD_PRIO_PROTECT __POSIX_PTHREAD_PRIO_PROTECT

#define pthread_mutexattr_init __posix_pthread_mutexattr_init
#define pthread_mutexattr_destroy __posix_pthread_mutexattr_destroy
#define pthread_mutexattr_gettype __posix_pthread_mutexattr_gettype
#define pthread_mutexattr_settype __posix_pthread_mutexattr_settype
#define pthread_mutexattr_getprotocol __posix_pthread_mutexattr_getprotocol
#define pthread_mutexattr_setprotocol __posix_pthread_mutexattr_setprotocol

#define pthread_mutexattr_getrobust __posix_pthread_mutexattr_getrobust
#define pthread_mutexattr_setrobust __posix_pthread_mutexattr_setrobust
#define pthread_mutexattr_getprioceiling \
  __posix_pthread_mutexattr_getprioceiling
#define pthread_mutexattr_setprioceiling \
  __posix_pthread_mutexattr_setprioceiling

#define pthread_mutex_getprioceiling __posix_pthread_mutex_getprioceiling
#define pthread_mutex_setprioceiling __posix_pthread_mutex_setprioceiling
#define pthread_mutex_consistent __posix_pthread_mutex_consistent

#define pthread_attr_init __posix_pthread_attr_init
#define pthread_attr_destroy __posix_pthread_attr_destroy
#define pthread_attr_getdetachstate __posix_pthread_attr_getdetachstate
#define pthread_attr_setdetachstate __posix_pthread_attr_setdetachstate
#define pthread_attr_getschedparam __posix_pthread_attr_getschedparam
#define pthread_attr_setschedparam __posix_pthread_attr_setschedparam
#define pthread_attr_getschedpolicy __posix_pthread_attr_getschedpolicy
#define pthread_attr_setschedpolicy __posix_pthread_attr_setschedpolicy
#define pthread_attr_getinheritsched __posix_pthread_attr_getinheritsched
#define pthread_attr_setinheritsched __posix_pthread_attr_setinheritsched
#define pthread_attr_getscope __posix_pthread_attr_getscope
#define pthread_attr_setscope __posix_pthread_attr_setscope
#define pthread_attr_getstacksize __posix_pthread_attr_getstacksize
#define pthread_attr_setstacksize __posix_pthread_attr_setstacksize
#define pthread_attr_getstack __posix_pthread_attr_getstack
#define pthread_attr_setstack __posix_pthread_attr_setstack
#define pthread_attr_getguardsize __posix_pthread_attr_getguardsize
#define pthread_attr_setguardsize __posix_pthread_attr_setguardsize
#define pthread_create __posix_pthread_create
#define pthread_detach __posix_pthread_detach
#define pthread_equal __posix_pthread_equal
#define pthread_exit __posix_pthread_exit
#define pthread_join __posix_pthread_join
#define pthread_self __posix_pthread_self
#define pthread_getschedparam __posix_pthread_getschedparam
#define pthread_setschedparam __posix_pthread_setschedparam
#define pthread_getcpuclockid __posix_pthread_getcpuclockid
#define pthread_setschedprio __posix_pthread_setschedprio
#define pthread_getconcurrency __posix_pthread_getconcurrency
#define pthread_setconcurrency __posix_pthread_setconcurrency
#define pthread_once __posix_pthread_once
#define pthread_atfork __posix_pthread_atfork
#define pthread_condattr_init __posix_pthread_condattr_init
#define pthread_condattr_destroy __posix_pthread_condattr_destroy
#define pthread_condattr_getclock __posix_pthread_condattr_getclock
#define pthread_condattr_setclock __posix_pthread_condattr_setclock
#define pthread_cond_init __posix_pthread_cond_init
#define pthread_cond_destroy __posix_pthread_cond_destroy
#define pthread_cond_signal __posix_pthread_cond_signal
#define pthread_cond_broadcast __posix_pthread_cond_broadcast
#define pthread_cond_wait __posix_pthread_cond_wait
#define pthread_cond_timedwait __posix_pthread_cond_timedwait
#define pthread_cond_clockwait __posix_pthread_cond_clockwait

#define pthread_mutex_init __posix_pthread_mutex_init
#define pthread_mutex_destroy __posix_pthread_mutex_destroy
#define pthread_mutex_lock __posix_pthread_mutex_lock
#define pthread_mutex_trylock __posix_pthread_mutex_trylock
#define pthread_mutex_unlock __posix_pthread_mutex_unlock
#define pthread_mutex_timedlock __posix_pthread_mutex_timedlock
#define pthread_mutex_clocklock __posix_pthread_mutex_clocklock

#define sem_t __posix_sem_t
#define timer_t __posix_timer_t
#define pthread_key_t __posix_pthread_key_t
#define pthread_barrier_t __posix_pthread_barrier_t
#define pthread_barrierattr_t __posix_pthread_barrierattr_t
#define pthread_rwlock_t __posix_pthread_rwlock_t
#define pthread_rwlockattr_t __posix_pthread_rwlockattr_t
#define pthread_spinlock_t __posix_pthread_spinlock_t

#undef PTHREAD_RWLOCK_INITIALIZER
#define PTHREAD_RWLOCK_INITIALIZER __POSIX_PTHREAD_RWLOCK_INITIALIZER
#undef PTHREAD_BARRIER_SERIAL_THREAD
#define PTHREAD_BARRIER_SERIAL_THREAD __POSIX_PTHREAD_BARRIER_SERIAL_THREAD
#undef PTHREAD_PROCESS_PRIVATE
#undef PTHREAD_PROCESS_SHARED
#define PTHREAD_PROCESS_PRIVATE __POSIX_PTHREAD_PROCESS_PRIVATE
#define PTHREAD_PROCESS_SHARED __POSIX_PTHREAD_PROCESS_SHARED
#undef SEM_VALUE_MAX
#define SEM_VALUE_MAX __POSIX_SEM_VALUE_MAX

#define pthread_key_create __posix_pthread_key_create
#define pthread_key_delete __posix_pthread_key_delete
#define pthread_getspecific __posix_pthread_getspecific
#define pthread_setspecific __posix_pthread_setspecific
#define pthread_barrierattr_init __posix_pthread_barrierattr_init
#define pthread_barrierattr_destroy __posix_pthread_barrierattr_destroy
#define pthread_barrierattr_getpshared __posix_pthread_barrierattr_getpshared
#define pthread_barrierattr_setpshared __posix_pthread_barrierattr_setpshared
#define pthread_barrier_init __posix_pthread_barrier_init
#define pthread_barrier_destroy __posix_pthread_barrier_destroy
#define pthread_barrier_wait __posix_pthread_barrier_wait
#define pthread_rwlockattr_init __posix_pthread_rwlockattr_init
#define pthread_rwlockattr_destroy __posix_pthread_rwlockattr_destroy
#define pthread_rwlockattr_getpshared __posix_pthread_rwlockattr_getpshared
#define pthread_rwlockattr_setpshared __posix_pthread_rwlockattr_setpshared
#define pthread_rwlock_init __posix_pthread_rwlock_init
#define pthread_rwlock_destroy __posix_pthread_rwlock_destroy
#define pthread_rwlock_rdlock __posix_pthread_rwlock_rdlock
#define pthread_rwlock_tryrdlock __posix_pthread_rwlock_tryrdlock
#define pthread_rwlock_timedrdlock __posix_pthread_rwlock_timedrdlock
#define pthread_rwlock_clockrdlock __posix_pthread_rwlock_clockrdlock
#define pthread_rwlock_wrlock __posix_pthread_rwlock_wrlock
#define pthread_rwlock_trywrlock __posix_pthread_rwlock_trywrlock
#define pthread_rwlock_timedwrlock __posix_pthread_rwlock_timedwrlock
#define pthread_rwlock_clockwrlock __posix_pthread_rwlock_clockwrlock
#define pthread_rwlock_unlock __posix_pthread_rwlock_unlock
#define pthread_spin_init __posix_pthread_spin_init
#define pthread_spin_destroy __posix_pthread_spin_destroy
#define pthread_spin_lock __posix_pthread_spin_lock
#define pthread_spin_trylock __posix_pthread_spin_trylock
#define pthread_spin_unlock __posix_pthread_spin_unlock

#undef SEM_FAILED
#if defined(__cplusplus)
#define SEM_FAILED (static_cast<__posix_sem_t*> (nullptr))
#else
#define SEM_FAILED ((__posix_sem_t*)0)
#endif // defined(__cplusplus)
#define sem_open __posix_sem_open
#define sem_close __posix_sem_close
#define sem_unlink __posix_sem_unlink
#define sem_init __posix_sem_init
#define sem_destroy __posix_sem_destroy
#define sem_wait __posix_sem_wait
#define sem_trywait __posix_sem_trywait
#define sem_post __posix_sem_post
#define sem_getvalue __posix_sem_getvalue
#define sem_timedwait __posix_sem_timedwait
#define sem_clockwait __posix_sem_clockwait

#define sched_yield __posix_sched_yield
#define sched_get_priority_max __posix_sched_get_priority_max
#define sched_get_priority_min __posix_sched_get_priority_min

#undef MCL_CURRENT
#undef MCL_FUTURE
#define MCL_CURRENT __POSIX_MCL_CURRENT
#define MCL_FUTURE __POSIX_MCL_FUTURE

#define mlock __posix_mlock
#define munlock __posix_munlock
#define mlockall __posix_mlockall
#define munlockall __posix_munlockall

#define flockfile __posix_flockfile
#define ftrylockfile __posix_ftrylockfile
#define funlockfile __posix_funlockfile
#define sched_rr_get_interval __posix_sched_rr_get_interval

#define nanosleep __posix_nanosleep
#define clock_nanosleep __posix_clock_nanosleep
#define timer_create __posix_timer_create
#define timer_delete __posix_timer_delete
#define timer_settime __posix_timer_settime
#define timer_gettime __posix_timer_gettime
#define timer_getoverrun __posix_timer_getoverrun

#undef PTHREAD_CANCELED
#undef PTHREAD_CANCEL_ENABLE
#undef PTHREAD_CANCEL_DISABLE
#undef PTHREAD_CANCEL_DEFERRED
#undef PTHREAD_CANCEL_ASYNCHRONOUS
#define PTHREAD_CANCELED __POSIX_PTHREAD_CANCELED
#define PTHREAD_CANCEL_ENABLE __POSIX_PTHREAD_CANCEL_ENABLE
#define PTHREAD_CANCEL_DISABLE __POSIX_PTHREAD_CANCEL_DISABLE
#define PTHREAD_CANCEL_DEFERRED __POSIX_PTHREAD_CANCEL_DEFERRED
#define PTHREAD_CANCEL_ASYNCHRONOUS __POSIX_PTHREAD_CANCEL_ASYNCHRONOUS

#define pthread_cancel __posix_pthread_cancel
#define pthread_setcancelstate __posix_pthread_setcancelstate
#define pthread_setcanceltype __posix_pthread_setcanceltype
#define pthread_testcancel __posix_pthread_testcancel

// The handler is on the stack of the caller; the two macros must be used in
// the same block, as required by POSIX.
#undef pthread_cleanup_push
#undef pthread_cleanup_pop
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

// The identifiers of the clocks have other values on some hosts.
#undef CLOCK_REALTIME
#undef CLOCK_MONOTONIC
#define CLOCK_REALTIME __posix_to_clockid (__POSIX_CLOCK_REALTIME)
#define CLOCK_MONOTONIC __posix_to_clockid (__POSIX_CLOCK_MONOTONIC)
#undef CLOCK_THREAD_CPUTIME_ID
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)
#define CLOCK_THREAD_CPUTIME_ID \
  __posix_to_clockid (__POSIX_CLOCK_THREAD_CPUTIME_ID)
#endif

#define clock_gettime __posix_clock_gettime
#define clock_getres __posix_clock_getres
#define clock_settime __posix_clock_settime

#define mq_open __posix_mq_open
#define mq_close __posix_mq_close
#define mq_unlink __posix_mq_unlink
#define mq_getattr __posix_mq_getattr
#define mq_setattr __posix_mq_setattr
#define mq_send __posix_mq_send
#define mq_receive __posix_mq_receive
#define mq_timedsend __posix_mq_timedsend
#define mq_timedreceive __posix_mq_timedreceive
#define mq_notify __posix_mq_notify
#define mqd_t __posix_mqd_t
#define mq_attr __posix_mq_attr

#define sysconf __posix_sysconf
#define confstr __posix_confstr
#define uname __posix_uname

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_REDEFINITIONS_H_ */

// ----------------------------------------------------------------------------
