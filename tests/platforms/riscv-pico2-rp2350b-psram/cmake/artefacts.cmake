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
# test (board-tests/portable-test-end.cpp). The suite runs on one hart.
set (UOS_TESTS_SUITES fp-switch)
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

# The Raspberry Pi OpenOCD (UOS_RISCV_PICO_OPENOCD, _rpi_ocd_args).
include ("${CMAKE_SOURCE_DIR}/platforms/riscv-pico2/cmake/rpi-openocd.cmake")

# The session (the port's former test/boards/pico2-rp2350b-psram/hw.sh): program
# into flash and boot it; core 1 waits in the boot ROM until the test launches
# it; semihosting on both cores.
set (
  _hwd_flash
  "source [find target/rp2350-riscv.cfg]"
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

foreach (_app IN LISTS UOS_TESTS_APPS)
  set (_name "${PLATFORM_NAME}-${_app}-hwd")
  uos_tests_add_openocd (
    NAME
    "${_name}"
    APP
    "${_app}"
    ELF
    "$<TARGET_FILE:${_app}-hwd>"
    CFG
    "${UOS_PLATFORM_DIR}/openocd.cfg"
    ${_rpi_ocd_args}
    COMMANDS
    ${_hwd_flash}
    TIMEOUT
    300
  )
  if (_rpi_ocd_args)
    add_test (
      NAME "${_name}-arch-switch"
      COMMAND
        "${CMAKE_COMMAND}" "-DOPENOCD=${UOS_RISCV_PICO_OPENOCD}"
        "-DSCRIPTS=${_rpi_ocd_dir}/scripts"
        "-DCFG=${UOS_PLATFORM_DIR}/openocd.cfg"
        "-DELF=$<TARGET_FILE:${_app}-hwd>"
        "-DLOG=${CMAKE_BINARY_DIR}/platform-bin/${_name}-arch-switch.log" -P
        "${UOS_PLATFORM_DIR}/cmake/arch-switch.cmake"
    )
    set_tests_properties (
      "${_name}-arch-switch"
      PROPERTIES LABELS
                 "hwd-reset"
                 TIMEOUT
                 200
                 RUN_SERIAL
                 TRUE
                 FIXTURES_SETUP
                 "${_name}-arch-switch"
    )
    set_tests_properties (
      "${_name}" PROPERTIES FIXTURES_REQUIRED "${_name}-arch-switch"
    )
  endif ()
  # The clock tests wait for the potentiometer and 'y' on the UART after a cold
  # boot (smp-test-nested-clock too: its gate shows the clock first).
  if (_app MATCHES "^smp-test-nested-clock")
    set_tests_properties ("${_name}" PROPERTIES LABELS "hwd-manual")
  endif ()
endforeach ()

# -----------------------------------------------------------------------------
message (
  STATUS "RISC-V pico2-rp2350b-psram: hwd tests registered (${PLATFORM_NAME})"
)
