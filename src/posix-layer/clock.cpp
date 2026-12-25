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
#include <cmsis-plus/posix-layer/time.h>
#include <cmsis-plus/rtos/os.h>

#include <cerrno>
#include <cstdint>
#include <limits>

// ----------------------------------------------------------------------------

#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wc++98-compat"
#endif // defined(__clang__)

// ----------------------------------------------------------------------------

#if defined(__GNUC__) && !defined(__clang__) // GCC only.
// The casts are needed where the types have other sizes (32-bit targets).
#pragma GCC diagnostic ignored "-Wuseless-cast"
#endif // defined(__GNUC__) && !defined(__clang__)

// ----------------------------------------------------------------------------

using namespace os;

#if defined(OS_IS_CROSS_BUILD)
// The cross builds use the standard names of newlib directly.
static_assert (CLOCK_REALTIME == __POSIX_CLOCK_REALTIME,
               "the clock identifiers must match");
static_assert (CLOCK_MONOTONIC == __POSIX_CLOCK_MONOTONIC,
               "the clock identifiers must match");
#if defined(CLOCK_THREAD_CPUTIME_ID)
static_assert (CLOCK_THREAD_CPUTIME_ID == __POSIX_CLOCK_THREAD_CPUTIME_ID,
               "the clock identifiers must match");
#endif
#endif

namespace
{
  constexpr int64_t nanoseconds_per_second = 1000000000;

  // The offset of `CLOCK_REALTIME`, from `sysclock`; the nanoseconds are
  // always between zero and 999999999, the seconds can be negative.
  int64_t offset_seconds = 0;
  int64_t offset_nanoseconds = 0;
  // The same offset in ticks, rounded down, used by the real-time clock.
  int64_t offset_ticks = 0;
  // False until the offset is taken from the platform, or set.
  bool offset_known = false;

  /**
   * @brief The clock of the absolute waits on `CLOCK_REALTIME`.
   *
   * @details
   * It counts the ticks of `sysclock` since the Epoch. Its waits are in the
   * adjusted list, which is checked at each tick, and when the clock is set.
   */
  class realtime_clock final : public rtos::adjustable_clock
  {
  public:
    realtime_clock () : adjustable_clock{ "posix-realtime" }
    {
    }

    // The ticks are those of `sysclock`, which is already started.
    void
    start (void) override
    {
    }

    timestamp_t
    now (void) override
    {
      rtos::interrupts::critical_section ics;
      const int64_t ticks
          = static_cast<int64_t> (rtos::sysclock.steady_now ()) + offset_ticks;
      return ticks > 0 ? static_cast<timestamp_t> (ticks) : 0;
    }

    /**
     * @brief Wake up the waits whose time was reached.
     * @par Parameters
     *  None.
     * @par Returns
     *  Nothing.
     */
    void
    check (void)
    {
      internal_absolute_list ().check_timestamp (now ());
    }
  };

// As the clocks of the core, a static object; at the end of the application
// its destructor releases the threads and the timers which still wait.
#if defined(__clang__) // Clang only.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#pragma clang diagnostic ignored "-Wglobal-constructors"
#endif // defined(__clang__)

  realtime_clock realtime;

#if defined(__clang__) // Clang only.
#pragma clang diagnostic pop
#endif // defined(__clang__)

  // The time of `sysclock`, as seconds and nanoseconds.
  void
  monotonic_now (int64_t& seconds, int64_t& nanoseconds)
  {
    uint64_t ticks = rtos::sysclock.now ();
    uint64_t f = rtos::clock_systick::frequency_hz;
    seconds = static_cast<int64_t> (ticks / f);
    nanoseconds = static_cast<int64_t> (
        ((ticks % f) * static_cast<uint64_t> (nanoseconds_per_second)) / f);
  }

  void
  normalise (int64_t& seconds, int64_t& nanoseconds)
  {
    if (nanoseconds >= nanoseconds_per_second)
      {
        nanoseconds -= nanoseconds_per_second;
        ++seconds;
      }
    else if (nanoseconds < 0)
      {
        nanoseconds += nanoseconds_per_second;
        --seconds;
      }
  }

