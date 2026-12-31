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

#include <new>

#if !defined(OS_DISABLE_WAIT_FOR_INTERRUPT) \
    && (defined(OS_INCLUDE_INSTRUMENTATION) \
        || defined(OS_USE_TRACE_SEGGER_RTT) \
        || defined(SEGGER_SYSVIEW_VERSION))
// Instrumentation and SEGGER RTT (for trace or SystemView) need the
// debugger to read the RAM buffers continuously, so the core must not
// enter WFI.
#define OS_DISABLE_WAIT_FOR_INTERRUPT (1)
#endif

// ----------------------------------------------------------------------------

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif

// ----------------------------------------------------------------------------

using namespace os;
using namespace os::rtos;

// ----------------------------------------------------------------------------

void*
os_idle (thread::func_args_t args);

// os-thread.h
// void
// os_rtos_idle_actions (void);

/**
 * @details
 * The hook must check an application specific condition to determine
 * if it is required to enter a power saving mode, and, if necessary,
 * actually enter the desired power saving mode.
 *
 * The application must ensure that all interrupts associated with
 * the external events used to awake the device are enabled. Usually
 * the RTC is used for this purpose, but other devices too, like USB,
 * GPIO pins, etc may be used to end the power saving mode.
 *
 * This function is executed by the idle thread on each iteration,
 * and must limit complexity to reasonably levels.
 *
 * If the user function decides not to enter a power saving mode,
 * it must return `false`, which will make the idle thread proceed as
 * usual, by entering a shallow sleep waiting for the next interrupt.
 */
bool __attribute__ ((weak))
os_rtos_idle_enter_power_saving_mode_hook (void)
{
  return false;
}

void __attribute__ ((weak))
os_rtos_idle_actions (void)
{
  using namespace os;

  while (!scheduler::terminated_threads_list_.empty ())
    {
      {
        // ----- Enter critical section ---------------------------------------
        // Claim and destroy the thread as one step for this CPU's
        // scheduler, as kill() does. Otherwise a higher priority thread
        // could preempt idle half-way through internal_destroy_(), find
        // the thread `destroying` in kill() and wait for idle, which
        // would not run again while that thread is ready. Interrupts
        // remain enabled; a context switch requested meanwhile is
        // performed by the yield() below.
        scheduler::critical_section scs;

        internal::waiting_thread_node* node;
        {
          // ----- Enter critical section -------------------------------------
          interrupts::critical_section ics;
          // The test of the loop condition is not protected; before the
          // scheduler was locked, another thread may have preempted idle
          // and destroyed the thread, for example in join().
          if (scheduler::terminated_threads_list_.empty ())
            {
              break;
            }
          node = const_cast<internal::waiting_thread_node*> (
              scheduler::terminated_threads_list_.head ());
          thread* th = node->thread_;
#if defined(OS_USE_SMP_SCHEDULER)
          // A thread links itself here in internal_exit_() and only then
          // switches away, so on SMP it may still be running on another
          // CPU. Destroying it now frees the stack that CPU is executing
          // on, and lets the joiner delete the object under it. Reap it
          // only once no CPU has it current and its context has been saved
          // -- the same rule internal_switch_threads() applies to the ready
          // list -- and otherwise leave it linked for the next idle pass.
          bool live = (__atomic_load_n (&th->context_.port_.stack_ptr,
                                         __ATOMIC_ACQUIRE)
                       == nullptr);
          for (unsigned c = 0; c < OS_NCPU && !live; ++c)
            {
              live = (__atomic_load_n (&scheduler::current_thread_[c],
                                       __ATOMIC_ACQUIRE)
                      == th);
            }
          if (live)
            {
              break; // still live on a CPU; reap it on the next pass
            }
#endif /* defined(OS_USE_SMP_SCHEDULER) */
          if (th->state_ == thread::state::destroying
              || th->state_ == thread::state::destroyed)
            {
              node->unlink ();
              continue;
            }
          th->state_ = thread::state::destroying;
          node->unlink ();
          // ----- Exit critical section --------------------------------------
        }

        // Before the context and the stack are destroyed, see
        // `thread::kill()`.
        internal::thread_destroy_hook (*node->thread_);

#if defined(OS_HAS_PORT_CONTEXT_DESTROY)
        port::context::destroy (&node->thread_->context_);
#endif
        node->thread_->internal_destroy_ ();
        // ----- Exit critical section ----------------------------------------
      }

      this_thread::yield ();
    }

#if defined(OS_HAS_INTERRUPTS_STACK)
  // Simple test to verify that the interrupts
  // did not underflow the stack.
  assert (rtos::interrupts::stack ()->check_bottom_magic ());
#endif

  // Instrumentation requires permanent access to RAM, therefore
  // the core cannot go to sleep.
  if (!os_rtos_idle_enter_power_saving_mode_hook ())
    {
#if !defined(OS_DISABLE_WAIT_FOR_INTERRUPT)
      port::scheduler::wait_for_interrupt ();
#endif
    }
}

