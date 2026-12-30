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

# The sanitizers of the POSIX port's builds (docs/posix-arch-port.md §21):
#
#   -D UOS_SANITIZE=address | undefined | address,undefined | thread
#   -D UOS_SANITIZE_NO_VPTR=ON   with undefined, drop the vptr check
#
# The flags go to the port's interface target, so that every native image is
# compiled and linked with them. The port's CMakeLists.txt is generated from
# xcdl-package.jsonc, which cannot hold a cache option, so the test platform,
# the only consumer, declares it.

set (UOS_SANITIZE "" CACHE STRING
     "Sanitizers to build with: address, undefined, address,undefined, thread")
option (UOS_SANITIZE_NO_VPTR
        "With UOS_SANITIZE=undefined, drop the vptr check" OFF)

if (UOS_SANITIZE)
  set (_uos_sanitize_opts "-fsanitize=${UOS_SANITIZE}" -fno-omit-frame-pointer)
  if (UOS_SANITIZE_NO_VPTR)
    list (APPEND _uos_sanitize_opts -fno-sanitize=vptr)
  endif ()
  target_compile_options (micro-os-plus-iii-architecture-synthetic-posix-interface
                          INTERFACE ${_uos_sanitize_opts})
  target_link_options (micro-os-plus-iii-architecture-synthetic-posix-interface
                       INTERFACE ${_uos_sanitize_opts})
  message (STATUS "µOS++ III POSIX port: -fsanitize=${UOS_SANITIZE}")
endif ()
