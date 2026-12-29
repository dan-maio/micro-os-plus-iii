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

# Platform specific definitions.

# -----------------------------------------------------------------------------

message (
  VERBOSE
  "Including 'tests/platforms/${PLATFORM_NAME}/cmake/definitions.cmake'..."
)

# -----------------------------------------------------------------------------

# Used by the platform library (`CMakeLists.txt`), to select the device in
# `cmsis_device.h` and the linker scripts of
# `@micro-os-plus/micro-os-plus-iii-devices-raspberrypi`.
set (xpack_device_compile_definition
     "MICRO_OS_PLUS_DEVICE_RASPBERRYPI_RP2350_ARM"
)
set (
  xpack_device_linker_scripts_folder
  "${CMAKE_SOURCE_DIR}/xpacks/@micro-os-plus/micro-os-plus-iii-devices-raspberrypi/linker-scripts/rp2350-arm"
)

# -----------------------------------------------------------------------------

# Create the listing files.
# set (XPACK_ENABLE_CREATE_LISTING true)

# -----------------------------------------------------------------------------
