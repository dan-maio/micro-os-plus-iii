# Lesson 05 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-05-mutex-1cpu` | PASS | PASS, 13 s |
| `tutor-05-mutex-4cpu` | PASS (5 runs) | PASS, 14 s |

Run on 2026-10-22, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's).

| Nodes lost without the lock (of 800) | board | QEMU |
|---|---|---|
| one CPU (a yield in the window) | 597 | 596 |
| four CPUs (a spin in the window, real contention) | 390 | 318, 259, 299, 240, 319 |

With one CPU the count hardly changes from run to run: the yield makes the
interleaving deterministic, and almost every write-back overwrites the
pushes of the three other workers. With four cores it is timing: different
on every run, and never zero. With the mutex, every run kept all 800 nodes.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 05 mutex (1 CPU) ==+
Lesson 05, one CPU: mutex, normal, errorcheck, recursive, try_lock, timed_lock.
  .data   00091f50 .. 00098870
  heap    00375590 .. 04375590
  stack   00099520 .. 000a9518 (thread main)
-- part A: 4 workers push 200 nodes each on one list, no lock
  the list holds 203 of 800 nodes: 597 lost
  [ok] without the lock nodes are lost (one CPU: the yield in the window makes it certain)
-- part B: the same, each push under one mutex
  the list holds 800 of 800 nodes
  [ok] with the mutex: all 800 nodes in the list, each once
  [ok] the sorted list's checksum equals the reference (341eecf1)
-- part C: normal, errorcheck, recursive
  normal: lock, then try_lock by the owner: EWOULDBLOCK
  [ok] normal: the owner's try_lock does not deadlock, returns EWOULDBLOCK
  errorcheck: lock, lock again: EDEADLK; unlock: ok; unlock again: EPERM
  [ok] errorcheck: relock EDEADLK, extra unlock EPERM
  recursive: 5 locks and 5 unlocks ok; another thread's try_lock: EWOULDBLOCK; a 6th unlock: EPERM
  [ok] recursive: 5 deep, busy for another thread, the 6th unlock EPERM
-- part D: a holder keeps the mutex 50 ticks
  try_lock: EWOULDBLOCK; timed_lock(10): ETIMEDOUT after 10 ticks; timed_lock(200): ok after 40 ticks, 0 ticks after the release
  [ok] try_lock on a held mutex: EWOULDBLOCK at once
  [ok] timed_lock(10): ETIMEDOUT after 10 ticks
  [ok] timed_lock(200): the mutex as soon as the holder released it
  [ok] heap back to 16640 B
RESULT: PASS (no node lost under the mutex; types, try_lock and timed_lock as specified; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 05 mutex (4 CPU) ==+
Lesson 05, four CPUs: mutex, normal, errorcheck, recursive, try_lock, timed_lock.
  .data   00092ac0 .. 000993f0
  heap    0037a5c0 .. 0437a5c0
  stack   0009e568 .. 000ae560 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- part A: 4 workers push 200 nodes each on one list, no lock
  the list holds 410 of 800 nodes: 390 lost
  [ok] without the lock: no more than 800 nodes (lost ones are printed above)
-- part B: the same, each push under one mutex
  the list holds 800 of 800 nodes
  [ok] with the mutex: all 800 nodes in the list, each once
  [ok] the sorted list's checksum equals the reference (341eecf1)
-- part C: normal, errorcheck, recursive
  normal: lock, then try_lock by the owner: EWOULDBLOCK
  [ok] normal: the owner's try_lock does not deadlock, returns EWOULDBLOCK
  errorcheck: lock, lock again: EDEADLK; unlock: ok; unlock again: EPERM
  [ok] errorcheck: relock EDEADLK, extra unlock EPERM
  recursive: 5 locks and 5 unlocks ok; another thread's try_lock: EWOULDBLOCK; a 6th unlock: EPERM
  [ok] recursive: 5 deep, busy for another thread, the 6th unlock EPERM
-- part D: a holder keeps the mutex 50 ticks, on core 1
  try_lock: EWOULDBLOCK; timed_lock(10): ETIMEDOUT after 10 ticks; timed_lock(200): ok after 39 ticks, 0 ticks after the release
  [ok] try_lock on a held mutex: EWOULDBLOCK at once
  [ok] timed_lock(10): ETIMEDOUT after 10 ticks
  [ok] timed_lock(200): the mutex as soon as the holder released it
  [ok] heap back to 17392 B
RESULT: PASS (no node lost under the mutex across 4 cores; types, try_lock and timed_lock as specified; four CPUs)
```
