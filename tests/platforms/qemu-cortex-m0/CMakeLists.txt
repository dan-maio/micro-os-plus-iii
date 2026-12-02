# -----------------------------------------------------------------------------
# Test executables — µOS++ III Cortex-M0 on QEMU (single core).
#
# The harness suites (rtos-apis, mutex-stress, cmsis-os-validator) run on one
# emulated Cortex-M0 via the generic M0 port core, on QEMU's mps2-an385
# machine. QEMU models no Cortex-M0 mps2 board, so the Thumb-1 image runs on
# the Cortex-M3 core QEMU provides.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
