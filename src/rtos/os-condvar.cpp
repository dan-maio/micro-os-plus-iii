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
     * @class condition_variable::attributes
     *
     * @details
     * Allow to assign a name to the condition variable.
     *
     * If the attributes are modified **after** the condition_variable
     * creation, the condition_variable attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_condattr_t` from
     * [<pthread.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  (IEEE Std 1003.1-2024, Issue 8).
     */

    /**
     * @details
     * This variable is used by the default constructor.
     */
    const condition_variable::attributes condition_variable::initializer;

    // ------------------------------------------------------------------------

    /**
     * @class condition_variable
     *
     * @details
     * A condition variable is a synchronisation object which allows a thread
     * to suspend execution, repeatedly, until some associated predicate
     * becomes true. A thread whose execution is suspended on a condition
     * variable is said to be blocked on the condition variable.
     *
     * @par Scheduling Behaviour of Condition Variables
     *
     * Synchronisation primitives that attempt to interfere with
     * scheduling policy by specifying an ordering rule are considered
     * undesirable. Threads waiting on mutexes and condition variables
     * are selected to proceed in an order dependent upon the scheduling
     * policy rather than in some fixed order (for example, FIFO or
     * priority). Thus, the scheduling policy determines which
     * thread(s) are awakened and allowed to proceed.
     *
     * @par Interruption and Condition Wait
     *
     * Unlike in POSIX, a condition wait is not a cancellation point, since
     * the threads cannot be cancelled. An indefinite wait can be ended with
     * `thread::interrupt()`, which, for the functions `wait()` and
     * `timed_wait()`, has the effect of a spurious wakeup: the mutex is
     * locked again, and the thread must check its predicate, and
     * `thread::interrupted()`.
     *
     * @par Performance of Mutexes and Condition Variables
     *
     * Mutexes are expected to be locked only for a few
     * instructions. This practice is almost automatically
     * enforced by the desire of programmers to avoid long
     * serial regions of execution (which would reduce total
     * effective parallelism).
     *
     * When using mutexes and condition variables, one tries
     * to ensure that the usual case is to lock the mutex,
     * access shared data, and unlock the mutex. Waiting on
     * a condition variable should be a relatively rare
     * situation. For example, when implementing a read-write
     * lock, code that acquires a read-lock typically needs
     * only to increment the count of readers
     * (under mutual-exclusion) and return. The calling
     * thread would actually wait on the condition variable
     * only when there is already an active writer. So the
     * efficiency of a synchronisation operation is bounded
     * by the cost of mutex lock/unlock and not by condition
     * wait. Note that in the usual case there is no context switch.
     *
     * This is not to say that the efficiency of condition
     * waiting is unimportant. Since there needs to be at
     * least one context switch per Ada rendezvous, the
     * efficiency of waiting on a condition variable is
     * important. The cost of waiting on a condition variable
     * should be little more than the minimal cost for a context
     * switch plus the time to unlock and lock the mutex.
     *
     * @par Example
     *
     * @code{.cpp}
     * mutex mx;
     * condition_variable cv;
     *
     * void
     * consumer(void)
     * {
     *   // Do something
     *   mx.lock();
     *   // ...
     *   while(!condition())
     *     {
     *       // ...
     *       cv.wait();
     *       // ...
     *     }
     *   // ...
     *   mx.unlock(mx);
     *   // Do something else.
     * }
     *
     * void
     * producer(void)
     * {
     *   // Do something
     *   mx.lock();
     *   // ...
     *   if (some_condition())
     *     {
     *       // ...
     *       cv.signal();
     *       // ...
     *     }
     *   // ...
     *   mx.unlock(mx);
     *   // Do something else.
     * }
     * @endcode
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_cond_t` from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    // ========================================================================
    /**
     * @details
     * This constructor shall initialise a condition variable object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the condition variable attributes shall not be affected.
     *
     * Upon successful initialisation, the state of the
     * condition variable object shall become initialised.
     *
     * Only the condition variable object itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * condition variable objects.
     *
     * In cases where default condition variable attributes are
     * appropriate, the variable `condition_variable::initializer`
     * can be used to initialise condition variables.
     * The effect shall be equivalent to creating a condition variables
     * object with the default constructor.
     *
     * If the _attr_ attributes are modified **after** the condition_variable
     * creation, the condition_variable attributes shall not be affected.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_init()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_destroy.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */
    condition_variable::condition_variable (const attributes& attr)
        : condition_variable{ nullptr, attr }
    {
    }

    /**
     * @details
     * This constructor shall initialise a named condition variable object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the condition variable attributes shall not be affected.
     *
     * Upon successful initialisation, the state of the
     * condition variable object shall become initialised.
     *
     * Only the condition variable object itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * condition variable objects.
     *
     * In cases where default condition variable attributes are
     * appropriate, the variable `condition_variable::initializer`
     * can be used to initialise condition variables.
     * The effect shall be equivalent to creating a condition variables
     * object with the default constructor.
     *
     * If the _attr_ attributes are modified **after** the condition_variable
     * creation, the condition_variable attributes shall not be affected.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_init()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_destroy.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */
    condition_variable::condition_variable (const char* name,
                                            const attributes& attr)
        : object_named_system{ name }
    {
      instrumentation::condition_variable::create (this);

#if defined(OS_TRACE_RTOS_CONDVAR)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_throw (!interrupts::in_handler_mode (), EPERM);

#if !defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)
      clock_ = attr.clock != nullptr ? attr.clock : &sysclock;
#endif

      instrumentation::condition_variable::create_return (this);
    }

    /**
     * @details
     * This destructor shall destroy the condition variable object; the object
     * becomes, in effect, uninitialised. An implementation may cause
     * the destructor to set the object to an invalid value.
     *
     * It shall be safe to destroy an initialised condition variable object
     * upon which no threads are currently blocked. Attempting to
     * destroy a condition variable object upon which other threads are
     * currently blocked results in undefined behaviour.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_destroy()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_destroy.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */
    condition_variable::~condition_variable ()
    {
      instrumentation::condition_variable::destroy (this);

#if defined(OS_TRACE_RTOS_CONDVAR)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // There must be no threads waiting for this condition.
      assert (list_.empty ());

      instrumentation::condition_variable::destroy_return (this);
    }

    /**
     * @details
     * Unblock at least one of the threads that are blocked
     * on the specified condition variable.
     *
     * When each thread unblocked as a result of a
     * `signal()` returns from its call to
     * `wait()` or `timed_wait()`,
     * the thread shall own the mutex with which it called
     * `wait()` or `timed_wait()`.
     * The thread(s) that are unblocked shall contend for
     * the mutex according to the scheduling policy (if applicable),
     * and as if each had called `mutex::lock()`.
     *
     * `signal()` may be called by a thread
     * whether or not it currently owns the mutex that threads
     * calling `wait()` or
     * `timed_wait()` have associated with
     * the condition variable during their waits; however,
     * if predictable scheduling behaviour is required, then
     * that mutex shall be locked by the thread calling
     * `signal()`.
     *
     * The `signal()` function shall
     * have no effect if there are no threads currently
     * blocked on this condition variable.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_signal()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_signal.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */
    result_t
    condition_variable::signal ()
    {
      instrumentation::condition_variable::signal (this);

#if defined(OS_TRACE_RTOS_CONDVAR)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)

      result_t res = port::condition_variable::signal (this);
      instrumentation::condition_variable::signal_retval (this, res);
      return res;

#else

      list_.resume_one ();

      instrumentation::condition_variable::signal_retval (this, result::ok);
      return result::ok;

#endif
    }

    /**
     * @details
     * Unblock all threads currently blocked on the specified
     * condition variable.
     *
     * If more than one thread are blocked on a condition variable,
     * the scheduling policy shall determine the order in which
     * threads are unblocked.
     *
     * When each thread unblocked as a result of a
     * `broadcast()` returns from its call to
     * `wait()` or `timed_wait()`,
     * the thread shall own the mutex with which it called
     * `wait()` or `timed_wait()`.
     * The thread(s) that are unblocked shall contend for
     * the mutex according to the scheduling policy (if applicable),
     * and as if each had called `mutex::lock()`.
     *
     * `broadcast()` may be called by a thread
     * whether or not it currently owns the mutex that threads
     * calling `wait()` or
     * `timed_wait()` have associated with
     * the condition variable during their waits; however,
     * if predictable scheduling behaviour is required, then
     * that mutex shall be locked by the thread calling
     * `broadcast()`.
     *
     * The `broadcast()` function shall
     * have no effect if there are no threads currently
     * blocked on this condition variable.
     *
     * @par Application usage
     * The `broadcast()` function is used whenever
     * the shared-variable state has been changed in a way that more
     * than one thread can proceed with its task. Consider a single
     * producer/multiple consumer problem, where the producer can
     * insert multiple items on a list that is accessed one item at
     * a time by the consumers. By calling the
     * `broadcast()` function, the producer would
     * notify all consumers that might be waiting, and thereby the
     * application would receive more throughput on a multi-processor.
     * In addition, `broadcast()` makes it easier
     * to implement a read-write lock. The `broadcast()`
     * function is needed in order to wake up all waiting readers when
     * a writer releases its lock. Finally, the two-phase commit
     * algorithm can use this broadcast function to notify all
     * clients of an impending transaction commit.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_broadcast()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_broadcast.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */
    result_t
    condition_variable::broadcast ()
    {
      instrumentation::condition_variable::broadcast (this);

#if defined(OS_TRACE_RTOS_CONDVAR)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)

      result_t res = port::condition_variable::broadcast (this);
      instrumentation::condition_variable::broadcast_retval (this, res);
      return res;

#else

      // Wake-up all threads, if any.
      // Need not be inside the critical section,
      // the list is protected by inner `resume_one()`.
      list_.resume_all ();

      instrumentation::condition_variable::broadcast_retval (this, result::ok);
      return result::ok;

#endif
    }

    /**
     * @details
     * Block on a condition variable. The application shall ensure
     * that this function is called with _mutex_ locked by
     * the calling thread; otherwise, an error (for
     * `mutex::type::errorcheck` and robust mutexes) or
     * undefined behaviour (for other mutexes) results.
     *
     * These functions atomically release _mutex_ and cause the
     * calling thread to block on the condition variable;
     * atomically here means "atomically with respect to access
     * by another thread to the mutex and then the condition variable".
     * That is, if another thread is able to acquire the mutex
     * after the about-to-block thread has released it, then a
     * subsequent call to `broadcast()` or
     * `signal()` in that thread shall behave
     * as if it were issued after the about-to-block thread has blocked.
     *
     * Upon successful return, the mutex shall have been locked and
     * shall be owned by the calling thread. If _mutex_ is a robust
     * mutex where an owner terminated while holding the lock and
     * the state is recoverable, the mutex shall be acquired even
     * though the function returns an error code.
     *
     * When using condition variables there is always a Boolean
     * predicate involving shared variables associated with each
     * condition wait that is true if the thread should proceed.
     * Spurious wakeups from the
     * `wait()` functions may occur. Since
     * the return from
     * `wait()` does not imply anything about
     * the value of this predicate, the predicate should be
     * re-evaluated upon such return.
     *
     * When a thread waits on a condition variable, having specified
     * a particular mutex to either the
     * the `wait()` operation, a dynamic
     * binding is formed between that mutex and condition variable
     * that remains in effect as long as at least one thread is
     * blocked on the condition variable. During this time, the
     * effect of an attempt by any thread to wait on that condition
     * variable using a different mutex is undefined. Once all
     * waiting threads have been unblocked (as by the
     * `broadcast()` operation), the next wait
     * operation on that condition variable shall form a new
     * dynamic binding with the mutex specified by that wait
     * operation. Even though the dynamic binding between
     * condition variable and _mutex_ may be removed or replaced
     * between the time a thread is unblocked from a wait on the
     * condition variable and the time that it returns to the
     * caller, the unblocked thread shall always re-acquire the mutex
     * specified in the condition wait operation call from which it is
     * returning.
     *
     * If `thread::interrupt()` is called for a thread which waits, or if the
     * interrupted flag is already set when the function is called, the wait
     * ends as for a spurious wakeup, with _mutex_ locked again; the interrupted
     * flag remains set, and can be checked with `thread::interrupted()`.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_wait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_wait.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */
    result_t
    condition_variable::wait (mutex& mutex)
    {
      instrumentation::condition_variable::wait (this);

#if defined(OS_TRACE_RTOS_CONDVAR)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

#if defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)

      result_t res = port::condition_variable::wait (this, &mutex);
      instrumentation::condition_variable::wait_retval (this, res);
      return res;

#else

      thread& crt_thread = this_thread::thread ();

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };

      result_t res;
      bool already_interrupted = false;
      {
        // ----- Enter critical section ---------------------------------------
        // The link and the unlock must be one step for this CPU's scheduler.
        // Once linked, the thread is `suspended`; a tick or an IPI taken
        // before `mutex.unlock()` would switch it out still OWNING the mutex,
        // and the thread that could signal it would block on that mutex
        // forever (smp-pro-cons-test stalled this way on 4 cores, 1 run in
        // about 20). Other CPUs are not held back: they can still take the
        // mutex, and signal(), as soon as it is released.
        scheduler::kernel_critical_section scs;

        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;

          if (crt_thread.interrupted ())
            {
              // The thread was interrupted before it waited; the request
              // would be lost, so return at once, as for a spurious
              // wakeup, with the mutex still locked.
              already_interrupted = true;
            }
          else
            {
              // Add this thread to the condition variable waiting list.
              scheduler::internal_link_node (
                  list_, node,
                  OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_CONDVAR);
              // state::suspended set in above link().
            }
          // ----- Exit critical section --------------------------------------
        }

        if (already_interrupted)
          {
            instrumentation::condition_variable::wait_retval (this,
                                                              result::ok);
            return result::ok;
          }

        res = mutex.unlock ();

        if (res != result::ok)
          {
            {
              // ----- Enter critical section ---------------------------------
              interrupts::critical_section ics;

              // The thread did not block; undo internal_link_node(),
              // otherwise it would continue to run as `suspended` and
              // be lost at the next context switch.
              node.unlink ();

              crt_thread.internal_cancel_suspend_ ();
              // ----- Exit critical section ----------------------------------
            }
            instrumentation::condition_variable::wait_retval (this, res);
            return res;
          }
        // ----- Exit critical section ----------------------------------------
      }

      scheduler::internal_reschedule ();

      // Remove the thread from the condition variable waiting list,
      // if not already removed by signal() / broadcast().
      scheduler::internal_unlink_node (node);

      // The mutex must be owned when this function returns, so an interrupt()
      // does not end this wait.
      res = mutex.internal_lock_ (true);

      instrumentation::condition_variable::wait_retval (this, res);
      return res;

