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

#ifndef CMSIS_PLUS_RTOS_OS_SCHED_H_
#define CMSIS_PLUS_RTOS_OS_SCHED_H_

// ----------------------------------------------------------------------------

#if defined(__cplusplus)

// ----------------------------------------------------------------------------

#if defined(OS_USE_OS_APP_CONFIG_H)
#include <cmsis-plus/os-app-config.h>
#endif

#include <cmsis-plus/rtos/os-decls.h>
#include <cmsis-plus/rtos/os-clocks.h>

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wdocumentation-unknown-command"
#endif

// ----------------------------------------------------------------------------

#if defined(OS_USE_SMP_SCHEDULER)
// The index of the core that runs the caller, from the port.
extern "C" unsigned
port_cpu_id (void);
#endif /* defined(OS_USE_SMP_SCHEDULER) */

namespace os
{
  namespace rtos
  {
    namespace scheduler
    {

      /**
       * @cond ignore
       */

      /**
       * @brief Variable set to true after the scheduler is started.
       */
      extern bool is_started_;

      // Do not use it directly; with several cores there is one for each
      // core. Use `is_reschedule_pending()`, and the two functions which
      // set and clear it.
#if defined(OS_USE_SMP_SCHEDULER)
      extern bool internal_is_reschedule_pending_[OS_NCPU];
#else
      extern bool internal_is_reschedule_pending_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
      extern bool is_preemptive_;
      // Do not use them directly. The SMP ports read `current_thread_`;
      // the core uses `current_thread()` and `internal_set_current_thread()`.
#if defined(OS_USE_SMP_SCHEDULER)
      extern thread* volatile current_thread_[OS_NCPU];
      // One for each core; use `internal_request_rotation()`.
      extern bool internal_is_rotation_requested_[OS_NCPU];
      extern volatile uint32_t cpu_online_mask_;
#else
      extern thread* volatile current_thread_;
      // Use `internal_request_rotation()`.
      extern bool internal_is_rotation_requested_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      // Used by the core and by the ports.
      extern internal::ready_threads_list ready_threads_list_;
#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

      extern internal::terminated_threads_list terminated_threads_list_;

      /**
       * @endcond
       */

#if defined(OS_USE_SMP_SCHEDULER)
      /**
       * @brief Take a CPU out of, or back into, thread scheduling.
       * @param cpu The CPU number.
       * @param online false: from its next switch the CPU runs only its own
       *  idle thread; the thread it was running goes back to the shared ready
       *  list, where the online CPUs pick it up. No thread's cpu_affinity()
       *  changes. true: the CPU picks threads again.
       * @par Returns
       *  Nothing.
       *
       * @details
       *  CPU hot-plug: a core that leaves the scheduler (to be reset, powered
       *  down or handed to another ISA, as RP2350 Core 1 is when it switches
       *  between Cortex-M33 and Hazard3) is taken offline instead of pinning
       *  every thread to the other cores. After cpu_online (c, false), wait
       *  for current_thread_[c] == os_idle_thread_core[c] (send it an IPI so
       *  it switches) before stopping the core. All CPUs start online.
       */
      void
      cpu_online (unsigned cpu, bool online);

      /**
       * @brief Check whether a CPU takes part in thread scheduling.
       */
      bool
      cpu_online (unsigned cpu);
#endif /* defined(OS_USE_SMP_SCHEDULER) */

      /**
       * @brief Initialise the RTOS scheduler.
       * @par Parameters
       *  None.
       * @retval result::ok The scheduler was initialised.
       * @retval EPERM Cannot be invoked from an Interrupt Service Routines.
       */
      result_t
      initialize (void);

      /**
       * @brief Start the RTOS scheduler.
       * @par Parameters
       *  None.
       * @par Returns
       *  Nothing.
       */
      [[noreturn]] void
      start (void);

      /**
       * @brief Check if the scheduler was started.
       * @par Parameters
       *  None.
       * @retval true The scheduler was started.
       * @retval false The scheduler was not started.
       */
      bool
      started (void);

