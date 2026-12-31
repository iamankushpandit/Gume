# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The engine's example games, played on Braino itself: the PC build with games
from a card, its pictures looked at and its screen pressed, by nothing else.

    python3 tools/game_maker/engine/play.py <braino> <images> <work> [<description.json> ...]

<braino> is built with -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON, <images>
is what build.py made. Each game is put on a card, given to a player, opened,
pressed through to its last page, covered by the lock screen on the way and
drawn again. Pictures of all of it are left in <work>.
"""

import json
import os
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent.parent.parent / "wasm" / "sandbox")]
import packs          # noqa: E402
import players        # noqa: E402
import wake           # noqa: E402

PANELS = {"lying": "320x240", "upright": "240x320", "large": "960x600"}


class Panel:
    """What players.py plays on: here, Braino's window."""

    def __init__(self, console, name):
        self.console, self.name, self.n = console, name, 0
        self.look()

    def look(self):
        self.w, self.h, self.rows = self.console.shot(self.name + "-now")

    def keep(self, what):
        here = os.path.join(self.console.work, self.name + "-now.bmp")
        os.replace(here, os.path.join(self.console.work, "%s-%d-%s.bmp" % (self.name, self.n, what)))
        self.n += 1
        self.look()

    def find(self, colour, box=None):
        x0, y0, x1, y1 = box or (0, 0, self.w, self.h)
        want = bytes(((colour & 31) * 255 // 31, (colour >> 5 & 63) * 255 // 63, (colour >> 11) * 255 // 31))
        near = [(x, y) for y in range(max(0, y0), min(self.h, y1)) for x in range(max(0, x0), min(self.w, x1))
                if all(abs(a - b) < 8 for a, b in zip(self.rows[y][x], want))]
        if not near:
            return None
        xs = [x for x, _ in near]
        return min(xs), near[0][1], max(xs), near[-1][1], near[-1][0], near[-1][1]

    def stops(self):
        """The middle of everything the game has to press."""
        self.console.send("@stops")
        import re
        said = self.console.wait("[host] @stops", 15) or ""
        boxes = re.findall(r"(-?\d+),(-?\d+),(-?\d+),(-?\d+),s", said)
        return [tuple(int(v) for v in b) for b in boxes]

    def press(self, x, y, ms=90):
        self.console.send("@tap %d %d %d" % (x, y, ms))
        self.console.wait("[host] @tap", 15)
        time.sleep(ms / 1000 + 0.03)
        self.look()


def main():
    program, images, work, *paths = sys.argv[1:]
    paths = paths or sorted(str(p) for p in (HERE / "fixtures").glob("*.json"))
    games = [json.loads(Path(p).read_text(encoding="utf-8")) for p in paths]
    wasm = {d["id"]: (d["title"], packs.game_wasm(d, images)) for d in games}
    bad = []
    for shape, size in PANELS.items():
        folder = os.path.join(os.path.abspath(work), shape)
        os.makedirs(folder, exist_ok=True)
        console = wake.Console(program, folder, wasm, {"BRAINO_PANEL": size, "BRAINO_SEED": "7"})
        for d in games:
            if not console.open(d["id"]):
                continue
            time.sleep(0.6)
            began = time.time()
            panel = Panel(console, d["id"])
            says = players.play(d, panel)
            print("%-8s %-14s %5.1f s  %s" % (shape, d["id"], time.time() - began, says), flush=True)
            if not says.startswith("played"):
                bad.append("%s, %s: %s" % (d["id"], shape, says))
            console.send("wasm stop")
            console.reply()
        bad += console.close()
    for line in bad:
        print("NOT RIGHT: " + line)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
