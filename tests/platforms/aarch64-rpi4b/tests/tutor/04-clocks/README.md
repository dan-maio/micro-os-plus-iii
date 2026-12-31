# Lesson 04 — Clocks: sysclock, hrclock, rtclock, and periodic threads

## 1. Theory

### Time in an RTOS

An RTOS keeps time with a periodic interrupt, the **tick**: a hardware
timer interrupts every *T* (here 1 ms) and the kernel adds one to a counter.
Every timed service is expressed in ticks: "sleep for 100 ms" is "make me
ready again 100 ticks from now", "wait at most 5 ms for this semaphore" is a
timeout of 5 ticks. The tick is the kernel's unit of time: nothing that the
kernel schedules can be finer than it.

Two other clocks complete the picture:

- a **high-resolution clock**, the hardware counter behind the tick read
  directly — here the ARM generic timer, 54 MHz on the Pi 4: about 18 ns per
  count, fine enough to *measure* code that lasts microseconds;
- a **real-time clock**, in seconds, for the time of day (here simulated
  from the tick: one second every 1000 ticks).

### What a clock must guarantee

- **Monotonic**: it never goes back. A timestamp taken later is never
  smaller.
- **The right rate**: one second of the clock is one second of real time. A
  tick that loses a little time at every interrupt loses it for ever: a
  timer re-armed "one period from now" inside its interrupt handler adds the
  handler's entry latency to every period, and the clock runs slow. The
  timer must be re-armed on an **absolute** grid: "the next compare is one
  period after the last one", whatever the handler's latency.
- **One origin**: a clock's "now" and the timestamps its sleeps are measured
  against must count from the same zero, or "sleep until now + 100 ms" sleeps
  for some other time.

### Sleeping: relative and absolute

A thread that must run every 100 ms can write either

```
for (;;) { work (); sleep_for (100); }        // relative
for (next = now (); ; ) { sleep_until (next += 100); work (); }   // absolute
```

The relative loop's period is *work + 100*: it drifts by the work's length
(and by every delay before the sleep) at every period, and the error grows
without bound. The absolute loop's period is exactly 100 on average: each
wake is computed from the previous **deadline**, not from the time the
thread got round to sleeping; a late wake is not passed on to the next
one. A periodic task — a control loop, a sampler — is always written the
absolute way.

The cost of the tick is its **resolution**: a sleep ends on a tick, so
"sleep for *n*" lasts between *n−1* and *n* tick periods from the call (the
call can come anywhere inside a tick period); "sleep until the tick *t*"
ends exactly on that tick.

### Measuring with the high-resolution clock

To time a piece of code: read the counter before and after, subtract, and
divide by the counter's frequency. The first run of a piece of code is
usually slower (cold caches, branch predictors); a measurement takes the
best of several runs. Under an emulator the counter follows the host's
clock, and short intervals mean little.

### Several CPUs

The kernel has **one** time: core 0's tick advances the clocks; the other
cores' ticks only make them reschedule. A thread on core 2 that sleeps until
tick *t* is woken by core 0's tick interrupt, which makes it ready and sends
core 2 an inter-processor interrupt. So the wake on another core is as
exact, in ticks, as on core 0, with a few microseconds more of latency.
Every core reads the same counters: the generic timer's count is common to
all cores.

## 2. In µOS++

- `sysclock` (`clock_systick`): ticks, `clock_systick::frequency_hz` =
  1000; `now ()`, `sleep_for (ticks)`, `sleep_until (timestamp)`.
- `hrclock` (`clock_highres`): cycles of the generic timer,
  `input_clock_frequency_hz ()`; `now ()` reads the hardware counter
  (`port::clock_highres::hardware_counter ()`), `steady_now ()` the count the
  kernel advances by `cycles_per_tick ()` at every tick; its sleeps are
  measured against the latter.
- `rtclock` (`clock_rtc`): seconds, advanced by `os_rtc_handler ()` every
  1000 ticks (`micro-os-plus-iii/src/rtos/os-clocks.cpp`).
- `clock::timestamp_t` (64 bits), `clock::duration_t` (32 bits).
- The tick: `os_systick_handler ()`, called from the board's dispatcher on
  core 0 only (`test/boards/rpi4b/src/rtos/port_isr.cpp`), the timer re-armed
  by `timer_arm::rearm_1ms ()` (`test/boards/rpi4b/src/timer_arm.cpp`).

### The fixes this lesson brought

Writing this lesson found four faults, three in the port's clocks
(`micro-os-plus-iii-aarch64`) and one in the kernel's SMP scheduler
(`micro-os-plus-iii`), all fixed before the lesson was finished (see
`RESULTS.md` for the measurements):

1. **The tick lost time.** The interrupt re-armed the timer one period from
   *now* (`CNTP_TVAL = freq/1000`), adding its own latency to every tick:
   under QEMU 5000 ticks took 5.21 s. Now `rearm_1ms ()` moves the compare
   one period after the last (`CNTP_CVAL += period`); a late tick is caught
   up at once.
2. **`hrclock` had two origins.** `now ()` was the raw counter (counting
   since power-on) while its sleeps were measured against the tick-driven
   count (since the tick started): `hrclock.sleep_until (now () + 100 ms)`
   slept 391 ms. Now `hardware_counter ()` counts from core 0's tick origin
   (`timer_arm::hr_base ()`), and at tick *k* both read *k* ·
   `cycles_per_tick ()`.
3. **The frequency was recalibrated by every core.** `port_sys_init ()`
   runs on each core and recalibrated the counter's frequency against the
   System Timer each time, so `cycles_per_tick ()` could change while cores
   started. Now it is calibrated once, and CNTFRQ — exact when the firmware
   set it — is preferred whenever it is within 1 % of the calibration.
