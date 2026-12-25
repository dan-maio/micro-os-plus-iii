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
#include <csetjmp>
#include <cstdint>
#include <limits>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#pragma clang diagnostic ignored "-Wpadded"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

namespace
{
  /**
   * @brief The record of a timer of the layer.
   *
   * @details
   * The identifier of the timer, `timer_t`, is the address of the record.
   * The core timer calls its function from the interrupt of the system
   * clock, where the application function of `SIGEV_THREAD` cannot run,
   * so the function only counts the expiration, and wakes up the
   * notification thread of the layer.
   */
  struct record
  {
    /** @brief The next record of the list. */
    record* next;
    /** @brief The core timer. */
    rtos::timer* object;
    /** @brief The function of the notification, or `nullptr`. */
    void (*function) (sigval);
    /** @brief The value passed to the function. */
    sigval value;
    /** @brief The expirations which were not notified yet. */
    volatile unsigned int pending;
    /** @brief The overrun count of the last notification. */
    volatile unsigned int overrun;
    /** @brief The time stamp of the next expiration, in ticks. */
    uint64_t deadline;
    /** @brief The interval of a periodic timer, in ticks; zero for once. */
    uint64_t interval;
    /** @brief The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`. */
    int clock_id;
    /** @brief True while the timer is armed. */
    volatile bool armed;
    /** @brief True while the next expiration is at a time of
     *  `CLOCK_REALTIME`, and moves when the clock is set. */
    volatile bool absolute_realtime;
    /** @brief True while the function of the application runs. */
    volatile bool in_callback;
    /** @brief True if the timer was deleted while the function ran, and
     *  the notification thread must release the record. */
    volatile bool deleted;
  };

  /**
   * @brief The longest core duration, in ticks.
   *
   * @details
   * The core durations have 32 bits, while the time stamps have 64.
   */
  constexpr uint64_t max_duration
      = std::numeric_limits<rtos::clock::duration_t>::max ();

  /**
   * @brief The longest sleep, time, or interval of the layer, in ticks.
   *
   * @details
   * Longer ones are shortened to it, so that the sums with the time stamps
   * do not overflow; no program can tell the difference.
   */
  constexpr uint64_t max_ticks = std::numeric_limits<uint64_t>::max () / 2;

  /** @brief The list of the records; protected by the scheduler lock. */
  record* timers = nullptr;

  /** @brief The storage of the semaphore which wakes up the thread. */
  alignas (rtos::semaphore) unsigned char notify_semaphore_storage[sizeof (
      rtos::semaphore)];

  /** @brief The semaphore of the notification thread, or `nullptr`. */
  rtos::semaphore* notify_semaphore = nullptr;

  /** @brief True if there is a notification thread. */
  bool notifier_started = false;

  /**
   * @brief The function of the core timers.
   * @param [in] args Pointer to the record.
   *
   * @details
   * Called from the interrupt of the system clock. It updates the time
   * of the next expiration, and, for `SIGEV_THREAD`, counts the
   * expiration and wakes up the notification thread. The core timer of a
   * time longer than the core durations expires also before the deadline,
   * and after the end of a timer armed only once; these expirations are
   * ignored.
   */
  void
  expired (rtos::timer::func_args_t args)
  {
    record* r = static_cast<record*> (args);
    if (!r->armed || rtos::sysclock.now () < r->deadline)
      {
        return;
      }

    // The reload, if any, is an interval, which the clock does not change.
    r->absolute_realtime = false;

    if (r->interval != 0)
      {
        r->deadline += r->interval;
      }
    else
      {
        r->armed = false;
      }

    if (r->function != nullptr)
      {
        r->pending = r->pending + 1;
        notify_semaphore->post ();
      }
  }

  /**
   * @brief Release a record, and its core timer.
   * @param [in] r Pointer to the record, removed from the list.
   */
  void
  destroy_record (record* r)
  {
    delete r->object;
    delete r;
  }

  /**
   * @brief Note the end of the function of a timer.
   * @param [in] r Pointer to the record.
   *
   * @details
   * If the timer was deleted while the function ran, the record is released
   * here.
   */
  void
  end_notification (record* r)
  {
    bool deleted;
    {
      rtos::scheduler::critical_section cs;
      r->in_callback = false;
      deleted = r->deleted;
    }

    if (deleted)
      {
        destroy_record (r);
      }
  }

  /** @brief Where the notification thread continues after a function of
   *  the application ended it. */
  std::jmp_buf notifier_context;

