# -----------------------------------------------------------------------------
#
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2022-2026 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
#
# -----------------------------------------------------------------------------

# Create the platform specific test executables.

# -----------------------------------------------------------------------------

message (VERBOSE
         "Including 'tests/platforms/${PLATFORM_NAME}/cmake/artefacts.cmake'..."
)

# -----------------------------------------------------------------------------

# The upstream OpenOCD does not yet support the STM32H5 family, so the ST fork
# is used; update when https://review.openocd.org/c/openocd/+/9913 is merged.
set (
  XPACK_ST_OPENOCD_FOLDER
  "$ENV{HOME}/.local/st-openocd"
  CACHE PATH "The installation folder of the ST fork of OpenOCD"
)

# -----------------------------------------------------------------------------

# Program the tests via the ST-LINK probe, and run them with semihosting
# (see `add_openocd_test()` in `cmake/common-functions.cmake`).
set (XPACK_OPENOCD_BINARY "${XPACK_ST_OPENOCD_FOLDER}/bin/openocd")
set (XPACK_OPENOCD_ARGS)
list (APPEND XPACK_OPENOCD_ARGS -s "${XPACK_ST_OPENOCD_FOLDER}/openocd/scripts")
# The ST fork uses the older syntax of the port commands.
list (APPEND XPACK_OPENOCD_ARGS -c "gdb_port disabled")
list (APPEND XPACK_OPENOCD_ARGS -c "tcl_port disabled")
list (APPEND XPACK_OPENOCD_ARGS -c "telnet_port disabled")
list (APPEND XPACK_OPENOCD_ARGS -f interface/stlink-dap.cfg)
list (APPEND XPACK_OPENOCD_ARGS -f target/stm32h5x.cfg)

# -----------------------------------------------------------------------------

# The libraries are compiled before the platform library, so they need to get
# the same compile options.
prepend_compile_common_private_options (
  micro-os-plus-micro-test-plus-static-library
)

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_RTOS_APIS_TEST)
  add_cross_test_executable (rtos-apis-test)
  target_link_cross_tests_libraries (rtos-apis-test test::rtos-apis)

  # Portable dependencies.
  target_link_libraries (rtos-apis-test PRIVATE xpack-3rd-party::chan-fatfs)

  target_compile_definitions (
    rtos-apis-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (rtos-apis-test)
  message (VERBOSE "A> rtos-apis-test")

  add_openocd_test (NAME "rtos-apis-test" COMMAND rtos-apis-test)

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_UNIT_CPP_API_TEST)
  add_cross_test_executable (unit-cpp-api-test)
  target_link_cross_tests_libraries (unit-cpp-api-test test::unit-cpp-api)

  target_compile_definitions (
    unit-cpp-api-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (unit-cpp-api-test)
  message (VERBOSE "A> unit-cpp-api-test")

  add_openocd_test (NAME "unit-cpp-api-test" COMMAND unit-cpp-api-test)

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_UNIT_C_API_TEST)
  add_cross_test_executable (unit-c-api-test)
  target_link_cross_tests_libraries (unit-c-api-test test::unit-c-api)

  target_compile_definitions (
    unit-c-api-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (unit-c-api-test)
  message (VERBOSE "A> unit-c-api-test")

  add_openocd_test (NAME "unit-c-api-test" COMMAND unit-c-api-test)

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_UNIT_POSIX_IO_TEST)
  add_cross_test_executable (unit-posix-io-test)
  target_link_cross_tests_libraries (unit-posix-io-test test::unit-posix-io)

  target_compile_definitions (
    unit-posix-io-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (unit-posix-io-test)
  message (VERBOSE "A> unit-posix-io-test")

  add_openocd_test (NAME "unit-posix-io-test" COMMAND unit-posix-io-test)

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_UNIT_POSIX_LAYER_TEST)
  add_cross_test_executable (unit-posix-layer-test)
  target_link_cross_tests_libraries (
    unit-posix-layer-test test::unit-posix-layer
  )

  target_compile_definitions (
    unit-posix-layer-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (unit-posix-layer-test)
  message (VERBOSE "A> unit-posix-layer-test")

  add_openocd_test (NAME "unit-posix-layer-test" COMMAND unit-posix-layer-test)

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_MUTEX_STRESS_TEST)
  add_cross_test_executable (mutex-stress-test)
  target_link_cross_tests_libraries (mutex-stress-test test::mutex-stress)

  target_compile_definitions (
    mutex-stress-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (mutex-stress-test)
  message (VERBOSE "A> mutex-stress-test")

  add_openocd_test (NAME "mutex-stress-test" COMMAND mutex-stress-test)

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------

if (XPACK_ENABLE_CMSIS_OS_VALIDATOR_TEST)
  add_cross_test_executable (cmsis-os-validator-test)
  target_link_cross_tests_libraries (
    cmsis-os-validator-test test::cmsis-os-validator
  )

  # Portable dependencies.
  target_link_libraries (
    cmsis-os-validator-test PRIVATE xpack-3rd-party::arm-cmsis-rtos-validator
  )

  target_compile_definitions (
    cmsis-os-validator-test PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT
  )

  xpack_display_target_lists (cmsis-os-validator-test)
  message (VERBOSE "A> cmsis-os-validator-test")

  add_openocd_test (
    NAME "cmsis-os-validator-test" COMMAND cmsis-os-validator-test
  )

  message (VERBOSE "") # Separator for readability
endif ()

# -----------------------------------------------------------------------------
