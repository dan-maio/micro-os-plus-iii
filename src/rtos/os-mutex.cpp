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
#if (__clang_major__ >= 20)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
#endif // (__clang_major__ >= 20)
#endif

// ----------------------------------------------------------------------------

namespace os
{
  namespace rtos
  {
    // ------------------------------------------------------------------------

    /**
     * @class mutex::attributes
     *
     * @details
     * Allow to assign a name and custom attributes (like priority ceiling,
     * robustness, etc) to the mutex.
     *
     * To simplify access, the member variables are public and do not
     * require accessors or mutators.
     *
     * If the attributes are modified **after** the mutex creation,
     * the mutex attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_mutexattr_t`
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @class mutex::attributes_recursive
     *
     * @details
     * Allow to assign a name and custom attributes (like priority ceiling,
     * robustness, etc) to the mutex.
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_mutexattr_t`
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @var thread::priority_t mutex::attributes::mx_max_count
     *
     * @details
     * The @ref mx_max_count attribute defines the upper limit of
     * recursion for a recursive mutex. Further attempts to lock
     * the mutex will result in `EAGAIN`.
     */

    /**
     * @var thread::priority_t mutex::attributes::mx_priority_ceiling
     *
     * @details
     * The @ref mx_priority_ceiling attribute defines the priority
     * ceiling of initialised mutexes, which is the minimum priority
     * level at which the critical section guarded by the mutex is
     * executed. In order to avoid priority inversion, the priority
     * ceiling of the mutex shall be set to a priority higher than
     * or equal to the highest priority of all the threads that may
     * lock that mutex. The values of @ref mx_priority_ceiling are
     * within the maximum range of priorities defined under the
     * SCHED_FIFO scheduling policy.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_setprioceiling()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_getprioceiling.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @var bool mutex::attributes::mx_interruptible
     *
     * @details
     * The default value of this attribute is `true`: `lock()`,
     * `timed_lock()`, and `lock_until()` return `EINTR` when the calling
     * thread is interrupted with `thread::interrupt()`, before or while
     * waiting for the mutex. When the attribute is `false`, the interrupt
     * flag of the thread is ignored by these functions, which wait
     * until the mutex is locked or the deadline expires, and never return
     * `EINTR`; the flag remains set.
     *
     * @par POSIX compatibility
     *  Extension. `pthread_mutex_lock()`, `pthread_mutex_timedlock()`,
     *  and `pthread_mutex_clocklock()`
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  shall not return `EINTR`; a POSIX layer sets the attribute to
     *  `false`.
     */

    /**
     * @var mutex::protocol_t mutex::attributes::mx_protocol
     *
     * @details
     * The default value of this attribute shall be `mutex::protocol::inherit`.
     *
     * @see mutex::protocol
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_setprotocol()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_getprotocol.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - the POSIX default is `mutex::protocol::none`.
     */

    /**
     * @var mutex::robustness_t mutex::attributes::mx_robustness
     *
     * @details
     * The default value of this attribute shall be
     * `mutex::robustness::stalled`.
     *
     * @see mutex::robustness
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_setrobust()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_setrobust.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @var mutex::type_t mutex::attributes::mx_type
     *
     * @details
     * The default value of this attribute shall be `mutex::type::default_`.
     *
     * @see mutex::type
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_settype()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_settype.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @class mutex::protocol
     *
     * @details
     * Allow to define the behaviour of the mutex
     * related to scheduling.
     *
     * The mutex protocol is defined via the `mx_protocol` attribute of
     * the `mutex::attributes` class. Valid values are:
     *
     * - `mutex::protocol::none`
     * - `mutex::protocol::inherit`
     * - `mutex::protocol::protect`
     *
     * When a thread owns a mutex with the `mutex::protocol::none`
     * protocol attribute, its priority and scheduling shall
     * not be affected by its mutex ownership.
     *
     * When a thread is blocking higher priority threads
     * because of owning one or more robust mutexes with the
     * `mutex::protocol::inherit` protocol attribute, it shall execute
     * at the higher of its priority or the priority of the highest
     * priority thread waiting on any of the robust mutexes owned
     * by this thread and initialised with this protocol.
     *
     * When a thread is blocking higher priority threads
     * because of owning one or more non-robust mutexes with the
     * `mutex::protocol::inherit` protocol attribute, it shall execute
     * at the higher of its priority or the priority of the highest
     * priority thread waiting on any of the non-robust mutexes owned
     * by this thread and initialised with this protocol.
     *
     * When a thread owns one or more robust mutexes initialised
     * with the `mutex::protocol::protect` protocol, it shall execute
     * at the higher of its priority or the highest of the priority
     * ceilings of all the robust mutexes owned by this thread and
     * initialised with this attribute, regardless of whether other
     * threads are blocked on any of these robust mutexes or not.
     *
     * When a thread owns one or more non-robust mutexes initialised
     * with the `mutex::protocol::protect` protocol, it shall execute
     * at the higher of its priority or the highest of the priority
     * ceilings of all the non-robust mutexes owned by this thread and
     * initialised with this attribute, regardless of whether other
     * threads are blocked on any of these non-robust mutexes or not.
     *
     * If a thread simultaneously owns several mutexes initialised
     * with different protocols, it shall execute at the highest of
     * the priorities that it would have obtained by each of these
     * protocols (this requirement makes most of the specific max
     * requirements above irrelevant, a global max is easier to compute).
     *
     * While a thread is holding a mutex which has been initialised with
     * the `mutex::protocol::inherit` or `mutex::protocol::protect` protocol
     * attributes, it shall not be subject to being moved to the tail
     * of the scheduling queue at its priority in the event that its
     * original priority is changed, such as by a call to
     * thread::priority(int). Likewise, when a thread unlocks a mutex
     * that has been initialised with the `mutex::protocol::inherit` or
     * `mutex::protocol::protect` protocol attributes, it shall not be
     * subject to being moved to the tail of the scheduling queue
     * at its priority in the event that its original priority is changed
     * (ILG: not sure what this means, currently after `unlock()` the thread
     * priority returns to the assigned priority).
     *
     * When a thread makes a call to `mutex::lock()`, the mutex
     * was initialised with the protocol attribute having the
     * value `mutex::protocol::inherit`, when the calling thread is
     * blocked because the mutex is owned by another thread, that
     * owner thread shall inherit the priority level of the calling
     * thread as long as it continues to own the mutex. The
     * implementation shall update its execution priority to
     * the maximum of its assigned priority and all its
     * inherited priorities. Furthermore, if this owner thread
     * itself becomes blocked on another mutex with the protocol
     * attribute having the value `mutex::protocol::inherit`, the same
     * priority inheritance effect shall be propagated to this
     * other owner thread, in a recursive manner.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_setprotocol()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_getprotocol.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @class mutex::robustness
     *
     * @details
     * Allow to define the behaviour when the thread
     * owning a mutex terminates.
     *
     * The mutex robustness is defined via the `mx_robustness` attribute of
     * the `mutex::attributes` class. Valid values are:
     *
     * - `mutex::robustness::stalled`
     *
     *   No special actions are taken if the owner of the mutex
     *  is terminated while holding the mutex lock, by any method. This
     *  can lead to deadlocks, since no other thread can unlock the mutex.
     *  This is the default value.
     *  The mutex remains locked, but has no owner, and `owner()` returns
     *  `nullptr`; only `reset()`, or the destruction of the object, ends
     *  this state.
     *
     * - `mutex::robustness::robust`
     *
     *   If the owning thread of a robust
     *   mutex terminates while holding the mutex lock, by any method,
     *   the mutex is released at once, and the next
     *   thread that acquires the mutex is notified about the
     *   termination by the return value `EOWNERDEAD`. The notified
     *   thread can then attempt to mark the state protected by
     *   the mutex as consistent again by a call to
     *   `mutex::consistent()`. After a subsequent
     *   successful call to `mutex::unlock()`, the mutex
     *   lock shall be released and can be used normally by
     *   other threads. If the mutex is unlocked without a
     *   call to `mutex::consistent()`, it shall be in a
     *   permanently unusable state and all attempts to lock
     *   the mutex, including those already waiting, shall fail
     *   with the error `ENOTRECOVERABLE`.
     *   The only permissible operations on such a mutex are
     *   `mutex::reset()` and the mutex destruction.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_setrobust()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_setrobust.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @class mutex::type
     *
     * @details
     * Allow to define the behaviour of calls which lock
     * and unlock the mutex. See `mutex::lock()` for details.
     *
     * The mutex type is defined via the `mx_type` attribute of
     * the `mutex::attributes` class. Valid mutex types are:
     *
     * - `mutex::type::normal`
     * - `mutex::type::errorcheck`
     * - `mutex::type::recursive`
     * - `mutex::type::default_`
     *
     * An implementation may map `mutex::type::default_` to one of
     * the other mutex types.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutexattr_settype()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutexattr_settype.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @details
     * This variable is used by the normal mutex default constructor.
     */
    const mutex::attributes mutex::initializer_normal;

