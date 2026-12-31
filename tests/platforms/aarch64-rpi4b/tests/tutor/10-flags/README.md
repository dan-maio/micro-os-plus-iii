# Lesson 10 — Flags: event flags and thread flags

## 1. Theory

### A word of bits to wait on

A semaphore counts, a condition variable waits for a predicate; **flags**
are the simplest signal of all: a word of bits, each meaning "this has
happened". One side **raises** bits, the other **waits** for them:

- for **all** of a set of bits (`a` _and_ `b` _and_ `c`): a join — "start when
  every input is ready";
- or for **any** of them (`a` _or_ `b`): "start when something is ready, and
  look at which".

A wait can **clear** the bits it was waiting for as it returns (_auto-clear_):
then each raise is consumed by exactly one wait, like a binary semaphore per
bit. Without the clear the bits stay set — a _state_ that every later wait
sees at once — until someone clears them explicitly.

Raising is non-blocking and never fails for lack of room, so an interrupt
handler can raise flags. A bit raised twice before anyone waits is still one
bit: flags remember _that_ something happened, not how many times (count with
a semaphore when that matters).

### Two kinds

- **Event flags** are an object of their own: any number of threads may raise
  them, and any number may wait on them. One raise wakes **every** waiter; each
  re-checks its own condition. With auto-clear the first one to run takes the
  bits and the others find them gone and wait again; without it they all
  return.
- **Thread flags** belong to one thread: anyone may raise them, only that
  thread waits on them. They need no shared object — the thread to start is
  the address — which makes them the lightest way to say "your input is
  ready" to one known thread.

### Phases

A computation in phases — produce, then sort, then reduce — is a chain of
dependencies: a phase may start only when all its inputs exist. Flags express
exactly that. Each producer raises its own bit when done; the next phase
waits for _all_ the bits; when it is done it raises the flag of the phase
after it. Nothing polls, and the order holds whatever the priorities and
whichever cores the phases run on.

### Several CPUs

The phases can run on different cores: the producers in parallel, the next
phase on another core, woken by the last bit raised — the raise sends the
cross-core wake-up (lesson 04). The flags make the dependencies explicit, so
running them in parallel does not change the result.

## 2. In µOS++

- `event_flags ef { "name" };` — `ef.raise (mask)` (also from an ISR),
  `ef.wait (mask, &got, mode)`, `ef.try_wait (…)` (`EWOULDBLOCK`),
  `ef.timed_wait (mask, ticks, &got, mode)` (`ETIMEDOUT`), `ef.get (mask,
mode)` (read, and clear if asked), `ef.clear (mask)`.
- Modes: `flags::mode::all`, `flags::mode::any`, `flags::mode::clear` (OR-ed);
  the default for a wait is `all | clear`.
- Thread flags: `th->flags_raise (mask)` (also from an ISR);
  `this_thread::flags_wait (mask, &got, mode)`, `flags_try_wait`,
  `flags_timed_wait`, `flags_get`.
- `micro-os-plus-iii/src/rtos/os-evflags.cpp`, `os-thread.cpp` (thread flags),
  `internal/os-flags.cpp` (the shared mask logic); `raise ()` wakes the waiters
  with `waiting_threads_list::resume_all ()` (`internal/os-lists.cpp`).
- **8.1:** `ef.wait_until (mask, timestamp, &got, mode)` and
  `this_thread::flags_wait_until (mask, timestamp, &got, mode)`.

## 3. The lesson

**`1cpu/main.cpp`.**

- _Part A, phases started by flags._ Four `generate` threads (`normal`)
  each build 18 samples (ids `18·w` … `18·w + 17`, `g_data[]` in the data
  segment) on their own list and raise bit `w` of `g_phases`. `sort`
  (`above_normal`) waits for all four bits (`all | clear`), moves the four
  lists into one and sorts it, then raises thread flag 1 of `max`; `max`
  (`high`) waits on its flag and computes the maximum and the checksum. `max`
  and `sort` are created first and run above the generators, so only the
  flags hold them back. Every phase takes a number from a shared counter when
  it starts and ends, which gives the order.
