# Lesson 17 — Parallel work: split, merge, measure

## 1. Theory

### Splitting the work

A job runs in parallel when it can be cut into parts that do not depend on
each other. Sorting can: sort each quarter of the data on its own, then
**merge** the sorted quarters — the merge takes the smallest of the four
heads, n times, so it costs O(n). Finding the maximum can too: each part
finds its own, then the four are **reduced** to one. The pattern —
*partition, compute, combine* — is the base of every parallel program.

The combine step must give exactly the result of the whole job. Here it
does by construction: the order is total (value, then id), so the merge of
four sorted lists is the one sorted list; of equal maxima the reduction
keeps the lowest id, as the maximum of the sorted list does.

### Two different speed-ups

Splitting changes the work before it changes the CPUs. The course's sort is
an insertion sort, O(n²): four sorts of n/4 cost 4 × (n/4)² = n²/4, a
quarter of one sort of n — **four times faster on the same core**, before a
second core is used. Whoever measures only "split versus whole" on four
cores credits the CPUs with what the algorithm did. So the lesson measures
three things:

- **A**, the whole job on one core: the reference time;
- **B**, the split job, all its parts on **one** core: the algorithm's gain
  (and the memory's, see below);
- **C**, the split job, one part per core: against B, the speed-up of
  running in parallel — at most the number of cores.

### Amdahl's law

The merge runs on one core after the parts, whatever the core count. If a
fraction *s* of the time is serial, *N* cores give at most
1 / (s + (1 − s) / N). With B's sorts taking *S* and its merge *M*, the
bound for C is (S + M) / (S / 4 + M). The serial part decides how far the
parallel part can go.

### What else costs

- **Creating and joining threads** costs microseconds, every time. For work
  of a millisecond it is not small: the lesson creates the workers first,
  lets them wait for a start signal, and times the work from that signal,
  apart from the creation and the join.
- **The cache.** A 4096-sample list is 128 KiB; a quarter is 32 KiB — the
  Cortex-A72's L1 data cache. The whole list's sort walks memory that does
  not fit in L1; a quarter's does. On the board this makes the split far
  more than 4 times faster; QEMU has no cache model.
- **Who runs when, on a core.** A thread that makes another thread of its
  own priority ready on its own core gives it the CPU, as a yield does. A
  dispatcher at the workers' priority would hand its core to the first
  worker it starts. The main thread therefore runs above the workers: it
  creates and signals all four, and they run when it waits.

## 2. In µOS++

- `thread` with `th_cpu_affinity` (lesson 02) for the placement; `join ()`.
- `semaphore_counting` — the start signal: four `post ()`s, one per worker.
- The work: `tutor::sort_list ()`, `max_of ()`, `checksum ()`,
  `reference ()` (`tutor/common/tutor.cpp`); the merge and the reduction are
  the lesson's.
- `tutor::second_timer::now_us ()` — the BCM2711 System Timer, one clock for
  every core, so a worker's start and end on core 2 compare with the signal
  given on core 0.

## 3. The lesson

**`1cpu/main.cpp`.** 4096 samples (seed 17, ids 1..4096) are made on the
heap, and the reference is computed on an array.

- *Part A.* The whole set as one list: sorted, maximum found, timed.
- *Part B.* Four workers (`below_normal`), each with a quarter (1024
  samples): link it into its own list, sort it, take its maximum. The main
  thread creates them, posts the start signal four times, joins them; then
  merges the four lists into one by relinking and reduces the four maxima.
  The workers share the one CPU (they time-slice at the tick).

**`4cpu/main.cpp`** first releases cores 1–3; parts A and B run on core 0.
And **part C**: the same four workers, worker *k* pinned to core *k*.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/17-parallel/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`sort_list ()`, `max_of ()`, `checksum ()`, `reference ()`, `second_timer::now_us ()`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-thread.cpp`, `os-semaphore.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- every sample is on the heap, sealed;
- parts A and B (and C) give the reference's sorted order (checksum
  `80cee5e8`) and maximum (9999, id 3966), the merged list holding all 4096;
- part B is at least 3× faster than part A on the board (1.5× under QEMU):
  the O(n²) sort split in four;
- (4 CPUs) the four workers ran on core 0 in part B, worker *k* on core *k*
  in part C; part C's sorts at least 3× faster than part B's on the board
  (1.2× under QEMU);
- the heap is back to its level; (4 CPUs) cores 1–3 joined.

## 5. Running it

As lesson 01 (see `../01-bring-up/README.md`, *Running it*), with this
lesson's names; from `micro-os-plus-iii/tests`:

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-17-parallel-1cpu-hwd tutor-17-parallel-1cpu-qemu \
  tutor-17-parallel-4cpu-hwd tutor-17-parallel-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-17-parallel-1cpu
test/boards/rpi4b/qemu.sh tutor-17-parallel-4cpu
test/boards/rpi4b/hw.sh   tutor-17-parallel-1cpu 180
test/boards/rpi4b/hw.sh   tutor-17-parallel-4cpu 180
```

With more than one CMSIS-DAP probe on the host (a Pico's beside the Pi's),
name the Pi's by its serial: `UOS_HW_ADAPTER_SERIAL=<serial> test/boards/rpi4b/hw.sh ...`
(`cat /sys/bus/usb/devices/*/serial` lists them).

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-24): 13 s and 20 s
on the board. Every part gave the reference's order and maximum. On the
board the whole sort took 48.3 ms and the split one 3.65 ms on the same core
— 12.7× faster, three times what the O(n²) arithmetic alone gives: the
quarter fits in L1, the whole does not (QEMU: 4.2×). On four cores the
sorts took 918 µs, 3.97× faster than on one; with the 198 µs serial merge,
3.41× — Amdahl's bound for that merge was 3.55×. Against the whole job on
one core, 43×. Creating and joining the four threads cost 32–39 µs on the
board (185–821 µs under QEMU). See [`RESULTS.md`](RESULTS.md).

### What this lesson found

- **The start signal.** In the first version the four workers were timed
  from their creation; under QEMU creating and joining them cost as much as
  their millisecond of work. They now wait for a semaphore, and the work is
  timed from its posts.
- **A dispatcher at its workers' priority.** At first the workers ran at the
  main thread's priority. Making one ready on the main thread's own core
  gave it that core, as a yield does: in the Zig version, on the board, the
  first post handed core 0 to worker 0 for its whole sort before the other
  three were signalled, and part C was only 2× faster. The workers now run
  below the main thread.
- **Two probes on one host.** OpenOCD takes the first CMSIS-DAP probe it
  finds; with the Pico 2's Debug Probe connected too, it took that one,
  which has no JTAG. The board's OpenOCD configuration now takes the probe's
  serial from `UOS_HW_ADAPTER_SERIAL` when it is set
  (`test/boards/rpi4b/openocd-cmsis-dap-rpi4b.cfg`, `hw.sh`).
