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
# `add_subdirectory("xpacks/@micro-os-plus/micro-os-plus-iii-rtos")`
#
# This creates libraries that can be linked to a target with:
#
# ~~~
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-rtos)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-port-smp-decls)
# target_link_libraries(your-target PUBLIC micro-os-plus::iii-test-support)
# ~~~

# -----------------------------------------------------------------------------

# To access the optional functions, include the
# `cmake/micro-os-plus-build-helper.cmake` file from the
# `@micro-os-plus/build-helper` package.

if (COMMAND xpack_get_package_name_and_version)
  xpack_get_package_name_and_version (
    "${CMAKE_CURRENT_SOURCE_DIR}/package.json"
  )
  message (VERBOSE
           "Processing xpm package ${PACKAGE_JSON_NAME}@${PACKAGE_JSON_VERSION}..."
  )
endif ()

# -----------------------------------------------------------------------------

if(CMAKE_VERSION VERSION_LESS 3.20)
  message(FATAL_ERROR
    "@micro-os-plus/micro-os-plus-iii-rtos requires CMake 3.20 or later;"
    "found ${CMAKE_VERSION}")
endif()

# -----------------------------------------------------------------------------

# https://cmake.org/cmake/help/v3.20/command/add_library.html?highlight=interface#interface-libraries
# Interface libraries are the main targets, which consumers (like embedded
# applications) link against. It defines the public API and properties of the
# library; sources are propagated to and compiled by each consumer.
#
# When the XCDL component requests them in `cdlArtefacts`, an objects library
# and/or a static library are also defined, each built independently from the
# same public and private parts, so that the sources are compiled once for all
# the consumers, with their private settings, which do not reach them.
#
# The objects and static libraries carry no configuration of their own (the
# target options, the application configuration headers); the consumer must
# provide it to each of them that it uses (for example by prepending the
# compile options common to all its targets).

# Visibility keywords: PRIVATE applies to the target itself; INTERFACE passes
# properties up to targets that link against it; PUBLIC does both.

# -----------------------------------------------------------------------------

# µOS++ IIIe, a modern C++ framework for embedded platforms.

# The XCDL definitions are split into two libraries, one public and one private.

# The public part: the definitions also needed by the consumers, and the
# public parts of the dependencies.
add_library (micro-os-plus-iii-rtos-public-interface INTERFACE EXCLUDE_FROM_ALL)

target_include_directories (
  micro-os-plus-iii-rtos-public-interface
  INTERFACE "include"
            "include/cmsis-plus/legacy"
)

# The private part: the sources, and the definitions used only to compile
# them.
add_library (micro-os-plus-iii-rtos-private-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-rtos-private-interface
  INTERFACE "src/diag/trace-itm.cpp"
            "src/diag/trace-segger-rtt.cpp"
            "src/diag/trace-semihosting.cpp"
            "src/diag/trace.cpp"
            "src/driver/common.cpp"
            "src/driver/serial.cpp"
            "src/libc/_sbrk.c"
            "src/libc/newlib/c-newlib-reent.cpp"
            "src/libc/stdlib/assert.c"
            "src/libc/stdlib/atexit.cpp"
            "src/libc/stdlib/atexit.h"
            "src/libc/stdlib/exit.c"
            "src/libc/stdlib/init-fini.c"
            "src/libc/stdlib/malloc.cpp"
            "src/libc/stdlib/timegm.c"
            "src/libcpp/chrono.cpp"
            "src/libcpp/condition-variable.cpp"
            "src/libcpp/cxx.cpp"
            "src/libcpp/memory-resource.cpp"
            "src/libcpp/mutex.cpp"
            "src/libcpp/new.cpp"
            "src/libcpp/system-error.cpp"
            "src/libcpp/thread-cpp.h"
            "src/libcpp/thread.cpp"
            "src/memory/block-pool.cpp"
            "src/memory/first-fit-top.cpp"
            "src/memory/lifo.cpp"
            "src/posix-io/block-device-partition.cpp"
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
            "src/rtos/internal/os-flags.cpp"
            "src/rtos/internal/os-lists.cpp"
            "src/rtos/os-c-wrapper.cpp"
            "src/rtos/os-clocks.cpp"
            "src/rtos/os-condvar.cpp"
            "src/rtos/os-core.cpp"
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
            "src/semihosting/c-syscalls-semihosting.cpp"
            "src/startup/exception-handlers.c"
            "src/startup/initialise-free-store.cpp"
            "src/startup/initialize-hardware.c"
            "src/startup/reset-hardware.c"
            "src/startup/startup.cpp"
            "src/utils/lists.cpp"
)

# The full interface library: the public and the private parts, and the full
# interface libraries of the dependencies; the sources are compiled by each
# consumer.
add_library(micro-os-plus-iii-rtos-interface INTERFACE EXCLUDE_FROM_ALL)