    /**
     * @details
     * This variable is used by the recursive mutex default constructor.
     */
    const mutex::attributes_recursive mutex::initializer_recursive;

    // ------------------------------------------------------------------------

    using mutexes_list = utils::intrusive_list<mutex, utils::double_list_links,
                                               &mutex::owner_links_>;

    // ------------------------------------------------------------------------

    /**
     * @class mutex
     *
     * @details
     * A synchronisation object used to allow multiple threads to serialise
     * their access to shared data. The name derives from the capability
     * it provides; namely, **mutual-exclusion**. The thread that has locked
     * a mutex becomes its owner and remains the owner until that same
     * thread unlocks the mutex.
     *
     * @par Tradeoff Between Error Checks and Performance Supported
     *
     * Many error conditions that can occur are not required to be
     * detected by the implementation in order to let implementations
     * trade off performance versus degree of error checking according
     * to the needs of their specific applications and execution
     * environment. As a general rule, conditions caused by the
     * system (such as insufficient memory) are required to be
     * detected, but conditions caused by an erroneously coded
     * application (such as failing to provide adequate synchronisation
     * to prevent a mutex from being deleted while in use) are
     * specified to result in undefined behaviour.
     *
     * A wide range of implementations is thus made possible. For
     * example, an implementation intended for application debugging
     * may implement all of the error checks, but an implementation
     * running a single, provably correct application under very tight
     * performance constraints in an embedded computer might implement
     * minimal checks. An implementation might even be provided in two
     * versions, similar to the options that compilers provide: a
     * full-checking, but slower version; and a limited-checking, but
     * faster version. To forbid this optionality would be a disservice
     * to users.
     *
     * By carefully limiting the use of "undefined behaviour" only to
     * things that an erroneous (badly coded) application might do,
     * and by defining that resource-not-available errors are mandatory,
     * POSIX ensures that a fully-conforming application is portable across
     * the full range of implementations, while not forcing all
     * implementations to add overhead to check for numerous things
     * that a correct program never does. When the behaviour is
     * undefined, no error number is specified to be returned on
     * implementations that do detect the condition. This is because
     * undefined behaviour means anything can happen, which includes
     * returning with any value (which might happen to be a valid, but
     * different, error number). However, since the error number might
     * be useful to application developers when diagnosing problems
     * during application development, a recommendation is made in
     * rationale that implementors should return a particular error
     * number if their implementation does detect the condition.
     *
     * @par Static Initialisers
     *
     * Providing for static initialisation of statically allocated
     * synchronisation objects allows modules with private static
     * synchronisation variables to avoid runtime initialisation
     * tests and overhead. Furthermore, it simplifies the coding of
     * self-initialising modules. Such modules are common in C
     * libraries, where for various reasons the design calls for
     * self-initialisation instead of requiring an explicit module
     * initialisation function to be called. An example use of
     * static initialisation:
     *
     * @code{.cpp}
     * // Construct a normal mutex. Same as using the default constructor.
     * mutex mx { "mx1" };
     *
     * // Construct a recursive mutex.
     * mutex_recursive rmx { "mx2" };
     * @endcode
     *
     * @par Example
     *
     * @code{.cpp}
     * // Protected resource.
     * typedef struct {
     *   int count;
     * } res_t;
     *
     * res_t res;
     *
     * // Mutex to protect the resource.
     * mutex mx;
     *
     * void
     * func(void)
     * {
     *   // Do something
     *
     *   mx.lock();
     *   res.count++;
     *   mx.unlock();
     *
     *   // Do something else.
     * }
     * @endcode
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_mutex_t`
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @details
     * This constructor shall initialise a mutex object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the mutex attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * mutex object shall become initialised.
     *
     * Only the mutex object itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * condition variable objects.
     *
     * In cases where default mutex attributes are
     * appropriate, the variables `mutex::initializer_normal`
     * or `mutex::initializer_recursive` can be used to
     * initialise mutex objects.
     * The effect shall be equivalent to creating a mutex
     * object with the default constructor.
     *
     * If the _attr_ attributes are modified **after** the mutex creation,
     * the mutex attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_init()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_init.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    mutex::mutex (const attributes& attr) : mutex{ nullptr, attr }
    {
    }

    /**
     * @details
     * This constructor shall initialise a mutex object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the mutex attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * mutex object shall become initialised.
     *
     * Only the mutex object itself may be used for performing
     * synchronisation. It is not allowed to make copies of
     * condition variable objects.
     *
     * In cases where default mutex attributes are
     * appropriate, the variables `mutex::initializer_normal`
     * or `mutex::initializer_recursive` can be used to
     * initialise mutex objects.
     * The effect shall be equivalent to creating a mutex
     * object with the default constructor.
     *
     * If the _attr_ attributes are modified **after** the mutex creation,
     * the mutex attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_init()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_init.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    mutex::mutex (const char* name, const attributes& attr)
        : object_named_system{ name }, //
          type_ (attr.mx_type), //
          protocol_ (attr.mx_protocol), //
          robustness_ (attr.mx_robustness), //
          max_count_ ((attr.mx_type == type::recursive) ? attr.mx_max_count
                                                        : 1)
    {
      interruptible_ = attr.mx_interruptible;

      using namespace os;

      instrumentation::mutex::create (this);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_throw (!interrupts::in_handler_mode (), EPERM);

      os_assert_throw (type_ <= type::max_, EINVAL);
      os_assert_throw (protocol_ <= protocol::max_, EINVAL);
      os_assert_throw (robustness_ <= robustness::max_, EINVAL);

#if !defined(OS_USE_RTOS_PORT_MUTEX)
      clock_ = attr.clock != nullptr ? attr.clock : &sysclock;
#endif

      os_assert_throw (attr.mx_priority_ceiling >= thread::priority::lowest,
                       EINVAL);
      os_assert_throw (attr.mx_priority_ceiling <= thread::priority::highest,
                       EINVAL);

      initial_prio_ceiling_ = attr.mx_priority_ceiling;
      prio_ceiling_ = attr.mx_priority_ceiling;

#if defined(OS_USE_RTOS_PORT_MUTEX)

      count_ = 0;
      port::mutex::create (this);

#else

      internal_init_ ();

#endif

      instrumentation::mutex::create_return (this);
    }

    /**
     * @details
     * This destructor shall destroy the mutex object; the object
     * becomes, in effect, uninitialised. An implementation may cause
     * the destructor to set the object to an invalid value.
     *
     * It shall be safe to destroy an initialised mutex that is
     * unlocked. Attempting to destroy a locked mutex
     * results in undefined behaviour (for example it may trigger an assert).
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_destroy()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_destroy.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    mutex::~mutex ()
    {
      using namespace os;

      instrumentation::mutex::destroy (this);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

#if defined(OS_USE_RTOS_PORT_MUTEX)

      port::mutex::destroy (this);

#else

      // The mutex must have no owner (must have been unlocked).
      assert (owner_ == nullptr);
      // There must be no threads waiting for this mutex.
      assert (list_.empty ());

#endif
      instrumentation::mutex::destroy_return (this);
    }

    /**
     * @cond ignore
     */

