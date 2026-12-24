#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check that screens name a type role rather than a font number.

src/ui/Type.h is the console's type scale: Display, Text and Caption, three
roles over the panel's three bitmap fonts. A screen that passes `4`, `2` or
`1` as a font has chosen a size rather than said what the words are for, and
that is how the console came to look like a clutter of sizes.

    python tools/check_type.py
    python tools/check_type.py --update-baseline

A ratchet, as check_frame_rules.py is: the tree had about nine hundred such
numbers when the roles arrived, so a per-file count is recorded and the check
fails only when a count goes up. Convert a file and lower the ratchet with
--update-baseline; it can never climb back.

What it counts: a literal 1, 2 or 4 in the font position of the calls that
take one -- drawString, textWidth, fontHeight, Lang::lineHeight, and the Ui
helpers fitted, fitInto, shortenInto, wrapLines, drawLabel, drawWrappedText,
drawLines and drawButton. A number kept in a variable first is not seen;
review catches that, as it catches the two rules a machine cannot: Text never
shrinks to Caption to fit, and no sentence is set in Caption.
"""

import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASELINE = os.path.join(ROOT, "tools", "type_baseline.json")
SCAN_DIRS = [("src", "games"), ("src", "ui"), ("src", "engine")]

# Call name -> the index of its font argument. -1 is the last argument.
FONT_ARG = {
    "drawString": 3,
    "textWidth": -1,
    "fontHeight": 0,
    "lineHeight": 0,
    "fitted": 3,
    "fitInto": 5,
    "shortenInto": 5,
    "wrapLines": 3,
    "drawLabel": 4,
    "drawWrappedText": 4,
    "drawLines": 6,
    "drawButton": 7,
}
CALL = re.compile(r"\b(%s)\s*\(" % "|".join(FONT_ARG))
RAW = {"1", "2", "4"}
LINE_COMMENT = re.compile(r"//[^\n]*")
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.S)
STRING_LITERAL = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'')


def strip(code):
    code = STRING_LITERAL.sub('""', code)
    code = BLOCK_COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), code)
    return LINE_COMMENT.sub("", code)


def arguments(code, start):
    """The top-level arguments of the call whose '(' is at code[start]."""
    depth, args, cur = 0, [], []
    for ch in code[start:]:
        if ch in "([{":
            depth += 1
            if depth == 1:
                continue
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                args.append("".join(cur).strip())
                return args
        elif ch == "," and depth == 1:
            args.append("".join(cur).strip())
            cur = []
            continue
        cur.append(ch)
    return None


def raw_fonts(code):
    """(line number, call) for each call given a font number."""
    found = []
    for m in CALL.finditer(code):
        open_at = m.end() - 1
        args = arguments(code, open_at)
        if not args:
            continue
        # A declaration or definition names a type before the font, and a
        # default is a role there too, but it is not a call.
        if any(re.match(r"(?:const\s+)?\w+[\s&\*]+\w+(\s*=.*)?$", a) for a in args):
            continue
        index = FONT_ARG[m.group(1)]
        if index >= len(args) or (index < 0 and len(args) < 2):
            continue
        if args[index].strip() in RAW:
            found.append((code.count("\n", 0, m.start()) + 1, m.group(1)))
    return found


def source_files():
    for parts in SCAN_DIRS:
        directory = os.path.join(ROOT, *parts)
        for name in sorted(os.listdir(directory)):
            if name.endswith((".cpp", ".h")):
                yield "/".join(parts) + "/" + name, os.path.join(directory, name)


def counts():
    result, where = {}, {}
    for rel, path in source_files():
        with open(path, encoding="utf-8", errors="replace") as handle:
            found = raw_fonts(strip(handle.read()))
        if found:
            result[rel] = len(found)
            where[rel] = found
    return result, where


def main():
    current, where = counts()
    if "--update-baseline" in sys.argv:
        with open(BASELINE, "w", encoding="utf-8", newline="\n") as handle:
            json.dump(current, handle, indent=2, sort_keys=True)
            handle.write("\n")
        print("check_type: baseline written, %d font numbers in %d files"
              % (sum(current.values()), len(current)))
        return 0
    try:
        with open(BASELINE, encoding="utf-8") as handle:
            baseline = json.load(handle)
    except FileNotFoundError:
        baseline = {}
    problems = []
    for rel, n in sorted(current.items()):
        allowed = baseline.get(rel, 0)
        if n > allowed:
            lines = ", ".join("%d (%s)" % w for w in where[rel])
            problems.append("%s passes %d font numbers where the baseline allows %d -- "
                            "name a role from src/ui/Type.h instead (Ui::Type::Display, "
                            "Text or Caption). Lines: %s" % (rel, n, allowed, lines))
    if problems:
        print("check_type: FAILED")
        for p in problems:
            print("  - " + p)
        return 1
    lower = sorted(rel for rel, n in baseline.items() if current.get(rel, 0) < n)
    print("check_type: OK -- %d font numbers left in %d files"
          % (sum(current.values()), len(current)))
    if lower:
        print("  fewer than the baseline in: " + ", ".join(lower))
        print("  Re-run with --update-baseline to lower the ratchet.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
