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

# Show, for every build folder, where each dependency really resolves: into
# the xPacks store (a released version) or into a working tree (linked).
# BUILD-AND-TEST.md, Appendix B.3.
#
# Usage: list-links.sh [tests-folder]   (default: the current folder)

set -u
tests_path="${1:-.}"
store="${XPACKS_STORE:-${HOME}/.local/xPacks}"
store="$(cd "${store}" 2>/dev/null && pwd -P || echo "${store}")"

for build in "${tests_path}"/build/*/; do
  [[ -d "${build}xpacks" ]] || continue
  echo "== $(basename "${build}")"
  find "${build}xpacks" -mindepth 2 -maxdepth 2 -type l -not -path '*/.bin/*' |
    sort | while read -r link; do
      target="$(readlink -f "${link}")"
      case "${target}" in
        "${store}"/*) kind='store ' ;;
        *) kind='linked' ;;
      esac
      printf '   %s %-50s -> %s\n' "${kind}" "${link#"${build}xpacks/"}" "${target}"
    done
done