      /**
       * @brief Lock the scheduler.
       * @par Parameters
       *  None.
       * @return The previous state of the scheduler lock.
       */
      state_t
      lock (void);

      /**
       * @brief Unlock the scheduler.
       * @par Parameters
       *  None.
       * @return The previous state of the scheduler lock.
       */
      state_t
      unlock (void);

      /**
       * @brief Lock/unlock the scheduler.
       * @param [in] state The new state of the scheduler lock.
       * @return The previous state of the scheduler lock.
       */
      state_t
      locked (state_t state);

      /**
       * @brief Check if the scheduler is locked.
       * @par Parameters
       *  None.
       * @retval true The scheduler is locked.
       * @retval false The scheduler is switching threads (not locked).
       */
      bool
      locked (void);

      /**
       * @brief Check if the scheduler is in preemptive mode.
       * @par Parameters
       *  None
       * @retval true The scheduler is in preemptive mode.
       * @retval false The scheduler is not in preemptive mode.
       */
      bool
      preemptive (void);

      /**
       * @brief Set the scheduler preemptive mode.
       * @param [in] state The new state of the scheduler preemptive mode.
       * @return The previous state of the preemptive mode.
       */
      bool
      preemptive (bool state);

      /**
       * @brief Get the thread running on the current core.
       * @par Parameters
       *  None.
       * @return Pointer to the current thread; in an interrupt handler,
       *  pointer to the interrupted thread.
       *
       * @details
       * The thread code should use `this_thread::thread()`, which returns
       * a reference, and checks that it is not called from an interrupt
       * handler. This function has no checks; it is intended for the
       * interrupt handlers, the ports, and the instrumentation.
       *
       * The result is valid only after the scheduler was started. In a
       * handler, the thread may no longer be the current one after the
       * handler returns.
       */
      thread*
      current_thread (void);

      /**
       * @brief Check if a context switch was requested, but not yet done.
       * @par Parameters
       *  None.
       * @retval true A context switch is pending on the current core.
       * @retval false No context switch is pending.
       *
       * @details
       * A request remains pending while the scheduler is locked, while the
       * interrupts are disabled, or until the interrupt handlers return.
       *
       * It is intended for the ports, and for the instrumentation; for
       * example, when a handler returns, it tells if the scheduler runs
       * next.
       */
      bool
      is_reschedule_pending (void);

      // ----------------------------------------------------------------------

      /**
       * @cond ignore
       */

      // Request a context switch; all the requests of the core are made
      // with it, none with `port::scheduler::reschedule()`.
      void
      internal_reschedule (void);

      // Called by the core, and by the ports which must delay a request
      // that they already accepted.
      void
      internal_set_reschedule_pending (void);

      // Called by the ports when they perform the context switch, before
      // `internal_switch_threads()`.
      void
      internal_clear_reschedule_pending (void);

      // Called by the ports, with the interrupts disabled, to select the
      // next thread. The context of the old one must be already saved; see
      // `port::scheduler::switch_stacks()`.
      void
      internal_switch_threads (void);

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
      // Called once by the ports, in `port::scheduler::start()`, with the
      // interrupts disabled, to select the thread to be entered first.
      void
      internal_select_first_thread (void);

      // Called by the idle thread, and by the ports before they wait for
      // an interrupt.
      bool
      internal_is_any_thread_ready (void);

      // Used only by the core, with the interrupts disabled, or before the
      // scheduler is started.
      void
      internal_set_current_thread (thread* th);

      // Used only by the core, by `this_thread::yield()` and by the clock
      // tick, to place the running thread after the others of its priority
      // at the next context switch.
      void
      internal_request_rotation (void);

      // Called by the clock tick, to end the time slice of the running
      // thread (round-robin).
      void
      internal_check_time_slice (void);

      /**
       * @brief Perform a context switch deferred while the scheduler was
       *  locked, if it is started and no longer locked.
       */
      void
      internal_reschedule_if_pending (void);
#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

      /**
       * @endcond
       */

