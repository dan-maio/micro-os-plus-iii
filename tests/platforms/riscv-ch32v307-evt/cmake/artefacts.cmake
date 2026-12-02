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
# test (board-tests/portable-test-end.cpp). The board runs one hart, on the
# port's PFIC path (RISCV_PFIC).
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
# The hardware run (the port's former test/boards/ch32v307-evt/hw.sh).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# The toolchain's binutils, by full path: CTest runs the tests outside xpm,
# without the configuration's xpacks/.bin on PATH.
get_filename_component (_tool_bin "${CMAKE_C_COMPILER}" DIRECTORY)
set (_readelf "${_tool_bin}/riscv-none-elf-readelf")
set (_objcopy "${_tool_bin}/riscv-none-elf-objcopy")

# The WCH OpenOCD (openocd-wch/build-openocd-wch.sh installs it here).
set (
  UOS_RISCV_WCH_OPENOCD
  "$ENV{HOME}/.local/openocd-wch/bin/openocd"
  CACHE FILEPATH "The WCH OpenOCD (the MounRiver fork); the WCH-LinkE needs it"
)
get_filename_component (_wch_dir "${UOS_RISCV_WCH_OPENOCD}" DIRECTORY)
get_filename_component (_wch_dir "${_wch_dir}" DIRECTORY)
set (
  UOS_RISCV_WCH_OPENOCD_SCRIPTS
  "${_wch_dir}/share/openocd/scripts"
  CACHE PATH
        "The WCH OpenOCD's scripts (interface/wlink.cfg, target/wch-riscv.cfg)"
)
if (NOT EXISTS "${UOS_RISCV_WCH_OPENOCD}")
  message (
    WARNING
      "${PLATFORM_NAME}: no WCH OpenOCD at ${UOS_RISCV_WCH_OPENOCD}; "
      "the hwd tests cannot run. Build it (openocd-wch/build-openocd-wch.sh) "
      "or set UOS_RISCV_WCH_OPENOCD, and configure again."
  )
endif ()

# usb-cdc-stream's PC side (usb-stream-host.py, beside the test), started by the
# run itself once the board's CDC device has enumerated; it sends a copy of
# name.dat kept in the build folder, where it writes name.dat.back.
find_package (
  Python3
  COMPONENTS Interpreter
  REQUIRED
)
set (_stream_dir "${UOS_PLATFORM_DIR}/tests/usb-cdc-stream")
set (_stream_work "${CMAKE_BINARY_DIR}/platform-bin/usb-cdc-stream-host")
file (COPY "${_stream_dir}/name.dat" DESTINATION "${_stream_work}")

foreach (_app IN LISTS UOS_TESTS_APPS)
  set (_name "${PLATFORM_NAME}-${_app}-hwd")
  set (_host "")
  if (_app STREQUAL "usb-cdc-stream")
    set (
      _host
      HOST_VIDPID
      cafe:4014
      HOST_CWD
      "${_stream_work}"
      HOST_COMMAND
      "${Python3_EXECUTABLE}"
      -I
      "${_stream_dir}/usb-stream-host.py"
      name.dat
      180
    )
  endif ()
  uos_tests_add_openocd (
    NAME
    "${_name}"
    APP
    "${_app}"
    ELF
    "$<TARGET_FILE:${_app}-hwd>"
    CFG
    "${UOS_PLATFORM_DIR}/openocd.cfg"
    OPENOCD
    "${UOS_RISCV_WCH_OPENOCD}"
    SCRIPTS
    "${UOS_RISCV_WCH_OPENOCD_SCRIPTS}"
    COMMANDS
    "init"
    "reset halt"
    "arm semihosting enable"
    "resume"
    # The board's console is its UART only: the verdict is the semihosting exit
    # code (OpenOCD's exit status), as the port's former hw.sh read it.
    VERDICT_EXIT_CODE
    ${_host}
    TIMEOUT
    300
  )
  add_test (
    NAME "${_name}-program"
    COMMAND
      "${CMAKE_COMMAND}" "-DOPENOCD=${UOS_RISCV_WCH_OPENOCD}"
      "-DSCRIPTS=${UOS_RISCV_WCH_OPENOCD_SCRIPTS}" "-DREADELF=${_readelf}"
      "-DELF=$<TARGET_FILE:${_app}-hwd>"
      "-DWORK=${CMAKE_BINARY_DIR}/platform-bin/${_name}-program" -P
      "${UOS_PLATFORM_DIR}/cmake/program.cmake"
  )
  set_tests_properties (
    "${_name}-program"
    PROPERTIES LABELS
               "hwd-reset"
               TIMEOUT
               240
               RUN_SERIAL
               TRUE
               FIXTURES_SETUP
               "${_name}-program"
  )
  set_tests_properties (
    "${_name}" PROPERTIES FIXTURES_REQUIRED "${_name}-program"
  )
  # board-basics waits 10 s for key S2: run it by name, with a hand on the board
  # (as the Arm boards' tests that need a person).
  if (_app STREQUAL "board-basics")
    set_tests_properties ("${_name}" PROPERTIES LABELS "hwd-manual")
  endif ()
endforeach ()

# -----------------------------------------------------------------------------
message (STATUS "RISC-V ch32v307-evt: hwd tests registered (${PLATFORM_NAME})")
