# The new architectures, and SMP — plan

Status: proposal, written on 2026-12-20, not yet accepted. It is written against
`rtos` `3f8f02ce` and `cortexm` `454794e`; the accessor
`scheduler::current_thread()`, and the corrections of Part 3, were committed
later.

It has three parts:

1. the RISC-V (RV32 and RV64), AArch64, and AArch32 ports, for 8.1.0;
2. SMP, for 8.2.0;
3. the changes which both require in the core **before** 8.0.0, with their cost
   for the single-core applications.

The third part is the reason of the document. After 8.0.0, a change of the port
contract or of the public API is incompatible; before it, it is free.

Where they differ, this plan replaces the sections "The new ports, before the
final 8.0.0" of [cortexm-code-move-plan.md](cortexm-code-move-plan.md), and
"Kernel changes required for SMP" and "Next steps, adding SMP to µOS++ IIIe" of
`maintenance/docs/preemption-and-smp-plan.md` in the synthetic POSIX port. The
parts of the latter about the POSIX port itself remain valid.

## Summary

- **The portable core is almost ready for the new architectures.** It was
  compiled for the four targets, with a stub port. One line fails, and a few
  64-bit conversions give warnings.
- **The ports should have one common shape**: an interrupt saves only the
  registers which a function call may change, and runs on the stack of the
  interrupts; a thread which waits switches directly, without a trap. The
  context is completely saved before the next thread is selected, on a stack
  which belongs to the core. This last rule also solves the most difficult
  problem of SMP, so it belongs in the contract from the beginning.
- **SMP should use one kernel lock**, and keep `interrupts::critical_section`
  and `scheduler::lock()` as mutual exclusion between all the cores. The
  existing applications then remain correct, with a few documented exceptions.
- **Seven changes are needed before 8.0.0** for the new ports and for SMP, all
  small. Six have no cost in the release builds, by design; one must be
  measured. In addition, several defects must be corrected, and a few features
  decided.
- **Each version has its own branch**, and the changes move only forward, from
  8.0.0 to 8.1.0, then to 8.2.0.
- **The reset sequences of IVe cannot be used unchanged**: on both Arm
  architectures the RAM is mapped with attributes which do not allow caching,
  and, on AArch64, normal compiled code can fail.

## What was studied

| Source                        | Version    | Used for                                                          |
| ----------------------------- | ---------- | ----------------------------------------------------------------- |
| FreeRTOS                      | `c47de1b5` | RISC-V, AArch64, and Cortex-A9 ports; SMP scheduler               |
| Zephyr                        | `06006cac` | RISC-V and AArch64 context switches; SMP, requests between cores  |
| Eclipse ThreadX               | `b2868c3d` | RISC-V port; SMP scheduler                                        |
| Apache NuttX                  | `0fa906b8` | RISC-V port; SMP scheduler                                        |
| RT-Thread                     | `310cafd2` | RV64 port; SMP scheduler                                          |
| RTEMS                         | -          | SMP scheduler, the dispatch of the threads                        |
| µOS++ IVe                     | -          | reset sequences, linker scripts, devices, and test configurations |
| The µOS++ IIIe SMP fork of DM | -          | only for comparison, and for the defects that it found            |

The fork (Dan Maiorescu) is a reference for the problems met on real hardware,
not a source of code. Each place where this plan differs from it is explained.

Three facts were checked with the compiler and with QEMU 9.2.4, not only by
reading:

- the core was compiled for `rv32imac`, `rv64imafdc`, `cortex-a72`, and
  `cortex-a15`, with GCC 15.2, and a stub port;
- the C++ exceptions were tested on RV64 and on AArch64;
- the semihosting traps of RISC-V and of AArch64 were tested.

Everything else results from reading the sources.

# Part 1 — The new architectures

## The state of the core

All the files of `src` were compiled, except the three CMSIS driver wrappers,
which need headers not present in the test. The results:

| File                          | Problem                                                             | Targets         | Correction                                        |
| ----------------------------- | ------------------------------------------------------------------- | --------------- | ------------------------------------------------- |
| `startup.cpp:417`             | `&_Heap_Limit` passed as a pointer to a stack element, without cast | RV32, AArch32   | a cast, or `uint32_t` as the stack element        |
| `startup.cpp:311` to `:355`   | the tables of the memory regions are read as 32-bit values          | all 64-bit      | `uintptr_t` tables; the linker scripts use `QUAD` |
| `startup.cpp`                 | `long` to `int` conversions (3)                                     | all 64-bit      | explicit conversions                              |
| `c-syscalls-semihosting.cpp`  | `size_t` and `off_t` to `int` conversions (3)                       | all 64-bit      | the types of newlib                               |
| `c-syscalls-aliases-standard` | `read()` and `write()` declared as `int`, but defined as `ssize_t`  | AArch64         | `_READ_WRITE_RETURN_TYPE`                         |
| `semihosting.h`               | `#error` for AArch64 and RISC-V                                     | AArch64, RISC-V | add the traps                                     |

Warnings are errors in the tests, so all of them must be corrected.

The stack must be aligned to 16 bytes on RISC-V and on AArch64. A port can
define `os_port_thread_stack_allocation_element_t` as a 16-byte type, and the
core compiles with it, without other changes. The contract already allows it.

## Common design

### Privilege levels

| Architecture | Level                            | Reason                                                   |
| ------------ | -------------------------------- | -------------------------------------------------------- |
| RISC-V       | M-mode, for threads and handlers | the only level present on all the microcontrollers       |
| AArch64      | EL1, non-secure                  | the usual one for an operating system; QEMU starts there |
| AArch32      | PL1, threads in System mode      | the registers of System mode are those of User mode      |

S-mode, EL3, and unprivileged threads are out of scope. ThreadX and NuttX select
the level at build time; nothing in the design below prevents it later.

### The context switch

The studied RTOSes have two models:

- **One full frame, always through a trap** (FreeRTOS, RT-Thread with
  interrupts, and the fork): the code is simple, but each switch saves and
  restores all the registers, even when a thread waits voluntarily, and the
  compiler has already saved half of them.
- **Two layers** (Zephyr): the interrupt entry saves the registers which a
  function may change, and the switch saves those which it must preserve. A
  thread which waits calls the switch directly. ThreadX is similar, but with two
  types of frames, which each resume must distinguish.

The plan selects the second model, in the form of Zephyr, with one common
function, `port_switch`:

- **From a thread**: `reschedule()` disables the interrupts, calls
  `port_switch`, and restores the interrupts when the thread is resumed.
- **From a handler**: `reschedule()` only sets the pending flag. At the exit of
  the outermost handler, if the flag is set, the code returns to the stack of
  the thread, and calls the same `port_switch`.

A suspended thread is therefore always stopped inside `port_switch`. There is
only one type of frame, and the first start of a thread is a prepared frame of
the same type.

`port_switch` has these steps, which are the same on all the architectures:

1. save the preserved registers on the stack of the thread;
2. move the stack pointer to the stack of the interrupts of this core;
3. call `switch_stacks(sp)`, in C++, which stores `sp` in the context, selects
   the next thread, and returns its `sp`;
4. restore the preserved registers from the new stack, and return.

This is the shape of `PendSV_Handler` on Cortex-M, where the hardware does the
first part and changes the stack. Step 2 is not necessary with one core, and
costs one instruction. With SMP it is essential, see "The transfer of a thread
between cores".

