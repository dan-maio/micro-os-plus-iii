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

#include <memory>
#include <stdexcept>

#if defined(OS_USE_SMP_SCHEDULER)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wredundant-decls"
extern "C" unsigned port_cpu_id(void);
#pragma GCC diagnostic pop
extern "C" void port_smp_ipi(unsigned cpu) __attribute__ ((weak));
namespace os::rtos::scheduler
{
  extern thread* os_idle_thread_core[OS_NCPU]; // os-core.cpp
}

extern "C" void __attribute__ ((weak))
port_smp_ipi (unsigned cpu)
{
  (void) cpu;
}
#endif /* defined(OS_USE_SMP_SCHEDULER) */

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
     * @cond ignore
     */

    std::size_t thread::stack::min_size_bytes_ = port::stack::min_size_bytes;

    std::size_t thread::stack::default_size_bytes_
        = port::stack::default_size_bytes;

    /**
     * @endcond
     */

    // ------------------------------------------------------------------------
    using mutexes_list = utils::intrusive_list<mutex, utils::double_list_links,
                                               &mutex::owner_links_>;

    // ========================================================================
    /**
     * @class thread::attributes
     *
     * @details
     * Allow to assign custom attributes (like stack address,
     * stack size, priority) to the thread.
     *
     * To simplify access, the member variables are public and do not
     * require accessors or mutators.
     *
     * If the attributes are modified **after** the thread creation,
     * the thread attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_attr_t` from
     * [<pthread.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  (IEEE Std 1003.1-2024, Issue 8).
     */

    /**
     * @class thread::context
     *
     * @details
     * The thread context includes the stack object and port
     * specific structures.
     *
     * On some ports (like the Cortex-M) the thread context is
     * stored on the stack and a pointer to the current location
     * is kept in the context object instance.
     *
     * On other ports (like the synthetic POSIX port), the
     * makecontext() functions create and manage large
     * ucontex_t structures stored in the context object instance.
     */

    /**
     * @class thread::stack
     *
     * @details
     * This class does not contain the stack space itself, it is
     * allocated outside, but stores the address and the size of
     * the stack.
     *
     * It also manages the global variables storing the min and
     * default stack sizes.
     */

    /**
     * @details
     * This variable is used by the default constructor.
     */
    const thread::attributes thread::initializer;

    /**
     * @class thread
     *
     * @details
     * µOS++ threads are inspired by POSIX threads; they support
     * functions that terminate and a simplified version of
     * signals as event flags.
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
     * void*
     * func(void* args)
     * {
     *   // Do something.
     *   ...
     *   return nullptr;
     * }
     *
     * int
     * os_main(int argc, char* argv[])
     * {
     *   // Construct new thread, with function and no arguments.
     *   thread th { func, nullptr };
     *
     *   // Do something.
     *
     *   // Wait for thread to terminate.
     *   this_thread::join(th);
     *
     *   return 0;
     * }
     * @endcode
     *
     * @par POSIX compatibility
     *  Inspired by `pthread_t`
     *  from
     * [<pthread.h>](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     */

    /**
     * @cond ignore
     */

    void
    thread::stack::initialize (void)
    {
      // Align the bottom of the stack.
      void* pa = bottom_address_;
      bottom_address_ = static_cast<stack::element_t*> (
          std::align (sizeof (stack::allocation_element_t), stack::min_size (),
                      pa, size_bytes_));

      // If there is not enough space for the minimal stack, fail.
      os_assert_throw (bottom_address_ != nullptr, ENOMEM);

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      element_t* p = bottom_address_;
      element_t* pend = top ();

      // Initialise the entire stack with the magic word.
      for (; p < pend; ++p)
        {
          *p = magic;
        }
#pragma GCC diagnostic pop

      // Compute the actual size. The -1 is to leave space for the magic.
      size_bytes_ = ((static_cast<std::size_t> (p - bottom_address_) - 1)
                     * sizeof (element_t));
    }

    /**
     * @endcond
     */

    /**
     * @details
     * Count the number of bytes where the magic is still there.
     *
     * @warning: For large stacks it may be an expensive operation.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    std::size_t
    thread::stack::available (void)
    {
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif
      element_t* p = bottom_address_;
      std::size_t count = 0;
      while (*p == magic)
        {
          count += sizeof (element_t);
          ++p;
        }
#pragma GCC diagnostic pop

      return count;
    }

    /**
     * @cond ignore
     */

    /**
     * @details
     * Same as in POSIX, thread functions can return, and the behaviour
     * should be as the thread called the exit() function.
     *
     * This requires a proxy to run the thread function, get the result,
     * and explicitly invoke exit().
     */
    void
    thread::internal_invoke_with_exit_ (thread* thread)
    {
#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, thread, thread->name ());
#endif

      void* exit_ptr;
#if defined(__EXCEPTIONS)
      try
        {
          exit_ptr = thread->func_ (thread->func_args_);
        }
      catch (std::exception const& e)
        {
          // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
          trace::printf ("%s() @%p %s top exception \"%s\"\n", __func__,
                         thread, thread->name (), e.what ());
          exit_ptr = nullptr;
        }
      catch (...)
        {
          // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
          trace::printf ("%s() @%p %s top exception\n", __func__, thread,
                         thread->name ());
          exit_ptr = nullptr;
        }
#else
      exit_ptr = thread->func_ (thread->func_args_);
#endif
      thread->internal_exit_ (exit_ptr);
    }

    thread::thread ()
    {
      instrumentation::thread::create (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif
      // Must be explicit here, since they are not done in the members
      // declarations to allow th_enable_assert_reuse.
      state_ = state::initializing;
#if defined(OS_USE_SMP_SCHEDULER)
      cpu_affinity_ = 0xFFFFFFFFu;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

      instrumentation::thread::create_return (this);
    }

    thread::thread (const char* name) : object_named_system{ name }
    {
      instrumentation::thread::create (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif
      // Must be explicit here, since they are not done in the members
      // declarations to allow th_enable_assert_reuse.
      state_ = state::initializing;
#if defined(OS_USE_SMP_SCHEDULER)
      cpu_affinity_ = 0xFFFFFFFFu;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

      instrumentation::thread::create_return (this);
    }

    /**
     * @endcond
     */

    /**
     * @details
     * Check the thread status to determine if the thread is already in
     * a constructed state, which means it was constructed and not yet
     * destructed.
     * This is useful for threads constructed via the C API or
     * in C++ via placement new,
     * to avoid constructing them when already constructed.
     *
     * @note For this function to be accurate before the first invocation,
     * it is necessary for the thread to start with the memory cleared,
     * for example via a `memset()`.
     *
     * @todo Consider adding a separate member with the magic,
     * for improved reliability.
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    bool
    thread::is_constructed (const thread& thread)
    {
      return ((thread.state_ == state::ready || thread.state_ == state::running
               || thread.state_ == state::suspended
               || thread.state_ == state::terminated));
    }

    /**
     * @details
     * This constructor shall initialise a thread object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the thread attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * thread object shall become initialised, and the thread is
     * added to the ready list.
     *
     * Only the thread object itself may be used for running the
     * function. It is not allowed to make copies of
     * thread objects.
     *
     * In cases where default thread attributes are
     * appropriate, the variable `thread::initializer` can be used to
     * initialise threads.
     * The effect shall be equivalent to creating a thread
     * object with the default constructor.
     *
     * The thread is created to execute _function_ with _args_ as its
     * sole argument. If the function returns, the effect
     * shall be as if there was an implicit call to `exit()` using
     * the return value of function as the exit code. Note that
     * the thread in which `main()` was originally invoked differs
     * from this. When it returns from `main()`, the effect shall
     * be as if there was an implicit call to `exit()` using the
     * return value of `main()` as the exit code.
     *
     * If the attributes define a stack area (via `th_stack_address` and
     * `th_stack_size_bytes`), that stack is used, otherwise
     * the stack is dynamically allocated using the RTOS specific allocator
     * (`rtos::memory::allocator`).
     *
     * If the _attr_ attributes are modified **after** the thread creation,
     * the thread attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_create()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_create.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    thread::thread (func_t function, func_args_t args, const attributes& attr,
                    const allocator_type& allocator)
        : thread{ nullptr, function, args, attr, allocator }
    {
    }

    /**
     * @details
     * This constructor shall initialise a named thread object
     * with attributes referenced by _attr_.
     * If the attributes specified by _attr_ are modified later,
     * the thread attributes shall not be affected.
     * Upon successful initialisation, the state of the
     * thread object shall become initialised, and the thread is
     * added to the ready list.
     *
     * Only the thread object itself may be used for running the
     * function. It is not allowed to make copies of
     * thread objects.
     *
     * In cases where default thread attributes are
     * appropriate, the variable `thread::initializer` can be used to
     * initialise threads.
     * The effect shall be equivalent to creating a thread
     * object with the default constructor.
     *
     * The thread is created to execute _function_ with _args_ as its
     * sole argument. If the function returns, the effect
     * shall be as if there was an implicit call to `exit()` using
     * the return value of function as the exit code. Note that
     * the thread in which `main()` was originally invoked differs
     * from this. When it returns from `main()`, the effect shall
     * be as if there was an implicit call to `exit()` using the
     * return value of `main()` as the exit code.
     *
     * If the attributes define a stack area (via `th_stack_address` and
     * `th_stack_size_bytes`), that stack is used, otherwise
     * the stack is dynamically allocated using the RTOS specific allocator
     * (`rtos::memory::allocator`).
     *
     * If the _attr_ attributes are modified **after** the thread creation,
     * the thread attributes shall not be affected.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_create()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_create.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    thread::thread (const char* name, func_t function, func_args_t args,
                    const attributes& attr, const allocator_type& allocator)
        : object_named_system{ name }
    {
      instrumentation::thread::create (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, this->name ());
#endif

#if defined(DEBUG)
      if (attr.th_enable_assert_reuse)
        {
          // Expect either statically initialised (undefined), or destroyed.
          assert ((state_ == state::undefined)
                  || (state_ == state::destroyed));
        }
#endif /* DEBUG */

      state_ = state::initializing;
#if defined(OS_USE_SMP_SCHEDULER)
      cpu_affinity_ = attr.th_cpu_affinity;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

      allocator_ = &allocator;

      if (attr.th_stack_address != nullptr
          && attr.th_stack_size_bytes >= stack::min_size ())
        {
          internal_construct_ (function, args, attr, nullptr, 0);
        }
      else
        {
          using allocator_type2
              = memory::allocator<stack::allocation_element_t>;

          if (attr.th_stack_size_bytes >= stack::min_size ())
            {
              allocated_stack_size_elements_
                  = (attr.th_stack_size_bytes
                     + sizeof (stack::allocation_element_t) - 1)
                    / sizeof (stack::allocation_element_t);
            }
          else
            {
              allocated_stack_size_elements_
                  = (stack::default_size ()
                     + sizeof (stack::allocation_element_t) - 1)
                    / sizeof (stack::allocation_element_t);
            }

#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
          allocated_stack_address_ = reinterpret_cast<stack::element_t*> (
              const_cast<allocator_type2&> (allocator).allocate (
                  allocated_stack_size_elements_));
#pragma GCC diagnostic pop

          // Stack allocation failed.
          assert (allocated_stack_address_ != nullptr);

          internal_construct_ (function, args, attr, allocated_stack_address_,
                               allocated_stack_size_elements_
                                   * sizeof (stack::allocation_element_t));
        }

      instrumentation::thread::create_return (this);
    }

    /**
     * @cond ignore
     */

    void
    thread::internal_construct_ (func_t function, func_args_t args,
                                 const attributes& attr, void* stack_address,
                                 std::size_t stack_size_bytes)
    {
      using namespace os;

      // Don't call this from interrupt handlers.
      os_assert_throw (!interrupts::in_handler_mode (), EPERM);

      // The thread function must be real.
      assert (function != nullptr);
      // Don't forget to set the thread priority.
      assert (attr.th_priority != priority::none);

      clock_ = attr.clock != nullptr ? attr.clock : &sysclock;

      if (stack_address != nullptr)
        {
          // The attributes should not define any storage in this case.
          if (attr.th_stack_size_bytes >= stack::min_size ())
            {
              // The stack address must be real.
              assert (attr.th_stack_address == nullptr);
            }

          stack ().set (static_cast<stack::element_t*> (stack_address),
                        stack_size_bytes);
        }
      else
        {
          stack ().set (static_cast<stack::element_t*> (attr.th_stack_address),
                        attr.th_stack_size_bytes);
        }

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s p%u stack{%p,%u}\n", __func__, this, name (),
                     attr.th_priority, stack ().bottom_address_,
                     stack ().size_bytes_);
#endif

      {
        // Prevent the new thread to execute before all members are set.
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        // Get attributes from user structure.
        prio_assigned_ = attr.th_priority;

        func_ = function;
        func_args_ = args;

        parent_ = this_thread::_thread ();
        if (scheduler::started () && (parent_ != nullptr))
          {
            parent_->children_.link (*this);
          }
        else
          {
            scheduler::top_threads_list_.link (*this);
          }

        stack ().initialize ();

        instrumentation::thread::created (this);

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

        port::thread::create (this);
        state_ = state::ready;

#else

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat-pedantic"
#endif
        // Create the port specific context.
        port::context::create (
            &context_, reinterpret_cast<void*> (internal_invoke_with_exit_),
            this);
#pragma GCC diagnostic pop

        if (!scheduler::started ())
          {
            scheduler::internal_set_current_thread (this);
          }

        // Add to ready list, but do not yield yet.
        resume ();

#endif
        // ----- Exit critical section ----------------------------------------
      }
      // For just in case the new thread has higher priority. Not
      // `this_thread::yield()`, which would place the creator after the
      // threads of its priority; the new one waits for its turn.
      scheduler::internal_reschedule ();
    }

    /**
     * @endcond
     */

    /**
     * @details
     * This destructor shall destroy the thread object; the object
     * becomes, in effect, uninitialised. An implementation may cause
     * the destructor to set the object to an invalid value.
     *
     * If the stack was dynamically allocated, it is deallocated
     * using the same allocator.
     *
     * @par POSIX compatibility
     *  No POSIX similar functionality identified.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    thread::~thread ()
    {
      instrumentation::thread::destroy (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s \n", __func__, this, name ());
#endif

      // Prevent the main thread to destroy itself while running
      // the exit cleanup code.
      if (this != &this_thread::thread ())
        {
          // Extra test to avoid the 'already gone' message.
          if (state_ != state::destroyed)
            {
              kill ();
            }
        }
      else
        {
#if defined(OS_TRACE_RTOS_THREAD)
          trace::printf ("%s() @%p %s nop, cannot commit suicide\n", __func__,
                         this, name ());
#endif
        }

      instrumentation::thread::destroy_return (this);
    }

    /**
     * @details
     * Internal, used in the implementation of synchronisation objects.
     *
     * Only a suspended (or just created) thread is added to the
     * ready list. Calling it for a thread which is running or
     * already ready has no effect, and the call is not remembered:
     * if the thread suspends afterwards, it stays suspended.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @note Can be invoked from Interrupt Service Routines.
     *
     * @warning To wake a thread reliably, use the thread event flags
     * (`flags_raise()` and `this_thread::flags_wait()`), which
     * remember the event until the thread waits for it.
     */
    void
    thread::resume (void)
    {
      instrumentation::thread::resume (this);

      using namespace os;

#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
      trace::printf ("%s() @%p %s %u\n", __func__, this, name (),
                     prio_assigned_);
#endif

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        state_ = state::ready;
        port::thread::resume (this);
        // ----- Exit critical section ----------------------------------------
      }

