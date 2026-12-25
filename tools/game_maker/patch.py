# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A repair round shows the model only what failed, and takes back edits.

On a computer with no graphics card the model writes a few tokens a second,
so a repair that resent both files and had them rewritten cost as long as
the first round and could break what already worked. Instead the model is
shown each problem with the lines it names (numbered, a dozen either side),
and answers with search-and-replace edits:

    // FILE: AppleCount.cpp
    <<<<<<< SEARCH
    the lines as they are
    =======
    the lines as they should be
    >>>>>>> REPLACE

An edit is applied only where its SEARCH text is found exactly once --
first as written, then ignoring indentation and trailing spaces. One that
cannot be placed is reported back in the next round, with the lines nearest
to it; nothing is guessed. Pure Python, no model and no files: tested by
test_patch.py beside it.
"""

import re

CONTEXT = 12          # lines shown either side of a line a problem names
MAX_SHOWN = 160       # lines of one file shown at most

EDIT = re.compile(
    r"(?://\s*FILE:\s*(?P<file>\S+)\s*\n)?\s*<{5,}\s*SEARCH\s*\n(?P<search>.*?)\n?={5,}\s*\n"
    r"(?P<replace>.*?)\n?>{5,}\s*REPLACE", re.S)
NUMBERED = re.compile(r"^\s*\d+\s*\| ?", re.M)


def named_lines(problems, name):
    """The line numbers the problems name in the file called name."""
    lines = set()
    for p in problems:
        for m in re.finditer(re.escape(name) + r"[:(](\d+)", p):
            lines.add(int(m.group(1)))
    return sorted(lines)


def excerpt(text, lines, context=CONTEXT, limit=MAX_SHOWN):
    """The named lines of text and those round them, numbered; '...' between
    the pieces. With no line named, the whole file up to limit lines."""
    rows = text.split("\n")
    if not lines:
        keep = range(min(len(rows), limit))
    else:
        want = set()
        for n in lines:
            want.update(range(max(1, n - context), min(len(rows), n + context) + 1))
        keep = [n - 1 for n in sorted(want)][:limit]
    out, last = [], None
    for i in keep:
        if last is not None and i != last + 1:
            out.append("   ...")
        out.append("%4d| %s" % (i + 1, rows[i]))
        last = i
    if not lines and len(rows) > limit:
        out.append("   ... (%d more lines)" % (len(rows) - limit))
    return "\n".join(out)


def parse(answer):
    """[(file or None, search, replace)] in the order the answer gives them."""
    edits = []
    for m in EDIT.finditer(answer):
        search = NUMBERED.sub("", m.group("search")) if _all_numbered(m.group("search")) \
            else m.group("search")
        edits.append((m.group("file"), search, m.group("replace")))
    return edits


def _all_numbered(block):
    rows = [r for r in block.split("\n") if r.strip()]
    return bool(rows) and all(NUMBERED.match(r) for r in rows)


def _loose(s):
    return [r.strip() for r in s.strip("\n").split("\n")]


def apply(files, edits):
    """files: {name: text}. Returns (files after the edits, [what could not
    be applied, in words]). An edit naming no file goes to the only file its
    SEARCH text is found in."""
    files = dict(files)
    failed = []
    for name, search, replace in edits:
        targets = [name] if name in files else [n for n in files if search.strip() and
                                                _find(files[n], search) is not None]
        if name and name not in files:
            targets = [n for n in files if n.endswith(name.split("/")[-1])]
        if len(targets) != 1:
            failed.append("This SEARCH text is not in %s:\n%s"
                          % (name or "either file", search.strip("\n")[:600]))
            continue
        target = targets[0]
        span = _find(files[target], search)
        if span is None:
            failed.append("This SEARCH text is not in %s exactly once:\n%s"
                          % (target, search.strip("\n")[:600]))
            continue
        a, b = span
        files[target] = files[target][:a] + replace.rstrip("\n") + files[target][b:]
    return files, failed


def _find(text, search):
    """(start, end) of the one place search is in text, else None."""
    s = search.strip("\n")
    if s and text.count(s) == 1:
        a = text.index(s)
        return a, a + len(s)
    # Again, ignoring indentation and spaces at the ends of lines: a model
    # often re-indents what it copies.
    want = _loose(s)
    if not any(want):
        return None
    rows = text.split("\n")
    starts, found = [], []
    pos = 0
    for r in rows:
        starts.append(pos)
        pos += len(r) + 1
    for i in range(len(rows) - len(want) + 1):
        if [r.strip() for r in rows[i:i + len(want)]] == want:
            found.append(i)
    if len(found) != 1:
        return None
    i = found[0]
    end = starts[i + len(want) - 1] + len(rows[i + len(want) - 1])
    return starts[i], end
