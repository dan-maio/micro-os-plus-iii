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
# Upstream's suites, on the common end of a portable test
# (board-tests/portable-test-end.cpp), under the kernel's scalar scheduler.
set (UOS_TESTS_SUITES blinky fp-switch mutex-stress instrumentation rtos-apis
                      cmsis-os-validator
)
# hrclock on two harts: its image has two, and QEMU gets two (below).
set (UOS_TESTS_SOURCES smp-clock-test)
# The RISC-V board tests. They live with the board they were written for; the
# ones that need its silicon are listed HWD_ONLY there and get no image here.
set (UOS_TESTS_BOARD_DIR "${CMAKE_SOURCE_DIR}/platforms/riscv-milkv-duo/tests")
add_subdirectory (
  "${CMAKE_SOURCE_DIR}/board-tests" "platform-bin/port-tests/test"
)

set (_port_bin "${CMAKE_BINARY_DIR}/platform-bin/port-tests")

# The QEMU binary, from the configuration's xpm .bin (the per-config pin).
unset (_qemu CACHE)
find_program (_qemu qemu-system-riscv32 HINTS "${CMAKE_BINARY_DIR}/xpacks/.bin")
if (NOT _qemu)
  set (_qemu "qemu-system-riscv32")
endif ()

include ("${CMAKE_SOURCE_DIR}/cmake/uos-tests-run.cmake")

# -----------------------------------------------------------------------------
function (board_test_harts _app _out)
  if (_app STREQUAL "smp-clock-test")
    set (${_out} 2 PARENT_SCOPE)
  else ()
    set (${_out} 1 PARENT_SCOPE)
  endif ()
endfunction ()

# One CTest case per test the builder built.
foreach (_app IN LISTS UOS_TESTS_APPS)
  if (TARGET "${_app}-qemu")
    # As many harts as the image was built for (tests.cmake).
    board_test_harts ("${_app}" _harts)
    add_test (
      NAME "${PLATFORM_NAME}-${_app}-qemu"
      COMMAND
        "${_qemu}" -M virt -cpu
        rv32,f=false,d=false,zfa=false,zba=true,zbb=true,zbs=true,zbkb=true,zcb=true,zcmp=true
        -smp ${_harts} -m 128M -nographic -bios none -kernel
        "${_port_bin}/test/${_app}-qemu.elf" -semihosting-config
        enable=on,target=native -monitor none -serial stdio
    )
    uos_tests_timeout ("${_app}" _timeout)
    set_tests_properties (
      "${PLATFORM_NAME}-${_app}-qemu"
      PROPERTIES LABELS
                 "qemu"
                 TIMEOUT
                 ${_timeout}
                 FAIL_REGULAR_EXPRESSION
                 "RESULT: FAIL"
                 SKIP_REGULAR_EXPRESSION
                 "RESULT: SKIP"
    )
  endif ()
endforeach ()

# -----------------------------------------------------------------------------
message (STATUS "RISC-V QEMU virt RV32: tests registered (${PLATFORM_NAME})")