#else

      // Don't call this from high priority interrupts.
      assert (port::interrupts::is_priority_valid ());

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // If the thread is not already in the ready list, enqueue it.
        // In SMP, a running thread has ready_node_.next() == nullptr;
        // it must not be re-enqueued while actively executing.
        //
        // A wake-up for a running (or ready) thread is therefore not
        // remembered: the waits must test their condition and set
        // `state::suspended` in the same critical section, so that a
        // `resume()` arriving before the suspend finds the thread
        // already suspended.
        if (state_ == state::suspended || state_ == state::initializing)
          {
            if (ready_node_.next () == nullptr)
              {
                scheduler::ready_threads_list_.link (ready_node_);
                // state::ready set in above link().
              }
          }
        // ----- Exit critical section ----------------------------------------
      }

      instrumentation::thread::ready (this);

#if defined(OS_USE_SMP_SCHEDULER) && (OS_NCPU > 1)
      // Wake placement. The thread is on the shared ready list; choose which
      // CPU is told about it:
      //  1. another online CPU in its affinity that is idle: send it an IPI
      //     and leave the waking CPU alone. Timeouts all expire on the CPU
      //     that runs the clock, so without this every woken thread lands
      //     there: with that CPU idle it takes the thread at once and the
      //     other CPUs, polling only on their own tick, never find work
      //     (light periodic threads all run on one core).
      //  2. otherwise the waking CPU reschedules (preempting a lower
      //     priority thread), and if it may not run the thread at all, the
      //     first online CPU in its affinity gets an IPI.
      // The idle test is a hint, read without the scheduler lock: a CPU
      // that turned busy in between just finds the list empty or switches
      // by priority, and the thread is still picked up by the next switch.
      {
        unsigned this_cpu = port_cpu_id ();
        uint32_t aff = cpu_affinity ();
        unsigned idle_cpu = OS_NCPU;
        for (unsigned c = 0; c < OS_NCPU; ++c)
          {
            if (c != this_cpu && (aff & (1u << c)) != 0
                && scheduler::cpu_online (c)
                && scheduler::os_idle_thread_core[c] != nullptr
                && scheduler::current_thread_[c]
                       == scheduler::os_idle_thread_core[c])
              {
                idle_cpu = c;
                break;
              }
          }

        if (idle_cpu < OS_NCPU)
          {
            port_smp_ipi (idle_cpu);
          }
        else
          {
            scheduler::internal_reschedule ();
            if ((aff & (1u << this_cpu)) == 0)
              {
                for (unsigned c = 0; c < OS_NCPU; ++c)
                  {
                    if (c != this_cpu && (aff & (1u << c)) != 0
                        && scheduler::cpu_online (c))
                      {
                        port_smp_ipi (c);
                        break;
                      }
                  }
              }
          }
      }
