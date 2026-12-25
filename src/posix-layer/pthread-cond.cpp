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

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/internal.h>
#include <cmsis-plus/posix-layer/pthread.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdint>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

// The storage of the layer must hold the C++ object.
static_assert (sizeof (__posix_pthread_cond_t::storage)
                   >= sizeof (rtos::condition_variable),
               "the storage of the condition variable is too small");
static_assert (alignof (__posix_pthread_cond_t)
                   >= alignof (rtos::condition_variable),
               "the storage of the condition variable is not aligned");

// ----------------------------------------------------------------------------

namespace
{
  /**
   * @brief Get the object of a layer condition variable, constructing it
   *  if needed.
   * @param [in,out] c Pointer to the layer condition variable.
   * @return A pointer to the object, or `nullptr` if the variable was
   *  destroyed.
   *
   * @details
   * A variable initialised with the static initialiser has the state
   * `STATIC`, and is constructed here, in a scheduler critical section,
   * by the first function that uses it.
   */
  rtos::condition_variable*
  get_cond (__posix_pthread_cond_t* c)
  {
    if (c->state == __POSIX_PTHREAD_COND_STATE_STATIC)
      {
        rtos::scheduler::critical_section cs;
        if (c->state == __POSIX_PTHREAD_COND_STATE_STATIC)
          {
            new (static_cast<void*> (c->storage)) rtos::condition_variable ();
            c->state = __POSIX_PTHREAD_COND_STATE_READY;
          }
      }

    if (c->state != __POSIX_PTHREAD_COND_STATE_READY)
      {
        return nullptr;
      }

    return static_cast<rtos::condition_variable*> (
        static_cast<void*> (c->storage));
  }

  /**
   * @brief Common part of the timed waits.
   * @param [in,out] cond Pointer to the condition variable.
   * @param [in,out] mutex Pointer to the mutex.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @return The result of the wait.
   *
   * @details
   * The deadline is converted to the time stamp of the system clock,
   * which the core uses. A deadline in the past times out at once, after
   * the mutex was released and locked again.
   */
  int
  timed_wait (__posix_pthread_cond_t* cond, __posix_pthread_mutex_t* mutex,
              clockid_t clock_id, const timespec* abstime)
  {
    if (cond == nullptr || mutex == nullptr || abstime == nullptr)
      {
        return EINVAL;
      }

    rtos::condition_variable* c = get_cond (cond);
    rtos::mutex* m = posix_layer::get_mutex (mutex);
    if (c == nullptr || m == nullptr)
      {
        return EINVAL;
      }

    uint64_t timestamp;
    int res = __posix_timespec_to_timestamp (clock_id, abstime, &timestamp);
    if (res != 0)
      {
        return res;
      }

    return static_cast<int> (
        c->wait_until (*m, static_cast<rtos::clock::timestamp_t> (timestamp),
                       os::posix_layer::clock_of (clock_id)));
  }

