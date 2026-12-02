# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the StarFive VisionFive 2 Lite (JH-7110S, 4x SiFive U74, RV64GC).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board.
#
# hwd tests need the board at the U-Boot prompt: label `hwd` (the
# configuration's `test` skips them), one at a time. OpenOCD loads the image
# into DDR and starts the harts it drives (vf2-hwd.tcl); the test's
# semihosting SYS_EXIT ends it. The UART is not opened. The probe:
# UOS_VF2_PROBE. The tests that need the PC's side start it themselves
# (cmake/uos-hwd-host.py): the USB device tests (CDC-ACM, the file round
# trips; the USB-C port connected to this PC) and the two RAM-disk tests
# (Ethernet / Wi-Fi: the PC on the same LAN). The Wi-Fi tests need an access
# point (WIFI_TEST_SSID, WIFI_TEST_PASS on the cmake line).
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
