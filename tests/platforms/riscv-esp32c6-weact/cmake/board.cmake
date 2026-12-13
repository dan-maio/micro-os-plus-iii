# -----------------------------------------------------------------------------
# board.cmake -- WeAct Studio ESP32-C6-A (Espressif ESP32-C6, one HP core).
#
# The high-performance core: RV32IMAC, no FPU, machine mode, one hart
# (the LP core is a separate RV32 CPU and is not used). 512 KiB of HP SRAM at
# 0x40800000; the top 0x4086E610.. is the ROM's (its .bss, stack and the
# second-stage loader's area). The images use the starter's window
# (its linker/esp32c6-sram.ld): 320 KiB from 0x40800000, with
# an 8 KiB boot stack at its top.
# Every test is loaded into SRAM over the chip's built-in USB Serial/JTAG
# with Espressif's OpenOCD and started at _start; nothing goes to flash.
#
# Interrupts: the HP CPU has a real CLINT at 0x20001800 (MSIP, MTIMECTL,
# MTIME, MTIMECMP; local interrupts 3 = MSI and 7 = MTI), so the port runs
# its CLINT path unchanged. Its mtvec has only the vectored mode
# (RISCV_MTVEC_VECTORED: the port's 256-byte table, every entry to the
# single trap entry). The CPU stays on the 40 MHz crystal (the reset clock).
#
# Console: UART0, GPIO16 (TX) / GPIO17 (RX), 115200 8N1, through the board's
# USB-UART bridge; on a hardware image under OpenOCD the console is also
# copied to semihosting, which is where the tests' output and verdict reach
# the PC. LED: the WS2812 RGB LED on GPIO8. No QEMU image: QEMU does not
# model the ESP32-C6 (the RISC-V tests run emulated as qemu-riscv32).
# -----------------------------------------------------------------------------

set (UOS_BOARD_SRC_DIR "${CMAKE_SOURCE_DIR}/platforms/riscv-esp32c6-weact")

# The compile and link settings of the bare-metal starter
# (its Makefile), kept: its ISA/ABI and code model, no common
# symbols, no PIC/PIE, one section per function and object (collected by
# --gc-sections), full debug information, its warnings, a static image with
# no start files (the port's startup.S is the entry). Its compiler,
# riscv32-unknown-elf-gcc, is the xPack riscv-none-elf-gcc here (the
# harness' toolchain), whose default multilib is the same rv32imac/ilp32.
# Not taken: -ffreestanding, -fno-builtin and -nostdlib (the kernel and the
# suites use newlib and libstdc++), -std=c11 (the harness sets the C and
# C++ standards) and -O2 (the configuration's build type sets the
# optimisation: debug -O0, release -Os).
set (UOS_BOARD_FLAGS
     -march=rv32imac_zicsr_zifencei -mabi=ilp32 -mcmodel=medlow
     -fno-common -fno-pic -fno-pie
     -ffunction-sections -fdata-sections
     -g3
     -Wall -Wextra -Werror)

set (UOS_BOARD_LINK_FLAGS -nostartfiles -static -Wl,--gc-sections)

set (UOS_BOARD_NCPU 1)

set (UOS_BOARD_CAPS led uart semihosting)

# The chip's linker scripts are the device package's
# (micro-os-plus-iii-devices-esp32, linked by `xpm run link-deps`).
set (UOS_ESP32_DEVICES_DIR
     "${CMAKE_BINARY_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-devices-esp32")
set (UOS_BOARD_LINKER_HW "${UOS_ESP32_DEVICES_DIR}/soc/esp32c6/linker-scripts/linker.ld")

set (UOS_BOARD_LINKER_QEMU "")

# The chip support: registers, clocks, flash, UART0, USB serial.
set (UOS_BOARD_LIBS micro-os-plus::soc-esp32c6)

# RISCV_MTVEC_VECTORED: the port installs a vector table (the ESP32-C6's
# mtvec has no direct mode).
# OS_INTEGER_RTOS_DEFAULT_STACK_SIZE_BYTES: 4 KiB, as on the 512 KiB SRAM
# Pico 2 boards with RV32 and no FPU frame.
set (UOS_BOARD_DEFINES
     RISCV_MTVEC_VECTORED
     OS_INTEGER_RTOS_DEFAULT_STACK_SIZE_BYTES=4096
     SEMIHOST_TRAP_CHOSEN
     "PORT_GREETING=\"µOS++ WeAct ESP32-C6-A (ESP32-C6, RV32IMAC)\"")

# The board's id, as the port names its boards.
set (BOARD "esp32c6-weact")
