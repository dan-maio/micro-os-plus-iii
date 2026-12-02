# -----------------------------------------------------------------------------
#
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2026 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
#
# -----------------------------------------------------------------------------

# The platform's tests: what CMakeLists.txt built and registered before the
# suite's layout, now included by tests-main.cmake at the top level, after the
# platform, the kernel and the test suites. The board facts come from the
# platform (cmake/uos-platform-export.cmake); the board tests are built in the
# same folder as before (platform-bin/...).

message (VERBOSE
         "Including 'tests/platforms/${PLATFORM_NAME}/cmake/artefacts.cmake'..."
)
set (UOS_PLATFORM_DIR "${CMAKE_SOURCE_DIR}/platforms/${PLATFORM_NAME}")

# The board facts and micro-os-plus::board come from
# cmake/platform-library.cmake (cmake/board.cmake); the tests' builder below
# reads them.

# Build the board's tests with the tests' builder (board-tests/); the images
# land in port-tests/test/. The board tests, built by the tests' own builder
# (board-tests/) from the board's test folder (this platform's tests/).
set (UOS_TESTS_PORT cortexm)
# Upstream's suites (tests/sources/<suite>/), on the platform's start-up
# (board-tests/cortexm/test-end.cpp, include/test-end-console.h), with the
# system calls they use (semihosting, the newlib reentrancy, POSIX I/O).
set (UOS_TESTS_SUITES rtos-apis mutex-stress cmsis-os-validator)
set (UOS_TESTS_STARTUP_LIBS
     micro-os-plus::iii-semihosting micro-os-plus::iii-newlib-reent
     micro-os-plus::iii-posix-io
)
# The board-only tests: this platform's tests/ (tests.cmake, include/, src/, one
# folder per test).
set (UOS_TESTS_BOARD_DIR "${UOS_PLATFORM_DIR}/tests")
add_subdirectory (
  "${CMAKE_SOURCE_DIR}/board-tests" "platform-bin/port-tests/test"
)

set (_port_bin "${CMAKE_BINARY_DIR}/platform-bin/port-tests")

# -----------------------------------------------------------------------------
# One CTest case per test. Every one is `hwd`: the board has no `qemu` image.
# One CTest case per test the builder built (board-tests/: UOS_TESTS_APPS).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# The hardware run's OpenOCD commands (the board's own commands): program,
# reset, semihosting on, run.
set (_hwd_flash "init" "reset halt" "program {@ELF@}" "arm semihosting enable"
                "reset run"
)

foreach (_app IN LISTS UOS_TESTS_APPS)

  # The hardware run: OpenOCD from CTest (cmake/uos-tests-run.cmake), the
  # board's commands above.
  uos_tests_add_openocd (
    NAME
    "${PLATFORM_NAME}-${_app}-hwd"
    APP
    "${_app}"
    ELF
    "$<TARGET_FILE:${_app}-hwd>"
    CFG
    "${UOS_PLATFORM_DIR}/openocd.cfg"
    COMMANDS
    ${_hwd_flash}
    TIMEOUT
    1200
  )
endforeach ()

# -----------------------------------------------------------------------------
message (STATUS "Cortex-M nucleof411: port tests registered (${PLATFORM_NAME})")
