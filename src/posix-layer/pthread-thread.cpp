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
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdint>
#include <limits>
#include <new>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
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

// The initial thread, defined by `os-main.cpp`.
extern os::rtos::thread* os_main_thread;

namespace
{
  /**
   * @brief The allocator of the stack of a thread of the layer, which holds
   *  the stack before the thread is constructed.
   *
   * @details
   * The constructor of the core thread cannot report that there is no
   * memory for the stack, so the layer allocates it first, with
   * `prepare()`, and the constructor takes it with `allocate()`. The core
   * releases the stack when the thread terminates, as usual, with
   * `deallocate()`; the object must exist as long as the thread.
   */
  class prepared_stack_allocator
  {
  public:
    /** @brief The type of the elements of a stack. */
    using value_type = rtos::thread::stack::allocation_element_t;

    /**
     * @brief Allocate the stack.
     * @param [in] bytes The size of the stack, in bytes.
     * @return True if there is memory for the stack.
     */
    bool
    prepare (std::size_t bytes)
    {
      // The allocators add their overhead to the size, which must not
      // overflow; a larger stack cannot exist anyway.
      if (bytes > std::numeric_limits<std::size_t>::max () / 2)
        {
          return false;
        }

      elements_ = (bytes + sizeof (value_type) - 1) / sizeof (value_type);
      posix_layer::no_out_of_memory_handler quiet{
        rtos::memory::get_default_resource ()
      };
      stack_ = default_allocator{}.allocate (elements_);
      return stack_ != nullptr;
    }

    /**
     * @brief Release a stack which was not given to a thread.
     */
    void
    discard (void)
    {
      if (stack_ != nullptr)
        {
          deallocate (stack_, elements_);
          stack_ = nullptr;
        }
    }

    /**
     * @brief Get the prepared stack; called by the thread constructor.
     * @param [in] elements The number of elements requested.
     * @return The stack, or `nullptr` if it is smaller than requested.
     */
    value_type*
    allocate (std::size_t elements)
    {
      return elements <= elements_ ? stack_ : nullptr;
    }

    /**
     * @brief Release the stack; called when the thread terminates.
     * @param [in] stack Pointer to the stack.
     * @param [in] elements The number of elements of the stack.
     */
    void
    deallocate (value_type* stack, std::size_t elements)
    {
      default_allocator{}.deallocate (stack, elements);
    }

  private:
    /** @brief The allocator of the stacks of the core. */
    using default_allocator = rtos::memory::allocator<value_type>;

    /** @brief The prepared stack, or `nullptr`. */
    value_type* stack_ = nullptr;
    /** @brief The number of elements of the stack. */
    std::size_t elements_ = 0;
  };

  /**
   * @brief The record of a thread known to the layer.
   *
   * @details
   * The records of the threads created by the layer own the thread
   * object, and are released by `pthread_join()`, or, for the detached
   * threads, by the first function of the layer that runs after the
   * thread terminated; the identifier of such a thread, `pthread_t`, is
   * the address of its record. The record of a thread that was not created
   * by the layer, such as the main thread, is created by the first
   * function of the layer which needs it in that thread, and is released
   * when the thread is destroyed; its identifier is the address of the
   * thread object.
   */
  struct record
  {
    /** @brief The next record of the list. */
    record* next;
    /** @brief The core thread; set by the thread, when it starts. */
    rtos::thread* thread;
    /** @brief The thread object owned by the layer, or `nullptr`. */
    rtos::thread* object;
    /** @brief The start routine of the application. */
    void* (*start) (void*);
    /** @brief The argument of the start routine. */
    void* arg;
    /** @brief True if the thread was detached. */
    bool detached;
    /** @brief The policy: `SCHED_FIFO`, `SCHED_RR`, or `SCHED_OTHER`. */
    unsigned char policy;
    /** @brief The thread-specific data, owned by `pthread-key.cpp`. */
    void* tsd;
    /** @brief The last cleanup handler pushed, or `nullptr`. */
    __posix_pthread_cleanup_t* cleanup;
    /** @brief The cancellation state, enabled or disabled. */
    int cancel_state;
    /** @brief True if the cancellation of the thread was requested. */
    bool cancel_pending;
    /** @brief True if `pthread_cancel()` set the interrupted flag. */
    bool cancel_woke;
    /** @brief The number of cancellation points where the thread is. */
    unsigned int cancel_depth;
    /** @brief The CPU-time clock of the thread, or zero if not yet asked. */
    int cpu_clock;
    /** @brief The allocator of the stack, used by the thread object. */
    prepared_stack_allocator allocator;
  };

  /**
   * @brief The list of the records; protected by the scheduler lock.
   */
  record* records = nullptr;

  /**
   * @brief The value of the concurrency level, which has no effect.
   */
  int concurrency_level = 0;

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) \
    && !defined(OS_USE_RTOS_PORT_SCHEDULER)

  /**
   * @brief The last CPU-time clock assigned; protected by the scheduler lock.
   */
  int last_cpu_clock = __POSIX_CLOCK_THREAD_CPUTIME_BASE;