  // Set the offset, and compute it in ticks. Called in a critical section.
  void
  set_offset (int64_t seconds, int64_t nanoseconds)
  {
    offset_seconds = seconds;
    offset_nanoseconds = nanoseconds;

    const int64_t f = static_cast<int64_t> (rtos::clock_systick::frequency_hz);
    // Very large offsets are shortened, so that the sums do not overflow.
    const int64_t limit = std::numeric_limits<int64_t>::max () / 4 / f;
    const int64_t s
        = seconds > limit ? limit : (seconds < -limit ? -limit : seconds);
    offset_ticks = s * f + nanoseconds * f / nanoseconds_per_second;
    offset_known = true;
  }

  // Take the initial offset from the time of the platform.
  void
  know_offset (void)
  {
    if (offset_known)
      {
        return;
      }

    // Outside the critical section, since it may ask the host.
    const int64_t platform = __posix_platform_time ();

    rtos::interrupts::critical_section ics;
    if (!offset_known)
      {
        int64_t s;
        int64_t ns;
        monotonic_now (s, ns);
        set_offset (platform - s, 0);
      }
  }

  bool
  is_valid (const timespec* tp)
  {
    return tp != nullptr && tp->tv_nsec >= 0
           && tp->tv_nsec < nanoseconds_per_second;
  }
} // namespace

// ----------------------------------------------------------------------------

#pragma GCC diagnostic push
#if defined(__clang__) // Clang only.
#pragma clang diagnostic ignored "-Wreserved-identifier"
#endif // defined(__clang__)

namespace os
{
  namespace posix_layer
  {
    rtos::clock&
    clock_of (clockid_t clock_id) noexcept
    {
      if (clock_id == __posix_to_clockid (__POSIX_CLOCK_REALTIME))
        {
          return realtime;
        }
      return rtos::sysclock;
    }
  } // namespace posix_layer

  namespace rtos
  {
    namespace internal
    {
      // Replaces the weak definition of the core.
      void
      systick_hook (void)
      {
        realtime.check ();
      }
    } // namespace internal
  } // namespace rtos
} // namespace os

