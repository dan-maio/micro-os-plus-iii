/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2016-2026 Liviu Ionescu. All rights reserved.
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

#include <cmsis-plus/rtos/os.h>
#include <cmsis-plus/diag/instrumentation.h>

// ----------------------------------------------------------------------------

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif

// ----------------------------------------------------------------------------

namespace os
{
  namespace rtos
  {
    // ------------------------------------------------------------------------

    /**
     * @class timer::attributes
     *
     * @details
     * Allow to assign a name to the timer.
     *
     * To simplify access, the member variables are public and do not
     * require accessors or mutators.
     *
     * If the attributes are modified **after** the timer creation,
     * the timer attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  No POSIX similar functionality identified, but inspired by POSIX
     *  attributes used in
     * [<pthread.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  (IEEE Std 1003.1-2024, Issue 8).
     */

    /**
     * @details
     * This variable can be used to create a single run timer.
     */
    const timer::attributes timer::once_initializer;

    /**
     * @details
     * This variable can be used to create a periodic timer.
     */
    const timer::attributes_periodic timer::periodic_initializer;

    // ------------------------------------------------------------------------

    /**
     * @class timer
     *
     * @details
     * The CMISIS++ timer schedules the execution of a user function after
     * a programmable interval. If the timer is periodic, the function is
     * rescheduled automatically until the timer is stopped.
     *
     * @par Example
     *
     * @code{.cpp}
     * #include <cmsis-plus/rtos/os.h>
     * #include <cstdlib>
     *
     * using namespace os::rtos;
     *
     * // Thread function.
     * void
     * func(void* args)
     * {
     *   // Do something.
     *   ...
     * }
     *
     * int
     * os_main(int argc, char* argv[])
     * {
     *   // Construct new thread, with function and no arguments.
     *   timer tm { func, nullptr };
     *
     *   // Schedule func() to be executed after 100 ticks.
     *   tm.start(100);
     *
     *   // Do something.
     *
     *   return 0;
     * }
     * @endcode
     *
     * @par POSIX compatibility
     *  No POSIX similar functionality identified.
     */