    void
    mutex::internal_init_ (void)
    {
      thread* previous_owner = owner_;

      owner_ = nullptr;
      owner_links_.unlink ();
      count_ = 0;
      prio_ceiling_ = initial_prio_ceiling_;
      owner_dead_ = false;
      consistent_ = true;
      recoverable_ = true;

#if !defined(OS_USE_RTOS_PORT_MUTEX)

      if (previous_owner != nullptr)
        {
          // After reset(), the previous owner no longer owns this mutex,
          // and does not inherit the priority of the waiting threads, or
          // the ceiling.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
          --(previous_owner->acquired_mutexes_);
#pragma GCC diagnostic pop

          internal_update_inherited_ (previous_owner);
        }

      // Wake-up all threads, if any.
      // Need not be inside the critical section,
      // the list is protected by inner `resume_one()`.
      //
      // A statically constructed mutex runs before main() and before the
      // scheduler exists: its waiting list is empty by construction, and
      // taking the SMP kernel lock here can deadlock on the hardware
      // spinlock (on the RP2350 the other core's boot ROM may hold it).
      // resume_all() is only meaningful once the scheduler has started.
      if (scheduler::started ())
        list_.resume_all ();

#endif
    }

    /*
     * Internal function.
     * Should be called from a scheduler critical section.
     */
    result_t
    mutex::internal_try_lock_ (/* class */ thread* th, bool ignore_ceiling)
    {
      // Save the initial owner for later protocol tests.
      thread* saved_owner = owner_;

      // Prio ceiling must be at least the priority of the highest
      // priority thread. Checked before anything is taken: a refused
      // lock must not leave the mutex on the thread's list of owned
      // mutexes, nor counted in acquired_mutexes_.
      // POSIX: The error depends only on the priority of the calling thread,
      // so this is checked when the function is called, even if another
      // thread owns the mutex. It is not checked again after a wait: a
      // priority which was raised meanwhile is accepted, since a thread
      // refused after it was woken by unlock() would leave the other waiting
      // threads blocked, with the mutex free.
      if (protocol_ == protocol::protect && !ignore_ceiling
          && saved_owner != th && th->priority () > prio_ceiling_)
        {
#if defined(OS_TRACE_RTOS_MUTEX)
          trace::printf ("%s() EINVAL @%p %s \n", __func__, this, name ());
#endif
          return EINVAL;
        }

      // First lock.
      if (owner_ == nullptr)
        {
          // POSIX: If a robust mutex was unlocked without making its state
          // consistent, all attempts to lock it shall fail with the error
          // ENOTRECOVERABLE. Tested here, and not only when entering
          // lock(), since this also applies to the threads which were
          // already waiting. Such a mutex never has an owner.
          if (!recoverable_)
            {
              return ENOTRECOVERABLE;
            }

          // Without an owner, but with a count: the owner of a stalled mutex
          // ended while holding it, and the mutex remains locked.
          if (count_ != 0)
            {
              return EWOULDBLOCK;
            }

          // If the mutex has no owner, own it.
          owner_ = th;

          // For recursive mutexes, initialise counter.
          count_ = 1;

          // Add mutex to the thread list.
          mutexes_list* th_list
              = reinterpret_cast<mutexes_list*> (&owner_->mutexes_);
          th_list->link (*this);

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
          // Count the number of mutexes acquired by the thread.
          ++(owner_->acquired_mutexes_);
#pragma GCC diagnostic pop

          if (protocol_ == protocol::protect)
            {
              // POSIX: When a thread owns one or more mutexes
              // initialised with the mutex::protocol::protect protocol,
              // it shall execute at the higher of its priority or the
              // highest of the priority ceilings of all the mutexes
              // owned by this thread and initialised with this
              // attribute, regardless of whether other threads are
              // blocked on any of these robust mutexes or not.

              // Boost priority.
              internal_update_inherited_ (th);
            }
          else if (protocol_ == protocol::inherit && !list_.empty ())
            {
              // Other threads already wait for this mutex; the new owner
              // inherits their priority.
              internal_update_inherited_ (th);
            }

#if defined(OS_TRACE_RTOS_MUTEX)
          trace::printf ("%s() @%p %s by %p %s LCK\n", __func__, this, name (),
                         th, th->name ());
#endif
          // If the owning thread of a robust mutex terminates while
          // holding the mutex lock, the next thread that acquires the
          // mutex may be notified about the termination by the return
          // value EOWNERDEAD.
          if (owner_dead_)
            {
              // TODO: decide if the lock must be preserved.
              return EOWNERDEAD;
            }
          return result::ok;
        }

      // Relock? (lock by the same thread).
      if (saved_owner == th)
        {
          // The mutex was requested again by the same thread.
          if (type_ == type::recursive)
            {
              if (count_ >= max_count_)
                {
                  // The recursive mutex reached its limit.
#if defined(OS_TRACE_RTOS_MUTEX)
                  trace::printf ("%s() @%p %s EAGAIN\n", __func__, this,
                                 name ());
#endif
                  return EAGAIN;
                }

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
              // Increment the recursion depth counter.
              ++count_;
#pragma GCC diagnostic pop

#if defined(OS_TRACE_RTOS_MUTEX)
              trace::printf ("%s() @%p %s by %p %s >%u\n", __func__, this,
                             name (), th, th->name (), count_);
#endif
              return result::ok;
            }
          else if (type_ == type::errorcheck)
            {
              // Errorcheck mutexes do not block, but return an error.
#if defined(OS_TRACE_RTOS_MUTEX)
              trace::printf ("%s() @%p %s EDEADLK\n", __func__, this, name ());
#endif
              return EDEADLK;
            }
          else if (type_ == type::normal)
            {
#if defined(OS_TRACE_RTOS_MUTEX)
              trace::printf ("%s() @%p %s deadlock\n", __func__, this,
                             name ());
#endif
              return EWOULDBLOCK;
            }

          return EWOULDBLOCK;
        }
      else
        {
          // Try to lock when not owner (another thread requested the mutex).
          // With the inherit protocol, the owner inherits the priority of
          // this thread only if it blocks, not when the function is called
          // by try_lock(); see `internal_update_inherited_()`.
#if defined(OS_TRACE_RTOS_MUTEX)
          trace::printf ("%s() @%p %s EWOULDBLOCK by %p %s\n", __func__, this,
                         name (), th, th->name ());
#endif
        }

      // Block anyway.
      return EWOULDBLOCK;
    }

