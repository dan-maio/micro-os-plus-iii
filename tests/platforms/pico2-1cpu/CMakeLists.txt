# -----------------------------------------------------------------------------
# Test executables — µOS++ III Cortex-M33 on QEMU mps2-an505 (single core).
#
# The harness suites (rtos-apis, mutex-stress, cmsis-os-validator) are run on
# one emulated Cortex-M33 via the generic M33 port core. The RP2350 board
# tests are NOT built here: the hardware tests stay in `cortexm-pico2`.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
