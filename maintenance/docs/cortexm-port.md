# The Cortex-M port

*How `micro-os-plus-iii-cortexm` is built, what its seven boards are, and where
its SMP lives.*

This is one of the five architecture projects, beside `-aarch32`, `-aarch64`,
`-riscv` and `-posix-arch`. It is built the same way and from the same kernel,
and it was the first port here with boards on **both** sides of the SMP line:
three at `OS_NCPU=1` and four at `OS_NCPU=2` — and, on the RP2350 boards, with the line drawn per *test*
rather than per board.

---

## 1. What it is

```
micro-os-plus-iii-cortexm/
├── xcdl-package.jsonc                the port's targets (cores, QEMU cores)
├── CMakeLists.txt, meson.build       generated from it: xpm run xcdl-export
├── include/cmsis-plus/rtos/port/     upstream's port contract
├── include-m33/…/port/               the generic Cortex-M33 (SSE-200 CPUID/MHU)
├── include-rp2350/…/port/            os-c-decls.h, os-inlines.h: the SMP branch
├── include-rp2040/…/port/            the RP2040 (Cortex-M0+) variant
├── src/rtos/os-core.cpp              upstream: PendSV, SysTick, criticals
├── src/rtos/os-core-m33.cpp          the generic M33 core (SSE-200 CPUID/MHU)
├── src/rtos/os-core-rp2350.cpp       the same, plus the SMP branch
├── src/rtos/os-core-rp2040.cpp       the RP2350 core on the RP2040 (ARMv6-M)
├── src/semihosting-exit.cpp          strong _Exit() through SYS_EXIT
├── src/libc/getentropy.c             getentropy() for libstdc++
└── test/                             empty (.gitkeep), as upstream's

micro-os-plus-iii-devices-rp2xxx/     soc/rp2350, soc/rp2040: soc-rp2350, soc-rp2040
micro-os-plus-iii-devices-stm32f4/    soc/stm32f4xx: soc-stm32f411xe, soc-stm32f412rx

micro-os-plus-iii/tests/platforms/cortexm-<id>/   each board, in the kernel's tests
├── CMakeLists.txt       the tests it builds and how OpenOCD runs them
├── cmake/               definitions, the linked packages, board.cmake
├── include/, src/       the board code (pico2, pico also: glue/, usb/, qemu/)
├── device/              the linker scripts
├── openocd.cfg          the probe and the target
└── tests/               the board's own tests, tests.cmake
```

The boards' shared helpers (`hw_result.hpp`, `debug-host.h`, `syscalls.c`,
the common test end) are in the kernel's `tests/board-tests/cortexm/`.

| board | part | CPUs | tests |
|---|---|---|---|
| `nucleof411` | STM32F411RE, Cortex-M4F | 1 | 4 hwd — `mos-test1` + the 3 suites |
| `weactf411` | STM32F411CE, Cortex-M4F | 1 | 5 hwd — `mos-test1`, `spi-pipeline` + the 3 suites |
| `weactf412` | STM32F412RE, Cortex-M4F | 1 | 5 hwd — `mos-test1`, `uart-test1` + the 3 suites |
| `pico2` | RP2350, 2× Cortex-M33, 4 MB flash | **2** | 27 — 6 QEMU (`mps2-an500`), 21 hwd (4 of them `-ram`) |
| `pico2-rp2350b-psram` | RP2350B, 16 MB flash + 8 MB PSRAM | **2** | 18 — 3 QEMU (`mps2-an500`), 15 hwd (12 automatic + 1 interactive CTest + 2 `hwd-manual`) |
| `pico2-pizero` | RP2350B, 16 MB flash, Pi-Zero form factor | **2** | 14 — hwd only |
| `pico` | RP2040, 2× Cortex-M0+, 2 MB flash, 264 KB SRAM | **2** | 26 — 6 QEMU (`mps2-an385`), 20 hwd (4 of them `-ram`) |

The three STM32 boards are hardware-only (their platforms register no QEMU
case). The F412 could not run on QEMU's `netduinoplus2` in any case: it
emulates 128 KB of SRAM where the STM32F412 needs 256 KB (`_estack` at
`0x20040000`), and `uart-test1`'s DMA2 Stream 7 is not emulated.