#endif

  /**
   * @name The states of a `pthread_once()` control
   * @{
   */

  /** @brief The routine did not run, or did not complete. */
  constexpr int once_not_run = 0;
  /** @brief A thread runs the routine. */
  constexpr int once_running = 1;
  /** @brief The routine completed. */
  constexpr int once_done = 2;

  /**
   * @}
   */

  /**
   * @brief A call of `pthread_once()` which runs its routine.
   *
   * @details
   * Allocated on the stack of the calling thread, and linked while the
   * routine runs, to identify the recursive calls.
   */
  struct once_call
  {
    /** @brief The next call of the list. */
    once_call* next;
    /** @brief The control of the routine. */
    __posix_pthread_once_t* control;
    /** @brief The thread which runs the routine. */
    const rtos::thread* thread;
  };

  /**
   * @brief The calls which run a routine; protected by `once_mutex`.
   */
  once_call* once_calls = nullptr;

  /**
   * @brief The storage of the mutex used by `pthread_once()`.
   */
  alignas (rtos::mutex) unsigned char once_mutex_storage[sizeof (rtos::mutex)];

  /**
   * @brief The mutex which protects the states of the controls, or
   *  `nullptr` before the first use.
   */
  rtos::mutex* once_mutex = nullptr;

  /**
   * @brief The storage of the condition variable used by `pthread_once()`.
   */
  alignas (rtos::condition_variable) unsigned char once_condition_storage
      [sizeof (rtos::condition_variable)];

  /**
   * @brief Broadcast when a routine completes, or is abandoned; `nullptr`
   *  before the first use.
   */
  rtos::condition_variable* once_condition = nullptr;

  /**
   * @brief Construct the objects of `pthread_once()`, if needed.
   */
  void
  init_once_objects (void)
  {
    if (once_mutex != nullptr)
      {
        return;
      }

    rtos::scheduler::critical_section cs;
    if (once_mutex == nullptr)
      {
        once_condition = new (static_cast<void*> (once_condition_storage))
            rtos::condition_variable ();
        once_mutex = new (static_cast<void*> (once_mutex_storage))
            rtos::mutex (os::posix_layer::uninterruptible_mutex_attributes{});
      }
  }

  /**
   * @brief Check if a thread runs the routine of a control.
   * @param [in] control Pointer to the control.
   * @param [in] thread Pointer to the thread.
   * @return True for a recursive call.
   *
   * @details
   * The caller must hold `once_mutex`.
   */
  bool
  once_runs_in (const __posix_pthread_once_t* control,
                const rtos::thread* thread)
  {
    for (const once_call* c = once_calls; c != nullptr; c = c->next)
      {
        if (c->control == control && c->thread == thread)
          {
            return true;
          }
      }
    return false;
  }

  /**
   * @brief Set the new state of a control, and wake up the waiting calls.
   * @param [in] call Pointer to the call which ran the routine.
   * @param [in] state The new state.
   */
  void
  once_finish (once_call* call, int state)
  {
    once_mutex->lock ();
    for (once_call** pp = &once_calls; *pp != nullptr; pp = &(*pp)->next)
      {
        if (*pp == call)
          {
            *pp = call->next;
            break;
          }
      }
    call->control->state = state;
    once_condition->broadcast ();
    once_mutex->unlock ();
  }

  /**
   * @brief Cleanup handler of `pthread_once()`.
   * @param [in] arg Pointer to the call.
   *
   * @details
   * Called if the thread is cancelled, or calls `pthread_exit()`, in the
   * routine; the control is left as if `pthread_once()` was never called.
   */
  void
  once_abandon (void* arg)
  {
    once_finish (static_cast<once_call*> (arg), once_not_run);
  }

  /**
   * @brief The core thread of a record.
   * @param [in] r Pointer to the record.
   * @return The thread, or `nullptr` if it was not created yet.
   */
  rtos::thread*
  core_thread (const record* r)
  {
    return r->object != nullptr ? r->object : r->thread;
  }

  /**
   * @brief The identifier of the thread of a record.
   * @param [in] r Pointer to the record.
   * @return The identifier.
   *
   * @details
   * For a thread of the layer it is the address of the record. For a thread
   * not created by the layer it is the address of the thread object, so that
   * it does not depend on a record, which may not be available.
   */
  __posix_pthread_t
  identifier (const record* r)
  {
    return r->start != nullptr
               ? reinterpret_cast<__posix_pthread_t> (r)
               : reinterpret_cast<__posix_pthread_t> (r->thread);
  }

  /**
   * @brief Check if the thread of a record can be cancelled.
   * @param [in] r Pointer to the record.
   * @retval true It is a thread of the layer, or the initial thread.
   * @retval false It is another thread of the core.
   */
  bool
  can_be_cancelled (const record* r)
  {
    return r->start != nullptr
           || (r->thread != nullptr && r->thread == os_main_thread);
  }

  /**
   * @brief Find the record of a thread identifier.
   * @param [in] id The thread identifier.
   * @return The record, or `nullptr` if the thread is not known.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  record*
  find (__posix_pthread_t id)
  {
    for (record* r = records; r != nullptr; r = r->next)
      {
        if (identifier (r) == id)
          {
            return r;
          }
      }
    return nullptr;
  }

  /**
   * @brief Find the record of a core thread.
   * @param [in] th The thread.
   * @return The record, or `nullptr` if there is none.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  record*
  find_thread (const rtos::thread& th)
  {
    for (record* r = records; r != nullptr; r = r->next)
      {
        if (core_thread (r) == &th)
          {
            return r;
          }
      }
    return nullptr;
  }

  /**
   * @brief Remove a record from the list.
   * @param [in] r Pointer to the record.
   *
   * @details
   * The caller must hold the scheduler lock.
   */
  void
  unlink (record* r)
  {
    for (record** pp = &records; *pp != nullptr; pp = &(*pp)->next)
      {
        if (*pp == r)
          {
            *pp = r->next;
            return;
          }
      }
  }

  /**
   * @brief Release the records of the detached threads which terminated.
   *
   * @details
   * Called by the functions that create, join, or detach threads, so
   * the resources of a detached thread are released late, but without a
   * reaper thread.
   */
  void
  reap (void)
  {
    for (;;)
      {
        record* found = nullptr;
        {
          rtos::scheduler::critical_section cs;
          for (record* r = records; r != nullptr; r = r->next)
            {
              if (r->detached && r->object != nullptr
                  && r->object->state () == rtos::thread::state::destroyed)
                {
                  found = r;
                  break;
                }
            }
          if (found != nullptr)
            {
              unlink (found);
            }
        }

        if (found == nullptr)
          {
            return;
          }

        delete found->object;
        delete found;
      }
  }

  /**
   * @brief The function of the core threads created by the layer.
   * @param [in] args Pointer to the record.
   * @return The value returned by the start routine of the application.
   */
  void*
  entry (void* args)
  {
    record* r = static_cast<record*> (args);
    r->thread = &rtos::this_thread::thread ();
    void* value = r->start (r->arg);
    {
      rtos::interrupts::critical_section ics;
      r->cancel_state = __POSIX_PTHREAD_CANCEL_DISABLE;
    }
    os::posix_layer::run_key_destructors ();
    return value;
  }

  /**
   * @brief Get the policy of a thread which has no record.
   * @param [in] th The core thread.
   * @return `SCHED_FIFO` if the thread has no time slices, otherwise
   *  `SCHED_RR`.
   */
  int
  native_policy (const rtos::thread& th)
  {
    return th.time_slicing () ? __POSIX_SCHED_RR : __POSIX_SCHED_FIFO;
  }

  /**
   * @brief Get the record of the calling thread, creating it if needed.
   * @return The record, or `nullptr` if there is no memory for it.
   *
   * @details
   * The record of a thread not created by the layer, for example the main
   * thread, is created at the first call, and released when the thread is
   * destroyed.
   */
  record*
  self_record (void)
  {
    rtos::thread* me = &rtos::this_thread::thread ();
    {
      rtos::scheduler::critical_section cs;
      record* found = find_thread (*me);
      if (found != nullptr)
        {
          return found;
        }
    }

    record* r = posix_layer::try_new ([&]
      {
        return new (std::nothrow)
            record{ nullptr,
                    me,
                    nullptr,
                    nullptr,
                    nullptr,
                    false,
                    static_cast<unsigned char> (native_policy (*me)),
                    nullptr,
                    nullptr,
                    __POSIX_PTHREAD_CANCEL_ENABLE,
                    false,
                    false,
                    0,
                    0,
                    {} };
      });
    if (r == nullptr)
      {
        return nullptr;
      }

    rtos::scheduler::critical_section cs;
    r->next = records;
    records = r;
    return r;
  }

  /**
   * @brief Disable the cancellation of the calling thread.
   *
   * @details
   * POSIX requires it while a thread terminates, so the cancellation points
   * of the cleanup handlers and of the destructors do not act on a pending
   * request.
   */
  void
  disable_cancellation (void)
  {
    record* r = self_record ();
    if (r != nullptr)
      {
        rtos::interrupts::critical_section ics;
        r->cancel_state = __POSIX_PTHREAD_CANCEL_DISABLE;
      }
  }

  /**
   * @brief Call the cleanup handlers of the calling thread.
   *
   * @details
   * The handlers are called in the reverse order of their registration,
   * each one after it was removed from the list, so a handler that calls
   * `pthread_exit()` does not call itself again.
   */
  void
  run_cleanup_handlers (void)
  {
    record* r = self_record ();
    if (r == nullptr)
      {
        return;
      }

    for (;;)
      {
        __posix_pthread_cleanup_t* node;
        {
          rtos::interrupts::critical_section ics;
          node = r->cleanup;
          if (node != nullptr)
            {
              r->cleanup = node->previous;
            }
        }

        if (node == nullptr)
          {
            break;
          }

        node->routine (node->arg);
      }
  }

  /**
   * @brief Terminate the calling thread because it was cancelled.
   * @param [in] r The record of the calling thread.
   *
   * @details
   * The cancellation is disabled, as POSIX requires while the cleanup
   * handlers run, and the interrupted flag set by `pthread_cancel()` is
   * cleared. The exit value is `PTHREAD_CANCELED`.
   */
  [[noreturn]] void
  cancel_exit (record* r)
  {
    {
      rtos::interrupts::critical_section ics;
      r->cancel_state = __POSIX_PTHREAD_CANCEL_DISABLE;
      r->cancel_pending = false;
      r->cancel_woke = false;
    }
    rtos::this_thread::thread ().interrupt (false);
    __posix_pthread_exit (__POSIX_PTHREAD_CANCELED);
  }
} // namespace

