# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the MangoPi MQ-Pro (Allwinner D1, T-Head C906, RV64GC).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board.
#
# hwd tests need the board in FEL mode: label `hwd` (the configuration's
# `test` skips them), one at a time. There is no debugger: CTest runs the
# board's loader (cmake/xfel-run.cmake: xfel writes the image into DDR and
# starts it; the test resets into FEL with its verdict in the RTC), which
# prints the RESULT line. The UART is not opened. The Wi-Fi tests need an
# access point (WIFI_TEST_SSID, WIFI_TEST_PASS); wifi-ram-disk starts its PC
# side itself (cmake/uos-hwd-host.py; the PC on the same LAN).
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