#else
      scheduler::internal_reschedule ();
#endif

#endif

      instrumentation::thread::resume_return (this);
    }

    /**
     * @details
     * Return the higher of the assigned and of the inherited priority,
     * which is the priority used by the scheduler. Use `priority_assigned()`
     * to get the assigned priority only.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
#if defined(OS_USE_SMP_SCHEDULER)
    uint32_t
    thread::cpu_affinity (void) const
    {
      return cpu_affinity_;
    }

    void
    thread::cpu_affinity (uint32_t mask)
    {
      cpu_affinity_ = mask;
    }
#endif /* defined(OS_USE_SMP_SCHEDULER) */

    thread::priority_t
    thread::priority (void)
    {
      // trace::printf ("%s() @%p %s\n", __func__, this, name ());

      if (prio_inherited_ == priority::none)
        {
          // The common case is to have no inherited priority;
          // return the assigned one.
          return prio_assigned_;
        }
      else
        {
          // Return the maximum between inherited and assigned.
          return (prio_inherited_ >= prio_assigned_) ? prio_inherited_
                                                     : prio_assigned_;
        }
    }

    /**
     * @details
     * Return the priority set when the thread was created, or by the last
     * call to `priority (prio)`, even if the thread runs with a higher
     * priority inherited from a mutex. `priority()` returns the higher of
     * the two.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_getschedparam()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_getschedparam.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    thread::priority_t
    thread::priority_assigned (void)
    {
      return prio_assigned_;
    }

    /**
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    thread::priority_t
    thread::priority_inherited (void)
    {
      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), priority::error);

      return prio_inherited_;
    }

    /**
     * @details
     * Set the scheduling priority for the thread to the value given
     * by _prio_.
     *
     * If an implementation detects use of a thread ID after the end
     * of its lifetime, it is recommended that the function should
     * fail and report an `ESRCH` error.
     *
     * The thread may be waiting for a synchronisation object; its place
     * among the other waiting threads, and the priority inherited by the
     * owner of the mutex which it waits for, are updated.
     *
     * If the thread is ready or running, and its priority is raised, it
     * is placed after the ready threads of its new priority; if its
     * priority is lowered, it is placed before them, so a running thread
     * continues if no thread with a higher priority is ready.
     *
     * The `priority()` function shall not return an error
     * code of `EINTR`.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_setschedprio()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_setschedprio.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    thread::priority (priority_t prio)
    {
      instrumentation::thread::priority_set (this, prio);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s(%u) @%p %s\n", __func__, prio, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Check the priority, it is not in the allowed range.
      os_assert_err (prio < priority::error, EINVAL);
      os_assert_err (prio != priority::none, EINVAL);

      if (prio_assigned_ == prio)
        {
          // Optimise, if priority did not change.
          instrumentation::thread::priority_set_retval (this, result::ok);
          return result::ok;
        }

      result_t res = result::ok;

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

      prio_assigned_ = prio;

      // The port must perform a context switch.
      res = port::thread::priority (this, prio);

#else

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        priority_t prio_before = priority ();
        prio_assigned_ = prio;

        if (priority () != prio_before)
          {
            // If the thread waits for a mutex, the owner inherits the new
            // priority, and so on.
            mutex::internal_update_inherited_ (
                internal_priority_changed_ (priority () < prio_before));
          }

        // Mandatory, the priority might have been raised, the
        // task must be scheduled to run.
        // Delayed until the end of the critical section.
        // Not `this_thread::yield()`, which would place the running thread
        // after the threads of its priority.
        scheduler::internal_reschedule ();
        // ----- Exit critical section ----------------------------------------
      }

#endif

      instrumentation::thread::priority_set_retval (this, res);
      return res;
    }

    /**
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    thread::priority_to_tail (priority_t prio)
    {
      const result_t res = priority (prio);
      if (res != result::ok)
        {
          return res;
        }

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;
        interrupts::critical_section ics;

        // A ready thread is moved; a waiting one is placed at the tail when
        // it is resumed, and the running one is not in the list.
        if (state_ == state::ready && ready_node_.next () != nullptr)
          {
            ready_node_.unlink ();
            scheduler::ready_threads_list_.link (ready_node_);
          }
        // ----- Exit critical section ----------------------------------------
      }

#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

      if (this == &this_thread::thread () && !scheduler::locked ())
        {
          this_thread::yield ();
        }

      return res;
    }

    /**
     * @details
     * Set the scheduling inherited priority for the thread to the value given
     * by _prio_.
     *
     * If an implementation detects use of a thread ID after the end
     * of its lifetime, it is recommended that the function should
     * fail and report an `ESRCH` error.
     *
     * The mutexes compute the inherited priority themselves; a value set
     * by the application is replaced when one of the mutexes owned by the
     * thread is locked, unlocked, or when another thread starts or ends to
     * wait for it.
     *
     * The `priority_inherited()` function shall not return an error
     * code of `EINTR`.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    thread::priority_inherited (priority_t prio)
    {
      instrumentation::thread::priority_inherited_set (this, prio);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s(%u) @%p %s\n", __func__, prio, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Check the priority, it is not in the allowed range.
      os_assert_err (prio < priority::error, EINVAL);

      // Warning: do not check for `priority::none`, since
      // `mutex::unlock()` sets it when the list of mutexes owned
      // by a thread is empty.

      if (prio == prio_inherited_)
        {
          // Optimise, if priority did not change.
          instrumentation::thread::priority_inherited_set_retval (this,
                                                                  result::ok);
          return result::ok;
        }

      result_t res = result::ok;

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

      prio_inherited_ = prio;

      // The port must perform a context switch.
      res = port::thread::priority (this, priority ());

#else

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        // The effective priority is the maximum between the inherited and
        // the assigned priorities.
        priority_t prio_before = priority ();
        prio_inherited_ = prio;
        priority_t prio_after = priority ();

        if (prio_after != prio_before)
          {
            mutex::internal_update_inherited_ (internal_priority_changed_ ());

            // The context switch is delayed until the end of the critical
            // section.
            if (prio_after > prio_before)
              {
                // Mandatory, the thread must be scheduled to run.
                scheduler::internal_reschedule ();
              }
            else
              {
                // A thread with a higher priority, which became ready
                // meanwhile, must run now. Those with the same priority
                // wait for their turn.
                internal_reschedule_if_higher_ ();
              }
          }
        // ----- Exit critical section ----------------------------------------
      }

#endif

      instrumentation::thread::priority_inherited_set_retval (this, res);
      return res;
    }

    /**
     * @cond ignore
     */

    /**
     * @details
     * Must be called in a scheduler critical section.
     *
     * The lists are ordered by priority, so a thread which is ready, or which
     * waits for an object, must be moved. A thread may be in both lists, for
     * example when its wait ended with a timeout, but it did not run yet.
     *
     * Only a thread which is still linked in a list is moved. With several
     * cores, another one may pick the thread between a test made outside the
     * interrupts critical section and the link, and a thread which already
     * runs would be marked as ready.
     */
    thread*
    thread::internal_priority_changed_ (bool is_lowered)
    {
#if defined(OS_USE_RTOS_PORT_SCHEDULER)
      // The port orders its own lists.
      (void)is_lowered;
      // The port must perform a context switch.
      port::thread::priority (this, priority ());
#endif

      // ----- Enter critical section -----------------------------------------
      interrupts::critical_section ics;

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
      if (state_ == state::ready && ready_node_.next () != nullptr)
        {
          // Remove from initial location and reinsert according
          // to new priority. As required by POSIX for
          // `pthread_setschedprio()`, a thread whose priority was lowered
          // goes before the threads of its new priority, otherwise after
          // them.
          ready_node_.unlink ();
          if (is_lowered)
            {
              scheduler::ready_threads_list_.link_head (ready_node_);
            }
          else
            {
              scheduler::ready_threads_list_.link (ready_node_);
            }
        }
#endif

      internal::suspended_thread_node* node = waiting_node_;
      if (node == nullptr || node->unlinked ())
        {
          return nullptr;
        }

      // When all the threads of a list are being resumed, the order no
      // longer matters, and the list is not known.
      if (node->list_ != nullptr)
        {
          node->unlink ();
          node->list_->link (*node);
        }

      return (node->mutex_ != nullptr) ? node->mutex_->owner_ : nullptr;
      // ----- Exit critical section ------------------------------------------
    }

    /**
     * @details
     * Used when the priority of the running thread is lowered, or that of
     * another thread is raised; the threads with the same priority as the
     * running one wait for their turn.
     *
     * When the running thread is already suspended, it requests the
     * context switch itself.
     */
    void
    thread::internal_reschedule_if_higher_ (void)
    {
#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
      thread* crt_thread = scheduler::current_thread ();
      if (crt_thread == nullptr || crt_thread->state_ != state::running)
        {
          return;
        }

      bool is_higher;
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        is_higher = !scheduler::ready_threads_list_.empty ()
                    && (scheduler::ready_threads_list_.head ()
                            ->thread_->priority ()
                        > crt_thread->priority ());
        // ----- Exit critical section ----------------------------------------
      }

      if (is_higher)
        {
          scheduler::internal_reschedule ();
        }
