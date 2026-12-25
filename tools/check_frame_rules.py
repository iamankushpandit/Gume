#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Check the memory and frame-budget rules that CLAUDE.md states in prose.

Four rules, none of which the compiler can enforce:

  1. No raw owning allocation -- no `new`, `delete`, `malloc`, `free`, no
     heap_caps_ allocation, no call into wasm3 that allocates. The screens,
     the games and everything they call have none and must not gain one; the
     classic leak is impossible by construction only for as long as that
     stays true. The card-game runtime (src/wasm) is the one place that
     allocates, by design and with a comment at each site: its counts are
     the baseline below, and they may only fall. A placement new counts too,
     except the one in engine/ScreenArena.h.
  2. No Arduino `String` in anything that runs per frame. Every concatenation
     allocates, and the heap here cannot be compacted, so churn fragments it
     and something fails to allocate hours later.
  3. No `delay()` anywhere a render path can reach. The whole frame budget is
     20ms; battery sensing once slept 10ms per call and a top bar calls two
     battery getters.
  4. No call that reads the whole firmware image to answer. System Info asked
     `ESP.getSketchSize()` for the app's size, which hashes all 3.4 MB: 970ms
     on a board, on every telemetry tick (issue 64), and under the watchdog's
     stall line, so no log said so. `ESP.getSketchMD5()` reads it all as well,
     and `ESP.getFreeSketchSpace()` gives the size of a partition for updates
     over the air, which no image has. hal/SystemFacts.h has the app's size.
     This one is refused anywhere under src/, and no baseline allows it.

    python tools/check_frame_rules.py
    python tools/check_frame_rules.py --update-baseline

A ratchet, not a wall
---------------------
The tree already contains violations -- System Info builds its rows with
`String`, the Wi-Fi screen joins its lines from one, env:bringup's display
check in main.cpp waits with `delay()`. Failing on all of them would mean the
check is disabled on day one, and CLAUDE.md separately says not to
opportunistically refactor files you are not otherwise changing.

