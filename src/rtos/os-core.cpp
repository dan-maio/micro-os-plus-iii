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

#if defined(OS_IS_CROSS_BUILD)
#include <cerrno>
#include <cstdlib>
#include <new>
#if __has_include(<sys/lock.h>)
#include <sys/lock.h>
#endif
#endif // defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif

// ----------------------------------------------------------------------------

#if defined(OS_USE_SMP_SCHEDULER)
// Provided by the SMP port (e.g. Cortex-A7); returns the current core index.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wredundant-decls"
extern "C" unsigned port_cpu_id(void);
#pragma GCC diagnostic pop
#endif /* defined(OS_USE_SMP_SCHEDULER) */

namespace
{
#if defined(OS_HAS_INTERRUPTS_STACK)
  // Object used to manage the interrupts stack.
  class os::rtos::thread::stack interrupts_stack;
#endif /* defined(OS_HAS_INTERRUPTS_STACK) */
} // namespace

extern "C" bool __attribute__ ((weak))
os_rtos_thread_switch_out_hook (os::rtos::thread*, void*, bool magic_ok)
{
  return magic_ok;
}

extern "C" void __attribute__ ((weak))
os_rtos_thread_switch_in_hook (os::rtos::thread*)
{
}

namespace os
{
  /**
   * @details
   * The `os::rtos` namespace groups all RTOS specific declarations,
   * either directly or via nested namespaces.
   */
  namespace rtos
  {

    /**
     * @details
     * The `os::rtos::scheduler` namespace groups scheduler types
     * and functions.
     */
    namespace scheduler
    {
      /**
       * @cond ignore
       */

      /**
       * @details
       * No further changes allowed, the scheduler cannot be stopped,
       * in can be only locked.
       */
      bool is_started_ = false;

      /**
       * @details
       * Set when a context switch is requested, and cleared by the port
       * when the switch is done. If the scheduler is locked, the switch is
       * done when it is unlocked.
       */
#if defined(OS_USE_SMP_SCHEDULER)
      // One for each core: a request concerns the core which makes it.
      bool internal_is_reschedule_pending_[OS_NCPU] = {};
#else
      bool internal_is_reschedule_pending_ = false;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

#if 0
      /**
       * @details
       * Modified by `lock()`/`unlock()` and restored to the previous value
       * by `locked(state_t)`.
       */
      state_t lock_state_ = state::init;
#endif

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
      /**
       * @details
       * This special list is set to empty during BSS initialisation,
       * since it must be available to register the very first statically
       * allocated thread.
       */
      // top_threads_list top_threads_list_;
      thread::threads_list top_threads_list_;

#pragma GCC diagnostic pop

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)

      bool is_preemptive_ = false;

      /**
       * @details
       * Set by `this_thread::yield()`, and by the clock tick in the
       * preemptive mode, when the time slice of the running thread
       * expired; read and cleared by `internal_switch_threads()`.
       * When set, the running thread is placed after the other ready
       * threads of its priority, otherwise before them.
       */
#if defined(OS_USE_SMP_SCHEDULER)
      bool internal_is_rotation_requested_[OS_NCPU] = {};
#else
      bool internal_is_rotation_requested_ = false;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

      namespace
      {
        /**
         * @details
         * The thread which was running at the beginning of the current
         * tick period. The pointer is only compared, never used to access
         * the thread, so it may refer to a thread which no longer exists.
         */
        thread* time_slice_thread_ = nullptr;

        /**
         * @details
         * Set when the tick requests the rotation, so that the thread
         * which is selected at the beginning of the tick period is
         * recorded.
         */
        bool is_time_slice_rotation_ = false;
      } // namespace

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wpadded"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wpadded"
#endif
      // A small kludge to provide a temporary errno before
      // the first real thread is created.
      typedef struct
      {
        void* vtbl;
        void* name_;
        // errno is the first thread member, so right after the name.
        int errno_;
      } tiny_thread_t;
#pragma GCC diagnostic pop

      // Ensure the tiny thread is large enough to have the errno
      // member in the same location.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#endif
      static_assert (offsetof (tiny_thread_t, errno_)
                         == offsetof (thread, errno_),
                     "adjust tiny_thread_t members");
#pragma GCC diagnostic pop

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wmissing-variable-declarations"
#endif
      tiny_thread_t tiny_thread;
#pragma GCC diagnostic pop

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-align"
#if defined(OS_USE_SMP_SCHEDULER)
      // One running thread per CPU, indexed by port_cpu_id().
      thread* volatile current_thread_[OS_NCPU]
          = {reinterpret_cast<thread*> (&tiny_thread)};
#else
      thread* volatile current_thread_
          = reinterpret_cast<thread*> (&tiny_thread);
#endif /* defined(OS_USE_SMP_SCHEDULER) */
#pragma GCC diagnostic pop

#if defined(OS_USE_SMP_SCHEDULER)
      // One idle thread per CPU (secondary cores register theirs at boot).
      thread* os_idle_thread_core[OS_NCPU] = {nullptr};

      // CPUs that take part in thread scheduling (cpu_online()); an offline
      // CPU runs only its idle thread. All start online.
      volatile uint32_t cpu_online_mask_ = 0xFFFFFFFFu;