      // ======================================================================
      /**
       * @brief Scheduler critical section
       * [RAII](https://en.wikipedia.org/wiki/Resource_Acquisition_Is_Initialization)
       * helper.
       * @headerfile os.h <cmsis-plus/rtos/os.h>
       */
      class critical_section
      {
      public:
        /**
         * @name Constructors & Destructor
         * @{
         */

        /**
         * @brief Enter a critical section.
         * @par Parameters
         *  None.
         */
        critical_section ();

        /**
         * @cond ignore
         */

        // The rule of five.
        critical_section (const critical_section&) = delete;
        critical_section (critical_section&&) = delete;
        critical_section&
        operator= (const critical_section&)
            = delete;
        critical_section&
        operator= (critical_section&&)
            = delete;

        /**
         * @endcond
         */

        /**
         * @brief Exit a critical section.
         */
        ~critical_section ();

        /**
         * @}
         */

      protected:
        /**
         * @name Private Member Variables
         * @{
         */

        /**
         * @cond ignore
         */

        /**
         * @brief Variable to store the initial scheduler state.
         */
        const state_t state_;

        /**
         * @endcond
         */

        /**
         * @}
         */
      };

      // ======================================================================

      /**
       * @brief Scheduler uncritical section
       * [RAII](https://en.wikipedia.org/wiki/Resource_Acquisition_Is_Initialization)
       * helper.
       * @headerfile os.h <cmsis-plus/rtos/os.h>
       */
      class uncritical_section
      {
      public:
        /**
         * @name Constructors & Destructor
         * @{
         */

        /**
         * @brief Enter a critical section.
         * @par Parameters
         *  None.
         */
        uncritical_section ();

        /**
         * @cond ignore
         */

        // The rule of five.
        uncritical_section (const uncritical_section&) = delete;
        uncritical_section (uncritical_section&&) = delete;
        uncritical_section&
        operator= (const uncritical_section&)
            = delete;
        uncritical_section&
        operator= (uncritical_section&&)
            = delete;

        /**
         * @endcond
         */

        /**
         * @brief Exit a critical section.
         */
        ~uncritical_section ();

        /**
         * @}
         */

      protected:
        /**
         * @name Private Member Variables
         * @{
         */

        /**
         * @cond ignore
         */

        /**
         * @brief Variable to store the initial scheduler state.
         */
        const state_t state_;

        /**
         * @endcond
         */

        /**
         * @}
         */
      };

      // ======================================================================

      /**
       * @brief %Scheduler standard locker.
       * @headerfile os.h <cmsis-plus/rtos/os.h>
       */
      class lockable
      {
      public:
        /**
         * @name Constructors & Destructor
         * @{
         */

        /**
         * @brief Construct a lockable object instance.
         * @par Parameters
         *  None.
         */
        constexpr lockable ();

        /**
         * @cond ignore
         */

        // The rule of five.
        lockable (const lockable&) = delete;
        lockable (lockable&&) = delete;
        lockable&
        operator= (const lockable&)
            = delete;
        lockable&
        operator= (lockable&&)
            = delete;

        /**
         * @endcond
         */

        /**
         * @brief Destruct the lockable object instance.
         */
        ~lockable ();

        /**
         * @}
         */

      public:
        /**
         * @name Public Member Functions
         * @{
         */

        /**
         * @brief %Lock the scheduler.
         * @par Parameters
         *  None.
         * @par Returns
         *  Nothing.
         */
        void
        lock (void);

        /**
         * @brief Try to lock the scheduler.
         * @par Parameters
         *  None.
         * @retval true The scheduler was locked.
         */
        bool
        try_lock (void);

        /**
         * @brief Unlock the scheduler.
         * @par Parameters
         *  None.
         * @par Returns
         *  Nothing.
         */
        void
        unlock (void);

        /**
         * @}
         */

      protected:
        /**
         * @name Private Member Variables
         * @{
         */

        /**
         * @cond ignore
         */

        /**
         * @brief Variable to store the initial scheduler state.
         */
        state_t state_ = 0;

        /**
         * @endcond
         */

        /**
         * @}
         */
      };

      // ----------------------------------------------------------------------

      /**
       * @brief Scheduler statistics.
       */
      namespace statistics
      {
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES)

