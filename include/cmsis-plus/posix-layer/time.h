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

#ifndef CMSIS_PLUS_POSIX_LAYER_TIME_H_
#define CMSIS_PLUS_POSIX_LAYER_TIME_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>

#include <signal.h>
#include <stdint.h>
#include <sys/types.h>
#include <time.h>

// The hosts without POSIX timers (macOS) do not define these.
#if defined(__APPLE__)
struct itimerspec
{
  struct timespec it_interval;
  struct timespec it_value;
};
#endif
#if !defined(TIMER_ABSTIME)
#define TIMER_ABSTIME 1
#endif

/**
 * @file
 * @brief The clock functions of the POSIX layer.
 *
 * @details
 * `CLOCK_MONOTONIC` is `sysclock`, with a resolution of one tick;
 * `CLOCK_REALTIME` is `sysclock` plus an offset, which starts at zero, so
 * the time counts from the start until the application sets it with
 * `clock_settime()`. With the thread statistics of the core, the threads
 * have CPU-time clocks, which only can be read. The other clocks are not
 * supported.
 */

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) && defined(__cplusplus) // GCC C++ only.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

#ifdef __cplusplus

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic push
#if defined(__cplusplus) // The option is known only to the C++ compiler.
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__cplusplus)
#endif // defined(__GNUC__) && !defined(__clang__)

/**
 * @brief Convert an integer to a `clockid_t`.
 * @param [in] id The identifier of the clock.
 * @return The identifier, with the type of the C library.
 *
 * @details
 * The type is an integer on some systems, and an enumeration on others
 * (macOS), so the cast is needed on some, and useless on others.
 */
inline clockid_t
__posix_to_clockid (int id)
{
  return static_cast<clockid_t> (id);
}

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
#pragma GCC diagnostic pop
#endif // defined(__GNUC__) && !defined(__clang__)

#endif // __cplusplus

