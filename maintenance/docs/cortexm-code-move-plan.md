# Moving the Cortex-M code out of the portable core — plan

Status: accepted for 8.0.0; steps 0 to 5 implemented on 2026-12-19 (see
"The implementation"), step 6 not started. Written 2026-12-18, against `rtos`
`6dc00793` and `cortexm` `a5653c9`, and revised on 2026-12-19, after comparing
it with the µOS++ IVe packages, and after the decisions at the end. It replaces
the deferral recorded in [TODO.md](TODO.md).

The releases which depend on it:

- 8.0.0: this move, with the Cortex-M and the synthetic POSIX ports. It is
  released only after all the changes of the core required by the new ports are
  incorporated; until then, there are only pre-releases;
- 8.1.0: the AArch32, AArch64, and RISC-V ports. Their development starts
  immediately, in parallel with the pre-releases of 8.0.0;
- 8.2.0: SMP.

The plan results from reading the sources. Only the semihosting traps for Arm,
the type returned by `call_host()`, and the way to keep the list of source files
unchanged, were checked with the compiler.

## Goals

- The core does not include `<cmsis_device.h>`, and has no architecture
  conditions, with one exception: the semihosting traps, which are common to
  several ports, and are isolated in their own header.
- A new 32-bit architecture is added without changing the core: if a port omits
  a mandatory part, the build fails. The semihosting trap of a new instruction
  set is added to the core. The 64-bit architectures also need the correction in
  "What remains for 64-bit".
- No source file is added to, or removed from, the RTOS and the Cortex-M port,
  so the existing projects do not have to update their lists of files, with or
  without CMake. Only headers are added, and they are found in the include
  folders which the projects already use.
- The behaviour of the Cortex-M builds does not change.

The CMSIS RTOS v1 API (`cmsis_os.h`), and the SysTick names
(`os_systick_handler()`, `OS_INTEGER_SYSTICK_FREQUENCY_HZ`) are not in scope;
they are API names, not Cortex-M code.

## What is in the core now

| File                                                   | Cortex-M content                                                 | Action                                                              |
| ------------------------------------------------------ | ---------------------------------------------------------------- | ------------------------------------------------------------------- |
| `src/startup/exception-handlers.c` (818 lines)         | all, except most of the emulation of the semihosting calls       | move the content to a port header; later, the emulation to the core |
| `include/cmsis-plus/cortexm/exception-handlers.h`      | all                                                              | move, with the same path                                            |
| `src/startup/initialize-hardware.c`                    | all the code in the two weak hooks                               | move the content to a port header                                   |
| `src/startup/reset-hardware.c`                         | all                                                              | empty the file, nothing calls it                                    |
| `src/diag/trace-itm.cpp`                               | all                                                              | move the content to a port header                                   |
| `include/cmsis-plus/arm/semihosting.h`                 | the trap instructions for the M, A, and R profiles               | keep in the core, reorganise                                        |
| `src/startup/startup.cpp`                              | `__enable_irq()`, `__NOP()`                                      | use the contract                                                    |
| `src/libc/stdlib/exit.c`                               | the breakpoint on exit, `os_terminate()`, `__NOP()`              | use the contract; `os_terminate()` from a port header               |
| `src/semihosting/c-syscalls-semihosting.cpp`           | `__disable_irq()`; the parameter blocks are only 32-bit          | use the contract, correct the blocks                                |
| `src/diag/trace-segger-rtt.cpp`                        | `SCB->SCR`, `__NOP()`                                            | use the contract; RTT is not only for Arm                           |
| `include/cmsis-plus/diag/trace.h`                      | `bkpt 0`                                                         | use the contract                                                    |
| `src/diag/trace-semihosting.cpp`, `src/diag/trace.cpp` | none; the aliases in `trace.cpp` depend on the Arm ABI, not on M | keep                                                                |

The files themselves remain in the core; see "The source files do not change".

The devices and the platforms remain as they are: they supply the vectors, the
strong `SysTick_Handler()`, which calls `os_systick_handler()`, and, where
needed, their own `os_startup_initialize_hardware*()`.

