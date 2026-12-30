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

# -----------------------------------------------------------------------------

# Define the tests executables.
function (add_test_executable name)
  add_executable (${name})

  set_target_properties (${name} PROPERTIES OUTPUT_NAME "${name}")

  target_compile_definitions (${name} PRIVATE OS_USE_TRACE_SEMIHOSTING_STDOUT)

  # No other common compile or link options, all were defined in the libraries
  # and will be inherited.
  target_link_options (
    ${name} PRIVATE -Wl,-Map,platform-bin/${name}-map.txt # -v
  )

  xpack_add_cross_custom_commands (${name})
endfunction ()

# -----------------------------------------------------------------------------
if (XPACK_ENABLE_RTOS_APIS_TEST)
  add_test_executable (rtos-apis-test)

  target_link_libraries (
    rtos-apis-test
    PRIVATE micro-os-plus::common-options
            # Current test library.
            test::rtos-apis
            # Tested library.
            micro-os-plus::iii-rtos
            # Portable dependencies.
            xpack-3rd-party::chan-fatfs
            # Platform specific dependencies.
            micro-os-plus::platform
  )

  message (VERBOSE "A> rtos-apis-test")

  add_test (
    NAME "rtos-apis-test"
    COMMAND
      openocd${extension}
      # -d3
      -c "gdb port disabled" -c "tcl port disabled" -c "telnet port disabled"
      -f interface/stlink-dap.cfg -f target/stm32f4x.cfg -c
      "program rtos-apis-test.elf verify" -c "arm semihosting enable" -c
      "arm semihosting_cmdline rtos-apis-test" -c "reset"
  )

  if (XPACK_ENABLE_INSTRUMENTATION_TEST)
    add_executable (rtos-apis-instrumentation-test)

    set_target_properties (
      rtos-apis-instrumentation-test
      PROPERTIES OUTPUT_NAME "rtos-apis-instrumentation-test"
    )

    target_sources (rtos-apis-instrumentation-test PRIVATE)

    target_compile_definitions (
      rtos-apis-instrumentation-test
      PRIVATE OS_HAS_SYSTEMCLOCK_CONFIG
              # OS_USE_TRACE_SEGGER_RTT
              OS_USE_TRACE_SEMIHOSTING_STDOUT
              # OS_USE_TRACE_SEMIHOSTING_STDERR OS_USE_TRACE_SEMIHOSTING_ITM
              OS_INCLUDE_INSTRUMENTATION
              # OS_DISABLE_INSTRUMENTATION_AUTOSTART
    )

    # No other common compile or link options, all were defined in the libraries
    # and will be inherited.
    target_link_options (
      rtos-apis-instrumentation-test PRIVATE
      -Wl,-Map,platform-bin/rtos-apis-instrumentation-test-map.txt # -v
    )

    xpack_add_cross_custom_commands (rtos-apis-instrumentation-test)

    target_link_libraries (
      rtos-apis-instrumentation-test
      PRIVATE micro-os-plus::common-options
              # Current test library.
              test::rtos-apis
              # Tested library.
              micro-os-plus::iii-rtos
              # Portable dependencies.
              xpack-3rd-party::chan-fatfs
              # Other dependencies.
              xpack-segger::rtt
              xpack-segger::system-view
              # Platform specific dependencies.
              micro-os-plus::platform
    )

    if (COMMAND xpack_display_target_lists)
      xpack_display_target_lists (rtos-apis-instrumentation-test)
    endif ()

    message (VERBOSE "A> rtos-apis-instrumentation-test")

    # There is no automated test, it requires manual invocation using SEGGER
    # tools.
  endif ()

endif ()

# -----------------------------------------------------------------------------
if (XPACK_ENABLE_MUTEX_STRESS_TEST)
  add_test_executable (mutex-stress-test)

  target_link_libraries (
    mutex-stress-test
    PRIVATE micro-os-plus::common-options
            # Current test library.
            test::mutex-stress
            # Tested library.
            micro-os-plus::iii-rtos
            # Platform specific dependencies.
            micro-os-plus::platform
  )

  message (VERBOSE "A> mutex-stress-test")

  add_test (
    NAME "mutex-stress-test"
    COMMAND
      openocd${extension} -c "gdb port disabled" -c "tcl port disabled" -c
      "telnet port disabled" -f interface/stlink-dap.cfg -f target/stm32f4x.cfg
      -c "program mutex-stress-test.elf verify" -c "arm semihosting enable" -c
      "arm semihosting_cmdline mutex-stress-test" -c "reset"
  )