extern "C"
{
  int64_t __attribute__ ((weak))
  __posix_platform_time (void)
  {
    return static_cast<int64_t> (rtos::rtclock.now ());
  }

  int
  __posix_clock_gettime (clockid_t clock_id, timespec* tp)
  {
    if (tp == nullptr)
      {
        errno = EINVAL;
        return -1;
      }

    int64_t s;
    int64_t ns;
    if (clock_id == __POSIX_CLOCK_MONOTONIC)
      {
        monotonic_now (s, ns);
      }
    else if (clock_id == __POSIX_CLOCK_REALTIME)
      {
        know_offset ();

        rtos::interrupts::critical_section ics;
        monotonic_now (s, ns);
        s += offset_seconds;
        ns += offset_nanoseconds;
        normalise (s, ns);
      }
    else
      {
        uint64_t cycles = 0;
        if (!os::posix_layer::thread_cpu_time (static_cast<int> (clock_id),
                                               &cycles))
          {
            errno = EINVAL;
            return -1;
          }
        const uint64_t f = rtos::hrclock.input_clock_frequency_hz ();
        s = static_cast<int64_t> (cycles / f);
        ns = static_cast<int64_t> (
            ((cycles % f) * static_cast<uint64_t> (nanoseconds_per_second))
            / f);
      }

    tp->tv_sec = static_cast<time_t> (s);
    tp->tv_nsec = static_cast<long> (ns);
    return 0;
  }

  int
  __posix_clock_getres (clockid_t clock_id, timespec* res)
  {
    int64_t frequency
        = static_cast<int64_t> (rtos::clock_systick::frequency_hz);
    if (clock_id != __POSIX_CLOCK_MONOTONIC
        && clock_id != __POSIX_CLOCK_REALTIME)
      {
        uint64_t cycles = 0;
        if (!os::posix_layer::thread_cpu_time (static_cast<int> (clock_id),
                                               &cycles))
          {
            errno = EINVAL;
            return -1;
          }
        frequency
            = static_cast<int64_t> (rtos::hrclock.input_clock_frequency_hz ());
      }

    if (res != nullptr)
      {
        res->tv_sec = 0;
        // Not less than the unit of the result.
        res->tv_nsec
            = frequency < nanoseconds_per_second
                  ? static_cast<long> (nanoseconds_per_second / frequency)
                  : 1L;
      }
    return 0;
  }

  int
  __posix_clock_settime (clockid_t clock_id, const timespec* tp)
  {
    if (clock_id != __POSIX_CLOCK_REALTIME || !is_valid (tp))
      {
        errno = EINVAL;
        return -1;
      }

    // The waits and the timers measure the change from the previous value.
    know_offset ();

    int64_t step;
    {
      rtos::interrupts::critical_section ics;
      int64_t s;
      int64_t ns;
      monotonic_now (s, ns);
      s = static_cast<int64_t> (tp->tv_sec) - s;
      ns = static_cast<int64_t> (tp->tv_nsec) - ns;
      normalise (s, ns);

      step = offset_ticks;
      set_offset (s, ns);
      step = offset_ticks - step;
    }

    // POSIX: the absolute waits and timers follow the new value, and those
    // whose time was reached expire at once.
    realtime.check ();
    os::posix_layer::move_realtime_timers (step);
    return 0;
  }

  int
  __posix_timespec_to_timestamp (clockid_t clock_id, const timespec* abstime,
                                 uint64_t* timestamp)
  {
    if (timestamp == nullptr || !is_valid (abstime))
      {
        return EINVAL;
      }

    int64_t s = static_cast<int64_t> (abstime->tv_sec);
    int64_t ns = static_cast<int64_t> (abstime->tv_nsec);

    // The time stamps of `CLOCK_REALTIME` are those of the real-time clock,
    // which counts from the Epoch.
    if (clock_id == __POSIX_CLOCK_REALTIME)
      {
        know_offset ();
      }
    else if (clock_id != __POSIX_CLOCK_MONOTONIC)
      {
        return EINVAL;
      }

    if (s < 0)
      {
        // Before the start.
        *timestamp = 0;
        return 0;
      }

    const uint64_t max_timestamp = std::numeric_limits<uint64_t>::max ();
    const uint64_t f = rtos::clock_systick::frequency_hz;
    const uint64_t sec = static_cast<uint64_t> (s);
    if (sec > (max_timestamp - f) / f)
      {
        *timestamp = max_timestamp;
        return 0;
      }

    // Round up the fraction of a tick.
    const uint64_t n = static_cast<uint64_t> (ns);
    const uint64_t billion = static_cast<uint64_t> (nanoseconds_per_second);
    *timestamp = sec * f + (n * f + billion - 1) / billion;
    return 0;
  }

  int
  __posix_timespec_to_ticks (const timespec* interval, uint64_t* ticks)
  {
    if (ticks == nullptr || !is_valid (interval) || interval->tv_sec < 0)
      {
        return EINVAL;
      }

    const uint64_t max_ticks = std::numeric_limits<uint64_t>::max ();
    const uint64_t f = rtos::clock_systick::frequency_hz;
    const uint64_t sec = static_cast<uint64_t> (interval->tv_sec);
    if (sec > (max_ticks - f) / f)
      {
        *ticks = max_ticks;
        return 0;
      }

    // Round up the fraction of a tick.
    const uint64_t n = static_cast<uint64_t> (interval->tv_nsec);
    const uint64_t billion = static_cast<uint64_t> (nanoseconds_per_second);
    *ticks = sec * f + (n * f + billion - 1) / billion;
    return 0;
  }

  void
  __posix_ticks_to_timespec (uint64_t ticks, timespec* interval)
  {
    const uint64_t f = rtos::clock_systick::frequency_hz;
    interval->tv_sec = static_cast<time_t> (ticks / f);
    interval->tv_nsec = static_cast<long> (
        ((ticks % f) * static_cast<uint64_t> (nanoseconds_per_second)) / f);
  }
}

#pragma GCC diagnostic pop

// ----------------------------------------------------------------------------

// For all cross (embedded) builds with a hosted C library.
#if defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0)

#include <cmsis-plus/posix-layer/aliases/clock-aliases.h>

#endif /* defined(OS_IS_CROSS_BUILD) && (__STDC_HOSTED__ != 0) */

// ----------------------------------------------------------------------------

#endif /* defined(OS_INCLUDE_POSIX_LAYER) */

// ----------------------------------------------------------------------------