      void
      cpu_online (unsigned cpu, bool online)
      {
        if (cpu >= OS_NCPU)
          {
            return;
          }
        interrupts::critical_section ics;
        if (online)
          {
            cpu_online_mask_ = cpu_online_mask_ | (1u << cpu);
          }
        else
          {
            cpu_online_mask_ = cpu_online_mask_ & ~(1u << cpu);
          }
      }

      bool
      cpu_online (unsigned cpu)
      {
        return (cpu < OS_NCPU) && ((cpu_online_mask_ & (1u << cpu)) != 0);
      }
#endif /* defined(OS_USE_SMP_SCHEDULER) */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
      internal::ready_threads_list ready_threads_list_;
#pragma GCC diagnostic pop
#endif

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif
      internal::terminated_threads_list terminated_threads_list_;
#pragma GCC diagnostic pop

      /**
       * @endcond
       */

      /**
       * @details
       * Initialise all RTOS internal objects and be ready to run.
       *
       * Must be called only once, usually in main().
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      result_t
      initialize (void)
      {
#if defined(OS_TRACE_RTOS_SCHEDULER)
        trace::printf ("scheduler::%s() \n", __func__);
#endif

        // Don't call this from interrupt handlers.
        os_assert_err (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

        return port::scheduler::initialize ();

#else

        port::scheduler::initialize ();

        return result::ok;
#endif
      }

      /**
       * @details
       * The scheduler cannot be stopped, it will run forever, but
       * thread switching can be locked/unlocked.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      [[noreturn]] void
      start (void)
      {
        trace::printf ("scheduler::%s() \n", __func__);

        // Don't call this from interrupt handlers.
        os_assert_throw (!interrupts::in_handler_mode (), EPERM);

        sysclock.start ();
        hrclock.start ();

        rtclock.start ();

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES)

        scheduler::statistics::context_switches_ = 0;

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) */

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)

        scheduler::statistics::cpu_cycles_ = 0;
#if defined(OS_USE_SMP_SCHEDULER)
        {
          const clock::timestamp_t now = hrclock.now ();
          for (unsigned c = 0; c < OS_NCPU; ++c)
            {
              scheduler::statistics::switch_timestamp_[c] = now;
            }
        }
#else
        scheduler::statistics::switch_timestamp_ = hrclock.now ();
#endif /* defined(OS_USE_SMP_SCHEDULER) */

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
        is_preemptive_ = OS_BOOL_RTOS_SCHEDULER_PREEMPTIVE;
#endif /* defined(OS_USE_RTOS_PORT_SCHEDULER) */

        // Requests made before the start are meaningless; the port
        // start performs the first context switch.
        internal_clear_reschedule_pending ();

        is_started_ = true;

