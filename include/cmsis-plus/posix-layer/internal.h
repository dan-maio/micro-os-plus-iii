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

#ifndef CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_
#define CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#if defined(OS_INCLUDE_POSIX_LAYER)

// ----------------------------------------------------------------------------

#include <cmsis-plus/posix-layer/types.h>
#include <cmsis-plus/rtos/os.h>
// After os.h, which it needs.
#include <cmsis-plus/estd/memory_resource>

#include <cerrno>
#include <new>
#include <utility>

/**
 * @file
 * @brief Internal declarations shared by the sources of the POSIX layer.
 *
 * @details
 * The declarations are C++ only, and are not part of the interface of the
 * layer.
 */

// ----------------------------------------------------------------------------

#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpadded"
#endif // defined(__GNUC__)

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wpre-c++14-compat"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

namespace os
{
  namespace posix_layer
  {
    /**
     * @brief Get the mutex object of a layer mutex, constructing it if
     *  needed.
     * @param [in,out] m Pointer to the layer mutex.
     * @return A pointer to the mutex object, or `nullptr` if the mutex
     *  was destroyed.
     *
     * @details
     * A mutex initialised with the static initialiser is constructed
     * by the first function that uses it.
     */
    rtos::mutex*
    get_mutex (__posix_pthread_mutex_t* m);

    /**
     * @brief Get the slot of the thread-specific data of the calling
     *  thread.
     * @return A pointer to the slot, or `nullptr` if the record of the
     *  thread could not be allocated.
     *
     * @details
     * The slot is owned by `pthread-key.cpp`, which stores there a
     * pointer to its table of values; it is `nullptr` until the thread
     * uses a key.
     */
    void**
    thread_data_slot (void);

    /**
     * @brief Call the destructors of the thread-specific data of the
     *  calling thread, and release its table.
     *
     * @details
     * Called when the thread terminates, after the start routine returns
     * or from `pthread_exit()`.
     */
    void
    run_key_destructors (void);

    /**
     * @brief Release the table of the thread-specific data of a thread,
     *  without calling the destructors.
     * @param [in] data The value of the slot of the thread; may be
     *  `nullptr`.
     *
     * @details
     * Used when a thread is destroyed. A table is left only by a killed
     * thread.
     */
    void
    release_thread_data (void* data);

    /**
     * @brief Remove a thread from those which wait for a barrier, or for a
     *  read-write lock.
     * @param [in] th The thread.
     *
     * @details
     * Used when a thread is destroyed. A killed thread leaves a node on its
     * stack, which must not remain in the list.
     */
    void
    forget_waiter (const rtos::thread& th);

    /**
     * @brief Enter a cancellation point.
     *
     * @details
     * Called by the functions of the layer that may block, before the call
     * of the core. If the cancellation of the calling thread is pending, and
     * enabled, the thread terminates here, and the function does not return;
     * otherwise a request that arrives while the thread waits ends the wait.
     */
    void
    cancellation_enter (void);

    /**
     * @brief Leave a cancellation point.
     * @param [in] interrupted `true` if the wait ended, or may have ended,
     *  because of an interruption.
     *
     * @param [in] signalled The condition variable of the wait, which is
     *  signalled once more if the thread terminates here, or `nullptr`.
     *
     * @details
     * If the cancellation of the calling thread is pending and enabled, and
     * the wait was interrupted, the thread terminates here, and the
     * function does not return. A wait that completed normally does not
     * act on the request, which stays pending for the next point; the
     * interrupted flag set by `pthread_cancel()` is cleared, so it does not
     * end the next waits.
     *
     * A cancelled thread must not consume a signal of a condition variable,
     * hence the parameter, used by the waits for condition variables.
     */
    void
    cancellation_leave (bool interrupted,
                        rtos::condition_variable* signalled = nullptr);

    /**
     * @brief Restore the default cancellation state of the calling thread.
     *
     * @details
     * Enables the cancellation, discards a pending request, and leaves all
     * cancellation points. Used by the threads of the layer which run a
     * sequence of functions of the application, each of them as if it were a
     * new thread.
     */
    void
    cancellation_reset (void);

    /**
     * @brief Check if the calling context can be cancelled.
     * @par Parameters
     *  None.
     * @retval true The caller is a thread created by `pthread_create()`, or
     *  the initial thread, and it has a record.
     * @retval false It is a handler, another thread, or the scheduler is
     *  not started.
     *
     * @details
     * Used by the file functions, which are also called where
     * `cancellation_enter()` must not allocate a record.
     */
    bool
    is_cancellable (void) noexcept;

