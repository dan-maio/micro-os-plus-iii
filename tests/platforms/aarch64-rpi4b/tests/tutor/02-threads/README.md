# Lesson 02 — Threads: creation, stacks, join, return values and yield

## 1. Theory

### What a thread is

A *thread* is one sequential activity of the program: its own flow of
instructions, its own CPU registers and its own **stack**, sharing
everything else (code, static data, heap) with the other threads. The
kernel keeps, for each thread, a *thread control block* (TCB): its state,
its priority, where its stack is, and — while it is not running — the
registers it had when it stopped. Switching from one thread to another (a
*context switch*) is saving the running thread's registers in its TCB and
loading the next thread's.

### A thread's life

| State | Meaning |
|---|---|
| **ready** | could run; waiting only for a CPU |
| **running** | executing on a CPU (with one CPU, exactly one thread at a time) |
| **suspended / waiting** | blocked: sleeping, waiting for a lock, a message, another thread |
| **terminated** | its function has returned; its result is kept until someone *joins* it |
| **destroyed** | its resources released |

A thread is **created** with a function, an argument and attributes (its
stack, its priority); it starts in the ready state. Its function's return
value is its *exit value*. Another thread that calls **join** on it waits
until it has terminated and receives that value — the simplest way to hand a
result back. Only after joining (or detaching) may its object and stack be
freed.

### Stacks

Every thread needs its own stack, sized for the deepest chain of calls it
makes (with their locals). It can come from two places:

- a **static** array the application reserves (in `.bss`): the size is fixed
  at link time and creating the thread cannot fail for lack of memory;
- the **heap**: the kernel allocates it when the thread is created and frees
  it when the thread is destroyed — flexible, but it can fail and it must be
  returned.

A stack too small overflows into whatever is next to it, the classic
embedded crash; RTOS kernels guard it with *magic words* at its ends.

### Who runs: scheduling

An RTOS runs the **highest-priority ready thread**. Threads of the **same**
priority share the CPU in *round-robin*: a thread that calls **yield** gives
the CPU to the next ready thread of its priority and goes to the end of the
line; a kernel may also rotate them on the timer tick (*time slicing*). A
newly created thread is ready at once: if its priority is the creator's, it
takes its turn in the same round-robin as the creator, which is why the
order threads start in depends on who creates them, and at which priority.

### Several CPUs

With several cores, several threads run **at the same time**, one per core.
The kernel still picks, on each core, the highest-priority ready thread it
may run there. A thread's *affinity* is the set of cores it is allowed on:
pinned to one core, it always runs there; with no restriction, the kernel
may run it on any core and move it (*migration*). True parallelism means
the order in which threads on different cores reach a point is no longer
decided by yields — only their results are deterministic, not their
interleaving.

## 2. In µOS++

- `thread (const char* name, thread::func_t function, void* arg, const thread::attributes& attr)`
  creates a thread; `new thread (...)` puts its object on the heap.
  `thread::func_t` is `void* (*)(void*)`: the function's return value is the
  exit value.
- `thread::attributes`: `th_stack_address` + `th_stack_size_bytes` give a
  static stack; `th_stack_size_bytes` alone asks the kernel to allocate one
  from the heap; `th_priority`; with the SMP scheduler, `th_cpu_affinity`
  (one bit per core).
- `thread::join (void** exit_ptr)` waits for the thread to terminate and
  stores its exit value; `delete` then destroys it and frees its heap stack.
- `this_thread::yield ()` hands the CPU to the next ready thread of the same
  priority.
- `this_thread::thread ().priority (p)` sets the running thread's priority
  (`thread::priority::normal`, `above_normal`, ...).
- `thread::stack ().bottom () / top ()`: where a thread's stack is.

## 3. The lesson

New against lesson 01: the work moves out of the main thread into **four
worker threads**, each with its own data.

**`1cpu/main.cpp`.**

- *The data.* Worker `w` owns 18 samples with ids `100·w .. 100·w+17`: 6 in a
  local array (its own stack), 6 in its slice `g_data[w][]` of the data
  segment, 6 created with `new`. Its list is its own: no other thread touches
  it, so no lock is needed yet.
