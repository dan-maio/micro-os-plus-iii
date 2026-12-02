# -----------------------------------------------------------------------------
# DO NOT EDIT! Automatically generated from build-helper/templates.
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

# Generate the compile_commands.json file to feed the indexer. Highly
# recommended, to help IDEs construct the index.
set (CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Enable this to see the dependency graph. set_property(GLOBAL PROPERTY
# GLOBAL_DEPENDS_DEBUG_MODE 1)

# -----------------------------------------------------------------------------

# Bare-metal executables have the .elf extension.
if (CMAKE_SYSTEM_NAME STREQUAL "Generic")
  set (CMAKE_EXECUTABLE_SUFFIX ".elf")
endif ()

# -----------------------------------------------------------------------------
# Non-target specific definitions.

# The globals must be included in this scope, before creating any targets. The
# compile options, symbols and include folders apply to all compiled sources,
# from all libraries.
if ("${CMAKE_HOST_SYSTEM_NAME}" STREQUAL "Windows")
  set (extension ".cmd")
endif ()

# Define `micro-os-plus::common-options` with the compile & link options common
# to all platforms.
include ("cmake/common-options.cmake")

# Platform specific definitions.
include ("platforms/${PLATFORM_NAME}/cmake/definitions.cmake")

# Set `xpack_dependencies_folders` with the platform specific dependencies.
include ("platforms/${PLATFORM_NAME}/cmake/dependencies-folders.cmake")

# UNTIL THE BOARD FACTS MOVE INTO THE PLATFORMS: the platforms of the ports
# read UOS_<PORT>_DIR, the port's real folder behind its link in
# build/<config>/xpacks/@micro-os-plus/ (`xpm run link-deps --config <config>`).
# The real path, so that the board scripts find the kernel next to the port.
foreach (_dep IN LISTS xpack_dependencies_folders)
  string (REGEX MATCH "/xpacks/@micro-os-plus/(micro-os-plus-iii-[a-z0-9-]+)$" _m "${_dep}")
  if (_m)
    set (_port "${CMAKE_MATCH_1}")
    if (NOT EXISTS "${_dep}/CMakeLists.txt")
      message (FATAL_ERROR "${_port} is not linked into this build folder.\n"
        "Run: xpm run link-deps --config <configuration>")
    endif ()
    string (REPLACE "micro-os-plus-iii-" "" _var "${_port}")
    string (TOUPPER "${_var}" _var)
    string (REPLACE "-" "_" _var "${_var}")
    get_filename_component (UOS_${_var}_DIR "${_dep}" REALPATH)
    # The package's folder as it is added (through the link), for the
    # platforms that name files in it (the packages' CMakeLists.txt are
    # generated from xCDL and set no variables).
    set (UOS_${_var}_ROOT "${_dep}")
    message (STATUS "µOS++ III ${_port}: ${UOS_${_var}_DIR}")
  endif ()
endforeach ()

# Iterate the platform dependencies and `add_subdirectory()`.
xpack_add_dependencies_subdirectories (
  "${xpack_dependencies_folders}" "xpacks-bin"
)

# -----------------------------------------------------------------------------

# Add the project library, defined one level above.
message (VERBOSE "Adding top library...")
add_subdirectory (".." "top-bin")

# -----------------------------------------------------------------------------
# Platform specifics.

# Add the platform specific targets and tests. For consistency, the binaries are
# created in the `platform-bin` folder.
add_subdirectory ("platforms/${PLATFORM_NAME}" "platform-bin")

# -----------------------------------------------------------------------------
