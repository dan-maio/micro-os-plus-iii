/*
 * core/threads.cpp -- see threads.hpp.
 */

#include "core/threads.hpp"

#include <atomic>

using namespace os::rtos;

namespace capstone::threads
{
  static std::atomic<unsigned> s_created{ 0 };
  static std::atomic<unsigned> s_reaped{ 0 };

  static thread::attributes
  attributes (thread::priority_t prio, int core)
  {
    thread::attributes attr = thread::initializer;
    attr.th_priority = prio;
#if defined(OS_USE_SMP_SCHEDULER)
    if (core >= 0)
      attr.th_cpu_affinity = 1u << core;
#else
    (void)core;
#endif
    return attr;
  }

  thread*
  spawn (const char* name, thread::func_t f, void* arg, thread::priority_t prio, int core)
  {
    thread::attributes attr = attributes (prio, core);
    attr.th_stack_size_bytes = 8 * 1024;
    s_created.fetch_add (1);
    return new thread (name, f, arg, attr);
  }

  thread*
  spawn_static (const char* name, thread::func_t f, void* arg, thread::priority_t prio, int core,
                thread::stack::element_t* stack, std::size_t stack_bytes)
  {
    thread::attributes attr = attributes (prio, core);
    attr.th_stack_address = stack;
    attr.th_stack_size_bytes = stack_bytes;
    s_created.fetch_add (1);
    return new thread (name, f, arg, attr);
  }

  void
  reap (thread* th)
  {
    th->join ();
    delete th;
    s_reaped.fetch_add (1);
  }

  unsigned
  created (void)
  {
    return s_created.load ();
  }

  unsigned
  reaped (void)
  {
    return s_reaped.load ();
  }
} // namespace capstone::threads