        /**
         * @brief Get the total number of context switches.
         * @return Integer with the total number of context switches since
         * scheduler start.
         */
        rtos::statistics::counter_t
        context_switches (void);

        /**
         * @cond ignore
         */

        extern rtos::statistics::counter_t context_switches_;

        /**
         * @endcond
         */

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) */

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)

        /**
         * @brief Get the total duration of all threads.
         * @return Integer with the number of CPU cycles, possibly
         * divided by some prescaller.
         */
        rtos::statistics::duration_t
        cpu_cycles (void);

        /**
         * @cond ignore
         */

#if defined(OS_USE_SMP_SCHEDULER)
        // One per CPU: a CPU's switch charges the time since its own
        // previous switch, not since the last switch of any CPU.
        extern clock::timestamp_t switch_timestamp_[OS_NCPU];
#else
        extern clock::timestamp_t switch_timestamp_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
        extern rtos::statistics::duration_t cpu_cycles_;

        /**
         * @endcond
         */

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */

      } /* namespace statistics */
    } /* namespace scheduler */

    namespace interrupts
    {
      /**
       * @brief Check if the CPU is in handler mode.
       * @par Parameters
       *  None.
       * @retval true Execution is in an exception handler context.
       * @retval false Execution is in a thread context.
       */
      bool
      in_handler_mode (void);

      // ======================================================================

      // TODO: define all levels of critical sections
      // (kernel, real-time(level), complete)

      // TODO: make template, parameter IRQ level

      /**
       * @brief Interrupts critical section
       * [RAII](https://en.wikipedia.org/wiki/Resource_Acquisition_Is_Initialization)
       * helper.
       * @headerfile os.h <cmsis-plus/rtos/os.h>
       */
      class critical_section
      {
      public:
        /**
         * @name Constructors & Destructor
         * @{
         */

        /**
         * @brief Enter an interrupts critical section.
         * @par Parameters
         *  None.
         */
        critical_section ();

        /**
         * @cond ignore
         */

        // The rule of five.
        critical_section (const critical_section&) = delete;
        critical_section (critical_section&&) = delete;
        critical_section&
        operator= (const critical_section&)
            = delete;
        critical_section&
        operator= (critical_section&&)
            = delete;

        /**
         * @endcond
         */

        /**
         * @brief Exit the interrupts critical section.
         */
        ~critical_section ();

        /**
         * @}
         */

      public:
        /**
         * @name Public Member Functions
         * @{
         */

        /**
         * @brief Enter an interrupts critical section.
         * @par Parameters
         *  None.
         * @return The previous value of the interrupts priorities register.
         */
        static state_t
        enter (void);

        /**
         * @brief Exit the interrupts critical section.
         * @param state The value to restore the interrupts priorities
         * register.
         * @par Returns
         *  Nothing.
         */
        static void
        exit (state_t state);

        /**
         * @}
         */

      protected:
        /**
         * @name Private Member Variables
         * @{
         */

        /**
         * @cond ignore
         */

        /**
         * @brief Variable to store the interrupts priorities register.
         */
        const state_t state_;

        /**
         * @endcond
         */

        /**
         * @}
         */
      };

      // ======================================================================

      /**
       * @brief Interrupts critical section
       * [RAII](https://en.wikipedia.org/wiki/Resource_Acquisition_Is_Initialization)
       * helper.
       * @headerfile os.h <cmsis-plus/rtos/os.h>
       */
      class uncritical_section
      {
      public:
        /**
         * @name Constructors & Destructor
         * @{
         */

        /**
         * @brief Enter an interrupts uncritical section.
         * @par Parameters
         *  None.
         */
        uncritical_section ();

        /**
         * @cond ignore
         */

        // The rule of five.
        uncritical_section (const uncritical_section&) = delete;
        uncritical_section (uncritical_section&&) = delete;
        uncritical_section&
        operator= (const uncritical_section&)
            = delete;
        uncritical_section&
        operator= (uncritical_section&&)
            = delete;

        /**
         * @endcond
         */

        /**
         * @brief Exit the interrupts uncritical section.
         */
        ~uncritical_section ();

        /**
         * @}
         */

      public:
        /**
         * @name Public Member Functions
         * @{
         */

        /**
         * @brief Enter interrupts uncritical section.
         * @par Parameters
         *  None.
         * @return The previous value of the interrupts priority register.
         */
        static state_t
        enter (void);

        /**
         * @brief Exit interrupts uncritical section.
         * @param state The value to restore the interrupts priority register.
         * @par Returns
         *  Nothing.
         */
        static void
        exit (state_t state);

        /**
         * @}
         */

      protected:
        /**
         * @name Private Member Variables
         * @{
         */

        /**
         * @cond ignore
         */

        /**
         * @brief Variable to store the interrupts priorities register.
         */
        const state_t state_;

        /**
         * @endcond
         */

        /**
         * @}
         */
      };

      // ======================================================================

      /**
       * @brief Interrupts standard locker.
       * @headerfile os.h <cmsis-plus/rtos/os.h>
       */
      class lockable
      {
      public:
        /**
         * @name Constructors & Destructor
         * @{
         */

        /**
         * @brief Construct an interrupts lock.
         * @par Parameters
         *  None.
         */
        constexpr lockable ();

        /**
         * @brief Destruct the interrupts lock.
         */
        ~lockable ();

        /**
         * @cond ignore
         */

        // The rule of five.
        lockable (const lockable&) = delete;
        lockable (lockable&&) = delete;
        lockable&
        operator= (const lockable&)
            = delete;
        lockable&
        operator= (lockable&&)
            = delete;

        /**
         * @endcond
         */

        /**
         * @}
         */

      public:
        /**
         * @name Public Member Functions
         * @{
         */

        /**
         * @brief Lock the interrupts.
         * @par Parameters
         *  None.
         * @par Returns
         *  Nothing.
         */
        void
        lock (void);

        /**
         * @brief Try to lock the interrupts.
         * @par Parameters
         *  None.
         * @retval true The interrupts were locked.
         */
        bool
        try_lock (void);

        /**
         * @brief Unlock the interrupts.
         * @par Parameters
         *  None.
         * @par Returns
         *  Nothing.
         */
        void
        unlock (void);

        /**
         * @}
         */

      protected:
        /**
         * @name Private Member Variables
         * @{
         */

        /**
         * @cond ignore
         */

        /**
         * @brief Variable to store the interrupts priorities register.
         */
        state_t state_;

        /**
         * @endcond
         */

        /**
         * @}
         */
      };

    } /* namespace interrupts */
  } /* namespace rtos */
} /* namespace os */

