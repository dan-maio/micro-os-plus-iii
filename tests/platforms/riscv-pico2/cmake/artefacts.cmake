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
# test (board-tests/portable-test-end.cpp). The suites run on one hart (the
# core-1 launch is a board test's act); the `-ram` variants are board tests
# (tests/tests.cmake).
set (UOS_TESTS_SUITES fp-switch mutex-stress rtos-apis cmsis-os-validator)
# hrclock on both harts (tests/sources/smp-clock-test/).
set (UOS_TESTS_SOURCES smp-clock-test)
# The board-only tests: this platform's tests/ (tests.cmake and one folder per
# test).
set (UOS_TESTS_BOARD_DIR "${UOS_PLATFORM_DIR}/tests")
add_subdirectory (
  "${CMAKE_SOURCE_DIR}/board-tests" "platform-bin/port-tests/test"
)

# -----------------------------------------------------------------------------
# The hardware run.
include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# The USB device tests' PC side, started by the run itself
# (cmake/uos-hwd-host.py) once the test's device has enumerated.
find_package (
  Python3
  COMPONENTS Interpreter
  REQUIRED
)
set (_usb_host "${CMAKE_SOURCE_DIR}/platforms/riscv-pico2/usb-host.py")

# The Raspberry Pi OpenOCD (UOS_RISCV_PICO_OPENOCD, _rpi_ocd_args).
include ("${UOS_PLATFORM_DIR}/cmake/rpi-openocd.cmake")

# The two sessions (the port's former test/boards/pico2/hw.sh). From flash:
# program, then boot it. From SRAM (`-ram`, linker-ram.ld, entry 0x20000000):
# load and verify over the debugger, with verify_image's work area in the
# image's NOLOAD heap, never over the loaded sections; nothing goes to flash.
# Core 1 waits in the boot ROM until the test launches it; semihosting is on for
# both.
set (
  _hwd_flash
  "init"
  "reset init"
  "program {@ELF@} verify"
  "reset init"
  "targets rp2350.rv1"
  "arm semihosting enable"
  "targets rp2350.rv0"
  "arm semihosting enable"
  "resume"
)
set (
  _hwd_ram
  "init"
  "reset init"
  "rp2350.rv0 configure -work-area-phys 0x20078000 -work-area-size 0x8000"
  "load_image {@ELF@}"
  "verify_image {@ELF@}"
  "targets rp2350.rv1"
  "arm semihosting enable"
  "targets rp2350.rv0"
  "arm semihosting enable"
  "reg pc 0x20000000"
  "resume"
)

foreach (_app IN LISTS UOS_TESTS_APPS)
  if (_app MATCHES "-ram$")
    set (_hwd_commands ${_hwd_ram})
  else ()
    set (_hwd_commands ${_hwd_flash})
  endif ()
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
  uos_tests_add_openocd (
    NAME
    "${PLATFORM_NAME}-${_app}-hwd"
    APP
    "${_app}"
    ELF
    "$<TARGET_FILE:${_app}-hwd>"
    CFG
    "${UOS_PLATFORM_DIR}/openocd.cfg"
    ${_rpi_ocd_args}
    COMMANDS
    ${_hwd_commands}
    ${_host}
    TIMEOUT
    300
  )
endforeach ()

# -----------------------------------------------------------------------------
message (STATUS "RISC-V pico2: hwd tests registered (${PLATFORM_NAME})")
