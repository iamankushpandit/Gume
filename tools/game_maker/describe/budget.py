# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Whether a game fits each console's memory, in numbers and in words.

The numbers are the firmware's, through tools/wasm_budget.py and card.py: what
the smallest boards can give, and the most any console gives. Nothing is
guessed here. Measured on the game as it is welded, not on an estimate.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE.parent.parent)]
import card            # noqa: E402
import wasm_budget     # noqa: E402

from . import needs_of
from .weld import heap_base

SMALL = "A small ESP32 board"
QUIET = "A small ESP32 board with no Wi-Fi network set up"
# What such a board has free with no network set up: 97 KB on a 2.8-inch one
# (src/wasm/WasmBudget.h), less the 2 KB this version's own data grew by and
# the 7 KB no game can use. Measured on one board with an older version.
QUIET_FREE = 97 * 1024 - 2 * 1024 - wasm_budget.N["NOT_USABLE"]


def measure(wasm):
    """{"small", "quiet", "any": does it fit the small boards, those with no
    network set up, the larger consoles; "percent": of what a small board has}."""
    base, most, n = heap_base(wasm), card.limits(), wasm_budget.N
    got = wasm_budget.measure(wasm, base)
    free = QUIET_FREE - (n["START_FREE"] - n["SMALLEST_FREE"])
    any_ = len(wasm) <= most["file_bytes"] and base <= most["memory_bytes"]
    return {"small": got["fits"], "any": any_, "quiet": any_ and got["needs"] <= free - n["KEEP_FREE"] and
            got["needs"] + got["file"] <= free - n["KEEP_LOADING"], "percent": got["percent"], "file": len(wasm), "memory": base}


def words(game, wasm):
    """Where the game plays, in a sentence for the page, and [(console, plays,
    what the console lacks)]. Said before the game is made, and never as a
    reproach: a game is not too big, a board has less room."""
    fit, who = measure(wasm), needs_of.who_plays(game)
    touch = who["kinds"][0]               # the ESP32 boards are touchscreen consoles, with less memory
    rows = []
    for name, kind, fits in [(SMALL, touch, fit["small"]), (QUIET, touch, fit["quiet"])] + \
            [(k["name"], k, fit["any"]) for k in who["kinds"]]:
        why = "no " + ", ".join(kind["lacks"]).lower() if kind["lacks"] else "" if fits else "less memory than this game needs"
        rows.append((name, not why, why))
    if fit["small"]:
        said = "This game has room on every console."
    elif fit["quiet"]:
        said = "This game plays on the larger consoles, and on a small ESP32 board that has no Wi-Fi network set up."
    elif fit["any"]:
        said = "This game plays on the larger consoles."
    else:
        said = "This game has more in it than a console can hold. With less in it, it will play."
    return said, rows
