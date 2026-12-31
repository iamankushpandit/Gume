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

from . import needs_of, weld
from .weld import heap_base

SMALL = "A small ESP32 board"
NO_ROOM = "not enough memory while Wi-Fi is set up"


def measure(wasm):
    """{"small", "any": does it fit the small boards with a network set up, the
    larger consoles; "percent": of what a small board has}. What a small board
    gives with no network set up is not said: nobody has tried a game on one."""
    base, most = heap_base(wasm), card.limits()
    got = wasm_budget.measure(wasm, base)
    any_ = len(wasm) <= most["file_bytes"] and base <= most["memory_bytes"]
    return {"small": any_ and (got["fits"] or weld.SMALL_BOARDS_PLAY_CARTRIDGES), "any": any_,
            "percent": got["percent"], "file": len(wasm), "memory": base}


def words(game, wasm):
    """Where the game plays, in a sentence for the page, and [(console, plays,
    what the console lacks)]. Said before the game is made, and never as a
    reproach: a game is not too big, a board has less room."""
    fit, who = measure(wasm), needs_of.who_plays(game)
    touch = who["kinds"][0]               # the ESP32 boards are touchscreen consoles, with less memory
    rows = []
    less = "less memory than this game needs"
    for name, kind, fits, short in [(SMALL, touch, fit["small"], NO_ROOM if fit["any"] else less)] + \
            [(k["name"], k, fit["any"], less) for k in who["kinds"]]:
        why = "no " + ", ".join(kind["lacks"]).lower() if kind["lacks"] else "" if fits else short
        rows.append((name, not why, why))
    if fit["small"]:
        said = "This game has room on every console."
    elif fit["any"]:
        said = "This game plays on the larger consoles. A small ESP32 board with Wi-Fi set up does not have enough memory for it."
    else:
        said = "This game has more in it than a console can hold. With less in it, it will play."
    return said, rows
