# Lesson 14 — Interrupts: handlers, what they may call, latency

## 1. Theory

### An interrupt handler is not a thread

A device raises an interrupt; the core stops the running thread wherever
it is, saves just enough, and runs the **interrupt service routine** (ISR).
The ISR has no stack of its own to wait on, no priority among the threads,
and the thread it interrupted cannot run until it returns. That gives the
rules:

- **never block**: no `mutex::lock`, no `sleep_for`, no `wait`, no `join` —
  in µOS++ these assert in a debug build (`EPERM` in a release one);
- **be short**: other interrupts of the same priority, and every thread of
  that core, wait;
- **hand the work over**: the ISR does the minimum (read the device, record
  the time), then wakes a thread with an **ISR-safe** call —
  `semaphore::post`, `message_queue::try_send`, `event_flags::raise`, a
  thread's `flags_raise` — and that thread does the rest at its own
  priority (lessons 07, 10, 11 used each of them).

A software timer's callback (lesson 13) is an ISR too: it runs in the tick
interrupt, under the same rules.

### Data shared with an ISR

A variable written by an ISR and by a thread — or by two ISRs — is shared
data, and the protection is the **interrupt** critical section of lesson
08: the scheduler lock does not stop an ISR. On one CPU a handler cannot be
interrupted by the thread it races; on several, the thread may run on
another core at the same instant, so the handler takes the section too —
and on an SMP kernel that section also holds the **kernel spinlock**.

### Latency

The **interrupt latency** is the time from the moment an interrupt is due
to the moment its handler runs. It is near zero — unless interrupts are
masked when it falls due: then it waits for the end of the masked stretch.
So every interrupt critical section adds its length to the worst-case
interrupt latency of its core. The **thread latency** follows: the time from
the handler's post to the woken thread running.

### Several CPUs: one core's mask, everyone's spinlock

Masking is per core: core 0's interrupt section does not mask core 1's
interrupts. But the section also holds the kernel spinlock, and the other
cores need it too — not only their handlers that take the section, but
their **schedulers**: every reschedule takes the kernel spinlock. A core
reschedules at its tick, and an idle core after every interrupt that wakes
it. So while core 0 holds an interrupt section:

- a busy thread on core 1 keeps running, and core 1's interrupts are
  served — until core 1's next tick, when its scheduler waits for the lock
  with its interrupts masked;
- a handler on core 1 that takes the interrupt section waits at once;
- an idle core 1 stops at the first interrupt.

A long interrupt section on one core is therefore felt on every core, within
a tick. Keep them a few microseconds long.

## 2. In µOS++

- `interrupts::in_handler_mode ()` — true in an ISR or a timer callback.
- ISR-safe: `semaphore::post ()`, `message_queue::try_send ()`,
  `event_flags::raise ()`, `thread::flags_raise ()`, `memory_pool::try_alloc
  ()` / `free ()`; never a call that may wait.
- `interrupts::critical_section ics;` (lesson 08): IRQs masked on the core and
  the kernel spinlock `_smp_klock` held.
- The board: `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/rtos/port_isr.cpp`
  (`port_isr_handler`: acknowledge, the tick, `port_external_irq_handler`,
  end of interrupt, the switch if one is pending),
  `micro-os-plus-iii-aarch64/src/rtos/os-core.cpp` (`switch_stacks`: takes
  `_smp_klock`).
- The second interrupt: `tutor::second_timer` (lesson 03), the core's CNTV
  timer, PPI 27 — armed on, and interrupting, the core that calls `start
  ()`. (The plan named the System Timer's C1, an interrupt the GIC could
  route to any core; QEMU's raspi4b does not wire it, so the lesson routes
  CNTV instead, by arming it from a thread pinned to each core.)

## 3. The lesson

**`1cpu/main.cpp`.**