        port::scheduler::start ();
      }

      /**
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      bool
      preemptive (bool state)
      {
        instrumentation::scheduler::preemptive_set (state);

#if defined(OS_TRACE_RTOS_SCHEDULER)
        trace::printf ("scheduler::%s(%d) \n", __func__, state);
#endif
        // Don't call this from interrupt handlers.
        os_assert_throw (!interrupts::in_handler_mode (), EPERM);

#if defined(OS_USE_RTOS_PORT_SCHEDULER)

        return port::scheduler::preemptive (state);

#else
        bool tmp;

        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;

          tmp = is_preemptive_;
          is_preemptive_ = state;
          // ----- Exit critical section --------------------------------------
        }

        return tmp;
#endif
      }

      /**
       * @details
       * If the input pointer is nullptr, the function returns the
       * list of top level threads.
       */
      thread::threads_list&
      children_threads (thread* th)
      {
        if (th == nullptr)
          {
            return top_threads_list_;
          }
        else
          {
            return th->children_;
          }
      }

      /**
       * @class critical_section
       *
       * @details
       * Use this class to define a critical section
       * protected to scheduler switches. The beginning of the
       * critical section is exactly the place where this class is
       * instantiated (the constructor will lock
       * the scheduler). The end of the critical
       * section is the end of the surrounding block (the destructor will
       * unlock the scheduler).
       *
       * @note Can be nested as many times as required without problems,
       * only the outer call will unlock the scheduler.
       *
       * The current versions of µOS++ use a single core, where no other
       * thread runs while the scheduler is locked. The support for several
       * cores is planned. Code which must remain correct then can rely only
       * on the following:
       * - the sections exclude each other, on all the cores; therefore, data
       * used by several threads is protected only if **all** of them lock the
       * scheduler when they use it;
       * - the thread which locked the scheduler is not preempted, and is
       * not moved to another core;
       * - the threads which do not lock the scheduler may run at the same
       * time, on the other cores, whatever their priorities;
       * - the interrupt handlers are not excluded.
       *
       * When both critical sections are needed, lock the scheduler first, and
       * disable the interrupts inside. Do not lock the scheduler, directly or
       * by calling a function which does it, such as `malloc()` or `new`, in
       * an interrupts critical section. On a single core this order
       * is not checked, but on several cores the reverse one may block
       * two of them for ever.
       *
       * @par Example
       *
       * @code{.cpp}
       * void
       * func(void)
       * {
       *    // Do something
       *
       *    {
       *      scheduler::critical_section scs;  // Critical section begins
       * here.
       *
       *      // Inside the critical section.
       *      // No scheduler switches will happen here.
       *
       *    } // Critical section ends here.
       *
       *    // Do something else.
       * }
       * @endcode
       */

      /*
       * @var const state_t critical_section::state_

       * @details
       * The variable is constant, after being set by the constructor no
       * further changes are possible.
       *
       * The variable type usually is a `bool`, but a counter is also
       * possible if the scheduler uses a recursive lock.
       */

      /**
       * @class lockable
       *
       * @details
       * Locker meeting the standard `Lockable` requirements (30.2.5.3).
       */

      /**
       * @details
       * Set the scheduler lock state to locked and
       * return the previous state.
       *
       * What is protected, especially if several cores are used later, is
       * described in os::rtos::scheduler::critical_section, which is also
       * the recommended way to lock the scheduler.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      namespace
      {
        // A context switch requested while the scheduler was locked was
        // deferred by `internal_reschedule()`; perform it now, if the
        // scheduler is started and no longer locked.
        // Read the flag after the new lock state was stored: a request
        // made just before is seen here, one made just after finds the
        // scheduler unlocked and is performed by the port at once.
        inline void
        internal_reschedule_if_pending_ (void)
        {
#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
          if (is_started_ && !port::scheduler::locked ()
              && is_reschedule_pending ())
            {
              internal_reschedule ();
            }
#endif
        }
      } // namespace

      void
      internal_reschedule_if_pending (void)
      {
        internal_reschedule_if_pending_ ();
      }

      state_t
      lock (void)
      {
        state_t state = port::scheduler::lock ();
        instrumentation::scheduler::lock (locked ());
        return state;
      }

      /**
       * @details
       * Set the scheduler lock state to unlocked and
       * return the previous state.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      state_t
      unlock (void)
      {
        state_t state = port::scheduler::unlock ();
        instrumentation::scheduler::unlock (locked ());
        internal_reschedule_if_pending_ ();
        return state;
      }

      /**
       * @details
       * Set the scheduler lock state based on the parameter and
       * return the previous state.
       *
       * This allows to implement scheduler critical sections, where
       * the scheduler is disabled and context switches are not
       * performed.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      state_t
      locked (state_t state)
      {
        state_t out_state = port::scheduler::locked (state);
        instrumentation::scheduler::locked_set (locked ());
        internal_reschedule_if_pending_ ();
        return out_state;
      }

    } /* namespace scheduler */

    namespace scheduler
    {
      /**
       * @cond ignore
       */

      /**
       * @details
       * The tests common to all the ports. The port is called only if the
       * request can be accepted, and the flag is already set, so
       * `port::scheduler::reschedule()` has no conditions.
       *
       * When called by a thread, with the interrupts enabled and the
       * scheduler unlocked, it returns only after the thread was selected
       * to run again. The functions which wait rely on this: after it
       * returns, they remove the thread from the waiting lists.
       *
       * Not inline, to avoid copies of it in `unlock()` and `locked()`.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      void __attribute__ ((noinline))
      internal_reschedule (void)
      {
#if !defined(OS_USE_RTOS_PORT_SCHEDULER)

        // Before the scheduler is started there is nothing to switch
        // to; threads created by static constructors only become
        // ready, and run after scheduler::start().
        if (!is_started_)
          {
            return;
          }

        if (port::scheduler::locked ())
          {
            // Remember the request; it is performed when the scheduler is
            // unlocked.
            internal_set_reschedule_pending ();
#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
            trace::printf ("scheduler::%s() %s deferred\n", __func__,
                           current_thread ()->name ());
#endif
            return;
          }

        if (interrupts::in_handler_mode () && !is_preemptive_)
          {
            // Cooperative; the switch is done when a thread waits or yields.
#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
            trace::printf ("scheduler::%s() %s nop\n", __func__,
                           current_thread ()->name ());
#endif
            return;
          }

#if defined(OS_TRACE_RTOS_THREAD_CONTEXT)
        trace::printf ("scheduler::%s()\n", __func__);
#endif

        instrumentation::scheduler::reschedule ();

        internal_set_reschedule_pending ();

#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

        port::scheduler::reschedule ();
      }

      void
      internal_link_node (internal::waiting_threads_list& list,
                          internal::suspended_thread_node& node,
                          unsigned int cause)
      {
        using namespace os;

        // Remove this thread from the ready list, if there.
        port::this_thread::prepare_suspend ();

        // Add this thread to the node waiting list.
        list.link (node);
        node.thread_->waiting_node_ = &node;

        node.thread_->state_ = thread::state::suspended;

        instrumentation::thread::suspended (node.thread_, cause);
      }

      bool
      internal_unlink_node (internal::suspended_thread_node& node)
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // Already removed by the object that resumed the thread
        // (for example post() or unlock())?
        bool was_unlinked = node.unlinked ();

        // Remove the thread from the node waiting list,
        // if not already removed. The thread still refers to the node, so
        // if it is killed before it uses the object, another thread is
        // resumed.
        node.unlink ();

        return was_unlinked;
        // ----- Exit critical section ----------------------------------------
      }

      void
      internal_link_node (internal::waiting_threads_list& list,
                          internal::suspended_thread_node& node,
                          internal::clock_timestamps_list& timeout_list,
                          internal::timeout_thread_node& timeout_node,
                          unsigned int cause)
      {
        internal_link_node (list, node, cause);

        // Add this thread to the clock timeout list.
        timeout_list.link (timeout_node);
        timeout_node.thread.clock_node_ = &timeout_node;
      }

      bool
      internal_unlink_node (internal::suspended_thread_node& node,
                            internal::timeout_thread_node& timeout_node)
      {
        // ----- Enter critical section ---------------------------------------
        interrupts::critical_section ics;

        // Already removed by the object that resumed the thread
        // (for example post() or unlock())? The timeout node does not
        // count, the clock removes it.
        bool was_unlinked = node.unlinked ();

        // Remove the thread from the clock timeout list,
        // if not already removed by the timer.
        timeout_node.thread.clock_node_ = nullptr;
        timeout_node.unlink ();

        // Remove the thread from the node waiting list,
        // if not already removed. The thread still refers to the node, so
        // if it is killed before it uses the object, another thread is
        // resumed.
        node.unlink ();

        return was_unlinked;
        // ----- Exit critical section ----------------------------------------
      }

      // ----------------------------------------------------------------------

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)

#if defined(OS_USE_SMP_SCHEDULER)
      // Affinity gate: a per-core idle thread is pinned to its own core,
      // everything else follows its cpu_affinity() bitmask.
      //
      // Identity against os_idle_thread_core[] is the authoritative test: it
      // covers every core whatever the thread is named. The name rules are
      // only the fallback for the boot window, between the moment a secondary
      // idle thread is linked into the ready list by its constructor and the
      // moment it is registered in os_idle_thread_core[]. Without a rule for
      // core OS_NCPU-1 an unregistered idle thread inherits the default
      // 0xFFFFFFFF affinity, so another core can pick it out of the ready list
      // and run it on the same stack as its own core does.
      static bool
      is_thread_allowed_on_cpu (thread* th, unsigned cpu)
      {
        for (unsigned c = 0; c < OS_NCPU; ++c)
          {
            if (th == scheduler::os_idle_thread_core[c])
              {
                return (cpu == c);
              }
          }
        const char* name = th->name ();
        if (name != nullptr && name[0] == 'i' && name[1] == 'd'
            && name[2] == 'l' && name[3] == 'e')
          {
            if (name[4] == '\0' || name[4] == '0')
              {
                return (cpu == 0);
              }
            if (name[4] >= '1' && name[4] <= '9' && name[5] == '\0')
              {
                return (cpu == static_cast<unsigned> (name[4] - '0'));
              }
          }
        // An offline CPU (cpu_online (cpu, false)) runs only its idle thread.
        if ((scheduler::cpu_online_mask_ & (1u << cpu)) == 0)
          {
            return false;
          }
        return (th->cpu_affinity () & (1u << cpu)) != 0;
      }
#endif /* defined(OS_USE_SMP_SCHEDULER) */

      /**
       * @details
       * It is not counted as a context switch; the statistics and the
       * timestamp of the last switch are reset by `start()`.
       */
      void
      internal_select_first_thread (void)
      {
        // unlink_head() also marks it as running.
        internal_set_current_thread (
            ready_threads_list_.unlink_head ());

        instrumentation::thread::active (current_thread ());
      }

      /**
       * @details
       * Called by the clock tick, in the preemptive mode only; in the
       * cooperative mode there are no time slices.
       *
       * The time slice is one tick, measured from the beginning of a tick
       * period, so a thread is moved after the other threads of its
       * priority only if it was already running at the previous tick. A
       * thread which started to run during the tick period, for example
       * after another one waited, runs at least until the end of the next
       * period, not only for the rest of the current one; otherwise a
       * thread which just started might be moved at once. A preempted
       * thread completes the slice that it started, unless a tick occurred
       * meanwhile, when it receives a new one.
       *
       * @note Must be called from the interrupt handler of the clock.
       */
      void
      internal_check_time_slice (void)
      {
        if (!is_preemptive_)
          {
            return;
          }

        thread* crt_thread = current_thread ();
        if (!crt_thread->time_slicing ())
          {
            // A full time slice starts if they are enabled again.
            time_slice_thread_ = nullptr;
            return;
          }
        if (crt_thread == time_slice_thread_)
          {
            internal_request_rotation ();
            is_time_slice_rotation_ = true;
          }
        else
          {
            time_slice_thread_ = crt_thread;
          }
      }

      void
      internal_switch_threads (void)
      {
        using namespace os;

        // The request is satisfied by this switch. The ports which follow
        // the contract clear it before the call; the SMP ports do not, and
        // a request left pending would make every later scheduler unlock
        // switch again, from places where the port cannot switch.
        internal_clear_reschedule_pending ();

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)

        // Get the high resolution timestamp.
        clock::timestamp_t now = hrclock.now ();

#if defined(OS_USE_SMP_SCHEDULER)
        clock::timestamp_t& switch_timestamp
            = scheduler::statistics::switch_timestamp_[port_cpu_id ()];
#else
        clock::timestamp_t& switch_timestamp
            = scheduler::statistics::switch_timestamp_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

#pragma GCC diagnostic push
#if defined(__clang__)
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif

        // Compute duration since previous context switch.
        // Assume scheduler is not disabled for very long.
        rtos::statistics::duration_t delta
            = static_cast<rtos::statistics::duration_t> (
                now - switch_timestamp);

#pragma GCC diagnostic pop

        // Accumulate durations to scheduler total.
        scheduler::statistics::cpu_cycles_ += delta;

        // Accumulate durations to old thread.
        scheduler::current_thread ()->statistics_.cpu_cycles_ += delta;

        // Remember the timestamp for the next context switch.
        switch_timestamp = now;

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */

        // The very core of the scheduler, if not locked, re-link the
        // current thread and return the top priority thread.
        if (!locked ())
          {
#if defined(OS_USE_SMP_SCHEDULER)
            unsigned cpu = port_cpu_id ();
            thread* old_thread = scheduler::current_thread_[cpu];

            instrumentation::thread::suspended (
                old_thread, OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_SWITCH);

            bool is_old_idle = false;
            for (unsigned c = 0; c < OS_NCPU; ++c)
              {
                if (old_thread == scheduler::os_idle_thread_core[c])
                  {
                    is_old_idle = true;
                    break;
                  }
              }

            // The request to rotate is consumed here. On SMP the running
            // thread is always placed after the others of its priority, as
            // before the POSIX order of upstream (#196): only the tick of
            // core 0 checks the time slices, and the threads of the other
            // cores would otherwise never be rotated.
            internal_is_rotation_requested_[cpu] = false;
            if (!is_old_idle)
              {
                old_thread->internal_relink_running_ (true);
              }
            else
              {
                old_thread->state_ = thread::state::ready;
              }

            // Affinity-aware pick from the ready list. Skip threads whose
            // stack_ptr is still nullptr (their context is live in another
            // CPU's registers -- publish is deferred to the asm restore path);
            // this CPU's own outgoing thread may always be re-picked.
            thread* next_thread = nullptr;
            auto* sentinel = reinterpret_cast<internal::waiting_thread_node*> (
                &scheduler::ready_threads_list_);
            auto* node = const_cast<internal::waiting_thread_node*> (
                static_cast<const volatile internal::waiting_thread_node*> (
                    scheduler::ready_threads_list_.head ()));

            // A thread still current on another CPU is skipped too: since
            // upstream's waits (#196) a thread sets `suspended` and may be
            // resumed by a third CPU before it has switched out, and a port
            // that republished its stack_ptr on a re-pick would otherwise
            // let two CPUs run it.
            auto is_current_elsewhere = [cpu] (const thread* t) -> bool {
              for (unsigned c = 0; c < OS_NCPU; ++c)
                {
                  if (c != cpu && scheduler::current_thread_[c] == t)
                    {
                      return true;
                    }
                }
              return false;
            };

            while (node != nullptr && node != sentinel)
              {
                thread* th = node->thread_;
                if (th != nullptr && is_thread_allowed_on_cpu (th, cpu)
                    && (th == old_thread
                        || (th->state_ != thread::state::running
                            && th->context_.port_.stack_ptr != nullptr
                            && !is_current_elsewhere (th))))
                  {
                    next_thread = th;
                    node->unlink ();
                    next_thread->state_ = thread::state::running;
                    break;
                  }
                node = static_cast<internal::waiting_thread_node*> (
                    node->next ());
              }

            if (next_thread != nullptr)
              {
                scheduler::current_thread_[cpu] = next_thread;
              }
            else
              {
                scheduler::current_thread_[cpu]
                    = scheduler::os_idle_thread_core[cpu];
                if (scheduler::os_idle_thread_core[cpu] != nullptr)
                  {
                    scheduler::os_idle_thread_core[cpu]->state_
                        = thread::state::running;
                  }
              }

            if (scheduler::current_thread_[cpu] != nullptr)
              {
                os_rtos_thread_switch_in_hook (scheduler::current_thread_[cpu]);
              }

            instrumentation::thread::active (scheduler::current_thread_[cpu]);
#else
            instrumentation::thread::suspended (
                scheduler::current_thread (),
                OS_INTEGER_INSTRUMENTATION_SUSPEND_CAUSE_SWITCH);
            // Normally the old running thread must be re-linked to ready;
            // the request to rotate it is consumed here.
            bool is_rotation = internal_is_rotation_requested_;
            internal_is_rotation_requested_ = false;
            scheduler::current_thread ()->internal_relink_running_ (
                is_rotation);

            // The top of the ready list gives the next thread to run.
            scheduler::internal_set_current_thread (
                scheduler::ready_threads_list_.unlink_head ());

            if (is_rotation && is_time_slice_rotation_)
              {
                // It starts at the beginning of a tick period, so its time
                // slice ends at the next tick.
                time_slice_thread_ = scheduler::current_thread ();
              }
            is_time_slice_rotation_ = false;

            os_rtos_thread_switch_in_hook (scheduler::current_thread ());

            instrumentation::thread::active (scheduler::current_thread ());
#endif /* defined(OS_USE_SMP_SCHEDULER) */
          }

          // ***** Pointer switched to new thread! *****

          // The new thread was marked as running in unlink_head(),
          // so in case the handler is re-entered immediately,
          // the relink_running() will simply reschedule it,
          // otherwise the thread will be lost.

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES)

        // Increment global context switches.
        scheduler::statistics::context_switches_++;

        // Increment new thread context switches.
        scheduler::current_thread ()->statistics_.context_switches_++;

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) */
      }

