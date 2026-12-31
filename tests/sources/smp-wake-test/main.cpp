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

/*
 * smp-wake-test -- on which CPU a woken thread runs, and how soon.
 *
 *  1. placement: with every CPU idle, a thread that wakes from a sleep goes to
 *     an idle CPU other than the one that runs the clock (thread::resume());
 *     without that rule nearly every wake-up lands on the clock's CPU;
 *  2. affinity: a thread allowed on one CPU only always wakes there;
 *  3. two threads woken back to back, while the waking CPU stays busy at a
 *     lower priority: neither is lost or late;
 *  4. all CPUs busy at a low priority: a woken thread preempts one of them.
 *
 * Times are in ticks of the system clock (1 ms). Nothing is printed while a
 * measurement runs: on a board every print stops the cores for a while.
 *
 * A portable test: os_main() only, at least two CPUs, all of them started.
 */

#include <cmsis-plus/rtos/os.h>

#include <atomic>
#include <cstdint>
#include <cstdio>

extern "C" unsigned
port_cpu_id (void);

using namespace os::rtos;

namespace
{
  constexpr unsigned ncpu = OS_NCPU;
  static_assert (ncpu >= 2, "smp-wake-test needs two CPUs");

  constexpr unsigned placement_steps = 200;
  constexpr unsigned placement_min_percent = 60;
  constexpr unsigned affinity_steps = 50;
  constexpr unsigned rounds = 100;
  // A wake-up may wait for the next tick of another CPU, not longer.
  constexpr unsigned max_late_ticks = 3;

  unsigned failures = 0;

  void
  check (bool ok, const char* what)
  {
    std::printf ("%s: %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
      {
        ++failures;
      }
  }

  // The CPU number, read with the interrupts masked: the thread cannot move
  // between the read and the count.
  void
  count_here (std::uint32_t* counts)
  {
    interrupts::critical_section ics;
    ++counts[port_cpu_id ()];
  }

  // --------------------------------------------------------------------------
  // 1 and 2: a thread that sleeps, and counts where it wakes.

  struct sleeper_args
  {
    unsigned steps;
    std::uint32_t counts[ncpu];
  };

  void*
  sleeper (void* p)
  {
    auto* a = static_cast<sleeper_args*> (p);
    for (unsigned i = 0; i < a->steps; ++i)
      {
        sysclock.sleep_for (2);
        count_here (a->counts);
      }
    return nullptr;
  }

  void
  run_sleeper (sleeper_args& a, std::uint32_t affinity)
  {
    thread::attributes attr = thread::initializer;
    attr.th_priority = thread::priority::above_normal;
    attr.th_cpu_affinity = affinity;
    thread th{ "sleeper", sleeper, &a, attr };
    th.join ();
  }

  // --------------------------------------------------------------------------
  // 3 and 4: threads that wait on a semaphore and note when they run.

  semaphore_binary go[2] = { { "go0", 0 }, { "go1", 0 } };
  std::atomic<std::uint32_t> woken_at[2];
  std::atomic<unsigned> woken[2];
  std::atomic<bool> stop{ false };
  std::uint32_t hold_ticks = 0;

  std::uint32_t
  now (void)
  {
    return static_cast<std::uint32_t> (sysclock.now ());
  }

  void
  spin_ticks (std::uint32_t ticks)
  {
    const std::uint32_t start = now ();
    while (now () - start < ticks)
      {
      }
  }

  void*
  waiter (void* p)
  {
    const auto i = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (p));
    for (unsigned r = 0; r < rounds; ++r)
      {
        go[i].wait ();
        woken_at[i] = now ();
        ++woken[i];
        spin_ticks (hold_ticks);
      }
    return nullptr;
  }

  struct lateness
  {
    unsigned missed = 0;
    unsigned worst = 0;
    unsigned on_time = 0; // in the tick of the wake-up
  };