The registers saved and restored in a switch started by a thread:

| Architecture     | Direct switch           | Full frame, through a trap |
| ---------------- | ----------------------- | -------------------------- |
| RV32IMAC         | 13 registers, 64 bytes  | 32 registers, 128 bytes    |
| RV64GC           | 25 registers, 208 bytes | 65 registers, 528 bytes    |
| AArch64, with FP | 20 registers, 160 bytes | 67 registers, 800 bytes    |
| AArch32, with FP | 17 registers, 104 bytes | 49 registers, 328 bytes    |

The numbers are calculated from the calling conventions; the times must be
measured.

### `reschedule()` must be synchronous

All the blocking functions of the core have this sequence: the thread enters the
waiting list in a critical section, then calls `reschedule()`, and then removes
itself from the list. If `reschedule()` returns before the switch, the thread
continues, removes its node, and nothing wakes it any more.

On Cortex-M the sequence is correct, since the barriers after setting PendSV
guarantee that the exception is taken before the next instruction. The fork used
on RISC-V the software interrupt of the CLINT in the same way. The register is
in the memory of a peripheral, the write is delayed, and on a C906 the threads
were lost. Therefore:

- a switch requested by a thread **must not** use an interrupt which is
  triggered by a write to a peripheral;
- the rule must be written in the contract: **in thread mode, with the
  interrupts enabled and the scheduler unlocked, `reschedule()` returns only
  after the thread was selected to run again.**

If a thread calls `reschedule()` with the interrupts disabled (for example an
application which posts a semaphore in a critical section), Cortex-M delays the
switch until the interrupts are enabled. The new ports must do the same. The
thread is not waiting in this case, so a small delay is harmless, and a software
interrupt (the CLINT, or an SGI of the GIC) is the right mechanism. The
alternative is to test the pending flag at the exit of each critical section,
but it adds a load and a branch in the more than 80 places of the core.

### Interrupts

- **The stack of the interrupts** is separate, one for each core. The existing
  macro `OS_HAS_INTERRUPTS_STACK`, and `_Heap_Limit` and `__stack`, apply
  without changes.
- **The critical sections** mask all the interrupts of the core in the status
  register (`mstatus.MIE`, `DAIF.I`, `CPSR.I`). A priority threshold, like
  `BASEPRI`, is possible with the GIC and with the CLIC, but costs an access to
  a peripheral on many devices. It can be added later, with the existing macro
  `OS_INTEGER_RTOS_CRITICAL_SECTION_INTERRUPT_PRIORITY`. The FIQ is never
  masked, and its handlers cannot use the RTOS.
- **Nesting** is not enabled in the first version, as in FreeRTOS for RISC-V.
  The counter exists from the beginning, since it is also the implementation of
  `in_handler_mode()`.
- **The tick** is a comparator: it is advanced from its previous value, not from
  the current time, so that the delays do not accumulate. If more than one
  period was lost, it continues from the current time.

### Floating point

The compiler can use the FP and vector registers in any function, including the
memory copies, so the handlers must save them too.

- **RISC-V**: the hardware tells if the registers were changed (`mstatus.FS`).
  Save them only in the Dirty state, as FreeRTOS does, and set Clean after
  restoring them.
- **AArch64 and AArch32**: there is no such indication. The first version always
  saves them, when the code is compiled with FP. The lazy solution of Zephyr,
  with a trap at the first use, is more complex, and is worth only if the
  measurements show it.

### The interrupt controller and the timer belong to the device

On Cortex-M the NVIC and the SysTick are parts of the architecture. On the
others they are not: the Raspberry Pi Zero 2 W has no GIC, the RP2350 has a
different timer and software interrupt than the CLINT, and some RISC-V devices
have a CLIC or a PFIC.

The ports must not include the addresses of a device. The new ports call a small
set of functions, which the device package defines:

| Function (proposed name)            | RISC-V `virt`     | AArch64 and AArch32 `virt` |
| ----------------------------------- | ----------------- | -------------------------- |
| `os_device_interrupts_initialize()` | CLINT, PLIC       | GICv2, distributor and CPU |
| `os_device_interrupt_dispatch()`    | by `mcause`, PLIC | acknowledge, call, and end |
| `os_device_timer_initialize()`      | `mtimecmp`        | the PPI of the timer       |
| `os_device_timer_advance()`         | `mtimecmp`        | `CNTV_CVAL`, in the port   |
| `os_device_reschedule_request(cpu)` | CLINT `MSIP`      | an SGI                     |

The drivers of the GIC and of the CLINT are common to many devices. They are
headers in the architecture packages, which a device can use. AArch64 and
AArch32 need the same GIC driver; keep one copy in each package, as the
alternative is a package only for it.

These functions are a contract between the new ports and their devices. They do
not change the core, or the Cortex-M port.

### C++ exceptions

IVe disables the exceptions on RISC-V and AArch64, with the comment "it fails at
run-time". The cause was found: these architectures use the `.eh_frame` tables,
which must be registered by the startup code. `crtbegin.o` normally does this,
but it is not linked with `-nostartfiles`. AArch32, as Cortex-M, uses the
`.ARM.exidx` tables, which the library finds by itself.

| Test on QEMU                                  | Result                |
| --------------------------------------------- | --------------------- |
| RV64 and AArch64, no registration             | the exception is lost |
| RV64 and AArch64, with `__register_frame()`   | caught                |
| AArch64, with the MMU disabled, in both cases | an alignment fault    |

The solution is a function in the port, in `.preinit_array`, compiled only with
exceptions, and a linker script with the address of the tables, terminated by a
zero word. The tests of the IIIe ports then run with exceptions, as on Cortex-M.

## What can be used from IVe

### Test configurations

| Platform                | Compiler options                                                             | QEMU 9.2.4                                                 |
| ----------------------- | ---------------------------------------------------------------------------- | ---------------------------------------------------------- |
| `qemu-riscv-rv32imac`   | `-march=rv32imac_zicsr -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8`     | `qemu-system-riscv32 --machine virt --cpu rv32 -bios none` |
| `qemu-riscv-rv64imafdc` | `-march=rv64imafdc_zicsr -mabi=lp64d -mcmodel=medany -msmall-data-limit=8`   | `qemu-system-riscv64 --machine virt --cpu rv64 -bios none` |
| `qemu-aarch64-a72`      | `-mcpu=cortex-a72 -mabi=lp64`                                                | `qemu-system-aarch64 --machine virt --cpu cortex-a72`      |
| `qemu-aarch32-a15`      | `-mcpu=cortex-a15`                                                           | `qemu-system-arm --machine virt --cpu cortex-a15`          |
| RP2350 RISC-V           | `-march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb -mabi=ilp32 -mstrict-align` | Raspberry Pi Pico 2 board                                  |

The toolchains are `riscv-none-elf-gcc`, `aarch64-none-elf-gcc`, and
`arm-none-eabi-gcc`, with the versions 11 to 15, as in IVe. The linker options
and the memory maps are also those of IVe.

Two differences are necessary:

- **No `-fno-exceptions`**, see above.
- **A second AArch32 configuration, with `-mfloat-abi=hard`.** The options of
  IVe select, in GCC 15.2, the software floating point, with the libraries
  without FP. The FP registers are not used at all, so the missing enable of the
  FPU passed unnoticed. With only this configuration, the FP context would not
  be tested.

### Reset sequences