endif ()

# -----------------------------------------------------------------------------
if (XPACK_ENABLE_CMSIS_OS_VALIDATOR_TEST)
  add_test_executable (cmsis-os-validator-test)

  target_link_libraries (
    cmsis-os-validator-test
    PRIVATE micro-os-plus::common-options
            # Current test library.
            test::cmsis-os-validator
            # Tested library.
            micro-os-plus::iii-rtos
            # Portable dependencies.
            xpack-3rd-party::arm-cmsis-rtos-validator
            # Platform specific dependencies.
            micro-os-plus::platform
  )

  message (VERBOSE "A> cmsis-os-validator-test")

  add_test (
    NAME "cmsis-os-validator-test"
    COMMAND
      openocd${extension} -c "gdb port disabled" -c "tcl port disabled" -c
      "telnet port disabled" -f interface/stlink-dap.cfg -f target/stm32f4x.cfg
      -c "program cmsis-os-validator-test.elf verify" -c
      "arm semihosting enable" -c
      "arm semihosting_cmdline cmsis-os-validator-test" -c "reset"
  )
endif ()

# -----------------------------------------------------------------------------
if (XPACK_ENABLE_BLINKY_TEST)
  add_test_executable (blinky-test)

  target_link_libraries (
    blinky-test
    PRIVATE micro-os-plus::common-options
            # Current test library.
            test::blinky
            # Tested library.
            micro-os-plus::iii-rtos
            # Platform specific dependencies.
            micro-os-plus::platform
  )

  message (VERBOSE "A> blinky-test")

  add_test (
    NAME "blinky-test"
    COMMAND
      openocd${extension} -c "gdb port disabled" -c "tcl port disabled" -c
      "telnet port disabled" -f interface/stlink-dap.cfg -c
      "adapter speed 5000" -f target/stm32f4x.cfg -c
      "program blinky-test.elf verify" -c "arm semihosting enable" -c
      "arm semihosting_cmdline blinky-test 100 100" -c "reset"
  )
endif ()

# -----------------------------------------------------------------------------
if (XPACK_ENABLE_INSTRUMENTATION_TEST)
  add_executable (instrumentation-test)

  set_target_properties (
    instrumentation-test PROPERTIES OUTPUT_NAME "instrumentation-test"
  )

  target_sources (instrumentation-test PRIVATE)

  target_compile_definitions (
    instrumentation-test
    PRIVATE OS_HAS_SYSTEMCLOCK_CONFIG
            # OS_USE_TRACE_SEGGER_RTT
            OS_USE_TRACE_SEMIHOSTING_STDOUT
            # OS_USE_TRACE_SEMIHOSTING_STDERR OS_USE_TRACE_SEMIHOSTING_ITM
            OS_INCLUDE_INSTRUMENTATION
            # OS_DISABLE_INSTRUMENTATION_AUTOSTART
  )

  # No other common compile or link options, all were defined in the libraries
  # and will be inherited.
  target_link_options (
    instrumentation-test PRIVATE
    -Wl,-Map,platform-bin/instrumentation-test-map.txt # -v
  )

  xpack_add_cross_custom_commands (instrumentation-test)

  target_link_libraries (
    instrumentation-test
    PRIVATE micro-os-plus::common-options
            # Current test library.
            test::instrumentation
            # Tested library.
            micro-os-plus::iii-rtos
            # Other dependencies.
            xpack-segger::rtt
            xpack-segger::system-view
            # Platform specific dependencies.
            micro-os-plus::platform
  )

  if (COMMAND xpack_display_target_lists)
    xpack_display_target_lists (instrumentation-test)
  endif ()

  message (VERBOSE "A> instrumentation-test")

  # There is no automated test, it requires manual invocation using SEGGER
  # tools.
endif ()

# -----------------------------------------------------------------------------
# Every test on this platform drives the real board through OpenOCD and a probe,
# so label them all `hwd`: the generic `test` action (`ctest -LE hwd`) skips
# them, and `test-nucleo-f411re-cmake-gcc` is what runs them on a bench.
get_property (
  _nf4_tests
  DIRECTORY
  PROPERTY TESTS
)
if (_nf4_tests)
  set_tests_properties (${_nf4_tests} PROPERTIES LABELS hwd)
endif ()

# -----------------------------------------------------------------------------
