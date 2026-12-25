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
     * @details
     * The os::rtos::semaphore namespace groups semaphore types,
     * attributes and initialisers.
     */

    /**
     * @class semaphore::attributes
     *
     * @details
     * Allow to assign a name and custom attributes (like initial count,
     * max count) to the semaphore.
     *
     * To simplify access, the member variables are public and do not
     * require accessors or mutators.
     *
     * If the attributes are modified **after** the semaphore creation,
     * the semaphore attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  No POSIX similar functionality identified, but inspired by POSIX
     *  attributes used in
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @var semaphore::count_t semaphore::attributes::sm_initial_value
     *
     * @details
     * This values represents the number of resources initially
     * available to the semaphore.
     */

    /**
     * @var semaphore::count_t semaphore::attributes::sm_max_value
     *
     * @details
     * This values represents the maximum number of resources
     * available to the semaphore.
     */

    /**
     * @details
     * This variable is used by the default constructor.
     */
    const semaphore::attributes_binary semaphore::initializer_binary{ 0 };

    // ------------------------------------------------------------------------

    /**
     * @class semaphore
     *
     * @details
     * Semaphores allow threads and interrupts to synchronise their actions.
     *
     * A useful way to think of a semaphore as used in the real-world
     * systems is as a record of how many units of a particular resource
     * are available, coupled with operations to safely (i.e., without
     * race conditions) adjust that record as units are required or
     * become free, and, if necessary, wait until a unit of the resource
     * becomes available. Semaphores are a useful tool in the prevention
     * of race conditions; however, their use is by no means a guarantee
     * that a program is free from these problems. Semaphores which allow
     * an arbitrary resource count are called counting semaphores, while
     * semaphores which are restricted to the values 0 and 1 (or
     * locked/unlocked, unavailable/available) are called binary semaphores.
     *
     * Semaphores should generally be used to synchronise threads with
     * events occurring on interrupts.
     *
     * For inter-thread synchronisation, to avoid cases of priority
     * inversion, more suitable are mutexes.
     *
     * @par POSIX compatibility
     *  Inspired by `sem_t`
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @details
     * This constructor shall initialise a named generic semaphore object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the semaphore attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * semaphore object shall become initialised.
     *
     * Only the semaphore object itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * semaphore objects.
     *
     * In cases where default semaphore attributes are
     * appropriate, the variable `semaphore::initializer_binary`
     * can be used to
     * initialise semaphores.
     * The effect shall be equivalent to creating a semaphore
     * object with the default constructor.
     *
     * If the _attr_ attributes are modified **after** the semaphore creation,
     * the semaphore attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_init()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_init.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    semaphore::semaphore (const char* name, const attributes& attr)
        : semaphore{ name, attr.sm_max_value, attr.sm_initial_value, attr }
    {
    }

    /**
     * @cond ignore
     */

    semaphore::semaphore (const char* name, const count_t max_value,
                          const count_t initial_value,
                          const attributes& attr
#if defined(OS_USE_RTOS_PORT_SEMAPHORE)
                          __attribute__ ((unused))
#endif
                          )
        : object_named_system{ name }, //
          max_value_ (max_value), //
          initial_value_ (initial_value)
    {
      instrumentation::semaphore::create (this);

#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s %u %u\n", __func__, this, this->name (),
                     initial_value, max_value_);
#endif

      // Don't call this from interrupt handlers.
      os_assert_throw (!interrupts::in_handler_mode (), EPERM);

      // The CMSIS validator requires the max_value to be equal to
      // the initial count, which can be 0, but we patch it on the way.
      assert (max_value_ > 0);
      assert (initial_value >= 0);
      assert (initial_value <= max_value_);

      count_ = initial_value;

#if !defined(OS_USE_RTOS_PORT_SEMAPHORE)
      clock_ = attr.clock != nullptr ? attr.clock : &sysclock;
#endif

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      port::semaphore::create (this);

#else

      internal_init_ ();