target_link_libraries(micro-os-plus-iii-rtos-interface
  INTERFACE
    micro-os-plus-iii-rtos-public-interface
    micro-os-plus-iii-rtos-private-interface
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-rtos-public-interface)
  xpack_display_target_lists (micro-os-plus-iii-rtos-private-interface)
  xpack_display_target_lists (micro-os-plus-iii-rtos-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# Export an alias target using namespaced syntax (Project::Target). This is the
# canonical pattern for consumption via target_link_libraries(), whether the
# dependency is added via add_subdirectory(), FetchContent, or an installed
# package via find_package(). Using "::" lets CMake detect an invalid or
# misspelled target name at configure time, rather than silently passing it
# through to the linker as a plain string or flag. Note: alias targets are
# read-only; properties must be set on the underlying target, not on the alias
# itself.
# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-rtos ALIAS micro-os-plus-iii-rtos-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-rtos -> micro-os-plus-iii-rtos-interface"
)

# -----------------------------------------------------------------------------


# The C++ half of the SMP port contract, shared by the Arm ports (port/smp-common/README.md)..

# The XCDL definitions are split into two libraries, one public and one private.

# The public part: the definitions also needed by the consumers, and the
# public parts of the dependencies.
add_library (micro-os-plus-iii-port-smp-decls-public-interface INTERFACE EXCLUDE_FROM_ALL)

target_include_directories (
  micro-os-plus-iii-port-smp-decls-public-interface
  INTERFACE "port/smp-common"
)

# The private part: the sources, and the definitions used only to compile
# them.
add_library (micro-os-plus-iii-port-smp-decls-private-interface INTERFACE EXCLUDE_FROM_ALL)

# The full interface library: the public and the private parts, and the full
# interface libraries of the dependencies; the sources are compiled by each
# consumer.
add_library(micro-os-plus-iii-port-smp-decls-interface INTERFACE EXCLUDE_FROM_ALL)

target_link_libraries(micro-os-plus-iii-port-smp-decls-interface
  INTERFACE
    micro-os-plus-iii-port-smp-decls-public-interface
    micro-os-plus-iii-port-smp-decls-private-interface
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-port-smp-decls-public-interface)
  xpack_display_target_lists (micro-os-plus-iii-port-smp-decls-private-interface)
  xpack_display_target_lists (micro-os-plus-iii-port-smp-decls-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# Export an alias target using namespaced syntax (Project::Target). This is the
# canonical pattern for consumption via target_link_libraries(), whether the
# dependency is added via add_subdirectory(), FetchContent, or an installed
# package via find_package(). Using "::" lets CMake detect an invalid or
# misspelled target name at configure time, rather than silently passing it
# through to the linker as a plain string or flag. Note: alias targets are
# read-only; properties must be set on the underlying target, not on the alias
# itself.
# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-port-smp-decls ALIAS micro-os-plus-iii-port-smp-decls-interface
)
message (
  VERBOSE
  "> micro-os-plus::iii-port-smp-decls -> micro-os-plus-iii-port-smp-decls-interface"
)

add_library (
  micro-os-plus::port-smp-decls ALIAS micro-os-plus-iii-port-smp-decls-interface
)
message (
  VERBOSE
  "> micro-os-plus::port-smp-decls -> micro-os-plus-iii-port-smp-decls-interface"
)

# -----------------------------------------------------------------------------


# The test scaffolding the silicon ports share: hw_result.hpp (a run's verdict) and board-contract.cpp (a board's missing answer is a compile error)..

# The XCDL definitions are split into two libraries, one public and one private.

# The public part: the definitions also needed by the consumers, and the
# public parts of the dependencies.
add_library (micro-os-plus-iii-test-support-public-interface INTERFACE EXCLUDE_FROM_ALL)

target_include_directories (
  micro-os-plus-iii-test-support-public-interface
  INTERFACE "tests/smp-support/include"
)

# The private part: the sources, and the definitions used only to compile
# them.
add_library (micro-os-plus-iii-test-support-private-interface INTERFACE EXCLUDE_FROM_ALL)

target_sources (
  micro-os-plus-iii-test-support-private-interface
  INTERFACE "tests/smp-support/src/board-contract.cpp"
)

# The full interface library: the public and the private parts, and the full
# interface libraries of the dependencies; the sources are compiled by each
# consumer.
add_library(micro-os-plus-iii-test-support-interface INTERFACE EXCLUDE_FROM_ALL)

target_link_libraries(micro-os-plus-iii-test-support-interface
  INTERFACE
    micro-os-plus-iii-test-support-public-interface
    micro-os-plus-iii-test-support-private-interface
)

if (COMMAND xpack_display_target_lists)
  xpack_display_target_lists (micro-os-plus-iii-test-support-public-interface)
  xpack_display_target_lists (micro-os-plus-iii-test-support-private-interface)
  xpack_display_target_lists (micro-os-plus-iii-test-support-interface)
endif ()

# -----------------------------------------------------------------------------
# Alias.

# Export an alias target using namespaced syntax (Project::Target). This is the
# canonical pattern for consumption via target_link_libraries(), whether the
# dependency is added via add_subdirectory(), FetchContent, or an installed
# package via find_package(). Using "::" lets CMake detect an invalid or
# misspelled target name at configure time, rather than silently passing it
# through to the linker as a plain string or flag. Note: alias targets are
# read-only; properties must be set on the underlying target, not on the alias
# itself.
# https://cmake.org/cmake/help/v3.20/command/add_library.html#alias-libraries
add_library (
  micro-os-plus::iii-test-support ALIAS micro-os-plus-iii-test-support-interface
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

