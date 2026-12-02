# -----------------------------------------------------------------------------
# Test executables — µOS++ III Cortex-M7F on QEMU (single core).
#
# The harness suites (rtos-apis, mutex-stress, cmsis-os-validator) run on one
# emulated Cortex-M7F via the generic M7 port core, on QEMU's mps2-an500
# machine.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
