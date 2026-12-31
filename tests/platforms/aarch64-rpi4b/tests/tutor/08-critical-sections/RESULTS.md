# Lesson 08 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-08-critical-sections-1cpu` | PASS (3 runs) | PASS, 17 s |
| `tutor-08-critical-sections-4cpu` | PASS (3 runs) | PASS, 19 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| updates lost: no lock / scheduler / interrupt | 118 / 117 / 0 | 262 / 260 / 0 | 138–140 / 120–138 / 0 | 258–265 / 250–258 / 0 |
| ISR's longest gap (period 100 µs): no lock / scheduler / interrupt (1 ms sections) | 100 / 101 / 1001 µs | 101 / 100 / 1003 µs | 106–176 / 106–172 / 1070–1076 µs | 102–155 / 106–143 / 1086–1092 µs |
| woken thread: no lock / scheduler section / after interrupt section | 1 / 1002 / 5 µs | 2 / 2 / 6 µs (core 0 → core 2) | 38–42 / 1011–1014 / 19–21 µs | 43–46 / 9–15 / 65–104 µs |
| ISR after the interrupt section's end | 0 µs | 0 µs | 30–33 µs | 39–56 µs |

The scheduler lock changes nothing for the ISR — the same losses as no
lock, the same 100 µs gap — but makes a high thread on its core wait the
whole 1 ms section. The interrupt lock loses nothing, and the ISR pays: it
runs 1 ms late, at the very end of the section. With four cores the
scheduler lock of core 0 does not delay a thread on core 2 at all.

A first version used a fixed 20 µs gap between updates: on the board the
loop then ran at exactly half the timer's period, the ISR always fell in
the same place, and no update was lost with no lock while every one was
lost under the scheduler lock (whose few extra instructions moved the
phase). The varied gap of 13–35 µs sweeps the window over the period.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 08 critical sections (1 CPU) ==+
Lesson 08, one CPU: scheduler and interrupt critical sections, what each excludes and costs.
  .data   00092830 .. 00092d50
  heap    00368000 .. 04368000
  stack   000931c8 .. 000a31c0 (thread main)
-- part A: a thread and an ISR (every 100 us) update one counter; 400 updates, a 30 us window each
  no lock       : thread 400 + ISR 215 = 615 expected, counter 497, lost 118
  scheduler lock: thread 400 + ISR 215 = 615 expected, counter 498, lost 117
  interrupt lock: thread 400 + ISR 216 = 616 expected, counter 616, lost 0
  [ok] no lock: the ISR's updates in the window are lost (118)
  [ok] scheduler lock: still lost (117): it does not stop interrupts
  [ok] interrupt lock: none lost
-- part B: inside each section, the ISR (every 100 us) and a high thread made ready
  scheduler section, 2 ms: ISR ran 20 times, high thread 0 times inside, 1 after; locked() true inside, false after; inside an uncritical section the thread ran 1
  [ok] scheduler section: interrupts keep running
  [ok] scheduler section: no switch inside, the high thread runs as it ends
  [ok] scheduler::locked () true inside, false after
  [ok] scheduler uncritical section: the high thread runs at once
  interrupt section, 2 ms: ISR ran 0 times inside, 1 just after; inside an uncritical section of 1 ms it ran 10
  [ok] interrupt section: the ISR waits, and runs as it ends
  [ok] interrupt uncritical section: the ISR runs inside
-- part C: the cost: the ISR's longest gap (period 100 us), main in 1 ms sections
  ISR gap max: no lock 100 us, scheduler lock 101 us, interrupt lock 1001 us
  [ok] the scheduler lock does not delay the ISR (gap <= 150 us)
  [ok] the interrupt lock delays it by the section (gap >= 900 us)
-- part C: a high thread woken by the ISR (every 2000 us), 5 times under each
  ISR -> thread max: no lock 1 us, scheduler section (1 ms) 1002 us, interrupt section 5 us (the ISR itself 0 us after the section's end)
  [ok] no lock: the thread within 100 us
  [ok] scheduler section: the thread waits for its end (>= 1000 us)
  [ok] interrupt section: the ISR waits for its end, then the thread at once
  [ok] heap back to 16640 B
RESULT: PASS (the scheduler lock loses ISR updates and delays threads, the interrupt lock loses none and delays the ISR; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 08 critical sections (4 CPU) ==+
Lesson 08, four CPUs: scheduler and interrupt critical sections, what each excludes and costs.
  .data   00093870 .. 00093da0
  heap    0036d000 .. 0436d000
  stack   00098240 .. 000a8238 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: threads on cores 1 and 2 and an ISR on core 0 (every 100 us) update one counter; 2 x 200 updates, a 30 us window each
  no lock       : threads 2 x 200 + ISR 109 = 509 expected, counter 247, lost 262
  scheduler lock: threads 2 x 200 + ISR 108 = 508 expected, counter 248, lost 260
  interrupt lock: threads 2 x 200 + ISR 122 = 522 expected, counter 522, lost 0
  [ok] no lock: updates are lost (262)
  [ok] scheduler lock: still lost (260): it holds one core only
  [ok] interrupt lock (and the kernel spinlock): none lost
-- part B: core 0 in a section; high threads on cores 0 and 1, an interrupt-section loop on core 1, a free loop on core 2
  core 0 scheduler section, 2 ms: core 0's ISR ran 20 times; inside, the high thread on core 1 ran 1, on core 0 0 (1 after)
  [ok] scheduler section: core 0's interrupts keep running
  [ok] scheduler section: core 1 switches at once, core 0 only as the section ends
  core 0 interrupt section, 2 ms: core 0's ISR ran 0, core 1's locked loop 0, core 2's free loop 113 (core 1 41 just after)
  inside an interrupt uncritical section of 1 ms: core 0's ISR ran 10, core 1's locked loop 0
  [ok] interrupt section: core 0's ISR and core 1's locked loop stop, core 2's free loop runs
  [ok] core 1 enters as the section ends
  [ok] interrupt uncritical section: core 0's ISR runs, the spinlock is kept (core 1 still waits)
-- part C: the cost: core 0's ISR's longest gap (period 100 us), main in 1 ms sections on core 0
  ISR gap max: no lock 101 us, scheduler lock 100 us, interrupt lock 1003 us
  [ok] the scheduler lock does not delay the ISR (gap <= 150 us)
  [ok] the interrupt lock delays it by the section (gap >= 900 us)
-- part C: a high thread on core 2 woken by core 0's ISR (every 2000 us), 5 times under each
  ISR -> thread max: no lock 2 us, core 0 scheduler section (1 ms) 2 us, interrupt section 6 us (the ISR itself 0 us after the section's end); thread on core 2
  [ok] no lock: the thread within 100 us
  [ok] core 0's scheduler section does not delay the thread on core 2 (within 100 us)
  [ok] interrupt section: the ISR waits for its end, then the thread at once
  [ok] heap back to 17392 B
RESULT: PASS (updates lost under the per-core scheduler lock, none under the interrupt lock and spinlock; core 0's sections and the other cores; four CPUs)
```
