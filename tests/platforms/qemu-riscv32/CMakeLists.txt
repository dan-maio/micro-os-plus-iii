# -----------------------------------------------------------------------------
# Test executables — µOS++ III RISC-V on QEMU's virt machine (RV32).
#
# The RISC-V board tests (platforms/riscv-milkv-duo/tests/, the tests that use
# only the board interface the virt machine has too) and upstream's suites
# (tests/sources/<suite>/), each built by the tests' builder (board-tests/) as
# one `qemu` image and registered as `<platform>-<app>-qemu`.
#
# The virt machine: qemu-system-riscv32, one hart, 128 MiB, no firmware -- the
# image is the reset vector. The console is the virt UART on stdio; each test
# ends itself through the semihosting SYS_EXIT, so CTest reads a real exit
# code, and the RESULT line it prints says FAIL or SKIP where that applies.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