The fork of Dan Maiorescu also has the startup code and the vectors in its
AArch32 port.

## How µOS++ IVe is organised

The packages were read in the local `xPacks` folder. Only the sources of
`devices-qemu-cortexm` had uncommitted changes, which do not affect the
comparison.

| Part                     | Cortex-M            | RISC-V              | AArch32, AArch64    |
| ------------------------ | ------------------- | ------------------- | ------------------- |
| The reset entry          | architecture        | architecture        | **device**          |
| The exception handlers   | architecture        | device (RP2350)     | **device**          |
| The vectors              | device              | -                   | device              |
| The semihosting trap     | architecture        | architecture        | architecture        |
| The rest of semihosting  | `semihosting`       | `semihosting`       | `semihosting`       |
| The clock initialisation | device and platform | device and platform | device and platform |

`_start()`, `exit()`, and the semihosting system calls are in portable packages
(`startup` and `semihosting`), without any architecture conditions, except for
the size of the pointers. They use only a few functions and types of
`micro-os-plus/architecture.h`.

### What to take from it

- **The place of the reset entry.** On AArch32 and AArch64 it enables the MMU,
  with page tables which depend on the memory map of the device, because the
  toolchain libraries use unaligned accesses. It cannot be in the port, so the
  contract must allow it in the device.
- **The parameter blocks of the semihosting calls**, with elements of the size
  of a register, and ending the session with a separate case for 64-bit. The
  converted system calls of the `semihosting` package can be used as a model.
- **The accesses by address** to the system registers, without the CMSIS device
  header, in the code which is used early.

### What not to take from it

- **The Cortex-M handlers.** Those of IIIe are more complete: they check if a
  debugger is connected, emulate the semihosting calls without one, and report
  the stack overflows (STKOF). The architecture conditions of the IVe ones omit
  Armv8-M Baseline, which has no `HardFault_Handler()`, and, with clang,
  Armv8.1-M. The sources to move are those of IIIe.
- **The unconditional breakpoint** (`brk()`). Without a debugger, it ends in a
  fault.
- **`wfi()` in the endless loops.** It is not equivalent to the current loops;
  on some devices, a probe cannot read the memory, and the RTT data, of a core
  which sleeps. If wanted, it is a separate change.
- **The optional hooks**, selected with macros. In IIIe the hooks are always
  called, and the applications depend on that.
- **The separate `semihosting` package**, for now. In IVe it has the operation
  numbers, the system calls, the command line, and the trace output, while the
  trap, `call_host()`, is in each architecture package. In IIIe all of them
  remain in the core; see "Semihosting remains in the core".
- **The separate file for the reset handler**, `reset-handler.c`, since it would
  be a new source file.
- **The separate CMake libraries** for the reset entry and for the handlers. The
  definitions in IIIe are weak, and this is enough for the existing
  `-cubemx-startup` and `-sdk` platforms.
- **The names of the linker symbols** (such as `__data_load_addr__`, and
  `__heap_begin__`), since the applications have their own linker scripts. The
  single portable `sections.ld` of IVe is a better solution than the copies in
  each IIIe device and platform, but is not related to this move.

## The source files do not change

No source file was added to, or removed from, the RTOS since v6.3.17
(2023-05-21). The projects which do not use CMake have their own lists of files,
and moving files between the two packages would require all of them to be
updated. Therefore the content moves, but the files remain: each of them only
includes the implementation from the port, in the same way as `rtos/os.h`
already includes `port/os-inlines.h`:

```c
#include <cmsis-plus/os-versions.h>

#if defined(OS_IS_CROSS_BUILD)
#include <cmsis-plus/rtos/port/exception-handlers.h>
#endif
```

| File in the core                    | Includes from `cmsis-plus/rtos/port/` | When                                  |
| ----------------------------------- | ------------------------------------- | ------------------------------------- |
| `src/startup/exception-handlers.c`  | `exception-handlers.h`                | cross builds                          |
| `src/startup/initialize-hardware.c` | `initialize-hardware.h`               | cross builds                          |
| `src/libc/stdlib/exit.c`            | `terminate.h`                         | without `OS_USE_SEMIHOSTING_SYSCALLS` |
| `src/diag/trace-itm.cpp`            | `trace-itm.h`                         | with `OS_USE_TRACE_ITM`               |
| `src/startup/reset-hardware.c`      | nothing, the file is empty            | -                                     |

