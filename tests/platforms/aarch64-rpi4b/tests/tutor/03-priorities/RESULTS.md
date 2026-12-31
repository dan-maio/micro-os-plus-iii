# Lesson 03 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-03-priorities-1cpu` | PASS | PASS, 16 s |
| `tutor-03-priorities-4cpu` | PASS | PASS, 13 s |

Run on 2026-10-22, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(configured with `SEMI_PRINTS=1`, so the board's whole console is mirrored
to semihosting and the consoles below are the board's).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| Part A: order of the workers | high, normal, low, one after the other | all three at once (each on its core) | high, normal, low | all three at once |
| Part B: latency ISR → responder, max / mean | 2 µs / 1 µs | 3 µs / 1 µs | 333–719 µs / 8–20 µs | 338–2846 µs / 10–47 µs |
| Part B: busy rounds in 0.5 s | 562 869 | 562 270 | ~107 000–168 000 | ~98 000–227 000 |

The board answers every one of the 100 interrupts within 3 µs while a
lower-priority thread computes without ever blocking: the preemption is
immediate. Under QEMU the same code shows latencies up to milliseconds —
its cores are host threads — which is why the lesson checks the 1 ms bound
(and progress between *every* pair of interrupts) only on the board.

## How the lesson got here

- **The second interrupt.** The first design used the BCM2711 System Timer,
  compare channel C1, GIC INTID 97. Under QEMU part B hung: a probe showed
  the compare matching (`CS = 2`, `M1` set) but no interrupt pending in any
  `GICD_ISPENDR` — QEMU's `raspi4b` does not wire the System Timer to the
  GIC. The course now takes the second interrupt from the core's virtual
  generic timer (CNTV, PPI 27), the same on QEMU and the board, and keeps
  the System Timer's counter as its microsecond clock.
- **A `join()` that never returned.** With CNTV the interrupts fired and the
  responder handled all 100 of them, but the main thread, blocked in
  `join()` on the responder, never woke. In µOS++ a returning thread is only
  queued as terminated (`internal_exit_()`); the idle thread destroys it
  and makes the joiner ready (`internal_destroy_()`). The busy thread never
  blocks, so the idle thread never ran. The responder now posts a `done`
  semaphore; the main thread wakes on it, stops the busy thread, and joins
  both. (Starvation of the idle thread is now part of the lesson's theory.)
- **QEMU timing.** Under QEMU, the four-CPU run failed now and then: once
  the latency (2846 µs over a 1 ms bound), once the overlap (a worker
  finished before another was dispatched), once the progress check (two
  interrupts back to back). The fixes: the timing bounds strict only on the
  board (`tutor::on_hardware`; under QEMU 20 ms and 90 % of the pairs), and
  in part A a barrier that all three workers must reach, each having
  recorded its start before it — passing it is itself the proof that they
  run in parallel. Seven consecutive QEMU four-CPU runs then passed.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 03 priorities (1 CPU) ==+
Lesson 03, one CPU: priorities, and preemption by a second interrupt.
  .data   00091ed0 .. 000923f0
  heap    0036f580 .. 0436f580
  stack   000934e0 .. 000a34d8 (thread main)
-- part A: three workers, created low, normal, high; main at realtime
  low    started #4, finished #5, ran 759 us .. 1152 us (393 us), 0 bad rounds
  normal started #2, finished #3, ran 415 us .. 757 us (342 us), 0 bad rounds
  high   started #0, finished #1, ran 0 us .. 413 us (413 us), 0 bad rounds
  [ok] every worker's 400 rounds exact
  [ok] one CPU: high ran to its end, then normal, then low (no overlap)
-- part B: a busy thread at low, a responder at high, the virtual timer every 5000 us
  100 interrupts in 500002 us (ISR count 100, on cores mask 1)
  latency ISR -> responder: max 2 us, mean 1 us
  busy thread: 562869 rounds, 0 bad; at the responder's wakes: 5718, 11245, ..., 562868
  [ok] the second interrupt fired 100 times
  [ok] every interrupt ran on core 0
  [ok] every interrupt handled by the responder within 1000 us (max 2 us)
  [ok] the busy thread progressed between 99 of 99 pairs of interrupts (preempted, then resumed)
  [ok] every busy round exact
  [ok] heap back to 16640 B
RESULT: PASS (priorities run highest first; a timer interrupt preempts a busy thread; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 03 priorities (4 CPU) ==+
Lesson 03, four CPUs: priorities, and preemption by a second interrupt.
  .data   00092ad0 .. 00093000
  heap    003745b0 .. 043745b0
  stack   00098538 .. 000a8530 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: three workers, low on core 1, normal on core 2, high on core 3
  low    core 1, started #2, finished #4, ran 11 us .. 392 us (381 us), 0 bad rounds
  normal core 2, started #1, finished #3, ran 5 us .. 359 us (354 us), 0 bad rounds
  high   core 3, started #0, finished #5, ran 0 us .. 425 us (425 us), 0 bad rounds
  [ok] every worker's 400 rounds exact
  [ok] each worker ran on its own core (low 1, normal 2, high 3)
  [ok] four CPUs: the three priorities ran at the same time (all started before any finished)
-- part B: on core 1, a busy thread at low, a responder at high, the virtual timer every 5000 us
  100 interrupts in 500003 us (ISR count 100, on cores mask 2)
  latency ISR -> responder: max 3 us, mean 1 us
  busy thread: 562270 rounds, 0 bad; at the responder's wakes: 5509, 11107, ..., 562099
  [ok] the second interrupt fired 100 times
  [ok] the responder and every interrupt ran on core 1
  [ok] every interrupt handled by the responder within 1000 us (max 3 us)
  [ok] the busy thread progressed between 99 of 99 pairs of interrupts (preempted, then resumed)
  [ok] every busy round exact
  [ok] heap back to 17392 B
RESULT: PASS (priorities run in parallel on separate cores; a timer interrupt preempts a busy thread on core 1; four CPUs)
```
