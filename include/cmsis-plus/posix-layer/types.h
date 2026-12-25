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

#ifndef CMSIS_PLUS_POSIX_LAYER_TYPES_H_
#define CMSIS_PLUS_POSIX_LAYER_TYPES_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------

/**
 * @file
 * @brief Types and constants of the POSIX layer.
 *
 * @details
 * The types and the constants of the layer have prefixed names, since the
 * C library of a host defines the standard ones, with other sizes and
 * values. The standard names are defined by the headers in
 * `cmsis-plus/posix/` (for the cross builds), or by
 * `cmsis-plus/posix-layer/redefinitions.h` (for the tests on a host).
 *
 * The mutex type has opaque storage for an `os::rtos::mutex`, whose size
 * is checked by the sources of the layer. The header cannot include the
 * C API declarations, since the standard names are defined by
 * `<sys/types.h>`, which they include themselves.
 */

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#pragma clang diagnostic ignored "-Wpadded"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__clang__)

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief The state of a mutex of the layer.
   *
   * @details
   * A mutex initialised statically, with `PTHREAD_MUTEX_INITIALIZER`, has
   * the state zero, and is constructed by the first function that uses
   * it.
   */
  enum
  {
    /** @brief Not constructed; the value of a static initialiser. */
    __POSIX_PTHREAD_MUTEX_STATE_STATIC = 0,
    /** @brief Constructed, ready to use. */
    __POSIX_PTHREAD_MUTEX_STATE_READY = 1,
    /** @brief Destroyed; the functions return `EINVAL`. */
    __POSIX_PTHREAD_MUTEX_STATE_DESTROYED = 2
  };

  /**
   * @brief The number of pointer-sized words of the storage of a mutex.
   *
   * @details
   * It must be large enough for an `os::rtos::mutex`, which is checked at
   * compile time by the sources of the layer; an application can define
   * it, if the default is too small.
   */
#if !defined(OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS)
#define OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS (16)
#endif

  /**
   * @brief The type of a mutex of the layer.
   *
   * @details
   * The `storage` member holds an `os::rtos::mutex`, constructed by
   * `pthread_mutex_init()`, or at the first use of a mutex initialised
   * statically. The members must be treated as opaque.
   */
  typedef struct
  {
    /** @cond ignore */
    void* storage[OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS];
    int state;
    /** @endcond */
  } __posix_pthread_mutex_t;

  /**
   * @brief The type of the attributes of a mutex of the layer.
   *
   * @details
   * The members must be treated as opaque.
   */
  typedef struct
  {
    /** @cond ignore */
    int type;
    int protocol;
    int robust;
    int prioceiling;
    /** @endcond */
  } __posix_pthread_mutexattr_t;

  /**
   * @brief The static initialiser of a mutex of the layer.
   */
#define __POSIX_PTHREAD_MUTEX_INITIALIZER \
  { {}, __POSIX_PTHREAD_MUTEX_STATE_STATIC }

  /**
   * @name Mutex types
   * @{
   */

  /** @brief A mutex without checks, which deadlocks if locked twice. */
#define __POSIX_PTHREAD_MUTEX_NORMAL 0
  /** @brief A mutex which returns errors for the misuse. */
#define __POSIX_PTHREAD_MUTEX_ERRORCHECK 1
  /** @brief A mutex which can be locked several times by its owner. */
#define __POSIX_PTHREAD_MUTEX_RECURSIVE 2
  /** @brief The type of a mutex with default attributes. */
#define __POSIX_PTHREAD_MUTEX_DEFAULT __POSIX_PTHREAD_MUTEX_NORMAL

  /**
   * @}
   */

  /**
   * @name Clocks
   *
   * @details
   * The values are those of newlib, so that the cross builds can use the
   * standard names directly; the sources check it.
   * @{
   */

  /** @brief The clock of the time of the day, which can be set. */
#define __POSIX_CLOCK_REALTIME 1
  /** @brief The clock which counts from the start, and cannot be set. */
#define __POSIX_CLOCK_MONOTONIC 4
  /** @brief The CPU-time clock of the calling thread, as in newlib. */
#define __POSIX_CLOCK_THREAD_CPUTIME_ID 3
  /**
   * @brief The first identifier of the CPU-time clocks returned by
   *  `pthread_getcpuclockid()`.
   */
#define __POSIX_CLOCK_THREAD_CPUTIME_BASE 64

  /**
   * @}
   */

  /**
   * @name Mutex robustness
   * @{
   */

  /** @brief The owner that terminates leaves the mutex locked. */