  /**
   * @brief Wait for a condition variable with a deadline, at a
   *  cancellation point.
   * @param [in] cond Pointer to the condition variable.
   * @param [in] mutex Pointer to the mutex, locked by the caller.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @return Zero, or an error number.
   *
   * @details
   * A cancelled thread signals the variable once more, so it does not
   * consume a signal which another waiter should get.
   */
  int
  cancellable_timed_wait (__posix_pthread_cond_t* cond,
                          __posix_pthread_mutex_t* mutex, clockid_t clock_id,
                          const timespec* abstime)
  {
    posix_layer::cancellation_enter ();
    int res = timed_wait (cond, mutex, clock_id, abstime);
    posix_layer::cancellation_leave (res == 0 || res == ETIMEDOUT,
                                     cond != nullptr ? get_cond (cond)
                                                     : nullptr);
    return res;
  }
} // namespace

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Initialise a condition variable attributes object.
   * @param [out] attr Pointer to the attributes object.
   * @retval 0 The attributes were initialised.
   * @retval EINVAL The pointer is null.
   *
   * @details
   * The default clock, for the deadlines of the timed waits, is
   * `CLOCK_REALTIME`.
   */
  int
  __posix_pthread_condattr_init (__posix_pthread_condattr_t* attr)
  {
    if (attr == nullptr)
      {
        return EINVAL;
      }

    attr->clock = __POSIX_CLOCK_REALTIME;
    return 0;
  }

  /**
   * @brief Destroy a condition variable attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @retval 0 The attributes were destroyed.
   * @retval EINVAL The pointer is null.
   */
  int
  __posix_pthread_condattr_destroy (__posix_pthread_condattr_t* attr)
  {
    return attr == nullptr ? EINVAL : 0;
  }

  /**
   * @brief Get the clock of a condition variable attributes object.
   * @param [in] attr Pointer to the attributes object.
   * @param [out] clock_id Pointer to the result.
   * @retval 0 The clock was returned.
   * @retval EINVAL A pointer is null.
   */
  int
  __posix_pthread_condattr_getclock (const __posix_pthread_condattr_t* attr,
                                     clockid_t* clock_id)
  {
    if (attr == nullptr || clock_id == nullptr)
      {
        return EINVAL;
      }

    *clock_id = __posix_to_clockid (attr->clock);
    return 0;
  }

  /**
   * @brief Set the clock of a condition variable attributes object.
   * @param [in,out] attr Pointer to the attributes object.
   * @param [in] clock_id The new clock.
   * @retval 0 The clock was set.
   * @retval EINVAL The pointer is null, or the clock is not supported.
   *
   * @details
   * The supported clocks are `CLOCK_REALTIME` and `CLOCK_MONOTONIC`.
   */
  int
  __posix_pthread_condattr_setclock (__posix_pthread_condattr_t* attr,
                                     clockid_t clock_id)
  {
    if (attr == nullptr
        || (static_cast<int> (clock_id) != __POSIX_CLOCK_REALTIME
            && static_cast<int> (clock_id) != __POSIX_CLOCK_MONOTONIC))
      {
        return EINVAL;
      }

    attr->clock = static_cast<int> (clock_id);
    return 0;
  }

  /**
   * @brief Initialise a condition variable.
   * @param [out] cond Pointer to the condition variable.
   * @param [in] attr Pointer to the attributes, or `nullptr` for the
   *  defaults.
   * @retval 0 The condition variable was initialised.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The condition variable is constructed in the storage of the layer
   * type. The clock of the attributes is the one used by
   * `pthread_cond_timedwait()`.
   */
  int
  __posix_pthread_cond_init (__posix_pthread_cond_t* cond,
                             const __posix_pthread_condattr_t* attr)
  {
    if (cond == nullptr)
      {
        return EINVAL;
      }

    new (static_cast<void*> (cond->storage)) rtos::condition_variable ();
    cond->clock = attr != nullptr ? attr->clock : __POSIX_CLOCK_REALTIME;
    cond->state = __POSIX_PTHREAD_COND_STATE_READY;
    return 0;
  }

  /**
   * @brief Destroy a condition variable.
   * @param [in,out] cond Pointer to the condition variable.
   * @retval 0 The condition variable was destroyed.
   * @retval EINVAL The pointer is null, or the variable was destroyed.
   *
   * @details
   * The behaviour is undefined if a thread waits for the variable. After
   * the call, the other functions return `EINVAL` for it.
   */
  int
  __posix_pthread_cond_destroy (__posix_pthread_cond_t* cond)
  {
    if (cond == nullptr)
      {
        return EINVAL;
      }

    if (cond->state == __POSIX_PTHREAD_COND_STATE_STATIC)
      {
        cond->state = __POSIX_PTHREAD_COND_STATE_DESTROYED;
        return 0;
      }

    rtos::condition_variable* c = get_cond (cond);
    if (c == nullptr)
      {
        return EINVAL;
      }

    c->~condition_variable ();
    cond->state = __POSIX_PTHREAD_COND_STATE_DESTROYED;
    return 0;
  }

  /**
   * @brief Wake up one thread waiting for a condition variable.
   * @param [in,out] cond Pointer to the condition variable.
   * @retval 0 The call succeeded.
   * @retval EINVAL The pointer is null, or the variable was destroyed.
   */
  int
  __posix_pthread_cond_signal (__posix_pthread_cond_t* cond)
  {
    if (cond == nullptr)
      {
        return EINVAL;
      }

    rtos::condition_variable* c = get_cond (cond);
    return c == nullptr ? EINVAL : static_cast<int> (c->signal ());
  }

  /**
   * @brief Wake up all the threads waiting for a condition variable.
   * @param [in,out] cond Pointer to the condition variable.
   * @retval 0 The call succeeded.
   * @retval EINVAL The pointer is null, or the variable was destroyed.
   */
  int
  __posix_pthread_cond_broadcast (__posix_pthread_cond_t* cond)
  {
    if (cond == nullptr)
      {
        return EINVAL;
      }

    rtos::condition_variable* c = get_cond (cond);
    return c == nullptr ? EINVAL : static_cast<int> (c->broadcast ());
  }

  /**
   * @brief Wait for a condition variable.
   * @param [in,out] cond Pointer to the condition variable.
   * @param [in,out] mutex Pointer to the mutex, which the caller owns.
   * @retval 0 The thread was woken up, and owns the mutex again.
   * @retval EINVAL A pointer is null, or an object was destroyed.
   * @retval EPERM The mutex is not owned by the calling thread.
   *
   * @details
   * Releases the mutex, waits, and locks the mutex again before it
   * returns, as POSIX requires. Spurious wake-ups are possible, so the
   * caller must test its predicate in a loop. A cancellation point; a
   * cancelled thread does not consume a signal, so other waiters may see a
   * spurious wake-up. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_pthread_cond_wait (__posix_pthread_cond_t* cond,
                             __posix_pthread_mutex_t* mutex)
  {
    if (cond == nullptr || mutex == nullptr)
      {
        return EINVAL;
      }

    rtos::condition_variable* c = get_cond (cond);
    rtos::mutex* m = posix_layer::get_mutex (mutex);
    if (c == nullptr || m == nullptr)
      {
        return EINVAL;
      }

    posix_layer::cancellation_enter ();
    int res = static_cast<int> (c->wait (*m));
    posix_layer::cancellation_leave (true, c);
    return res;
  }

  /**
   * @brief Wait for a condition variable, until a deadline.
   * @param [in,out] cond Pointer to the condition variable.
   * @param [in,out] mutex Pointer to the mutex, which the caller owns.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The thread was woken up, and owns the mutex again.
   * @retval ETIMEDOUT The deadline passed; the mutex is owned again.
   * @retval EINVAL A pointer is null, an object was destroyed, or the
   *  deadline is not valid.
   *
   * @details
   * The deadline is measured with the clock of the attributes of the
   * condition variable, by default `CLOCK_REALTIME`.
   */
  int
  __posix_pthread_cond_timedwait (__posix_pthread_cond_t* cond,
                                  __posix_pthread_mutex_t* mutex,
                                  const timespec* abstime)
  {
    if (cond == nullptr)
      {
        return EINVAL;
      }

    return cancellable_timed_wait (cond, mutex,
                                   __posix_to_clockid (cond->clock), abstime);
  }

  /**
   * @brief Wait for a condition variable, until a deadline on a clock.
   * @param [in,out] cond Pointer to the condition variable.
   * @param [in,out] mutex Pointer to the mutex, which the caller owns.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The thread was woken up, and owns the mutex again.
   * @retval ETIMEDOUT The deadline passed; the mutex is owned again.
   * @retval EINVAL A pointer is null, an object was destroyed, the clock
   *  is not supported, or the deadline is not valid.
   */
  int
  __posix_pthread_cond_clockwait (__posix_pthread_cond_t* cond,
                                  __posix_pthread_mutex_t* mutex,
                                  clockid_t clock_id, const timespec* abstime)
  {
    return cancellable_timed_wait (cond, mutex, clock_id, abstime);
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-cond-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
