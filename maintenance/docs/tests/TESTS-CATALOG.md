# The µOS++ test catalogue

Every test the framework registers, per architecture, platform and board:
what each test does, whether it runs the SMP scheduler or a single core, how
it is run (QEMU, host or the real board) and, for the board runs, which debug
probe. How the framework works: [`TESTS-DEVELOPER-GUIDE.md`](TESTS-DEVELOPER-GUIDE.md);
the commands: [`RUNNING-TESTS.md`](RUNNING-TESTS.md); every test with its
folders, boot code, libraries and probe, as a matrix: [`TEST-List.md`](TEST-List.md).

The sources of truth are the files, not other documents. All of them are in
the kernel's `tests/`:

| What                                                      | Where                                                                                                                                           |
| --------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------- |
| which tests a platform runs                               | `platforms/<platform>/CMakeLists.txt` (the `UOS_TESTS_*` lists), plus every folder of `platforms/<platform>/tests/` (globbed at configure time) |
| the portable tests and suites                             | `sources/<test>/`                                                                                                                               |
| per-test knobs (core count, HWD_ONLY, sources, libraries) | `platforms/<platform>/tests/tests.cmake`                                                                                                        |
| board facts (CPU, core count, linker scripts, SD driver)  | `platforms/<platform>/cmake/board.cmake`                                                                                                        |
| the probe                                                 | `platforms/<platform>/openocd*.cfg`, and the OpenOCD run in the platform's `CMakeLists.txt`                                                     |
| how a test runs, its time limit                           | `cmake/uos-tests-run.cmake`                                                                                                                     |

## 1. Legend

**Variant** (the suffix of the CTest name):

| Suffix               | Runs on                        | Started by CTest as                                                                                        |
| -------------------- | ------------------------------ | ---------------------------------------------------------------------------------------------------------- |
| `-qemu`              | QEMU                           | `qemu-system-arm` / `qemu-system-aarch64` / `qemu-system-riscv32` / `qemu-system-riscv64` with semihosting |
| `-host`              | the Linux host (POSIX port)    | the native program                                                                                         |
| `-hwd`               | the real board                 | OpenOCD with the board's configuration (label `hwd`)                                                       |
| `-hwd` manual        | the real board, driven by hand | label `hwd-manual`; excluded from `-L hwd`                                                                 |
| `-test` (no variant) | the upstream platforms: QEMU   | the command in the platform's `CMakeLists.txt`                                                             |

The verdict is the test's `RESULT: PASS|FAIL|SKIP` line; the test then ends
the run through semihosting. `-hwd` cases are excluded from the
configuration's `test` action (`ctest -LE hwd`) and run one at a time,
with OpenOCD only (no GDB). Before each AArch hardware test CTest adds
`<test>-hwd-reset`, the board's reset in its own OpenOCD session. The former
`-hwsh` twins and `hw.sh` scripts have been removed.

**Scheduling** (the "Mode" column below):

| Mode                | Meaning                                                                         |
| ------------------- | ------------------------------------------------------------------------------- |
| **SMP n**           | kernel built with `OS_USE_SMP_SCHEDULER`, `OS_NCPU = n`, all n cores scheduling |
| **SMP n, 1 active** | SMP build, but the test keeps the secondaries parked                            |
| **SMP ×1**          | SMP scheduler code paths at `OS_NCPU = 1` (single-CPU board)                    |
| **single**          | the kernel's non-SMP branch (`OS_USE_SMP_SCHEDULER` undefined), one core        |
| **bare**            | no kernel at all: a bare-metal probe                                            |

## 2. Platforms at a glance

| Platform (configuration prefix)                                       | Port       | Board / machine                                                                                | CPU                                                                                    | Cores        | Cases                                       | Probe                                              |
| --------------------------------------------------------------------- | ---------- | ---------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------- | ------------ | ------------------------------------------- | -------------------------------------------------- |
| `aarch32-rpi-zero-2w`                                                 | aarch32    | Raspberry Pi Zero 2 W (BCM2837)                                                                | 4× Cortex-A53, AArch32                                                                 | 4            | 18 qemu, 18 hwd                             | `PROBE`: J-Link (default), Olimex, CMSIS-DAP       |
| `aarch32-rpi3b`                                                       | aarch32    | Raspberry Pi 3 B (BCM2837)                                                                     | 4× Cortex-A53, AArch32                                                                 | 4            | 16 qemu, 15 hwd                             | as the Zero 2 W                                    |
| `aarch32-luckfox-lyra`                                                | aarch32    | Luckfox Lyra B (RK3506)                                                                        | 3× Cortex-A7 (+ a Cortex-M0 not scheduled)                                             | 3            | 21 hwd                                      | WCH-Link, CMSIS-DAP                                |
| `aarch64-rpi-zero-2w`                                                 | aarch64    | Raspberry Pi Zero 2 W (BCM2837)                                                                | 4× Cortex-A53, ARMv8-A                                                                 | 4            | 18 qemu, 18 hwd                             | as the AArch32 Zero 2 W                            |
| `aarch64-rpi3b`                                                       | aarch64    | Raspberry Pi 3 B (BCM2837)                                                                     | 4× Cortex-A53, ARMv8-A                                                                 | 4            | 18 qemu, 17 hwd                             | as the Zero 2 W, plus Ethernet (§5.3)              |
| `aarch64-rpi4b`                                                       | aarch64    | Raspberry Pi 4 B (BCM2711)                                                                     | 4× Cortex-A72                                                                          | 4            | 22 qemu, 22 hwd                             | CMSIS-DAP                                          |
| `cortexm-pico2`                                                       | cortexm    | Raspberry Pi Pico 2 (RP2350)                                                                   | 2× Cortex-M33                                                                          | 2            | 6 qemu, 21 hwd                              | Raspberry Pi Debug Probe (CMSIS-DAP)               |
| `cortexm-pico2-pizero`                                                | cortexm    | Pi-Zero RP2350B, 16 MB flash                                                                   | 2× Cortex-M33                                                                          | 2            | 14 hwd                                      | XV-Link CMSIS-DAP                                  |
| `cortexm-pico2-rp2350b-psram`                                         | cortexm    | WeAct RP2350B, 16 MB flash + 8 MB PSRAM                                                        | 2× Cortex-M33                                                                          | 2            | 3 qemu, 15 hwd                              | CMSIS-DAP `c251:f001`                              |
| `cortexm-pico`                                                        | cortexm    | Raspberry Pi Pico (RP2040)                                                                     | 2× Cortex-M0+                                                                          | 2            | 6 qemu, 20 hwd                              | CMSIS-DAP `2e8a:000c`                              |
| `cortexm-nucleof411`                                                  | cortexm    | ST Nucleo-F411RE                                                                               | 1× Cortex-M4F                                                                          | 1            | 4 hwd                                       | on-board ST-Link v2.1                              |
| `cortexm-weactf411`                                                   | cortexm    | WeAct Studio F411CE                                                                            | 1× Cortex-M4F                                                                          | 1            | 5 hwd                                       | DAPLink CMSIS-DAP (or WCH-Link)                    |
| `cortexm-weactf412`                                                   | cortexm    | WeAct Studio F412RE                                                                            | 1× Cortex-M4F                                                                          | 1            | 5 hwd                                       | ST-Link                                            |
| `riscv-milkv-duo`                                                     | riscv      | Milk-V Duo 64 MB (Sophgo CV1800B)                                                              | 2× T-Head C906, RV64GC (µOS++ on the main one; the second started by `amp-c906l-test`) | 1            | 21 hwd                                      | Sipeed CMSIS-DAP `d6e7:3507`                       |
| `riscv-pico2`                                                         | riscv      | Raspberry Pi Pico 2 (RP2350)                                                                   | 2× Hazard3, RV32IMAC                                                                   | 2            | 21 hwd                                      | Raspberry Pi Debug Probe, the Raspberry Pi OpenOCD |
| `riscv-pico2-rp2350b-psram`                                           | riscv      | WeAct RP2350B, 16 MB flash + 8 MB PSRAM                                                        | 2× Hazard3, RV32IMAC                                                                   | 2            | 18 hwd, 3 hwd-manual                        | CMSIS-DAP `c251:f001`, the Raspberry Pi OpenOCD    |
| `riscv-visionfive2-lite`                                              | riscv      | StarFive VisionFive 2 Lite (JH-7110S)                                                          | 4× SiFive U74, RV64GC                                                                  | 4            | 26 hwd (24 without the Wi-Fi firmware file) | DAPLink or Pico probe                              |
| `riscv-mangopi-mq-pro`                                                | riscv      | MangoPi MQ-Pro (Allwinner D1)                                                                  | 1× T-Head C906, RV64GC                                                                 | 1            | 18 hwd (16 without the Wi-Fi firmware file) | none: `xfel` (USB FEL)                             |
| `riscv-ch32v307-evt`                                                  | riscv      | WCH CH32V307V-EVT                                                                              | 1× QingKe V4F, RV32IMAFC                                                               | 1            | 10 hwd                                      | WCH-LinkE, the WCH OpenOCD                         |
| `riscv-esp32c6-weact`                                                 | riscv      | WeAct Studio ESP32-C6-A (Espressif ESP32-C6; device package `micro-os-plus-iii-devices-esp32`) | 1× HP core, RV32IMAC                                                                   | 1            | 20 hwd                                      | the chip's USB Serial/JTAG, Espressif's OpenOCD    |
| `qemu-riscv64`                                                        | riscv      | QEMU `virt`                                                                                    | RV64GC                                                                                 | 1            | 17 QEMU                                     | —                                                  |
| `qemu-riscv32`                                                        | riscv      | QEMU `virt`                                                                                    | RV32IMAC, no FPU (the Hazard3 code)                                                    | 1            | 17 QEMU (`mmu-test` SKIP)                   | —                                                  |
| `synthetic-posix`                                                     | posix-arch | the Linux host                                                                                 | host threads as CPUs                                                                   | 4 (`-DNCPU`) | 16 host, plus 4 SD-image fixtures           | —                                                  |
| `2xcortex-m33`                                                        | cortexm    | QEMU `mps2-an521`                                                                              | 2× Cortex-M33                                                                          | 2            | 4 QEMU                                      | —                                                  |
| `pico2-1cpu`                                                          | cortexm    | QEMU `mps2-an505`                                                                              | 1× Cortex-M33                                                                          | 1            | 4 QEMU                                      | —                                                  |
| `qemu-cortex-m0`                                                      | cortexm    | QEMU `mps2-an385`                                                                              | Cortex-M3 (the platform passes `--cpu cortex-m3`, not an M0)                           | 1            | 3 QEMU                                      | —                                                  |
| `qemu-cortex-m3`                                                      | cortexm    | QEMU `mps2-an385`                                                                              | Cortex-M3                                                                              | 1            | 3 QEMU                                      | —                                                  |
| `qemu-cortex-m4f`                                                     | cortexm    | QEMU `mps2-an386`                                                                              | Cortex-M4                                                                              | 1            | 3 QEMU                                      | —                                                  |
| `qemu-cortex-m7f`                                                     | cortexm    | QEMU `mps2-an500`                                                                              | Cortex-M7                                                                              | 1            | 3 QEMU                                      | —                                                  |
| `nucleo-f411re`, `nucleo-f767zi`, `nucleo-h743zi`, `raspberrypi-pico` | upstream   | the upstream boards                                                                            |                                                                                        | 1            | 3–4 (configure status, §10)                 | ST-Link / CMSIS-DAP                                |

