# Running the µOS++ IIIe tests

This guide is the single entry point for configuring, building and running the
tests: **all of them, one architecture, one board, or one selected case**. What
each test does is in [`TESTS-CATALOG.md`](TESTS-CATALOG.md), the complete matrix
of tests, folders and probes in [`TEST-List.md`](TEST-List.md), and how the
framework is built in [`TESTS-DEVELOPER-GUIDE.md`](TESTS-DEVELOPER-GUIDE.md).

Everything is driven from the kernel's test project, inside the SMP suite (the
superproject `micro-os-plus-iii-suite`, branch `smp` of
`dan-maio/micro-os-plus-iii-suite`, §1):

```text
micro-os-plus-iii-suite/rtos/tests/
```

Every test lives there: the portable ones in `tests/sources/`, the board code
and the board-only tests in `tests/platforms/<platform>/`. CTest runs
everything: QEMU and the host directly, the boards through OpenOCD (or `xfel`
for the MangoPi). No shell script is involved.

The commands use relative paths; the suite can live anywhere. The only
absolute paths involved are the external tools (compilers, QEMU, OpenOCD),
installed by xpm in `~/.local/xPacks/` and exposed through each
configuration's `build/<configuration>/xpacks/.bin`.

---

## 1. The suite

The kernel, the ports, the device packages and the third-party packages are
separate git repositories and xPacks, gathered as submodules of the SMP suite:

```text
micro-os-plus-iii-suite/           (branch smp)
├── rtos/                          micro-os-plus-iii (the kernel; tests/ inside)
├── targets/
│   ├── architectures/             cortexm, synthetic-posix (posix-arch),
│   │                              aarch32, aarch64, riscv
│   └── devices/                   bcm283x, rk3506, rp2xxx, stm32f4, storage;
│                                  upstream's qemu-cortexm and four
│                                  stm32*-cubemx (not used by these tests)
├── tests/sources/                 upstream's test sources (not used here)
├── helpers/                       upstream's maintenance helpers
├── external/                      arm-cmsis-core, arm-cmsis-rtos-validator,
│                                  chan-fatfs, libucontext, segger-rtt,
│                                  segger-system-view
└── 3rd-party/lwip/                lwip
```

To get it:
`git clone -b smp --recurse-submodules https://github.com/dan-maio/micro-os-plus-iii-suite.git`.

