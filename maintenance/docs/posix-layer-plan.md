# The POSIX layer — plan

Status: proposal, written on 2026-12-22, and updated on 2026-12-23 with the
function mapping, and on 2026-12-24 with the decisions taken after the second
review, [POSIX-COMPATIBILITY-REVIEW-2.md](POSIX-COMPATIBILITY-REVIEW-2.md);
not yet accepted as a whole. It is on the branch
`development-8.1-posix`, written against `rtos` `b4c93e8b`, after the
corrections of
[POSIX-COMPATIBILITY-REVIEW-1.md](POSIX-COMPATIBILITY-REVIEW-1.md). The
functions of the subset, and what each one needs, are in
[posix-layer-mapping.md](posix-layer-mapping.md).

The layer is a set of C functions, with the names and the types of POSIX
(`pthread_*`, `sem_*`, `mq_*`, `clock_*`, `timer_*`, and `sched_*`), written on
top of the public API of the RTOS. It does not replace the C++ API, and the core
does not depend on it.

## Decisions

Made by the user:

- **The layer is added to the IIIe RTOS package**, not to a separate package.
  The rule of not adding source files applies to the existing functionality
  only; the new functionality may add new files, which are listed in
  `xcdl-package.jsonc`.
- **The structure is prefixed**: the functions and the types of the layer have
  prefixed names; the standard names are provided only where there is no host C
  library, as the POSIX I/O layer already does (see "Structure").
- **The layer is for 8.1.0**, and is developed on a separate branch,
  `development-8.1-posix`, based on `xpack-development`, to be merged into
  `development-8.1`.
- **The scope is a subset of the minimal realtime profile PSE51** of IEEE
  1003.13 (see "Scope"), and the function mapping was done first.
- **`SCHED_FIFO` threads have no time slices** (decided on 2026-12-24,
  replacing the earlier decision to run them as `SCHED_RR`): the core has
  `thread::time_slicing()`, and the functions which read the policy return the
  one that was set. `SCHED_OTHER` is accepted, and runs as the round robin.
- **The first tests are on the host**, with the remapping header, before QEMU.

Deviations from PSE51, decided on 2026-12-24; the layer does not claim
conformance to the profile:

- **no signals, for now**; the signal functions which newlib declares, but
  does not have, are compile errors;
- **no asynchronous cancellation**: `pthread_setcanceltype()` returns
  `ENOTSUP`, since accepting the type, but acting only at the cancellation
  points, would replace a clear error with a thread which is never cancelled;
- **the application does not end after its last thread**: the system keeps
  running;
- **16 keys of thread-specific data by default**, not 128, for their cost in
  memory.

## What the core already provides

The corrections of the review gave the layer the internal functions that it
needed at first. Later, further functions were added to the core, among them
`mutex::is_consistent()`, `thread::priority_to_tail()`,
`thread::time_slicing()`, and the weak function
`rtos::internal::systick_hook()`; see `CHANGELOG.md`.

| Need of the layer                                       | In the core                                                                     | Review |
| ------------------------------------------------------- | ------------------------------------------------------------------------------- | ------ |
| a mutex whose `lock()` is not interrupted               | the attribute `mx_interruptible`                                                | #5     |
| absolute timeouts, on any clock                         | `lock_until()`, `wait_until()`, `send_until()`, and the others                  | #9     |
| robust mutexes, `EOWNERDEAD`, `consistent()`            | corrected                                                                       | #1     |
| the wait of a condition variable returns with the mutex | corrected                                                                       | #6     |
| the assigned priority, for `pthread_getschedparam()`    | `thread::priority_assigned()`                                                   | #19    |
| a timer with a first expiration, and an interval        | `timer::start (first, interval)`                                                | #24    |
| a priority ceiling that is not interrupted              | `prio_ceiling (prio, old)`                                                      | #15    |
| threads that outlive their parent                       | the children move to the top list                                               | #16    |
| the check of the buffer size of `mq_receive()`          | `EMSGSIZE`; the layer keeps the message length in front of each message         | #2     |
| the order of the threads of the same priority           | the order required for `SCHED_FIFO` and `SCHED_RR`; time slices per thread              | #10    |
| cancellation                                            | `thread::cancel()` removed; the layer uses `interrupt()`                        | #7     |

