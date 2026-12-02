# -----------------------------------------------------------------------------
# Test executables — µOS++ III AArch32 on the Raspberry Pi Zero 2 W.
#
# The board's tests are this platform's tests/<app>/; the tests' builder
# (board-tests/) compiles each of them twice -- `qemu` for the emulator and
# `hwd` for the probe -- and this platform registers the targets it produced,
# one CTest case per (test, variant).
#
# CTest runs QEMU and, for the hwd cases, OpenOCD itself
# (tests/cmake/uos-tests-run.cmake). The names carry
# the variant: `<platform>-<app>-qemu` and `<platform>-<app>-hwd`.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
