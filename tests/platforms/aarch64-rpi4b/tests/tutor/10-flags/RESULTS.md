# Lesson 10 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-10-flags-1cpu` | PASS | PASS, 13 s |
| `tutor-10-flags-4cpu` | PASS | PASS, 15 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full), with the `resume_all ()` fix this lesson led to (README, *What this
lesson found in the kernel*).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| generators ended at (events) | 1 2 3 4 | 1 2 3 4 | 1 2 3 4 | 2 4 3 1 |
| `sort` / `max` ran (events) | 5–6 / 7–8 | 5–6 / 7–8 | 5–6 / 7–8 | 5–6 / 7–8 |
| two waiters, one raise: with clear / without | 1 / 2 | 1 / 2 | 1 / 2 | 1 / 2 |
| ISR → waiter, max | 1 µs | 2 µs (core 0 → core 2) | 59 µs | 111 µs |

Before the fix, the first raise for the two waiters with `clear` never
returned (QEMU): the second waiter was woken again and again.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 10 flags (1 CPU) ==+
Lesson 10, one CPU: event flags (any/all, auto-clear) and thread flags.
  .data   00093570 .. 00094390
  heap    00372000 .. 04372000
  stack   000951f8 .. 000a51f0 (thread main)
-- part A: 4 generators -> sort -> max, each phase started by flags
  order: generators ended at 1 2 3 4; sort 5..6 (flags 0xf); max 7..8
  72 samples sorted, max 9852 (#34), checksum 0d0fe389
  [ok] sort started after all 4 generators had raised their bit
  [ok] max started after sort had raised its thread flag
  [ok] 72 samples sorted; checksum and max equal the reference
-- part B: any and all, the auto-clear, timed_wait, one raise and two waiters
  0x1 raised: try_wait(0x3, all) EWOULDBLOCK; try_wait(0x3, any) ok, got 0x1, still set 0x1; with clear ok, then 0x0
  [ok] all waits for every bit, any for one of them
  [ok] without clear the flags stay; with clear they are taken
  timed_wait(0x4, 10): ETIMEDOUT after 10 ticks
  [ok] timed_wait: ETIMEDOUT after 10 ticks
  two waiters, one raise: with clear 1 took it (2 after a second raise, 0x0 left); without clear 2 (0x8 left)
  [ok] with clear one raise wakes one taker: the flag is consumed
  [ok] without clear one raise wakes both, and the flag stays set
  thread flags are per thread: main's own try_wait(1) EWOULDBLOCK
  [ok] a thread flag raised for another thread is not seen by main
-- part C: the second timer's ISR raises a thread flag 20 times, every 2000 us
  raised 20, taken 20; ISR on core mask 1, waiter on core 0; ISR -> waiter max 1 us
  [ok] every flag raised by the ISR taken (20)
  [ok] each within 1000 us of its interrupt
  [ok] heap back to 16640 B
RESULT: PASS (generate -> sort -> max in order, started by flags; any/all, clear, timed_wait; ISR flags taken; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 10 flags (4 CPU) ==+
Lesson 10, four CPUs: event flags (any/all, auto-clear) and thread flags.
  .data   00094240 .. 00095080
  heap    00377000 .. 04377000
  stack   0009a258 .. 000aa250 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: 4 generators (cores 1, 2, 3, 0) -> sort (core 2) -> max (core 3), each phase started by flags
  order: generators ended at 1 2 3 4; sort 5..6 (flags 0xf); max 7..8
  72 samples sorted, max 9852 (#34), checksum 0d0fe389
  [ok] sort started after all 4 generators had raised their bit
  [ok] max started after sort had raised its thread flag
  [ok] the generators on cores 1, 2, 3, 0, sort on core 2, max on core 3
  [ok] 72 samples sorted; checksum and max equal the reference
-- part B: any and all, the auto-clear, timed_wait, one raise and two waiters
  0x1 raised: try_wait(0x3, all) EWOULDBLOCK; try_wait(0x3, any) ok, got 0x1, still set 0x1; with clear ok, then 0x0
  [ok] all waits for every bit, any for one of them
  [ok] without clear the flags stay; with clear they are taken
  timed_wait(0x4, 10): ETIMEDOUT after 10 ticks
  [ok] timed_wait: ETIMEDOUT after 10 ticks
  two waiters, one raise: with clear 1 took it (2 after a second raise, 0x0 left); without clear 2 (0x8 left)
  [ok] with clear one raise wakes one taker: the flag is consumed
  [ok] without clear one raise wakes both, and the flag stays set
  thread flags are per thread: main's own try_wait(1) EWOULDBLOCK
  [ok] a thread flag raised for another thread is not seen by main
-- part C: the second timer's ISR raises a thread flag 20 times, every 2000 us, ISR on core 0, waiter on core 2
  raised 20, taken 20; ISR on core mask 1, waiter on core 2; ISR -> waiter max 2 us
  [ok] every flag raised by the ISR taken (20)
  [ok] each within 1000 us of its interrupt
  [ok] the ISR on core 0, the waiter woken on core 2 (cross-core)
  [ok] heap back to 17392 B
RESULT: PASS (generate -> sort -> max in order across cores, started by flags; any/all, clear, timed_wait; ISR flags taken across cores; four CPUs)
```