## Scope

The subset of the minimal realtime profile PSE51 (IEEE 1003.13, the draft D2.1
of February 2003, Section 6), less what the RTOS does not provide, plus the
extras. The profile is a single implicit process with several threads, no file
system and no user interaction; it requires these units of functionality and
options:

- `POSIX_C_LANG_JUMP`, `POSIX_C_LANG_SUPPORT`, `POSIX_C_LIB_EXT`,
  `POSIX_DEVICE_IO`, `POSIX_FILE_LOCKING`, `POSIX_PRIORITY_RANGES`,
  `POSIX_SIGNALS`, `POSIX_SINGLE_PROCESS`, `POSIX_THREADS_BASE`,
  `XSI_THREAD_MUTEX_EXT`, and `XSI_THREADS_EXT`;
- `_POSIX_CLOCK_SELECTION`, `_POSIX_MONOTONIC_CLOCK`, `_POSIX_TIMEOUTS`,
  `_POSIX_TIMERS`, `_POSIX_SEMAPHORES`, `_POSIX_REALTIME_SIGNALS`, the thread
  options (stack address and size, priority scheduling, priority inheritance and
  ceiling, CPU time, and the sporadic server), memory locking, shared memory
  objects, `_POSIX_SYNCHRONIZED_IO`, and `_POSIX_FSYNC`;
- at least 64 timers, 16 real-time signals, and 31 distinct priorities of
  `SCHED_RR` (the RTOS has 256 priorities); and a way to configure a scheduling
  allocation domain of size one, which matters for SMP.

The function mapping gives, for each function, whether it is a direct call of
the RTOS, is written in the layer, needs a decision of the core, comes from the
toolchain, or is not provided.

**The layer provides:** the threads, with cancellation and thread-specific
data; the mutexes with the three protocols, the types, and the robustness; the
condition variables; the unnamed semaphores; the clocks, including the
CPU-time clocks of the threads, `nanosleep()`, and the timers, with the
notification by thread; the scheduling functions; the cancellation points of
the file functions; `flockfile()` and its companions, on the cross builds;
`sysconf()`, `confstr()`, and `uname()`; and the headers `<unistd.h>` and
`<limits.h>` with the options and the limits. The devices and the stdio are
those of the POSIX I/O layer and of newlib.

**Defined, but not implemented** (they fail with `ENOSYS`), so the programs
which use them link: the memory locking functions, the named semaphores
(`sem_open()`, `sem_close()`, `sem_unlink()`), and the message queues
(`mq_*()`).

**The layer does not provide:**

- **signals** (`POSIX_SIGNALS`, `_POSIX_REALTIME_SIGNALS`), which PSE51
  requires; a call of `sigaction()`, `sigprocmask()`, `sigpending()`,
  `sigsuspend()`, `sigwait()`, `sigwaitinfo()`, `sigtimedwait()`,
  `sigqueue()`, `pthread_kill()`, `pthread_sigmask()`, `alarm()`, or `pause()`
  is a compile error, and `SIGEV_SIGNAL` is not supported; deferred (see
  "Named objects and signals in other systems");
- the **sporadic server** (`SCHED_SPORADIC`), which the draft requires;
- the **shared memory objects** (`shm_open()`, `mmap()`), not planned;
- processes, `fork()`, `exec()`, asynchronous cancellation, and the
  process-shared attributes of the mutexes and condition variables (which
  return `ENOTSUP`); `sem_init()` ignores `pshared`.

**Extras, which PSE51 does not require:** the barriers, the read-write locks,
and the spin locks; and the message queues (required by the 1998 edition,
dropped from the 2003 draft), which are stubs only.

## Structure

### Files

New files, in new folders, and listed in `xcdl-package.jsonc` (see the `xcdl`
skill; only the source files are listed there). Existing files of the core and
of the POSIX I/O layer were changed only where a function of the layer needed
it:

- `include/cmsis-plus/posix-layer/` - the layer headers: the types, the
  declarations of the prefixed functions, the constants, and the remapping
  header for the tests;
- `include/cmsis-plus/posix-layer/aliases/` - the headers with the weak aliases,
  as `c-syscalls-aliases-standard.h` of the POSIX I/O;