Every platform has a `-cmake-gcc-debug` and a `-cmake-gcc-release`
configuration; `synthetic-posix` also has `-cmake-sys-*`, `-cmake-gccNN-*` and
`-cmake-clangNN-*`.

The QEMU machine for the Zero 2 W and Pi 3 B is `raspi3b -smp 4`, for the Pi 4 B `raspi4b -smp 4`; the AArch32 images are
started through a small AArch64 boot shim (`shim8.img`, image at `0x10000`).
The Cortex-M `-qemu` images of `cortexm-pico2` and `cortexm-pico2-rp2350b-psram`
run on `mps2-an500 -cpu cortex-m7`; those of `cortexm-pico` on
`mps2-an385 -cpu cortex-m3` (the generic M0 core).

The four `qemu-cortex-*` platforms link the local Cortex-M port's generic
single-core QEMU cores (`micro-os-plus::iii-architecture-cortexm-qemu-m0/-m3/-m4f/-m7`,
legacy aliases `micro-os-plus::cortexm-qemu-*`) and the
generic device in `tests/device-qemu-cortexm`, and run the SMP kernel
single-core (`OS_NCPU=1`, no `OS_USE_SMP_SCHEDULER`). Each registers three
suites: `<platform>-rtos-apis-test`, `-mutex-stress-test` and
`-cmsis-os-validator-test`. (`2xcortex-m33` and `pico2-1cpu` likewise link the
local generic M33 core, `micro-os-plus::iii-architecture-cortexm-qemu-m33`,
legacy alias `micro-os-plus::cortexm-qemu-m33`.)

The two `qemu-riscv*` platforms are the RISC-V port on QEMU's `virt` machine
(`-M virt -smp 1 -m 128M -bios none`, the console on `-serial stdio`): the
port's virt board (`micro-os-plus::iii-riscv-qemu-virt-board`, `-virt32-board`;
legacy aliases `micro-os-plus::riscv-qemu-virt-board`, `-virt32-board`)
and its linker script. They build the RISC-V board tests from
`platforms/riscv-milkv-duo/tests/` (the ones that need the Duo's silicon are
`HWD_ONLY` there and get no image) and the six suites (§7a).

## 3. Probes

| Board                                                     | Probe                                                                         | USB id      | Transport, speed                                  | Config (in `tests/platforms/`)                 |
| --------------------------------------------------------- | ----------------------------------------------------------------------------- | ----------- | ------------------------------------------------- | ---------------------------------------------- |
| Pi Zero 2 W, Pi 3 B (both ports) — default, `PROBE=jlink` | SEGGER J-Link                                                                 | —           | JTAG                                              | `<arch>-rpi-zero-2w/openocd-jlink-rpi3.cfg`    |
| the same, `PROBE=olimex`                                  | Olimex ARM-USB-OCD (FTDI)                                                     | —           | JTAG, 1000 kHz                                    | `<arch>-rpi-zero-2w/openocd-olimex.cfg`        |
| the same, `PROBE=cmsis-dap`                               | any CMSIS-DAP (Raspberry Pi Debug Probe, a Pico with the debugprobe firmware) | `2e8a:000c` | JTAG, 15000 kHz                                   | `<arch>-rpi-zero-2w/openocd-cmsisdap-rpi3.cfg` |
| Pi 4 B                                                    | CMSIS-DAP (a Pico as JTAG probe)                                              | `2e8a:000c` | JTAG, 4000 kHz                                    | `aarch64-rpi4b/openocd-cmsis-dap-rpi4b.cfg`    |
| Luckfox Lyra B                                            | WCH-Link in ARM mode (CMSIS-DAP)                                              | `1a86:8011` | SWD, 4000 kHz                                     | `aarch32-luckfox-lyra/openocd.cfg`             |
| Pico 2                                                    | any CMSIS-DAP (no vid_pid pinned)                                             | —           | SWD, 1000 kHz                                     | `cortexm-pico2/openocd.cfg`                    |
| Pi-Zero RP2350B                                           | XV-Link CMSIS-DAP                                                             | `0416:5951` | SWD, 2000 kHz                                     | `cortexm-pico2-pizero/openocd.cfg`             |
| WeAct RP2350B + PSRAM                                     | CMSIS-DAP                                                                     | `c251:f001` | SWD, 100 kHz (higher speeds fail to connect/halt) | `cortexm-pico2-rp2350b-psram/openocd.cfg`      |
| Pico (RP2040)                                             | JTAGprobe (JTAGprobe_smp firmware on a second Pico), CMSIS-DAP v2             | `2e8a:000c` | SWD, 15000 kHz (`UOS_HW_ADAPTER_KHZ`)             | `cortexm-pico/openocd.cfg`                     |
| Nucleo-F411RE                                             | on-board ST-Link v2.1                                                         | —           | SWD, `connect_assert_srst`                        | `cortexm-nucleof411/openocd.cfg`               |
| WeAct F411CE                                              | DAPLink CMSIS-DAP (override: WCH-Link `1a86:8011` through `DAP_VID_PID`)      | `0d28:0204` | SWD, 1000 kHz (`ADAPTER_KHZ`)                     | `cortexm-weactf411/openocd.cfg`                |
| WeAct F412RE                                              | ST-Link V2 / V2-1 / V3                                                        | by class    | SWD (`ADAPTER_KHZ`)                               | `cortexm-weactf412/openocd.cfg`                |

The Zero 2 W's `openocd-probe.cfg` picks one of its three configurations
from `PROBE`; the Pi 3 B platforms use the Zero 2 W's. With several CMSIS-DAP
probes connected, `UOS_HW_ADAPTER_SERIAL` selects one by serial number.

## 4. The harness suites (portable)

Their sources live in `tests/sources/<suite>/`. They have no `main()`: the
entry is `os_main()`, and its return code is the verdict. On the board
platforms the tests' builder links each suite (`test::<suite>`) with the
platform's start-up and the common end, which prints the `RESULT:` line from
`os_main()`'s return value and ends the run (`board-tests/portable-test-end.cpp`,
`board-tests/cortexm/test-end.cpp` on Cortex-M); the platform's
`src/<suite>-support.cpp` adds what a suite needs from the board.

The same applies to the **portable tests** (`smp_test0` … `smp_test4`,
`smp-mat-test`, `smp-mat-sdcard-test`, `smp-num-test`, `smp-pipeline-test`,
`smp-pro-cons-test`, `sd_test`, `clock-test`): one copy in
`tests/sources/<test>/`, `os_main()` only, run by every platform that lists
it (§5, §6, §8).

