# -----------------------------------------------------------------------------
# DO NOT EDIT! Automatically generated from template file:
# xcdl-package.jsonc
#
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2021-2026 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
#
# -----------------------------------------------------------------------------

# This file is intended to be used by applications via:
#
# `add_subdirectory("xpacks/@micro-os-plus/micro-os-plus-iii")`
#
# This creates libraries that can be linked to a target with:
#
# ~~~
# target_link_libraries(your-target PUBLIC micro-os-plus::iii)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-posix-io)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-posix-layer)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-posix-layer-standard)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-drivers)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-startup)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-newlib-reent)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-semihosting)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-trace-itm)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-trace-semihosting)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-trace-segger-rtt)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-port-smp-decls)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-test-support)
# ~~~

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/
cmake_minimum_required (VERSION 3.20)
project (
  micro-os-plus-micro-os-plus-iii
  DESCRIPTION "A source code library with the portable part of µOS++ IIIe"
  LANGUAGES C CXX ASM
)

# To access the optional functions, include the
# `cmake/micro-os-plus-build-helper.cmake` file from the
# `@micro-os-plus/build-helper` package.

if (COMMAND xpack_get_package_name_and_version)
  xpack_get_package_name_and_version (
    "${CMAKE_CURRENT_SOURCE_DIR}/package.json"
  )
  message (
    VERBOSE
    "Processing xpm package ${PACKAGE_JSON_NAME}@${PACKAGE_JSON_VERSION}..."
  )
endif ()

# -----------------------------------------------------------------------------

# Interface libraries are the main targets, which consumers (like embedded
# applications) link against. It defines the public API and properties of the
# library; sources are propagated to and compiled by each consumer.

# They are aliased using namespaced syntax (Project::Target). This is the
# canonical pattern for consumption via target_link_libraries(), whether the
# dependency is added via add_subdirectory(), FetchContent, or an installed
# package via find_package(). Using "::" lets CMake detect an invalid or
# misspelled target name at configure time, rather than silently passing it
# through to the linker as a plain string or flag. Note: alias targets are
# read-only; properties must be set on the underlying target, not on the alias
# itself.

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-interface INTERFACE EXCLUDE_FROM_ALL)

target_include_directories (
  micro-os-plus-iii-interface INTERFACE "include" "include/cmsis-plus/legacy"
)

target_sources (
  micro-os-plus-iii-interface
  INTERFACE "src/diag/trace.cpp"
            "src/libcpp/chrono.cpp"
            "src/libcpp/condition-variable.cpp"
            "src/libcpp/cxx.cpp"
            "src/libcpp/memory-resource.cpp"
            "src/libcpp/mutex.cpp"
            "src/libcpp/new.cpp"
            "src/libcpp/system-error.cpp"
            "src/libcpp/thread.cpp"
            "src/libc/_sbrk.c"
            "src/libc/stdlib/assert.c"
            "src/libc/stdlib/atexit.cpp"
            "src/libc/stdlib/exit.c"
            "src/libc/stdlib/init-fini.c"
            "src/libc/stdlib/malloc.cpp"
            "src/libc/stdlib/timegm.c"
            "src/memory/block-pool.cpp"
            "src/memory/first-fit-top.cpp"
            "src/memory/lifo.cpp"
            "src/rtos/internal/os-flags.cpp"
            "src/rtos/internal/os-lists.cpp"
            "src/rtos/os-clocks.cpp"
            "src/rtos/os-condvar.cpp"
            "src/rtos/os-core.cpp"
            "src/rtos/os-c-wrapper.cpp"
            "src/rtos/os-evflags.cpp"
            "src/rtos/os-idle.cpp"
            "src/rtos/os-main.cpp"
            "src/rtos/os-memory.cpp"
            "src/rtos/os-mempool.cpp"
            "src/rtos/os-mqueue.cpp"
            "src/rtos/os-mutex.cpp"
            "src/rtos/os-semaphore.cpp"
            "src/rtos/os-thread.cpp"
            "src/rtos/os-timer.cpp"
            "src/startup/initialise-free-store.cpp"
            "src/utils/lists.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (micro-os-plus::iii ALIAS micro-os-plus-iii-interface)
message (VERBOSE "> micro-os-plus::iii -> micro-os-plus-iii-interface")

add_library (micro-os-plus::iii-core ALIAS micro-os-plus-iii-interface)
message (VERBOSE "> micro-os-plus::iii-core -> micro-os-plus-iii-interface")

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-posix-io-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-posix-io-interface
  INTERFACE "src/posix-io/block-device-partition.cpp"
            "src/posix-io/block-device.cpp"
            "src/posix-io/c-syscalls-posix.cpp"
            "src/posix-io/char-device.cpp"
            "src/posix-io/device.cpp"
            "src/posix-io/directory.cpp"
            "src/posix-io/file-descriptors-manager.cpp"
            "src/posix-io/file-system.cpp"
            "src/posix-io/file.cpp"
            "src/posix-io/io.cpp"
            "src/posix-io/net-stack.cpp"
            "src/posix-io/socket.cpp"
            "src/posix-io/tty.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-posix-io-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-posix-io ALIAS micro-os-plus-iii-posix-io-interface
)
message (VERBOSE
         "> micro-os-plus::iii-posix-io -> micro-os-plus-iii-posix-io-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-posix-layer-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-posix-layer-interface
  INTERFACE "src/posix-layer/clock.cpp"
            "src/posix-layer/pthread-attr.cpp"
            "src/posix-layer/pthread-cond.cpp"
            "src/posix-layer/pthread-key.cpp"
            "src/posix-layer/pthread-mutex.cpp"
            "src/posix-layer/pthread-mutexattr.cpp"
            "src/posix-layer/pthread-sync.cpp"
            "src/posix-layer/pthread-thread.cpp"
            "src/posix-layer/sched.cpp"
            "src/posix-layer/semaphore.cpp"
            "src/posix-layer/timer.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-posix-layer-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-posix-layer ALIAS micro-os-plus-iii-posix-layer-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-posix-layer -> micro-os-plus-iii-posix-layer-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (
  micro-os-plus-iii-posix-layer-standard-interface INTERFACE EXCLUDE_FROM_ALL
)

