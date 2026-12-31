# Lesson 11 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-11-message-queue-1cpu` | PASS | PASS, 13 s |
| `tutor-11-message-queue-4cpu` | PASS | PASS, 15 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| ids received / urgent ids that overtook | 200 / 10 of 10 | 200 / 10 of 10 | 200 / 10 of 10 | 200 / 10 of 10 |
| part B order (sent 1 2 3 100 4 101 50) | 100 101 50 1 2 3 4 | the same | the same | the same |
| ISR messages taken / refused | 20 / 0 | 20 / 0 | 20 / 0 | 20 / 0 |
| ISR → waiter, max | 2 µs | 3 µs (core 0 → core 2) | 85 µs | 107 µs |

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 11 message queue (1 CPU) ==+
Lesson 11, one CPU: message queues, priorities, timed send and receive, a send from an ISR.
  .data   00093cb0 .. 00095ad0
  heap    00373000 .. 04373000
  stack   000966d8 .. 000a66d0 (thread main)
-- part A: source -> q1 (4) -> filter -> q2 (8) -> sink, 200 ids, every 20th urgent
  received 200; urgent ids taken ahead of waiting normal ones: 10 of 10; first ids taken: 0 1 2 3 4 5 6 7
  [ok] every id arrived exactly once (200)
  [ok] normal ids in order, urgent ids in order (FIFO within a priority)
  [ok] urgent messages overtook normal ones sent before them
  [ok] the values' sorted checksum equals the reference (45223666)
-- part B: priorities with no receiver; full, empty, timeouts
  sent 1 2 3 (p0) 100 (p10) 4 (p0) 101 (p10) 50 (p5); 7 queued; received 100 101 50 1 2 3 4
  [ok] highest priority first, FIFO within one priority
  empty: try_receive EWOULDBLOCK, timed_receive(10) ETIMEDOUT after 10 ticks; full (8 of 8): try_send EWOULDBLOCK, timed_send(10) ETIMEDOUT after 10 ticks
  [ok] try_receive on empty and try_send on full: EWOULDBLOCK
  [ok] timed_receive and timed_send: ETIMEDOUT after 10 ticks
-- part C: the second timer's ISR sends 20 messages with try_send, every 2000 us
  sent 20 (refused 0), taken 20, in order 20; ISR on core mask 1, waiter on core 0; ISR -> waiter max 2 us
  [ok] every message sent by the ISR taken, in order (20)
  [ok] each within 1000 us of its interrupt
  [ok] heap back to 16640 B
RESULT: PASS (3-stage pipeline: every id once, in order per priority, urgent ones overtake; priorities, timeouts; ISR messages taken; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 11 message queue (4 CPU) ==+
Lesson 11, four CPUs: message queues, priorities, timed send and receive, a send from an ISR.
  .data   000949a0 .. 000967e0
  heap    00378000 .. 04378000
  stack   0009b720 .. 000ab718 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: source (core 1) -> q1 (4) -> filter (core 2) -> q2 (8) -> sink (core 3), 200 ids, every 20th urgent
  received 200; urgent ids taken ahead of waiting normal ones: 10 of 10; first ids taken: 0 1 2 3 4 5 6 7
  [ok] every id arrived exactly once (200)
  [ok] normal ids in order, urgent ids in order (FIFO within a priority)
  [ok] urgent messages overtook normal ones sent before them
  [ok] one stage per core: source 1, filter 2, sink 3
  [ok] the values' sorted checksum equals the reference (45223666)
-- part B: priorities with no receiver; full, empty, timeouts
  sent 1 2 3 (p0) 100 (p10) 4 (p0) 101 (p10) 50 (p5); 7 queued; received 100 101 50 1 2 3 4
  [ok] highest priority first, FIFO within one priority
  empty: try_receive EWOULDBLOCK, timed_receive(10) ETIMEDOUT after 10 ticks; full (8 of 8): try_send EWOULDBLOCK, timed_send(10) ETIMEDOUT after 10 ticks
  [ok] try_receive on empty and try_send on full: EWOULDBLOCK
  [ok] timed_receive and timed_send: ETIMEDOUT after 10 ticks
-- part C: the second timer's ISR sends 20 messages with try_send, every 2000 us, ISR on core 0, waiter on core 2
  sent 20 (refused 0), taken 20, in order 20; ISR on core mask 1, waiter on core 2; ISR -> waiter max 3 us
  [ok] every message sent by the ISR taken, in order (20)
  [ok] each within 1000 us of its interrupt
  [ok] the ISR on core 0, the waiter woken on core 2 (cross-core)
  [ok] heap back to 17392 B
RESULT: PASS (3-stage pipeline, one stage per core: every id once, in order per priority, urgent ones overtake; priorities, timeouts; ISR messages taken across cores; four CPUs)
```