- _Part B, the semantics._ On one event flags object: `0x1` raised;
  `try_wait (0x3, all)` and `try_wait (0x3, any)`; `get` without clearing;
  `try_wait (0x1, any | clear)`; `timed_wait (0x4, 10)`. Then two waiters
  (`above_normal`) for bit `0x8` and one raise: once with `all | clear`, once
  with `all` only (on a second object), counting how many took the bit and
  what is left. Finally the main thread's own `flags_try_wait (1)`.
- _Part C, from an interrupt._ The second timer (`tutor::second_timer`,
  lesson 03) raises thread flag 1 of a `high` waiter 20 times, every 2 ms; the
  waiter takes each and measures it from its interrupt.

**`4cpu/main.cpp`** first releases cores 1–3, then runs the generators on
cores 1, 2, 3 and 0, `sort` on core 2 and `max` on core 3; the two waiters of
part B on cores 1 and 2; the ISR on core 0 and its waiter on core 2.

- _Part D, one deadline for two waits (8.1)._ Two flags are wanted within 30
  ticks; the first comes after 10, the second never. Both `wait_until ()` calls
  get the same deadline, so the second waits only what is left.

In part C the ISR raises the next flag only when the last was taken: a flag is
one bit, and two raises before a take are one. (Until 8.1 the lesson relied on
the waiter being quick, and on a loaded host it could wait for ever.)

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, _Files in the
build_), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/10-flags/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-evflags.cpp`, `os-thread.cpp`, `internal/os-flags.cpp`, `internal/os-lists.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- `sort` started after all four generators had raised their bit, and got
  `0xf`; `max` started after `sort` had ended and raised its flag; the 72
  sorted samples' checksum and maximum equal `reference (seed, 0, 72)`;
  (4 CPUs) each phase ran on its core;
- with `0x1` raised, `try_wait (0x3, all)` returned `EWOULDBLOCK` and
  `try_wait (0x3, any)` returned `0x1`; without clear the bit stayed, with
  clear it was taken; `timed_wait (0x4, 10)` returned `ETIMEDOUT` after 10
  ticks;
- two waiters and one raise: with `clear` one took the bit (the other after
  a second raise) and nothing was left; without `clear` both took it and the
  bit stayed set; the main thread did not see a flag raised for another
  thread;
- every one of the 20 flags raised by the ISR was taken, each within 1 ms on
  the board (20 ms under QEMU); (4 CPUs) the ISR on core 0, the waiter on
  core 2;
- the two waits with one deadline ended at 30 ticks in all; `flags_wait_until`
  timed out at its deadline;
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
  tutor-10-flags-1cpu-hwd tutor-10-flags-1cpu-qemu \
  tutor-10-flags-4cpu-hwd tutor-10-flags-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-10-flags-1cpu
test/boards/rpi4b/qemu.sh tutor-10-flags-4cpu
test/boards/rpi4b/hw.sh   tutor-10-flags-1cpu 180
test/boards/rpi4b/hw.sh   tutor-10-flags-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 13 s and 15 s
on the board. With one CPU the four generators ran in order and `sort`
started at event 5, after the fourth bit; with four the generators finished
in any order (QEMU: 2 4 3 1) and `sort` still waited for the last one. Each
ISR flag reached its waiter 1 µs after its interrupt on the same core, 2 µs
across cores. See [`RESULTS.md`](RESULTS.md).

### What this lesson found in the kernel

The first run hung in part B, at the first raise for two waiters with
`all | clear`: `raise ()` never returned. It wakes the waiters with
`waiting_threads_list::resume_all ()`, which was `while (resume_one ())`.
The first waiter, above the raiser, ran at once and took the bit; the second
was woken, found the bit gone, and — correctly — linked itself into the same
list again to wait; `resume_all ()` found the list not empty and woke it
again, for ever. Any two waiters on one event that clear it, running above
the thread that raises it, were enough.

`resume_all ()` now moves the waiters of the moment to a local list, under
the interrupt lock, and wakes only those: a thread that waits again goes back
to the real list, which this call no longer looks at. The same fix is in the
Zig kernel (`WaitingThreadsList.resumeAll`). It also serves the other users
of `resume_all ()`: a condition variable's `broadcast ()`, and the reset
paths (a semaphore's or a mutex's re-initialisation, a memory pool's or a
message queue's `reset ()`).