target_include_directories (
  micro-os-plus-iii-posix-layer-standard-interface
  INTERFACE "include/cmsis-plus/posix-layer/standard"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-posix-layer-standard-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-posix-layer-standard ALIAS
  micro-os-plus-iii-posix-layer-standard-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-posix-layer-standard -> micro-os-plus-iii-posix-layer-standard-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-drivers-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-drivers-interface INTERFACE "src/driver/common.cpp"
                                                "src/driver/serial.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-drivers-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-drivers ALIAS micro-os-plus-iii-drivers-interface
)
message (VERBOSE
         "> micro-os-plus::iii-drivers -> micro-os-plus-iii-drivers-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-startup-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-startup-interface
  INTERFACE "src/startup/exception-handlers.c"
            "src/startup/initialize-hardware.c" "src/startup/reset-hardware.c"
            "src/startup/startup.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-startup-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-startup ALIAS micro-os-plus-iii-startup-interface
)
message (VERBOSE
         "> micro-os-plus::iii-startup -> micro-os-plus-iii-startup-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (
  micro-os-plus-iii-newlib-reent-interface INTERFACE EXCLUDE_FROM_ALL
)

target_sources (
  micro-os-plus-iii-newlib-reent-interface
  INTERFACE "src/libc/newlib/c-newlib-reent.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-newlib-reent-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-newlib-reent ALIAS
  micro-os-plus-iii-newlib-reent-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-newlib-reent -> micro-os-plus-iii-newlib-reent-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-semihosting-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-semihosting-interface
  INTERFACE "src/semihosting/c-syscalls-semihosting.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-semihosting-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-semihosting ALIAS micro-os-plus-iii-semihosting-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-semihosting -> micro-os-plus-iii-semihosting-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (micro-os-plus-iii-trace-itm-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-trace-itm-interface INTERFACE "src/diag/trace-itm.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-trace-itm-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-trace-itm ALIAS micro-os-plus-iii-trace-itm-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-trace-itm -> micro-os-plus-iii-trace-itm-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (
  micro-os-plus-iii-trace-semihosting-interface INTERFACE EXCLUDE_FROM_ALL
)

target_sources (
  micro-os-plus-iii-trace-semihosting-interface
  INTERFACE "src/diag/trace-semihosting.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-trace-semihosting-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-trace-semihosting ALIAS
  micro-os-plus-iii-trace-semihosting-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-trace-semihosting -> micro-os-plus-iii-trace-semihosting-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (
  micro-os-plus-iii-trace-segger-rtt-interface INTERFACE EXCLUDE_FROM_ALL
)

target_sources (
  micro-os-plus-iii-trace-segger-rtt-interface
  INTERFACE "src/diag/trace-segger-rtt.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-trace-segger-rtt-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-trace-segger-rtt ALIAS
  micro-os-plus-iii-trace-segger-rtt-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-trace-segger-rtt -> micro-os-plus-iii-trace-segger-rtt-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (
  micro-os-plus-iii-port-smp-decls-interface INTERFACE EXCLUDE_FROM_ALL
)

target_include_directories (
  micro-os-plus-iii-port-smp-decls-interface INTERFACE "port/smp-common"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-port-smp-decls-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-port-smp-decls ALIAS
  micro-os-plus-iii-port-smp-decls-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-port-smp-decls -> micro-os-plus-iii-port-smp-decls-interface"
)

add_library (
  micro-os-plus::port-smp-decls ALIAS
  micro-os-plus-iii-port-smp-decls-interface
)
message (
  VERBOSE
  "> micro-os-plus::port-smp-decls -> micro-os-plus-iii-port-smp-decls-interface"
)

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.
add_library (
  micro-os-plus-iii-test-support-interface INTERFACE EXCLUDE_FROM_ALL
)

target_include_directories (
  micro-os-plus-iii-test-support-interface
  INTERFACE "tests/smp-support/include"
)

target_sources (
  micro-os-plus-iii-test-support-interface
  INTERFACE "tests/smp-support/src/board-contract.cpp"
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-test-support-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-test-support ALIAS
  micro-os-plus-iii-test-support-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-test-support -> micro-os-plus-iii-test-support-interface"
)

add_library (
  micro-os-plus::test-support ALIAS micro-os-plus-iii-test-support-interface
)
message (
  VERBOSE
  "> micro-os-plus::test-support -> micro-os-plus-iii-test-support-interface"
)

# -----------------------------------------------------------------------------
