#!/usr/bin/env python3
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
"""Refresh the "What it does" lines of docs/tests/TEST-List.md from
docs/tests/TESTS-CATALOG.md, so that the two documents stay in sync.

    update-test-list-descriptions.py [--check] [<TEST-List.md> [<TESTS-CATALOG.md>]]

Every per-platform table of TEST-List.md is an HTML table whose test rows
(<tr class="test">) are each followed by a description row (<tr class="desc">).
This script rewrites only the description rows; the matrix itself (folders,
boot code, sources, probes, commands) is not touched.

How a description is found, for a test of a platform:
  1. the catalogue's per-board table (Test | Board | What it does), for that
     board and test;
  2. the catalogue section of the test's architecture (AArch: §5, plus §6 for
     the Luckfox Lyra; Cortex-M: §7; RISC-V: §7a; POSIX: §8), then the
     portable suites (§4), then any other section;
  3. a pointer such as "The harness suites (§4)." or "As on the Pis (§5)" is
     replaced by the text it points to;
  4. `<test>_200`/`_250`, `<test>-ram` and an upstream `<suite>-test` take the
     description of the test they are built from.
A test with no description is reported, and the script exits with 1.

With --check nothing is written; the exit code is 1 when the file would change.
"""
import html
import json
import re
import sys
from pathlib import Path

ARCH_SECTIONS = {"2": ["5", "4"], "3": ["5", "4"], "4": ["7", "4"],
                 "5": ["7a", "4"], "6": ["8", "4"]}


def split_cells(line):
    return [c.strip().replace("\\|", "|")
            for c in re.split(r"(?<!\\)\|", line.strip().strip("|"))]


def names(cell):
    out = re.findall(r"`([^`]+)`", cell)
    m = re.search(r"`([\w-]*?)(\d+)`\s*…\s*`([\w-]*?)(\d+)`", cell)
    if m and m.group(1) == m.group(3):
        out += [f"{m.group(1)}{i}" for i in range(int(m.group(2)), int(m.group(4)) + 1)]
    return out


def parse_catalogue(text):
    table, sec, hdr = {}, "?", None
    for line in text.split("\n"):
        if line.startswith("## "):
            sec, hdr = line[3:].split(".")[0].strip(), None
            continue
        if not line.startswith("|"):
            hdr = None
            continue
        c = split_cells(line)
        if hdr is None:
            if len(c) > 1 and "What it does" in c[1]:
                hdr = c
            elif len(c) > 2 and c[1] == "Board" and "What it does" in c[2]:
                hdr = c
            continue
        if set(line.replace("|", "").strip()) <= set("-: "):
            continue
        if hdr[1] == "Board":
            for n in names(c[0]):
                for board in re.findall(r"`([^`]+)`", c[1]):
                    table.setdefault("board", {})[board + ":" + n] = c[2]
        else:
            for n in names(c[0]):
                table.setdefault(sec, {}).setdefault(n, c[1])
    return table


def describe(D, name, top, plat):
    order = list(ARCH_SECTIONS.get(top, []))
    if "luckfox" in plat:
        order = ["6"] + order
    every = order + [k for k in D if k not in order and k != "board"]

    def raw(n):
        for s in every:
            if n in D[s]:
                return D[s][n], s
        return None, None

    def get(n):
        key = plat + ":" + n
        if key in D.get("board", {}):
            return D["board"][key]
        d, s = raw(n)
        if not d:
            return None
        m = re.match(r"^The (?:harness|upstream) suites? \(§4\)[.:]?\s*(.*)$", d.strip())
        if m and n in D.get("4", {}):
            tail = [x for x in re.split(r"(?<=\.)\s+", m.group(1))
                    if f"`{n}`" in x or (n == "cmsis-os-validator" and "validator" in x)]
            return (D["4"][n] + " " + " ".join(tail)).strip()
        for ref, s2 in (("(§4)", "4"), ("(§5)", "5")):
            if ref in d and n in D.get(s2, {}) and D[s2][n] != d:
                return D[s2][n] + " " + d.replace(" " + ref, "")
        if s not in order and s != "4" and top == "5" and "pico2" in plat:
            d += " (The Cortex-M Pico 2 test of the same name, built for the Hazard3 harts.)"
        return d

    d = get(name)
    if d:
        return d
    m = re.match(r"^(.*)_(\d{3})$", name)
    if m and get(m.group(1)):
        return get(m.group(1)) + f" This variant runs at {m.group(2)} MHz."
    m = re.match(r"^(.*)-test$", name)
    if m and get(m.group(1)):
        return get(m.group(1))
    m = re.match(r"^(.*)-ram$", name)
    if m and get(m.group(1)):
        return get(m.group(1)) + " This variant runs from SRAM."
    return None


def inline(t):
    out = []
    for i, seg in enumerate(t.split("`")):
        if i % 2:
            out.append("<code>" + html.escape(seg, quote=False) + "</code>")
        else:
            seg = html.escape(seg.replace("<br>", "\x00"), quote=False)
            seg = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", seg)
            seg = re.sub(r"(?<![\w*])_(.+?)_(?!\w)", r"<em>\1</em>", seg)
            seg = re.sub(r"\[([^\]]+)\]\(([^)]+)\)", r'<a href="\2">\1</a>', seg)
            out.append(seg.replace("\x00", "<br>"))
    return "".join(out)


def main(argv):
    check = "--check" in argv
    args = [a for a in argv if a != "--check"]
    here = Path(__file__).resolve().parent.parent / "tests"
    test_list = Path(args[0]) if args else here / "TEST-List.md"
    catalogue = Path(args[1]) if len(args) > 1 else here / "TESTS-CATALOG.md"

    D = parse_catalogue(catalogue.read_text(encoding="utf-8"))
    lines = test_list.read_text(encoding="utf-8").split("\n")
    top, plat, name, missing, count = "?", "", None, [], 0
    for i, line in enumerate(lines):
        m = re.match(r"^## (\d)\.", line)
        if m:
            top = m.group(1)
        m = re.match(r"^### [\d.]+ `([^`]+)`", line)
        if m:
            plat = m.group(1)
        m = re.match(r'^<tr class="test"><td><code>([^<]+)</code>', line)
        if m:
            name = m.group(1)
            continue
        m = re.match(r'^<tr class="desc"><td colspan="(\d+)">', line)
        if m and name:
            d = describe(D, name, top, plat)
            count += 1
            if not d:
                missing.append(f"{plat}: {name}")
                d = "(no description in TESTS-CATALOG.md)"
            lines[i] = (f'<tr class="desc"><td colspan="{m.group(1)}">'
                        f"<strong>What it does:</strong> {inline(d)}</td></tr>")
            name = None
    new = "\n".join(lines)
    changed = new != test_list.read_text(encoding="utf-8")
    print(f"{count} descriptions, {len(missing)} missing, "
          f"{'would change' if check and changed else 'changed' if changed else 'unchanged'}")
    for x in missing:
        print("  missing:", x)
    if changed and not check:
        test_list.write_text(new, encoding="utf-8")
    return 1 if missing or (check and changed) else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
