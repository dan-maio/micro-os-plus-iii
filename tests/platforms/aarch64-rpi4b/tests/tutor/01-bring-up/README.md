# Lesson 01 — Bring-up: the kernel, the main thread and the three memory regions

## 1. Theory

### What a real-time operating system is

A *real-time operating system* (RTOS) is a small kernel that lets one
program be written as several independent activities — *threads* — and
runs them on the processor so that each meets its deadline. "Real-time"
does not mean fast; it means **predictable**: the kernel's own operations
take a bounded time, and which thread runs is decided by fixed rules
(priorities) rather than by fairness. µOS++ is such a kernel: it is linked
into the application (there is no separate "OS image"), it starts before
`main` code runs, and every kernel object — a thread, a mutex, a queue — is
an ordinary C++ object the application creates.

### From reset to the first thread

On a bare-metal board nothing is running when the processor leaves reset.
The start-up sequence is:

1. **The reset code** (here `startup.S`): sets up the CPU's exception level,
   stack pointer and vector table, turns on the MMU and caches, and clears
   `.bss`.
2. **The C/C++ run-time**: static constructors run; the data segment holds
   its initial values (on this board the loader has already written them).
3. **The kernel's start-up**: the hardware hooks
   (`os_startup_initialize_hardware()`: the UART, the free store, the
   exception handlers), the scheduler initialised, the *idle thread* and the
   *main thread* created, then the scheduler started.
4. **The main thread** calls `os_main()` — the application's entry point.
   From here the program is a thread like any other: it can sleep, block,
   create other threads.

The *idle thread* runs only when no other thread can: it is the kernel's
answer to "what does the CPU do when everyone is waiting?" (here, `wfi`:
wait for an interrupt).

### The three storage regions

Every object a program uses lives in one of three places, and an embedded
program must know which, because each has a different lifetime, size limit
and cost:

| Region | Created by | Lifetime | Size known | Cost |
|---|---|---|---|---|
| **Data segment** (`.data`, `.bss`) | a static or global variable | the whole run | at link time | none at run time |
| **Stack** | a local variable | the enclosing function call | per thread, fixed when the thread is created | none (moving the stack pointer) |
| **Heap** (the free store) | `new` / `malloc` | until `delete` / `free` | at run time | an allocator call; fragmentation; must be released |

A real-time design prefers the data segment and the stack, because they
cannot fail or fragment at run time; the heap is used where the number of
objects is only known while running, and every allocation must be matched
by a release. `.data` holds variables with a non-zero initial value (their
bytes are part of the image); `.bss` holds those starting at zero (only
their size is recorded, the start-up code clears them).

### Intrusive lists

A *container* usually allocates a small node for each element it holds. An
*intrusive* list does not: the link (`next`) is a member of the element
itself, so linking an object costs no memory and cannot fail. This is how
RTOS kernels keep their own lists (ready threads, waiting threads, timers),
and it means the list does not care where its nodes live — a node can be on
a stack, in the data segment or on the heap. The price is that the owner
must unlink a node before its storage goes away.

### One CPU or several

With **one CPU** the kernel needs no protection between processors: only
interrupts can run "at the same time" as a thread. With **several CPUs**
(*SMP*, symmetric multiprocessing) every core runs threads truly in
parallel. At reset only one core runs; the others wait in a *spin table*
until the program releases them. Each released core then needs its own
stack, its own idle thread, its own timer interrupt, and the kernel must
protect its shared data (the ready list, the objects' wait lists) with a
lock all cores respect.

## 2. In µOS++

- `os_main()` is the application's entry point, called in the main thread.
- `os_startup_initialize_hardware()` is the board's hook before the kernel
  starts; here it brings up the UART and hands the linker's `.heap` section
  to the free store (`os_startup_initialize_free_store()`).
- `os::rtos::this_thread::thread()` is the running thread;
  `thread::stack().bottom()` / `top()` its stack.
- `os::rtos::memory::get_default_resource()->allocated_bytes()` is the heap
  in use.
- The CPU count is a build option: `OS_NCPU` 1 builds the non-SMP scheduler;
  `OS_NCPU` 4 defines `OS_USE_SMP_SCHEDULER`, with one current thread and
  one idle thread per core (`scheduler::os_idle_thread_core[]`). On this
  board the build chooses it from the test's name (`-1cpu`, `-4cpu`).
- On the Raspberry Pi 4 B, cores 1–3 wait in the firmware's spin table;
  `smp::start_secondary_cores()` releases them, and each runs the port's
  secondary start-up (its stack, its MMU, its timer, its idle thread).

## 3. The lesson

This is the base every later lesson starts from. `tutor/common/` holds the
course's shared code: `sample` (the node), `intrusive_list<T>`, the region
checks, the data generator, `sort_list()`, `max_of()`, `checksum()`, the
independent `reference()` and the verdict helpers.

**`1cpu/main.cpp`.** The main thread:

1. prints the three regions' address ranges (`.data` from the linker's
   `__data_start`/`__data_end`, the heap from `__heap_start`/`__heap_end`,
   its own stack from the kernel);