On RP2350, `pico2` and `pico2-rp2350b-psram` build `-qemu` images on `mps2-an500 -cpu cortex-m7`
(`pico2`: `smp-test1`, `sc-test-ko`, `rtos-apis`, `mutex-stress`,
`cmsis-os-validator`, `fp-switch`; `pico2-rp2350b-psram`: `smp-test1`,
`sc-test-ko`, `fp-switch`). `pico2` also provides pure-RAM resident test targets
(`smp-mat-test-ram`, `rtos-apis-ram`, `mutex-stress-ram`, `cmsis-os-validator-ram`).
`pico` (RP2040) builds the same six `-qemu` images on `mps2-an385 -cpu cortex-m3`
(the generic M0 core, single-core) and the same four pure-RAM targets.
What each test does is in [`tests/TESTS-CATALOG.md`](tests/TESTS-CATALOG.md).

**Verified on 2026-11-20** with a clean rebuild: every QEMU case
(`cortexm-pico2` 6/6, `cortexm-pico` 6/6,
`cortexm-pico2-rp2350b-psram` 3/3, `2xcortex-m33` 4/4, `pico2-1cpu` 4/4,
`qemu-cortex-m0/m3/m4f/m7f` 3/3 each), and through CTest/OpenOCD on the
boards: Pico 2 21/21, Nucleo F411 4/4, WeAct F411 5/5, WeAct F412 5/5,
Pi-Zero RP2350B 14/14, the PSRAM board's 12 automatic tests, its interactive
`smp-test-nested-clock`, and the two `hwd-manual` clock tests. The OpenOCD route is now the only hardware route,
proven on every board; Pico (RP2040) was last run on 2026-11-19 (20/20).

The port also exports **generic QEMU cores** beside the board ones:
`micro-os-plus::iii-architecture-cortexm-qemu-m0`, `-m3`, `-m4f` and `-m7`
(with the legacy aliases `micro-os-plus::cortexm-qemu-m0`, `-m3`, `-m4f` and
`-m7`, and `micro-os-plus::cortexm-qemu` for the M7 core), plus
`micro-os-plus::iii-architecture-cortexm-qemu-m33`. The tests' `qemu-cortex-*`, `pico2-1cpu`
and `2xcortex-m33` platforms link them with the generic device in
`tests/device-qemu-cortexm`, at `OS_NCPU=1` (or `2` for `2xcortex-m33`).

### The three RP2350 boards

They are one piece of silicon and one set of board code. `pico2` owns all of
it — `src/`, `glue/`, `include/`, `usb/` and the three linker scripts — and
the other two `include` its `board.cmake` and then state only what differs.
That works because `CMAKE_CURRENT_LIST_DIR` is per **file**: every path that
file sets still resolves into *its* directory, not the includer's, so nothing
is copied and nothing is repeated.

| | `pico2` | `pico2-rp2350b-psram` | `pico2-pizero` |
|---|---|---|---|
| flash | 4 MB | 16 MB | 16 MB |
| UART | GPIO0/1 | GPIO12/13 | GPIO0/1 |
| LED | GPIO25 | GPIO25 | GPIO5 |
| arch define | `__ARM_ARCH_7EM__` | `__ARM_ARCH_7EM__` | **`__ARM_ARCH_8M_MAIN__`** |
| PSRAM | — | window 1 @ `0x11000000`, CS GPIO0 | — |
| probe | any CMSIS-DAP (no vid_pid pinned) @1000 | `0xc251:0xf001` @100 | `0x0416:0x5951` @2000 |

The arch define is the one that is not wiring. The M33 **is** ARMv8-M
Mainline, and the predecessor's Pi-Zero Makefiles said so, while every other
board on this silicon forces the v7E-M path. They select different branches of
the port headers, and the two have never been compared on the desk. Read a
result from `pico2-pizero` with that in mind.

Their test sets differ because the predecessor's did:

- all three carry `smp-test1`…`smp-test5`, `smp-mat-test`, `sc-test-ko`,
  `smp-test-ko`, and the two kernel-less probes `smp-test0` and `exc-test`
- `pico2` adds the two **USB gadget** tests, because both link the 4 MB script
- `pico2-rp2350b-psram` adds `smp-test-nested` and the three
  `smp-test-nested-clock` variants, which exist in the predecessor for the
  16 MB part alone

Not carried, deliberately: everything under `*-loader-*` and `*xip*` (they
need fixture images), the `mini-a` board (a USB-CDC console and a WS2812 in
place of the UART and the LED), and `smp-test-mini-a-usb-cdc-acm_agy` —
`main.cpp` and `Makefile` are byte-identical to the test that *is* carried.

### The RP2040 board

`pico` (Raspberry Pi Pico) is the `pico2` set brought one generation back,
with no Pico SDK. It has its own board code in `tests/platforms/cortexm-pico/` — the
RP2040 has its own register map, a 256-byte flash second stage (`boot2.S`,
copied as data) before the vector table at `0x10000100`, 26 IRQs, a 125 MHz
clock tree and 264 KB of SRAM — and its own SoC target, `soc/rp2040` in
`micro-os-plus-iii-devices-rp2xxx` (`micro-os-plus::soc-rp2040`). Its USB reuses pico2's TinyUSB, `cdc/` and
`hid/`, with only the address-, reset- and IRQ-carrying shim files of its own
(`usb/pico-shim/`, searched first; RP2040-E2 on).

| | `pico` |
|---|---|
| flash | 2 MB |
| UART | GPIO0/1, 115200 |
| LED | GPIO25 |
| IPI | SIO FIFO, `SIO_IRQ_PROC0` (15) / `SIO_IRQ_PROC1` (16) |
| probe | JTAGprobe `0x2e8a:0x000c`, SWD @15000 (`UOS_HW_ADAPTER_KHZ`) |

Its tests are `tests/platforms/cortexm-pico/tests/`, copied from the Pico 2's
and adapted: the RP2040
TIMER, reset bits and UART divisors, `exc-test` without UsageFault,
`smp-mat-test` at N = 80, B = 20, the onboard LED in place of the WS2812.
All 26 cases passed on 2026-10-13 (debug); in release, the 6 QEMU and the 18
non-USB hardware cases.

---

## 2. Where the SMP lives — the board, not the port

The design spec framed step 4 as *merging* pico2's dual-core core with the
STM32 boards. Reading pico2's core changed that, and the new shape is better:

**pico2's SMP is RP2350 silicon.**

| | |
|---|---|
| kernel lock | SIO **hardware spinlock 0**. Not LDREX/STREX: the RP2350 has no global exclusive monitor, so the architectural route does not work across the two cores. |
| IPI | the SIO **inter-core FIFO** on `SIO_IRQ_FIFO` (external IRQ 25). The handler drains the FIFO and pends its own core's PendSV. |
| CPU index | `SIO_CPUID`. |

The SIO spinlocks keep their state across a debugger reset and a re-flash, so
a run that ended holding spinlock 0 would leave the next image spinning at its
first critical section. The board's `boot.S` releases all 32 on core 0 before
anything can take one.

None of that is Cortex-M — it is one SoC's. In this layout that makes it board
code, exactly as the Lyra's GIC-400 SGI and the Pi's are board code. So
`cortexm` did not gain SMP by changing its ISA file; it gained SMP because a
board arrived that supplies a lock and an IPI.

Core 1 is launched through the bootrom FIFO handshake with its own MSP. Only
core 0 advances the RTOS clock; core 1's SysTick reschedules core 1 alone.