  /**
   * @brief Cleanup handler of the notification thread.
   * @param [in] arg Not used.
   *
   * @details
   * Called if the function of the application ends its thread, with
   * `pthread_exit()` or by cancellation; it is the oldest handler, so it
   * is called last. The thread must serve the other timers, so, after the
   * destructors of the thread-specific data, it does not end, but returns
   * to the notification loop. A new thread would need memory while the old
   * one is not yet released.
   */
  [[noreturn]] void
  abandon_notification (void*)
  {
    posix_layer::run_key_destructors ();
    std::longjmp (notifier_context, 1);
  }

  /**
   * @brief Call the function of a timer.
   * @param [in] r Pointer to the record.
   *
   * @details
   * Returns also if the function ends its thread.
   */
  void
  call_function (record* r)
  {
    // Each function runs as if in a new thread.
    posix_layer::cancellation_reset ();

    if (setjmp (notifier_context) == 0)
      {
        __posix_pthread_cleanup_t cleanup;
        __posix_pthread_cleanup_push (&cleanup, abandon_notification, nullptr);
        r->function (r->value);
        __posix_pthread_cleanup_pop (&cleanup, 0);
      }
  }

  /**
   * @brief The function of the notification thread.
   * @return Never.
   *
   * @details
   * Calls the functions of the timers that expired, one at a time, so a
   * function that blocks delays the others.
   */
  void*
  notifier (void*)
  {
    for (;;)
      {
        notify_semaphore->wait ();

        for (;;)
          {
            record* r;
            unsigned int count = 0;
            {
              rtos::scheduler::critical_section cs;
              for (r = timers; r != nullptr; r = r->next)
                {
                  rtos::interrupts::critical_section ics;
                  if (r->pending != 0)
                    {
                      count = r->pending;
                      r->pending = 0;
                      r->in_callback = true;
                      break;
                    }
                }
            }

            if (r == nullptr)
              {
                break;
              }

            r->overrun = count - 1;

            call_function (r);
            end_notification (r);
          }
      }
  }

  /**
   * @brief Start the notification thread, if there is none.
   * @return True if there is a notification thread.
   *
   * @details
   * The thread is a detached thread of the layer, so the function of the
   * application may use `pthread_exit()` and the cancellation.
   */
  bool
  start_notifier (void)
  {
    {
      rtos::scheduler::critical_section cs;
      if (notifier_started)
        {
          return true;
        }
      if (notify_semaphore == nullptr)
        {
          notify_semaphore
              = new (static_cast<void*> (notify_semaphore_storage))
                  rtos::semaphore_binary (0);
        }
      notifier_started = true;
    }

    __posix_pthread_attr_t attr;
    __posix_pthread_attr_init (&attr);
    __posix_pthread_attr_setdetachstate (&attr,
                                         __POSIX_PTHREAD_CREATE_DETACHED);
    __posix_pthread_attr_setinheritsched (&attr,
                                          __POSIX_PTHREAD_EXPLICIT_SCHED);
    sched_param param{};
    param.sched_priority = static_cast<int> (rtos::thread::priority::high);
    __posix_pthread_attr_setschedparam (&attr, &param);

    __posix_pthread_t th;
    if (__posix_pthread_create (&th, &attr, notifier, nullptr) != 0)
      {
        rtos::scheduler::critical_section cs;
        notifier_started = false;
        return false;
      }
    return true;
  }

  /**
   * @brief Find a record.
   * @param [in] id The identifier of the timer.
   * @return The record, or `nullptr`.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  record*
  find (__posix_timer_t id)
  {
    for (record* r = timers; r != nullptr; r = r->next)
      {
        if (reinterpret_cast<__posix_timer_t> (r) == id)
          {
            return r;
          }
      }
    return nullptr;
  }

  /**
   * @brief Convert a time of a timer to ticks.
   * @param [in] ts Pointer to the time.
   * @param [out] ticks Pointer to the result.
   * @return Zero, or `EINVAL`.
   */
  int
  to_ticks (const timespec* ts, uint64_t* ticks)
  {
    if (ts->tv_sec < 0)
      {
        return EINVAL;
      }

    return __posix_timespec_to_ticks (ts, ticks);
  }

  /**
   * @brief Set `errno`, and return `-1`.
   * @param [in] error The error number.
   * @return Always `-1`.
   */
  int
  fail (int error)
  {
    errno = error;
    return -1;
  }

