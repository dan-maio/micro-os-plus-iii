# Lesson 02 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-02-threads-1cpu` | PASS | PASS, 12 s |
| `tutor-02-threads-4cpu` | PASS | PASS, 13 s |

Run on 2026-10-22, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`.
The board's verdict lines:

```
RESULT: PASS (4 threads, 72 samples in 3 regions, joined, round-robin, results exact, one CPU)
RESULT: PASS (4 threads, 72 samples in 3 regions, joined, one per core, results exact, four CPUs)
```

**The first run.** The first version of the lesson created the workers from
the main thread at the workers' own priority. Under QEMU the one-CPU run
then failed its round-robin check, with this trace:

```
w0:0 w1:0 w0:1 w1:1 w2:0 w0:2 w1:2 w2:1 w3:0 w1:3 w2:2 w3:1 w0:3 w2:3 w3:2 w3:3
```

Each worker started its turn as soon as it was created, and the main thread
— at the same priority, between two creations — was one more participant in
the round-robin. The lesson now raises the main thread to `above_normal`
while it creates the workers; the trace below is then a strict round-robin.

The full consoles below are the QEMU runs (the board's console is the UART).

## One CPU (QEMU)

```
+== RPi 4 B µOS++ tutorial : 02 threads (1 CPU) ==+

Lesson 02, one CPU: 4 worker threads, 18 samples each in 3 regions.
  .data   00091290 .. 00091ab0
  heap    0037e580 .. 0437e580
  stack   000a21c0 .. 000b21b8 (thread main)

-- creating the workers (main at above_normal, workers at normal)
  w0: stack 00092088 .. 0009a080 (static, .bss)
  w1: stack 0009a088 .. 000a2080 (static, .bss)
  w2: stack 043721b0 .. 0437a1a8 (allocated, heap)
  w3: stack 0436a0b0 .. 043720a8 (allocated, heap)
  [ok] the 4 workers joined
  [ok] each join() returned its worker's result

-- the trace (worker:step)
  w0:0 w1:0 w2:0 w3:0 w0:1 w1:1 w2:1 w3:1 w0:2 w1:2 w2:2 w3:2 w1:3 w2:3 w3:3 w0:3
  [ok] round-robin: every worker finished step k before any started k+1

-- the results
  w0: 18 samples, checksum feb95b71, max 9217 (#16) ok
  w1: 18 samples, checksum faa1c843, max 9711 (#109) ok
  w2: 18 samples, checksum a7ad6c5a, max 8989 (#212) ok
  w3: 18 samples, checksum 8fcc653e, max 9588 (#304) ok
  [ok] every worker's samples placed, sorted, checksum and max exact
  [ok] merged max 9711 (#109), expected 9711 (#109)
  [ok] heap back to 16640 B (threads, heap stacks, samples)
RESULT: PASS (4 threads, 72 samples in 3 regions, joined, round-robin, results exact, one CPU)
```

## Four CPUs (QEMU)

```
+== RPi 4 B µOS++ tutorial : 02 threads (4 CPU) ==+

Lesson 02, four CPUs: 4 worker threads, 18 samples each in 3 regions.
  .data   00091dc0 .. 000925f0
  heap    003835b0 .. 043835b0
  stack   000a7220 .. 000b7218 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

-- creating the workers (main at above_normal, workers at normal)
  w0 on core 0: stack 00093098 .. 0009b090 (static, .bss)
  w1 on core 1: stack 0009b098 .. 000a3090 (static, .bss)
  w2 on core 2: stack 04376ed0 .. 0437eec8 (allocated, heap)
  w3 on core 3: stack 0436edd0 .. 04376dc8 (allocated, heap)
  [ok] the 4 workers joined
  [ok] each join() returned its worker's result

-- the trace (worker:step@core)
  w3:0@c3 w1:0@c1 w0:0@c0 w2:0@c2 w2:1@c2 w3:1@c3 w0:1@c0 w1:1@c1 w1:2@c1 w3:2@c3 w0:2@c0 w2:2@c2 w2:3@c2 w0:3@c0 w1:3@c1 w3:3@c3
  [ok] every worker ran all its steps on its own core

-- the results
  w0: 18 samples, checksum feb95b71, max 9217 (#16) ok
  w1: 18 samples, checksum faa1c843, max 9711 (#109) ok
  w2: 18 samples, checksum a7ad6c5a, max 8989 (#212) ok
  w3: 18 samples, checksum 8fcc653e, max 9588 (#304) ok
  [ok] every worker's samples placed, sorted, checksum and max exact
  [ok] merged max 9711 (#109), expected 9711 (#109)
  [ok] heap back to 17392 B (threads, heap stacks, samples)
RESULT: PASS (4 threads, 72 samples in 3 regions, joined, one per core, results exact, four CPUs)
```

## What the numbers show

- Workers 0 and 1 run on static stacks in `.bss`, workers 2 and 3 on stacks
  the kernel allocated inside the heap; every worker's stack samples lie in
  its own stack.
- With one CPU the trace is round-robin: steps 0, 1 and 2 in creation order,
  and all four workers finish a step before any starts the next. Inside a
  group the order may change (here w0 is last in step 3, its longest step:
  it frees six heap samples), since a timer tick can hand the CPU to the next
  thread of the same priority; the grouping holds, because every worker
  yields after each step.
- With four CPUs every step of worker `w` ran on core `w`, and the order
  across workers is different on every run: they run at the same time.
- The per-worker checksums (`feb95b71`, `faa1c843`, `a7ad6c5a`, `8fcc653e`)
  and maxima are the same in both versions and equal the references; worker
  0's maximum is lesson 01's (9217, #16), the same data. The merged maximum
  is worker 1's, 9711 (#109).
- The heap returns to its level once the threads are deleted: the thread
  objects, the two kernel-allocated stacks and the 24 heap samples.