| Suite                | What it does                                                                                                                                                                                                                                                                                                                          |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `rtos-apis`          | Exercises the µOS++ C++ API, C API, ISO (`std::`) API, CMSIS-RTOS v1 wrapper and the POSIX I/O layer, plus a Chan FatFs test.                                                                                                                                                                                                         |
| `mutex-stress`       | Several threads take one mutex at random intervals; the test checks that every thread got it and the distribution is sane.                                                                                                                                                                                                            |
| `fp-switch`          | Six unpinned threads at three priorities each load their own pattern into s0-s31 and the FPSCR flags, spin long enough to be preempted (and, on SMP, moved to the other core), and check the registers read back unchanged. Needs an FPU; without one it passes with nothing to test.                                                 |
| `cmsis-os-validator` | The Arm CMSIS-RTOS v1 validator (60 test cases: threads, timers, signals, semaphores, mutexes, memory pools, message and mail queues, with interrupt-context cases). On a Cortex-M the interrupt is NVIC IRQ 0; see below for the other cores.                                                                                        |
| `blinky`             | Blinks the LED. Of upstream's platforms only `nucleo-f411re` builds it (`platforms/nucleo-f411re/cmake/definitions.cmake`, the case `blinky-test`); the RISC-V platforms build it as one of their suites (`riscv-milkv-duo`, `riscv-visionfive2-lite`, `riscv-mangopi-mq-pro`, `riscv-ch32v307-evt`, and the two `qemu-riscv*`, §7a). |
| `instrumentation`    | SEGGER SystemView use cases. Enabled only on `nucleo-f411re`, which builds `instrumentation-test` and `rtos-apis-instrumentation-test` but registers no CTest case for them: they are run from SEGGER Ozone with a J-Link (see `tests/sources/instrumentation/README.md`).                                                            |

Where each suite runs:

