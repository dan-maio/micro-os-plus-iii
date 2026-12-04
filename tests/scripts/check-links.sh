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

# Fail if a linked dependency of a build folder, or a machine-wide `.link`
# of a package that this suite provides, points outside this suite (the
# method of BUILD-AND-TEST.md, Appendix B.8). One suite is active on a
# machine at a time; to switch, run `xpm run xpm-link-submodules` at the
# root of the one that becomes active.
#
# Usage: check-links.sh [suite-root]
# Run from rtos/tests (the xpm actions run there). Without an argument, the
# suite is the superproject of this repository; a stand-alone clone of the
# kernel is not a suite, and the check is skipped.

set -u
if [[ $# -ge 1 ]]; then
  suite_path="$(cd "$1" && pwd -P)"
else
  suite_path="$(git rev-parse --show-superproject-working-tree 2>/dev/null)"
  if [[ -z "${suite_path}" ]]; then
    echo "check-links: not inside a superproject; skipped"
    exit 0
  fi
  suite_path="$(cd "${suite_path}" && pwd -P)"
fi
tests_path="${suite_path}/rtos/tests"
# The store, as xpm chooses it: XPACKS_STORE_FOLDER (or the former
# XPACKS_REPO_FOLDER), else the platform's default (macOS ~/Library/xPacks,
# Windows %APPDATA%\xPacks, the others ~/.local/xPacks). XPACKS_STORE, this
# script's own name, still overrides them.
case "$(uname -s)" in
  Darwin) default_store="${HOME}/Library/xPacks" ;;
  MINGW* | MSYS* | CYGWIN*) default_store="${APPDATA:-${HOME}}/xPacks" ;;
  *) default_store="${HOME}/.local/xPacks" ;;
esac
store="${XPACKS_STORE:-${XPACKS_STORE_FOLDER:-${XPACKS_REPO_FOLDER:-${default_store}}}}"
store="$(cd "${store}" 2>/dev/null && pwd -P || echo "${store}")"
status=0

# 1. The build folders: a link is either the store (released) or this suite.
for build in "${tests_path}"/build/*/; do
  [[ -d "${build}xpacks" ]] || continue
  while read -r link; do
    target="$(readlink -f "${link}")"
    case "${target}" in
      "${suite_path}"/* | "${store}"/*) ;;
      *)
        echo "error: $(basename "${build}"): ${link#"${build}xpacks/"} -> ${target}"
        status=1
        ;;
    esac
  done < <(find "${build}xpacks" -mindepth 2 -maxdepth 2 -type l -not -path '*/.bin/*')
done

# 2. The machine-wide links of the packages that this suite contains.
while read -r manifest; do
  name="$(node -p "require('${manifest}').name" 2>/dev/null)" || continue
  [[ -n "${name}" && "${name}" != "undefined" ]] || continue
  link="${store}/${name}/.link"
  [[ -L "${link}" ]] || continue
  target="$(readlink -f "${link}")"
  case "${target}" in
    "${suite_path}"/*) ;;
    *)
      echo "error: ${name}: the machine-wide link points to ${target}"
      status=1
      ;;
  esac
done < <(find "${suite_path}/rtos" "${suite_path}/targets" "${suite_path}/3rd-party" \
  -maxdepth 4 -name package.json -not -path '*/node_modules/*' \
  -not -path '*/xpacks/*' -not -path '*/build/*' -not -path '*/tests/*' 2>/dev/null)

if [[ ${status} -eq 0 ]]; then
  echo "check-links: all links point into ${suite_path} or into the store"
else
  echo "check-links: run 'xpm run xpm-link-submodules' at ${suite_path}," \
    "then 'xpm run link-dependencies --config <configuration>'" >&2
fi
exit ${status}