#else

      thread*
      current_thread (void)
      {
        return port::this_thread::thread ();
      }

#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

      namespace statistics
      {
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES)

        rtos::statistics::counter_t context_switches_;

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) */

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)

#if defined(OS_USE_SMP_SCHEDULER)
        clock::timestamp_t switch_timestamp_[OS_NCPU];
#else
        clock::timestamp_t switch_timestamp_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
        rtos::statistics::duration_t cpu_cycles_;

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */

      } /* namespace statistics */

      /**
       * @endcond
       */

    } /* namespace scheduler */

    /**
     * @details
     * The os::rtos::interrupts namespace groups interrupts related
     *  types and enumerations.
     */
    namespace interrupts
    {
      /**
       * @class critical_section
       *
       * @details
       * Use this class to define a critical section
       * protected to interrupts service routines. The beginning of the
       * critical section is exactly the place where this class is
       * instantiated (the constructor will disable interrupts below
       * the scheduler priority). The end of the critical
       * section is the end of the surrounding block (the destructor will
       * enable the interrupts).
       *
       * @note Can be nested as many times as required without problems,
       * only the outer call will re-enable the interrupts.
       *
       * The current versions of µOS++ use a single core. The support for
       * several cores is planned; there, the sections exclude
       * each other on all the cores, so data protected by them, in threads
       * and in handlers, remains protected. To remain correct then:
       * - use these sections in **all** the places which use the data,
       * the interrupt handlers included; a handler can no longer rely on its
       * priority, since the other cores continue to run;
       * - do not use directly the functions which disable the interrupts of
       * the current core, such as the CMSIS `__disable_irq()`;
       * - do not wait, do not lock the scheduler, and do not allocate memory
       * inside the section; see also os::rtos::scheduler::critical_section for
       * the order of the two sections.
       *
       * Functions which wake up other threads can be called inside the
       * section; the context switch is performed when the outer section ends.
       *
       * @par Example
       *
       * @code{.cpp}
       * void
       * func(void)
       * {
       *    // Do something
       *
       *    {
       *      interrupts::critical_section ics;  // Critical section begins
       * here.
       *
       *      // Inside the critical section.
       *      // No scheduler switches will happen here.
       *
       *    } // Critical section ends here.
       *
       *    // Do something else.
       * }
       * @endcode
       */

      /*
       * @var const state_t critical_section::state_

       * @details
       * The variable is constant, after being set by the constructor no
       * further changes are possible.
       *
       * The variable type usually is an unsigned integer where
       * the priorities register is saved.
       */

      /**
       * @class lockable
       *
       * @details
       * Locker meeting the standard `Lockable` requirements (30.2.5.3).
       */

      /*
       * @var state_t lockable::state_

       * @details
       * The variable type usually is an unsigned integer where
       * the priorities register is saved.
       */

#if defined(OS_HAS_INTERRUPTS_STACK) || defined(__DOXYGEN__)

      /**
       * @details
       * The interrupts stack can be manipulated in a way similar to
       * the thread stack.
       *
       * The address and the size are set by the port when the
       * scheduler starts. Before this, the size is 0 and the address
       * is null, so the other functions of the stack must not be called.
       *
       * @note This function is available only on platforms that
       *  support a separate interrupt stack (like Cortex-M).
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      class thread::stack*
      stack (void)
      {
        return &interrupts_stack;
      }

#endif /* defined(OS_HAS_INTERRUPTS_STACK) */

    } /* namespace interrupts */

    // ========================================================================
    namespace internal
    {
      /**
       * @class object_named
       *
       * @details
       * This class serves as a base class for all objects that have a
       * name (most of the RTOS classes do have a name).
       *
       * Attributes use a separate constexpr object.
       */

      /*
       * @var const char* const object_named::name_

       * @details
       * To save space, the null terminated string passed to the
       * constructor is not copied locally. Instead, the pointer to
       * the string is copied, so the
       * caller must ensure that the pointer life cycle
       * is at least as long as the object life cycle. A constant
       * string (stored in flash) is preferred.
       */

      /**
       *
       */
      object_named::object_named ()
      {
      }

      /**
       * @details
       * Prefer the given name, otherwise
       * default to '-'.
       *
       * To save space, instead of copying the null terminated string
       * locally, the pointer to the string
       * is copied, so the caller must ensure that the pointer
       * life cycle is at least as long as the object life cycle.
       * A constant string (stored in flash) is preferred.
       */
      object_named::object_named (const char* name) : name_ (name)
      {
      }

      /**
       * @details
       * All objects return a non-null string; anonymous objects
       * return `"-"`.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      const char*
      object_named::name (void) const
      {
        return name_ != nullptr ? name_ : "-";
      }

    } /* namespace internal */

    // ========================================================================
  } /* namespace rtos */
} /* namespace os */

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wreserved-identifier"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif
int*
__errno (void);
#pragma GCC diagnostic pop

