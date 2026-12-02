# -----------------------------------------------------------------------------
#
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2022-2025 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
#
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/raspberrypi-pico'...")

# -----------------------------------------------------------------------------

# set(xpack_create_listing true) set(xpack_create_hex true)

# https://github.com/raspberrypi/pico-sdk-tools/releases Download, unpack and
# rename the executable to avoid conflicts.
set (pico_openocd "openocd")
# set(pico_openocd "pico-openocd")

# -----------------------------------------------------------------------------

# Currently there is no separate device package, the definitions are here is a
# separate folder.
add_subdirectory ("device")

include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