#endif
    }

    /**
     * @endcond
     */

    /**
     * @details
     * Indicate to the implementation that storage for the thread
     * thread can be reclaimed when that thread terminates. If
     * thread has not terminated, `detach()` shall not cause it
     * to terminate. The behaviour is undefined if the value
     * specified by the thread argument to `detach()` does not
     * refer to a joinable thread.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_detach()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_detach.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     * The `detach()` function shall not return an error code of `EINTR`.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    thread::detach (void)
    {
      instrumentation::thread::detach (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

      result_t res = port::thread::detach (this);
      if (res != result::ok)
        {
          instrumentation::thread::detach_retval (this, res);
          return res;
        }

#else

      {
        interrupts::critical_section ics;

        if (state_ == state::destroyed)
          {
            instrumentation::thread::detach_retval (this, EINVAL);
            return EINVAL;
          }

        if (parent_ != nullptr)
          {
            child_links_.unlink ();
            scheduler::top_threads_list_.link (*this);
            parent_ = nullptr;
          }
      }

#endif

      instrumentation::thread::detach_retval (this, result::ok);
      return result::ok;
    }

    /**
     * @details
     * Suspend execution of the calling thread until the target thread
     * terminates, unless the target thread has already terminated.
     * On return from a successful `join()` call with a non-NULL
     * _exit_ptr_ argument, the value passed to `exit()` by the
     * terminating thread shall be made available in the location
     * referenced by _exit_ptr_. When a `join()` returns successfully,
     * the target thread has been terminated, and destroyed, without
     * waiting for the idle thread. The results of
     * multiple simultaneous calls to `join()` specifying the
     * same target thread are undefined. If the thread calling
     * `join()` is killed, the target thread is not affected, and can be
     * joined by another thread.
     *
     * @par POSIX compatibility
     *  Inspired by
     * [`pthread_join()`](https://pubs.opengroup.org/onlinepubs/9799919799/functions/pthread_join.html)
     *  from
     * [`<pthread.h>`](https://pubs.opengroup.org/onlinepubs/9799919799/basedefs/pthread.h.html)
     *  ([IEEE Std 1003.1-2024,
     * Issue 8](https://pubs.opengroup.org/onlinepubs/9799919799/nframe.html)).
     *
     *
     * The join() function may fail if:
     * [EDEADLK] A deadlock was detected.
     *
     * The `join()` function shall not return an error code of [EINTR].
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */

    result_t
    thread::join (void** exit_ptr)
    {
      return internal_join_ (exit_ptr, false);
    }

    /**
     * @details
     * The `join()` function waits until the thread terminates, and is not
     * ended by `interrupt()`. This one is, as the other waits are: if the
     * interrupted flag is set, before or while it waits, it returns
     * `EINTR`, without clearing the flag, and without joining the thread.
     * It was added for the POSIX layer, which needs a `pthread_join()` that
     * the cancellation of the calling thread can end.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    thread::join_interruptible (void** exit_ptr)
    {
      return internal_join_ (exit_ptr, true);
    }

    /**
     * @cond ignore
     */

    result_t
    thread::internal_join_ (void** exit_ptr, bool interruptible)
    {
      instrumentation::thread::join (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      // Fail if current thread
      assert (this != this_thread::_thread ());

      thread* crt_thread = this_thread::_thread ();

      // It is not linked in a list; if the current thread is killed, it tells
      // kill() to remove it from the target thread.
      internal::suspended_thread_node node{ *crt_thread };

      bool interrupted = false;
      for (;;)
        {
#if !defined(OS_USE_RTOS_PORT_SCHEDULER) && !defined(OS_USE_SMP_SCHEDULER)
          // Normally the idle thread destroys the terminated threads, but it
          // does not run while any other thread is busy, so destroy it here.
          // Not on SMP: every CPU has an idle thread, and a destroy here,
          // racing with the idle thread of another CPU, freed thread objects
          // still in use (rtos-apis on AArch64, mutex-stress on Cortex-M33);
          // the joiner waits, and internal_destroy_() wakes it.
          if (internal_reap_ ())
            {
              break;
            }
#endif

          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            // Test, register and suspend under one lock, the same lock under
            // which internal_exit_() sets `terminated`, internal_destroy_()
            // sets `destroyed`, and both read `joiner_`. Done in steps, an
            // exit or a destroy on another CPU could fall between them and
            // its wake-up be lost.
            if (state_ == state::destroyed)
              {
                break;
              }
#if !defined(OS_USE_RTOS_PORT_SCHEDULER) && !defined(OS_USE_SMP_SCHEDULER)
            if (state_ == state::terminated)
              {
                // It terminated after the above test; try again.
                continue;
              }
#endif
            if (interruptible && crt_thread->interrupted_)
              {
                // Registered by a previous iteration; must not be made
                // ready after this thread returns.
                if (joiner_ == crt_thread)
                  {
                    joiner_ = nullptr;
                  }
                interrupted = true;
                break;
              }
            joiner_ = crt_thread;
            node.joined_ = this;
            crt_thread->waiting_node_ = &node;

            // Remove this thread from the ready list, if there.
            port::this_thread::prepare_suspend ();

            crt_thread->state_ = state::suspended;
            // ----- Exit critical section ------------------------------------
          }

          instrumentation::thread::suspended (
              crt_thread, OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_JOIN);

          scheduler::internal_reschedule ();
        }

      if (interrupted)
        {
          instrumentation::thread::join_retval (this, EINTR);
          return EINTR;
        }

#if defined(OS_USE_SMP_SCHEDULER)
      // On SMP, the joined thread may still be running on another CPU
      // completing its final reschedule() context switch. Wait until it is
      // no longer current on any CPU before returning, so the caller can
      // safely reclaim the thread object and stack memory.
      for (;;)
        {
          bool still_running = false;
          for (unsigned c = 0; c < OS_NCPU; ++c)
            {
              if (__atomic_load_n (&scheduler::current_thread_[c],
                                   __ATOMIC_ACQUIRE) == this)
                {
                  still_running = true;
                  break;
                }
            }
          if (!still_running)
            {
              break;
            }
          this_thread::yield ();
        }
#endif

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s joined\n", __func__, this, name ());
#endif

      if (exit_ptr != nullptr)
        {
          *exit_ptr = func_result_;
        }

      instrumentation::thread::join_retval (this, result::ok);
      return result::ok;
    }

    /**
     * @endcond
     */

    /**
     * @details
     * If the interrupt flag is true, threads waiting for
     * an event are notified immediately (actually as
     * soon as the thread priority allows it to run).
     *
     * After the thread detects the interrupted condition, it
     * must clear the interrupted flag.
     *
     * If the thread is not waiting when the flag is set, the flag
     * remains pending: the next wait which would block (thread event
     * flags, clock sleeps, semaphores, mutexes, message queues, memory
     * pools, event flags) returns `EINTR` immediately, without
     * blocking. A wait which can complete without blocking (for
     * example a semaphore with a token available) still succeeds.
     * The flag stays set until cleared with `interrupt (false)`.
     * Condition variable waits and `join()` do not return `EINTR`, and a
     * pending flag does not prevent them from blocking; if the flag is set
     * while a thread waits on a condition variable, the wait ends as for a
     * spurious wakeup, with the mutex locked again.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    bool
    thread::interrupt (bool interrupt)
    {
      instrumentation::thread::interrupt (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      bool tmp = interrupted_;
      interrupted_ = interrupt;

      resume ();

      instrumentation::thread::interrupt_retval (this, tmp);
      return tmp;
    }

    /**
     * @cond ignore
     */

    /**
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     */
    void
    thread::internal_suspend_ (unsigned int cause)
    {
      using namespace os;

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // Remove this thread from the ready list, if there.
        port::this_thread::prepare_suspend ();

        state_ = state::suspended;
        // ----- Exit critical section ----------------------------------------
      }

      instrumentation::thread::suspended (this, cause);

      scheduler::internal_reschedule ();
    }

    /**
     * @details
     * Used when a wait marked the current thread `suspended` (for
     * example with `scheduler::internal_link_node()`) but then fails
     * before blocking, so the thread continues to run. Must be called
     * by the current thread, in an interrupts critical section, after
     * the waiting and timeout nodes were unlinked.
     *
     * Between the suspend and this call, a timeout (or, on SMP, a
     * `signal()` from another CPU) may already have resumed the
     * thread, linking it into the ready list; since it is running,
     * it is taken out of the list again.
     */
    void
    thread::internal_cancel_suspend_ (void)
    {
#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
      // Remove this thread from the ready list, if a resume() put it
      // there; ineffective if not linked.
      ready_node_.unlink ();
#endif

      state_ = state::running;

      instrumentation::thread::active (this);
    }

    void
    thread::internal_exit_ (void* exit_ptr)
    {
      using namespace os;

      instrumentation::thread::internal_exit (this, exit_ptr);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      assert (!interrupts::in_handler_mode ());

      // Before the mutexes are checked and released, since it may run code
      // of the application.
      internal::thread_exit_hook (*this);

      // Release the robust mutexes now, not when the thread is destroyed,
      // which may be much later; the waiting threads must not depend on the
      // idle thread.
      internal_release_mutexes_ ();

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;

          ready_node_.unlink ();

          child_links_.unlink ();
          // ----- Exit critical section --------------------------------------
        }

        // The threads created by this one continue without a parent.
        internal_orphan_children_ ();
        parent_ = nullptr;

        func_ = nullptr;
        func_args_ = nullptr;

        // There must be no more mutexes locked by this thread.
        assert (mutexes_.empty ());
        assert (acquired_mutexes_ == 0);

        func_result_ = exit_ptr;
        // ----- Exit critical section ----------------------------------------
      }

      {
        // ----- Enter critical section ---------------------------------------
        // From `terminated` on, a joiner may destroy this thread, and free
        // the object; do not let it run until the object is no longer used.
        scheduler::kernel_critical_section scs;

        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;

          // Add to a list of threads to be destroyed by the idle thread, or
          // by the thread which joins this one, whichever runs first.
          // Also set state::terminated.
          scheduler::terminated_threads_list_.link (ready_node_);

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
          internal_ready_joiner_ ();
#endif
          // ----- Exit critical section --------------------------------------
        }

        instrumentation::thread::internal_exit_return (this);
        instrumentation::thread::terminated (this);
        // ----- Exit critical section ----------------------------------------
      }

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

      port::thread::destroy_this (this);
      // Does not return if the current thread.

