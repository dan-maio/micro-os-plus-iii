# POSIX PSE51 compatibility review 2

Date: 2026-12-23 23:34, on branch `development-8.1-posix`, commit `65ab7639`.

## Scope

The POSIX layer (`include/cmsis-plus/posix-layer`, `src/posix-layer`), the core
C++ code below it, the POSIX I/O functions that the profile requires, and the
two ports:

- `micro-os-plus-iii-architecture-cortexm`, branch `xpack-development`, commit
  `2f0ba7d`;
- `micro-os-plus-iii-architecture-synthetic-posix`, branch `xpack-development`,
  commit `2a390e4`.

The names required by the profile are those of
[pse51-requirements.md](pse51-requirements.md) (282 names, from the draft
P1003.13/D2.1). The behaviour was compared with IEEE Std 1003.1-2024 (the pages
of The Open Group), called "the standard" below. The barriers, the read-write
locks, and the spin locks are not required by the profile, but the layer
provides them, so they were reviewed too.

## Method

- The comments were stripped from the three repositories, and the code was read
  from the definitions of the layer, down to the core and to the ports. The line
  numbers are those of the original files.
- Each function of the layer was compared with the description, the return
  value, and the errors of its page in the standard.
- The suspected defects were checked with probe programs, linked with the
  objects of the existing test builds, natively
  (`synthetic-posix-cmake-clang-debug` and `-release`) and on QEMU
  (`qemu-cortex-m7f-cmake-gcc-debug` and `-release`). No physical board was
  used, and the test suites were not run.
- The available symbols were read from the objects of the QEMU build, and from
  the newlib of `arm-none-eabi-gcc` 15.2.1. The functions that newlib provides
  were checked only for presence, not for behaviour.

Not read in full: the terminal and the block device classes of the POSIX I/O
layer, the file systems, and the C library sources of newlib.

## Independence

The findings were settled without reading the first review, the plan, or the
mapping of the layer. The plan, and a few entries of the mapping, were read
afterwards, to mark the items that are deliberate decisions; those say "decided
in the plan". The first review was not opened.

## Summary

