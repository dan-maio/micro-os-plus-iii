# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the WeAct RP2350B (16 MB flash + 8 MB PSRAM, 2x Hazard3).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board.
#
# hwd tests need the board: label `hwd` (the configuration's `test` skips
# them), one at a time; OpenOCD programs the image into flash and boots it,
# and the test's semihosting SYS_EXIT ends it. Before each, a fixture makes
# sure the chip runs its RISC-V cores (cmake/arch-switch.cmake). The UART is
# not opened. The three clock tests (smp-test-nested-clock, _200, _250) wait
# for the potentiometer and 'y' on the UART: label `hwd-manual`, run by name.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