- `src/posix-layer/` - one source file for each class of functions
  (`pthread-thread.cpp`, `pthread-mutex.cpp`, `pthread-cond.cpp`, and so on);
- the headers with the standard names (`pthread.h`, `semaphore.h`, `mqueue.h`,
  `sched.h`, the additions to `time.h`, and a replacement of
  `sys/_pthreadtypes.h`, see "Newlib") go in
  `include/cmsis-plus/posix-layer/standard/`, a folder of their own, not in
  `include/cmsis-plus/posix/` as first decided: that folder holds replacements
  of newlib headers (`sys/select.h`, `sys/socket.h`, and others) that break the
  headers of newlib when the folder is on the include path (found in phase 1:
  `fd_set`, `mode_t`, and `pid_t` were no longer defined); the new headers
  forward to the header of the toolchain with `#include_next` when the layer is
  not enabled (see "The include path");
- the layer is enabled by a macro, `OS_INCLUDE_POSIX_LAYER`, with a default of
  `false`.

### Prefixed names

As the POSIX I/O layer, which prefixes its C functions with `__posix_` (see
`src/posix-io/c-syscalls-posix.cpp`), and defines the standard names as weak
aliases only for the embedded environments with a hosted C library:

- the **functions** are defined once, with the prefix `__posix_`, as
  `extern "C"` functions, in the source files of the layer;
- the **types** are prefixed in the same way (`__posix_pthread_mutex_t`), and
  are built on the opaque structures of the C API, which already have size
  checks (`os_mutex_t`, `os_thread_t`, and the others in `os-c-decls.h`), since
  the types of a host C library have other sizes;
- the **constants** are prefixed (`__POSIX_PTHREAD_CREATE_DETACHED`), since
  their values may differ from those of the host.

Each function translates the result of the core to the POSIX one, for example:

```cpp
extern "C" int
__posix_pthread_mutex_trylock (__posix_pthread_mutex_t* mutex)
{
  result_t res = as_mutex (mutex).try_lock ();
  // The core returns EWOULDBLOCK; POSIX requires EBUSY.
  return (res == EWOULDBLOCK) ? EBUSY : res;
}
```

### The cross builds

- the headers of `include/cmsis-plus/posix-layer/standard/` define the standard
  types as the prefixed ones (`typedef __posix_pthread_mutex_t pthread_mutex_t;`), declare
  the standard names, and define the constants and the initialisers;
- the alias headers, included at the end of the source files, define the
  standard names as weak aliases of the prefixed functions, so that an
  application, or a C library, may replace them.

### The host builds

The synthetic POSIX port runs on macOS and GNU/Linux, whose C libraries define
the standard names, so the aliases are not used, and the headers of
`include/cmsis-plus/posix/` must forward to those of the host, or not be on the
include path:

- the layer is linked with the prefixed names only;
- the tests of the layer include `posix-layer/redefinitions.h` after the host
  headers, which defines the standard names, the types, the constants, and the
  initialisers as the prefixed ones:

  ```cpp
  #define pthread_mutex_t __posix_pthread_mutex_t
  #define pthread_mutex_trylock __posix_pthread_mutex_trylock
  #define PTHREAD_MUTEX_INITIALIZER __POSIX_PTHREAD_MUTEX_INITIALIZER
  ```

  so a test written with the standard names compiles against the layer.

The costs of this structure:

- every constant and initialiser needs a prefixed name, and a mistake, such as a
  missing one, uses the host value silently;
- the remapping header must come after all the headers that include
  `<pthread.h>`; the C++ library headers include it indirectly;
- the host tests do not test the headers of `include/cmsis-plus/posix/`, which
  are tested only on QEMU;
- the names with a double underscore are reserved for the implementation, as in
  the POSIX I/O layer.

### The include path

Phase 1 showed that the folder `include/cmsis-plus/posix/` cannot be on the
include path (see "Files"); the rest of this section is about the folder
`include/cmsis-plus/posix-layer/standard/` that replaced it. The folder
`include/cmsis-plus/posix/` is not on the public include path
(`publicIncludeFolders` of `xcdl-package.jsonc` lists only `include` and
`include/cmsis-plus/legacy`). The sources of the RTOS include its headers by the
full path (`<cmsis-plus/posix/sys/uio.h>`), and an application that includes
`<dirent.h>` gets the header of the toolchain, so the standard names reach the
layer only if the folder is added to the include path. To keep the existing
applications unchanged:

