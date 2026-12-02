# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the Raspberry Pi Pico 2 (RP2350, 2x Hazard3, RV32IMAC).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board.
#
# hwd tests need the board: they carry the `hwd` label, which the
# configuration's `test` action skips (`ctest -LE hwd`), and run one at a time
# (RUN_SERIAL); OpenOCD programs (or, for a `-ram` test, loads) the image and
# resets the board for each, and the test's semihosting SYS_EXIT ends it. The
# UART is not opened. The USB device tests start their PC side themselves
# (usb-host.py cdc|hid, through cmake/uos-hwd-host.py): the Pico 2's own
# micro-USB must be connected to this PC.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