namespace os::posix_layer
{
  void
  cancellation_enter (void)
  {
    record* r = self_record ();
    if (r == nullptr)
      {
        return;
      }

    bool act;
    {
      rtos::interrupts::critical_section ics;
      r->cancel_depth = r->cancel_depth + 1;
      act = r->cancel_pending
            && r->cancel_state == __POSIX_PTHREAD_CANCEL_ENABLE;
    }

    if (act)
      {
        cancel_exit (r);
      }
  }

  void
  cancellation_leave (bool interrupted, rtos::condition_variable* signalled)
  {
    record* r = self_record ();
    if (r == nullptr)
      {
        return;
      }

    bool act;
    bool clear = false;
    {
      rtos::interrupts::critical_section ics;
      if (r->cancel_depth != 0)
        {
          r->cancel_depth = r->cancel_depth - 1;
        }
      act = interrupted && r->cancel_pending
            && r->cancel_state == __POSIX_PTHREAD_CANCEL_ENABLE;
      // An outer cancellation point still needs the interruption.
      if (!act && r->cancel_depth == 0)
        {
          clear = r->cancel_woke;
          r->cancel_woke = false;
        }
    }

    if (act)
      {
        // The signal which may have woken up this thread is passed on.
        if (signalled != nullptr)
          {
            signalled->signal ();
          }
        cancel_exit (r);
      }

    if (clear)
      {
        rtos::this_thread::thread ().interrupt (false);
      }
  }