**High-resolution clock (`clock_highres`).** On RP2350 (`include-rp2350/`),
`clock_highres::has_hardware_counter()` returns `true` under SMP, reading the
64-bit hardware timer `TIMER0` at 1 MHz (`input_clock_frequency_hz() ==
1000000`) through its raw registers (`TIMERAWH`/`TIMERAWL`, a hi-lo-hi retry,
`port::timer0_us()`): lock-free and safe from both cores, which the latched
`TIMEHR`/`TIMELR` pair is not. `now()` counts from the kernel's tick origin
(`port::hr_base_us`), and `cycles_per_tick()` is in the same unit (1000 µs),
so `hrclock.now()` and the steady count its sleeps are measured against agree.
The SMP `SysTick_Handler()` on core 0 runs the ticks TIMER0 says are due since
that origin -- usually one, several after interrupts were masked (SysTick
latches one pending interrupt only, and lost 3-10 ms at the start-up), none
when SysTick runs a little fast -- so the kernel's clocks follow TIMER0 (fixed
on 2026-10-22; the Pico 2's `clock-test` checks it on the board).
`clock_highres::start()` ensures the timer peripheral is unreset and
configured. On generic Cortex-M and M33 (`include/`, `include-m33/`),
`has_hardware_counter()` returns `false`, safely retaining the SysTick phase
calculation.

**FPU context.** Both SMP port cores (`os-core-rp2350.cpp`, `os-core-m33.cpp`)
keep FPCCR.ASPEN and LSPEN **on**, on both cores (RP2350: core 0 in the
board's `boot.S`, core 1 in `port_smp_secondary_start()`; M33:
`m33_fpu_enable_stacking()` on each core). A thread that has used the FPU gets the
extended exception frame (s0–s15, FPSCR), and PendSV saves and restores
s16–s31 beside r4–r11 when EXC_RETURN says the frame is extended. Until
2026-09-26 both were off and PendSV saved no FP state, so two float threads
on one core, or one thread moved to the other core, saw each other's
registers. `tests/sources/fp-switch` is the test for it.

### Proof it is really in the image

Symbols from the linked `smp-test2-hwd`, not from the build log:

```
T port_cpu_id                       T SIO_IRQ_FIFO_Handler
T PendSV_Handler                    T SysTick_Handler
D os::rtos::port::scheduler::_smp_klock
T multicore::launch_core1(void (*)(), unsigned long)
b os::rtos::port::scheduler::core1_msp_stack

B os::rtos::port::scheduler::lock_state        size 2
B os::rtos::scheduler::os_idle_thread_core     size 8
```

`lock_state` is `state_t[OS_NCPU]` and measures **2** bytes;
`os_idle_thread_core` is `thread*[OS_NCPU]` and measures **8**. `OS_NCPU=2`
reached the scheduler.

---

## 3. Four port cores, and why they are not one

`src/rtos/os-core.cpp` is upstream's, single-core.
`src/rtos/os-core-rp2350.cpp` is the predecessor's pico2 core: **the same file
plus an `OS_USE_SMP_SCHEDULER` branch**, 91% identical by line. Its port
headers already handle every M profile — `__ARM_ARCH_6M__`, `7M`, `7EM`,
`8M_MAIN` — and every RP2350 reference in them is inside the SMP branch.
`src/rtos/os-core-m33.cpp` is the generic Cortex-M33 core, whose SMP branch
uses the SSE-200's `CPUID`/MHU instead of the RP2350 SIO; the harness's
`pico2-1cpu` and `2xcortex-m33` platforms link it.
`src/rtos/os-core-rp2040.cpp` is the RP2350 core brought to the RP2040's
Cortex-M0+ (ARMv6-M): a Thumb-1 context switch, PRIMASK critical sections (no
BASEPRI), no FPU, and the per-core FIFO IRQs; `pico` names it, with
`include-rp2040/` (the RP2040 TIMER for `clock_highres`).

So they *could* be one file. They are not, for a reason rather than an
oversight: **the three STM32 boards are hardware-proven on upstream's core.**
Moving them onto a different 748-line scheduler is a change that has to be
re-proven on the desk, not assumed — and the standing rule here is that adding
a board must not reach boards already tested.

A board therefore names the core it was proven with:

```cmake
set (UOS_BOARD_PORT_CORE    "src/rtos/os-core-rp2350.cpp")
set (UOS_BOARD_PORT_INCLUDE "include-rp2350;include")
```

`include-rp2350/` holds only the two headers that differ (`os-c-decls.h`,
`os-inlines.h`, with the SIO spinlock and `SIO_CPUID`). It is searched first,
and `os-decls.h`, the same code for both cores, comes from `include/`.

