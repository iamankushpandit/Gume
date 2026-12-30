# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How much of a console's memory a game from a card takes, worked out from its
.wasm before a card is made.

A console does not start a game that would leave it too little memory
(src/wasm/WasmBudget.h). This is that file's fits(), with its numbers, read from
there and never typed here, for the smallest console: an ESP32 board without
extra memory. It rounds up, so what it allows does fit; the console itself goes
by what is really left, and may play a game this says is just too big. Whoever
ships a game for every console refuses such a game (tools/pack_card_games.py),
and the game maker says that a small board may not start it
(tools/game_maker/card.py).
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import wasm_depth      # noqa: E402

NAMES = ("FILE_MAX", "MEMORY_MAX", "NOT_USABLE", "START_FREE", "KEEP_FREE", "KEEP_LOADING", "CARD", "RUNTIME",
         "EACH_FUNCTION", "FUNCTIONS", "LEAST_FUNCTION", "MEMORY", "CODE_TENTHS", "CODE_PAGE")


def numbers():
    text = (ROOT / "src" / "wasm" / "WasmBudget.h").read_text(encoding="utf-8")
    out = {}
    for name in NAMES:
        m = re.search(r"constexpr uint32_t %s = (\d+)(?: \* (\d+))?;" % name, text)
        if not m:
            raise ValueError("src/wasm/WasmBudget.h does not say %s" % name)
        out[name] = int(m.group(1)) * int(m.group(2) or 1)
    out["SMALLEST_FREE"] = out["START_FREE"] - wasm_depth.GAME_DEPTH - wasm_depth.KEEP_BACK
    return out


N = numbers()


def memory_for(says):
    """WasmBudget::memoryFor(): what a game is given for the data it says it
    has (__heap_base), None or 0 when it does not say."""
    return min((says + 1023) // 1024 * 1024, N["MEMORY_MAX"]) if says else N["MEMORY_MAX"]


def parts(data):
    """WasmBudget::read(): the file, how many functions, the code."""
    game, code, at = wasm_depth.Game(data), 0, 8
    while at < len(data):
        r = wasm_depth._Reader(data, at + 1, len(data))
        size = r.leb()
        if data[at] == 10:
            code += size
        at = r.at + size
    return {"file": len(data), "functions": len(game.imports) + len(game.funcs), "code": code}


def playing(p, memory):
    """WasmBudget::playing(): what the game holds while it is open."""
    pages = (p["code"] * N["CODE_TENTHS"] // 10 + N["CODE_PAGE"] - 1) // N["CODE_PAGE"]
    return (N["RUNTIME"] + N["FUNCTIONS"] + p["functions"] * N["EACH_FUNCTION"] + memory + N["MEMORY"]
            + pages * N["CODE_PAGE"])


def at_least(p, memory):
    """WasmBudget::atLeast(), without the file: what the console refuses by."""
    return N["RUNTIME"] + p["functions"] * N["LEAST_FUNCTION"] + memory + p["code"]


def measure(data, says):
    """What the game takes on the smallest console, and how full that is.
    `says`: its __heap_base."""
    p = parts(data)
    memory = memory_for(says)
    needs = playing(p, memory)
    room = N["SMALLEST_FREE"] - N["KEEP_FREE"]
    loading_room = N["SMALLEST_FREE"] - N["KEEP_LOADING"]
    # Whichever of the two is nearer its end: open, or being loaded.
    share = max(needs / room, (needs + p["file"]) / loading_room)
    percent = -int(-share * 100 // 1)          # rounded up: 100.1% is not 100%
    most_file = loading_room - N["CARD"]       # read with the card open, before anything else is made
    return dict(p, memory=memory, needs=needs, room=room, percent=percent, most_file=most_file,
                fits=needs <= room and needs + p["file"] <= loading_room and p["file"] <= most_file)


def problem(data, says):
    """Why the smallest console would not start the game, and what to change,
    or None."""
    got = measure(data, says)
    if got["fits"]:
        return None
    if got["percent"] <= 100:
        return ("The game's file is %d bytes, and a small ESP32 board can read one of %d at the most. "
                "Make its code shorter, or its tables and pictures smaller." % (got["file"], got["most_file"]))
    return ("The game needs %d%% of the memory a small ESP32 board can give it: about %d KB for its code, "
            "%d KB for its data and %d KB beside them, and %d KB is all there is. "
            "Make it shorter, or its `static` arrays smaller."
            % (got["percent"], (got["code"] * N["CODE_TENTHS"] // 10 + 1023) // 1024, got["memory"] // 1024,
               (got["needs"] - got["code"] * N["CODE_TENTHS"] // 10 - got["memory"] + 1023) // 1024,
               got["room"] // 1024))
