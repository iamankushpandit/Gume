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
and pressed until one of its last pages is up: by touch lying down, upright and
on a large panel, and by a remote's keys. In the first of them the lock screen
covers it in the middle of a round, and it has to be there again after. That a
game can be won is test_engine.py's to show; here somebody presses at random,
or to the mark where something is traced. Pictures of all of it are left in
<work>.
"""

import json
import os
import random
import re
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent.parent.parent / "wasm" / "sandbox")]
import packs          # noqa: E402
import wake           # noqa: E402
from rig import RGB, Rig          # noqa: E402
from test_engine import Player    # noqa: E402

RUNS = (("lying", "320x240", "horizontal", False), ("upright", "320x240", "vertical", False),
        ("large", "960x600", "horizontal", False), ("keys", "320x240", "horizontal", True))
SECONDS = 480
CARD = 5             # games on one card; a console lists no more than eight (WasmFiles::MAX_FOUND)


def shades(colour):
    """What the PC build's picture has for a colour of the panel: blue, green, red."""
    return (colour & 31) * 255 // 31, (colour >> 5 & 63) * 255 // 63, (colour >> 11) * 255 // 31


def near(pixel, want):
    return all(abs(a - b) < 9 for a, b in zip(pixel, want))


class Screen:
    """Braino's window with one game in it."""

    def __init__(self, console, d, keys):
        self.console, self.d, self.keys = console, d, keys
        self.accent = shades(RGB[d["look"]["accent"]])
        self.lost_stops = None
        self.look()
        self.top = next((y for y in range(self.h // 4) if self.across(y)), 0)
        self.pages = {i: self.drawn(i) for i, p in enumerate(d["pages"]) if p["kind"] != "play"}

    def look(self):
        """The screen in the pixels it is laid out in, which a press is in too:
        a large panel has two or more of its own to each."""
        w, h, rows = self.console.shot(self.d["id"] + "-now")
        k = max(1, min(max(w, h) // 320, min(w, h) // 240))
        self.w, self.h, self.rows = w // k, h // k, [row[::k] for row in rows[::k]]

    def keep(self, what):
        os.replace(os.path.join(self.console.work, self.d["id"] + "-now.bmp"),
                   os.path.join(self.console.work, "%s-%s.bmp" % (self.d["id"], what)))
        self.look()

    def across(self, y):
        return all(near(self.rows[y][x], self.accent) for x in range(0, self.w, 5))

    def drawn(self, i):
        """A page as the engine draws it here, at every ninth place."""
        r = Rig(self.d, self.w, self.h - self.top, preview=(i, 0))
        r.frames(3)
        p = r.pixels()
        return {(x, y): shades(p[y * self.w + x]) for y in range(0, r.h, 9) for x in range(0, r.w, 9)}

    def page(self):
        """The kind of page that is up, or None: the one whose picture this is
        most like. Its words are not looked at."""
        if not self.across(self.top + 1):
            return None
        off = {i: sum(not near(self.rows[y + self.top][x], c) for (x, y), c in p.items())
               for i, p in self.pages.items()}
        return self.d["pages"][min(off, key=off.get)]["kind"]

    def stops(self):
        """The middle of everything the game has to press."""
        self.console.send("@stops")
        said = self.console.wait("[host] @stops", 15) or ""
        boxes = [[int(v) for v in b] for b in re.findall(r"(-?\d+),(-?\d+),(-?\d+),(-?\d+),s", said)]
        return [((x0 + x1) // 2, (y0 + y1) // 2) for x0, y0, x1, y1 in boxes if y0 >= self.top]

    def press(self, at, ms=90):
        self.console.send("@tap %d %d %d" % (*at, ms))
        self.console.wait("[host] @tap", 15)
        time.sleep(ms / 1000 + 0.05)
        self.look()

    def key(self, name):
        self.console.send("@key " + name)
        self.console.wait("[host] @key", 15)
        time.sleep(0.12)

    def on_the_game(self):
        """Is the ring on something of the game's? Every one of those is to be
        reached by arrows from every other."""
        said = next((line for line in reversed(self.console.seen) if line.startswith("[walk] ")), None)
        if not said:
            return False
        walk = json.loads(said[7:])
        boxes = walk["boxes"]
        ours = {i for i, b in enumerate(boxes) if not b["h"]}
        for start in ours:
            found, ahead = {start}, [start]
            while ahead:
                new = {i for i in boxes[ahead.pop()]["to"] if i >= 0} - found
                found |= new
                ahead += new
            if ours - found:
                self.lost_stops = sorted(ours - found)
        return walk["sel"] in ours

    def press_any(self, luck, last=False):
        """One of the buttons there are; with keys, the one an arrow leads to."""
        if self.keys:
            for _ in range(1 if last else luck.randint(1, 4)):
                self.key("down" if last else luck.choice(("left", "right", "up", "down")))
            for _ in range(5):
                if self.on_the_game():
                    break
                self.key("down")
            if not last:
                self.look()
                if self.page():
                    return
            self.key("a")
            self.look()
            return
        stops = self.stops()
        self.look()
        if not last and self.page():
            return                    # it came up meanwhile, and is to be seen before it is pressed
        self.press(stops[-1] if last else luck.choice(stops)) if stops else self.look()

    def mark(self):
        """The middle of what the accent has on the paper: the dot to go to."""
        w, h = self.w, self.h - self.top - 22
        lying = self.w > self.h - self.top
        x1, y1 = (w * 5 // 8 - 14, h - 12) if lying else (w - 12, h * 5 // 8 - 14)
        ys = range(self.top + 22 + 12, self.top + 22 + y1)
        at = [(x, y) for y in ys for x in range(12, x1) if near(self.rows[y][x], self.accent)]
        if not at:
            return None
        return ((min(x for x, _ in at) + max(x for x, _ in at)) // 2,
                (min(y for _, y in at) + max(y for _, y in at)) // 2)


def way_out(d, screen):
    """The squares from the player to the goal, to be pressed one after another."""
    v = d["board"]
    rows, cols = len(v["rows"]), len(v["rows"][0])
    is_at = {v["legend"].get(c, {}).get("is"): (x, y) for y, row in enumerate(v["rows"]) for x, c in enumerate(row)}
    way = Player.way(is_at["player"], [is_at["goal"]], rows, cols, v["rows"])
    room = screen.h - screen.top - 22
    size = min(screen.w // cols, room // rows)
    left, top = (screen.w - size * cols) // 2, screen.top + 22 + (room - size * rows) // 2
    return [(left + x * size + size // 2, top + y * size + size // 2) for x, y in way]


def covered(console, screen):
    """The lock screen comes and goes: is it the same picture after?"""
    def still():
        a = console.shot(screen.d["id"] + "-a")[2]
        return a[screen.h // 3:]
    before = still()
    console.send("@key lock")
    console.wait("[display] sleep", 15)
    console.wake()
    console.unlock()
    time.sleep(0.5)
    after = still()
    cells = [(x, y) for y in range(0, len(before), 7) for x in range(0, screen.w, 7)]
    ground = shades(RGB[screen.d["look"]["ground"]])
    lost = sum(not near(before[y][x], ground) and near(after[y][x], (0, 0, 0)) and not near(before[y][x], (0, 0, 0))
               for x, y in cells)
    screen.look()
    return lost


def play(console, d, keys, cover):
    screen, luck = Screen(console, d, keys), random.Random(7)
    if screen.page() != "start":
        return "NOT RIGHT: no start page, but " + str(screen.page())
    screen.keep("0-start")
    screen.press_any(luck, True)
    for _ in range(20):
        if not screen.page():
            break
        time.sleep(0.1)
        screen.look()
    else:
        return "NOT RIGHT: Start was pressed and its page is still there"
    screen.pages = {i: p for i, p in screen.pages.items() if d["pages"][i]["kind"] != "start"}   # it may share a picture
    began, seen, rounds, said = time.time(), [], 0, ""
    parts = [d["parts"]["main"]] + d["parts"]["also"]
    while time.time() - began < SECONDS:
        kind = screen.page()
        if kind:
            seen.append(kind)
            screen.keep("%d-%s" % (min(len(seen) + 1, 8), kind))
            if screen.lost_stops:
                return "NOT RIGHT: the arrows do not reach the stops %s" % screen.lost_stops
            if kind in ("end", "lost"):
                return "to its page %r in %.0f s, %d pages before it%s" % (kind, time.time() - began, len(seen) - 1, said)
            screen.press_any(luck, True)
            continue
        rounds += 1
        if rounds in (1, 9):
            screen.keep("1-play%d" % rounds)
        if rounds == 3 and cover:
            lost = covered(console, screen)
            said = ", there again after the lock"
            if lost > 8:
                return "NOT RIGHT: %d places are black after the lock" % lost
        part = parts[seen.count("between") % len(parts)]
        mark = screen.mark() if part == "trace" else None
        if part == "move" and d["move"]["steer"] == "follow finger":
            screen.press((luck.randrange(20, screen.w - 20), luck.randrange(screen.top + 60, screen.h - 10)), 200)
        elif part == "board" and not keys:
            way = way_out(d, screen)
            screen.press(way[(rounds - 1) % len(way)])
        elif part == "trace":
            screen.press(mark, 60) if mark else screen.look()
        else:
            screen.press_any(luck)
    if keys and "board" in parts:
        return "played by keys at random for %d s, which finds no way out" % SECONDS
    return "NOT RIGHT: it did not end in %d s" % SECONDS


def by_keys(d):
    """Tracing and following a finger are for a finger."""
    parts = [d["parts"]["main"]] + d["parts"]["also"]
    return "trace" not in parts and not ("move" in parts and d["move"]["steer"] == "follow finger")


def one_card(program, images, folder, run, games):
    """What went wrong with these games, on one card in one console."""
    name, size, layout, keys = run
    os.makedirs(folder, exist_ok=True)
    wasm = {d["id"]: (d["title"], packs.game_wasm(d, images)) for d in games}
    console = wake.Console(program, folder, wasm, {"BRAINO_PANEL": size, "BRAINO_SEED": "7", "BRAINO_WALK_LOG": "1"})
    console.send("set layout " + layout)
    console.reply()
    bad = []
    for d in games:
        if not console.open(d["id"]):
            continue
        time.sleep(0.6)
        says = play(console, d, keys, name == "lying")
        print("%-8s %-15s %s" % (name, d["id"], says), flush=True)
        if says.startswith("NOT"):
            bad.append("%s, %s: %s" % (d["id"], name, says))
        console.send("wasm stop")
        console.reply()
    return bad + console.close()


def main():
    program, images, work, *paths = sys.argv[1:]
    paths = paths or sorted(str(p) for p in (HERE / "fixtures").glob("*.json"))
    games = [json.loads(Path(p).read_text(encoding="utf-8")) for p in paths]
    asked, bad = os.environ.get("RUNS", "").split(), []
    for run in RUNS:
        if asked and run[0] not in asked:
            continue
        some = [d for d in games if not run[3] or by_keys(d)]
        for i in range(0, len(some), CARD):
            folder = os.path.join(os.path.abspath(work), "%s-%d" % (run[0], i // CARD + 1))
            bad += one_card(program, images, folder, run, some[i:i + CARD])
    for line in bad:
        print("NOT RIGHT: " + line)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
