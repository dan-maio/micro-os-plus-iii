# Lesson 18 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-18-balancing-1cpu` | PASS | PASS, 13 s |
| `tutor-18-balancing-4cpu` | PASS | PASS, 19 s |

Run on 2026-10-24, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the board consoles below are the board's).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| a chunk (calibrated) | 37523 iterations | 37523 iterations | 53333 iterations | 53475 iterations |
| A: 80 ms of work took | 80.25 ms (1.00×) | 20.99 ms (3.81×) | 83.30 ms (0.96×) | 22.34 ms (3.58×) |
| A: time slices / migrations | 88 / — | — / 3 | 89 / — | — / 4 |
| B: chunks per worker in 400 ms | 498 … 499 | 1986 … 1994 | 486 … 495 | 1774 … 1977 |
| B: chunks in all (possible) | 3991 (4000) | 15925 (16000) | 3941 (4000) | 15383 (16000) |
| C: pinned to core 2 / 3, there after | — | 1810 / 838 µs | — | 902 / 23 µs |
| C: chunks elsewhere after | — | 0 | — | 0 |

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 18 balancing (1 CPU) ==+

Lesson 18, one CPU: threads without affinity, where they run, and moving one.
  .data   000918b0 .. 00091dd0
  heap    00367000 .. 04367000
  stack   00092148 .. 000a2140 (thread main)
  a chunk: 37523 loop iterations, about 100 us

-- part A: 8 workers of 100 chunks of 100 us, no affinity, one CPU
  worker 0: 100 chunks, ran    43 .. 80065 us, on cores 0, 0 migrations
  worker 1: 100 chunks, ran   452 .. 80087 us, on cores 0, 0 migrations
  worker 2: 100 chunks, ran  1452 .. 80110 us, on cores 0, 0 migrations
  worker 3: 100 chunks, ran  2452 .. 80132 us, on cores 0, 0 migrations
  worker 4: 100 chunks, ran  3452 .. 80155 us, on cores 0, 0 migrations
  worker 5: 100 chunks, ran  4452 .. 80177 us, on cores 0, 0 migrations
  worker 6: 100 chunks, ran  5452 .. 80199 us, on cores 0, 0 migrations
  worker 7: 100 chunks, ran  6452 .. 80222 us, on cores 0, 0 migrations
  80000 us of work in 80247 us: 1.00 x; 88 time slices
  [ok] every worker did its 100 chunks
  [ok] all 8 were under way before the first one ended
  [ok] the CPU went round the eight in time slices (at least 32)
  [ok] one CPU: the work took its own time

-- part B: fairness: the 8 count chunks for 400 ms
  chunks: 498 499 499 499 499 499 499 499
  chunks per worker: 498 .. 499, 3991 in all (1 cores x 400 ms = 4000 chunks of 100 us)
  [ok] each got its share: the fewest at least 90 % of the most
  [ok] the cores were busy all the time (at least 95 %)

  heap: 16640 B before, 16640 B after
  [ok] the heap is back to its level