  /**
   * @brief Start the core timer of an armed timer.
   * @param [in] r The record.
   * @param [in] first The ticks to the next expiration, not zero.
   * @param [in] interval The interval, in ticks; zero for once.
   * @param [in] absolute_realtime True if the expiration is at a time of
   *  `CLOCK_REALTIME`.
   * @par Returns
   *  Nothing.
   *
   * @details
   * The core durations have 32 bits, and a core timer cannot be restarted
   * from its function. For longer times the core timer is periodic, and
   * expires several times before the deadline; `expired()` ignores these
   * expirations. All the deadlines must be among the core expirations, so
   * the interval is a multiple of the core period, to which it is rounded
   * up.
   */
  void
  start_core_timer (record* r, uint64_t first, uint64_t interval,
                    bool absolute_realtime)
  {
    uint64_t period = max_duration;
    if (interval != 0)
      {
        const uint64_t parts = (interval - 1) / max_duration + 1;
        period = (interval - 1) / parts + 1;
        interval = period * parts;
      }
    uint64_t core_first = first;
    uint64_t core_interval = interval != 0 ? period : 0;
    if (first > max_duration)
      {
        core_first = (first - 1) % period + 1;
        core_interval = period;
      }

    {
      rtos::interrupts::critical_section ics;
      r->deadline = rtos::sysclock.now () + first;
      r->interval = interval;
      r->absolute_realtime = absolute_realtime;
      r->armed = true;
    }

    r->object->start (static_cast<rtos::clock::duration_t> (core_first),
                      static_cast<rtos::clock::duration_t> (core_interval));
  }

  /**
   * @brief Sleep for a number of ticks, at least.
   * @param [in] ticks The number of ticks.
   * @param [out] rmtp Pointer to the remaining time, or `nullptr`.
   * @return Zero, or `EINTR`.
   *
   * @details
   * The sleep is until a time stamp, since the core durations, with 32
   * bits, are too short for long sleeps. The current tick is partly
   * elapsed, so one more is needed.
   */
  int
  sleep_ticks (uint64_t ticks, timespec* rmtp)
  {
    const uint64_t end
        = rtos::sysclock.now () + (ticks < max_ticks ? ticks : max_ticks);

    rtos::result_t res = rtos::sysclock.sleep_until (end + 1);
    if (res == EINTR)
      {
        if (rmtp != nullptr)
          {
            const uint64_t now = rtos::sysclock.now ();
            __posix_ticks_to_timespec (end > now ? end - now : 0, rmtp);
          }
        return EINTR;
      }

    return 0;
  }
} // namespace

// ----------------------------------------------------------------------------

