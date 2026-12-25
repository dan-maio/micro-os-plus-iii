# The POSIX layer — function mapping

Status: proposal, written on 2026-12-23, on the branch `development-8.1-posix`.
It is the first step of [posix-layer-plan.md](posix-layer-plan.md): the
functions of the subset, and what each one needs.

## The subset

The subset is the minimal realtime profile PSE51 of IEEE 1003.13, as defined by
the draft D2.1 of February 2003 (Section 6, Tables 6-1 and 6-2), less what the
RTOS does not provide, plus the extras of the plan. The function lists are:

- for the units of functionality, those of Table 1-1 of the draft, completed
  with the functions that Issue 8 (POSIX.1-2024) added to the same groups
  (`pthread_cond_clockwait()`, `pthread_mutex_clocklock()`, `sem_clockwait()`,
  `poll()`, and a few others); the groups are described in Appendix E,
  "Subprofiling Considerations", of the Rationale volume of Issue 8;
- for the options, those of Table B-1 of the draft.

The draft is unapproved, and its text could differ from the standard of 2003,
which was not available. The units of functionality are those of POSIX.1-2001.
In Issue 8 the names `XSI_THREAD_MUTEX_EXT`, `XSI_THREADS_EXT`, and
`POSIX_PRIORITY_RANGES` do not appear among the subprofiling groups:
`POSIX_THREADS_EXT` of Issue 8 lists only the guard size and the mutex type
functions, and where the other functions went was not checked.

## The status codes

| Code | Meaning                                                                                   |
| ---- | ----------------------------------------------------------------------------------------- |
| A    | a direct call of the public API of the RTOS, with at most a translation of the error code |
| B    | written in the layer, from the primitives of the RTOS; no change in the core              |
| C    | needs a decision, or a change in the core                                                 |
| D    | provided by the toolchain (newlib), or by the existing POSIX I/O layer                    |
| E    | not provided in the first version                                                         |

## The mapping

### Threads (POSIX_THREADS_BASE)

The thread object of the layer wraps `os::rtos::thread`; the layer keeps the
detach state, the exit value, the cancellation state, and the thread-specific
data in its own object, found from the `thread` pointer.

