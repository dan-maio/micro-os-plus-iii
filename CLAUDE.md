# CLAUDE.md

This file provides guidance to AI coding assistants when working
with code in this repository.

@.github/copilot-instructions.md

## Project overview

**µOS++ IIIe** (`@micro-os-plus/micro-os-plus-iii`) is a POSIX-like,
portable, real-time framework for 32/64-bit embedded applications,
written in C++20 (C11 for the C sources). It provides the startup code,
a multi-threaded RTOS scheduler and its synchronisation objects, memory
allocators, a POSIX I/O layer (files, file systems, devices, sockets),
ISO C++ threading wrappers, a legacy CMSIS RTOS API, and trace/diagnostics
support.

The project is distributed as an xPack (an xpm/npm source package) and
is consumed by applications as a CMake **interface library**
(`micro-os-plus::iii`). It is a monolithic repository; most components
are compiled conditionally and are enabled by preprocessor definitions
supplied by the application.

Note: the IVe edition (split into separate libraries) is a different
project; this repository is IIIe only.

## Portable core and architecture ports

This repository contains **only the portable part**. It never builds on
its own: every application must also link exactly one architecture port.
The ports are separate repositories, checked out as sibling folders of
this one:

```text
micro-os-plus-iii/
├── micro-os-plus-iii.git               ← this project (portable core)
├── micro-os-plus-iii-cortexm.git       ← Arm Cortex-M port
├── micro-os-plus-iii-posix-arch.git    ← synthetic POSIX port (macOS/Linux)
├── micro-os-plus-iii-aarch32.git       ← other ports (experimental)
├── micro-os-plus-iii-aarch64.git
├── micro-os-plus-iii-riscv.git
├── arm-cmsis.git, arm-cmsis-rtos-validator.git, chan-fatfs.git, ...
```

| Port repository | npm package | CMake target |
| --- | --- | --- |
| `micro-os-plus-iii-cortexm.git` | `@micro-os-plus/micro-os-plus-iii-cortexm` | `micro-os-plus::iii-cortexm` |
| `micro-os-plus-iii-posix-arch.git` | `@micro-os-plus/micro-os-plus-iii-posix-arch` | `micro-os-plus::iii-posix-arch` |

### The port contract

Each port provides the same small set of files, which the core includes
by fixed paths:

- `include/cmsis-plus/rtos/port/os-decls.h` - port types and declarations
  (stack element type, interrupt state, scheduler/thread context types);
  included from `rtos/os-decls.h` and `rtos/os-c-decls.h`
- `include/cmsis-plus/rtos/port/os-c-decls.h` - the C-API equivalents
- `include/cmsis-plus/rtos/port/os-inlines.h` - inline implementations of
  the `os::rtos::port` functions (critical sections, context switch
  requests, clock helpers, etc.); included at the end of `rtos/os.h`
- `src/rtos/os-core.cpp` - non-inline port code (scheduler start,
  context creation/switching, SysTick/timer handling)
- the POSIX port also provides `src/diag/trace-posix.cpp`

The interface the core expects from a port is declared in the
`os::rtos::port` namespace in
[include/cmsis-plus/rtos/os-decls.h](include/cmsis-plus/rtos/os-decls.h)
(sub-namespaces such as `port::clock`, `port::interrupts`,
`port::scheduler`, `port::thread`).

When changing anything in `namespace port`, in the `port/*.h` includes,
or in the semantics of scheduler/thread/clock internals, **check and
update all ports** (at least Cortex-M and POSIX), since they are
compiled together with the core and are not covered by this repository's
own sources.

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
  see `tests/sources/*/include/cmsis-plus/os-app-config.h` for examples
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
  - `arm/semihosting.h`, `cortexm/exception-handlers.h`
  - `os-versions.h` - version macros (update on release)
- `src/` - implementations, mirroring `include/`, plus:
  - `startup/` - reset/startup code, free store initialisation,
    exception handlers
  - `libc/`, `libcpp/` - newlib reentrancy, `_sbrk`, `malloc`,
    `atexit`/`exit`, `new`/`delete`, C++ runtime support
  - `semihosting/` - semihosting syscalls
- `xcdl-package.jsonc` - the kernel's libraries: `micro-os-plus::iii`
  (also `micro-os-plus::iii-core`) and the optional groups
  (`micro-os-plus::iii-posix-io`, `-startup`, `-newlib-reent`,
  `-semihosting`, `-drivers`, the three `-trace-*`, `port-smp-decls`,
  `test-support`); **every new source file must be added to its
  `sourceFiles` here**, then `xpm run xcdl-export` regenerates
  `CMakeLists.txt` and `meson.build` (do not edit those two by hand)
- `tests/` - a separate xpm project with the test suite (see below)
- `config/` - `.clang-format`, `.cmake-format.py`, prettier configs
- `scripts/` - formatting scripts (generated from templates, do not edit)
- `doxygen/`, `docs/` - reference documentation sources
- `inspiration/` - third-party reference code (libstdc++, libc++,
  newlib); not compiled, do not modify
- `templates/` - project templates; not compiled

## Build and test