The packages reach the build folders the suite's way. At the suite's root,
`xpm run xpm-link-submodules` registers every submodule that is an xPack
(upstream's one-line action, `foreach-submodule.mjs --has-property=xpack -- xpm
link`) with `xpm link` (a
machine-wide entry in `~/.local/xPacks/<package>/.link`); in `rtos/tests`,
`xpm run link-dependencies --config <C>` links the packages a configuration
needs into `build/<C>/xpacks/` through those entries. The entries are global,
so **one suite is active on a machine at a time**: the one where
`xpm-link-submodules` ran last. `tests/scripts/check-links.sh` runs first in
every `setup` and `build` and stops when a link points into another checkout;
`tests/scripts/list-links.sh` shows where each dependency of each build folder
resolves (`linked` into the suite, or `store` for a released version).

The AArch and Cortex-M ports carry no tests (their `test/` folder holds only
`.gitkeep`, as upstream's Cortex-M port); `posix-arch` keeps upstream's two
`trace-*` programs. The device packages carry the chips' drivers.

## 2. One-time setup

```bash
cd micro-os-plus-iii-suite
xpm run xpm-link-submodules  # once, and whenever this suite becomes the active one
cd rtos/tests
xpm run install-all          # the "all" group (§4): host and emulated platforms
xpm run link-dependencies-all        # link their ports and device packages
xpm run install-boards       # the hardware-only boards, when you use them
xpm run link-dependencies-boards
```

Every group action also runs the project-level `link-dependencies`, which links
`@xpack-3rd-party/arm-cmsis-rtos-validator` and `@xpack-3rd-party/chan-fatfs`. The
CMake helpers and toolchain files are the project's own (`tests/cmake/`), as in the
suite.

A single configuration can be prepared instead:

```bash
xpm run install   --config <configuration>
xpm run link-dependencies --config <configuration>
```

A configuration is named `<platform>-cmake-<toolchain>-<debug|release>`, for
example `aarch64-rpi4b-cmake-gcc-debug` or `synthetic-posix-cmake-sys-release`; its
build folder is `tests/build/<configuration>/`, which also holds the
configuration's pinned xPack tools and the CMake cache with your `-D` settings
(the Wi-Fi credentials, for example). **Do not delete a build folder** to
"clean" it; if it was deleted, run `install` and `link-dependencies` again.

## 3. The commands of one configuration

| Command | What it does |
| --- | --- |
| `xpm run install --config <C>` | installs the configuration's pinned xPack tools |
| `xpm run link-dependencies --config <C>` | links the ports and device packages into `build/<C>/xpacks/` |
| `xpm run setup --config <C>` | CMake configure (`cmake -S . -B build/<C> -G Ninja …`) |
| `xpm run build --config <C>` | reconfigure, then `cmake --build build/<C>` |
| `xpm run test --config <C>` | `ctest` in `build/<C>`, without the board cases; does **not** build |
| `xpm run test-hwd --config <C>` | the board cases (`ctest -V -L hwd`), on the board configurations |
| `xpm run clean --config <C>` | removes the build outputs, keeps the tools and the cache |

Typical flow:

```bash
cd micro-os-plus-iii/tests
C=aarch64-rpi4b-cmake-gcc-debug
xpm run install   --config $C
xpm run link-dependencies --config $C
xpm run setup   --config $C
xpm run build     --config $C
xpm run test      --config $C
```

Some former names still work, as aliases of the new ones: `xpm run prepare`
(now `setup`) and the `native-cmake-*` configurations (now
`synthetic-posix-cmake-*`, the platform folder `platforms/synthetic-posix/`, as
in the upstream suite); an old configuration name has its own build folder
(`build/native-cmake-sys-debug/`). The former action names were removed on
2026-12-09, as upstream has no such aliases: use `link-dependencies` and
`link-dependencies-all` for `link-deps` and `link-deps-all`, the per-pair
actions of §4 (`test-<platform>-cmake-gcc`, `build-<board>-cmake-gcc`,
`test-synthetic-posix-cmake-<compiler>`) for `test-<platform>-cmake`,
`build-<board>-cmake` and `test-native-cmake-*`, `test-qemu-cortex-cmake-all`
for `test-cortex-cmake` and `test-qemu-cortex-latest`,
`test-synthetic-posix-cmake-all` for `test-synthetic-posix-cmake`, and the
groups of §4 for the other group names (`test-smp-cmake`,
`test-qemu-riscv-cmake`, …).

`install` and `link-dependencies` are needed once per configuration, or after the
build folder was deleted. After a change that failed to build, delete the
test's image before running it again: CTest otherwise runs the previous image.

## 4. Run everything, automatically

From `rtos/tests`. The groups are the suite's: `install-<group>`,
`link-dependencies-<group>`, `test-<group>`, `clean-<group>` and
`clear-<group>`, for the groups below. They are made from the lists in
`package.json` (`properties.configs-*`), so a group cannot name a configuration
that does not exist: `xpm run check-groups` verifies it.

| Group | Configurations (each with `-debug` and `-release`) |
| --- | --- |
| *(none)*: `install`, `test`, … | `synthetic-posix-cmake-sys` (`-gcc` on Windows), as in the suite |
| `-selected` | `synthetic-posix-cmake-gcc` (not on macOS), `-clang`, `qemu-cortex-m0`, `qemu-cortex-m7f`, `2xcortex-m33` |
| `-ci` | `synthetic-posix-cmake-gcc` (not on macOS), `-clang`, `qemu-cortex-m0`, `m3`, `m7f`, `2xcortex-m33` (the GitHub Actions set) |
| `-latest` | `synthetic-posix-cmake-gcc` (not on macOS), `-clang`, and every emulated platform (below) |
| `-all` | `synthetic-posix-cmake-sys`, GCC 11–14 (not on macOS), clang 16–19, and every emulated platform |
| `-boards` | the hardware-only boards (below); the groups only **build** them: `build-boards` |

The emulated platforms (`configs-emulated`) run their tests in QEMU without a
board: `qemu-cortex-m0`, `m3`, `m4f`, `m7f`, `2xcortex-m33`, `pico2-1cpu`,
`cortexm-pico`, `cortexm-pico2`, `cortexm-pico2-rp2350b-psram`, the AArch32 and
AArch64 Pi Zero 2 W and Pi 3 B, `aarch64-rpi4b`, `qemu-riscv32`, `qemu-riscv64`.
The hardware-only boards (`configs-boards`) are `aarch32-luckfox-lyra`, the
Cortex-M `cortexm-nucleof411`, `cortexm-pico2-pizero`, `cortexm-weactf411`,
`cortexm-weactf412`, `nucleo-f411re`, `nucleo-f767zi`, `nucleo-h743zi`,
`raspberrypi-pico`, and the RISC-V boards `riscv-ch32v307-evt`,
`riscv-mangopi-mq-pro`, `riscv-milkv-duo`, `riscv-pico2`,
`riscv-pico2-rp2350b-psram`, `riscv-visionfive2-lite`.

`test-<group>` runs `setup`, `build` and `test` for the `-debug` and then the
`-release` configuration of each member, and stops at the first failure. The
same actions exist for one pair: `install-<pair>`, `link-dependencies-<pair>`,
`build-<pair>` (`setup` and `build`), `test-<pair>`, `clean-<pair>`,
`clear-<pair>`, where `<pair>` is `<platform>-cmake-<toolchain>`, for example
`xpm run test-aarch64-rpi4b-cmake-gcc` or `xpm run build-riscv-milkv-duo-cmake-gcc`.

Two family actions, with the names and the matrix form of the upstream suite,
run one family in turn: `test-qemu-cortex-cmake-all` (QEMU Cortex-M0, M3, M4F
and M7F) and `test-synthetic-posix-cmake-all` (the native `-sys` configuration,
errors ignored except on macOS, then GCC 11 to 14, not on macOS, and clang 16 to
19).

The groups run no hardware case: the `test` of a configuration excludes the
`hwd` tests, and the boards are only built. Run a board with its `test-hwd`
(§6). `clear` empties a build folder but keeps its `xpacks/`; it also drops
the CMake cache, with the `-D` settings you gave (the Wi-Fi credentials, for
example).

## 5. All architectures and platforms

| Family | Platforms | Runs on |
| --- | --- | --- |
| AArch32 | `aarch32-rpi-zero-2w`, `aarch32-rpi3b` | QEMU `raspi3b`, and the board through OpenOCD |
| AArch32 | `aarch32-luckfox-lyra` | the board only, through OpenOCD |
| AArch64 | `aarch64-rpi-zero-2w`, `aarch64-rpi3b`, `aarch64-rpi4b` | QEMU `raspi3b` / `raspi4b`, and the board |
| Cortex-M QEMU | `qemu-cortex-m0`, `-m3`, `-m4f`, `-m7f` | QEMU MPS2 |
| Cortex-M SMP QEMU | `2xcortex-m33`, `pico2-1cpu` | QEMU SSE-200 (2 cores / 1 core) |
| Cortex-M boards | `cortexm-pico`, `cortexm-pico2`, `cortexm-pico2-pizero`, `cortexm-pico2-rp2350b-psram`, `cortexm-nucleof411`, `cortexm-weactf411`, `cortexm-weactf412` | QEMU where the board has an emulated variant, and the board through OpenOCD |
| Cortex-M upstream | `nucleo-f411re`, `nucleo-f767zi`, `nucleo-h743zi`, `raspberrypi-pico` | upstream's platforms (see the catalogue, §10) |
| RISC-V QEMU | `qemu-riscv64`, `qemu-riscv32` | QEMU `virt` (RV64GC; RV32IMAC without an FPU) |
| RISC-V boards | `riscv-milkv-duo`, `riscv-pico2`, `riscv-pico2-rp2350b-psram`, `riscv-visionfive2-lite`, `riscv-mangopi-mq-pro`, `riscv-ch32v307-evt` | the board: OpenOCD (vendor forks for the Pico 2 boards and the CH32V307) or `xfel` (MangoPi) |
| POSIX host | `synthetic-posix-cmake-sys`, `synthetic-posix-cmake-gcc*`, `synthetic-posix-cmake-clang*` | the PC, as a process |

Each platform has a debug and a release configuration. The board and QEMU
releases use `MinSizeRel`; the native releases use `Release`.

## 6. Select one test, a label, or a board

Inside a configuration's build folder, CTest is a normal CTest folder. Every
test is a case named `<platform>-<test>-<variant>`:

| Variant | Label | What runs it |
| --- | --- | --- |
| `-host` | `host` | the native test program on the PC (POSIX port) |
| `-qemu` | `qemu` | QEMU, with semihosting; plus its SD-image fixtures |
| `-hwd` | `hwd` | the board, through OpenOCD or `xfel` (section 7) |
| `-hwd` by hand | `hwd-manual` | the board, run explicitly; excluded from `-L hwd` |
| `-hwd-reset` | `hwd-reset` | the reset fixture before an AArch hardware case (CTest adds it) |

The upstream platforms name their cases `<platform>-<suite>-test`.

```bash
cd micro-os-plus-iii/tests
C=aarch64-rpi3b-cmake-gcc-debug

ctest --test-dir build/$C -N                      # list
ctest --test-dir build/$C -L qemu                 # all QEMU cases
ctest --test-dir build/$C -L hwd                  # all board cases, one after another
ctest --test-dir build/$C -L host                 # all POSIX host cases
ctest --test-dir build/$C -R '^aarch64-rpi3b-smp_test0-qemu$' -V
ctest --test-dir build/$C -E 'smp_test2'          # exclude by name
ctest --test-dir build/$C --rerun-failed          # only what failed
```

`-R`, `-E` and `-L` are regular expressions; **anchor** the full name with
`^…$` when selecting one case. `ctest -j N` can run independent QEMU and host
cases in parallel; hardware cases are `RUN_SERIAL` and stay one at a time.

The configuration's `test` action excludes hardware (`ctest -V -LE hwd`): on a
mixed board configuration it runs the QEMU cases, and `test-hwd` runs the
board cases. Hardware-only configurations run their unattended `hwd` set as
`test`; on the Lyra and the Pi-Zero RP2350B it skips the PC-driven cases,
which `test-hwd` includes.

## 7. Hardware tests

A board case is a CTest case too. CTest starts OpenOCD with the board's
configuration (`tests/platforms/<platform>/`), OpenOCD loads the image, the
test runs, and its semihosting `SYS_EXIT` ends OpenOCD. The `RESULT:` line is
the verdict, as for QEMU.

### 7.1 The serial console is yours

The board's UART is never opened by a test run: watch it in your own terminal
(`tio`, `picocom`), preferably by its fixed name in `/dev/serial/by-id/` (the
`ttyACM` numbers change with every replug).

A serial port delivers each byte to one reader only. A host script that reads
the console itself (for example `eth-tcp-host.py --serial <port>`) sees nothing
while a terminal holds the port: close the terminal first, or give the script
the board's address instead. Verified on 2026-11-30 with the Pi 4 B
`eth-tcp-server`: with `tio` open, `--serial` never saw the
`TCP server ready` line; with `tio` closed it found the address and passed.

### 7.2 Probes and environment

| Variable | Kind | What for |
| --- | --- | --- |
| `PROBE` | environment | the Pi Zero 2 W and Pi 3 B probe: `jlink` (default), `olimex`, `cmsis-dap` |
| `UOS_HW_ADAPTER_SERIAL` | environment | which CMSIS-DAP probe, by serial number, when several are connected |
| `UOS_HW_ADAPTER_KHZ` | environment | the JTAG/SWD clock (slower for long wires; 10000–15000 on the Pi 4 B) |
| `UOS_VF2_PROBE` | CMake cache (`-D`) | the VisionFive 2's probe: `daplink` (default) or `picoprobe` |
| `UOS_RISCV_PICO_OPENOCD` | CMake cache (`-D`) | the Raspberry Pi OpenOCD for the RISC-V Pico 2 boards |
| `UOS_RISCV_WCH_OPENOCD` | CMake cache (`-D`) | the WCH OpenOCD for the CH32V307 |
| `UOS_MQPRO_RESET` | environment | `1`: `xfel reset` after a MangoPi test (normally not, see 7.4) |

The probes and the boards, as used on the bench (the probe each `.cfg` expects
is also in [`TEST-List.md`](TEST-List.md)):

| Platform | Probe | Notes |
| --- | --- | --- |
| `aarch64-rpi4b` | CMSIS-DAP ("JTAG probe on Pico") | slow image load; the Ethernet tests need the cable, `usb_big_test` the USB-C port |
| `aarch32-` / `aarch64-rpi-zero-2w`, `-rpi3b` | `PROBE=cmsis-dap`, `olimex` or J-Link | the SD card must boot the port's width (`arm_64bit=0`/`1`) |
| `aarch32-luckfox-lyra` | WCH-Link (CMSIS-DAP) | beside other CMSIS-DAP probes, select it with `UOS_HW_ADAPTER_SERIAL`; its USB tests use the USB1 port |
| `cortexm-pico`, `cortexm-pico2` | Raspberry Pi Debug Probe | the `-ram` variants load to RAM |
| `cortexm-pico2-pizero` | XV-Link CMSIS-DAP | |
| `cortexm-pico2-rp2350b-psram` | generic CMSIS-DAP (`c251:f001`) | 100 kHz in `openocd.cfg`; when neither core can be examined, rescue-reset it: `openocd -c "set RESCUE 1" -f openocd.cfg -c init -c shutdown` |
| `cortexm-nucleof411`, `-weactf411`, `-weactf412` | ST-LINK / WCH-Link | the F412's console is USART1 (PA9/PA10), not the ST-LINK's port |

### 7.3 Reset fixtures

Every AArch hardware case has a `<test>-hwd-reset` fixture: the Pi's PM
watchdog or the RK3506 global reset runs in its own OpenOCD session, then the
board is allowed to boot. If the reset session cannot reach the board, the
test is not run. Cortex-M boards reset through their OpenOCD configuration and
need no separate fixture.

### 7.4 The RISC-V boards

Each RISC-V board needs to be ready and needs its loader:

| Board | Ready | Loader |
| --- | --- | --- |
| Milk-V Duo | booted from its SD card with the minimal `fip.bin` | the xPack OpenOCD; the attach is retried (Sipeed probe) |
| Pico 2, WeAct RP2350B | powered | the Raspberry Pi OpenOCD fork, found under `~/.pico-sdk/openocd/` or set with `UOS_RISCV_PICO_OPENOCD`; the RP2350B is switched to its RISC-V cores first when needed. Without it the configure warns and falls back to the xPack OpenOCD, which cannot drive the RISC-V cores |
| VisionFive 2 Lite | at the U-Boot prompt | the xPack OpenOCD, probe `UOS_VF2_PROBE` |
| MangoPi MQ-Pro | in FEL mode (microSD card out; OTG cable to the PC) | `xfel` (`platforms/riscv-mangopi-mq-pro/cmake/xfel-run.cmake`; the verdict comes from the RTC). Each test returns to FEL itself; no `xfel reset` (it leaves FEL on this board) unless `UOS_MQPRO_RESET=1` |
| CH32V307V-EVT | powered, WCH-LinkE in RISC-V mode | the WCH OpenOCD fork, `UOS_RISCV_WCH_OPENOCD` (built with `platforms/riscv-ch32v307-evt/openocd-wch/build-openocd-wch.sh`); the flash is programmed and read back first |

Two probes with the same VID:PID (the Pico 2's Debug Probe and the VF2's JTAG
probe on a Pico): `UOS_HW_ADAPTER_SERIAL` picks one.

The VisionFive 2 and MangoPi Wi-Fi tests are built only when their firmware
file is present (`fmacfw_8800d80_u02.bin`, `rtw8723d_fw.bin`); the configure
says so when it is missing.

### 7.5 Tests that need the PC

Some tests need the PC's side during the run. Where the test's host side is
started by the run itself, nothing else is needed: `cmake/uos-hwd-host.py`
starts the test's host script once the test's USB device has enumerated anew
(never a device left by an earlier run), and a host side that fails fails the
test. That is the case for the RISC-V USB tests
(`platforms/riscv-pico2/usb-host.py cdc|hid`, the VF2's `usb-file-host.py`,
the CH32V307's `usb-stream-host.py`) and the RAM-disk tests (the VF2's
`smp-net-ram-disk` and `vf2-wifi-ram-disk`, the MangoPi's `wifi-ram-disk`),
which find the board on the LAN by its beacon.

For the others, start the host tool from a second terminal while the test
waits; the test folder's README says which and when:

| Test | Host side |
| --- | --- |
| Pi 4 B `eth-tcp-server` | `platforms/aarch64-rpi4b/tests/eth-tcp-server/eth-tcp-host.py <address>` (see [`RPI4B-TESTS-HOWTO.md`](RPI4B-TESTS-HOWTO.md) §5a) |
| Pi 4 B `usb_big_test` | `usb_test_host --big` |
| Zero 2 W `wifi-tcp-server` | `wifi-tcp-host.py`, next to the test |
| Pi 3 B `eth-tcp-server` | `platforms/aarch64-rpi3b/tests/eth-tcp-server/eth-tcp-host.py <address>` (see `platforms/aarch64-rpi3b/net/README.md`) |
| Zero 2 W `usb_test` (the Pi 3 B has no hardware case) | `send_file.py`, next to the test |
| Pico 2 / Pi-Zero CDC-ACM and HID | the PC host app (`Cafe:4013` serial, `Cafe:4012` HID; `host/kbd_forward` for HID) |
| Lyra `smp_test_int3`, `smp_test_int4` | `host/kbd_forward` |
| Lyra `smp_test7` | `usb_test_host --big`, and `y`/`n` on the UART |

### 7.6 Manual cases

The PSRAM 200/250 MHz clock tests (`smp-test-nested-clock_200`, `_250`, label
`hwd-manual`) need the potentiometer and `y` on the UART, and their clock
reboot drops the debug and semihosting state, so CTest cannot read their
verdict. Run them explicitly and read `RESULT` on the UART:

```bash
ctest --test-dir build/cortexm-pico2-rp2350b-psram-cmake-gcc-debug \
      -R '^cortexm-pico2-rp2350b-psram-smp-test-nested-clock_200-hwd$' -V
```

## 8. Wi-Fi tests

The Wi-Fi cases need the access point's SSID and passphrase in the build
cache. Pass them at configure time (they stay in `CMakeCache.txt`, never in
git):

```bash
cd micro-os-plus-iii/tests
cmake -S . -B build/aarch64-rpi-zero-2w-cmake-gcc-debug \
      -D WIFI_TEST_SSID='<ssid>' -D WIFI_TEST_PASS='<passphrase>'
xpm run build --config aarch64-rpi-zero-2w-cmake-gcc-debug
ctest --test-dir build/aarch64-rpi-zero-2w-cmake-gcc-debug -R wifi -V
```

Without `WIFI_TEST_SSID`, `wifi-net` stops after the scan and cannot pass. The
same two variables serve the RISC-V Wi-Fi tests.

## 9. The runtime differences

- **AArch32 / AArch64 QEMU**: CTest runs `qemu-system-aarch64` directly.
  AArch32 on `raspi3b` boots through a small AArch64 → AArch32 shim
  (`shim8.img`), built with the configuration's `aarch64-none-elf-gcc`.
- **AArch hardware**: CTest runs OpenOCD with the board configuration and
  `cmake/uos-hwd.tcl` (halt, semihosting, pre-load, `load_image`, resume).
- **Cortex-M QEMU**: `qemu-system-arm` with `--semihosting-config`.
- **Cortex-M hardware**: OpenOCD programs, resets, enables semihosting, then
  resumes; the commands are in the platform's `CMakeLists.txt`.
- **RISC-V**: QEMU `virt` for `qemu-riscv*`; OpenOCD or `xfel` for the boards
  (7.4).
- **POSIX**: CTest runs the host executable directly; the "CPUs" are host
  threads.

## 10. Troubleshooting

| Symptom | Cause / fix |
| --- | --- |
| `No tests were found!!!` | the action used `-LE hwd` on a hardware-only board: use its `test` or `test-hwd`, or `ctest -L hwd` |
| `… is not linked into this build folder` | run `xpm run link-dependencies --config <C>` (after a build folder was deleted, `install` first) |
| `there is no development link for package …` | the package is not registered: `xpm run xpm-link-submodules` at the suite's root (the Pico SDK has no submodule: its configurations use the installed release) |
| `check-links: … points to …` | another checkout is the active suite: `xpm run xpm-link-submodules` here, then `link-dependencies` |
| a board test waits for ever | check the UART; some tests are PC-driven or need `y`; see the folder's README |
| a host script with `--serial` never sees the board | a terminal holds the port (7.1): close it, or give the address |
| OpenOCD cannot connect / `CMSIS-DAP command mismatch` | replug the probe, power-cycle the board, or lower `UOS_HW_ADAPTER_KHZ` |
| `smp_test_int2` looks stuck at `malloc_memory_resource()` | normal; the test takes about two minutes |
| VS Code xPack task still uses an old action | reload the VS Code window after `tests/package.json` changes |
| `ctest -R name` matches nothing | anchor the full name: `-R '^<platform>-<test>-<variant>$'` |

## 11. Results

The last recorded runs are in [`TESTS-CATALOG.md`](TESTS-CATALOG.md) §10. The
logs of the alignment rounds (`hw-check/<date>/`, `step*-check/`) and the
list of known flaky tests (`baseline-2026-11-17/BASELINE.md`) are kept in the
`workspace-records/` folder of the `micro-os-plus-iii-smp2` superproject, not
in this repository.

## 12. Quick reference

```bash
cd micro-os-plus-iii/tests

# one configuration
xpm run install   --config C
xpm run link-dependencies --config C
xpm run setup   --config C
xpm run build     --config C
xpm run test      --config C        # no board
xpm run test-hwd  --config C        # the board

# all automatic groups
xpm run test-all

# one platform, debug + release
xpm run test-<platform>-cmake-gcc

# one CTest case
ctest --test-dir build/C -R '^<case>$' -V

# only the board cases
ctest --test-dir build/C -L hwd -V
```