| Function                                                                                  | Status | In IIIe                                                                                                                                                  |
| ----------------------------------------------------------------------------------------- | ------ | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `pthread_create`                                                                          | B      | `thread` constructor with the stack and priority attributes; the wrapper of the thread function stores the return value; detach by `detach()` (#16, #17) |
| `pthread_attr_init`, `pthread_attr_destroy`                                               | B      | the attribute object belongs to the layer                                                                                                                |
| `pthread_attr_getdetachstate`, `pthread_attr_setdetachstate`                              | B      | the core has no detach attribute; the layer calls `detach()`                                                                                             |
| `pthread_attr_getschedparam`, `pthread_attr_setschedparam`                                | B      | the priority of `thread::attributes` (`th_priority`)                                                                                                     |
| `pthread_detach`                                                                          | A      | `thread::detach()`                                                                                                                                       |
| `pthread_equal`                                                                           | B      | compares the objects of the layer                                                                                                                        |
| `pthread_exit`                                                                            | A      | `this_thread::exit()`, after the cleanup handlers                                                                                                        |
| `pthread_join`                                                                            | A      | `thread::join()` with the exit value; a cancellation point (#7)                                                                                          |
| `pthread_self`                                                                            | B      | object of the layer, from `this_thread::thread()`; created lazily for the threads not created by `pthread_create()`                                      |
| `pthread_once`                                                                            | B      | a mutex and a flag                                                                                                                                       |
| `pthread_key_create`, `pthread_key_delete`, `pthread_getspecific`, `pthread_setspecific`  | B      | a table in the object of the layer; the core has no thread-specific slots, except `errno`                                                                |
| `pthread_cancel`, `pthread_setcancelstate`, `pthread_setcanceltype`, `pthread_testcancel` | B      | deferred cancellation with `thread::interrupt()` (see the plan); the asynchronous type is refused (`ENOTSUP`)                                            |
| `pthread_cleanup_push`, `pthread_cleanup_pop`                                             | B      | a list in the object of the layer; they are macros in `<pthread.h>`                                                                                      |
| `pthread_atfork`                                                                          | E      | there is no `fork()`; a stub is possible (decision)                                                                                                      |
| `pthread_kill`                                                                            | E      | not planned: needs signals (see below); with the signal 0 it could test the thread                                                                       |
| `pthread_sigmask`                                                                         | E      | not planned; a per-thread mask without delivery is possible (see the plan)                                                                               |
| `pthread_cond_init`, `pthread_cond_destroy`                                               | A      | `condition_variable` constructor and destructor                                                                                                          |
| `pthread_cond_signal`, `pthread_cond_broadcast`                                           | A      | `signal()`, `broadcast()`                                                                                                                                |
| `pthread_cond_wait`                                                                       | A      | `wait()`, a cancellation point                                                                                                                           |
| `pthread_cond_timedwait`, `pthread_cond_clockwait`                                        | A      | `wait_until()` with the clock of the attribute; the time stamp is converted (#9, #22)                                                                    |
| `pthread_condattr_init`, `pthread_condattr_destroy`                                       | B      | the attribute object belongs to the layer                                                                                                                |
| `pthread_mutex_init`, `pthread_mutex_destroy`                                             | A      | `mutex` constructor and destructor, with the attributes                                                                                                  |
| `pthread_mutex_lock`                                                                      | A      | `lock()`, with `mx_interruptible = false` (#5), a cancellation point is not required                                                                     |
| `pthread_mutex_trylock`                                                                   | A      | `try_lock()`, with `EWOULDBLOCK` returned as `EBUSY` (#13)                                                                                               |
| `pthread_mutex_unlock`                                                                    | A      | `unlock()`, without the `ENOTRECOVERABLE` of a healthy mutex (#14)                                                                                       |
| `pthread_mutex_timedlock`, `pthread_mutex_clocklock`                                      | A      | `lock_until()`; the time stamp is converted (#9, #22)                                                                                                    |
| `pthread_mutexattr_init`, `pthread_mutexattr_destroy`                                     | B      | the attribute object belongs to the layer; the protocol and the type are set explicitly (#37, #38)                                                       |
| `sched_yield`                                                                             | A      | `this_thread::yield()`                                                                                                                                   |

### Mutex and thread extensions (XSI_THREAD_MUTEX_EXT, XSI_THREADS_EXT, POSIX_PRIORITY_RANGES)

Required by PSE51.

| Function                                                 | Status | In IIIe                                                                                         |
| -------------------------------------------------------- | ------ | ----------------------------------------------------------------------------------------------- |
| `pthread_mutexattr_gettype`, `pthread_mutexattr_settype` | A      | `mx_type`: normal, errorcheck, recursive; default as POSIX (#38)                                |
| `pthread_attr_getguardsize`, `pthread_attr_setguardsize` | E      | no guard area in the core; a stub that accepts zero is possible (decision)                      |
| `pthread_attr_getstack`, `pthread_attr_setstack`         | A      | `th_stack_address`, `th_stack_size_bytes`                                                       |
| `pthread_getconcurrency`, `pthread_setconcurrency`       | B      | stores the value, no effect                                                                     |
| `sched_get_priority_max`, `sched_get_priority_min`       | B      | the range of `thread::priority`; 256 values with the default `range`, more than the 31 required |
| `sched_rr_get_interval`                                  | B      | the time slice, one tick                                                                        |

### Mutex protocols, scheduling, stacks, and CPU time (the options of Table 6-2)

`_POSIX_THREAD_PRIO_INHERIT`, `_POSIX_THREAD_PRIO_PROTECT`,
`_POSIX_THREAD_PRIORITY_SCHEDULING`, `_POSIX_THREAD_ATTR_STACKADDR`,
`_POSIX_THREAD_ATTR_STACKSIZE`, `_POSIX_THREAD_CPUTIME`,
`_POSIX_THREAD_SPORADIC_SERVER`.

| Function                                                               | Status | In IIIe                                                                                                                                           |
| ---------------------------------------------------------------------- | ------ | ------------------------------------------------------------------------------------------------------------------------------------------------- |
| `pthread_mutexattr_getprotocol`, `pthread_mutexattr_setprotocol`       | A      | `mx_protocol`: none, inherit, protect                                                                                                             |
| `pthread_mutexattr_getprioceiling`, `pthread_mutexattr_setprioceiling` | A      | `mx_priority_ceiling`; the range and the protocol are tested by the layer (#15)                                                                   |
| `pthread_mutex_getprioceiling`, `pthread_mutex_setprioceiling`         | A      | `prio_ceiling()`, not interrupted since #15; `EINVAL` from the layer                                                                              |
| `pthread_attr_getinheritsched`, `pthread_attr_setinheritsched`         | B      | the layer applies the priority of the creator, or the attribute                                                                                   |
| `pthread_attr_getscope`, `pthread_attr_setscope`                       | B      | `PTHREAD_SCOPE_SYSTEM` only; `PTHREAD_SCOPE_PROCESS` returns `ENOTSUP`                                                                            |
| `pthread_attr_getschedpolicy`, `pthread_attr_setschedpolicy`           | B      | `SCHED_FIFO` and `SCHED_RR` are accepted, and the policy is reported as `SCHED_RR` (decided on 2026-12-23)                                        |
| `pthread_getschedparam`                                                | A      | `thread::priority_assigned()` (#19)                                                                                                               |
| `pthread_setschedparam`, `pthread_setschedprio`                        | A      | `thread::priority (prio)`, the assigned priority                                                                                                  |
| `pthread_attr_getstackaddr`, `pthread_attr_setstackaddr`               | A      | `th_stack_address`; obsolescent, removed from later editions                                                                                      |
| `pthread_attr_getstacksize`, `pthread_attr_setstacksize`               | A      | `th_stack_size_bytes`; the minimum is `stack::min_size()`                                                                                         |
| `pthread_getcpuclockid`, `clock_getcpuclockid`                         | B      | only with `OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES`; cycles converted to time with the frequency of `hrclock` (see #133); otherwise `ENOSYS` |
| `SCHED_SPORADIC`, `sched_ss_* parameters`                              | E      | no sporadic server in the core                                                                                                                    |

### Semaphores (_POSIX_SEMAPHORES, _POSIX_TIMEOUTS)

| Function                              | Status | In IIIe                                                                      |
| ------------------------------------- | ------ | ---------------------------------------------------------------------------- |
| `sem_init`, `sem_destroy`             | A      | `semaphore` constructor and destructor; `sm_max_value` is `SEM_VALUE_MAX`    |
| `sem_wait`                            | A      | `wait()`, a cancellation point                                               |
| `sem_trywait`                         | A      | `try_wait()`; `EWOULDBLOCK` is `EAGAIN` in newlib, to be checked on the host |
| `sem_post`                            | A      | `post()`, with `EAGAIN` at the maximum returned as `EOVERFLOW` (#20)         |
| `sem_getvalue`                        | A      | `value()`                                                                    |
| `sem_timedwait`, `sem_clockwait`      | A      | `wait_until()`; the time stamp is converted (#9, #22)                        |
| `sem_open`, `sem_close`, `sem_unlink` | E      | deferred (2026-12-23): needs a registry of names; `sem_init()` is provided   |

### Clocks, timers, and sleeping (_POSIX_TIMERS, _POSIX_CLOCK_SELECTION, _POSIX_MONOTONIC_CLOCK)

`CLOCK_MONOTONIC` is `sysclock`, with a resolution of one tick (finer with
#133); `CLOCK_REALTIME` is computed from `sysclock` and an offset (#22).

| Function                                                 | Status | In IIIe                                                                                                       |
| -------------------------------------------------------- | ------ | ------------------------------------------------------------------------------------------------------------- |
| `clock_getres`                                           | B      | the resolution of the clock: one tick, or one second for `rtclock`                                            |
| `clock_gettime`                                          | B      | `now()` of the clock, converted to `timespec`                                                                 |
| `clock_settime`                                          | B      | changes the offset of `CLOCK_REALTIME`; `CLOCK_MONOTONIC` returns `EINVAL`                                    |
| `nanosleep`                                              | A      | `sleep_for()` with one tick added (#21); `EINTR` with the remaining time (#23)                                |
| `clock_nanosleep`                                        | A      | `sleep_for()` or `sleep_until()` (flag `TIMER_ABSTIME`) on the selected clock (#9, #23)                       |
| `timer_create`                                           | B      | `timer`; `SIGEV_THREAD` through a thread of the layer; `SIGEV_SIGNAL` needs signals; `SIGEV_NONE` is possible |
| `timer_delete`                                           | A      | timer destructor                                                                                              |
| `timer_settime`                                          | A      | `timer::start (first, interval)` (#24), `stop()`; the absolute flag is converted                              |
| `timer_gettime`                                          | C      | the core has no remaining time of a timer; the layer computes it from the time stamp of the next expiration   |
| `timer_getoverrun`                                       | B      | the layer counts the expirations not yet delivered                                                            |
| `pthread_condattr_getclock`, `pthread_condattr_setclock` | A      | the clock of `condition_variable::attributes`                                                                 |

### Signals (POSIX_SIGNALS, _POSIX_REALTIME_SIGNALS)

Required by PSE51. The core has no signals; the newlib `signal()` and `raise()`
are the only ones that exist. Decided on 2026-12-23: not planned. Zephyr
provides only the signal sets and the mask, and returns `ENOSYS` for the rest;
NuttX and RTEMS deliver the handlers with a function of each port or with a
hook of the scheduler, which the core of µOS++ does not have. The reasons and
the options are in "Named objects and signals in other systems" in the plan.

| Function                                                                    | Status | In IIIe                                                                                        |
| --------------------------------------------------------------------------- | ------ | ---------------------------------------------------------------------------------------------- |
| `sigaction`, `signal`, `sigprocmask`, `sigpending`, `sigsuspend`, `sigwait` | E      | not planned: needs a signal implementation                                                     |
| `sigaddset`, `sigdelset`, `sigemptyset`, `sigfillset`, `sigismember`        | B      | operations on a set; no dependency on the kernel; possible with the layer even without signals |
| `kill`, `raise`, `alarm`, `pause`, `abort`                                  | E      | `abort()` and `raise()` come from newlib; the rest needs signals                               |
| `sigqueue`, `sigtimedwait`, `sigwaitinfo`                                   | E      | not planned; real-time signals, `_POSIX_RTSIG_MAX` of at least 16                              |

### Single process (POSIX_SINGLE_PROCESS)

| Function                                  | Status | In IIIe                                                                                                         |
| ----------------------------------------- | ------ | --------------------------------------------------------------------------------------------------------------- |
| `getenv`, `setenv`, `unsetenv`, `environ` | D      | newlib                                                                                                          |
| `sysconf`, `confstr`, `uname`             | C      | the layer must report `_SC_THREADS` and the other options; newlib may define `sysconf()` itself (to be checked) |

### Device I/O, file locking, and synchronised I/O (POSIX_DEVICE_IO, POSIX_FILE_LOCKING, _POSIX_SYNCHRONIZED_IO, _POSIX_FSYNC)

The functions exist in the POSIX I/O layer of the RTOS (`__posix_` names), with
the defects of the review (#25 to #35); the stdio functions are those of newlib.

| Function                                                                                                             | Status | In IIIe                                                      |
| -------------------------------------------------------------------------------------------------------------------- | ------ | ------------------------------------------------------------ |
| `open`, `close`, `read`, `write`                                                                                     | D      | POSIX I/O layer (`__posix_open()` and the others)            |
| `select`, `FD_CLR`, `FD_ISSET`, `FD_SET`, `FD_ZERO`                                                                  | D      | POSIX I/O layer                                              |
| `fsync`                                                                                                              | D      | POSIX I/O layer                                              |
| `fdatasync`                                                                                                          | C      | not in the POSIX I/O layer                                   |
| `poll`, `ppoll`, `pselect`, `pread`, `pwrite`, `posix_close`                                                         | E      | added by later editions; not in the draft                    |
| `fopen`, `fclose`, `fread`, `fwrite`, `printf`, `and the other stdio functions`                                      | D      | newlib, through the system calls of the POSIX I/O layer      |
| `flockfile`, `ftrylockfile`, `funlockfile`, `getc_unlocked`, `getchar_unlocked`, `putc_unlocked`, `putchar_unlocked` | D      | newlib, with the `__retarget_lock_*()` functions of the RTOS |

### Memory locking and shared memory (_POSIX_MEMLOCK, _POSIX_MEMLOCK_RANGE, _POSIX_SHARED_MEMORY_OBJECTS)

A system without a memory management unit has all the memory locked.

| Function                                     | Status | In IIIe                                                           |
| -------------------------------------------- | ------ | ----------------------------------------------------------------- |
| `mlock`, `munlock`, `mlockall`, `munlockall` | B      | trivial, return zero                                              |
| `shm_open`, `shm_unlink`, `mmap`, `munmap`   | E      | needs a registry of named objects and an allocator; a later phase |

### The C library groups (POSIX_C_LANG_JUMP, POSIX_C_LANG_SUPPORT, POSIX_C_LIB_EXT)

Provided by the toolchain, not by the layer.

| Function                                                                                 | Status | In IIIe               |
| ---------------------------------------------------------------------------------------- | ------ | --------------------- |
| `setjmp`, `longjmp`                                                                      | D      | newlib                |
| `the ISO C library (POSIX_C_LANG_SUPPORT)`                                               | D      | newlib                |
| `strdup`, `strndup`, `strnlen`, `getopt`, `fnmatch`, `and the others of POSIX_C_LIB_EXT` | D      | newlib, to be checked |

### Not required by PSE51, offered as extras

Message queues were required by the 1998 edition, and removed from the 2003
draft; the others are not in PSE51. All the `mq_*` functions are deferred with
the named objects (2026-12-23), since `mq_open()` is the only way to create a
queue.

| Function                                                                                 | Status | In IIIe                                                                                              |
| ---------------------------------------------------------------------------------------- | ------ | ---------------------------------------------------------------------------------------------------- |
| `mq_open`, `mq_close`, `mq_unlink`                                                       | E      | deferred (2026-12-23): needs a registry of names; without them no `mq_*` function is provided        |
| `mq_send`, `mq_receive`, `mq_timedsend`, `mq_timedreceive`                               | E      | `message_queue`, with the length of each message kept in front of it (#2); `_until()` functions (#9) |
| `mq_getattr`, `mq_setattr`                                                               | E      | the attributes of the layer                                                                          |
| `mq_notify`                                                                              | E      | `SIGEV_THREAD` through a thread of the layer                                                         |
| `pthread_barrier_*`                                                                      | B      | a mutex and a condition variable                                                                     |
| `pthread_rwlock_*`                                                                       | B      | a mutex and condition variables                                                                      |
| `pthread_spin_*`                                                                         | B      | a flag, with the scheduler locked on a single core; to be reviewed for SMP                           |
| `pthread_mutex_consistent`, `pthread_mutexattr_getrobust`, `pthread_mutexattr_setrobust` | A      | `consistent()` and `mx_robustness` (#1)                                                              |

## Summary

The number of entries of each status (a function counts once, and a group of
functions written with a wildcard, such as `pthread_rwlock_*`, counts once):

| Status | Entries |
| ------ | ------- |
| A      | 56      |
| B      | 62      |
| C      | 6       |
| D      | 36      |
| E      | 31      |

### What prevents a strict claim of PSE51

- **Signals** (`POSIX_SIGNALS`, `_POSIX_REALTIME_SIGNALS`): required by the
  profile, not provided. Without them, `timer_create()` supports only
  `SIGEV_THREAD`, and `pthread_kill()`, `pthread_sigmask()`, `kill()`,
  `sigaction()`, and the others are missing.
- **The sporadic server** (`_POSIX_THREAD_SPORADIC_SERVER`): required by the
  draft, not provided.
- **Shared memory objects** (`shm_open()`, `mmap()`), which need a registry of
  named objects.

### The decisions

- **Decided, the scheduling policy:** the core has one policy, the round robin
  of the threads of the same priority, so `SCHED_FIFO` without a time slice
  needs a per-thread flag in the core, or the layer reports `SCHED_RR` for both.
  A flag adds a field to `thread`, and would change `sizeof (thread)` and the C
  API. Decided on 2026-12-23: the layer reports `SCHED_RR` for both, and the
  core does not change.
- **C, `timer_gettime()`:** the remaining time can be computed by the layer, or
  provided by the core.
- **C, `sysconf()`, `fdatasync()`:** whether newlib provides them, and whether
  the layer defines them.
- **B, the name space** for `sem_open()`, `mq_open()`, and `shm_open()`:
  decided, no named objects in the first version (see "Named objects and signals in other systems" in the plan).
- **E, the stubs:** `pthread_atfork()` and the guard size could be stubs that
  accept the call, or return `ENOSYS` and `ENOTSUP`.

### Not checked

- The context in which the callback of a core timer runs; a `SIGEV_THREAD`
  notification needs a thread, so the layer needs a dispatcher thread.
- Whether newlib provides `sysconf()`, `strdup()`, `getopt()`, and the other
  functions of `POSIX_C_LIB_EXT`.
- The behaviour of `EWOULDBLOCK` and `EAGAIN` on the hosts; in newlib they are
  the same value.
- The semantics of each function, beyond the mapping: this document only says
  what the function maps to.
