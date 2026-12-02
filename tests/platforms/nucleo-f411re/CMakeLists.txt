# -----------------------------------------------------------------------------
#
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2023-2025 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
#
# -----------------------------------------------------------------------------

message (VERBOSE "Processing 'tests/platforms/nucleo-f411re'...")

# -----------------------------------------------------------------------------
set (xpack_create_listing true)

# set(xpack_create_hex true)

# -----------------------------------------------------------------------------
add_subdirectory ("stm32f411cubemx")

# TODO: update to separate device-stm32f4-extras, when ready.
add_subdirectory ("device")

include ("cmake/platform-library.cmake")

# The board facts, for cmake/artefacts.cmake (included at the top level).
include ("${CMAKE_SOURCE_DIR}/cmake/uos-platform-export.cmake")
