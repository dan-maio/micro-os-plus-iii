# Lesson 14 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-14-interrupts-1cpu` | PASS | PASS, 11 s |
| `tutor-14-interrupts-4cpu` | PASS | PASS, 17 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| counter (expected 2230) | 2230 | 2230 | 2230 | 2230 |
| interrupt late, free / behind the 0.8 ms section | 0 / 302 µs | 0 / 302 µs | 0 / 386 µs | 0 / 385–386 µs |
| thread after its interrupt, free / held | 1 / 3 µs | 3 / 5 µs | 7 / 18 µs | 184–877 / 31–34 µs |
| core 1's handler inside core 0's section: plain 0.5 ms / plain 2.5 ms / taking it 0.5 ms | — | 3 / 3 / 0 | — | 4 / 4–5 / 0 |

Behind the section the interrupt is late by what is left of it — 0.3 ms
on the board; QEMU adds its own delay. With four cores, core 1's plain
handler keeps running through a short section of core 0 and stops at core
1's next tick in a long one (3–5 runs, never the 25 that 2.5 ms would
allow); a handler that takes the section waits for its end (0 inside, 23
after).

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 14 interrupts (1 CPU) ==+
Lesson 14, one CPU: interrupt handlers, what they may call, the latency they see.
  .data   000927e0 .. 00092d00
  heap    00368000 .. 04368000
  stack   00093370 .. 000a3368 (thread main)
-- part A: the tick (a 2-tick timer, 100 calls) and the second timer (1500 us, 130 calls) update one counter, the main thread adds 2000
  counter 2230 (expected 2230: tick 100 + second timer 130 + thread 2000); in handler mode 100 and 130; posts taken 100 and 130
  [ok] no update lost (2230)
  [ok] both callbacks ran in handler mode: the timer's in the tick interrupt
  [ok] every post from both interrupts woke its waiter
-- part B: the second timer every 1000 us, 50 times; its latency against exact due times
  free: interrupt late by at most 0 us, thread 1 us after it; a 0.8 ms interrupt section covering each due time by 0.3 ms: interrupt late by 302 us, thread 3 us after it
  [ok] free: the interrupt on time and the thread right after it (within 30 us)
  [ok] held: the interrupt late by the rest of the critical section (about 300 us)
  [ok] held: the thread still right after its interrupt
  [ok] heap back to 16640 B
RESULT: PASS (the tick and a second interrupt update one counter, nothing lost, every post taken; interrupt latency longer by the critical section held; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 14 interrupts (4 CPU) ==+
Lesson 14, four CPUs: interrupt handlers, what they may call, the latency they see.
  .data   00093c50 .. 00094190
  heap    0036e000 .. 0436e000
  stack   000993c8 .. 000a93c0 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: the tick (a 2-tick timer, 100 calls) and the second timer (1500 us, 130 calls) update one counter, a thread on core 3 adds 2000
  counter 2230 (expected 2230: tick 100 + second timer 130 + thread 2000); in handler mode 100 and 130; posts taken 100 and 130
  [ok] no update lost (2230)
  [ok] both callbacks ran in handler mode: the timer's in the tick interrupt
  [ok] every post from both interrupts woke its waiter
  [ok] the interrupts on core 0, the adder on core 3, the waiters on cores 1 and 2
-- part B: the second timer every 1000 us, 50 times; its latency against exact due times
  free: interrupt late by at most 0 us, thread 3 us after it; a 0.8 ms interrupt section covering each due time by 0.3 ms: interrupt late by 302 us, thread 5 us after it
  [ok] free: the interrupt on time and the thread right after it (within 30 us)
  [ok] held: the interrupt late by the rest of the critical section (about 300 us)
  [ok] held: the thread (on core 2) still right after its interrupt
-- part C: the second timer routed to cores 1, 2, 3; core 0's interrupt section and core 1's handler
  armed on core 1: 38 interrupts, core mask 2; on core 2: 39, 4; on core 3: 39, 8
  [ok] the handler ran on the core that armed the timer, each in turn
  core 0 in an interrupt section, core 1's handler every 100 us: plain, 0.5 ms section: 3 runs inside; plain, 2.5 ms: 3 inside (of 25); taking the section itself, 0.5 ms: 0 inside, 23 after
  [ok] core 0's interrupt lock does not mask core 1's interrupts
  [ok] but a handler on core 1 that takes the section waits for core 0's (the kernel spinlock)
  [ok] a long section stalls core 1 as well, at its next tick (its scheduler needs the kernel spinlock)
  [ok] heap back to 17392 B
RESULT: PASS (two interrupts and a thread on another core: no update lost; latency longer by the section held; routed to each core; one core's lock does not mask another's interrupts; four CPUs)
```
