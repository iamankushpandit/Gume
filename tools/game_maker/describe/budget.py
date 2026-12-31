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


def measure(wasm):
    """{"small": fits the smallest boards, "any": fits the larger consoles,
    "percent": of what the smallest boards have, "over": bytes too many}."""
    base, most = heap_base(wasm), card.limits()
    got = wasm_budget.measure(wasm, base)
    return {"small": got["fits"], "any": len(wasm) <= most["file_bytes"] and base <= most["memory_bytes"],
            "percent": got["percent"], "file": len(wasm), "memory": base,
            "over": max(0, got["needs"] - got["room"], got["needs"] + got["file"] - wasm_budget.N["SMALLEST_FREE"] +
                        wasm_budget.N["KEEP_LOADING"], got["file"] - got["most_file"])}


def words(game, wasm):
    """One sentence for the page, and [(console, plays, why not)]."""
    fit, who = measure(wasm), needs_of.who_plays(game)
    rows = []
    touch = who["kinds"][0]               # the ESP32 boards are touchscreen consoles, with less memory
    for name, kind, fits in [(SMALL, touch, fit["small"])] + [(k["name"], k, fit["any"]) for k in who["kinds"]]:
        why = "no " + ", ".join(kind["lacks"]).lower() if kind["lacks"] else "" if fits else "too big for its memory"
        rows.append((name, not why, why))
    if not fit["any"]:
        said = "This game is too big for every console. Take some of its content out."
    elif not fit["small"]:
        said = "This game is too big for the small boards. The larger consoles have the room."
    else:
        said = "This game fits every console's memory."
    return said, rows