    // Must be called in a scheduler critical section.
    thread::priority_t
    mutex::internal_owned_boost_ (thread* th)
    {
      mutexes_list* thread_mutexes
          = reinterpret_cast<mutexes_list*> (&th->mutexes_);

      thread::priority_t max_prio = thread::priority::none;
#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Waggregate-return"
#endif
      for (auto&& mx : *thread_mutexes)
        {
          thread::priority_t prio = thread::priority::none;
          if (mx.protocol_ == protocol::protect)
            {
              prio = mx.prio_ceiling_;
            }
          else if (mx.protocol_ == protocol::inherit)
            {
              // ----- Enter critical section ---------------------------------
              interrupts::critical_section ics;

              // The list is ordered by priority.
              if (!mx.list_.empty ())
                {
                  prio = mx.list_.head ()->thread_->priority ();
                }
              // ----- Exit critical section ----------------------------------
            }

          if (prio > max_prio)
            {
              max_prio = prio;
            }
        }
#pragma GCC diagnostic pop

      return max_prio;
    }

    /*
     * Must be called in a scheduler critical section, each time when the
     * answer may be different: a thread starts or ends to wait for a mutex,
     * a mutex is locked or unlocked, or the priority of a waiting thread
     * changes.
     *
     * POSIX: When a thread makes a call to mutex::lock(), the mutex was
     * initialised with the protocol attribute having the value
     * mutex::protocol::inherit, when the calling thread is blocked
     * because the mutex is owned by another thread, that owner thread
     * shall inherit the priority level of the calling thread as long
     * as it continues to own the mutex. The implementation shall
     * update its execution priority to the maximum of its assigned
     * priority and all its inherited priorities.
     * Furthermore, if this owner thread itself becomes blocked on
     * another mutex with the protocol attribute having the value
     * mutex::protocol::inherit, the same priority inheritance effect
     * shall be propagated to this other owner thread, in a recursive
     * manner.
     *
     * The priority is always computed from the waiting lists, for both
     * higher and lower values. The loop ends when a priority does not
     * change. This also happens when the threads wait for each other in a
     * circle (a deadlock), since along it the priorities change only in one
     * direction.
     */
    void
    mutex::internal_update_inherited_ (thread* th)
    {
      bool is_changed = false;

      while (th != nullptr)
        {
          thread::priority_t prio = internal_owned_boost_ (th);
          if (prio == th->prio_inherited_)
            {
              break;
            }

          instrumentation::thread::priority_inherited_set (th, prio);

#if defined(OS_TRACE_RTOS_MUTEX)
          trace::printf ("%s() %u @%p %s\n", __func__, prio, th, th->name ());
#endif

          thread::priority_t prio_before = th->priority ();
          th->prio_inherited_ = prio;

          thread* next = nullptr;
          if (th->priority () != prio_before)
            {
              is_changed = true;
              // If this thread also waits for a mutex, continue with the
              // owner of that mutex.
              next = th->internal_priority_changed_ ();
            }

          instrumentation::thread::priority_inherited_set_retval (th,
                                                                  result::ok);
          th = next;
        }

      if (is_changed)
        {
          // Delayed until the end of the critical section.
          thread::internal_reschedule_if_higher_ ();
        }
    }