  bool
  is_cancellable (void) noexcept
  {
    if (rtos::interrupts::in_handler_mode () || !rtos::scheduler::started ())
      {
        return false;
      }

    rtos::scheduler::critical_section cs;
    const record* r = find_thread (rtos::this_thread::thread ());
    // Only these can be the target of `pthread_cancel()`.
    return r != nullptr && can_be_cancelled (r);
  }

  void
  cancellation_test (void)
  {
    if (is_cancellable ())
      {
        cancellation_enter ();
        cancellation_leave (false);
      }
  }

  void
  cancellation_reset (void)
  {
    record* r = self_record ();
    if (r == nullptr)
      {
        return;
      }

    rtos::interrupts::critical_section ics;
    r->cancel_state = __POSIX_PTHREAD_CANCEL_ENABLE;
    r->cancel_pending = false;
    r->cancel_woke = false;
    r->cancel_depth = 0;
  }

  void**
  thread_data_slot (void)
  {
    record* r = self_record ();
    return r != nullptr ? &r->tsd : nullptr;
  }
} // namespace os::posix_layer

// ----------------------------------------------------------------------------

namespace os::rtos::internal
{
  void
  thread_exit_hook (thread& th)
  {
    {
      scheduler::critical_section cs;
      if (find_thread (th) == nullptr)
        {
          return;
        }
    }

    // In the context of the thread, as required for the destructors of the
    // keys. A thread of the layer which returns, or calls `pthread_exit()`,
    // has already done it, and has no values left; one which calls
    // `this_thread::exit()` has not.
    disable_cancellation ();
    posix_layer::run_key_destructors ();
  }

  void
  thread_destroy_hook (thread& th)
  {
    scheduler::critical_section cs;
    posix_layer::forget_waiter (th);

    record* r = find_thread (th);
    if (r == nullptr)
      {
        return;
      }

    // A table of thread-specific data is left only by a killed thread.
    posix_layer::release_thread_data (r->tsd);
    r->tsd = nullptr;

    // The record of a thread of the layer is released by the join, or,
    // for a detached thread, later.
    if (r->start == nullptr)
      {
        unlink (r);
        delete r;
      }
  }
} // namespace os::rtos::internal

namespace
{
  /**
   * @brief Set the priority of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [in] prio The new priority.
   * @param [in] to_tail True to place the thread after the threads of its
   *  priority.
   * @param [in] policy The new policy, or `nullptr` to keep it.
   * @return Zero, `EINVAL`, `ESRCH`, or another error number.
   */
  int
  set_priority (__posix_pthread_t thread, int prio, bool to_tail,
                const int* policy = nullptr)
  {
    if (prio < __POSIX_SCHED_PRIORITY_MIN || prio > __POSIX_SCHED_PRIORITY_MAX)
      {
        return EINVAL;
      }

    rtos::thread* th;
    {
      rtos::scheduler::critical_section cs;
      record* r = find (thread);
      if (r == nullptr || core_thread (r) == nullptr)
        {
          return ESRCH;
        }
      th = core_thread (r);
      // Before the priority, which may let another thread run.
      if (policy != nullptr)
        {
          r->policy = static_cast<unsigned char> (*policy);
          th->time_slicing (*policy != __POSIX_SCHED_FIFO);
        }
    }

    const auto priority = static_cast<rtos::thread::priority_t> (prio);
    return static_cast<int> (to_tail ? th->priority_to_tail (priority)
                                     : th->priority (priority));
  }
} // namespace

// ----------------------------------------------------------------------------

namespace os
{
  namespace posix_layer
  {
    bool
    thread_cpu_time ([[maybe_unused]] int clock_id,
                     [[maybe_unused]] uint64_t* cycles) noexcept
    {
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) \
    && !defined(OS_USE_RTOS_PORT_SCHEDULER)
      rtos::scheduler::critical_section cs;
      rtos::thread* th = nullptr;
      if (clock_id == __POSIX_CLOCK_THREAD_CPUTIME_ID)
        {
          th = &rtos::this_thread::thread ();
        }
      else if (clock_id > __POSIX_CLOCK_THREAD_CPUTIME_BASE)
        {
          for (record* r = records; r != nullptr; r = r->next)
            {
              if (r->cpu_clock == clock_id)
                {
                  th = core_thread (r);
                  break;
                }
            }
        }
      if (th == nullptr)
        {
          return false;
        }

