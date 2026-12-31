# Lesson 07 — Semaphores: counting resources, a bounded buffer, a post from an interrupt

## 1. Theory

### A counter that threads can wait on

A **semaphore** is a counter with two operations: **post** adds one, and
**wait** takes one — or, when the counter is zero, blocks the thread until
somebody posts. Unlike a mutex it has **no owner**: any thread may post it,
and so may an interrupt handler, because post never blocks. That makes it
the natural way to _signal_ — "something happened", "a slot is free", "data
is ready" — rather than to protect.

- A **counting** semaphore counts resources: its value is how many are
  available, up to a maximum.
- A **binary** semaphore is one with a maximum of 1: a flag, set by a post,
  cleared by a wait. A second post before a wait is lost (refused).

### The bounded buffer

The classic producer/consumer: a producer makes items, a consumer uses them,
and a buffer of **N** slots lies between them, so that each can run at its
own pace without losing items and without unbounded memory. Two counting
semaphores make it work:

- `slots`, starting at N: the producer waits on it before filling a slot,
  the consumer posts it after emptying one;
- `items`, starting at 0: the consumer waits on it before emptying a slot,
  the producer posts it after filling one.

When the buffer is full the producer blocks on `slots` — **back-pressure**:
a fast producer is slowed down to the consumer's pace, never more than N
items are in flight. When it is empty the consumer blocks on `items`. The
ring's two indices are shared data; a binary semaphore used as a lock (or a
mutex) guards them.

### Waiting with a limit, and the errors

`try_wait` takes it only if the counter is above zero (otherwise
`EWOULDBLOCK` at once); `timed_wait (t)` waits at most `t` ticks
(`ETIMEDOUT`); a post at the maximum is refused (`EAGAIN`).

### From an interrupt

An ISR must not block, so it cannot take a mutex — but it can post a
semaphore. This is the standard way an interrupt hands work to a thread
(lesson 03 used it): the ISR posts, a thread waiting on the semaphore runs
the work. A counting semaphore keeps every post, even when the thread falls
behind; a binary one would merge posts that come before the thread waits.

### Several CPUs

The producer and the consumer on two cores run **at the same time**: every
post wakes a thread on the other core (the cross-core IPI of lesson 04). The
buffer then rarely fills: the consumer is not waiting for the CPU, only for
data.

## 2. In µOS++

- `semaphore_counting sem { "name", max, initial }`,
  `semaphore_binary sem { "name", initial }`.
- `sem.post ()` (allowed in an ISR; `EAGAIN` at the maximum), `sem.wait ()`,
  `sem.try_wait ()` (`EWOULDBLOCK`), `sem.timed_wait (ticks)` (`ETIMEDOUT`),
  `sem.value ()`. (In newlib `EWOULDBLOCK` and `EAGAIN` are the same number.)
- `micro-os-plus-iii/src/rtos/os-semaphore.cpp`.
- **8.1:** `sem.wait_until (timestamp)`, an absolute deadline; and `post ()`
  with a thread waiting hands it the token: `value ()` stays 0.

## 3. The lesson

**`1cpu/main.cpp`.**

- _Part A, the pipeline._ `producer` (`above_normal`) builds 400 samples
  (ids 0 .. 399, `g_items[]` in the data segment) and passes a pointer to
  each through `g_ring[8]`, with `g_slots` (counting, 8), `g_full` (counting,
  starting at 0) and `g_ring_lock` (binary) around the indices; it counts
  the times it found the buffer full (a `try_wait` that failed before the
  `wait`) and the most items ever in flight. `consumer` (`normal`) takes
  them, checks each id is the next one and its seal intact, and pushes it on
  its own list. Because the producer runs above the consumer, it fills the
  buffer until it blocks: exactly 8 in flight.
- _Part B, the semantics._ A counting semaphore of maximum 3: 3 posts, a 4th
  `EAGAIN`, value 3; 3 `try_wait`s, a 4th `EWOULDBLOCK`; `timed_wait (10)`
  `ETIMEDOUT` after 10 ticks. A binary semaphore: post, then a second post
  `EAGAIN`.
- _Part C, from an interrupt._ The second timer (`tutor::second_timer`,
  lesson 03) posts `g_irq_sem` 50 times, every 2 ms, from its ISR; a `high`
  waiter takes the 50 and measures each from its interrupt.

**`4cpu/main.cpp`** first releases cores 1–3, then runs the producer on
core 1 and the consumer on core 2 (part A), and in part C the waiter on
core 2 while the ISR runs on core 0 (the main thread starts the timer on
its own core): every wake-up crosses cores.

- _Part D, the hand-off and the deadline (8.1)._ A `below_normal` thread waits;
  the main thread posts and at once calls `try_wait ()`: `EWOULDBLOCK`, since
  the token already belongs to the waiter. Before 8.1 the poster could take it
  back. Then ten rounds of 3 ticks of work and a wait: `timed_wait (10)` makes
  each round 13 ticks, `wait_until (t0 + i * 10)` keeps it at 10.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, _Files in the
build_), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/07-semaphores/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-semaphore.cpp`; `os-thread.cpp` — `resume ()` and its cross-core IPI; and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- all 400 samples were consumed, in order, their seals intact, and the
  consumed list's sorted checksum equals `reference (seed, 0, 400)`;
- (1 CPU) the buffer filled to exactly 8 and the producer had to wait;
  (4 CPUs) never more than 8 in flight;
- the counting semaphore refused a post beyond 3 (`EAGAIN`) and a
  `try_wait` at zero (`EWOULDBLOCK`); `timed_wait (10)` timed out after 10
  ticks; the binary semaphore refused a second post;
- every one of the 50 posts from the ISR was taken, each within 1 ms on the
  board (20 ms under QEMU); the ISR ran on core 0 (4 CPUs: the waiter on
  core 2);
- the poster's `try_wait` returned `EWOULDBLOCK` and the waiter got the token;
  ten relative rounds took at least 130 ticks, ten absolute ones 100 (101 at
  most on the board);
- the heap is back to its level; (4 CPUs) cores 1–3 joined.

## 5. Running it

As lesson 01 (see `../01-bring-up/README.md`, _Running it_), with this
lesson's names; from `micro-os-plus-iii/tests`:

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-07-semaphores-1cpu-hwd tutor-07-semaphores-1cpu-qemu \
  tutor-07-semaphores-4cpu-hwd tutor-07-semaphores-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-07-semaphores-1cpu
test/boards/rpi4b/qemu.sh tutor-07-semaphores-4cpu
test/boards/rpi4b/hw.sh   tutor-07-semaphores-1cpu 180
test/boards/rpi4b/hw.sh   tutor-07-semaphores-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 12 s and 13 s
on the board. With one CPU the buffer held 8 and the producer found it full
392 times; with four, at most 2 were in flight and it was never full — the
consumer, on its own core, keeps up. Every ISR post was taken, 2 µs after
its interrupt on the same core, 3 µs across cores. See
[`RESULTS.md`](RESULTS.md).