/**
 * @name errno getter/setter
 * @{
 */

/**
 * @brief Per-thread error support.
 * @ingroup cmsis-plus-rtos-c
 *
 * @details
 * Standard C libraries define `errno` as a macro to a function returning
 * a pointer. This function returns such a pointer, specific to each
 * thread.
 * @return Pointer to per-thread errno value.
 */
int*
__errno (void)
{
  return os::rtos::this_thread::__errno ();
}

/**
 * @}
 */

// ----------------------------------------------------------------------------

#if defined(OS_IS_CROSS_BUILD)

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wreserved-identifier"
#endif

// The C++ language support library keeps, for each thread, the stack of the
// caught exceptions and the number of the uncaught ones. The embedded
// libraries are configured without threads, so they have a single copy of
// this state, and a context switch in a `catch` block, or while an exception
// is propagated, would mix the exceptions of different threads: `throw;`
// would throw again the exception of another thread, and the end of the
// `catch` block would destroy it.

// These definitions, specified by the Itanium C++ ABI, replace those in the
// library, and return the state of the current thread. They are weak: an
// application that keeps this state elsewhere (for a thread without
// privilege, in memory the thread may write) defines its own. They are referred
// only by the exception handling code, so the linker discards them when the
// exceptions are not used.

namespace __cxxabiv1
{
  struct __cxa_eh_globals;

