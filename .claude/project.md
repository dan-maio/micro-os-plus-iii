# Project Rules — µOS++ IIIe

This file is owned by the project; it was created from the template
`npm-packages-helper/templates/first-time/.claude/project-liquid.md`
and is never regenerated.

`CLAUDE.md` imports this file. Put here only the rules for this
project; the rules common to all projects are generated into
`CLAUDE.md` and are changed in the `npm-packages-helper` templates.
Where a rule here contradicts `CLAUDE.md`, the rule here applies.

## Project overview

**µOS++ IIIe** (`@micro-os-plus/micro-os-plus-iii-rtos`) is a POSIX-like,
portable, real-time framework for 32/64-bit embedded applications,
written in C++20 (C11 for the C sources). It provides the startup code,
a multi-threaded RTOS scheduler and its synchronisation objects, memory
allocators, a POSIX I/O layer (files, file systems, devices, sockets),
ISO C++ threading wrappers, a legacy CMSIS RTOS API, and trace/diagnostics
support.

The project is distributed as an xpm/npm source package and
is consumed by applications as a CMake **interface library**
(`micro-os-plus::iii-rtos`). It is a monolithic repository; most components
are compiled conditionally and are enabled by preprocessor definitions
supplied by the application.

Note: the IVe edition (split into separate libraries) is a different
project; this repository is IIIe only.

## Portable core and architecture ports

