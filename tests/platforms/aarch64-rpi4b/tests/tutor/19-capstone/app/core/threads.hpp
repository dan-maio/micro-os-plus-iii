/*
 * core/threads.hpp -- creating the application's threads where they belong:
 * a priority, a core (four CPUs) and, for the one that must never touch the
 * heap after start-up, a static stack.
 */

#ifndef CAPSTONE_CORE_THREADS_HPP_
#define CAPSTONE_CORE_THREADS_HPP_

#include <cmsis-plus/rtos/os.h>

#include <cstddef>

namespace capstone::threads
{
  // A thread on the heap (8 KiB of stack, from the heap too).
  os::rtos::thread*
  spawn (const char* name, os::rtos::thread::func_t f, void* arg, os::rtos::thread::priority_t prio, int core);

  // A thread on a caller's static stack.
  os::rtos::thread*
  spawn_static (const char* name, os::rtos::thread::func_t f, void* arg, os::rtos::thread::priority_t prio,
                int core, os::rtos::thread::stack::element_t* stack, std::size_t stack_bytes);

  // join (), then delete: for spawn ()'s threads.
  void
  reap (os::rtos::thread* th);

  // Threads created and reaped so far.
  unsigned
  created (void);
  unsigned
  reaped (void);
} // namespace capstone::threads

#endif /* CAPSTONE_CORE_THREADS_HPP_ */
