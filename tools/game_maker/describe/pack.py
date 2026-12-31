# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A checked game as the bytes the engine reads. wasm/engine/pack.h is the one
definition of them; test_pack.py reads what this writes with a reader compiled
from that file.

    pack(game)                    the pack
    pack(game, preview=(2, 0))    the same, standing still at page 2, item 0

It believes the game: call check.refuses() first.
"""

import functools
import re
import struct

from . import colours, letters, parts, pictures, strokes

KINDS = ("start", "play", "right", "wrong", "between", "end", "lost")
GOES = ("play", "start", "again", "home")
# The numbers of braino_sound() in wasm/braino.h; test_pack.py holds them to it.
CUES = {"none": 0xFF, "tap": 0, "select": 1, "correct": 2, "wrong": 3, "coin": 5, "level up": 6, "victory": 7, "game over": 8}
STEERS = ("side to side", "follow finger", "tap to rise", "tap to jump")
MOVES = ("player", "still", "falls", "rises", "across", "chases", "along")
TOUCH = ("nothing", "point", "life", "win", "wall", "power")
WAYS = ("up", "down", "right")
POWERS = ("none", "throw more", "slow", "safe")
IS = ("player", "goal", "point", "danger", "walker")
PARTS = tuple(parts.NAMES)
NO_PIC = 0xFF
STRING_MOST = 143
META, PAGES, NUMBERS, SOUNDS, STRINGS, PICS, GLYPHS, PART = 1, 2, 3, 4, 5, 6, 7, 16


class _Strings:
    """The words, each once; ref() is where they are."""

    def __init__(self):
        self.data, self.at = bytearray(1), {b"": 0}

    def ref(self, text, live=False, title=""):
        said = letters.encode(text, title, live) if text else b""
        if said not in self.at:
            self.at[said] = len(self.data)
            self.data += bytes([len(said)]) + said
        return self.at[said]


def _runs(grid):
    out = bytearray()
    for row in grid:
        for run in re.finditer(r"(.)\1*", row):
            long = run.end() - run.start()
            while long:
                n = min(long, 16 if run[1] == "." else 15)
                out.append(n - 1 if run[1] == "." else n << 4 | int(run[1], 16))
                long -= n
    return bytes(out)


def _turned(grid, way):
    """A picture drawn pointing up, pointing the way it is thrown."""
    if way == "down":
        return grid[::-1]
    if way == "right":
        return ["".join(grid[15 - x][y] for x in range(16)) for y in range(16)]
    return grid


def _table(head, bodies):
    at, offsets = len(head) + 2 + 2 * len(bodies), []
    for b in bodies:
        offsets.append(at)
        at += len(b)
    return head + struct.pack("<H%dH" % len(bodies), len(bodies), *offsets) + b"".join(bodies)


def thin(points, off):
    """The points a line needs so that none left out is further than `off` from it."""
    keep, todo = {0, len(points) - 1}, [(0, len(points) - 1)]
    while todo:
        a, b = todo.pop()
        (ax, ay), (bx, by) = points[a], points[b]
        dx, dy = bx - ax, by - ay
        size, far, at = dx * dx + dy * dy, off, None
        for i in range(a + 1, b):
            x, y = points[i][0] - ax, points[i][1] - ay
            t = min(1, max(0, (x * dx + y * dy) / size)) if size else 0
            d = ((x - t * dx) ** 2 + (y - t * dy) ** 2) ** 0.5
            if d > far:
                far, at = d, i
        if at is not None:
            keep.add(at)
            todo += [(a, at), (at, b)]
    return [points[i] for i in sorted(keep)]


def _box(hand):
    """The box letters of this hand are packed in, and what a point is multiplied by."""
    w, h = strokes.BOX[hand]
    k = min(1, 255 / max(w, h))
    return int(w * k), int(h * k), k


@functools.lru_cache(None)
def _glyph(hand, letter):
    w, h, k = _box(hand)
    out = bytearray()
    drawn = strokes.glyph(hand, letter)
    for line in drawn:
        dots = thin([(x * k, y * k) for x, y in line], max(w, h) / 200)
        dots = [(min(w, max(0, round(x))), min(h, max(0, round(y)))) for x, y in dots]
        dots = dots if len(dots) > 1 else dots * 2          # a dot is a line that goes nowhere
        out.append(len(dots))
        for x, y in dots:
            out += bytes((x, y))
    return bytes([len(drawn)]) + bytes(out)


def _choose(b, ref, pic):
    out = struct.pack("<BB", len(b["items"]), b["order"] == "mixed")
    for i in b["items"]:
        out += struct.pack("<5HBB", ref(i["ask"]), ref(i["answer"]), *map(ref, (i["wrong"] + ["", ""])[:3]),
                           pic(i.get("picture")), i.get("count", 0))
    return out


def _trace(b, ref, pic):
    glyphs = list(dict.fromkeys(i["glyph"] for i in b["items"]))
    out = struct.pack("<4B", len(b["items"]), ("none", "dots", "arrow").index(b["guide"]), b["care"], b["round"])
    for i in b["items"]:
        # A letter the engine cannot write as words is called by how it is said.
        known = b["hand"] != "shapes" and not letters.strange(i["glyph"], "latin")
        out += struct.pack("<HHBB", ref(i["glyph"] if known else i.get("word")), ref(i.get("word")),
                           glyphs.index(i["glyph"]), pic(i.get("picture")))
    return out


def _move(b, ref, pic):
    throw, power = b.get("throw"), b.get("power") or {"does": "none", "seconds": 0}
    out = struct.pack("<8B", len(b["things"]), STEERS.index(b["steer"]), pic(throw["picture"], throw["way"]) if throw else NO_PIC,
                      WAYS.index(throw["way"]) if throw else 0, throw["many"] if throw else 0,
                      POWERS.index(power["does"]), power["seconds"],
                      colours.NAMES.index(b["ground"]) + 1 if "ground" in b else 0)
    for t in b["things"]:
        out += struct.pack("<8B", pic(t["picture"]), MOVES.index(t["moves"]), TOUCH.index(t["touch"]), t["many"], t.get("big", 1),
                           TOUCH.index(t.get("hit", "nothing")), TOUCH.index(t.get("away", "nothing")), t.get("rare", False))
    return out


def _board(b, _ref, pic):
    names = list(b["legend"])
    out = struct.pack("<BB", len(b["rows"]), len(b["rows"][0]))
    for n in range(6):
        what = b["legend"][names[n]] if n < len(names) else None
        out += struct.pack("<BB", pic(what["picture"]), IS.index(what["is"])) if what else bytes((NO_PIC, 0))
    return out + bytes(".#".find(c) if c in ".#" else 2 + names.index(c) for row in b["rows"] for c in row)


def _cards(b, ref, pic):
    out = struct.pack("<BB", len(b["pairs"]), 0)
    for p in b["pairs"]:
        out += struct.pack("<HHBB", ref(p["a"]), ref(p["b"]), pic(p.get("a_picture")), pic(p.get("b_picture")))
    return out


def _story(b, ref, pic):
    scenes = sorted(b["scenes"], key=lambda s: s["n"])
    at = {s["n"]: i for i, s in enumerate(scenes)}
    out = struct.pack("<BB", len(scenes), 0)
    for s in scenes:
        out += struct.pack("<HBB", ref(s["text"]), pic(s.get("picture")), len(s["choices"]))
        for c in s["choices"]:
            out += struct.pack("<HBB", ref(c["say"]), at[c["to"]], 0)
        out += bytes(4 * (2 - len(s["choices"])))
    return out


def _beat(b, _ref, _pic):
    hits = sum(1 << i for i, c in enumerate(b["pattern"]) if c == "x")
    return struct.pack("<4BI", b["tempo"], b["quicken"], len(b["pattern"]), 0, hits)


def _sort(b, ref, pic):
    out = struct.pack("<BB", len(b["bins"]), len(b["items"]))
    for one in b["bins"]:
        out += struct.pack("<HBB", ref(one["name"]), pic(one.get("picture")), 0)
    for one in b["items"]:
        out += struct.pack("<HBB", ref(one["thing"]), pic(one.get("picture")), one["bin"])
    return out


_WRITE = {"choose": _choose, "trace": _trace, "move": _move, "board": _board, "cards": _cards, "story": _story, "beat": _beat,
          "sort": _sort}


def _page(page, ref, pic, title):
    out = struct.pack("<BB3H", KINDS.index(page["kind"]), pic(page.get("picture")),
                      *(ref(w, True, title) for w in (page["words"] + ["", "", ""])[:3]))
    for b in page["buttons"]:
        out += struct.pack("<HBB", ref(b["label"]), GOES.index(b["goes"]), 0)
    return out + bytes(4 * (2 - len(page["buttons"])))


def _stands(game, page, item):
    """Is there such a page, and such an item for the playing screen to show?"""
    block = game[game["parts"]["main"]]
    many = max([1] + [len(block[k]) for k in ("items", "scenes") if k in block])
    return 0 <= page < len(game["pages"]) and 0 <= item < many


def pack(game, preview=None):
    if preview is not None and not _stands(game, *preview):
        raise ValueError("this game has no page %d with a number %d to show" % preview)
    words, drawn = _Strings(), []
    ref = words.ref

    def pic(name, way="up"):
        if not name:
            return NO_PIC
        if (name, way) not in drawn:
            drawn.append((name, way))
        return drawn.index((name, way))
    chosen, n, look = parts.of(game), game["numbers"], game["look"]
    kinds = [PARTS.index(p) for p in chosen]
    sections = [
        (META, struct.pack("<H8B", ref(game["title"]), *(colours.NAMES.index(look[c]) for c in ("ground", "ink", "accent")),
                           len(chosen), *(kinds + [0, 0])[:3], 0)),
        (PAGES, struct.pack("<H", len(game["pages"])) + b"".join(_page(p, ref, pic, game["title"]) for p in game["pages"])),
        (NUMBERS, struct.pack("<6BH", n["lives"], n["goal"], n["stages"], n["speed"],
                              ("none", "faster", "more", "both").index(n["harder"]), 0, n["seconds"])),
        (SOUNDS, bytes(CUES[game["sounds"][k]] for k in ("good", "bad", "win", "lose")))]
    sections += [(PART + k, _WRITE[p](game[p], ref, pic)) for p, k in zip(chosen, kinds)]
    if "trace" in chosen:
        b = game["trace"]
        w, h, _k = _box(b["hand"])
        sections.append((GLYPHS, _table(struct.pack("<HH", w, h), [
            _glyph(b["hand"], g) for g in dict.fromkeys(i["glyph"] for i in b["items"])])))
    sections.append((PICS, _table(b"", [_runs(_turned(pictures.grid(game, name), way)) for name, way in drawn])))
    sections.append((STRINGS, bytes(words.data)))

    at = -(-(16 + 6 * len(sections)) // 4) * 4
    head, body = b"", b""
    for kind, data in sections:
        head += struct.pack("<BBHH", kind, 0, at + len(body), len(data))
        body += data + bytes(-len(data) % 4)
    page, item = preview or (0, 0)
    return struct.pack("<4s3H4BH", b"BGP1", 1, at + len(body), 0, sum(1 << k for k in kinds), preview is not None, page, item,
                       len(sections)) + head.ljust(at - 16, b"\0") + body
