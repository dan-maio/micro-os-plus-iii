# -----------------------------------------------------------------------------
# Test executables — µOS++ III Cortex-M on the ST Nucleo-F411RE (STM32F411RE).
#
# The board's tests are this platform's tests/<app>/, built by the tests' builder
# (board-tests/). This board is hardware-only -- it is programmed over
# its ST-Link and run on the desk -- so the builder emits `hwd` alone and this
# platform registers what it produced, named `<platform>-<app>-hwd`.
#
# hwd tests are NOT run by a plain `ctest`: they need the board. They carry the
# `hwd` label.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
