# Lesson 13 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-13-timers-1cpu` | PASS | PASS, 12 s |
| `tutor-13-timers-4cpu` | PASS | PASS, 14 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| callbacks, ticks in all, each period | 40, 200, 5 | 40, 200, 5 | 40, 200, 5 | 40, 200, 5 |
| period in µs, around 5000 | +0 … +0 | +0 … +0 | −204 … +41 | −293 … +188 |
| samples per worker (cores 1 / 2 / 3) | — | 14 / 13 / 13 | — | 13 / 14 / 13 |
| one-shot: calls, at tick, then `stop ()` | 1, +10, `EAGAIN` | the same | the same | the same |

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 13 timers (1 CPU) ==+
Lesson 13, one CPU: software timers, one-shot and periodic, their callbacks.
  .data   00093400 .. 00093e20
  heap    00371000 .. 04371000
  stack   00094470 .. 000a4468 (thread main)
-- part A: a periodic timer of 5 ticks, 40 callbacks, each handing a sample id to 1 worker(s)
  40 callbacks, first at tick +5, last at +200 (40 periods of 5); in handler mode 40; refused sends 0; callbacks on core mask 1
  [ok] 40 callbacks, every one 5 ticks after the last, 200 ticks in all
  [ok] every callback ran in the tick interrupt (handler mode) and never had to wait
  the worker built 40 samples
  [ok] every sample built once; the sorted checksum equals the reference (4189534b)
-- part C: the callbacks' period in microseconds: 5000 +0 .. +0 us
  [ok] the period within 100 us of 5 ms
-- part B: one-shot, stop, restart
  one-shot of 10 ticks: 1 callback, 10 ticks after start; then stop () EAGAIN (not running)
  [ok] a one-shot calls back once, at its time, and completes
  started, stopped after 3 ticks (stop () ok): 0 callbacks
  [ok] a timer stopped before its time never calls back
  periodic of 4 ticks for 14: 3 callbacks; restarted with 7 for 22: 3
  [ok] a periodic timer restarted with another period keeps the new one
  [ok] heap back to 16640 B
RESULT: PASS (a periodic timer, exact to the tick, feeding the worker from its callback; one-shot, stop, restart; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 13 timers (4 CPU) ==+
Lesson 13, four CPUs: software timers, one-shot and periodic, their callbacks.
  .data   00094100 .. 00094b30
  heap    00376000 .. 04376000
  stack   000994d0 .. 000a94c8 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: a periodic timer of 5 ticks, 40 callbacks, each handing a sample id to 3 worker(s)
  40 callbacks, first at tick +5, last at +200 (40 periods of 5); in handler mode 40; refused sends 0; callbacks on core mask 1
  [ok] 40 callbacks, every one 5 ticks after the last, 200 ticks in all
  [ok] every callback ran in the tick interrupt (handler mode) and never had to wait
  the workers built 40 samples: 14 on core 1, 13 on core 2, 13 on core 3
  [ok] the callbacks on core 0 fed the workers on cores 1, 2 and 3, each of them
  [ok] every sample built once; the sorted checksum equals the reference (4189534b)
-- part C: the callbacks' period in microseconds: 5000 +0 .. +0 us
  [ok] the period within 100 us of 5 ms
-- part B: one-shot, stop, restart
  one-shot of 10 ticks: 1 callback, 10 ticks after start; then stop () EAGAIN (not running)
  [ok] a one-shot calls back once, at its time, and completes
  started, stopped after 3 ticks (stop () ok): 0 callbacks
  [ok] a timer stopped before its time never calls back
  periodic of 4 ticks for 14: 3 callbacks; restarted with 7 for 22: 3
  [ok] a periodic timer restarted with another period keeps the new one
  [ok] heap back to 17392 B
RESULT: PASS (a periodic timer, exact to the tick, its callbacks on core 0 feeding workers on cores 1-3; one-shot, stop, restart; four CPUs)
```
