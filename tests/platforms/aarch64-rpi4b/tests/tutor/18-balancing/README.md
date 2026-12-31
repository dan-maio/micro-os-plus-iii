# Lesson 18 — Balancing: threads without affinity, migration, affinity at run time

## 1. Theory

### Time slices on one CPU

Threads of the same priority are equals: none preempts another. If they
never wait, one of them would keep the CPU forever — unless the kernel
**time-slices** them: at every tick, the running thread goes to the end of
its priority's ready list, and the next one runs. Eight busy threads then
take turns of one tick each, round and round, and each gets an eighth of
the CPU. A higher-priority thread is not affected: it preempts them all, as
always; time slicing only orders equals.

### One ready list, several cores

The SMP scheduler keeps **one ready list for all the cores**. When a core
reschedules — at its tick, when its thread waits, when an interrupt wakes
something — it takes the highest-priority ready thread that it **may** run.
A thread's *affinity* is the set of cores it may run on; by default, all of
them: the thread **floats**. Eight floating workers on four cores keep all
four busy with no plan at all: each core takes the next one. This is
*balancing by a shared queue*: no core idles while a thread it may run is
ready.

A floating thread **may** move between cores — a *migration* — whenever it
is preempted on one and taken by another. It does not have to: when a core
puts its thread back at the end of the list and takes the head, the same
few threads tend to come back to the same core. Migration has a cost (the
thread's data is in the old core's cache), so staying is no loss.

### Fairness

Fair means each equal thread gets the same share of CPU time. On one CPU
time slicing gives it. On four, with the shared list, too: eight threads,
four cores, every thread about half a core.

To *measure* a share, count the work done — but the unit of work must cost
the same on every thread. Two traps, both met by this lesson on the board:
"busy until 100 µs have passed" counts the time a thread was preempted as
its own work; and a loop whose counter lives in memory (on the thread's
stack) runs at different speeds on different threads, as their stacks fall
in memory. The lesson's chunk is a fixed number of iterations of a loop in
registers only.

### Changing affinity at run time

`cpu_affinity (mask)` only writes the mask. Nothing happens until a core
next decides: the core the thread runs on lets it go at its next switch
(its tick, at the latest), and a core in the new mask takes it at **its**
next switch. The cores' ticks are not in step, so a move takes up to two
ticks. After that the thread never runs outside the new mask.

## 2. In µOS++

- `thread::attributes::th_cpu_affinity` — the mask at creation; by default
  all cores (`0xFFFFFFFF`).
- `th.cpu_affinity (mask)` / `th.cpu_affinity ()` — set and read it at run
  time (SMP builds).
- The time slices: the kernel's tick (`micro-os-plus-iii/src/rtos/os-core.cpp`,
  `internal_switch_threads ()`: the outgoing thread re-linked at the end of
  its priority); the per-core pick by affinity
  (`is_thread_allowed_on_cpu ()`).
- The lesson's workers run at `below_normal`, under the main thread, which
  starts them all before any runs on its core (lesson 17).

## 3. The lesson

**`1cpu/main.cpp`.** A chunk is calibrated first: the iterations of the
loop in 100 µs, measured with the interrupts masked.

- *Part A.* Eight workers of 100 chunks each, all ready at once: the time
  each started and ended, and every change of the running worker (a time
  slice).
- *Part B.* Eight workers count chunks for 400 ms, while the main thread
  sleeps; then it stops them.

**`4cpu/main.cpp`** first releases cores 1–3; parts A and B are the same,
with the eight workers floating over the four cores, each recording the
cores it ran on and its migrations. And **part C**: four floating workers and
a floating `mover`, which logs the time and core of every chunk; after 100
ms the main thread pins the mover to core 2, after another 100 ms to core 3,
then sets it free again.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/18-balancing/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp` (`second_timer::now_us ()`)
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-core.cpp`, `os-thread.cpp`, and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- part A: every worker did its 100 chunks; all eight were under way before
  the first one ended;
  - one CPU: at least 32 time slices; the work took its own time (0.95 …
    1.01× on the board);
  - four CPUs: the workers ran on all four cores and moved between them; the
    work went at least 3.5× as fast as on one core (on the board);
- part B: the fewest chunks at least 90 % of the most (on the board; 50 %
  under QEMU); the cores busy at least 95 % of the window (on the board);
- (4 CPUs) part C: free, the mover ran on more than one core; pinned to core
  2, then 3, it ran there within 3 ms (on the board) and nowhere else after;
  freed again, it left core 3;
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
  tutor-18-balancing-1cpu-hwd tutor-18-balancing-1cpu-qemu \
  tutor-18-balancing-4cpu-hwd tutor-18-balancing-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-18-balancing-1cpu
test/boards/rpi4b/qemu.sh tutor-18-balancing-4cpu
test/boards/rpi4b/hw.sh   tutor-18-balancing-1cpu 180
test/boards/rpi4b/hw.sh   tutor-18-balancing-4cpu 180
```

(With a second CMSIS-DAP probe on the host: `UOS_HW_ADAPTER_SERIAL=<serial>`,
see lesson 17.)

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-24): 13 s and 19 s
on the board. On one CPU the eight workers took 88 time slices in 80 ms —
one per tick — and did their 80 ms of work in 80.2 ms; in 400 ms each did
498–499 chunks. On four cores the same work took 21.0 ms (3.81×), on all
four cores, with only 3 migrations: each core kept coming back to the same
two workers. In 400 ms each did 1986–1994 chunks, 15925 in all of a possible
16000. Pinned to core 2, the mover reached it 1.8 ms after the change (its
old core's tick, then core 2's); pinned to core 3, 0.8 ms; it never ran
elsewhere after. See [`RESULTS.md`](RESULTS.md).

### What this lesson found

Not a kernel bug: the kernel was fair every time. Two of the lesson's own
measures were not:

- **"Busy for 100 µs" is not a unit of work.** The first chunk spun until
  100 µs of the System Timer had passed; a chunk preempted half-way then
  counted the others' time as its own. Then a calibrated loop with its
  counter in memory: on the board two of the eight workers did 12 % fewer
  chunks, although every one had exactly 51 time slices — their stacks fell
  where the loop ran slower. The loop now keeps its counter in a register.
- **Calibrate what you run.** The calibration first measured an inlined
  copy of the loop, which ran twice as fast as the workers' calls, and a
  probe long enough to include a tick. It now calls the same, not inlined,
  function, with the interrupts masked.
