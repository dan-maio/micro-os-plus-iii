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

# The board tests, built by the tests' own builder (board-tests/) from the
# board's test folder (this platform's tests/).
set (UOS_TESTS_PORT riscv)
# Upstream's suites (tests/sources/<suite>/), on the common end of a portable
# test (board-tests/portable-test-end.cpp). The board runs one hart, so they run
# under the kernel's scalar scheduler.
set (UOS_TESTS_SUITES blinky fp-switch mutex-stress instrumentation rtos-apis
                      cmsis-os-validator
)
# The board-only tests: this platform's tests/ (tests.cmake and one folder per
# test).
set (UOS_TESTS_BOARD_DIR "${UOS_PLATFORM_DIR}/tests")
add_subdirectory (
  "${CMAKE_SOURCE_DIR}/board-tests" "platform-bin/port-tests/test"
)

# -----------------------------------------------------------------------------
# The hardware run (the port's former test/boards/milkv-duo/hw.sh): one C906
# hart, the image at 0x80050000 (linker.ld), M-mode set before the load (the
# payload OpenSBI left runs in S-mode). There is no reset line on the header:
# each test restarts the hart at _start, so tests run back to back; a test that
# wedges the hart needs a power cycle (reset.cfg is the watchdog reset that
# works from the parked state). The Sipeed probe reads a garbage scan chain on
# every other attach after a previous session: the attach is retried.
include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# The USB device tests' PC side, started by the run itself
# (cmake/uos-hwd-host.py) once the test's device has enumerated.
find_package (
  Python3
  COMPONENTS Interpreter
  REQUIRED
)
set (_usb_host "${CMAKE_SOURCE_DIR}/platforms/riscv-pico2/usb-host.py")

foreach (_app IN LISTS UOS_TESTS_APPS)
  set (_host "")
  if (_app STREQUAL "smp-test-usb-cdc-acm")
    set (
      _host
      HOST_VIDPID
      cafe:4013
      HOST_COMMAND
      "${Python3_EXECUTABLE}"
      -I
      "${_usb_host}"
      cdc
      300
    )
  elseif (_app STREQUAL "smp-test-usb-hid")
    set (
      _host
      HOST_VIDPID
      cafe:4012
      HOST_COMMAND
      "${Python3_EXECUTABLE}"
      -I
      "${_usb_host}"
      hid
      300
    )
  endif ()
  uos_tests_add_hwd (
    NAME
    "${PLATFORM_NAME}-${_app}-hwd"
    APP
    "${_app}"
    ELF
    "$<TARGET_FILE:${_app}-hwd>"
    CFG
    "${UOS_PLATFORM_DIR}/openocd.cfg"
    INIT
    ENTRY
    0x80050000
    TARGET_FMT
    "cv1800b.cpu%d"
    CORES
    0
    SEMIHOST_CORES
    0
    RESUME
    entry
    PRELOAD
    "reg priv 3"
    RETRY_TRIES
    3
    RETRY_IF
    "Examination failed|dtmcontrol is 0|Target not examined|load_image.*failed|Failed to write memory"
    RETRY_UNLESS
    "Examined RISC-V core"
    ${_host}
    TIMEOUT
    600
  )
endforeach ()

# -----------------------------------------------------------------------------
message (STATUS "RISC-V milkv-duo: hwd tests registered (${PLATFORM_NAME})")