- *Part A, two interrupt sources and one counter.* A periodic software timer
  of 2 ticks (100 calls, in the tick interrupt) and the second timer every
  1.5 ms (130 calls) each add one to `g_counter` inside an interrupt critical
  section, count their own adds, note whether they run in handler mode, and
  post their own counting semaphore; a `high` waiter takes each semaphore's
  posts. Meanwhile the main thread adds 2000, each in an interrupt critical
  section, 50 µs apart.
- *Part B, the latency.* The second timer every 1 ms, 50 times; its handler
  records the System Timer's microseconds and posts a `high` waiter, which
  records its own. The first interrupt is the reference: the *i*-th is due
  `i` ms after it, and its latency is its time minus that. Once free; once
  with the main thread holding an interrupt critical section from 0.5 ms to
  1.3 ms after each interrupt — over the next due time, by 0.3 ms.

**`4cpu/main.cpp`** first releases cores 1–3; in part A the interrupts run
on core 0, the 2000 adds in a thread on core 3, the waiters on cores 1 and
2; in part B the waiter on core 2. And **part C**:

- the second timer armed, 20 ms each, by a `router` thread pinned to core
  1, 2 and 3 in turn: the handler counts its runs and the cores it ran on;
- on core 1, every 100 µs, while core 0 holds an interrupt critical section
  that starts 0.3 ms after a tick: 0.5 ms long, with a plain handler (it
  takes no lock); 2.5 ms long, the same; 0.5 ms, with a handler that takes
  the interrupt critical section itself. The router **waits busy** meanwhile,
  so that core 1 is not idle (idle, it would reschedule after its first
  interrupt and stall there).

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/14-interrupts/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, `include/cmsis-plus/rtos/port/os-inlines.h`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-timer.cpp`, `os-semaphore.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- the counter equals 100 + 130 + 2000 = 2230; every timer callback and
  every second-timer handler ran in handler mode; every post was taken;
  (4 CPUs) the interrupts on core 0, the adder on core 3, the waiters on
  cores 1 and 2;
- free, every interrupt within 30 µs of its due time and its thread within
  30 µs of it on the board (20 ms under QEMU); held, the interrupt late by
  250 … 330 µs — the rest of the critical section — and its thread still
  within 30 µs of it;
- (4 CPUs) the handler ran on core 1, 2 and 3 as armed; with core 0 in a 0.5
  ms interrupt section, core 1's plain handler ran inside it, while one that
  takes the section ran 0 times inside and resumed after; on the board,
  during a 2.5 ms section the plain handler ran fewer than 20 of its 25
  times — core 1 stalled at its tick;
- the heap is back to its level; (4 CPUs) cores 1–3 joined.

## 5. Running it

As lesson 01 (see `../01-bring-up/README.md`, *Running it*), with this
lesson's names; from `micro-os-plus-iii/tests`:

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-14-interrupts-1cpu-hwd tutor-14-interrupts-1cpu-qemu \
  tutor-14-interrupts-4cpu-hwd tutor-14-interrupts-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-14-interrupts-1cpu
test/boards/rpi4b/qemu.sh tutor-14-interrupts-4cpu
test/boards/rpi4b/hw.sh   tutor-14-interrupts-1cpu 180
test/boards/rpi4b/hw.sh   tutor-14-interrupts-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 11 s and 17 s
on the board. No update lost (2230). On the board the interrupt was 0 µs
late free and 302 µs late behind the 0.8 ms section — the 0.3 ms that was
left of it — and its thread 2–5 µs behind it either way. With four cores,
core 1's plain handler ran 3–5 times inside core 0's 0.5 ms section and no
more inside the 2.5 ms one (core 1 stalled at its tick), while a handler
taking the section ran 0 times inside and 23 after. See
[`RESULTS.md`](RESULTS.md).

### What this lesson found

The first four-CPU version claimed that core 0's interrupt section leaves
core 1's interrupts free. On the board core 1's handler did not run at all:
core 1 was idle, its idle thread rescheduled after the first interrupt, and
rescheduling waits for the kernel spinlock core 0 held. Even a busy core 1
stops at its next tick, for the same reason. The lesson now shows all three
cases, and the router stays busy so that the first can be seen.