      rtos::interrupts::critical_section ics;
      uint64_t total = th->statistics ().cpu_cycles ();
      // The time of the running thread is added at the next context switch.
      if (th == &rtos::this_thread::thread ())
        {
          total += rtos::hrclock.now ()
                   - rtos::scheduler::statistics::switch_timestamp_;
        }
      *cycles = total;
      return true;
#else
      return false;
#endif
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
  /**
   * @brief Create a thread.
   * @param [out] thread Pointer to the identifier of the new thread.
   * @param [in] attr Pointer to the attributes, or `nullptr` for the
   *  defaults.
   * @param [in] start_routine The function of the thread.
   * @param [in] arg The argument of the function.
   * @retval 0 The thread was created.
   * @retval EINVAL A pointer is null.
   * @retval EAGAIN There was no memory for the record, the object, or the
   *  stack of the thread.
   *
   * @details
   * The identifier is written before the thread starts. A thread with
   * a higher priority than the creator runs before the function
   * returns. Unless the attributes give a stack, the stack is allocated
   * by the system, and released with the thread. Detached threads are
   * released late (see `pthread_detach()`).
   */
  int
  __posix_pthread_create (__posix_pthread_t* thread,
                          const __posix_pthread_attr_t* attr,
                          void* (*start_routine) (void*), void* arg)
  {
    if (thread == nullptr || start_routine == nullptr)
      {
        return EINVAL;
      }

    reap ();

    rtos::thread::attributes ta;
    bool detached = false;
    if (attr != nullptr)
      {
        detached = attr->detachstate == __POSIX_PTHREAD_CREATE_DETACHED;
        ta.th_stack_size_bytes = static_cast<std::size_t> (attr->stacksize);
        ta.th_stack_address = attr->stackaddr;
      }

    int policy = __POSIX_SCHED_RR;
    if (attr != nullptr
        && attr->inheritsched == __POSIX_PTHREAD_EXPLICIT_SCHED)
      {
        ta.th_priority
            = static_cast<rtos::thread::priority_t> (attr->priority);
        policy = attr->schedpolicy;
      }
    else
      {
        ta.th_priority = rtos::this_thread::thread ().priority_assigned ();

        // A thread without a record has the policy of its core thread.
        rtos::scheduler::critical_section cs;
        record* creator = find_thread (rtos::this_thread::thread ());
        policy = creator != nullptr
                     ? creator->policy
                     : native_policy (rtos::this_thread::thread ());
      }

    record* r = posix_layer::try_new ([&]
      {
        return new (std::nothrow) record{ nullptr,
                                          nullptr,
                                          nullptr,
                                          start_routine,
                                          arg,
                                          detached,
                                          static_cast<unsigned char> (policy),
                                          nullptr,
                                          nullptr,
                                          __POSIX_PTHREAD_CANCEL_ENABLE,
                                          false,
                                          false,
                                          0,
                                          0,
                                          {} };
      });
    if (r == nullptr)
      {
        return EAGAIN;
      }

    {
      rtos::scheduler::critical_section cs;
      r->next = records;
      records = r;
    }

    // The thread may use the identifier at once.
    *thread = reinterpret_cast<__posix_pthread_t> (r);

    // A new thread of higher priority must not run before its record is
    // complete, since it could terminate, and be joined, leaving the record
    // and the object never released. The switch to it is done when the
    // scheduler is unlocked.
    rtos::thread* object = nullptr;
    {
      rtos::scheduler::critical_section cs;

      // Without memory, `new` and the constructor of the core do not report
      // the failure, so both allocations are done, and tested, here.
      if (ta.th_stack_address != nullptr
          && ta.th_stack_size_bytes >= rtos::thread::stack::min_size ())
        {
          object = posix_layer::create_object<rtos::thread> ("posix", entry, r,
                                                             ta);
        }
      else
        {
          // The same size as the core would allocate.
          ta.th_stack_address = nullptr;
          if (ta.th_stack_size_bytes < rtos::thread::stack::min_size ())
            {
              ta.th_stack_size_bytes = rtos::thread::stack::default_size ();
            }

          if (r->allocator.prepare (ta.th_stack_size_bytes))
            {
              object = posix_layer::create_object<
                  rtos::thread_allocated<prepared_stack_allocator>> (
                  "posix", entry, r, ta, r->allocator);
              if (object == nullptr)
                {
                  r->allocator.discard ();
                }
            }
        }

      if (object != nullptr)
        {
          r->object = object;
          // The thread cannot run before the scheduler is unlocked.
          object->time_slicing (policy != __POSIX_SCHED_FIFO);
          if (detached)
            {
              // It cannot fail for a thread that was just created.
              object->detach ();
            }
        }
    }

    if (object == nullptr)
      {
        {
          rtos::scheduler::critical_section cs;
          unlink (r);
        }
        delete r;
        return EAGAIN;
      }

    return 0;
  }

  /**
   * @brief Detach a thread.
   * @param [in] thread The identifier of the thread.
   * @retval 0 The thread was detached.
   * @retval ESRCH The thread is not known.
   * @retval EINVAL The thread is already detached.
   *
   * @details
   * The resources of a detached thread are released by the first call of
   * `pthread_create()`, `pthread_join()`, or `pthread_detach()` that
   * follows the termination of the thread.
   */
  int
  __posix_pthread_detach (__posix_pthread_t thread)
  {
    rtos::thread* th;
    {
      rtos::scheduler::critical_section cs;
      record* r = find (thread);
      if (r == nullptr || core_thread (r) == nullptr)
        {
          return ESRCH;
        }
      if (r->detached)
        {
          return EINVAL;
        }
      r->detached = true;
      th = core_thread (r);
    }

    rtos::result_t res = th->detach ();
    // A thread which already terminated cannot be detached in the core,
    // but its record is released as for any detached thread.
    if (res != rtos::result::ok
        && th->state () != rtos::thread::state::destroyed)
      {
        return static_cast<int> (res);
      }

    reap ();
    return 0;
  }

