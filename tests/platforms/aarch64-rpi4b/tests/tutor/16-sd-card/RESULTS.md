# Lesson 16 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-16-sd-card-1cpu` | PASS (no card) | PASS, 11 s |
| `tutor-16-sd-card-4cpu` | PASS (no card) | PASS, 13 s |

Run on 2026-10-24, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`), with this lesson's fix of `os-mqueue.cpp`. On the board
the logger's lines reach only the UART, so the board consoles below are
what the main thread printed on the console: its first lines, then, after
the logger stopped, the parts' results again, the read-back and the verdict.
The QEMU consoles have every line (the burst lines shortened here).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| card ready | 22 ms | 22 ms | — | — |
| part A: lines taken before `say ()` returned | 40 of 40 | 40 of 40 | 40 of 40 | 40 of 40 |
| part A: one `say ()` (the line's UART time) | 1491 µs | 1491 µs | 18 µs | 17 µs |
| part B: queued without waiting / waited | 64 / 236 | 64 / 236 | 64 / 236 | 64 / 236 |
| part B: one `say ()`, queued / waited | 1 / 1688 µs | 1 / 1712 µs | 4 / 15 µs | 4 / 16 µs |
| quiet write-outs | 1 | 1 | 1 | 1 |
| part C: lines, out of order, producer switches | — | 300, 0, 299 | — | 300, 0, 243 |
| part C: lines that waited, cores 1 / 2 / 3 | — | 78 / 78 / 78 | — | 66 / 63 / 86 |
| written out: full / quiet / sync | 1 / 1 / 4 | 2 / 1 / 6 | 1 / 1 / 4 | 2 / 1 / 6 |
| the longest append | 19.1 ms | 22.3 ms | — | — |
| on the card (read back) | 6870 B, 355 lines | 13801 B, 666 lines | — | — |

Before the fix (QEMU, both versions): 65 lines of part B went in without
waiting, 235 waited — the main thread, resumed by the logger's first
receive after a wait, did not run until the logger's next kernel call.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 16 sd card (1 CPU) ==+

Lesson 16, one CPU: one logger thread owns the SD card; the other threads send it lines.
  .data   00097360 .. 00097890
  heap    00370000 .. 04370000
  stack   0009af58 .. 000aaf50 (thread main)

-- the card: init, mount the FAT32 volume, tests/ ready
  the parts, again: A 40 of 40 lines printed before say () returned (1491 us each), 0 waited;
  B 64 queued at once (1 us each, 0 taken meanwhile), then 236 waited (1688 us each) from line 64; 1 quiet write-out
  352 say () calls, 355 lines, 6870 B; written out 6 times: 1 full, 1 quiet, 4 sync; 0 write errors
  [ok] the buffer was written out when full and on every sync
  tests/tutor16.log: 6870 B and 355 lines on the card; the longest append took 19111 us
  [ok] the log read back: its size, CRC-32 and lines are those written
  heap: 16640 B before the card, 16640 B after
  [ok] the heap is back to its level
RESULT: PASS (the SD log verified)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 16 sd card (4 CPU) ==+

Lesson 16, four CPUs: one logger thread owns the SD card; the other threads send it lines.
  .data   00098570 .. 00098ac0
  heap    00375000 .. 04375000
  stack   0009ffd8 .. 000affd0 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

-- the card: init, mount the FAT32 volume, tests/ ready
  the parts, again: A 40 of 40 lines printed before say () returned (1491 us each), 0 waited;
  B 64 queued at once (1 us each, 0 taken meanwhile), then 236 waited (1712 us each) from line 64; 1 quiet write-out
  C 300 lines, 0 out of order, 299 producer switches; waited 78 / 78 / 78 on cores 1 / 2 / 3
  662 say () calls, 666 lines, 13801 B; written out 9 times: 2 full, 1 quiet, 6 sync; 0 write errors
  [ok] the buffer was written out when full and on every sync
  tests/tutor16.log: 13801 B and 666 lines on the card; the longest append took 22312 us
  [ok] the log read back: its size, CRC-32 and lines are those written
  heap: 17392 B before the card, 17392 B after
  [ok] the heap is back to its level
RESULT: PASS (the SD log verified)
```

## One CPU (QEMU)