#else

      // At this point, since the thread state is no longer 'running',
      // the thread is no longer linked in the READY list.
      scheduler::internal_reschedule ();

#endif

      assert (true);
      while (true)
        ;

      // Definitely does not return.
    }

    void
    thread::internal_check_stack_ (void)
    {
      if (stack ().size () > 0)
        {
          if (!stack ().check_bottom_magic () || !stack ().check_top_magic ())
            {
              // #pragma clang diagnostic ignored "-Wunsafe-buffer-usage-in-libc-call"
              trace::printf ("%s() @%p %s\n", __func__, this, name ());
              assert (stack ().check_bottom_magic ());
              assert (stack ().check_top_magic ());
            }

#if defined(OS_TRACE_RTOS_THREAD)
          trace::printf (
              "%s() @%p %s stack: %u/%u bytes used\n", __func__, this, name (),
              stack ().size () - stack ().available (), stack ().size ());
#endif

          // Clear stack to avoid further checks
          stack ().clear ();
        }
    }

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)

    /**
     * @details
     * Remove the thread from the list of terminated threads, and release its
     * resources. The value passed to `exit()` is preserved.
     *
     * As in `kill()`, the thread is claimed and destroyed as one step for
     * the scheduler, so another thread cannot find it in between. If it did
     * not terminate yet, or if the idle thread already claimed it, nothing
     * is done.
     *
     * @return `true` if the thread was destroyed by this call.
     */
    bool
    thread::internal_reap_ (void)
    {
      // ----- Enter critical section -----------------------------------------
      scheduler::kernel_critical_section scs;

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (state_ != state::terminated)
          {
            return false;
          }
#if defined(OS_USE_SMP_SCHEDULER)
        // A thread sets `terminated` in internal_exit_() and only then
        // switches away, so on SMP it may still be running on another CPU;
        // destroying it now would free the stack that CPU executes on.
        // Reap it only once no CPU has it current and its context has been
        // saved, as the idle thread does; otherwise join() tries again.
        if (__atomic_load_n (&context_.port_.stack_ptr, __ATOMIC_ACQUIRE)
            == nullptr)
          {
            return false;
          }
        for (unsigned c = 0; c < OS_NCPU; ++c)
          {
            if (__atomic_load_n (&scheduler::current_thread_[c],
                                 __ATOMIC_ACQUIRE)
                == this)
              {
                return false;
              }
          }
#endif /* defined(OS_USE_SMP_SCHEDULER) */
        state_ = state::destroying;

        // Remove the thread from the funeral list.
        ready_node_.unlink ();
        // ----- Exit critical section ----------------------------------------
      }

      // Before the context and the stack are destroyed, see `kill()`.
      internal::thread_destroy_hook (*this);

#if defined(OS_HAS_PORT_CONTEXT_DESTROY)
      port::context::destroy (&context_);
#endif

      internal_destroy_ ();

      return true;
      // ----- Exit critical section ------------------------------------------
    }

#endif // !defined(OS_USE_RTOS_PORT_SCHEDULER)

    /**
     * @details
     * If a thread is suspended in `join()`, waiting for this thread, link it
     * in the ready list. The caller must request the context switch.
     *
     * Must be called in an interrupts critical section.
     */
    void
    thread::internal_ready_joiner_ (void)
    {
      thread* joiner = joiner_;
      if (joiner != nullptr && joiner->state_ == state::suspended
          && joiner->ready_node_.next () == nullptr)
        {
          scheduler::ready_threads_list_.link (joiner->ready_node_);
          // state::ready set in above link().
        }
    }

    /**
     * @details
     * POSIX threads have no parent, and may end in any order, so a thread
     * that ends does not wait for the threads that it created. They are
     * moved to the list of the top level threads, as `detach()` does, since
     * the object of this thread, which holds their list, may be destroyed
     * before them.
     */
    void
    thread::internal_orphan_children_ (void)
    {
      // ----- Enter critical section -----------------------------------------
      interrupts::critical_section ics;

      while (!children_.empty ())
        {
          thread* child = children_.unlink_head ();
          child->parent_ = nullptr;
          scheduler::top_threads_list_.link (*child);
        }
      // ----- Exit critical section ------------------------------------------
    }

    /**
     * @details
     * Each robust mutex is unlocked, and its next owner is told, with
     * `EOWNERDEAD`, that the state protected by the mutex may be
     * inconsistent. The stalled mutexes remain locked, without an owner.
     */
    void
    thread::internal_release_mutexes_ (void)
    {
      // ----- Enter critical section -----------------------------------------
      scheduler::kernel_critical_section scs;

      mutexes_list& mx_list = reinterpret_cast<mutexes_list&> (mutexes_);
      while (not mx_list.empty ())
        {
          mx_list.unlink_head ()->internal_release_dead_owner_ (this);
        }
      // ----- Exit critical section ------------------------------------------
    }

