# -----------------------------------------------------------------------------
# Test executables — µOS++ III AArch32 on the Raspberry Pi 3 B.
#
# The Zero 2 W platform (aarch32-rpi-zero-2w) with BOARD=rpi3b: the same
# BCM2837 and the same port sources, built with -DBOARD_RPI3B (see
# cmake/definitions.cmake), and the board's own tests. Two differences here:
#
#   hwd    runs on the board through OpenOCD, started by CTest
#          (uos_tests_add_hwd below, tests/cmake/uos-hwd.tcl); before each
#          test a CTest fixture resets the board through its PM watchdog
#          (tests/cmake/uos-hwd-reset.cmake), so the hwd cases can run one
#          after another.
#   usb    usb_test gets NO hwd case: it is a DWC2 USB gadget, and on a real
#          Pi 3 B the USB ports sit behind the LAN9514 hub, so the controller
#          can only be a host. Its qemu case stays.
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