#ifdef __cplusplus
extern "C"
{
#endif

  /**
   * @brief Get the time of a clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
   * @param [out] tp Pointer where to store the time.
   * @retval 0 The time was stored.
   * @retval -1 The clock is not supported, or the pointer is null; `errno`
   *  is `EINVAL`.
   *
   * @details
   * The time has the resolution of one tick of `sysclock`.
   */
  int
  __posix_clock_gettime (clockid_t clock_id, struct timespec* tp);

  /**
   * @brief Get the resolution of a clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
   * @param [out] res Pointer where to store the resolution, or null.
   * @retval 0 The resolution was stored.
   * @retval -1 The clock is not supported; `errno` is `EINVAL`.
   *
   * @details
   * The resolution is the duration of one tick of `sysclock`.
   */
  int
  __posix_clock_getres (clockid_t clock_id, struct timespec* res);

  /**
   * @brief Set the time of a clock.
   * @param [in] clock_id The clock, only `CLOCK_REALTIME`.
   * @param [in] tp Pointer to the new time.
   * @retval 0 The time was set.
   * @retval -1 The clock cannot be set, or the time is not valid; `errno`
   *  is `EINVAL`.
   *
   * @details
   * The function changes the offset between `CLOCK_REALTIME` and
   * `sysclock`; `CLOCK_MONOTONIC` cannot be set.
   */
  int
  __posix_clock_settime (clockid_t clock_id, const struct timespec* tp);

  /**
   * @brief Convert an absolute time to a time stamp of `sysclock`.
   * @param [in] clock_id The clock of the absolute time.
   * @param [in] abstime Pointer to the absolute time.
   * @param [out] timestamp Pointer where to store the time stamp.
   * @retval 0 The time stamp was stored.
   * @retval EINVAL The clock is not supported, or the time is not valid.
   *
   * @details
   * Not a function of POSIX; used by the layer to convert the deadlines
   * of the timed functions. The time stamp is in ticks of the clock of the
   * layer with that identifier: `sysclock` for `CLOCK_MONOTONIC`, and the
   * real-time clock for `CLOCK_REALTIME`, whose ticks count from the Epoch,
   * so that the waits follow the changes of the clock. The result is rounded
   * up to a whole tick, so the deadline is never earlier than requested, and
   * a time before the start gives zero.
   */
  int
  __posix_timespec_to_timestamp (clockid_t clock_id,
                                 const struct timespec* abstime,
                                 uint64_t* timestamp);

  /**
   * @brief Get the time of the platform, in seconds since the Epoch.
   * @par Parameters
   *  None.
   * @return The time, or the seconds since the start, if the platform does
   *  not know the date.
   *
   * @details
   * Not a function of POSIX. It gives the value of `CLOCK_REALTIME` when
   * the clock is used for the first time, unless `clock_settime()` was
   * called before. The weak definition of the layer returns the time of
   * `rtclock`; the semihosting calls define it to ask the host, and an
   * application may define it too.
   */
  int64_t
  __posix_platform_time (void);

  /**
   * @brief Convert a time interval to a number of ticks.
   * @param [in] interval Pointer to the interval.
   * @param [out] ticks Pointer where to store the number of ticks.
   * @retval 0 The number of ticks was stored.
   * @retval EINVAL The interval is not valid.
   *
   * @details
   * Not a function of POSIX; used by the layer. The result is rounded
   * up to a whole tick, so that a wait is never shorter than requested,
   * and is limited to the largest value of the clock.
   */
  int
  __posix_timespec_to_ticks (const struct timespec* interval, uint64_t* ticks);

  /**
   * @brief Convert a number of ticks to a time interval.
   * @param [in] ticks The number of ticks.
   * @param [out] interval Pointer where to store the interval.
   *
   * @details
   * Not a function of POSIX; used by the layer.
   */
  void
  __posix_ticks_to_timespec (uint64_t ticks, struct timespec* interval);

  /**
   * @brief Suspend the calling thread for an interval.
   * @param [in] rqtp Pointer to the interval.
   * @param [out] rmtp Pointer where to store the remaining time, if the
   *  sleep is interrupted, or `nullptr`.
   * @retval 0 The interval elapsed.
   * @retval -1 The interval is not valid, or the sleep was interrupted;
   *  `errno` is `EINVAL` or `EINTR`.
   *
   * @details
   * The sleep is never shorter than the interval. Cannot be invoked from
   * interrupt handlers.
   */
  int
  __posix_nanosleep (const struct timespec* rqtp, struct timespec* rmtp);

  /**
   * @brief Suspend the calling thread, with the selection of the clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or
   *  `CLOCK_MONOTONIC`.
   * @param [in] flags Zero for an interval, or `TIMER_ABSTIME` for a
   *  deadline.
   * @param [in] rqtp Pointer to the interval or to the deadline.
   * @param [out] rmtp Pointer where to store the remaining time of an
   *  interrupted relative sleep, or `nullptr`.
   * @return Zero, or the error number: `EINVAL` for a bad clock, flag, or
   *  time, and `EINTR` for an interrupted sleep.
   *
   * @details
   * Unlike most of the functions, it returns the error number, and does
   * not set `errno`. A deadline on `CLOCK_REALTIME` is converted when the
   * sleep starts, so a later change of the clock does not move it.
   */
  int
  __posix_clock_nanosleep (clockid_t clock_id, int flags,
                           const struct timespec* rqtp, struct timespec* rmtp);

  /**
   * @brief Create a timer.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or
   *  `CLOCK_MONOTONIC`.
   * @param [in] evp Pointer to the notification, or `nullptr`.
   * @param [out] timerid Pointer to the identifier of the timer.
   * @retval 0 The timer was created.
   * @retval -1 The clock or the notification is not supported;
   *  `errno` is `EINVAL`, `ENOTSUP` for thread attributes, or `EAGAIN` if
   *  there is no memory.
   *
   * @details
   * The notifications are `SIGEV_NONE` and `SIGEV_THREAD`; the function
   * of `SIGEV_THREAD` is called by a thread of the layer, one at a time.
   * There are no signals, so `SIGEV_SIGNAL` is not supported, nor is a
   * null pointer, which asks for a signal; both fail with `EINVAL`. The
   * functions of all the timers run one at a time, in one thread, so
   * `sigev_notify_attributes` must be a null pointer, otherwise the function
   * fails with `ENOTSUP`. A function may end the thread with
   * `pthread_exit()`, or by cancellation, which ends only that call.
   */
  int
  __posix_timer_create (clockid_t clock_id, struct sigevent* evp,
                        __posix_timer_t* timerid);

  /**
   * @brief Delete a timer.
   * @param [in] timerid The identifier of the timer.
   * @retval 0 The timer was deleted.
   * @retval -1 The timer is not known; `errno` is `EINVAL`.
   *
   * @details
   * The function does not wait for the end of a notification in progress.
   */
  int
  __posix_timer_delete (__posix_timer_t timerid);

  /**
   * @brief Arm or disarm a timer.
   * @param [in] timerid The identifier of the timer.
   * @param [in] flags Zero for a relative first expiration, or
   *  `TIMER_ABSTIME`.
   * @param [in] value Pointer to the new value; a zero `it_value`
   *  disarms the timer.
   * @param [out] ovalue Pointer where to store the previous value, or
   *  `nullptr`.
   * @retval 0 The timer was set.
   * @retval -1 The timer is not known, or the value is not valid;
   *  `errno` is `EINVAL`.
   *
   * @details
   * The times are rounded up to a whole tick. A relative first expiration
   * is delayed by one more tick, since the current one is partly elapsed,
   * so the timer does not expire early. An interval longer than
   * 2<sup>32</sup> - 1 ticks, the longest duration of the core, is also
   * rounded up to a multiple of the number of core periods which it needs.
   */
  int
  __posix_timer_settime (__posix_timer_t timerid, int flags,
                         const struct itimerspec* value,
                         struct itimerspec* ovalue);

  /**
   * @brief Get the time to the next expiration of a timer.
   * @param [in] timerid The identifier of the timer.
   * @param [out] value Pointer where to store the time and the interval.
   * @retval 0 The value was stored.
   * @retval -1 The timer is not known; `errno` is `EINVAL`.
   */
  int
  __posix_timer_gettime (__posix_timer_t timerid, struct itimerspec* value);

  /**
   * @brief Get the overrun count of a timer.
   * @param [in] timerid The identifier of the timer.
   * @return The number of expirations that did not get a notification,
   *  at the last notification, or `-1` with `errno` `EINVAL`.
   */
  int
  __posix_timer_getoverrun (__posix_timer_t timerid);

#ifdef __cplusplus
}
#endif

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_TIME_H_ */

// ----------------------------------------------------------------------------
