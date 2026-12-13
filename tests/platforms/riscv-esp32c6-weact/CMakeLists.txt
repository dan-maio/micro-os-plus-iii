# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the WeAct ESP32-C6-A (ESP32-C6, RV32IMAC).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board.
#
# hwd tests need the board: label `hwd` (the configuration's `test` skips
# them), one at a time. Espressif's OpenOCD resets and halts the chip over its
# built-in USB Serial/JTAG, loads the image into SRAM and runs it with
# semihosting; the test's output and RESULT line reach OpenOCD through
# semihosting, and its SYS_EXIT ends the session (cmake/artefacts.cmake).

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