| Architecture | Usable                                                                | To be corrected                                                                                                                                     |
| ------------ | --------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| RISC-V       | all: `gp`, the default trap, the stack, the FPU, the parking of harts | disable the interrupts explicitly; the parked harts must be able to start later                                                                     |
| AArch64      | the structure, the vectors (without FP)                               | the attributes of the RAM; the mapping of the GIC; disable the interrupts; the FP registers in the vectors                                          |
| AArch32      | the structure, the invalidation of the caches and of the TLB          | the attributes of the RAM; the FPU; disable the interrupts; the stacks of the modes; enable the caches; a Cortex-A9 specific bit; the vectors table |

The attributes of the RAM are **defects of IVe**, to be corrected there too:

- On AArch64, `mair_el1` is `0x00ff0400`. Index 0 is therefore Device-nGnRnE,
  index 1 is Device-nGnRE, and index 2 is Normal, different from the comments.
  The RAM uses index 0. On Device memory the unaligned accesses, which the
  compiler generates for normal code, are faults. QEMU reports them, as the test
  above, with the MMU disabled, has shown; IVe was not tested.
- On AArch32, the section descriptors (`0x…0DE2`) make almost all the memory
  Strongly-ordered; only the first megabyte is cacheable.

On both, the exclusive accesses are not guaranteed to work in such memory, so
neither the atomic operations nor SMP can rely on them. The RAM must be Normal,
write-back, and shareable.

The draft of a RISC-V RTOS port in IVe (`rtos-riscv-xpack`) has only
placeholders for the context switch, and cannot be used.

## The ports, one by one

Each port has the files required by the contract, with the same names as the
Cortex-M one, and its own assembly files. These are new packages, so the rule of
the fixed list of files does not apply to them.

### RISC-V

One package for RV32 and RV64, with macros for the size of the registers, as in
all the studied RTOSes.

- **Trap entry**: one direct entry in `mtvec`. It saves `ra`, `t0` to `t6`, `a0`
  to `a7`, `mepc`, and `mstatus`, and the FP registers if `FS` is Dirty. It
  increments the nesting, moves to the stack of the interrupts, and calls the
  C++ dispatcher. At the outermost exit, it tests the pending flag.
- **Frames**: 80 bytes for the entry and 64 for the switch on RV32IMAC; 320 and
  208 on RV64GC.
- **`mscratch`** holds the address of the state of the core. `tp` is not used,
  as it belongs to the thread-local storage.
- **The reservations** (`lr`/`sc`) must be cancelled when a handler switches the
  threads, with an `sc` to a dummy variable, as recommended by the ISA manual.
  It has the role of `clrex` on Arm.
- **The first thread** starts from its prepared frame, through the second half
  of `port_switch`.
- **High resolution clock**: `mtime` plus the tick count. `mcycle` is not
  suitable, since it can stop in `wfi`. Hazard3 (RP2350) has no `time` CSR, so
  the device supplies the value.
- **Exceptions**: a synchronous `mcause` goes to a handler which prints the
  registers with `trace`, and stops, or enters the debugger. `ebreak` followed
  by the semihosting sequence calls `os_semihosting_emulate_call()`.
- **RV32E, the vector extension, and the CLIC** are not supported. An `#error`
  reports the first two.

### AArch64

- **Threads run in EL1 with `SP_EL0`, and the handlers with `SP_EL1`**, as in
  FreeRTOS. The hardware then changes the stack at the entry of an interrupt,
  and the nested entries have their own vectors.
- **Interrupt entry**: `x0` to `x18`, `x30`, `ELR_EL1`, `SPSR_EL1`, `v0` to
  `v7`, `v16` to `v31`, `FPSR`, and `FPCR`, in 576 bytes, on the stack of the
  thread. The switch saves `x19` to `x30`, and `d8` to `d15`, in 160 bytes.
- **Timer**: the virtual generic timer (`CNTV`), present on all the devices,
  with the frequency from `CNTFRQ_EL0`. `CNTVCT_EL0` is also the high resolution
  clock.
- **The state of the core**: `TPIDR_EL1`.
- **Entry from EL2 or EL3**: the QEMU `virt` machine starts in EL1, but the
  Raspberry Pi Zero 2 W in EL2. The reset sequence must detect the level, and go
  down to EL1. It is part of the first version.
- **Exceptions**: the vectors for the synchronous exceptions print `ESR_EL1`,
  `ELR_EL1`, and `FAR_EL1`. The semihosting trap is `HLT #0xF000`.

### AArch32

- Armv7-A first (Cortex-A15), then Armv8-A in AArch32 state. Cortex-R is
  excluded with an `#error`.
- **Threads run in System mode.** The IRQ entry stores `LR` and `SPSR` directly
  on the stack of the thread (`SRSDB`), changes to System mode, saves `r0` to
  `r3`, `r12`, and `lr`, and then changes to Supervisor mode, whose stack is the
  stack of the interrupts. An interrupt can find the stack aligned only to 4
  bytes, so the entry must align it to 8.
- **VFP and NEON**: `d0` to `d7`, `d16` to `d31`, and `FPSCR` at the entry, and
  `d8` to `d15` at the switch, only if `__ARM_FP` is defined.
- **`clrex`** at each switch, otherwise a thread can complete an exclusive
  sequence started by another one. On AArch64 the return from the exception does
  it; the direct switch of AArch64 needs the instruction too.
- **The compiler** may generate A32 or T32 code; the assembly code must support
  both.
- **The timer, the GIC, and the state of the core** (`TPIDRPRW`) are as on
  AArch64.

### The sizes of the stacks

The defaults of Cortex-M (256 bytes minimum, 2048 default) are too small.
Proposed values, to be verified with `thread::stack::available()` in the tests:

| Architecture | Minimum | Default | Interrupts |
| ------------ | ------: | ------: | ---------: |
| RV32         |     512 |    2048 |       2048 |
| RV64         |    1536 |    4096 |       4096 |
| AArch32      |    1024 |    4096 |       4096 |
| AArch64      |    2048 |    8192 |       8192 |

## The packages and the tests

New in `targets/devices`: `qemu-riscv`, `qemu-aarch64`, and `qemu-aarch32`, from
the IVe packages. The RISC-V sources of the RP2350 are already in
`targets/devices/raspberrypi`, but are not built.

`targets/devices/raspberrypi` is also extended with the BCM2710A1 of the
Raspberry Pi Zero 2 W, in both modes, see below.

New in the templates of `build-helper`: the platforms `qemu-riscv-rv32imac`,
`qemu-riscv-rv64imafdc`, `qemu-aarch64-a72`, and `qemu-aarch32-a15`, then
`raspberry-pi-pico-2-riscv`, `raspberry-pi-zero-2-w-aarch64`, and
`raspberry-pi-zero-2-w-aarch32`. The names of the last two are those of IVe,
where the folders exist, but are empty.

The CMSIS RTOS validator needs an interrupt which can be triggered by software.
On Arm an SGI different from the one of the scheduler can be used. On the RISC-V
`virt` machine, `mip.SSIP` can be set in M-mode.

### The Raspberry Pi Zero 2 W boards

Two boards are available, one configured for the AArch64 tests, and one for the
AArch32 tests. Each has a BCM2710A1, with four Cortex-A53 cores. They are the
only hardware for these two ports, and, with four coherent cores and real
caches, also for their SMP versions.

The differences from the QEMU `virt` machines:

| Subject                | QEMU `virt`                  | Raspberry Pi Zero 2 W                                               |
| ---------------------- | ---------------------------- | ------------------------------------------------------------------- |
| Level at the entry     | EL1, or SVC                  | EL2, or HYP                                                         |
| Interrupt controller   | GICv2                        | none; one local controller for each core, and that of the SoC       |
| Request between cores  | an SGI                       | a mailbox of the local controller                                   |
| Secondary cores        | started with PSCI (`CPU_ON`) | held by the firmware, released by writing an address, or a mailbox  |
| RAM                    | from `0x40000000`            | from `0`, with the peripherals from `0x3F000000`                    |
| AArch32 architecture   | Armv7-A (Cortex-A15)         | Armv8-A in AArch32 state                                            |
| Semihosting in AArch32 | `SVC`                        | `HLT` with OpenOCD, `SEMIHOST_TRAP_HLT`, which the core already has |

The consequences:

- **They verify the separation of the device from the port.** The second
  interrupt controller is needed in 8.1.0, not at some later time, so the
  functions `os_device_*` cannot assume a GIC.
- **The reset sequence has two entries**: from EL2 (or HYP), and directly in EL1
  (or SVC). From EL2 it must also allow the access of EL1 to the timers.
- **`-mcpu=cortex-a53`** for both. The AArch32 one uses `-mfloat-abi=hard`, so
  it also tests the FP context.
- **The QEMU machine `raspi3b` is not a test platform.** It has four Cortex-A53
  cores too, but nothing in the core or in the ports needs it: the entry from
  EL2, and from HYP, can be tested on `virt`, with `virtualization=on`. Only the
  code of the device is specific to it: the local interrupt controller, the
  mailboxes, the release of the secondary cores, and the memory map. The boards
  test that better. It remains useful for debugging this code without the board,
  in AArch64 only.

The entry conditions were tested with QEMU 9.2.4:

| Machine                  | Image           | Level       | Secondary cores        |
| ------------------------ | --------------- | ----------- | ---------------------- |
| `raspi3b`                | binary (`.img`) | EL2         | held, as on the board  |
| `raspi3b`                | ELF             | EL3         | all start at once      |
| `virt`                   | ELF             | EL1, or SVC | off, started with PSCI |
| `virt,virtualization=on` | ELF             | EL2, or HYP | off                    |

So the stage 1 of the AArch64 and AArch32 ports runs on `virt` twice, without
and with `virtualization=on`. If `raspi3b` is used for debugging, it must load
the binary image, not the ELF file, to have the same entry as the board.

**Running the tests.** The wiring of the JTAG pins, and `enable_jtag_gpio=1` in
`config.txt`, are described in `tests/docs/raspberry-pi-zero-2-w-jtag.md` of
µTest++. There is no reset line on the connector, so before each test the board
must be reset by its watchdog, through the debugger, or the test must be loaded
over a system with unknown caches and MMU state. The first solution is
preferred; it is also the one of the fork. The firmware parks the cores, and the
test is loaded in the RAM with OpenOCD, so the SD card is not changed for each
test.

To be established when the port reaches the boards: the debug probe, the
contents of `config.txt` on each card, and whether the firmware leaves the
caches off and the coherency (`SMPEN`) on, as the fork reports. According to the
same source, writing that register from EL1 stops the core, on the board but not
in QEMU.

As with all the boards, the tests run only after a confirmation that the board
is connected and powered.

## Steps

Each port has the same stages. A stage is complete when its tests pass, with the
debug and release builds, with GCC 11 and 15.

1. **Startup**: the device package, the reset sequence, semihosting, and an
   application which prints a message, throws and catches an exception, and
   exits. The scheduler is not started.
2. **Switching without interrupts**: the critical sections, `context::create()`,
   the first thread, and the direct `port_switch`.
3. **Interrupts**: the trap entry, the tick, the switch at the exit of a
   handler, and the high resolution clock.
4. **The full tests**: `rtos-apis`, the `unit-*` tests, `mutex-stress`, and
   `cmsis-os-validator`.
5. **The context test**: several threads keep known values in all the registers,
   including FP, while the tick forces switches. A wrong register is otherwise
   found only by chance.
6. **Measurements**: the time of a switch from a thread, and from a handler, and
   the latency of an interrupt. On hardware, since QEMU does not simulate the
   times.

The order is RV64, RV32, AArch64, and AArch32: RISC-V has no MMU and the
shortest reset sequence, and RV64 shows the 64-bit problems of the core first.
Each port goes to its board after it passes stage 4 on QEMU: the RP2350 in
RISC-V mode after RV32, and the Raspberry Pi Zero 2 W after AArch64, and then
after AArch32. The boards are a condition for 8.1.0, not for 8.0.0, except for
the first stage, the startup, which can still show a missing part of the
contract.

For 8.0.0, stage 4 of each port is the condition: until it passes, the core may
still need changes. Stages 5 and 6 can follow, before 8.1.0.

# Part 2 — SMP

## Principles

1. **One configuration**: `OS_INTEGER_RTOS_CPUS`, with the default 1. With 1,
   the functions for the locks are empty, and the arrays have one element.
2. **The same source code for one and for several cores.** The differences are
   in a few functions, not in conditional blocks in the whole kernel. FreeRTOS
   has separate code paths (`configNUMBER_OF_CORES == 1`) in all its scheduler,
   and the fork has about 60 guarded places; both must be tested twice.
3. **The cost for one core is decided case by case**, with measurements: the
   size of the release images, and the time of a switch on a Cortex-M4 board.
4. **SMP with one core is a supported configuration for tests**
   (`OS_USE_RTOS_SMP`, implied when there are more cores): the locks are really
   taken. All the existing tests must pass with it.
5. Only identical cores, with coherent memory. The STM32H745 remains an AMP
   device.

## How the others do it

| Subject                    | FreeRTOS                   | Zephyr                        | NuttX                       | RT-Thread                | ThreadX                    |
| -------------------------- | -------------------------- | ----------------------------- | --------------------------- | ------------------------ | -------------------------- |
| Kernel lock                | two spinlocks              | several spinlocks             | one                         | one                      | one                        |
| "Interrupts disabled" API  | excludes all the cores     | excludes all the cores        | excludes all the cores      | excludes all the cores   | not public                 |
| Scheduler lock             | excludes all the cores     | only its own core             | only its own core           | only its own core        | -                          |
| Ready threads              | one set of lists           | one queue                     | one list, plus one per core | one table, plus per core | one list                   |
| Core selected for a thread | the lowest priority one    | those with a lower priority   | the lowest priority one     | all are interrupted      | calculated for each core   |
| Context not yet saved      | saved before the selection | a flag published after saving | not checked                 | the lock is transferred  | a flag, tested by the core |

The common points, which this plan also adopts: the API which disables the
interrupts becomes a global lock; there is one global set of ready threads; the
interrupts between cores are only requests to select again. Zephyr has finer
locks, but the scheduler itself still uses a single one.

## The kernel lock

- One lock for the whole kernel, recursive for the core which owns it, taken
  with the local interrupts disabled.
- `interrupts::critical_section` becomes: disable the local interrupts, then
  take the lock. `uncritical_section` releases it completely, whatever the
  depth, and takes it back. The depth is kept in the returned `state_t`, so the
  API does not change.
- It therefore also excludes the threads and the handlers of the other cores
  which use the critical sections. An application which protects its data with
  `interrupts::critical_section` remains correct.