    // Called by a waiter which leaves lock() or timed_lock() without
    // the mutex (EINTR, ETIMEDOUT), after its nodes were unlinked.
    void
    mutex::internal_leave_wait_ (bool woken_by_unlock)
    {
      // ----- Enter critical section -----------------------------------------
      scheduler::kernel_critical_section scs;

      // unlock() wakes a single waiter and does not hand the mutex
      // over. If this thread was that waiter and leaves without the
      // mutex, pass the wake-up on, otherwise the other waiters would
      // stay blocked on a free mutex.
      if (woken_by_unlock && owner_ == nullptr)
        {
          list_.resume_one ();
        }

      if (protocol_ == protocol::inherit)
        {
          // The owner, if any, no longer inherits the priority of this
          // thread, but that of the remaining waiting threads.
          internal_update_inherited_ (owner_);
        }
      // ----- Exit critical section ------------------------------------------
    }

    result_t
    mutex::internal_unlock_ (thread* th)
    {
      // Such a mutex never has an owner.
      if (!recoverable_)
        {
          return EPERM;
        }

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        // Is the rightful owner?
        if (owner_ == th)
          {
            if ((type_ == type::recursive) && (count_ > 1))
              {
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
                // Decrement the recursion depth counter.
                --count_;
#pragma GCC diagnostic pop

#if defined(OS_TRACE_RTOS_MUTEX)
                trace::printf ("%s() @%p %s >%u\n", __func__, this, name (),
                               count_);
#endif
                return result::ok;
              }

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
            --(owner_->acquired_mutexes_);
#pragma GCC diagnostic pop

            // Remove this mutex from the thread list; ineffective if
            // not linked.
            owner_links_.unlink ();

            if (th->prio_inherited_ != thread::priority::none)
              {
                // This mutex no longer counts; if the thread acquired other
                // mutexes too, it keeps the highest priority given by them.
                // The context switch is delayed until the end of the
                // critical section.
                internal_update_inherited_ (th);
              }

            // Finally release the mutex.
            owner_ = nullptr;
            count_ = 0;

#if defined(OS_TRACE_RTOS_MUTEX)
            trace::printf ("%s() @%p %s ULCK\n", __func__, this, name ());
#endif

            // POSIX: If a robust mutex whose owner died is unlocked without
            // a call to consistent(), it shall be in a permanently
            // unusable state and all attempts to lock the mutex
            // shall fail with the error ENOTRECOVERABLE.

            if (owner_dead_)
              {
                owner_dead_ = false;

                if (!consistent_)
                  {
                    recoverable_ = false;

                    // There will be no other unlock(), so all the waiting
                    // threads must be told, not only the first one.
                    // Delayed until end of critical section.
                    list_.resume_all ();

                    return ENOTRECOVERABLE;
                  }
              }

            // Delayed until end of critical section.
            list_.resume_one ();

            return result::ok;
          }

          // Not owner, or not locked. For a normal mutex which is not robust
          // the behaviour is undefined, but the error is reported too.
#if defined(OS_TRACE_RTOS_MUTEX)
        trace::printf ("%s() EPERM @%p %s \n", __func__, this, name ());
#endif
        return EPERM;
        // ----- Exit critical section ----------------------------------------
      }
    }

    // Called from thread termination, in a critical section.
    void
    mutex::internal_release_dead_owner_ (thread* th)
    {
      // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
      trace::printf ("%s() @%p %s\n", __func__, this, name ());

      // No special action for a stalled mutex: it remains locked. The owner
      // is forgotten, since the thread object may be destroyed, and its
      // memory reused; the count, not zero, tells that the mutex is locked.
      if (robustness_ != mutex::robustness::robust)
        {
          owner_ = nullptr;
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-volatile"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wvolatile"
#endif
          --(th->acquired_mutexes_);
#pragma GCC diagnostic pop
          return;
        }

      // A recursive mutex is released completely, regardless how many times
      // it was locked.
      count_ = 1;

      // The thread did not abandon the state with unlock(), so the mutex must
      // remain recoverable, even if the previous owner also terminated, and
      // this one did not call consistent() yet.
      owner_dead_ = false;
      internal_unlock_ (th);

      // A waiting thread may already be ready, but it cannot run, and cannot
      // see the mutex, before the end of the critical section.
      // If the owning thread of a robust mutex terminates while holding the
      // mutex lock, the next thread that acquires the mutex may be notified
      // about the termination by the return value EOWNERDEAD.
      owner_dead_ = true;
      consistent_ = false;
    }

    /**
     * @endcond
     */

    /**
     * @details
     * If the mutex is free, lock it. If the mutex is already
     * locked by another thread, the calling thread shall block
     * until the mutex becomes available. This operation shall
     * return with the mutex object referenced by mutex in the
     * locked state with the calling thread as its owner. If a
     * thread attempts to relock a mutex that it has already
     * locked, `lock()` shall behave as described in the
     * **Relock** column of the following table. If a thread
     * attempts to unlock a mutex that it has not locked or a
     * mutex which is unlocked, `unlock()` shall behave as
     * described in the **Unlock When Not Owner** column of the
     * following table.
     *
     * | %Mutex Type | Robustness | Relock    | Unlock When Not Owner |
     * | ------------| ---------- | --------- | ----------------------|
     * | normal      | non-robust | deadlock  | undefined behaviour   |
     * | normal      | robust     | deadlock  | error                 |
     * | errorcheck  | either     | error     | error                 |
     * | recursive   | either     | recursive | error                 |
     * | default     | non-robust | undefined | undefined behaviour   |
     * | default     | robust     | undefined | error                 |
     *
     * Where the table indicates recursive behaviour, the mutex
     * shall maintain the concept of a lock count. When a thread
     * successfully acquires a mutex for the first time, the
     * lock count shall be set to one. Every time a thread
     * relocks this mutex, the lock count shall be incremented
     * by one. Each time the thread unlocks the mutex, the
     * lock count shall be decremented by one. When the lock
     * count reaches zero, the mutex shall become available
     * for other threads to acquire.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_lock()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_lock.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::lock (void)
    {
      return internal_lock_ (false);
    }

    /**
     * @cond ignore
     */