RESULT: PASS (eight workers time-sliced on one CPU, fair shares; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 18 balancing (4 CPU) ==+

Lesson 18, four CPUs: threads without affinity, where they run, and moving one.
  .data   00092a30 .. 00092f70
  heap    00376000 .. 04376000
  stack   000a1198 .. 000b1190 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
  a chunk: 37523 loop iterations, about 100 us

-- part A: 8 workers of 100 chunks of 100 us, no affinity, four CPUs
  worker 0: 100 chunks, ran    47 .. 20082 us, on cores 0, 0 migrations
  worker 1: 100 chunks, ran   769 .. 20115 us, on cores 01, 1 migrations
  worker 2: 100 chunks, ran   775 .. 20148 us, on cores 02, 1 migrations
  worker 3: 100 chunks, ran   781 .. 20181 us, on cores 03, 1 migrations
  worker 4: 100 chunks, ran   979 .. 20219 us, on cores 0, 0 migrations
  worker 5: 100 chunks, ran  1769 .. 20801 us, on cores 1, 0 migrations
  worker 6: 100 chunks, ran  1775 .. 20807 us, on cores 2, 0 migrations
  worker 7: 100 chunks, ran  1781 .. 20810 us, on cores 3, 0 migrations
  80000 us of work in 20989 us: 3.81 x; cores used 0123; 3 migrations
  [ok] every worker did its 100 chunks
  [ok] all 8 were under way before the first one ended
  [ok] the eight floating workers ran on all four cores
  [ok] floating workers moved between cores
  [ok] four cores did the work at least 3.50x as fast as one

-- part B: fairness: the 8 count chunks for 400 ms
  chunks: 1992 1994 1994 1994 1993 1986 1986 1986
  chunks per worker: 1986 .. 1994, 15925 in all (4 cores x 400 ms = 16000 chunks of 100 us)
  [ok] each got its share: the fewest at least 90 % of the most
  [ok] the cores were busy all the time (at least 95 %)

-- part C: a floating mover among 4 floating workers; pinned to core 2, then 3, then free
  free, 100 ms: 789 chunks, on cores 0123
  [ok] free, the mover ran on more than one core
  pinned to core 2: first chunk there 1810 us after the change; then 491 chunks there, 0 elsewhere (cores 23)
  pinned to core 3: first chunk there 838 us after the change; then 499 chunks there, 0 elsewhere (cores 23)
  free again: first chunk there 61 us after the change; then 798 chunks there, 0 elsewhere (cores 0123)
  [ok] pinned to core 2: there within 3000 us, and nowhere else after
  [ok] pinned to core 3: there within 3000 us, and nowhere else after
  [ok] freed again, it left core 3

  heap: 17392 B before, 17392 B after
  [ok] the heap is back to its level
RESULT: PASS (eight floating workers over four cores, fair shares; a thread moved at run time; four CPUs)
```

## One CPU (QEMU)

```
+== RPi 4 B µOS++ tutorial : 18 balancing (1 CPU) ==+

Lesson 18, one CPU: threads without affinity, where they run, and moving one.
  .data   000914d0 .. 000919f0
  heap    00367000 .. 04367000
  stack   00092140 .. 000a2138 (thread main)
  a chunk: 53333 loop iterations, about 100 us

-- part A: 8 workers of 100 chunks of 100 us, no affinity, one CPU
  worker 0: 100 chunks, ran   359 .. 82730 us, on cores 0, 0 migrations
  worker 1: 100 chunks, ran   470 .. 80765 us, on cores 0, 0 migrations
  worker 2: 100 chunks, ran  1469 .. 81336 us, on cores 0, 0 migrations
  worker 3: 100 chunks, ran  2465 .. 82607 us, on cores 0, 0 migrations
  worker 4: 100 chunks, ran  3464 .. 81710 us, on cores 0, 0 migrations
  worker 5: 100 chunks, ran  4464 .. 81894 us, on cores 0, 0 migrations
  worker 6: 100 chunks, ran  5470 .. 82186 us, on cores 0, 0 migrations
  worker 7: 100 chunks, ran  6465 .. 82440 us, on cores 0, 0 migrations
  80000 us of work in 83297 us: 0.96 x; 89 time slices
  [ok] every worker did its 100 chunks
  [ok] all 8 were under way before the first one ended
  [ok] the CPU went round the eight in time slices (at least 32)
  [ok] one CPU: the work took its own time

-- part B: fairness: the 8 count chunks for 400 ms
  chunks: 486 495 495 493 490 494 494 494
  chunks per worker: 486 .. 495, 3941 in all (1 cores x 400 ms = 4000 chunks of 100 us)
  [ok] each got its share: the fewest at least 50 % of the most

  heap: 16640 B before, 16640 B after
  [ok] the heap is back to its level
RESULT: PASS (eight workers time-sliced on one CPU, fair shares; one CPU)
```

## Four CPUs (QEMU)

```
+== RPi 4 B µOS++ tutorial : 18 balancing (4 CPU) ==+

Lesson 18, four CPUs: threads without affinity, where they run, and moving one.
  .data   00092610 .. 00092b50
  heap    00376000 .. 04376000
  stack   000a1198 .. 000b1190 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
  a chunk: 53475 loop iterations, about 100 us

-- part A: 8 workers of 100 chunks of 100 us, no affinity, four CPUs
  worker 0: 100 chunks, ran   249 .. 20510 us, on cores 2, 0 migrations
  worker 1: 100 chunks, ran   318 .. 20526 us, on cores 0, 0 migrations
  worker 2: 100 chunks, ran   331 .. 20537 us, on cores 3, 0 migrations
  worker 3: 100 chunks, ran  1003 .. 21928 us, on cores 12, 1 migrations
  worker 4: 100 chunks, ran  1149 .. 20914 us, on cores 02, 1 migrations
  worker 5: 100 chunks, ran  1232 .. 20929 us, on cores 03, 1 migrations
  worker 6: 100 chunks, ran  1279 .. 21037 us, on cores 03, 1 migrations
  worker 7: 100 chunks, ran  2000 .. 22253 us, on cores 1, 0 migrations
  80000 us of work in 22343 us: 3.58 x; cores used 0123; 4 migrations
  [ok] every worker did its 100 chunks
  [ok] all 8 were under way before the first one ended
  [ok] the eight floating workers ran on all four cores
  [ok] floating workers moved between cores
  [ok] four cores did the work at least 1.50x as fast as one

-- part B: fairness: the 8 count chunks for 400 ms
  chunks: 1777 1976 1974 1977 1774 1970 1967 1968
  chunks per worker: 1774 .. 1977, 15383 in all (4 cores x 400 ms = 16000 chunks of 100 us)
  [ok] each got its share: the fewest at least 50 % of the most

-- part C: a floating mover among 4 floating workers; pinned to core 2, then 3, then free
  free, 100 ms: 755 chunks, on cores 0123
  [ok] free, the mover ran on more than one core
  pinned to core 2: first chunk there 902 us after the change; then 493 chunks there, 0 elsewhere (cores 2)
  pinned to core 3: first chunk there 23 us after the change; then 492 chunks there, 0 elsewhere (cores 3)
  free again: first chunk there 60 us after the change; then 778 chunks there, 0 elsewhere (cores 0123)
  [ok] pinned to core 2: there within 50000 us, and nowhere else after
  [ok] pinned to core 3: there within 50000 us, and nowhere else after
  [ok] freed again, it left core 3

  heap: 17392 B before, 17392 B after
  [ok] the heap is back to its level
RESULT: PASS (eight floating workers over four cores, fair shares; a thread moved at run time; four CPUs)
```