    /**
     * @brief Act on a pending cancellation request, if possible.
     * @par Parameters
     *  None.
     * @par Returns
     *  Nothing; does not return if the thread is cancelled.
     *
     * @details
     * The cancellation point of a function which does not wait, or whose
     * waits must not be interrupted.
     */
    void
    cancellation_test (void);

    /**
     * @brief Call a function which waits, as a cancellation point.
     * @param [in] function The function; it returns -1, with `errno` set
     *  to `EINTR`, if its wait is interrupted.
     * @return The result of the function.
     *
     * @details
     * The thread is interrupted by `pthread_cancel()` while in the
     * function, and is cancelled only if the function reports it, so no
     * data is lost.
     */
    template <typename Function>
    auto
    cancellation_point (Function&& function);

    /**
     * @brief Get the clock which measures the time of a POSIX clock.
     * @param [in] clock_id `CLOCK_REALTIME` or `CLOCK_MONOTONIC`.
     * @return The real-time clock of the layer, or `sysclock`.
     *
     * @details
     * The time stamps of `__posix_timespec_to_timestamp()` are in the ticks
     * of this clock.
     */
    rtos::clock&
    clock_of (clockid_t clock_id) noexcept;

    /**
     * @brief Get the CPU time of the thread of a CPU-time clock.
     * @param [in] clock_id `CLOCK_THREAD_CPUTIME_ID`, or a clock returned by
     *  `pthread_getcpuclockid()`.
     * @param [out] cycles Pointer where to store the time, in cycles of
     *  `hrclock`.
     * @retval true The time was stored.
     * @retval false It is not such a clock, its thread is not known, or the
     *  core has no thread statistics.
     */
    bool
    thread_cpu_time (int clock_id, uint64_t* cycles) noexcept;

    /**
     * @brief Move the armed absolute timers of `CLOCK_REALTIME`, after the
     *  clock was set.
     * @param [in] step The change of the clock, in ticks.
     * @par Returns
     *  Nothing.
     */
    void
    move_realtime_timers (int64_t step) noexcept;

    /**
     * @brief Scope in which a memory resource returns null when it is out
     *  of memory.
     *
     * @details
     * The default memory resources of the cross builds have an
     * out-of-memory handler, which throws `std::bad_alloc`, or aborts, so
     * their `allocate()` never returns null. The functions of the layer
     * must report an error instead, hence the handler is removed for the
     * duration of their own allocations; the other allocations of the
     * application are not affected.
     *
     * The scheduler is locked while the object exists, so that no other
     * thread allocates without the handler.
     */
    class no_out_of_memory_handler
    {
    public:
      /**
       * @brief Lock the scheduler and remove the handler.
       * @param [in] resource The memory resource.
       *
       * @details
       * The handler is remembered, to be restored by the destructor.
       */
      explicit no_out_of_memory_handler (
          rtos::memory::memory_resource* resource) noexcept;

      /**
       * @brief Restore the handler and unlock the scheduler.
       *
       * @details
       * The handler is restored before the scheduler is unlocked.
       */
      ~no_out_of_memory_handler ();

      no_out_of_memory_handler (const no_out_of_memory_handler&) = delete;
      no_out_of_memory_handler (no_out_of_memory_handler&&) = delete;
      no_out_of_memory_handler&
      operator= (const no_out_of_memory_handler&)
          = delete;
      no_out_of_memory_handler&
      operator= (no_out_of_memory_handler&&)
          = delete;

    private:
      /**
       * @brief Locks the scheduler.
       *
       * @details
       * The first member, so that it is constructed before the handler is
       * removed, and destroyed after it is restored.
       */
      rtos::scheduler::critical_section critical_section_;

      /**
       * @brief The memory resource.
       *
       * @details
       * The resource given to the constructor.
       */
      rtos::memory::memory_resource* resource_;

      /**
       * @brief The removed handler.
       *
       * @details
       * May be `nullptr`, if the resource had no handler.
       */
      rtos::memory::out_of_memory_handler_t handler_;
    };

    /**
     * @brief Create a core object in dynamic memory, if there is memory.
     * @tparam T The class of the object, derived from a named system
     *  object.
     * @param [in] args The arguments of the constructor.
     * @return A pointer to the object, or `nullptr` without memory.
     *
     * @details
     * The `new` operator of the core classes cannot report the lack of
     * memory: it calls the out-of-memory handler, and, without one, runs
     * the constructor on a null pointer. The storage is taken from the same
     * system allocator, without the handler, and tested before the object
     * is constructed; `delete` releases it as usual.
     */
    template <typename T, typename... Args>
    T*
    create_object (Args&&... args);