| Platform                                                                                        | `rtos-apis`                                        | `mutex-stress`                                           | `cmsis-os-validator` | Mode                                                          |
| ----------------------------------------------------------------------------------------------- | -------------------------------------------------- | -------------------------------------------------------- | -------------------- | ------------------------------------------------------------- |
| `aarch32-rpi-zero-2w`, `aarch32-rpi3b`, `aarch64-rpi-zero-2w`, `aarch64-rpi3b`, `aarch64-rpi4b` | qemu, hwd                                          | qemu, hwd                                                | qemu, hwd            | SMP 4                                                         |
| `aarch32-luckfox-lyra`                                                                          | —                                                  | hwd                                                      | —                    | SMP 3                                                         |
| `cortexm-pico2`                                                                                 | qemu, hwd, ram                                     | qemu, hwd, ram                                           | qemu, hwd, ram       | SMP 2 on hwd; single on qemu & ram (SRAM load)                |
| `cortexm-pico`                                                                                  | qemu, hwd, ram                                     | qemu, hwd, ram                                           | qemu, hwd, ram       | as `cortexm-pico2`                                            |
| `cortexm-nucleof411`, `cortexm-weactf411`, `cortexm-weactf412`                                  | hwd                                                | hwd                                                      | hwd                  | SMP ×1                                                        |
| `synthetic-posix`                                                                               | host (`rtos-apis`, single; `smp-rtos-apis`, SMP 4) | host (`mutex-stress`, single; `smp-mutex-stress`, SMP 4) | host                 | see §8                                                        |
| `2xcortex-m33`                                                                                  | QEMU                                               | QEMU                                                     | QEMU                 | SMP 2                                                         |
| `pico2-1cpu`                                                                                    | QEMU                                               | QEMU                                                     | QEMU                 | single                                                        |
| `qemu-cortex-m0/m3/m4f/m7f`                                                                     | QEMU                                               | QEMU                                                     | QEMU                 | single (local cortexm port's generic QEMU cores, `OS_NCPU=1`) |
| `nucleo-*`, `raspberrypi-pico`                                                                  | yes                                                | yes                                                      | yes                  | single (upstream; configure status, §10)                      |

`fp-switch` runs where an M33 FPU does: `cortexm-pico2` and `cortexm-pico2-rp2350b-psram` (qemu, hwd),
`2xcortex-m33` (QEMU, SMP 2) and `pico2-1cpu` (QEMU, single). On
`cortexm-pico` (Cortex-M0+, no FPU) it builds and passes with nothing to test.

On `cortexm-pico2` the `-qemu` image of a suite does not run the board at
all: QEMU has no RP2350, so the image links the generic single-core
Cortex-M QEMU core in its place (`board_test_qemu_libs`), with `NCPU` 1.

The validator is CMSIS-RTOS v1, which assumes one CPU. On the SMP platforms the
kernel's wrapper pins every thread `osThreadCreate()` makes to core 0
(`src/rtos/os-c-wrapper.cpp`). On the Pis the platform's
`src/cmsis-os-validator-support.cpp` pins the main thread too; on the RP2xxx
boards the validator's main thread keeps the default affinity while every
thread it creates is on core 0. On the BCM2837 (both Pi ports) its NVIC IRQ 0 is emulated with
the local Mailbox 1 interrupt, and the Cortex-M DWT cycle counter it probes is
answered by a RAM page that says "no cycle counter". Both exist only in the
validator's image (`UOS_CMSIS_OS_VALIDATOR`, `board_test_defines`). On `synthetic-posix`, the validator
xpack's own `SIGUSR1`/`SIGALRM` shims stand in for the NVIC.

## 5. AArch32 and AArch64 — Raspberry Pi Zero 2 W and Pi 3 B

The four (port, board) pairs run the same tests: the portable ones from
`tests/sources/` and `usb_test` from the platform's `tests/`
(`tests/platforms/<arch>-rpi-zero-2w/` and `<arch>-rpi3b/`). The Pi 3 B
platforms use the Zero 2 W's board code with `BOARD_RPI3B`. Every test is
built twice, `-qemu` and `-hwd`, except as noted.

| Test                                              | What it does                                                                                                                                                                                                                                                   | Mode            |
| ------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------- |
| `smp_test0`                                       | Phase-1 bring-up: PL011 UART, MMU (cacheable, shareable DRAM), the 1 ms generic-timer tick and the scheduler, with one thread printing 10 heartbeats.                                                                                                          | SMP 4, 1 active |
| `smp_test1`                                       | Semaphore ping-pong across cores: pinger on core 0, ponger on core 1, a logger on core 2 blinking the LED and printing the round count and cores.                                                                                                              | SMP 4           |
| `smp_test2`                                       | Lock coherency: one worker pinned per core bumps a shared counter under a mutex; the final count must be `OS_NCPU × ITER`.                                                                                                                                     | SMP 4           |
| `smp_test3`                                       | `message_queue` producer (core 0) and consumer (core 1) that tests primes and toggles the LED; a logger prints throughput.                                                                                                                                     | SMP 4           |
| `smp_test4`                                       | Load balancing: CPU-bound workers with no affinity; a reporter prints each worker's per-core histogram.                                                                                                                                                        | SMP 4           |
| `smp-mat-test`                                    | Parallel block Gaussian elimination (N = 120, B = 20) across all cores with spin barriers, a thread-pool demo, and a classical LU solve as ground truth; compares and times both.                                                                              | SMP 4           |
| `smp-mat-sdcard-test`                             | The same solver at N = 200 with the matrices stored on and loaded from the SD card (`/sd/`, FAT on the boot card; under QEMU a fresh card image per run).                                                                                                      | SMP 4           |
| `smp-num-test`                                    | Five prioritised threads: UART ticker, LED blinker, an SD text writer, an FP compute writer and a reader, all sharing `num.txt` under one mutex, paced by a counting semaphore.                                                                                | SMP 4           |
| `smp-pipeline-test`                               | 13 threads (4 producers, 4 compute workers, 2 SD writers, an auditor that checks CRC and sequence, an LED pacer, telemetry) with heavy `yield()`.                                                                                                              | SMP 4           |
| `smp-pro-cons-test`                               | Producer/consumer that uses every kernel object (thread, memory pool, message queue, both semaphores, mutex, condition variable, event flags, timer, sysclock, suspend/resume).                                                                                | SMP 4           |
| `sd_test`                                         | SD card through µOS++ POSIX I/O and Chan FatFs (`/sd/`): reads a host-written seed file and writes files of its own under `/sd/tests/`; the boot card is never formatted. Under QEMU a fresh card image per run, seeded by the host.                           | SMP 4           |
| `usb_test`                                        | DWC2 USB gadget file transfer: a host tool sends files over bulk OUT, stored to the SD card and hex-dumped to the UART and semihosting, with unpinned workers keeping every core busy.                                                                         | SMP 4           |
| `clock-test`                                      | The kernel's clocks against the BCM2837 System Timer: 5000 ticks of `sysclock` and `hrclock` keep its time; `hrclock.sleep_until (now () + 100 ms)` lasts 100 ms on cores 0 and 1, each woken promptly after core 0's tick. Guards the 2026-10-22 clock fixes. | SMP 4           |
| `rtos-apis`, `mutex-stress`, `cmsis-os-validator` | The harness suites (§4).                                                                                                                                                                                                                                       | SMP 4           |

**Exception**: `usb_test` has **no `-hwd` case on the Pi 3 B**, only `-qemu`. The
Pi 3 B's USB ports sit behind the LAN9514 hub, so the DWC2 can only be a host.

Case counts: the Zero 2 W 36 (18 × 2) on both ports, Pi 3 B 31 on AArch32 and
35 on AArch64; the two Wi-Fi tests are Zero 2 W only (§5.1), the two Ethernet
tests Pi 3 B AArch64 only (§5.3). The Pi 4 B is §5.2.

### 5.1 Zero 2 W only — Wi-Fi (AArch32 and AArch64)

Two more board tests in `tests/platforms/aarch32-rpi-zero-2w/tests/` and
`aarch64-rpi-zero-2w/tests/`. They bring their stack with them, in the
platform's `wifi/`: an SDIO host on the Arasan controller, a driver for the
board's CYW43436 Wi-Fi chip with its firmware, and lwIP 2.2.1 without an OS
layer (`tests/third_party/lwip/`). The radio owns the Arasan controller, so
these two tests reach the SD card through the BCM2837's other controller
(`SD_BACKEND_SDHOST`, `sd_sdhost.cpp` in `micro-os-plus-iii-devices-bcm283x`);
the other tests are unchanged. One thread owns the radio and lwIP, a second
one the SD card.

The AArch32 copies are the AArch64 sources, with the platform services taking
time and the counter from the AArch32 port (`timer_arm`, CP15) because CNTFRQ
lies on this board (19.2 MHz reported, about 1 MHz actual). The driver, the
options and what was verified are in each platform's `wifi/README.md`.

| Test              | What it does                                                                                                                                                                                                | Mode                     |
| ----------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------ |
| `wifi-net`        | Radio bring-up (firmware download), scan, join (WPA/WPA2, TKIP/AES, from the scan), DHCP, four ICMP echoes to the gateway; the run's log saved to `tests/WIFINET.LOG` on the SD card and read back.         | SMP 4 build, core 0 only |
| `wifi-tcp-server` | The same bring-up, then a TCP echo server on port 7: a file sent by `wifi-tcp-host.py` is echoed, saved to `tests/WIFIRX.BIN` on the SD card, read back, and its size and CRC-32 printed. Needs the client. | SMP 4 build, core 0 only |

Both need the board, an access point and, at configure time,
`-D WIFI_TEST_SSID=... -D WIFI_TEST_PASS=...`; their `-qemu` cases only report
`RESULT: SKIP`. Verified on the board on 2026-11-13 with a CMSIS-DAP probe
(`PROBE=cmsis-dap`):

- AArch64: `wifi-net` PASS; `wifi-tcp-server` PASS with 1 MiB echoed and saved.
- AArch32: `wifi-net` PASS (joined, DHCP lease, four of four gateway pings,
  `tests/WIFINET.LOG` verified); `wifi-tcp-server` PASS with 256 KiB echoed and
  saved, CRC-32 `ff1d2b6f` equal on both sides, 5.7 Mbit/s each way
  (`tests/WIFIRX.BIN` and `WIFITCP.LOG` verified).

The Raspberry Pi 4 B has the wired counterparts, `eth-net` and `eth-tcp-server`
(§5.2).

### 5.2 AArch64 — Raspberry Pi 4 B (BCM2711)

`tests/platforms/aarch64-rpi4b/`: the portable tests and suites of §5 (not
`usb_test`: the Pi 4 B's gadget port is USB-C, tested by `usb_big_test`),
plus its own board tests. Every test is built `-qemu` (`raspi4b`) and `-hwd`.

| Test                          | What it does                                                                                                                                                                                                     | Mode  |
| ----------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- |
| the portable tests and suites | as in §5: `smp_test0` … `smp_test4`, `smp-mat-test`, `smp-mat-sdcard-test`, `smp-num-test`, `smp-pipeline-test`, `smp-pro-cons-test`, `sd_test`, `clock-test`, `rtos-apis`, `mutex-stress`, `cmsis-os-validator` | SMP 4 |
| `smp_mem_test`                | 20 threads, 5 pinned per core, allocate, write, read back and free blocks of up to 512 MB from the RAM above the first GB at the same time ("over memory" is part of the run).                                   | SMP 4 |
| `smp_mem_inter_test`          | `smp_mem_test` plus inter-thread traffic: each block filled by its owner, modified by the next thread in a ring, checked again by the owner (CRC-32).                                                            | SMP 4 |
| `smp-list-storage-test`       | A generic intrusive list with its nodes on a thread's stack, in the data segment and on the heap, shared by threads on all four cores.                                                                           | SMP 4 |
| `smp-shapes-test`             | Intrusive generic list, C++ polymorphism (abstract `shape`, four derived shapes) and threads on all four cores; output on the UART and the SD card.                                                              | SMP 4 |
| `eth-net`                     | GENET v5 + BCM54213PE Ethernet and lwIP under the scheduler: link, DHCP, ping, a log saved to the SD card. Needs the cable.                                                                                      | SMP 4 |
| `eth-tcp-server`              | The same stack, then an RFC 862 echo server on port 7; the received stream saved to `tests/ETHRX.BIN` and read back. Needs the client `eth-tcp-host.py`.                                                         | SMP 4 |
| `usb_big_test`                | DWC2 gadget on the USB-C port: a host tool sends a large file (MiBs) over bulk OUT; size and CRC-32 checked. Needs the host tool.                                                                                | SMP 4 |

Under QEMU the network and USB tests report `RESULT: SKIP`. The Ethernet stack
is the platform's `net/` (README there); `smp-shapes-test` under QEMU is a
known flaky case (`baseline-2026-11-17/BASELINE.md` in the workspace).

### 5.3 Pi 3 B only — Ethernet (AArch64)

The Pi 3 B's Ethernet is the SMSC LAN9514, a USB hub with its own Ethernet
controller on port 1, behind the BCM2837's DWC2 core. Two more board tests in
`tests/platforms/aarch64-rpi3b/tests/` bring their stack with them, in the
platform's `net/`: a small polled DWC2 USB host (enumeration, one hub, control
and bulk transfers), a LAN9514 driver with the Pi 4 B GENET driver's
interface, and the Pi 4 B's lwIP glue. The driver, the options and what was
verified are in `tests/platforms/aarch64-rpi3b/net/README.md`.

| Test             | What it does                                                                                                                                             | Mode  |
| ---------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- | ----- |
| `eth-net`        | USB host, LAN9514 and lwIP under the scheduler: link, DHCP, ping, a log saved to the SD card. Needs the cable.                                           | SMP 4 |
| `eth-tcp-server` | The same stack, then an RFC 862 echo server on port 7; the received stream saved to `tests/ETHRX.BIN` and read back. Needs the client `eth-tcp-host.py`. | SMP 4 |

Under QEMU `eth-net` brings up the USB host (QEMU's `raspi3b` has the DWC2 host
but no LAN9514), prints what it enumerated and reports `RESULT: SKIP`. The
board's firmware MAC address needs the bcm2837 mailbox fix of
`micro-os-plus-iii-devices-bcm283x` `b23ac6f`.

## 6. AArch32 — Luckfox Lyra B (RK3506)

`tests/platforms/aarch32-luckfox-lyra/`. Hardware only: the board declares no
QEMU linker script. 21 tests, all `-hwd`, all SMP 3.

| Test                                                                                                       | What it does                                                                                                                                                                                                                                                                                          |
| ---------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `smp_test0` … `smp_test4`                                                                                  | The same bring-up, ping-pong, lock-coherency, message-queue and load-balancing tests as on the Pis (§5), on three cores.                                                                                                                                                                              |
| `smp-mat-test`, `smp-mat-sdcard-test`, `smp-num-test`, `smp-pipeline-test`, `smp-pro-cons-test`, `sd_test` | As on the Pis (§5), on the Lyra's SD card controller (DW-MMC).                                                                                                                                                                                                                                        |
| `smp_test5`                                                                                                | Three pinned threads: an SD card thread on core 0 (FatFs mount, formatting FAT32 if none), an LED blinker on core 1 and a logger on core 2.                                                                                                                                                           |
| `smp_test6`                                                                                                | USB-to-UART logger on three cores: a DWC2 gadget task, a heartbeat logger and an LED task; driven from the host with `usb_test_host`.                                                                                                                                                                 |
| `smp_test7`                                                                                                | USB vendor gadget receives a file, the SD task writes it as `received.dat`, then asks on the UART whether to delete it; the LED reflects the answer.                                                                                                                                                  |
| `smp_test_int`                                                                                             | First external interrupt: UART1 RX on the GIC (ID 99), with an ISR echo and a TX line lock shared with the ISR. Its console is UART-only (`UOS_CONSOLE_UART_ONLY`); only the verdict goes through semihosting, so typing on the UART cannot drop the WCH-Link.                                        |
| `smp_test_int2`                                                                                            | Interrupt-driven TX through a THRE ring, and the UART1 interrupt routed to core 1 via `GICD_ITARGETSR`.                                                                                                                                                                                               |
| `smp_test_int3`                                                                                            | PC keyboard → board: USB OTG1 as an interrupt-driven vendor gadget on core 0 (GIC ID discovered at runtime), UART1 interrupt-driven on core 1. Needs the host tool `kbd_forward`.                                                                                                                     |
| `smp_test_int4`                                                                                            | Keystroke logger with three IRQs on three cores: USB (core 0) → ring → `keys.log` on the card, written with the DW-MMC data-transfer-over IRQ (core 2); UART on core 1.                                                                                                                               |
| `smp_test_int5`                                                                                            | AMP doorbell: the RK3506's Cortex-M0 fires Mailbox interrupts every ~40 ms to A7 cores 1 and 2, which report to core 0 over a shared ring.                                                                                                                                                            |
| `clock-test`                                                                                               | The kernel's clocks against the generic timer's counter read directly (CNTPCT, 24 MHz; the RK3506 has no BCM System Timer): 5000 ticks keep its time, `hrclock.sleep_until (now () + 100 ms)` lasts 100 ms on cores 0 and 1. Its console is the UART alone, sent through semihosting once at the end. |
| `mutex-stress`                                                                                             | Upstream's `mutex-stress` suite, built and registered by the shared builder like every other board's.                                                                                                                                                                                                 |

Every Lyra test ends with a `RESULT:` line and a semihosting exit. The four
USB tests (`smp_test6`, `smp_test7`, `smp_test_int3`, `smp_test_int4`) wait
up to 120 s for the host to configure the gadget, then fail; they are built
`UOS_CONSOLE_UART_ONLY`, so their console does not mirror every line through
semihosting (each such trap halts the core, and during USB traffic that lost
the WCH-Link's debug link). Their host tools are C/C++ sources in the test's
own `host/` folder: `usb_test_host` for `smp_test6`/`smp_test7`,
`kbd_forward` for `smp_test_int3`/`smp_test_int4`.

## 7. Cortex-M

### 7.1 RP2350 boards

Three boards on the same silicon (2× Cortex-M33): `pico2`, `pico2-pizero` and
`pico2-rp2350b-psram`. On the single-core tests `OS_NCPU` is 1
(`board_test_ncpu`); the "bare" tests link no kernel (`BOARD_TEST_NO_KERNEL`).

| Test                                                          | What it does                                                                                                                                                                                                                                                                            | Mode          | pico2     | pizero | rp2350b-psram |
| ------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------- | --------- | ------ | ------------- |
| `exc-test`                                                    | Bare exception-entry probe: SysTick with MSP, then PendSV with PSP.                                                                                                                                                                                                                     | bare          | hwd       | hwd    | hwd           |
| `smp-test0`                                                   | Bare boot chain and dual-core launch: C++ constructors, 150 MHz clocks, UART; core 1 blinks the LED.                                                                                                                                                                                    | bare, 2 cores | hwd       | hwd    | hwd           |
| `smp-test1`                                                   | Single-core RTOS bring-up: three threads, sysclock, mutex, counting semaphore, LED heartbeat.                                                                                                                                                                                           | single        | qemu, hwd | hwd    | qemu, hwd     |
| `sc-test-ko`                                                  | Single-core kernel-object test: ten self-checking sub-tests (mutex, semaphores, queues, event flags, timers, …), controller and helper on core 0.                                                                                                                                       | single        | qemu, hwd | hwd    | qemu, hwd     |
| `smp-test-ko`                                                 | The SMP twin of `sc-test-ko`: controller pinned to core 0, helper to core 1, so every hand-off is cross-core.                                                                                                                                                                           | SMP 2         | hwd       | hwd    | hwd           |
| `smp-test2`                                                   | Dual-core SMP: per-core PendSV and SysTick, affinity (one worker per core), SIO spinlock-backed kernel lock.                                                                                                                                                                            | SMP 2         | hwd       | hwd    | hwd           |
| `smp-test3`                                                   | Cross-core IPI through the SIO FIFO: semaphore ping-pong with the one-way wake latency measured on TIMER0.                                                                                                                                                                              | SMP 2         | hwd       | hwd    | hwd           |
| `smp-test4`                                                   | Kernel objects under dual-core contention: seven round-trip sub-tests between a controller (core 0) and a worker (core 1).                                                                                                                                                              | SMP 2         | hwd       | hwd    | hwd           |
| `smp-test5`                                                   | First peripheral interrupt: UART0 TX IRQ serviced on core 1, draining a ring filled by core 0.                                                                                                                                                                                          | SMP 2         | hwd       | hwd    | hwd           |
| `clock-test`                                                  | The kernel's clocks against TIMER0 on both cores: sysclock and hrclock keep its time, `hrclock.sleep_until (now () + 100 ms)` lasts 100 ms. Guards the 2026-10-22 fixes (hrclock's units and origin, the tick caught up from TIMER0).                                                   | SMP 2         | hwd       | —      | —             |
| `smp-mat-test`                                                | Parallel block solver (N = 100, B = 50) on two cores. On `pico2-rp2350b-psram` its data lives in PSRAM.                                                                                                                                                                                 | SMP 2         | hwd       | hwd    | hwd           |
| `smp-test-usb-cdc-acm`                                        | USB CDC-ACM virtual serial port: echoes what the host types, mirrored on the UART.                                                                                                                                                                                                      | SMP 2         | hwd       | hwd    | —             |
| `smp-test-usb-hid`                                            | USB HID keyboard forwarding; keystrokes printed on the UART.                                                                                                                                                                                                                            | SMP 2         | hwd       | hwd    | —             |
| `psram-exec`                                                  | Bare SRAM supervisor that copies two apps into PSRAM and switches between them on a key press.                                                                                                                                                                                          | bare          | —         | hwd    | —             |
| `psram-mat-test-250`                                          | `smp-mat-test` with PSRAM brought up by the app itself, at 250 MHz, from an SRAM-boot linker script.                                                                                                                                                                                    | SMP 2         | —         | hwd    | —             |
| `smp-test-nested`                                             | Nested interrupts on both cores (SysTick, UART0, TIMER0 IRQ 2/3 at different priorities) with thread migration and a lock-free trace. Passes once both workers have run 20 beats and all three nesting interrupts have fired.                                                           | SMP 2         | —         | —      | hwd           |
| `smp-test-nested-clock`                                       | `smp-test-nested` plus a clock tree driven from a potentiometer (ADC) and the on-die temperature sensor; data in PSRAM, 250 MHz enabled. **Interactive**: waits for `y` on the UART (a pot position other than the current clock reboots into it first), then the same 20-beat verdict. | SMP 2         | —         | —      | hwd           |
| `smp-test-nested-clock_200`                                   | The same, without `PICO2_ENABLE_250MHZ` (the clock tree at its default). The pot/`y` reboot drops the debug state, so this is a **manual UART-verified** case (label `hwd-manual`).                                                                                                     | SMP 2         | —         | —      | hwd-manual    |
| `smp-test-nested-clock_250`                                   | The same, with 250 MHz enabled; also **manual** (label `hwd-manual`).                                                                                                                                                                                                                   | SMP 2         | —         | —      | hwd-manual    |
| `rtos-apis`, `mutex-stress`, `cmsis-os-validator`             | The harness suites (§4).                                                                                                                                                                                                                                                                | single        | qemu, hwd | —      | —             |
| `fp-switch`                                                   | The harness suite (§4): six unpinned threads at three priorities keep their own s0–s31 and FPSCR flags across preemptive switches.                                                                                                                                                      | single        | qemu, hwd | —      | qemu, hwd     |
| `cmsis-os-validator-ram`, `mutex-stress-ram`, `rtos-apis-ram` | RAM-resident harness suites executing entirely from internal SRAM (no flash writes).                                                                                                                                                                                                    | single        | hwd       | —      | —             |
| `smp-mat-test-ram`                                            | Parallel block solver executing entirely from internal SRAM (no flash writes).                                                                                                                                                                                                          | SMP 2         | hwd       | —      | —             |

Case counts: `pico2` 27 (6 qemu, 21 hwd), `pico2-pizero` 14, `pico2-rp2350b-psram` 18 (3 qemu, 15 hwd: 12 automatic + 1 interactive CTest + 2 `hwd-manual`).

### 7.1a RP2040 board

`pico` (Raspberry Pi Pico, RP2040, 2× Cortex-M0+) runs the `pico2` column of
the table above, adapted to the RP2040, with no Pico SDK: the same 26 cases
(20 `hwd`, 6 `qemu`). The differences: 125 MHz clocks; the RP2040 TIMER,
reset bits and IRQs (the SIO FIFO IPI on IRQs 15/16, UART0 on 20, USB on 5);
`smp-mat-test` at N = 80, B = 20 to fit 264 KB of SRAM; `exc-test` without
UsageFault (ARMv6-M has HardFault only); the USB CDC test lights the onboard
LED instead of a WS2812; `fp-switch` has no FPU to test. The `-qemu` images
run single-core on `mps2-an385 -cpu cortex-m3`. The probe is the JTAGprobe
over SWD at 15 MHz.

All 26 passed on 2026-10-13 (debug): 6/6 QEMU and 20/20 on the board, the two
USB tests interactively (Escape then Return in the CDC terminal; Escape
through `kbd_forward` for HID). Release: 6/6 QEMU and 18/18 on the board
(the two USB tests not run).

### 7.2 STM32F4 boards (one CPU)

The three boards are hardware-only: their platforms register no QEMU case.
The harness suites build the SMP scheduler at `OS_NCPU = 1`; the board's own
tests use the kernel's non-SMP branch.

| Test                                              | What it does                                                                                                                                                                              | Mode   | nucleof411 | weactf411 | weactf412 |
| ------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------ | ---------- | --------- | --------- |
| `mos-test1`                                       | Single-CPU acceptance: producers and consumers over a bounded buffer with plain and recursive mutexes, counting semaphores, sysclock and an LED thread.                                   | single | hwd        | hwd       | hwd       |
| `spi-pipeline`                                    | SPI-flash pipeline (ported from a Rust example): five threads, eight semaphores, Base64 encode to partition 1, decode and CRC check to partition 2, on the board's own flat-file archive. | single | —          | hwd       | —         |
| `uart-test1`                                      | USART1 echo: RX interrupt → bounded buffer → TX via DMA2, with an LED thread.                                                                                                             | single | —          | —         | hwd       |
| `rtos-apis`, `mutex-stress`, `cmsis-os-validator` | The harness suites (§4).                                                                                                                                                                  | SMP ×1 | hwd        | hwd       | hwd       |

The F412 cannot run under QEMU in any case: its 256 KB of SRAM puts `_estack`
at `0x20040000`, beyond the 128 KB of QEMU's `netduinoplus2`, and
`uart-test1`'s DMA2 Stream 7 is not modelled.

**Ending a board test (`hw_result.hpp`).** In
`tests/board-tests/cortexm/hw_result.hpp`, tests end with `std::_Exit(0|1)`
rather than `std::exit()`: `exit()` runs the `atexit` handlers and static
destructors while RTOS threads are still alive, which fails
`assert(empty())` in `double_list::~double_list()`. `_Exit()` is the
semihosting exit at once.

## 7a. RISC-V

`tests/platforms/riscv-<board>/` (the six boards), `qemu-riscv64/` and
`qemu-riscv32/` (QEMU `virt`, §2). The Milk-V Duo's tests and the QEMU
platforms (one hart: the kernel's scalar scheduler) share
`platforms/riscv-milkv-duo/tests/`; the QEMU platforms build them without the
`HWD_ONLY` tests:

| Test                                                                                        | What it does                                                                                                                                                                                                                                                                                                                                                                                                                           | Duo | `qemu-riscv64` | `qemu-riscv32`         |
| ------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --- | -------------- | ---------------------- |
| `clock-catchup`                                                                             | The RTOS clock follows real time across missed ticks (interrupts masked for 100 ms, ten times).                                                                                                                                                                                                                                                                                                                                        | hwd | QEMU           | QEMU                   |
| `clock-test`                                                                                | The system tick and `hrclock` against the platform timer.                                                                                                                                                                                                                                                                                                                                                                              | hwd | QEMU           | QEMU                   |
| `exc-test`                                                                                  | Exception entry works and the port survives it.                                                                                                                                                                                                                                                                                                                                                                                        | hwd | QEMU           | QEMU                   |
| `mmu-test`                                                                                  | The Sv39 page tables translate, proven from machine mode.                                                                                                                                                                                                                                                                                                                                                                              | hwd | QEMU           | SKIP (Sv39 needs RV64) |
| `mos-test1`                                                                                 | The Nucleo-F411RE's single-hart acceptance test (producer/consumer).                                                                                                                                                                                                                                                                                                                                                                   | hwd | QEMU           | QEMU                   |
| `mutex-ceiling-test`                                                                        | A protect-protocol lock refused with `EINVAL` leaves nothing behind.                                                                                                                                                                                                                                                                                                                                                                   | hwd | QEMU           | QEMU                   |
| `sc-test-ko`                                                                                | The Pico 2's single-core kernel-object test.                                                                                                                                                                                                                                                                                                                                                                                           | hwd | QEMU           | QEMU                   |
| `semihosting-test`                                                                          | The RISC-V semihosting channel, end to end.                                                                                                                                                                                                                                                                                                                                                                                            | hwd | QEMU           | QEMU                   |
| `smp-mat-test`                                                                              | The Pico 2's matrix test, on one hart.                                                                                                                                                                                                                                                                                                                                                                                                 | hwd | QEMU           | QEMU                   |
| `smp_test0`                                                                                 | The bring-up: console, 1 ms tick, a scheduled thread.                                                                                                                                                                                                                                                                                                                                                                                  | hwd | QEMU           | QEMU                   |
| `smp-test1`                                                                                 | The Pico 2's `smp-test1`, on one hart.                                                                                                                                                                                                                                                                                                                                                                                                 | hwd | QEMU           | QEMU                   |
| `smp-test-nested`                                                                           | Nested interrupts on the CV1800B's PLIC, timers and UART4.                                                                                                                                                                                                                                                                                                                                                                             | hwd | —              | —                      |
| `smp-test-usb-cdc-acm`, `smp-test-usb-hid`                                                  | USB device on the CV1800B's DWC2 (TinyUSB); the PC's side runs `usb-host.py`.                                                                                                                                                                                                                                                                                                                                                          | hwd | —              | —                      |
| `amp-c906l-test`                                                                            | The CV1800B's second C906 started (the FSBL's `reset_c906l` sequence) at a routine of the image, and the two cores talking through DDR, one cache line per direction: hello, 1000 ping-pongs started by the main core, 500 messages started by the second one, stop; the second core is then held in reset. The second core needs `th.sync.s` (T-Head) to make its uncached loads and stores visible: the plain `fence` is not enough. | hwd | —              | —                      |
| `blinky`, `fp-switch`, `mutex-stress`, `instrumentation`, `rtos-apis`, `cmsis-os-validator` | The upstream suites (§4). `fp-switch` checks f0–f31 and `fcsr.fflags` where there is an FPU; on `qemu-riscv32` (no FPU) it has nothing to check. The validator's IRQ 0 is the port's software-interrupt line 0 (`src/cmsis-os-validator-support.cpp`).                                                                                                                                                                                 | hwd | QEMU           | QEMU                   |

The other RISC-V boards, `hwd` images only (the tests are each platform's
`tests/`, the suites `UOS_TESTS_SUITES`):

| Platform                    | Tests                                                                                                                                                                                                                                                                  | Notes                                                                                                                      |
| --------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------- |
| `riscv-pico2`               | `exc-test`, `sc-test-ko`, `smp-mat-test`, `smp-mat-test-ram`, `smp-test0` … `smp-test5`, `smp-test-ko`, `smp-test-nested`, `smp-test-usb-cdc-acm`, `smp-test-usb-hid`; suites `fp-switch`, `mutex-stress`, `rtos-apis`, `cmsis-os-validator` and their `-ram` variants | the Cortex-M Pico 2's tests on the Hazard3 harts; `smp-test0` has no kernel; `-ram`: run from SRAM; the suites on one hart |
| `riscv-pico2-rp2350b-psram` | `exc-test`, `psram-exec`, `sc-test-ko`, `smp-mat-test` (and `_200`, `_250`), `smp-test0` … `smp-test5`, `smp-test-ko`, `smp-test-nested`, `smp-test-nested-clock` (and `_200`, `_250`), `smp-test-xip`, `smp-test-xip-core1park`, `smp-test-xip-fs`; suite `fp-switch` | the Pico 2's code; data in the PSRAM, the clock table, the flat file system                                                |
| `riscv-visionfive2-lite`    | the Duo's portable set, `emmc-probe`, `emmc-fs-test`, `smp-test2`, the USB tests (`smp-test-usb-cdc-acm`, `-cdc-file`, `-cdc-file-fs`, `-cdc-net`), `smp-net-ram-disk`, `smp-wifi`, `vf2-wifi-ram-disk`; the six suites                                                | every image on the four U74 (the suites: the platform's start-up starts CPUs 1..3)                                         |
| `riscv-mangopi-mq-pro`      | the Duo's portable set (not `semihosting-test`: no debugger), `wifi-net`, `wifi-ram-disk`; the six suites                                                                                                                                                              | ended through the board's `hw_result` (RESULT on UART0, reset into FEL)                                                    |
| `riscv-ch32v307-evt`        | `board-basics` (no kernel), `pfic-test`, `smp-test1`, `usb-cdc-stream`; the six suites                                                                                                                                                                                 | the port's PFIC path                                                                                                       |
| `riscv-esp32c6-weact`       | `board-basics` (no kernel), the Duo's generic set (`clock-catchup`, `clock-test`, `exc-test`, `mos-test1`, `mutex-ceiling-test`, `sc-test-ko`, `semihosting-test`, `smp_test0`, `smp-test1`), `smp-mat-test`, `wifi-scan`, `wifi-echo`, `fs-test`; the six suites      | the chip support, the Wi-Fi adapter and the ESP-IDF files are the device package's; the board's `README.md`                |

