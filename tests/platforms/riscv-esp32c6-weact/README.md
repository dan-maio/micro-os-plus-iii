# riscv-esp32c6-weact

The tests of **µOS++ III** on the **WeAct Studio ESP32-C6-A** board (Espressif
ESP32-C6, its high-performance RV32IMAC core), without ESP-IDF or FreeRTOS:
the RISC-V GCC only. The Wi-Fi tests use Espressif's binary Wi-Fi libraries
and some ESP-IDF sources, compiled unchanged, with µOS++ as their operating
system.

This folder is a test **platform** of the kernel's `tests/` harness, like
the other RISC-V boards (Milk-V Duo, Pico 2, CH32V307, ...). The kernel's
shared suites run on it, beside the board's own tests.

The chip support is the device package
**`@micro-os-plus/micro-os-plus-iii-devices-esp32`** (its registers, clocks,
flash, UART, USB serial, linker scripts, and the Wi-Fi and FatFs support with
the ESP-IDF files it needs); the chip facts found on the way are in that
package's `docs/ESP32-C6.md`. This folder holds what is the board's: the
LED, the console, the banner, the start-up order, and the tests.

## Layout

```text
tests/platforms/riscv-esp32c6-weact/      this folder (the board)
├── cmake/                  board.cmake (the board's facts and flags, the
│                           device package's linker script), artefacts.cmake
│                           (the tests and how they run)
├── include/                riscv-board.hpp (CLINT, time base), board.hpp,
│                           uart.hpp (the banner names), led.hpp
├── src/                    board.cpp (the start-up order), led.cpp
│                           (WS2812), banner.cpp
├── tests/                  the board's tests, tests.cmake
│   ├── wifi-scan/          the scan + join test, wifi-credentials.h
│   │                       (git-ignored) and its .example
│   ├── wifi-echo/          the TCP/IP test with the PC
│   ├── fs-test/            FatFs on the flash's second half
│   └── clock-test, ...     the generic RISC-V tests, shared with the
│                           Milk-V Duo (links to ../../riscv-milkv-duo/tests)
├── openocd.cfg             Espressif OpenOCD, built-in USB Serial/JTAG
└── scripts/wifi-host.py    the PC's side of the Wi-Fi tests

micro-os-plus-iii-devices-esp32/          the device package (xpm link)
├── soc/esp32c6/            include/ (esp32c6.hpp registers, esp32c6-clock,
│                           esp32c6-uart, flash, usb-serial), src/,
│                           linker-scripts/ (linker.ld, linker-flash.ld,
│                           linker-wifi.ld)
├── wifi/esp32c6/           the Wi-Fi adapter: OS table, hardware, chip
│                           set-up, lwIP port
├── cmake/esp32c6-wifi.cmake   the Wi-Fi and FatFs support, include()d by
│                           tests/tests.cmake
└── third_party/esp-idf/    the ESP-IDF 6.1.1 files the build uses
```

## What the ESP32-C6 needed

| Subject | ESP32-C6 | Where |
|---|---|---|
| Timer and software interrupt | A real **CLINT** at `0x20001800`: MSIP, MTIMECTL, 64-bit MTIME and MTIMECMP. The port's CLINT path runs unchanged; MTIMECTL's counter and interrupt enables are set by the board | `include/riscv-board.hpp`, `src/board.cpp` |
| `mtvec` | **Vectored mode only**, base aligned to 256 bytes | the port: `RISCV_MTVEC_VECTORED` |
| Interrupt controller | **INTPRI** at `0x600C5000`; the ROM's `esprv_intc_*` program a block that does not deliver on this chip | device package: `wifi/esp32c6/wifi-hw.cpp` |
| Watchdogs | TG0, TG1, RTC and super watchdog run after reset | stopped by OpenOCD's reset and again by the board's start-up |
| Clock | **160 MHz** from the BBPLL, brought up in ESP-IDF's order (modem clock-gate preinit, regulators, calibration); MTIME counts the CPU clock, so `TIMEBASE_HZ` = 160 MHz | device package: `soc/esp32c6/src/clock.cpp` (`clock_to_pll_160()`) |
| Console | **UART0**, GPIO16/17, 115200 8N1 from the crystal, through the board's USB-UART bridge; copied to semihosting | device package: `soc/esp32c6/src/uart.cpp` |
| LED | the **WS2812** RGB LED on GPIO8, dedicated GPIO, timed with the cycle counter | `src/led.cpp` |
| Memory | 0x40800000, 320 KiB (the starter's window), or 441 KiB with flash images; the ROM's area (0x4086E610 and up) is not touched | device package: `soc/esp32c6/linker-scripts/` |
| Flash | code or constants at 0x42400000 (flash offset 0x400000), mapped by the board's MMU code; CTest programs that part | device package: `soc/esp32c6/src/flash.cpp`; `cmake/artefacts.cmake` |
| The kernel | no change: only the platform is added (this folder and two xpm configurations in `tests/package.json`) | |

## ESP-IDF files

The build takes nothing from an ESP-IDF installation: the ESP-IDF files it
uses (the Wi-Fi, PHY and coexistence libraries, ROM linker scripts, chip
set-up sources, WPA supplicant, lwIP, FatFs, their headers and licences) are
in the device package's `third_party/esp-idf/`; see its README.

Running the tests still needs Espressif's OpenOCD (`openocd-esp32`, a tool,
not part of the build).

