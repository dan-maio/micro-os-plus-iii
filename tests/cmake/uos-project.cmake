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

# What the SMP test project adds to the suite's tests-main.cmake, included at
# the end of every platform's cmake/dependencies-folders.cmake (before the
# folders are added):
#
# * uos_add_app (), the board tests' application helper;
# * UOS_<PACKAGE>_DIR and UOS_<PACKAGE>_ROOT for each linked package
#   (build/<config>/xpacks/@micro-os-plus/micro-os-plus-iii-<package>): its real
#   folder, and its folder through the link; the platforms name files in them
#   (the board facts, the drivers);
# * a clear error when a package is not linked into the build folder.

include ("${CMAKE_SOURCE_DIR}/../cmake/uos-app.cmake")

foreach (_dep IN LISTS xpack_dependencies_folders)
  string (REGEX MATCH "/xpacks/@micro-os-plus/(micro-os-plus-iii-[a-z0-9-]+)$"
                _m "${_dep}"
  )
  if (_m)
    set (_port "${CMAKE_MATCH_1}")
    if (NOT EXISTS "${_dep}/CMakeLists.txt")
      message (
        FATAL_ERROR "${_port} is not linked into this build folder.\n"
                    "Run: xpm run link-dependencies --config <configuration>"
      )
    endif ()
    string (REPLACE "micro-os-plus-iii-" "" _var "${_port}")
    string (TOUPPER "${_var}" _var)
    string (REPLACE "-" "_" _var "${_var}")
    get_filename_component (UOS_${_var}_DIR "${_dep}" REALPATH)
    set (UOS_${_var}_ROOT "${_dep}")
    message (STATUS "µOS++ III ${_port}: ${UOS_${_var}_DIR}")
  endif ()
endforeach ()