#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wsuggest-final-methods"
#endif
    // Called from kill() and from idle thread.
    void
    thread::internal_destroy_ (void)
    {
#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      internal_check_stack_ ();

      if (allocated_stack_address_ != nullptr)
        {
          typedef
              typename std::allocator_traits<allocator_type>::pointer pointer;

#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#pragma GCC diagnostic ignored "-Wcast-align"
#endif
          static_cast<allocator_type*> (const_cast<void*> (allocator_))
              ->deallocate (
                  reinterpret_cast<pointer> (allocated_stack_address_),
                  allocated_stack_size_elements_);
#pragma GCC diagnostic pop

          allocated_stack_address_ = nullptr;
        }

      // Ineffective if the thread ended itself.
      internal_release_mutexes_ ();

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // From `destroyed` on, a joiner may return from join() and free
        // this object, so `joiner_` is read under the same lock that
        // sets it, and the joiner is made ready here, where it cannot
        // yet have gone -- resume() would do it after the lock.
        state_ = state::destroyed;

        internal_ready_joiner_ ();
        // ----- Exit critical section ----------------------------------------
      }

      scheduler::internal_reschedule ();
    }
#pragma GCC diagnostic pop

    /**
     * @endcond
     */

    /**
     * @details
     * Terminate the thread immediately, whatever it is doing, without
     * calling the destructors of the C++ objects of its stack, and
     * release the mutexes that it owns.
     *
     * @par POSIX compatibility
     *  Extension to standard, no POSIX similar functionality identified.
     *  <br>`pthread_kill()` sends a signal to a thread, and does not end
     *  it unless the action of the signal is to terminate the process;
     *  `pthread_cancel()` requests the termination, which is deferred
     *  to the next cancellation point, and calls the cleanup handlers.
     *
     * @note The thread is destroyed on the spot, by the caller. If the
     *  thread already terminated itself and the idle thread has
     *  started to destroy it, `kill()` waits until the destruction is
     *  complete (on one CPU this cannot happen, since idle destroys a
     *  thread under the scheduler lock).
     *
     * @note If the thread waits for an object, or was just resumed by it
     *  and did not use it yet, the object must still exist; this includes
     *  the thread which it joins. A wake-up received by the thread is passed
     *  to another waiting thread, if any.
     *
     * @note The C++ objects on the stack of the thread are not destructed. To
     *  end a thread in an orderly way, ask it to return, for example with a
     *  flag, or with `interrupt()`, then call `join()`.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    result_t
    thread::kill (void)
    {
      instrumentation::thread::kill (this);

#if defined(OS_TRACE_RTOS_THREAD)
      trace::printf ("%s() @%p %s\n", __func__, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      {
        // ----- Enter critical section ---------------------------------------
        scheduler::kernel_critical_section scs;

#if defined(OS_USE_SMP_SCHEDULER)
        // On SMP the thread may be running on another CPU -- typically
        // still inside its own internal_exit_(), right after the event that
        // let this caller go on -- or be terminated and already taken off
        // the funeral list by an idle reaper, which destroys it outside the
        // lock. Destroying it here in either case frees the stack another
        // CPU runs on, or destroys it twice. So wait, with the lock
        // released, until it is off every CPU and unclaimed; from then on
        // the lock held keeps it so.
        for (;;)
          {
            if (__atomic_load_n (&state_, __ATOMIC_ACQUIRE) == state::destroyed)
              {
                break;
              }

            bool busy = (__atomic_load_n (&context_.port_.stack_ptr,
                                          __ATOMIC_ACQUIRE)
                         == nullptr);
            unsigned busy_cpu = OS_NCPU;
            for (unsigned c = 0; c < OS_NCPU; ++c)
              {
                if (__atomic_load_n (&scheduler::current_thread_[c],
                                     __ATOMIC_ACQUIRE)
                    == this)
                  {
                    busy = true;
                    busy_cpu = c;
                    break;
                  }
              }

            thread::state_t st = __atomic_load_n (&state_, __ATOMIC_ACQUIRE);
            if (st == state::destroying)
              {
                busy = true;
              }
            else if (st == state::terminated && ready_node_.unlinked ())
              {
                // Idle reaper claimed it and will destroy it.
                busy = true;
              }

            if (!busy)
              {
                break;
              }

            // Actively trigger reschedule IPI if running on another core
            if (busy_cpu < OS_NCPU && busy_cpu != port_cpu_id ())
              {
                // A thread still running there would stay running after the
                // IPI: that CPU's switch re-links a running thread to the
                // ready list and picks it again. Mark it suspended (the lock
                // held means it is in no kernel call now), so the switch
                // leaves it off the list and runs another.
                {
                  interrupts::critical_section ics;
                  if (state_ == state::running)
                    {
                      state_ = state::suspended;
                    }
                }
                port_smp_ipi (busy_cpu);
              }

            {
              // ----- Enter uncritical section -------------------------------
              scheduler::kernel_uncritical_section sucs;

              this_thread::yield ();
              // ----- Exit uncritical section --------------------------------
            }
          }
#endif /* defined(OS_USE_SMP_SCHEDULER) */

        if (state_ == state::destroyed)
          {
#if defined(OS_TRACE_RTOS_THREAD)
            trace::printf ("%s() @%p %s already gone\n", __func__, this,
                           name ());
#endif
            instrumentation::thread::kill_retval (this, result::ok);
            return result::ok; // Already exited itself
          }

        bool we_claimed = false;
        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;

          if (state_ != state::destroying && state_ != state::destroyed)
            {
              we_claimed = true;
              state_ = state::destroying;

              // Remove thread from the funeral list and kill it here.
              ready_node_.unlink ();

              // If the thread is waiting on an event, remove it from the list.
              for (auto* node = waiting_node_; node != nullptr;
                   node = node->outer_)
                {
                  if (!node->unlinked ())
                    {
                      node->unlink ();
                      // Not resumed, so it does not have to be replaced.
                      node->list_ = nullptr;
                    }

                  // If the thread waits in join(), the other one must not
                  // resume it when it ends, since it may no longer exist.
                  if (node->joined_ != nullptr
                      && node->joined_->joiner_ == this)
                    {
                      node->joined_->joiner_ = nullptr;
                    }
                }

              // If the thread is waiting on a timeout, remove it from the
              // list.
              if (clock_node_ != nullptr)
                {
                  clock_node_->unlink ();
                }

              child_links_.unlink ();
            }
          // ----- Exit critical section --------------------------------------
        }

        if (!we_claimed)
          {
            // The idle reaper already claimed this thread for destruction.
            // Wait with lock released until it is completely destroyed.
            //
            // On one CPU this is not reachable, since idle claims and
            // destroys the thread under the scheduler lock; on SMP, the
            // idle thread of another CPU may be destroying it. Sleep
            // rather than yield(): yield() never gives the CPU to lower
            // priority threads, such as this CPU's idle, so it could
            // wait forever.
            while (state_ != state::destroyed)
              {
                scheduler::kernel_uncritical_section sucs;
                sysclock.sleep_for (1);
              }
            instrumentation::thread::kill_retval (this, result::ok);
            return result::ok;
          }

        // If the thread was resumed by an object which resumes a single thread
        // (for example by a mutex unlock()), and did not use it yet, resume
        // another one, otherwise the others may wait for ever. When it did,
        // this is only a spurious wake-up. The nodes are on the stack of the
        // thread, which still exists.
        //
        // If a token, a block, or a message was given to it (by a semaphore
        // post(), a memory pool free(), or a message queue send()), return
        // it, so that it goes to another thread, or back to the object.
        for (auto* node = waiting_node_; node != nullptr; node = node->outer_)
          {
            if (node->is_granted_)
              {
                if (node->release_ != nullptr)
                  {
                    node->release_ (*node);
                  }
              }
            else if (node->list_ != nullptr)
              {
                node->list_->resume_one ();
              }

            if (node->mutex_ != nullptr)
              {
                // The owner no longer inherits the priority of this thread.
                mutex::internal_update_inherited_ (node->mutex_->owner_);
              }
          }
        waiting_node_ = nullptr;

        // The threads created by this one continue without a parent.
        internal_orphan_children_ ();
        parent_ = nullptr;

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

        port::thread::destroy_other (this);

#endif

        func_result_ = nullptr;

        func_ = nullptr;
        func_args_ = nullptr;

        // The hook may use objects which are on the stack of the thread, so
        // it must run while the stack is intact: `port::context::destroy()`
        // may write to it (on the synthetic POSIX port, the host thread
        // ends on it), and `internal_destroy_()` may deallocate it.
        internal::thread_destroy_hook (*this);

#if defined(OS_HAS_PORT_CONTEXT_DESTROY)
        port::context::destroy (&context_);