## Settings kept from the starter's Makefile

`cmake/board.cmake` carries the starter's settings:
- ISA `-march=rv32imac_zicsr_zifencei`, ABI `-mabi=ilp32`, code model `-mcmodel=medlow`.
- Code generation: `-fno-common -fno-pic -fno-pie`, `-ffunction-sections -fdata-sections`, `-g3`.
- Warnings: `-Wall -Wextra -Werror`. ESP-IDF's sources are compiled without `-Werror`.
- Linking: `-nostartfiles -static -Wl,--gc-sections`.

The default linker script keeps the starter's memory: 320 KiB from `0x40800000`, an 8 KiB stack at the top.

The starter's compiler, `riscv32-unknown-elf-gcc`, is replaced by the xPack `riscv-none-elf-gcc` 15.2, the harness' toolchain. Its default multilib is the same `rv32imac/ilp32`.

Some settings are not taken:
- `-ffreestanding`, `-fno-builtin`, `-nostdlib`: the kernel needs newlib and libstdc++.
- `-std=c11`: the harness sets the language standards.
- `-O2`: the configuration's build type sets the optimisation.

## The tests

| Test | What it checks |
|---|---|
| `board-basics` | no kernel: the clock (PLL, 160 MHz), MTIME against the system timer, the watchdogs off, the LED |
| `clock-test`, `clock-catchup`, `exc-test`, `mos-test1`, `mutex-ceiling-test`, `sc-test-ko`, `semihosting-test`, `smp_test0`, `smp-test1` | the port's generic RISC-V tests, shared with the Milk-V Duo |
| `smp-mat-test` | blocked vs. classical LU solve, N = 250; the input matrix is generated at compile time into flash |
| `blinky`, `fp-switch`, `mutex-stress`, `instrumentation`, `rtos-apis`, `cmsis-os-validator` | the kernel's shared suites |
| `wifi-scan` | Wi-Fi stages 1 and 2: scan, then WPA2-Personal join |
| `wifi-echo` | Wi-Fi stage 3: join, DHCP (lwIP), TCP/UDP exchange with the PC |
| `fs-test` | a FAT filesystem on the flash's second half: 5 files written, read back and hash-checked, listed, then deleted or kept as the user answers |

### The filesystem test

The 8 MB flash is split in two halves. The first is for code: the flash's
original firmware below 0x400000, then the flash images' code part at
0x400000–0x4FFFFF. The second holds the filesystem: ChaN's FatFs (R0.16,
ESP-IDF's copy, compiled unchanged; `tests/fs-test/ffconf.h`) on
0x500000–0x7FFFFF, 3 MB, 768 sectors of 4 KB, one flash erase sector each.
`flash::erase_sector()` and `flash::write_data()` refuse anything below
0x500000.

1. Flash self-test on the last sector: erase, check 0xFF, program across
   page boundaries, read back.
2. Mount; format (FAT, no partition table) when there is no filesystem.
3. Files kept by an earlier run: their SHA-256 checked against the expected
   content.
4. `FILE1.BIN`..`FILE5.BIN`, 5120 bytes each of pseudo-random content:
   written, read back, SHA-256 of both compared.
5. The files listed, with the free space.
6. The question `delete all files? press y or n (60 s; no answer: n)`. The
   key is read from the C6's USB serial port (`/dev/ttyACM0`, where the log
   also appears) and from the "UART" connector. `y` deletes everything on
   the filesystem, files kept from earlier sessions and folders included,
   and the test then requires it to be empty; `n`, or no key within 60 s,
   keeps the files for the next run.

Under CTest with nobody at the terminal the run waits the 60 s and keeps
the files.

### The Wi-Fi tests

The network's name and password go in `tests/wifi-scan/wifi-credentials.h`,
which git ignores; copy `wifi-credentials.h.example` and fill it in. Without
the file the Wi-Fi tests fail with "no network configured".

`wifi-echo` runs with the PC: CTest starts `scripts/wifi-host.py exchange`
beside the board's session (the harness' `HOST_COMMAND`). The PC must be on
the same LAN as the access point.
1. The board joins, takes its address by DHCP and broadcasts
   `ESP32C6-WIFI <ip> 5000` on UDP 5001.
2. The PC finds it (beacon, or its MAC after a ping of the local /24) and
   sends 200 random TCP blocks and 200 numbered UDP datagrams to the board's
   echo on port 5000, comparing everything that comes back.