2. builds 24 samples with fixed values: 8 in a local array (its stack), 8 in
   the static `g_data[]` (the data segment), 8 with `new` (the heap), and
   pushes each on one intrusive list;
3. checks each sample lies in the region it claims and its seal is intact;
4. sorts the list, finds the maximum and the checksum of the sorted order,
   and compares them with `reference()`, which computes the same on a plain
   array without any list code;
5. unlinks and deletes the heap samples and checks the heap is back to its
   starting level.

**`4cpu/main.cpp`.** The same program, with one new section before the work:
it releases cores 1–3 (`smp_install_boot_threads()`,
`smp::start_secondary_cores()`), waits for each to join the scheduler, and
checks every core has its idle thread. The work is unchanged and still runs
on core 0 — the other cores only idle — so the results must be identical.

### Files in the build

Every path is relative to the workspace (the folder holding
`micro-os-plus-iii` and `micro-os-plus-iii-aarch64`). Both versions, and
both images of each (`-hwd` for the board, `-qemu` for QEMU), compile the
same files; only `1cpu/main.cpp` or `4cpu/main.cpp` differs, and the
defines (`OS_NCPU`, `OS_USE_SMP_SCHEDULER`, `HW_BUILD` or `QEMU_BUILD`).

**The lesson and the course's base**

- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/01-bring-up/1cpu/main.cpp` (or `4cpu/main.cpp`)
- `micro-os-plus-iii-aarch64/test/rpi4b/tutor/common/tutor.cpp`, `tutor.hpp`

**The board's tests' shared support** (`test/rpi4b/`)

- `micro-os-plus-iii-aarch64/test/rpi4b/src/test-smp-boot.cpp`, `include/test-smp-boot.hpp` (the secondary cores' boot threads, `test_wait_secondaries()`)
- `micro-os-plus-iii-aarch64/test/rpi4b/include/test-console.hpp` (`console()`)

**The board: Raspberry Pi 4 B** (`test/boards/rpi4b/`)

- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/startup.S` (reset, exception levels, stacks, `.bss`, the secondary cores' entries)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/mmu.cpp` (the page tables, the MMU and caches)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/port_sys.cpp` (the port's system glue, the spin table)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/smp.cpp`, `include/smp.hpp` (releasing cores 1-3)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/timer_arm.cpp` (the generic timer, the 1 ms tick)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/rtos/port_isr.cpp` (the GIC-400 interrupt dispatch)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/src/cxa_guard.cpp` (C++ static-initialisation guards)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/include/uart.hpp` (the console UART, the verdict mirror to semihosting)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/linker.ld` (the memory map: `.text`, `.rodata`, `.data`, `.bss`, the stacks, `.heap`)

**The AArch64 port** (`micro-os-plus-iii-aarch64/`)