Each of these headers has definitions, so it must be included only by its file;
a comment at its beginning says so. A port without its own handlers, because the
device supplies them, has an `exception-handlers.h` with only a comment.

This was tried with copies of the first two files and of `trace-itm.cpp`, for
QEMU Cortex-M0, M7F, and M33: the generated code is identical. `trace-itm.cpp`
was compared only in release builds, for the M7F, the M33, and the STM32F411RE.

Besides the stable lists of files, the advantages are:

- there is a single definition of each function in the source files, so the
  wrong weak definition cannot be linked;
- a port which omits a header does not compile, and the error names the missing
  header.

The price is that the port has function definitions in headers, and that the
core keeps a few files which are almost empty.

The rule also applies to the later changes: a new source file is added to these
two packages only when there is no reasonable alternative. The new ports have no
old projects, so they can have any source files of their own, for example an
assembly reset entry.

## The new part of the port contract

### Mandatory for all ports

A new header, `include/cmsis-plus/rtos/port/os-c-inlines.h`, usable from C and
C++. It is included by `trace.h`, so it must not include `trace.h`, `os.h`, or
`<cmsis_device.h>`; the Cortex-M version accesses the registers by address.

| Function                          | Cortex-M                                                       | Synthetic POSIX |
| --------------------------------- | -------------------------------------------------------------- | --------------- |
| `os_port_debug_break()`           | `bkpt 0`                                                       | empty, as now   |
| `os_port_debug_is_connected()`    | `DHCSR.C_DEBUGEN`; `false` on Baseline, which cannot read it   | `false`         |
| `os_port_debug_keep_accessible()` | clear `SCR.SLEEPDEEP`, so that the probe can read the RTT data | empty           |

Where the state of the debugger cannot be known, `os_port_debug_is_connected()`
returns `false`, so the breakpoint on exit is skipped.

### Mandatory for the cross builds

| Definition                                                  | Supplied by                   | Form                      | Notes                                                                                 |
| ----------------------------------------------------------- | ----------------------------- | ------------------------- | ------------------------------------------------------------------------------------- |
| The reset entry, which calls `_start()`                     | port **or device**            | any                       | `Reset_Handler()` on Cortex-M, in the port                                            |
| The exception handlers                                      | port **or device**            | weak, if in the port      | the devices and the applications redefine them                                        |
| `port::interrupts::enable()`, `port::interrupts::disable()` | port                          | inline, in `os-inlines.h` | all the interrupts (`PRIMASK`), unlike the critical sections, which may use `BASEPRI` |
| `os_startup_initialize_hardware_early()`                    | port, `initialize-hardware.h` | weak                      | `SystemInit()`, `VTOR`, and the FPU on Cortex-M; may be empty                         |
| `os_startup_initialize_hardware()`                          | port, `initialize-hardware.h` | weak                      | `SystemCoreClockUpdate()` on Cortex-M; may be empty                                   |
| `os_terminate()`                                            | port, `terminate.h`           | weak                      | without `OS_USE_SEMIHOSTING_SYSCALLS`; with it, the portable definition is used       |

The core must **not** keep default definitions of the last three, for the ports
which do not supply them. Two weak definitions do not give an error: the linker
silently takes the first one, so the order of the files would decide which one
is used.

### The state at the entry of `_start()`

`_start()` is C++ code, and runs before the data and the BSS are initialised.
The reset entry, or the startup code of the vendor, must guarantee:

- the stack pointer is set, and the stack is usable;
- no interrupt can occur: they are masked, as the reset entries supplied with
  µOS++ must do explicitly, or none is enabled, as after a hardware reset, if a
  vendor startup is used; `_start()` enables them after it initialises the
  memory;
- the exceptions have a valid target, so that an early fault can be identified;
- the compiler can use all the instructions it was configured for: the FPU and
  the vector extensions are enabled, the unaligned accesses are permitted, if
  the libraries were built with them, and, on RISC-V, `gp` is set;