- The port supplies only `try_acquire()` and `release()` for a simple lock,
  since the hardware differs: exclusive accesses on AArch32, AArch64, and
  Cortex-M33, atomic instructions on RISC-V, and a hardware spinlock on RP2040,
  which has no exclusive accesses. The depth and the owner are in the core.
- A device where the exclusive accesses need a special configuration must enable
  it on each core before the first lock; see "The exclusive accesses on RP2350".

The rules, most of them resulting from defects met by the fork:

1. Disable the interrupts before reading the identifier of the core.
2. Clear the owner and the depth before releasing the lock.
3. A thread never switches while its core owns the lock.
4. No trace, semihosting, or other input and output while owning it. The trace
   calls inside the critical sections (`OS_TRACE_RTOS_*`) are accepted for
   debugging only.
5. After an `uncritical_section`, read the shared state again.

Fairness: a simple lock can starve a core. A ticket lock solves it, but needs
atomic additions. Start with the simple lock, and measure the waiting time in
the tests.

### The exclusive accesses on RP2350

With several cores, the exclusive accesses need two monitors: a local one, in
each core, and a global one, in the memory system. By default, the Cortex-M33
uses only the local one for memory which is not marked as shareable. Both cores
can then succeed in taking the same lock, without any error.

According to the RP2350 datasheet (2.1.6), and to the Pico SDK:

- **A global monitor exists**, outside the cores, for the Cortex-M33 and for the
  Hazard3 cores. It also observes the writes of the DMA.
- **On the Cortex-M33 it must be enabled, on each core**, with the bit
  `EXTEXCLALL` of `ACTLR`, which is 0 at reset, or with shareable regions in the
  MPU. The SDK sets the bit with a function executed by each core. Our device
  package does not set it, and does not need it with one core.
- **It covers only the main SRAM**, from `0x20000000` to `0x20082000`.
  Elsewhere, for example in an external PSRAM, an exclusive access always
  reports a failure, although the write is made, so the usual retry loop never
  ends. On Hazard3, an atomic instruction (`amo*`) there causes a fault.
- **`clrex` does not change the global monitor**, which tracks 16-byte blocks. A
  write of the other core, or of the DMA, to the same block makes the exclusive
  write fail, and the sequence is repeated.

The consequences for the plan:

1. The device package sets `EXTEXCLALL` in the reset sequence of **each** core,
   only when there are several. With one core it must remain 0, since setting it
   breaks the atomic variables in PSRAM, which now work.
2. The kernel lock must be in the main SRAM, in its own 16-byte block. The
   atomic variables of the applications, and the stacks which contain them, must
   also be in the main SRAM; this is a documented limitation.
3. The SIO hardware spinlocks are the alternative, but the erratum E2 affects
   them: a write to the SIO registers from `0x180` up, which include the
   doorbells, the RISC-V software interrupt, and `MTIME`, releases the spinlock
   found 0x80 bytes below. The scheduler uses exactly these registers. Only the
   spinlocks 5, 6, 7, 10, 11, and 18 to 31 are safe. The software lock is
   preferred, as in the SDK.
4. RP2040 has neither the monitor nor the instructions, and its spinlocks do not
   have this erratum, so the two devices have different locks.

The documentation of the fork states that the RP2350 has no global monitor. This
is wrong; what it describes is the behaviour with `EXTEXCLALL` at 0.

**QEMU cannot test any of this.** On `mps2-an521`, with QEMU 9.2.4, `ACTLR`
reads as zero, and ignores the writes. An image without the configuration can
pass all the tests there, and fail on the board.

## The scheduler lock

`scheduler::lock()` now guarantees two things: the thread is not preempted, and
no other thread runs. The applications, and the library (`malloc()`, `new`, the
file systems), use the second one as mutual exclusion.

The proposal is to keep the exclusion **between the sections** which use the
lock:

- each core has its own lock state, which prevents the switches on that core, as
  now;
- one global lock, recursive, separate from the kernel lock, is taken **with the
  interrupts enabled**. A core which waits for it continues to process its
  interrupts, and can be preempted;
- the other cores continue to run, and to switch, the threads which do not use
  the scheduler lock.

This is between FreeRTOS, where the lock stops all the switches in the system,
and Zephyr, where it has no effect on the other cores.

What is no longer guaranteed: that **no other thread runs**. Code which locks
the scheduler, and then uses data which the other threads access without the
lock, is not correct with several cores. No implementation can solve this
without stopping the other cores.

**The order of the locks**: the scheduler lock must be taken before the kernel
lock, never inside an interrupts critical section; the reverse order can
deadlock two cores. With one core it is harmless, so it was never forbidden. In
the core, a textual search found no such place. With SMP an assert must report
it. In practice, the rule means that `malloc()` and `new` must not be called in
an interrupts critical section.

The uses in the core are correct with this definition, since the sections
protected now by the scheduler lock remain exclusive. `os-mutex.cpp` (10 places)
and `os-thread.cpp` (5) can later use only the kernel lock, if the measurements
justify it.

## The state of each core

One structure for each core, in an array with `OS_INTEGER_RTOS_CPUS` elements:

| Member                                     | Now                               |
| ------------------------------------------ | --------------------------------- |
| the current thread                         | `internal_current_thread_`        |
| a switch is requested                      | `internal_is_reschedule_pending_` |
| the timestamp of the last switch           | `statistics::switch_timestamp_`   |
| the idle thread                            | `os_idle_thread`                  |
| the stack of the interrupts                | `interrupts::stack()`             |
| the lock state, and the nesting (the port) | `lock_state`, `signal_nesting`    |

**`current_thread()`** must be safe if the thread is moved to another core while
it runs. Where the architecture has a register for it (`TPIDR_EL1`, `TPIDRPRW`,
`mscratch`), the register should hold the address of the **thread** rather than
of the core: one instruction reads it, and the result is correct on any core.
The core is then found through the thread. On Cortex-M there is no such
register; the interrupts are masked for the read. With one core the code remains
a single load.

This is the reason for hiding the variable now: the uses outside the kernel
would otherwise prevent it.

## Selecting the threads

- One list of the ready threads, as now. The running threads are not in it,
  which is already the behaviour of `internal_switch_threads()`.
- **The condition to be maintained**, after any change of the threads, the
  priorities, or the affinities: _no ready thread has a higher priority than the
  thread running on a core which it may use, unless that core already has a
  request to select again._
- **When a thread becomes ready**: among the cores which it may use, and without
  a pending request, take the one which runs the thread with the lowest
  priority; an idle core is only a particular case. If that priority is lower,
  set the pending flag, and send the request. If it is the local core, the
  normal `reschedule()` is enough.
- **When a core switches**: the thread which leaves the core may, because of the
  affinities, have a higher priority than the one running on another core.
  Evaluate it as any thread which becomes ready. FreeRTOS does this too; without
  it, a thread can wait although a core could run it.
- **When the priority of a running thread decreases**, its core must select
  again. When it increases, nothing must be done.

The fork sends a request only if the thread cannot run on the current core, so
an idle core finds it at the next tick, with a delay of up to 1 ms. This is the
main difference.

### Time slicing

Now each tick requests a switch, and the threads with equal priorities
alternate. With several cores, only core 0 has a tick, as in FreeRTOS. It sends
a request to another core only if a ready thread with the same priority as the
one running there may use it. The cores without competing threads are not
interrupted, and the ports do not need a timer for each core.

