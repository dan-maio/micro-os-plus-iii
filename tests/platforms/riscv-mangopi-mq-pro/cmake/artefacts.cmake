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

set (UOS_TESTS_PORT riscv)
# Upstream's suites (tests/sources/<suite>/), on the common end of a portable
# test (board-tests/portable-test-end.cpp). The board runs one hart. There is no
# debugger (the images are loaded with xfel): a test ends through the board's
# hw_result (tests/include/hw_result.hpp: the RESULT line on UART0, then a reset
# into FEL), UOS_TEST_END_HW_RESULT.
set (UOS_TESTS_SUITES blinky fp-switch mutex-stress instrumentation rtos-apis
                      cmsis-os-validator
)
set (UOS_TESTS_STARTUP_DEFINES UOS_TEST_END_HW_RESULT)
# The portable tests that use the microSD card (tests/sources/), os_main() only,
# on the same start-up and end as the suites: the card is /dev/sd (the board's
# UOS_BOARD_SD_POSIX), its first FAT partition mounted at /sd/ before os_main()
# (board-tests/portable-test-storage.cpp), the files kept in /sd/tests/. They
# need the card in the slot, so the xfel runs only (no JTAG probe on its pins).
set (UOS_TESTS_SOURCES sd_test smp-mat-sdcard-test smp-num-test
                       smp-pipeline-test
)
set (UOS_TESTS_PORTABLE ${UOS_TESTS_SOURCES})
set (UOS_TESTS_STORAGE ${UOS_TESTS_SOURCES})
# The board-only tests: this platform's tests/ (tests.cmake and one folder per
# test).
set (UOS_TESTS_BOARD_DIR "${UOS_PLATFORM_DIR}/tests")
add_subdirectory (
  "${CMAKE_SOURCE_DIR}/board-tests" "platform-bin/port-tests/test"
)

# -----------------------------------------------------------------------------
# The hardware run.
include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# The toolchain's binutils, by full path: CTest runs the tests outside xpm,
# without the configuration's xpacks/.bin on PATH.
get_filename_component (_tool_bin "${CMAKE_C_COMPILER}" DIRECTORY)
set (_readelf "${_tool_bin}/riscv-none-elf-readelf")
set (_objcopy "${_tool_bin}/riscv-none-elf-objcopy")

find_program (UOS_XFEL xfel)
if (NOT UOS_XFEL)
  set (UOS_XFEL "xfel")
  message (
    WARNING "${PLATFORM_NAME}: xfel is not installed; the hwd tests cannot run."
  )
endif ()

# How long a test gets to reset into FEL (the former hw.sh's SECS).
set (_secs 180)
# wifi-ram-disk's PC side (its host script, which finds the board on the LAN by
# its beacon) runs beside the xfel session, started with it by
# cmake/uos-hwd-host.py; a failing host side fails the test.
find_package (
  Python3
  COMPONENTS Interpreter
  REQUIRED
)

foreach (_app IN LISTS UOS_TESTS_APPS)
  # semihosting-test is QEMU-only (BOARD_TEST_QEMU_ONLY): no hardware image.
  if (NOT TARGET "${_app}-hwd")
    continue ()
  endif ()
  set (_name "${PLATFORM_NAME}-${_app}-hwd")
  set (
    _run
    "${CMAKE_COMMAND}"
    "-DXFEL=${UOS_XFEL}"
    "-DOBJCOPY=${_objcopy}"
    "-DREADELF=${_readelf}"
    "-DELF=$<TARGET_FILE:${_app}-hwd>"
    "-DWORK=${CMAKE_BINARY_DIR}/platform-bin/${_name}"
    "-DSECS=${_secs}"
    -P
    "${UOS_PLATFORM_DIR}/cmake/xfel-run.cmake"
  )
  if (_app STREQUAL "wifi-ram-disk")
    set (_host_dir "${CMAKE_BINARY_DIR}/platform-bin/${_app}-host")
    file (MAKE_DIRECTORY "${_host_dir}")
    add_test (
      NAME "${_name}"
      COMMAND
        "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/cmake/uos-hwd-host.py"
        --cwd "${_host_dir}" --host "${Python3_EXECUTABLE}" -I
        "${UOS_PLATFORM_DIR}/tests/${_app}/${_app}-host.py" --no-load --random
        2097152 --board ${_run}
    )
  else ()
    add_test (NAME "${_name}" COMMAND ${_run})
  endif ()
  # The resets around the run take up to a minute each.
  math (EXPR _timeout "${_secs} + 180")
  set_tests_properties (
    "${_name}"
    PROPERTIES LABELS
               "hwd"
               TIMEOUT
               ${_timeout}
               RUN_SERIAL
               TRUE
               ${UOS_TESTS_RESULT_PROPERTIES}
  )
endforeach ()

# -----------------------------------------------------------------------------
message (
  STATUS "RISC-V mangopi-mq-pro: hwd tests registered (${PLATFORM_NAME})"
)