So this records a per-file baseline count and fails only when a count goes
**up**. Existing debt is visible and frozen; new debt is refused. When you
genuinely reduce a count, re-run with --update-baseline to lower the ratchet so
it can never climb back.
"""

import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASELINE = os.path.join(ROOT, "tools", "frame_rules_baseline.json")

# Everything under src/ is read, at any depth, so a new folder is checked from
# the commit that adds it. This was a list of folders, and src/wasm -- the
# card-game runtime, the one place with allocations the baseline allows on
# purpose (see below) -- was missing from it when it arrived, so the rule's
# "not one malloc" went unchecked exactly where it stopped being true; then
# src/hal/modules/ and src/catalog/ were missing in their turn.
#
# What is not read: the bench probes. Each is built alone by its own
# diagnostic environment and has no screen, no loop to hold up and no hours to
# run, and waiting is most of what one does. A new probe is named here.
SCAN_ROOT = "src"
PROBES = {"src/audiodiag.cpp", "src/battery_diag.cpp", "src/diag4.cpp",
          "src/s3_diag.cpp", "src/wifi_diag.cpp"}

# The heap rule counts C++ and C allocation, the ESP-IDF's heap_caps_ family
# (heap_caps_malloc was missed by the plain pattern, the word boundary falling
# inside the name), and wasm3's own entry points that allocate or free: its
# allocator (m3_Malloc, m3_Free*) and the environment, runtime and module it
# builds (m3_New*, m3_ParseModule). And what takes heap without saying so:
# FreeRTOS making a task, lock, queue, timer or event group (the ...Static
# forms take none and are not counted), strdup, ps_malloc and pvPortMalloc.
#
# What src/wasm holds today, each with a comment at the site saying why --
# this is the ratchet's starting point, frozen in frame_rules_baseline.json:
#   WasmShelf.cpp      calloc: the shelf of card games, once, kept for life
#   WasmFilesEsp32.cpp calloc: the card watcher's list, once, kept for life;
#                      a mutex: the file lock, once, kept for life; a task:
#                      the card watcher, 6 KB of stack, made each time the
#                      launcher comes up and deleted once it has gone
#   WasmStackEsp32.cpp heap_caps_malloc/free: the game's native stack,
#                      taken when a game opens and given back when it closes
#   WasmApp.cpp        wasm3: the file, the environment, the runtime and the
#                      module of the game that is open, freed when it closes
# The two callocs are static RAM by another name (the link overflows if they
# are static); the watcher's task is told to Watchdog::heldOutsideScreens();
# the rest is one game's working memory, made when it opens and all given back
# when it closes, which leaveActiveGame()'s heap check sees. src/hal's entries
# are its tasks and the sound's lock, each made once at boot and kept.
RULES = [
    # (label, compiled pattern)
    ("heap",   re.compile(r"\b(?:new\s+[A-Za-z_]|new\s*\(|delete\s|malloc\s*\(|calloc\s*\(|realloc\s*\(|free\s*\("
                          r"|heap_caps_(?:malloc|calloc|realloc|free)\w*\s*\("
                          r"|m3_(?:Malloc|Realloc|Free\w*|New\w*|ParseModule)\s*\("
                          r"|x(?:Task|Semaphore|Queue|Timer|EventGroup|StreamBuffer|MessageBuffer)Create"
                          r"(?!\w*Static)\w*\s*\("
                          r"|(?:strdup|strndup|ps_malloc|ps_calloc|ps_realloc|pvPortMalloc)\s*\()")),
    ("String", re.compile(r"\bString\b")),
    ("delay",  re.compile(r"(?<![A-Za-z_])delay\s*\(")),
]

# Rule 4: these, and the ESP-IDF's call under the first of them.
WHOLE_IMAGE = re.compile(r"\b(?:getSketchSize|getSketchMD5|getFreeSketchSpace|esp_image_verify)\s*\(")

# The one placement new the firmware has: engine/ScreenArena.h builds the open
# system screen in a fixed block of static RAM and destroys it when the screen
# is left. It is not an allocation -- the bytes belong to the arena for the
# life of the device, so there is no heap and nothing to fragment -- but the
# rule above catches a placement new everywhere else, so that a second one has
# to be argued for here rather than slipping in.
PLACEMENT_NEW = re.compile(r"::new\s*\(\s*static_cast<void\*>")
PLACEMENT_NEW_ALLOWED = {"src/engine/ScreenArena.h"}

# Lines that are comments or strings-about-strings would otherwise inflate the
# count and make the ratchet meaningless.
COMMENT = re.compile(r"^\s*(?://|\*|/\*)")

# Text inside a string literal is data, not code. Without this the `new`
# arm of the heap rule fires on ordinary UI copy -- renderPinPad(host, "Enter
# new PIN") was reported as two raw allocations in SettingsApp.cpp, which is
# not just noise: a rule that cries wolf on a button label is a rule people
# start editing the baseline to silence. Blanking literals first also stops a
# "http://..." URL being mistaken for a trailing // comment.
STRING_LITERAL = re.compile(r'"(?:[^"\\]|\\.)*"')


def source_files():
    for directory, folders, names in os.walk(os.path.join(ROOT, SCAN_ROOT)):
        folders.sort()
        for name in sorted(names):
            path = os.path.join(directory, name)
            rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
            if name.endswith((".cpp", ".h")) and rel not in PROBES:
                yield rel, path


def code_of(line):
    """A line without its comment and with its string literals emptied."""
    if COMMENT.match(line):
        return ""
    return STRING_LITERAL.sub('""', line).split("//", 1)[0]


def whole_image_calls():
    """[(file, line number, line)] for rule 4, in every folder of src/."""
    found = []
    for folder, folders, names in os.walk(os.path.join(ROOT, "src")):
        folders.sort()
        for name in sorted(names):
            if not name.endswith((".cpp", ".h")):
                continue
            path = os.path.join(folder, name)
            with open(path, encoding="utf-8") as handle:
                found += [(os.path.relpath(path, ROOT).replace(os.sep, "/"), number, line.strip())
                          for number, line in enumerate(handle, 1)
                          if WHOLE_IMAGE.search(code_of(line))]
    return found


def count_violations(path, rel=""):
    """Return {rule: count} and a list of (rule, lineno, text) for reporting."""
    counts = {label: 0 for label, _ in RULES}
    hits = []
    with open(path, encoding="utf-8") as handle:
        for lineno, line in enumerate(handle, 1):
            code = code_of(line)
            if rel in PLACEMENT_NEW_ALLOWED and PLACEMENT_NEW.search(code):
                continue
            for label, pattern in RULES:
                if pattern.search(code):
                    counts[label] += 1
                    hits.append((label, lineno, line.rstrip()))
    return counts, hits


def scan():
    result = {}
    detail = {}
    for rel, path in source_files():
        counts, hits = count_violations(path, rel)
        total = sum(counts.values())
        if total:
            result[rel] = counts
            detail[rel] = hits
    return result, detail


def load_baseline():
    if not os.path.exists(BASELINE):
        return None
    with open(BASELINE, encoding="utf-8") as handle:
        return json.load(handle)


def write_baseline(current):
    payload = {
        "_comment": [
            "Per-file counts of the CLAUDE.md memory/frame-rule patterns.",
            "This is a RATCHET: check_frame_rules.py fails when a count rises.",
            "Existing entries are pre-existing debt, deliberately frozen rather",
            "than fixed, because CLAUDE.md says not to opportunistically",
            "refactor files you are not otherwise changing.",
            "Lower a number only by actually removing violations, then re-run",
            "python tools/check_frame_rules.py --update-baseline",
        ],
        "files": current,
    }
    with open(BASELINE, "w", encoding="utf-8", newline="\n") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True)
        handle.write("\n")


def main():
    update = "--update-baseline" in sys.argv
    current, detail = scan()

    if update:
        write_baseline(current)
        total = sum(sum(c.values()) for c in current.values())
        print("Baseline written: %d file(s), %d violation(s) frozen."
              % (len(current), total))
        return 0

    baseline = load_baseline()
    if baseline is None:
        print("No baseline yet. Create one with:\n"
              "    python tools/check_frame_rules.py --update-baseline")
        return 1
    allowed = baseline.get("files", {})

    problems = ["%s:%d reads the whole firmware image to answer (%s); hal/SystemFacts.h has "
                "the app's size" % found for found in whole_image_calls()]
    for rel, counts in sorted(current.items()):
        was = allowed.get(rel, {})
        for label, count in sorted(counts.items()):
            before = was.get(label, 0)
            if count > before:
                offenders = [h for h in detail[rel] if h[0] == label][-(count - before):]
                where = ", ".join("line %d" % h[1] for h in offenders)
                problems.append(
                    "%s: %d '%s' violation(s), baseline allows %d (%s)"
                    % (rel, count, label, before, where))

    if problems:
        print("New memory / frame-budget violations:\n")
        for problem in problems:
            print("  - %s" % problem)
        print("\n%d problem(s). See the memory rule and the responsiveness rule "
              "in CLAUDE.md.\n"
              "Build text with snprintf into a stack buffer, keep screens as\n"
              "fixed members, and never delay() where a render path reaches."
              % len(problems))
        return 1

    # Report debt that has been paid off, so the ratchet gets tightened.
    loosened = []
    for rel, was in sorted(allowed.items()):
        now = current.get(rel, {})
        for label, before in sorted(was.items()):
            if now.get(label, 0) < before:
                loosened.append("%s '%s': %d -> %d"
                                % (rel, label, before, now.get(label, 0)))
    if loosened:
        print("Frame rules: clean, and some debt was paid off:")
        for item in loosened:
            print("  - %s" % item)
        print("\nRe-run with --update-baseline to lower the ratchet.")
        return 0

    print("Frame rules: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