    // Called by lock(), and by the waits on condition variables, to lock the
    // mutex again. POSIX: Upon successful return, the mutex shall be owned by
    // the calling thread, and the wait shall not return EINTR. Therefore, in
    // the second case, continue to wait if interrupt() is called; the only
    // error returned without the mutex is ENOTRECOVERABLE.
    result_t
    mutex::internal_lock_ (bool is_relock)
    {
      using namespace os;

#if defined(OS_USE_RTOS_PORT_MUTEX)
      (void)is_relock;
#endif

      instrumentation::mutex::lock (this);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s by %p %s\n", __func__, this, name (),
                     &this_thread::thread (), this_thread::thread ().name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't try to lock a non-recursive mutex again.
      os_assert_err (!scheduler::locked (), EPERM);

      if (!recoverable_)
        {
          instrumentation::mutex::lock_retval (this, ENOTRECOVERABLE);
          return ENOTRECOVERABLE;
        }

#if defined(OS_USE_RTOS_PORT_MUTEX)

      result_t res = port::mutex::lock (this);

      instrumentation::mutex::lock_retval (this, res);
      return res;

#else

      thread& crt_thread = this_thread::thread ();

      result_t res;
      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        res = internal_try_lock_ (&crt_thread, is_relock);
        // A recursive mutex at its limit returns EAGAIN to its owner,
        // which equals EWOULDBLOCK, and the owner must not wait.
        if (res != EWOULDBLOCK
            || (type_ == type::recursive && owner_ == &crt_thread))
          {
            instrumentation::mutex::lock_retval (this, res);
            return res;
          }
        // ----- Exit critical section ----------------------------------------
      }

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      if (protocol_ == protocol::inherit)
        {
          node.mutex_ = this;
        }

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            scheduler::kernel_critical_section scs;

            // The ceiling was checked above, do not check it again.
            res = internal_try_lock_ (&crt_thread, true);
            if (res != EWOULDBLOCK)
              {
                instrumentation::mutex::lock_retval (this, res);
                return res;
              }

            // A pending interrupt() ends the wait before blocking, since
            // an interrupt() which arrived while this thread was not
            // yet suspended could not wake it.
            if (!is_relock && interruptible_ && crt_thread.interrupted ())
              {
                // The thread may have waited before; the owner no longer
                // inherits its priority.
                internal_leave_wait_ (false);
                instrumentation::mutex::lock_retval (this, EINTR);
                return EINTR;
              }

            {
              // ----- Enter critical section -----------------------------
              interrupts::critical_section ics;

              // Add this thread to the mutex waiting list.
              scheduler::internal_link_node (
                  list_, node, OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_MUTEX);
              // state::suspended set in above link().
              // ----- Exit critical section ------------------------------
            }

            if (protocol_ == protocol::inherit)
              {
                // This thread is now blocked, so the owner inherits its
                // priority.
                internal_update_inherited_ (owner_);
              }
            // ----- Exit critical section ------------------------------------
          }

          scheduler::internal_reschedule ();

          // Remove the thread from the mutex waiting list,
          // if not already removed by unlock(), which wakes a single
          // waiter by removing it.
          bool woken_by_unlock = scheduler::internal_unlink_node (node);

          // When locked again after a wait on a condition variable, an
          // interrupt() is only a spurious wake-up, and the flag remains set.
          if (!is_relock && interruptible_ && crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_MUTEX)
              trace::printf ("%s() EINTR @%p %s\n", __func__, this, name ());
#endif
              internal_leave_wait_ (woken_by_unlock);

              instrumentation::mutex::lock_retval (this, EINTR);
              return EINTR;
            }
        }

      /* NOTREACHED */
      // instrumentation::mutex::lock_retval (this, ENOTRECOVERABLE);
      return ENOTRECOVERABLE;

