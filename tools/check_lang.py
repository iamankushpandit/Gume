#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check the translations against the source, and against the panel.

Five things, each of which compiles cleanly when it is wrong:

  1. Every string the source translates has an entry in every lang/*.po, and
     no entry is left over from a string that is gone. An entry with no
     translation draws its English; one deliberately the same as the English
     says so by repeating it.
  2. A translation has exactly the placeholders of its English, in order. It
     is handed to snprintf: a %s where a %u was reads a number as an address.
  3. The generated tables were made from these files: tools/gen_lang.py stamps
     what it read, and this compares the stamp.
  4. A translation fits where it is drawn, where the source says how wide that
     is (tools/lang_fit.py) -- measured in the characters and at the widths of
     a 320x240 board. Only a string whose English fits is held to it.
  5. A screen that draws its words through Lang::tr() keeps doing so. Words
     handed straight to a drawing call in a converted file are counted, and
     the count may only fall: the same ratchet as check_frame_rules.py.

    python tools/check_lang.py
    python tools/check_lang.py --update-baseline    # after converting more

What it cannot tell is whether a translation is any good. Entries still marked
"fuzzy" are machine drafts nobody who speaks the language has read, and the
last line counts them. For a text drawn somewhere no table knows, run the PC
build with BRAINO_FIT_LOG=1 BRAINO_TEXT=board (host/CLAUDE.md).
"""

import json
import os
import re
import sys

import app_registry_parser as registry
import lang_catalog as catalog
import lang_fit as fit

BASELINE = os.path.join(catalog.ROOT, "tools", "lang_baseline.json")
GENERATED = ("src/ui/LangStrings.cpp", "src/ui/LangGlyphs.cpp", "host/src/HostLangGlyphs.h")

# Two columns of eleven, 13 pixels a stop, in the 144 a 320x240 panel gives the
# rail: LetterRail.h's MIN_PITCH, below which the d-pad's selector misses one.
RAIL_STOPS = 22

DRAWS = re.compile(
    r"\b(drawString|drawCentreString|drawRightString|drawButton|drawLabel|drawTab|drawChip"
    r"|drawWrappedText|drawPagerButton|drawSentence|drawLines|fitted|shortened|wrapLines"
    r"|markNotification|addRow|setNotice|ask)\s*\(")
TRANSLATES = re.compile(r"(?<![\w:])(?:Lang::)?(?:trc|tr)\s*\(|\bLang::key\s*\(")


def words(literal):
    """Whether a literal is something to read, and not a key, a number format
    or a single letter."""
    bare = catalog.PLACEHOLDER.sub("", catalog.unescape(literal))
    return re.search(r"[A-Za-z]{2,}", bare) is not None


# The screens that are not games, and whatever else draws them, are held to
# the count whether or not they translate anything yet; a game from the day it
# first does.
SCREENS = re.compile(r"src/(engine|ui|hal)/|src/games/(About|Nearby|Profile|Scores|Settings"
                     r"|SystemInfo|Wifi)")
NOT_SHIPPED = re.compile(r"src/(main|\w+_?diag\d*)\.cpp$")


def untranslated():
    """{file: literals handed straight to a drawing call}."""
    counts = {}
    for rel, path in catalog.source_files():
        if not rel.startswith("src/") or NOT_SHIPPED.match(rel):
            continue
        with open(path, encoding="utf-8") as handle:
            text = catalog.without_comments(handle.read())
        if not SCREENS.match(rel) and not TRANSLATES.search(text):
            continue
        done, left = [], set()
        for m in TRANSLATES.finditer(text):
            done.append((m.end(), catalog.balanced(text, m.end())))
        for m in DRAWS.finditer(text):
            end = catalog.balanced(text, m.end())
            first = m.group(1) == "addRow"      # RowList translates its label itself
            for lit in re.finditer(catalog.LITERAL, text[m.end():end]):
                at = m.end() + lit.start()
                if first and lit.start() < len(catalog.first_argument(text[m.end():end])):
                    continue
                if words(lit.group(0)) and not any(a <= at < b for a, b in done):
                    left.add(at)
        counts[rel] = sorted((text.count("\n", 0, at) + 1) for at in left)
    return counts


def check_files(problems):
    """1 and 2: the .po files against the source and the English."""
    keys = catalog.wanted()
    drafts = {}
    for code, name in catalog.LANGUAGES:
        _, entries = catalog.read_po(code)
        have = {e.key: e for e in entries}
        for key in keys:
            entry = have.get(key)
            if entry is None:
                problems.append("lang/%s.po has no entry for %r -- run tools/gen_lang.py --sync"
                                % (code, key[1]))
            elif not entry.text:
                problems.append("lang/%s.po: %r is not translated (repeat the English if it is "
                                "the same in %s)" % (code, key[1], name))
            elif catalog.placeholders(entry.text) != catalog.placeholders(key[1]):
                problems.append("lang/%s.po: %r has the placeholders %s, and its English has %s"
                                % (code, entry.text, catalog.placeholders(entry.text),
                                   catalog.placeholders(key[1])))
        for key in have:
            if key not in keys:
                problems.append("lang/%s.po: nothing draws %r any more -- run "
                                "tools/gen_lang.py --sync" % (code, key[1]))
        drafts[name] = sum(e.draft for e in entries)
    return keys, drafts


def check_stamps(problems):
    digest = catalog.digest()
    for rel in GENERATED:
        with open(os.path.join(catalog.ROOT, rel), encoding="utf-8") as handle:
            stamp = re.search(r"Inputs: (\w+)", handle.read(4000))
        if stamp is None or stamp.group(1) != digest:
            problems.append("%s was not made from these strings -- run python3 tools/gen_lang.py "
                            "(in Linux or WSL)" % rel)
            return False
    return True


def check_widths(keys, problems):
    tables = fit.Tables()
    for code, _ in catalog.LANGUAGES:
        _, entries = catalog.read_po(code)
        said = {e.key: e.text for e in entries}
        for key, limit, width, english in fit.misfits(tables, code, keys):
            problems.append("lang/%s.po: %r is %d pixels, and %s has %d%s (the English is %d)"
                            % (code, said[key], width, limit.where, limit.room,
                               " on each of %d lines" % limit.lines if limit.lines > 1 else "",
                               english))
        for where, width, room, words in fit.overruns(tables, code):
            problems.append("lang/%s.po: %r comes to %d pixels, and %s has %d"
                            % (code, words, width, where, room))
        stops = {tables.text(code, ("sort", t.title))[3] for t in registry.playable_apps()}
        if len(stops) + 1 > RAIL_STOPS:
            problems.append("%s titles are filed under %d letters, and the launcher's rail has "
                            "room for %d and the system apps" % (code, len(stops), RAIL_STOPS - 1))


def check_ratchet(problems, update):
    now = untranslated()
    if update:
        with open(BASELINE, "w", encoding="utf-8", newline="\n") as handle:
            json.dump({rel: len(lines) for rel, lines in sorted(now.items()) if lines}, handle,
                      indent=2)
            handle.write("\n")
        print("check_lang: baseline written")
    with open(BASELINE, encoding="utf-8") as handle:
        allowed = json.load(handle)
    for rel, lines in now.items():
        if len(lines) > allowed.get(rel, 0):
            problems.append("%s draws %d literal(s) without Lang::tr(), and %d are allowed: "
                            "lines %s" % (rel, len(lines), allowed.get(rel, 0),
                                          ", ".join(map(str, lines))))
    return len(now), sum(map(len, now.values()))


def main():
    problems = []
    keys, drafts = check_files(problems)
    if check_stamps(problems):
        check_widths(keys, problems)
    files, left = check_ratchet(problems, "--update-baseline" in sys.argv)
    if problems:
        print("check_lang: %d problem(s)" % len(problems))
        for p in problems:
            print("  " + p)
        return 1
    print("check_lang: %d strings in %d languages, all there, all fitting; %d source files "
          "are held to Lang::tr(), with %d literals still drawn as they are"
          % (len(keys), len(catalog.LANGUAGES), files, left))
    print("  machine drafts nobody has read yet: "
          + ", ".join("%s %d" % d for d in drafts.items()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
