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

# The top `CMakeLists.txt` disables the C extensions (`-std=c11`), but the
# RP2350 code of the SDK (for example `runtime_init.c`) uses the GNU `asm`
# keyword, which GCC recognises only with the extensions (`-std=gnu11`).
# This file is included after that setting, and before the targets are
# created, so the extensions are enabled for all the C sources of this
# platform.
set (CMAKE_C_EXTENSIONS ON)

# The board (selects `boards/pico2.h`, with `PICO_DEFAULT_LED_PIN`) and
# the Arm cores of the RP2350, in the secure state.
set (PICO_BOARD pico2)
set (PICO_PLATFORM rp2350-arm-s)

# The SDK would fetch and build `picotool`, to generate the UF2 files and
# to hash the RP2350 images after the link; the tests are programmed from
# the ELF files, with OpenOCD, so neither is needed.
set (PICO_NO_PICOTOOL 1)

# The tests use C++ exceptions; without this the SDK adds
# `-fno-exceptions`.
set (PICO_CXX_ENABLE_EXCEPTIONS 1)

# -----------------------------------------------------------------------------

# Create the listing files.
# set (XPACK_ENABLE_CREATE_LISTING true)

# -----------------------------------------------------------------------------
