# Lesson 06 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-06-priority-inversion-1cpu` | PASS | PASS, 10 s |
| `tutor-06-priority-inversion-4cpu` | PASS (4 runs) | PASS, 12 s |

Run on 2026-10-22, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`
(`SEMI_PRINTS=1`: the consoles below are the board's).

| H's wait (µs) | 1 CPU, board | 4 CPUs, board | 1 CPU, QEMU | 4 CPUs, QEMU |
|---|---|---|---|---|
| `none` | 100 015 | 100 015 (all on core 1) | 100 684 | 100 648 |
| `inherit` | 19 004 | 19 099 | 19 157 | 19 885 |
| `protect` | 18 235 | 19 124 | 18 413 | 19 166 |
| `none`, M on core 2 | — | 19 074 | — | 19 306 |

With `none` the wait is M's 100 ms to the microsecond: H is held exactly as
long as the unrelated medium thread computes. With either protocol it is
the rest of L's 20 ms section, and moving M to another core removes the
inversion even without one.

## One CPU (board)

```
+== RPi 4 B µOS++ tutorial : 06 priority inversion (1 CPU) ==+
Lesson 06, one CPU: priority inversion, and the protocols that bound it.
  .data   00091bf0 .. 00092a10
  heap    0036f590 .. 0436f590
  stack   00093178 .. 000a3170 (thread main)
-- L (low) holds the mutex 20 ms; H (high) asks for it; M (normal) computes 100 ms
  none                                H waited 100015 us; L at low while holding, 38 sorts; M ran while H waited
  inherit                             H waited  19004 us; L at high while holding, 2048 sorts; M ran after H
  protect                             H waited  18235 us; L at high while holding, 2048 sorts; M ran after H
  [ok] none: H waited M's whole 100 ms (priority inversion)
  [ok] inherit: H waited at most one critical section (20 ms)
  [ok] protect: H waited at most one critical section
  [ok] L ran at low with none, at high with inherit (H's) and with protect (the ceiling)
  [ok] the shared list intact after every scenario (72 samples, checksum exact)
  [ok] heap back to 16640 B
RESULT: PASS (none lets M invert H; inherit and protect bound H to one critical section; one CPU)
```

## Four CPUs (board)

```
+== RPi 4 B µOS++ tutorial : 06 priority inversion (4 CPU) ==+
Lesson 06, four CPUs: priority inversion, and the protocols that bound it.
  .data   00092830 .. 00093660
  heap    003745c0 .. 043745c0
  stack   000981c0 .. 000a81b8 (thread main)
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
-- L (low) holds the mutex 20 ms; H (high) asks for it; M (normal) computes 100 ms
  none     (all on core 1)            H waited 100015 us; L at low while holding, 9 sorts; M ran while H waited
  inherit  (all on core 1)            H waited  19099 us; L at high while holding, 2016 sorts; M ran after H
  protect  (all on core 1)            H waited  19124 us; L at high while holding, 2016 sorts; M ran after H
  none     (M on core 2)              H waited  19074 us; L at low while holding, 2016 sorts; M ran while H waited
  [ok] none, one core: H waited M's whole 100 ms (priority inversion)
  [ok] inherit, one core: H waited at most one critical section (20 ms)
  [ok] protect, one core: H waited at most one critical section
  [ok] L ran at low with none, at high with inherit (H's) and with protect (the ceiling)
  [ok] none, M on another core: H waited at most one critical section
  [ok] the shared list intact after every scenario (72 samples, checksum exact)
  [ok] heap back to 17392 B
RESULT: PASS (inversion on one core with none, bounded by inherit and protect, gone with M on another core; four CPUs)
```
