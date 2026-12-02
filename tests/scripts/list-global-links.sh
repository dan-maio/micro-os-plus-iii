#!/usr/bin/env bash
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

# List the machine-wide links created by `xpm link` (the `.link` entries of
# the xPacks store) and the checkout each one points into.
# BUILD-AND-TEST.md, Appendix B.7.

set -u
store="${XPACKS_STORE:-${HOME}/.local/xPacks}"

find "${store}" -mindepth 2 -maxdepth 3 -name .link | sort | while read -r link; do
  pkg="${link#"${store}/"}"
  pkg="${pkg%/.link}"
  target="$(readlink -f "${link}")"
  [[ -e "${target}" ]] || target="${target} (MISSING)"
  printf '%-50s -> %s\n' "${pkg}" "${target}"
done
