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

message (
  VERBOSE
  "Including 'tests/platforms/${PLATFORM_NAME}/cmake/architecture-alias.cmake'..."
)

# The suite's platform contract: micro-os-plus::architecture names the port this
# platform links (micro-os-plus::iii-architecture-cortexm).
get_target_property (_uos_arch micro-os-plus::iii-architecture-cortexm ALIASED_TARGET)
if (NOT _uos_arch)
  set (_uos_arch micro-os-plus::iii-architecture-cortexm)
endif ()
add_library (micro-os-plus::architecture ALIAS ${_uos_arch})
message (VERBOSE "> micro-os-plus::architecture -> ${_uos_arch}")