- the folder is not added to `publicIncludeFolders`, since it would change
  `<dirent.h>` and `<sys/socket.h>` for every application;
- it is added only for the applications that use the layer: it is the include
  folder of a separate xcdl component of the RTOS package,
  `micro-os-plus.iii.rtos.posix-layer-standard` (CMake target
  `micro-os-plus::iii-rtos-posix-layer-standard`), on which the application, or
  the test, depends; the test platforms are not changed;
- on a host the headers also forward to those of the host, since the tests use
  `posix-layer/redefinitions.h` there, so a host build may depend on the
  component too;
- the new headers forward to those of the toolchain with `#include_next` when
  the layer is not enabled, as `dirent.h` does.

### Newlib

Checked with `arm-none-eabi-g++` 11.2.1 and 15.2.1, with the flags of the tests
(`-std=c++20 -D_GNU_SOURCE -D_POSIX_C_SOURCE=200809L`):

- `<pthread.h>` declares no function: the declarations are guarded by
  `_POSIX_THREADS`, which newlib defines only for RTEMS and XMK, and none of the
  `_POSIX_*` option macros is defined for this toolchain; the same applies to
  the timer functions of `<time.h>` (`_POSIX_TIMERS`, `_POSIX_CLOCK_SELECTION`);
- the types exist: with `__POSIX_VISIBLE` of 199506 or more,
  `sys/_pthreadtypes.h` defines `pthread_t`, `pthread_mutex_t`,
  `pthread_cond_t`, and the others as 32-bit integers, and `<sys/types.h>`
  includes it, so the types of the layer would conflict with them in any file
  that includes `<sys/types.h>`;
- there is no `<semaphore.h>` and no `<mqueue.h>`;
- `libc.a` defines none of the `pthread_*`, `sem_*`, `mq_*`, `timer_*`,
  `clock_*`, `nanosleep()`, or `sched_*` functions, so there is no clash when
  linking.

So the headers of `include/cmsis-plus/posix/` must:

- replace `sys/_pthreadtypes.h`, with the types of the layer, so that every path
  that reaches them finds the same definitions (the folder must come before the
  toolchain headers on the include path);
- define the option macros of the functions that the layer provides
  (`_POSIX_THREADS`, `_POSIX_TIMERS`, `_POSIX_SEMAPHORES`, and the others), so
  that the standard headers declare them, but only when the layer is enabled;
- add `<semaphore.h>` and `<mqueue.h>`.

Not checked: clang with newlib, and the toolchains between those two versions.

## The translations

The differences that the layer handles, from the review (the numbers are those
of the review):

| Finding | The layer                                                                    |
| ------- | ---------------------------------------------------------------------------- |
| #13     | returns `EBUSY` for `EWOULDBLOCK`, from the `try_*()` functions              |
| #14     | does not return `ENOTRECOVERABLE` from `unlock()` of a healthy mutex         |
| #15     | tests the protocol before it calls `prio_ceiling()`, and returns `EINVAL`    |
| #17     | frees the thread objects (see "Threads")                                     |
| #18     | validates the arguments, and allocates the memory, before the constructors   |
| #20     | returns `EOVERFLOW` from `sem_post()` at the maximum                         |
| #21     | adds one tick to the relative sleeps and timeouts                            |
| #22     | computes `CLOCK_REALTIME` from `sysclock`, plus an offset kept as `timespec` |
| #23     | returns zero from a completed sleep, and the remaining time after `EINTR`    |
| #24     | ignores `EAGAIN` from `stop()` of a stopped timer                            |
| #37     | sets the mutex protocol explicitly (the core default is `inherit`)           |
| #38     | sets the attributes explicitly, where the defaults differ                    |
| #39     | converts `timespec` to the ticks and to the absolute time stamps             |

## Threads

- `pthread_create()` allocates the `thread` object, and its stack when the
  attributes do not give one, then constructs the thread; the wrapper of the
  thread function calls the function of the application, and, when it returns,
  stores the value for `pthread_join()`.