#endif
    }

    /**
     * @details
     * Block on a condition variable. The application shall ensure
     * that this function is called with _mutex_ locked by
     * the calling thread; otherwise, an error (for
     * `mutex::type::errorcheck` and robust mutexes) or
     * undefined behaviour (for other mutexes) results.
     *
     * These functions atomically release _mutex_ and cause the
     * calling thread to block on the condition variable cond;
     * atomically here means "atomically with respect to access
     * by another thread to the mutex and then the condition variable".
     * That is, if another thread is able to acquire the mutex
     * after the about-to-block thread has released it, then a
     * subsequent call to `broadcast()` or
     * `signal()` in that thread shall behave
     * as if it were issued after the about-to-block thread has blocked.
     *
     * Upon successful return, the mutex shall have been locked and
     * shall be owned by the calling thread. If _mutex_ is a robust
     * mutex where an owner terminated while holding the lock and
     * the state is recoverable, the mutex shall be acquired even
     * though the function returns an error code.
     *
     * When using condition variables there is always a Boolean
     * predicate involving shared variables associated with each
     * condition wait that is true if the thread should proceed.
     * Spurious wakeups from the `timed_wait()`
     * functions may occur. Since
     * the return from `timed_wait()`
     * does not imply anything about
     * the value of this predicate, the predicate should be
     * re-evaluated upon such return.
     *
     * When a thread waits on a condition variable, having specified
     * a particular mutex to either the `timed_wait()`
     * operation, a dynamic
     * binding is formed between that mutex and condition variable
     * that remains in effect as long as at least one thread is
     * blocked on the condition variable. During this time, the
     * effect of an attempt by any thread to wait on that condition
     * variable using a different mutex is undefined. Once all
     * waiting threads have been unblocked (as by the
     * `broadcast()` operation), the next wait
     * operation on that condition variable shall form a new
     * dynamic binding with the mutex specified by that wait
     * operation. Even though the dynamic binding between
     * condition variable and _mutex_ may be removed or replaced
     * between the time a thread is unblocked from a wait on the
     * condition variable and the time that it returns to the
     * caller, the unblocked thread shall always re-acquire the mutex
     * specified in the condition wait operation call from which it is
     * returning.
     *
     * If `thread::interrupt()` is called for a thread which waits, or if the
     * interrupted flag is already set when the function is called, the wait
     * ends as for a spurious wakeup, with _mutex_ locked again; the interrupted
     * flag remains set, and can be checked with `thread::interrupted()`.
     *
     * The `timed_wait()` function shall be
     * equivalent to `wait()`, except that an
     * error is returned if the timeout specified by _timeout_
     * passes (that is, system time equals or exceeds now() + timeout) before
     * the condition cond is signalled or broadcasted. When such timeouts
     * occur, `timed_wait()` shall nonetheless release and re-acquire the mutex
     * referenced by _mutex_, and may consume a condition signal directed
     * concurrently at the condition variable.
     *
     * The condition variable shall have a clock attribute which
     * specifies the clock that shall be used to measure the time
     * specified by the _ticks_ argument.
     * The resolution of the timeout shall be the resolution of the
     * clock on which it is based (by default the SysTick clock for CMSIS).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_timedwait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_timedwait.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @note The timeout is relative, so the name `wait_for()` would be more
     * consistent with `clock::sleep_for()` and with ISO C++.
     * `pthread_cond_timedwait()`, whose name is similar, has an absolute time.
     */
    result_t
    condition_variable::timed_wait (mutex& mutex, clock::duration_t timeout)
    {
      instrumentation::condition_variable::timed_wait (this, timeout);

#if defined(OS_TRACE_RTOS_CONDVAR)

#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
      trace::printf ("%s(%u) @%p %s\n", __func__,
                     static_cast<unsigned int> (timeout), this, name ());
#pragma GCC diagnostic pop

#endif // defined(OS_TRACE_RTOS_CONDVAR)

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

#if defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)

      result_t res
          = port::condition_variable::timed_wait (this, &mutex, timeout);
      instrumentation::condition_variable::timed_wait_retval (this, res);
      return res;

#else

      clock* clk = (clock_ != nullptr) ? clock_ : &sysclock;
      result_t res = internal_timed_wait_ (
          mutex, *clk, clk->steady_now () + timeout, false);
      instrumentation::condition_variable::timed_wait_retval (this, res);
      return res;

#endif
    }

    /**
     * @details
     * The deadline is compared with `now()` of the clock of the condition
     * variable. It is the same as `wait_until (mutex, timestamp, clock)`,
     * with that clock.
     */
    result_t
    condition_variable::wait_until (mutex& mutex, clock::timestamp_t timestamp)
    {
      return wait_until (mutex, timestamp,
                         (clock_ != nullptr) ? *clock_ : sysclock);
    }

    /**
     * @details
     * Same as `timed_wait()`, but the deadline is an absolute time. The
     * mutex is released and locked again in any case; if the deadline
     * already passed, the function does not wait, and returns `ETIMEDOUT`
     * with the mutex locked. On an adjustable clock, such as `rtclock`, the
     * deadline follows the changes of the offset.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_cond_clockwait()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_cond_clockwait.html).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    condition_variable::wait_until (mutex& mutex, clock::timestamp_t timestamp,
                                    clock& clk)
    {
      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

#if defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)

      // The port has only relative waits.
      clock::duration_t timeout = clk.internal_duration_to_ (timestamp);
      return port::condition_variable::timed_wait (this, &mutex, timeout);

#else

      return internal_timed_wait_ (mutex, clk, timestamp, true);

#endif
    }

#if !defined(OS_USE_RTOS_PORT_CONDITION_VARIABLE)

    /**
     * @details
     * The common part of `timed_wait()` and `wait_until()`.
     */
    result_t
    condition_variable::internal_timed_wait_ (mutex& mutex, clock& clk,
                                              clock::timestamp_t timestamp,
                                              bool is_absolute)
    {
      thread& crt_thread = this_thread::thread ();

      if (is_absolute && clk.now () >= timestamp)
        {
          // The deadline already passed; do not wait, but release and
          // lock the mutex again, as after a wait.
          result_t res = mutex.unlock ();
          if (res != result::ok)
            {
              return res;
            }
          res = mutex.internal_lock_ (true);
          return (res == result::ok) ? result_t{ ETIMEDOUT } : res;
        }

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };

      internal::clock_timestamps_list& clock_list
          = is_absolute ? clk.internal_absolute_list () : clk.steady_list ();
      clock::timestamp_t timeout_timestamp = timestamp;

      // Prepare a timeout node pointing to the current thread.
      internal::timeout_thread_node timeout_node{ timeout_timestamp,
                                                  crt_thread };

      result_t res;
      bool already_interrupted = false;
      {
        // ----- Enter critical section ---------------------------------------
        // Link and unlock as one step for this CPU's scheduler; see wait().
        scheduler::kernel_critical_section scs;

        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;

          if (crt_thread.interrupted ())
            {
              // Interrupted before the wait; see wait().
              already_interrupted = true;
            }
          else
            {
              // Add this thread to the condition variable waiting list,
              // and the clock timeout list.
              scheduler::internal_link_node (
                  list_, node, clock_list, timeout_node,
                  OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_CONDVAR);
              // state::suspended set in above link().
            }
          // ----- Exit critical section --------------------------------------
        }

        if (already_interrupted)
          {
            return result::ok;
          }

        res = mutex.unlock ();

        if (res != result::ok)
          {
            {
              // ----- Enter critical section ---------------------------------
              interrupts::critical_section ics;

              // The thread did not block; undo internal_link_node(),
              // as in wait(). The timeout may have already expired and
              // resumed the thread; internal_cancel_suspend_() handles it.
              timeout_node.thread.clock_node_ = nullptr;
              timeout_node.unlink ();

              node.unlink ();

              crt_thread.internal_cancel_suspend_ ();
              // ----- Exit critical section ----------------------------------
            }
            return res;
          }
        // ----- Exit critical section ----------------------------------------
      }

      scheduler::internal_reschedule ();

      bool timed_out;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // Decide what woke the thread before the nodes are unlinked:
        // signal() / broadcast() unlink `node`, the clock unlinks
        // `timeout_node`. A signal takes precedence, since it was
        // consumed; the time needed to re-acquire the mutex below does
        // not change the result.
        timed_out = !node.unlinked () && timeout_node.unlinked ();

        // Remove the thread from the clock timeout list,
        // if not already removed by the timer.
        timeout_node.thread.clock_node_ = nullptr;
        timeout_node.unlink ();

        // Remove the thread from the condition variable waiting list,
        // if not already removed by signal() / broadcast().
        node.unlink ();
        // ----- Exit critical section ----------------------------------------
      }

      // The mutex must be owned when this function returns, so an interrupt()
      // does not end this wait.
      res = mutex.internal_lock_ (true);

      if (res == result::ok && timed_out)
        {
          res = ETIMEDOUT;
        }

      return res;

#endif
    }

#endif

    // ------------------------------------------------------------------------

  } /* namespace rtos */
} /* namespace os */

// ----------------------------------------------------------------------------