  extern "C"
  {
    __cxa_eh_globals*
    __cxa_get_globals () noexcept;

    __cxa_eh_globals*
    __cxa_get_globals_fast () noexcept;

    /**
     * @details
     * The structure is not public; it has at most three words, all zero
     * initially.
     */
    __cxa_eh_globals* __attribute__ ((weak))
    __cxa_get_globals () noexcept
    {
      return static_cast<__cxa_eh_globals*> (
          os::rtos::this_thread::internal_eh_globals ());
    }

    /**
     * @details
     * The variant used after `__cxa_get_globals()` was called at least once
     * by the same thread. There is nothing to allocate, so there is no
     * difference.
     */
    __cxa_eh_globals* __attribute__ ((weak))
    __cxa_get_globals_fast () noexcept
    {
      return __cxa_get_globals ();
    }
  }
} // namespace __cxxabiv1

// ----------------------------------------------------------------------------

// The guards of the local static objects, called by the code generated by
// the compiler, unless `-fno-threadsafe-statics` is used. Those in the
// embedded libraries are for a single thread: if a thread is preempted
// while it runs the constructor, and another one reaches the same
// declaration, they consider it a recursive initialisation, and abort.
// These ones, also specified by the Itanium C++ ABI, make it wait.

// The application code tests the guard before calling these functions, and
// skips the calls if the object is initialised. The Arm EABI tests bit 0 of
// a 32-bit word, the other architectures the first byte of a 64-bit word.
// Only the first 32 bits are used here, with a value that passes both tests
// regardless of the byte order; the `busy` value passes neither.