- only one core arrives there;
- the data used by the reset entry which must survive, such as the active page
  tables, is in `.noinit`, not in `.bss`, which `_start()` clears.

On Cortex-M, the port also repeats the initialisation of the FPU and of `VTOR`
in the early hook, since a vendor startup may omit them.

### The version of the contract

A port works only with the RTOS it was released for; the old RTOS versions are
not supported by the new ports, nor the old ports by the new RTOS. The packages
are updated together. Since they are separate, a project may still update only
one of them by mistake, so the version of the contract is checked when
compiling:

- each port defines `OS_INTEGER_RTOS_PORT_CONTRACT_VERSION` in
  `port/os-c-decls.h`, with the value 2;
- the core checks it, and reports with `#error` which versions are needed;
- it is incremented only by incompatible changes, not by optional additions,
  such as those for SMP.

The accessor for the current thread, also planned before 8.0.0, changes the same
contract, and is included in version 2: `scheduler::current_thread()` and
`scheduler::internal_set_current_thread()` replace `scheduler::current_thread_`.

## Semihosting remains in the core

All the bare-metal ports will use it: Cortex-M now, and AArch32, AArch64, and
RISC-V in 8.1.0. The first version of this plan moved the trap to the ports, as
in IVe, but this is not necessary: the trap does not depend on the port, or on
the RTOS, only on the instruction set and on the debugger. The protocol, the
operation numbers, and the parameter blocks are the same for all, and one
specification, adopted also by RISC-V, defines them. What differs is one
instruction sequence:

| Instruction set       | Trap                                                                   | Operation, result | Block |
| --------------------- | ---------------------------------------------------------------------- | ----------------- | ----- |
| T32, M profile        | `bkpt 0xAB`                                                            | `r0`              | `r1`  |
| T32, A and R profiles | `svc 0xAB`, or `hlt 0x3C` with `SEMIHOST_TRAP_HLT`                     | `r0`              | `r1`  |
| A32                   | `svc 0x123456`, or `hlt 0xF000` with `SEMIHOST_TRAP_HLT`               | `r0`              | `r1`  |
| A64                   | `hlt 0xF000`                                                           | `x0`              | `x1`  |
| RISC-V                | `slli x0, x0, 0x1f`, `ebreak`, `srai x0, x0, 7`, uncompressed, aligned | `a0`              | `a1`  |

Therefore the port contract has nothing for semihosting. The price is that a new
instruction set needs a change in the core, which is acceptable, since the list
is short and stable.

This is the solution for now. A separate package, as in IVe, remains possible
later. To keep it simple, the semihosting files use from the rest of the core
only its public headers.

### The headers

Only one header is added, in `include/cmsis-plus/`:

| Header              | Content                                                                                                                                                                 |
| ------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `semihosting.h`     | new; the operation numbers, `report_exception()`, and `call_host()`, with the trap selected by `__arm__`, `__aarch64__`, or `__riscv`, and with `#error` for the others |
| `arm/semihosting.h` | kept for compatibility; only includes `semihosting.h`                                                                                                                   |

The trap for A32 and T32 is the current code, `bkpt`, `svc`, or `hlt`, with the
macros used by the Cortex-M fault handlers. Each trap has only a few lines, so
separate headers are not necessary.

Until their ports are started, AArch64 and RISC-V get an `#error`, as now, not
untested code. IVe has working traps for both, which can be copied.

### The size of the parameters

`call_host()` returns `intptr_t`, and the blocks become arrays of `uintptr_t`.
They have the size of a register on all these architectures, so the ports do not
have to define a type. With `arm-none-eabi-gcc` they are `int` and
`unsigned int`, the types used now, and a trial with the returned type gave the
same instructions on Cortex-M0 and Cortex-M33. The file handles, whose addresses
are passed directly as blocks for some operations, must get the same type.

The end of the session needs a separate case, selected by the size of the
pointer, as in IVe: on the 32-bit architectures the operation receives the
reason directly, and on the 64-bit ones it receives the address of a block, with
the reason and the exit code.