  /**
   * @brief Compare two thread identifiers.
   * @param [in] thread1 The first identifier.
   * @param [in] thread2 The second identifier.
   * @return A non-zero value if the identifiers are equal, otherwise
   *  zero.
   */
  int
  __posix_pthread_equal (__posix_pthread_t thread1, __posix_pthread_t thread2)
  {
    return thread1 == thread2 ? 1 : 0;
  }

  /**
   * @brief Terminate the calling thread.
   * @param [in] value_ptr The value for `pthread_join()`.
   *
   * @details
   * The cancellation is disabled, then the cleanup handlers are called,
   * and then the destructors of the thread-specific data. Cannot be
   * invoked from interrupt handlers.
   */
  void
  __posix_pthread_exit (void* value_ptr)
  {
    disable_cancellation ();
    run_cleanup_handlers ();
    os::posix_layer::run_key_destructors ();
    rtos::this_thread::exit (value_ptr);
  }

  /**
   * @brief Wait for the termination of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [out] value_ptr Pointer to the value returned by the thread,
   *  or `nullptr`.
   * @retval 0 The thread terminated.
   * @retval ESRCH The thread is not known.
   * @retval EINVAL The thread is detached.
   * @retval EDEADLK The thread is the calling thread.
   *
   * @details
   * The resources of the thread are released. A thread must be joined
   * only once. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_pthread_join (__posix_pthread_t thread, void** value_ptr)
  {
    reap ();

    record* r;
    rtos::thread* th;
    // The record of a thread not created by the layer is released when the
    // thread is destroyed, so it must not be used after the wait.
    bool owned;
    {
      rtos::scheduler::critical_section cs;
      r = find (thread);
      if (r == nullptr || core_thread (r) == nullptr)
        {
          return ESRCH;
        }
      if (r->detached)
        {
          return EINVAL;
        }
      th = core_thread (r);
      owned = r->object != nullptr;
    }

    if (th == &rtos::this_thread::thread ())
      {
        return EDEADLK;
      }

    // A cancellation point; the cancellation of the calling thread ends the
    // wait, but any other interruption does not, since `pthread_join()`
    // does not return `EINTR`.
    os::posix_layer::cancellation_enter ();
    void* value = nullptr;
    rtos::result_t res = th->join_interruptible (&value);
    os::posix_layer::cancellation_leave (res == EINTR);
    if (res == EINTR)
      {
        res = th->join (&value);
      }
    if (res != rtos::result::ok)
      {
        return static_cast<int> (res);
      }

    if (value_ptr != nullptr)
      {
        *value_ptr = value;
      }

    if (owned)
      {
        {
          rtos::scheduler::critical_section cs;
          unlink (r);
        }
        delete r->object;
        delete r;
      }

    return 0;
  }

  /**
   * @brief Get the identifier of the calling thread.
   * @return The identifier.
   *
   * @details
   * It cannot fail. Without memory for the record of a thread not created
   * by the layer, the functions which need the record report `ESRCH` for
   * its identifier.
   */
  __posix_pthread_t
  __posix_pthread_self (void)
  {
    const record* r = self_record ();
    if (r != nullptr)
      {
        return identifier (r);
      }
    return reinterpret_cast<__posix_pthread_t> (&rtos::this_thread::thread ());
  }

  /**
   * @brief Get the scheduling parameters of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [out] policy Pointer to the policy.
   * @param [out] param Pointer to the parameters.
   * @retval 0 The values were returned.
   * @retval EINVAL A pointer is null.
   * @retval ESRCH The thread is not known.
   *
   * @details
   * The priority is the assigned one, without the effect of the priority
   * inheritance.
   */
  int
  __posix_pthread_getschedparam (__posix_pthread_t thread, int* policy,
                                 struct sched_param* param)
  {
    if (policy == nullptr || param == nullptr)
      {
        return EINVAL;
      }

    rtos::scheduler::critical_section cs;
    record* r = find (thread);
    if (r == nullptr || core_thread (r) == nullptr)
      {
        return ESRCH;
      }

    *policy = r->policy;
    param->sched_priority
        = static_cast<int> (core_thread (r)->priority_assigned ());
    return 0;
  }

  /**
   * @brief Get the CPU-time clock of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [out] clock_id Pointer where to store the clock.
   * @retval 0 The clock was returned.
   * @retval EINVAL The pointer is null.
   * @retval ESRCH The thread is not known.
   * @retval ENOMEM There is no memory for the record of the thread.
   * @retval ENOSYS The core has no thread statistics.
   *
   * @details
   * The clock is valid while the thread is not joined, or, for a detached
   * thread, did not end. It requires
   * `OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES`.
   */
  int
  __posix_pthread_getcpuclockid ([[maybe_unused]] __posix_pthread_t thread,
                                 clockid_t* clock_id)
  {
    if (clock_id == nullptr)
      {
        return EINVAL;
      }
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) \
    && !defined(OS_USE_RTOS_PORT_SCHEDULER)
    record* own = nullptr;
    if (thread == __posix_pthread_self ())
      {
        own = self_record ();
        if (own == nullptr)
          {
            return ENOMEM;
          }
      }