- The wrapper puts its object on a free list when the thread ends. The next
  `pthread_create()`, or a reaper of low priority, frees the objects whose
  `state()` is `destroyed`. The core already destroys the terminated threads and
  frees the stack that it allocated, in the idle thread (#17).
- `pthread_detach()` calls `detach()`; a detached thread frees its object
  through the same list.
- Cancellation is deferred: `pthread_cancel()` sets a flag and calls
  `interrupt()`; the cancellation points are the functions that block, and
  `pthread_testcancel()`. The cleanup handlers (`pthread_cleanup_push()`) are a
  list kept in the object of the layer. The asynchronous mode is not supported
  (see the decisions, and "Cancellation in other systems"). The initial thread
  can be cancelled; the threads created with the core API cannot.

### Cancellation in other systems

Read in the sources of the main branches, on 2026-12-23:

- **NuttX** (`sched/pthread/pthread_cancel.c`, `sched/task/task_cancelpt.c`):
  deferred and asynchronous. With `CONFIG_CANCELLATION_POINTS`, each function of
  the POSIX list (`sem_wait()`, `pthread_cond_wait()`, `pthread_join()`,
  `mq_receive()`, `poll()`, `read()`, and the others) calls
  `enter_cancellation_point()` and `leave_cancellation_point()`, which keep a
  nesting count in the TLS of the thread. `pthread_cancel()` marks the request
  as pending, and, if the thread waits inside a cancellation point, the kernel
  ends the wait (semaphore, signal, event, message queue) with `ECANCELED`; the
  thread ends when it leaves the point. The asynchronous mode is acted by the
  caller, which runs the cleanup handlers of the target and terminates it. The
  mechanism is the one of the prototype of the review;
- **Zephyr** (`subsys/portability/posix/options/pthread.c`): `pthread_cancel()`
  sets `cancelpending`; in the deferred mode it takes effect only in
  `pthread_testcancel()`, since none of `cond.c`, `semaphore.c`, and `sleep.c`
  checks the request, so the blocking functions are not cancellation points; in
  the asynchronous mode the caller finalises the target (cleanup handlers, then
  the destructors of the keys) and the target is aborted. The cleanup handlers
  are nodes of three words on the stack of the caller, linked in a list of the
  thread (`__z_pthread_cleanup_push()`);
- **RTEMS** (`cpukit/posix/src/cancel.c` and the neighbours): the state and the
  type are bits of the thread life of the score (`THREAD_LIFE_PROTECTED`,
  `THREAD_LIFE_CHANGE_DEFERRED`); `pthread_cancel()` asks the score to
  terminate the thread, which runs the cleanup handlers (a list in the thread
  control block, nodes on the stack) and the user extensions; the sources of
  `pthread_cond_wait()`, `sem_timedwait()`, `nanosleep()`, and `pthread_join()`
  contain nothing about cancellation, so `pthread_testcancel()` seems to be the
  only point of the deferred mode (not checked in the score);
- **ESP-IDF:** `pthread_cancel()` returns `ENOSYS` (from its documentation, not
  from the sources).

All three support the asynchronous mode, by terminating the target from another
thread, which is only safe if the target runs no function that is not
async-cancel-safe, and the cleanup handlers then run in the context of the
caller (NuttX, Zephyr). Only NuttX makes the blocking functions cancellation
points, as POSIX requires; the other two reduce the deferred mode to
`pthread_testcancel()`. A cleanup handler is a node on the stack of the caller
in all of them, which the macros of `pthread_cleanup_push()` and
`pthread_cleanup_pop()` declare; this is the design chosen for step 1 of
phase 5.

## Named objects and signals in other systems

The sources of NuttX, Zephyr, and RTEMS (the main branches, read on 2026-12-23)
were read to decide the last items of the scope. The handlers of NuttX were
read in the generic code (`sched/signal/sig_dispatch.c`) and not in the code of
each architecture; the `sigtimedwait()` of RTEMS was not read in full.

### Named semaphores and message queues

All three systems keep a registry of names with a reference count, and free the
object when its name was unlinked and the last descriptor was closed:

- **NuttX** (`fs/semaphore/sem_open.c`, `fs/mqueue/mq_open.c`): the names are
  inodes of its pseudo file system, under a configured path; the reference
  count of the inode is the count of the opens. `sem_unlink()` removes the
  inode and closes the reference held by the name. A queue is opened as a file
  descriptor, so `O_NONBLOCK` belongs to each open. When two threads create the
  same name, the one that loses retries as an open.
- **Zephyr** (`subsys/portability/posix/options/semaphore.c`, `mqueue.c`): a
  list of records under a mutex (a semaphore for the queues). The record holds
  the object, a copy of the name, and a reference count that starts at 2 on
  creation (the opener and the name). `sem_unlink()` frees the name and clears
  it; the record is freed when the count reaches zero. `sem_close()` finds the
  record by the pointer of the semaphore. A queue has a descriptor for each
  open (`mqueue_desc`, with the flags). The length of the name is limited by
  `CONFIG_POSIX_SEM_NAMELEN_MAX`; the number of objects is limited by the heap.
- **RTEMS** (`cpukit/posix/src/semopen.c`, `mqueueopen.c`): the names are in the
  table of objects of the core, searched under the allocator lock; each object
  has an `open_count` and a `linked` flag. The number of objects is configured
  (`ENFILE` or `ENOSPC` when exhausted). A queue has a descriptor with its own
  open flags.
- None of them uses the `mode` argument.

**Update, on 2026-12-24:** the functions are defined as stubs, which fail with
`ENOSYS`, and `<mqueue.h>` is provided; the design below still applies if they
are implemented.

**Decision, on 2026-12-23: not provided in the first version** (`sem_open()`,
`sem_close()`, `sem_unlink()`, and all the `mq_*` functions, since `mq_open()`
is the only way to create a queue). A name finds an object from another
process; in one program the pointer does the same, and `sem_init()` provides the
semaphores. The message queues are not required by PSE51.

The design, if they are accepted later:

- a registry in the layer, as in Zephyr: a list of nodes of
  `utils::double_list_links`, under a mutex of the layer, with `unlink()` in one
  step;
- a class derived from `rtos::semaphore` (and another from
  `rtos::message_queue`), with the node, the count, an `unlinked` state, and the
  copy of the name in the same allocation; the `sem_t*` returned is the base,
  and `sem_close()` checks that the pointer is in the list before it casts it;
- a descriptor for each open of a queue, with `O_NONBLOCK`;
- limits on the length of the name and on the number of names, with
  `ENAMETOOLONG` and `ENFILE`;
- no change in the core. A global list of semaphores and a count in the core
  would add two pointers and a count to every semaphore and to its C structure
  (`os_semaphore_t`, whose size must match), would need a flag to separate the
  POSIX names from the names that the applications give to their objects, and
  would still need the copy of the name. It can be added without changing any
  released function.

**Shared memory** (`shm_open()`, `mmap()`): not planned. It maps the same
memory in several processes; there is one address space, and usually no MMU.

### Signals

- **Zephyr** (`options/signal.c`, and `pthread_sigmask()` in `pthread.c`): the
  signal sets, `strsignal()`, `RTSIG_MAX`, and a per-thread mask are real.
  `sigaction()`, `sigwait()`, `sigpending()`, `sigsuspend()`, `kill()`, and
  `pause()` return `ENOSYS`, and `alarm()` returns zero, "so that conformant
  POSIX applications and libraries can still link". `sigprocmask()` fails with
  a message to use `pthread_sigmask()`.
- **NuttX** (`sched/signal/`): complete; the handlers are queued as actions of
  the target and run by a function of the port, `up_schedule_sigaction()`, which
  each architecture implements (26 files named `*schedulesigaction*`, among
  them `arm_m`, `arm_a_r`, and `arm64`); with several CPUs the core also calls
  the CPU of the target.
- **RTEMS** (`cpukit/posix/src/psignal*.c`, `pthreadkill.c`): complete.
  `pthread_kill()` sets the pending bit and unblocks the thread if it waits for
  that signal; the handlers run in a post-switch action, a hook that the
  scheduler runs on the stack of the thread when it is dispatched next, before
  it returns to its code.

Delivering a handler to a running thread needs a function in each port or a
hook in the scheduler, which µOS++ does not have, and it has the problem of the
asynchronous cancellation: the handler could run while the target is in the
allocator or holds the scheduler lock. A subset without handlers is possible in
the layer, without a change in the core or in the ports: the signal sets, a
per-thread mask, and `sigwait()`, `sigtimedwait()`, `sigwaitinfo()`,
`sigqueue()`, `pthread_kill()`, and `SIGEV_SIGNAL` for the timers, which
deliver only to a thread that waits in `sigwait*()`. The functions that cannot
work without handlers must return `ENOSYS`, not accept the call and ignore it,
as Zephyr does.

**Update, on 2026-12-24:** the signals remain deferred, including the subset
without handlers. The headers of the layer mark the functions which newlib
declares, but does not have, so that a call is a compile error.

**Decision, on 2026-12-23: not planned.** No function of the signals is
provided in the first version. The reference for a later version is the subset
above, and, for the full delivery, the models of NuttX and RTEMS, which need a
decision on the port contract. The signal sets and `pthread_sigmask()` are the
cheap part, if the compatibility of the sources is wanted.

## Gaps

From the mapping; a gap that needs a change in the core must be decided with the
plan of 8.0.0, or wait for 8.1.0:

- **`pthread_mutex_trylock()`:** the core reports a busy mutex with
  `EWOULDBLOCK`, which equals `EAGAIN` on newlib and on the hosts, so the layer
  translates it to `EBUSY`, and keeps `EAGAIN` for a recursive mutex at the
  limit of its count;
- **the size of the mutex storage:** the type of the layer cannot include the C
  API declarations, since newlib includes `<sys/_pthreadtypes.h>` from
  `<sys/types.h>`, which they include themselves, so the storage is a number of
  pointer-sized words (`OS_INTEGER_POSIX_LAYER_MUTEX_STORAGE_WORDS`, 16 by
  default), checked by a `static_assert` in the sources;
- **`pthread_mutex_consistent()`:** the core asserts, in the debug builds, that
  the mutex is robust and inconsistent, instead of only returning `EINVAL`, so
  the layer tests both conditions first; the second one needed the new public
  `mutex::is_consistent()`;
- **the priorities:** the priorities of the layer are the values of the core
  (`__POSIX_SCHED_PRIORITY_MIN` is `thread::priority::lowest`, and
  `__POSIX_SCHED_PRIORITY_MAX` is `thread::priority::highest`, checked by
  `static_assert`), which the `sched_*` functions will also use;
- **the thread identifier:** `pthread_t` is the address of a record of the layer,
  so that it can hold a pointer on the 64-bit ports, and the replacement of
  `sys/_pthreadtypes.h` redefines it, as the other types; for a thread that the
  layer did not create (for example the main thread), it is the address of the
  thread object, and the record of the thread is created when first needed, and
  released when the thread is destroyed;
- **the release of the detached threads:** the core has no hook at the end of a
  thread, and the thread cannot free itself, so the record, the thread object,
  and the stack of a detached thread are released by the first call of
  `pthread_create()`, `pthread_join()`, or `pthread_detach()` that follows its
  termination;
- **the thread attributes:** `pthread_attr_setstack()` is supported;
  `pthread_attr_setstackaddr()`, obsolescent, is not; the guard size is always
  zero, and `pthread_attr_setguardsize()` accepts only zero; the default of
  `inheritsched` is `PTHREAD_INHERIT_SCHED`;
- **`pthread_atfork()`:** accepts the handlers and ignores them, since there is
  no `fork()`;
- **`pthread_exit()`:** runs the cleanup handlers, then the destructors of the
  keys; `pthread_cancel()` accepts the initial thread, and fails with
  `ENOTSUP` for the other threads that the layer did not create;
- **the scheduling policy:** decided: `SCHED_FIFO` threads have no time
  slices (see the decisions);
- **`timer_gettime()`:** the core has no remaining time of a timer; the record
  of the layer keeps the time stamp of the next expiration, updated by the core
  timer function, and the remaining time is computed from it;
- **the thread-specific data:** the core has no slot, except `errno`, which is
  thread-specific (`thread::__errno()`); the layer keeps a global table of
  `OS_INTEGER_POSIX_LAYER_KEYS_MAX` keys (16 by default, less than the 128
  required by POSIX), and a table of values in the record of each thread, with
  a sequence number so that the values of a deleted key are ignored; the
  destructors run, up to four rounds, when a thread ends, but not when it is
  killed;
- **the barriers and the read-write locks:** their objects (a mutex, a condition
  variable, and counters) are allocated with `new` by the `init` function, or
  by the first use of a static initialiser, and deleted by `destroy`, so the
  opaque type holds only a pointer; a waiting writer of a read-write lock stops
  only the readers of lower or equal priority which do not hold the lock, and
  the owner of a write lock is not checked at unlock; the spin locks are a flag
  tested with the interrupts disabled, and yield the processor while waiting;
- **`nanosleep()`, `clock_nanosleep()`:** one tick is added to the sleep of the
  core, which can be one tick short; there are no signals, so `EINTR` is
  returned only if the core reports it;
- **the names of the semaphores and of the message queues** (`sem_open()`,
  `mq_open()`): stubs; see "Named objects and signals in other systems";
- **the timer notification** is by thread (`SIGEV_THREAD`), or none
  (`SIGEV_NONE`); `SIGEV_SIGNAL`, and a null `sigevent`, which asks for a
  signal, fail with `EINVAL`, and thread attributes of the notification fail
  with `ENOTSUP`; the callback of a core timer runs in
  the interrupt of the system clock, so it only counts the expiration and posts
  a semaphore, and one thread of the layer, created at the first timer with
  `SIGEV_THREAD` and running at the priority `high`, calls the functions of the
  application, one at a time; the overrun count is the number of expirations
  that were not yet notified, less one;
- **`sysconf()`:** the layer replaces that of newlib; `fdatasync()` calls
  `fsync()`;
- **the CPU-time clocks** need the thread statistics of the core
  (`OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES`);
- **the stubs:** `pthread_atfork()` accepts the call; the guard size accepts
  only zero; the functions which are not implemented fail with `ENOSYS`;
- **SMP (8.2.0):** PSE51 requires a scheduling allocation domain of size one,
  which a single core satisfies, and a way to configure it with several cores.

## Phases

1. **The structure.** The folders, the macro, the replacement of
   `sys/_pthreadtypes.h`, the option macros, the types, the remapping header,
   and the first function (`pthread_mutex_*`), with their tests on the host and
   on QEMU. This checks the structure, and the include path, before the rest
   depends on it.
2. **Threads and the synchronisation objects:** the thread functions, the
   mutexes and their attributes, the condition variables, and `pthread_once()`.
3. **Semaphores, clocks, and timers**, with the translations of the time and of
   the error codes, and the `sched_*` functions.
4. **The objects without a core equivalent**, built from mutexes and condition
   variables: the thread-specific data, and, as extras, the barriers, the
   read-write locks, the spin locks, and the message queues.
5. **Cancellation.**
6. **Not planned:** the signals, deferred, and the shared memory (see "Named
   objects and signals in other systems"); they can be added later without
   changing a released function.

Status: phases 1 to 5 are implemented, except the message queues, which, like
the named semaphores, are stubs, and the asynchronous cancellation.

Each phase ends with the tests of the host and of the 12 QEMU configurations,
and with the update of the review, of the mapping, and of this plan.

## Tests

- a test for each function: the success, each error that POSIX lists, and the
  order of the waiters; they are added to the `unit` test of the tests package,
  or to a new test application, `posix-layer`, in the same package;
- the Open POSIX Test Suite is a possible source of tests; its licence and the
  fit with these platforms were not checked;
- the host builds use `posix-layer/redefinitions.h`; the cross builds use the
  headers of `include/cmsis-plus/posix/` and the aliases;
- the negative checks of the review (a test that fails without the function)
  apply to each phase.

## Not checked

- the published IEEE Std 1003.13-2003; the mapping uses the unapproved draft
  D2.1;
- where the functions of `XSI_THREADS_EXT` and `POSIX_PRIORITY_RANGES` are in
  Issue 8, which no longer lists these groups;
- clang with newlib, and the toolchains between 11.2.1 and 15.2.1;
- whether any project, or test platform, already adds `include/cmsis-plus/posix`
  to the include path; how it is added only when the layer is enabled, by the
  generated CMake files;
- whether `_POSIX_VERSION` is defined by the toolchains and the hosts for which
  the `#include_next` pattern of `dirent.h` is used;
- the Open POSIX Test Suite;
- the footprint of the layer, which must not affect the applications that do not
  enable it.