#endif

      instrumentation::semaphore::create_return (this);
    }

    /**
     * @endcond
     */

    /**
     * @details
     * This destructor shall destroy the semaphore object; the object
     * becomes, in effect, uninitialised. An implementation may cause
     * the destructor to set the object to an invalid value.
     *
     * It is safe to destroy an initialised semaphore upon which
     * no threads are currently blocked. The effect of destroying
     * a semaphore upon which other threads are currently blocked
     * is undefined.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_destroy()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_destroy.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    semaphore::~semaphore ()
    {
      instrumentation::semaphore::destroy (this);

#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      port::semaphore::destroy (this);

#else

      // There must be no threads waiting for this semaphore.
      assert (list_.empty ());

#endif

      instrumentation::semaphore::destroy_return (this);
    }

    /**
     * @cond ignore
     */

    void
    semaphore::internal_init_ (void)
    {

      count_ = initial_value_;

#if !defined(OS_USE_RTOS_PORT_SEMAPHORE)

      // Wake-up all threads, if any.
      // Need not be inside the critical section,
      // the list is protected by inner `resume_one()`.
      list_.resume_all ();

#endif /* !defined(OS_USE_RTOS_PORT_SEMAPHORE) */
    }

    /*
     * Internal function.
     * Should be called from an interrupts critical section.
     */
    bool
    semaphore::internal_try_wait_ (void)
    {
      if (count_ > 0)
        {
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
          --count_;
#pragma GCC diagnostic pop

#if defined(OS_TRACE_RTOS_SEMAPHORE)
          trace::printf ("%s() @%p %s >%u\n", __func__, this, name (), count_);
#endif
          return true;
        }

        // Count may be 0.
#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s false\n", __func__, this, name ());
#endif
      return false;
    }

    /**
     * @details
     * Called by `kill()`, for a thread which received the token from
     * `post()`, but was killed before it returned.
     */
    void
    semaphore::internal_release_grant_ (internal::suspended_thread_node& node)
    {
      static_cast<semaphore*> (node.object_)->post ();
    }

    /**
     * @endcond
     */

    /**
     * @details
     * Perform a post operation on the semaphore, informing
     * the waiting consumers that one more resource is available.
     *
     * If no thread waits for the semaphore, the count is incremented,
     * up to `max_value`; when it is already `max_value`, the function
     * fails with `EAGAIN`.
     *
     * If threads wait for the semaphore, the count remains zero, and
     * the token is given directly to the highest priority waiting
     * thread; if more threads have that priority, to the one which
     * has been waiting the longest. That thread returns successfully
     * from its call to `wait()`, `timed_wait()`, or `try_wait()`
     * (direct hand-off). Another thread, even with a higher priority,
     * cannot take the token before it, for example with `try_wait()`.
     * If the thread is killed before it returns, the token is posted
     * again.
     *
     * As a consequence, a binary semaphore used as a lock by threads
     * which release it and take it again in a loop passes between them
     * at each `post()`, with a context switch each time; use a mutex
     * for locking.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_post()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_post.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @note Can be invoked from Interrupt Service Routines.
     *
     * @warning Applications using these functions may be subject to priority
     * inversion.
     */
    result_t
    semaphore::post (void)
    {

      instrumentation::semaphore::post (this);

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      result_t res = port::semaphore::post (this);
      instrumentation::semaphore::post_retval (this, res);
      return res;

#else

      // Don't call this from high priority interrupts.
      assert (port::interrupts::is_priority_valid ());

      thread* granted;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // If a thread waits, give it the token directly; the count remains
        // zero.
        granted = list_.grant_head (nullptr);
        if (granted == nullptr)
          {
            if (count_ >= this->max_value_)
              {
#if defined(OS_TRACE_RTOS_SEMAPHORE)
                trace::printf ("%s() @%p %s EAGAIN\n", __func__, this,
                               name ());
#endif
                instrumentation::semaphore::post_retval (this, EAGAIN);
                return EAGAIN;
              }

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
            ++count_;
#pragma GCC diagnostic pop
          }

#if defined(OS_TRACE_RTOS_SEMAPHORE)
        trace::printf ("%s() @%p %s count %u\n", __func__, this, name (),
                       count_);
#endif
        // ----- Exit critical section ----------------------------------------
      }

      if (granted != nullptr)
        {
          granted->resume ();
        }

      instrumentation::semaphore::post_retval (this, result::ok);
      return result::ok;