What the boards' own tests do, where the table above only names them (from
the comment at the top of each test's `main.cpp`):

| Test                       | Board                       | What it does                                                                                                                                                                                                                                         |
| -------------------------- | --------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `emmc-probe`               | `riscv-visionfive2-lite`    | Read only: identifies the VisionFive 2's eMMC, reads the protective MBR, the GPT header and the partition entries, prints every partition, and reports whether the space after Linux's partitions is free; nothing is written.                       |
| `emmc-fs-test`             | `riscv-visionfive2-lite`    | A FAT file system (Chan FatFs 0.13.1) on the VisionFive 2's eMMC, in the space after Linux's partitions: the disk layer maps sector n to the area and refuses anything outside it, so the partitions and the GPT are never touched.                  |
| `smp-test2`                | `riscv-visionfive2-lite`    | The Pico 2 test of the same name, generalised from two cores to the four U74 harts: one worker pinned to each core, each checking on every beat that it runs on its own hart, under the SMP scheduler.                                               |
| `smp-test-usb-cdc-file`    | `riscv-visionfive2-lite`    | A file round trip over the VisionFive 2's USB-C CDC-ACM port (TinyUSB, the Cadence USBSS-DRD driver): the PC sends a file, the board keeps it in DDR and sends it back, the PC compares; on all four harts, with the host script started by the run. |
| `smp-test-usb-cdc-file-fs` | `riscv-visionfive2-lite`    | The same round trip as `smp-test-usb-cdc-file`, through the eMMC: the board saves the file on the eMMC FAT file system, reads it back from the card and returns it; the UART lists the file system before and after.                                 |
| `smp-test-usb-cdc-net`     | `riscv-visionfive2-lite`    | A USB CDC-ACM console and a real network at once: GMAC0, lwIP, DHCP, ICMP and a TCP echo server, with one thread per job across the four U74 harts.                                                                                                  |
| `smp-net-ram-disk`         | `riscv-visionfive2-lite`    | Files over Ethernet into a 512 MiB FAT32 RAM disk, under the SMP scheduler on all four U74 harts: GMAC0, the PHY and lwIP; its PC side finds the board on the LAN by its beacon and is started by the run.                                           |
| `smp-test-xip`             | `riscv-pico2-rp2350b-psram` | The board proof of the RAM-resident QSPI flash writer and the flat-fs flash layout on the Hazard3 harts: erase, program and read back sectors of `FLASH_FS` through XIP.                                                                             |
| `smp-test-xip-core1park`   | `riscv-pico2-rp2350b-psram` | Flash writes while the other core executes from XIP flash: core 0 parks core 1 in SRAM, waits for its acknowledgement, erases and programs, then releases it (the `flash_safe_execute` pattern).                                                     |
| `smp-test-xip-fs`          | `riscv-pico2-rp2350b-psram` | The flat file system on real flash: formats `FLASH_FS`, adds three files, lists them, recomputes each CRC-32 through XIP reads, compares the bytes, and finds each file again by name.                                                               |
| `board-basics`             | `riscv-ch32v307-evt`        | Bring-up without the kernel: boots from flash through the port's kernel-free runtime, checks the clock tree (HSE, PLL as SYSCLK) and reports the measured frequency, the USART1 console and SysTick; it waits for key S2 (`hwd-manual`).             |
| `pfic-test`                | `riscv-ch32v307-evt`        | The port's PFIC path under the kernel: two unused peripheral interrupts raised by software, one kernel-aware (it posts a semaphore a thread waits on) and one zero-latency (never masked, must not call the kernel).                                 |
| `usb-cdc-stream`           | `riscv-ch32v307-evt`        | A file round trip over the high-speed USB port, streamed (the board has 64 KiB of SRAM, so each piece is sent back as it arrives); the PC side, `usb-stream-host.py`, is started by the run.                                                         |