#endif

        internal_destroy_ ();

        // There must be no mutexes locked by this thread.
        // Must have been cleaned before.
        assert (mutexes_.empty ());
        assert (acquired_mutexes_ == 0);

        // ----- Exit critical section ----------------------------------------
      }

      instrumentation::thread::kill_retval (this, result::ok);
      return result::ok;
    }

    /**
     * @details
     * Set more bits in the thread current event flags mask.
     * Use OR at bit-mask level.
     * Wake-up the thread to evaluate the event flags.
     *
     * The mask must not be zero. A zero mask is a programming error:
     * when `NDEBUG` is not defined it triggers an assertion; when
     * `NDEBUG` is defined, the flags are not changed and the function
     * returns `EINVAL`.
     *
     * If `oflags` is not `nullptr`, the value of the flags before
     * raising is stored there.
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    result_t
    thread::flags_raise (flags::mask_t mask, flags::mask_t* oflags)
    {
      instrumentation::thread::flags_raise (this, mask);

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X) @%p %s <0x%X\n", __func__, mask, this, name (),
                     event_flags_.mask ());
#endif

      result_t res = event_flags_.raise (mask, oflags);

      this->resume ();

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X) @%p %s >0x%X\n", __func__, mask, this, name (),
                     event_flags_.mask ());
#endif

      instrumentation::thread::flags_raise_retval (this, res);

      return res;
    }

#if defined(OS_INCLUDE_RTOS_THREAD_PUBLIC_FLAGS_CLEAR)

    /**
     * @details
     * Clear bits in the thread event flags mask.
     *
     * The mask must not be zero. A zero mask is a programming error:
     * when `NDEBUG` is not defined it triggers an assertion; when
     * `NDEBUG` is defined, the flags are not changed and the function
     * returns `EINVAL`.
     *
     * If `oflags` is not `nullptr`, the value of the flags before
     * clearing is stored there.
     *
     * @note Can be invoked from Interrupt Service Routines.
     */
    result_t
    thread::flags_clear (flags::mask_t mask, flags::mask_t* oflags)
    {
      instrumentation::thread::flags_clear (this, mask);

      result_t res = internal_flags_clear_ (mask, oflags);

      instrumentation::thread::flags_clear_retval (this, res);
      return res;
    }

#endif

    /**
     * @cond ignore
     */

    result_t
    thread::internal_flags_wait_ (flags::mask_t mask, flags::mask_t* oflags,
                                  flags::mode_t mode)
    {
      instrumentation::thread::flags_wait (this, mask, mode);

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X,%u) @%p %s <0x%X\n", __func__, mask, mode, this,
                     name (), event_flags_.mask ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (event_flags_.check_raised (mask, oflags, mode))
          {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
            trace::printf ("%s(0x%X,%u) @%p %s >0x%X\n", __func__, mask, mode,
                           this, name (), event_flags_.mask ());
#endif
            instrumentation::thread::flags_wait_retval (this, result::ok);
            return result::ok;
          }
        // ----- Exit critical section ----------------------------------------
      }

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      clock::timestamp_t begin_timestamp = clock_->now ();
#endif
      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            if (event_flags_.check_raised (mask, oflags, mode))
              {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
                clock::duration_t slept_ticks
                    = static_cast<clock::duration_t> (clock_->now ()
                                                      - begin_timestamp);
                trace::printf ("%s(0x%X,%u) in %d @%p %s >0x%X\n", __func__,
                               mask, mode, slept_ticks, this, name (),
                               event_flags_.mask ());
#endif
                instrumentation::thread::flags_wait_retval (this, result::ok);
                return result::ok;
              }

            // A pending interrupt() ends the wait before blocking, since
            // an interrupt() which arrived while this thread was not yet
            // suspended could not wake it.
            if (interrupted ())
              {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
                trace::printf ("%s(0x%X,%u) EINTR @%p %s\n", __func__, mask,
                               mode, this, name ());
#endif
                instrumentation::thread::flags_wait_retval (this, EINTR);
                return EINTR;
              }

            // Check and suspend under the same lock. `resume()` does
            // not remember a wake-up for a running thread, so if the
            // state were set in a separate critical section, a
            // `flags_raise()` from an interrupt (or from another CPU)
            // arriving between the two would be lost and the thread
            // would sleep with the flags raised.

            // Remove this thread from the ready list, if there.
            port::this_thread::prepare_suspend ();

            state_ = state::suspended;
            // ----- Exit critical section ------------------------------------
          }

          instrumentation::thread::suspended (
              this, OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_THREAD_FLAGS);

          scheduler::internal_reschedule ();

          if (interrupted ())
            {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
              trace::printf ("%s(0x%X,%u) EINTR @%p %s\n", __func__, mask,
                             mode, this, name ());
#endif
              instrumentation::thread::flags_wait_retval (this, EINTR);
              return EINTR;
            }
        }

      /* NOTREACHED */
      // instrumentation::thread::flags_wait_retval (this, ENOTRECOVERABLE);
      return ENOTRECOVERABLE;
    }

    result_t
    thread::internal_flags_try_wait_ (flags::mask_t mask,
                                      flags::mask_t* oflags,
                                      flags::mode_t mode)
    {
      instrumentation::thread::flags_try_wait (this, mask, mode);

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X,%u) @%p %s <0x%X\n", __func__, mask, mode, this,
                     name (), event_flags_.mask ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (event_flags_.check_raised (mask, oflags, mode))
          {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
            trace::printf ("%s(0x%X,%u) @%p %s >0x%X\n", __func__, mask, mode,
                           this, name (), event_flags_.mask ());
#endif
            instrumentation::thread::flags_try_wait_retval (this, result::ok);
            return result::ok;
          }
        else
          {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
            trace::printf ("%s(0x%X,%u) EWOULDBLOCK @%p %s \n", __func__, mask,
                           mode, this, name ());
#endif
            instrumentation::thread::flags_try_wait_retval (this, EWOULDBLOCK);
            return EWOULDBLOCK;
          }
        // ----- Exit critical section ----------------------------------------
      }
    }

    result_t
    thread::internal_flags_timed_wait_ (flags::mask_t mask,
                                        clock::duration_t timeout,
                                        flags::mask_t* oflags,
                                        flags::mode_t mode)
    {
      instrumentation::thread::flags_timed_wait (this, mask, timeout, mode);

      result_t res = internal_flags_wait_ (
          mask, *clock_, clock_->steady_now () + timeout, false, oflags, mode);
      instrumentation::thread::flags_timed_wait_retval (this, res);
      return res;
    }

    /**
     * @details
     * The deadline is compared with `now()` of the clock of the thread.
     * It is the same as `internal_flags_wait_until_ (…, clock)`, with that
     * clock.
     */
    result_t
    thread::internal_flags_wait_until_ (flags::mask_t mask,
                                        clock::timestamp_t timestamp,
                                        flags::mask_t* oflags,
                                        flags::mode_t mode)
    {
      return internal_flags_wait_ (mask, *clock_, timestamp, true, oflags,
                                   mode);
    }

    /**
     * @details
     * The common part of the waits for thread flags with a timeout: the
     * relative ones, compared with `steady_now()`, and the absolute ones,
     * compared with `now()`. A deadline which already passed fails with
     * `ETIMEDOUT` without waiting; the function never fails with a timeout
     * if the flags are already raised.
     */
    result_t
    thread::internal_flags_wait_ (flags::mask_t mask, clock& clk,
                                  clock::timestamp_t timestamp,
                                  bool is_absolute, flags::mask_t* oflags,
                                  flags::mode_t mode)
    {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X,%u,%u) @%p %s <0x%X\n", __func__, mask,
                     static_cast<unsigned int> (timeout_timestamp), mode, this,
                     name (), event_flags_.mask ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), EPERM);
      // Don't call this from critical regions.
      os_assert_err (!scheduler::locked (), EPERM);

      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        if (event_flags_.check_raised (mask, oflags, mode))
          {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
            trace::printf ("%s(0x%X,%u,%u) @%p %s >0x%X\n", __func__, mask,
                           static_cast<unsigned int> (timeout_timestamp), mode,
                           this, name (), event_flags_.mask ());
#endif
            return result::ok;
          }
        // ----- Exit critical section ----------------------------------------
      }

      internal::clock_timestamps_list& clock_list
          = is_absolute ? clk.internal_absolute_list () : clk.steady_list ();
      clock::timestamp_t timeout_timestamp = timestamp;

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      clock::timestamp_t begin_timestamp = clk.steady_now ();
#endif

      // Prepare a timeout node pointing to the current thread.
      internal::timeout_thread_node timeout_node{ timeout_timestamp, *this };

      // The deadline passed while the thread waited.
      // A deadline already passed fails without waiting, as POSIX
      // requires; a relative timeout waits at least until the next tick.
      bool is_expired = is_absolute && (clk.now () >= timestamp);

      for (;;)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            if (event_flags_.check_raised (mask, oflags, mode))
              {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
                clock::duration_t slept_ticks
                    = static_cast<clock::duration_t> (clk.steady_now ()
                                                      - begin_timestamp);
#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif
                trace::printf ("%s(0x%X,%u,%u) in %u @%p %s >0x%X\n", __func__,
                               mask,
                               static_cast<unsigned int> (timeout_timestamp),
                               mode, static_cast<unsigned int> (slept_ticks),
                               this, name (), event_flags_.mask ());
#pragma GCC diagnostic pop
#endif
                return result::ok;
              }

            // A pending interrupt() ends the wait before blocking.
            if (interrupted ())
              {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
                trace::printf ("%s(0x%X,%u,%u) EINTR @%p %s\n", __func__, mask,
                               static_cast<unsigned int> (timeout_timestamp),
                               mode, this, name ());
#endif
                return EINTR;
              }

            // Tried after the deadline, and the flags are still not raised.
            if (is_expired)
              {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
                trace::printf ("%s(0x%X,%u,%u) ETIMEDOUT @%p %s\n", __func__,
                               mask,
                               static_cast<unsigned int> (timeout_timestamp),
                               mode, this, name ());
#endif
                return ETIMEDOUT;
              }

            // Remove this thread from the ready list, if there.
            port::this_thread::prepare_suspend ();

            // Add this thread to the clock timeout list.
            clock_list.link (timeout_node);
            timeout_node.thread.clock_node_ = &timeout_node;

            state_ = state::suspended;
            // ----- Exit critical section ------------------------------------
          }

          instrumentation::thread::suspended (
              this, OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_THREAD_FLAGS);

          scheduler::internal_reschedule ();

          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            // Remove the thread from the clock timeout list,
            // if not already removed by the timer.
            timeout_node.thread.clock_node_ = nullptr;
            timeout_node.unlink ();
            // ----- Exit critical section ------------------------------------
          }

          if (interrupted ())
            {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
              trace::printf ("%s(0x%X,%u,%u) EINTR @%p %s\n", __func__, mask,
                             static_cast<unsigned int> (timeout_timestamp),
                             mode, this, name ());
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

    /**
     * @details
     * Select the requested bits from the thread current flags mask
     * and return them. If requested, clear the selected bits in the
     * thread flags mask.
     *
     * If the mask is zero, return the full thread flags mask,
     * without any masking or subsequent clearing.
     *
     * @warning Cannot be invoked from Interrupt Service Routines.
     */
    flags::mask_t
    thread::internal_flags_get_ (flags::mask_t mask, flags::mode_t mode)
    {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X) @%p %s\n", __func__, mask, this, name ());
#endif

      // Don't call this from interrupt handlers.
      os_assert_err (!interrupts::in_handler_mode (), flags::all);

      flags::mask_t ret = event_flags_.get (mask, mode);

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X)=0x%X @%p %s\n", __func__, mask,
                     event_flags_.mask (), this, name ());
