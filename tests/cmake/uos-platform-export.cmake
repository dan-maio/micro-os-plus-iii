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

# Included at the end of every platform's CMakeLists.txt. The suite's
# tests-main.cmake adds the platform as a sub-folder and includes its
# cmake/artefacts.cmake afterwards, at the top level; the board facts the
# platform set (cmake/board.cmake, cmake/platform-library.cmake: UOS_BOARD_*,
# BOARD, ...) are copied to the parent scope so that artefacts.cmake sees them.
# CMake's own variables are left alone.

get_cmake_property (_uos_vars VARIABLES)
foreach (_uos_var IN LISTS _uos_vars)
  if (_uos_var MATCHES "^(CMAKE_|PROJECT_|_uos_var|ARGC|ARGV|ARGN)"
      OR _uos_var
         MATCHES
         "_(SOURCE_DIR|BINARY_DIR|IS_TOP_LEVEL|DESCRIPTION|HOMEPAGE_URL|VERSION.*)$"
  )
    continue ()
  endif ()
  set (
    ${_uos_var}
    "${${_uos_var}}"
    PARENT_SCOPE
  )
endforeach ()