#endif
    }

    /**
     * @details
     * Perform a lock operation on the semaphore.
     *
     * If the current value is positive, it is decremented, and
     * the call returns immediately
     *
     * If the semaphore
     * value is currently zero, then the calling thread shall not
     * return from the call to wait() until it either
     * locks the semaphore or the call is interrupted by a signal.
     *
     * Upon successful return, the state of the semaphore shall
     * be locked and shall remain locked until the `post()`
     * function is executed and returns successfully.
     *
     * The function can be interrupted with `thread::interrupt()`.
     * If `post()` gave the token to the thread before the interrupt
     * was observed, the token is kept and the function returns
     * `result::ok`.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_wait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_wait.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @warning Applications using these functions may be subject to priority
     * inversion.
     */
    result_t
    semaphore::wait ()
    {
      instrumentation::semaphore::wait (this);

#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s <%u\n", __func__, this, name (), count_);
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      result_t res = port::semaphore::wait (this);

      instrumentation::semaphore::wait_retval (this, res);
      return res;

#else

      // Extra test before entering the loop, with its inherent weight.
      // Trade size for speed.
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (internal_try_wait_ ())
          {
            instrumentation::semaphore::wait_retval (this, result::ok);
            return result::ok;
          }
        // ----- Exit critical section ----------------------------------------
      }

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      // post() may give the token directly to this thread; if it is killed
      // before it returns, the token is posted again.
      node.release_ = internal_release_grant_;
      node.object_ = this;

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            if (internal_try_wait_ ())
              {
                instrumentation::semaphore::wait_retval (this, result::ok);
                return result::ok;
              }

            // A pending interrupt() ends the wait before blocking, since
            // an interrupt() which arrived while this thread was not
            // yet suspended could not wake it.
            if (crt_thread.interrupted ())
              {
                instrumentation::semaphore::wait_retval (this, EINTR);
                return EINTR;
              }

            // Add this thread to the semaphore waiting list.
            scheduler::internal_link_node (
                list_, node,
                OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_SEMAPHORE);
            // state::suspended set in above link().
            // ----- Exit critical section ------------------------------------
          }

          scheduler::internal_reschedule ();

          // Remove the thread from the semaphore waiting list,
          // if not already removed by post().
          scheduler::internal_unlink_node (node);

          // The token was given to this thread, so it is already taken,
          // even if the thread was interrupted meanwhile.
          if (node.is_granted_)
            {
              instrumentation::semaphore::wait_retval (this, result::ok);
              return result::ok;
            }

          // The thread was not resumed by post(), which gives the token, so
          // there is no wake-up to pass on.
          if (crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_SEMAPHORE)
              trace::printf ("%s() EINTR @%p %s\n", __func__, this, name ());
#endif
              instrumentation::semaphore::wait_retval (this, EINTR);
              return EINTR;
            }
        }

      /* NOTREACHED */
      // instrumentation::semaphore::wait_retval (this, ENOTRECOVERABLE);
      return ENOTRECOVERABLE;

#endif
    }

    /**
     * @details
     * Tries to perform a lock operation only if the semaphore is currently
     * not locked; that is, if the semaphore value is currently
     * positive it decrements it and returns success.
     * Otherwise, it shall not lock the semaphore.
     *
     * Upon successful return, the state of the semaphore shall
     * be locked and shall remain locked until the `post()`
     * function is executed and returns successfully.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_trywait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_trywait.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @note Can be invoked from Interrupt Service Routines.
     *
     * @warning Applications using these functions may be subject to priority
     * inversion.
     */
    result_t
    semaphore::try_wait ()
    {
      instrumentation::semaphore::try_wait (this);

#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s <%u\n", __func__, this, name (), count_);
#endif

      // Don't call this from high priority interrupts.
      assert (port::interrupts::is_priority_valid ());

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      result_t res = port::semaphore::try_wait (this);

      instrumentation::semaphore::try_wait_retval (this, res);
      return res;

#else

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (internal_try_wait_ ())
          {
            instrumentation::semaphore::try_wait_retval (this, result::ok);
            return result::ok;
          }
        else
          {
            instrumentation::semaphore::try_wait_retval (this, EWOULDBLOCK);
            return EWOULDBLOCK;
          }
        // ----- Exit critical section ----------------------------------------
      }

