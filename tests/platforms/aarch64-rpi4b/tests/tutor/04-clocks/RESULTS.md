# Lesson 04 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-04-clocks-1cpu` | PASS | PASS, 26 s |
| `tutor-04-clocks-4cpu` | PASS | PASS, 31 s |

Run on 2026-10-22, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's). Under QEMU the
four-CPU version passed seven runs in a row, and the whole QEMU suite (25
tests) passed with the fixes below.

## What the lesson found, and the fixes

Writing this lesson found four faults. All are fixed; the measurements:

| | Before | After (board) |
|---|---|---|
| 5000 ticks, measured with the System Timer | 5 210 949 µs (QEMU) | 5 000 000 µs |
| `hrclock.sleep_until (now () + 100 ms)` | 390 829 µs (QEMU) | 100 126 µs (core 0), 100 899 µs (core 1) |
| `hrclock.input_clock_frequency_hz ()` under QEMU (CNTFRQ 62.5 MHz) | 62 481 109 (calibrated, by every core) | 62 500 000 |
| Wake of a thread on core 1 by core 0's tick: `now − steady_now` | 781 µs every time (QEMU), 0.86 ms (board) | 157 cycles = 2.9 µs (board) |

1. **The tick lost time** — the interrupt re-armed the timer one period from
   *now* (`CNTP_TVAL`): every tick lasted 1 ms plus the handler's entry
   latency. Fixed in `test/boards/rpi4b/src/timer_arm.cpp` (and the
   rpi-zero-2w's): `rearm_1ms ()`, `CNTP_CVAL += period`.
2. **`hrclock` had two origins** — `now ()` the raw counter since power-on,
   its sleeps the tick-driven count since the tick started. Fixed in
   `include/cmsis-plus/rtos/port/os-inlines.h`: `hardware_counter ()` counts
   from core 0's tick origin (`timer_arm::hr_base ()`).
3. **The frequency was recalibrated by every core** (`port_sys_init ()` runs
   on each), so `cycles_per_tick ()` could change while cores started; and
   the 50 ms calibration is off by a few hundred ppm under QEMU. Fixed in
   `timer_arm::init ()`: once, and CNTFRQ preferred when within 1 %.
4. **The cross-core IPI of `thread::resume ()` was never sent** — its code
   was guarded by `OS_INTEGER_RTOS_PORT_NCPU`, which no port defines. A
   thread made ready for another core (by the tick, a semaphore, ...) waited
   for that core's own tick. Found by the four-CPU board run: its first
   version failed `hrclock.sleep_until (now + 100 ms) lasted 100 ms (core
   1)` with 101 560 µs and `now − steady_now = 46 461 cycles`. A probe under
   QEMU then showed the 781 µs, and the semaphore post from core 0 to a
   waiter on core 1 taking ~300 µs (now 9–80 µs, QEMU). Fixed in
   `micro-os-plus-iii/src/rtos/os-thread.cpp`: the guard is
   `OS_USE_SMP_SCHEDULER && OS_NCPU > 1`. (The Zig kernel was not affected:
   its `resume ()` sends the IPI under `config.options.resume_ipi`, on by
   default.)

Two smaller changes came from the runs: core 1's part A results are measured
on core 1 and printed and checked by the main thread (on the board only core
0's console lines reach the semihosting log, and the first failure above had
no visible line); and the samplers' start tick is set before any sampler is
created (a sampler on cores 1–3 starts at once and read it as 0 under QEMU).
Under QEMU a wake may be one tick late and the relative sampler's drift is
required to be at least a tick per period (it is 38 ticks on the board).

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 04 clocks (1 CPU) ==+
Lesson 04, one CPU: the three clocks, timing with hrclock, periodic threads.
  .data   000922f0 .. 00094c10
  heap    00371590 .. 04371590
  stack   00095338 .. 000a5330 (thread main)
-- part A: the clocks (sysclock 1000 Hz, hrclock 54000000 Hz, rtclock 1 Hz)
  sleep_for(5000): sysclock +5000 ticks = 5000000 us, hrclock 4999999 us, System Timer 5000000 us
  [ok] sleep_for(5000) slept 5000 ticks
  [ok] sysclock keeps the System Timer's time (within 200 us in 5 s)
  [ok] hrclock keeps the System Timer's time (within 200 us in 5 s)
  core 0: monotonic sysclock yes, hrclock yes; hrclock.sleep_until(now + 100 ms) 100126 us; now - steady_now = 104 cycles
  [ok] sysclock and hrclock monotonic over 20000 reads (core 0)
  [ok] hrclock.sleep_until(now + 100 ms) lasted 100 ms (+1 tick) (core 0)
  [ok] hrclock.now() within two ticks of its steady count (core 0)
  rtclock: 11 s, then 13 s after sysclock.sleep_for(2500)
  [ok] rtclock advanced 2 s in 2.5 s from the start of a second
-- part B: the insertion sort timed with hrclock (the best of 5 runs)
   18 samples:      25 cycles =     0 us, checksum exact
   72 samples:     310 cycles =     5 us, checksum exact
  288 samples:    4131 cycles =    76 us, checksum exact
  [ok] the three sorts exact
  [ok] the time grows with the size
-- part C: samplers every 100 ticks, 2000 us of work each, over a load at low
  absolute: wakes at +0, +100, ..., +1900 ticks; span 1900 ticks; jitter 1 us
  relative: wakes at +2, +104, ..., +1940 ticks; span 1938 ticks (drift 38 ticks)
  the load: 2547954 rounds in the gaps
  [ok] sleep_until: every wake exactly on its tick (start + 100 i)
  [ok] sleep_until: 20 wakes span exactly 1900 ticks
  [ok] sleep_until: every wake within 200 us of the ideal period (1 us)
  [ok] sleep_for: the period grew by the work (span >= 19 x 101 ticks): it drifts
  [ok] the load ran in the gaps
  [ok] heap back to 16640 B
RESULT: PASS (three clocks consistent, sort timed, sleep_until exact, sleep_for drifts; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 04 clocks (4 CPU) ==+
Lesson 04, four CPUs: the three clocks, timing with hrclock, periodic threads.
  .data   00093160 .. 00095a90
  heap    003765c0 .. 043765c0
  stack   0009a590 .. 000aa588 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: the clocks (sysclock 1000 Hz, hrclock 54000000 Hz, rtclock 1 Hz)
  sleep_for(5000): sysclock +5000 ticks = 5000000 us, hrclock 4999999 us, System Timer 5000000 us
  [ok] sleep_for(5000) slept 5000 ticks
  [ok] sysclock keeps the System Timer's time (within 200 us in 5 s)
  [ok] hrclock keeps the System Timer's time (within 200 us in 5 s)
  core 0: monotonic sysclock yes, hrclock yes; hrclock.sleep_until(now + 100 ms) 100828 us; now - steady_now = 110 cycles
  [ok] sysclock and hrclock monotonic over 20000 reads (core 0)
  [ok] hrclock.sleep_until(now + 100 ms) lasted 100 ms (+1 tick) (core 0)
  [ok] hrclock.now() within two ticks of its steady count (core 0)
  rtclock: 12 s, then 14 s after sysclock.sleep_for(2500)
  [ok] rtclock advanced 2 s in 2.5 s from the start of a second
  core 1: monotonic sysclock yes, hrclock yes; hrclock.sleep_until(now + 100 ms) 100899 us; now - steady_now = 157 cycles
  [ok] sysclock and hrclock monotonic over 20000 reads (core 1)
  [ok] hrclock.sleep_until(now + 100 ms) lasted 100 ms (+1 tick) (core 1)
  [ok] hrclock.now() within two ticks of its steady count (core 1)
-- part B: the insertion sort timed with hrclock (the best of 5 runs)
   18 samples:      26 cycles =     0 us, checksum exact
   72 samples:     308 cycles =     5 us, checksum exact
  288 samples:    4133 cycles =    76 us, checksum exact
  [ok] the three sorts exact
  [ok] the time grows with the size
-- part C: samplers every 100 ticks, 2000 us of work each, over a load at low
  absolute on core 1: wakes at +0, +100, ..., +1900 ticks; span 1900 ticks; jitter 2 us
  absolute on core 2: wakes at +0, +100, ..., +1900 ticks; span 1900 ticks; jitter 1 us
  absolute on core 3: wakes at +0, +100, ..., +1900 ticks; span 1900 ticks; jitter 3 us
  relative on core 0: wakes at +0, +102, ..., +1938 ticks; span 1938 ticks (drift 38 ticks)
  the loads: 2489303, 2493023, 2490915, 2491358 rounds in the gaps (cores 0-3)
  [ok] the absolute samplers ran on cores 1, 2, 3
  [ok] sleep_until: every wake on every core exactly on its tick (start + 100 i): same ticks on all three
  [ok] sleep_until: every wake within 200 us of the ideal period (worst 3 us)
  [ok] sleep_for: the period grew by the work (span >= 19 x 101 ticks): it drifts
  [ok] every core's load ran in the gaps
  [ok] heap back to 17392 B
RESULT: PASS (three clocks consistent on cores 0 and 1, sort timed, sleep_until exact on cores 1-3, sleep_for drifts; four CPUs)
```