3. The PC sends a text message (`--message`, default `hello!`) with its
   own address to the board's control port (UDP 5002):
   `ESP32C6-MSG ip=192.168.1.73 hello!`. The board confirms it, pings the
   PC 5 times (ICMP echo on an lwIP raw netconn, at least 4 replies
   needed), and at the end of the test prints both on its UART log:
   `wifi-echo: message from the PC: "hello!"`, then the ping lines and
   summary, as `ping` prints them.
4. The PC reports its counts to the board (UDP 5002); the board checks them
   against its own and answers. Both verdicts must be PASS.

The script also runs alone, e.g. `scripts/wifi-host.py exchange --board
192.168.1.100` against a running board, or `scripts/wifi-host.py beacon`.

## Build

From the kernel's `tests/` folder, as for every platform:

```sh
xpm run install
xpm run link-deps --config riscv-esp32c6-weact-cmake-gcc-debug   # the port and the device package
xpm run prepare --config riscv-esp32c6-weact-cmake-gcc-debug
xpm run build --config riscv-esp32c6-weact-cmake-gcc-debug       # or ...-release
```

`link-deps` needs `micro-os-plus-iii-riscv` and
`micro-os-plus-iii-devices-esp32` linked in the xpm store (`xpm link` in
each of them).

The images are written to `build/riscv-esp32c6-weact-cmake-gcc-<type>/platform-bin/port-tests/test/`.
An image with a flash part is also split into `<elf>.flash.bin` and `<elf>.ram.elf`.

## Run on the board

The board must be connected by its **USB** connector, the ESP32-C6's own USB Serial/JTAG, not the "UART" one. Espressif's OpenOCD is the one ESP-IDF installs; the xPack OpenOCD has no ESP32-C6 target.

```sh
xpm run test-hwd --config riscv-esp32c6-weact-cmake-gcc-debug   # ctest -L hwd, one test at a time
```

Each test goes through these steps:
1. OpenOCD runs `reset halt`, which also stops the watchdogs.
2. For an image with a flash part (`wifi-scan`, `wifi-echo`, `smp-mat-test`):
   `program_esp <elf>.flash.bin 0x400000 verify`, then `reset halt` again.
   Flash below 0x400000 (the original firmware) is never written.
3. It runs `load_image` with the ELF (or `<elf>.ram.elf`), writing it into SRAM.
4. It runs `arm semihosting enable`, then `resume 0x40800000`.
5. The output and the `RESULT:` line reach OpenOCD over semihosting.
6. The test's exit ends OpenOCD.

Run a test through CTest, not by loading the RAM part by hand: without the
flash part written, the image runs against whatever the flash held before.

## Status (2026-12-13)

- **Builds:** all 20 test images, debug, with `-Werror`. A fresh build
  passes with no ESP-IDF installed (`/opt/esp-idf` removed): every ESP-IDF
  file comes from `third_party/esp-idf/`.
- **On the board, debug:** all 20 tests passed in one CTest run at 160 MHz
  (410 s), built without ESP-IDF installed. That includes `wifi-scan`,
  `wifi-echo` (with the PC: TCP/UDP echo, the message and the 5 pings),
  `smp-mat-test` (constants in flash) and `fs-test` (answer `y`: all
  files deleted).
- **Wi-Fi:**
  - `wifi-scan`: about 15 networks seen; WPA2-PSK join to the test network.
  - `wifi-echo`: DHCP lease in 0.1–2.3 s, every TCP byte back intact
    (~145 KB each way, 56–439 KiB/s each way), 0–1 of 200 UDP datagrams
    lost, median round trip 1.1 ms; the board's 5 pings to the PC answered
    in about 2 ms.
- **`fs-test`:** passed on the board with each answer: `y` (every file
  deleted, earlier sessions' included; an empty filesystem after), `n` and
  no answer (files kept; the next run found all 5 with their hashes
  matching). Formatting 3 MB takes about 0.13 s; a 5 KB file about
  0.13–0.18 s to write (5–6 sectors erased and programmed), a sector erase
  12–18 ms.
- **Fixed on the way:** a join right after a run that ended associated was
  refused (reason 2): the join now retries, and the tests leave the network
  at the end. A flash erase seemed to time out: the controller holds the
  command until the flash is idle (`WAITI_EN`). The y/n key was not read:
  the terminal was on ttyACM, now read too.
- **On the board, release (`MinSizeRel`):** 19 of 20 tests passed in one
  run (Wi-Fi, `smp-mat-test` and `fs-test` included). `clock-catchup` timed
  out once: during its banner the C6 dropped off USB (only the C6, not its
  hub) and OpenOCD read a power-on reset (cause 1), so the test never
  reported. Run again alone it passed 3 of 3; the code running before and
  during the banner is the same as in the debug build, which passed.

