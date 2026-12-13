#!/bin/sh
# -----------------------------------------------------------------------------
# This file is part of the µOS++ project (https://micro-os-plus.github.io/).
# Copyright (c) 2026 Liviu Ionescu. All rights reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose is hereby granted, under the terms of the MIT license.
#
# If a copy of the license was not distributed with this file, it can be
# obtained from https://opensource.org/licenses/mit.
# -----------------------------------------------------------------------------
# md2pdf.sh <file.md>... : write <file>.pdf next to each Markdown file, with
# pandoc and WeasyPrint. The title is the file's first "# " heading, used as
# the PDF's title only (pagetitle): the heading itself is the visible title.
# TEST-List.md is set in landscape (its tables are wide); the rest in
# portrait (doc.css). Needs pandoc and weasyprint on the PATH.
set -eu
[ $# -ge 1 ] || { echo "usage: $0 <file.md>..." >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd -P)
for md in "$@"; do
  case "$(basename "$md")" in
    TEST-List.md) css="$here/doc-landscape.css" ;;
    *) css="$here/doc.css" ;;
  esac
  title=$(sed -n 's/^# //p' "$md" | head -n 1)
  dir=$(dirname "$md")
  base=$(basename "$md" .md)
  (cd "$dir" && pandoc "$base.md" -f gfm -s --metadata pagetitle="$title" \
     --pdf-engine=weasyprint --css="$css" -o "$base.pdf" 2>&1 |
     grep -v 'user-select\|Ignored' || true)
  echo "$dir/$base.pdf"
done
