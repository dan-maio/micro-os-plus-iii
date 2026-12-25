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

#include <cmsis-plus/posix-layer/sched.h>
#include <cmsis-plus/posix-layer/mqueue.h>
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/posix-layer/unistd.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdio>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#pragma clang diagnostic ignored "-Wpadded"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wreserved-macro-identifier"
#elif defined(__GNUC__) // GCC only, since Clang is handled above.
#pragma GCC diagnostic ignored "-Wredundant-tags"
#endif // defined(__clang__)

namespace
{
  /**
   * @brief The version of the standard of the options which are provided.
   */
  constexpr long posix_version = 200809L;

  /**
   * @brief The machine reported by `uname()`.
   */
  constexpr char machine_name[] =
#if defined(__aarch64__)
      "aarch64";
#elif defined(__arm__)
      "arm";
#elif defined(__riscv)
      "riscv";
#elif defined(__x86_64__)
      "x86_64";
#else
      "unknown";
#endif
} // namespace

// ----------------------------------------------------------------------------

extern "C"
{
  /**
   * @brief Yield the processor.
   * @retval 0 Always.
   *
   * @details
   * The calling thread goes to the end of the list of the ready threads
   * of its priority. Cannot be invoked from interrupt handlers.
   */
  int
  __posix_sched_yield (void)
  {
    rtos::this_thread::yield ();
    return 0;
  }

  /**
   * @brief Get the largest priority of a policy.
   * @param [in] policy The policy, `SCHED_OTHER`, `SCHED_FIFO`, or
   *  `SCHED_RR`.
   * @return The priority, or `-1` with `errno` set to `EINVAL`.
   *
   * @details
   * The priorities are those of the core, so the range is much wider than
   * the 32 values that POSIX requires.
   */
  int
  __posix_sched_get_priority_max (int policy)
  {
    if (policy != __POSIX_SCHED_OTHER && policy != __POSIX_SCHED_FIFO
        && policy != __POSIX_SCHED_RR)
      {
        errno = EINVAL;
        return -1;
      }

    return __POSIX_SCHED_PRIORITY_MAX;
  }

  /**
   * @brief Get the smallest priority of a policy.
   * @param [in] policy The policy, `SCHED_OTHER`, `SCHED_FIFO`, or
   *  `SCHED_RR`.
   * @return The priority, or `-1` with `errno` set to `EINVAL`.
   */
  int
  __posix_sched_get_priority_min (int policy)
  {
    if (policy != __POSIX_SCHED_OTHER && policy != __POSIX_SCHED_FIFO
        && policy != __POSIX_SCHED_RR)
      {
        errno = EINVAL;
        return -1;
      }

    return __POSIX_SCHED_PRIORITY_MIN;
  }

  /**
   * @brief Get the time slice of the round robin policy.
   * @param [in] pid Must be zero, the calling process.
   * @param [out] interval Pointer where to store the time slice.
   * @retval 0 The time slice was stored.
   * @retval -1 `errno` is `EINVAL` if the pointer is null, or `ESRCH` if
   *  the process is not zero.
   *
   * @details
   * The time slice is one tick of the system clock.
   */
  int
  __posix_sched_rr_get_interval (pid_t pid, timespec* interval)
  {
    if (interval == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    if (pid != 0)
      {
        errno = ESRCH;
        return -1;
      }

    __posix_ticks_to_timespec (1, interval);
    return 0;
  }

  /**
   * @brief `mq_open()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  __posix_mqd_t
  __posix_mq_open (const char* name __attribute__ ((unused)),
                   int oflag __attribute__ ((unused)), ...)
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_close()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_close (__posix_mqd_t mqdes __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_unlink()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_unlink (const char* name __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_getattr()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_getattr (__posix_mqd_t mqdes __attribute__ ((unused)),
                      struct __posix_mq_attr* mqstat __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_setattr()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_setattr (__posix_mqd_t mqdes __attribute__ ((unused)),
                      const struct __posix_mq_attr* mqstat
                      __attribute__ ((unused)),
                      struct __posix_mq_attr* omqstat __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_send()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_send (__posix_mqd_t mqdes __attribute__ ((unused)),
                   const char* msg_ptr __attribute__ ((unused)),
                   size_t msg_len __attribute__ ((unused)),
                   unsigned msg_prio __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_receive()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  ssize_t
  __posix_mq_receive (__posix_mqd_t mqdes __attribute__ ((unused)),
                      char* msg_ptr __attribute__ ((unused)),
                      size_t msg_len __attribute__ ((unused)),
                      unsigned* msg_prio __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_timedsend()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_timedsend (__posix_mqd_t mqdes __attribute__ ((unused)),
                        const char* msg_ptr __attribute__ ((unused)),
                        size_t msg_len __attribute__ ((unused)),
                        unsigned msg_prio __attribute__ ((unused)),
                        const struct timespec* abstime
                        __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_timedreceive()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  ssize_t
  __posix_mq_timedreceive (__posix_mqd_t mqdes __attribute__ ((unused)),
                           char* msg_ptr __attribute__ ((unused)),
                           size_t msg_len __attribute__ ((unused)),
                           unsigned* msg_prio __attribute__ ((unused)),
                           const struct timespec* abstime
                           __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief `mq_notify()`; not implemented.
   * @return Always -1, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mq_notify (__posix_mqd_t mqdes __attribute__ ((unused)),
                     const struct sigevent* notification
                     __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Lock a range of memory; not implemented.
   * @param [in] addr The start of the range.
   * @param [in] len The length of the range.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mlock (const void* addr __attribute__ ((unused)),
                 size_t len __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Unlock a range of memory; not implemented.
   * @param [in] addr The start of the range.
   * @param [in] len The length of the range.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_munlock (const void* addr __attribute__ ((unused)),
                   size_t len __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Lock all the memory of the process; not implemented.
   * @param [in] flags `MCL_CURRENT` and/or `MCL_FUTURE`.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_mlockall (int flags __attribute__ ((unused)))
  {
    errno = ENOSYS;
    return -1;
  }

  /**
   * @brief Unlock all the memory of the process; not implemented.
   * @retval -1 Always, with `errno` set to `ENOSYS`.
   */
  int
  __posix_munlockall (void)
  {
    errno = ENOSYS;
    return -1;
  }

  long
  __posix_sysconf (int name)
  {
    switch (name)
      {
#if defined(_SC_THREADS)
      case _SC_THREADS:
        return posix_version;
#endif
#if defined(_SC_THREAD_ATTR_STACKADDR)
      case _SC_THREAD_ATTR_STACKADDR:
        return posix_version;
#endif
#if defined(_SC_THREAD_ATTR_STACKSIZE)
      case _SC_THREAD_ATTR_STACKSIZE:
        return posix_version;
#endif
#if defined(_SC_THREAD_PRIORITY_SCHEDULING)
      case _SC_THREAD_PRIORITY_SCHEDULING:
        return posix_version;
#endif
#if defined(_SC_THREAD_PRIO_INHERIT)
      case _SC_THREAD_PRIO_INHERIT:
        return posix_version;
#endif
#if defined(_SC_THREAD_PRIO_PROTECT)
      case _SC_THREAD_PRIO_PROTECT:
        return posix_version;
#endif
#if defined(_SC_SEMAPHORES)
      case _SC_SEMAPHORES:
        return posix_version;
#endif
#if defined(_SC_TIMERS)
      case _SC_TIMERS:
        return posix_version;
#endif
#if defined(_SC_TIMEOUTS)
      case _SC_TIMEOUTS:
        return posix_version;
#endif
#if defined(_SC_CLOCK_SELECTION)
      case _SC_CLOCK_SELECTION:
        return posix_version;
#endif
#if defined(_SC_MONOTONIC_CLOCK)
      case _SC_MONOTONIC_CLOCK:
        return posix_version;
#endif
#if defined(_SC_BARRIERS)
      case _SC_BARRIERS:
        return posix_version;
#endif
#if defined(_SC_READER_WRITER_LOCKS)
      case _SC_READER_WRITER_LOCKS:
        return posix_version;
#endif
#if defined(_SC_SPIN_LOCKS)
      case _SC_SPIN_LOCKS:
        return posix_version;
#endif
#if defined(_SC_VERSION)
      case _SC_VERSION:
        return posix_version;
#endif

#if defined(_SC_THREAD_CPUTIME)
      case _SC_THREAD_CPUTIME:
#if defined(OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES) \
    && !defined(OS_USE_RTOS_PORT_SCHEDULER)
        return posix_version;
#else
        return -1;
#endif
#endif

        // The options which are missing.
#if defined(_SC_CPUTIME)
      case _SC_CPUTIME:
#endif
#if defined(_SC_MEMLOCK)
      case _SC_MEMLOCK:
#endif
#if defined(_SC_MEMLOCK_RANGE)
      case _SC_MEMLOCK_RANGE:
#endif
#if defined(_SC_MEMORY_PROTECTION)
      case _SC_MEMORY_PROTECTION:
#endif
#if defined(_SC_MESSAGE_PASSING)
      case _SC_MESSAGE_PASSING:
#endif
#if defined(_SC_MAPPED_FILES)
      case _SC_MAPPED_FILES:
#endif
#if defined(_SC_SHARED_MEMORY_OBJECTS)
      case _SC_SHARED_MEMORY_OBJECTS:
#endif
#if defined(_SC_REALTIME_SIGNALS)
      case _SC_REALTIME_SIGNALS:
#endif
#if defined(_SC_SPORADIC_SERVER)
      case _SC_SPORADIC_SERVER:
#endif
#if defined(_SC_THREAD_SPORADIC_SERVER)
      case _SC_THREAD_SPORADIC_SERVER:
#endif
#if defined(_SC_ASYNCHRONOUS_IO)
      case _SC_ASYNCHRONOUS_IO:
#endif
#if defined(_SC_PRIORITIZED_IO)
      case _SC_PRIORITIZED_IO:
#endif
#if defined(_SC_SYNCHRONIZED_IO)
      case _SC_SYNCHRONIZED_IO:
#endif
#if defined(_SC_FSYNC)
      case _SC_FSYNC:
#endif
#if defined(_SC_THREAD_PROCESS_SHARED)
      case _SC_THREAD_PROCESS_SHARED:
#endif
        // The limits without a fixed value.
#if defined(_SC_SEM_NSEMS_MAX)
      case _SC_SEM_NSEMS_MAX:
#endif
#if defined(_SC_TIMER_MAX)
      case _SC_TIMER_MAX:
#endif
#if defined(_SC_THREAD_THREADS_MAX)
      case _SC_THREAD_THREADS_MAX:
#endif
#if defined(_SC_OPEN_MAX)
      case _SC_OPEN_MAX:
#endif
#if defined(_SC_SIGQUEUE_MAX)
      case _SC_SIGQUEUE_MAX:
#endif
#if defined(_SC_RTSIG_MAX)
      case _SC_RTSIG_MAX:
#endif
#if defined(_SC_MQ_OPEN_MAX)
      case _SC_MQ_OPEN_MAX:
#endif
#if defined(_SC_MQ_PRIO_MAX)
      case _SC_MQ_PRIO_MAX:
#endif
#if defined(_SC_SS_REPL_MAX)
      case _SC_SS_REPL_MAX:
#endif
        return -1;

#if defined(_SC_CLK_TCK)
      case _SC_CLK_TCK:
        return static_cast<long> (rtos::clock_systick::frequency_hz);
#endif
#if defined(_SC_DELAYTIMER_MAX)
      case _SC_DELAYTIMER_MAX:
        return __POSIX_DELAYTIMER_MAX;
#endif
#if defined(_SC_SEM_VALUE_MAX)
      case _SC_SEM_VALUE_MAX:
        return __POSIX_SEM_VALUE_MAX;
#endif
#if defined(_SC_THREAD_DESTRUCTOR_ITERATIONS)
      case _SC_THREAD_DESTRUCTOR_ITERATIONS:
        return __POSIX_PTHREAD_DESTRUCTOR_ITERATIONS;
#endif
#if defined(_SC_THREAD_KEYS_MAX)
      case _SC_THREAD_KEYS_MAX:
        return OS_INTEGER_POSIX_LAYER_KEYS_MAX;
#endif
#if defined(_SC_THREAD_STACK_MIN)
      case _SC_THREAD_STACK_MIN:
        return __POSIX_PTHREAD_STACK_MIN;
#endif
#if defined(_SC_NPROCESSORS_CONF)
      case _SC_NPROCESSORS_CONF:
        return 1;
#endif
#if defined(_SC_NPROCESSORS_ONLN)
      case _SC_NPROCESSORS_ONLN:
        return 1;
#endif

        // The value of newlib.
#if defined(_SC_PAGESIZE)
      case _SC_PAGESIZE:
        return 4096;
#endif

      default:
        errno = EINVAL;
        return -1;
      }
  }

  size_t
  __posix_confstr (int name, char* buf, size_t len)
  {
    const bool known = name == _CS_PATH;
    // No string has a value, so the buffer is not written.
    static_cast<void> (buf);
    static_cast<void> (len);
    if (!known)
      {
        errno = EINVAL;
      }
    return 0;
  }

  int
  __posix_uname (struct utsname* name)
  {
    if (name == nullptr)
      {
        errno = EFAULT;
        return -1;
      }

    // The members may be shorter than the strings.
    std::snprintf (name->sysname, sizeof (name->sysname), "micro-os-plus");
    std::snprintf (name->nodename, sizeof (name->nodename), "localhost");
    std::snprintf (name->release, sizeof (name->release), "%s",
                   OS_STRING_RTOS_IMPL_VERSION);
    std::snprintf (name->version, sizeof (name->version), "IIIe");
    std::snprintf (name->machine, sizeof (name->machine), "%s", machine_name);
    return 0;
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/sched-aliases.h>
#include <cmsis-plus/posix-layer/aliases/mqueue-aliases.h>
#include <cmsis-plus/posix-layer/aliases/unistd-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
