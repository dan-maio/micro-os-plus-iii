# Lesson 09 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-09-condvar-1cpu` | PASS (2 runs) | PASS, 14 s |
| `tutor-09-condvar-4cpu` | PASS (2 runs) | PASS, 15 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's; the verdict lines,
which the log cut where an OpenOCD message interrupted them, are written in
full), with the two kernel fixes this lesson led to (README, *What this
lesson found in the kernel*).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| producer waited on `not_full` | 392 | 0 | 392 | 0–1 |
| consumers waited on `not_empty` | 0 | 344 | 0 | 277–279 |
| most in flight (of 8) | 8 | 6 | 8 | 8 |
| samples per consumer (cores 2 / 3 / 0) | — | 167 / 113 / 120 | — | 141 / 118 / 141, 119 / 141 / 140 |
| `signal ()`: woken / taken / re-checks | 1 / 1 / 0 | 1 / 1 / 0 | 1 / 1 / 0 | 1 / 1 / 0 |
| `broadcast ()`: woken / taken / re-checks | 3 / 2 / 2 | 3 / 2 / 2 | 3 / 2 / 2 | 3 / 2 / 2 |

Before the fixes the one-CPU producer waited 50 times (QEMU): it refilled
the ring only when the consumer had emptied it.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 09 condvar (1 CPU) ==+
Lesson 09, one CPU: condition variables, predicates, signal and broadcast.
  .data   00092e50 .. 00096570
  heap    00374000 .. 04374000
  stack   00097328 .. 000a7320 (thread main)
-- part A: a producer passes 400 samples to a consumer through 8 slots: a mutex and two condition variables
  consumed 400, out of order 0; at most 8 in flight; the producer waited 392 times, the consumer 0
  [ok] every sample consumed, in order (400)
  [ok] the consumed samples' sorted checksum equals the reference (6b2e98af)
  [ok] the buffer filled to its 8 slots and the producer waited on not_full
-- part B: 3 waiters wait for a token; signal () with one, broadcast () with two
  3 waiting; signal (): 1 woken, 1 token taken, 0 re-checks; broadcast (): 3 woken, 2 tokens taken, 2 re-checks
  [ok] 3 waiters in wait ()
  [ok] signal () wakes one waiter
  [ok] broadcast () wakes all 3; two take a token
  [ok] a waiter woken with no token left finds its predicate false and waits again
-- part C: a condition variable has no memory; the predicate has
  signal () with nobody waiting, then timed_wait (10): ETIMEDOUT after 10 ticks, mutex locked again; a semaphore posted first: timed_wait ok
  [ok] a signal with nobody waiting is lost (ETIMEDOUT)
  [ok] timed_wait () returns with the mutex locked again
  [ok] a semaphore's post is kept
  the predicate set and signalled before the waiter came: it waited 0 times, owned the mutex: yes
  [ok] a late waiter finds the predicate true and does not wait (no lost wake-up)
  [ok] heap back to 16640 B
RESULT: PASS (400 samples through 8 slots in order with two condition variables; signal one, broadcast all, predicates; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 09 condvar (4 CPU) ==+
Lesson 09, four CPUs: condition variables, predicates, signal and broadcast.
  .data   00093bc0 .. 000972f0
  heap    00379000 .. 04379000
  stack   0009c390 .. 000ac388 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: a producer on core 1 passes 400 samples through 8 slots to 3 consumers on cores 2, 3 and 0: a mutex and two condition variables
  consumed 400 (167 on core 2, 113 on core 3, 120 on core 0), out of order 0; at most 6 in flight; the producer waited 0 times, the consumers 344
  [ok] every sample consumed once (400), each consumer's in increasing order
  [ok] all 3 consumers joined after the broadcast of `done` (no lost wake-up)
  [ok] the consumed samples' sorted checksum equals the reference (6b2e98af)
  [ok] never more than 8 in flight
-- part B: 3 waiters on cores 1, 2 and 3 wait for a token; signal () with one, broadcast () with two
  3 waiting; signal (): 1 woken, 1 token taken, 0 re-checks; broadcast (): 3 woken, 2 tokens taken, 2 re-checks
  [ok] 3 waiters in wait ()
  [ok] signal () wakes one waiter
  [ok] broadcast () wakes all 3; two take a token
  [ok] a waiter woken with no token left finds its predicate false and waits again
-- part C: a condition variable has no memory; the predicate has
  signal () with nobody waiting, then timed_wait (10): ETIMEDOUT after 10 ticks, mutex locked again; a semaphore posted first: timed_wait ok
  [ok] a signal with nobody waiting is lost (ETIMEDOUT)
  [ok] timed_wait () returns with the mutex locked again
  [ok] a semaphore's post is kept
  the predicate set and signalled before the waiter came: it waited 0 times, owned the mutex: yes
  [ok] a late waiter finds the predicate true and does not wait (no lost wake-up)
  [ok] heap back to 17392 B
RESULT: PASS (400 samples through 8 slots to 3 consumers on 3 cores, done broadcast to all; signal one, broadcast all, predicates; four CPUs)
```
