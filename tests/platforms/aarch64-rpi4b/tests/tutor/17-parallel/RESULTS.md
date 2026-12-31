# Lesson 17 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-17-parallel-1cpu` | PASS | PASS, 13 s |
| `tutor-17-parallel-4cpu` | PASS | PASS, 20 s |

Run on 2026-10-24, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the board consoles below are the board's).

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| A: one list of 4096, sort + max | 48.27 ms | 48.35 ms | 20.92 ms | 19.97 ms |
| B: four sorts of 1024 on one core / merge + reduction | 3650 / 166 µs | 3643 / 163 µs | 4679 / 275 µs | 4410 / 297 µs |
| A / B | 12.65 | 12.70 | 4.22 | 4.24 |
| C: four sorts, one per core / merge + reduction | — | 918 / 198 µs | — | 1058 / 155 µs |
| the sorts, B / C | — | 3.97 | — | 4.17 |
| with the merge (Amdahl's bound) | — | 3.41 (3.55) | — | 3.88 (3.36) |
| A / C | — | 43.33 | — | 16.46 |
| the threads' creation and join, B / C | 32 µs / — | 37 / 39 µs | 821 µs / — | 769 / 185 µs |

Every part: checksum `80cee5e8`, max 9999 (id 3966), as the reference.
Under QEMU the cores are host threads and part B's one core is slowed by
its time slices more than part C's four: its speed-ups pass the bound, and
are not a measurement.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 17 parallel (1 CPU) ==+

Lesson 17, one CPU: the work split, merged, measured.
  .data   00092360 .. 00092880
  heap    00370000 .. 04370000
  stack   00093170 .. 000a3168 (thread main)

  the reference (an array, no list code): checksum 80cee5e8, max 9999 (id 3966)
  4096 samples on the heap, 4096 in place
  [ok] every sample is on the heap, sealed

-- part A: the reference time: 4096 samples, one list, one thread
  sort + max 48272 us; checksum 80cee5e8, max 9999 (id 3966)
  [ok] one list: sorted order and max are the reference's

-- part B: split in four, the workers all on the one CPU; merged, maxima reduced
  worker 0: samples    1..1024, core 0, ran      4 ..   3650 us after the start, its max 9980 (id 540)
  worker 1: samples 1025..2048, core 0, ran    483 ..   1397 us after the start, its max 9993 (id 1348)
  worker 2: samples 2049..3072, core 0, ran   1399 ..   3305 us after the start, its max 9992 (id 2456)
  worker 3: samples 3073..4096, core 0, ran   1483 ..   2386 us after the start, its max 9999 (id 3966)
  split: sorts 3650 us, merge + reduction 166 us (the threads' creation and join: 32 us more);
  4096 samples, checksum 80cee5e8, max 9999 (id 3966)
  part A / part B = 12.65: four sorts of 1024 cost about a quarter of one of 4096 (the algorithm, not the CPUs)
  [ok] split and merged: the reference's order, checksum and max
  [ok] the split alone is at least 3.00x faster (O(n^2) sort)

  heap: 16640 B before the set, 16640 B after
  [ok] the heap is back to its level
RESULT: PASS (4096 samples sorted whole and split, as the reference; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 17 parallel (4 CPU) ==+

Lesson 17, four CPUs: the work split, merged, measured.
  .data   00093200 .. 00093730
  heap    00375000 .. 04375000
  stack   000981b8 .. 000a81b0 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

  the reference (an array, no list code): checksum 80cee5e8, max 9999 (id 3966)
  4096 samples on the heap, 4096 in place
  [ok] every sample is on the heap, sealed

-- part A: the reference time: 4096 samples, one list, one thread
  sort + max 48352 us; checksum 80cee5e8, max 9999 (id 3966)
  [ok] one list: sorted order and max are the reference's

-- part B: split in four, the workers all on core 0; merged, maxima reduced
  worker 0: samples    1..1024, core 0, ran      4 ..   2820 us after the start, its max 9980 (id 540)
  worker 1: samples 1025..2048, core 0, ran    873 ..   1786 us after the start, its max 9993 (id 1348)
  worker 2: samples 2049..3072, core 0, ran   1788 ..   3643 us after the start, its max 9992 (id 2456)
  worker 3: samples 3073..4096, core 0, ran   1873 ..   2775 us after the start, its max 9999 (id 3966)
  split: sorts 3643 us, merge + reduction 163 us (the threads' creation and join: 37 us more);
  4096 samples, checksum 80cee5e8, max 9999 (id 3966)
  part A / part B = 12.70: four sorts of 1024 cost about a quarter of one of 4096 (the algorithm, not the CPUs)
  [ok] split and merged: the reference's order, checksum and max
  [ok] the four workers ran on core 0
  [ok] the split alone is at least 3.00x faster (O(n^2) sort)

-- part C: the same four workers, one on each core
  worker 0: samples    1..1024, core 0, ran      9 ..    915 us after the start, its max 9980 (id 540)
  worker 1: samples 1025..2048, core 1, ran      3 ..    918 us after the start, its max 9993 (id 1348)
  worker 2: samples 2049..3072, core 2, ran      5 ..    909 us after the start, its max 9992 (id 2456)
  worker 3: samples 3073..4096, core 3, ran      8 ..    911 us after the start, its max 9999 (id 3966)
  parallel: sorts 918 us, merge + reduction 198 us (the threads' creation and join: 39 us more);
  4096 samples, checksum 80cee5e8, max 9999 (id 3966)
  the sorts: 3.97 x faster on four cores; with the merge: 3.41 x (Amdahl's bound for this merge: 3.55 x)
  counting the threads' creation and join too: 3.33 x; part A / part C = 43.33
  [ok] in parallel: the reference's order, checksum and max
  [ok] worker k ran on core k
  [ok] the four sorts at least 3.00x faster on four cores

  heap: 17392 B before the set, 17392 B after
  [ok] the heap is back to its level
RESULT: PASS (4096 samples sorted split and in parallel, as the reference; the speed-ups measured; four CPUs)
```

## One CPU (QEMU)

```
+== RPi 4 B µOS++ tutorial : 17 parallel (1 CPU) ==+

Lesson 17, one CPU: the work split, merged, measured.
  .data   00091fb0 .. 000924d0
  heap    00370000 .. 04370000
  stack   00093168 .. 000a3160 (thread main)

  the reference (an array, no list code): checksum 80cee5e8, max 9999 (id 3966)
  4096 samples on the heap, 4096 in place
  [ok] every sample is on the heap, sealed

-- part A: the reference time: 4096 samples, one list, one thread
  sort + max 20920 us; checksum 80cee5e8, max 9999 (id 3966)
  [ok] one list: sorted order and max are the reference's

-- part B: split in four, the workers all on the one CPU; merged, maxima reduced
  worker 0: samples    1..1024, core 0, ran    374 ..   4419 us after the start, its max 9980 (id 540)
  worker 1: samples 1025..2048, core 0, ran   1032 ..   2006 us after the start, its max 9993 (id 1348)
  worker 2: samples 2049..3072, core 0, ran   2027 ..   4666 us after the start, its max 9992 (id 2456)
  worker 3: samples 3073..4096, core 0, ran   3035 ..   4679 us after the start, its max 9999 (id 3966)
  split: sorts 4679 us, merge + reduction 275 us (the threads' creation and join: 821 us more);
  4096 samples, checksum 80cee5e8, max 9999 (id 3966)
  part A / part B = 4.22: four sorts of 1024 cost about a quarter of one of 4096 (the algorithm, not the CPUs)
  [ok] split and merged: the reference's order, checksum and max
  [ok] the split alone is at least 1.50x faster (O(n^2) sort)

  heap: 16640 B before the set, 16640 B after
  [ok] the heap is back to its level
RESULT: PASS (4096 samples sorted whole and split, as the reference; one CPU)
```

## Four CPUs (QEMU)

```
+== RPi 4 B µOS++ tutorial : 17 parallel (4 CPU) ==+

Lesson 17, four CPUs: the work split, merged, measured.
  .data   00092e20 .. 00093350
  heap    00375000 .. 04375000
  stack   000981b8 .. 000a81b0 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

  the reference (an array, no list code): checksum 80cee5e8, max 9999 (id 3966)
  4096 samples on the heap, 4096 in place
  [ok] every sample is on the heap, sealed

-- part A: the reference time: 4096 samples, one list, one thread
  sort + max 19967 us; checksum 80cee5e8, max 9999 (id 3966)
  [ok] one list: sorted order and max are the reference's

-- part B: split in four, the workers all on core 0; merged, maxima reduced
  worker 0: samples    1..1024, core 0, ran    394 ..   4392 us after the start, its max 9980 (id 540)
  worker 1: samples 1025..2048, core 0, ran   1224 ..   2173 us after the start, its max 9993 (id 1348)
  worker 2: samples 2049..3072, core 0, ran   2279 ..   4410 us after the start, its max 9992 (id 2456)
  worker 3: samples 3073..4096, core 0, ran   3220 ..   4150 us after the start, its max 9999 (id 3966)
  split: sorts 4410 us, merge + reduction 297 us (the threads' creation and join: 769 us more);
  4096 samples, checksum 80cee5e8, max 9999 (id 3966)
  part A / part B = 4.24: four sorts of 1024 cost about a quarter of one of 4096 (the algorithm, not the CPUs)
  [ok] split and merged: the reference's order, checksum and max
  [ok] the four workers ran on core 0
  [ok] the split alone is at least 1.50x faster (O(n^2) sort)

-- part C: the same four workers, one on each core
  worker 0: samples    1..1024, core 0, ran      8 ..    991 us after the start, its max 9980 (id 540)
  worker 1: samples 1025..2048, core 1, ran     90 ..   1058 us after the start, its max 9993 (id 1348)
  worker 2: samples 2049..3072, core 2, ran     91 ..   1053 us after the start, its max 9992 (id 2456)
  worker 3: samples 3073..4096, core 3, ran      5 ..    958 us after the start, its max 9999 (id 3966)
  parallel: sorts 1058 us, merge + reduction 155 us (the threads' creation and join: 185 us more);
  4096 samples, checksum 80cee5e8, max 9999 (id 3966)
  the sorts: 4.17 x faster on four cores; with the merge: 3.88 x (Amdahl's bound for this merge: 3.36 x)
  counting the threads' creation and join too: 3.92 x; part A / part C = 16.46
  [ok] in parallel: the reference's order, checksum and max
  [ok] worker k ran on core k
  [ok] the four sorts at least 1.20x faster on four cores

  heap: 17392 B before the set, 17392 B after
  [ok] the heap is back to its level
RESULT: PASS (4096 samples sorted split and in parallel, as the reference; the speed-ups measured; four CPUs)
```
