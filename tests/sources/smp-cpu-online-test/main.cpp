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
 * smp-cpu-online-test -- a CPU leaves the scheduler and comes back
 * (scheduler::cpu_online()), under load, for every CPU but the clock's:
 *
 *  - offline: it goes to its idle thread and runs no other one, while the
 *    other CPUs and all the threads go on;
 *  - a thread allowed only there, and woken meanwhile, waits;
 *  - online again: that thread runs, and the CPU takes its share of the load.
 *
 * A portable test: os_main() only, at least two CPUs, all of them started.
 */

#include <cmsis-plus/rtos/os.h>

#include <atomic>
#include <cstdint>
#include <cstdio>

extern "C"
{
  unsigned
  port_cpu_id (void);
  void
  port_smp_ipi (unsigned cpu);
}

namespace os::rtos::scheduler
{
  extern thread* os_idle_thread_core[OS_NCPU]; // os-core.cpp
}

using namespace os::rtos;

namespace
{
  constexpr unsigned ncpu = OS_NCPU;
  static_assert (ncpu >= 2, "smp-cpu-online-test needs two CPUs");

  constexpr unsigned cycles = 10;
  constexpr unsigned nworkers = ncpu + 2;
  constexpr unsigned timeout_ticks = 200;

  std::uint32_t per_cpu[ncpu];                  // under the critical section
  std::atomic<std::uint32_t> per_worker[nworkers];
  std::atomic<bool> stop{ false };

  semaphore_binary pinned_go{ "pinned", 0 };
  std::atomic<unsigned> pinned_runs{ 0 };
  std::atomic<unsigned> pinned_elsewhere{ 0 };
  std::atomic<unsigned> pinned_cpu{ 0 };

  void*
  worker (void* p)
  {
    const auto i = static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (p));
    while (!stop)
      {
        for (unsigned k = 0; k < 2000; ++k)
          {
            __asm__ volatile (""); // keeps the loop
          }
        {
          interrupts::critical_section ics;
          ++per_cpu[port_cpu_id ()];
        }
        ++per_worker[i];
        this_thread::yield ();
      }
    return nullptr;
  }

  void*
  pinned (void*)
  {
    for (;;)
      {
        pinned_go.wait ();
        if (stop)
          {
            return nullptr;
          }
        if (port_cpu_id () != pinned_cpu)
          {
            ++pinned_elsewhere;
          }
        ++pinned_runs;
      }
  }

  std::uint32_t
  count_of (unsigned cpu)
  {
    interrupts::critical_section ics;
    return per_cpu[cpu];
  }

  template<typename F>
    bool
    wait_for (F&& condition)
    {
      for (unsigned t = 0; t < timeout_ticks; ++t)
        {
          if (condition ())
            {
              return true;
            }
          sysclock.sleep_for (1);
        }
      return condition ();
    }

  // What went wrong, counted: printed at the end only.
  struct
  {
    unsigned not_idle, ran_offline, others_stopped, worker_stuck,
        pinned_ran_offline, pinned_not_resumed, not_back, flag;
  } bad;

  void
  one_cycle (unsigned c, thread& pin)
  {
    pinned_cpu = c;
    pin.cpu_affinity (1u << c);

    // Out.
    scheduler::cpu_online (c, false);
    bad.flag += scheduler::cpu_online (c) ? 1 : 0;
    port_smp_ipi (c);
    if (!wait_for ([c] {
          return scheduler::current_thread_[c]
                 == scheduler::os_idle_thread_core[c];
        }))
      {
        ++bad.not_idle;
      }

    const std::uint32_t here = count_of (c);
    std::uint32_t others[ncpu];
    std::uint32_t workers[nworkers];
    for (unsigned k = 0; k < ncpu; ++k)
      {
        others[k] = count_of (k);
      }
    for (unsigned i = 0; i < nworkers; ++i)
      {
        workers[i] = per_worker[i];
      }
    const unsigned runs = pinned_runs;
    pinned_go.post ();

    sysclock.sleep_for (50);

    bad.ran_offline += count_of (c) != here ? 1 : 0;
    bad.pinned_ran_offline += pinned_runs != runs ? 1 : 0;
    for (unsigned k = 0; k < ncpu; ++k)
      {
        bad.others_stopped += (k != c && count_of (k) == others[k]) ? 1 : 0;
      }
    // The workers share fewer CPUs now: give each of them time.
    for (unsigned i = 0; i < nworkers; ++i)
      {
        if (!wait_for ([&] { return per_worker[i] != workers[i]; }))
          {
            ++bad.worker_stuck;
          }
      }

    // Back.
    scheduler::cpu_online (c, true);
    bad.flag += scheduler::cpu_online (c) ? 0 : 1;
    port_smp_ipi (c);
    if (!wait_for ([runs] { return pinned_runs == runs + 1; }))
      {
        ++bad.pinned_not_resumed;
      }
    if (!wait_for ([c, here] { return count_of (c) != here; }))
      {
        ++bad.not_back;
      }
  }

  unsigned failures = 0;

  void
  check (unsigned count, const char* what)
  {
    std::printf ("%s: %s", count == 0 ? "ok  " : "FAIL", what);
    if (count != 0)
      {
        std::printf (" (%u times not)", count);
        ++failures;
      }
    std::printf ("\n");
  }
} // namespace

int
os_main (int, char*[])
{
  std::printf ("smp-cpu-online-test: %u CPUs, %u threads, %u cycles each\n",
               ncpu, nworkers, cycles);
  this_thread::thread ().cpu_affinity (1u << 0);
  this_thread::thread ().priority (thread::priority::high);

  thread::attributes attr = thread::initializer;
  attr.th_priority = thread::priority::low;
  thread* w[nworkers];
  for (unsigned i = 0; i < nworkers; ++i)
    {
      w[i] = new thread ("worker", worker,
                         reinterpret_cast<void*> (std::uintptr_t{ i }), attr);
    }
  attr.th_priority = thread::priority::above_normal;
  thread pin{ "pinned", pinned, nullptr, attr };

  // Every CPU has work before the first one leaves.
  unsigned without_work = 0;
  for (unsigned c = 0; c < ncpu; ++c)
    {
      without_work += wait_for ([c] { return count_of (c) != 0; }) ? 0 : 1;
    }

  for (unsigned n = 0; n < cycles; ++n)
    {
      for (unsigned c = 1; c < ncpu; ++c)
        {
          one_cycle (c, pin);
        }
    }

  stop = true;
  pinned_go.post ();
  pin.join ();
  for (unsigned i = 0; i < nworkers; ++i)
    {
      w[i]->join ();
      delete w[i];
    }

  check (without_work, "every CPU runs threads at the start");
  check (bad.flag, "cpu_online() tells the state that was set");
  check (bad.not_idle, "an offline CPU goes to its idle thread");
  check (bad.ran_offline, "an offline CPU runs no other thread");
  check (bad.others_stopped, "the other CPUs go on");
  check (bad.worker_stuck, "every thread goes on");
  check (bad.pinned_ran_offline, "a thread allowed only there waits");
  check (bad.pinned_not_resumed, "it runs when the CPU is back");
  check (pinned_elsewhere, "and only on that CPU");
  check (bad.not_back, "the CPU takes threads again");

  for (unsigned c = 0; c < ncpu; ++c)
    {
      std::printf ("CPU %u: %u rounds\n", c,
                   static_cast<unsigned> (per_cpu[c]));
    }
  std::printf ("smp-cpu-online-test: %u failures\n", failures);
  return failures == 0 ? 0 : 1;
}
