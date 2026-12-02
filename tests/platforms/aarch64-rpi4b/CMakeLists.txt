# -----------------------------------------------------------------------------
# Test executables — µOS++ III AArch64 on the Raspberry Pi 4 B.
#
# BOARD=rpi4b of the AArch64 port: BCM2711, 4x Cortex-A72, GIC-400. The
# board's own sources are this platform's include/ and src/, its tests
# tests/ (the Pi 3 B's tests carried over, without usb_test).
#
#   hwd    runs on the board through OpenOCD, started by CTest
#          (uos_tests_add_hwd below, tests/cmake/uos-hwd.tcl); before each
#          test a CTest fixture resets the board through its PM watchdog
#          (tests/cmake/uos-hwd-reset.cmake), so the hwd cases can run one
#          after another.
#   qemu   raspi4b (QEMU >= 9.0), handed the raw image directly (-kernel):
#          QEMU enters it at EL2 in AArch64 and holds cores 1-3 in the
#          spin-table, like the Pi 4 firmware's armstub8.
#
# The board's tests are this platform's tests/<app>/, and the tests' builder
# (board-tests/) compiles each twice -- `qemu` and `hwd` -- so every one
# appears, named `<platform>-<app>-qemu` / `-hwd`.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