#if !defined(OS_USE_RTOS_PORT_SCHEDULER) || defined(__DOXYGEN__)

/**
 * @cond ignore
 */
extern thread* os_idle_thread;

thread* os_idle_thread;

#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wmissing-variable-declarations"
#endif

#if defined(OS_USE_SMP_SCHEDULER)

// SMP: exit() must not destroy the idle thread. exit() runs the static
// destructors on whichever core the calling thread is on; when that is not
// core 0, core 0's idle thread is the thread running there, and nothing else
// can replace it, so thread::kill() waits for it for ever (seen on the
// Luckfox Lyra: smp_test_int2's main thread exits on core 1). The secondary
// cores' idle threads are never destroyed either. The storage is therefore
// not an object with a destructor: the thread is constructed into it by
// os_startup_create_thread_idle() (or allocated, with dynamic memory) and
// lives until the end of the run. Single-core builds keep upstream's code.

#if defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS)

alignas (thread_inclusive<OS_INTEGER_RTOS_IDLE_STACK_SIZE_BYTES>) static char
    os_idle_thread_storage_[sizeof (
        thread_inclusive<OS_INTEGER_RTOS_IDLE_STACK_SIZE_BYTES>)];

#endif /* defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS) */

#elif defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS)

static thread_inclusive<OS_INTEGER_RTOS_IDLE_STACK_SIZE_BYTES> os_idle_thread_{
  "idle", os_idle, nullptr
};

#else

static std::unique_ptr<thread> os_idle_thread_;

#endif /* defined(OS_USE_SMP_SCHEDULER) */

#pragma GCC diagnostic pop

void __attribute__ ((weak))
os_startup_create_thread_idle (void)
{
#if defined(OS_USE_SMP_SCHEDULER)

#if defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS)

  // Constructed in place; never destroyed (see above).
  os_idle_thread = new (os_idle_thread_storage_)
      thread_inclusive<OS_INTEGER_RTOS_IDLE_STACK_SIZE_BYTES>{ "idle", os_idle,
                                                               nullptr };

#else

  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = OS_INTEGER_RTOS_IDLE_STACK_SIZE_BYTES;

  // Allocated; never deleted (see above).
  os_idle_thread = new thread ("idle", os_idle, nullptr, attr);

#endif /* defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS) */

#elif defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS)

  // The thread object instance was created by the static constructors.
  os_idle_thread = &os_idle_thread_;

#else

  thread::attributes attr = thread::initializer;
  attr.th_stack_size_bytes = OS_INTEGER_RTOS_IDLE_STACK_SIZE_BYTES;

  // No need for an explicit delete, it is deallocated by the unique_ptr.
  os_idle_thread_
      = std::unique_ptr<thread> (new thread ("idle", os_idle, nullptr, attr));

  os_idle_thread = os_idle_thread_.get ();

#endif /* defined(OS_EXCLUDE_DYNAMIC_MEMORY_ALLOCATIONS) */
}

void*
os_idle (thread::func_args_t args __attribute__ ((unused)))
{

  // The thread was created with the default priority, and the
  // idle thread must run with th lowest possible priority.

#if defined(OS_BOOL_RTOS_THREAD_IDLE_PRIORITY_BELOW_IDLE) \
    && (OS_BOOL_RTOS_THREAD_IDLE_PRIORITY_BELOW_IDLE)
  // The CMSIS RTOS validator creates threads with `priority::idle`,
  // so, to be sure that the system idle thread has the lowest priority,
  // go one step below the idle priority.
  this_thread::thread ().priority (thread::priority::idle - 1);
#else
  this_thread::thread ().priority (thread::priority::idle);
#endif

  while (true)
    {
      os_rtos_idle_actions ();

      // The idle thread has the lowest priority and is not in the ready
      // list while it runs, so yield only if some thread is ready.
      //
      // This is needed: in cooperative mode, and on ports that do not
      // switch context from the tick handler (POSIX), a thread resumed
      // by an interrupt can start only when idle yields.
      //
      // The test also avoids a yield (and its instrumentation event and
      // context switch request) on each iteration when nothing is ready,
      // which matters when WFI is disabled and idle spins.
      //
      // Note: testing `head() != tail()` is not equivalent; it is false
      // when exactly one thread is ready.
      if (scheduler::internal_is_any_thread_ready ())
        {
          this_thread::yield ();
        }
    }
}

/**
 * @endcond
 */
#endif /* !defined(OS_USE_RTOS_PORT_SCHEDULER) */

// ----------------------------------------------------------------------------