  // Wake `n` waiters back to back, `rounds` times, from a thread that keeps
  // its CPU busy at a lower priority than theirs.
  lateness
  run_waiters (unsigned n, std::uint32_t hold)
  {
    lateness l;
    hold_ticks = hold;

    thread::attributes attr = thread::initializer;
    attr.th_priority = thread::priority::high;
    thread* w[2] = { nullptr, nullptr };
    for (unsigned i = 0; i < n; ++i)
      {
        woken[i] = 0;
        w[i] = new thread (i == 0 ? "wait0" : "wait1", waiter,
                           reinterpret_cast<void*> (std::uintptr_t{ i }), attr);
      }
    sysclock.sleep_for (20); // all waiting

    for (unsigned r = 0; r < rounds; ++r)
      {
        const std::uint32_t t0 = now ();
        for (unsigned i = 0; i < n; ++i)
          {
            go[i].post ();
          }
        // Busy, never blocked: a thread sent to nobody would wait for it.
        spin_ticks (max_late_ticks + 2);
        for (unsigned i = 0; i < n; ++i)
          {
            if (woken[i] != r + 1)
              {
                ++l.missed;
                while (woken[i] != r + 1)
                  {
                    sysclock.sleep_for (1);
                  }
              }
            const unsigned late = woken_at[i] - t0;
            l.worst = late > l.worst ? late : l.worst;
            l.on_time += late == 0 ? 1 : 0;
          }
        sysclock.sleep_for (hold + 2); // the waiters wait again
      }
    for (unsigned i = 0; i < n; ++i)
      {
        w[i]->join ();
        delete w[i];
      }
    return l;
  }

  void*
  burner (void*)
  {
    while (!stop)
      {
      }
    return nullptr;
  }
} // namespace

int
os_main (int, char*[])
{
  std::printf ("smp-wake-test: %u CPUs\n", ncpu);
  this_thread::thread ().cpu_affinity (1u << 0);

  // 1.
  static sleeper_args placement{ placement_steps, {} };
  run_sleeper (placement, 0xFFFFFFFFu);
  unsigned elsewhere = 0;
  for (unsigned c = 0; c < ncpu; ++c)
    {
      std::printf ("woken on CPU %u: %u of %u\n", c,
                   static_cast<unsigned> (placement.counts[c]),
                   placement_steps);
      elsewhere += c != 0 ? placement.counts[c] : 0;
    }
  check (elsewhere * 100 >= placement_steps * placement_min_percent,
         "a woken thread goes to an idle CPU, not to the clock's");

  // 2.
  bool pinned = true;
  for (unsigned c = 0; c < ncpu; ++c)
    {
      static sleeper_args a;
      a = sleeper_args{ affinity_steps, {} };
      run_sleeper (a, 1u << c);
      pinned = pinned && a.counts[c] == affinity_steps;
    }
  check (pinned, "a thread allowed on one CPU always wakes there");

  // 3. The first waiter keeps its CPU, so the second one needs another.
  this_thread::thread ().priority (thread::priority::below_normal);
  lateness l = run_waiters (2, max_late_ticks + 4);
  std::printf ("two woken together: %u of %u in the same tick, worst %u "
               "ticks, %u missed\n",
               l.on_time, 2 * rounds, l.worst, l.missed);
  check (l.missed == 0 && l.worst <= max_late_ticks,
         "two threads woken back to back both run at once");

  // 4.
  thread::attributes attr = thread::initializer;
  attr.th_priority = thread::priority::low;
  thread* burners[ncpu];
  for (unsigned c = 1; c < ncpu; ++c)
    {
      attr.th_cpu_affinity = 1u << c;
      burners[c] = new thread ("burner", burner, nullptr, attr);
    }
  sysclock.sleep_for (20);
  l = run_waiters (1, 0);
  stop = true;
  for (unsigned c = 1; c < ncpu; ++c)
    {
      burners[c]->join ();
      delete burners[c];
    }
  std::printf ("all CPUs busy: %u of %u in the same tick, worst %u ticks, "
               "%u missed\n",
               l.on_time, rounds, l.worst, l.missed);
  check (l.missed == 0 && l.worst <= max_late_ticks,
         "with all CPUs busy a woken thread preempts one");

  std::printf ("smp-wake-test: %u failures\n", failures);
  return failures == 0 ? 0 : 1;
}
