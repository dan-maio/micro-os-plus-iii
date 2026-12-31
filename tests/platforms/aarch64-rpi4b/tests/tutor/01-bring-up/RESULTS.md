# Lesson 01 — Results

| Version | QEMU (`raspi4b`) | Board (Raspberry Pi 4 B, `hw.sh … 180`) |
|---|---|---|
| `tutor-01-bring-up-1cpu` | PASS | PASS, 11 s |
| `tutor-01-bring-up-4cpu` | PASS | PASS, 13 s |

Run on 2026-10-22, golden workspace, build `aarch64-rpi4b-cmake-gcc-debug`.
The board's verdict line, from the runner's OpenOCD log:

```
RESULT: PASS (24 samples in 3 regions, sorted, max and checksum exact, one CPU)
RESULT: PASS (24 samples in 3 regions, sorted, max and checksum exact, four CPUs)
```

On the board the console is the UART; only the verdict reaches
semihosting. The full consoles below are the QEMU runs (QEMU mirrors every
line). The addresses differ between the QEMU and the board images (the same
linker script, `test/boards/rpi4b/linker.ld`, but different code:
`QEMU_BUILD` or `HW_BUILD`), and between the two versions (the SMP kernel is
larger); the work and its results do not.

## One CPU (QEMU)

```
+== RPi 4 B µOS++ tutorial : 01 bring-up (1 CPU) ==+

Lesson 01, one CPU: 24 samples in 3 regions, one list, sort and max.
  .data   00090b20 .. 00091140
  heap    0036e580 .. 0436e580
  stack   00092138 .. 000a2130 (thread main)

-- the list
  [ok] 24 samples in the list
  [ok] 8 on the stack, 8 in .data, 8 on the heap
  [ok] every sample lies in the region it claims, seal intact

-- sorted (value id region)
   552  #9  .data
   729  #20 heap
   892  #23 heap
  1659  #18 heap
  1755  #5  stack
  2522  #0  stack
  2685  #3  stack
  2862  #14 .data
  4197  #7  stack
  4327  #2  stack
  4624  #21 heap
  4707  #1  stack
  5097  #12 .data
  5342  #19 heap
  5366  #15 .data
  5814  #10 .data
  5839  #6  stack
  7576  #17 heap
  7600  #13 .data
  8048  #8  .data
  8073  #4  stack
  8318  #11 .data
  8707  #22 heap
  9217  #16 heap
  [ok] the list is in ascending order
  [ok] checksum 7bb976a9, expected 7bb976a9
  [ok] max 9217 (#16), expected 9217 (#16)
  [ok] heap back to 16640 B
RESULT: PASS (24 samples in 3 regions, sorted, max and checksum exact, one CPU)
```

## Four CPUs (QEMU)

```
+== RPi 4 B µOS++ tutorial : 01 bring-up (4 CPU) ==+

Lesson 01, four CPUs: 24 samples in 3 regions, one list, sort and max.
  .data   00091640 .. 00091c70
  heap    003725b0 .. 043725b0
  stack   00096188 .. 000a6180 (thread main)

-- SMP bring-up
  main thread on core 0
  cores joined after 0 ms: c1=3 c2=3 c3=3
  [ok] cores 1-3 joined the scheduler
  core 0 idle thread: idle
  core 1 idle thread: idle1
  core 2 idle thread: idle2
  core 3 idle thread: idle3
  [ok] every core has its idle thread

-- the list (built on core 0)
  [ok] 24 samples in the list
  [ok] 8 on the stack, 8 in .data, 8 on the heap
  [ok] every sample lies in the region it claims, seal intact

-- sorted (value id region)
   552  #9  .data
   729  #20 heap
   892  #23 heap
  1659  #18 heap
  1755  #5  stack
  2522  #0  stack
  2685  #3  stack
  2862  #14 .data
  4197  #7  stack
  4327  #2  stack
  4624  #21 heap
  4707  #1  stack
  5097  #12 .data
  5342  #19 heap
  5366  #15 .data
  5814  #10 .data
  5839  #6  stack
  7576  #17 heap
  7600  #13 .data
  8048  #8  .data
  8073  #4  stack
  8318  #11 .data
  8707  #22 heap
  9217  #16 heap
  [ok] the list is in ascending order
  [ok] checksum 7bb976a9, expected 7bb976a9
  [ok] max 9217 (#16), expected 9217 (#16)
  [ok] heap back to 17392 B
RESULT: PASS (24 samples in 3 regions, sorted, max and checksum exact, four CPUs)
```

## What the numbers show

- The sorted order, the checksum (`7bb976a9`) and the maximum (9217, sample
  #16) are the same in both versions and equal the array reference.
- The samples from the three regions interleave freely in the sorted list:
  the intrusive list does not care where a node lives.
- The heap returns to its starting level once the 8 heap samples are
  deleted. The 4-CPU version starts higher (its secondary cores' boot
  threads), and returns to that level.
- With four CPUs the secondary cores join at once (`c1=3 c2=3 c3=3`), each
  with its own idle thread, while the work stays on core 0.