#define __POSIX_PTHREAD_MUTEX_STALLED 0
  /** @brief The death of the owner is reported to the next owner. */
#define __POSIX_PTHREAD_MUTEX_ROBUST 1

  /**
   * @}
   */

  /**
   * @name Priorities
   *
   * @details
   * The priorities of the layer are the priorities of the core, and the
   * range excludes the idle and the interrupt priorities; the sources
   * check the values.
   * @{
   */

  /** @brief The lowest priority of a thread. */
#define __POSIX_SCHED_PRIORITY_MIN 32
  /** @brief The highest priority of a thread. */
#define __POSIX_SCHED_PRIORITY_MAX 223

  /**
   * @}
   */

  /**
   * @name Mutex protocols
   * @{
   */

  /** @brief The priority of the owner is not changed. */
#define __POSIX_PTHREAD_PRIO_NONE 0
  /** @brief The owner inherits the priority of the waiting threads. */
#define __POSIX_PTHREAD_PRIO_INHERIT 1
  /** @brief The owner runs at the priority ceiling of the mutex. */
#define __POSIX_PTHREAD_PRIO_PROTECT 2

  /**
   * @}
   */

  /**
   * @name Scheduling
   * @{
   */

  /**
   * @brief The policy `SCHED_OTHER`; run as the round robin.
   *
   * @details
   * The same value as in newlib.
   */
#define __POSIX_SCHED_OTHER 0
  /** @brief The policy `SCHED_FIFO`, without time slices. */
#define __POSIX_SCHED_FIFO 1
  /** @brief The policy `SCHED_RR`, the default, with time slices. */
#define __POSIX_SCHED_RR 2

  /**
   * @}
   */

  /**
   * @name Memory locking
   * @{
   */

  /** @brief Lock the pages currently mapped. */
#define __POSIX_MCL_CURRENT 1
  /** @brief Lock the pages mapped in the future. */
#define __POSIX_MCL_FUTURE 2

  /**
   * @}
   */

  /**
   * @name Scheduling attributes
   * @{
   */

  /** @brief The thread competes with all the threads of the system. */
#define __POSIX_PTHREAD_SCOPE_SYSTEM 1
  /** @brief Not supported. */
#define __POSIX_PTHREAD_SCOPE_PROCESS 0

  /** @brief The thread gets the scheduling of its creator. */
#define __POSIX_PTHREAD_INHERIT_SCHED 1
  /** @brief The thread gets the scheduling of the attributes. */
#define __POSIX_PTHREAD_EXPLICIT_SCHED 2

  /**
   * @}
   */

  /**
   * @name Detach state
   * @{
   */

  /** @brief The thread must be detached or joined. */
#define __POSIX_PTHREAD_CREATE_JOINABLE 1
  /** @brief The thread is detached when created. */
#define __POSIX_PTHREAD_CREATE_DETACHED 0

  /**
   * @}
   */

  /**
   * @brief The type of the identifier of a thread of the layer.
   *
   * @details
   * It holds the address of a record of the layer, or, for a thread not
   * created by the layer, the address of its thread object, and zero is
   * never a valid identifier.
   */
  typedef __UINTPTR_TYPE__ __posix_pthread_t;

  /**
   * @brief The type of the attributes of a thread of the layer.
   *
   * @details
   * The members must be treated as opaque.
   */
  typedef struct
  {
    /** @cond ignore */
    void* stackaddr;
    unsigned long stacksize;
    int detachstate;
    int inheritsched;
    int schedpolicy;
    int priority;
    int scope;
    /** @endcond */
  } __posix_pthread_attr_t;

  /**
   * @brief The type of the attributes of a condition variable.
   *
   * @details
   * The members must be treated as opaque.
   */
  typedef struct
  {
    /** @cond ignore */
    int clock;
    /** @endcond */
  } __posix_pthread_condattr_t;

  /**
   * @brief The state of a condition variable of the layer.
   *
   * @details
   * As for the mutexes, the state zero is the one of a variable
   * initialised statically.
   */
  enum
  {
    /** @brief Not constructed; the value of a static initialiser. */
    __POSIX_PTHREAD_COND_STATE_STATIC = 0,
    /** @brief Constructed, ready to use. */
    __POSIX_PTHREAD_COND_STATE_READY = 1,
    /** @brief Destroyed; the functions return `EINVAL`. */
    __POSIX_PTHREAD_COND_STATE_DESTROYED = 2
  };

  /**
   * @brief The number of pointer-sized words of the storage of a
   *  condition variable.
   *
   * @details
   * It must be large enough for an `os::rtos::condition_variable`, which
   * is checked at compile time by the sources of the layer.
   */