### The calls without a debugger

`is_semihosting()`, in the Cortex-M fault handlers, allows an application built
with semihosting to run without a debugger. Only a small part of it is for
Cortex-M: recognising the instruction, reading and writing the registers in the
exception frame, advancing the `PC`, and the reset. The rest, about 150 lines
which emulate the operations, is portable, and the new ports would have to copy
it.

After the move, extract this part to the core, in the existing
`src/semihosting/c-syscalls-semihosting.cpp`. The rest of this file is compiled
only with `OS_USE_SEMIHOSTING_SYSCALLS`, but the emulation is also necessary when
only the trace output uses semihosting. It is a function with C linkage, which
receives the operation and the address of the block, and returns the result, and
if the call was emulated, is unknown, or must end the application. Each port
calls it from its own handler:

| Architecture       | Handler               | To continue, skip                                        |
| ------------------ | --------------------- | -------------------------------------------------------- |
| Cortex-M, Mainline | HardFault             | 2 bytes                                                  |
| Cortex-M, Baseline | -                     | not supported, as now                                    |
| AArch32, `svc`     | SVC                   | nothing, the return address is already the next one      |
| AArch32, `hlt`     | Undefined Instruction | 2 bytes in T32, 4 bytes in A32                           |
| AArch64            | synchronous exception | 4 bytes                                                  |
| RISC-V             | trap, breakpoint      | 4 bytes; check also the instructions before and after it |

It is a separate commit, since it changes the code of the Cortex-M handlers, and
the images cannot be compared any more. It is not part of the port contract, but
it is a change of the core required by the new ports, so it is done before the
final 8.0.0.

If the AArch32 port uses `svc` for its own purposes, it must not use the two
semihosting numbers.

## Compatibility

Unchanged:

- The lists of source files and of include folders, of both the RTOS and the
  Cortex-M port.
- The path `<cmsis-plus/cortexm/exception-handlers.h>`. It is used by 27 files
  in each of the two test projects, by 6 in `targets` (the port itself and the
  devices), and by 28 templates of `build-helper`; the applications probably use
  it in the same way. None of them needs a change, since they already link the
  port, whose include folder is public.
- The names of the handlers and of the hooks, the weak definitions, the
  `.after_vectors` section, the linker scripts, and the configuration macros.
- `<cmsis-plus/arm/semihosting.h>`, which remains in the core, and all the names
  which it defines, including `SEMIHOST_TRAP_HLT`.

Incompatible, to be listed in the README ("Change log - incompatible changes"):

- The RTOS 8.0.0 and the ports 3.0.0, both Cortex-M and synthetic POSIX, require
  each other, and must be updated together.
- `__reset_hardware()` and `OS_DISABLE_RESET_HARDWARE` are removed. They have no
  effect now, since nothing calls the function; two test applications define the
  macro, and it must be removed there.

## Steps

Each step is a pair of commits, the RTOS and the ports, tested together, and
leaves everything functional. The moved content loses its history in the new
repository, so the commit message in the port must name the original path and
commit.

### Step 0, the reference

- Build the six QEMU platforms, debug and release, and the Nucleo and Raspberry
  Pi ones, which need no board to build. Keep the ELF files, outside the
  repository.
- For each, save the list of symbols with their types and sizes
  (`arm-none-eabi-nm -S`), and the disassembly.
- Add a small image, only for this check, for QEMU Cortex-M3, without
  semihosting and without the hooks of the device. It is necessary because no
  existing platform uses the default `os_startup_initialize_hardware()` (the
  platforms, or the QEMU device, redefine it), nor the default `os_terminate()`
  (all use semihosting). The comparison of the existing images cannot find an
  error in these two.

### Step 1, the contract, without moving any content

- Add `os-c-inlines.h`, `interrupts::enable()` and `disable()` to the ports, and
  the contract version.
- Use them in `trace.h`, `startup.cpp`, `exit.c`, `c-syscalls-semihosting.cpp`,
  and `trace-segger-rtt.cpp`.
- Replace `__NOP()` in the endless loops with an empty `__asm__ volatile ("")`,
  which needs no contract, and prevents the compiler from removing the loop.

