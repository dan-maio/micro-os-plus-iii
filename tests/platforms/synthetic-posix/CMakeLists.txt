# -----------------------------------------------------------------------------
# Test executables — µOS++ III on the host (the POSIX-arch port).
#
# The port is micro-os-plus-iii-posix-arch.git (selected by tests-main.cmake
# for a `native*` platform). Its tests are host executables -- the "CPUs" are
# host threads -- so its builder emits one image per test, `<app>-host`, and
# CTest runs each one itself (tests/cmake/uos-tests-run.cmake).
#
# As on the AArch32 platforms, the tests are not re-listed: the tests' builder
# is add_subdirectory()'d and the targets it produced are registered, one CTest
# case per test.
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/${PLATFORM_NAME}'...")

# -----------------------------------------------------------------------------
include ("cmake/platform-library.cmake")
include ("cmake/sanitize.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