    /**
     * @brief Allocate from the application memory, without the
     *  out-of-memory handler.
     * @tparam Allocation The type of the function object.
     * @param [in] allocation A function which allocates with the nothrow
     *  `new` operator, and returns the pointer.
     * @return The pointer returned by the function, `nullptr` without
     *  memory.
     *
     * @details
     * The global nothrow `new` uses the application memory resource, whose
     * handler would throw, or abort, instead of returning null. The
     * function, including the constructor of the object, runs with the
     * scheduler locked, so it must not block.
     */
    template <typename Allocation>
    auto
    try_new (Allocation&& allocation);

    /**
     * @brief The attributes of the internal mutexes of the layer.
     *
     * @details
     * The default attributes, but the lock operations do not end with
     * `EINTR`, since the functions of the layer which use these mutexes
     * cannot report it.
     */
    struct uninterruptible_mutex_attributes : public rtos::mutex::attributes
    {
      /**
       * @brief Construct the attributes.
       *
       * @details
       * Clears `mx_interruptible`.
       */
      constexpr uninterruptible_mutex_attributes ();
    };

    /**
     * @brief Keep the interrupted flag of the calling thread away from the
     *  internal waits of the layer.
     *
     * @details
     * The wait of a condition variable returns at once, with the mutex
     * still locked, while the flag is set, so a loop which waits for a
     * predicate would never release the mutex. The flag is cleared before
     * each wait, with `defer()`, and set again by the destructor.
     */
    class interruption_deferrer
    {
    public:
      /**
       * @brief Construct the object, with nothing deferred.
       */
      interruption_deferrer () = default;

      /**
       * @brief Set the flag again, if it was cleared.
       *
       * @details
       * The interruption is delivered to the next wait of the application.
       */
      ~interruption_deferrer ();

      /**
       * @cond ignore
       */

      // The rule of five.
      interruption_deferrer (const interruption_deferrer&) = delete;
      interruption_deferrer (interruption_deferrer&&) = delete;
      interruption_deferrer&
      operator= (const interruption_deferrer&)
          = delete;
      interruption_deferrer&
      operator= (interruption_deferrer&&)
          = delete;

      /**
       * @endcond
       */

      /**
       * @brief Clear the flag, and remember it, if it is set.
       *
       * @details
       * Must be called before each wait of a loop.
       */
      void
      defer (void);

    private:
      /** @brief True if the flag was cleared by `defer()`. */
      bool deferred_ = false;
    };
  } // namespace posix_layer
} // namespace os

// ============================================================================
// Inline & template implementations.

namespace os
{
  namespace posix_layer
  {
    inline no_out_of_memory_handler::no_out_of_memory_handler (
        rtos::memory::memory_resource* resource) noexcept
        : resource_{ resource },
          handler_{ resource->out_of_memory_handler (nullptr) }
    {
    }

    inline no_out_of_memory_handler::~no_out_of_memory_handler ()
    {
      resource_->out_of_memory_handler (handler_);
    }

    template <typename Function>
    auto
    cancellation_point (Function&& function)
    {
      if (!is_cancellable ())
        {
          return function ();
        }

      cancellation_enter ();
      const auto result = function ();
      cancellation_leave (result == -1 && errno == EINTR);
      return result;
    }

    template <typename T, typename... Args>
    T*
    create_object (Args&&... args)
    {
      void* storage;
      {
        no_out_of_memory_handler quiet{
          rtos::memory::get_default_resource ()
        };
        storage = rtos::memory::allocator<char>{}.allocate (sizeof (T));
      }
      if (storage == nullptr)
        {
          return nullptr;
        }
      return new (storage) T (std::forward<Args> (args)...);
    }

    template <typename Allocation>
    auto
    try_new (Allocation&& allocation)
    {
      no_out_of_memory_handler quiet{ estd::pmr::get_default_resource () };
      return std::forward<Allocation> (allocation) ();
    }

    constexpr uninterruptible_mutex_attributes::
        uninterruptible_mutex_attributes ()
    {
      mx_interruptible = false;
    }

    inline interruption_deferrer::~interruption_deferrer ()
    {
      if (deferred_)
        {
          rtos::this_thread::thread ().interrupt (true);
        }
    }

    inline void
    interruption_deferrer::defer (void)
    {
      rtos::thread& th = rtos::this_thread::thread ();
      if (th.interrupted ())
        {
          th.interrupt (false);
          deferred_ = true;
        }
    }
  } // namespace posix_layer
} // namespace os

#if defined(__GNUC__) // Both GCC and Clang, since Clang defines it too.
#pragma GCC diagnostic pop
#endif // defined(__GNUC__)

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_POSIX_LAYER_INTERNAL_H_ */

// ----------------------------------------------------------------------------