There is no standalone build at the top level; everything is driven
from the `tests` folder with xpm (Node.js >= 20, xpm >= 0.23.2), inside the
SMP suite (`micro-os-plus-iii-suite`, branch `smp` of
`dan-maio/micro-os-plus-iii-suite`, where this repository is `rtos/`;
run `xpm run xpm-link-submodules` at the suite's root first).
Build folders are `tests/build/<configuration>`.

```sh
# Default group: native (synthetic POSIX) tests with the system compiler
xpm run install -C tests
xpm run link-dependencies -C tests
xpm run test -C tests

# One pair (debug and release), for example QEMU Cortex-M3
xpm run install-qemu-cortex-m3-cmake-gcc -C tests
xpm run link-dependencies-qemu-cortex-m3-cmake-gcc -C tests
xpm run test-qemu-cortex-m3-cmake-gcc -C tests

# Groups: -selected, -ci (as GitHub Actions), -latest, -all (all GCC/clang
# versions and every emulated platform); the boards are only built
xpm run install-all -C tests
xpm run link-dependencies-all -C tests
xpm run test-all -C tests
xpm run build-boards -C tests

# Checks: every group names defined configurations; links into this suite
xpm run check-groups -C tests
xpm run check-links -C tests

# Clean
xpm run deep-clean -C tests
```

A single configuration can be driven step by step:

```sh
xpm run setup --config synthetic-posix-cmake-gcc-debug -C tests
xpm run build   --config synthetic-posix-cmake-gcc-debug -C tests
xpm run test    --config synthetic-posix-cmake-gcc-debug -C tests
```

Configuration names follow `<platform>-cmake-<toolchain>-<debug|release>`,
for example `synthetic-posix-cmake-clang17-release` or
`qemu-cortex-m3-cmake-gcc-debug`.

### Test platforms (`tests/platforms/`)

- `synthetic-posix` - runs on the host using the POSIX port and `libucontext`
- `qemu-cortex-m0`, `qemu-cortex-m3`, `qemu-cortex-m4f`,
  `qemu-cortex-m7f` - Cortex-M port on QEMU (MPS2 boards, see
  `tests/device-qemu-cortexm/`)
- `nucleo-f411re`, `nucleo-f767zi`, `nucleo-h743zi`,
  `raspberrypi-pico` - physical boards (manual)
- `pico2-1cpu`, `2xcortex-m33` - the generic Cortex-M33 core on QEMU
  (one and two CPUs)
- `qemu-riscv64`, `qemu-riscv32` - the RISC-V port on QEMU's virt machine
  (RV64GC; RV32IMAC without an FPU), running the RISC-V board tests and the
  suites
- the SMP fork's board platforms: `aarch32-rpi-zero-2w`, `aarch32-rpi3b`,
  `aarch32-luckfox-lyra`, `aarch64-rpi-zero-2w`, `aarch64-rpi3b`,
  `aarch64-rpi4b`, `cortexm-pico`, `cortexm-pico2`, `cortexm-pico2-pizero`,
  `cortexm-pico2-rp2350b-psram`, `cortexm-nucleof411`, `cortexm-weactf411`,
  `cortexm-weactf412`, `riscv-milkv-duo`, `riscv-pico2`,
  `riscv-pico2-rp2350b-psram`, `riscv-visionfive2-lite`,
  `riscv-mangopi-mq-pro`, `riscv-ch32v307-evt` (and `synthetic-posix`): each holds the
  board facts
  (`cmake/board.cmake`), the board code (`include/`, `src/`) and its own tests
  (`tests/`); `tests/board-tests/CMakeLists.txt` builds them (`-qemu`,
  `-hwd`, `-host` images), and `tests/cmake/uos-tests-run.cmake` registers
  how CTest runs them (QEMU, the host, OpenOCD for the boards)

Each platform's `cmake/dependencies-folders.cmake` lists the folders
added to the build, including the port and the device packages, which are
resolved from `build/<config>/xpacks/@micro-os-plus/micro-os-plus-iii-<name>`.
The board tests' guide is `docs/tests/TESTS-DEVELOPER-GUIDE.md`.

### Test applications (`tests/sources/`)

- `rtos-apis` - exercises the RTOS C++ API, the C API and the ISO C++ API
- `mutex-stress` - several threads competing for one mutex
- `cmsis-os-validator` - the Arm CMSIS RTOS validator
- `fp-switch` - FPU registers across preemptive switches
- `blinky`, `instrumentation` - board/instrumentation demos
- the SMP fork's portable tests (`os_main()` only, run by every board
  platform that lists them): `smp_test0` … `smp_test4`, `smp-mat-test`,
  `smp-mat-sdcard-test`, `smp-num-test`, `smp-pipeline-test`,
  `smp-pro-cons-test`, `sd_test`, `clock-test`, `smp-wake-test` (boards
  only), `smp-cpu-online-test`

`tests/deprecated/` is old material and is not built.

### Working with the ports (the suite's links)

The ports, the device packages and the third-party packages are submodules of
the SMP suite (`targets/architectures/*`, `targets/devices/*`, `external/*`, and `3rd-party/lwip/*`),
and the tests use them the suite's way:

```sh
# At the suite's root: register every submodule with xpm link
# (machine-wide; one suite is active on a machine at a time)
xpm run xpm-link-submodules

# In rtos/tests: link them into the per-configuration xpacks folders
xpm run link-dependencies-all -C tests
# or, for one configuration
xpm run link-dependencies --config synthetic-posix-cmake-sys-debug -C tests
```

`xpm run check-links -C tests` (also run first by every `setup` and `build`)
fails when a link points into another checkout. A change to a port is
committed inside its submodule (on its `smp` branch), then the new pointer in
the suite.

## Formatting

```sh
xpm run clang-format    # src, include, tests/sources|includes|platforms
xpm run cmake-format    # all CMakeLists.txt and *.cmake files
```

The clang-format style is in `config/.clang-format` (GNU-like style:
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
- Guard new optional features with `OS_INCLUDE_*`/`OS_USE_*` macros and
  give them sensible defaults in the headers.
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
  `README.md`, `README-MAINTAINER.md` and `CHANGELOG.md`, run all tests,
  then `npm version X.Y.Z` (the `postversion` script pushes branches and
  tags). Details in [README-MAINTAINER.md](README-MAINTAINER.md).
- The npm package only ships the files allowed by `.npmignore`; check
  with `npm pack` before publishing.