#endif
    }

    /**
     * @endcond
     */

    /**
     * @details
     * Try to lock the mutex as `lock()`, except that if the
     * mutex is currently locked (by
     * any thread, including the current thread), the call shall
     * return immediately. If the mutex type is `mutex::type::recursive`
     * and the mutex is currently owned by the calling thread,
     * the mutex lock count shall be incremented by one and the
     * `try_lock()` function shall immediately return success.
     *
     * If the mutex is robust and the owning
     * thread terminated while holding the mutex lock, a call
     * to `try_lock()` may return the error value `EOWNERDEAD`.
     * In these cases, the mutex is locked
     * by the thread but the state it protects is marked as
     * inconsistent. The application should ensure that the
     * state is made consistent for reuse and when that is
     * complete call `consistent()`. If the application
     * is unable to recover the state, it should unlock the
     * mutex without a prior call to `consistent()`, after
     * which the mutex is marked permanently unusable.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_trylock()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_trylock.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - for consistency reasons, EWOULDBLOCK is used, instead of EBUSY
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::try_lock (void)
    {
      instrumentation::mutex::try_lock (this);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s by %p %s\n", __func__, this, name (),
                     &this_thread::thread (), this_thread::thread ().name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      if (!recoverable_)
        {
          instrumentation::mutex::try_lock_retval (this, ENOTRECOVERABLE);
          return ENOTRECOVERABLE;
        }

#if defined(OS_USE_RTOS_PORT_MUTEX)

      result_t res = port::mutex::try_lock (this);

      instrumentation::mutex::try_lock_retval (this, res);
      return res;

#else

      thread& crt_thread = this_thread::thread ();

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        result_t res = internal_try_lock_ (&crt_thread);

        instrumentation::mutex::try_lock_retval (this, res);
        return res;
        // ----- Exit critical section ----------------------------------------
      }

#endif
    }

    /**
     * @details
     * If the mutex
     * is already locked, the calling thread shall block until the
     * mutex becomes available as in the `lock()` function. If the
     * mutex cannot be locked without waiting for another thread to
     * unlock the mutex, this wait shall be terminated when the specified
     * timeout expires.
     *
     * If the mutex is free when the thread runs again, the function
     * succeeds, even if the deadline passed meanwhile.
     *
     * The timeout shall expire after the number of time units (that
     * is when the value of that clock equals or exceeds (now()+duration).
     * The resolution of the timeout shall be the resolution of the
     * clock on which it is based.
     *
     * Under no circumstance shall the function fail with a timeout
     * if the mutex can be locked immediately. The validity of
     * the timeout need not be checked if the mutex can be
     * locked immediately.
     *
     * The clock used for timeouts can be specified via the `clock`
     * attribute. By default, the clock derived from the scheduler
     * timer is used, and the durations are expressed in ticks.
     *
     * As a consequence of the priority inheritance rules (for
     * mutexes initialized with `mutex::protocol::inherit`),
     * if a timed mutex wait is terminated because its timeout
     * expires, the priority of the owner of the mutex shall be
     * adjusted as necessary to reflect the fact that this thread
     * is no longer among the threads waiting for the mutex.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_timedlock()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_timedlock.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *  <br>Differences from the standard:
     *  - the timeout is not expressed as an absolute time point, but
     * as a relative number of timer ticks (by default, the SysTick
     * clock for Cortex-M).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     *
     * @note The timeout is relative, so the name `lock_for()` would be more
     * consistent with `clock::sleep_for()` and with ISO C++.
     * `pthread_mutex_timedlock()`, whose name is similar, has an absolute
     * time.
     */
    result_t
    mutex::timed_lock (clock::duration_t timeout)
    {
      instrumentation::mutex::timed_lock (this, timeout);

#if defined(OS_TRACE_RTOS_MUTEX)
#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
      trace::printf ("%s(%u) @%p %s by %p %s\n", __func__,
                     static_cast<unsigned int> (timeout), this, name (),
                     &this_thread::thread (), this_thread::thread ().name ());
#pragma GCC diagnostic pop
#endif /* defined(OS_TRACE_RTOS_MUTEX) */

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't try to lock a non-recursive mutex again.
      os_assert_err (!scheduler::locked (), EPERM);

      if (!recoverable_)
        {
          instrumentation::mutex::timed_lock_retval (this, ENOTRECOVERABLE);
          return ENOTRECOVERABLE;
        }

#if defined(OS_USE_RTOS_PORT_MUTEX)

      result_t res = port::mutex::timed_lock (this, timeout);

      instrumentation::mutex::timed_lock_retval (this, res);
      return res;

#else

      result_t res = internal_timed_lock_ (
          *clock_, clock_->steady_now () + timeout, false);
      instrumentation::mutex::timed_lock_retval (this, res);
      return res;

#endif
    }

    /**
     * @details
     * The deadline is compared with `now()` of the clock of the object.
     * It is the same as `lock_until (…, clock)`, with that clock.
     */
    result_t
    mutex::lock_until (clock::timestamp_t timestamp)
    {
      return lock_until (timestamp, *clock_);
    }

    /**
     * @details
     * Same as `timed_lock()`, but the deadline is an absolute time. A deadline
     * which already passed fails with `ETIMEDOUT` without waiting; the
     * function never fails with a timeout if the mutex can be locked
     * immediately. On an adjustable clock, such as `rtclock`, the deadline
     * follows the changes of the offset.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_clocklock()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_clocklock.html).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::lock_until (clock::timestamp_t timestamp, clock& clk)
    {
      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't try to lock a non-recursive mutex again.
      os_assert_err (!scheduler::locked (), EPERM);

      if (!recoverable_)
        {
          return ENOTRECOVERABLE;
        }

#if defined(OS_USE_RTOS_PORT_MUTEX)

      // The port has only relative waits.
      clock::duration_t timeout = clk.internal_duration_to_ (timestamp);
      result_t res = port::mutex::timed_lock (this, timeout);
      return res;

#else

      return internal_timed_lock_ (clk, timestamp, true);

#endif
    }

#if !defined(OS_USE_RTOS_PORT_MUTEX)

    /**
     * @details
     * The common part of `timed_lock()` and `lock_until()`.
     */
    result_t
    mutex::internal_timed_lock_ (clock& clk, clock::timestamp_t timestamp,
                                 bool is_absolute)
    {
      thread& crt_thread = this_thread::thread ();

      result_t res;

      // Extra test before entering the loop, with its inherent weight.
      // Trade size for speed.
      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        res = internal_try_lock_ (&crt_thread);
        // As in internal_lock_(), the owner must not wait.
        if (res != EWOULDBLOCK
            || (type_ == type::recursive && owner_ == &crt_thread))
          {
            return res;
          }
        // ----- Exit critical section ----------------------------------------
      }

      // Prepare a list node pointing to the current thread.
      // Do not worry for being on stack, it is temporarily linked to the
      // list and guaranteed to be removed before this function returns.
      internal::suspended_thread_node node{ crt_thread };
      if (protocol_ == protocol::inherit)
        {
          node.mutex_ = this;
        }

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
            scheduler::kernel_critical_section scs;

            // The ceiling was checked above, do not check it again.
            res = internal_try_lock_ (&crt_thread, true);
            if (res != EWOULDBLOCK)
              {
                return res;
              }

            // A pending interrupt() ends the wait before blocking, since
            // an interrupt() which arrived while this thread was not
            // yet suspended could not wake it.
            if (interruptible_ && crt_thread.interrupted ())
              {
                // The thread may have waited before; the owner no longer
                // inherits its priority.
                internal_leave_wait_ (false);
                return EINTR;
              }

            // Still not available after the deadline; there is no wake-up
            // to pass on.
            if (is_expired)
              {
#if defined(OS_TRACE_RTOS_MUTEX)
                trace::printf ("%s() ETIMEDOUT @%p %s \n", __func__, this,
                               name ());
#endif
                // The owner no longer inherits the priority of this thread.
                internal_leave_wait_ (false);

                return ETIMEDOUT;
              }

            {
              // ----- Enter critical section -----------------------------
              interrupts::critical_section ics;

              // Add this thread to the mutex waiting list,
              // and the clock timeout list.
              scheduler::internal_link_node (
                  list_, node, clock_list, timeout_node,
                  OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_MUTEX);
              // state::suspended set in above link().
              // ----- Exit critical section ------------------------------
            }

            if (protocol_ == protocol::inherit)
              {
                // This thread is now blocked, so the owner inherits its
                // priority.
                internal_update_inherited_ (owner_);
              }
            // ----- Exit critical section ------------------------------------
          }

          scheduler::internal_reschedule ();

          // Remove the thread from the mutex waiting list,
          // if not already removed by unlock() (which wakes a single
          // waiter by removing it), and from the clock timeout list,
          // if not already removed by the timer.
          bool woken_by_unlock
              = scheduler::internal_unlink_node (node, timeout_node);

          if (interruptible_ && crt_thread.interrupted ())
            {
#if defined(OS_TRACE_RTOS_MUTEX)
              trace::printf ("%s() EINTR @%p %s \n", __func__, this, name ());
#endif
              internal_leave_wait_ (woken_by_unlock);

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
     * The manner
     * in which a mutex is released is dependent upon the mutex's
     * type attribute. If there are threads blocked on the mutex
     * object referenced by mutex when `unlock()` is called,
     * resulting in the mutex becoming available, the scheduling
     * policy shall determine which thread shall acquire the mutex.
     *
     * In the case of `mutex::type::recursive` mutexes, the mutex
     * shall become available when the count reaches zero and the
     * calling thread no longer has any locks on this mutex.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_unlock()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_unlock.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::unlock (void)
    {
      instrumentation::mutex::unlock (this);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s by %p %s\n", __func__, this, name (),
                     &this_thread::thread (), this_thread::thread ().name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      result_t res;

#if defined(OS_USE_RTOS_PORT_MUTEX)

      res = port::mutex::unlock (this);

#else

      thread* crt_thread = &this_thread::thread ();

      res = internal_unlock_ (crt_thread);

#endif

      instrumentation::mutex::unlock_retval (this, res);
      return res;
    }

    /**
     * @details
     * Return the current priority ceiling of the mutex.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_getprioceiling()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_getprioceiling.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    thread::priority_t
    mutex::prio_ceiling (void) const
    {
#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      assert (!interrupts::in_handler_mode ());

#if defined(OS_USE_RTOS_PORT_MUTEX)

      return port::mutex::prio_ceiling (this);

#else

      return prio_ceiling_;

#endif
    }

    /**
     * @details
     * Attempt to lock the mutex as if by a call to `lock()`,
     * except that the process of locking the mutex need not adhere
     * to the priority protect protocol; the priority of the calling
     * thread may be higher than the present ceiling, and `EINTR` is
     * never returned. On acquiring the mutex
     * it shall change the mutex's priority ceiling and then
     * release the mutex as if by a call to `unlock()`.
     * When the change is successful, the previous value of
     * the priority ceiling shall be returned in `old_prio_ceiling`.
     *
     * If `prio_ceiling()` function fails, the mutex
     * priority ceiling shall not be changed.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_setprioceiling()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_setprioceiling.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::prio_ceiling (thread::priority_t prio_ceiling,
                         thread::priority_t* old_prio_ceiling)
    {
      instrumentation::mutex::prio_ceiling_set (this, prio_ceiling);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_MUTEX)

      result_t res
          = port::mutex::prio_ceiling (this, prio_ceiling, old_prio_ceiling);

      instrumentation::mutex::prio_ceiling_set_retval (this, res);
      return res;

#else

      // Lock without testing the ceiling, and without returning EINTR, as
      // POSIX requires: the calling thread may have a priority higher
      // than the present ceiling, which is probably why it changes it.
      result_t res = internal_lock_ (true);
      if (res != result::ok)
        {
          instrumentation::mutex::prio_ceiling_set_retval (this, res);
          return res;
        }

      if (old_prio_ceiling != nullptr)
        {
          *old_prio_ceiling = prio_ceiling_;
        }

      prio_ceiling_ = prio_ceiling;

      unlock ();

      instrumentation::mutex::prio_ceiling_set_retval (this, result::ok);
      return result::ok;

#endif
    }

    /**
     * @details
     * If the robust mutex is in an inconsistent state, the
     * `consistent()` function can be used to mark the
     * state protected by the mutex referenced by mutex as
     * consistent again.
     *
     * If an owner of a robust mutex terminates while holding
     * the mutex, the mutex becomes inconsistent and the next
     * thread that acquires the mutex lock shall be notified
     * of the state by the return value `EOWNERDEAD`. In this
     * case, the mutex does not become normally usable again
     * until the state is marked consistent.
     *
     * If the thread which acquired the mutex lock with the
     * return value `EOWNERDEAD` terminates before calling
     * either `consistent()` or `unlock()`, the
     * next thread that acquires the mutex lock shall be
     * notified about the state of the mutex by the return
     * value `EOWNERDEAD`.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_mutex_consistent()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_mutex_consistent.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::consistent (void)
    {
#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this for non-robust mutexes.
      os_assert_err (robustness_ == robustness::robust, EINVAL);
      // Don't call it if already consistent.
      os_assert_err (!consistent_, EINVAL);

#if defined(OS_USE_RTOS_PORT_MUTEX)

      return port::mutex::consistent (this);

#else

      // Update status to consistent.
      consistent_ = true;
      return result::ok;

#endif
    }

    /**
     * @details
     * Return the mutex to the state right after creation. If there were
     * threads waiting for this mutex, wakeup all, then clear the waiting list.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    mutex::reset (void)
    {
      instrumentation::mutex::reset (this);

#if defined(OS_TRACE_RTOS_MUTEX)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        internal_init_ ();

        instrumentation::mutex::reset_retval (this, result::ok);
        return result::ok;
        // ----- Exit critical section ----------------------------------------
      }
    }

    // ========================================================================

    /**
     * @fn mutex_recursive::mutex_recursive (const attributes& attr)
     * @copydetails mutex::mutex(const attributes&)
     */

    /**
     * @fn mutex_recursive::mutex_recursive (const char* name, const
     * attributes& attr)
     * @copydetails mutex::mutex(const char* name, const attributes&)
     */

    /**
     * @fn mutex_recursive::~mutex_recursive ()
     * @copydetails mutex::~mutex()
     */

    // ------------------------------------------------------------------------
  } /* namespace rtos */
} /* namespace os */

// ----------------------------------------------------------------------------