// ===== Inline & template implementations ====================================

namespace os
{
  namespace rtos
  {
    namespace scheduler
    {
      /**
       * @details
       * Check if the scheduler was started, i.e. if scheduler::start()
       * was called.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline bool
      started (void)
      {
        return is_started_;
      }

      /**
       * @details
       * Check if the scheduler preemption is enabled.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline bool
      preemptive (void)
      {
#if !defined(OS_USE_RTOS_PORT_SCHEDULER)
        return is_preemptive_;
#else
        return port::scheduler::preemptive ();
#endif
      }

      /**
       * @details
       * Set when a context switch is requested, and cleared by the port when
       * the switch is done.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline bool __attribute__ ((always_inline))
      is_reschedule_pending (void)
      {
#if defined(OS_USE_SMP_SCHEDULER)
        return internal_is_reschedule_pending_[port_cpu_id ()];
#else
        return internal_is_reschedule_pending_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      }

      /**
       * @cond ignore
       */

      inline void __attribute__ ((always_inline))
      internal_set_reschedule_pending (void)
      {
#if defined(OS_USE_SMP_SCHEDULER)
        internal_is_reschedule_pending_[port_cpu_id ()] = true;
#else
        internal_is_reschedule_pending_ = true;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      }

      inline void __attribute__ ((always_inline))
      internal_clear_reschedule_pending (void)
      {
#if defined(OS_USE_SMP_SCHEDULER)
        internal_is_reschedule_pending_[port_cpu_id ()] = false;
#else
        internal_is_reschedule_pending_ = false;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      }