    rtos::scheduler::critical_section cs;
    record* r = own != nullptr ? own : find (thread);
    if (r == nullptr || core_thread (r) == nullptr)
      {
        return ESRCH;
      }
    if (r->cpu_clock == 0)
      {
        r->cpu_clock = ++last_cpu_clock;
      }
    *clock_id = static_cast<clockid_t> (r->cpu_clock);
    return 0;
#else
    return ENOSYS;
#endif
  }

  /**
   * @brief Set the scheduling parameters of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [in] policy The policy.
   * @param [in] param Pointer to the parameters.
   * @retval 0 The parameters were set.
   * @retval EINVAL A pointer is null, or the priority is outside the range
   *  of the thread priorities.
   * @retval ENOTSUP The policy is not supported.
   * @retval ESRCH The thread is not known.
   *
   * @details
   * `SCHED_OTHER` runs as the round robin. A thread of `SCHED_FIFO` has no
   * time slices.
   */
  int
  __posix_pthread_setschedparam (__posix_pthread_t thread, int policy,
                                 const struct sched_param* param)
  {
    if (param == nullptr)
      {
        return EINVAL;
      }
    if (policy != __POSIX_SCHED_OTHER && policy != __POSIX_SCHED_FIFO
        && policy != __POSIX_SCHED_RR)
      {
        return ENOTSUP;
      }

    // POSIX: unlike pthread_setschedprio(), the thread goes to the tail of
    // its list.
    return set_priority (thread, param->sched_priority, true, &policy);
  }

  /**
   * @brief Set the scheduling priority of a thread.
   * @param [in] thread The identifier of the thread.
   * @param [in] prio The new priority.
   * @retval 0 The priority was set.
   * @retval EINVAL The priority is outside the range of the thread
   *  priorities.
   * @retval ESRCH The thread is not known.
   */
  int
  __posix_pthread_setschedprio (__posix_pthread_t thread, int prio)
  {
    return set_priority (thread, prio, false);
  }

  /**
   * @brief Get the concurrency level.
   * @return The value set by `pthread_setconcurrency()`, initially zero.
   *
   * @details
   * The value has no effect.
   */
  int
  __posix_pthread_getconcurrency (void)
  {
    return concurrency_level;
  }

  /**
   * @brief Set the concurrency level.
   * @param [in] new_level The new level.
   * @retval 0 The level was stored.
   * @retval EINVAL The level is negative.
   *
   * @details
   * The value is only stored; the scheduler does not use it.
   */
  int
  __posix_pthread_setconcurrency (int new_level)
  {
    if (new_level < 0)
      {
        return EINVAL;
      }

    concurrency_level = new_level;
    return 0;
  }

  /**
   * @brief Run an initialisation routine once.
   * @param [in,out] once_control Pointer to the control, initialised
   *  with `PTHREAD_ONCE_INIT`.
   * @param [in] init_routine The routine.
   * @retval 0 The routine was run, by this call or by an earlier one.
   * @retval EINVAL A pointer is null.
   *
   * @details
   * The threads which call the function while the routine of the same
   * control runs, wait for it to complete; the routines of other controls
   * are not affected. A routine that calls `pthread_once()` for the same
   * control returns immediately. If the thread which runs the routine is
   * cancelled, or calls `pthread_exit()`, the control is left as if the
   * function was never called, and one of the waiting threads, or the next
   * caller, runs the routine. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_pthread_once (__posix_pthread_once_t* once_control,
                        void (*init_routine) (void))
  {
    if (once_control == nullptr || init_routine == nullptr)
      {
        return EINVAL;
      }

    if (once_control->state == once_done)
      {
        return 0;
      }

    init_once_objects ();

    once_call call{ nullptr, once_control, &rtos::this_thread::thread () };
    {
      os::posix_layer::interruption_deferrer deferrer;

      once_mutex->lock ();
      while (once_control->state == once_running)
        {
          if (once_runs_in (once_control, call.thread))
            {
              once_mutex->unlock ();
              return 0;
            }
          deferrer.defer ();
          once_condition->wait (*once_mutex);
        }

      if (once_control->state == once_done)
        {
          once_mutex->unlock ();
          return 0;
        }

      once_control->state = once_running;
      call.next = once_calls;
      once_calls = &call;
      once_mutex->unlock ();
    }

    __posix_pthread_cleanup_t cleanup;
    __posix_pthread_cleanup_push (&cleanup, once_abandon, &call);
    init_routine ();
    __posix_pthread_cleanup_pop (&cleanup, 0);

    once_finish (&call, once_done);
    return 0;
  }

  /**
   * @brief Register the handlers of `fork()`.
   * @param [in] prepare Ignored.
   * @param [in] parent Ignored.
   * @param [in] child Ignored.
   * @retval 0 Always.
   *
   * @details
   * There is no `fork()`, so the handlers are never called, and are not
   * stored.
   */
  int
  __posix_pthread_atfork (void (*prepare) (void), void (*parent) (void),
                          void (*child) (void))
  {
    (void)prepare;
    (void)parent;
    (void)child;
    return 0;
  }
  /**
   * @brief Request the cancellation of a thread.
   * @param [in] thread The identifier of the thread.
   * @retval 0 The request was recorded.
   * @retval ESRCH The thread is not known.
   * @retval ENOTSUP The thread is neither a thread of the layer, nor the
   *  initial thread.
   *
   * @details
   * The cancellation is deferred: the thread terminates when it is at,
   * or reaches, a cancellation point, with the cancellation enabled, after
   * its cleanup handlers and the destructors of its keys were called. A
   * thread that waits in a cancellation point is interrupted, so the
   * application must not use `interrupt()` for the threads that may be
   * cancelled. Cancelling the calling thread only records the request.
   */
  int
  __posix_pthread_cancel (__posix_pthread_t thread)
  {
    // With the scheduler locked, the target cannot leave the cancellation
    // point between the test and the interruption, and its record cannot
    // be released.
    rtos::scheduler::critical_section cs;
    record* r = find (thread);
    if (r == nullptr)
      {
        return ESRCH;
      }
    if (!can_be_cancelled (r))
      {
        return ENOTSUP;
      }
    rtos::thread* th = core_thread (r);

    bool wake;
    {
      rtos::interrupts::critical_section ics;
      r->cancel_pending = true;
      wake = r->cancel_depth != 0
             && r->cancel_state == __POSIX_PTHREAD_CANCEL_ENABLE
             && th != nullptr && th != &rtos::this_thread::thread ();
      if (wake)
        {
          r->cancel_woke = true;
        }
    }

    if (wake)
      {
        th->interrupt (true);
      }
    return 0;
  }

