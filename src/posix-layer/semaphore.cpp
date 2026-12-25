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
#include <cmsis-plus/posix-layer/semaphore.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdint>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wpadded"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

// The storage of the layer must hold the C++ object.
static_assert (sizeof (__posix_sem_t::storage) >= sizeof (rtos::semaphore),
               "the storage of the semaphore is too small");
static_assert (alignof (__posix_sem_t) >= alignof (rtos::semaphore),
               "the storage of the semaphore is not aligned");
static_assert (__POSIX_SEM_VALUE_MAX == rtos::semaphore::max_count_value,
               "the maximum value of the semaphore must match");

namespace
{
  /**
   * @brief Get the semaphore object of a layer semaphore.
   * @param [in] s Pointer to the layer semaphore.
   * @return A pointer to the object, or `nullptr` if the semaphore was
   *  not initialised, or was destroyed.
   */
  rtos::semaphore*
  get_semaphore (__posix_sem_t* s)
  {
    if (s == nullptr || s->state != __POSIX_STATE_READY)
      {
        return nullptr;
      }

    return static_cast<rtos::semaphore*> (static_cast<void*> (s->storage));
  }

  /**
   * @brief Convert a result of the core to the convention of the
   *  semaphore functions.
   * @param [in] res The result.
   * @return Zero, or `-1` with `errno` set.
   */
  int
  result (int res)
  {
    if (res == 0)
      {
        return 0;
      }

    errno = res;
    return -1;
  }