#if !defined(OS_INTEGER_POSIX_LAYER_COND_STORAGE_WORDS)
#define OS_INTEGER_POSIX_LAYER_COND_STORAGE_WORDS (16)
#endif

  /**
   * @brief The type of a condition variable of the layer.
   *
   * @details
   * The `storage` member holds an `os::rtos::condition_variable`,
   * constructed by `pthread_cond_init()`, or at the first use of a
   * variable initialised statically.
   */
  typedef struct
  {
    /** @cond ignore */
    void* storage[OS_INTEGER_POSIX_LAYER_COND_STORAGE_WORDS];
    int state;
    int clock;
    /** @endcond */
  } __posix_pthread_cond_t;

  /**
   * @brief The static initialiser of a condition variable of the layer.
   */
#define __POSIX_PTHREAD_COND_INITIALIZER \
  { {}, __POSIX_PTHREAD_COND_STATE_STATIC, __POSIX_CLOCK_REALTIME }

  /**
   * @brief The type of the control of a one-time initialisation.
   *
   * @details
   * The state zero is the initial one, and the state of a completed
   * initialisation is `2`.
   */
  typedef struct
  {
    /** @cond ignore */
    int state;
    /** @endcond */
  } __posix_pthread_once_t;

  /**
   * @brief The static initialiser of a one-time initialisation control.
   */
#define __POSIX_PTHREAD_ONCE_INIT { 0 }

  /**
   * @name Process sharing
   * @{
   */

  /** @brief The object is used only by the threads of the application. */
#define __POSIX_PTHREAD_PROCESS_PRIVATE 0
  /** @brief Not supported; there is only one process. */
#define __POSIX_PTHREAD_PROCESS_SHARED 1

  /**
   * @}
   */

  /**
   * @brief The state of the objects of the layer which have no static
   *  initialiser, or have one that uses the state zero.
   */
  enum
  {
    /** @brief Not constructed; the value of a static initialiser. */
    __POSIX_STATE_STATIC = 0,
    /** @brief Constructed, ready to use. */
    __POSIX_STATE_READY = 1,
    /** @brief Destroyed; the functions return `EINVAL`. */
    __POSIX_STATE_DESTROYED = 2
  };

  /**
   * @brief The largest value of a semaphore.
   *
   * @details
   * It is the largest value of the semaphores of the core, and the
   * smallest value that POSIX allows.
   */
#define __POSIX_SEM_VALUE_MAX 32767

  /**
   * @brief The number of pointer-sized words of the storage of a
   *  semaphore.
   */
#if !defined(OS_INTEGER_POSIX_LAYER_SEM_STORAGE_WORDS)
#define OS_INTEGER_POSIX_LAYER_SEM_STORAGE_WORDS (12)
#endif

  /**
   * @brief The type of a semaphore of the layer.
   *
   * @details
   * The `storage` member holds an `os::rtos::semaphore`. There is no
   * static initialiser.
   */
  typedef struct
  {
    /** @cond ignore */
    void* storage[OS_INTEGER_POSIX_LAYER_SEM_STORAGE_WORDS];
    int state;
    /** @endcond */
  } __posix_sem_t;

  /**
   * @brief The type of the identifier of a timer of the layer.
   *
   * @details
   * It holds the address of a record of the layer, and has the type of
   * `timer_t` of newlib.
   */
  typedef unsigned long __posix_timer_t;

  /**
   * @brief The type of the key of the thread-specific data.
   */
  typedef unsigned int __posix_pthread_key_t;

  /**
   * @brief The number of keys of the thread-specific data.
   *
   * @details
   * A deliberate deviation from PSE51, which requires at least 128:
   * each thread which sets a value allocates a slot for every key, so
   * 128 keys need 1 KB per thread on a 32-bit target. The application
   * can define a larger number.
   */
#if !defined(OS_INTEGER_POSIX_LAYER_KEYS_MAX)
#define OS_INTEGER_POSIX_LAYER_KEYS_MAX (16)
#endif

  /**
   * @brief The number of rounds of the calls of the destructors of the
   *  thread-specific data, when a thread terminates.
   */
