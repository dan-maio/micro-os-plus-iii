# Change & release log

Releases in reverse chronological order.

Please check
[GitHub](https://github.com/micro-os-plus/micro-os-plus-iii/issues)
and close existing issues and pull requests.

## 2026-12-25

- the idle thread no longer takes a thread from an empty list of terminated
  threads, when another thread destroyed it first, for example in `join()`,
  which could crash (#208).
- a thread killed while it waits at a barrier, or to lock a read-write lock
  for writing, no longer leaves a damaged entry in the list of the waiting
  threads, on which a later call could crash;
  `rtos::internal::thread_destroy_hook()` is now called before the context
  and the stack of the thread are destroyed (#207).

## 2026-12-23

- 1956573c add the plan of the POSIX layer

## 2026-12-22

- 7b9c75ee add the POSIX compatibility review
- 65168e9c record the deferral of the hrclock counter
- 0fd9b278 list the behaviour changes of 8.0.0 in the README
- 63fa2722 document the unfinished network classes
- d63aa160 #206: move the children of an ended thread
- f3f1a1a4 #205: use an int request in the ioctl() of embed.h
- 4823d700 refer to POSIX.1-2024 in the comments
- 7c07cc74 #204: do not test the ceiling in prio_ceiling()
- b2e15ebb #203: add thread::priority_assigned()
- c1c745ce #202: add timer::start() with a first expiration
- 96a86963 document the shorter sleeps and relative waits
- c02df73a #201: add the mutex attribute mx_interruptible
- e978a545 #200: check the receive buffer size as POSIX does
- 4407fdf4 tests: add the tiny-usart test to the Pico platforms
- a21f9c12 tests: rename the usart test to tiny-usart

## 2026-12-21

- 6ff61b4d tests: add the usart test on QEMU
- 42928f5f regenerate tests commons
- a15582e3 #199: add absolute-time variants of timed waits
- 8f17d3e6 note the relative timeouts of the timed functions
- 18a228b6 document the file descriptors of the devices
- a217dcf1 #198: hand off messages to waiting threads
- 9dee5779 #197: hand off semaphore tokens and pool blocks

## 2026-12-20

- 1b62be90 #196: run threads of equal priority in POSIX order
- a3600ef3 #195: remove thread::cancel()
- 72b95636 #194: forget a joining thread when it is killed
- 55f1bf98 #193: return the standard error numbers
- 202f0163 #192: do not set errno to zero
- 162c7e61 #191: remove the newlib aliases option
- efb9ad0c #190: return 0 at the end of a block device
- 54f62252 #189: support lseek() for block devices
- 34bcb36b #188: correct the path lookup, rename(), and umount()
- 41ddedd2 #187: check the sum of the lengths in writev()
- bf5482f4 #186: do not use null pointers in sockets
- 39bfcaee #185: stop writev() after a partial write
- e2b2ce9c #184: test the priority ceiling only at the call
- 8fb412e0 #183: try again before returning ETIMEDOUT
- 4b574402 #182: return from wait() with the mutex locked
- ab610971 #181: release the mutex of its owner in reset()
- b91923ea #180: propagate the inherited priority
- 7dea7e27 #179: pass on the wake-up of a killed thread
- 33e3d948 #178: report the death of the mutex owner
- 116dd953 #177: hide the internal state of the scheduler
- 3aea6b80 tests: add the blinky test on QEMU
- baa56e94 tests: build the boards with GCC 11
- a096027e #165: correct the comment in flush()
- 7f107ebf maintenance: add the architectures and SMP plan
- ccaac492 correct a function name in the C manual
- 625fcf19 remove the declaration of _wait_for_interrupt()
- b51ca6b0 #175: match the C structures with the C++ objects
- 98ad8415 #176: add the missing functions to the C API
- 28f73713 #60: add os_sysclock_steady_now()
- bf8a79fc #174: correct the long message queues
- 05b6e21f #173: test the value of the OS_BOOL_* macros
- e33ae9d4 #62: set the interrupt stack only in the port
- b3c6486a #165: wait for the RTT output in flush()
- 6c837c1d #172: change the timer state with the list
- 160eb683 #171: define the lifo constructor with a name
- 22334273 #170: define the newlib locks
- d0f0f8c4 #64: guard the local static objects
- c3a6fa5b #169: keep the C++ exception state in each thread
- e3b3f623 #71: destroy the terminated threads in join()
- 597f612b #168: reschedule when the inherited priority drops
- b375d719 #167: wake up each waiting thread only once
- 54142210 #166: add the current_thread() accessor
- 3f8f02ce #164: document the code moved to the ports
- 9bdddd1f #164: emulate the semihosting calls in the core
- 0f4a52cc #164: move the startup code to the Cortex-M port
- d371cfbd #164: move the ITM trace to the Cortex-M port
- 6c5baef9 #164: use register size semihosting blocks
- efb0609a #164: make the semihosting header neutral
- 1b0727f2 #164: extend the port contract and check it

## 2026-12-19

- 6a0fcd8a maintenance: add the Cortex-M code move plan
- f3685f1f #163: add the Cortex-M55 startup and tests

## 2026-12-18

- e936ade0 regenerate tests commons
- 0c19051e add an optional port hook to destroy contexts
- 6dc00793 regenerate tests commons

## 2026-12-17

- c6eab174 8.0.0-beta.1
- 6aa0889e prepare v8.0.0-beta

## 2026-12-24

- the new `thread::time_slicing()` disables the time slices of a thread,
  which the POSIX layer uses for `SCHED_FIFO` (#207).
- the new `thread::priority_to_tail()` sets the priority and places the
  thread after the threads of its priority (#207).
- `fdatasync()` is defined, as `fsync()` (#207).
- **Behaviour change:** with the POSIX layer, `gettimeofday()`, and hence
  `time()`, report `CLOCK_REALTIME` (#207).
- the new weak function `rtos::internal::systick_hook()` is called at each
  tick of the system clock (#207).
- **Behaviour change:** a mutex which is not robust remains locked when its
  owner ends, or is killed; before, it was unlocked, and the debug builds
  failed an assertion if the thread ended itself (#207).
- **Behaviour change:** `mutex::unlock()` returns `EPERM`, not
  `ENOTRECOVERABLE`, for a normal mutex owned by another thread, or not
  locked, and for an unrecoverable robust mutex (#207).
- the blocking lock functions return `EAGAIN` for a recursive mutex at the
  limit of its count; before, the owner waited for itself (#207).
- the application can end while threads sleep, or timers are armed, on
  `sysclock`, `rtclock`, or `hrclock`; before, the destructors of these clocks
  failed an assertion in the debug builds (#207).
- **Behaviour change:** a thread stack of exactly `thread::stack::min_size()`
  is used; before, a `th_stack_size_bytes` of this value was ignored, together
  with the `th_stack_address`, and a stack of the default size was allocated.
  A user stack of this size must be aligned (#207).
- the weak functions `os::rtos::internal::thread_exit_hook()` and
  `thread_destroy_hook()` were added; the core calls the first one in a thread
  which ends, and the second one, with the scheduler locked, when a thread is
  destroyed. They do nothing, unless the POSIX layer is linked, which uses
  them to release the record of a thread not created with `pthread_create()`,
  and the thread-specific data of a killed thread (#207).

## 2026-12-23

- **Behaviour change:** `condition_variable::wait()`, `timed_wait()`, and
  `wait_until()` return at once, as for a spurious wakeup and with the mutex
  still locked, if the interrupted flag of the thread is already set when they
  are called; before, they ignored a flag set before the wait, and an
  `interrupt()` that arrived just before the wait was lost. A loop that waits
  for a predicate must clear the flag, with `thread::interrupt (false)`, or
  leave the loop, otherwise it does not block (#207).
- `thread::join_interruptible()` was added; it returns `EINTR` if the thread is
  interrupted before or during the wait, and `join()` is unchanged (#207).

## 2026-12-20

- a thread that ends, or is killed, while it has child threads moves them to
  the list of the top threads, without a parent; before, the children kept
  dangling links in release builds, and an assertion failed in debug builds
  (#206).
- the absolute-time variants of the waiting functions were added, as
  `lock_until()`, `wait_until()`, `send_until()`, `receive_until()`,
  `alloc_until()`, and `this_thread::flags_wait_until()`, with the C
  functions `os_mutex_lock_until()`, `os_condvar_wait_until()`,
  `os_semaphore_wait_until()`, `os_mempool_alloc_until()`,
  `os_mqueue_send_until()`, `os_mqueue_receive_until()`,
  `os_evflags_wait_until()`, and `os_this_thread_flags_wait_until()`; they
  take a time stamp of the clock of the object, or of an explicit clock
  (`NULL` in C for the clock of the object), as the POSIX `*_timedlock()`,
  `*_timedwait()`, `*_clockwait()`, `mq_timedsend()`, and `mq_timedreceive()`
  functions do. The object is tried first, and a deadline that already passed
  fails with `ETIMEDOUT` at once. The `timed_*()` functions are unchanged and
  keep their relative timeouts (#199).
- the declaration of `ioctl()` in `cmsis-plus/posix/embed.h` has an `int`
  request, as in `stropts.h` and in the implementation; before, it had an
  `unsigned long`, and a program that included both headers got a conflicting
  declaration (#205).
- the references to POSIX in the comments point to POSIX.1-2024 (IEEE Std
  1003.1-2024, Issue 8), instead of the 2013 edition; `ioctl()`, `utime()`, and
  `gettimeofday()`, which are no longer in the standard, have a note. The
  comments of `thread::kill()` no longer say that it is inspired by
  `pthread_kill()`, which sends a signal (#36 and #41 of
  POSIX-COMPATIBILITY-REVIEW-1.md).
- **Behaviour change:** `mutex::prio_ceiling (prio, old)` no longer fails with
  `EINVAL` when the priority of the caller is higher than the present ceiling
  of a mutex with the `protect` protocol, and no longer returns `EINTR`, as
  `pthread_mutex_setprioceiling()` requires. The value is still not checked,
  and the protocol is not tested (#204).
- `thread::priority_assigned()` and `os_thread_get_priority_assigned()` were
  added, to get the assigned priority without the effect of the priority
  inheritance, as `pthread_getschedparam()` returns it; `priority()` returns
  the higher of the assigned and of the inherited priority, which is now
  documented (#203).
- `timer::start (first, interval)` and `os_timer_start_interval()` were added,
  with a first expiration different from the period, as `timer_settime()` has;
  a periodic timer with an interval of 0 expires only once, so a single
  periodic timer covers all the combinations. `start (period)` is unchanged
  (#202).
- the documentation of `sleep_for()`, `wait_for()`, and of the relative timed
  waits states that they may be shorter than requested by up to one unit of the
  clock (a tick, for `sysclock`), and that a minimum delay needs one unit more
  (#21 of POSIX-COMPATIBILITY-REVIEW-1.md). The behaviour is unchanged.
- the mutex attribute `mx_interruptible` (`os_mutex_attr_t::mx_interruptible`
  in C) was added; when it is `false`, `lock()`, `timed_lock()`, and
  `lock_until()` ignore `thread::interrupt()` and never return `EINTR`, as
  `pthread_mutex_lock()`, `pthread_mutex_timedlock()`, and
  `pthread_mutex_clocklock()` must do. The default is `true`, which keeps the
  previous behaviour (#201).
- `adjustable_clock::offset (value)` checks the waiting threads and timers
  at once, so that a deadline reached by the new time no longer waits for
  the next tick of `rtclock` (#199).
- **Behaviour change:** the functions that receive from a message queue
  (`receive()`, `try_receive()`, `timed_receive()`, and `receive_until()`,
  and their C equivalents) require a buffer not smaller than the messages
  of the queue, as `mq_receive()` does, and return `EMSGSIZE` otherwise (an
  assertion failure in the debug builds). Before, they accepted a smaller
  buffer, and silently truncated the message, and returned `EMSGSIZE` for a
  larger one, which is now accepted: only the message size is written, and
  the rest of the buffer is not modified. `osMessageGet()` receives in a
  buffer of the size of a pointer, as the queues of the legacy API have.
  The message of a receiver killed with a larger buffer is sent again with
  the size of the messages of the queue (#200).
- **Behaviour change:** the variable `scheduler::current_thread_` is replaced
  by the function `scheduler::current_thread()`; the ports must be updated
  together with the RTOS (#166).
- **Behaviour change:** the variables `scheduler::ready_threads_list_` and
  `scheduler::is_reschedule_pending` are no longer available; the second one
  is replaced by the function `scheduler::is_reschedule_pending()`. The tests
  which each port repeated in `port::scheduler::reschedule()` are now in the
  core. The ports and the SystemView package must be updated together with the
  RTOS (#177).
- the requirements for `port::scheduler::reschedule()` and
  `port::scheduler::switch_stacks()`, and the meaning of the critical
  sections when several cores are used, are documented
  (#177).
- **Behaviour change:** `thread::join()` destroys the terminated thread
  itself, and no longer waits for the idle thread to do it; before, it was
  delayed for as long as any other thread, of any priority, was busy (#71).
- **Behaviour change:** `mutex::unlock()` switches at once to a ready thread
  with a higher priority, when the priority inherited by the caller is
  removed; before, the switch was delayed up to the next tick (#168).
- **Behaviour change:** when several threads wait for the same event flags,
  condition variable, or for an object which is reset, all become ready
  before the first one runs. Before, `event_flags::raise()` did not return
  if two threads with a higher priority waited for the same flag and
  cleared it (#167).
- **Behaviour change:** the robust mutexes work as documented. The thread that
  locks a mutex whose owner terminated receives `EOWNERDEAD`, and owns the
  mutex; it must call `consistent()`, to repair it, and `unlock()`. Before,
  it received `ENOTRECOVERABLE`, or, if it was already waiting, `result::ok`.
  If the mutex becomes unusable, all the waiting threads receive
  `ENOTRECOVERABLE`; before, only one was resumed (#178).
- **Behaviour change:** a thread may end while it owns robust mutexes; they
  are released at once, not when the thread is destroyed. A recursive mutex of
  a terminated thread is released completely (#178).
- `thread::kill()` passes on the wake-up received by the thread. Before, if a
  thread resumed by `unlock()`, `post()`, `signal()`, or by a message queue or
  a memory pool, was killed before it used the object, the other waiting
  threads remained blocked (#179).
- **Behaviour change:** the priority inheritance is propagated. If the owner of
  a mutex waits for another mutex, the owner of the second one inherits the
  priority too, and so on; before, only the first owner did (#180).
- **Behaviour change:** when the priority of a waiting thread changes, by
  `thread::priority()` or by inheritance, the thread is moved among the other
  threads which wait for the same object; before, the order at the beginning of
  the wait was kept (#180).
- the owner of a mutex no longer keeps the priority of a thread which does not
  wait for the mutex, after a failed `try_lock()`, or after `kill()`; a thread
  which locks a mutex inherits the priority of those which already wait for
  it (#180).
- **Behaviour change:** `condition_variable::wait()` and `timed_wait()` always
  return with the mutex locked, except for `ENOTRECOVERABLE`. Before, if
  `thread::interrupt()` was called while the mutex was owned by another thread,
  they returned `EINTR`, or, if the priority was raised above the ceiling of
  the mutex, `EINVAL`, without the mutex (#182).
- **Behaviour change:** the timed functions succeed if the object becomes
  available before the waiting thread runs again, even if the deadline passed
  meanwhile; before, they returned `ETIMEDOUT`, or `nullptr` for the memory
  pools. This applies to the mutexes, the semaphores, the message queues, the
  memory pools, the event flags, and the thread flags (#183).
- **Behaviour change:** the functions that lock a mutex with the `protect`
  protocol check the priority of the calling thread only when they are called,
  and return `EINVAL` at once if it is above the ceiling, even if another
  thread owns the mutex; before, `lock()` and `timed_lock()` waited for the
  mutex first, and `try_lock()` returned `EWOULDBLOCK`. If the priority is
  raised above the ceiling during the wait, the mutex is locked; before, the
  thread got `EINVAL`, and the next waiting thread remained blocked, with the
  mutex free (#184).
- **Behaviour change:** `writev()` stops after the first buffer that was not
  written completely, or that failed, and returns the number of bytes written;
  the error is returned only if nothing was written. Before, it continued with
  the next buffer after a partial write, so the data had gaps, and it returned
  -1 even if some buffers were written (#185).
- `writev()` on a block device writes the buffers one after the other; before,
  each buffer was written over the previous one (#185).
- `writev()` returns `EINVAL`, without writing anything, if the sum of the
  lengths overflows `ssize_t` (#187).
- `accept()` returns -1 (a null pointer in C++) if the connection fails, or if
  there are no more file descriptors; before, it used a null pointer, or
  returned a closed socket (#186).
- `socket()` fails with `EAFNOSUPPORT`, since the network stacks cannot be
  registered yet; before, it always used a null pointer (#186).
- the instrumentation gets the number of bytes written by `write()`; before, it
  always got 0 (#187).
- **Behaviour change:** `rename()` fails with `EXDEV` if the two names are on
  different file systems; before, it used a wrong name, possibly read from
  outside the string (#188).
- **Behaviour change:** if `umount()` fails, the file system remains mounted;
  before, it could no longer be used, or unmounted (#188).
- a path is below a mount point only if this ends at a separator, so
  `/ramdisk/file` is no longer searched in the file system mounted at `/ram`;
  with nested mount points, the longest one is used (#188).
- `open()` returns a null pointer in C++ if there are no more file descriptors;
  before, it returned a closed file, which was never deallocated (#188).
- `file_system::mounted_path()` is defined; before, it was only declared (#188).
- `lseek()` accepts block devices in C too, and supports `SEEK_END` for them; it
  fails with `EOVERFLOW` if the offset does not fit `off_t` (#189).
- `BLKGETSIZE64` returns the correct size for devices of 4 GB or more on 32-bit
  platforms (#189).
- `utime()` accepts a null pointer, which means the current time (#189).
- **Behaviour change:** at the end of a block device, `read()` returns the
  available bytes, or 0, and `write()` writes as many bytes as possible, or
  fails with `ENOSPC`; before, both failed with `EINVAL`. `read_block()` and
  `write_block()` check the range correctly for very large block numbers
  (#190).
- **Behaviour change:** the option `OS_INCLUDE_NEWLIB_POSIX_FUNCTIONS`, which
  did not compile since v6.3.14, is removed, together with the header
  `c-syscalls-aliases-newlib.h` (#191).
- **Behaviour change:** the POSIX I/O functions, and `malloc()`, `calloc()`, and
  `realloc()`, no longer set `errno` to zero; it is valid only after a failure.
  Before calling `readdir()`, set `errno` to zero, if the end of the folder must
  be distinguished from an error (#192).
- **Behaviour change:** the POSIX I/O functions return the standard error
  numbers (#193):
  - `open()` and `opendir()` return `ENOENT`, not `EBADF`, if there is no
    matching device or file system; `opendir()` of a device returns `ENOTDIR`
  - `open()` and `accept()` return `EMFILE`, not `ENFILE`, if there are no more
    file descriptors
  - the `tc*()` functions return `ENOTTY`, not `ESPIPE`, if the descriptor is
    not a terminal
  - the socket functions return `ENOTSOCK`, not `EBADF`, if the descriptor is
    not a socket (`sockatmark()` returns `ENOTTY`); for a descriptor outside the
    valid range, they return `EBADF`; before, they asserted in the debug builds,
    and read outside the array of descriptors in the release builds
  - `isatty()` returns 0, not -1, for an invalid descriptor, and no longer
    returns 1 for the negative ones
  - `readdir_r()`, which is not implemented, returns `ENOSYS`, not -1.
- **Behaviour change:** `thread::cancel()`, which did nothing, but returned
  `result::ok`, is removed (#195).
- when a thread which waits in `join()` is killed, the other thread no longer
  uses it when it ends; before, it could resume another thread, or change memory
  that was already reused (#194).
- **Behaviour change:** the threads with the same priority run in the order
  required by POSIX for `SCHED_FIFO` and `SCHED_RR`. Waking up a thread with
  the same priority as the running one (for example with `post()`, `send()`,
  `unlock()`, or by creating it) no longer switches to it; the running thread
  continues until it waits, calls `yield()`, or its time slice of one tick
  ends; a thread which starts during a tick period runs at least until the
  end of the next one. A thread preempted by a thread with a higher priority continues
  before the other threads of its priority. A ready thread whose priority is
  lowered by `priority()` goes before the threads of its new priority. In the
  cooperative mode, a thread runs until it waits or yields (#196).
- **Behaviour change:** when a thread waits for a semaphore or a memory pool,
  `post()` and `free()` give the token or the block directly to it; another
  thread, even with a higher priority, can no longer take it with
  `try_wait()` or `try_alloc()` before the waiting thread runs. The waiting
  thread receives it even if its timeout expired or it was interrupted
  meanwhile; if it is killed, the token is posted again, and the block is
  freed again. A binary semaphore used as a lock by threads which release
  and take it again in a loop now passes between them at each `post()`, with
  a context switch each time; use a mutex for locking (#197).
- **Behaviour change:** when a thread waits to receive from a message queue,
  `send()` copies the message directly into its buffer; when a thread waits to
  send to a full queue, `receive()` puts its message into the queue. Another
  thread, even with a higher priority, can no longer take the message, or the
  free place, with `try_receive()` or `try_send()` before the waiting thread
  runs. The waiting thread succeeds even if its timeout expired or it was
  interrupted meanwhile. If a receiver is killed after it was given a message,
  the message is sent again, after the messages of the same priority; it is
  lost if the queue is full. If a sender is killed after its message was put
  into the queue, the message remains there (#198).
- the documentation states that each `open()` of a device may return a
  different file descriptor, in a future minor version, so each one must be
  closed with its own `close()`, and not used afterwards; the drivers receive
  `do_vopen()` only at the first `open()` of a device, and `do_close()` only
  after the last `close()`.
- the documentation of the `timed_*()` functions notes that their timeouts are
  relative, so a `_for` suffix would be more consistent, and that the POSIX
  functions with similar names use absolute times.
- a thread whose mutex was released with `mutex::reset()` may end; before, an
  assertion failed (#181).
- each thread has its own state of the C++ exceptions; a context switch in
  a `catch` block no longer mixes the exceptions of different threads. The
  thread objects are larger by three words (cross builds only) (#169).
- local static objects can be used by several threads, if the application
  is compiled without `-fno-threadsafe-statics` (#64).
- the streams and the other common data of newlib are protected with
  mutexes, if newlib was configured with retargetable locks; they can be
  excluded with `OS_EXCLUDE_LIBC_LOCKS` (#170).
- **Behaviour change:** the type `os_mutex_count_t` is unsigned, as in C++;
  before, the default maximum count was read in C as -1 (#175).
- **Behaviour change:** all the `OS_BOOL_RTOS_*` macros require a boolean
  value. `OS_BOOL_RTOS_MESSAGE_QUEUE_SIZE_16BITS` and
  `OS_BOOL_RTOS_THREAD_IDLE_PRIORITY_BELOW_IDLE` defined as `(false)` no
  longer enable the options; a definition without a value is an error
  (#173).
- the queues with more than 255 messages, available with the option
  `OS_BOOL_RTOS_MESSAGE_QUEUE_SIZE_16BITS`, no longer lose messages; before,
  the index 255 was taken for an empty queue (#174).
- `os_sysclock_steady_now()` is added to the C API, as in the C++ API; it was
  used in the manual, but did not exist (#60).
- more functions of the C++ API are added to the C API:
  `os_this_thread_yield()`, `os_thread_detach()`, `os_thread_interrupt()`,
  `os_thread_is_interrupted()`, `os_thread_flags_get()`,
  `os_thread_get_function_args()`, `os_thread_get_priority_inherited()`,
  `os_thread_stat_clear()`, `os_sched_stat_clear()`,
  `os_clock_update_for_slept_time()`,
  `os_hrclock_get_input_clock_frequency_hz()`, `os_memory_get_name()`,
  `os_memory_get_max_allocated_bytes()`, `os_memory_get_allocations()`, and
  `os_memory_get_deallocations()` (#176).
- the timer states, the maximum counts, and the limits of the memory pools
  and of the message queues are added to the C API (#176).
- the members of `os_semaphore_t`, `os_thread_t`, and of the timer nodes are
  in the same order as in the C++ objects (#175).
- `lifo_inclusive` and `lifo_allocated` with a name link again (#171).
- `timer::start()` and `timer::stop()` change the state in the same critical
  section as the list, so a timer that expires at the same time no longer
  remains in a wrong state (#172).
- the RTT `trace::flush()` waits for the correct buffer, with a limit (#165).
- the interrupt stack is set only by the port, when the scheduler starts
  (#62); before this, `interrupts::stack()` has the size 0. Its size is
  displayed by `port::scheduler::greeting()`.

## 2026-12-17

- 0a284488 README-MAINTAINER.md: use npm run npm-pack
- 7fd12c4b regenerate top commons
- 2104a320 regenerate tests commons
- dca0243f follow the rename of the tests package
- 912cadc4 regenerate top commons
- d83e38ea regenerate tests commons
- 03b076f7 regenerate tests commons
- 0d597841 rename the package and the component to iii-rtos
- 582f26c3 regenerate top commons

## 2026-12-16

- a44a7f13 CHANGELOG: update
- d63876a6 regenerate top commons
- d08643b8 .claude: use the external folder name
- 76560c96 package.json update
- 9a8d926e regenerate top commons
- e6ea7c34 cmake template: put message() on its own line
- 281e17ab regenerate tests commons
- 32e14038 .claude: use the new port target names
- 70727bff regenerate tests commons
- c2ff32b0 CMakeLists.txt: split the public and private parts
- d70ea03e regenerate top commons

## 2026-12-11

- a0a950ed regenerate tests commons
- 3fabde8e generate the vectors from the startup files
- dc5adaca exclude .settings and doxygen from the package
- cf322d54 use the names of the port repositories
- 723bc9e0 README-MAINTAINER.md: update the release procedure
- 27133d15 regenerate tests commons
- 726d316a align the include guards with the file paths
- 98460334 reformat with clang-format
- 9117bfa7 update the copyright notices to 2026
- d5ef869e regenerate tests commons
- 1b6538b1 #162: keep argc and argv intact in __wrap_main()
- 217806bb #161: add the board and startup variant platforms

## 2026-12-10

- 005807ec #160: add the barriers after enabling the FPU
- 723254b8 #159: align queue and pool elements to pointers

## 2026-12-09

- f96bf265 update the project rules for the suite layout
- a75a2478 re-generate top commons
- 46fbbef4 package.json: use the URLs of the rtos repository
- e903c8ff tests/package.json: re-generate tests commons

## 2026-12-08

- 1fb5927d tests/scripts/README.md: document xcdl-export.mjs
- 05e936ac package.json: update the scripts and actions
- 742e6a1c re-generate top commons
- 9d14458a package.json: remove git-pull-helper

## 2026-12-07

- 06c7fee8 update the tests for the cubemx device xpacks

## 2026-12-05

- fd5ad6d9 .github/workflows: rename the test workflows
- f0bfe7be tests/platforms: move the hardware init to the nucleo-f411re platform

## 2026-12-04

- fd110e08 package.json: remove the helper devDependencies
- 795efd76 tests/platforms: use the stm32f411ret6-cubemx xpack
- 1b0da315 tests/package.json: use the qemu-cortexm devices v1.1.0
- e29538c2 tests/platforms: use the qemu-cortexm devices xpack

## 2026-12-03

- 30c16a84 re-generate top commons
- 5c0b91eb CHANGELOG: use dashes for the list items
- a0b83c36 re-generate top commons
- bc91af52 tests/package.json: add the qemu-cortexm devices
- 7e4cad65 tests/package.json: use the tests v1.0.2
- 27d8a188 report only the hrclock steps back on QEMU

## 2026-12-02

- ee1cd8d7 re-generate top commons
- 58b7c8b3 #158: extract the test sources
- e9755e9d tests: fix the posix-arch references
- c44a1b29 tests/package.json: run the native CI test on non-Windows hosts only
- 02ca4813 tests/package.json: re-generate with the skipMeson and skipXcdl flags
- 54976afd tests/config: skip the xcdl files
- 866d5a61 tests/platforms: resolve the xpacks from the source folder

## 2026-11-30

- 2aede78e tsts/config/tests-templates.json update
- 7a255995 re-generate tests/platforms
- f226bb49 re-generate top and tests commons

## 2026-11-28

- efefcc37 tests: migrate to the build-helper 4.0.0 layout
- ae07a58c tests: rename the native platform to synthetic-posix
- 24ec220c tests/package.json: update libucontext to 1.2.0-7
- 79785e46 tests/package.json: use the @xpack-3rd-party scope
- 50c878c7 README: update the validator project link
- b2b2d7c6 tests/native: stop suppressing unknown warnings
- 6c6061a3 tests: use the @xpack-3rd-party scope for xpacks

## 2026-11-27

- f69d1390 silence the clang 20 and 21 warnings

## 2026-11-26

- 4b2c30b1 tests/package.json: use the new properties and the setup action
- c9104483 tests: add toolchains and clear-build-folder from build-helper

## 2026-11-25

- d63068b1 TODO.md: add Cortex-M code in the portable core
- a2ac2902 .claude/project.md: note Cortex-M code in core
- 0b5b6e61 #157: test the thread stack limit on Armv8-M
- 760cdaf9 #157: set the main stack limit on Armv8-M
- 4f14c720 #156: update the test instructions for the M33
- c14564a1 #156: add the QEMU Cortex-M33 test platform
- 335181b2 tests/package*.json: update actions
- 906685f5 cleanups
- 7ee3a281 tolerate small hrclock steps back on QEMU

## 2026-11-24

- 30c68bac re-generate the common skills; add .claude/project.md
- 1cf01fa1 .github/copilot-instructions.md: refer to CLAUDE.md
- 265774d4 .vscode/settings.json: enable chat.useClaudeMdFile
- 7f54c0c0 tests: print the exit code in the final message
- 9689da95 add xcdl-package.jsonc and the generated files
- b30064d7 add the common skills and the project rules
- 3a0d26c5 tests/package.json: fix the link-deps-all list
- d1236f02 config-common.doxyfile: fix the EXCLUDE paths
- 82819dc3 re-generate top commons
- d9273975 test-cpp-api.cpp: call the APIs used by the unit test (#155)
- 96ca1679 tests: add the unit test; move the functional checks from rtos-apis (#155)
- a90f8b74 test-cpp-api.cpp: thread created in a critical section

## 2026-11-23

- ef65a77e README.md: update the tested compilers
- aaa5b1f1 tests: portable guards instead of __ARM_EABI__ and legacy lists
- 461081d6 test-cpp-api.cpp: small stack thread with RTOS trace
- ffc4dd85 CODE-REVIEW-1.md: #16 status; follow-up on static constructors
- 9a7c6e2e os-app-config.h: doc OS_DISABLE_CORTEXM7_ERRATUM_837070_WORKAROUND
- a130e1fb CLAUDE.md: __ARM_ARCH only in one central check
- 7569c54c test-cpp-api.cpp: MSP at __stack; doc OS_DISABLE_CORTEXM_SET_MSP_VIA_VTOR
- 5903ab8a test-cpp-api.cpp: is_priority_valid() from NMI
- 6f8b7c26 test-cpp-api.cpp: thread with a small stack
- 6a11d028 test-cpp-api.cpp: thread woken by a static constructor
- d7a16bb2 os-core.cpp: perform a deferred reschedule at unlock (#154)
- d3001418 test-cpp-api.cpp: hrclock monotonic with a tick held pending

## 2026-11-21

- fa7327c5 package.json: 7.2.0-pre
- b5cfed35 add the review-and-fix project skill
- 71a738f3 CODE-REVIEW-1.md: findings, fixes and verification
- 8e7a8ff3 CLAUDE.md: portability rule for guards
- ac1ab52e estd/chrono: use std::chrono::ceil (#153)
- 01014a64 os-versions.h: 7.2.0, 2026
- 8cdf84e1 tests/package.json xpm-link-deps*
- cd01aa9b portable guards instead of __ARM_EABI__ (#152)
- d19a22e4 tests: separate link-helper
- 5551d96a rtos: a pending interrupt() ends the next blocking wait (#151)
- 3b4ccff3 rtos: clock expiry action inside the critical section (#150)
- e38aee07 rtos: pass on a consumed wake-up in semaphore, mempool, mqueue (#149)
- 5abc2758 os-mutex.cpp: timed_lock()/lock() failure paths (#148)
- 456815ae rtos: no kill() livelock while idle destroys the thread (#147)
- 7627491a os-condvar.cpp: timed_wait() result from what woke the thread (#146)
- e126b043 os-condvar.cpp: wait() error path restores the running state (#145)
- b885477a os-thread.cpp: flags_wait() tests and suspends under one lock (#144)
- 45584103 semihosting.h: HLT trap in the current instruction set (#143)
- f06f9252 startup: enable interrupts after DATA & BSS init; tick ignored until start (#142)
- e9552cee startup: no SystemClock_Config() before DATA & BSS init (#141)
- fdd5b71b rtos: document and test the C API one-shot timer default (#140)
- c2a5eee8 test-posix-io-api.cpp: open the partition by its registered name
- 5ff38de3 posix-io: __posix_write() from interrupts writes stdout/stderr to trace (#139)
- c3f90286 rtos: idle yields when any thread is ready; no WFI with instrumentation (#138)
- 96c18a3f libc: realloc() fallback when block size unknown; malloc_usable_size() (#137)
- 2ee9d0ce startup.cpp: British spelling in comment
- bf0b1551 rtos: flags raise/clear docs; thread::flags_clear() from ISRs (#136)

## 2026-11-20

- 93f34e1f os-evflags.cpp: fix port event flags instrumentation (#135)
- 576d35f9 cmake-format
- 0aa7e458 .cmake-format: enable_markup = False
- 78e3ed7b run clang-format
- 149bc938 fix maintenance scripts
- d26b2b3b package.json bump deps
- a38bf3c6 package.json: rename npm-link-helper
- d470d9e1 create maintenance and move files

## 2026-10-08

- 43ef532f add .clang-format-ignore
- 937becda cosmetics
- 21a0255f docs(test): the MPS2 AN385/AN386 flash comment says 128M
- c218ab1c fix(test): enable the FPU when the compiler targets one
- 15c050d3 fix(rtos): <cmsis-plus/rtos/os-decls.h> includes the C declarations again
- 2688d484 fix(rtos): message queue reschedules after waking a peer
- 4faeb39d fix(estd): std::thread::join() waits for the thread before freeing it
- 15271c9c fix(estd): std::thread keeps its own pointer to the bound function object
- d272fc60 fix(rtos): condition variable without lost signals, bound to its clock
- ba1d6b6f fix(estd): condition_variable::wait_for() trusts the kernel's timeout verdict
- 21d4aba8 fix(rtos): join() and thread destruction without a lost wake-up
- f9843d1e feat(rtos): implement thread::detach()
- ee3d961b fix(rtos): priority changes test and relink under one lock
- bb04e002 fix(rtos): resume() re-enqueues only a suspended or initializing thread
- 52ec317b feat(rtos): thread state destroying, claimed by exactly one destroyer
- 43a4da0a fix(rtos): mutex lock re-checks the owner after boosting it
- e4de046b fix(rtos): priority inheritance keeps the highest boost among waiters
- 64adfff0 fix(rtos): refuse a priority-ceiling lock before taking ownership
- d5cd567f fix(rtos): run timer callbacks outside the critical section
- ef9b9125 fix(rtos): errno in handler mode does not assert
- 34fda0ae fix(semihosting): fstat() keeps a file type the caller already set
- cf0d9648 feat(startup): exception handlers and fault dump for ARMv8-M Mainline
- accfb388 feat(arm): semihosting trap for ARMv8-M, and an optional HLT trap
- 6bf7410f fix(posix-io): block_device size queries tested the wrong condition
- 4a938b5d fix(posix-io): lock the deferred file-system and socket lists with scheduler lock
- f43bbac4 fix(posix-io): lock the deferred file-system and socket lists
- fd70a0a6 fix(posix-io): prevent file_descriptors_manager in handler mode
- ffe35b98 fix(posix-io): serialize the file descriptor table with scheduler lock
- 036290ea fix(posix-io): serialize the file descriptor table
- cc64888d fix(rtos): widen millisec before scaling in the CMSIS-RTOS API
- 90a3d19a fix(rtos): C API deletes mutexes and semaphores through their concrete type
- 445513d3 fix(rtos): C API timers default to one-shot
- 92259d7d fix(libcpp): steady_clock::now() without 64-bit overflow
- a3205433 fix(libcpp): error categories with static storage
- 38b9bab3 feat(libcpp): C++17 aligned operator new/delete
- 8ec79de8 feat(memory): usable size for the RTOS allocators, overflow-checked calloc()
- faf56ef7 fix(estd): polymorphic_allocator copy keeps its memory resource
- 6bcb782c fix(memory): block_pool asserts on a null result, not on a valid one
- f1ce8fb2 fix(rtos): emit this_thread::suspend() out of line
- 19c31855 fix(posix-io): match newlib's syscall return types in the weak aliases
- 9a2bba8b fix(utils): list iterators call node_->next()/prev()

## 2026-10-04

- 809e64fd add int reserved to DIR structure (#97)

## 2026-10-01

- 7f1ce5ca add claude

## 2026-09-30

- 37b41fb0 workflows updates
- 7b178d9a tests/package.json: skip native tests on windows
- 91dec74a workflows updates
- 6f1d62da cosmetics (#95)
- 455e2641 workflows updates
- 0bfe15ce workflows updates
- d035de5b workflows update (pr, all)
- f2687d92 workflows: fix concurrency

## 2026-09-29

- 0a95beeb package-lock.json update
- f1e87a14 Merge branch 'xpack-development' of https://github.com/micro-os-plus/micro-os-plus-iii into xpack-development
- 1f3aecfd workflows update (pr, all)
- 876ad7cb cleanup
- 5971aafa READMEs updates

## 2026-09-20

- 3a22a06b package.json add link-deps-bative-cmake-sys
- af045f04 package.json fix git-clone-deps
- caa381f2 update developer info
- 0ca480a9 update developer info
- 433dff2b update developer info
- f43d5008 update developer info

## 2026-07-18

- c47f806b ci.yml update deps
- fc6be34f fix copyright notices

## 2026-07-17

- fa8836d8 re-format cmake
- 2e469762 move tests below sources
- 1683e315 platform f411re: add README
- d1e253e0 platform f411re: add SVPrj
- 8f781245 add *-format.sh scripts
- 5120befc re-format c/c++
- 0095f108 package.json updates
- 8fe98081 .gitignore remove .settings
- 4bedd13c config & settings update
- cd36f727 update copyright notices

## 2025-10-03

- be875697 platform pico fix reset core0

## 2025-09-30

- d6cdd83b platform pico CMakeLists.txt update
- 66148dd5 rtos-apis-test enable all instrumentation options
- 543f0c16 platform pico CMakeLists.txt update
- 60a5b703 platform 411re instrumentation.jdebug _start
- 6783ee89 add copilot-instructions.md
## 2026-12-02

* v7.2.0-pre.1: the SMP work is built and tested the way the upstream
  `micro-os-plus-iii-suite` does it, inside the SMP suite
  (`micro-os-plus-iii-smp-suite`, where this repository is `rtos/`);
  `os-versions.h` brought in line with `package.json`
* 3aea937e workflows: the suite's, unchanged
* 7c4db2dd tests: the suite's groups, generated from the configuration lists
* ef2a5251 tests: links the suite's way, with check-links
* 5ae8650f tests: the suite's common files and platform contract
* 58665b35 tests: the suite's third-party packages
* ebb14c8a tests: the suite's names: synthetic-posix, setup, link-dependencies
* 305b642b tests, docs: the ports and device packages generated from xCDL
* 52a1a380 xCDL: generate CMakeLists.txt and meson.build from xcdl-package.jsonc
* 8f8d82d7 docs: add the scripts that keep TEST-List in sync and make the PDFs

## 2025-09-24

- 2156c038 tests/package.json bump deps
- 4e4fe85f CHANGELOG fix typo
- 2bdf878d 7.1.0
- 504ddc8b prepare v7.1.0

## 2026-11-25

- #157: on Armv8-M and Armv8.1-M (Cortex-M23, M33, M55, M85), the main
  (interrupts) stack is protected by the hardware stack limit register
  `MSPLIM`, set at the beginning of `_start()`, instead of overflowing
  silently into the heap, and the thread stacks by `PSPLIM`, set by the
  Cortex-M port at every context switch, instead of overflowing into the
  adjacent memory; the overflow is reported by the `HardFault` or
  `UsageFault` handlers (`STKOF`). It needs the ports to provide
  `port::interrupts::set_stack_limit()` (an empty inline function when
  there is no hardware support; the Cortex-M, POSIX, AArch32, and
  AArch64 ports do).

## 2026-11-23

- A context switch requested while the scheduler is locked (for example
  to a higher priority thread woken by `mutex::unlock()`) is performed
  when the scheduler is unlocked, instead of at the next tick. It needs
  the ports to record the request in `scheduler::is_reschedule_pending`
  (the Cortex-M and the POSIX ports do).

## 2026-11-21

- **Behaviour change:** 445513d3 C API `os_timer_construct()` and
  `os_timer_new()` with `NULL` attributes create one-shot timers, as the
  C++ API does; up to 7.1.0 they created periodic timers. Applications
  that relied on it must pass `os_timer_attr_get_periodic()`.
- **Behaviour change:** `OS_HAS_SYSTEMCLOCK_CONFIG` is no longer used and
  is now an error. The default `os_startup_initialize_hardware_early()`
  no longer calls `SystemClock_Config()` (added in 7.1.0 by 017e4745),
  since the STM32CubeMX code uses the HAL, which requires `HAL_Init()`
  first and initialised globals. Call `HAL_Init()`,
  `SystemClock_Config()` and `SystemCoreClockUpdate()` from the
  application `os_startup_initialize_hardware()`.
- **Behaviour change:** a `thread::interrupt()` which arrives while the
  thread is not yet waiting is no longer lost: the next wait which would
  block (thread event flags, clock sleeps, semaphores, mutexes, message
  queues, memory pools, event flags) returns `EINTR` immediately. Before,
  such a wait blocked until its event, then returned `EINTR`. The flag
  stays set until cleared with `interrupt (false)`; code that leaves it
  set and keeps waiting now returns at once instead of blocking.
- **Behaviour change:** `os_startup_initialize_hardware()` has a weak
  default again (on Cortex-M it calls `SystemCoreClockUpdate()`;
  elsewhere it does nothing). Up to now there was no default, so an
  application that did not define it failed to link.

## 2025-09-24

- v7.1.0 prepared
- d1f6e815 package.json bump deps
- 2a509c8a test instrumentation without more enables
- 1d0d0877 revert empty list optimisation, it fails on native
- 2ef1fd7a make compile natively
- c6248578 Revert "#93: optimise reschedule()"
- 0741834e #93: optimise reschedule()
- ecd7b0c2 rename OS_ENABLE_INSTRUMENTATION_*
- c922a715 test-iso-api.cpp skip clock tests when instrumented
- e9b6b63e define is_reschedule_pending

## 2025-09-23

- 2bfd5b77 instrumentation.h: more granular includes
- 1a062fd1 split instrumentation.h into namespaces
- 912cde40 move SEGGER_*_Conf to platform 411
- aa98c6d1 instrumentation split code with segger/system-view
- 86cb3542 implement last file_system functions

## 2025-09-19

- f85c6aab .vscode/settings.json updates
- 6eeab4f0 package.json updates
- a0d96957 platform 411 add ozone launcher
- 35388f90 platform 411 update CMakeLists.txt
- daafb3e0 rename instrumentation-config.cpp
- 69748b5a test-cpp-api.cpp add some more calls
- af2f414b add partial file_system instrumentation

## 2025-09-18

- d8a00fa0 add block-device & file  instrumentation
- a9dbae5e this_thread::suspend moved to non inline
- fee1bf2e instrument yield and suspend

## 2025-09-17

- 94be212a instrumentation renumber events
- 1d1b7f50 instrumentation fix exit_isr_to_scheduler logic
- 7d5ca16b *THREAD_INTERNAL_EXIT
- 720f88e9 add this_thread::flags_clear instrumentation
- 15a2d535 move this_thread::flags_clear to non inline
- 0433f0b3 add thread::internal_exit_ instrumentation
- f816d807 add semaphore::reset instrumentation
- 1b24cb87 add mutex::prio_ceiling_set instrumentation
- adbbbca7 add mutex::reset() instrumentation
- 214ae2d9 add scheduler::preemptive() set instrumentation
- f7ffe480 add scheduler instrumentation

## 2025-09-16

- 146d41f4 move initial instrumentation to non inline
- 48266ec0 add more thread instrumentation
- c903acce add timer instrumentation
- b8ae56b8 make scheduler lock/unlock to non inline
- 7e43e0cb add condition_variable instrumentation
- f55341da event_flags::clear() instrumented
- 07fe4119 thread::flags_clear() not inlined and instrumented

## 2025-09-15

- 01d3da41 add instrumentation to mqueue & mempool templates

## 2025-09-14

- 11b59024 add instrumentation to rtos-api-test
- 6f25ad98 instrumentation-test updates
- 89b590f0 add clocks instrumentation
- 32920e59 os-clocks.cpp: update clock names
- 2e9eaea4 clock::clock() non inline

## 2025-09-13

- 5b2151fb instrumentation more explicit macro names
- f4be6ede add thread flags instrumentation
- 95754397 instrumentation.h base values with 200
- 86014800 os-evflags.cpp instrumentation code reorder
- f802b11a #92: add thread::flags_get()
- 128c3536 separate SEGGER_SYSVIEW_RecordEndCall
- 6eaa1fb4 #91: allow anonymous objects

## 2025-09-12

- 8d4102e0 top CMakeLists.txt: add instrumentation.cpp
- 87cd6341 trace-segger-rtt.cpp: use SEGGER_RTT_HasData()
- 5ea8464c initialise-free-store.cpp fix messages
- faa8e428 exception_handlers.c add __disable_irq() in Reset_Handler
- 2cbd20a0 add event_flags instrumentation
- b6cfdad3 os-memory.h: cosmetise message
- 169105c1 add instrumentation.jdebug
- e8f5dd22 f411 cmake add instrumentation-test
- 4a6360b3 f411 cleanups
- cd2d12e9 f411 initialize-hardware with MX_GPIO_Init()
- 60ccf55d f411 dependencies update with instrumentation * system-view
- 2c8f836a f411re cubemx with main
- 198d67b7 blink-test verbose ticks & cycles
- 65faf635 extract instrumentation-test

## 2025-09-11

- 543da228 instrumentation rename memory_resource
- a7c024ff instrumentation add timeout to mutex timed_locked
- 440a982f make heaps & pools names more verbose

## 2025-09-10

- 50414365 add memory_pool instrumentation
- a570a40b instrumentation semaphore updates
- 696f1052 instrumentation message_queue update
- 2058983c instrumentation mutex update
- b086a47e instrumentation semaphore updates
- 8b861cdb instrumentation.h rename OS_INTEGER_INSTRUMENTATION_ID_BASE
- 90080439 add mquueue instrumentation

## 2025-09-09

- b82a7273 add semaphore instrumentation
- fb09da34 move mutex instrumentation for destroyed to .cpp
- adfb1762 instrumentation.cpp cleanups in exit()
- 97aa5e68 add mutex instrumentation
- bfdaa10e trace-segger-rtt.cpp use SEGGER_RTT_Write()
- 697e7f0f #90: __disable_irq () on exit
- 017e4745 #89: call SystemClock_Config() during early inits
- c1a20d60 add heap instrumentation
- 512f9b77 add thread instrumentation

## 2025-09-08

- cff15c27 add interrupt instrumentation
- c77b6c46 os-idle.cpp: optimise call to yield()
- 354464c5 os-idle.cpp OS_DISABLE_WAIT_FOR_INTERRUPT
- e734e5a4 add basic instrumentation
- 64fafbba add cause to suspends

## 2025-09-05

- 98b17a55 #88: optimise yield() to avoid unnecessary reschedule

## 2025-09-04

- bbfd0230 f411re cubemx update


## 2025-08-24 - 7.0.1

- 3026e1f2 7.0.1
- 472377fa CHANGELOG update
- 72ae5a4 package.json updates
- 2cd5b53 package.json add git-log
- baa451c tests/mutex compute sigma
- 9dd4579 tests/package.json bump deps
- f2d5a3a tests updates
- e44bde2 re-format sources with clang

## 2025-08-23

- cb0012a tests/platforms re-format
- 3dbdef5 tests/package.json update
- 10cefc8 add .clang-format
- b7dffd3 tests/CMakeLists.txt update
- f1bb63f tests/platforms/nucleo-f411re updates with blink-rtt
- 3afb6c2 tests/platforms/native updates
- ef78cf5 tests/cmake/tests-main.cmake do not include platform-library
- 84cf6ba tests/device-qemu-cortexm re-format
- 45214cd test updates with os-app-config.h & cosmetics
- ff7b042 trace-segger-rtt.cpp: silence warning & fix cast

## 2025-08-20

- 01bb68e ci.yml updates
- de5a1eb tests/package.json fix actions
- 23acad2 ci.yml use *-ci actions
- 99fa12d tests/package.json add *-ci actions
- 26f4ea0 tests/package.json bump deps
- 5b0157c ci.yml bump deps
- 348fd85 rename xpack-development
- 86bad1b .vscode/settings.json update
- 6f04568 update tests cmake & silence warnings
- 3efeb6d silence warnings

## 2025-08-18

- 214a616 update copyright licenses

## 2025-08-14

- 74f58fc move tests to platforms

## 2025-06-05

- 7126cd6 cosmetics in doxygen pages
- 9aa7d17 cosmetise doxygen pages

## 2025-05-30

- 65f10af @details cosmetics
- 77ecdcb os-timer.h move some @details to header
- 6cb4841 os-decls.h fix @brief
- 426e0bb disable some metadata to avoid doxygen errors
- aa43bfd move some @details to headers
- 35b1597 device-serial-buufered.h fix @ingroup
- c12b2d1 os-app-config.h cosmetics
- e47df1c modules.dox add  @ingroup micro-os-plus
- 4b5e362 rework ///< comments

## 2024-06-19

- 27a2a22 Merge branch 'xpack-develop' of https://github.com/micro-os-plus/micro-os-plus into xpack-develop
- a237ad5 update to stlink-dap.cfg

## 2024-06-18

- cced69f top package.json updates
- 4ff4389 package.json: re-enable F7 tests
- 36b4074 package.json: cosmetics
- 0870199 cmake cosmetics
- f85c540 ci.yml: update deps

## 2023-10-12

- 2277fcf package-lock.json update
- d766c69 package.json: bump deps

## 2023-10-11

- d3d3a12 README update
- fdc5936 README update
- 2babf8f rework -rpath list
- 96988b4 package.json: reorder actions
- 50f4ce1 package.json: bump deps
- 7830710 Merge branch 'xpack-develop' of https://github.com/micro-os-plus/micro-os-plus-iii into xpack-develop
- 607132a native: switch from -static-* to -rpath
- bcfb455 pacakge.json: add clone-deps
- d554664 pacakge.json: bump deps
- b93e858 README update
- 2275099 native/CMakeLists.txt: -lunwind for linux
- c4c2d35 package.json: bump deps
- 61cf336 Merge branch 'xpack-develop' of https://github.com/micro-os-plus/micro-os-plus into xpack-develop
- 1e8724f README update
- 1f22d17 CMakeLists.txt: use -static-* for Linux too
- 623b9fc package.json: bump deps
- dbe344f package.json: bump deps
- 79e3cfc ci.yml: bump deps
- db8f108 add cortex-m4f

## 2023-10-10

- 626b3a0 lists.cpp: silence warnings
- 9954e66 README update
- 5068ff4 package-lock.json update
- a47e6ff package.json: add clang 16
- 0500f59 package.json: add gcc13
- b595215 package.json: hide nucleo f7, h7
- 51a378a package.json: bump deps
- 801259a remove local get-libraries-paths.sh
- e5e3f7c native/CMakeLists.txt: -rtlib=compiler-rt
- a6ef72a native/CMakeLists.txt: comments
- e588069 silence warnings
- ebc48ae estd/thread: disable struct hash, deprecated unary_function

## 2023-09-26

- d210627 tests/f767zi/README: document alternate openocd

## 2023-07-22

- cf67683 README update
- ba876cb README update

## 2023-07-21

- c04f4cd README update
- 26ddfca ci.yml: update paths-ignore
- 41bc144 doxygen updates
- 7a91fc6 README updates

## 2023-07-19

- f649a2a ci.yml: test on linux & macos
- bcbe088 ci.yml: run linux tests
- 6d689af tests/package.json: remove meson
- 4eb4fbb ci.yml: revert to setup-node
- 0dd7f54 ci.yml: which npm
- c5a8283 ci.yml: show env before nvm
- 3a2d124 ci.yml: use nvm for node
- 1b1afc8 ci.yml: try node 20
- c2c7e2a ci.yml: sudo chown
- a5763e2 ci.yml: update actions
- d4c7572 ci.yml: -C tests
- d2e365a add ci.yml
- 668b58b README update
- 867d464 CHANGELOG update
- 43944ba README updates
- 22f4939 package.json: move scripts to actions

## 2023-07-18

- 74e207f CMakeLists cosmetics
- 5b9e805 README update

## 2023-07-14 - 7.0.0

- c776ff6 README update
- 0a5cbee README update
- 197d1f3 tests/READMEs update
- c66306f README update
- 32e3e6e os-version.h: remove -beta
- v7.0.0 released
- 0d39158 tests/package.json: update devDependencies
- abcf6f4 package.json: minXpm 0.16.2

## 2023-07-13

- 39e0a50 tests/rtos-apis: cleanup workarounds
- b8480e5 cmake update for cubemx
- d862e0b package-lock.json update
- e841261 update cubemx code
- d8bf213 rename stm32f767cubemx
- 25d385b rename stm32f411cubemx
- 0fa468d READMEs updates
- 0de5218 app platform-nucleo-h743zi

## 2023-07-12

- 1d3e7ff package.json: add nucleo-f411re
- 0463f2d rtos-apis: add \n workaround
- 29e6f91 platform-nucleo-f767 update to cube 6.9.0
- 1cf5c82 add platform-nucleo-f411re
- 2f0f47e tests: separate platform sub-folder
- 137a8d6 rtos-apis main.c semihosting test commented out
- da25cd3 platform-nucleo-f767zi README update
- d672e21 openocd gdb_port disabled

## 2023-07-11

- feab5be package.json: 7.0.0-pre.2
- 95eb4d2 silence struct stat warnings

## 2023-07-05

- 1562b11 temporarily enable release test for f7676
- c5d2066 cmake cosmetics

## 2023-07-04

- 5460752 tests README update
- 6ff0f5e tests READMEs
- ae3315e package.json: fix pico link-deps
- 7ee1cde package.json: separate openocd-dependencies
- 06c0443 package.json: separate arm-cmsis-dependencies
- 1faa181 package.json: remove BuildVerbose
- 0d8e9c0 cmake cosmetics
- 622440b add platform-nucleo-f767zi
- 4d046e5 exit.c: OS_ENABLE_BKPT_ON_EXIT
- 67b84c9 assert.c: use OS_INCLUDE_ASSERT_FAILED
- 0a4a524 .vscode/settings.json: ignoreWords

## 2023-07-03

- f90828a add stm32cubemx initial content
- b823423 package.json: min 0.16.2, devDeps in new format
- fa469a5 README update
- 08485d5 README update
- eed10e9 tests/package.json: add xpm run test
- c295557 remove Eclipse files
- b03c306 README update
- 02838f1 move test to deprecated
- 0264f31 tests: uniform OS_TRACE_*
- e19082d add OS_TRACE_RTOS_SYSCLOCK_TICK_BRACES

## 2023-07-01

- 6dcbec8 sections-flash.ld: no vtable, .rodata
- 4e99e35 tests: prefix device & platform with MICRO_OS_PLUS
- 2e6cfb4 add raspberry pico platform
- a45ea79 .vscode/settings.json: ignoreWords
- 8fed17d tests/CMakeLists.txt: re-enable all tests
- 7a3af2a startup.cpp: start with empty line
- db903f8 test-iso-api.cpp: OS_INCLUDE_RTC_TEST

## 2023-06-30

- ecd75ef */platform.h: use ARM_CMSIS_VALIDATOR_IRQHandler
- 84ec251 os-hooks.h: silence warning
- 2359c3c cosmetics
- f773760 explicit include os-app-config.h
- 35406e0 use micro-os-plus::common instead of globals

## 2023-06-26

- 4801002 add platform-qemu-cortex-m3
- 671ee0f package-lock.json: update
- b8abacc cmsis-os-validator: disable INTERRUPT_PRIORITY (4)
- 09a2f28 cmsis_os.h: silence warnings
- 5ddd438 CMakeLists.txt cosmetics
- c60efc4 CMakeLists.txt add subdir "cmsis-os-validator"
- a09d110 globals.cmake cosmetics
- d877272 add tests READMEs
- 9692618 vectors-cortexm.c: add WDT_IRQHandler
- 6b640ba add platform.h

## 2023-06-25

- a66b37f CMakeLists: add include/cmsis-plus/legacy
- 7de8255 add cmsis-os-validator
- a3358ee silence -Wc++-compat
- 4d8b70f #if defined(OS_USE_OS_APP_CONFIG_H)
- 7a91b74 #elif defined(__APPLE__) || defined(__linux__)

## 2023-06-23

- 3fefc02 tests/rtos-api: OS_TRACE_RTOS_SYSCLOCK_TICK
- ad7ab37 mutex-stress: OS_INCLUDE_LIBUCONTEXT
- 2c021aa tests/CMakeLists: remove "tests-bin"
- 930884b add mutex-stress
- 826f8ba platform-m0: fix qemu machine & cpu
- c2f8bbc platform-cortex:  xpack_add_cross_custom_commands
- ef949f5 platform-native: move *_POSIX_STDOUT to CMake
- 6abbcdf platform-m7: move link options to globals
- 841ca41 platform-m0: move link options to globals
- a47a242 platform-native: move link options to globals

## 2023-06-22

- 957e694 tests/README update
- 3a77ffd tests/README update
- b317a58 reset-hardware.c: include diag/trace.h
- 950a47a update copyright notice
- bf7f3d3 add OS_DISABLE_RESET_HARDWARE
- 7e6f87e tests/README update
- 39c167b package.json: skip gcc tests Apple Silicon macOS
- e4e279d tests/README: add failures
- 1f69d51 #define OS_INCLUDE_LIBUCONTEXT
- 5560698 revert to OS_USE_TRACE_POSIX_STDOUT

## 2023-06-21

- 816a320 tests/README update
- f1200fe .vscode/settings.json: ignoreWords
- 9620a1d README-MAINTAINER update
- d4b594f package.json:  "7.0.0-pre.1"
- aac9c87 tests/README.md updates
- 538c2ef tests CMakeLists: fix typos
- cfe510a test-cpp-api.cpp: silence warning
- 6d51060 test-cpp-api.cpp: comment out struct
- 3eea085 rtos-apis/os-app-config.h:  INTERRUPT_PRIORITY
- 7c4fd5a globals.cmake cleanups
- abc9b65 add platform-qemu-cortex-* tests
- 5d5a4cc platform-native: fix map.txt
- 8367cb7 platform-native: move PLATFORM-NATIVE to globals
- 3b41d85 platform-native: clean unused includes
- 70dad18 exception-handlers.c: init SCB->VTOR
- 2ca9340 exception-handlers.s: enable FP
- 669fb75 exception-handlers.c: MSR msp
- 42b47e5 comment out redundant struct
- 2d085be reset-hardware.c: __builtin_unreachable()
- 573b1cb reset-hardware.c: no redundant NVI_SystemReset()
- aea9aa8 startup.cpp: use C++ casts
- 54a052c startup.cpp: remove redundant _start() definition
- 6ef4e46 add #pragma to silence gcc warnings
- 149c94b use __asm__
- c03454a semihosting.h: add __cplusplus extern "C"

## 2023-06-18

- 4b60deb package.json: remove devDeps & deep-clean
- f0fa5b3 .vscode/settings.json: xpack & npm exclude
- 80b6c28 MIT link in lower case

## 2023-06-16

- e69d7f6 tests/package.json: remove npm scripts
- 713bc7b .vscode/settings.json: exclude tests
- d1c5cfc README-MAINTAINER update
- 4835904 cmake update for tests sub-folder
- e06f693 .vscode/settings.json: xpack.exclude
- 4bf3d6f add tests/LICENSE
- 1229e4f move package.json to tests/package.json
- 4521dbb README-MAINTAINER update
- 1e7a2aa cmake: disable -rtlib=compiler-rt, it fails on arm
- 70da846 cmake: -flto on Release on all platforms

## 2023-06-15

- 35537b2 cmake: use -Wl,-rpath instead of LD_LIBRARY_PATH
- 37bb3bf README-MAINTAINER update
- 5edf99e cmake: add -lunwind for clang
- 82ef64d cmake: use -rtlib=compiler-rt
- b1b36a6 test: comment out fflush()
- 625dca1 os-version 7.0.0-beta
- 5889133 cmake: -fuse-ld=lld only on non Apple
- 6cab4ab cmake: -stdlib=libc++ only on non Apple
- 330b3d1 os-app-config.h: use _FWRITE_STDOUT
- 60ac088 native/cmake: -stdlib=libc++ only for C++
- c56015b cmake: -stdlib=libc++ for clang

## 2023-06-14

- 53e4f4d README-MAINTAINER update

## 2023-06-13

- 69e346e README-MAINTAINER update
- dd2e698 README-MAINTAINER update
- 440acc8 .vscode/settings.json: ignoreWords
- 2bb94e3 add README-MAINTAINER.md
- 4adad52 platform-native: add libucontext
- 7f6824f package.json: add @xpack-3rd-party/libucontext

## 2023-06-11

- 9facdb5 .vscode/settings.json: ignoreWords
- fecf169 remove trailing dots in messages
- 9d4afc2 os-clocks.cpp: use {t t} in os_systick_handler()
- 34abf78 test-cpp-api.cpp: move blk definition down
- 3bc89ca os-app-config.h: enlarge stack size for posix
- 989d669 globals.cmake: commented out -g
- d88677d #84 os-thread.h: always abort() on stack underflow

## 2023-06-09

- 8a61d7a add launch.json
- db84bd4 .vscode/settings.json: displayFormat hex
- 3acaa18 os-sched.h: update {C C} {U U}
- 128197a tests: silence warning
- 508c403 tests: update thread_state[]
- b3681be tests: add fflush(stdout)
- 72d9ea5 tests cosmetics, remove trailing dot

## 2023-06-08

- 0209dc3 libcpp/new.cpp: operator delete() with #pragma
- 7fd8c36 estd/thread: fix clang warning
- 2c82f26 platform-native: use LD_LIBRARY_PATH
- 37f7625 add get-libraries-paths.sh
- 115a918 add #pragma to silence warnings
- 68b3399 .vscode/settings.json: ignoreWords
- 92de959 package.json: add actions for all toolchains
- 4c0b3a4 platform-native/cmake/global.cmake warnings
- 4f6e9f2 cosmetics
- 219ea63 driver/usb-*: add @todo
- 3748139 estd/memory_resource:  redundant __throw_bad_alloc()
- 36e6015 posix-io/types.h: redundant os_startup_initialize_args
- 8d9fe1b os-decls.h: remove redundant os_main();
- eb8ce9c os-sched.h: remove redundant cpu_cycles()
- d4043b1 os.h: include os-c-api.h
- a94c843 new.cpp: remove duplicate operator delete()
- f8e049f block-device.cpp: add static_cast<>
- 5762200 block-device.cpp: add default switch case
- aea6bf7 os-idle.cpp: duplicate os_rtos_idle_actions()
- 80f7d3f os-mempool.cpp: add static_cast<>
- e17500a os-thread: fix exception missing reference
- 7ed1e25 tests/rtos-apis: add casts
- 3e31197 comment out redundant struct and class
- 920d244 silence warnings with #pragma
- 39a79e7 #83: make os::posix::io::type an enum class
- e8c16a2 #82: rename get_file_system()

## 2023-06-07

- a073233 silence clang warnings
- 3f2262c remove empty statements to silence clang

## 2023-06-06

- fecfe0c clang -Wno-unknown-warning-option
- d47e114 update for micro-os-plus-iii-posix-arch
- f89d19f package.json: add del-cli devDependence
- da91a82 package.json: add xpack actions & build configs
- 90e8d2a add CMakeLists.txt micro-os-plus::iii
- 598d429 .gitignore
- fe4a0a7 att tests with platform-native
- accb633 cosmetics: separator lines
- 93bea58 fix extra ; (formatter bug)
- f192d75 usart-wrapper.h: remove duplicate members
- 99a6d82 add missing override
- 7cb3154 fix trailing comma in enums
- 39ebf4f silence clang warnings
- 8cfaea6 fix doxygen clang warnings

## 2023-06-05

- da1b5e2 os-thread.cpp: fix typo
- eb8cd21 #81: update is_constructed() documentation
- d4b9c92 add CHANGELOG.md
- 6a05683 .npmignore updates
- 84c3c93 package.json: updates

## 2023-06-01

- 0506af2 assert.c: os_irq_critical_enter ()
- e63f613 os-thread.cpp: doxy update
- 2b72a1f #81: remove func_ from reuse logic checks
- 75eedc7 #81: rename th_enable_assert_reuse
- 2e41ede #81: add th_assert_reuse to .c code
- 8b5e375 #79: !os_irq_in_handler_mode() in assert.c
- 5467d62 #79: prefix message with \n

## 2023-05-31

- ddcebba #81: add thread::is_constructed()
- 62e0234 #81: OS_INTEGER_RTOS_REUSE_MAGIC on release too
- 3ce1dad #81: rename th_assert_reuse
- d4757e8 modules.dox: fix typo
- ff7b795 #81: make assert logic more robust
- 21139c0 #81: check th_check_reuse
- 9fc7791 #81: add thread attribute::th_check_reuse
- a88e891 #81: add OS_INTEGER_RTOS_REUSE_MAGIC
- 9795a01 #81: add thread state::initializing
- 0920f5d #80: avoid already gone message

## 2023-05-30

- b7ec1e4 #79: display current thread on asserts
- 9a9d4f3 doxygen: If the _attr_ attributes...
- 9c0ead8 #79: display current thread on asserts
- 2b1cc45 #78: add support to clear statistics
- ba9d62b test-iso-api.cpp: skip std::thread tests
- ee51b65 thread_internal.h: silence cast warning

## 2023-05-29

- 0cb1659 os-c-wrapper.cpp: @ref syntax
- 8031082 exit.c: doxygen metadata @param code
- 1c446ae doxygen metadata: @par returns Nothing
- 9592083 main.md: update

## 2023-05-28

- 9d9ff03 logo.png: make transparent
- 669d3d4 main.md: change svg
- fe9c10a main.md: cosmetics
- 0e9bb2d main.md: remove card link
- f7a3ccb add package.json
- b02af6d main.md: use cards
- 3060ec1 doxygen/pages: rename .md
- 8b10118 main.markdown: update
- 9e6fb75 doxygen/pages: rename .dox

## 2023-05-25

- 4aae11c README update
- 435c858 .vscode/settings.json: ignoreWords
- 77abaec launchers update for gnumcueclipse
- 1c09a40 add tests/README.md
- e13752c test/sema-stress: increase stacks
- 2c9992e test/sema-stress: fix extern
- 16a442b thread: silence unary_function<>
- 7c8baff add OS_INCLUDE_STD_THREADS
- d34b2fb os-c-wrapper.cpp: silence cast-function-type
- 21562c6 os-c-wrapper.cpp: silence sign-compare
- 17a8598 net-stack.cpp: silence -Wnonnull
- fb38d93 os-decls.h: comment out constructors/operators
- c0277b6 io.h: silence socket shadow
- d04c71c c-syscalls-aliases-standard.h: fix __posix_tcdrain
- 2fe30f2 add override
- c68687f trace.cpp: fix trace_vprintf(...,  va_list args)

## 2023-05-21 (v6.3.17)

- v6.3.17 released
- d3ab18d os-versions.h:6.3.18-beta
- 81f2ab2 prepare 6.3.17
- 0869a4b os-version.h: remove -beta
- 77b2b44 os-memory.h: disable doxy for operator()
- 5910137 c-syscalls: disable doxygen

## 2023-05-08

- 2f1a3b8 #75: cannot clear members in destructor

## 2023-05-04

- 46e2836 #76: Exclude socket definitions used by LWIP

## 2023-05-03 (v6.3.16)

- v6.3.16 released
- 9ecdf5d #75: Revert statically initialised lists to BSS
- a03bcaa os-version.h: bump 6.3.17-beta
- 466c8d6 prepare v6.3.16
- 1b1fcf0 #74: add os_thread_kill()

## 2021-01-13

- 9581626 remove package.json, it is not an xPack
- 8fc1277 README: revert to pre-xPack status

## 2020-12-23

- ce4a741 module-rtos.doxygen: fix typos

## 2020-11-20

- 8243a00 README: license badge
- 1e118cd Merge commit '021db18b01147cb2441aef9e7f49ae06de00aca1' into xpack
- 021db18 cleanups for first xPack release
- 9a6f9ac cleanups for first xPack release

## 2020-10-12

- 096dfc3 Merge pull request #57 from LnnrtS/fix_exit_no_return
- 7b6b984 missing noreturn attribute for _exit fixing to remove compiler warning

## 2020-10-06

- 9508c96 Merge pull request #55 from LnnrtS/topic-50
- 63655cd messages of message_queue need to be at least the size of a pointer. Check as early as possible for this requirement to not fail with a less specific assert().

## 2018-11-21

- a6b4410 [#48] posix-io/char-device.h: add override
- 4b5e21b os-version.h: bump 6.3.16-beta

## 2018-11-19 (v6.3.15)

- v6.3.15 released
- 1ea30f6 prepare v6.3.15

## 2018-11-09

- e8bea4f [#47] stack::available() comment (size in bytes)

## 2018-10-25

- e73681f README: doxygen version notice
- d9fd328 [#46]: protected mutex, do not kep ownership if error
- 87c694d os-version.h: 6.3.15-beta
- bfdd9c3 [#45]: rtos/os-core.cpp: check locked()

## 2018-08-15

- 3b61444 os-thread.cpp: explain TODO in inherited

## 2018-08-13

- 689399c os-thread.cpp: priority_inherited() doxygen

## 2018-07-04

- da2aa42 reorder changes in reverse

## 2018-07-03

- 0d58744 change-log: add #44 bug fix
- 27b2f34 change-log: prepare v6.3.14
- 0d770b6 README: prepare 6.3.14
- fff03f4 os-version.h: remove -beta
- 107b1d5 [#44] os_main.cpp: add os_main_thread cast

## 2018-07-02

- f61c709 test/rtos: enable all Chan tests
- 6d7c88d test/rtos: fix block device ram addressing
- f00c652 memory: rename internal_align_

## 2018-06-29

- f974153 posix-io/file-descriptors: use const reserved__
- 975676f posix-io/file-descriptors: add used()
- 7ee4702 posix-io/file-descriptors: ren allocate/deallocate

## 2018-04-15

- 6742761 tests/rtos: use posix::opendir()
- 5ad09cb tests/rtos: use posix::statvfs
- 5b0624d posix/dirent.h: add comments & link to POSIX
- be67fba posix: directory close() add trace message
- 308b5d4 posix: fix file_system statvfs friend
- 4ae4998 posix: directory memset dir_entry
- 5a9d24f utils: lists.cpp explain link asserts
- cd0fed6 test/rtos: skip some tests on mac
- e60146f libc/stdlib: timegm.c add cast
- 7f2ec8b test/rtos: simplify my_block
- d5dadf5 test/rtos: remove is_opened()
- 102785f posix: adjust path skips extra '/'
- 7f6025e posix: static opendir rewritten

## 2018-04-14

- 41ab8cd test/rtos: skip some tests that fail on apple
- aad63d5 test/rtos: more chan test cases
- 3a2a6d7 [#41] add timegm()
- e7931eb posix: remove is_open from vmount

## 2018-04-12

- db1c64e tests/rtos: increase dynamic size to 14 KiB
- 54fcbc1 cosmetics
- fd34905 memory: add class name to trace output
- b584330 memory/first_fit_top: add do_align()
- 589b030 test/rtos: disable fat32 test
- 10a8908 test/rtos: main stack 4000
- 6692414 posix: deallocate in file_system_impl destructor
- 5b7e61b add preliminary chan test
- d0e8721 posix: more validations
- c68d2bb posix: explicit clear() for static lists
- f81ba5f posix: check is_opened()
- 2b75771 posix: add is_opened() to io
- 3a25773 posix: add more overrides

## 2018-04-10

- 6e56da7 posix: make file_system_ a reference
- 0eb705f posix: add friend class with self classes
- 2b9e889 posix: fix sloppy references (offset, open_count)
- e82bf00 posix: remove self references

## 2018-04-06

- 84eb384 [#40] posix: add statvfs()/fstatvfs()
- cfbcf1d posix/file-system: make most impl abstract
- 210cd39 posix/termios.h: update for POSIX

## 2018-04-05

- e609eb3 fix new clang 9.1.0 warnings
- 4a91f23 posix: standard check for POSIX uses unistd.h
- 3b19242 [#36] posix: add tc*() to aliases

## 2018-03-31

- 6399cc2 posix: BLOCK_DEVICE, CHAR_DEVICE

## 2018-03-30

- 648c3d4 doxygen/README update
- 3b65d35 rtos: use OS_IS_CROSS_BUILD
- 158613d rtos: use OS_HAS_STD_THREADS
- 641c1de [#39] add OS_IS_CROSS_BUILD & OS_HAS_STD_THREADS
- 4941c73 [#38] abi note for gcc 7.1

## 2018-03-29

- 286115c test/rtos: activate posix on macos
- d2d63d0 memory: init_once_default_resource()
- d522b30 doxygen/custom.css: update h2.memtitle
- e2f141c update doxygen 6.3.14 configuration
- 6720071 update doxygen meta-data

## 2018-03-28

- 8a83788 test/rtos: add simple posix io test
- 61d6741 test/rtos: main.cpp print errno
- cb5ac98 test/rtos: use explicit estd and separate std
- 870eedf posix: cosmetics
- 2ca525c posix/block-device: add sync
- ca06f15 posix: silence warnings
- 5706d74 posix/block-device: blknum_t as size_t
- c77afa0 posix/tty: add tcdrain()
- cf7ebee posix/c-syscalls-posix: gettimeofday cast
- e3e3a15 posix: preliminary socket, net-stack, net-interface
- 0c806e1 memory/first-fit-top: fix warnings
- 9c549f1 estd: thread in both std & estd; thread::id; hash
- d64177f estd: mutex & condition_variable aliased to std
- 8826516 rtos: add comments before asserts
- 5754380 estd: update guard macros
- 5246710 posix/sys: add pragma GCC system_header

## 2018-03-27

- 36d569c doxygen: add OS_INCLUDE_ATEXIT_STATIC
- d5829df [#15] libs/atexit: add OS_INCLUDE_ATEXIT_STATIC
- cd23f16 memory/first-fit-top: cosmetics & reformat
- ca34c5d Merge pull request #19 from imatic01/alignment

## 2018-03-26

- 73193aa [#17] fix _LITE_EXIT redefinition
- 84df980 [#37] add tcdrain() to POSIX I/O
- 4690fa4 [#35] add missing _fini()
- 711eccf [#36] add tty functions to the POSIX C API
- a77d4da posix: update type_ field
- 6fc7512 posix: rename char_device, block_device
- de67234 rtos/thread: auto*

## 2018-03-25

- 9d97646 posix: add variadic constructors to file_system
- e877b6d posix: make tty & char template constructor variadic
- e26f464 posix: cosmetics
- 3bc43f4 posix/tty: fix parent tty, not char
- 3177994 posix: #ifdef trace
- d7382d4 posix/device-char: add defaults do_lseek, do_sync
- 3882a68 posix-io: add impl() to all class templates
- 31091ee posix-io: use OS_USE_OS_APP_CONFIG_H
- 3371f44 posix: migrate some estd to std

## 2018-03-24

- e75d26e doxygen: OS_TRACE_UTILS_LISTS
- 47f9737 rtos: reformat
- 72af49a rtos/thread: unlock dangling mutexes
- a89276e rtos/mutex: cosmetics
- 07ce43a rtos/mutex: mark_owner_dead() no need to resume
- 36320a4 rtos/mutex: always link & count
- 97a25c1 rtos/mutex: add internal_unlock_()

## 2018-03-23

- 13653c1 [#34] move thread, mutex & condition_variable to std::
- 04bc13b doxygen: OS_USE_NAMESPACE_ESTD
- 6cf11fb [#33] rtos: update condition_variable
- 7326621 [#32] rtos: remove locks from estd::mutex
- b08908f [#31] estd/mutex: fix try_lock()
- bb31fe7 [#30] rtos: relax mutex ownership
- a6ec159 doxygen: OS_DISABLE_CORTEXM_SET_MSP_VIA_VTOR
- da3e4dd [#29] Add thread top try/catch for exceptions

## 2018-03-22

- 53a24cf [#28] disable local atexit() if exceptions

## 2018-03-21

- fb36fad posix-io: conditional compile for trace
- 3b88ddb posix-io: add support for lockers
- 32cbef2 [#27] Display main stack range in startup
- 5e6301a [#26] Make the os_main() year configurable
- da612e7 [#25] intrusive_list: add unlink_*()

## 2018-03-13

- 3d65970 posix-io: move mount manager inside file_system
- bf2ed3f posix-io/directory: implement
- 6fd590c posix-io: trace::printf()

## 2018-03-11

- 9fc9828 posix-io: fix open/vopen
- b521e29 posix-io: fix mount/umount
- 8c88c79 posix-io: change sync() to void
- efeeae2 posix-io/device: trace::printf() messages
- 14243dc posix-io/file-system: add device_block&

## 2018-03-10

- 6f25fd9 posix-io/device: add sync()
- 87e94ca posix-io: add physical block size
- c793d9a posix-io/device-char: cleanups
- f7ccdc8 posix-io: do_istty() true only in tty
- a7a02d9 posix-io: trace::printf() with class name

## 2018-03-09

- 8ae9f45 posix-io/io: remove unused variable
- 574d7ad posix-io/device-blocks: validate blknum+nblocks
- 8ba63db posix-io/file-descriptors-manager: size + 3
- 85008ad posix-io/file: add do_isatty() returning false
- 5d604444 posix-io/file-system: add mount/umount, empty
- 6ee02b6 posix-io: add device-block-partition
- acabcf3 posix-io: device-char derived from device
- ffb3cfc posix-io: use single device-registry
- a82157a posix-io: add trace messages
- 81000ad posix-io: format

## 2018-03-06

- cdf2a9b [#24] make io more abstract
- 2cd0279 [#23] Add posix::device_block
- 4e9f27b [#22] Move lseek() from posix::file to posix::io
- 4a59281 [#21] Extend intrusive_list
- 5d9f37f [#20] Add sys/ioctl.h

## 2017-10-17

- 4aec4d3 Added arbitrary power of two alignment for first-fit-top and lifo allocators.

## 2017-10-11

- 76b3692 doxygen/pages/os-app-config: remove duplicate

## 2017-10-09

- b3d5e79 [#16] libc/_sbrk.c: unsigned int linker symbols

## 2017-10-07

- 79425dc v6.3.14-beta

## 2017-10-06

- 4c02efe rtos/os_core: use tiny_thread
- ff51dc0 rtos/thread: move errno_ first

## 2017-08-29

- 410445a posix-io/c-syscalls-posix: fix warning

## 2017-08-26

- 3f18238 v6.3.13
- 31a824f posix/*.h: update guard macro
- 49923bd posix-io/tty.h: update termios.h path
- 8b7f946 add posix-io/tty class
- 5b15e3e add posix/termios.h
- 797a6f4 posix-io/c-syscalls-posix.cpp: gettimeofday()

## 2017-08-24

- 2c93251 v6.3.13-beta
- a56ed2a v6.3.12
- 38634b9 replace CMSIS++ references with µOS++

## 2017-08-23

- e45781f Merge branch 'xpack' into develop
- 090af4c Merge pull request #13 from sam-bristow/xpack
- 13b674e Fix typos in documentation
- 4147d23 Fix spelling error in pool API

## 2017-07-06

- 4ad092a remove not functional badge
- 7478074 Merge pull request #9 from codacy-badger/codacy-badge
- 32f6fe0 Add codacy badge
- 8e39ae2 Merge pull request #12 from armint/listfix
- 5896ac4 Fix operators ++ and -- in list iterator

## 2017-07-03

- 7816567 #11, diag/trace-semihosting.cpp

## 2017-02-14

- 953a0a5 rtos/os-memory.h: allocator_traits workaround

## 2017-02-10

- 9f370f7 os-app-config.h: define OS_USE_TRACE_POSIX_STDOUT
- d879da3 Merge branch 'xpack' into develop
- ec2d48b doxy/config-common.doxyfile: get rid of ##
- 9ff81c1 .gitignore: all .vscode

## 2017-02-08

- 3b41642 doxygen: quiet
- 63b72c1 doxygen: HAVE_DOT = NO
- ad5d937 doxygen: update STRIP_FROM_PATH
- 3bcefc5 doxygen: add travis config

## 2017-01-22

- a5cff17 Add Codacy badge
- 90d73ef os-version.h: 6.3.12-beta
- b886c51 v6.3.11

## 2017-01-01

- 434db36 os-mqueue.cpp: remove wrong assert from *_receive()

## 2016-12-30

- fb26930 os-mqueue.cpp: remove wrong assert from receive()

## 2016-11-28

- b891078 Merge branch 'xpack' into develop
- 7b3ded6 update README version 6.3.10

## 2016-11-27

- ce74e3c os-version.h: 6.3.11-beta
- 5b6c586 v6.3.10
- 057951e startup/initialize-hardware.c: use __ARM_FP

## 2016-11-15

- f7577d8 first-fit-top: fix free list chunk init
- 80adae2 os-clocks: add check_timestamps after update
- 19d8ed6 os-main: greeting version
- a51bd2d os-version.h: 6.3.10-beta

## 2016-10-13

- f980730 v6.3.9
- 21fb0d4 more posix-io docs
- 92da4ec xpack.json: version 6.3.8
- 57708d3 packet title "µOS++ IIIe"
- 9bf8d68 update README from xpack.json
- 64dd844 use USE_FREERTOS in os-app-config.h

## 2016-10-12

- aa3eeaa rename micro-os-plus-iii-xpack
- dd8f9e8 doxy output folder absolute
- e81431e rename /test/
- 78ed7dd tests: add subfolders

## 2016-10-11

- 19d01ae Merge branch 'xpack' of https://github.com/micro-os-plus/cmsis-plus into xpack
- bae15d9 rtos/os-clock: add update_for_slept_time()

## 2016-10-08

- 4b050d0 xpacks-helper: add _test_xpack()
- eb4583a xpacks-helper: remove do_check_micro_os_plus
- 74519a4 rtos/os-main.cpp: display interrupts stack size
- fa0b5af diag/trace.cpp: puts accepts empty string
- 9951756 add xpacks-helper.sh

## 2016-10-07

- 98a0a8c rtos/os-thread: assert interrupts stack size

## 2016-10-05

- afe4c37 v6.3.8
- 885b3c0 utils/lists: add doxy grouping

## 2016-10-04

- 937c9ee posix-io: use lists for device-char-registry
- bcab8ec posix-driver: add trace in constructors
- 27a9489 driver: add trace in constructors
- fa26c9a mode base lists to utils
- 169f4d2 posix-driver: update to lowercase
- a6863e8 move syscall aliases to include/posix-io
- 2f89de5 posix-io & posix-driver: fill-in the rule of five
- eed8f98 doxy modules: add POSIX I/O C++ and C
- 7ffd0c3 config.doxygen: add POSIX++ to name
- 4127dfc c-posix-syscalls: parenthesis

## 2016-10-03

- d6846ba posix-io & posix-driver: add doxy grouping
- ff4020a modules.doxygen: split into multiple files
- c0e3029 c-posix-syscalls: use namespace os::
- 26d2681 posix-io: syscall aliases
- bff9181 c-posix-syscalls.cpp moved to posix-io
- a266701 posix-io: refurbish to all lowercase
- 2d76cd5 posix-io: rename classes to lower case

## 2016-10-02

- ada3137 posix-driver: remove not used CmsisUsartCharDevice
- c8a0950 posix-driver: rename circular_buffer_bytes
- 3a75c01 posix-driver: add circular-buffer template
- 66fb393 rename folder '*driver' (singular)
- 1b5871e drivers: fix clang build
- e19a93c posix-io: reindent
- 61be6e0 update posix-drivers paths & macros
- e3cfa33 Add 'posix-drivers/' from commit '0a72a2cf7c38fd748a598025b74ac81f436fa1b7'

## 2016-10-01

- 0a72a2c update posix-io paths
- 36ef410 update posix-io paths
- 260abcc add vscode.mac.command
- 7950707 integrate posix-io into main tree
- 983d2b3 Add 'posix-io/' from commit '7a15bc8c54a7225d7ea8060688f856ceeec9489b'
- 668d207 diag/trace.h: fix pragma warning
- 7a15bc8 update licence to MIT