This repository contains **only the portable part**. It does not include
`<cmsis_device.h>`, and has no architecture conditions, with two
exceptions: the semihosting traps, in `include/cmsis-plus/semihosting.h`,
which are common to several ports and depend only on the instruction set,
and the Arm EABI aliases in `src/diag/trace.cpp`. The startup files whose
content depends on the architecture remain here, since the lists of source
files must not change, but they only include a header of the port (see "The
port contract"). The history of the move is in
`maintenance/docs/cortexm-code-move-plan.md`.
The repository never builds on its own: every application must also link
exactly one architecture port.
The ports are separate repositories. In the µOS++ IIIe Suite, which holds
this project as the `rtos` submodule, they are submodules in
`../targets/architectures/`, beside the devices in `../targets/devices/`
and the test applications in `../tests/sources`:

```text
micro-os-plus-iii-suite/
├── rtos/                                ← this project (portable core)
├── targets/
│   ├── architectures/
│   │   ├── cortexm/                     ← Arm Cortex-M port
│   │   ├── synthetic-posix/             ← synthetic POSIX port (macOS/Linux)
│   │   └── aarch32/, aarch64/, riscv/   ← placeholders, not implemented
│   └── devices/                         ← qemu-cortexm, and the STM32 devices
├── tests/sources/                       ← the test applications
└── external/                            ← arm-cmsis-core, chan-fatfs, ...
```

| Port folder in the suite | npm package | CMake target |
| --- | --- | --- |
| `targets/architectures/cortexm` | `@micro-os-plus/micro-os-plus-iii-architecture-cortexm` | `micro-os-plus::iii-architecture-cortexm` |
| `targets/architectures/synthetic-posix` | `@micro-os-plus/micro-os-plus-iii-architecture-synthetic-posix` | `micro-os-plus::iii-architecture-synthetic-posix` |

### The port contract

Each port provides the same small set of files, which the core includes
by fixed paths:

- `include/cmsis-plus/rtos/port/os-decls.h` - port types and declarations
  (stack element type, interrupt state, scheduler/thread context types);
  included from `rtos/os-decls.h` and `rtos/os-c-decls.h`
- `include/cmsis-plus/rtos/port/os-c-decls.h` - the C-API equivalents;
  it also defines `OS_INTEGER_RTOS_PORT_CONTRACT_VERSION`, now 2, which
  the core checks; increment it, in the core and in all the ports, only
  for incompatible changes of a released contract
- `include/cmsis-plus/rtos/port/os-c-inlines.h` - inline functions for
  C and C++, included by `diag/trace.h`, so it must not include any
  µOS++ header, or `<cmsis_device.h>`: `os_port_debug_break()`,
  `os_port_debug_is_connected()`, and `os_port_debug_keep_accessible()`
- `include/cmsis-plus/rtos/port/os-inlines.h` - inline implementations of
  the `os::rtos::port` functions (critical sections, context switch
  requests, clock helpers, etc.); included at the end of `rtos/os.h`
- `src/rtos/os-core.cpp` - non-inline port code (scheduler start,
  context creation/switching, SysTick/timer handling)
- the POSIX port also provides `src/diag/trace-posix.cpp`

The ports for the cross builds also provide the headers below. They have
function definitions, so each is included only by one file of the core.
The core must not have default definitions of these functions: with two
weak definitions, the linker silently takes the first one.

| Port header (`rtos/port/`) | Included by | Content |
| --- | --- | --- |
| `exception-handlers.h` | `src/startup/exception-handlers.c` | the reset entry and the weak exception handlers; only a comment, if the device supplies them |
| `initialize-hardware.h` | `src/startup/initialize-hardware.c` | the weak `os_startup_initialize_hardware_early()` and `os_startup_initialize_hardware()` |
| `terminate.h` | `src/libc/stdlib/exit.c` | the weak `os_terminate()`, not used with `OS_USE_SEMIHOSTING_SYSCALLS` |
| `trace-itm.h` | `src/diag/trace-itm.cpp` | the trace output, only with `OS_USE_TRACE_ITM`; optional |

The interface the core expects from a port is declared in the
`os::rtos::port` namespace in
[include/cmsis-plus/rtos/os-decls.h](include/cmsis-plus/rtos/os-decls.h)
(sub-namespaces such as `port::clock`, `port::interrupts`,
`port::scheduler`, `port::thread`). `port::interrupts::set_stack_limit()`
is called at the beginning of `_start()`, before the BSS is cleared (it
must not use globals); it is an empty inline function on ports without a
hardware stack limit. `port::interrupts::enable()` and `disable()`
are mandatory only for the cross builds; they act on all the interrupts,
unlike the critical sections.

The ports do not use the variables of the scheduler, only these functions
of `os::rtos::scheduler`; with several cores, there will be a set of
variables for each core:

- `current_thread()` - the current thread;
- `internal_select_first_thread()` - called once, by
  `port::scheduler::start()`, to select the thread to enter;
- `internal_switch_threads()` - called by `switch_stacks()`, to select the
  next thread;
- `internal_is_any_thread_ready()` - called before waiting for an
  interrupt;
- `is_reschedule_pending()`, `internal_set_reschedule_pending()`, and
  `internal_clear_reschedule_pending()` - the port clears the flag when it
  performs the switch.

The core requests a context switch only with
`scheduler::internal_reschedule()`, never with
`port::scheduler::reschedule()`. The first one has the tests common to all
the ports (the scheduler is not started, or it is locked, or a handler runs
in cooperative mode), and sets the pending flag; the second one only
performs the switch. In a thread, with the interrupts enabled, the switch
must be **synchronous**, and the context of the old thread must be completely
saved, with its stack free, before the next thread is selected; the details
are in the comments of `os-decls.h`. The core must not rely on the fact that
on Cortex-M a request made in a critical section is delayed: where a function
wakes up another thread, call `internal_reschedule()` after the section.

A port that defines `OS_HAS_INTERRUPTS_STACK` also sets
`interrupts::stack()`, when it starts the scheduler; `_start()` does not.

The state that the reset entry must guarantee is in the description of
`_start()`, in `src/startup/startup.cpp`. `_start()`, and the code that it
calls, use these linker symbols: `_sidata`, `_sdata`, `_edata`,
`__bss_start__`, `__bss_end__` (or, with several RAM regions, the
`__data_regions_array_*` and `__bss_regions_array_*` ones), `_Heap_Begin`,
`_Heap_Limit`, `__stack`, and the init and fini arrays. The linker script
must also place the `.after_vectors` section, which contains `_start()`.

An application built with semihosting can run without a debugger if the
exception handlers of the port call `os_semihosting_emulate_call()`, a
portable function declared in `semihosting.h`.

When changing anything in `namespace port`, in the `port/*.h` includes,
or in the semantics of scheduler/thread/clock internals, **check and
update all the implemented ports** (Cortex-M and synthetic POSIX), since
they are compiled together with the core and are not covered by this
repository's own sources; the changes are separate commits, one in each
repository (see the rules of the suite).

Some synchronisation objects can be delegated to the port, controlled by
`OS_USE_RTOS_PORT_SCHEDULER`, `OS_USE_RTOS_PORT_TIMER`,
`OS_USE_RTOS_PORT_MUTEX`, `OS_USE_RTOS_PORT_SEMAPHORE`,
`OS_USE_RTOS_PORT_MESSAGE_QUEUE`, `OS_USE_RTOS_PORT_EVENT_FLAGS`,
`OS_USE_RTOS_PORT_CLOCK_SYSTICK_WAIT_FOR`. The portable implementation
must keep working when these are not defined.

### Headers supplied by the application

The core includes headers that are **not** in this repository; the
application (or the test platform) must provide them on the include path:

- `<cmsis-plus/os-app-config.h>` - application configuration
  (`OS_INTEGER_*`, `OS_INCLUDE_*`, `OS_USE_*`, `OS_BOOL_*` definitions);
  see `sources/*/include/cmsis-plus/os-app-config.h` in the tests
  package (`tests/sources` in the suite) for examples
- `<cmsis-plus/platform.h>` - platform selection
  (see `tests/platforms/*/include/cmsis-plus/platform.h`)
- `<cmsis_device.h>` - on Cortex-M, the vendor CMSIS device header

## Repository layout

- `include/cmsis-plus/` - public headers (the include root is `include`;
  `include/cmsis-plus/legacy` is also added for `cmsis_os.h`)
  - `rtos/` - RTOS C++ API (`os.h` is the umbrella header), C API
    (`os-c-api.h`, `os-c-decls.h`), hooks, inlines, `internal/` lists
    and flags
  - `estd/` - ISO C++ threading headers implemented on top of the RTOS
    (`thread`, `mutex`, `condition_variable`, `chrono`,
    `memory_resource`, ...), in namespace `os::estd`
  - `memory/` - allocators (`first-fit-top`, `lifo`, `block-pool`,
    `null`, `malloc`)
  - `posix-io/` - POSIX I/O class hierarchy (`io`, `file`, `directory`,
    `file-system`, `block-device`, `char-device`, `tty`, `socket`,
    `net-stack`, file descriptors manager) and the syscall aliases
  - `posix/` - POSIX headers missing from newlib (`dirent.h`,
    `sys/socket.h`, `termios.h`, ...)
  - `diag/` - `trace.h` and `instrumentation.h`
  - `driver/`, `posix-driver/` - **work in progress**, mostly not built
  - `semihosting.h` - the semihosting operations and traps;
    `arm/semihosting.h` only includes it, for compatibility
  - `os-versions.h` - version macros (update on release)
- `src/` - implementations, mirroring `include/`, plus:
  - `startup/` - `_start()`, free store initialisation, and the files
    which include the reset entry, the exception handlers, and the
    hardware initialisation from the port
  - `libc/`, `libcpp/` - newlib reentrancy, `_sbrk`, `malloc`,
    `atexit`/`exit`, `new`/`delete`, C++ runtime support
  - `semihosting/` - semihosting syscalls, and the emulation of the
    semihosting calls without a debugger
- `CMakeLists.txt` and `meson.build` - define the
  `micro-os-plus-iii-rtos-interface` INTERFACE library (alias
  `micro-os-plus::iii-rtos`); they are **generated** from
  `xcdl-package.jsonc` with `npm run xcdl-export`, so a new source file
  is added to `xcdl-package.jsonc` (see the `xcdl` skill), never to the
  generated files
- `tests/` - a separate xpm project, generated mostly from the
  `build-helper` templates, with the test platforms; the test
  applications are in the `@micro-os-plus/micro-os-plus-iii-tests-sources`
  package (see below)
- `doxygen/` - reference documentation (Doxygen) sources
- `maintenance/` - **maintainer-only material; not part of the library.**
  Applications using this library must not use, include or depend on
  anything in this folder, and code reviews must ignore it (do not
  review, flag or suggest changes to its contents). It holds:
  - `config/` - `.clang-format`, `.cmake-format.py`, prettier configs
  - `scripts/` - formatting scripts (generated from templates, do not edit)
  - `docs/` - maintainer notes (`README-DEVELOPER.md`,
    `README-MAINTAINER.md`, `TODO.md`, `HISTORY.md`, POSIX I/O notes)
  - `inspiration/` - third-party reference code (libstdc++, libc++,
    newlib); not compiled, do not modify
  - `templates/` - project templates and work-in-progress headers;
    not compiled

## Build and test

There is no standalone build at the top level; everything is driven
from the `tests` folder with xpm (Node.js >= 20, xpm >= 0.20.8).
Build folders are `tests/build/<configuration>`.

```sh
# Top dependencies and the default tests.
xpm run install -C tests
xpm run test -C tests

# Selected tests.
xpm run install-selected -C tests
xpm run test-selected -C tests

# Tests with latest toolchain.
xpm run install-latest -C tests
xpm run test-latest -C tests

# Everything (all GCC/clang versions, all platforms)
xpm run install-all -C tests
xpm run test-all -C tests

# Same set as the GitHub Actions CI
xpm run install-ci -C tests
xpm run test-ci -C tests

# Clean
xpm run deep-clean -C tests
```

A single configuration can be driven step by step:

```sh
xpm run setup   --config synthetic-posix-cmake-gcc-debug -C tests
xpm run build   --config synthetic-posix-cmake-gcc-debug -C tests
xpm run test    --config synthetic-posix-cmake-gcc-debug -C tests
```

Configuration names follow `<platform>-cmake-<toolchain>-<debug|release>`,
for example `synthetic-posix-cmake-clang17-release` or
`qemu-cortex-m3-cmake-gcc-debug`.

### Test platforms (`tests/platforms/`)

- `synthetic-posix` - runs on the host using the POSIX port and
  `libucontext`
- `qemu-cortex-m0`, `qemu-cortex-m3`, `qemu-cortex-m4f`,
  `qemu-cortex-m7f`, `qemu-cortex-m33`, `qemu-cortex-m55` - Cortex-M port
  on QEMU (MPS2 boards, and MPS3 for the Cortex-M55, with the devices of the
  `@micro-os-plus/micro-os-plus-iii-devices-qemu-cortexm` package);
  `qemu-cortex-m33` is the default platform
- `nucleo-f411re`, `nucleo-f767zi` - physical boards (manual), the
  STM32F411RE (Cortex-M4) and the STM32F767ZI (Cortex-M7), both with
  the FPU (`-mfloat-abi=hard`); their `device-stm32f411re` and
  `device-stm32f767zi` folders define the device on the CMSIS registers
  (clock, vectors, LED), without the CubeMX code, the HAL, or the BSP,
  and use only the CMSIS headers of
  `@micro-os-plus/device-stm32f411ret6-cubemx` and
  `@micro-os-plus/device-stm32f767zit6-cubemx`
- `nucleo-h745zi-cm7`, `nucleo-h745zi-cm4` - physical board (manual), the
  Cortex-M7 and the Cortex-M4 cores of the STM32H745ZI, each with a
  `device-stm32h745zi` folder that defines the device on the CMSIS
  registers (clock, vectors, LED), using only the CMSIS headers of
  `@micro-os-plus/device-stm32h745zit6-cubemx`; the Cortex-M4 image runs
  from the second flash bank and the D2 SRAM, via the second OpenOCD core
  (`stm32h7x.cpu1`)
- `nucleo-h533re` - physical board (manual), the STM32H533RE
  (Cortex-M33, with the FPU, `-mfloat-abi=hard`); its
  `device-stm32h533re` folder defines the device on the CMSIS registers,
  without the CubeMX code, the HAL, or the BSP, and uses only the CMSIS
  headers of `@micro-os-plus/device-stm32h533ret6-cubemx`; the upstream
  OpenOCD does not support the STM32H5 family yet, so the tests use the
  ST fork, in `~/.local/st-openocd` (the `XPACK_ST_OPENOCD_FOLDER` CMake
  variable)
- `nucleo-f411re-cubemx`, `nucleo-f767zi-cubemx`, `nucleo-h533re-cubemx`,
  `nucleo-h745zi-cm7-cubemx`, `nucleo-h745zi-cm4-cubemx` - the same
  boards (manual), with the hardware initialised by the STM32CubeMX code,
  the HAL, and the BSP of the device packages (`cubemx_main()`, called from
  `os_startup_initialize_hardware()`), the µOS++ startup code and vectors,
  and the HAL-based LED driver; the Cortex-M4 core of the STM32H745 has a
  hand-written clock configuration, runs from the second flash bank, and
  is tested via the second OpenOCD core (`stm32h7x.cpu1`)
- `nucleo-f411re-cubemx-startup`, `nucleo-f767zi-cubemx-startup`,
  `nucleo-h533re-cubemx-startup`, `nucleo-h745zi-cm7-cubemx-startup`,
  `nucleo-h745zi-cm4-cubemx-startup` - as the `-cubemx` platforms, but
  with the startup file and the vectors generated by STM32CubeMX; the
  linker options `--wrap=main` and `--wrap=__libc_init_array` redirect the
  call of the CubeMX `Reset_Handler` to the µOS++ `_start()`
  (`device-*/src/wraps.c`), and `_interrupt_vectors` is defined as an
  alias of `g_pfnVectors`; the µOS++ linker scripts are used
- `raspberry-pi-pico` - physical board (manual), the RP2040 (Cortex-M0+),
  with the `@micro-os-plus/micro-os-plus-iii-devices-raspberrypi` device
  package and the header files of the Pico SDK; the tests run via
  OpenOCD and the Raspberry Pi Debug Probe (CMSIS-DAP)
- `raspberry-pi-pico-sdk` - the same board, with the Pico SDK libraries
  (`pico_crt0`, `pico_standard_link`, `pico_runtime_init`,
  `hardware_clocks`, `hardware_gpio`, and `cmsis_core`) instead of the
  device package; the SDK reset handler continues into the µOS++
  `Reset_Handler()` (through `runtime_init()`), and `pico_stdlib` and
  `pico_runtime` must not be linked
- `raspberry-pi-pico-2-arm` - physical board (manual), the Arm cores of
  the RP2350 (Cortex-M33, with the FPU, `-mfloat-abi=hard`), with the
  same device package and the header files of the Pico SDK
- `raspberry-pi-pico-2-arm-sdk` - the same board, with the Pico SDK
  libraries, as `raspberry-pi-pico-sdk`; the C extensions are enabled
  for this platform (`-std=gnu11`), since the RP2350 code of the SDK
  uses the GNU `asm` keyword

The platform files are generated from the `build-helper` templates,
with `xpm run generate-tests-commons -C tests`, and carry a
`DO NOT EDIT!` notice naming their template; only
`cmake/definitions.cmake`, `cmake/artefacts.cmake`, and the `.jdebug`
files of `nucleo-f411re` are written by hand.
Each platform's `cmake/dependencies-folders.cmake` lists the folders
added to the build, including the port, which is resolved from
`build/<config>/xpacks/@micro-os-plus/micro-os-plus-iii-<port>`.

### Test applications

The test applications are in the `@micro-os-plus/micro-os-plus-iii-tests-sources`
package, in its `sources/` folder (the `tests/sources` submodule of the
suite; in the test build,
`tests/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources`), not in this
repository:

- `rtos-apis` - exercises the RTOS C++ API, the C API and the ISO C++ API
  (the presence of the API calls, simple cases)
- `unit-cpp-api`, `unit-c-api`, `unit-posix-io`, `unit-posix-layer` -
  functional tests with µTest++, one program for each API (scenarios,
  races, wake-ups, priority inheritance, interrupts, clocks) and the
  regression tests of fixed bugs; new behaviour tests go here, not in
  `rtos-apis`
- `mutex-stress` - several threads competing for one mutex
- `cmsis-os-validator` - the Arm CMSIS RTOS validator
- `blinky`, `instrumentation` - board/instrumentation demos

`tests/deprecated/` is old material and is not built.

### Working with local (writable) packages

By default xpm installs the ports, the devices, and the tests package as
read-only packages from the central xPacks store. To develop the core
together with them, register the folders of the suite as linkable
packages (once), and link them into the test configurations:

```sh
# Register the ports and the tests package as linkable packages (once)
xpm link -C ../targets/architectures/synthetic-posix
xpm link -C ../targets/architectures/cortexm
xpm link -C ../tests/sources

# Link them into the xpacks folders of the tests
xpm run link-dependencies -C tests
# or, for one configuration
xpm run link-dependencies --config synthetic-posix-cmake-sys-debug -C tests
```

The devices and the third-party packages are linked the same way
(see the `link-dependencies` action of `tests/package.json`). Do not
use fresh clones of the packages; the folders of the suite are the
working copies.

## Formatting

```sh
npm run clang-format    # src, include, and the other C/C++ files
npm run cmake-format    # all CMakeLists.txt and *.cmake files
```

The clang-format style is in `maintenance/config/.clang-format` (GNU-like style:
return type on its own line, a space before parentheses, two-space
indentation). Format only the files you touch; avoid reformatting
unrelated code.

## Coding conventions

- C++20. RTOS functions report errors via `result_t` return codes
  (POSIX `errno` values, `result::ok` on success); the code must also
  build with `-fno-exceptions`/`-fno-rtti`. Use `os_assert_err()`
  (asserts in debug, returns the error with `NDEBUG`) and
  `os_assert_throw()` (asserts in debug, throws a system error with
  `NDEBUG`, or aborts if exceptions are disabled).
- Naming: lower-case `snake_case` for types, functions and members; the
  public API lives in `os::rtos`, `os::posix`, `os::memory`, `os::estd`,
  `os::trace`; internal helpers in `internal` namespaces.
- C API wrappers (`os_*` functions in `os-c-api.h`/`os-c-wrapper.cpp`)
  must be kept in sync with the C++ API, including the opaque storage
  structures in `os-c-decls.h` (their sizes must match the C++ objects).
- Functions that may block must check that they are not called from
  interrupt handlers (`interrupts::in_handler_mode()`) and return
  `EPERM`; preserve these checks.
- Keep the trace/instrumentation calls (`trace::printf`,
  `#if defined(OS_TRACE_RTOS_*)` blocks) when adding or changing RTOS
  functions.
- The `OS_BOOL_*` macros require a boolean value, `(true)` or `(false)`;
  test them with `#if defined(X) && (X)`, never only with `defined(X)`.
- Guard new optional features with `OS_INCLUDE_*`/`OS_USE_*` macros and
  give them sensible defaults in the headers.
- Portability: the code must remain portable to Cortex-M, AArch32,
  AArch64, RISC-V and POSIX native. Guard code by what it needs, never
  by toolchain or ABI macros such as `__ARM_EABI__`, which silently
  exclude it on other architectures:
  - portable bare-metal code: `OS_IS_CROSS_BUILD` (from `os-versions.h`);
  - optional features: their `OS_USE_*`/`OS_INCLUDE_*` macro;
  - architecture dependent code: not in the core, but in the ports,
    behind a function of the port contract;
  - in the Cortex-M port, and in the devices, tell
    Mainline (v7-M, v7E-M, v8-M Main, v8.1-M) from Baseline (v6-M,
    v8-M Base) with `__ARM_ARCH_ISA_THUMB == 2`/`== 1`, not with lists
    of `__ARM_ARCH_7M__`-style macros (clang names Armv8.1-M
    `__ARM_ARCH_8_1M_MAIN__`), and put a comment listing the matched
    architectures before such tests; use the ACLE version
    `__ARM_ARCH` (6, 7, 8) only to exclude versions not yet supported,
    in one central check (as the Cortex-M port does for Armv8-M);
  - the AArch32, AArch64 and RISC-V ports are not implemented yet; in
    `semihosting.h`, the only place where the core needs an
    architecture-specific implementation, use an explicit
    `#error "... not yet implemented ..."` instead of untested code.
- Document public APIs with Doxygen comments, consistent with the
  existing ones.
- Each file starts with the standard µOS++ MIT licence header.
- Compiler warnings are treated seriously; the code must stay warning
  free with GCC 11-14, clang 13-19 and arm-none-eabi-gcc.
- Use British English in comments and documentation, and "folder"
  rather than "directory".

## Branches and releases

- `xpack-development` - all development and pull requests
- `xpack` - latest stable release; `xpack-development` is merged into it
  on release
- Releases: bump `package.json`, update `include/cmsis-plus/os-versions.h`,
  `README.md`, `maintenance/docs/README-MAINTAINER.md` and `CHANGELOG.md`, run all tests,
  then `npm version X.Y.Z` (the `postversion` script pushes branches and
  tags). Details in [README-MAINTAINER.md](maintenance/docs/README-MAINTAINER.md).
- The npm package only ships the files allowed by `.npmignore`; check
  with `npm pack` before publishing.
