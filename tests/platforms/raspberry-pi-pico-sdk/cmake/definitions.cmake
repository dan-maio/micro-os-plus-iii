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

# The board (selects `boards/pico.h`, the boot stage 2 for the W25Q080
# flash, and `PICO_DEFAULT_LED_PIN`).
set (PICO_BOARD pico)

# The tests use C++ exceptions; without this the SDK adds
# `-fno-exceptions`.
set (PICO_CXX_ENABLE_EXCEPTIONS 1)

# -----------------------------------------------------------------------------

# Create the listing files.
# set (XPACK_ENABLE_CREATE_LISTING true)

# -----------------------------------------------------------------------------
