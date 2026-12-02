# -----------------------------------------------------------------------------
# Test executables — µOS++ III Cortex-M on the Pi-Zero RP2350B (16 MB flash).
#
# The board's tests are this platform's tests/<app>/, built by the tests' builder
# (board-tests/). This board is hardware-only -- QEMU has no Cortex-M33
# and the board is built ARMv8-M -- so the builder emits `hwd` alone and this
# platform registers what it produced, named `<platform>-<app>-hwd`.
#
# hwd tests need the board: they carry the `hwd` label, which the
# configuration's `test` action skips (`ctest -LE hwd`), and run one at
# a time (RUN_SERIAL); OpenOCD programs and resets the board for each.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
