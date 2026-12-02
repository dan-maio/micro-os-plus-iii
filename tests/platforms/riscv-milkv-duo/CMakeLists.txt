# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the Milk-V Duo (CV1800B, T-Head C906,
# RV64GC).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board over JTAG.
#
# There are no `qemu` images here: QEMU does not model the CV1800B. The same
# tests run emulated on QEMU's virt machine as the platforms qemu-riscv64 and
# qemu-riscv32.
#
# hwd tests need the board, booted from its SD card with the minimal fip.bin
# (BL2 brings up the clocks, the DDR, UART4 and the JTAG pinmux; OpenSBI
# parks the hart): label `hwd` (the configuration's `test` skips them), one
# at a time. OpenOCD halts the hart, switches it to M-mode, loads the image
# into DDR and starts it; the test's semihosting SYS_EXIT ends it. Nothing is
# written to the SD card; the UART is not opened. The USB device tests start
# their PC side themselves (platforms/riscv-pico2/usb-host.py cdc|hid, through
# cmake/uos-hwd-host.py): the Duo's own USB-C must be connected to this PC.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
