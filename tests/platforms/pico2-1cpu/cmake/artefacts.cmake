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

# The QEMU binary, from the configuration's xpm .bin (the per-config pin) (same
# discovery as the cortexm-pico2 platform); it is used as an absolute path in
# add_test, so PATH does not matter.
unset (_qemu CACHE)
find_program (_qemu qemu-system-arm HINTS "${CMAKE_BINARY_DIR}/xpacks/.bin")
if (NOT _qemu)
  set (_qemu "qemu-system-arm")
endif ()

set (_qemu_machine mps2-an505)
set (_qemu_cpu cortex-m33)

# -----------------------------------------------------------------------------
function (add_suite_executable name suite)
  add_executable (${name})
  target_link_libraries (
    ${name} PRIVATE micro-os-plus::common-options test::${suite}
                    micro-os-plus::iii-rtos micro-os-plus::platform ${ARGN}
  )
  set_target_properties (${name} PROPERTIES OUTPUT_NAME "${name}")
  add_test (
    NAME "${PLATFORM_NAME}-${name}"
    COMMAND
      "${_qemu}" --machine ${_qemu_machine} --cpu ${_qemu_cpu} --kernel
      "$<TARGET_FILE:${name}>" --nographic -d unimp,guest_errors
      --semihosting-config enable=on,target=native
  )
  set_tests_properties (
    "${PLATFORM_NAME}-${name}" PROPERTIES LABELS "qemu" TIMEOUT 1200
  )
endfunction ()

# -----------------------------------------------------------------------------
add_suite_executable (rtos-apis-test rtos-apis xpack-3rd-party::chan-fatfs)
add_suite_executable (mutex-stress-test mutex-stress)
add_suite_executable (fp-switch-test fp-switch)
add_suite_executable (
  cmsis-os-validator-test cmsis-os-validator xpack-3rd-party::arm-cmsis-rtos-validator
)

# -----------------------------------------------------------------------------
message (
  STATUS "Cortex-M pico2-1cpu: harness suites registered (${PLATFORM_NAME})"
)