      /**
       * @endcond
       */

#if !defined(OS_USE_RTOS_PORT_SCHEDULER)

      /**
       * @cond ignore
       */

      inline bool __attribute__ ((always_inline))
      internal_is_any_thread_ready (void)
      {
        return !ready_threads_list_.empty ();
      }

      /**
       * @details
       * POSIX places the running thread at the tail of the list of its
       * priority only when it yields, or when its time slice expires; when
       * it is preempted, it is placed at the head, and continues before the
       * other threads of its priority. The request is consumed by the next
       * context switch, in `internal_switch_threads()`.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline void __attribute__ ((always_inline))
      internal_request_rotation (void)
      {
#if defined(OS_USE_SMP_SCHEDULER)
        internal_is_rotation_requested_[port_cpu_id ()] = true;
#else
        internal_is_rotation_requested_ = true;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      }

      /**
       * @endcond
       */

      /**
       * @details
       * Return the variable set by the context switches. Before the
       * scheduler is started, it refers to the last thread created, or,
       * before the first one, to an internal object, which is not a
       * thread.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline thread* __attribute__ ((always_inline))
      current_thread (void)
      {
#if defined(OS_USE_SMP_SCHEDULER)
        // Read the core id and that core's current thread with this core's
        // interrupts masked. With them enabled, a preemption between the
        // two reads can move the caller to another core, and it would get
        // back the thread now running on the core it left. The interrupts
        // critical section also takes the kernel lock, recursively, so a
        // caller already inside one pays nothing more.
        interrupts::critical_section ics;
        return current_thread_[port_cpu_id ()];
#else
        return current_thread_;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      }

      /**
       * @cond ignore
       */

      inline void __attribute__ ((always_inline))
      internal_set_current_thread (thread* th)
      {
#if defined(OS_USE_SMP_SCHEDULER)
        current_thread_[port_cpu_id ()] = th;
#else
        current_thread_ = th;
#endif /* defined(OS_USE_SMP_SCHEDULER) */
      }

      /**
       * @endcond
       */

#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

      /**
       * @details
       * Check if the scheduler is locked on the current thread or
       * is switching threads from the ready list.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline bool
      locked (void)
      {
        return port::scheduler::locked ();
      }

      /**
       * @details
       * Lock the scheduler and remember the initial scheduler state.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline critical_section::critical_section () : state_ (lock ())
      {
#if defined(OS_TRACE_RTOS_SCHEDULER)
        trace::printf ("{C ");
#endif
      }

      /**
       * @details
       * Restore the initial scheduler state and possibly unlock
       * the scheduler.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline critical_section::~critical_section ()
      {
#if defined(OS_TRACE_RTOS_SCHEDULER)
        trace::printf (" C}");
#endif
        locked (state_);
      }

      /**
       * @details
       * Lock the scheduler and remember the initial scheduler state.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline uncritical_section::uncritical_section () : state_ (unlock ())
      {
#if defined(OS_TRACE_RTOS_SCHEDULER)
        trace::printf ("{U ");
#endif
      }

      /**
       * @details
       * Restore the initial scheduler state and possibly unlock
       * the scheduler.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline uncritical_section::~uncritical_section ()
      {
#if defined(OS_TRACE_RTOS_SCHEDULER)
        trace::printf (" U}");
#endif
        locked (state_);
      }

      /**
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      constexpr lockable::lockable () : state_ (port::scheduler::state::init)
      {
      }

      /**
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline lockable::~lockable ()
      {
      }

      /**
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline void
      lockable::lock (void)
      {
        state_ = scheduler::lock ();
      }

      /**
       * @details
       * Somehow redundant, since the lock will always succeed;
       * but used to meet the lockableable requirements.
       *
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline bool
      lockable::try_lock (void)
      {
        state_ = scheduler::lock ();
        return true;
      }

      /**
       * @warning Cannot be invoked from Interrupt Service Routines.
       */
      inline void
      lockable::unlock (void)
      {
        scheduler::locked (state_);
      }