Defaults are upstream's, so a board that says nothing gets what the STM32
boards get. Merging the three is a later, explicit step.

**`pico2` forces `-D__ARM_ARCH_7EM__`** although the M33 is ARMv8-M, as the
predecessor's Makefiles did. The v7E-M path is the one that board was brought
up on; letting the compiler select `__ARM_ARCH_8M_MAIN__` would change the
scheduler under a working board.

---

## 4. What else became a board choice

Two things the port used to hard-code, because the boards disagree:

| | STM32F4 | pico2 |
|---|---|---|
| startup | the kernel's `micro-os-plus::iii-rtos` start-up, skipped when `OS_HAS_PORT_STARTUP` is set | its own `boot.S` + `interrupt-vectors.S` |
| trace backend | the kernel's `micro-os-plus::iii-rtos` trace back-ends | its own `trace-uart.cpp`, over the UART |

Both are named in each board's `UOS_BOARD_LIBS`. This is why the kernel splits
them out as separate targets in the first place.

---

## 5. `src/` and `glue/` on the RP2350 boards

pico2 is the only board whose sources split in two, and the split is read off
the predecessor's Makefiles, not invented:

| | |
|---|---|
| `src/` | `boot.S`, `interrupt-vectors.S`, `init-fini-stubs.c`, `clocks.cpp`, `led.cpp` — every Makefile listed them |
| `glue/` | `uart.cpp`, `rtos-glue.cpp`, `trace-uart.cpp`, `syscalls.c`, `multicore.cpp`, `psram.cpp`, `adc.cpp`, `ws2812.cpp` — the Makefiles disagree, one test at a time |
| `usb/` | TinyUSB and its two class drivers, for the two gadget tests |

Who takes what, and why:

- `smp-test5` defines its own `uart::` in `main.cpp`, so it must not also get
  the board's `uart.cpp`.
- `smp-test1` and `sc-test-ko` are **single-core**: no `multicore.cpp`.
- the four PSRAM tests take `psram.cpp`; the three `nested-clock` tests take
  `adc.cpp`; the CDC test takes `ws2812.cpp`.
- `smp-test0` has no RTOS at all, so no glue, no trace, no syscalls.

A glob over `src/` linked both copies and failed on duplicate definitions —
`uart::init()`, `uart::put_char()`, `HardFault_Handler`. Each board's
`tests/tests.cmake` composes them per test through the
`board_test_sources()` hook, which is the same hook the Lyra uses for the same
reason.

### TinyUSB, carried once

The predecessor kept two copies of TinyUSB, `src/usb-cdc/` and `src/usb-hid/`,
byte-identical apart from the one class driver each keeps. Here it is one tree
under `boards/pico2/usb/` carrying both classes, and only what genuinely
differs stays split — `tusb_config.h`, `usb_descriptors.c` and the class glue,
in `usb/cdc/` and `usb/hid/`.

`tusb_config.h` is why the per-test include directory has to come **first**:
TinyUSB includes it by plain name, and the two tests configure different
device classes. The images show it worked — the CDC image carries eight
`cdcd_*` symbols and no `hidd_*`, the HID image the reverse.

### Three facts that are per test, not per board

The RP2350 boards needed three hooks that no earlier board did. All three are
in the shared test loop, default to "the board's own answer", and are
therefore invisible to every board that does not use them:

| hook | what it decides | who uses it |
|---|---|---|
| `board_test_ncpu()` | how many CPUs **one** test runs on | `smp-test1`, `sc-test-ko` at `OS_NCPU=1` on a two-core board |
| `board_test_linker()` | a linker script instead of the board's | the four PSRAM tests |
| `board_test_options()` | compile options on the test's **own** sources | the four nested-interrupt tests |
| `BOARD_TEST_NO_KERNEL` | that a test compiles **no kernel at all** | `smp-test0`, `exc-test` |

