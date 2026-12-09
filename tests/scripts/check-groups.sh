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

# For every group action, check that each configuration it names is defined
# (BUILD-AND-TEST.md, Appendix B.9), and that each action it calls exists;
# the same for the family actions (test-<family>-cmake-all, upstream's
# names). Nothing is run: xpm only expands the actions (--dry-run).
#
# Usage: check-groups.sh   (from rtos/tests; `xpm run check-groups`)

set -u
status=0

groups="install install-selected install-ci install-latest install-all install-boards
test test-selected test-ci test-latest test-all build-boards"

# The configurations named by the groups.
for group in ${groups}; do
  configs="$(xpm run --dry-run "${group}" 2>/dev/null |
    sed -n 's/.*--config \([^ ]*\).*/\1/p' | sort -u)"
  actions="$(xpm run --dry-run "${group}" 2>/dev/null |
    sed -n 's/^> xpm run \([^ ]*\)$/\1/p' | sort -u)"
  count=0
  missing=0
  for config in ${configs}; do
    count=$((count + 1))
    if ! xpm run --dry-run setup --config "${config}" > /dev/null 2>&1; then
      echo "error: ${group}: '${config}' is not a defined configuration"
      missing=$((missing + 1))
      status=1
    fi
  done
  for action in ${actions}; do
    count=$((count + 1))
    if ! out="$(xpm run --dry-run "${action}" 2>&1)"; then
      echo "error: ${group}: action '${action}' is not defined"
      missing=$((missing + 1))
      status=1
    else
      for config in $(sed -n 's/.*--config \([^ ]*\).*/\1/p' <<< "${out}" | sort -u); do
        if ! xpm run --dry-run setup --config "${config}" > /dev/null 2>&1; then
          echo "error: ${group} -> ${action}: '${config}' is not a defined configuration"
          missing=$((missing + 1))
          status=1
        fi
      done
    fi
  done
  printf '%-18s %3d names, %d undefined\n' "${group}" "${count}" "${missing}"
done

# The family actions, as upstream names them: every action they call must
# exist.
aliases="test-synthetic-posix-cmake-all test-qemu-cortex-cmake-all"
count=0
missing=0
for alias in ${aliases}; do
  for action in $(xpm run --dry-run "${alias}" 2>/dev/null |
    sed -n 's/^> xpm run \([^ ]*\)\( --ignore-errors\)\{0,1\}$/\1/p' | sort -u); do
    count=$((count + 1))
    if ! xpm run --dry-run "${action}" > /dev/null 2>&1; then
      echo "error: family action ${alias}: action '${action}' is not defined"
      missing=$((missing + 1))
      status=1
    fi
  done
done
printf '%-18s %3d names, %d undefined\n' "family actions" "${count}" "${missing}"

exit ${status}