- *The stacks.* Workers 0 and 1 get static stacks (`g_stacks[2][4096]`, in
  `.bss`); workers 2 and 3 get 32 KiB stacks allocated by the kernel from the
  heap. The console prints each stack's range: the first two in `.bss`, the
  other two inside the heap.
- *The steps.* Each worker builds its samples (step 0), checks each lies in
  its region — its stack samples in **its own** stack (`placed (s, self)`) —
  (step 1), sorts its list (step 2), takes its maximum and checksum and frees
  its heap samples (step 3), and returns `&g_results[w]`. After each step it
  records `(worker, step)` in a shared trace and calls `this_thread::yield ()`.
- *The creation.* The main thread raises its own priority to `above_normal`
  before creating the workers (at `normal`), so that none runs before all
  four exist. Without it, each new worker would take its turn as soon as it
  was created, with the main thread as one more participant in the
  round-robin — the first run of this lesson showed exactly that (see
  `RESULTS.md`). The main thread then blocks in `join ()`, so it never
  competes with them.
- *The end.* The main thread joins the four, checks each `join ()` returned
  that worker's result, checks the trace is round-robin (all four finish step
  *k* before any starts *k+1*), checks each worker's checksum and maximum
  against `reference (seed, 100·w, 18)` and the merged maximum, deletes the
  threads, and checks the heap is back to its level: the thread objects, the
  two heap stacks and the 24 heap samples all returned.

**`4cpu/main.cpp`** does the same with three differences: it first releases
cores 1–3 (as in lesson 01); it pins worker `w` to core `w` from its
creation (`attr.th_cpu_affinity = 1u << w`); and the trace records the core
each step ran on. The round-robin check becomes "every worker ran all its
steps on its own core": with four cores the workers run at the same time,
and the order of their steps across cores depends on timing, so it is only
printed. The results are the same as with one CPU.

### Files in the build

The same files as lesson 01 (see `../01-bring-up/README.md`, *Files in the
build*), with this lesson's own source in place of lesson 01's:

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/02-threads/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp`
- the board (`micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S`, `mmu.cpp`, `port_sys.cpp`, `smp.cpp`, `timer_arm.cpp`, `rtos/port_isr.cpp`, `cxa_guard.cpp`, `include/uart.hpp`, `linker.ld`), the port (`micro-os-plus-iii-aarch64/src/rtos/os-core.cpp`, `src/context_switch.cpp`, `src/smp_secondary.cpp`, ...) and the kernel (`micro-os-plus-iii/src/rtos/os-thread.cpp` — creation, join, yield — and the rest of `micro-os-plus-iii/src/`).

## 4. The test

PASS when, in both versions:

- the four workers joined, and each `join ()` returned its worker's result;
- each worker's 18 samples lie in their regions (stack samples in that
  worker's stack), and its sorted checksum and maximum equal its reference;
- the merged maximum equals the reference's;
- the heap is back to its level once the threads are deleted;
- (1 CPU) the trace is round-robin; (4 CPUs) cores 1–3 joined and every
  worker ran all its steps on its own core.

On the UART, look for the four stacks (two in `.bss`, two in the heap), the
trace, and the per-worker results.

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
  tutor-02-threads-1cpu-hwd tutor-02-threads-1cpu-qemu \
  tutor-02-threads-4cpu-hwd tutor-02-threads-4cpu-qemu

cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-02-threads-1cpu
test/boards/rpi4b/qemu.sh tutor-02-threads-4cpu
test/boards/rpi4b/hw.sh   tutor-02-threads-1cpu 180
test/boards/rpi4b/hw.sh   tutor-02-threads-4cpu 180
```

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-22): 12 s and 13 s
on the board. The per-worker checksums and maxima are the same in both
versions; the merged maximum is 9711 (#109). With one CPU the trace is a
strict round-robin; with four, every worker ran on its own core, in an
order that changes from run to run. See [`RESULTS.md`](RESULTS.md).