The first replaced a mistake: `OS_USE_SMP_SCHEDULER` used to be a board-wide
define, and the predecessor's `smp-test1` (the single-core RTOS bring-up) and
`sc-test-ko` (the single-core kernel-object test) define it in no Makefile.
`uos_add_app()` derives the define from `NCPU`, so the hook is the whole fix.
`sc-test-ko` matters more than its name suggests: it is the only test on this
silicon that exercises the kernel's **non-SMP** branch.

The second is visible in the ELF. On `pico2-rp2350b-psram`, `smp-mat-test`
has 1.27 MB of `.bss` and a 128 KB heap at `0x11000000` — external PSRAM —
while `smp-test2`, on the same board, has everything at `0x20000000`.

The third is a build failure waiting for anyone who skips it. The nested tests
place their interrupt handlers in `.data` so the code runs from RAM instead of
XIP flash, and their Makefiles compiled `main.cpp` — only `main.cpp` — with
`-g0 -mlong-calls`. Both halves are load bearing: a call from flash to a
`.data` function is out of a Thumb `BL`'s reach, and GCC's location views
cannot describe a function whose section moved. Without it the assembler stops
with `Error: leb128 operand is an undefined symbol: .LVU59`.

### Two tests that compile no kernel

`smp-test0` and `exc-test` are the bare-metal probes that run *before* a
scheduler exists — `smp-test0` starts the second core itself and checks the
two can talk, `exc-test` asks whether exception **entry** works at all. Their
Makefiles list nine files and seven files, and not one is the kernel. Their
value is precisely that they run without one, so they are not to be rewritten
as RTOS tests.

Expressing that took a split in the port. `micro-os-plus::cortexm` is now the
**board** half — flags, include path, start-up, silicon support, all of it
true before any scheduler — plus the kernel and the ISA scheduler on top. The
board half is the platform's `micro-os-plus::board`: a test named in
`BOARD_TEST_NO_KERNEL` links that alone (`tests/board-tests/CMakeLists.txt`),
and the shared `uos_add_app()` grew a `NO_KERNEL` option that skips the kernel and `OS_NCPU`
— there is nothing there to configure. The base core target is `micro-os-plus::iii-architecture-cortexm` (legacy alias
`micro-os-plus::cortexm`), the name the upstream platform files link.

It is visible in the images: `smp-test0` and `exc-test` carry **zero**
`os::rtos` symbols and no `_Exit`, at 2.6 KB and 2.3 KB of text, where
`smp-test2` on the same board carries 145 and 21.7 KB.

A port that has no such test simply leaves `UOS_PORT_BARE_LIB` unset, and the
test loop refuses the request rather than quietly linking a kernel.

---

## 6. Running them

OpenOCD only, started by CTest. No GDB anywhere in this path, and nothing
redirected. In the configuration's build folder (`tests/build/<config>/`):

```sh
ctest -R '^cortexm-nucleof411-mos-test1-hwd$' --output-on-failure
ctest -R '^cortexm-pico2-smp-test2-hwd$' --output-on-failure
ctest -L hwd                                   # every hardware test of the board
ctest -L qemu                                  # the emulated ones
```

Each platform's `CMakeLists.txt` lists the OpenOCD commands of its run
(`uos_tests_add_openocd`, `tests/cmake/uos-tests-run.cmake`); the test's
semihosting exit ends OpenOCD and its `RESULT` line is the verdict.

The PSRAM board's OpenOCD runs at **100 kHz**: higher SWD clocks fail to
connect or halt it. Its `smp-test-nested-clock_200` and `_250` cases carry
the `hwd-manual` label — they need the potentiometer and `y` on the UART,
and their clock reboot drops the debug state, so their `RESULT` is read on
the UART rather than by CTest; `ctest -L hwd` skips them.

The STM32 boards: `init`, `reset halt`, program, `arm semihosting enable`,
`reset run`. Semihosting
must be enabled **before** the image runs — `os::trace::printf()` issues
`BKPT 0xAB`, which faults if the debugger is not listening for it.

The three RP2350 boards are different in two ways, both learned on the board
and both in each platform's OpenOCD commands:

- **`reset init`, not `reset`.** A bare reset does not re-run the RP2350
  bootrom/XIP setup, so the freshly programmed image never boots.