#endif
    }

    /**
     * @details
     * Try to perform a lock operation; if the semaphore cannot be
     * locked without waiting for another process or thread to
     * unlock the semaphore by performing a `post()`
     * function, this wait shall be terminated when the specified
     * timeout expires.
     *
     * If `post()` gave the token to the thread, or if the semaphore has a
     * token when the thread runs again, the function succeeds, even if the
     * deadline passed meanwhile. A token given by `post()` is kept even if
     * the thread was interrupted before it ran again.
     *
     * The timeout shall expire after the number of time units (that
     * is when the value of that clock equals or exceeds (now()+duration).
     * The resolution of the timeout shall be the resolution of the
     * clock on which it is based.
     *
     * Under no circumstance shall the function fail with a timeout
     * if the semaphore can be locked immediately. The validity of
     * the timeout need not be checked if the semaphore can be
     * locked immediately.
     *
     * The clock used for timeouts can be specified via the `clock`
     * attribute. By default, the clock derived from the scheduler
     * timer is used, and the durations are expressed in ticks.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_timedwait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_timedwait.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - the timeout is not expressed as an absolute time point, but
     * as a relative number of timer ticks (by default, the SysTick
     * clock for CMSIS).
     *  - for consistency reasons, EWOULDBLOCK is used, instead of EAGAIN
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @warning Applications using these functions may be subject to priority
     * inversion.
     *
     * @note The timeout is relative, so the name `wait_for()` would be more
     * consistent with `clock::sleep_for()` and with ISO C++.
     * `sem_timedwait()`, whose name is similar, has an absolute time.
     */
    result_t
    semaphore::timed_wait (clock::duration_t timeout)
    {
      instrumentation::semaphore::timed_wait (this, timeout);

#if defined(OS_TRACE_RTOS_SEMAPHORE)
#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
      trace::printf ("%s(%u) @%p %s <%u\n", __func__,
                     static_cast<unsigned int> (timeout), this, name (),
                     count_);
#pragma GCC diagnostic pop
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      result_t res = port::semaphore::timed_wait (this, timeout);

      instrumentation::semaphore::timed_wait_retval (this, res);
      return res;

#else

      result_t res = internal_timed_wait_ (
          *clock_, clock_->steady_now () + timeout, false);
      instrumentation::semaphore::timed_wait_retval (this, res);
      return res;

#endif
    }

    /**
     * @details
     * The deadline is compared with `now()` of the clock of the semaphore.
     * It is the same as `wait_until (timestamp, clock)`, with that clock.
     */
    result_t
    semaphore::wait_until (clock::timestamp_t timestamp)
    {
      return wait_until (timestamp, *clock_);
    }

    /**
     * @details
     * If the semaphore cannot be locked immediately, wait until it is
     * posted, or until `clk.now()` reaches the deadline. A deadline which
     * already passed fails with `ETIMEDOUT` without waiting; the function
     * never fails with a timeout if the semaphore can be locked
     * immediately.
     *
     * On an adjustable clock, such as `rtclock`, the deadline follows the
     * changes of the offset.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_clockwait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_clockwait.html).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    semaphore::wait_until (clock::timestamp_t timestamp, clock& clk)
    {
#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s <%u\n", __func__, this, name (), count_);
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      // The port has only relative waits.
      clock::duration_t timeout = clk.internal_duration_to_ (timestamp);
      return port::semaphore::timed_wait (this, timeout);

#else

      return internal_timed_wait_ (clk, timestamp, true);

#endif
    }

#if !defined(OS_USE_RTOS_PORT_SEMAPHORE)

    /**
     * @details
     * The common part of `timed_wait()` and `wait_until()`.
     */
    result_t
    semaphore::internal_timed_wait_ (clock& clk, clock::timestamp_t timestamp,
                                     bool is_absolute)
    {
      // Extra test before entering the loop, with its inherent weight.
      // Trade size for speed.
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (internal_try_wait_ ())
          {
            return result::ok;
          }
        // ----- Exit critical section ----------------------------------------
      }

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      // post() may give the token directly to this thread; if it is killed
      // before it returns, the token is posted again.
      node.release_ = internal_release_grant_;
      node.object_ = this;

      internal::clock_timestamps_list& clock_list
          = is_absolute ? clk.internal_absolute_list () : clk.steady_list ();
      clock::timestamp_t timeout_timestamp = timestamp;

      // Prepare a timeout node pointing to the current thread.
      internal::timeout_thread_node timeout_node{ timeout_timestamp,
                                                  crt_thread };

      // The deadline passed while the thread waited.
      // A deadline already passed fails without waiting, as POSIX
      // requires; a relative timeout waits at least until the next tick.
      bool is_expired = is_absolute && (clk.now () >= timestamp);

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            if (internal_try_wait_ ())
              {
                return result::ok;
              }

            // A pending interrupt() ends the wait before blocking, since
            // an interrupt() which arrived while this thread was not
            // yet suspended could not wake it.
            if (crt_thread.interrupted ())
              {
                return EINTR;
              }

            // Still not available after the deadline; there is no wake-up
            // to pass on.
            if (is_expired)
              {
#if defined(OS_TRACE_RTOS_SEMAPHORE)
                trace::printf ("%s() ETIMEDOUT @%p %s\n", __func__, this,
                               name ());
#endif
                return ETIMEDOUT;
              }

            // Add this thread to the semaphore waiting list,
            // and the clock timeout list.
            scheduler::internal_link_node (
                list_, node, clock_list, timeout_node,
                OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_SEMAPHORE);
            // state::suspended set in above link().
            // ----- Exit critical section ------------------------------------
          }

          scheduler::internal_reschedule ();

          // Remove the thread from the semaphore waiting list,
          // if not already removed by post() and from the clock
          // timeout list, if not already removed by the timer.
          scheduler::internal_unlink_node (node, timeout_node);

          // The token was given to this thread, so it is already taken,
          // even if the deadline passed, or the thread was interrupted
          // meanwhile.
          if (node.is_granted_)
            {
              return result::ok;
            }

          // The thread was not resumed by post(), which gives the token, so
          // there is no wake-up to pass on.
          if (crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_SEMAPHORE)
              trace::printf ("%s() EINTR @%p %s\n", __func__, this, name ());