### Affinity

- A mask in the attributes of the thread; the default is all the cores. An empty
  mask, or one without existing cores, returns `EINVAL`.
- It can be changed at any time. If the thread runs on a core which is no longer
  allowed, that core receives a request.
- `os_main()` and the threads of the CMSIS RTOS API run only on core 0, since
  the legacy applications rely on the priorities for exclusion. This is a
  default, which the application can change.

### Idle threads

The kernel creates one for each core, pinned to it. There is no identification
by name, and nothing to be supplied by the application. Any of them can destroy
the terminated threads, with the kernel lock, otherwise a busy core 0 would
block `join()` on the others.

## The transfer of a thread between cores

When a thread is preempted, it is put back in the list of the ready threads.
Another core can take it immediately. If its registers are not completely saved,
or if the first core still uses its stack, both are corrupted.

The existing solutions are: a flag published after saving, for which the other
core waits (Zephyr, ThreadX, and the fork), or the kernel lock kept during the
switch, and released by the next thread (RT-Thread). The ports of FreeRTOS save
the context before calling `vTaskSwitchContext()`, which selects the next task.

The switch described in Part 1 follows FreeRTOS, so neither the flag nor the
transfer of the lock is necessary: the context is saved first, and the thread is
put in the list later, by `switch_stacks()`, which runs on the stack of the
core, with the kernel lock. When the lock is released, nothing uses the old
stack any more. The release of the lock is also the memory barrier which
publishes the saved registers.

- Cortex-M already works in this way: PendSV uses the main stack.
- The fork needed a delayed publication on AArch32 and AArch64 because its
  handlers run on the stack of the interrupted thread.
- On the synthetic POSIX port, each thread has its host thread, and the
  condition variable keeps a resume which comes before the park. The existing
  rule, to access no µOS++ object between `resume()` and `park()`, is
  sufficient.

The rule must be in the contract: **when the port calls the function which
selects the next thread, the context of the old one is completely saved, and its
stack is no longer used.**

## Ending a thread which runs on another core

`kill()` and `suspend()` of a thread running on another core must request a
switch there, and wait until the thread has left the core, before the stack is
deallocated. The thread is marked with the kernel lock, so it cannot be selected
again. The wait must not own any lock; otherwise two cores which kill each
other's threads block for ever.

## The port API for SMP

| Function                  | Description                                                             |
| ------------------------- | ----------------------------------------------------------------------- |
| `port::cpu::id()`         | the identifier of the core, from 0; only with the interrupts disabled   |
| `port::cpu::start (id)`   | release a secondary core, which continues in `port::scheduler::start()` |
| `port::cpu::request (id)` | ask a core to select again; it may come late, or more than once         |
| `port::spinlock`          | `try_acquire()` and `release()`, with acquire and release semantics     |

They are required only with more than one core, so they are additions to the
contract in 8.2.0, not a new version of it.

**Starting the secondary cores**: they execute the reset sequence, with their
own stack, and wait. Core 0 alone executes `_start()`, the constructors, and
`main()`. `scheduler::start()` releases the others, which enter their idle
threads. The mechanisms differ: on the RISC-V `virt` machine all the harts start
together; on the Arm `virt` machine, the others are started by a PSCI call
(tested); on the Raspberry Pi Zero 2 W, they are released from the loop of the
firmware; on RP2040 and RP2350, by a sequence on the FIFO between the cores.

**The caches**: on Cortex-A15, A53, and A72, the coherency must be enabled in
the control register of each core, before its caches. On the Raspberry Pi Zero 2
W the firmware does it. The exclusive accesses also need the MMU enabled, and
Normal, cacheable, and shareable memory, so no lock can be used before that.
QEMU does not simulate any of this, so it can be tested only on hardware.

## The C library

newlib calls `__malloc_lock()` and the `__retarget_lock_*()` functions. The core
does not define them, so the library uses its empty versions. `malloc()` is
protected, since the core replaces it. The standard streams are not: two threads
which print at the same time can corrupt a stream, **already with one core**,
with preemption. SMP only makes it frequent. The functions should be defined
over the recursive mutexes of the RTOS. This is an independent correction, which
can be in any release.

The tests are compiled with `-fno-threadsafe-statics`, so the initialisation of
the local static objects is not protected either. With SMP, the applications
must not use this option, and the core must define `__cxa_guard_*()`.

## What changes for the applications

With one core, nothing. With several:

| Assumption of the application                                          | With several cores                         |
| ---------------------------------------------------------------------- | ------------------------------------------ |
| `interrupts::critical_section` protects the data                       | still correct                              |
| `scheduler::critical_section` protects the data, if all the users lock | still correct                              |
| The scheduler is locked, therefore no other thread runs                | **not correct**                            |
| A lower priority thread does not run while a higher one runs           | **not correct**; pin both to the same core |
| `__disable_irq()` protects the data                                    | **not correct**, only for the own core     |
| `malloc()` in an interrupts critical section                           | **not allowed**                            |
| `volatile` variables shared between threads, without locks             | **not correct**; use atomic variables      |

## Steps

Each step ends with all the single-core tests passed on all the ports.

1. **Preparation**: the state of each core in one structure, with one element.
   Compare the size of the release images of all the Cortex-M platforms.
2. **SMP with one core**: the kernel lock, the scheduler lock, the selection of
   the core, and the idle threads, on the synthetic POSIX port and on QEMU.
3. **Several cores on the synthetic POSIX port**, with 2 and 4. Here
   ThreadSanitizer can find the races, so this is the main test. The acceptance
   condition is that it has no reports.
4. **QEMU**: the RISC-V `virt` machine with 2 and 4 harts, then the Arm `virt`
   machines, and `mps2-an521`, with two Cortex-M33 cores. The last one tests
   only the logic of the Cortex-M port, not the locks of the RP2350.
5. **Hardware**: RP2040, then RP2350 in both modes, then the Raspberry Pi Zero 2
   W in both modes, the only one with four cores and with data caches. The first
   test, before any RTOS test, increments a variable from both cores, with the
   primitives of the kernel lock, and verifies the total; it must fail when
   `EXTEXCLALL` is 0. The weak memory order and the real delays appear only
   here, and on the AArch64 hosts of step 3.

The tests are the existing ones, pinned to one core where they rely on the
priorities, and new ones for the points above: the selected core, the affinity,
the transfer between cores, `kill()` of a running thread, and the order of the
locks. Each is repeated many times; the race found by the fork did not fail in
every run.

A prototype of steps 1 to 3, on a branch, **before the final 8.0.0**, is
recommended. It is the only way to prove that the list below is complete.

# Part 3 — The changes before 8.0.0

## The branches

| Branch              | Content                    | Based on            |
| ------------------- | -------------------------- | ------------------- |
| `xpack-development` | only the changes for 8.0.0 | -                   |
| `development-8.1`   | the new architectures      | `xpack-development` |
| `development-8.2`   | SMP                        | `development-8.1`   |

- The two new branches exist only in the repositories which need them: the RTOS,
  the ports, the devices, the test sources, and the test templates. The suite
  has the same two branches, and each records the commits of the submodules
  which were tested together. In these branches, `.gitmodules` names the
  corresponding branches of the submodules, for `update-submodules`.
- The changes move only forward, by merging `xpack-development` into
  `development-8.1`, and this one into `development-8.2`. The pushed branches
  are never rebased, since the suite refers to their commits.