### Step 2, semihosting and ITM

- Add `semihosting.h`, as described in "Semihosting remains in the core", and
  use it in the core, and in the handlers. This changes only the RTOS.
- In a separate commit, convert the parameter blocks to `uintptr_t`, and add the
  64-bit case for the end of the session. The Cortex-M images must not change.
- Move the content of `trace-itm.cpp` to `port/trace-itm.h`. It is still
  selected with `OS_USE_TRACE_ITM`; with a port which does not have ITM, the
  header is missing, so the build fails, as now. With `OS_USE_TRACE_ITM`, the
  file does not build in the tests, where the warnings are errors, because of
  its old-style casts; correct them in a separate commit.

### Step 3, the startup and the exceptions

- Move the content of `exception-handlers.c` and of `initialize-hardware.c` to
  the headers of the port, in the same commit pair, and leave in the core the
  files which include them.
- Move `cmsis-plus/cortexm/exception-handlers.h` to the port, with the same
  path.
- Move the default `os_terminate()` from `exit.c` to `port/terminate.h`.
- Delete the weak `PendSV_Handler()`. The port always defines the real one, so
  the weak one is never used.
- Empty `reset-hardware.c`, and leave only a comment.
- Do not change anything else in the moved content; any improvement is a
  separate commit, after the comparison with the reference. The first one is to
  extract the portable part of `is_semihosting()` to the core.

The support for the Cortex-M55, with the vector extension (MVE), was added
before these steps, in the current files (`rtos` `f3685f1f`, `cortexm`
`b9f42cc`), together with the `qemu-cortex-m55` platform. The moved content must
keep its condition for the coprocessors,
`defined(__ARM_FP) || defined(__ARM_FEATURE_MVE)`. A platform for the
NUCLEO-N657X0-Q board (STM32N657X0, Cortex-M55) follows when the board is
available.

### Step 4, the packages

- `xcdl-package.jsonc`, `CMakeLists.txt`, and `meson.build` must not change, in
  either repository; this is the check that the lists of files are the same.
- The content is compiled from the same files as now, so with the same options.

### Step 5, the documentation

- `rtos/.claude/project.md` ("Portable core and architecture ports", the
  repository layout, and the rules for the Cortex-M guards), the `project.md`
  files of the two ports and of the suite ("The port contract"), and the README
  files.
- `doxygen/pages/os-app-config.h`: mark the options which belong to Cortex-M,
  such as `OS_INCLUDE_STARTUP_INIT_FP`.
- `rtos/.claude/project.md`: mention the semihosting traps as the only code in
  the core which depends on the instruction set.
- Remove "Cortex-M code in the portable core" from `TODO.md`.
- Add to the port contract the state at the entry of `_start()`, and the list of
  the linker symbols which it uses: `_sidata`, `_sdata`, `_edata`,
  `__bss_start__`, `__bss_end__`, `_Heap_Begin`, `_Heap_Limit`, `__stack`, the
  init and fini arrays, and the `__data_regions_array_*` and
  `__bss_regions_array_*` ones, with several RAM regions. The linker script must
  also place `.after_vectors`, which contains `_start()`.

### Step 6, the releases

First the pre-releases, in the order RTOS 8.0.0-beta.2, then Cortex-M
3.0.0-beta.1 and synthetic POSIX 3.0.0-beta.1, then the test projects, which
must refer to them, and finally the pointers of the suite. They are repeated, in
the same order, when the new ports require changes of the core. An incompatible
change between two pre-releases is listed in the release notes, since the
version of the contract remains 2.

The final 8.0.0 and 3.0.0 follow when the conditions in "When the final 8.0.0
can be released" are met.

## Verification

1. **The core is clean.** This must find nothing:

   ```sh
   grep -rnE "cmsis_device|__ARM_|__arm__|__thumb__|__BKPT|bkpt 0|__NOP|SCB->" \
     src include
   ```

   The only accepted results are the `__arm__` condition of the aliases in
   `trace.cpp`, and `cmsis-plus/semihosting.h`.