    // ========================================================================
    /**
     * @details
     * This constructor shall initialise a timer object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the timer attributes shall not be affected.
     *
     * Upon successful initialisation, the state of the
     * timer object shall become initialised.
     *
     * Only the timer object itself may be used for running
     * the function. It is not allowed to make copies of
     * timer objects.
     *
     * In cases where default condition variable attributes are
     * appropriate, the variables `timer::once_initializer`
     * or `timer::periodic_initializer` can be used to
     * initialise timers.
     * The effect shall be equivalent to creating a timer
     * object with the simple constructor.
     *
     * If the _attr_ attributes are modified **after** the timer creation,
     * the timer attributes shall not be affected.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    timer::timer (func_t function, func_args_t args, const attributes& attr)
        : timer{ nullptr, function, args, attr }
    {
    }

    /**
     * @details
     * This constructor shall initialise a named timer object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the timer attributes shall not be affected.
     *
     * Upon successful initialisation, the state of the
     * timer object shall become initialised.
     *
     * Only the timer object itself may be used for running
     * the function. It is not allowed to make copies of
     * timer objects.
     *
     * In cases where default condition variable attributes are
     * appropriate, the variables `timer::once_initializer`
     * or `timer::periodic_initializer` can be used to
     * initialise timers.
     * The effect shall be equivalent to creating a timer
     * object with the simple constructor.
     *
     * If the _attr_ attributes are modified **after** the timer creation,
     * the timer attributes shall not be affected.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    timer::timer (const char* name, func_t function, func_args_t args,
                  const attributes& attr)
        : object_named_system{ name }
    {
      instrumentation::timer::create (this, attr.tm_type);

#if defined(OS_TRACE_RTOS_TIMER)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_throw (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_throw (function != nullptr, EINVAL);

      type_ = attr.tm_type;
      func_ = function;
      func_args_ = args;

#if !defined(OS_USE_RTOS_PORT_TIMER)
      clock_ = attr.clock != nullptr ? attr.clock : &sysclock;
#endif

#if defined(OS_USE_RTOS_PORT_TIMER)

      port::timer::create (this, function, args);

#else

      period_ = 0;

#endif
      state_ = state::initialized;

      instrumentation::timer::create_return (this);
    }

    /**
     * @details
     * This destructor shall destroy the timer object; the object
     * becomes, in effect, uninitialised. An implementation may cause
     * the destructor to set the object to an invalid value.
     *
     * If the timer is running, it must be automatically stopped.
     *
     * @note On SMP, if the timer expires on another CPU at the same
     *  time, the timer function may still be called once after the
     *  destructor returns, with the original arguments; keep them valid
     *  until then.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    timer::~timer ()
    {
      instrumentation::timer::destroy (this);

#if defined(OS_TRACE_RTOS_TIMER)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

#if defined(OS_USE_RTOS_PORT_TIMER)

      port::timer::destroy (this);

#else

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (state_ == state::running)
          {
            timer_node_.unlink ();
          }
        // Changed under the same lock as the callback's re-arm, so that a
        // callback running on another CPU cannot re-arm a destroyed timer.
        state_ = state::destroyed;
        // ----- Exit critical section ----------------------------------------
      }

#endif
#if defined(OS_USE_RTOS_PORT_TIMER)
      state_ = state::destroyed;
#endif

      instrumentation::timer::destroy_return (this);
    }

    /**
     * @details
     * The first expiration and the period are the same value. If the
     * period is 0, it is automatically adjusted to 1.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    timer::start (clock::duration_t period)
    {
      if (period == 0)
        {
          period = 1;
        }

      return start (period, period);
    }

    /**
     * @details
     * The timer expires for the first time after `first` clock units,
     * counted as for `clock::wait_for()`, and, for a periodic timer, then
     * every `interval` units. If `first` is 0, it is automatically
     * adjusted to 1. If the timer is running, it is restarted with the
     * new values.
     *
     * A periodic timer started with an `interval` of 0 expires only once,
     * and then completes, as a one-shot timer, so a single periodic timer
     * covers all the combinations of `timer_settime()`. For a one-shot
     * timer, the `interval` is ignored.
     *
     * A first expiration different from the interval is useful for:
     * - a delayed start, for example sampling a sensor every 10 ticks,
     *   but only after it had time to warm up;
     * - staggering several periodic timers with the same interval, with
     *   different first expirations, so that their functions do not all
     *   run in the same tick;
     * - a long first timeout followed by a shorter polling interval;
     * - a timer that must not drift: the next expiration is always the
     *   previous one plus the interval, whereas a function that restarts
     *   a one-shot timer measures from the moment when it runs.
     *
     * The same combinations exist in other APIs, such as POSIX
     * `timer_settime()`, Linux `timerfd_settime()`, Zephyr
     * `k_timer_start()`, and the Windows timer queues.
     *
     * @note When the timers are delegated to the port
     *  (`OS_USE_RTOS_PORT_TIMER`), a periodic timer must have the same
     *  `interval` and `first`, and `ENOTSUP` is returned otherwise.
     *
     * @par POSIX compatibility
     *  Inspired by `timer_settime()`
     *  from
     * [`<time.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/time.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - the first expiration is relative.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    timer::start (clock::duration_t first, clock::duration_t interval)
    {
      instrumentation::timer::start (this, first);

#if defined(OS_TRACE_RTOS_TIMER)
#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
      trace::printf ("%s(%u, %u) @%p %s\n", __func__,
                     static_cast<unsigned int> (first),
                     static_cast<unsigned int> (interval), this, name ());
#pragma GCC diagnostic pop
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      if (first == 0)
        {
          first = 1;
        }

      result_t res;

#if defined(OS_USE_RTOS_PORT_TIMER)

      os_assert_err (type_ == run::once || interval == first, ENOTSUP);

      res = port::timer::start (this, first);

#else

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // If started, stop. Only then change the time stamp, since the list
        // is ordered by it.
        timer_node_.unlink ();

        // Used only by the periodic timers; 0 means a single expiration.
        period_ = interval;
        timer_node_.timestamp = clock_->steady_now () + first;
        clock_->steady_list ().link (timer_node_);

        // Under the same lock, otherwise the timer may expire in between,
        // and the `completed` state, set by internal_expire_(), be lost.
        state_ = state::running;
        // ----- Exit critical section ----------------------------------------
      }
      res = result::ok;

#endif

#if defined(OS_USE_RTOS_PORT_TIMER)
      if (res == result::ok)
        {
          state_ = state::running;
        }
#endif

      instrumentation::timer::start_retval (this, res);
      return res;
    }

    /**
     * @details
     * Remove the timer from the clock schedule list, so that the next
     * execution of the function is cancelled.
     *
     * A stopped timer can be restarted later with `start()`.
     *
     * @note On SMP, if the timer expires on another CPU at the same
     *  time, the timer function may still be called once after
     *  `stop()` returns; the timer is not rescheduled afterwards.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    timer::stop (void)
    {
      instrumentation::timer::stop (this);

#if defined(OS_TRACE_RTOS_TIMER)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      result_t res;

#if defined(OS_USE_RTOS_PORT_TIMER)

      if (state_ != state::running)
        {
          instrumentation::timer::stop_retval (this, EAGAIN);
          return EAGAIN;
        }

      res = port::timer::stop (this);
      state_ = state::stopped;

      state_ = state::stopped;

#else

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // Test and stop under the same lock as the expiry (see
        // internal_expire_()), which may have relinked a periodic timer, or
        // completed a one-shot one.
        if (state_ == state::running)
          {
            timer_node_.unlink ();
            state_ = state::stopped;
            res = result::ok;
          }
        else
          {
            res = EAGAIN;
          }
        // ----- Exit critical section ----------------------------------------
      }

#endif

      instrumentation::timer::stop_retval (this, res);
      return res;
    }

#if !defined(OS_USE_RTOS_PORT_TIMER)

    /**
     * @cond ignore
     */

    // Called by timer_node::expire(), in the interrupts critical
    // section that unlinked the timer node. Only the bookkeeping is done
    // here; the user function is returned in `deferred` and called after
    // the critical section. Relinking a periodic timer in the same
    // critical section means that on SMP a stop() or a destruction on
    // another CPU either happens before (the node is not found) or
    // after (the relinked node is removed), never in between.
    void
    timer::internal_expire_ (
        internal::timestamp_node::deferred_action& deferred)
    {
      instrumentation::timer::callback (this);

      // A periodic timer with a zero interval expires only once.
      if (type_ == run::periodic && period_ != 0)
        {
          // Re-arm the timer for the next period.
          timer_node_.timestamp += period_;
          clock::timestamp_t now = clock_->steady_now ();
          if (timer_node_.timestamp <= now)
            {
              // Prevent burst loop if callback or ISR was delayed
              timer_node_.timestamp = now + period_;
            }

          clock_->steady_list ().link (timer_node_);
        }
      else
        {
          state_ = state::completed;
        }

      // The user function, called after the critical section; copied,
      // so that the timer object is not accessed after it.
      deferred.func = func_;
      deferred.args = func_args_;
      deferred.timer = this;
    }

    /**
     * @endcond
     */

#endif

    // ------------------------------------------------------------------------

  } /* namespace rtos */
} /* namespace os */

// ----------------------------------------------------------------------------