      // ======================================================================

        /**
         * @brief The kernel's own critical section.
         *
         * @details
         * What the kernel's code takes to keep its shared data -- the heap,
         * the objects' internals -- consistent. On a port that defines
         * `OS_HAS_PORT_KERNEL_LOCK` it is the port's kernel lock (on the SMP
         * ports: interrupts masked on the core and the kernel spinlock
         * held), apart from the application's `scheduler::critical_section`,
         * which then only stops this core's thread switches. Elsewhere it is
         * the scheduler lock, as before.
         *
         * @warning Cannot be invoked from Interrupt Service Routines.
         */
        class kernel_critical_section
        {
        public:
          kernel_critical_section ();
          ~kernel_critical_section ();

          kernel_critical_section (const kernel_critical_section&) = delete;
          kernel_critical_section (kernel_critical_section&&) = delete;
          kernel_critical_section&
          operator= (const kernel_critical_section&)
              = delete;
          kernel_critical_section&
          operator= (kernel_critical_section&&)
              = delete;

        private:
          const state_t state_;
        };

        /**
         * @brief The kernel's critical section released until the end of
         * this scope (where kernel code inside one must let a switch
         * happen: a yield, a priority change), then restored.
         */
        class kernel_uncritical_section
        {
        public:
          kernel_uncritical_section ();
          ~kernel_uncritical_section ();

          kernel_uncritical_section (const kernel_uncritical_section&) = delete;
          kernel_uncritical_section (kernel_uncritical_section&&) = delete;
          kernel_uncritical_section&
          operator= (const kernel_uncritical_section&)
              = delete;
          kernel_uncritical_section&
          operator= (kernel_uncritical_section&&)
              = delete;

        private:
          const state_t state_;
        };

        /**
         * @brief The kernel's own critical section as a lockable (the
         * allocators' lock).
         */
        class kernel_lockable
        {
        public:
          void
          lock (void);

          bool
          try_lock (void);

          void
          unlock (void);

        private:
          state_t state_ = 0;
        };

#if defined(OS_HAS_PORT_KERNEL_LOCK)
        inline kernel_critical_section::kernel_critical_section ()
            : state_ (port::scheduler::kernel_lock ())
        {
        }

        inline kernel_critical_section::~kernel_critical_section ()
        {
          port::scheduler::kernel_locked (state_);
          // A switch requested inside the section was deferred by
          // internal_reschedule(), since the port reports the scheduler
          // locked while the kernel lock is held; perform it now.
          internal_reschedule_if_pending ();
        }

        inline kernel_uncritical_section::kernel_uncritical_section ()
            : state_ (port::scheduler::kernel_locked (port::scheduler::state::unlocked))
        {
        }

        inline kernel_uncritical_section::~kernel_uncritical_section ()
        {
          port::scheduler::kernel_locked (state_);
        }

        inline void
        kernel_lockable::lock (void)
        {
          state_ = port::scheduler::kernel_lock ();
        }

        inline bool
        kernel_lockable::try_lock (void)
        {
          state_ = port::scheduler::kernel_lock ();
          return true;
        }

        inline void
        kernel_lockable::unlock (void)
        {
          port::scheduler::kernel_locked (state_);
          // A switch requested inside the section was deferred by
          // internal_reschedule(), since the port reports the scheduler
          // locked while the kernel lock is held; perform it now.
          internal_reschedule_if_pending ();
        }
#else
        inline kernel_critical_section::kernel_critical_section ()
            : state_ (scheduler::lock ())
        {
        }

        inline kernel_critical_section::~kernel_critical_section ()
        {
          scheduler::locked (state_);
        }

        inline kernel_uncritical_section::kernel_uncritical_section ()
            : state_ (scheduler::unlock ())
        {
        }

        inline kernel_uncritical_section::~kernel_uncritical_section ()
        {
          scheduler::locked (state_);
        }

        inline void
        kernel_lockable::lock (void)
        {
          state_ = scheduler::lock ();
        }

        inline bool
        kernel_lockable::try_lock (void)
        {
          state_ = scheduler::lock ();
          return true;
        }