- A correction of the core found while working on a later version is made first
  on `xpack-development`, if it belongs to 8.0.0, then merged forward.
- `xpm link` registers one folder for each package, so only one version can be
  tested at a time from the suite. To change the version, switch the suite and
  its submodules together.

## Which version a change belongs to

A change belongs to 8.0.0 if it fulfils at least one of these conditions:

- it corrects a defect on the existing ports;
- it changes, in an incompatible way, the API, the behaviour, the port contract,
  or the configuration;
- it adds, removes, or moves source files in the existing packages.

The other additions belong to 8.1.0, if the new architectures need them, or to
8.2.0.

The list below is complete only when the RV64 port and the SMP prototype, on
their branches, need no further change in the core.

## Required by the new ports and by SMP

| #   | Change                                                                                                                                                                                                                                   | Needed by  | Cost with one core                                                          |
| --- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------- | --------------------------------------------------------------------------- |
| 1   | `scheduler::current_thread()` instead of the variable. Done, #166                                                                                                                                                                        | SMP        | none; the QEMU images were compared                                         |
| 2   | Hide `ready_threads_list_`: `scheduler::internal_select_first_thread()`, for the start of the ports, and `scheduler::internal_is_any_thread_ready()`, for the idle thread. The ports no longer use `internal_set_current_thread()`. Done | SMP, ports | none, inline                                                                |
| 3   | Hide `is_reschedule_pending` behind functions which set, clear, and read it. The ports and the SystemView package use them. Done                                                                                                         | SMP, ports | none, inline                                                                |
| 4   | Move to the core the tests which each port repeats in `reschedule()`: the scheduler is not started, it is locked, or a handler runs in cooperative mode. Done                                                                            | ports, SMP | no RAM; +12 to +92 bytes of flash, with the new order in the message queues |
| 5   | Write in the contract: `reschedule()` is synchronous in thread mode; the context is saved, and the stack is free, before the next thread is selected; the port functions which may run on each core. Done                                | ports, SMP | none                                                                        |
| 6   | Document the meaning of the two critical sections with several cores, the order of the two locks, and what must not be assumed. Done                                                                                                     | SMP        | none                                                                        |
| 7   | The corrections of the core for RV32, RV64, and AArch64, in "The state of the core"                                                                                                                                                      | ports      | none                                                                        |

Changes 2 to 4 are incompatible for any port written by others, and change 3 for
the instrumentation. The version 2 of the contract was not released, so it does
not change.

Change 4 was not strictly necessary. It was made because otherwise each of the
new ports copies the same conditions, and SMP would change them in each port.