  /**
   * @brief Common part of the timed waits.
   */
  int
  timed_wait (__posix_sem_t* sem, clockid_t clock_id, const timespec* abstime)
  {
    rtos::semaphore* s = get_semaphore (sem);
    if (s == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    // POSIX: the deadline is not checked if the semaphore is available.
    int res = static_cast<int> (s->try_wait ());
    if (res != EWOULDBLOCK)
      {
        return result (res);
      }

    uint64_t timestamp;
    res = __posix_timespec_to_timestamp (clock_id, abstime, &timestamp);
    if (res != 0)
      {
        return result (res);
      }

    return result (static_cast<int> (
        s->wait_until (static_cast<rtos::clock::timestamp_t> (timestamp),
                       os::posix_layer::clock_of (clock_id))));
  }

  /**
   * @brief Wait for a semaphore with a deadline, at a cancellation point.
   * @param [in] sem Pointer to the semaphore.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The semaphore was decremented.
   * @retval -1 `errno` is set.
   */
  int
  cancellable_timed_wait (__posix_sem_t* sem, clockid_t clock_id,
                          const timespec* abstime)
  {
    posix_layer::cancellation_enter ();
    int res = timed_wait (sem, clock_id, abstime);
    posix_layer::cancellation_leave (res == -1 && errno == EINTR);
    return res;
  }
} // namespace

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

extern "C"
{
  /**
   * @brief Open a named semaphore; not implemented.
   * @param [in] name The name of the semaphore.
   * @param [in] oflag The flags.
   * @return `SEM_FAILED`, with `errno` set to `ENOSYS`.
   */
  __posix_sem_t*
  __posix_sem_open (const char* name __attribute__ ((unused)),
                    int oflag __attribute__ ((unused)), ...)
  {
    errno = ENOSYS;
    return nullptr;
  }

  /**
   * @brief Close a named semaphore; not implemented.
   * @param [in] sem The semaphore.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_sem_close (__posix_sem_t* sem __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Remove a named semaphore; not implemented.
   * @param [in] name The name of the semaphore.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_sem_unlink (const char* name __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Initialise an unnamed semaphore.
   * @param [out] sem Pointer to the semaphore.
   * @param [in] pshared Ignored.
   * @param [in] value The initial value.
   * @retval 0 The semaphore was initialised.
   * @retval -1 `errno` is `EINVAL` if the pointer is null or the value is
   *  larger than `SEM_VALUE_MAX`.
   *
   * @details
   * A semaphore shared between processes is accepted too, since there is
   * only one process, and all its threads can access the semaphore.
   */
  int
  __posix_sem_init (__posix_sem_t* sem, int pshared, unsigned int value)
  {
    if (sem == nullptr || value > __POSIX_SEM_VALUE_MAX)
      {
        errno = EINVAL;
        return -1;
      }

    static_cast<void> (pshared);

    rtos::semaphore::attributes attr = rtos::semaphore::attributes_counting{
      __POSIX_SEM_VALUE_MAX, static_cast<rtos::semaphore::count_t> (value)
    };
    new (static_cast<void*> (sem->storage)) rtos::semaphore (attr);
    sem->state = __POSIX_STATE_READY;
    return 0;
  }

  /**
   * @brief Destroy an unnamed semaphore.
   * @param [in,out] sem Pointer to the semaphore.
   * @retval 0 The semaphore was destroyed.
   * @retval -1 `errno` is `EINVAL` if the semaphore is not valid.
   *
   * @details
   * The behaviour is undefined if a thread waits for the semaphore.
   */
  int
  __posix_sem_destroy (__posix_sem_t* sem)
  {
    rtos::semaphore* s = get_semaphore (sem);
    if (s == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    s->~semaphore ();
    sem->state = __POSIX_STATE_DESTROYED;
    return 0;
  }

  /**
   * @brief Lock a semaphore, waiting if needed.
   * @param [in,out] sem Pointer to the semaphore.
   * @retval 0 The semaphore was locked.
   * @retval -1 `errno` is `EINVAL` if the semaphore is not valid, or
   *  `EINTR` if the wait was interrupted.
   *
   * @details
   * Cannot be invoked from interrupt handlers.
   */
  int
  __posix_sem_wait (__posix_sem_t* sem)
  {
    rtos::semaphore* s = get_semaphore (sem);
    if (s == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    posix_layer::cancellation_enter ();
    int res = static_cast<int> (s->wait ());
    posix_layer::cancellation_leave (res == EINTR);
    return result (res);
  }

  /**
   * @brief Lock a semaphore, without waiting.
   * @param [in,out] sem Pointer to the semaphore.
   * @retval 0 The semaphore was locked.
   * @retval -1 `errno` is `EAGAIN` if the semaphore is not available, or
   *  `EINVAL` if it is not valid.
   */
  int
  __posix_sem_trywait (__posix_sem_t* sem)
  {
    rtos::semaphore* s = get_semaphore (sem);
    if (s == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    int res = static_cast<int> (s->try_wait ());
    return result (res == EWOULDBLOCK ? EAGAIN : res);
  }

  /**
   * @brief Unlock a semaphore.
   * @param [in,out] sem Pointer to the semaphore.
   * @retval 0 The semaphore was unlocked.
   * @retval -1 `errno` is `EINVAL` if the semaphore is not valid, or
   *  `EOVERFLOW` if the value would exceed `SEM_VALUE_MAX`.
   *
   * @details
   * Can be invoked from interrupt handlers.
   */
  int
  __posix_sem_post (__posix_sem_t* sem)
  {
    rtos::semaphore* s = get_semaphore (sem);
    if (s == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    int res = static_cast<int> (s->post ());
    return result (res == EAGAIN ? EOVERFLOW : res);
  }

  /**
   * @brief Get the value of a semaphore.
   * @param [in] sem Pointer to the semaphore.
   * @param [out] sval Pointer where to store the value.
   * @retval 0 The value was stored.
   * @retval -1 `errno` is `EINVAL` if a pointer is null, or the semaphore
   *  is not valid.
   *
   * @details
   * The value is the number of available units; if threads wait, the
   * value is zero.
   */
  int
  __posix_sem_getvalue (__posix_sem_t* sem, int* sval)
  {
    rtos::semaphore* s = get_semaphore (sem);
    if (s == nullptr || sval == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    *sval = static_cast<int> (s->value ());
    return 0;
  }

  /**
   * @brief Lock a semaphore, waiting until a deadline.
   * @param [in,out] sem Pointer to the semaphore.
   * @param [in] abstime Pointer to the deadline, on `CLOCK_REALTIME`.
   * @retval 0 The semaphore was locked.
   * @retval -1 `errno` is `ETIMEDOUT` if the deadline passed, `EINVAL`
   *  if the semaphore or the deadline is not valid, or `EINTR`.
   */
  int
  __posix_sem_timedwait (__posix_sem_t* sem, const timespec* abstime)
  {
    return cancellable_timed_wait (
        sem, __posix_to_clockid (__POSIX_CLOCK_REALTIME), abstime);
  }

  /**
   * @brief Lock a semaphore, waiting until a deadline on a clock.
   * @param [in,out] sem Pointer to the semaphore.
   * @param [in] clock_id The clock of the deadline.
   * @param [in] abstime Pointer to the deadline.
   * @retval 0 The semaphore was locked.
   * @retval -1 `errno` is `ETIMEDOUT` if the deadline passed, `EINVAL`
   *  if the semaphore, the clock, or the deadline is not valid, or
   *  `EINTR`.
   */
  int
  __posix_sem_clockwait (__posix_sem_t* sem, clockid_t clock_id,
                         const timespec* abstime)
  {
    return cancellable_timed_wait (sem, clock_id, abstime);
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/sem-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