- **Resume `cm1` before `cm0`.** With `USE_SMP 0` the rp2350 target exposes
  two targets and `reset init` halts both, while a single `resume` resumes
  only the current one. A debug-halted core 1 will **not** boot from the
  software PSM reset `launch_core1()` issues — the launch then hangs forever
  waiting for the bootrom readiness word. Resuming `cm1` first leaves it in
  the bootrom core-1 launch loop, where it answers the FIFO handshake.

`pico` (RP2040) follows the same two rules, with `rp2040.core1` before
`rp2040.core0`, over SWD through the JTAGprobe. OpenOCD may log
`Failed to select multidrop rp2040.dap1` once core 1 is launched; it
re-examines the core and the run goes on.

Their console is their own UART, on whichever pins the board wires it to;
the run never opens it. The verdict also goes through semihosting, and the
test's exit ends OpenOCD. The `-ram` tests (Pico, Pico 2) load the image into
SRAM instead of programming the flash, verify it, start core 1 in the boot
ROM and core 0 from the image's vector table (VTOR, SP, PC).

---

## 7. Strong `_Exit()`

The same behaviour as the two A-profile ports, with this ISA's trap. The
kernel's `_Exit()` is weak, so `src/semihosting-exit.cpp` overrides it and
ends the run through semihosting `SYS_EXIT` rather than idling.

Nothing about the trap is written in this port. The kernel already ships
`cmsis-plus/arm/semihosting.h`, which selects `bkpt` from `__ARM_ARCH_7M__` /
`7EM` / `6M`, so this file calls its `report_exception()`. There is no
`semihosting.hpp` here: the AArch32 one exists because on A-profile the trap
depends on which OpenOCD *target type* drives the core (`cortex_a` → `SVC`,
`aarch64` → `HLT`), a choice that does not arise on Cortex-M.

Verified in the linked image:

```
080038f4 T _Exit          <- strong, overriding the kernel's weak one
  movs r4, #24            <- 0x18 = SYS_EXIT
  bkpt 0x00ab
  .word 0x00020026        <- ADP_Stopped_ApplicationExit
  .word 0x00020023        <- ADP_Stopped_RunTimeError
```

In `tests/board-tests/cortexm/hw_result.hpp` (the kernel's), tests report the verdict and exit using
`std::_Exit(0)` rather than `std::exit(0)`. In a multi-threaded RTOS environment,
`std::exit()` invokes `atexit` callbacks and executes C++ static object
destructors while threads remain active. When static intrusive containers (such
as `os::utils::double_list`) are destroyed while threads still hold list nodes,
an assertion failure occurs in `double_list::~double_list()` (`assert(empty())`).
Using `std::_Exit(0)` cleanly bypasses static destruction and directly invokes
the semihosting exit breakpoint.

The Cortex-M0+ (ARMv6-M) cannot read `DHCSR` from software, so on
`__ARM_ARCH_6M__` `src/semihosting-exit.cpp` and
`tests/board-tests/cortexm/debug-host.h` skip the "debugger attached" check; the
M4 and M33 builds are unchanged.


---

## 8. What is not done

- **A per-test hardware record is not kept here.** The latest results per
  board are in §1 and in [`tests/TESTS-CATALOG.md`](tests/TESTS-CATALOG.md)
  §10.
- **`sc-test-ko` is the pair's missing half, and it *is* carried.** Together
  with `smp-test-ko` it is the same ten kernel objects run single-core and
  cross-core, which makes it the closest thing this port has to a regression
  suite once a board is on the desk.
- **The other three pico2 trees.** `pico2-std` (Peterson's algorithm in
  software), `pico2-sdk` (the Pico SDK) and `pico2-sdk-min` (**byte-identical**
  port files to `pico2-sdk` — not a separate port). They differ from `pico2`
  in the kernel lock and nothing else, so each is a sibling board when wanted.
- **Merging the three port cores** (§3).
- **The rest of pico2's 36 application directories** — the XIP loaders and
  the `*xip*` set, which need fixture images, plus the `mini-a` board's own
  pair. None of them is about SMP.
