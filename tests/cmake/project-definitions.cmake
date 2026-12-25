# -----------------------------------------------------------------------------
# DO NOT EDIT! Automatically generated from template file:
# build-helper/templates/common/tests/cmake/project-definitions-liquid.cmake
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

# -----------------------------------------------------------------------------
# Project specific definitions.

set (xpack_dependencies_tests_folders)

set (XPACK_ENABLE_RTOS_APIS_TEST true)
set (XPACK_ENABLE_UNIT_CPP_API_TEST true)
set (XPACK_ENABLE_UNIT_C_API_TEST true)
set (XPACK_ENABLE_UNIT_POSIX_IO_TEST true)
set (XPACK_ENABLE_UNIT_POSIX_LAYER_TEST true)
set (XPACK_ENABLE_MUTEX_STRESS_TEST true)
set (XPACK_ENABLE_CMSIS_OS_VALIDATOR_TEST true)

# Each test has its own library. Add only those enabled.
if (XPACK_ENABLE_RTOS_APIS_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/rtos-apis"
  )
endif ()

if (XPACK_ENABLE_UNIT_CPP_API_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/unit-cpp-api"
  )
endif ()

if (XPACK_ENABLE_UNIT_C_API_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/unit-c-api"
  )
endif ()

if (XPACK_ENABLE_UNIT_POSIX_IO_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/unit-posix-io"
  )
endif ()

if (XPACK_ENABLE_UNIT_POSIX_LAYER_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/unit-posix-layer"
  )
endif ()

if (XPACK_ENABLE_MUTEX_STRESS_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/mutex-stress"
  )
endif ()

if (XPACK_ENABLE_CMSIS_OS_VALIDATOR_TEST)
  list (
    APPEND
    xpack_dependencies_tests_folders
    "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-tests-sources/sources/cmsis-os-validator"
  )
endif ()

# -----------------------------------------------------------------------------

set (XPACK_ENABLE_REPORT_SIZE true)
set (XPACK_ENABLE_CREATE_HEX false)
set (XPACK_ENABLE_CREATE_LISTING false)

# -----------------------------------------------------------------------------