namespace
{
  constexpr uint32_t guard_free = 0x00000000;
  constexpr uint32_t guard_busy = 0x00000100;
  constexpr uint32_t guard_done = 0x01000001;

  void
  guard_set (void* guard, uint32_t value)
  {
    // ----- Enter critical section -------------------------------------------
    os::rtos::interrupts::critical_section ics;

    *static_cast<uint32_t volatile*> (guard) = value;
    // ----- Exit critical section --------------------------------------------
  }
} // namespace

namespace __cxxabiv1
{
  extern "C"
  {
    int
    __cxa_guard_acquire (void* guard);

    void
    __cxa_guard_release (void* guard) noexcept;

    void
    __cxa_guard_abort (void* guard) noexcept;

    /**
     * @details
     * If another thread runs the constructor, wait for it to finish. The
     * wait is expected to be rare and short, so the guard is tested at each
     * clock tick, without other costs. The thread that runs the constructor
     * may have a lower priority, so the caller must sleep, even if it was
     * interrupted; the interruption is kept for the next wait.
     *
     * It is not possible to wait in an interrupt handler, or with the
     * scheduler not started, or locked.
     *
     * @retval 1 The caller must initialise the object, then call
     *  `__cxa_guard_release()`, or `__cxa_guard_abort()`.
     * @retval 0 The object is initialised.
     */
    int
    __cxa_guard_acquire (void* guard)
    {
      using namespace os::rtos;

      bool was_interrupted = false;
      int result;

      while (true)
        {
          {
            // ----- Enter critical section -----------------------------------
            interrupts::critical_section ics;

            uint32_t volatile* word = static_cast<uint32_t volatile*> (guard);
            uint32_t value = *word;
            if (value != guard_busy)
              {
                result = (value == guard_free) ? 1 : 0;
                if (result != 0)
                  {
                    *word = guard_busy;
                  }
                break;
              }
            // ----- Exit critical section ------------------------------------
          }

          if (interrupts::in_handler_mode () || !scheduler::started ()
              || scheduler::locked ())
            {
              os::trace::printf ("%s() cannot wait\n", __func__);
              abort ();
            }

          if (this_thread::thread ().interrupt (false))
            {
              was_interrupted = true;
            }
          sysclock.sleep_for (1);
        }

      if (was_interrupted)
        {
          this_thread::thread ().interrupt (true);
        }
      return result;
    }

    /**
     * @details
     * Called after the object was initialised.
     */
    void
    __cxa_guard_release (void* guard) noexcept
    {
      guard_set (guard, guard_done);
    }

    /**
     * @details
     * Called if the constructor threw an exception; the next thread which
     * reaches the declaration, possibly one which already waits, tries
     * again.
     */
    void
    __cxa_guard_abort (void* guard) noexcept
    {
      guard_set (guard, guard_free);
    }
  }
} // namespace __cxxabiv1

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// The locks of newlib, which protect the streams, the list of open streams,
// the environment, the time zone, and so on. The definitions in the library
// do nothing, so, for example, two threads which print to the same stream
// corrupt its buffer.
//
// All of them must be defined, since in the library they are in a single
// object file. They are used only if newlib was configured with
// `--enable-newlib-retargetable-locking`, as most toolchains are.
// An application which already defines them must define
// `OS_EXCLUDE_LIBC_LOCKS`.
#if defined(_RETARGETABLE_LOCKING) && !defined(OS_EXCLUDE_LIBC_LOCKS)

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#pragma clang diagnostic ignored "-Wmissing-variable-declarations"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wredundant-decls"
#endif