The Wi-Fi tests need firmware that is not in the repository (`*.bin`, the
READMEs beside where it goes); without it they are left out at configure time.

The boards' `hwd` cases: OpenOCD from CTest, as on the Arm boards (the Pico
2 boards and the CH32V307 with their vendors' OpenOCD forks; the attach of
the Duo and the VF2 retried; the VF2's per-image facts from the ELF,
`cmake/uos-elf-facts.cmake`), or `xfel` for the MangoPi; `RUNNING-TESTS.md`
§7.4 says how each board must be ready.

## 8. POSIX — native host

`tests/platforms/synthetic-posix/`. Host threads stand in for
CPUs: `NCPU` defaults to 4 (`-DNCPU=1` builds everything single-core). All
cases are `-host`.

| Test                                                                     | What it does                                                                                                                                                                                | Mode                          |
| ------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| `smp_test0` … `smp_test4`                                                | The Pi tests of the same names (§5), on host threads.                                                                                                                                       | SMP 4 (`smp_test0`: 1 active) |
| `smp-mat-test`, `smp-num-test`, `smp-pipeline-test`, `smp-pro-cons-test` | As on the Pis; the SD card is a host file with a card's layout (`UOS_SD_IMAGE`, fresh per run), under POSIX I/O and Chan FatFs.                                                             | SMP 4                         |
| `mutex-stress`                                                           | The upstream suite, unchanged.                                                                                                                                                              | single                        |
| `rtos-apis`                                                              | The upstream suite, with the POSIX I/O layer.                                                                                                                                               | single                        |
| `smp-mutex-stress`                                                       | The SMP leg of `mutex-stress`, with `smp_test2`'s start-up.                                                                                                                                 | SMP 4                         |
| `smp-rtos-apis`                                                          | The whole `rtos-apis` sequence once per core, from a driver pinned to that core, with the API threads unpinned; fails unless every core did the work.                                       | SMP 4                         |
| `mutex-ceiling-test`                                                     | A thread above a robust protect mutex's ceiling gets `EINVAL`; after it is destroyed, lock/unlock at the ceiling must still work (no `EOWNERDEAD`).                                         | SMP 4                         |
| `cmsis-os-validator`                                                     | The validator (§4), built and registered by the platform itself.                                                                                                                            | SMP 4, validator on core 0    |
| `clock-test`                                                             | `hrclock.sleep_until (now () + 100 ms)` lasts 100 ms of `CLOCK_MONOTONIC`, and `hrclock.now()` is close to its steady count (the 2026-10-22 origin fix: it used to wait the host's uptime). | SMP 4                         |

16 cases.

## 9. How to run

In the kernel's `tests/`, for a configuration `C` such as
`aarch64-rpi3b-cmake-gcc-debug` (the full list: [`RUNNING-TESTS.md`](RUNNING-TESTS.md)):

```sh
xpm run install --config C && xpm run link-dependencies --config C
xpm run setup --config C && xpm run build --config C
xpm run test --config C                       # every qemu/host case
cd build/C
ctest -N                                      # list the cases
ctest -R '^<platform>-<test>-<variant>$' --output-on-failure   # one case
ctest -L hwd                                  # every hardware case, one after another
```

On the Zero 2 W and the Pi 3 B choose the probe with
`PROBE=jlink|olimex|cmsis-dap`. Some hardware tests need the PC's side during
the run (USB, network); their READMEs say what to run.

## 10. Last verified run

**QEMU and host, 2026-12-30** (suite after upstream `dfa8177`, kernel merge
`116dd953`): all 36 configurations of `test-latest` passed, 486 tests, 0
failed; two known intermittent QEMU cases passed on rerun
(`aarch32-rpi3b` debug `smp-pipeline-test-qemu`, `aarch64-rpi-zero-2w`
release `cmsis-os-validator-qemu`); the `synthetic-posix-cmake-sys` pair
passed 20/20 in debug and release. The restored SMP critical sections fixed the concurrent heap and
list corruption in `smp-list-storage-test-qemu` and `smp-shapes-test-qemu` on
the Pi 4 B. After the RPi4B test fixes, the 10 affected AArch Pi configurations
(debug and release) were rerun and passed; the known intermittent
`aarch32-rpi3b` debug `cmsis-os-validator-qemu` passed on rerun.

**QEMU and host** (2026-11-20, clean rebuild): the full matrix passes —
AArch32 and AArch64 Pi Zero 2 W / Pi 3 B / Pi 4 B, the QEMU Cortex-M boards,
`2xcortex-m33`, `pico2-1cpu`, the Pico 2 boards and the POSIX host. The two
initial failures (`aarch32-rpi3b-smp-pipeline-test-qemu`, the PSRAM board's
`cmsis-os-validator` on RPi 4 B) passed on rerun.

**RISC-V QEMU** (2026-11-26): `qemu-riscv64` 17/17 and `qemu-riscv32` 16/17
with `mmu-test` SKIP, Debug and Release (the validator 60/60 on both). The
six RISC-V boards build all their `hwd` images, Debug and Release (116).

**RISC-V hardware** (2026-11-26, through CTest and the Raspberry Pi OpenOCD):
the Pico 2 21/21 (2026-11-27; the two USB tests with their host side started by the run);
through `xfel`, the MangoPi MQ-Pro 16/16, and its two Wi-Fi tests 2/2
(2026-11-27: the access point from `WIFI_TEST_SSID`/`WIFI_TEST_PASS` on the
cmake line; `wifi-ram-disk` starts its host script itself); the Milk-V Duo 20/20, its two USB tests with
`platforms/riscv-pico2/usb-host.py cdc|hid` run beside them; the CH32V307
10/10 (`board-basics` waits for key S2, `hwd-manual`; `usb-cdc-stream` with
its `usb-stream-host.py`, started once the new image has enumerated). Since
then the USB tests start their host side themselves (`cmake/uos-hwd-host.py`):
the CH32V307's `usb-cdc-stream` passes from CTest alone. The VisionFive 2
Lite (2026-11-27, Pico JTAG probe, `UOS_VF2_PROBE=picoprobe`): 22/22 with
`hwd` (all but the network and Wi-Fi tests), the USB ones with their host
side; the eMMC driver needed two fixes once U-Boot booted from the eMMC: a
SoC reset of the controller (U-Boot left its internal DMA selected) and
CMD23 before multi-block transfers (an open-ended read stopped in the card's
last 4 KiB page). Its network and Wi-Fi tests, 4/4: `smp-wifi` and
`vf2-wifi-ram-disk` (the access point from `WIFI_TEST_SSID`/`WIFI_TEST_PASS`
on the cmake line), `smp-test-usb-cdc-net` and `smp-net-ram-disk` (Ethernet,
after the GMAC driver set the PHY's 1000 Mb/s TX clock inversion itself);
the two RAM-disk tests start their host script themselves. The WeAct RP2350B (2026-11-27): 18/18 with `hwd`; the
three clock tests are `hwd-manual` (`smp-test-nested-clock` too: after a cold
boot it waits for the potentiometer and `y`). They choose the clock once, at
that gate, run 5 worker beats (the PSRAM block solver is reported, not
waited for), print RESULT and stop at that clock (parked
after the reboot into it, which drops OpenOCD); ESC, during the run or once
stopped, reboots to the gate at the same clock. PASS at 250 MHz on the
board. The reboot used to leave the other core forced off (PSM `FRCE_OFF`
survives the watchdog reset): `clocks::init()` now releases both cores. A parked image can
keep the probe out; the architecture-switch fixture then does a rescue reset
(`target/rp2350.cfg` `RESCUE`) and programs again.

**RISC-V hardware, 2026-12-13** (the kernel `4c46fa84`, the port `eb91a03`): the Milk-V Duo 20/20 (debug; tests 9 to 20 rerun after a JTAG loss in `smp-mat-test` that needed a power cycle) and the new `amp-c906l-test` 4/4 (round trip about 4.1 us, the second core at 594 MHz); the ESP32-C6 (WeAct ESP32-C6-A) 20/20 in debug and in release, through Espressif's OpenOCD.

**Pico 2 hardware, 2026-12-30** (in the suite after upstream `dfa8177`, debug
build, through CTest): the RISC-V Pico 2 (`riscv-pico2`) 21/21 at the first
try, with the Raspberry Pi OpenOCD fork (`acff23f`, built locally) and the USB
host sides started by CTest; the Arm Pico 2 (`cortexm-pico2`) 21/21 (the 19
non-USB cases in one run, then CDC and HID with
`platforms/riscv-pico2/usb-host.py`), after the RP2350 rescue reset switched
the board from RISC-V to Arm. Console output on UART0, 115200 8N1.

**Luckfox Lyra hardware, 2026-12-30** (suite after upstream `dfa8177` and the
RPi4B test fixes, debug build, through CTest): 21/21. The 17 automatic cases
passed in one run (34 CTest entries with the reset fixtures); `smp_test6`
passed with `usb_test_host --big 1048576` (1 MiB echoed identical);
`smp_test7` passed with the 8000-byte text file (echo identical) and `y` on the
console; `smp_test_int3` and `smp_test_int4` passed with their gadget
configured by the host (the `kbd_forward` tool needs evdev/root access, not
used here).

**Raspberry Pi 4 B hardware, 2026-12-30** (suite after upstream `dfa8177`,
debug build, through CTest): 22/22 after fixing two merge regressions. The
merged scheduler's wake placement moved an unpinned `main` waking from sleep
to an idle secondary core, where OpenOCD does not resume a semihosting trap:
the test `main` threads (and the same unpinned start-ups on the other
multi-core AArch boards) are now pinned to core 0. A worker thread's `printf`
then trapped on core 1 through the kernel's semihosting `__posix_write`; the
AArch64 platform start-ups now override `__posix_write` to use the port's UART
`_write`. The 20 cases without a PC side passed in one run (40 CTest cases
with the reset fixtures), then `usb_big_test` with
`usb_test_host --big 8388608` (8 MiB echo identical) and `eth-tcp-server`
with `eth-tcp-host.py` (262144 bytes, CRC-32 `15aff1b5`, about 71.9 Mbit/s
each way).

**VisionFive 2 Lite hardware, 2026-12-30** (suite after upstream `dfa8177`,
debug build, `UOS_VF2_PROBE=picoprobe`, AIC8800 firmware and Wi-Fi
credentials): 26/26; the full run passed 25 of 26, then
`smp-test-usb-cdc-acm` passed alone after `usb-host.py` gained a 10 s retry of
the tty open for the ModemManager probe race; the two Wi-Fi tests passed.

**Raspberry Pi Zero 2 W hardware, 2026-12-30** (suite after upstream
`dfa8177`, debug build, AArch64, `PROBE=cmsis-dap`): 18/18 (36 CTest cases
with the reset fixtures); `usb_test` with `send_file.py --get --terminate`
(64 KiB, byte-for-byte read-back) and `wifi-tcp-server` with
`wifi-tcp-host.py` (256 KiB, CRC-32 `ff1d2b6f`, 6.4 Mbit/s each way, board at
`192.168.1.66`).

**Raspberry Pi 3 B, Ethernet** (2026-12-13, in `~/Work_SMP`, through CTest
and OpenOCD, Olimex ARM-USB-OCD): `eth-net` PASS; `eth-tcp-server` PASS with
`eth-tcp-host.py`, 262144 bytes (CRC-32 `15aff1b5`), 3 to 5.5 Mbit/s each way;
the whole `aarch64-rpi3b` hardware set 17/17; QEMU `aarch64-rpi3b` 26/26 and
`aarch32-rpi3b` 24/24.

**Raspberry Pi 4 B, Ethernet** (2026-11-30, in `~/Work_SMP`, through CTest
and OpenOCD, CMSIS-DAP probe): `eth-net` PASS; `eth-tcp-server` PASS with
`eth-tcp-host.py`, 262144 bytes (CRC-32 `15aff1b5` on the host and the board)
and 4 MiB (89.6 Mbit/s each way). The link negotiated **100 Mb/s** full duplex,
not 1000, with gigabit advertised by the driver: the cause (cable or switch
port) is not yet known. `eth-tcp-host.py --serial` works only when no terminal
holds the console port ([`RUNNING-TESTS.md`](RUNNING-TESTS.md) §7.1).

**Hardware** (2026-11-20, through CTest and OpenOCD; logs in
`workspace-records/hw-check/2026-11-20-*` of the `micro-os-plus-iii-smp2`
superproject):

| Board                                   | Result                                                                                                                  |
| --------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| Raspberry Pi 4 B                        | 22/22 (19 automatic + `eth-net`, `eth-tcp-server`, `usb_big_test`)                                                      |
| Raspberry Pi 3 B AArch64 / AArch32      | 15/15 each                                                                                                              |
| Raspberry Pi Zero 2 W AArch64 / AArch32 | 18/18 each (Wi-Fi and USB included)                                                                                     |
| Luckfox Lyra B                          | 21/21 (the USB tests driven from the PC)                                                                                |
| Pico 2                                  | 21/21                                                                                                                   |
| Pico (RP2040)                           | 20/20 on 2026-11-19 (not rerun in this round)                                                                           |
| Pi-Zero RP2350B                         | 14/14 (12 automatic + CDC-ACM + HID)                                                                                    |
| WeAct RP2350B + PSRAM                   | 12 automatic + `smp-test-nested-clock` (interactive, CTest-recorded); the two `hwd-manual` clock tests PASS on the UART |
| Nucleo-F411RE                           | 4/4                                                                                                                     |
| WeAct F411CE                            | 5/5                                                                                                                     |
| WeAct F412RE                            | 5/5                                                                                                                     |

The OpenOCD route (`-hwd`) is proven on every local board. The PSRAM
`smp-test-nested-clock_200`/`_250` cases remain manual: their clock reboot
drops the debug state, so the `RESULT` is read on the UART.

**2026-11-21, Pi 4 B, Pico 2 and Lyra:** Pi 4 B **22/22** (19 automatic,
plus `eth-net`, `eth-tcp-server` with `eth-tcp-host.py`, and `usb_big_test`
with `usb_test_host --big`); Pico 2 **21/21** (19 automatic, plus the CDC-ACM
and HID cases driven from the PC host); Luckfox Lyra **21/21** (17 automatic,
plus `smp_test6` and `smp_test7` with `usb_test_host` and the `y` delete
confirmation on the UART, and `smp_test_int3`/`_int4` with the key records
the PC forwarder sends); AArch32 Zero 2 W **18/18** (15 automatic, plus
`usb_test` with `send_file.py`, `wifi-tcp-server` with `wifi-tcp-host.py`,
and `wifi-net`), at a 15 MHz CMSIS-DAP JTAG clock; AArch64 Zero 2 W
**18/18** with the same set and clock; Pi-Zero RP2350B **14/14** (12
automatic, plus the CDC-ACM and HID cases driven from the PC host).

The upstream `nucleo-f411re`, `nucleo-f767zi`, `nucleo-h743zi` and
`raspberrypi-pico` platforms did not configure on the reference `smp` branch
(the Cortex-M port did not find the kernel through their xpacks path). On
2026-11-30 they configured, with the ports linked by `link-dependencies`, and
register 4 / 3 / 3 / 3 cases ([`TEST-List.md`](TEST-List.md) §8). On
2026-12-02, with the suite's third-party packages (`arm-cmsis-core` 5.4.0-7,
whose Cortex-M target was `xpack-3rd-party::arm-cmsis-core-cortex-m`), all four
build; they were not run (no board here). The package is now 5.4.0-8, with the
target `xpack-3rd-party::arm-cmsis-core-cortexm`; the SMP tests were adapted
to the renamed targets and the latest packages on 2026-12-19.