#endif
              return EINTR;
            }

          // The object may be available, even if the thread runs only after
          // the deadline, so try once more.
          is_expired = (is_absolute ? clk.now () : clk.steady_now ())
                       >= timeout_timestamp;
        }

      /* NOTREACHED */
      return ENOTRECOVERABLE;
    }

#endif

    /**
     * @details
     * The `value()` function shall return the value of the semaphore
     * without affecting the state of the semaphore. The value represents
     * an actual semaphore value that occurred at some unspecified time
     * during the call, but it need not be the actual value of the
     * semaphore when it is returned to the calling process. This
     * value reflects the number of available resources.
     *
     * If the semaphore is locked, then the returned value shall either
     * be set to zero or to a negative number whose absolute value
     * represents the number of processes waiting for the semaphore
     * at some unspecified time during the call.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`sem_getvalue()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/sem_getvalue.html)
     *  from
     * [`<semaphore.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/semaphore.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    semaphore::count_t
    semaphore::value (void) const
    {
#if !defined(OS_USE_RTOS_PORT_SEMAPHORE)
      return (count_ > 0) ? count_ : 0;
#else
      return count_;
#endif
    }

    /**
     * @details
     * Reset the counter to the initial value.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    semaphore::reset (void)
    {
      instrumentation::semaphore::reset (this);

#if defined(OS_TRACE_RTOS_SEMAPHORE)
      trace::printf ("%s() @%p %s <%u\n", __func__, this, name (), count_);
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_SEMAPHORE)

      result_t res = port::semaphore::reset (this);

      instrumentation::semaphore::reset_retval (this, res);
      return res;

#else

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        internal_init_ ();

        instrumentation::semaphore::reset_retval (this, result::ok);
        return result::ok;
        // ----- Exit critical section ----------------------------------------
      }

#endif
    }

    // ------------------------------------------------------------------------

  } /* namespace rtos */
} /* namespace os */

// ----------------------------------------------------------------------------