namespace os
{
  namespace posix_layer
  {
    void
    move_realtime_timers (int64_t step) noexcept
    {
      rtos::scheduler::critical_section cs;
      for (record* r = timers; r != nullptr; r = r->next)
        {
          uint64_t remaining;
          uint64_t interval;
          {
            rtos::interrupts::critical_section ics;
            if (!r->armed || !r->absolute_realtime)
              {
                continue;
              }
            const uint64_t now = rtos::sysclock.now ();
            const int64_t left = static_cast<int64_t> (
                                     r->deadline > now ? r->deadline - now : 0)
                                 - step;
            // As at the arming, an expiration at once is the next tick.
            remaining = left > 0 ? static_cast<uint64_t> (left) : 1;
            interval = r->interval;
          }
          r->object->stop ();
          start_core_timer (r, remaining < max_ticks ? remaining : max_ticks,
                            interval, true);
        }
    }
  } // namespace posix_layer
} // namespace os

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
  static int
  nanosleep_impl (const timespec* rqtp, timespec* rmtp)
  {
    uint64_t ticks;
    if (rqtp == nullptr || to_ticks (rqtp, &ticks) != 0)
      {
        return fail (EINVAL);
      }

    if (ticks == 0)
      {
        return 0;
      }

    int res = sleep_ticks (ticks, rmtp);
    return res == 0 ? 0 : fail (res);
  }

  static int
  clock_nanosleep_impl (clockid_t clock_id, int flags, const timespec* rqtp,
                        timespec* rmtp)
  {
    if (clock_id != __posix_to_clockid (__POSIX_CLOCK_REALTIME)
        && clock_id != __posix_to_clockid (__POSIX_CLOCK_MONOTONIC))
      {
        return EINVAL;
      }

    if (rqtp == nullptr || (flags != 0 && flags != TIMER_ABSTIME))
      {
        return EINVAL;
      }

    if (flags == 0)
      {
        uint64_t ticks;
        if (to_ticks (rqtp, &ticks) != 0)
          {
            return EINVAL;
          }

        return ticks == 0 ? 0 : sleep_ticks (ticks, rmtp);
      }

    uint64_t timestamp;
    int res = __posix_timespec_to_timestamp (clock_id, rqtp, &timestamp);
    if (res != 0)
      {
        return res;
      }

    return os::posix_layer::clock_of (clock_id).sleep_until (
               static_cast<rtos::clock::timestamp_t> (timestamp))
                   == EINTR
               ? EINTR
               : 0;
  }

  /**
   * @brief Suspend the calling thread for an interval.
   * @param [in] rqtp Pointer to the interval.
   * @param [out] rmtp Pointer to the remaining time, or `nullptr`.
   * @retval 0 The interval elapsed.
   * @retval -1 `errno` is `EINVAL` if the interval is not valid, or `EINTR`.
   *
   * @details
   * A cancellation point. The sleep lasts at least the interval, since one
   * tick is added to the sleep of the core.
   */
  int
  __posix_nanosleep (const timespec* rqtp, timespec* rmtp)
  {
    posix_layer::cancellation_enter ();
    int res = nanosleep_impl (rqtp, rmtp);
    posix_layer::cancellation_leave (res == -1 && errno == EINTR);
    return res;
  }

  /**
   * @brief Suspend the calling thread, on a given clock.
   * @param [in] clock_id The clock, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
   * @param [in] flags Zero for an interval, `TIMER_ABSTIME` for a deadline.
   * @param [in] rqtp Pointer to the interval or to the deadline.
   * @param [out] rmtp Pointer to the remaining time, or `nullptr`.
   * @return Zero, or the error number: `EINVAL`, or `EINTR`.
   *
   * @details
   * A cancellation point. Unlike `nanosleep()`, it does not set `errno`.
   */
  int
  __posix_clock_nanosleep (clockid_t clock_id, int flags, const timespec* rqtp,
                           timespec* rmtp)
  {
    posix_layer::cancellation_enter ();
    int res = clock_nanosleep_impl (clock_id, flags, rqtp, rmtp);
    posix_layer::cancellation_leave (res == EINTR);
    return res;
  }

  int
  __posix_timer_create (clockid_t clock_id, struct sigevent* evp,
                        __posix_timer_t* timerid)
  {
    // There are no timers of the CPU time.
    uint64_t cycles = 0;
    if (os::posix_layer::thread_cpu_time (static_cast<int> (clock_id),
                                          &cycles))
      {
        return fail (ENOTSUP);
      }

    if (timerid == nullptr
        || (clock_id != __posix_to_clockid (__POSIX_CLOCK_REALTIME)
            && clock_id != __posix_to_clockid (__POSIX_CLOCK_MONOTONIC)))
      {
        return fail (EINVAL);
      }

    void (*function) (sigval) = nullptr;
    sigval value;
    value.sival_ptr = nullptr;
    // POSIX: a null pointer asks for a signal, and there are no signals.
    if (evp == nullptr)
      {
        return fail (EINVAL);
      }

    if (evp->sigev_notify == SIGEV_THREAD)
      {
        if (evp->sigev_notify_function == nullptr)
          {
            return fail (EINVAL);
          }
        // All the functions run in one thread, so a request for a priority
        // or a stack cannot be honoured.
        if (evp->sigev_notify_attributes != nullptr)
          {
            return fail (ENOTSUP);
          }
        function = evp->sigev_notify_function;
        value = evp->sigev_value;
      }
    else if (evp->sigev_notify != SIGEV_NONE)
      {
        return fail (EINVAL);
      }

    if (function != nullptr && !start_notifier ())
      {
        return fail (EAGAIN);
      }

    record* r = posix_layer::try_new ([&]
      {
        return new (std::nothrow)
            record{ nullptr, nullptr, function,
                    value,   0,       0,
                    0,       0,       static_cast<int> (clock_id),
                    false,   false,   false,
                    false };
      });
    if (r == nullptr)
      {
        return fail (EAGAIN);
      }

    r->object = posix_layer::create_object<rtos::timer> (
        "posix", expired, r, rtos::timer::periodic_initializer);
    if (r->object == nullptr)
      {
        delete r;
        return fail (EAGAIN);
      }
    {
      rtos::scheduler::critical_section cs;
      r->next = timers;
      timers = r;
    }

    *timerid = reinterpret_cast<__posix_timer_t> (r);
    return 0;
  }

  /**
   * @brief Delete a timer.
   * @param [in] timerid The identifier of the timer.
   * @retval 0 The timer was deleted.
   * @retval -1 `errno` is `EINVAL` if the timer is not known.
   *
   * @details
   * The function does not wait for the end of a notification in progress,
   * which may be the caller; the record of the timer is released when the
   * function of the notification returns.
   */
  int
  __posix_timer_delete (__posix_timer_t timerid)
  {
    record* r;
    {
      rtos::scheduler::critical_section cs;
      r = find (timerid);
      if (r == nullptr)
        {
          return fail (EINVAL);
        }

      for (record** pp = &timers; *pp != nullptr; pp = &(*pp)->next)
        {
          if (*pp == r)
            {
              *pp = r->next;
              break;
            }
        }
    }

    r->object->stop ();

    // While the function of the timer runs, the record is used by the
    // notification thread, which releases it after the function returns.
    bool in_use;
    {
      rtos::scheduler::critical_section cs;
      in_use = r->in_callback;
      r->deleted = in_use;
    }

    if (!in_use)
      {
        destroy_record (r);
      }
    return 0;
  }

  int
  __posix_timer_settime (__posix_timer_t timerid, int flags,
                         const struct itimerspec* value,
                         struct itimerspec* ovalue)
  {
    if (value == nullptr || (flags != 0 && flags != TIMER_ABSTIME))
      {
        return fail (EINVAL);
      }

    uint64_t first = 0;
    uint64_t interval = 0;
    bool disarm = value->it_value.tv_sec == 0 && value->it_value.tv_nsec == 0;
    if (to_ticks (&value->it_interval, &interval) != 0)
      {
        // POSIX: an error only for a timer which is armed.
        if (!disarm)
          {
            return fail (EINVAL);
          }
        interval = 0;
      }

    record* r;
    {
      rtos::scheduler::critical_section cs;
      r = find (timerid);
    }
    if (r == nullptr)
      {
        return fail (EINVAL);
      }

    if (!disarm)
      {
        if (flags == 0)
          {
            if (to_ticks (&value->it_value, &first) != 0)
              {
                return fail (EINVAL);
              }
          }
        else
          {
            uint64_t timestamp;
            if (__posix_timespec_to_timestamp (
                    __posix_to_clockid (r->clock_id), &value->it_value,
                    &timestamp)
                != 0)
              {
                return fail (EINVAL);
              }
            const uint64_t now = os::posix_layer::clock_of (
                                     static_cast<clockid_t> (r->clock_id))
                                     .now ();
            first = timestamp > now ? timestamp - now : 0;
          }
      }

    if (ovalue != nullptr)
      {
        __posix_timer_gettime (timerid, ovalue);
      }

    r->object->stop ();
    if (disarm)
      {
        rtos::interrupts::critical_section ics;
        r->armed = false;
        // The reload value last set, returned by timer_gettime().
        r->interval = interval > max_ticks ? max_ticks : interval;
        return 0;
      }

    if (first == 0)
      {
        // As the core, an expiration at once is the next tick.
        first = 1;
      }

    if (first > max_ticks)
      {
        first = max_ticks;
      }
    // The current tick is partly elapsed, so one more is needed for a
    // relative timer not to expire early, as in `sleep_ticks()`.
    if (flags == 0)
      {
        ++first;
      }
    if (interval > max_ticks)
      {
        interval = max_ticks;
      }

    start_core_timer (r, first, interval,
                      flags == TIMER_ABSTIME
                          && r->clock_id
                                 == static_cast<int> (__posix_to_clockid (
                                     __POSIX_CLOCK_REALTIME)));
    return 0;
  }

  int
  __posix_timer_gettime (__posix_timer_t timerid, struct itimerspec* value)
  {
    if (value == nullptr)
      {
        return fail (EINVAL);
      }

    rtos::scheduler::critical_section cs;
    record* r = find (timerid);
    if (r == nullptr)
      {
        return fail (EINVAL);
      }

    uint64_t remaining = 0;
    uint64_t interval;
    {
      rtos::interrupts::critical_section ics;
      interval = r->interval;
      if (r->armed)
        {
          const uint64_t now = rtos::sysclock.now ();
          remaining = r->deadline > now ? r->deadline - now : 0;
        }
    }

    __posix_ticks_to_timespec (remaining, &value->it_value);
    __posix_ticks_to_timespec (interval, &value->it_interval);
    return 0;
  }

  int
  __posix_timer_getoverrun (__posix_timer_t timerid)
  {
    rtos::scheduler::critical_section cs;
    record* r = find (timerid);
    if (r == nullptr)
      {
        return fail (EINVAL);
      }

    const unsigned int overrun = r->overrun;
    return overrun > __POSIX_DELAYTIMER_MAX ? __POSIX_DELAYTIMER_MAX
                                            : static_cast<int> (overrun);
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/timer-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