        inline void
        kernel_lockable::unlock (void)
        {
          scheduler::locked (state_);
        }
#endif

      namespace statistics
      {
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES)

        /**
         * @details
         * Each time the scheduler performs a context switch, it increments
         * the thread counter and the scheduler total counter.
         *
         * This value can be used together with the corresponding
         * thread function, to compute percentages.
         *
         * @note This function is available only when
         * @ref OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES
         * is defined.
         *
         * @note Can be invoked from Interrupt Service Routines.
         */
        inline rtos::statistics::counter_t
        context_switches (void)
        {
          return context_switches_;
        }

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) */

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)

        /**
         * @details
         * For Cortex-M ports, this value is usually derived from
         * the clock that drives the SysTick, which most of the times
         * is the system clock.
         *
         * This value can be used together with the corresponding
         * thread function, to compute percentages.
         *
         * @note This function is available only when
         * @ref OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES
         * is defined.
         *
         * @note Can be invoked from Interrupt Service Routines.
         */
        inline rtos::statistics::duration_t
        cpu_cycles (void)
        {
          return cpu_cycles_;
        }

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) \
    || defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)

        /**
         * @details
         * This function sets all statistic counters to zero.
         *
         * @note This function is available only when
         * @ref OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES
         * or
         * @ref OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES
         * is/are defined.
         *
         * @note Can be invoked from Interrupt Service Routines.
         */
        inline void
        clear (void)
        {
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES)
          context_switches_ = 0;
#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) */

#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES)
          cpu_cycles_ = 0;
#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */
        }

#endif /* defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CONTEXT_SWITCHES) \
  || defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) */

      } /* namespace statistics */

    } /* namespace scheduler */

    // ========================================================================

    namespace interrupts
    {
      /**
       * @note Can be invoked from Interrupt Service Routines (obviously).
       */
      inline bool __attribute__ ((always_inline))
      in_handler_mode (void)
      {
        return port::interrupts::in_handler_mode ();
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline __attribute__ ((always_inline))
      critical_section::critical_section ()
          : state_ (enter ())
      {
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline __attribute__ ((always_inline))
      critical_section::~critical_section ()
      {
        exit (state_);
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline state_t __attribute__ ((always_inline))
      critical_section::enter (void)
      {
        return port::interrupts::critical_section::enter ();
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline void __attribute__ ((always_inline))
      critical_section::exit (state_t state)
      {
        port::interrupts::critical_section::exit (state);
      }

      // ======================================================================

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline __attribute__ ((always_inline))
      uncritical_section::uncritical_section ()
          : state_ (enter ())
      {
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline __attribute__ ((always_inline))
      uncritical_section::~uncritical_section ()
      {
        exit (state_);
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline state_t __attribute__ ((always_inline))
      uncritical_section::enter (void)
      {
        return port::interrupts::uncritical_section::enter ();
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline void __attribute__ ((always_inline))
      uncritical_section::exit (state_t state)
      {
        port::interrupts::uncritical_section::exit (state);
      }

      // ======================================================================

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      constexpr lockable::lockable () : state_ (port::interrupts::state::init)
      {
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline __attribute__ ((always_inline)) lockable::~lockable ()
      {
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline void __attribute__ ((always_inline))
      lockable::lock (void)
      {
        state_ = critical_section::enter ();
      }

      /**
       * @details
       * Somehow redundant, since the lock will always succeed;
       * but used to meet the Lockable requirements.
       *
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline bool __attribute__ ((always_inline))
      lockable::try_lock (void)
      {
        state_ = critical_section::enter ();
        return true;
      }

      /**
       * @note Can be invoked from Interrupt Service Routines.
       */
      inline void __attribute__ ((always_inline))
      lockable::unlock (void)
      {
        critical_section::exit (state_);
      }

      // ======================================================================
    } // namespace interrupts

  } /* namespace rtos */
} /* namespace os */

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

#endif /* __cplusplus */

// ----------------------------------------------------------------------------

#endif /* CMSIS_PLUS_RTOS_OS_SCHED_H_ */