2. **The images are equivalent.** Compare with the reference: the same symbols,
   types, and sizes, and the same instructions in each function, ignoring the
   addresses. The accepted differences are the weak `PendSV_Handler()`, and the
   functions changed in step 1. This is the most important check, since it also
   finds a hook silently replaced by another weak definition. For the two
   default hooks not used by the tests, it needs the additional image of step 0.
3. **The tests.** `test-selected` and the six QEMU platforms, debug and release,
   in both `rtos/tests` and `tests`; `synthetic-posix`, both implementations, on
   macOS and GNU/Linux, since the port gets a new header.
4. **The faults**, which the tests do not cover completely. On QEMU Cortex-M0
   (Baseline) and Cortex-M33 (Mainline): a hard fault with `TRACE`, which must
   print the stack frame. Only on Mainline: a semihosting call without a
   debugger, and, on the Cortex-M33, a stack overflow (STKOF).
5. **The semihosting header** for the profiles without a port: compile it alone,
   with `arm-none-eabi-gcc`, for a Cortex-A, in A32 and T32, with and without
   `SEMIHOST_TRAP_HLT`, and check the instruction in the disassembly.
6. **The boards**, when connected: one `-cubemx-startup` platform, which enters
   through `_start()` without `Reset_Handler()`, and one `-sdk` platform, where
   the Pico SDK renames the handlers with macros from its headers.
7. **The version check.** The new RTOS with an old port must not compile. The
   new port with an old RTOS is not supported, and is not tested.
8. **The list of files.** This must find nothing, in both repositories, where
   `<ref>` is the commit before step 1:

   ```sh
   git diff --name-status --diff-filter=ADR <ref> HEAD -- src CMakeLists.txt
   ```

## The implementation