4. **A thread made ready for another core waited for that core's tick.**
   `thread::resume ()` (`micro-os-plus-iii/src/rtos/os-thread.cpp`) sends a
   reschedule IPI to an eligible core when the waking core is not in the
   thread's affinity — but the code was guarded by
   `OS_INTEGER_RTOS_PORT_NCPU`, which no port defines, so the IPI was never
   sent: a thread on core 1 woken by core 0's tick ran up to 1 ms later, at
   core 1's own next tick (781 µs every time under QEMU, 0.86 ms on the
   board). The guard is now `OS_USE_SMP_SCHEDULER && OS_NCPU > 1`.

## 3. The lesson

The unit of work and the samples are the base's; the new subject is time.

**`1cpu/main.cpp`.**

- *Part A, the three clocks.* 20000 reads in a row of `sysclock` and
  `hrclock`: neither goes back. A `sysclock.sleep_for (5000)` measured with
  all three counters — `sysclock`, `hrclock` and the BCM2711 System Timer,
  an independent 1 MHz counter (`second_timer::now_us ()`): 5000 ticks, and
  both kernel clocks within 200 µs of the System Timer. `hrclock.sleep_until
  (now () + 100 ms)` lasts 100 ms (plus at most one tick), and `now () −
  steady_now ()` is less than two ticks. From the start of a second
  (`rtclock.sleep_for (1)`), 2500 ticks later `rtclock` has advanced by
  exactly 2.
- *Part B, timing with `hrclock`.* The insertion sort of 18, 72 and 288
  samples (in the data segment, `g_sort[]`), each the best of 5 runs, in
  cycles and µs; every result exact, and the time growing with the size
  (about ×16 for ×4 the samples: the sort is quadratic).
- *Part C, periodic threads.* Two samplers, each doing 2 ms of work per
  period, 20 periods of 100 ticks, both starting on the same tick, over a
  `load` thread at `low` that never blocks: `absolute` (`high`) sleeps until
  `next += 100`, `relative` (`above_normal`) sleeps for 100 after its work.
  The checks: every absolute wake exactly on `start + 100·i`, its 20 wakes
  spanning exactly 1900 ticks, each within 200 µs of an ideal 100 ms grid
  measured with the System Timer; the relative one spanning at least 19 ×
  101 ticks (it drifts, by about the work's 2 ticks every period); the load ran in the gaps. As in lesson 03, main
  waits on a `done` semaphore and stops the load before joining.

**`4cpu/main.cpp`** first releases cores 1–3. Part A then also measures
from a thread pinned to core 1 (monotonic there, and `hrclock`'s sleep as
exact); the main thread prints and checks what it measured, since on the
board only core 0's console lines reach the semihosting log.
Part B is unchanged. In part C there are three absolute samplers, pinned to
cores 1, 2 and 3, all on the same grid, the relative one on core 0, and a
load on every core: core 0's tick must wake threads on the three other
cores, and every absolute wake on every core must land on exactly its tick.

Under QEMU (`on_hardware` false) the time bounds are 20 ms instead of 200 µs
and the "time grows with the size" check of part B is skipped: QEMU's
counter follows the host's clock and cannot resolve a sort of a few
microseconds.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/04-clocks/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii/src/rtos/os-thread.cpp` — `thread::resume ()` and its cross-core IPI
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer::now_us ()`, `on_hardware`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp` — the timer started on each core, `timer_arm.cpp` — the calibration, `start_1ms ()`, `rearm_1ms ()`, `hr_base ()`, `rtos/port_isr.cpp` — the tick, `smp.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/include/timer_arm.hpp`, `include/cmsis-plus/rtos/port/os-inlines.h` — `clock_highres`, `src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-clocks.cpp` — the three clocks and the tick handler, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- `sysclock` and `hrclock` are monotonic (on core 0; with four CPUs on core
  1 too);
- `sleep_for (5000)` slept 5000 ticks, and `sysclock` and `hrclock` kept the
  System Timer's time within 200 µs (QEMU 20 ms);
- `hrclock.sleep_until (now () + 100 ms)` lasted 100 ms (+1 tick), and
  `hrclock.now ()` is within two ticks of its steady count;
- `rtclock` advanced 2 s in 2.5 s from the start of a second;
- the three sorts are exact (and, on the board, their time grows with the
  size);
- every absolute sampler (one; with four CPUs three, on cores 1–3) woke
  exactly on its ticks (under QEMU at most one tick late), spanning 1900
  ticks, within 200 µs (QEMU 20 ms) of the ideal grid; the relative one
  drifted by at least a tick per period; the load ran;
- the heap is back to its level.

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
  tutor-04-clocks-1cpu-hwd tutor-04-clocks-1cpu-qemu \
  tutor-04-clocks-4cpu-hwd tutor-04-clocks-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-04-clocks-1cpu
test/boards/rpi4b/qemu.sh tutor-04-clocks-4cpu
test/boards/rpi4b/hw.sh   tutor-04-clocks-1cpu 180
test/boards/rpi4b/hw.sh   tutor-04-clocks-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-22): 26 s and 31 s
on the board. With the fixes the board's clocks agree to the microsecond —
5000 ticks are 5 000 000 µs of the System Timer, `hrclock` 4 999 999 µs —
`hrclock.sleep_until (now () + 100 ms)` lasts 100.1–100.9 ms on core 0 and
on core 1, and the absolute samplers wake exactly on their ticks with 1–3 µs
of jitter, on core 0 and on cores 1–3 alike; the relative sampler drifts 38
ticks in 20 periods. See [`RESULTS.md`](RESULTS.md) for the consoles and the
measurements before the fixes.