- `micro-os-plus-iii-aarch64/src/rtos/os-core.cpp` (the port's scheduler: start, reschedule, the kernel lock)
- `micro-os-plus-iii-aarch64/src/context_switch.cpp` (saving and restoring a thread's registers)
- `micro-os-plus-iii-aarch64/src/smp_secondary.cpp` (`boot_core1..3`)
- `micro-os-plus-iii-aarch64/src/exception_handler.cpp`, `src/handlers.cpp` (the exception vectors' C side)
- `micro-os-plus-iii-aarch64/soc/bcm2711/src/mailbox.cpp` (the VideoCore mailbox)

**The kernel** (`micro-os-plus-iii/`)

- `micro-os-plus-iii/src/rtos/`: `os-core.cpp`, `os-main.cpp`, `os-idle.cpp`, `os-thread.cpp`, `os-clocks.cpp`, `os-mutex.cpp`, `os-semaphore.cpp`, `os-condvar.cpp`, `os-evflags.cpp`, `os-mqueue.cpp`, `os-mempool.cpp`, `os-timer.cpp`, `os-memory.cpp`, `os-c-wrapper.cpp`, `internal/os-lists.cpp`, `internal/os-flags.cpp`
- `micro-os-plus-iii/src/memory/`: `first-fit-top.cpp`, `lifo.cpp`, `block-pool.cpp`
- `micro-os-plus-iii/src/startup/initialise-free-store.cpp`
- `micro-os-plus-iii/src/libcpp/`: `new.cpp`, `cxx.cpp`, `memory-resource.cpp`, `chrono.cpp`, `thread.cpp`, `mutex.cpp`, `condition-variable.cpp`, `system-error.cpp`
- `micro-os-plus-iii/src/libc/`: `_sbrk.c`, `stdlib/malloc.cpp`, `stdlib/exit.c`, `stdlib/atexit.cpp`, `stdlib/init-fini.c`, `stdlib/assert.c`, `stdlib/timegm.c`
- `micro-os-plus-iii/src/diag/trace.cpp`, `micro-os-plus-iii/src/utils/lists.cpp`
- `micro-os-plus-iii/test_smpl/src/board-contract.cpp`, `micro-os-plus-iii/test_smpl/include/hw_result.hpp` (`hw_result::ok()` / `fail()`: the verdict's end of run)

**The build rules**

- `micro-os-plus-iii-aarch64/test/CMakeLists.txt` (each test folder, and each lesson's `1cpu/` and `4cpu/`, becomes a test)
- `micro-os-plus-iii-aarch64/test/rpi4b/tests.cmake` (`board_test_ncpu()`: a `-1cpu` test gets one CPU)
- `micro-os-plus-iii-aarch64/test/boards/rpi4b/board.cmake` (the board's facts: CPU, 4 cores, the linker script)
- `micro-os-plus-iii/tests/platforms/aarch64-rpi4b/CMakeLists.txt` (the CTest cases)

## 4. The test

PASS when, in both versions:

- 24 samples are in the list, 8 per region, each in the region it claims;
- the sorted list is ascending, and its checksum and maximum equal the
  reference;
- the heap is back to its level after the deletes;
- (4 CPUs) cores 1–3 joined and every core has its idle thread.

On the UART, look for the three ranges, the sorted list with each sample's
region, and the `[ok]` lines; the 4-CPU version also shows `c1=3 c2=3 c3=3`
(each core's join stage) and the idle threads `idle`, `idle1` … `idle3`.

## 5. Running it

**The tools on the `PATH` first.** CMake finds the cross-compiler by its
name (`aarch64-none-elf-gcc`, from the toolchain file); without it on the
`PATH` the configure step fails. The compiler is the xPack one; `cmake` and
`ninja` are the test harness's own (`micro-os-plus-iii/tests/xpacks/.bin`):

```sh
cd micro-os-plus-iii/tests
export PATH=$HOME/.local/xPacks/@xpack-dev-tools/aarch64-none-elf-gcc/15.2.1-1.1.1/.content/bin:$PWD/xpacks/.bin:$PATH
```

**Configure (once) and build** both versions, both images:

```sh
cmake -S . -B build/aarch64-rpi4b-cmake-gcc-debug -G Ninja \
  -D CMAKE_BUILD_TYPE=Debug -D PLATFORM_NAME=aarch64-rpi4b -D ENABLE_HW_TESTS=ON \
  -D CMAKE_TOOLCHAIN_FILE=$PWD/xpacks/@micro-os-plus/build-helper/cmake/toolchains/aarch64-none-elf-gcc.cmake
ninja -C build/aarch64-rpi4b-cmake-gcc-debug \
  tutor-01-bring-up-1cpu-hwd tutor-01-bring-up-1cpu-qemu \
  tutor-01-bring-up-4cpu-hwd tutor-01-bring-up-4cpu-qemu
```

**Run**, from `micro-os-plus-iii-aarch64`:

```sh
cd ../../micro-os-plus-iii-aarch64
export BUILD=$PWD/../micro-os-plus-iii/tests/build/aarch64-rpi4b-cmake-gcc-debug/platform-bin/port-tests
test/boards/rpi4b/qemu.sh tutor-01-bring-up-1cpu      # QEMU raspi4b
test/boards/rpi4b/qemu.sh tutor-01-bring-up-4cpu
test/boards/rpi4b/hw.sh   tutor-01-bring-up-1cpu 180  # the board: watchdog reset, load, run
test/boards/rpi4b/hw.sh   tutor-01-bring-up-4cpu 180
```

`hw.sh` needs the Raspberry Pi Debug Probe on the board's JTAG pins and a
terminal on its UART (115200 8N1) for the console; QEMU needs only the
xPack QEMU (`~/.local/xPacks/@xpack-dev-tools/qemu-arm`).

## 6. Results

Both versions PASS under QEMU and on the board (2026-10-22): 11 s and 13 s
on the board. Their results are identical — checksum `7bb976a9`, maximum
9217 (#16) — so releasing three more cores changed nothing but what the
cores do while they wait. See [`RESULTS.md`](RESULTS.md).