Steps 0 to 5 were implemented on 2026-12-19 (GitHub issue #164). What was found
on the way:

- **The images.** With GCC 15.2, the only differences from the reference are in
  `_start()` and in `os_terminate()`, in the debug builds, because of step 1,
  and, in the debug build for the Cortex-M0, a few more register moves in the
  semihosting functions, because of the conversion of the blocks. The release
  builds are identical, before the emulation of the semihosting calls was
  extracted.
- **The weak `PendSV_Handler()`** was not in any image, since the linker always
  used the strong one, so deleting it does not change them.
- **The emulation of the calls** is also used when only the trace output uses
  semihosting; the plan assumed only `OS_USE_SEMIHOSTING_SYSCALLS`.
- **A semihosting call without a debugger** cannot be tested directly on QEMU,
  which enters the HardFault handler without setting the BKPT and DEBUGEVT bits
  in DFSR and HFSR. `OS_DEBUG_SEMIHOSTING_FAULTS` does not help either, since
  QEMU does not raise a fault for `setend be`. The emulation was tested with this
  option, after replacing the instruction with `udf` in a copy of the sources;
  the results are the same as with the old code. A test on a board, without a
  debugger, is still necessary.

## Risks

| Risk                                                            | Prevention                                                                          |
| --------------------------------------------------------------- | ----------------------------------------------------------------------------------- |
| Two weak definitions, and the wrong one is used, without errors | each definition is only in a port header; the comparison of the images              |
| A header with definitions is included in another file           | the comment in the header; the duplicate definitions which are not weak do not link |
| Circular includes, since `trace.h` includes a port header       | `os-c-inlines.h` includes only `<stdint.h>` and `<stdbool.h>`                       |
| The handlers renamed by the Pico SDK are no longer renamed      | keep `<cmsis_device.h>` included first; build both `-sdk` platforms                 |
| The contract does not fit the new architectures                 | the new ports run on QEMU before the final 8.0.0                                    |

## The contract and the other architectures

The contract will be defined with only one bare-metal port, so it was checked on
paper against the reset entries of IVe, for QEMU Cortex-A15 and Cortex-A72, and
for RISC-V:

| Requirement                                 | AArch32     | AArch64     | RISC-V              |
| ------------------------------------------- | ----------- | ----------- | ------------------- |
| In the port                                 | no, device  | no, device  | yes                 |
| The stack                                   | yes         | yes         | yes                 |
| The exceptions have a target                | yes         | yes         | yes, a default trap |
| The FPU is enabled                          | **no**      | yes         | yes                 |
| The interrupts are masked                   | not by code | not by code | not by code         |
| One core continues, the others are stopped  | yes         | yes         | yes                 |
| The data which must survive is in `.noinit` | yes         | yes         | none                |

The results are:

- The contract fits, if the reset entry and the handlers are allowed in the
  device.
- The three sequences rely on the state of the interrupts after a hardware
  reset. In IIIe, where `_start()` enables them, and where a debugger or a
  bootloader can start the application without a reset, they must be masked
  explicitly. Add this when the code is copied to the IIIe ports, and the FPU
  for AArch32.
- The secondary cores are stopped in an endless loop, inside the reset entry.
  For SMP, they must instead continue in the port. The reset entry and
  `set_stack_limit()` are executed by each core, while `_start()` only by the
  first one, so the contract must not assume that a reset entry always continues
  with `_start()`.

### What remains for 64-bit

The synthetic POSIX port already builds most of the core for 64-bit hosts. The
files compiled only in the cross builds were never built for 64-bit. The
semihosting system calls are corrected in step 2. The other one is
`startup.cpp`: with `OS_INCLUDE_STARTUP_INIT_MULTIPLE_RAM_SECTIONS`, it reads
the addresses of the regions as 32-bit values. IVe keeps the 32-bit tables, and
documents that the RAM must be in the first 4 GB. It does not change the
contract, and is corrected together with the RV64 port, before the final 8.0.0.

### The new ports, before the final 8.0.0

The check on paper does not replace a build. Corrections to the contract are
free until the final 8.0.0, and incompatible after it. Therefore the new ports
start immediately, and the final 8.0.0 waits for the changes of the core which
they require, although the ports themselves are released in 8.1.0.

They need from this plan only steps 1 and 2 (the contract, and the semihosting
headers), so they can start when these are done, in parallel with step 3.

The recommended order is:

1. **RISC-V**, RV64 and then RV32, on the QEMU `virt` machine. It is the
   cheapest test with the largest coverage: it is neither Arm nor 32-bit, and
   its reset entry is short, and has no MMU.
2. **AArch64**, on QEMU Cortex-A72, with the reset entry and the handlers in the
   device.
3. **AArch32**, on QEMU Cortex-A15. It has the same structure as AArch64, and
   adds the A32 and T32 traps, and the modes with separate stacks.

IVe already has, for all of them, the reset entries, the QEMU devices, and the
test platforms. The fork of Dan Maiorescu also has the three ports, for IIIe;
the changes which they needed in the core should be compared with this contract.

In the suite, each architecture also needs a QEMU device package in
`targets/devices`, which now has only the Cortex-M one, and a test platform in
the `build-helper` templates.

Each port shows what is missing from the core in two stages:

- it starts, prints a message with semihosting, and exits: this checks the
  startup part of the contract, and semihosting;
- it passes `rtos-apis` and the `unit-*` tests on QEMU: this checks the part used by the
  scheduler, that is, the contexts, the critical sections, the interrupts, and
  the clock.

### When the final 8.0.0 can be released

- The steps 0 to 5 are done, and the verification passed.
- The three new ports passed the second stage, with the core to be released. Any
  change of the contract found on the way is included in version 2, since only
  pre-releases were published with it.
- The emulation of the semihosting calls is in the core, and is used by at least
  one port which is not Cortex-M.
- The incompatible changes required by SMP are done, although SMP is added in
  8.2.0. The accessor for the current thread is done.
- After the last change of the core, the tests passed again for all the ports.

## Decisions

1. **The release**: the move is done before 8.0.0.
2. **The semihosting code** remains in the core, for now, common to the
   Cortex-M, AArch32, AArch64, and RISC-V ports. In IVe it is a separate
   package.
3. **The new ports** start immediately. The final 8.0.0 is released only after
   all the changes of the core are incorporated.
4. **The source files** of the RTOS and of the Cortex-M port do not change: the
   content moves to headers of the port, and the files remain in the core.
