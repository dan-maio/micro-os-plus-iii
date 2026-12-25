[![GitHub package.json version](https://img.shields.io/github/package-json/v/micro-os-plus/micro-os-plus-iii-rtos-xpack)](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/blob/xpack/package.json)
[![GitHub tag (latest by date)](https://img.shields.io/github/v/tag/micro-os-plus/micro-os-plus-iii-rtos-xpack)](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/tags/)
[![license](https://img.shields.io/github/license/micro-os-plus/micro-os-plus-iii-rtos-xpack)](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/blob/xpack/LICENSE)
[![CI on Push](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/actions/workflows/test-ci.yml/badge.svg)](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/actions/workflows/test-ci.yml)
[![Website](https://img.shields.io/website?url=https%3A%2F%2Fmicro-os-plus.github.io%2F)](https://micro-os-plus.github.io/)

# A source code library with the portable part of µOS++ IIIe (an xpm/npm package)

This project provides the portable part of **µOS++ IIIe**, the third
edition of µOS++, a POSIX-like open-source framework for writing embedded
applications in C++. It includes the real-time scheduler, the memory
allocators, the POSIX I/O layer, and the startup code.

It does not run on its own: an application also needs exactly one
architecture port (see [Related projects](#related-projects)).

The open-source project is hosted on GitHub as
[micro-os-plus/micro-os-plus-iii-rtos-xpack](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack.git).

## Maintainer info

This page is addressed to developers who plan to include this source code
library into their own projects.

For maintainer info, please see the
[README-MAINTAINER](maintenance/docs/README-MAINTAINER.md) file.

## Purpose

The **µOS++** _(micro oh ɛs plus plus)_ project is
the third iteration of µOS++, a POSIX-like, portable, open-source,
royalty-free, multi-tasking real-time framework written in C++,
intended for 32/64-bits embedded applications.

The APIs are documented in the
[µOS++ reference](http://micro-os-plus.github.io/reference/cmsis-plus/).

## Install

As a source code library, this project can be integrated into another project
in the traditional way,
by either copying the relevant files into the target project, or by linking
the entire project as a Git submodule.

However, the workflow can be further automated and the most convenient way is
to **add it as a dependency** to the project via **xpm**.

### Install with xpm/npm

Along with the source files, this project also includes a
`package.json` file with the metadata that allows it to be identified as an
**xpm/npm** package that can be installed automatically as a dependency.

#### Prerequisites

A recent [xpm](https://xpack.github.io/xpm/),
which is a portable [Node.js](https://nodejs.org/) command line application
that complements [npm](https://docs.npmjs.com)
with several extra features specific to
**C/C++ projects**.

It is recommended to install/update to the latest version with:

```sh
npm install --global xpm@latest
```

For details please follow the instructions in the
[xPack install](https://xpack.github.io/install/) page.

Warning: Be sure **xpm** is not installed with administrative/root rights.

#### xpm

This source code library can be installed as a sub-folder below `xpacks` with:

```sh
cd my-project
xpm init # Add a package.json if not already present

xpm install github:micro-os-plus/micro-os-plus-iii-rtos-xpack#xpack-development --save-dev --copy

ls -l xpacks/@micro-os-plus/micro-os-plus-iii-rtos
```

Note: There is no release with the current package name yet, therefore the
above command installs the development version.

Note: On Windows use `dir` and back-slashes.

Note: Without `--copy`, the default is to create a link
to a read-only instance of the package in the central **xPacks** store.

#### npm

The package can also be installed with [npm](https://docs.npmjs.com)
or related, but the content will end in the `node_modules` folder,
along with JavaScript code;
therefore it is recommended to install C/C++ packages via **xpm**.

### Add as a Git submodule

If, for any reason, xpm/npm are not available, it is always possible
to manually copy the relevant files into the target
project. However, this will need extra maintenance to keep the
project up to date.

A more convenient
solution is to link the entire project as a **Git submodule**,
for example below an `xpacks` folder:

```sh
cd my-project
git init # Unless already a Git project
mkdir -p xpacks

git submodule add https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack.git \
  xpacks/@micro-os-plus/micro-os-plus-iii-rtos
```

## Related projects

The current µOS++ code tries to be as portable as possible.

The following related projects complement µOS++ with specific implementations for different platforms:

- the Cortex-M port of the scheduler is in the separate project
[µOS++ Cortex-M](https://github.com/micro-os-plus/micro-os-plus-iii-architecture-cortexm-xpack)
- the synthetic POSIX port of the scheduler is in the separate project
[µOS++ POSIX arch](https://github.com/micro-os-plus/micro-os-plus-iii-architecture-synthetic-posix-xpack)

Third party source code libraries are available from

- <https://github.com/xpacks> - deprecated since mid 2023
- <https://github.com/xpack-3rd-party>

## Branches

Apart from the unused `master` branch, there are two active branches:

- `xpack`, with the latest stable version (default)
- `xpack-development`, with the current development version

All development is done in the `xpack-development` branch, and contributions via
Pull Requests should be directed to this branch.

When new releases are published, the `xpack-development` branch is merged
into `xpack`.

## Developer info

### Overview

The µOS++ IIIe source code is split between a portable part (this project)
and platform specific code (like Cortex-M). Applications must include both.

The code is relatively complex, and includes multiple components in a
monolithic repository. Most components use conditional compilation
and require preprocessor definitions to enable them, otherwise they are
not included in the build.

### Status

µOS++ IIIe is fully functional for Cortex-M devices and also runs
on synthetic POSIX platforms (like macOS and GNU/Linux).

Note: The next edition of the project (IVe) is currently work in progress,
with the monolithic
repository to be split into multiple separate source code libraries.

### Build & integration info

The project is written in C/C++ and it is expected
to be used in C and C++ projects.

The source code was compiled with GCC 11-14 and clang 13-19 (native
builds on macOS and GNU/Linux) and with arm-none-eabi-gcc 14
(Cortex-M), and should be warning free.

To ease the integration of this package into user projects, there
are already made CMake configuration files (see below).

For other build systems, consider the following details:

#### Include folders

The following folders should be passed to the compiler during the build:

- `include`

#### Source folders

The source files to be added to the build are in the following folder:

- `src`

#### Preprocessor definitions

There are multiple definitions, grouped by various criteria.
For details, see
[µOS++ Application Config](http://micro-os-plus.github.io/reference/cmsis-plus/group__cmsis-plus-app-config.html).

#### Compiler options

- `-std=c++20` or higher for C++ sources
- `-std=c11` for C sources

#### Dependencies

The portable part of µOS++ is monolithic and does not have direct
dependencies; however applications must include the platform specific
implementation, like for Cortex-M. The RTOS 8.x requires a port 3.x.

#### CMake

To integrate the **micro-os-plus-iii** source code library
into a CMake application,
add this folder to the build:

```cmake
add_subdirectory("xpacks/@micro-os-plus/micro-os-plus-iii-rtos")
```

The result is an interface library that can be added as an application
dependency with:

```cmake
target_link_libraries(your-target PRIVATE

  micro-os-plus::iii-rtos
)
```

### Examples

- none

### Known problems

- none

### Limitations

- none

### Tests

- `tests/rtos-apis` - simple test to exercise the µOS++ RTOS C++ API,
the C API and the ISO C++ API
- `tests/unit-cpp-api`, `tests/unit-c-api`, `tests/unit-posix-io`, and
`tests/unit-posix-layer` - functional tests of the C++ API, the C API,
the POSIX I/O, and the POSIX layer, with µTest++ (behaviour in specific
scenarios, regression tests of the fixed bugs)
- `tests/mutex-stress` - a stress test with 10 threads fighting for a mutex
- `tests/cmsis-os-validator` - the Arm CMSIS OS validator

The Arm CMSIS RTOS validator is available from the separate project
[xpack-3rd-party/arm-cmsis-rtos-validator-xpack](https://github.com/xpack-3rd-party/arm-cmsis-rtos-validator-xpack).

## Documentation

- [µOS++](http://micro-os-plus.github.io)
- [µOS++ reference](http://micro-os-plus.github.io/reference/cmsis-plus/)

## Demo projects

For guidance on how to structure projects using µOS++,
including integration with CubeMX for STM devices,
please see the `tests` folder and the Eclipse projects in the separate
[GitHub eclipse-demo-projects](https://github.com/micro-os-plus/eclipse-demo-projects).

## Change log - incompatible changes

According to [semver](https://semver.org) rules:

> Major version X (X.y.z | X > 0) MUST be incremented if any
backwards incompatible changes are introduced to the public API.

The incompatible changes, in reverse chronological order, are:

- v8.1.0 (in preparation): the POSIX layer
  - `condition_variable::wait()`, `timed_wait()`, and `wait_until()` return at
    once, as for a spurious wakeup, if the interrupted flag of the thread is
    already set; before, they ignored it. A loop which waits for a predicate
    must clear the flag, with `thread::interrupt (false)`, or leave the loop,
    otherwise it does not block
  - a thread stack of exactly `thread::stack::min_size()` is used; before, a
    `th_stack_size_bytes` of this value was ignored, together with the
    `th_stack_address`, and a stack of the default size was allocated
  - `mutex::unlock()` returns `EPERM`, not `ENOTRECOVERABLE`, for a normal
    mutex owned by another thread, or not locked, and for an unrecoverable
    robust mutex
  - a mutex which is not robust remains locked when its owner ends, or is
    killed, as POSIX requires for `PTHREAD_MUTEX_STALLED`; before, it was
    unlocked, and the debug builds failed an assertion if the thread ended
    itself. Unlock the mutexes before a thread ends, or use robust mutexes
  - the changes below are in the POSIX layer, which is new in this version;
    they matter only to code which used it during its development
  - `pthread_mutex_unlock()` returns `EPERM`, not success, for a mutex not
    owned by the caller; `pthread_mutex_trylock()` returns `EBUSY`, not
    `EDEADLK`, for an error-checking mutex locked by the caller, and `EAGAIN`
    for a recursive mutex at the limit of its count
  - the waits and the timers until a time of `CLOCK_REALTIME` follow
    `clock_settime()`; `time()` and `gettimeofday()` report this clock, which,
    until it is set, starts from the time of the platform (the host, under
    semihosting, otherwise `rtclock`); `__posix_timespec_to_timestamp()`
    returns, for this clock, ticks since the Epoch
  - `pthread_setschedparam()` places the thread after the threads of its new
    priority, also when the priority is lowered or not changed;
    `timer_create()` with a null event fails with `EINVAL`, instead of
    creating a timer which never notifies; `fdatasync()` is defined
  - `timer_create()` fails with `ENOTSUP` for thread attributes of the
    notification, which were ignored; all the functions of the timers run in
    one thread
  - with `OS_INCLUDE_RTOS_STATISTICS_THREAD_CPU_CYCLES`, the threads have
    CPU-time clocks: `CLOCK_THREAD_CPUTIME_ID` and `pthread_getcpuclockid()`,
    for `clock_gettime()` and `clock_getres()`; they cannot be set, and have
    no timers
  - `SCHED_FIFO` threads have no time slices, and the policy is reported as
    set; before, they ran, and were reported, as `SCHED_RR`
  - `SCHED_OTHER` is accepted, runs as the round robin, and is reported as
    set; `pthread_attr_setschedpolicy()` and `pthread_setschedparam()` fail
    with `ENOTSUP`, not `EINVAL`, for a policy which is not supported
  - `flockfile()`, `ftrylockfile()`, and `funlockfile()` lock the streams of
    newlib; a thread which ends, or is cancelled, while it has a lock leaves the
    stream locked. On a host they are not implemented, and report `ENOSYS`
  - `mlock()`, `munlock()`, `mlockall()`, `munlockall()`, and `<sys/mman.h>`
    are defined, but **not implemented**; they report `ENOSYS`
  - `open()`, `close()`, `read()`, `write()`, `fsync()`, and `fdatasync()`
    are cancellation points; the functions of the C library, like `printf()`,
    are not. A blocked `read()` or `write()` of a character device or of a
    socket is cancelled only if the driver returns `EINTR` when its wait is
    interrupted; a driver which ignores it and waits again spins
  - the layer has `<unistd.h>`, with the macros of the options which it
    provides, and `<limits.h>`, with its limits; `_POSIX_THREADS` and
    `_POSIX_SEMAPHORES` are defined, although the signals of the threads and
    the named semaphores are missing
  - deviation from PSE51: there are 16 keys of thread-specific data by default,
    not the required 128, which would need 1 KB per thread which uses them on a
    32-bit target; define `OS_INTEGER_POSIX_LAYER_KEYS_MAX` for more
  - deviation from PSE51: there is no asynchronous cancellation, and
    `pthread_setcanceltype()` returns `ENOTSUP` for it
  - `sysconf()`, which replaces that of newlib, reports the options and the
    limits; `uname()`, `<sys/utsname.h>`, and `confstr()` are provided, the
    last one without any value
  - the named semaphores, `sem_open()`, `sem_close()`, and `sem_unlink()`, and
    the message queues of `<mqueue.h>` are defined, but **not implemented**;
    they report `ENOSYS`
  - a call of one of the signal functions which newlib declares, but does not
    have, like `sigaction()` or `pthread_kill()`, is a compile error
  - deviation from PSE51: there are no signals, for now
  - deviation from PSE51: the application does not end with `exit(0)` when
    its last thread ends; the system keeps running
  - `pthread_cancel()` accepts the initial thread, which runs `os_main()`;
    it still returns `ENOTSUP` for the threads created with the core API
  - `sem_init()` accepts a `pshared` which is not zero, instead of failing
    with `ENOSYS`; `timer_settime()`, when it disarms a timer, stores the
    interval, and does not reject an invalid one
  - without memory, `pthread_create()` and `timer_create()` fail with
    `EAGAIN`, and `pthread_barrier_init()`, `pthread_rwlock_init()`,
    `pthread_setspecific()`, and the lock functions of a statically
    initialised read-write lock fail with `ENOMEM`; before, they aborted, or
    threw `std::bad_alloc`. The out-of-memory hooks are not called for the
    allocations of these functions
  - for a thread not created with `pthread_create()`, `pthread_self()` returns
    the address of the thread object, and never 0. The data of the layer for
    such a thread is released when it is destroyed, and a later thread at the
    same address does not inherit it; `pthread_join()` of an identifier whose
    thread was already destroyed returns `ESRCH`
  - the destructors of the thread-specific data are also called when a thread
    not created with `pthread_create()` returns, or calls
    `this_thread::exit()`, but not when it is killed; a thread created with
    `pthread_create()` which calls `this_thread::exit()` calls them too, but
    not its cleanup handlers
  - `pthread_attr_setstack()` returns `EINVAL` for a misaligned stack of which
    less than the minimum size remains after the alignment
  - a waiting writer of a read-write lock no longer stops the readers of higher
    priority, nor a thread which already holds the lock for reading
  - `pthread_rwlock_unlock()` of a lock held for reading returns `EPERM` to a
    thread which does not hold it; before, it released the lock of another
    reader
  - the lock functions for reading may fail with `EAGAIN`, without memory to
    record a further reader
  - `pthread_barrier_destroy()` waits for the released threads to leave the
    barrier; before, it released the object which they were still using
  - without memory, a cleanup handler pushed by such a thread is not run by
    `pthread_exit()`
  - a new thread runs only after `pthread_create()` has completed its record,
    even if its priority is higher; its stack is initialised with the
    scheduler locked
  - the routines of different `pthread_once()` controls are no longer
    serialised, and a routine abandoned by a cancellation, or by
    `pthread_exit()`, runs again at the next call
  - a cancelled waiter of a condition variable signals it once more, so another
    waiter may wake up spuriously
  - the cancellation is disabled while a thread terminates
  - `timer_delete()` does not wait for the end of a notification in progress
  - the function of a timer notification may call `pthread_exit()`, without
    stopping the other notifications
  - the first expiration of a relative timer is one tick later, so that it is
    never early
  - sleeps and timers longer than 2^32 - 1 ticks, about 49.7 days at 1000 Hz,
    are no longer shortened to that; an interval as long as this is rounded up
    by a few ticks
- v8.0.0: the architecture dependent code moved to the ports
  - the RTOS requires an architecture port 3.0.0 or later (Cortex-M or
    synthetic POSIX), and these ports require the RTOS 8.0.0; they must
    be updated together, otherwise the compilation fails. The lists of
    source files and of include folders do not change
  - `__reset_hardware()` and `OS_DISABLE_RESET_HARDWARE` were removed; they
    had no effect. To customise the end of the application, redefine
    `os_terminate()`
  - `call_host()`, in `<cmsis-plus/arm/semihosting.h>`, returns `intptr_t`
    instead of `int`
  - `scheduler::current_thread_`, which was public, but not documented, was
    replaced by the function `scheduler::current_thread()`, since with
    several cores there will be a current thread for each core. In the
    thread code, use `this_thread::thread()`
  - for the cross builds, the RTOS defines the functions
    `__cxa_get_globals()`, `__cxa_get_globals_fast()`, and
    `__cxa_guard_*()` of the C++ library, and the `__retarget_lock_*()`
    functions of newlib; an application that already defines them must
    remove its definitions (for the last ones, it can also define
    `OS_EXCLUDE_LIBC_LOCKS`, to keep them)
  - `os_mutex_count_t` is unsigned, as in the C++ API
  - all the `OS_BOOL_RTOS_*` macros require a boolean value, `(true)` or
    `(false)`; before, any definition of
    `OS_BOOL_RTOS_MESSAGE_QUEUE_SIZE_16BITS`,
    `OS_BOOL_RTOS_THREAD_IDLE_PRIORITY_BELOW_IDLE`, or
    `OS_BOOL_RTOS_PORT_CONTEXT_CREATE_ZERO_LR` enabled the option
  - `OS_INCLUDE_NEWLIB_POSIX_FUNCTIONS`, and the header
    `<cmsis-plus/posix-io/c-syscalls-aliases-newlib.h>`, were removed; they
    did not compile since v6.3.14, and were not necessary, since the RTOS
    replaces the functions of newlib that use the `_name()` system calls.
    If the macro is defined, remove it; the standard names are always
    defined
  - the POSIX I/O functions, and `malloc()`, `calloc()`, and `realloc()`, no
    longer set `errno` to zero, as POSIX requires. Test the returned value
    first; `errno` is valid only after a failure. Before calling `readdir()`,
    set `errno` to zero, if the end of the folder must be distinguished from
    an error
  - the POSIX I/O functions return the standard error numbers: `ENOENT`
    instead of `EBADF` from `open()` and `opendir()`, `EMFILE` instead of
    `ENFILE` from `open()` and `accept()`, `ENOTTY` instead of `ESPIPE` from
    the `tc*()` functions, and `ENOTSOCK` instead of `EBADF` from the socket
    functions, if the descriptor is not a socket. `isatty()` returns 0, not
    -1, for an invalid descriptor
  - `thread::cancel()` was removed; it did nothing, but returned
    `result::ok`. To stop a thread, ask it to end with a flag, or with
    `interrupt()`, and then call `join()`; `kill()` destroys it immediately,
    without calling the C++ destructors
  - waking up a thread no longer switches to it if it has the same priority
    as the running thread; the running thread continues until it waits,
    calls `yield()`, or its time slice of one tick expires. A preempted
    thread is resumed before the other threads with its priority, as POSIX
    requires. If a thread must give way after `post()`, call
    `this_thread::yield()`, or use different priorities
  - when a thread waits for a semaphore or a memory pool, `post()` and
    `free()` give the token or the block directly to it; another thread,
    even with a higher priority, can no longer take it before the waiting
    thread runs. A binary semaphore used as a lock by threads which release
    and take it again in a loop now passes between them at each `post()`,
    with a context switch each time; use a mutex for locking
  - when a thread waits to receive from a message queue, `send()` copies the
    message directly into its buffer; when a thread waits to send to a full
    queue, `receive()` puts its message into the queue. Another thread can no
    longer take the message, or the free place, before the waiting thread
    runs. If a receiver is killed after it was given a message, the message
    is sent again, after the messages of the same priority, and it is lost
    if the queue is full; if a sender is killed after its message was put
    into the queue, the message remains there
  - the functions that receive from a message queue require, as `mq_receive()`
    does, a buffer not smaller than the messages of the queue, and return
    `EMSGSIZE` (an assertion failure in the debug builds) otherwise; before,
    they accepted a smaller buffer, and silently truncated the message, and
    refused a larger one. A larger buffer is now accepted, and only the
    message size is written. `osMessageGet()` is adapted, and the programs
    which receive with a size smaller than the message size of the queue must
    use a larger buffer
  - `scheduler::ready_threads_list_` and the variable
    `scheduler::is_reschedule_pending` were removed; the second one is
    replaced by the function `scheduler::is_reschedule_pending()`. The ports
    and the SystemView package must be updated together with the RTOS
  - `mutex::prio_ceiling (prio, old)` no longer fails with `EINVAL` when the
    priority of the caller is higher than the present ceiling, and no longer
    returns `EINTR`, as `pthread_mutex_setprioceiling()` requires; a program
    that relied on these errors must test the priorities itself
  - the robust mutexes work as documented: the thread that locks a mutex whose
    owner terminated receives `EOWNERDEAD`, and owns the mutex; it must call
    `consistent()`, to repair it, and `unlock()`. Before, it received
    `ENOTRECOVERABLE`, or, if it was already waiting, `result::ok`. If the
    mutex becomes unusable, all the waiting threads receive
    `ENOTRECOVERABLE`, not only one
  - `condition_variable::wait()` and `timed_wait()` always return with the
    mutex locked, except for `ENOTRECOVERABLE`; before, they could return
    `EINTR` or `EINVAL` without the mutex
  - the timed functions of the mutexes, semaphores, message queues, memory
    pools, event flags, and thread flags succeed if the object becomes
    available before the waiting thread runs again, even if the deadline
    passed meanwhile; before, they returned `ETIMEDOUT`, or `nullptr` for the
    memory pools
  - the functions that lock a mutex with the `protect` protocol return
    `EINVAL` at once if the priority of the caller is above the ceiling, even
    if another thread owns the mutex; before, they waited first
  - `writev()` stops after the first buffer that was not written completely,
    or that failed, and returns the number of bytes written; the error is
    returned only if nothing was written
  - `rename()` fails with `EXDEV` if the two names are on different file
    systems, and, if `umount()` fails, the file system remains mounted
  - at the end of a block device, `read()` returns the available bytes, or 0,
    and `write()` writes as many bytes as possible, or fails with `ENOSPC`;
    before, both failed with `EINVAL`
- v7.x: two minor changes spotted by GCC 12
  - a name clash between the `file_system()` method and the class;
  the method was renamed to `get_file_system()`
  - a name clash between the unscoped enum `socket` definition and
  the top definition; the definition was changed to a scoped `enum class`

## License

Unless otherwise stated, the content is released under the terms of the
[MIT License](https://opensource.org/licenses/mit),
with all rights reserved to
[Liviu Ionescu](https://github.com/ilg-ul).
