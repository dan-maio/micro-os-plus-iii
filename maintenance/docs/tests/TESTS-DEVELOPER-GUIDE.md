# µOS++ IIIe test framework — developer guide

How to **configure**, **run** and **write** tests in the xPack/xpm test
framework of `micro-os-plus-iii` (the SMP fork, aligned with upstream in
2026-11).

The framework is upstream's: every command is an `xpm run <action>` in the
kernel's `tests/` folder, CMake builds, CTest runs. Every test lives in that
folder. The portable ones are in `tests/sources/`, the board facts, board
code and board-only tests in `tests/platforms/<platform>/`. The AArch and
Cortex-M ports carry no test projects (`posix-arch` keeps upstream's two
`trace-*` programs), and the device packages carry no tests. How to run the
tests is in [`RUNNING-TESTS.md`](RUNNING-TESTS.md); what each test does is in
[`TESTS-CATALOG.md`](TESTS-CATALOG.md); every test with its folders, boot code
and probe is in [`TEST-List.md`](TEST-List.md).

Every statement in this guide was checked against the files it names. When
another document disagrees, the files win.

---

## Contents

1. [Vocabulary](#1-vocabulary)
2. [The workspace](#2-the-workspace)
3. [Architecture in one picture](#3-architecture-in-one-picture)
4. [Layer 1 — `tests/package.json`](#4-layer-1--testspackagejson)
5. [Layer 2 — the CMake tree and the platforms](#5-layer-2--the-cmake-tree-and-the-platforms)
6. [Layer 3 — the board tests' builder](#6-layer-3--the-board-tests-builder)
7. [Layer 4 — CTest: names, labels, verdicts, runs](#7-layer-4--ctest-names-labels-verdicts-runs)
8. [Writing a new test](#8-writing-a-new-test)
9. [Adding a configuration or a platform](#9-adding-a-configuration-or-a-platform)
10. [Checklist before you commit](#10-checklist-before-you-commit)
11. [Troubleshooting](#11-troubleshooting)
12. [Reference tables](#12-reference-tables)

---

## 1. Vocabulary

| term | meaning |
|---|---|
| **configuration** | one entry of `xpack.buildConfigurations` in `tests/package.json`, e.g. `cortexm-pico2-cmake-gcc-debug`; it owns the build folder `tests/build/<configuration>/` |
| **platform** | the value of `PLATFORM_NAME`, e.g. `cortexm-pico2`: one folder under `tests/platforms/`, shared by the debug and release configurations |
| **port** | an architecture package: `micro-os-plus-iii-{aarch32,aarch64,cortexm,riscv,posix-arch}` |
| **device package** | the chips' drivers: `micro-os-plus-iii-devices-{bcm283x,rk3506,rp2xxx,stm32f4,storage}` |
| **suite** | upstream's portable test library in `tests/sources/<suite>/` (`mutex-stress`, `rtos-apis`, `cmsis-os-validator`): `test::<suite>`, its own `os_main()` |
| **portable test** | a test in `tests/sources/<test>/` with `os_main()` only (`smp_test0`, `smp-mat-test`, `sd_test`, …): the platform starts it up and ends it |
| **board test** | a test only one board runs: `tests/platforms/<platform>/tests/<test>/`, with its own start-up when it needs one |
| **variant** | how an image runs: `-qemu` (emulator), `-host` (a native program), `-hwd` (the board, through OpenOCD) |

---

## 2. The workspace

The kernel, the five ports and the five device packages are separate git
repositories and xPacks in one folder, side by side or grouped by
architecture (both layouts are shown in [`RUNNING-TESTS.md`](RUNNING-TESTS.md)
§1).

The tests reach the packages the xPack way, not by relative paths in the
CMake files: `xpm run link-dependencies --config <configuration>` links the packages a
configuration needs into `tests/build/<configuration>/xpacks/@micro-os-plus/`.
The links are made by `xpm link <package> --config <configuration>`, through
the machine-wide registrations that `xpm run xpm-link-submodules` makes at the
suite's root, as in the upstream suite; one suite is active on a machine at a
time, and `tests/scripts/check-links.sh`, run first by every `setup` and
`build`, stops when a link points into another checkout. A platform names the packages
in its `cmake/dependencies-folders.cmake`; when one is not linked the configure
stops with "`<package>` is not linked into this build folder".

| family mixin | links |
|---|---|
| `synthetic-posix-actions` | `posix-arch`, `devices-storage`, `libucontext` |
| `aarch32-actions` | `aarch32`, `devices-storage`, `devices-bcm283x`, `devices-rk3506` |
| `aarch64-actions` | `aarch64`, `devices-storage`, `devices-bcm283x` |
| `cortexm-actions` | `cortexm`, `arm-cmsis-core`, `devices-rp2xxx`, `devices-stm32f4` |
| `riscv-actions` | `riscv` |

Everything else — CMake, Ninja, the host GCC/clang versions,
`arm-none-eabi-gcc`, `aarch64-none-elf-gcc`, `riscv-none-elf-gcc`,
`qemu-arm`, `qemu-riscv`, `openocd` — is pinned per configuration and installed
by xpm. The QEMU and OpenOCD tests use the configuration's
`build/<configuration>/xpacks/.bin` copy, which xpm puts first on `PATH` during
configure; if the configuration has none, the one on `PATH` is used. The RISC-V
Pico 2 boards and the CH32V307 need their vendors' OpenOCD forks, outside xpm
([`RUNNING-TESTS.md`](RUNNING-TESTS.md) §7.4).

The install commands are in [`RUNNING-TESTS.md`](RUNNING-TESTS.md) §2.

---

## 3. Architecture in one picture

```text
 xpm run build --config aarch64-rpi4b-cmake-gcc-debug
   │
   │ LAYER 1  tests/package.json
   │          configuration -> toolchain, build type, PLATFORM_NAME
   ▼
 cmake -S tests -B build/<C> -G Ninja -D PLATFORM_NAME=aarch64-rpi4b ...
   │
   │ LAYER 2  tests/CMakeLists.txt -> cmake/tests-main.cmake
   │          -> platforms/<platform>/cmake/*.cmake (definitions, the linked
   │             packages, the board facts, micro-os-plus::platform)
   │          -> platforms/<platform>/CMakeLists.txt
   ▼
 add_subdirectory (board-tests)        the board tests' builder
   │
   │ LAYER 3  board-tests/CMakeLists.txt + platforms/<P>/tests/tests.cmake
   │          one image per test and variant: <test>-qemu, -hwd, -host
   ▼
 ctest -R '^aarch64-rpi4b-smp_test0-qemu$'
   │
   │ LAYER 4  the platform registers each image (cmake/uos-tests-run.cmake):
   │          QEMU, the host program, or OpenOCD, started by CTest itself
   ▼
 PASS / FAIL / SKIP (the RESULT line) or TIMEOUT
```

Two rules hold it together: **only `package.json` passes `PLATFORM_NAME`,
the build type and the toolchain file**; and **only the platform folder
creates CTest cases**. There is no shell script anywhere in the chain.

---

## 4. Layer 1 — `tests/package.json`

### 4.1 Properties and mixins

Properties are Liquid templates xpm expands before an action runs; the
global ones build every CMake command (`commandCMakePrepareWithToolchain`,
`commandCMakeBuild`, `commandCMakePerformTests`). A configuration supplies
`buildType`, `platformName`, `toolchainFileName` and (for short Windows
paths) `shortConfigurationName`.

A configuration with `"hidden": true` is a mixin, inherited by the others:

| mixin | provides |
|---|---|
| `cmake-actions` | `setup`, `build`, `test`, `clean` |
| `synthetic-posix-actions`, `cortexm-actions`, `aarch32-actions`, `aarch64-actions`, `riscv-actions` | `install` and `link-dependencies` (the port and device packages that family links, §2) |
| `gccNN-dependencies`, `clangNN-dependencies`, `gcc-latest-dependencies`, `clang-latest-dependencies`, `arm-none-eabi-gcc-dependencies`, `aarch32-dependencies`, `aarch32-luckfox-lyra-dependencies`, `aarch64-dependencies`, `riscv-dependencies` | the pinned compilers (and, for RISC-V, `qemu-riscv` and `openocd`) |
| `native-dependencies` | `libucontext` |
| `arm-cmsis-core-dependencies` | `@xpack-3rd-party/arm-cmsis-core` 5.4.0-8 (target `xpack-3rd-party::arm-cmsis-core-cortexm`) |
| `cortexm-dependencies` | nothing today (an empty mixin) |
| `qemu-arm-dependencies`, `openocd-dependencies` | emulator and probe tools |
| `clang-gcc14-properties` | clang 16–18 against the xPack GCC 14 libstdc++ |
| `short-win-paths-properties` | `build/<shortConfigurationName>` on Windows |

### 4.2 A configuration

Name pattern: **`<platform>-cmake-<toolchain>-<debug|release>`**.

```json
"aarch64-rpi4b-cmake-gcc-debug": {
  "inherit": ["aarch64-actions", "cmake-actions", "aarch64-dependencies",
              "short-win-paths-properties"],
  "properties": {
    "buildType": "Debug",
    "platformName": "aarch64-rpi4b",
    "toolchainFileName": "aarch64-none-elf-gcc.cmake",
    "shortConfigurationName": "a64p4d"
  },
  "actions": {
    "test": "cd {{ properties.buildFolderRelativePath }} && ctest -V -LE \"hwd\""
  }
}
```

The release configuration inherits the debug one and changes only
`buildType` (`MinSizeRel` on the boards, `Release` on native); it has its
own build folder, so it needs its own `install` and `link-dependencies`. A local
action replaces an inherited one of the same name: that is how `test`
excludes the hardware tests on the configurations that have them.

### 4.3 The actions

| kind | actions |
|---|---|
| per configuration | `install`, `link-dependencies`, `setup`, `build`, `test`, `clean`, `clear`; `test-hwd` on the board configurations |
| per pair (no `--config`) | `install-`, `link-dependencies-`, `build-`, `test-`, `clean-`, `clear-<platform>-cmake-<toolchain>`: one matrix action each, over `properties.configs-pairs` |
| groups (no `--config`) | `install`, `link-dependencies`, `test`, `clean`, `clear`, each alone (the default group) and with `-selected`, `-ci`, `-latest`, `-all`; `install-boards`, `link-dependencies-boards`, `build-boards`, `clean-boards`, `clear-boards` |
| checks | `check-groups` (every name a group uses is defined), `check-links` (§2) |
| per family (no `--config`) | `test-qemu-cortex-cmake-all`, `test-synthetic-posix-cmake-all`: upstream's names and matrix form |
| housekeeping | `deep-clean` |

The groups are the suite's: lists of pairs in `properties` (`configs-selected`,
`configs-ci`, `configs-emulated`, `configs-boards`, `native-gcc-versions`,
`native-clang-versions`, and their `-non-darwin` variants), expanded by the
`compute-<group>-configs` and `actions-*-for-configs` templates. To add a
platform, add its pair to `configs-emulated` or `configs-boards`; the per-pair
actions and the groups follow, and `xpm run check-groups` must report 0
undefined names.

There are no per-test actions: one test is one CTest case, selected with
`ctest -R` in the build folder (§7). A group action stops at the first
failing configuration; an array action takes no extra arguments.

---

## 5. Layer 2 — the CMake tree and the platforms

```text
tests/
├── CMakeLists.txt              the suite's: project, C++20, enable_testing()
├── cmake/                      the suite's common files (§5.0) and the SMP's uos-*
│   ├── tests-main.cmake        the platform, the kernel, the suites, the
│   │                           platform's artefacts (§5.0)
│   ├── project-definitions.cmake the XPACK_ENABLE_*_TEST switches and the suites
│   ├── project-functions.cmake, common-functions.cmake, micro-os-plus-build-helper.cmake
│   ├── common-options-library.cmake micro-os-plus::common-options
│   ├── toolchains/             the CMake toolchain files (gcc, clang, arm, aarch64, riscv)
│   ├── uos-project.cmake       uos_add_app () and UOS_<PACKAGE>_DIR/_ROOT of the
│   │                           linked packages (from dependencies-folders.cmake)
│   ├── uos-platform-export.cmake the board facts, from the platform to artefacts.cmake
│   ├── uos-aarch-board.cmake   micro-os-plus::board of an AArch platform
│   ├── uos-cortexm-board.cmake micro-os-plus::board of a Cortex-M platform
│   ├── uos-riscv-board.cmake   micro-os-plus::board of a RISC-V platform
│   ├── uos-tests-run.cmake     how CTest runs a test: QEMU, host, OpenOCD (§7)
│   ├── uos-hwd.tcl             the AArch hardware run, in OpenOCD (§7.4)
│   ├── uos-hwd-reset.cmake     the reset that drops the debug link (§7.4)
│   ├── uos-hwd-retry.cmake     re-runs an OpenOCD session whose attach failed
│   ├── uos-hwd-host.py         starts a test's PC side beside the board run (§7.4)
│   └── uos-elf-facts.cmake     the facts of one image (symbols, segments), as Tcl
│                               for the board's hardware session
├── board-tests/                the board tests' builder (§6) and what every
│                               board shares (the start-up end, the SD mount)
├── sources/<test>/             suites and portable tests
├── scripts/                    the suite's helper scripts (get-libraries-paths.mjs, ...)
├── platforms/<platform>/       one folder per PLATFORM_NAME
├── device-qemu-cortexm/         the generic QEMU Cortex-M device (upstream platforms)
├── third_party/lwip/           lwIP 2.2.1, for the network tests
└── package.json                Layer 1
```

### 5.0 How the tree is put together

The common files are the suite's (micro-os-plus-iii-suite, `rtos/tests` at
efefcc37), byte for byte. `tests-main.cmake` runs, for the selected
`PLATFORM_NAME`:

1. the platform's `cmake/definitions.cmake` and `dependencies-folders.cmake`;
   the latter ends with `include (cmake/uos-project.cmake)`, which sets
   `UOS_<PACKAGE>_DIR`/`_ROOT` for every linked package and stops with a clear
   message when one is not linked;
2. the platform folder (`add_subdirectory`), whose `CMakeLists.txt` builds
   `micro-os-plus::platform` and ends with `uos-platform-export.cmake`, which
   copies the board facts to the top scope;
3. the kernel and the linked packages, then the enabled suites
   (`XPACK_ENABLE_*_TEST` in `project-definitions.cmake`);
4. the platform's `architecture-alias.cmake` and `dependencies-libraries.cmake`;
5. the platform's `artefacts.cmake`, at the top level: the tests' executables
   and their CTest cases. The board tests keep their build folder
   (`platform-bin/port-tests/test`).

The tests' `TRACE` (Debug) and `OS_USE_OS_APP_CONFIG_H` definitions, which the
suite's `common-options-library.cmake` does not set, come from each platform:
the board platforms in their board facts (`board.cmake`), the board-tests
builder and their own test definitions; the upstream-style
platforms (`qemu-cortex-m*`, `2xcortex-m33`, `pico2-1cpu`, `nucleo-*`,
`raspberrypi-pico`) on their platform library.

### 5.1 A platform folder

```text
tests/platforms/<platform>/
├── CMakeLists.txt                the platform library (platform-library.cmake)
├── cmake/
│   ├── definitions.cmake         xpack_platform_compile_definition, BOARD
│   ├── dependencies-folders.cmake the linked packages it needs
│   ├── architecture-alias.cmake  micro-os-plus::architecture, the port it links
│   ├── dependencies-libraries.cmake the libraries every test links
│   ├── artefacts.cmake           the tests this platform builds and registers
│   ├── board.cmake               the board facts (flags, CPU count, linker
│   │                             scripts, defines, the SD driver set)
│   └── platform-library.cmake    micro-os-plus::platform and micro-os-plus::board
├── include/, src/                the board's code (console, SMP boot, MMU,
│                                 platform.h, the suites' support files)
├── device/linker-scripts/        the hardware and QEMU linker scripts
├── openocd*.cfg                  the probe and the target
└── tests/                        the board-only tests (§6)
    ├── tests.cmake               the per-test knobs
    ├── include/, src/            what the board's tests share
    └── <test>/                   one folder per test
```

Some boards add their own folders: `net/` (Pi 4 B Ethernet), `wifi/` (Zero
2 W), `usb/`, `qemu/`, `glue/` (Pico 2). The Pi 3 B platforms reuse the Zero
2 W's board code (same SoC). Some RISC-V boards add their own run helpers in
`cmake/`: `xfel-run.cmake` (MangoPi, the `xfel` session), `program.cmake`
(CH32V307, the flash-and-verify fixture), `arch-switch.cmake` (WeAct RP2350B,
the switch to the RISC-V cores), `rpi-openocd.cmake` (the Pico 2 boards, which
OpenOCD to use).

`dependencies-folders.cmake` is per platform: a suite or package it does not
list does not exist on that platform, and the configure fails.

### 5.2 The two shapes of a platform `CMakeLists.txt`

**(a) The board platforms** (`aarch32-*`, `aarch64-*`, `cortexm-*`,
`synthetic-posix`) say what to build and hand it to the builder, then register every
image it built:

```cmake
include ("cmake/platform-library.cmake")
include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

set (UOS_TESTS_PORT aarch64)
set (UOS_TESTS_SOURCES  smp_test0 ... sd_test clock-test)   # from tests/sources/
set (UOS_TESTS_PORTABLE smp_test0 ... sd_test clock-test)   # os_main() only
set (UOS_TESTS_STORAGE  sd_test smp-mat-sdcard-test ...)    # get /sd/ mounted
set (UOS_TESTS_SUITES   mutex-stress rtos-apis cmsis-os-validator)
set (UOS_TESTS_BOARD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests")
add_subdirectory ("${CMAKE_SOURCE_DIR}/board-tests" "port-tests/test")

foreach (_app IN LISTS UOS_TESTS_APPS)       # handed back by the builder
  uos_tests_add_qemu (NAME "${PLATFORM_NAME}-${_app}-qemu" APP "${_app}"
                      IMAGE ".../${_app}-qemu.bin" QEMU "${_qemu}"
                      MACHINE -M raspi4b -smp 4)
  uos_tests_add_hwd  (NAME "${PLATFORM_NAME}-${_app}-hwd" APP "${_app}"
                      ELF "$<TARGET_FILE:${_app}-hwd>" CFG ... ENTRY ...)
endforeach ()
```

Adding a board test therefore needs no edit here: a new folder in
`tests/` and a re-`setup` are enough.

| platform family | `-qemu` | `-host` | `-hwd` |
|---|---|---|---|
| `aarch32-rpi*`, `aarch64-rpi*` | `raspi3b` / `raspi4b`, `-smp 4` (AArch32 through a boot shim) | — | `uos_tests_add_hwd` (§7.4) |
| `aarch32-luckfox-lyra` | — (hardware only) | — | `uos_tests_add_hwd` |
| `cortexm-pico`, `cortexm-pico2`, `-pico2-rp2350b-psram` | the tests the board can run emulated, on a generic Cortex-M | — | `uos_tests_add_openocd` |
| `cortexm-pico2-pizero`, `-nucleof411`, `-weactf411`, `-weactf412` | — | — | `uos_tests_add_openocd` |
| `synthetic-posix` | — | `uos_tests_add_host` | — |
| `riscv-milkv-duo` | — | — | `uos_tests_add_hwd` (OpenOCD, retried attach) |
| `riscv-pico2`, `-pico2-rp2350b-psram`, `-visionfive2-lite`, `-ch32v307-evt` | — | — | `uos_tests_add_openocd` (vendor OpenOCD forks for the Pico 2 boards and the CH32V307) |
| `riscv-mangopi-mq-pro` | — | — | its own `add_test`, through `cmake/xfel-run.cmake` |
| `qemu-riscv64`, `qemu-riscv32` | QEMU `virt`, its own `add_test` (the RISC-V board tests of `riscv-milkv-duo/tests/` and the suites) | — | — |

**(b) The upstream platforms** (`qemu-cortex-m*`, `pico2-1cpu`,
`2xcortex-m33`, `nucleo-*`, `raspberrypi-pico`) build upstream's suites
themselves, as upstream does:

```cmake
add_executable (rtos-apis-test)
target_link_libraries (rtos-apis-test PRIVATE micro-os-plus::common-options
  test::rtos-apis micro-os-plus::iii micro-os-plus::platform xpack-3rd-party::chan-fatfs)
add_test (NAME "${PLATFORM_NAME}-rtos-apis-test" COMMAND "${_qemu}" ... )
```

---

## 6. Layer 3 — the board tests' builder

`tests/board-tests/CMakeLists.txt` is one builder for every port (it was
each port's own `test/CMakeLists.txt`). It reads what the platform set
(§5.2a) and the board facts, and builds:

- **the board tests** — every folder of `UOS_TESTS_BOARD_DIR` holding a
  `*.cpp` (the folder name is the test name), each with the board's shared
  `tests/src/*.cpp`;
- **the portable tests** (`UOS_TESTS_SOURCES`) — one copy in
  `tests/sources/<test>/` for every board. Those in `UOS_TESTS_PORTABLE` get
  the platform's start-up (`src/platform-support.cpp`: board bring-up, the
  secondary cores, then `os_main()`) and the common end
  (`board-tests/portable-test-end.cpp`, or `board-tests/cortexm/test-end.cpp`
  on Cortex-M): it prints `RESULT: PASS|FAIL` from `os_main()`'s return
  value and ends the run. Under SMP, `portable-test-end.cpp` first moves the
  main thread to CPU 0: it may have woken on another CPU, whose semihosting
  the debugger may not serve;
- **the suites** (`UOS_TESTS_SUITES`) — from their `test::<suite>`
  libraries, on the platform's start-up, with what upstream's platforms link
  them with (`rtos-apis`: Chan FatFs; `cmsis-os-validator`: the Arm
  validator) and the platform's `src/<suite>-support.cpp` when there is one;
- **the storage** of the tests in `UOS_TESTS_STORAGE` — the board's SD card
  as the posix-io block device `/dev/sd`, Chan FatFs, mounted at `/sd/`
  before `os_main()` (`board-tests/portable-test-storage.cpp`; a board test
  calls `uos_test_storage_start()` from `uos-test-storage.h` itself).

Each test becomes one image per variant: `-qemu` and `-hwd` when the board
has a QEMU linker script, `-hwd` only when it has not, `-host` on the POSIX
port. The builder hands the names back in `UOS_TESTS_APPS`.

### 6.1 `tests.cmake` — the per-test knobs

`tests/platforms/<P>/tests/tests.cmake` changes what the defaults do, per
test. Each knob is a function `(<test> <out-variable>)`:

| knob | for |
|---|---|
| `board_test_defines` | per-test `-D` (e.g. `usb_test`'s LED pattern) |
| `board_test_sources`, `board_test_includes` | extra sources and include folders |
| `board_test_libs` | extra libraries (a driver set, `aarch64-rpi4b-eth`, `micro-os-plus::devices-usb`) |
| `board_test_linker`, `board_test_options` | a test's own linker script or options |
| `board_test_ncpu` | a CPU count other than the board's |
| `board_test_sd_posix` | the card's driver set of a storage test (`OWN`: the test brings its own) |
| `board_test_qemu_libs`, `_sources`, `_includes` | what replaces the board in the emulated image (the RP2xxx boards) |

and the lists `BOARD_TEST_SELF_CONTAINED` (brings its own start-up),
`BOARD_TEST_NO_KERNEL` (no scheduler), `BOARD_TEST_HWD_ONLY` (no QEMU
image), plus additions to `UOS_TESTS_STORAGE`.

### 6.2 Cache options

| variable | meaning |
|---|---|
| `UOS_DEBUG_BOOT` | compile the `-hwd` images with the early-boot markers (each one a semihosting trap) |
| `SEMI_PRINTS` | AArch64: mirror every console line to semihosting in the `-hwd` images (keep 0 for the USB tests) |
| `LED_PIN` | the GPIO used as the user LED (per board) |
| `WIFI_TEST_SSID`, `WIFI_TEST_PASS` | the Wi-Fi tests' network; kept in the build folder's `CMakeCache.txt`, never committed |

---

## 7. Layer 4 — CTest: names, labels, verdicts, runs

### 7.1 Names and labels

| platform shape | CTest name | label |
|---|---|---|
| board platforms | `<platform>-<test>-qemu` / `-hwd` / `-host` | `qemu` / `hwd` / `host` |
| board platforms, by-hand case | `<platform>-<test>-hwd` | `hwd-manual` (excluded from `-L hwd`) |
| upstream platforms | `<platform>-<suite>-test` | `qemu` |
| the debug-link reset before a hardware test | `<platform>-<test>-hwd-reset` | `hwd-reset` |
| a per-run SD image (QEMU, host) | `<name>-sd-make`, `<name>-sd-remove` | as the test |

`ctest -R` is a regular-expression **substring** match: anchor the full name
(`-R '^cortexm-pico2-smp-test1-qemu$'`). The configuration's `test` action
excludes the hardware label (`ctest -LE hwd`).

The PSRAM `smp-test-nested-clock_200` and `_250` cases are labelled
`hwd-manual`: they need the potentiometer and `y` on the UART, and their
clock reboot clears the debug/semihosting state, so CTest cannot read their
verdict. Run them explicitly with `ctest -R` and read `RESULT` on the UART.

### 7.2 The verdict

Every test prints one line: `RESULT: PASS`, `RESULT: FAIL` or
`RESULT: SKIP` (e.g. `usb_test` under QEMU, which has no USB device mode).
CTest's `PASS/FAIL/SKIP_REGULAR_EXPRESSION` read it
(`UOS_TESTS_RESULT_PROPERTIES`); with a pass expression set, the exit code
does not decide. Each test has a time limit (`uos_tests_timeout()`: 300 s
unless listed — `smp_test0/1/3/4` 150, `smp-mat-test` 900,
`smp-num/pipeline/pro-cons` 1000, `smp-mat-sdcard-test` 2000, `sd_test` 450,
`usb_test` 200; the hardware tests set their own).

A test must also **end the run** after its line, or it ends in a timeout:

- portable tests and suites return from `os_main()`; the common end prints
  the line and ends;
- Cortex-M board tests call `hw_result::ok()` / `fail()`
  (`board-tests/cortexm/hw_result.hpp`): the line through semihosting, then
  `_Exit()`, a semihosting `SYS_EXIT`;
- AArch board tests print the line through their console and semihosting and
  end through semihosting the same way.

On QEMU and on a board, the semihosting exit ends QEMU or OpenOCD.

### 7.3 QEMU and host runs

`uos_tests_add_qemu` runs QEMU with semihosting and the image
(`-kernel`; on AArch32 Pis, a shim that drops `raspi3b`'s AArch64 cores to
AArch32 and a `-device loader` for the image). `uos_tests_add_host` runs the
native program. A test that uses the SD card gets a fresh 4 GiB card image
(MBR + FAT32, `board-tests/sd-image.py`; `sd_test`'s with a seed file) from a
CTest fixture, deleted after the run.

### 7.4 Hardware runs

CTest runs OpenOCD directly with the board's configuration. No GDB, no
script; the test's semihosting `SYS_EXIT` ends OpenOCD.

- **AArch boards** (`uos_tests_add_hwd`): `cmake/uos-hwd.tcl` halts the
  cores, enables semihosting, runs the board's hooks, an optional pre-load,
  loads the image and resumes in the board's mode (`entry`, `cpsr`,
  `pc-first`, `cpsr-first`, `pc`). These boards have no reset line: before
  each test, `cmake/uos-hwd-reset.cmake` resets them in its own OpenOCD
  session (the Pi's PM watchdog, the RK3506 global reset), waits for them to
  boot, and runs as a CTest fixture (`<test>-hwd-reset`); if it cannot reach
  the board, the test is not run. On the AArch64 boards (`pc-first`),
  `uos-hwd.tcl` also resumes a core that OpenOCD left halted
  after a semihosting call it had served.
- **Cortex-M boards** (`uos_tests_add_openocd`): the board's commands, from
  its `CMakeLists.txt`: program the flash, reset, enable semihosting, run;
  the `-ram` tests load into SRAM and start core 0 from the image's vector
  table.
- **RISC-V boards**: the Milk-V Duo through `uos_tests_add_hwd` with a retried
  attach (`cmake/uos-hwd-retry.cmake`: its Sipeed probe reads a garbage scan
  chain on every other first attach); the Pico 2 boards, the VisionFive 2 and
  the CH32V307 through `uos_tests_add_openocd`, with per-board fixtures (the
  RP2350B's switch to the RISC-V cores, the CH32V307's flash program and
  read-back); the MangoPi through `xfel` (no debugger: the image goes to DDR
  over USB FEL and the verdict comes back through the RTC). A test whose board
  is a USB device or a LAN peer gets its PC side from `cmake/uos-hwd-host.py`,
  started by the run itself once the device has enumerated anew.

The environment: `PROBE` (Zero 2 W / Pi 3 B probe: `jlink`, `olimex`,
`cmsis-dap`), `UOS_HW_ADAPTER_SERIAL` (which CMSIS-DAP), `UOS_HW_ADAPTER_KHZ`
(the clock). The board's UART is never opened by a test run: it is yours, in
your own terminal. Hardware tests run one at a time (`RUN_SERIAL`); two
boards on different probes can run side by side from two build folders
(OpenOCD's Tcl and telnet ports are off), except the Lyra, whose WCH-Link
loses its link beside another CMSIS-DAP probe.

The OpenOCD route has been proven on the boards and is the only hardware
route; the former `<test>-hwsh` twins and the boards' `hw.sh` scripts have
been removed.

---

## 8. Writing a new test

### 8.1 Which kind?

| the test… | it is a… | lives in |
|---|---|---|
| checks kernel behaviour on every architecture, `os_main()` only | **portable test** | `tests/sources/<test>/main.cpp` |
| is one of upstream's suites, or a new one in their shape | **suite** | `tests/sources/<suite>/` (an INTERFACE library `test::<suite>`) |
| needs one board, a driver, an SMP boot detail | **board test** | `tests/platforms/<P>/tests/<test>/` |

### 8.2 A portable test

1. Create `tests/sources/<test>/main.cpp` with `int os_main (int, char*[])`,
   returning 0 for a pass; use the µOS++ interfaces only (start from
   `smp_test0/`). No `main()`, no board headers.
2. Add it to `UOS_TESTS_SOURCES` and `UOS_TESTS_PORTABLE` of every platform
   that should run it (and to `UOS_TESTS_STORAGE` if it needs `/sd/`).
3. If it needs more than 300 s, add it to `uos_tests_timeout()`.
4. `setup`, `build`, run it with `ctest -R` (§7.1).

### 8.3 A board test

1. Create `tests/platforms/<P>/tests/<test>/main.cpp`, starting from the
   closest sibling; the folder name is the test name.
2. End with a verdict that stops the run (§7.2): on Cortex-M,

   ```cpp
   #include <hw_result.hpp>
   // ...
   if (ok)
     hw_result::ok ();      // RESULT: PASS through semihosting, then SYS_EXIT
   else
     hw_result::fail ();
   ```

3. If it needs anything special, say so in `tests/tests.cmake` (§6.1). Most
   tests need nothing.
4. Re-`setup` (the folder glob runs at configure time) and check:
   `ctest -N | grep <test>`.
5. Build, run `-qemu` if the board has one, then `-hwd` on the board.

### 8.4 A suite

Copy `tests/sources/mutex-stress/` (its `CMakeLists.txt` defines
`test-<name>-interface` and the alias `test::<name>`, its
`include/cmsis-plus/os-app-config.h` the RTOS configuration, `src/main.cpp`
the `os_main()`). Then add the folder to each platform's
`cmake/dependencies-folders.cmake`, and the name to `UOS_TESTS_SUITES` (board
platforms) or an `add_executable` + `add_test` (upstream platforms).

---

## 9. Adding a configuration or a platform

### 9.1 A new toolchain or build type

1. Copy the nearest debug + release pair in `xpack.buildConfigurations`,
   named `<platform>-cmake-<toolchain>-<debug|release>`.
2. Change the dependency mixin, `toolchainFileName` and a unique
   `shortConfigurationName`; keep the sibling's `test` action.
3. Add it to the relevant group action.
4. `xpm run install --config <new>`, `link-dependencies`, `setup`, `build`, `test`.

### 9.2 A new board

1. Copy the nearest sibling folder under `tests/platforms/` and adapt
   `cmake/definitions.cmake`, `dependencies-folders.cmake` (the port and the
   device packages, linked by xpm), `board.cmake` (the facts),
   `platform-library.cmake`, `include/`, `src/`, the linker scripts and
   `openocd*.cfg`.
2. In `cmake/artefacts.cmake`: the lists of §5.2a, and the run — `uos_tests_add_qemu`
   for an emulated machine, `uos_tests_add_hwd` (AArch: entry, target name
   format, cores, resume mode, reset) or `uos_tests_add_openocd` (Cortex-M:
   the OpenOCD commands) for the board.
3. Add its configuration pair to `package.json` (§9.1), with
   `openocd-dependencies` for a board and `qemu-arm-dependencies` for QEMU,
   and its `link-dependencies`.
4. Re-run the emulated tests of the other platforms of the same port: a new
   board must not change their results.

The files with a "DO NOT EDIT … generated from build-helper" header
(`CMakeLists.txt`, `cmake/tests-main.cmake`, `common-*`, `project-*`,
`micro-os-plus-build-helper.cmake`, `toolchains/`, `scripts/`) are the
suite's, byte for byte; do not edit them. What the SMP adds goes in
`cmake/uos-*.cmake` and the platform's own files.

---

## 10. Checklist before you commit

- [ ] `setup` done after adding or removing a test folder; `ctest -N` shows
      the new case with the name you expect.
- [ ] `cmake --build build/<C> -- -k 0` builds every target, not only yours.
- [ ] The test passes alone and in the configuration's full `test` run.
- [ ] Debug **and** release.
- [ ] A port or builder change: the emulated tests of the port's other boards
      still pass.
- [ ] A hardware change: the `-hwd` case passes on the board.
- [ ] [`TESTS-CATALOG.md`](TESTS-CATALOG.md) updated for a new test or
      platform.
- [ ] No `WIFI_TEST_*` value in what you commit.

---

## 11. Troubleshooting

| symptom | cause and fix |
|---|---|
| "`<package>` is not linked into this build folder" | `xpm run link-dependencies --config <C>`; if `xpm link` finds no development link, run `xpm run xpm-link-submodules` at the suite's root |
| `check-links: … points to …` | another checkout is the active suite: `xpm run xpm-link-submodules` here, then `link-dependencies` |
| `found /usr/bin/cc`, or the toolchain guard complains | configured before `install`, or `build` before `setup`: `install`, then `setup` |
| `Missing …/build/<C>/xpacks/…` on a release configuration | release has its own build folder: `install` and `link-dependencies` it |
| a new board test is not in `ctest -N` | not re-prepared, or its folder has no `*.cpp` |
| CTest runs an old image after a failed build | delete the image (or `build` successfully) before running again |
| `undefined reference to test::<suite>` / target not found | the suite is not in the platform's `dependencies-folders.cmake` |
| `<test> is both a portable test … and a board test` | the same name in `tests/sources/` and the platform's `tests/`: rename one |
| two definitions of `main` / of the start-up | a test that brings its own start-up is not in `BOARD_TEST_SELF_CONTAINED` |
| a QEMU test times out with no fault | host contention (parallel emulators): re-run it alone |
| a hardware test is "Not Run" with a failed `-hwd-reset` | the reset session did not reach the board: power, probe, wiring, `PROBE` |
| a hardware test never ends | it prints `RESULT` but does not end through semihosting (§7.2) |
| a USB gadget test does not enumerate | `SEMI_PRINTS` must be 0; the cable in the board's data/OTG port |

---

## 12. Reference tables

### 12.1 Files

| file | edit when |
|---|---|
| `tests/package.json` | a new configuration, toolchain or group |
| `tests/cmake/tests-main.cmake` | practically never |
| `tests/cmake/uos-tests-run.cmake` | a new way to run, a timeout |
| `tests/cmake/uos-hwd.tcl`, `uos-hwd-reset.cmake` | the AArch hardware run itself |
| `tests/board-tests/CMakeLists.txt` | the builder (affects every board) |
| `tests/platforms/<P>/cmake/*.cmake` | the board facts, the linked packages |
| `tests/platforms/<P>/CMakeLists.txt` | the tests a platform runs and how |
| `tests/platforms/<P>/tests/tests.cmake` | per-test knobs |
| `tests/platforms/<P>/tests/<test>/` | a board test |
| `tests/sources/<test>/` | a portable test or a suite |

### 12.2 Related documents

- [`RUNNING-TESTS.md`](RUNNING-TESTS.md) — every command, the probes and boards.
- [`TESTS-CATALOG.md`](TESTS-CATALOG.md) — every platform and test.
- [`TEST-List.md`](TEST-List.md) — every test with its folders, boot code,
  libraries, probe and command.
- [`../history/test-framework.md`](../history/test-framework.md),
  [`../history/TESTS-XPACK-SYSTEM.md`](../history/TESTS-XPACK-SYSTEM.md) —
  earlier descriptions of upstream's framework, kept as records.
- [`../posix-arch-port.md`](../posix-arch-port.md),
  [`../cortexm-port.md`](../cortexm-port.md),
  [`../building-aarch32-aarch64.md`](../building-aarch32-aarch64.md) — the
  ports.
- [`../history/`](../history/) — the layout and scripts before the
  alignment.