49 items, of which 6 are open, 39 fixed, 2 kept as deviations,
1 deferred, and 1 not applying: 18 defects of the provided
functions (#1 to #17, and #49), 19 other differences from the standard (#18 to
#36), 9 groups of missing functions (#37 to #45), and 3 items on the headers
and the limits (#46 to #48).

The layer covers most of the threads part of the profile, and the usual paths
behave as the standard requires. **It does not conform to PSE51**, and the
signals alone prevent it. More urgent than the missing functions are the defects
in what is already provided, most of them in the cancellation and in the timers:

- a cancellation request that arrives together with the awaited event leaves the
  thread in a state where the next barrier, read-write lock, or condition wait
  spins forever, with an internal mutex locked (#1);
- `pthread_once()` returns success without the initialisation done, after a
  cancelled one (#2), and different controls can deadlock (#3);
- a cancelled waiter loses the signal of a condition variable (#4);
- a timer deleted in its own callback is used after it is freed (#6), and
  `timer_delete()` can hang the system (#7).

Suggested order of work:

1. #1 to #8, which can hang or corrupt a correct program;
2. #9 to #17, and the differences that are simple to correct: #18 to #23, #25,
   and also #33, #34, and #36;
3. the headers and the limits (#46 to #48), so that a program can test what is
   provided;
4. the cheap missing functions: #38, #41, #42, #43, and #44;
5. the decisions: #24, #26 to #29, #32, #35, #37, #39, #40, and #45.

## Meaning of the tags

- **[internal]**: the correction does not break existing programs. The layer is
  not yet released, so no item is **[breaking]**.
- **[confirmed]**: reproduced with a probe program, or by a compiler or linker
  diagnostic. The items without this tag are derived from reading the code.
- _Required by PSE51_, or _not required_, says whether the function belongs to
  the profile.

## Coverage of the profile

Of the 282 names, 98 are defined by the RTOS, 140 only by newlib, 12 are macros,
and 32 are missing. "Defined" does not mean conformant, see the items.

### Units of functionality

| Unit                    | Names | Missing | Missing names, and remarks                                                                |
| ----------------------- | ----: | ------: | ----------------------------------------------------------------------------------------- |
| `POSIX_C_LANG_JUMP`     |     2 |       0 | newlib                                                                                    |
| `POSIX_C_LANG_SUPPORT`  |   105 |       0 | newlib; `time()`, see #19                                                                 |
| `POSIX_DEVICE_IO`       |    37 |       0 | newlib and the POSIX I/O layer; not cancellation points, see #28                          |
| `POSIX_FILE_LOCKING`    |     7 |       3 | `flockfile`, `ftrylockfile`, `funlockfile` (#38)                                          |
| `POSIX_PRIORITY_RANGES` |     3 |       0 | `SCHED_OTHER` is rejected, see #25                                                        |
| `POSIX_SIGNALS`         |    16 |       7 | `alarm`, `pause`, `sigaction`, `sigpending`, `sigprocmask`, `sigsuspend`, `sigwait` (#37) |
| `POSIX_SINGLE_PROCESS`  |     6 |       2 | `confstr`, `uname` (#43)                                                                  |
| `POSIX_THREADS_BASE`    |    41 |       2 | `pthread_kill`, `pthread_sigmask` (#37)                                                   |
| `XSI_THREAD_MUTEX_EXT`  |     2 |       0 |                                                                                           |
| `XSI_THREADS_EXT`       |     6 |       0 | the guard size is always zero, see #35                                                    |

### Options

| Option                              | Functions missing                                        | State                                                            |
| ----------------------------------- | -------------------------------------------------------- | ---------------------------------------------------------------- |
| `_POSIX_CLOCK_SELECTION`            |                                                          | provided; see #18                                                |
| `_POSIX_FSYNC`                      |                                                          | provided; see #28                                                |
| `_POSIX_MEMLOCK`                    | `mlockall`, `munlockall`                                 | missing (#41)                                                    |
| `_POSIX_MEMLOCK_RANGE`              | `mlock`, `munlock`                                       | missing (#41)                                                    |
| `_POSIX_MONOTONIC_CLOCK`            |                                                          | provided                                                         |
| `_POSIX_NO_TRUNC`                   |                                                          | macro not defined (#46); not checked                             |
| `_POSIX_REALTIME_SIGNALS`           | `sigqueue`, `sigtimedwait`, `sigwaitinfo`                | missing (#37)                                                    |
| `_POSIX_SEMAPHORES`                 | `sem_close`, `sem_open`, `sem_unlink`                    | unnamed semaphores only (#39)                                    |
| `_POSIX_SHARED_MEMORY_OBJECTS`      | `mmap`, `munmap`, `shm_open`, `shm_unlink`               | missing (#40)                                                    |
| `_POSIX_SYNCHRONIZED_IO`            | `fdatasync`                                              | missing (#42)                                                    |
| `_POSIX_THREAD_ATTR_STACKADDR`      | `pthread_attr_getstackaddr`, `pthread_attr_setstackaddr` | not in the 2024 edition; `pthread_attr_setstack()` replaces them |
| `_POSIX_THREAD_ATTR_STACKSIZE`      |                                                          | provided; see #11                                                |
| `_POSIX_THREAD_CPUTIME`             | `pthread_getcpuclockid`                                  | missing (#44)                                                    |
| `_POSIX_THREAD_PRIO_INHERIT`        |                                                          | provided                                                         |
| `_POSIX_THREAD_PRIO_PROTECT`        |                                                          | provided                                                         |
| `_POSIX_THREAD_PRIORITY_SCHEDULING` |                                                          | provided; see #23 to #25                                         |
| `_POSIX_THREAD_SPORADIC_SERVER`     | no function; `SCHED_SPORADIC`                            | missing (#45)                                                    |
| `_POSIX_TIMEOUTS`                   |                                                          | provided; see #18                                                |
| `_POSIX_TIMERS`                     |                                                          | provided; see #6 to #9, and #32 to #34                           |

## Defects of the provided functions

### Cancellation and `pthread_once()`

- **#1 — A cancellation request that arrives with the event leaves the core
  interrupt flag set.** **[internal]** **[confirmed]** (fixed)
  `src/posix-layer/pthread-thread.cpp` lines 313 to 336 and 879 to 890;
  `src/rtos/os-condvar.cpp` lines 558 to 581 and 849 to 869. Required by PSE51.
  `pthread_cancel()` calls `interrupt(true)` on a thread that is in a
  cancellation point. If the awaited event has already occurred, the wait
  returns success, `cancellation_leave(false)` does not act, and nobody clears
  the flag of the core. The request may remain pending, the standard allows it,
  but the flag breaks the next waits, which are not cancellation points, or run
  with the cancellation disabled:
  - `condition_variable::wait()` returns `ok` at once, **without releasing the
    mutex**, so `pthread_barrier_wait()` (`src/posix-layer/pthread-sync.cpp`
    lines 472 to 475) and the read-write locks (lines 171 to 213) spin forever
    with the internal mutex locked. In the probe, `sem_post()` followed by
    `pthread_cancel()` was enough: the thread hung in the barrier, natively and
    on QEMU;
  - `pthread_cond_wait()` returned 100000 times in a row without a signal, with
    the mutex locked all the time;
  - `nanosleep()` failed with `EINTR`, although there are no signals.

  Clear the flag in `cancellation_leave()` when the request is not acted upon.
  This is not enough by itself: `pthread_cancel()` tests `cancel_depth` in one
  critical section and calls `interrupt()` after it, so the target can leave the
  cancellation point in between; do both under the same scheduler critical
  section. In addition, the internal waits of the barriers and of the read-write
  locks must not depend on the flag: their mutexes are also created with the
  default attributes, so `o->mutex.lock()` can return `EINTR`, and the result is
  ignored (lines 170, 461, and 818).

  Fixed in `605410aa` (GitHub issue #207): `cancellation_leave()` clears the
  flag set by `pthread_cancel()` when it does not act; `pthread_cancel()` tests
  and interrupts with the scheduler locked, which also keeps the record of the
  target from being released meanwhile; the mutexes of the barriers and of the
  read-write locks are not interruptible, and their waits defer the flag. The
  window between the test and the interruption cannot be forced by a test.

- **#2 — `pthread_once()` reports success after a cancelled initialisation.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp`
  lines 813 to 821. Required by PSE51. If the thread is cancelled, or calls
  `pthread_exit()`, in `init_routine`, the state remains 1, and any later call
  returns 0 without running the routine; for a cancellation, the standard
  requires the effect "as if `pthread_once()` was never called". The thread also
  ends with the global mutex locked, which asserts in the debug builds. Push a
  cleanup handler around the call, which restores the state 0 and unlocks the
  mutex, and do not return 0 while the state is 1, except for a recursive call.

  Fixed in `605410aa` (GitHub issue #207): a cleanup handler restores the state
  0; the waiting callers, or the next one, run the routine.

- **#3 — One mutex serialises all the `pthread_once()` controls.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp`
  lines 799 to 820. Required by PSE51. The mutex is held during `init_routine`,
  for all the controls. An initialisation that waits for a thread which uses
  another control deadlocks; the probe hung. The mutex has no priority protocol,
  so an unrelated slow initialisation also delays the threads of higher
  priority. Hold the mutex only to change the state, and let the other callers
  of the same control wait on a condition variable.

  Fixed in `605410aa` (GitHub issue #207): the mutex protects only the states;
  the callers of a running control wait on a condition variable, and the
  recursive calls are identified by a list of the running ones.

- **#4 — A cancelled waiter consumes the signal of a condition variable.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-cond.cpp`
  lines 147 to 150 and 372 to 375. Required by PSE51. With two waiters, A and B,
  a signal that selects A, followed by the cancellation of A before it runs, is
  lost: A is cancelled, and B remains blocked. The standard says that the
  cancelled thread "shall not consume any condition signal \[...\] if there are
  other threads blocked on the condition variable". Before acting on the
  request, signal the condition variable once more; the spurious wake-ups are
  allowed.

  Fixed in `605410aa` (GitHub issue #207): a cancelled waiter signals the
  condition variable once more.

- **#5 — `pthread_exit()` does not disable the cancellation.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp` lines 522 to 528,
  and 212 to 214 for the return from the start routine. Required by PSE51. The
  standard requires the thread to set `PTHREAD_CANCEL_DISABLE` before it runs
  the handlers. Here, a pending request is acted upon in the first cleanup
  handler that reaches a cancellation point: the rest of that handler is
  skipped, and the exit value is replaced by `PTHREAD_CANCELED`; the probe
  showed both. Set the state at the beginning of `__posix_pthread_exit()`, and
  before the key destructors in `entry()`.

  Fixed in `605410aa` (GitHub issue #207): the cancellation is disabled in
  `pthread_exit()`, and after the start routine returns.

### Timers

- **#6 — A timer deleted in its own callback is used after it is freed.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/timer.cpp` lines 169
  to 171 and 491 to 497. Required by PSE51. `timer_delete()` frees the record at
  once when it is called by the notifier thread, which then writes
  `r->in_callback = false` into it. The probe found the byte written after the
  free, natively and on QEMU. Mark the record as deleted, and let the notifier
  free it after the callback.

  Fixed in `605410aa` (GitHub issue #207): a timer deleted while its function
  runs is released by the notification thread, after the function returns.
  Verified with the probe which intercepts `delete`; the unit test only checks
  the behaviour.

- **#7 — `timer_delete()` can hang the system.** **[internal]** **[confirmed]**
  (fixed) `src/posix-layer/timer.cpp` lines 491 to 494. Required by PSE51. It
  waits for the end of a running callback in a loop with `yield()`. The notifier
  thread runs at `priority::high` (160), so a caller of a higher priority never
  lets it run, and all the threads of lower priorities stop. With the correction
  of #6, no wait is needed: the notifier frees the record. The standard does not
  require `timer_delete()` to wait.

  Fixed in `605410aa` (GitHub issue #207): `timer_delete()` does not wait.

- **#8 — `pthread_exit()` in a notification function stops all the later
  notifications.** **[internal]** **[confirmed]** (fixed)
  `src/posix-layer/timer.cpp` lines 145 to 172 and 182 to 185. Required by
  PSE51. With `SIGEV_THREAD`, the function runs as the start routine of a
  thread, so it may call `pthread_exit()`. Here this ends the shared notifier
  thread, `notify_thread` still points to it, and no function of any timer is
  called again. The same occurs if the function cancels itself. See also #32.

  Fixed in `605410aa` (GitHub issue #207): the notification thread is a detached
  thread of the layer, and a cleanup handler returns it to its loop, with
  `longjmp()`, so it does not end, and nothing is allocated. Starting a new
  thread instead was tried, and failed for lack of memory on QEMU. The item was
  not exact about the cancellation: a function could not cancel itself,
  `pthread_cancel()` returned `ENOTSUP`; now it can.

- **#9 — The relative timers expire early.** **[internal]** **[confirmed]**
  (fixed) `src/posix-layer/timer.cpp` lines 531 to 537 and 566 to 591. Required
  by PSE51. The interval is rounded up to ticks, but the current tick has
  already partly elapsed, so the first expiration can be up to one tick early;
  the standard says that "timers shall not expire before their scheduled time".
  A timer of 2 ms expired after 1.4 ms on QEMU, and after 0.9 ms natively, and
  23 of the 50 runs on QEMU were early. Add one tick to the first expiration of
  a relative timer, as `sleep_ticks()` does (line 278).

  Fixed in `605410aa` (GitHub issue #207): the first expiration of a relative
  timer is delayed by one tick.

### Threads and synchronisation objects

- **#10 — `pthread_barrier_destroy()` does not detect the threads that are
  leaving.** **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-sync.cpp`
  lines 426 to 435 and 463 to 477. Not required by PSE51. The function returns
  `EBUSY` while threads wait, but the last thread sets `waiting` to zero before
  the released threads have left the wait. A destroy that follows at once, for
  example by the serial thread, frees the mutex and the condition variable that
  they still need; the probe crashed. The standard leaves the behaviour
  undefined while a thread "has not returned from the `pthread_barrier_wait()`
  call", so this is not a conformance error, but it recommends `EBUSY` in this
  case, and the test is already there. Count also the threads that have not yet
  left.

  Fixed in `e4f3060c` (GitHub issue #207): each thread at a barrier is listed
  until it no longer uses it, and `pthread_barrier_destroy()` sleeps until the
  released threads have left, instead of returning `EBUSY`, so that the serial
  thread can destroy the barrier at once, as on Linux. It still returns `EBUSY`
  while threads wait at the barrier. A killed thread is removed from the list.

- **#11 — A user stack of exactly the minimum size is ignored.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-attr.cpp` lines 377 and 430;
  `src/rtos/os-thread.cpp` lines 450 to 473; `cmsis-plus/rtos/os-thread.h` lines
  2922 to 2943. Required by PSE51. The layer accepts `min_size()`, but the core
  uses the attribute only if it is greater, and silently allocates a stack of
  the default size. A thread created with `pthread_attr_setstack()` ran on
  another stack. Use `>=` in the core.

  Fixed in `3748d63d` (GitHub issue #207): the core and `pthread_create()`
  use a stack of the minimum size, and `pthread_attr_setstack()` returns
  `EINVAL` if less than that remains after the address is aligned.

- **#12 — `pthread_create()` does not return `EAGAIN` without memory.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp`
  lines 427 to 445; `src/rtos/os-thread.cpp` line 486;
  `cmsis-plus/rtos/os-thread.h` line 2938. Required by PSE51. The object is
  created with the throwing `new`, which never returns null, so the test in
  line 437 is dead code, and the constructor asserts when the stack cannot be
  allocated. On QEMU, the program aborted in the debug build, and hung in the
  release build. `timer_create()` has the same problem with the timer object
  and with the notifier thread (`src/posix-layer/timer.cpp` lines 199 and 454).
  Allocate the object with `std::nothrow`, and the stack in the layer, before
  the constructor.

  Fixed in `9890c632` (GitHub issue #207). The description above is incomplete:
  on the cross builds, both memory resources have an out-of-memory handler that
  throws `std::bad_alloc`, or aborts, so no allocation returns null, and
  `std::nothrow` alone is not enough. The layer now removes the handler for the
  duration of its own allocations, with the scheduler locked
  (`no_out_of_memory_handler`, in `cmsis-plus/posix-layer/internal.h`). The
  records, the thread and timer objects, and the stacks of `pthread_create()`
  and `timer_create()` are covered, and both return `EAGAIN`. The handlers of
  the application are therefore not called for these allocations.

- **#13 — A nested read lock deadlocks when a writer waits.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-sync.cpp` lines 173 and 174. Not
  required by PSE51. The readers wait if any writer waits. With the thread
  scheduling option, the standard requires the lock to be granted to a thread
  that already holds a read lock: otherwise, the writer waits for the reader,
  and the reader for the writer. In the probe, the second
  `pthread_rwlock_timedrdlock()` ended with `ETIMEDOUT`. This needs a record of
  the threads that hold the lock for reading.

  Fixed in `9ac64003` (GitHub issue #207): each lock records its readers,
  the first one without allocation, and a thread which already holds the lock
  gets it again. `pthread_rwlock_unlock()` returns `EPERM` to a thread which
  holds no read lock, and a further reader without memory gets `EAGAIN`.

- **#14 — The read-write locks ignore the priorities.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-sync.cpp` lines 173 and 174. Not
  required by PSE51. Only the writers "of higher or equal priority" may stop a
  reader. A reader of priority 150 was blocked by a waiting writer of priority
  90, which is a priority inversion. Keep the highest priority of the waiting
  writers, not only their number.

  Fixed in `9ac64003` (GitHub issue #207): the waiting writers are listed,
  with a node on the stack of each one, and only those of higher or equal
  priority stop a reader. The node of a killed writer is removed when the
  thread is destroyed; before, such a writer left the lock closed to the
  readers. A change of the priority of a waiting writer does not wake the
  readers until the next release of the lock.

- **#15 — A new thread can inherit the record of an older one.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp` lines 613 to 642.
  Required by PSE51. The records of the threads not created with
  `pthread_create()` are never freed, and are found by the address of the thread
  object. A second native thread at the same address, which is the normal case
  for static objects and for a pool, had the same identifier, the
  thread-specific data, and the cancellation state of the first. The destructors
  of the keys are not called either. The core needs a hook at the end of a
  thread, or a pointer in the thread object, which would also remove the linear
  search under the scheduler lock, done now by each `pthread_self()`,
  `pthread_getspecific()`, and cancellation point. In the same function,
  `pthread_self()` returns 0 without memory, but the standard does not allow it
  to fail.

  Fixed in `bad16888` (GitHub issue #207): the core calls two weak functions
  when a thread ends and when it is destroyed, which the layer defines, to call
  the destructors of the keys and to release the record. The identifier of a
  thread not created by the layer is the address of its thread object, so
  `pthread_self()` does not fail. The linear search of the list of records
  remains, since removing it needs a pointer in the thread object.

  A related defect, found during the fix: a thread of the layer which called
  `this_thread::exit()` did not call the destructors of its keys, and its table
  of values was never released. Fixed in `3748d63d` (GitHub issue #207).
  Similarly, the table of a thread of the layer ended with the core `kill()`
  was never released. Fixed in `a4986a57` (GitHub issue #207).

- **#16 — The long durations are truncated.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/timer.cpp` lines 275
  to 281 and 572 to 581. Required by PSE51. The core durations have 32 bits,
  about 49.7 days at 1000 Hz. A timer of 60 days was silently set to 49 days,
  and, from the code, `nanosleep()` and the relative `clock_nanosleep()` return
  0 early, although the suspension "shall not be less than the time specified".
  The time stamps have 64 bits: use `sleep_until()` on the steady clock, or a
  loop, and rearm the timers in the callback.

  Fixed in `306a6f4e` (GitHub issue #207): the sleeps use `sleep_until()`. The
  timers could not be rearmed in the callback, since `timer::start()` cannot be
  called from an interrupt handler; instead, the core timer of a long time is
  periodic, with a period which fits in 32 bits, and its expirations before the
  deadline are ignored. All the deadlines must be among the core expirations,
  so a long interval is rounded up, by a few ticks. The tests move the system
  clock with `update_for_slept_time()`; on the previous code, they failed also
  for the sleep.

- **#17 — A thread joined very early is never released.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp`
  lines 425 to 447 and 591 to 599. Required by PSE51. A thread of higher
  priority can end, and be joined, before its creator has set `r->object`. The
  join returns 0, but the record, the object, and the stack are not released,
  and the identifier remains valid. Set `r->object` before the thread can run,
  for example by creating it under the scheduler lock.

  Fixed in `dec72e6d` (GitHub issue #207): the thread is created, and its
  record completed (and detached, if requested), with the scheduler locked, so
  it runs only afterwards. The join must come from a third thread, since the
  creator is still in `pthread_create()`. A side effect is that the stack of
  the new thread is now initialised with the scheduler locked.

- **#49 — The other functions of the layer do not return `ENOMEM` without
  memory.** **[internal]** (fixed) `src/posix-layer/pthread-sync.cpp` lines
  112, 398, and 598; `src/posix-layer/pthread-key.cpp` line 277. Required by
  PSE51 for `pthread_setspecific()`; the barriers and the read-write locks are
  not required. Found while correcting #12, and due to the same cause: the
  out-of-memory handlers of the cross builds throw, or abort, so `new
  (std::nothrow)` does not return null. It applies to `pthread_barrier_init()`,
  `pthread_rwlock_init()`, the first use of a statically initialised read-write
  lock, and `pthread_setspecific()`; also to the record which `pthread_self()`
  creates for a thread not created by the layer (see #15). Use
  `no_out_of_memory_handler` around these allocations.

  Fixed in `dec72e6d` (GitHub issue #207): the allocations of the layer from
  the application memory go through `try_new()`, which removes the
  out-of-memory handler: the records, the blocks of the thread-specific data,
  the barriers, and the read-write locks. The locking functions of a statically
  initialised read-write lock now return `ENOMEM` without memory, not `EINVAL`;
  the standard lists no error for this case. For a thread not created by the
  layer, `pthread_self()` now returns 0 without memory, instead of throwing,
  and a cleanup handler pushed at that moment is not run by `pthread_exit()`.

## Other differences from the standard

### Clocks

- **#18 — `clock_settime()` does not affect the absolute waits and timers.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/clock.cpp` lines 159 to 175
  and 178 to 222. Required by PSE51. The absolute times of `CLOCK_REALTIME` are
  converted once, to time stamps of the steady clock. After a step of 1000 s, a
  `clock_nanosleep()`, a timer, and a `sem_timedwait()` with deadlines 100 s
  away did not expire; the standard requires them to use the new value, and to
  expire immediately. Keep the waits based on `CLOCK_REALTIME` in a list, and
  recompute them when the clock is set.

  Fixed in `bd909389` (GitHub issue #207): the waits until a time of
  `CLOCK_REALTIME` use an adjustable clock of the layer, which counts ticks
  since the Epoch and is checked at each tick, through the new weak function
  `systick_hook()` of the core, and when the clock is set. `clock_settime()`
  also moves the armed absolute timers.

- **#19 — `time()` and `clock_gettime()` report different times.**
  **[internal]** **[confirmed]** (fixed) `src/posix-io/c-syscalls-posix.cpp` lines 897
  to 903; `src/semihosting/c-syscalls-semihosting.cpp` lines 601 to 619;
  `src/posix-layer/clock.cpp` lines 119 to 126. Required by PSE51. `time()` and
  `gettimeofday()` use the real-time clock of the core, or the host, and ignore
  the offset set by `clock_settime()`. On QEMU, after the clock was set to
  1700000000, `time()` still returned the time of the host. When the layer is
  included, derive both from `CLOCK_REALTIME`.

  Fixed in `bd909389` (GitHub issue #207): with the layer, both
  `gettimeofday()` functions report `CLOCK_REALTIME`, which, until it is set,
  starts from the time of the platform. On a host, `time()` remains that of
  the host C library.

### Mutexes

- **#20 — A mutex that is not robust is released when its owner ends.**
  **[internal]** **[confirmed]** (fixed) `src/rtos/os-mutex.cpp` lines 1099 to 1125;
  `src/rtos/os-thread.cpp` lines 1450 to 1459. Required by PSE51. In the release
  builds, another thread could lock the mutex, without knowing that the data may
  be inconsistent; the debug builds assert. For `PTHREAD_MUTEX_STALLED`, "no
  special actions are taken", so the mutex remains locked.

  Fixed in `789f8b31` (GitHub issue #207): a mutex which is not robust
  remains locked, without an owner, when its owner returns, exits, or is
  killed, and the debug assertion is removed. `reset()` or the destruction end
  this state.

- **#21 — `pthread_mutex_unlock()` hides errors.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-mutex.cpp` lines 447 and 448;
  `src/rtos/os-mutex.cpp` lines 1076 to 1092. Required by PSE51. The core uses
  `ENOTRECOVERABLE` for three cases, and the layer maps all to 0. One is
  correct: the unlock that makes a robust mutex unrecoverable. For an
  unrecoverable robust mutex that the caller does not own, the standard requires
  `EPERM`, and 0 was returned. The unlock of a normal mutex owned by another
  thread also returned 0; the behaviour is undefined, but the core detected the
  error, and it should not be hidden. In the same case, `pthread_cond_wait()`
  returns `ENOTRECOVERABLE`, which is misleading.

  Fixed in `ecbc3f3f` (GitHub issue #207): `mutex::unlock()`
  returns `EPERM` in the two other cases, so `ENOTRECOVERABLE` means only the
  unlock that makes the mutex unrecoverable.

- **#22 — `pthread_mutex_trylock()` returns wrong errors.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-mutex.cpp` lines 265 and 266;
  `src/rtos/os-mutex.cpp` lines 791 and 810 to 817. Required by PSE51. For an
  error-checking mutex locked by the caller, it returned `EDEADLK`; the standard
  requires `EBUSY`, and `EDEADLK` only for the blocking functions. From the
  code, when the count of a recursive mutex overflows, it returns `EBUSY`
  instead of `EAGAIN`, since `EAGAIN` and `EWOULDBLOCK` are equal; this second
  case is a known gap in the plan.

  Fixed in `ecbc3f3f` (GitHub issue #207): the layer returns
  `EBUSY` for `EDEADLK`, and `EAGAIN` for a recursive mutex at its limit, which
  it tells apart by the owner. The second case was worse in the blocking
  functions: the core treated `EAGAIN` as `EWOULDBLOCK`, so
  `pthread_mutex_lock()` waited for its own thread for ever.

### Scheduling

- **#23 — `pthread_setschedparam()` puts a lowered thread at the head of its
  list.** **[internal]** **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp`
  line 702; `src/rtos/os-thread.cpp` lines 869 and 870. Required by PSE51. Only
  `pthread_setschedprio()` puts the thread at the head when the priority is
  lowered; any other change puts it at the tail. Call `yield()` after a change
  of the current thread, or add a parameter to the core function.

  Fixed in `81d408e2` (GitHub issue #207): `pthread_setschedparam()` uses
  the new core function `thread::priority_to_tail()`, which also moves the
  thread when the priority does not change, and yields for the caller.

- **#24 — `SCHED_FIFO` runs as `SCHED_RR`.** **[internal]** **[confirmed]**
  (fixed)
  `src/posix-layer/pthread-attr.cpp` lines 238 to 244;
  `src/posix-layer/pthread-thread.cpp` lines 673 and 696 to 702;
  `src/rtos/os-core.cpp` lines 669 to 686. Required by PSE51; decided in the
  plan. A `SCHED_FIFO` thread was preempted by another one of the same priority,
  and the functions that read the policy return `SCHED_RR` after a successful
  request for `SCHED_FIFO`. The programs that use `SCHED_FIFO` to avoid a mutex
  between threads of the same priority are broken without any diagnostic, so I
  advise reconsidering the decision: a flag in the thread, tested in
  `internal_check_time_slice()`, is enough. Otherwise, returning `ENOTSUP` is
  more honest.

  Fixed in `ee6b86fb` (GitHub issue #207): the new core function
  `thread::time_slicing()` disables the time slices of a thread; the layer
  uses it for `SCHED_FIFO`, and reports the policy as set. This reverses the
  decision of the plan.

- **#25 — `SCHED_OTHER` is rejected.** **[internal]** **[confirmed]** (fixed)
  `src/posix-layer/pthread-attr.cpp` lines 238 to 242;
  `src/posix-layer/pthread-thread.cpp` lines 696 to 700;
  `src/posix-layer/sched.cpp` lines 84 to 88 and 101 to 105. Required by PSE51.
  The standard requires the three policies, and allows `SCHED_OTHER` to be
  identical to `SCHED_RR`. Accept it as such. For an unsupported value of the
  policy, the error of the attribute function is `ENOTSUP`, not `EINVAL`.

  Fixed in `dafc808d` (GitHub issue #207): `SCHED_OTHER` is accepted,
  runs as `SCHED_RR`, and is reported as set, also when inherited. An
  unsupported policy gives `ENOTSUP` in the two setters.

### Threads and cancellation

- **#26 — The initial thread cannot be cancelled.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/pthread-thread.cpp` lines 872 to 875.
  Required by PSE51. `pthread_cancel()` returns `ENOTSUP` for `main()`, and for
  the native threads. The thread has a record, with its handlers and its state,
  and `pthread_exit()` works, so the restriction seems unnecessary, at least for
  the initial thread.

  Fixed in `de066160` (GitHub issue #207): `pthread_cancel()` accepts the
  initial thread; the threads created with the core API still get `ENOTSUP`.

- **#27 — The asynchronous cancellation is not supported.** **[internal]**
  **[confirmed]** `src/posix-layer/pthread-thread.cpp` lines 944 to 947.
  Required by PSE51; decided in the plan. `pthread_setcanceltype()` returns
  `ENOTSUP`. New or pending requests "may be acted upon at any time", so the
  standard allows an implementation that accepts the type, stores it, and acts
  at the cancellation points and in `pthread_setcanceltype()` itself. A loop
  without cancellation points would not be cancelled, which must be documented.

  Kept as a deviation (decided on 2026-12-24): `pthread_setcanceltype()`
  continues to return `ENOTSUP`. Accepting the type, but acting only at the
  cancellation points, would replace a clear error with a thread which is
  never cancelled.

- **#28 — The file functions are not cancellation points.** **[internal]**
  **[confirmed]** (fixed) `src/posix-io/io.cpp`, `src/posix-io/file.cpp`, and
  `src/posix-io/c-syscalls-posix.cpp`, which do not use the cancellation
  functions of the layer. Required by PSE51. `open()`, `close()`, `read()`,
  `write()`, and `fsync()` must be cancellation points. On QEMU, with the
  semihosting functions, all five returned with a request pending. A thread
  blocked in a `read()` of a serial device cannot be cancelled at all, and this
  is the most common use of the cancellation. Add the two calls in the
  `__posix_*()` functions; the drivers must also return `EINTR` when their
  semaphores are interrupted.

  Fixed in `32913db7` (GitHub issue #207): with the layer, the standard
  names of `open()`, `close()`, `read()`, `write()`, `fsync()`, and
  `fdatasync()` are cancellation points; `printf()` and the other functions of
  the C library are not, since a thread cancelled in them would leave the
  stream locked. A blocked `read()` or `write()` of a character device or of a
  socket is interrupted, and the driver must return `EINTR`. The repository has
  no driver which builds: `device-serial-buffered.h` includes a header which
  does not exist, and ignores the interrupted waits.

- **#29 — The process does not exit after the last thread.** **[internal]**
  (deviation)
  **[confirmed]** `src/posix-layer/pthread-thread.cpp` lines 522 to 528;
  `src/rtos/os-idle.cpp` lines 203 to 224. Required by PSE51. When `main()`
  calls `pthread_exit()`, and the other threads end, the standard requires
  `exit(0)`; here the idle thread runs forever. On an embedded target this may
  be preferred, but the tests and the host programs hang. It needs a count of
  the threads created by the application.

  Kept as a deviation (decided on 2026-12-24): the system keeps running,
  as is usual on embedded targets, and as none of NuttX, Zephyr, RTEMS, and
  FreeRTOS+POSIX was found to call `exit(0)`. It is documented in the
  `README.md`.


- **#30 — `exit()` asserts with an armed timer or a sleeping thread.**
  **[internal]** **[confirmed]** (fixed) `src/utils/lists.cpp` line 172;
  `src/rtos/os-clocks.cpp` line 688. Required by PSE51. In the debug builds,
  returning 0 from `main()` ended with status 134 natively, and 1 on QEMU,
  because the destructor of the static `sysclock` asserts that its list is
  empty. The other threads may be alive at `exit()`. A thread blocked on a
  semaphore, without a timeout, is not affected.

  Fixed in `b130a92e` (GitHub issue #207): the destructors of the system
  clocks, `sysclock`, `rtclock`, and `hrclock`, unlink whatever still waits,
  before their lists are destroyed. The other clocks keep the assertion.

- **#31 — The floating-point environment is not inherited.** **[internal]**
  **[confirmed]** (not applying) `src/posix-layer/pthread-thread.cpp` lines 208 to 215.
  Required by PSE51. On QEMU, the rounding mode set by the creator was not that
  of the new thread, as `pthread_create()` requires. Save the environment in the
  record with `fegetenv()`, and restore it in `entry()`; it must be skipped
  where there is no floating-point unit.

  Not applying (decided on 2026-12-24); no change is made.

### Timers, attributes, and semaphores

- **#32 — All the `SIGEV_THREAD` functions run in one thread.** **[internal]**
  **[confirmed]** `src/posix-layer/timer.cpp` lines 139 to 173 and 422 to 432.
  Required by PSE51; decided in the plan. The standard requires each function to
  be executed "in a newly created thread", with the attributes of
  `sigev_notify_attributes`. A function that sleeps for 300 ms delayed the
  function of another timer by the same time. The attributes are ignored without
  an error, so the priority and the stack requested by the application are not
  used. At least, fail for attributes that are not null, and document the limit.

  Partly addressed in `333b1b36` (GitHub issue #207): `timer_create()`
  fails with `ENOTSUP` for attributes which are not null, and the limit is
  documented. The functions still run in one thread.

- **#33 — `timer_create()` with a null event creates a silent timer.**
  **[internal]** **[confirmed]** (fixed) `src/posix-layer/timer.cpp` lines 419 to 437.
  Required by PSE51; decided in the plan. The standard requires a default
  signal. Without signals, the timer never notifies, and the application is not
  told. Fail as for `SIGEV_SIGNAL`.

  Fixed in `81d408e2` (GitHub issue #207): a null event fails with
  `EINVAL`. This reverses the decision of the plan.

- **#34 — `timer_settime()` handles the disarming wrongly.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/timer.cpp` lines 513 to 517 and 559 to 564.
  Required by PSE51. With a zero `it_value`, the new `it_interval` is not
  stored, so `timer_gettime()` returns the old one, and not "the reload value
  last set". An invalid `it_interval` is rejected, but the error is required
  only when `it_value` is not zero.

  Fixed in `edbd5598` (GitHub issue #207): the new interval is stored when
  the timer is disarmed, and an invalid one is rejected only when the timer is
  armed.

- **#35 — A guard size other than zero is an error.** **[internal]**
  **[confirmed]** `src/posix-layer/pthread-attr.cpp` lines 477 to 480. Required
  by PSE51; decided in the plan. The standard requires a guard area of at least
  the requested size. The ports could provide it with the memory protection
  unit, or with the stack limit registers of Armv8-M; the core has only the
  magic words at the ends of the stack. An error is better than an ignored
  request.

- **#36 — `sem_init()` fails for a shared semaphore.** **[internal]**
  **[confirmed]** (fixed) `src/posix-layer/semaphore.cpp` lines 174 to 178. Required by
  PSE51. With `pshared` not zero, it returns `ENOSYS`, which is not an error of
  this function. The system has a single process, and all its threads can access
  the semaphore, so the request can be accepted.

  Fixed in `edbd5598` (GitHub issue #207): `pshared` is ignored, and the
  semaphore is initialised.

## Missing functions

- **#37 — There are no signals.** **[internal]** **[confirmed]** (deferred)
  Required by
  PSE51; not planned. The missing names are `alarm`, `pause`, `sigaction`,
  `sigpending`, `sigprocmask`, `sigsuspend`, `sigwait`, `sigqueue`,
  `sigtimedwait`, `sigwaitinfo`, `pthread_kill`, and `pthread_sigmask`. `kill()`
  is a stub that returns `ENOSYS` (`src/posix-io/c-syscalls-posix.cpp` lines 984
  to 988), and `abort()` does not raise `SIGABRT` (`src/libc/stdlib/exit.c` line
  48). `raise()` is a weak stub (lines 991 to 995), but `signal()` brings the
  function of newlib, and then both work, for the calling thread. Two points can
  be corrected without implementing the signals:
  - `cmsis-plus/posix-layer/standard/sys/signal.h` lines 37 to 39 make newlib
    declare functions that do not exist, so the error comes from the linker, not
    from the compiler;
  - a subset without handlers (the masks, `sigwait()`, `sigtimedwait()`,
    `sigwaitinfo()`, `sigqueue()`, `pthread_kill()`, and `SIGEV_SIGNAL`) needs
    no change in the ports, as the plan says. It is the most valuable step
    towards the profile.

  Deferred (decided on 2026-12-24): signals will not be implemented for now.
  This includes the subset without handlers. The declarations of the missing
  functions, the first point above, can still be corrected.

  The first point was wrong: newlib declares these functions itself, not
  because of the header of the layer. Corrected in `6dcc94de` (GitHub
  issue #207): the headers of the layer mark them, so that a call is a
  compile error.

- **#38 — `flockfile()`, `ftrylockfile()`, and `funlockfile()` are missing.**
  **[internal]** **[confirmed]** (fixed) Required by PSE51. The mapping expects them
  from newlib, whose headers declare them, but its library for bare-metal
  targets does not define them, so the link fails. The unlocked functions exist,
  and are not safe to use without them. The locks of the streams are already
  implemented (`src/rtos/os-core.cpp` lines 1324 to 1443), so three short
  functions are enough.

  Partly addressed in `5002112e` (GitHub issue #207): the three functions
  are defined, so the programs link, but they are not implemented. They set
  `errno` to `ENOSYS`, `ftrylockfile()` also returns it, and no stream is
  locked.

  Fixed in `5d4fe88c` (GitHub issue #207): on the cross builds, the three
  functions take the lock of the stream, which newlib also takes. On a host
  they remain stubs, since the locks of the host would block the whole
  process.

- **#39 — There are no named semaphores.** **[internal]** **[confirmed]**
  `sem_open()`, `sem_close()`, and `sem_unlink()`. Required by PSE51; deferred
  in the plan. `cmsis-plus/posix-layer/standard/semaphore.h` line 44 defines
  `SEM_FAILED`, which suggests that they exist; remove it until then.

  Partly addressed in `6dcc94de` (GitHub issue #207): the three
  functions are defined, but they are not implemented, and fail with
  `ENOSYS`. The message queues of `<mqueue.h>`, which this review did not
  list, since PSE51 does not require them, are stubs of the same kind.

- **#40 — There are no shared memory objects.** **[internal]** **[confirmed]**
  `shm_open()`, `shm_unlink()`, `mmap()`, and `munmap()`. Required by PSE51; not
  planned.

- **#41 — The memory locking functions are missing.** **[internal]**
  **[confirmed]** `mlock()`, `munlock()`, `mlockall()`, and `munlockall()`, and
  the header `<sys/mman.h>`. Required by PSE51. The plan lists them as provided,
  but they do not exist. All the memory is resident, so they only have to check
  the arguments and return 0.

  Partly addressed in `5002112e` (GitHub issue #207): the four functions
  and `<sys/mman.h>` are defined, but they are not implemented, and fail with
  `ENOSYS`.

- **#42 — `fdatasync()` is missing.** **[internal]** **[confirmed]** (fixed) Required by
  PSE51. It is declared by newlib, but not defined. It can call `fsync()`.

  Fixed in `81d408e2` (GitHub issue #207): `fdatasync()` calls `fsync()`,
  in the POSIX I/O layer, and hence returns `ENOSYS` under semihosting.

- **#43 — `sysconf()` is not useful, and `confstr()` and `uname()` are
  missing.** **[internal]** **[confirmed]** (fixed) Required by PSE51. `sysconf()` comes
  from newlib; it returned -1 and `EINVAL` for `_SC_THREADS`, so a program
  cannot find the options and the limits when it runs. Provide it in the layer,
  with the values of #46 and #47.

  Fixed in `e3da986d` (GitHub issue #207): the layer provides
  `sysconf()`, `confstr()`, which has no value to report, and `uname()` with
  `<sys/utsname.h>`.

- **#44 — There is no CPU-time clock of the threads.** **[internal]**
  (fixed)
  **[confirmed]** `pthread_getcpuclockid()`, `CLOCK_THREAD_CPUTIME_ID`, and the
  clock identifiers in `src/posix-layer/clock.cpp` lines 115 to 131. Required by
  PSE51. The core already counts the cycles of each thread, when
  `OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES` is defined
  (`cmsis-plus/rtos/os-thread.h` line 1043), so reading the clock is simple. The
  timers based on it are more difficult.

  Fixed in `ac9ab8e5` (GitHub issue #207): with
  `OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES`, `clock_gettime()` and
  `clock_getres()` accept `CLOCK_THREAD_CPUTIME_ID` and the clocks of
  `pthread_getcpuclockid()`, and `_POSIX_THREAD_CPUTIME` is defined. The
  clocks cannot be set, and `timer_create()` fails with `ENOTSUP` for them,
  as the standard allows.

- **#45 — There is no sporadic server.** **[internal]** **[confirmed]**
  `SCHED_SPORADIC`, the additional members of `sched_param`, and `SS_REPL_MAX`.
  Required by PSE51; excluded in the plan. It needs support in the scheduler,
  and it is an optional feature in the standard.

## Headers and limits

- **#46 — The option macros are missing, or old.** **[internal]**
  **[confirmed]** (fixed) Required by PSE51. `<unistd.h>` defines no option of the
  layer. Of the 19 options of the profile, only four are defined, in other
  headers: `_POSIX_TIMERS`, `_POSIX_CLOCK_SELECTION`, and
  `_POSIX_MONOTONIC_CLOCK` (`cmsis-plus/posix-layer/standard/time.h` lines 43 to
  51), and `_POSIX_THREAD_PRIO_INHERIT`
  (`cmsis-plus/posix-layer/standard/pthread.h` lines 47 to 49), so the result
  depends on the headers included. `_POSIX_THREADS`, `_POSIX_SEMAPHORES`,
  `_POSIX_TIMEOUTS`, `_POSIX_THREAD_PRIO_PROTECT`,
  `_POSIX_THREAD_PRIORITY_SCHEDULING`, `_POSIX_THREAD_ATTR_STACKSIZE`, and
  `_POSIX_THREAD_ATTR_STACKADDR` are not defined, although their functions
  exist. The portable programs, which test them, will not use the layer. Add a
  `<unistd.h>` to the folder of the standard headers, with the options that are
  provided; the ones that are not must be -1, or undefined. The values are
  `200809L`; those of the 2024 edition are `202405L`.
  `_POSIX_AEP_REALTIME_MINIMAL` must not be defined before the profile is
  complete.

  Fixed in `8372999c` (GitHub issue #207): the layer has `<unistd.h>`,
  which defines the options provided, including the barriers and the
  read-write locks. `_POSIX_THREADS` and `_POSIX_SEMAPHORES` are defined,
  although `pthread_kill()`, `pthread_sigmask()` (#37), and the named
  semaphores (#39) are missing.

- **#47 — The limits are below the minimum, or not defined.** **[internal]**
  **[confirmed]** (fixed) `cmsis-plus/posix-layer/types.h` lines 442 to 450. Required by
  PSE51. Only 16 keys can be created by default, and the minimum value of
  `PTHREAD_KEYS_MAX` is 128. Decided on 2026-12-24: keep 16, as a documented
  deviation; each thread which sets a value allocates a slot for every key, so
  128 keys need 1 KB per such thread on a 32-bit target. `PTHREAD_KEYS_MAX`, `PTHREAD_STACK_MIN`,
  `PTHREAD_DESTRUCTOR_ITERATIONS`, `PTHREAD_THREADS_MAX`, `SEM_NSEMS_MAX`,
  `TIMER_MAX`, and `DELAYTIMER_MAX` are not defined in `<limits.h>`; without
  `PTHREAD_STACK_MIN`, a portable program cannot choose a valid stack size.

  Fixed in `8372999c` (GitHub issue #207): the layer has `<limits.h>`,
  with `DELAYTIMER_MAX`, `PTHREAD_DESTRUCTOR_ITERATIONS`, `PTHREAD_KEYS_MAX`,
  `PTHREAD_STACK_MIN`, and `SEM_VALUE_MAX`. `PTHREAD_THREADS_MAX`,
  `SEM_NSEMS_MAX`, and `TIMER_MAX` have no fixed value, and remain undefined,
  as the standard allows. The 16 keys are a documented deviation.
  The first version of the header hid the limits of the C library; corrected
  in `79af6c0a`.

- **#48 — `PTHREAD_NULL` is missing.** **[internal]** **[confirmed]** (fixed)
  `cmsis-plus/posix-layer/standard/pthread.h`. The 2024 edition requires it in
  `<pthread.h>`; the older draft of the profile does not know it. The
  identifiers are addresses, so `((pthread_t)0)` is suitable.

  Fixed in `edbd5598` (GitHub issue #207): `PTHREAD_NULL` is defined, in
  `standard/pthread.h` and, for the host tests, in `redefinitions.h`.

## Reviewed and found sound

No defect was found in these parts, from the code, except for the items above:

- the mutexes: the types, the relock and the errors of the timed functions, the
  attempt to lock before the test of `abstime`, the inheritance and the ceiling
  protocols, and the sequence of the robust mutexes (`EOWNERDEAD`,
  `pthread_mutex_consistent()`, `ENOTRECOVERABLE`), which was also run;
- the condition variables: the atomic release of the mutex, its reacquisition
  after a timeout, and the clock attribute;
- the semaphores: `EOVERFLOW`, `EAGAIN`, the order by priority, and the attempt
  to lock before the test of `abstime`;
- `pthread_join()` and `pthread_detach()`: a cancelled join does not detach the
  target, and the errors `EDEADLK`, `ESRCH`, and `EINVAL`;
- the cleanup handlers, and the destructors of the keys (four rounds, with the
  value cleared first), and the reuse of a deleted key;
- `pthread_getschedparam()` returns the assigned priority, not the inherited
  one; there are 192 priorities, and the draft requires 31 below the maximum;
- `nanosleep()` and `clock_nanosleep()`, which add one tick, for the durations
  below the limit of #16;
- the overrun count of the timers, and the steady clock;
- `errno`, which is specific to each thread (`src/rtos/os-core.cpp` lines 1006
  to 1010), and the locks of newlib, which preserve a pending interruption;
- the two ports: no POSIX difference was found in the context switch, or in the
  order of the threads after a preemption.

These differences are acceptable, and are not items: `pthread_atfork()` ignores
the handlers, since there is no `fork()`; the memory of a detached thread is
released only by the next call of `pthread_create()`, `pthread_join()`, or
`pthread_detach()`; the static initialisers use an empty `{}`, which strict C
accepts only from C23, but the compilers do not report it for a system header;
`pthread_getconcurrency()` and `pthread_setconcurrency()` are provided for the
draft, and have no page in the 2024 edition.