  /**
   * @brief Set the cancellation state of the calling thread.
   * @param [in] state `PTHREAD_CANCEL_ENABLE` or `PTHREAD_CANCEL_DISABLE`.
   * @param [out] oldstate Pointer to the previous state, or `nullptr`.
   * @retval 0 The state was set.
   * @retval EINVAL The state is not valid.
   *
   * @details
   * While the cancellation is disabled, a request stays pending, and
   * takes effect at the next cancellation point after it is enabled.
   */
  int
  __posix_pthread_setcancelstate (int state, int* oldstate)
  {
    if (state != __POSIX_PTHREAD_CANCEL_ENABLE
        && state != __POSIX_PTHREAD_CANCEL_DISABLE)
      {
        return EINVAL;
      }

    record* r = self_record ();
    if (r == nullptr)
      {
        return ENOMEM;
      }

    rtos::interrupts::critical_section ics;
    if (oldstate != nullptr)
      {
        *oldstate = r->cancel_state;
      }
    r->cancel_state = state;
    return 0;
  }

  /**
   * @brief Set the cancellation type of the calling thread.
   * @param [in] type `PTHREAD_CANCEL_DEFERRED`.
   * @param [out] oldtype Pointer to the previous type, or `nullptr`.
   * @retval 0 The type was set.
   * @retval EINVAL The type is not valid.
   * @retval ENOTSUP `PTHREAD_CANCEL_ASYNCHRONOUS` is not supported.
   *
   * @details
   * The only type is the deferred one, so the previous type is always
   * `PTHREAD_CANCEL_DEFERRED`.
   */
  int
  __posix_pthread_setcanceltype (int type, int* oldtype)
  {
    if (type == __POSIX_PTHREAD_CANCEL_ASYNCHRONOUS)
      {
        return ENOTSUP;
      }
    if (type != __POSIX_PTHREAD_CANCEL_DEFERRED)
      {
        return EINVAL;
      }

    if (oldtype != nullptr)
      {
        *oldtype = __POSIX_PTHREAD_CANCEL_DEFERRED;
      }
    return 0;
  }

  /**
   * @brief Create a cancellation point in the calling thread.
   *
   * @details
   * If the cancellation of the thread is pending and enabled, the thread
   * terminates here.
   */
  void
  __posix_pthread_testcancel (void)
  {
    os::posix_layer::cancellation_enter ();
    os::posix_layer::cancellation_leave (false);
  }

  /**
   * @brief Push a cleanup handler of the calling thread.
   * @param [in] node Pointer to the node, on the stack of the caller.
   * @param [in] routine The handler.
   * @param [in] arg The argument of the handler.
   *
   * @details
   * Used by the macro `pthread_cleanup_push()`. The handler is called by
   * `pthread_exit()`, and when the thread is cancelled, in the reverse
   * order of the registration, unless it was popped.
   */
  void
  __posix_pthread_cleanup_push (__posix_pthread_cleanup_t* node,
                                void (*routine) (void*), void* arg)
  {
    record* r = self_record ();
    node->routine = routine;
    node->arg = arg;
    if (r == nullptr)
      {
        node->previous = nullptr;
        return;
      }

    rtos::interrupts::critical_section ics;
    node->previous = r->cleanup;
    r->cleanup = node;
  }

  /**
   * @brief Pop a cleanup handler of the calling thread.
   * @param [in] node Pointer to the node pushed by the same block.
   * @param [in] execute Not zero to call the handler.
   *
   * @details
   * Used by the macro `pthread_cleanup_pop()`. The handler is removed
   * from the list before it is called.
   */
  void
  __posix_pthread_cleanup_pop (__posix_pthread_cleanup_t* node, int execute)
  {
    record* r = self_record ();
    if (r != nullptr)
      {
        rtos::interrupts::critical_section ics;
        r->cleanup = node->previous;
      }

    if (execute != 0)
      {
        node->routine (node->arg);
      }
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/pthread-thread-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
