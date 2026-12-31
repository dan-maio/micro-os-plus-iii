# Lesson 07 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-07-semaphores-1cpu` | PASS | PASS, 12 s |
| `tutor-07-semaphores-4cpu` | PASS (4 runs) | PASS, 13 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| most in flight (of 8) | 8 | 2 | 8 | 8 |
| producer found the buffer full | 392 times | 0 | 392 | 7 |
| ISR → waiter, max | 2 µs | 3 µs (core 0 → core 2) | 36–43 µs | 191–465 µs |

With one CPU the producer, above the consumer, always runs first: it fills
the 8 slots and then waits for each one the consumer frees — 392 waits for
400 items. With four cores the two run at the same time and the consumer
keeps up; under QEMU, whose cores are host threads, it fell behind a few
times.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 07 semaphores (1 CPU) ==+
Lesson 07, one CPU: binary and counting semaphores, a bounded buffer, a post from an ISR.
  .data   00092780 .. 00095ea0
  heap    00373000 .. 04373000
  stack   00096250 .. 000a6248 (thread main)
-- part A: a producer passes 400 samples to a consumer through 8 slots
  consumed 400, out of order 0; at most 8 in flight; the producer found the buffer full 392 times
  [ok] every sample consumed, in order (400)
  [ok] the consumed samples' sorted checksum equals the reference (6b2e98af)
  [ok] back-pressure: the buffer filled to its 8 slots and the producer waited
-- part B: counting (max 3) and binary semaphores
  counting: 3 posts ok, a 4th EAGAIN, value 3; 3 try_waits ok, a 4th EWOULDBLOCK; timed_wait(10) ETIMEDOUT after 10 ticks
  [ok] counting: up to its maximum, then EAGAIN
  [ok] counting: 3 taken, then try_wait EWOULDBLOCK
  [ok] timed_wait(10): ETIMEDOUT after 10 ticks
  binary: post ok, post again EAGAIN (it is a flag: one pending at most)
  [ok] binary: a second post before a wait is refused (EAGAIN)
-- part C: the second timer's ISR posts 50 times, every 2000 us
  posted 50, taken 50; ISR on core mask 1, waiter on core 0; ISR -> waiter max 2 us
  [ok] every post from the ISR taken (50)
  [ok] each within 1000 us of its interrupt
  [ok] the ISR ran on core 0
  [ok] heap back to 16640 B
RESULT: PASS (400 samples through 8 slots in order, semaphore semantics, every ISR post taken; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 07 semaphores (4 CPU) ==+
Lesson 07, four CPUs: binary and counting semaphores, a bounded buffer, a post from an ISR.
  .data   00093340 .. 00096a80
  heap    00378000 .. 04378000
  stack   0009b298 .. 000ab290 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: a producer passes 400 samples to a consumer through 8 slots, producer on core 1, consumer on core 2
  consumed 400, out of order 0; at most 2 in flight; the producer found the buffer full 0 times
  [ok] every sample consumed, in order (400)
  [ok] the consumed samples' sorted checksum equals the reference (6b2e98af)
  [ok] never more than 8 in flight
-- part B: counting (max 3) and binary semaphores
  counting: 3 posts ok, a 4th EAGAIN, value 3; 3 try_waits ok, a 4th EWOULDBLOCK; timed_wait(10) ETIMEDOUT after 10 ticks
  [ok] counting: up to its maximum, then EAGAIN
  [ok] counting: 3 taken, then try_wait EWOULDBLOCK
  [ok] timed_wait(10): ETIMEDOUT after 10 ticks
  binary: post ok, post again EAGAIN (it is a flag: one pending at most)
  [ok] binary: a second post before a wait is refused (EAGAIN)
-- part C: the second timer's ISR posts 50 times, every 2000 us, ISR on core 0, waiter on core 2
  posted 50, taken 50; ISR on core mask 1, waiter on core 2; ISR -> waiter max 3 us
  [ok] every post from the ISR taken (50)
  [ok] each within 1000 us of its interrupt
  [ok] the ISR on core 0, the waiter woken on core 2 (cross-core)
  [ok] heap back to 17392 B
RESULT: PASS (400 samples through 8 slots across cores in order, semaphore semantics, every ISR post taken across cores; four CPUs)
```