```
+== RPi 4 B µOS++ tutorial : 16 sd card (1 CPU) ==+

Lesson 16, one CPU: one logger thread owns the SD card; the other threads send it lines.
  .data   000934e0 .. 00093a00
  heap    0036c000 .. 0436c000
  stack   00096f48 .. 000a6f40 (thread main)

-- the card: none in this image (QEMU): the lines go to the UART only
  every line from now on goes through the logger, to the UART

-- part A: the logger (above_normal) above the producer: 40 lines
A 00 value   781
A 01 value  9208
A 02 value  7316
… (35 more lines)
A 38 value   631
A 39 value  2884
  40 of 40 lines printed before say () returned, 0 waited for a slot; say () took 18 us each
  [ok] above the producer, the logger takes each line at once

-- part B: the logger lowered to below_normal; a burst of 300 lines into a queue of 64
B 000 value   992
B 001 value  3564
B 002 value  7527
… (295 more lines)
B 298 value  8590
B 299 value  7017
  64 lines queued without waiting (4 us each), the logger had taken 0 of them;
  then 236 waited for a slot (15 us each), from line 64
  [ok] below the producer, the queue takes 64 lines; then each line waits for a slot
  one line, then 1200 ms quiet
  the buffer was written out 1 time(s) while quiet
  [ok] half a second without a line writes out the buffer, once

-- the log read back
  the parts, again: A 40 of 40 lines printed before say () returned (18 us each), 0 waited;
  B 64 queued at once (4 us each, 0 taken meanwhile), then 236 waited (15 us each) from line 64; 1 quiet write-out
  352 say () calls, 355 lines, 6840 B; written out 6 times: 1 full, 1 quiet, 4 sync; 0 write errors
  [ok] the buffer was written out when full and on every sync
  no card in this image: the read-back is skipped
  heap: 16640 B before the card, 16640 B after
  [ok] the heap is back to its level
RESULT: PASS (no SD card in this image)
```

## Four CPUs (QEMU)

```
+== RPi 4 B µOS++ tutorial : 16 sd card (4 CPU) ==+

Lesson 16, four CPUs: one logger thread owns the SD card; the other threads send it lines.
  .data   000946f0 .. 00094c20
  heap    00371000 .. 04371000
  stack   0009bfc8 .. 000abfc0 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

-- the card: none in this image (QEMU): the lines go to the UART only
  every line from now on goes through the logger, to the UART

-- part A: the logger (above_normal, core 0) above the producer: 40 lines
A 00 value   781
A 01 value  9208
A 02 value  7316
… (35 more lines)
A 38 value   631
A 39 value  2884
  40 of 40 lines printed before say () returned, 0 waited for a slot; say () took 17 us each
  [ok] above the producer, the logger takes each line at once

-- part B: the logger lowered to below_normal; a burst of 300 lines into a queue of 64
B 000 value   992
B 001 value  3564
B 002 value  7527
… (295 more lines)
B 298 value  8590
B 299 value  7017
  64 lines queued without waiting (4 us each), the logger had taken 0 of them;
  then 236 waited for a slot (16 us each), from line 64
  [ok] below the producer, the queue takes 64 lines; then each line waits for a slot
  one line, then 1200 ms quiet
  the buffer was written out 1 time(s) while quiet
  [ok] half a second without a line writes out the buffer, once

-- part C: three producers on cores 1-3, 100 lines each, at once; the logger on core 0
C c1 000 value   118
C c2 000 value  9455
C c3 000 value  4328
… (295 more lines)
C c3 098 value  3842
C c3 099 value  1885
  producer 1: ran on core 1, 100 lines taken, 66 waited for a slot
  producer 2: ran on core 2, 100 lines taken, 63 waited for a slot
  producer 3: ran on core 3, 100 lines taken, 86 waited for a slot
  300 lines; out of their producer's order: 0; the logger switched producer 243 times
  [ok] each producer ran on its core
  [ok] every line arrived, each producer's in its order
  [ok] the lines of the three cores arrived mixed
  [ok] three producers outran the one logger: they waited for slots
  [ok] the logger ran only on core 0

-- the log read back
  the parts, again: A 40 of 40 lines printed before say () returned (17 us each), 0 waited;
  B 64 queued at once (4 us each, 0 taken meanwhile), then 236 waited (16 us each) from line 64; 1 quiet write-out
  C 300 lines, 0 out of order, 243 producer switches; waited 66 / 63 / 86 on cores 1 / 2 / 3
  662 say () calls, 666 lines, 13771 B; written out 9 times: 2 full, 1 quiet, 6 sync; 0 write errors
  [ok] the buffer was written out when full and on every sync
  no card in this image: the read-back is skipped
  heap: 17392 B before the card, 17392 B after
  [ok] the heap is back to its level
RESULT: PASS (no SD card in this image)
```
