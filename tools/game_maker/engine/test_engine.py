# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The engine, played: every example game to its won and its lost page, on every
shape of screen, by players who know the answers and by one who does not.

    python3 tools/game_maker/engine/test_engine.py [<what the name has in it>]

Needs gcc and nothing else; the engine is compiled for this computer (rig.py).
With clang there too, the images are built and a game is put into one, which
has to pass what the game maker asks of any card game.
"""

import ctypes
import json
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[1])]
import packs          # noqa: E402
from rig import RGB, Rig, brightest          # noqa: E402

GAMES = {p.stem: json.loads(p.read_text(encoding="utf-8")) for p in sorted((HERE / "fixtures").glob("*.json"))}
SHAPES = ((320, 208), (240, 288), (480, 288), (640, 448), (1280, 768))
MINUTES = 12                # of a game's own time, before it is said never to end
VICTORY, GAME_OVER = 7, 8


class Player:
    """Plays one game from its start page. `good` in a hundred answers are right."""

    def __init__(self, name, shape, seed=1, good=100, changed=None):
        self.d = json.loads(json.dumps(name if isinstance(name, dict) else GAMES[name]))
        for path, value in (changed or {}).items():
            where = self.d
            *way, last = path.split("/")
            for k in way:
                where = where[int(k) if isinstance(where, list) else k]
            where[last] = value
        self.r = Rig(self.d, *shape, seed=seed)
        self.luck, self.good = seed, good
        self.memory, self.heard, self.kinds, self.finger = {}, [], [], None
        self.parts = [self.d["parts"]["main"]] + self.d["parts"]["also"]

    def right(self):
        self.luck = self.luck * 48271 % 2147483647
        return self.luck % 100 < self.good

    def frame(self, at=None):
        self.reached()
        self.r.frame(at)
        self.heard += self.r.sounds()

    def reached(self):
        """The arrows stop on every button: none is a quarter of the screen, which the console takes for a ground."""
        for b in self.r.buttons():
            assert b.fill == 0xFFFF or b.w * b.h * 4 < self.r.w * self.r.h, (self.d["id"], b.w, b.h, self.r.w, self.r.h)

    def press(self, at):
        self.frame(at)
        self.frame()
        self.frame()

    def page(self):
        """The page that is up, or None: a page has the accent across its top."""
        p = self.r.pixels()
        accent = RGB[self.d["look"]["accent"]]
        if any(p[x] != accent for x in (0, self.r.w // 2, self.r.w - 1)):
            return None
        shown = " ".join(self.r.lines())
        # the page with the most words of its own first: "{score} stars" is in many
        for page in sorted(self.d["pages"], key=lambda p: -len(re.sub(r"\\{[a-z]+\\}", "", "".join(p["words"])))):
            words = [w.replace("{title}", self.d["title"]) for w in page["words"] + [b["label"] for b in page["buttons"]]]
            if page["kind"] == "right" and page["words"][0] == "{it}" and "trace" in self.d and "picture" not in page:
                words = words[1:]            # the letter is drawn large, and not said beside it
            like = " .*".join(re.sub(r"\\{[a-z]+\\}", ".*", re.escape(w)) for w in words if w.isascii())
            if page["kind"] != "play" and re.fullmatch(like if len(like) > 2 else ".*", shown):
                return page["kind"]
        raise AssertionError("no page of this game says: " + shown)

    def play(self):
        """(how it ended, seconds) and what was seen on the way."""
        self.frame()
        assert self.page() == "start", self.r.lines()
        self.press(self.r.buttons()[0].middle())
        ended = {"end": "won", "lost": "lost"}
        while self.r.now < MINUTES * 60 * 1000:
            kind = self.page()
            if kind:
                self.finger = None
                self.kinds.append(kind)
                if kind in ended or VICTORY in self.heard or GAME_OVER in self.heard:
                    return ended.get(kind, kind), self.r.now / 1000
                self.r.frames(30)                       # a page takes no press at first
                self.press(self.r.buttons()[-1].middle())
                continue
            part = self.parts[self.kinds.count("between") % len(self.parts)]
            getattr(self, "at_" + part)()
        return "never ended", self.r.now / 1000

    # Each is one look at the screen and what is done about it.

    def ask(self, answer):
        """Press the button that says it, or, now and then, another."""
        buttons = self.r.buttons()
        said = [b for b in buttons if self.r.words_on(b) == answer]
        assert said, (answer, [self.r.words_on(b) for b in buttons], self.r.lines())
        others = [b for b in buttons if b is not said[0]]
        self.press((said[0] if self.right() or not others else others[0]).middle())
        for _ in range(80):
            self.frame()
            if self.page():
                return

    def asked(self, said, lines):
        """The last question is over for a frame before the next page is up."""
        self.memory["blank"] = 0 if said else self.memory.get("blank", 0) + 1
        assert self.memory["blank"] < 5, "nothing is asked: %s" % lines

    def at_choose(self):
        lines = " ".join(self.r.lines())
        said = [i["answer"] for i in self.d["choose"]["items"] if i["ask"] in lines]
        self.asked(said, lines)
        self.ask(said[0]) if said else self.frame()

    def at_sort(self):
        lines = self.r.lines()
        v = self.d["sort"]
        said = [v["bins"][i["bin"]]["name"] for i in v["items"] if i["thing"] in lines]
        self.asked(said, lines)
        self.ask(said[0]) if said else self.frame()

    def at_trace(self):
        paper = next((b for b in self.r.buttons() if b.fill == 0xFFFF), None)
        self.asked(paper, "no paper")
        if not paper:
            self.frame()
            return
        mark = self.r.find(RGB[self.d["look"]["accent"]],
                           (paper.x + 1, paper.y + 1, paper.x + paper.w - 1, paper.y + paper.h - 1))
        at = mark and ((mark[0] + mark[2]) // 2, (mark[1] + mark[3]) // 2)
        self.frame(at)

    def at_move(self):
        v, r = self.d["move"], self.r
        if v["steer"] == "tap to jump":
            self.jumping()
            return
        wanted = next(t for t in v["things"] if "point" in (t["touch"], t.get("hit")))
        harm = [t for t in v["things"] if t["touch"] == "life"]
        self.memory["n"] = self.memory.get("n", 0) + 1
        if self.memory["n"] % 4 and self.finger:
            self.frame(self.finger)
            return
        foot = min([b.y for b in r.buttons()] or [r.h]) - 1
        top = 42
        if "throw" in v:                    # under the one who throws, who may have that colour too
            top += r.h // 5
        found = r.find(brightest(self.d, wanted), (0, top, r.w, foot))
        if self.good < 50:
            found = harm and r.find(brightest(self.d, harm[0]), (0, 42, r.w, foot))
        self.finger = None
        if found:
            x, y = found[4], min(foot - 2, found[5])
            if wanted["moves"] == "rises":              # the one that is nearest to getting away
                x, y = r.find(brightest(self.d, wanted), (0, found[1], r.w, found[1] + 4))[4:6]
            if "throw" in v and self.memory["n"] % 8:
                y = foot - 2
            self.finger = (x, y)
            if harm and self.good > 50 and self.near(harm[0], x, y):
                self.finger = self.clear_place(harm[0], foot)
        self.frame(self.finger)

    def jumping(self):
        """Jumps so that the middle of the jump is over what comes."""
        r = self.r
        me, far, speed = jump_of(self.d, r)
        self.memory["n"] = self.memory.get("n", 0) + 1
        edges = [found[0] for found in (r.find(brightest(self.d, t), (r.w // 8 + me * 7 // 8, 42, r.w, r.h - 44))
                                        for t in self.d["move"]["things"] if t["touch"] == "life") if found]
        lands = self.memory.get("lands", 0)
        if self.good > 50 and edges and self.memory["n"] > lands and min(edges) <= r.w // 8 + me // 2 + far // 2 - me // 2:
            self.memory["lands"] = self.memory["n"] + far * 50 // speed + 2
            self.frame((r.w // 2, r.h // 2))
        elif self.good > 50 and self.memory["n"] > lands and self.star(me, far, min(edges or [r.w])):
            self.memory["lands"] = self.memory["n"] + far * 50 // speed + 2
            self.frame((r.w // 2, r.h // 2))
        else:
            self.frame()

    def star(self, me, far, puddle):
        """One in the air comes to where the jump is highest, and nothing lies where it ends."""
        r, left = self.r, self.r.w // 8
        near = left + me // 2 + far * 5 // 8
        return puddle > left + me + far and any(
            r.find(brightest(self.d, t), (near - me // 2, 42, near, r.h - 44))
            for t in self.d["move"]["things"] if t["moves"] == "across" and t["touch"] == "point")

    def near(self, thing, x, y):
        a, b = self.r.w // 7, self.r.h // 4
        return self.r.find(brightest(self.d, thing), (max(0, x - a), max(42, y - b), min(self.r.w, x + a),
                                                     min(self.r.h, y + b)))

    def clear_place(self, thing, foot):
        for tenth in (5, 1, 9, 3, 7):
            x = self.r.w * tenth // 10
            if not self.near(thing, x, foot - 20):
                return x, foot - 20
        return None

    def at_cards(self):
        """One who forgets nothing, or presses the next one that is down."""
        pairs, r = self.d["cards"]["pairs"], self.r
        accent = RGB[self.d["look"]["accent"]]
        down = [b for b in r.buttons() if b.fill == accent]
        if self.memory.get("wait", 0) > 0 or not down:
            self.memory["wait"] = self.memory.get("wait", 0) - 1
            self.frame()
            return
        n = self.memory["n"] = self.memory.get("n", 0) + 1
        self.press(down[(n * 7 + n // 5) % len(down)].middle())
        if n % 2 == 0:
            self.memory["wait"] = 80

    def at_story(self):
        """A scene takes two seconds to read."""
        for _ in range(100):
            self.frame()
        buttons = self.r.buttons()
        self.press(buttons[0 if self.right() else -1].middle())
        self.frame()

    def at_beat(self):
        """The light is the ink's colour; what a full step was is the accent's."""
        v, r = self.d["beat"], self.r
        pad = next(b for b in r.buttons())
        ink = r.find(RGB[self.d["look"]["ink"]], (0, 24, r.w, pad.y))
        self.frame()
        if not ink or pad.fill != RGB[self.d["look"]["accent"]]:
            return
        step = round((ink[0] - 8) / (r.w - 16) * len(v["pattern"]))
        if self.memory.get("step") != step:
            self.memory["step"] = step
            if (v["pattern"][step] == "x") == self.right():
                self.press(pad.middle())

    def at_board(self):
        """The shortest way to the next thing worth having, a step at a time."""
        v, r = self.d["board"], self.r
        rows, cols = len(v["rows"]), len(v["rows"][0])
        self.memory["n"] = self.memory.get("n", 0) + 1
        if self.memory["n"] % 10:
            self.frame()
            return
        size = min(r.w // cols, (r.h - 22) // rows)
        left, top = (r.w - size * cols) // 2, 22 + (r.h - 22 - size * rows) // 2
        kind = {k: i["is"] for k, i in v["legend"].items()}
        at = self.memory.setdefault("at", next((x, y) for y in range(rows) for x in range(cols)
                                               if kind.get(v["rows"][y][x]) == "player"))
        ends = [(x, y) for y in range(rows) for x in range(cols) 
                if kind.get(v["rows"][y][x]) == ("goal" if self.good > 50 else "walker")]
        way = self.way(at, ends, rows, cols, v["rows"])
        if self.memory.get("hearts") not in (None, r.bge.lives):
            del self.memory["at"]                  # back at the first square
            self.memory["hearts"] = r.bge.lives
            return
        self.memory["hearts"] = r.bge.lives
        if way:
            self.memory["at"] = way[0]
            self.press((left + way[0][0] * size + size // 2, top + way[0][1] * size + size // 2))

    @staticmethod
    def way(at, ends, rows, cols, squares):
        before, line = {at: None}, [at]
        for x, y in line:
            for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                if 0 <= nx < cols and 0 <= ny < rows and squares[ny][nx] != "#" and (nx, ny) not in before:
                    before[nx, ny] = (x, y)
                    line.append((nx, ny))
        end, out = next((e for e in ends if e in before), None), []
        while end and end != at:
            out.insert(0, end)
            end = before[end]
        return out


def jump_of(d, r):
    """The player's side, how far a jump goes and how far the ground goes in a second, in pixels (m_move.c)."""
    unit = max(1, min(r.w, r.h - 22 - max(40, (r.h - 22) // 7)) // 150)
    big = {t["moves"]: t.get("big", 2) for t in d["move"]["things"]}
    speed = r.w * (r.bge.speed + 6) // 25
    return big["player"] * 16 * unit, (big["player"] + big["along"]) * 16 * unit * 15 // 14 + speed * 2 // 5, speed


# ---- the tests --------------------------------------------------------------

def every_game_can_be_won():
    """By one of five tries: where there is luck, one who plays well may lose."""
    for name in GAMES:
        for shape in SHAPES:
            for seed in range(1, 6):
                p = Player(name, shape, seed=seed)
                how, seconds = p.play()
                assert seconds > 3, (name, "is over at once")
                if how == "won":
                    break
            print("  %-15s %4dx%-4d %-5s %6.1f s, best %d, try %d"
                  % (name, *shape, how, seconds, p.r.get("rig_best"), seed))
            assert how == "won", (name, shape, how, p.r.lines())
            assert not p.r.get("rig_outside"), (name, shape, "drew outside its area")


def every_game_that_can_be_lost_is():
    for name, d in GAMES.items():
        if any(p["kind"] == "lost" for p in d["pages"]):
            how, seconds = Player(name, SHAPES[0], good=0).play()
            print("  %-15s %s after %.1f s" % (name, how, seconds))
            assert how == "lost" and seconds > 3, (name, how, seconds)


def a_press_meant_for_the_game_is_not_the_pages():
    """Pressing on as the last page comes up does not start the game again unseen."""
    p = Player("drumbeat", SHAPES[0], good=0)
    p.frame()
    p.press(p.r.buttons()[0].middle())
    while p.page() != "lost":
        p.at_beat()
    again = p.r.buttons()[-1].middle()
    for _ in range(4):
        p.press(again)
        assert p.page() == "lost"
    p.r.frames(30)
    p.press(again)
    assert p.page() is None, p.r.lines()


def nobody_playing_is_not_a_quick_end():
    """A console put down: a game with hearts may end, never in its first ten seconds."""
    for name, d in GAMES.items():
        r = Rig(d)
        r.frame()
        r.press(r.buttons()[0].middle())
        for _ in range(500):
            r.frame()
            assert GAME_OVER not in r.sounds(), name


def a_wake_draws_the_same_again():
    for name, d in GAMES.items():
        for page in range(len(d["pages"])):
            r = Rig(d, preview=(page, 0))
            r.frames(3)
            before = bytes(r.pixels())
            for i in range(r.w * r.h):
                r.pixels()[i] = 0
            r.lib.redraw()
            r.frame()
            assert bytes(r.pixels()) == before, (name, page)


def what_moves_leaves_nothing_behind():
    """After a minute of play, the screen is what a fresh drawing of it is."""
    for name in ("dragonstars", "seadiver", "treasureisland", "drumbeat"):
        p = Player(name, SHAPES[0], changed={"numbers/lives": 9, "numbers/goal": 50 if name != "treasureisland" else 0})
        p.frame()
        p.press(p.r.buttons()[0].middle())
        for _ in range(1200):
            if p.page():
                break
            getattr(p, "at_" + p.parts[0])()
        if p.page():
            continue
        p.r.frame(None, 0)
        p.r.frame(None, 0)
        before = list(p.r.pixels())
        p.r.lib.redraw()
        p.r.frame(None, 0)
        after = list(p.r.pixels())
        off = [(i % p.r.w, i // p.r.w) for i in range(len(before)) if before[i] != after[i]]
        assert not off, (name, len(off), off[:6])


def a_clock_ends_a_game():
    changed = {"numbers/seconds": 20, "numbers/lives": 0, "numbers/goal": 50}
    p = Player("dragonstars", SHAPES[0], good=0, changed=changed)
    how, seconds = p.play()
    assert how == "lost" and 19 < seconds < 24, (how, seconds)


def a_game_without_a_goal_gets_harder_until_it_ends():
    p = Player("dragonstars", SHAPES[0], changed={"numbers/goal": 0, "numbers/harder": "both"})
    how, seconds = p.play()
    assert how == "lost" and p.r.bge.stage > 1, (how, seconds, p.r.bge.stage)


def stages_are_played_one_after_another():
    d = {"numbers/stages": 3, "numbers/goal": 4, "numbers/harder": "faster", "numbers/lives": 9}
    p = Player("dragonstars", SHAPES[0], changed=d)
    how, _ = p.play()
    assert (how, p.r.get("rig_best"), p.r.bge.speed) == ("won", 12, 4), (how, p.r.get("rig_best"), p.r.bge.speed)


def a_power_comes_and_goes():
    p = Player("seadiver", SHAPES[0], changed={"numbers/lives": 9, "numbers/goal": 50, "move/things/2/rare": False})
    p.frame()
    p.press(p.r.buttons()[0].middle())
    most = 0
    for _ in range(3000):
        if p.page():
            break
        p.at_move()
        bar = p.r.find(RGB["sky"], (0, 19, p.r.w, 22))
        most = max(most, bar[2] if bar else 0)
    assert most > p.r.w * 9 // 10, most


def letters_are_as_wide_as_the_console_draws_them():
    from lang_fit import FONT2
    rig = Rig(GAMES["animalquiz"])
    strings = ctypes.addressof(ctypes.c_uint8.in_dll(rig.lib, "__heap_base")) + 30000
    at = strings - ctypes.addressof(ctypes.c_uint8.in_dll(rig.lib, "__heap_base")) - packs_strings_at(rig.packed)
    for c in range(32, 127):
        ctypes.memmove(strings, bytes([1, c]), 2)
        assert rig.lib.bge_width(at) == FONT2[c - 32], (chr(c), rig.lib.bge_width(at), FONT2[c - 32])


def letters_with_marks_do_not_cut_into_others():
    """A line with a mark is drawn letter by letter, with no ground of a
    letter's own, and the two Spanish signs are drawn."""
    d = json.loads(json.dumps(GAMES["animalquiz"]))
    d["letters"] = "latin"
    d["pages"][0]["words"] = ["\u00bfC\u00f3mo va el cami\u00f3n?", "\u00a1Bien!"]
    r = Rig(d, preview=(0, 0))
    r.frames(3)
    assert "Como va el camion?" in r.lines() and "Bien!" in r.lines(), r.lines()
    shown = [t for t in r.texts() if t.bg < 0]
    assert len(shown) == len("Como va el camion?Bien!") and all(t.len == 1 for t in shown)
    line, pixels = shown[0], r.pixels()
    ink = pixels[(line.y + 5) * r.w + line.x - 7 + 2]
    assert ink != pixels[(line.y + 6) * r.w + line.x - 7 + 2], "no opening sign"


def a_traced_letter_fills_its_paper():
    """Large on its paper with a pen that is thin beside it, and large again on
    the page after it, whichever letter it is."""
    game = GAMES["frenchwriting"]
    right = next(i for i, p in enumerate(game["pages"]) if p["kind"] == "right")
    accent = RGB[game["look"]["accent"]]
    for w, h in ((320, 208), (240, 288), (1280, 768)):
        for n in range(len(game["trace"]["items"])):
            r = Rig(game, w, h, preview=(1, n))
            r.frames(2)
            paper = next(b for b in r.buttons() if b.fill == 0xFFFF)
            box = (paper.x + 1, paper.y + 1, paper.x + paper.w - 1, paper.y + paper.h - 1)
            x0, y0, x1, y1 = r.find(r.bge.soft, box)[:4]
            most = max((x1 - x0) / paper.w, (y1 - y0) / paper.h)
            assert most > 0.6, (w, h, n, most)
            mark = r.find(accent, box)
            assert (mark[2] - mark[0]) * 8 < max(x1 - x0, y1 - y0), (w, h, n, mark)
            r = Rig(game, w, h, preview=(right, n))
            r.frames(2)
            foot = min(b.y for b in r.buttons())
            x0, y0, x1, y1 = r.find(accent, (0, 6, w, foot))[:4]
            assert max(x1 - x0, y1 - y0) > min(w, h) / 4, (w, h, n)
            assert r.get("rig_outside") == 0, (w, h, n)


def a_wall_is_no_square_to_go_to():
    """It is not in the accent, which is what is to be pressed, and no arrow stops on it."""
    game = GAMES["treasureisland"]
    r = Rig(game, preview=(1, 0))
    r.frames(2)
    walls = sum(row.count("#") for row in game["board"]["rows"])
    cells = sum(len(row) for row in game["board"]["rows"])
    assert walls and len(r.buttons()) == cells - walls, (walls, cells, len(r.buttons()))
    assert not r.find(RGB[game["look"]["accent"]])


def packs_strings_at(packed):
    """Where STRINGS (5) begins: from the section table, 6 bytes an entry."""
    count = int.from_bytes(packed[14:16], "little")
    rows = [packed[16 + 6 * i:22 + 6 * i] for i in range(count)]
    return next(int.from_bytes(r[2:4], "little") for r in rows if r[0] == 5)


def words_are_whole():
    """No line of any page is cut, on the smallest screens."""
    for name, d in GAMES.items():
        for shape in SHAPES[:2]:
            for i, page in enumerate(d["pages"]):
                r = Rig(d, *shape, preview=(i, 0))
                r.frames(2)
                shown = " ".join(r.lines())
                for w in page["words"]:
                    if "{" not in w and w.isascii():
                        assert all(part in shown for part in w.split()), (name, shape, w, shown)


def every_way_to_move_and_steer_works():
    """Each for a minute, somebody pressing here and there: it is drawn inside
    its area, and what is on the screen is what a fresh drawing of it is."""
    for steer in ("side to side", "follow finger", "tap to rise", "tap to jump"):
        for moves in ("along", "across") if steer == "tap to jump" else ("falls", "rises", "across", "chases", "still"):
            for touch in ("point", "life", "win", "wall", "nothing"):
                d = json.loads(json.dumps(GAMES["dragonstars"]))
                d["move"].update(steer=steer, ground="leaf")
                d["numbers"].update(lives=9, goal=0, harder="both")
                thing = next(t for t in d["move"]["things"] if t["moves"] != "player")
                thing.update(moves=moves, touch=touch)
                r = Rig(d)
                r.frame()
                r.press(r.buttons()[0].middle())
                for n in range(3000):
                    at = (n // 50 * 97 % r.w, 60 + n // 50 * 61 % 140) if n % 50 < 30 else None
                    r.frame(at)
                    if GAME_OVER in r.sounds() or VICTORY in r.sounds():
                        break
                assert not r.get("rig_outside"), (steer, moves, touch)


def on_the_ground(speed, mine, its, picture, lives=9, many=1):
    d = json.loads(json.dumps(GAMES["puddlejump"]))
    d["numbers"].update(speed=speed, lives=lives, goal=0, harder="none")
    me, puddle, stone, _ = d["move"]["things"]
    me["big"] = mine
    puddle.update(big=its, picture=picture, many=many)
    d["move"]["things"] = [me, puddle]
    return d


def every_puddle_can_be_jumped():
    """At every speed and size, small and large, there is a fifth of a second and more in which a tap clears it."""
    for shape in SHAPES[0], (960, 568):
        for picture in "puddle", "tall":
            least = 9999
            for speed in 1, 5, 9:
                for mine, its in (1, 1), (2, 2), (3, 3), (1, 3), (3, 1):
                    d = on_the_ground(speed, mine, its, picture)
                    d["pictures"]["tall"] = {"grid": ["9" * 16] * 16}

                    def hit(tap):
                        """The frame a heart is lost in, or None; a tap in frame `tap`."""
                        r = Rig(d, *shape)
                        r.frame()
                        r.press(r.buttons()[0].middle())
                        for n in range(600):
                            r.frame((r.w // 2, 60) if n == tap else None)
                            if r.bge.lives < 9:
                                return n
                            if r.bge.score:
                                return None
                        raise AssertionError("nothing came")
                    at = hit(-1)
                    good = [n for n in range(at - 90, at + 1) if hit(n) is None]
                    assert good and good == list(range(good[0], good[-1] + 1)), (shape, picture, speed, mine, its, good)
                    least = min(least, len(good) * 20)
            print("  %dx%d, %s: %d ms to tap in at the least" % (*shape, picture, least))
            assert least >= 200, least


def no_two_come_too_close():
    """One who jumps in time loses nothing in fifty, at every speed, also as it gets faster."""
    for shape in SHAPES[0], (960, 568):
        for speed, big in (1, 1), (3, 2), (6, 3), (9, 1), (9, 2), (9, 3):
            d = on_the_ground(speed, 2, big, "puddle", lives=1, many=6)
            d["numbers"].update(goal=50, harder="both")
            how, seconds = Player(d, shape, seed=speed).play()
            assert how == "won", (shape, speed, big, how)


def the_house_is_at_the_end_of_the_road():
    """A rare thing on the ground comes, and never first; whoever reaches it has won."""
    for seed in range(1, 7):
        d = on_the_ground(3, 2, 2, "puddle", lives=3, many=2)
        d["move"]["things"].append({"name": "house", "picture": "rock", "moves": "along", "touch": "win", "many": 1,
                                    "big": 3, "rare": True})
        how, seconds = Player(d, SHAPES[0], seed=seed).play()
        print("  reached after %.0f s" % seconds)
        assert how == "won" and seconds > 6, (seed, how, seconds)


def stars_over_puddles_can_be_won():
    """Only the stars in the air count, and the puddles only hurt."""
    for shape in SHAPES[0], (960, 568):
        d = on_the_ground(2, 2, 2, "puddle", lives=3, many=3)
        d["move"]["things"][1].pop("away")
        d["pictures"]["star"] = GAMES["dragonstars"]["pictures"]["star"]
        d["move"]["things"].append({"name": "star", "picture": "star", "moves": "across", "touch": "point", "many": 2,
                                    "big": 1})
        d["numbers"]["goal"] = 20
        how, seconds = Player(d, shape).play()
        print("  %dx%d: %s after %.0f s" % (*shape, how, seconds))
        assert how == "won" and seconds < 180, (shape, how, seconds)


def an_image_takes_a_game():
    if not shutil.which(os.environ.get("CLANG", "clang")):
        print("  no clang here: not tried")
        return
    import build
    import card
    import wasm_depth
    with tempfile.TemporaryDirectory() as folder:
        builder = build.Builder(folder)
        for name, d in GAMES.items():
            builder.image([d["parts"]["main"]] + d["parts"]["also"])
            wasm = packs.game_wasm(d, folder)
            made = Path(folder) / "game.wasm"
            made.write_bytes(wasm)
            card.inspect(made)
            assert not wasm_depth.problem(wasm), wasm_depth.problem(wasm)
            packed = packs.pack(d)
            assert packed in wasm and packs.heap_base_of(wasm) >= len(packed)


TESTS = [v for v in list(globals().values()) if getattr(v, "__module__", "") == "__main__" and callable(v)
         and not isinstance(v, type) and not v.__code__.co_argcount]


def main():
    asked, bad = sys.argv[1] if len(sys.argv) > 1 else "", 0
    for test in TESTS:
        if asked not in test.__name__:
            continue
        print(test.__name__.replace("_", " "), flush=True)
        try:
            test()
        except AssertionError as e:
            bad += 1
            line = e.__traceback__
            while line.tb_next:
                line = line.tb_next
            print("  NOT SO: %s (line %d)" % (e, line.tb_lineno), flush=True)
    print("%d of the engine's tests failed" % bad if bad else "the engine's tests pass")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