#endif
      // Return the selected bits.
      return ret;
    }

    /**
     * @note Can be invoked from Interrupt Service Routines; the callers
     * that cannot (`this_thread::flags_clear()`) check it themselves.
     */
    result_t
    thread::internal_flags_clear_ (flags::mask_t mask, flags::mask_t* oflags)
    {
#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X) @%p %s <0x%X\n", __func__, mask, this, name (),
                     event_flags_.mask ());
#endif

      result_t res = event_flags_.clear (mask, oflags);

#if defined(OS_TRACE_RTOS_THREAD_FLAGS)
      trace::printf ("%s(0x%X) @%p %s >0x%X\n", __func__, mask, this, name (),
                     event_flags_.mask ());
#endif
      return res;
    }

    /**
     * @endcond
     */

    // ------------------------------------------------------------------------
    /**
     * @details
     * The os::rtos::this_thread namespace groups functions related to
     * the current thread.
     */
    namespace this_thread
    {

      /**
       * @cond ignore
       */

      rtos::thread*
      _thread (void)
      {
        return scheduler::current_thread ();
      }

      /**
       * @endcond
       */

      /**
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      rtos::thread&
      thread (void)
      {
        // Don't call this from interrupt handlers.
        os_assert_throw (!interrupts::in_handler_mode (), EPERM);

        rtos::thread* th;

        th = _thread ();

        // Could not get the current thread.
        assert (th != nullptr);
        return (*th);
      }

      /**
       * @details
       * Pass control to next thread that is in \b READY state.
       *
       * The running thread is placed after the other ready threads of its
       * priority, so they run before it; if there are none, it continues.
       * The threads with a lower priority do not run.
       *
       * This is the only way, besides waiting, for a thread to give the
       * processor to the threads of its priority before its time slice
       * expires: a thread which wakes up another one with the same
       * priority (for example with `semaphore::post()`) continues, as
       * required by POSIX.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      void
      yield (void)
      {
        instrumentation::thread::yield (_thread ());

        // Don't call this from interrupt handlers.
        os_assert_throw (!interrupts::in_handler_mode (), EPERM);

        if (!scheduler::started ())
          {
#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
            trace::printf ("%s() nop %s \n", __func__, _thread ()->name ());
#endif
            return;
          }

#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
        trace::printf ("%s() from %s\n", __func__, _thread ()->name ());
#endif

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

        port::this_thread::yield ();

#else

        // An earlier `head() != tail()` test here failed on the native
        // port: the running thread is not in the ready list, so with
        // exactly one ready thread the test is false and the yield is
        // lost. `!empty()` would be the correct test, but yield() is
        // not a hot path, so it reschedules unconditionally.
        {
          // The running thread goes after the other threads of its
          // priority; without the request it would continue first.
          scheduler::internal_request_rotation ();
          scheduler::internal_reschedule ();
        }

#endif

#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
        trace::printf ("%s() to %s\n", __func__, _thread ()->name ());
#endif
      }

      /**
       * @details
       * Remove the current running thread from the ready list and pass
       * control to the next ready thread. The
       * thread will not be automatically rescheduled, it requires
       * some other tread or interrupt service routine to add it
       * back to the READY state (via `thread::resume()`).
       *
       * This is different from `yield()` which automatically
       * reschedules the current thread before passing control to
       * the next thread (which might be the same if no other
       * threads with at least the same priority are ready).
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       *
       * @warning A `thread::resume()` called before `suspend()` (for
       * example from an interrupt, while the thread is still running)
       * is not remembered, and the thread remains suspended until the
       * next `resume()`. When the event may occur before the wait, use
       * the thread event flags (`flags_raise()` and
       * `this_thread::flags_wait()`) instead.
       */
      // NOTE: NOT 'inline'. It is declared non-inline in os-thread.h, and its
      // body lives only here (not in a header), so other TUs (e.g. the C API
      // wrapper os_this_thread_suspend) that odr-use it need an out-of-line
      // definition. Marking it 'inline' meant no TU emitted one -> undefined
      // reference unless the caller happened to be pruned by --gc-sections.
      void
      suspend (void)
      {
        os::instrumentation::thread::suspend (_thread ());

        this_thread::thread ().internal_suspend_ (
            OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_USER);
      }

      /**
       * @details
       * Clear bits in the current thread event flags mask.
       *
       * The mask must not be zero. A zero mask is a programming error:
       * when `NDEBUG` is not defined it triggers an assertion; when
       * `NDEBUG` is defined, the flags are not changed and the function
       * returns `EINVAL`.
       *
       * If `oflags` is not `nullptr`, the value of the flags before
       * clearing is stored there.
       *
       * @warning Cannot be invoked from Interrupt Service Routines;
       * the check is done by `this_thread::thread()`: when `NDEBUG` is
       * not defined an assertion fails, and when `NDEBUG` is defined a
       * `std::system_error` with `EPERM` is thrown (or `abort()` is
       * called if exceptions are disabled).
       */
      result_t
      flags_clear (flags::mask_t mask, flags::mask_t* oflags)
      {
        instrumentation::thread::flags_clear (_thread (), mask);

        result_t res
            = this_thread::thread ().internal_flags_clear_ (mask, oflags);

        instrumentation::thread::flags_clear_retval (_thread (), res);
        return res;
      }

    } /* namespace this_thread */

    // ========================================================================

    namespace internal
    {
      void __attribute__ ((weak))
      thread_exit_hook (thread& th __attribute__ ((unused)))
      {
      }

      void __attribute__ ((weak))
      thread_destroy_hook (thread& th __attribute__ ((unused)))
      {
      }
    } /* namespace internal */

    // ------------------------------------------------------------------------
  } /* namespace rtos */
} /* namespace os */

// ----------------------------------------------------------------------------