#define __POSIX_PTHREAD_DESTRUCTOR_ITERATIONS 4

  /**
   * @brief The smallest stack of a thread, in bytes, for `<limits.h>`.
   *
   * @details
   * A constant, so that the applications can use it for static stacks. It
   * is the minimum of the core, unless a port defines a larger default,
   * which `pthread-attr.cpp` checks.
   */
#if defined(OS_INTEGER_RTOS_MIN_STACK_SIZE_BYTES)
#define __POSIX_PTHREAD_STACK_MIN (OS_INTEGER_RTOS_MIN_STACK_SIZE_BYTES)
#else
#define __POSIX_PTHREAD_STACK_MIN (256)
#endif

  /** @brief The largest overrun count of a timer. */
#define __POSIX_DELAYTIMER_MAX 2147483647

  /**
   * @brief The type of the attributes of a barrier.
   */
  typedef struct
  {
    /** @cond ignore */
    int pshared;
    /** @endcond */
  } __posix_pthread_barrierattr_t;

  /**
   * @brief The number of pointer-sized words of the storage of a barrier,
   *  or of a read-write lock.
   *
   * @details
   * Both are built from a mutex and a condition variable, and a few
   * counters; the sizes are checked at compile time by the sources.
   */
#if !defined(OS_INTEGER_POSIX_LAYER_SYNC_STORAGE_WORDS)
#define OS_INTEGER_POSIX_LAYER_SYNC_STORAGE_WORDS (1)
#endif

  /**
   * @brief The type of a barrier of the layer.
   */
  typedef struct
  {
    /** @cond ignore */
    void* storage[OS_INTEGER_POSIX_LAYER_SYNC_STORAGE_WORDS];
    int state;
    /** @endcond */
  } __posix_pthread_barrier_t;

  /** @brief The result of `pthread_barrier_wait()` of one thread. */
#define __POSIX_PTHREAD_BARRIER_SERIAL_THREAD (-1)

  /**
   * @brief The type of the attributes of a read-write lock.
   */
  typedef struct
  {
    /** @cond ignore */
    int pshared;
    /** @endcond */
  } __posix_pthread_rwlockattr_t;

  /**
   * @brief The type of a read-write lock of the layer.
   */
  typedef struct
  {
    /** @cond ignore */
    void* storage[OS_INTEGER_POSIX_LAYER_SYNC_STORAGE_WORDS];
    int state;
    /** @endcond */
  } __posix_pthread_rwlock_t;

  /**
   * @brief The static initialiser of a read-write lock of the layer.
   */
#define __POSIX_PTHREAD_RWLOCK_INITIALIZER { {}, __POSIX_STATE_STATIC }

  /**
   * @brief The type of a spin lock of the layer.
   */
  typedef struct
  {
    /** @cond ignore */
    volatile int locked;
    int state;
    /** @endcond */
  } __posix_pthread_spinlock_t;

  /**
   * @brief The value returned by `pthread_join()` for a cancelled thread.
   */
#if defined(__cplusplus)
#define __POSIX_PTHREAD_CANCELED (reinterpret_cast<void*> (-1))
#else
#define __POSIX_PTHREAD_CANCELED ((void*)-1)
#endif

  /**
   * @brief The identifier which refers to no thread.
   */
#if defined(__cplusplus)
#define __POSIX_PTHREAD_NULL (static_cast<__posix_pthread_t> (0))
#else
#define __POSIX_PTHREAD_NULL ((__posix_pthread_t)0)
#endif

  /** @brief Cancellation enabled (the default). */
#define __POSIX_PTHREAD_CANCEL_ENABLE 0
  /** @brief Cancellation disabled. */
#define __POSIX_PTHREAD_CANCEL_DISABLE 1
  /** @brief Deferred cancellation (the default, and the only type). */
#define __POSIX_PTHREAD_CANCEL_DEFERRED 0
  /** @brief Asynchronous cancellation, not supported. */
#define __POSIX_PTHREAD_CANCEL_ASYNCHRONOUS 1

  /**
   * @brief The type of a cleanup handler of a thread.
   *
   * @details
   * The macros `pthread_cleanup_push()` and `pthread_cleanup_pop()` declare
   * an object of this type on the stack of the caller, and link it in the
   * list of the handlers of the thread.
   */
  typedef struct __posix_pthread_cleanup
  {
    /** @cond ignore */
    struct __posix_pthread_cleanup* previous;
    void (*routine) (void*);
    void* arg;
    /** @endcond */
  } __posix_pthread_cleanup_t;

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_TYPES_H_ */

// ----------------------------------------------------------------------------
