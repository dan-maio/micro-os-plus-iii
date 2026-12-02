# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on the WCH CH32V307V-EVT (QingKe V4F, RV32IMAFC).
#
# The board's tests are this platform's tests/<app>/, plus upstream's suites
# (tests/sources/<suite>/); the tests' builder (board-tests/) compiles each as
# `-hwd`, for the board.
#
# hwd tests need the board: label `hwd` (the configuration's `test` skips
# them), one at a time. A fixture programs the flash and compares it with the
# image (cmake/program.cmake); the test session then runs it from reset with
# semihosting, and the test's SYS_EXIT ends it: OpenOCD's exit status, the
# test's exit code, is the verdict (the RESULT line goes to the UART only).
# board-basics waits for key S2: label `hwd-manual`. The UART is not opened.
# The USB test starts its PC side itself (usb-stream-host.py, through
# cmake/uos-hwd-host.py): port P6 must be connected to this PC.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
