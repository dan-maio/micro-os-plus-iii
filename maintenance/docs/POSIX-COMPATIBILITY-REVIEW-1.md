# POSIX compatibility review

Date: 2026-12-20 14:54, on branch `xpack-development`, commit `116dd953`.

Revised on the same day: the effect of each change on the existing programs was
analysed (see "Breaking changes"), and #2, #6, #7, #13, and #14 were corrected.

Decision, on the same day: the four breaking changes (#7, #10, #27, and #30 with
#31) were accepted for 8.0.0, #10 with both its parts.

Decision, on 2026-12-21: the direct hand-off of #3 was accepted for 8.0.0, as a
fifth breaking change, for the semaphores, the memory pools, and the message
queues.

## Status of the corrections

The commits are in the `rtos` repository, on `xpack-development`; the tests are
in the tests package (`tests/sources` in the suite). The headings of the
findings are marked **fixed**, **partly fixed**, **documented**, or **layer**
(closed as a matter for the future POSIX layer); the details are in the
**Status** line of each finding.

| Finding            | Correction                                                                                   | Commit             | Issue      |
| ------------------ | -------------------------------------------------------------------------------------------- | ------------------ | ---------- |
| #1, #8             | the death of the owner of a robust mutex is reported, and its mutexes are released at once   | 33e3d948           | #178       |
| #42                | `kill()` passes on the wake-up of the killed thread                                          | 7dea7e27           | #179       |
| #4, #11, #43       | the inherited priority is propagated; the lists follow the changes of priority               | b91923ea           | #180       |
| #44                | `reset()` releases the mutex of its owner                                                    | ab610971           | #181       |
| #6                 | `wait()` returns with the mutex locked                                                       | 4b574402           | #182       |
| #12                | the timed waits try again before `ETIMEDOUT`                                                 | 8fb412e0           | #183       |
| #45                | the priority ceiling is tested only at the call                                              | e2b2ce9c           | #184       |
| #26                | `writev()` stops after a partial write                                                       | 39bfcaee           | #185       |
| #29                | `accept()` and `socket()` do not use null pointers                                           | bf5482f4           | #186       |
| #46, #47           | `writev()` checks the sum of the lengths; `write()` reports its value                        | 41ddedd2           | #187       |
| #33, #35, #48, #50 | the path lookup, `rename()`, `umount()`, and the files are corrected; the sockets remain     | 34bcb36b           | #188       |
| #32, #34           | `lseek()` for the block devices; `utime()` with a null pointer                               | 54f62252           | #189       |
| #51                | `read()` and `write()` at the end of a block device                                          | efb9ad0c           | #190       |
| #25                | the newlib aliases option is removed                                                         | 162c7e61           | #191       |
| #27                | `errno` is no longer set to zero                                                             | 202f0163           | #192       |
| #30, #31           | the standard error numbers, and `isatty()`                                                   | 55f1bf98           | #193       |
| #53                | a thread killed in `join()` is forgotten by its target                                       | 72b95636           | #194       |
| #7                 | `thread::cancel()` is removed                                                                | a3600ef3           | #195       |
| #10                | the threads of equal priority run in the POSIX order                                         | 1b62be90           | #196       |
| #3                 | the direct hand-off: semaphores and memory pools; message queues                             | 9dee5779, a217dcf1 | #197, #198 |
| #28                | the file descriptors of the devices are documented                                           | 18a228b6           | -          |
| #9                 | the absolute-time variants `*_until()` of the timed waits                                    | a15582e3           | #199       |
| #2                 | the receive buffer size is checked as in POSIX; `osMessageGet()` is adapted                  | e978a545           | #200       |
| #5                 | the mutex attribute `mx_interruptible` makes the lock functions ignore `interrupt()`         | c02df73a           | #201       |
| #21                | the shorter sleeps and relative timed waits (up to one tick) are documented                  | 96a86963           | -          |
| #24                | the first expiration of a timer is separate from the interval (`start (first, interval)`)    | c1c745ce           | #202       |
| #19                | the assigned priority of a thread can be read (`priority_assigned()`)                        | b2e15ebb           | #203       |
| #15                | `prio_ceiling()` does not test the ceiling of the caller, and is not interrupted             | 7c07cc74           | #204       |
| #16                | a thread that ends or is killed moves its children to the list of the top threads            | d63aa160           | #206       |
| #17                | closed as a matter for the layer: the layer reclaims the thread objects                      | -                  | -          |
| #52                | planned: `SEEK_CUR` and `SEEK_END` in `chan-fatfs`, issue #6 of that repository              | -                  | -          |
| #48                | the sockets: `add_deferred_socket()` documented; no stack exists to test a change            | 63fa2722           | -          |
| #49                | documented: `net_interface` is a placeholder, not usable yet                                 | 63fa2722           | -          |
| #36                | the comments of `kill()` no longer refer to `pthread_kill()`                                 | 4823d700           | -          |
| #41                | the references point to POSIX.1-2024 (Issue 8); the removed functions have a note            | 4823d700           | -          |
| #37                | the default mutex protocol is `inherit`; the layer sets it explicitly                        | -                  | -          |
| #40                | the `ioctl()` declaration of `embed.h` has an `int` request, as `stropts.h`                  | f3f1a1a4           | #205       |
| #38                | the attributes without an equivalent are kept by the layer                                   | -                  | -          |
| #39                | the functions to be added are the work of the layer                                          | -                  | -          |
| #22                | closed as a matter for the layer: `CLOCK_REALTIME` is computed from `sysclock` and an offset | -                  | -          |
| #13                | `try_lock()` returns `EWOULDBLOCK`; the layer returns `EBUSY`                                | -                  | -          |
| #14                | `unlock()` returns `ENOTRECOVERABLE`; the layer returns zero                                 | -                  | -          |
| #18                | errors at creation are checked by the layer before the constructors                          | -                  | -          |
| #20                | `post()` at the maximum returns `EAGAIN`; the layer returns `EOVERFLOW`                      | -                  | -          |
| #23                | a completed sleep returns `ETIMEDOUT`; the layer returns zero                                | -                  | -          |

The commits are not pushed yet. The other findings are not corrected: most can
be handled by the future layer (see "Breaking changes that can be avoided"), or
are compatible additions, which can come later (see "Compatible changes").

This review compares the public C++ and C APIs of µOS++ IIIe with the
corresponding functions of POSIX. A future release will add a complete POSIX
compatibility layer, so the main question is what the layer can correct by
itself, and what must be prepared in the core, preferably before 8.0.0.

## Conclusions

The design follows POSIX closely: the objects, the attributes, the return of
error numbers, the mutex types, protocols, and robustness, and the priority
order of the messages are those of POSIX. The differences that matter are in the
details of the behaviour.

- **Some features are present, but do not work as specified.** Robust mutexes
  never report `EOWNERDEAD` (#1), priority inheritance is not propagated (#4),
  and a condition variable wait may return without the mutex (#6).
- **Some differences cannot be corrected by a layer** on top of the public API:
  they need a change, or a new internal function, in the core.
- **Only four changes are breaking** for the existing programs: #7, #10, #27,
  and #30 with #31. They are described in "Breaking changes", with the reasons.
- **Most of the other differences are only return codes and time formats**,
  which the layer can translate.
- **The POSIX I/O layer has several plain defects** (#25 to #35), which are
  independent of the future layer, and can be corrected at any time.
- **`pthread_cancel()` is feasible** with `interrupt()` as the internal
  mechanism, after the corrections in #6 and #7. `thread::cancel()`, which does
  nothing, is not needed for it.

## Method

The reference is the text of POSIX.1-2024 (IEEE Std 1003.1-2024, The Open Group
Base Specifications Issue 8), at
<https://pubs.opengroup.org/onlinepubs/9799919799/>. The pages of the individual
functions, and chapter 2 of the System Interfaces volume (error numbers,
scheduling, cancellation), were read, not a summary of them. The code comments
still refer to the 2013 edition (#41).

The C API forwards each call to the C++ API, so each object is reviewed once,
and the findings apply to both. The exceptions are noted.

The evidence for each finding is one of:

- **probe**: observed by running a small program with the native port (macOS,
  one core, host threads), in the debug and the release builds;
- **read**: found by reading the code; not run.

The severities are:

- **high**: wrong behaviour, or a property of POSIX that applications rely on,
  and that a layer cannot restore;
- **medium**: a difference that a layer can correct only at some cost, or a
  defect with a limited effect;
- **low**: a return code, or a detail.

Not a defect by itself: µOS++ does not claim conformance, and some differences
are deliberate. They are listed, since the layer must handle them. The comments
in the code already document these, as "Differences from the standard":

- the `try_*()` functions return `EWOULDBLOCK`, "for consistency reasons",
  instead of `EBUSY` or `EAGAIN` (#13);
- the timeouts are relative, in clock ticks (#9);
- the default mutex protocol is `inherit` (#37).

## Correspondence of the functions

In the tables, "=" means that no relevant difference was found.

### Threads

| µOS++ C++                                              | C                          | POSIX                          | Result                       |
| ------------------------------------------------------ | -------------------------- | ------------------------------ | ---------------------------- |
| `thread()`                                             | `os_thread_construct()`    | `pthread_create()`             | #16, #18                     |
| `join()`                                               | `os_thread_join()`         | `pthread_join()`               | =; see #7 for cancellation   |
| `detach()`                                             | `os_thread_detach()`       | `pthread_detach()`             | #17                          |
| `this_thread::exit()`                                  | `os_this_thread_exit()`    | `pthread_exit()`               | #8, #16                      |
| `cancel()`                                             | none                       | `pthread_cancel()`             | #7, does nothing             |
| `interrupt()`                                          | `os_thread_interrupt()`    | none; like a caught signal     | #7                           |
| `kill()`                                               | `os_thread_kill()`         | none; **not** `pthread_kill()` | #36                          |
| `priority()` (get)                                     | `os_thread_get_priority()` | `pthread_getschedparam()`      | #19                          |
| `priority()` (set)                                     | `os_thread_set_priority()` | `pthread_setschedprio()`       | #10, #11                     |
| `this_thread::yield()`                                 | `os_this_thread_yield()`   | `sched_yield()`                | =                            |
| `this_thread::thread()`                                | `os_this_thread()`         | `pthread_self()`               | =                            |
| `this_thread::suspend()`, `resume()`, the thread flags | the same                   | none                           | extension                    |
| `attributes`                                           | `os_thread_attr_init()`    | `pthread_attr_*()`             | stack and priority only, #38 |

The priorities satisfy the minimum of 32 levels. `errno` is separate for each
thread, as required.

### Mutexes

| µOS++ C++            | C                                                            | POSIX                                                              | Result       |
| -------------------- | ------------------------------------------------------------ | ------------------------------------------------------------------ | ------------ |
| `lock()`             | `os_mutex_lock()`                                            | `pthread_mutex_lock()`                                             | #1 to #5     |
| `try_lock()`         | `os_mutex_try_lock()`                                        | `pthread_mutex_trylock()`                                          | #13          |
| `timed_lock()`       | `os_mutex_timed_lock()`                                      | `pthread_mutex_timedlock()`, `pthread_mutex_clocklock()`           | #5, #9, #12  |
| `unlock()`           | `os_mutex_unlock()`                                          | `pthread_mutex_unlock()`                                           | #14          |
| `prio_ceiling()`     | `os_mutex_get_prio_ceiling()`, `os_mutex_set_prio_ceiling()` | `pthread_mutex_getprioceiling()`, `pthread_mutex_setprioceiling()` | #15          |
| `consistent()`       | `os_mutex_mark_consistent()`                                 | `pthread_mutex_consistent()`                                       | #1, unusable |
| `attributes`         | `os_mutex_attr_init()`                                       | `pthread_mutexattr_*()`                                            | #37          |
| `reset()`, `owner()` | the same                                                     | none                                                               | extension    |

The relock and the non-owner unlock behaviour of the normal, errorcheck, and
recursive types match the table in `pthread_mutex_lock()`.

### Condition variables

| µOS++ C++      | C                         | POSIX                                                  | Result |
| -------------- | ------------------------- | ------------------------------------------------------ | ------ |
| `signal()`     | `os_condvar_signal()`     | `pthread_cond_signal()`                                | =      |
| `broadcast()`  | `os_condvar_broadcast()`  | `pthread_cond_broadcast()`                             | =      |
| `wait()`       | `os_condvar_wait()`       | `pthread_cond_wait()`                                  | #6     |
| `timed_wait()` | `os_condvar_timed_wait()` | `pthread_cond_timedwait()`, `pthread_cond_clockwait()` | #6, #9 |

Releasing the mutex and beginning the wait are atomic, as required. The clock of
the attributes corresponds to `pthread_condattr_setclock()`.

### Semaphores

| µOS++ C++              | C                                   | POSIX                                | Result                         |
| ---------------------- | ----------------------------------- | ------------------------------------ | ------------------------------ |
| `semaphore_counting()` | `os_semaphore_counting_construct()` | `sem_init()`                         | =; the maximum is an extension |
| `post()`               | `os_semaphore_post()`               | `sem_post()`                         | #3, #20                        |
| `wait()`               | `os_semaphore_wait()`               | `sem_wait()`                         | #3; `EINTR` is correct         |
| `try_wait()`           | `os_semaphore_try_wait()`           | `sem_trywait()`                      | =                              |
| `timed_wait()`         | `os_semaphore_timed_wait()`         | `sem_timedwait()`, `sem_clockwait()` | #9, #12                        |
| `value()`              | `os_semaphore_get_value()`          | `sem_getvalue()`                     | #3                             |
| `reset()`              | `os_semaphore_reset()`              | none                                 | extension                      |

The maximum count, 32767, is the minimum allowed for `SEM_VALUE_MAX`.

### Message queues

| µOS++ C++                              | C                           | POSIX                                                                   | Result                   |
| -------------------------------------- | --------------------------- | ----------------------------------------------------------------------- | ------------------------ |
| `send()`                               | `os_mqueue_send()`          | `mq_send()`                                                             | =                        |
| `try_send()`, `try_receive()`          | the same                    | with `O_NONBLOCK`                                                       | =, as separate functions |
| `timed_send()`                         | `os_mqueue_timed_send()`    | `mq_timedsend()`                                                        | #9, #12                  |
| `receive()`                            | `os_mqueue_receive()`       | `mq_receive()`                                                          | #2                       |
| `timed_receive()`                      | `os_mqueue_timed_receive()` | `mq_timedreceive()`                                                     | #2, #9, #12              |
| `capacity()`, `msg_size()`, `length()` | the same                    | `mq_getattr()`                                                          | =                        |
| none                                   | none                        | `mq_open()`, `mq_close()`, `mq_unlink()`, `mq_notify()`, `mq_setattr()` | missing, #39             |

The messages are ordered by priority, then by age, and `EINTR` is returned, all
as required.

### Clocks and timers

| µOS++ C++          | C                        | POSIX                                   | Result                |
| ------------------ | ------------------------ | --------------------------------------- | --------------------- |
| `sysclock.now()`   | `os_sysclock_now()`      | `clock_gettime (CLOCK_MONOTONIC)`       | ticks, not `timespec` |
| `rtclock.now()`    | `os_clock_now()`         | `clock_gettime (CLOCK_REALTIME)`        | #22                   |
| `rtclock.offset()` | `os_clock_set_offset()`  | `clock_settime()`                       | #22                   |
| `sleep_for()`      | `os_clock_sleep_for()`   | `clock_nanosleep()`, relative           | #21, #23              |
| `sleep_until()`    | `os_clock_sleep_until()` | `clock_nanosleep (TIMER_ABSTIME)`       | #23                   |
| `timer::start()`   | `os_timer_start()`       | `timer_settime()`                       | #24                   |
| `timer::stop()`    | `os_timer_stop()`        | `timer_settime()` with zero             | #24                   |
| none               | none                     | `timer_gettime()`, `timer_getoverrun()` | missing, #39          |

`sleep_until()` on `rtclock` follows the changes of the clock, as required for
`CLOCK_REALTIME`.

### Objects without a POSIX equivalent

The event flags, the memory pools, the memory resources, the scheduler functions
(`lock()`, `preemptive()`, `start()`), the critical sections, and the statistics
are extensions. They need no change, and can be used to implement the layer (for
example, `pthread_once()` and barriers).

## Findings: the core

### #1 Robust mutexes never report the death of the owner (high, probe) (**fixed**)

**Status:** fixed in 33e3d948; GitHub issue #178. The mutexes of a terminated
thread are released by a separate function, completely, and as soon as the
thread ends, not when the idle thread destroys it. All the waiters of a mutex
which becomes unusable are resumed.

`thread::internal_destroy_()` (`src/rtos/os-thread.cpp:1493`) marks each mutex
as having a dead owner, and then unlocks it as if the dead thread had called
`unlock()`. The unlock sees an inconsistent state, and makes the mutex
unrecoverable (`src/rtos/os-mutex.cpp:1009`). Results:

- without waiters, the next `lock()` returns `ENOTRECOVERABLE`; in POSIX the
  next owner is first told with `EOWNERDEAD`, and can repair the state with
  `pthread_mutex_consistent()`;
- with a blocked waiter, its `lock()` returns **`ok`**, so the thread uses
  inconsistent data without knowing it; its `unlock()` then returns
  `ENOTRECOVERABLE` and does not release the mutex (in the debug builds, the
  thread then fails an assertion when it ends);
- a second waiter remains blocked for ever, whereas all the attempts to lock an
  unrecoverable mutex must fail with `ENOTRECOVERABLE`.

So `consistent()` can never succeed. Only the presence of the calls is tested
(`rtos-apis`), not the behaviour.

Suggestion: release the mutexes of a dead thread with a separate internal
function, which leaves `owner_dead_` set for the next owner; when a mutex
becomes unrecoverable, wake up all the waiters; and test `recoverable_` in
`internal_try_lock_()`. POSIX strictly requires `EOWNERDEAD` only when the
process of the owner terminates, and allows it when a thread does; in a system
with a single process only the second case is useful.

A related defect: a **recursive** mutex locked several times by a killed thread
is only decremented once. In the debug builds `kill()` fails an assertion; in
the release builds the mutex remains owned by the destroyed thread, and the next
`timed_lock()` expires.

### #2 Message queues do not keep the length of the messages (medium, probe) (**partly fixed**)

**Status:** the buffer size is checked as in POSIX in e978a545 (issue #200,
tests in 652a007): the receive functions return `EMSGSIZE` for a buffer smaller
than the messages of the queue, and accept a larger one, which receives only the
message size; `osMessageGet()` was adapted. The length of the messages is still
not stored; the layer keeps it in front of each message.

`receive()` returns `EMSGSIZE` when the buffer is **larger** than the message
size of the queue (`nbytes <= msg_size_bytes_`, `src/rtos/os-mqueue.cpp:1442`,
`1595`, and `1716`). POSIX requires the opposite: the error is for a buffer that
is **smaller**. With a smaller buffer, µOS++ silently truncates the message and
returns `ok`. The documentation contradicts itself: the description in the
source file is that of POSIX, and the one in the header is that of the code.

In addition, `mq_receive()` returns the length of the message, which µOS++ does
not store; a short message is padded with zeros.

The layer can do both without changes in the core: it compares the size of the
buffer with `msg_size()`, and it stores the length in front of each message, in
queues that it creates with a larger message size. `mqd_t` is opaque, so these
queues need not be usable with the native API.

Suggestion for the core: accept the larger buffers, since the error has no
purpose, and correct the documentation. Do not refuse the smaller ones: the
minimum message size is the size of a pointer, so a program with shorter
messages must use a smaller buffer, and `osMessageGet()` itself does it on
64-bit platforms.

### #3 A posted semaphore may be taken by another thread (medium, probe) (**fixed**)

**Status:** fixed for the semaphores and the memory pools, as designed below;
GitHub issue #197, fixed in 9dee5779. `post()` and `free()` give the token or
the block, and `send()` and `receive()` the message or the free place, directly
to the first waiting thread, which keeps it even after a timeout or an
interrupt. The message queues are fixed as the prototype described below, in
a217dcf1; GitHub issue #198.

The waiting lists have a new `grant_head()`, which unlinks the first node, marks
it as granted, and stores the data given to it (the block, for the memory
pools). The node, on the stack of the waiting thread, also receives a release
function and the object, used by `kill()`; the thread objects and the opaque
sizes of the C API do not change.

An existing unit test expected the interrupted semaphore and memory pool waiters
to return `EINTR` and to pass the wake-up on; it now expects them to keep the
token or the block, and still expects the pass-on for the message queues. Four
new unit tests check that `try_wait()` after `post()`, and `try_alloc()` after
`free()`, cannot take the token or the block from a waiting thread, and that the
token and the block of a killed waiter go to the next waiter.

Negative checks, with a copy of the tests which continues after a failure: HEAD
fails the four hand-off checks (both interrupted waits return `EINTR`, and
`try_wait()` and `try_alloc()` take the token and the block), and passes the
kill tests, since the old pass-on also moved the token on; a copy of the fix
without the release in `kill()` fails both kill tests.

Results: native debug and release, and the 12 QEMU configurations (GCC 15.2.1),
pass with 0 warnings. Not run: GNU/Linux, the physical boards, and the
`libucontext` variant.

Flash (GCC 15.2.1, `os-thread`, `os-semaphore`, `os-mempool`, and `os-lists`):
+238 and +208 bytes at `-Os` (Cortex-M0 and M33), +425 and +419 bytes at `-O2`.
At `-Os` on the Cortex-M0: `os-semaphore` +72, `os-mempool` +80, `os-lists` +62,
`os-thread` +24.

When a thread waits, POSIX requires that `sem_post()` leaves the value at zero
and lets one of the waiters return successfully. In µOS++ `post()` increments
the count and wakes up a waiter, which then competes for it. When the poster has
a higher priority, its own `try_wait()` takes the token, and the waiter
continues to wait, at the end of the list of the threads with its priority, so
it also loses its place.

This is common in small kernels, but it allows starvation. The alternative is to
hand the token directly to the waiter, in `post()`. It would also solve #12 for
semaphores. The same applies to the message queues; for mutexes, POSIX leaves
the choice to the scheduling policy.

Measurement, after #10 (1b62be90), with a probe built natively against the
present sources and against a prototype of the direct hand-off:

- a thread posts while a thread of its priority waits, then calls `try_wait()`:
  the present code returns `result::ok`, so the token is taken from the waiting
  thread; since #10 this happens with equal priorities too, since the poster
  continues. With the hand-off, `try_wait()` returns `EWOULDBLOCK`, the waiting
  thread returns `result::ok`, and the value stays zero;
- two busy threads use a binary semaphore as a lock for 20 ticks: the present
  code makes 36 context switches, the hand-off 1525, one at almost every
  acquisition (6621 and 4293 acquisitions; the native context switches are slow,
  so the ratio is worse than on a device). This is the known convoy of the
  strict hand-off; it occurs only when a thread waits at the moment of the
  `post()`, and not when a semaphore signals events;
- a thread killed after it received the token, but before it ran: the token is
  returned, with both versions.

The other systems which hand off the token (Zephyr, ThreadX, NuttX, RTEMS,
ChibiOS, and CMSIS-RTX5) accept the convoy; the applications use a mutex for
locking.

Design for 8.0.0:

- `post()`: if a thread waits, unlink its node, mark it as granted, and resume
  the thread, without incrementing the count; otherwise increment it, as now;
- `wait()` and `timed_wait()`: after the wake-up, a granted node returns
  `result::ok`, even if the deadline passed or `interrupt()` was called
  meanwhile, since the token is already taken. The wake-up no longer has to be
  passed on after `EINTR`, since a resumed node is a granted one (except after
  `reset()`, which resumes all of them, to try again);
- `kill()`: a granted node returns the token with `post()`, so that it goes to
  the next waiting thread, or increments the count. The node, which is on the
  stack of the waiting thread, receives a function and an object pointer for
  this, so the thread objects and the C API do not change;
- the memory pools: the same, with the block given to the waiting thread by
  `free()`, and freed again by `kill()`;
- the message queues: a sender should copy its message directly into the buffer
  of the waiting receiver, and a receiver should move the message of a waiting
  sender into the queue; this needs the buffer, the size, and the priority in
  the node, and more code. Recommendation: a separate step, with its own
  prototype and measurement, also for 8.0.0;
- the mutexes: unchanged; POSIX leaves the choice to the scheduling policy, and
  the hand-off would cause convoys in the common case.

Message queues, measured after 9dee5779 with a prototype (in `os-mqueue.cpp`
only; the headers, the C API, and the port contract do not change). The node of
a waiting thread points to a request on its stack (the message or the buffer,
the size, and the priority). `send()`, when a thread waits to receive (the queue
is then empty), copies the message directly into its buffer, with its priority;
`receive()`, when a thread waits to send (the queue was full), sends its message
into the block just freed. A granted waiter returns `result::ok` even after a
timeout or an interrupt. A receiver killed after it was given a message sends it
again, with `try_send()`, after the messages of the same priority; if the queue
is full by then, the message is lost. Zephyr (`msg_q.c`), ThreadX
(`tx_queue_send.c`, `tx_queue_receive.c`), and CMSIS-RTX5 (`rtx_msgqueue.c`,
with message priorities) do the same in both directions; FreeRTOS does not.

The native probe (release), HEAD and prototype:

- a thread sends while a thread of its priority waits to receive, then calls
  `try_receive()`: HEAD returns `result::ok` and takes the message; the
  prototype returns `EWOULDBLOCK`, and the waiting thread receives it;
- a thread receives from a full queue of one message while a thread waits to
  send, then calls `try_send()`: HEAD returns `result::ok`, takes the free
  block, and the waiting message comes after it; the prototype returns
  `EWOULDBLOCK`, and the queue holds the waiting message;
- a receiver killed after it was given a message: the message is in the queue
  afterwards, with both versions;
- a producer and a consumer of the same priority for 20 ticks: with a queue of
  one message, HEAD passes 375 messages with 2253 context switches, the
  prototype 1006 with 2699; with a queue of four, 860 with 2596, and 1225
  with 2881. A second run, with the machine loaded, gave the same ratios. Unlike
  the semaphores, the hand-off reduces the context switches per message, since a
  woken thread no longer finds that the message or the free block was taken.

Cost of the prototype (GCC 15.2.1, `os-mqueue`): +240 and +242 bytes at `-Os`
(Cortex-M0 and M33), +291 and +223 bytes at `-O2`. `receive()` now copies the
message of a waiting sender with the interrupts disabled, as `send()` already
does; before, it copied only its own message, with the interrupts enabled.

The prototype was applied unchanged, with the Doxygen comments. A sender killed
after `receive()` put its message into the queue has completed its send, so the
message remains in the queue; an older unit test, which expected the next sender
to get the free place, now takes that message out first, and checks it. The
interrupted receiver of the single wake-up test now keeps the message. Three new
unit tests check that `try_receive()` after `send()` cannot take the message of
a waiting receiver, which also receives its priority, that `try_send()` after
`receive()` cannot take the place made for a waiting sender, and that the
message of a killed receiver goes to the next receiver.

Negative checks, with a copy of the tests which continues after a failure: HEAD
(9dee5779) fails the four queue checks (the interrupted receiver returns
`EINTR`, `try_receive()` and `try_send()` take the message and the place, and
the message of the killed sender is not in the queue), and passes the kill test
of the receivers; the working tree without the release in `kill()` loses the
token, the block, and the message of the killed waiters.

Results: native debug and release, and the 12 QEMU configurations (GCC 15.2.1),
pass with 0 warnings. Not run: GNU/Linux, the physical boards, and the
`libucontext` variant. Flash (`os-mqueue` and `os-thread`): +240 and +242 bytes
at `-Os` (Cortex-M0 and M33), +291 and +223 bytes at `-O2`, as the prototype.

Cost of the prototype for the semaphores (GCC 15.2.1, `os-semaphore` and
`os-thread`): +110 and +148 bytes at `-Os` (Cortex-M33 and M0), +236 and +252
bytes at `-O2`, before removing the code that passes the wake-up on.

Tests: the theft above, which fails with the present sources; a thread killed
after it received the token, and after it received a block; a timed wait whose
token arrives before the deadline, with the thread running after it; a wait
which receives the token and is interrupted before it runs; the same for the
memory pools.

Release note: "When a thread waits for a semaphore or a memory pool, `post()`
and `free()` give the token or the block directly to it; another thread, even
with a higher priority, can no longer take it before the waiting thread runs. A
binary semaphore used as a lock by threads which release and take it again in a
loop now passes between them at each `post()`, with a context switch each time;
use a mutex for locking."

### #4 Priority inheritance is not propagated (high, probe) (**fixed**)

**Status:** fixed in b91923ea; GitHub issue #180, together with #11, #43, and
the remaining part of #42, with the design below. The inherited priority is
computed in one function, from the ceilings and the first waiting threads of the
owned mutexes, and propagated to the next owners. The thread and mutex objects,
and the C structures, did not change. The flash is smaller by 100 bytes
(Cortex-M0) and 32 bytes (Cortex-M33). All the new tests fail with the previous
sources.

If H waits for a mutex owned by M, and M waits for another mutex owned by L,
then M inherits the priority of H, but L does not. POSIX requires this "in a
recursive manner". In the probe, L remained at 128 (inherited from M), with H
at 160. Threads of intermediate priorities can then delay H for an unlimited
time, which is what the protocol must prevent.

Design, common to #4, #11, #42 (the part not corrected at first), and #43: a
single internal function computes the inherited priority of a thread as the
highest among the ceilings of its `protect` mutexes and the first waiters of its
`inherit` mutexes. If the priority changes, the thread is moved in the list
where it is (ready or waiting) and, if it waits for an `inherit` mutex, the
function continues with the owner of that mutex. It is called when a thread
starts to wait for a mutex, leaves the wait, is killed, unlocks a mutex, or has
its priority changed. The node of the waiting thread, on its stack, needs one
more word, the mutex; the thread objects do not change. No limit for the depth
is necessary: in a chain which is a deadlock, the function stops when a priority
no longer changes.

In the sources of the other systems, the priority is propagated by Zephyr (up to
16 mutexes), ChibiOS, RT-Thread, and RTEMS (without a limit), but not by
FreeRTOS, ThreadX, NuttX, CMSIS-RTX5, and RIOT.

### #5 `lock()` may return `EINTR` (medium, read) (**fixed**)

**Status:** fixed in c02df73a; GitHub issue #201, tests in fe6abfe. The private
variant used by #6 did not cover `timed_lock()` and `lock_until()`, and a layer
cannot call it. The new mutex attribute `mx_interruptible` (default `true`, so
the public behaviour is unchanged) makes `lock()`, `timed_lock()`, and
`lock_until()` ignore the interrupt flag, which remains set, and never return
`EINTR`; the layer sets it in `pthread_mutex_init()`. The new test fails with
the attribute ignored. `os::estd::mutex::lock()` is unchanged, and still throws
after `interrupt()`.

`lock()` and `timed_lock()` return `EINTR` after `interrupt()`
(`src/rtos/os-mutex.cpp:1181`, `1209`, `1434`, and `1468`). POSIX forbids this
error, and few applications test the result of `lock()`. A layer cannot simply
try again, since the interrupted flag remains set, and each new call returns
immediately.

Since `interrupt()` is an extension, and is documented, the public behaviour may
remain, but the core needs an internal variant that cannot be interrupted, for
the layer and for #6. A side effect is that `os::estd::mutex::lock()` throws an
exception in this case.

### #6 `wait()` may return without the mutex (high, probe) (**fixed**)

**Status:** fixed in 4b574402; GitHub issue #182, with the design below. The
waits lock the mutex again with a private variant of `lock()`, which continues
to wait after `interrupt()`, and does not test the ceiling. The new tests fail
with the previous sources, except the one with the mutex free, which was
correct. The mutex code is larger by 32 to 57 bytes with `-Os`, `-O1`, and
`-O2`, but by about 350 bytes with `-O3` (GCC 15, Cortex-M0 and Cortex-M33),
where the compiler makes two copies of the loop.

`condition_variable::wait()` and `timed_wait()` acquire the mutex again with the
normal `lock()` (`src/rtos/os-condvar.cpp:648` and `876`). If the thread is
interrupted, and the mutex is owned by another thread, this returns `EINTR`, and
the wait returns **without owning the mutex**. The caller cannot know whether it
owns it, and an `unlock()` is then wrong.

This contradicts both POSIX and the µOS++ documentation, which state that these
functions never return `EINTR`. When the mutex is free, the same `interrupt()`
is seen as a spurious wake-up, with `ok` and the mutex owned, which is allowed.

The probe shows it for `interrupt()` during the wait, and also after the thread
was signalled, or its timeout expired, while it waits for the mutex. There is a
fourth case, without `interrupt()`: if the mutex has the `protect` protocol, and
the priority of the thread was raised above the ceiling during the wait, the
result is `EINVAL`, again without the mutex. POSIX allows only `ETIMEDOUT`,
`EOWNERDEAD`, and `ENOTRECOVERABLE` after the wait began, and only the last one
without the mutex. With `os::estd::condition_variable`, the exception leaves a
`unique_lock` which still claims the mutex, so its destructor unlocks it (read,
not probed).

In the sources of the other systems, Zephyr, NuttX, RTEMS, RT-Thread,
FreeRTOS+POSIX, and ThreadX (the POSIX layer) lock the mutex again after any end
of the wait, without a timeout. ChibiOS does the same, except after a timeout,
when it returns without the mutex, which is documented.

Design: the body of `mutex::lock()` moves to a private function with a
parameter, also called by the two waits. When called by them, it does not return
`EINTR`, but waits again, and does not test the ceiling. The public `lock()`
does not change (#5). The results are `ok`, `ETIMEDOUT`, or `EOWNERDEAD`, with
the mutex owned, or `ENOTRECOVERABLE`. The interrupted flag remains set, and the
caller can read it. The objects and the C API do not change.

Not included: a test of the flag before the wait. Since the flag remains set
until the application clears it, the usual loop, which tests the predicate and
waits, would run without blocking, and starve the threads with lower priorities.
Only the cancellation needs it, so it belongs to an internal variant, added
together with the layer.

### #7 Cancellation (high, probe) (**fixed**)

**Status:** `thread::cancel()` is removed in a3600ef3; GitHub issue #195. The
comments that described cancellation points are corrected.

`thread::cancel()` does nothing and returns `ok`, so a program that uses it
appears correct. Recommendation: remove it; a correct implementation needs the
cancellation state, the cleanup handlers, and the list of cancellation points,
which belong to the layer.

`interrupt()` is the right internal mechanism to end a wait, but it is not a
cancellation: the flag is sticky, the function that waits returns `EINTR`, and
the thread continues. `join()`, which is a cancellation point, is not ended by
`interrupt()`; this is documented, and is correct for the public function, since
`pthread_join()` never returns `EINTR`. The layer needs an internal variant
which can be ended.

See "Cancellation" below for the design that was tried.

Design for 8.0.0:

- remove `thread::cancel()`, its documentation, and its two instrumentation
  functions in the core. Nothing in the suite calls it. The SystemView package
  defines the two functions too; they remain unused there, and do no harm;
- correct the comments copied from POSIX, which describe cancellation points and
  cleanup handlers in `condition_variable`, `semaphore`, the queues, and the
  pools; µOS++ has none. `thread::interrupt()` is described instead;
- correct #53, since the replacement of `cancel()` is `kill()` or `interrupt()`,
  and `join()`;
- do not add the internal variant of `join()` now. It is a private addition, so
  it can come with the layer, without breaking anything.

### #8 A thread may not end while it owns a mutex (medium, probe) (**partly fixed**)

**Status:** fixed for the robust mutexes, together with #1, in 33e3d948. The
assertion remains for the stalled ones, and their documentation describes what
happens.

`internal_exit_()` asserts that no mutex is owned
(`src/rtos/os-thread.cpp:1308`). POSIX allows it: the mutex remains locked or,
if it is robust, the next owner receives `EOWNERDEAD`. In the release builds the
mutexes are unlocked, even the stalled ones, for which POSIX specifies that no
special action is taken.

The assertion is useful for stalled mutexes; for the robust ones it should be
removed, together with #1. Unlocking a stalled mutex hides an error; a comment
should explain the decision, if it remains.

### #9 The timeouts are relative (medium, read) (**fixed**)

**Status:** fixed in a15582e3, as an addition; GitHub issue #199. The
`*_until()` functions (C++ and C), with the clock of the object or an explicit
clock, try the object first and fail at once with `ETIMEDOUT` if the deadline
passed; `adjustable_clock::offset (value)` now re-checks the waiters. The
sub-second deadlines of `CLOCK_REALTIME` are left to the layer (#22). The tests
are in bb33f5a of `tests/sources`.

All the timed functions have a relative timeout, in ticks of the clock selected
when the object was created. POSIX has absolute times, on `CLOCK_REALTIME`, or
on the clock given in the call. The layer can subtract the current time, with
two limits:

- between the subtraction and the wait, the thread may be preempted, so the wait
  is longer than requested;
- a wait on `CLOCK_REALTIME` must follow the changes of the clock, which a
  relative wait cannot do; only `rtclock.sleep_until()` does it.

Suggestion: add an internal function with an absolute time and a clock for each
object; the present functions already compute the absolute time internally, so
the cost is small. This can be added later, without incompatibilities.

Decision, on 2026-12-21: the absolute variants will be public functions named
with the `_until` suffix (`lock_until()`, `wait_until()`, `send_until()`,
`receive_until()`, `alloc_until()`, `flags_wait_until()`, and `os_*_until()` in
C), as `clock::sleep_until()`, `os::estd`, and ISO C++; not overloads of the
present names, since `duration_t` and `timestamp_t` are both integers, and
`timed_wait (10)` would become ambiguous. The POSIX `timed` prefix cannot be
used, since in POSIX it means an absolute time, while the µOS++ `timed_*`
functions are relative. Their documentation now notes that a `_for` suffix would
be more consistent, in 8f17d3e6.

### #10 Threads of the same priority are switched too often (medium, probe) (**fixed**)

**Status:** fixed in 1b62be90, as designed below; GitHub issue #196. A woken
thread no longer replaces a running thread of the same priority; a preempted
thread goes to the head of its list, and the time slice of one tick rotates only
a thread which ran for a whole tick. The five new tests of the order fail with
the previous sources, each with the order predicted (`21`, `321`, `21`, `2345`,
and `21`); the round-robin test passes with both. On the cross builds the test
of `priority()` uses static stacks, since the default allocator of the stacks
has too little free space left at that point. The C API test of the statistics
of a thread assumed that a thread of the same priority woken up by
`os_thread_flags_raise()` waits again at once; it now yields first. The time
slice was corrected after the tests, as described below. A sixth test checks
that a thread which starts during a tick period is not moved at the next tick;
it fails with the rotation at each tick. Native debug and release and the 12
QEMU configurations pass; after the correction the validator passed 96 runs out
of 96 on QEMU Cortex-M0 (release). Flash: +226 and +236 bytes at `-Os`
(Cortex-M33 and Cortex-M0), +212 and +246 bytes at `-O2`.

At every context switch request the running thread is placed at the end of the
list of its priority (`internal_relink_running_()`,
`include/cmsis-plus/rtos/os-thread.h:2512`). POSIX has different rules, for both
`SCHED_FIFO` and `SCHED_RR`: a preempted thread becomes the **head** of its
list. Two effects were observed, with A and B at the same priority:

- A posts a semaphore that B waits for: B runs immediately (POSIX: A continues);
- A is preempted by a thread with a higher priority, and then B runs (POSIX: A
  continues).

With this, the time slice of a thread depends on the activity of other threads,
there are more context switches than necessary, and a FIFO policy cannot be
implemented by a layer. The correction is to place the thread at the head,
except in `yield()`, and at the end of its time slice. The cost is small, but
the change alters the order of execution of existing programs, so it should be
made in 8.0.0, or not at all.

The sources of nine other systems were read for comparison (the latest versions,
for one core):

| System     | Waking a thread of equal priority switches to it | A preempted thread resumes  | Time slicing                        |
| ---------- | ------------------------------------------------ | --------------------------- | ----------------------------------- |
| FreeRTOS   | no                                               | after its peers             | global, on by default, one tick     |
| Zephyr     | no                                               | first                       | on by default, 20 ms, or per thread |
| ThreadX    | no                                               | first                       | per thread, or none                 |
| NuttX      | no                                               | first                       | per thread (FIFO or RR)             |
| RTEMS      | no                                               | first                       | per thread (FIFO or RR)             |
| ChibiOS    | no                                               | first                       | global, off by default              |
| RT-Thread  | no                                               | first, if it has ticks left | per thread                          |
| CMSIS-RTX5 | no                                               | first                       | global, on by default, 5 ticks      |
| RIOT       | no                                               | first                       | none                                |
| µOS++      | yes                                              | after its peers             | global, one tick                    |

After the correction, µOS++ implements `SCHED_RR` with a quantum of one tick. A
policy for each thread, and a configurable quantum, can be added with the layer.

Design for 8.0.0, from the rules of `SCHED_FIFO` in XSH 2.8.4 (Issue 8), which
also apply to `SCHED_RR`:

| Event                                                         | POSIX         | Present         | Proposed        |
| ------------------------------------------------------------- | ------------- | --------------- | --------------- |
| the running thread is preempted                               | head          | tail            | head            |
| a thread becomes ready (`post()`, `send()`, timeout, created) | tail          | tail (\*)       | tail            |
| `yield()`                                                     | tail          | tail            | tail            |
| the time slice expires (`SCHED_RR`)                           | tail          | tail, each tick | tail, each tick |
| `priority()` raised, ready or running                         | tail          | tail            | tail            |
| `priority()` lowered, ready                                   | head          | tail            | head            |
| `priority()` lowered, running                                 | head          | tail            | head            |
| the inherited priority changes                                | not specified | tail            | tail            |

(\*) the running thread is then placed behind it, so the new thread runs first.

The changes:

- add `ready_threads_list::link_head()`, which inserts a thread before the
  others of its priority; the search starts at the head, so it passes only over
  the threads with a higher priority;
- add a scheduler flag, set by the tick and by `this_thread::yield()`, and read
  and cleared by `internal_switch_threads()`: with the flag, the running thread
  goes to the tail of its list, otherwise to the head. The tick sets it only in
  the preemptive mode, so in the cooperative mode a thread runs until it waits
  or yields;
- replace the three internal calls of `this_thread::yield()` which only request
  a context switch (thread creation, `priority()`, `priority_inherited()`) with
  `scheduler::internal_reschedule()`; otherwise the creator, or the thread whose
  priority changed, would go to the tail;
- add a parameter to `internal_priority_changed_()`, so that `priority()` places
  a ready thread whose priority was lowered at the head.

What does not change: the port contract (the ports only call
`internal_switch_threads()`, whose role is the same), the C API and the sizes of
the opaque structures (the flag is a global variable), the CMSIS API, and the
configuration macros. With several cores the flag is one of the variables of
each core.

The time slice: the running thread is moved at each tick, so its slice is
between zero and one tick, as in FreeRTOS. POSIX moves it after it ran for the
whole interval, and a preempted thread completes the rest of its interval; for
this, ThreadX, NuttX, Zephyr, and RT-Thread keep the remaining slice in each
thread. This needs a member in the thread, which changes the size of
`os_thread_t`, and work at each tick. Recommendation: keep the rotation at each
tick now, and add the slice of each thread with the configurable interval in the
layer, which needs that member anyway.

Correction, after the tests: a slice of zero to one tick is not acceptable. The
CMSIS RTOS validator failed in about 2% of the runs (`TC_ThreadPriorityExec`):
the thread which started after `osThreadYield()` was moved by the next tick
before it did anything, and the main thread checked too early. The previous
order hid it, by giving the main thread a second turn. The tick now moves the
running thread only if it was already running at the previous tick, and a thread
selected by such a move owns the new tick period. A slice is one tick if it
starts at a tick, and between one and two ticks otherwise; a thread preempted
without a tick in between completes its slice. The cost is one pointer and one
flag in the scheduler, without a member in the thread.

Not proposed: avoiding the context switch request when an equal priority thread
is woken up. The request then selects the running thread again; today the same
request is made, followed by a real switch, and later by a switch back, so the
change already reduces the work. A test in `internal_reschedule()` would add a
critical section to every request; it can be measured later. A switch to the
same thread is still counted in the statistics, as it is now at each tick with a
single ready thread.

Cost, measured with a prototype in a scratch copy (GCC 15.2.1, the objects
`os-thread`, `os-core`, `os-clocks`, `os-lists`, and `os-mutex`): +160 and +154
bytes at `-Os` (Cortex-M0 and Cortex-M33), +118 and +84 bytes at `-O2`; sharing
the code of `link()` and `link_head()` should reduce it. At run time: one store
at each tick and each `yield()`, and one test at each context switch. With the
prototype the native `unit` test passes unchanged, so no test there relies on
the present order; the other test applications and QEMU were not run.

The new tests, in `unit`:

- a thread posts a semaphore for which a thread of the same priority waits, and
  continues until it calls `yield()`;
- a thread wakes up a thread with a higher priority, which waits again; the
  first one continues before another thread of its priority;
- a new thread with the priority of its creator does not run before the creator
  waits or yields;
- `priority()` places a ready thread at the head of its new list when its
  priority is lowered, and at the tail when it is raised;
- two busy threads of the same priority still alternate at the ticks, in the
  preemptive mode.

A tick between two steps of a test would move the thread, so the tests of the
order run in the cooperative mode, where the order is otherwise the same; only
the last one runs in the preemptive mode. The negative check runs them with the
present sources.

The documentation: the Doxygen comments of `yield()`, `priority()`, and of the
functions that wake up threads, the `CHANGELOG.md` entry, the README list of the
incompatible changes of 8.0.0, and the scheduling page of the manual on the web
site, which is in another repository.

### #11 The waiting lists ignore later changes of priority (medium, probe) (**fixed**)

**Status:** fixed in b91923ea; GitHub issue #180, together with #4, for all the
objects. A thread is moved in its ready or waiting list when its priority
changes. The place of a running thread that lowers its own priority did not
change.

A thread is placed in a waiting list by its priority at that moment
(`src/rtos/internal/os-lists.cpp:197`). If its priority is raised while it
waits, by `priority()` or by inheritance, its place does not change. In the
probe, a thread raised above another waiter was still served after it. POSIX
requires the highest priority waiter, by the parameters in effect at the time of
the post. The lists are then not sorted, which may also affect the threads that
are added later.

Suggestion: when the priority of a waiting thread changes, remove and insert its
node again. This is related to #4, which also finds the waiting thread.

When a running thread lowers its own priority, POSIX places it at the head of
the new list with `pthread_setschedprio()`, and at the end with
`pthread_setschedparam()`. µOS++ does the second.

### #12 A wait may expire after it was satisfied (medium, probe) (**fixed**)

**Status:** fixed in 8fb412e0; GitHub issue #183, with the design below. The
timed functions try once more after the deadline, and fail only if the object is
still not available. The new tests fail with the previous sources, for all the
functions. The seven functions together are larger by 114 to 127 bytes with
`-Os`, and by 200 to 281 bytes with `-O2` and `-O3` (GCC 15, Cortex-M0 and
Cortex-M33).

If the object becomes available before the deadline, but the waiting thread runs
only after the deadline, the timed functions return `ETIMEDOUT`, without trying
again. The probe shows it for all seven: the mutexes, the semaphores, the
message queues (send and receive), the memory pools, the event flags, and the
thread flags. The object was available after 2 of 10 ticks, the thread ran after
22, and the result was `ETIMEDOUT`. Nothing is lost, since the wake-up is passed
on. The condition variables are correct: a signal takes precedence.

For the mutexes, the semaphores, and the message queues, POSIX states that
"under no circumstance" shall the function fail with a timeout if the object is
available immediately. In the sources of the other systems, Zephyr, ChibiOS,
ThreadX, NuttX, CMSIS-RTX5, RTEMS, and RT-Thread give the token directly to the
waiting thread, so a later timeout cannot refuse it. FreeRTOS and RIOT resume
the thread, which tries again, as µOS++ does, but after a timeout they test the
object once more before they return the error.

Design, as in FreeRTOS: after the wait, the loop only remembers that the
deadline passed, and continues. At the beginning of the loop, the object is
tried, as now, and `ETIMEDOUT` is returned only if it is not available, before
the thread is linked again. No code to acquire the object is duplicated, and the
wake-up no longer has to be passed on after a timeout, since the object is
either taken, or not available. The mutexes must still update the priority
inherited by the owner.

The deadline is tested only after a wait, so a timeout of zero still blocks up
to the next tick; otherwise, loops which rely on it would starve the threads
with lower priorities. `EINTR` does not change. Four existing tests, which
expected `ETIMEDOUT` for the first thread and the object for the second one,
must be changed. To give the token directly, as the other systems do, belongs to
#3.

### #13 `try_lock()` returns `EWOULDBLOCK` instead of `EBUSY` (low, probe) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
layer returns `EBUSY` for `EWOULDBLOCK`, and distinguishes the maximum count of
a recursive mutex by `owner()`; the difference is documented.

POSIX requires `EBUSY` when the mutex is locked by any thread, including the
caller. µOS++ returns `EWOULDBLOCK`, which has the same value as `EAGAIN`, for a
normal mutex, and `EDEADLK` for an errorcheck mutex owned by the caller. The
first one is documented as a deliberate difference.

`EAGAIN` also means, in both systems, that a recursive mutex has reached its
maximum count, but the layer can distinguish the two cases: only in the second
one is the caller the `owner()` of a recursive mutex. This translation was
tried, for the three types, and gives the codes of POSIX, so no change is
necessary.

### #14 `unlock()` returns `ENOTRECOVERABLE` (low, probe) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
layer returns zero for the `ENOTRECOVERABLE` of an `unlock()` that abandoned the
state. That a thread which unlocks a normal mutex that it does not own gets the
same error, instead of `EPERM`, is left as it is, since POSIX leaves it
undefined.

`unlock()` returns `ENOTRECOVERABLE` after it correctly releases a mutex in an
inconsistent state; POSIX defines this error only for the lock functions, and
this unlock is the documented way to abandon the state, so it must return zero.
The present code is documented, and the layer can translate it, so no change is
necessary. It also returns the same error when a thread unlocks a normal mutex
that it does not own; POSIX leaves this undefined, but `EPERM`, as for the other
types, would be clearer.

### #15 The priority ceiling is not checked (low, probe) (**partly fixed**)

**Status:** partly fixed in 7c07cc74; GitHub issue #204, tests in 4ad27e9.
`prio_ceiling (prio, old)` locks the mutex without testing the ceiling, and
without returning `EINTR`, so a caller whose priority is above the present
ceiling, which is the usual case, no longer fails with `EINVAL`. This is a
behaviour change. The checks of the protocol and of the range of the value are
left to the layer, which can read the protocol with `protocol()`.

`prio_ceiling()` accepts a new value for a mutex without the `protect` protocol.
POSIX requires `EINVAL` when the protocol is `PTHREAD_PRIO_NONE`. The value is
not checked for range either. Raising the ceiling from a thread with a priority
above the present one fails with `EINVAL`, which POSIX allows, but also allows
to be avoided.

### #16 A thread may not end before its children (medium, probe) (**fixed**)

**Status:** fixed in rtos `d63aa160` (issue #206), with the test in
tests/sources `09b0116`. When a thread ends, or is killed,
`internal_orphan_children_()` moves its children to the list of the top threads
and clears their parent. The README needs no entry, since a restriction was
relaxed.

`internal_exit_()` asserts that all the threads created by the thread are
destroyed (`src/rtos/os-thread.cpp:1301`). In POSIX the threads have no parent,
and may end in any order. The layer can call `detach()`-like code to move the
thread to the top list when it is created, so no change is mandatory, but it
needs an internal function that does not depend on #17.

### #17 `detach()` does not free the resources (medium, probe) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
thread function wrapper of the layer puts its object on a free list when the
thread ends; the next `pthread_create()`, or a reaper of low priority, frees the
objects whose `state()` is `destroyed`. The core already destroys the terminated
threads and frees the stack that it allocated, in the idle thread, even without
`join()`.

`detach()` only moves the thread to the list of the top threads; a later
`join()` is accepted (undefined in POSIX, so allowed). The C++ destructor of the
thread object remains necessary. In POSIX, the storage of a detached thread is
reclaimed when the thread ends. The layer must allocate the thread objects and
reclaim them; the idle thread, which already destroys the terminated threads, is
the natural place, with a hook, or an internal flag.

### #18 Errors at creation are not returned (low, read) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
layer validates the arguments, and allocates the memory, before it calls the
constructors.

Invalid attributes and lack of memory are reported by assertions or exceptions,
since constructors cannot return errors; `pthread_create()` returns `EAGAIN` or
`EINVAL`. The layer must validate its arguments and allocate the memory before
it calls the constructors.

### #19 The assigned priority cannot be read (low, read) (**fixed**)

**Status:** fixed in b2e15ebb; GitHub issue #203, tests in ccf55ed.
`thread::priority_assigned()` and `os_thread_get_priority_assigned()` return the
assigned priority, which `priority (prio)` sets even while the thread is
boosted; `priority()` is documented as the higher of the assigned and the
inherited priority, and returns the same values as before. The new test fails
when the new function returns `priority()`.

`priority()` returns the higher of the assigned and the inherited priority.
`pthread_getschedparam()` must return the assigned one, without the effect of
inheritance. The value exists (`prio_assigned_`), but has no accessor.
Suggestion: add one, in both APIs.

### #20 `post()` at the maximum returns `EAGAIN` (low, probe) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
layer returns `EOVERFLOW` for the `EAGAIN` of `post()`, which has no other
meaning here.

Issue 8 requires `EOVERFLOW`. The layer can translate it, since `EAGAIN` has no
other meaning here.

### #21 The sleeps and the timeouts may be shorter (medium, probe) (**documented**)

**Status:** documented in 96a86963, with no change of behaviour. The shortfall
is at most one unit of the clock, and only the relative functions have it
(`sleep_for()`, `wait_for()`, and the `timed_*()` waits, and the first
expiration of a timer); the `*_until()` functions do not. The Doxygen comments
of these functions, of their C equivalents, and the note of `osDelay()` state
that a wait may be shorter by up to one unit, and that a minimum delay needs one
unit more, which is what the layer does for `clock_nanosleep()`. Adding one tick
in the core would lengthen every polling loop and driver delay, and the
documentation of the legacy `osDelay()` already describes this behaviour. There
is no regression test, since the elapsed time within a tick cannot be measured
without the high-resolution clock (#133, deferred to the new ports).

`sleep_for()` adds the duration to the present tick count, without considering
that a part of the present tick has already passed. In the probe, 75% to 90% of
the `sleep_for (1)` calls, with 1 ms ticks, lasted less than 1 ms, the shortest
0.43 ms. POSIX requires that the suspension is **not shorter** than requested.
The documentation should state this, since drivers often rely on it for the
minimum delays of the hardware.

The layer can add one tick, for the functions that it converts. Changing
`sleep_for()` itself would make periodic loops slower, so it is a decision; most
small kernels behave like µOS++. The same applies to all the timed waits.

### #22 The real-time clock counts seconds (medium, read) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core.
`CLOCK_REALTIME` is not implemented on `rtclock`: the layer computes it from
`sysclock`, which is steady, plus an offset kept in `timespec` format, and reads
`rtclock` only for the initial time. The absolute deadlines of `CLOCK_REALTIME`
are converted by the layer to those of the clock of the object (see #9).

`rtclock` has a resolution of one second, and begins at zero, plus the offset
set by the application. `CLOCK_REALTIME` with this resolution is of little use
for timeouts. The layer should compute it from `sysclock` and an offset kept in
`timespec` format. `rtclock` can be used only to read the initial time.

`hrclock` is a steady clock, and is not adjustable: an offset would break its
steady guarantee, which the statistics and `estd::chrono::high_resolution_clock`
rely on. The layer may use it as the steady source, when a resolution finer than
the tick is needed (see #133, which is deferred to the new ports; the design is
in `architectures-and-smp-plan.md`).

### #23 A completed sleep returns `ETIMEDOUT` (low, probe) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
layer returns zero for the `ETIMEDOUT` of a completed sleep, and computes the
remaining time after `EINTR`.

`sleep_for()` and `sleep_until()` return `ETIMEDOUT` when the time has elapsed;
`clock_nanosleep()` returns zero. After `EINTR`, the remaining time is not
available, but the layer can compute it.

### #24 Timers have one period (medium, read) (**partly fixed**)

**Status:** the first expiration is separate from the interval, in c1c745ce;
GitHub issue #202, tests in e2563ff. The new function
`timer::start (first, interval)`, with the C function
`os_timer_start_interval()`, covers the combinations of `timer_settime()`;
`start (period)` is `start (period, period)`. A periodic timer with an interval
of 0 expires only once and then completes, so a layer needs a single periodic
timer for all the combinations, since the type of the timer is fixed at its
creation (this was not in the review). With `OS_USE_RTOS_PORT_TIMER` the port
must have the same first and interval, and `ENOTSUP` is returned otherwise;
neither port implements it. The tests fail with the first expiration ignored,
and the zero interval ignored hangs the test, since the timer is re-armed on
every tick. Not changed: `stop()` of a stopped timer still returns `EAGAIN`,
which is documented, and which the legacy `osTimerStop()` maps to
`osErrorResource` as CMSIS requires; the layer accepts it as success, as for
#20. The absolute first time, and the thread context for `SIGEV_THREAD`, are
left to the layer.

`timer::start (period)` uses the same value for the first expiration and for the
interval; `timer_settime()` has both, and an absolute first time. The layer
needs an additional internal function, or it must restart the timer in the
callback. `stop()` of a stopped timer returns `EAGAIN`, and POSIX returns zero
(probe). The callbacks run in the handler of the tick interrupt, while
`SIGEV_THREAD` requires a thread context, so the layer must have a thread for
the notifications.

### #42 Killing a thread may lose a wake-up (medium, probe) (**fixed**)

**Status:** fixed in 7dea7e27; GitHub issue #179. `kill()` passes the wake-up
on, for all the objects. The node of the waiting thread, on its stack, knows the
list in which it was linked; the thread objects and the C structures did not
change.

Found while #1 was corrected. `unlock()`, `post()`, `signal()`, and the
functions of the message queues and of the memory pools resume only one waiter.
If that thread is destroyed by `kill()` before it uses the object, the others
remain blocked, although the mutex is free, or the semaphore has a token. The
tests show it for all these objects, and also for a thread that was signalled by
a condition variable, and is killed while it waits for the mutex. A thread which
leaves the wait by a timeout, or by `interrupt()`, passed the wake-up on;
`kill()` did not.

POSIX has no `kill()` for threads, but a cancelled thread must not consume a
wake-up, so the layer needs the same property.

If the killed thread waited for an inheriting mutex, the owner kept the priority
inherited from it until it unlocked the mutex (probe). Corrected together with
#4.

### #43 `try_lock()` raises the priority of the owner (medium, probe) (**fixed**)

**Status:** fixed in b91923ea; GitHub issue #180, together with #4.

A failed `try_lock()` from a thread with a higher priority raises the priority
of the owner, which keeps it until it unlocks the mutex, although no thread
waits. `try_lock()` no longer changes the inherited priority of the owner. In
the probe, an owner with the priority 96 remained at 160. POSIX defines the
inheritance only for a thread which is blocked. The cause is that the priority
is raised in the function which tries to lock, common to `lock()` and
`try_lock()`, not where the thread begins to wait.

### #44 `reset()` does not release the mutex of its owner (low, probe) (**fixed**)

**Status:** fixed in ab610971; GitHub issue #181. The counter is decremented.
The new test fails in the debug build with the previous sources.

Found while #4 was corrected. `reset()` of a locked mutex removes it from the
list of the mutexes owned by the thread, but does not decrement the number of
the mutexes acquired (`acquired_mutexes_`). When NDEBUG is not defined, an
assertion fails when that thread ends. In the release builds there is no effect,
since the counter is used only by assertions.

Suggestion: decrement the counter of the previous owner in `internal_init_()`,
or remove the counter, since the assertions also test that the list is empty.

### #45 A refused lock may leave other threads blocked (low, probe) (**fixed**)

**Status:** fixed in e2b2ce9c; GitHub issue #184. The ceiling is tested only
when the function is called, not again after a wait. The new test fails with the
previous sources, for `lock()`, `timed_lock()`, and `try_lock()`.

Found while #12 was corrected. If a thread waits for a `protect` mutex, and its
priority is raised above the ceiling meanwhile, `lock()` and `timed_lock()`
return `EINVAL` when the mutex is unlocked, but do not pass the wake-up on. The
next waiting thread remains blocked, although the mutex is free. In the probe,
it waited until its own timeout, after 97 ticks; with `lock()`, it would wait
until another thread uses the mutex.

Suggestion: test the ceiling only when the function is called, not after a wait,
as POSIX implies, and as the waits on condition variables already do (#6). The
thread then locks the mutex, and no wake-up is lost.

Analysis before fixing: not testing after a wait is not enough. The ceiling was
tested only when the mutex was free, so a thread already above the ceiling,
which calls `lock()` while another thread owns the mutex, would wait, and then
lock it. In POSIX, `EINVAL` depends only on the priority of the calling thread.
glibc tests it when the function is called, and again after a wait; RTEMS does
not test a thread which waited. The correction tests the ceiling at the call,
even if another thread owns the mutex, and does not test it again. As a
consequence, `try_lock()` returns `EINVAL`, not `EWOULDBLOCK`, for a thread
above the ceiling; POSIX allows both.

## Findings: POSIX I/O

### #25 The newlib aliases do not compile (medium, probe) (**fixed**)

**Status:** the option and its header are removed in 162c7e61; GitHub issue
#191. If the macro is still defined, the compilation fails with a message.

With `OS_INCLUDE_NEWLIB_POSIX_FUNCTIONS`, the core does not compile:
`include/cmsis-plus/posix-io/c-syscalls-aliases-newlib.h:69`, the alias of
`fstatvfs()`, has a misplaced parenthesis. In the same file, at line 213, the
alias of `tcdrain()` is `__posix_symlink`, instead of `__posix_tcdrain`, so the
function would always fail with `ENOSYS`; the compiler gives only a warning.

Nothing in the suite defines this macro, so the errors were not seen. The
standard aliases, used otherwise, compile and are correct. If the variant is
still needed, correct it and add a build test; otherwise, remove it. Found by
compiling the file with Arm GCC 15.

Analysis before fixing: the option did not compile since `fstatvfs()` was added
in 2018, so no release since v6.3.14 can be used with it. With the two lines
corrected, the file compiles, but the aliases are not useful:

- they are needed for the functions of newlib that call `_open()`, `_read()`,
  and so on, but `c-newlib-reent.cpp`, which is always part of the build,
  replaces all these functions, and calls `__posix_open()` and the others
  directly;
- newlib does not define `chown()`, `symlink()`, or `readlink()`, so an
  application that uses them does not link; with the standard aliases it does;
- `clock()` is that of newlib, which uses `times()`, not the one of µOS++.

For these reasons, the option is removed, not corrected.

### #26 `writev()` may lose data in the middle (high, probe) (**fixed**)

**Status:** fixed in 39bfcaee; GitHub issue #185. `writev()` stops after the
first partial write or error, and returns the number of bytes written. The new
test fails with the previous sources, for the partial writes, the errors, and
the block devices.

`io_impl::do_writev()` (`src/posix-io/io.cpp:593`) calls `do_write()` for each
buffer, and continues with the next buffer after a partial write. With a device
that accepts 2 bytes at a time, writing `abcd` and `ef` wrote `abef`, and
returned 4. POSIX requires each buffer to be written completely before the next
one. Also, if a later buffer fails, the error is returned, and the count of the
bytes already written is lost. The correction is to stop at the first partial
write or error, and to return the total, if it is not zero.

Analysis before fixing: there is a second defect in the same function.
`block_device_impl::do_write()` writes at the current offset, which
`do_writev()` did not advance between the buffers, so each buffer was written
over the previous one, and the function returned the full length. In the test,
`ABCDEFGH` and `IJKL` became `IJKLEFGH`. The correction advances the offset
after each buffer. NuttX has the same logic for the partial writes and the
errors.

### #27 `errno` is set to zero (medium, probe) (**fixed**)

**Status:** fixed in 202f0163; GitHub issue #192. The assignments of zero to
`errno` are removed. The new tests fail with the previous sources. No caller in
the suite relied on the zero value. `malloc()`, `calloc()`, and `realloc()` had
the same defect.

Most of the functions execute `errno = 0` at the beginning (52 places in
`src/posix-io`). POSIX states that no function shall set `errno` to zero;
programs may check it after several calls. Remove the assignments; the few
callers that rely on it, if any, should be checked first.

### #28 A device has only one file descriptor (medium, probe) (**documented**)

**Status:** documented for 8.0.0, as proposed in "A change to prepare now"; in
18a228b6. The correction itself is left for a minor version. The documentation
of `device::open()`, `vopen()`, `close()`, and of the C `open()` and `close()`,
states that each `open()` may return a different file descriptor, in a future
version, that each one must be closed with its own `close()`, and not used
afterwards, and that only the flags of the first `open()` apply; the code was
found to ignore the flags of the later opens, which the finding did not mention.
The drivers are promised that `do_vopen()` is called only at the first `open()`,
and `do_close()` only after the last `close()`, so the future descriptors can be
built above them. Checked with the native debug build (`-Weverything`, which
includes `-Wdocumentation`) and Doxygen, without warnings for the changed
comments.

Opening a device that is already open returns the **same** descriptor, with a
counter (`src/posix-io/device.cpp:97`). POSIX requires each `open()` to return a
new descriptor, with its own offset and flags. After one `close()`, the
descriptor remains valid, so errors of use after close are not detected. There
is no `dup()`, `dup2()`, or `pipe()` either.

The correction needs a separate object for each open file description, as POSIX
defines it, which is a change in the structure of the I/O layer. It is the
largest item of the I/O part.

### #29 `accept()` and `socket()` use null pointers (high, read) (**fixed**)

**Status:** fixed in bf5482f4; GitHub issue #186. `socket()` returns
`EAFNOSUPPORT`, and `accept()` a null pointer, or -1 in C, when it fails. The
new tests fail with the previous sources: both functions crash. The first row
for `socket()` in #30 is fixed too.

Analysis before fixing: `socket::accept()` also ignored a failed allocation of
the file descriptor, and returned a socket which was already closed. It now
returns a null pointer.

`__posix_accept()` uses the result of `accept()` without checking it, so any
error is a null pointer access (`src/posix-io/c-syscalls-posix.cpp:628`).
`posix::socket()` always calls a member function through a null `net_stack`
pointer (`src/posix-io/net-stack.cpp:67`), so no socket can be created with it.
Until a stack is supported, it should return a null pointer, with
`EAFNOSUPPORT`.

### #30 Wrong error numbers (low) (**fixed**)

**Status:** fixed in 55f1bf98; GitHub issue #193, except `socket()`, which was
fixed with #29. The functions return the standard error numbers. The new tests
fail with the previous sources. `sockatmark()` is an exception: for a descriptor
that is not a socket, POSIX requires `ENOTTY`. In the release builds, an invalid
descriptor passed to a socket function was worse than described below: the
function read outside the array; the test crashed.

| Function                                            | Present                 | POSIX                      | Evidence |
| --------------------------------------------------- | ----------------------- | -------------------------- | -------- |
| `open()`, no matching device or file system         | `EBADF`                 | `ENOENT`                   | probe    |
| `open()`, no free descriptors                       | `ENFILE`                | `EMFILE`                   | read     |
| `opendir()`, no matching file system                | `EBADF`                 | `ENOENT`                   | read     |
| `opendir()` of a device                             | null, with `errno` zero | `ENOTDIR`                  | read     |
| `tcgetattr()` and the other `tc*()`, not a terminal | `ESPIPE`                | `ENOTTY`                   | probe    |
| `socket()`, failure                                 | `EBADF`, always         | `EAFNOSUPPORT`, and others | read     |
| socket functions, not a socket                      | `EBADF`                 | `ENOTSOCK`                 | read     |
| `readdir_r()`, not implemented                      | -1                      | the error number           | read     |

In the debug builds, the socket functions also assert for a descriptor outside
the valid range, instead of returning `EBADF`.

### #31 `isatty()` returns a wrong value (medium, probe) (**fixed**)

**Status:** fixed in 55f1bf98; GitHub issue #193, together with #30. `isatty()`
returns 0 for any invalid descriptor. The new tests fail with the previous
sources.

For an invalid descriptor, `__posix_isatty()` returns 1 for any value up to 2,
**including the negative ones**, and -1 for the larger values
(`src/posix-io/c-syscalls-posix.cpp:235`). POSIX returns only 1 or 0, so a
program that tests for a non-zero value takes every invalid descriptor for a
terminal.

### #32 `lseek()` is refused for block devices (low, read) (**fixed**)

**Status:** fixed in 54f62252; GitHub issue #189. `lseek()` accepts the block
devices, with `SEEK_END`, and returns `EOVERFLOW` if the offset does not fit.
The new tests fail with the previous sources. The C function is tested only
natively.

The classes implement it, but the C function returns `ESPIPE` for anything that
is not a file. POSIX defines it for block devices. Also, `SEEK_END`, for which
the size of the device is known, is not supported.

Analysis before fixing: there are two more defects. `SEEK_CUR` did not check the
overflow of the sum, for which POSIX requires `EOVERFLOW`; with newlib, `off_t`
has only 32 bits, so this is also needed for `SEEK_END` with devices of 2 GB or
more. `BLKGETSIZE64` multiplied the number of blocks and the size of a block in
32 bits, so a device of 8 GB had the size 0. The correction computes both in 64
bits. NuttX has the same behaviour for `SEEK_END`, without the check of the
overflow. `SEEK_HOLE` and `SEEK_DATA`, added in Issue 8, are not supported.

### #33 `rename()` across file systems (medium, read) (**fixed**)

**Status:** fixed in 34bcb36b; GitHub issue #188. `rename()` returns `EXDEV` if
the file systems are different. The new tests fail with the previous sources. In
one of them, `rename ("/ram/a", "/b")` read outside the string, and renamed the
file to the text found there.

Only the first path is used to find the file system. The second path is
shortened by the same length, without a check, so a rename between two mounted
file systems uses a wrong name in the first one, and, if the second path is
shorter than the mount point, reads outside the string
(`src/posix-io/file-system.cpp:780`). POSIX requires `EXDEV`.

### #34 `utime()` rejects a null pointer (low, read) (**fixed**)

**Status:** fixed in 54f62252; GitHub issue #189. `utime()` uses the current
time if the pointer is null. The new tests fail with the previous sources. The
same check was also in the function `posix::utime()`.

A null `times` means the current time. `file_system::utime()` has the code for
it, but it is unreachable, since the function returns `EFAULT` before it. The
function itself was removed from Issue 8; its replacement is `utimensat()`, or
`futimens()`.

### #35 `umount()` partially unmounts on error (medium, read) (**fixed**)

**Status:** fixed in 34bcb36b; GitHub issue #188. The new tests fail with the
previous sources. The file system remains mounted if the function fails for any
reason; during the call, it cannot be used via its path.

`file_system::umount()` removes the file system from the list before it checks
for errors, so after `EBUSY` it is no longer in a consistent state
(`src/posix-io/file-system.cpp:719`). POSIX does not define this function, but
the defect was found during the review.

### #46 `writev()` does not check the sum of the lengths (low, read) (**fixed**)

**Status:** fixed in 41ddedd2; GitHub issue #187. `writev()` returns `EINVAL`,
without writing anything, if the sum overflows. The new test fails with the
previous sources.

Found while #26 was corrected. POSIX requires `EINVAL`, with no data
transferred, if the sum of the lengths would overflow an `ssize_t`. The function
does not check it.

### #47 `io::write()` reports a wrong value to the instrumentation (low, read) (**fixed**)

**Status:** fixed in 41ddedd2; GitHub issue #187. `io::write()` reports the
returned value. There is no test, since the tests do not replace the
instrumentation.

Found while #26 was corrected; it is not related to POSIX. `io::write()` calls
`instrumentation::posix::io::write_retval()` with 0, not with the returned value
(`src/posix-io/io.cpp`), so the trace tools show 0 bytes for each write.

### #48 Files and sockets are not released (medium, read) (**partly fixed**) (**documented**)

**Status:** fixed for the files in 34bcb36b; GitHub issue #188; the new test
fails with the previous sources. `open()` returns a null pointer when no
descriptor is free, and the file is deallocated later, as after `close()`. For
the sockets (63fa2722), the documentation of `net_stack::add_deferred_socket()`
says that a stack implementation must call it when a socket is closed. No code
was changed: the global `socket()` always returns `EAFNOSUPPORT`, and no
concrete stack exists, so a correction could not be tested, and nobody could use
it.

Found while #29 was corrected. When no file descriptor is free,
`file_system::vopen()` (`src/posix-io/file-system.cpp:847`) ignores the error,
and returns a file which is already closed; with the C function, the object is
also lost, since it is not added to the list of deferred objects. Nothing adds
the closed sockets to their list (`net_stack::add_deferred_socket()` is never
called), so each socket is lost when it is closed, unless the implementation
adds it.

### #49 The network interfaces are not finished (low, read) (**documented**)

**Status:** documented in 63fa2722, with no code change. The documentation of
`net_interface` says that it is a placeholder for the future network layer, that
its constructor and destructor are not defined, and that the network classes are
not usable yet.

Found while #29 was corrected. `net_interface_impl` is only declared, and the
constructor of `net_interface` is not defined, so a program cannot create a
network stack. This confirms that nobody uses the network classes yet.

### #50 Wrong file system for some paths (medium, probe) (**fixed**)

**Status:** fixed in 34bcb36b; GitHub issue #188, together with #33, which needs
a correct lookup. The longest mount point which ends at a separator is used. The
new tests fail with the previous sources.

Found while #33 was corrected. `file_system::identify_mounted()` compared only
the first characters, so `/ramdisk/a` was searched in the file system mounted at
`/ram`, as `mdisk/a`. With nested mount points, the first mounted was used, not
the longest, and the path of the mount point itself, without a separator, became
its last letter. RT-Thread has the same checks as the correction. Also, the
public function `file_system::mounted_path()` was declared, but not defined.

### #51 `read()` and `write()` at the end of a block device (low, probe) (**fixed**)

**Status:** fixed in efb9ad0c; GitHub issue #190. `read()` returns the available
bytes, or 0, and `write()` writes as many bytes as possible, or returns
`ENOSPC`. The new tests fail with the previous sources. `read_block()` and
`write_block()` had the same overflow, and accessed the memory before the buffer
of the simulated device; they still return `EINVAL` if any block is outside the
device.

Found while #32 was corrected. `block_device_impl::do_read()` and `do_write()`
return `EINVAL` if any of the blocks is beyond the end of the device. POSIX
requires `read()` to return the available bytes, or 0 at the end, and `write()`
to write as many bytes as possible, or to fail with `ENOSPC`. The sum that
checks the end may also overflow. A program that reads a device until `read()`
returns 0 receives an error instead.

### #52 `lseek()` in the FatFs files supports only `SEEK_SET` (medium, read) (**planned**)

**Status:** planned, not yet fixed. The correction is in the `chan-fatfs`
package; it is tracked by issue #6 of `xpack-3rd-party/chan-fatfs-xpack`, which
has a comment with the details.

Found while #32 was corrected; the code is in the `chan-fatfs` package, not in
the RTOS. `chan_fatfs_file_impl::do_lseek()` returns `EINVAL` for `SEEK_CUR` and
`SEEK_END`. FatFs knows both the position and the size of the file, so the two
are easy to add.

### #53 A thread killed in `join()` is still known to its target (high, probe) (**fixed**)

**Status:** fixed in 72b95636; GitHub issue #194, as suggested below. The target
is registered in a node on the stack of the joining thread, and `kill()` clears
it. The new test fails with the previous sources.

Found while the design for #7 was prepared; it is not related to POSIX. `join()`
stores a pointer to the calling thread in `joiner_` of the target. If the
calling thread is killed while it waits, the pointer is not cleared. When the
target ends, `internal_ready_joiner_()` uses the object of the killed thread,
which may no longer exist. In the probe, another thread was created at the same
address, and waited in `suspend()`; the end of the target resumed it. If the
memory is used for something else, it may be corrupted.

Suggested correction: `join()` registers the target in a node on its stack, as
the other waits do (`waiting_node_`), and `kill()` clears `joiner_` of that
target. The size of the threads does not change.

## Findings: names, headers, and documentation

### #36 `kill()` is not related to `pthread_kill()` (low, read) (**documented**)

**Status:** documented in 4823d700. The comments of `thread::kill()` now say
that it is an extension, with no POSIX equivalent, and describe the difference
from `pthread_kill()` and `pthread_cancel()`.

The comments of `thread::kill()` say that it is inspired by `pthread_kill()`.
That function sends a signal to a thread, and does not end only that thread.
`thread::kill()` ends it immediately, without C++ destructors, and has no
equivalent in POSIX. Correct the comments.

### #37 The default mutex protocol is `inherit` (low, read) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
default protocol of µOS++ remains `inherit`, which is safer; the layer sets the
protocol explicitly, in `pthread_mutex_init()`, and in the static initialisers.

POSIX requires `PTHREAD_PRIO_NONE`. The µOS++ default is safer, and should
remain; the layer must set the protocol explicitly. The default type and the
default robustness match.

### #38 Attributes without an equivalent (low, read) (**layer**)

**Status:** closed as a matter for the layer, with no change in the core. The
layer keeps the detach state, the scheduling policy and its inheritance, the
scope, and the guard size in its own structure.

The thread attributes have no detach state, scheduling policy, inheritance of
the scheduling parameters, scope, or guard size. The layer can keep most of them
in its own structure; the scheduling policy depends on #10. None of the objects
can be shared between processes, which is expected.

### #39 Functions to be added by the layer (**layer**)

**Status:** this is a list of the work of the layer, with no action for the
core; the only items that touch the core are the static initialisers (the
constructors are not `constexpr`) and the use of the interrupted flag by the
cancellation (see "Cancellation").

Threads: `pthread_once()`, the thread-specific data (`pthread_key_create()` and
the related functions), the cleanup handlers, the cancellation state and type,
`pthread_getcpuclockid()`, the read-write locks, the barriers, the spin locks,
and the C11 `thrd_*()`, `mtx_*()`, `cnd_*()`, and `tss_*()` functions, which
Issue 8 includes.

Semaphores and queues: the named objects (`sem_open()`, `mq_open()`, and so on),
and `mq_notify()`. The named objects are deferred, on 2026-12-23: they need a
registry of names, which has no use in a single program, since the pointer of
an object does the same, and `sem_init()` provides the semaphores. POSIX has no
unnamed message queue, so none of the `mq_*` functions is provided; the message
queues are an extra, not required by PSE51. The compatibility with the programs
that use `mq_*` is therefore lost until the registry is added, which does not
change any released function.

The signals are not planned either (2026-12-23). Zephyr provides only the signal
sets and the mask and returns `ENOSYS` for the rest; NuttX and RTEMS deliver the
handlers with a function of each port or a hook of the scheduler, which µOS++
does not have. The comparison is in `posix-layer-plan.md`.

Clocks and timers: the `timespec` functions, the CPU-time clocks, and
`timer_gettime()` and `timer_getoverrun()`.

Signals: there is no support. Many functions of POSIX refer to them, so the
layer must define a subset, at least for `pthread_kill()`, `sigwait()`, and the
timer notifications.

I/O: `readv()`, `pread()`, `pwrite()`, `fdatasync()`, `dup()`, `dup2()`,
`dup3()`, `pipe()`, `poll()`, `pselect()`, `access()`, the `*at()` functions,
and `O_NONBLOCK`; `select()`, `times()`, `getcwd()`, `chdir()`, `link()`,
`symlink()`, and `readlink()` exist, but return `ENOSYS`.

The static initialisers (`PTHREAD_MUTEX_INITIALIZER`,
`PTHREAD_COND_INITIALIZER`) need attention: the µOS++ constructors are not
`constexpr`, so the layer must construct the object at its first use, or the
constructors must be changed.

The complete standard is not a reasonable target for small devices. A selection,
such as the minimal real-time profile PSE51 of IEEE Std 1003.13, should be
considered; this standard was not consulted here.

### #40 The headers are incomplete (medium, read) (**partly fixed**) (**documented**)

**Status:** only the declaration of `ioctl()` in `embed.h` is corrected, in
f3f1a1a4; GitHub issue #205. It now has an `int` request, as `stropts.h` and the
implementation. A program that included both headers got a conflicting
declaration with the old one, which a probe with the Arm GCC showed. The missing
constants and declarations of the other headers are not added, since the sockets
(#48 and #49) are not finished; they will be added together with the network
layer.

The headers in `include/cmsis-plus/posix`, for the toolchains without them, lack
definitions that are necessary to use the functions:

| Header         | Missing                                                                                                                                                      |
| -------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| `sys/socket.h` | all the constants (`AF_*`, `SOCK_*`, `SOL_SOCKET`, `SO_*`, `MSG_*`, `SHUT_*`), and `struct msghdr`, `cmsghdr`, `linger`, and `sockaddr_storage`; `accept4()` |
| `termios.h`    | `cfgetispeed()`, `cfgetospeed()`, `cfsetispeed()`, `cfsetospeed()`, `tcflow()`, `tcgetsid()`, `tcgetwinsize()`, and `tcsetwinsize()`                         |
| `dirent.h`     | `fdopendir()`, `dirfd()`, `scandir()`, `alphasort()`, `seekdir()`, `telldir()`, and the new `posix_getdents()`                                               |
| `sys/uio.h`    | `readv()`                                                                                                                                                    |

`embed.h` declares `ioctl()` with an `unsigned long` request, but `stropts.h`
and the implementation use `int`.

### #41 The references point to the 2013 edition (low, read) (**documented**)

**Status:** documented in 4823d700. The 235 links to the functions and headers,
in 20 files, point to Issue 8 (POSIX.1-2024); each was checked to exist, with
one exception. The comments of `ioctl()`, `gettimeofday()`, and `utime()`, which
are no longer in the standard, have a note, and the link of `utime()` remains to
the 2013 edition. `readdir_r()` has a page in Issue 8, and is left as it is.

The comments in 20 files link to `pubs.opengroup.org/onlinepubs/9699919799`.
Issue 8 is at `9799919799`. These functions, which µOS++ provides, are no longer
in the standard: `ioctl()` with `<stropts.h>`, `utime()` with `<utime.h>`, and
`gettimeofday()`. `readdir_r()` is marked as obsolescent. They can remain, for
compatibility with existing programs, with a note in the comments.

## Cancellation

A prototype of the layer was written as a separate program, for the deferred
type, on one core:

- each cancellation point of the layer increments a counter in the thread before
  the µOS++ function, and decrements it after;
- `pthread_cancel()` marks the request as pending, and calls `interrupt()` only
  if the target is inside a cancellation point, with cancellation enabled;
- at the beginning and at the end of each cancellation point, a pending request
  clears the interrupted flag, calls the cleanup handlers, and ends the thread
  with `this_thread::exit (PTHREAD_CANCELED)`;
- `pthread_mutex_lock()` is not a cancellation point, as POSIX requires, and the
  counter prevents its interruption.

With the present core, 15 of the 21 test cases passed. The other 6 failed
because of #6 (4 cases) and of `join()` (#7, 2 cases). With small corrections of
these two, in a copy of the sources, all the 21 passed. In that copy, the public
`wait()` and `join()` returned `EINTR`; the internal variants now suggested in
#6 and #7 have the same logic, but were not tried. The asynchronous type and
several cores were not tried.

The interrupted flag is then used by both the layer and the application, so a
program that uses the layer must not call `interrupt()` for threads that may be
cancelled.

### The implementation in the layer

The layer implements the deferred type, as in the prototype, with a counter of
the cancellation points in the record of each thread. The cancellation points
are the blocking functions of the layer: `sem_wait()`, `sem_timedwait()`,
`sem_clockwait()`, `pthread_cond_wait()`, `pthread_cond_timedwait()`,
`pthread_cond_clockwait()`, `pthread_join()`, `nanosleep()`,
`clock_nanosleep()`, and `pthread_testcancel()`. The mutexes, the read-write
locks, the barriers, and the spin locks are not cancellation points. A thread
that acts on a request disables the cancellation, clears the interrupted flag,
and calls `pthread_exit (PTHREAD_CANCELED)`, which runs the cleanup handlers in
the reverse order, then the destructors of the keys.

Two points concern the core:

- `pthread_join()` needs a join that can be interrupted. The core `join()` is
  not, so `thread::join_interruptible()` was added; it returns `EINTR` if the
  interrupted flag is set before or during the wait, and does not clear it.
  `join()` is unchanged;
- `condition_variable::wait()` returned early only if the interrupted flag was
  set while the thread waited, so a request that arrived between the check of
  the layer and the suspension of the thread was lost until the next
  cancellation point. The core now checks the flag, inside the critical section
  that links the thread, and returns as for a spurious wakeup, with the mutex
  locked (a behaviour change, in `CHANGELOG.md`).

### The asynchronous type is not supported

`pthread_setcanceltype (PTHREAD_CANCEL_ASYNCHRONOUS)` returns `ENOTSUP`. NuttX,
Zephyr, and RTEMS implement the type by terminating the target from the thread
that calls `pthread_cancel()`, or by changing the state of the target in the
scheduler. That is safe only if the target runs nothing but functions that are
async-cancel-safe, and in the layer the target may be inside the allocator, with
the scheduler locked, or inside a semaphore or a mutex, which would remain
locked or inconsistent. In NuttX and Zephyr, the cleanup handlers also run in
the context of the caller, not of the target, so a handler cannot rely on the
stack, the thread-specific data, or the held mutexes of the target. POSIX
itself lists few async-cancel-safe functions. The programs that use the type
are rare, and the type is optional in PSE51. The decision is to ignore it until
there is a need.

## Breaking changes

### Classification

The skills of the project define what is breaking: a change of the public API,
of the behaviour that the documentation describes, or of the observable
behaviour, such as the returned codes and the wake-up order. The changes
suggested by this review are in three classes:

- **breaking**: a program that respects the documentation may no longer compile,
  or may have a different result. To be listed in the README ("Change log -
  incompatible changes"), and in `CHANGELOG.md`;
- **correction**: the function will do what its documentation already describes;
  only the programs that rely on the defect are affected. To be listed in
  `CHANGELOG.md`, as "Behaviour change";
- **compatible**: additions, or errors replaced by a correct result.

The corrections #1, #3, #4, and #11 also change wake-up orders or priorities,
so, in a strict reading of the definition, they are breaking too. Since the
comments describe the new behaviour, the second class is proposed, as was done
for #71, #167, and #168.

The project rules also require that the previous behaviour is preserved, as
deprecated, or that the reason why this is not possible is given.

### The four breaking changes

| Finding  | Change                                                      | How a program is affected           | Detected by  |
| -------- | ----------------------------------------------------------- | ----------------------------------- | ------------ |
| #7       | `thread::cancel()` is removed                               | it no longer compiles               | the compiler |
| #10      | the running thread is not replaced by one of equal priority | a different order of execution      | nothing      |
| #27      | `errno` is not cleared by successful calls                  | tests of `errno` after a success    | nothing      |
| #30, #31 | standard values of `errno`, and of `isatty()`               | comparisons with the present values | nothing      |

#### Removing `thread::cancel()` (#7)

- **Why:** it reports success, but does nothing. A program that relies on it has
  an error which it cannot detect. A correct function, according to POSIX,
  cannot be written in the core only.
- **Why not keep it:** there is no useful behaviour to preserve. If a transition
  period is preferred, it can be marked `[[deprecated]]` in 8.0.0, with a
  message, and removed in 9.0.0; the programs then compile, with a warning, but
  remain wrong.
- **Who is affected:** the C++ programs that call it. The C API does not have
  it.
- **Release note:** "`thread::cancel()` was removed; it did nothing, but
  returned `result::ok`. To stop a thread, ask it to end with a flag, or with
  `interrupt()`, and then call `join()`; `kill()` destroys it immediately,
  without calling the C++ destructors."

#### The order of the threads with the same priority (#10)

- **Why:** POSIX requires, for both `SCHED_FIFO` and `SCHED_RR`, that a
  preempted thread continues before the others of its priority, and that waking
  up a thread of equal priority does not stop the running one. A layer cannot
  correct the order used by the scheduler. The number of context switches is
  also reduced.
- **Why not keep it:** both orders can exist only as a configuration option,
  which doubles the cases to be tested. It should be added only if a user needs
  it.
- **Who is affected:** programs with several threads of the same priority, which
  is the default. The round-robin scheduling described in the manual remains, at
  each tick, but a thread that was resumed at once by a `post()` or a `send()`
  may now wait until the next tick, or until the caller waits. In the
  **cooperative mode** there is no such tick, so a thread that never waits and
  never calls `yield()`, and relies on `post()` to give way to the others, will
  block them.
- **Release note:** "Waking up a thread no longer switches to it if it has the
  same priority as the running thread; the running thread continues until it
  waits, calls `yield()`, or its time slice expires. A preempted thread is
  resumed before the other threads with its priority. If a thread must give way
  after `post()`, call `this_thread::yield()`, or use different priorities."
- **Is it necessary?** Only if the layer will offer `SCHED_FIFO` and `SCHED_RR`.
  With only `SCHED_OTHER`, whose rules are defined by the implementation, the
  present order is acceptable. This is the change with the largest effect, so it
  needed an explicit decision; it was accepted, with both parts.

#### `errno` after a successful call (#27)

- **Why:** POSIX states that no function shall set `errno` to zero. Programs may
  call several functions, and look at `errno` at the end; a successful
  `write()`, possibly hidden in `printf()`, must not delete the cause of the
  previous failure.
- **Why not keep it:** the two behaviours exclude each other.
- **Who is affected:** programs that test `errno`, and not the result, to find
  whether a call failed. A correct program, with one exception, is not affected:
  the end of a folder and an error of `readdir()` are distinguished only by
  `errno`, which the caller must now clear before the call.
- **Release note:** "The POSIX I/O functions no longer set `errno` to zero. Test
  the returned value first; `errno` is valid only after a failure. Before
  calling `readdir()`, set `errno` to zero, if the end of the folder must be
  distinguished from an error."

#### Standard error codes in the POSIX I/O functions (#30, #31)

- **Why:** these functions have the names of the POSIX ones, and are called by
  portable code, and by the C library, which test for the standard values; for
  example, `ENOENT` to create a missing file. `isatty()` returns a non-zero
  value, so "true", for invalid descriptors.
- **Why not keep it:** a call has only one `errno`.
- **Who is affected:** programs that compare with the present values: `EBADF`
  from `open()`, `opendir()`, and `socket()`, `ENFILE` from `open()`, `ESPIPE`
  from the `tc*()` functions, and -1 from `isatty()`. The other values do not
  change. The errors returned by the file systems are not affected.
- **Release note:** the table in #30, and "`isatty()` returns 0, not -1, for an
  invalid descriptor".

### Corrections

| Finding | The function will                                           | Affected programs                                                                                                |
| ------- | ----------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------- |
| #1      | return `EOWNERDEAD`, with the mutex owned                   | those with robust mutexes, if they treat any error as "not locked"; they must call `consistent()` and `unlock()` |
| #1      | release a recursive mutex of a killed thread completely     | none known                                                                                                       |
| #3      | give the token to the waiting thread                        | those in which the caller of `post()` takes the token back at once                                               |
| #4, #11 | use the present priorities of all the waiters               | only the order and the time of execution                                                                         |
| #6      | return from `wait()` with the mutex owned                   | those that compare the result with `EINTR`, which is documented as impossible                                    |
| #12     | succeed, instead of `ETIMEDOUT`, if the object is available | none known                                                                                                       |
| #26     | return the number of bytes written before an error          | those that use `writev()` with devices that write partially                                                      |
| #33     | return `EXDEV` for `rename()` between file systems          | none; it used a wrong path                                                                                       |
| #35     | leave the file system mounted when `umount()` fails         | none known                                                                                                       |

#1 does not change the stalled mutexes (#8): those of a killed thread remain
unlocked automatically, although POSIX keeps them locked, since programs may
rely on it.

#3 is optional. It matches the documentation, but it affects the performance of
the programs with many `post()` calls, so it should be measured first.

### Breaking changes that can be avoided

These would also be breaking, but the layer can obtain the same result, so they
are **not** recommended:

| Finding | The change not recommended                                             | How the layer does it                                      |
| ------- | ---------------------------------------------------------------------- | ---------------------------------------------------------- |
| #2      | a larger queue storage, with the lengths; refusing the smaller buffers | the length in front of the message; a test of `msg_size()` |
| #5      | `lock()` never returns `EINTR`                                         | an internal variant of `lock()`                            |
| #7      | `join()` is ended by `interrupt()`                                     | an internal variant of `join()`                            |
| #13     | `EBUSY` from `try_lock()`                                              | from `owner()` and `type()`                                |
| #14     | no `ENOTRECOVERABLE` from `unlock()`                                   | translates the code                                        |
| #15     | `EINVAL` from `prio_ceiling()`                                         | from `protocol()`                                          |
| #20     | `EOVERFLOW` from `post()`                                              | translates the code                                        |
| #21     | longer sleeps                                                          | adds one tick                                              |
| #23     | zero from the completed sleeps                                         | translates the code                                        |
| #24     | zero from `stop()` for a stopped timer                                 | ignores the error                                          |

### A change to prepare now

#28, a separate descriptor for each `open()` of a device, is too large for
8.0.0, but it would be breaking later, for the programs that expect the same
descriptor, and for the device drivers. The documentation of 8.0.0 should state
that the descriptor may be different at each `open()`, and that each one must be
closed, so that the change can be made in a minor version.

### Compatible changes

The remaining findings need additions (#9, #16 to #19, #22, #24, #39, #40),
corrections of functions which cannot be used at present (#25, #29), accept
calls which were refused (#2, #8, #32, #34), or change only the comments (#36,
#37, #38, #41).

### Suggested order

1. The corrections #1, #4, #6, #11, #12, and #42 to #45, and the I/O ones (#25,
   #26, #29, #32 to #35).
2. The breaking changes #7, #27, #30, and #31, which are small.
3. #10, and #3, after a measurement.

All the breaking changes must be in 8.0.0; otherwise they must wait for 9.0.0.

## What was not checked

- Except for #25, which was only compiled, for Cortex-M3, the probes ran with
  the native port, not on Cortex-M, nor on GNU/Linux; the findings of the core
  do not depend on the port, with the exception of the measured times in #21.
- The I/O functions were probed with one simulated character device. The file
  systems, the sockets, and the `tty` class were only read.
- The newlib functions outside this repository (`stdio`, `time()`, signals), and
  the FatFs adapter, were not reviewed.
- The ISO C++ classes (`os::estd`) and the CMSIS RTOS API follow other
  standards, and were not reviewed.
- The asynchronous cancellation, several cores, and the delegation of the
  objects to the port (`OS_USE_RTOS_PORT_*`).
- One unexplained failure of the `deadlock` priority test of the `unit` test
  (the priorities of `th-pi-d1` and `th-pi-d2` were 128, expected 160) was seen
  once, on `qemu-cortex-m55-cmake-gcc-debug`, in the first run after a build,
  with the POSIX layer of phases 3 and 4; it did not repeat in 156 later runs
  (150 in a loop and 6 separate ones), and the earlier 150-run loops, before
  the test fixes, had shown only other timing-sensitive tests. It was not
  reproduced, so its cause (the test, or the propagation of the priority
  inheritance, #4) is not known.
