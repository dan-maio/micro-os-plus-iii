# Lesson 20 — POSIX: the same objects by their standard names

New in the course for µOS++ 8.1. It needs lessons 02, 05, 07, 09 and 13.

## 1. Theory

### One interface, many systems

POSIX (IEEE Std 1003.1) names the objects of the earlier lessons in a way that
other systems share: `pthread_create ()`, `pthread_mutex_lock ()`,
`sem_wait ()`, `timer_settime ()`. A program written against those names can be
compiled for Linux and for this board. What it gives up is what the standard
does not cover: affinity to a core, a semaphore with a maximum, a mutex that is
not interruptible, allocation from a chosen memory resource.

### Differences to know

| Subject             | µOS++ native API                                       | POSIX                                                                 |
| ------------------- | ------------------------------------------------------ | --------------------------------------------------------------------- |
| Errors              | returned (`result_t`)                                  | `pthread_*` return them; `sem_*`, `timer_*` return -1 and set `errno` |
| Timeouts            | relative (`timed_*`) or absolute (`*_until`), in ticks | absolute, in a `timespec` on a named clock                            |
| A thread's priority | in the attributes, always used                         | used only with `PTHREAD_EXPLICIT_SCHED`; otherwise the creator's      |
| A timer's function  | in the tick interrupt; may not block                   | `SIGEV_THREAD`: in a thread; may block                                |
| Ending a thread     | it returns, or `kill ()`                               | also `pthread_cancel ()`, at a cancellation point                     |

### Which clock

`CLOCK_REALTIME` is the time of day, and can be set: a deadline on it moves when
somebody corrects the clock. `CLOCK_MONOTONIC` only counts. Timeouts belong on
the second one: `sem_clockwait ()` names it in the call, and a condition variable
gets it from `pthread_condattr_setclock ()` when it is created.

### Cancellation

A cancelled thread does not stop where it is, but at the next **cancellation
point**: a call that may block, such as `sem_wait ()`. On the way out it runs the
handlers it has pushed (`pthread_cleanup_push ()`) and the destructors of its
thread-specific values, so that locks and memory can be given back.

## 2. In µOS++

- The POSIX layer is in `rtos/src/posix-layer/`; each POSIX object holds a native
  one. It is compiled when `OS_INCLUDE_POSIX_LAYER` is defined, with the CMake
  libraries `micro-os-plus::iii-posix-layer` and
  `micro-os-plus::iii-posix-layer-standard` (its `<pthread.h>`,
  `<semaphore.h>`, ...).
- This lesson's build (`tests.cmake`) also defines `_POSIX_C_SOURCE` and
  `_GNU_SOURCE`, without which newlib hides `sigevent` under a strict `-std`,
  and `OS_INTEGER_RTOS_MIN_STACK_SIZE_BYTES`, the port's 2048 bytes, which the
  layer's `types.h` may otherwise read too early.
- **Not implemented:** the message queues. `mq_open ()` and the others return -1
  with `errno` `ENOSYS`; use `message_queue` (lesson 11). There are no signals
  either: a timer notifies with `SIGEV_THREAD` or not at all.
- All the timers' functions run in one thread, created with the first timer and
  kept: a function that blocks delays the others.

## 3. The lesson

- _Part A, threads and a mutex._ Four pthreads push 100 samples each on one list
  under a pthread mutex, and return their count through `pthread_join ()`. An
  errorcheck mutex returns `EDEADLK` and `EPERM`.
- _Part B, semaphores._ 200 items through a buffer of 8 slots. `sem_trywait ()`
  on an empty semaphore: -1 and `EAGAIN`; `sem_clockwait ()`: -1 and `ETIMEDOUT`
  after 20 ms.
- _Part C, a condition variable_ on `CLOCK_MONOTONIC`: a predicate that comes
  true after 10 ms, and one that never does.
- _Part D, a timer:_ first after 5 ms, then every 10; its function posts a
  semaphore and notes that it is not in handler mode.
- _Part E, cancellation_ of a thread blocked in `sem_wait ()`.
- _Part F, the limits:_ `mq_open ()` returns `ENOSYS`; and the main thread, which
  the layer did not create, has the same priority seen from both APIs.

`4cpu/main.cpp` first releases cores 1–3 and pins one worker of part A to each
core. POSIX has no portable call for that, so each worker sets its own affinity
with the native API: a pthread here is a µOS++ thread.

The console and `check ()` are the course's own.

### Files in the build

This lesson's `main.cpp`, `tutor/common/tutor.cpp`, the board, the port and the
kernel as in lesson 01, and `rtos/src/posix-layer/*.cpp`.

## 4. The test

PASS when, in both versions:

- the four threads returned 400 pushes, all in the list, with the reference's
  checksum and maximum; (4 CPUs) one on each core;
- the 200 items came in order, and the semaphores ended at 8 and 0;
- the errors were those above, in the return value or in `errno` as POSIX says;
- the timeouts ended at their absolute time (2 ms late at most on the board);
- the timer's function ran after 5 ms and for the 4th time after 35, in a thread;
- the cancelled thread returned `PTHREAD_CANCELED`, its cleanup handler and its
  destructor having run once each;
- `mq_open ()` returned -1 with `ENOSYS`;
- the heap is back to the level it had once the layer's own thread existed;
  (4 CPUs) cores 1–3 joined.

## 5. Running it

From `rtos/tests`, with the configuration set up and built:

```sh
C=aarch64-rpi4b-cmake-gcc-debug
export PATH=$PWD/xpacks/.bin:$PWD/build/$C/xpacks/.bin:$PATH
ctest --test-dir build/$C -V -R 'tutor-20-posix-.*-qemu$'  # QEMU
ctest --test-dir build/$C -V -R 'tutor-20-posix-.*-hwd$'   # the board
```