Changes 2 to 6 were made on 2026-12-20 (#177), as follows:

- The core requests the switches only with `scheduler::internal_reschedule()`,
  which is not inline; on the Cortex-M4F it has the same instructions as the
  former `reschedule()` of the port. The `reschedule()` of the Cortex-M port is
  now inline, and only sets PendSV.
- Cost, for the release builds with GCC 15 of three test applications, on the
  six QEMU platforms: between 12 and 92 bytes of flash, and no RAM.
- `send()`, `receive()`, and their `timed_` variants, when they succeed after a
  wait, also request the switch after the critical section.
- The libucontext variant of the POSIX port is declared cooperative, as it
  always was in practice. It is also an exception from the contract: a switch
  requested by a thread in an interrupts critical section is performed at once.
- The contract is in the comments of `os-decls.h`, and the meaning of the
  critical sections in `os-core.cpp`. The latter assumes the recommended answer
  to decision 1.

## The defects to correct

All of them were corrected and committed on 2026-12-20, one commit for each.
Except where mentioned, each has a test in the `unit-cpp-api` test
(`context-switches.cpp` and `memory.cpp`), which fails without the correction.

| Defect                                                                                                                     | Correction                                                                                                                                                             | Issue          |
| -------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------- |
| `event_flags::raise()` never returned, when two threads with a higher priority waited for the same flag with `mode::clear` | `waiting_threads_list::resume_all()` moves the nodes to a local list, and keeps the scheduler locked while it wakes up the threads                                     | #167           |
| `mutex::unlock()` did not switch to a ready thread when the priority of the owner dropped back                             | `thread::priority_inherited()` compares the effective priorities, and yields if needed                                                                                 | #168           |
| `thread::join()` was delayed by any busy thread                                                                            | `join()` destroys the terminated thread itself                                                                                                                         | #71            |
| The state of the C++ exceptions was common to all the threads                                                              | `__cxa_get_globals()` returns the state of the current thread; three words in each thread object, only for the cross builds                                            | #169           |
| A local static object could not be initialised when two threads used it at once                                            | `__cxa_guard_*()` are defined in the core; the second thread waits. The tests are still built with `-fno-threadsafe-statics`, so the test calls the functions directly | #64            |
| `lifo_inclusive<N>` and `lifo_allocated` with a name did not link                                                          | the constructor is defined                                                                                                                                             | #171           |
| The RTT `flush()` tested the wrong buffer                                                                                  | it tests the correct one, and stops if the debugger does not read. Tested on a NUCLEO-H533RE with a J-Link, not in the unit tests                                      | #165           |
| The standard streams were not protected                                                                                    | `__retarget_lock_*()` are defined in the core, with one mutex for each stream, and one for the rest                                                                    | #170           |
| A timer could expire while `start()` or `stop()` ran, and remain in a wrong state                                          | the state changes in the same critical section as the list. The window of a few instructions **cannot be forced by a test**                                            | #172           |
| The ticks could be nested on the synthetic POSIX port                                                                      | an uncritical section in a handler does not enable the signals, in both variants                                                                                       | #8 in the port |
| The stack of the interrupts was set twice                                                                                  | only the port sets it; there is an older test for its position                                                                                                         | #62            |

**Tests:** all the native tests (both variants of the port) and all the QEMU
tests, debug and release; the unit test also with clang 17 to 21, and with Arm
GCC 12 and 14. Not yet run: on GNU/Linux, and on the physical boards.

**Cost**, measured on the Cortex-M0 release build, with GCC 15: 1.6 to 1.8 KB of
flash, of which the locks of newlib are about 0.6 KB; 12 bytes of RAM for each
thread; and, if the streams are used, 48 bytes for each open stream, plus about
60 bytes. `OS_EXCLUDE_LIBC_LOCKS` removes the locks.

**Found meanwhile, corrected:** Arm GCC 11 did not compile the Cortex-M port and
the test platforms, since it warns about the compound assignments of volatile
registers, deprecated by C++20. They are now written as separate operations. The
newlib of Arm GCC 11 has no retargetable locks, so there the streams remain not
protected.

The function `os_sysclock_steady_now()`, used in the manual but missing, was
added to the C API, as in the C++ API (#60), and the old declaration
`_wait_for_interrupt()` was removed.

**The C API** was compared with the C++ API. The missing functions and constants
were added, and the differences in types and members were corrected (the list is
in `CHANGELOG.md`, #175 and #176). Not added: `thread::cancel()` (to decide),
the optional `flags_clear()` of another thread, and, for the memory resources,
`max_size()`, `usable_size()`, `is_equal()`, the out of memory handler, and
`set_default_resource()`. `mq_queue_addr` keeps its name, although it is
`mq_queue_address` in C++. When a member is added to a C++ object, the C
structure must be changed in the same way; the existing checks compare only the
sizes.

**The message queues with more than 255 messages**
(`OS_BOOL_RTOS_MESSAGE_QUEUE_SIZE_16BITS`) lost messages, and did not compile
for Cortex-M with the warnings of the tests. They were corrected (#174); the
unit test now uses this option, and the other tests use the default.

**The message queues** were in this list. With a wait, `send()` and `receive()`
do not call `reschedule()` after they succeed, but `resume()` already requested
the switch, and it is done at the end of the critical section. The order was
correct on QEMU, so this was not a defect of the existing ports. They now call
it (the subject of `166054c1` in the fork), and no longer rely on the request
made by `resume()`. A unit test verifies the order; it fails with the old code
only if the request is also removed from `resume()`.

## The features to decide

| Feature                                                                                          | Why before 8.0.0                                 | Issue |
| ------------------------------------------------------------------------------------------------ | ------------------------------------------------ | ----- |
| Remove `thread::cancel()`, which does nothing and returns `result::ok`                           | incompatible later                               | -     |
| A hardware counter for `hrclock`, supplied by the port; it must have the same origin as the tick | deferred to the new ports; compatible, see below | #133  |
| The interface for the tickless mode                                                              | extends the port contract                        | -     |
| An optional check of the stack at each context switch                                            | not incompatible; can be postponed               | -     |

**The hardware counter of `hrclock` (#133)** is deferred to the new ports, and
does not have to be decided before 8.0.0, since it can be added without
incompatibility, with the mechanism of the `OS_USE_RTOS_PORT_*` macros:

- the port contract declares `port::clock_highres::hardware_counter()`, which
  returns a 64-bit count; the core calls it only when the port defines
  `OS_USE_RTOS_PORT_CLOCK_HIGHRES_COUNTER`, and otherwise keeps the present
  `now()`, which adds the tick count to `cycles_since_tick()`;
- the existing ports do not change, and the version of the contract is not
  incremented;
- the counter must be zero in `start()`, and must count in the unit that
  `input_clock_frequency_hz()` reports, with the same origin as the tick;
- the Cortex-M cycle counter (DWT `CYCCNT`) is 32-bit, absent from the Armv6-M
  and Armv8-M Baseline cores, and still needs the tick count, so the Cortex-M
  port gains little; the useful counters are 64-bit and free-running: the
  AArch64 generic timer, the RISC-V `mtime`, the RP2040 timer (1 MHz), and
  `clock_gettime()` on the POSIX port;
- the tests check that `hrclock` is monotonic, and that its difference over a
  `sleep_for()` is close to the requested ticks; this also allows the check of
  the sub-tick shortfall of the relative waits (POSIX review, #21).

## The open issues

On 2026-12-20 the RTOS repository had 100 open issues. They were compared with
the commits and with the current code. Since then, only #166 to #176 were added,
for the changes described above.

| Result                            | Issues                                                                       |
| --------------------------------- | ---------------------------------------------------------------------------- |
| Already resolved, 78 issues       | #50, #52, #63, #69, #72, #73, #88 to #92, #96, #98 to #132, and #134 to #164 |
| To be resolved in 8.0.0, 5 issues | #60, #62, #64, #71, #165                                                     |
| Additions, possible at any time   | #10, #42, #43, #53, #59, #61, #65, #66, #68, #70, #133                       |
| To be decided or closed           | #1, #49, #51, #56, #58, #67                                                  |

- **Why the resolved ones are still open:** GitHub closes an issue automatically
  only when the commit reaches the default branch, and the older commits only
  mention the number. #99 to #132 and #134 are not mentioned at all; they were
  matched by the titles of the commits, which are identical.
- #50 asked for a check during the compilation, which exists: the messages must
  have at least the size of a pointer.
- #52: `operator delete` without the size now frees the memory. Tested with 500
  allocations.
- #56: the cast of the CMSIS thread functions remains, and the types are still
  different. It works on the existing ports, but it is not correct C++.
- #58: the Cortex-M33 is supported and tested. The port and the startup files
  compile for the Cortex-M23, but there is no test platform for it.
- #64: the interrupts are enabled only after the static objects can be used, and
  the local static objects are now protected.
- #67: `estd::condition_variable` already takes a `std::unique_lock`. The native
  one follows POSIX, so the recommendation is to keep it, and to close the
  issue.

## Not needed before 8.0.0

These are additions, and can be made in 8.1.0 or 8.2.0 without breaking the
existing applications and ports:

- the semihosting traps for AArch64 and RISC-V;
- the affinity, in the attributes and in the C API;
- `port::cpu` and `port::spinlock`;
- the structure with the state of each core, since only functions refer to it
  after the changes 1 to 3;
- one stack of the interrupts for each core, since `interrupts::stack()` is
  already a function;
- one idle thread for each core. The SystemView package, which uses
  `os_idle_thread`, must be updated then;
- `std::atomic` with 64 bits on the 32-bit cores (#68), which does not link now.
  With several cores, the same functions are needed on the RP2040 for 32 bits.

## The order

1. On `xpack-development`: commit the accessor and the corrections of the
   defects, and apply changes 2 to 6 to the core, to both ports, and to
   SystemView. Done.
2. Run all the tests, and compare the images. Done, except on GNU/Linux and on
   the physical boards. Create the two branches.
3. On `development-8.1`: develop the RV64 port up to stage 4, then RV32,
   AArch64, and AArch32. The corrections of the core that they need (change 7)
   are made on `xpack-development`, and merged forward.
4. In parallel, on `development-8.2`: the SMP prototype, on the synthetic POSIX
   port.
5. Release 8.0.0 when no further change of the contract results from 3 and 4.

# Decisions needed

1. **The meaning of `scheduler::lock()`** with several cores. Recommended:
   mutual exclusion between its users on all the cores, while the other threads
   continue to run.
2. **The common part of `reschedule()` in the core** (change 4). Decided, and
   done.
3. **The SMP prototype before the final 8.0.0.** Recommended; it delays the
   release, but the alternative is to rely only on this analysis.
4. **The SMP kernel is written again**, following this plan, and not derived
   from the commits of the fork. The tests of the fork can be reused. The FPU
   registers are already tested by `test_fp_context()`, in the unit tests.
5. **The drivers of the GIC and of the CLINT** in the architecture packages, as
   headers used by the devices, with the GIC duplicated in two packages.
6. **The FP registers** are always saved on AArch32 and AArch64 in the first
   version.
7. **The features** in the table "The features to decide".

# Risks

- **QEMU hides defects.** It does not simulate the caches, the delays of the
  peripherals, the configuration of the exclusive monitors, or most of the weak
  memory order. The fork found its most difficult defects only on hardware. The
  available multi-core boards are the RP2040, the RP2350, and two Raspberry Pi
  Zero 2 W. They cover all the new ports, except RV64, which remains tested only
  on QEMU; 8.1.0 should declare it.
- **OpenOCD**: the xPack version 0.12.0-7.1 cannot debug the RISC-V cores of the
  RP2350, according to the notes of the fork; the build of Raspberry Pi is
  needed.
- **The direct switch** has more cases than a single trap: a thread suspended by
  a handler can be resumed by a thread, and the reverse. The context test of
  stage 5 must cover all four combinations.
- **Cost estimates**: except for the accessor, the statement that a change has
  no cost is an expectation. It must be confirmed with the comparison of the
  images used for the move of the Cortex-M code.
