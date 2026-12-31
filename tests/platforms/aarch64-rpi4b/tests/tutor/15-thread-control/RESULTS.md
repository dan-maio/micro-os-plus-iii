# Lesson 15 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-15-thread-control-1cpu` | PASS | PASS, 18 s |
| `tutor-15-thread-control-4cpu` | PASS | PASS, 22 s |

Run on 2026-10-23, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's), with the two kernel
fixes of this lesson.

| | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| stack used: start / depth 4 / 8 / 16 (of 8184 B) | 808 / 1464 / 2552 / 4728 B | the same | the same | the same |
| per frame (256 B array) | 272 B | 272 B | 272 B | 272 B |
| shallow thread, interrupted | +320 B | +384 B | +320 B | +384 B |
| pulse's CPU time (100 ms of work) | 100.06 ms | 100.13–100.14 ms | 100.33 ms | 100.40 ms |
| times the pulse was scheduled | 152 | 151–152 | 151 | 152 |
| all threads' CPU time / elapsed | 1.00 | 4.00 | 1.00 | 4.00 |
| `kill ()` of the spinner running on core 2 | — | 4 µs | — | 94 µs |

Before the fixes (QEMU, four CPUs): the three pulses got 55.6, 16.7 and
13.8 ms of CPU, all threads 1.00x the elapsed time; and `kill ()` of the
running spinner never returned.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 15 thread control (1 CPU) ==+

Lesson 15, one CPU: a thread's states, suspend/resume, interrupt, kill; its stack; its statistics.
  .data   00092d20 .. 00093240
  heap    00369000 .. 04369000
  stack   00094238 .. 000a4230 (thread main)

-- part A: a worker (above_normal) paused and resumed 5 times, interrupted twice, killed
  the worker saw itself running (core 0); it paused 5 times, each time suspended until resumed
  [ok] a thread sees itself running
  [ok] suspended after each pause, it ran again only when resumed (5 times)
  waiting (suspended): interrupt() -> EINTR, flag set, cleared yes; sleeping 100 s: interrupt() after 5 ticks -> EINTR after 5 ticks
  [ok] a wait interrupted returns EINTR; the flag stays set until cleared
  [ok] a sleep interrupted returns EINTR at once
  waiting forever: kill() -> ok, state destroyed; a post then stays (value 1), phase 3
  [ok] a waiting thread killed: destroyed, and no longer on the semaphore's list
  a lower thread just created: ready; kill() -> ok, state destroyed, ran 0
  [ok] a ready thread killed before it ran
  a higher thread that returned: terminated; joined: destroyed, its result 42
  [ok] a returned thread is terminated until reaped; join gives its result

-- part B: the stack's high-water mark: recursion of 0, 4, 8, 16 frames of 256 B; interrupts
  of 8184 B: depth 0 used 808 B (the frame the thread started from), depth 4 1464 B, 8 2552 B, 16 4728 B -> 272 and 272 B per frame; shallow but interrupted: 1128 B (+320 B); 0 run(s) again after a tick
  the main thread: 2320 B of 65528 B used
  [ok] the high-water mark grows with the depth, within the stack
  [ok] each frame costs its 256 B array plus a few words, the same at every depth
  [ok] an interrupt's frame lands on the interrupted thread's stack

-- part C: statistics: 1 pulse (50 x 2000 us of work, 2-tick sleeps) above 1 hog
  pulse 0: 100064 us of CPU, scheduled 152 times; hog 0: 99839 us
  elapsed 199915 us; all threads' CPU time 199915 us = 1.00 x elapsed
  [ok] each pulse used about 100000 us of CPU and was scheduled at least 50 times
  [ok] each hog had the rest of its core
  [ok] the CPU time of all threads adds up to 1 x the elapsed time
  [ok] heap back to 16656 B
RESULT: PASS (states, suspend/resume, interrupt and kill; stack high-water marks; CPU time adding up; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 15 thread control (4 CPU) ==+

Lesson 15, four CPUs: a thread's states, suspend/resume, interrupt, kill; its stack; its statistics.
  .data   00093d40 .. 00094280
  heap    0036e000 .. 0436e000
  stack   00099288 .. 000a9280 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler

-- part A: a worker (above_normal, on core 1) paused and resumed 5 times, interrupted twice, killed
  the worker saw itself running (core 1); it paused 5 times, each time suspended until resumed
  [ok] a thread sees itself running
  [ok] suspended after each pause, it ran again only when resumed (5 times)
  [ok] the worker ran on core 1
  waiting (suspended): interrupt() -> EINTR, flag set, cleared yes; sleeping 100 s: interrupt() after 5 ticks -> EINTR after 5 ticks
  [ok] a wait interrupted returns EINTR; the flag stays set until cleared
  [ok] a sleep interrupted returns EINTR at once
  waiting forever: kill() -> ok, state destroyed; a post then stays (value 1), phase 3
  [ok] a waiting thread killed: destroyed, and no longer on the semaphore's list
  a lower thread just created: ready; kill() -> ok, state destroyed, ran 0
  [ok] a ready thread killed before it ran
  a higher thread that returned: terminated; joined: destroyed, its result 42
  [ok] a returned thread is terminated until reaped; join gives its result

-- part B: the stack's high-water mark: recursion of 0, 4, 8, 16 frames of 256 B; interrupts
  of 8184 B: depth 0 used 808 B (the frame the thread started from), depth 4 1464 B, 8 2552 B, 16 4728 B -> 272 and 272 B per frame; shallow but interrupted: 1192 B (+384 B); 0 run(s) again after a tick
  the main thread: 2448 B of 65528 B used
  [ok] the high-water mark grows with the depth, within the stack
  [ok] each frame costs its 256 B array plus a few words, the same at every depth
  [ok] an interrupt's frame lands on the interrupted thread's stack

-- part C: statistics: 3 pulses (50 x 2000 us of work, 2-tick sleeps) above 3 hogs, one of each on cores 1, 2, 3
  pulse 0: 100134 us of CPU, scheduled 151 times; hog 0: 99021 us
  pulse 1: 100127 us of CPU, scheduled 151 times; hog 1: 99015 us
  pulse 2: 100130 us of CPU, scheduled 152 times; hog 2: 99001 us
  elapsed 199162 us; all threads' CPU time 798125 us = 4.00 x elapsed
  [ok] each pulse used about 100000 us of CPU and was scheduled at least 50 times
  [ok] each hog had the rest of its core
  [ok] the CPU time of all threads adds up to 4 x the elapsed time

-- part D: kill a thread while it runs on core 2
  spinner on core 2: running; kill() -> ok in 4 us, state destroyed; it spun 0 more times after
  [ok] the spinner was running on core 2
  [ok] killed while running on another core: it stopped there, at once
  [ok] heap back to 17456 B
RESULT: PASS (states, suspend/resume, interrupt and kill across cores; stack high-water marks; CPU time adding up over four CPUs; a running thread killed; four CPUs)
```