/**
 * @brief The lock type declared by newlib.
 *
 * @details
 * The static locks, defined by name, have no mutex of their own, to save
 * RAM; they all use the same one. They are held for a short time, and the
 * library uses a recursive lock even if only a normal one is required.
 */
struct __lock
{
  os::rtos::mutex* mutex;
};

namespace
{
  // The lock of a stream, allocated when the stream is opened. Each has its
  // own mutex, since it is held during the read and write operations, which
  // can block.
  struct stream_lock : __lock
  {
    stream_lock () : __lock{ &recursive_mutex }
    {
    }

    os::rtos::mutex_recursive recursive_mutex{ "libc-file" };
  };

  /**
   * @details
   * The mutex is constructed when first used, so an application which does
   * not use the locks does not pay for it. It is never destroyed, since the
   * streams are used until the very end.
   */
  os::rtos::mutex&
  lock_get_mutex (_LOCK_T lock)
  {
    using namespace os::rtos;

    if (lock->mutex != nullptr)
      {
        return *lock->mutex;
      }

    alignas (mutex_recursive) static unsigned char
        storage[sizeof (mutex_recursive)];
    static mutex* shared;

    // ----- Enter critical section -------------------------------------------
    scheduler::kernel_critical_section scs;

    if (shared == nullptr)
      {
        shared = new (storage) mutex_recursive{ "libc" };
      }
    return *shared;
    // ----- Exit critical section --------------------------------------------
  }

  /**
   * @details
   * Before the scheduler starts there is nothing to protect from, and an
   * interrupt handler cannot wait; as before, it must not use the streams
   * used by the threads.
   */
  bool
  lock_is_usable (_LOCK_T lock)
  {
    return lock != nullptr && os::rtos::scheduler::started ()
           && !os::rtos::interrupts::in_handler_mode ();
  }
} // namespace

extern "C"
{
  // The static locks. `__sinit` and `__sfp` are used by the old versions.
  __lock __lock___sinit_recursive_mutex;
  __lock __lock___sfp_recursive_mutex;
  __lock __lock___atexit_recursive_mutex;
  __lock __lock___at_quick_exit_mutex;
  __lock __lock___malloc_recursive_mutex;
  __lock __lock___env_recursive_mutex;
  __lock __lock___tz_mutex;
  __lock __lock___arc4random_mutex;
  __lock __lock___dd_hash_mutex;

  /**
   * @details
   * If there is no memory for a new lock, or if it cannot be allocated, use
   * one of the static locks.
   */
  void
  __retarget_lock_init_recursive (_LOCK_T* lock)
  {
    *lock = nullptr;
#if !defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS)
    if (!os::rtos::interrupts::in_handler_mode ())
      {
        *lock = new (std::nothrow) stream_lock;
      }
#endif
    if (*lock == nullptr)
      {
        *lock = &__lock___sfp_recursive_mutex;
      }
  }

  void
  __retarget_lock_init (_LOCK_T* lock)
  {
    __retarget_lock_init_recursive (lock);
  }

  void
  __retarget_lock_close_recursive (_LOCK_T lock)
  {
    // The static locks are not allocated.
    if (lock != nullptr && lock->mutex != nullptr)
      {
        delete static_cast<stream_lock*> (lock);
      }
  }

  void
  __retarget_lock_close (_LOCK_T lock)
  {
    __retarget_lock_close_recursive (lock);
  }

  int
  __retarget_lock_try_acquire_recursive (_LOCK_T lock)
  {
    if (!lock_is_usable (lock))
      {
        return 1;
      }
    return lock_get_mutex (lock).try_lock () == os::rtos::result::ok ? 1 : 0;
  }

  int
  __retarget_lock_try_acquire (_LOCK_T lock)
  {
    return __retarget_lock_try_acquire_recursive (lock);
  }

  /**
   * @details
   * The library does not expect a failure. If the thread was interrupted,
   * wait again, and keep the interruption for the next wait. With the
   * scheduler locked it is not possible to wait; if another thread has the
   * lock, continue without it.
   */
  void
  __retarget_lock_acquire_recursive (_LOCK_T lock)
  {
    using namespace os::rtos;

    if (!lock_is_usable (lock))
      {
        return;
      }

    mutex& mx = lock_get_mutex (lock);
    if (scheduler::locked ())
      {
        mx.try_lock ();
        return;
      }

    bool was_interrupted = false;
    while (mx.lock () == EINTR)
      {
        this_thread::thread ().interrupt (false);
        was_interrupted = true;
      }
    if (was_interrupted)
      {
        this_thread::thread ().interrupt (true);
      }
  }

  void
  __retarget_lock_acquire (_LOCK_T lock)
  {
    __retarget_lock_acquire_recursive (lock);
  }

  /**
   * @details
   * The lock may have not been acquired, see above.
   */
  void
  __retarget_lock_release_recursive (_LOCK_T lock)
  {
    if (!lock_is_usable (lock))
      {
        return;
      }

    os::rtos::mutex& mx = lock_get_mutex (lock);
    if (mx.owner () == &os::rtos::this_thread::thread ())
      {
        mx.unlock ();
      }
  }

  void
  __retarget_lock_release (_LOCK_T lock)
  {
    __retarget_lock_release_recursive (lock);
  }
}

#pragma GCC diagnostic pop

#endif // defined(_RETARGETABLE_LOCKING) && !defined(OS_EXCLUDE_LIBC_LOCKS)

#endif // defined(OS_IS_CROSS_BUILD)

// ----------------------------------------------------------------------------
