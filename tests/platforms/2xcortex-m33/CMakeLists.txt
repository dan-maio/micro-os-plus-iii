# -----------------------------------------------------------------------------
# Test executables — µOS++ III Cortex-M33 SMP on QEMU mps2-an521 (2 cores).
#
# The harness suites run on two emulated Cortex-M33 cores; the generic M33 port
# releases core 1 itself and drives the cross-core IPI over the SSE-200 MHU.
# The RP2350 board tests are NOT built here: the hardware tests stay in
# `cortexm-pico2`.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
