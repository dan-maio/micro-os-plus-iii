# Lesson 13 — Software timers: one-shot, periodic, callbacks

## 1. Theory

### Time as an event

So far threads have waited _for_ time (`sleep_for`, `timed_wait`). A
**software timer** turns time into an event: after a delay, it **calls a
function** — the callback — once (**one-shot**) or every period
(**periodic**). Hundreds of timers can share the one hardware tick: the
kernel keeps them in a list ordered by expiry and checks the head at every
tick.

### Exact, not drifting

A periodic timer re-arms itself from its _previous expiry_, not from the
moment its callback ran: the _n_-th call is due at `start + n · period`,
exactly. A loop that sleeps for one period after doing its work drifts — it
adds its own run time every turn (lesson 04 measured that drift); a periodic
timer does not.

### Where the callback runs

In µOS++ the callback runs **in the tick interrupt**, on the core that
processes the clock (core 0). That fixes its rules:

- it must be **short** — every other interrupt of that core waits;
- it must **never block**: no `mutex::lock`, no `sleep`, no `wait`; only the
  calls allowed in an ISR — `semaphore::post`, `message_queue::try_send`,
  `event_flags::raise`, a thread's `flags_raise`.

So a timer does not do the work; it _starts_ it: the callback hands a token
— a sample id, an event — to a thread, which does the heavy part at its own
priority.

### One-shot, stop, restart

A one-shot calls back once and is then finished. A running timer can be
**stopped** before it expires (then it never calls back), and restarted,
with the same or another period.

### Several CPUs

The callbacks run on core 0, but the threads they feed can run anywhere:
three workers on cores 1, 2 and 3 waiting on one queue share the work,
each token crossing a core.

## 2. In µOS++

- `timer t { "name", function, arg };` — a one-shot;
  `timer t { "name", function, arg, timer::periodic_initializer };` — a
  periodic timer. `t.start (ticks)` (the period, or the delay of a one-shot),
  `t.stop ()` — `EAGAIN` when the timer is not running (not started,
  stopped, or a one-shot that has fired). `start` and `stop` may not be
  called from an ISR.
- The callback: `void function (void* arg)`, called from the tick interrupt
  (`interrupts::in_handler_mode ()` is true inside).
- `micro-os-plus-iii/src/rtos/os-timer.cpp` (`internal_callback ()`: the
  re-arm from the previous timestamp, then the call),
  `micro-os-plus-iii/src/rtos/os-clocks.cpp` (the tick that walks the list).
- **8.1:** `t.start (first, interval)` — the first expiration after `first`
  ticks, then every `interval`; with an `interval` of 0 a periodic timer expires
  once.

## 3. The lesson

**`1cpu/main.cpp`.**

- _Part A, sampling driven by a periodic timer._ A periodic timer of 5
  ticks; its callback records `sysclock.now ()` and the System Timer's
  microseconds, notes whether it runs in handler mode, and `try_send`s the
  next sample id (0 … 39) to a `message_queue_inclusive<std::uintptr_t, 8>`
  — the queue's messages are at least the size of a pointer. A `worker`
  (`normal`) receives the ids and builds the samples. The main thread waits
  for 40 calls, stops the timer, and sends each worker a stop id.
- _Part C, the cost_ (from the same run): every period's length in
  microseconds, against 5000.
- _Part B, one-shot, stop, restart._ A one-shot of 10 ticks, then
  `stop ()`; the same one-shot started again and stopped after 3 ticks; a
  periodic timer of 4 ticks for 14 ticks, stopped, restarted with 7 for 22.

**`4cpu/main.cpp`** first releases cores 1–3, then runs three workers, on
cores 1, 2 and 3, on the same queue; the callbacks stay on core 0.

- _Part D, a first expiration (8.1)._ `start (3, 10)` on a periodic timer, left
  for 28 ticks; then `start (4, 0)`.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, _Files in the
build_), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/13-timers/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer::now_us ()`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-timer.cpp`, `os-clocks.cpp`, `os-mqueue.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- 40 callbacks, each exactly 5 ticks after the last, 200 ticks in all from
  the start; every one in handler mode, none of its sends refused; every
  sample built once, the sorted checksum equal to `reference (seed, 0, 40)`;
  (4 CPUs) the callbacks on core 0, the workers on cores 1, 2 and 3, each
  with a share;
- every period within 100 µs of 5 ms on the board (20 ms under QEMU);
- the one-shot called back once, 10 ticks after its start, and `stop ()`
  then returned `EAGAIN`; stopped after 3 ticks it returned `ok` and never
  called back; the periodic timer called back 3 times in 14 ticks at 4, and
  3 times in 22 at 7;
- `start (3, 10)` called back at +3, +13 and +23 ticks; `start (4, 0)` once,
  after which `stop ()` returned `EAGAIN`;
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
  tutor-13-timers-1cpu-hwd tutor-13-timers-1cpu-qemu \
  tutor-13-timers-4cpu-hwd tutor-13-timers-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-13-timers-1cpu
test/boards/rpi4b/qemu.sh tutor-13-timers-4cpu
test/boards/rpi4b/hw.sh   tutor-13-timers-1cpu 180
test/boards/rpi4b/hw.sh   tutor-13-timers-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-23): 12 s and 14 s
on the board. On the board every period measured exactly 5000 µs — no
jitter at all, since the 1 ms tick is re-armed against an absolute compare
value (the clock fix of lesson 04's time); under QEMU −204 … +41 µs (one
CPU) and −293 … +188 µs (four). With
four CPUs the 40 samples split 14 / 13 / 13 over cores 1–3. See
[`RESULTS.md`](RESULTS.md).
