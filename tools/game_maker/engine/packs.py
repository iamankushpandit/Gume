# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A game's description into the pack the engine reads, and the pack into an
image: for the engine's own tests and trials.

describe/pack.py and describe/weld.py are what the game maker uses, and check a
description first. This is a second writer, made from wasm/engine/pack.h alone,
so that the engine can be built and tried without them, and so that two
writers that disagree about a byte are found out (test_engine.py). It believes
what it is given.

    python3 tools/game_maker/engine/packs.py <images> <apps> <description.json> ...

puts each game in the folder of card games, as apps/<id>/game.txt and
game.wasm, from the images build.py made.
"""

import json
import re
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent.parent

COLOURS = "night ink white sun orange red pink violet indigo blue sky teal green leaf sand grey".split()
PARTS = "choose trace move board cards story beat sort".split()
KINDS = "start play right wrong between end lost".split()
GOES = "play start again home".split()
CUES = {"none": 0xFF, "tap": 0, "select": 1, "correct": 2, "wrong": 3, "coin": 5, "level up": 6, "victory": 7,
        "game over": 8}
SLOTS = {"score": 1, "goal": 2, "lives": 3, "stage": 4, "best": 5, "time": 6, "n": 7, "of": 8, "it": 9}
STEERS = ["side to side", "follow finger", "tap to rise", "tap to jump"]
MOVES = ["player", "still", "falls", "rises", "across", "chases", "along"]
TOUCHES = ["nothing", "point", "life", "win", "wall", "power"]
WAYS = ["up", "down", "right"]
POWERS = ["none", "throw more", "slow", "safe"]
IS = ["player", "goal", "point", "danger", "walker"]
NO_PIC = 0xFF
MARKS = {"\u0301": 0x80, "\u0300": 0x81, "\u0302": 0x82, "\u0308": 0x83, "\u0303": 0x84, "\u0327": 0x85,
         "\u030a": 0x86}


SIGNS = {"\u00a1": 0x88, "\u00bf": 0x89}


def encoded(text):
    """A string's bytes, without the one that says how many."""
    import unicodedata
    out = bytearray()
    for piece in re.split(r"(\{[a-z]+\})", text):
        if piece[1:-1] in SLOTS and piece[0] == "{":
            out.append(SLOTS[piece[1:-1]])
            continue
        for c in piece.replace("\u2019", "'"):
            if c in SIGNS:
                out.append(SIGNS[c])
                continue
            joined = {"\u0153": "oe", "\u00e6": "ae", "\u0152": "OE", "\u00c6": "AE"}.get(c)
            if joined:
                out.append(0x87)
                out += joined.encode()
                continue
            base, *marks = unicodedata.normalize("NFD", c)
            out += bytes(MARKS[m] for m in marks) + base.encode("ascii")
    if len(out) > 143:
        raise ValueError("too long: " + text)
    return bytes(out)


class Strings:
    def __init__(self):
        self.data, self.at = bytearray(b"\0"), {"": 0}

    def ref(self, text):
        text = text or ""
        if text not in self.at:
            body = encoded(text)
            self.at[text] = len(self.data)
            self.data += bytes([len(body)]) + body
        return self.at[text]


def runs(grid):
    out = bytearray()
    for row in grid:
        x = 0
        while x < 16:
            n = 1
            while x + n < 16 and row[x + n] == row[x] and n < (16 if row[x] == "." else 15):
                n += 1
            out.append(n - 1 if row[x] == "." else n << 4 | int(row[x], 16))
            x += n
    return bytes(out)


def table(head, bodies):
    """`head`, the count, the offsets, then the bodies."""
    start = len(head) + 2 + 2 * len(bodies)
    out, data = struct.pack("<H", len(bodies)), b""
    for b in bodies:
        out += struct.pack("<H", start + len(data))
        data += b
    return head + out + data


# ---- letters, from the game's own checked strokes ---------------------------

def cursive():
    """{letter: [stroke]} from src/games/CursiveGlyphData.cpp, in its box."""
    text = (ROOT / "src" / "games" / "CursiveGlyphData.cpp").read_text(encoding="utf-8")
    out = {}
    for case, letter, n, points in re.findall(r"int16_t ([UL])_([A-Za-z])_s(\d+)\[\] = \{([^}]*)\}", text):
        v = [int(i) for i in points.replace(",", " ").split()]
        letter = letter.upper() if case == "U" else letter.lower()
        out.setdefault(letter, []).append(list(zip(v[::2], v[1::2])))
    return out


def thinned(points, off=0.9):
    """The same line with fewer points: none is further from it than `off`."""
    if len(points) < 3:
        return points
    (ax, ay), (bx, by) = points[0], points[-1]
    dx, dy = bx - ax, by - ay
    size = (dx * dx + dy * dy) ** 0.5
    def away(p):
        if size == 0:
            return ((p[0] - ax) ** 2 + (p[1] - ay) ** 2) ** 0.5
        return abs(dy * (p[0] - ax) - dx * (p[1] - ay)) / size
    far, i = max((away(p), i) for i, p in enumerate(points[1:-1], 1))
    if far <= off:
        return [points[0], points[-1]]
    return thinned(points[:i + 1], off)[:-1] + thinned(points[i:], off)


ACCENTS = {"\u0301": [[(-6, 8), (8, -8)]], "\u0300": [[(-8, -8), (6, 8)]],
           "\u0302": [[(-12, 7), (0, -8), (12, 7)]], "\u0308": [[(-10, -1), (-8, 1)], [(8, -1), (10, 1)]],
           "\u0327": [[(0, -6), (6, 2), (-4, 10)]]}


def glyph(letter, letters):
    import unicodedata
    if letter == "\u0153":
        left, right = glyph("o", letters), glyph("e", letters)
        edge = max(x for s in left for x, _ in s) - min(x for s in right for x, _ in s) - 14
        return left + [[(x + edge, y) for x, y in s] for s in right]
    base, *marks = unicodedata.normalize("NFD", letter)
    strokes = [list(s) for s in letters[base]]
    if marks and base == "i":
        strokes = strokes[:1]                    # the accent is there instead of the dot
    xs, ys = [x for s in strokes for x, _ in s], [y for s in strokes for _, y in s]
    for m in marks:
        cx = (min(xs) + max(xs)) // 2
        cy = max(ys) + 8 if m == "\u0327" else min(ys) - 16
        strokes += [[(cx + x, cy + y) for x, y in s] for s in ACCENTS[m]]
    return strokes


def glyphs_section(items, width=200, height=190):
    """Each glyph in the middle of the box, 1:1."""
    letters, bodies = cursive(), []
    for it in items:
        strokes = [thinned(s) for s in glyph(it["glyph"], letters)]
        xs, ys = [x for s in strokes for x, _ in s], [y for s in strokes for _, y in s]
        size = min(2.2, (width - 20) / max(1, max(xs) - min(xs)), (height - 20) / max(1, max(ys) - min(ys)))
        ox = width / 2 - size * (min(xs) + max(xs)) / 2
        oy = height / 2 - size * (min(ys) + max(ys)) / 2
        body = bytes([len(strokes)])
        for s in strokes:
            body += bytes([len(s)]) + b"".join(bytes([round(ox + size * x), round(oy + size * y)]) for x, y in s)
        bodies.append(body)
    return table(struct.pack("<HH", width, height), bodies)


# ---- the parts --------------------------------------------------------------

def part_section(part, d, ref, pic):
    v = d[part]
    pack = struct.pack
    if part == "choose":
        out = pack("<BB", len(v["items"]), v["order"] == "mixed")
        for i in v["items"]:
            wrong = (i["wrong"] + ["", ""])[:3]
            out += pack("<HHHHHBB", ref(i["ask"]), ref(i["answer"]), *map(ref, wrong), pic(i.get("picture")),
                        i.get("count", 0))
    elif part == "trace":
        out = pack("<BBBB", len(v["items"]), ["none", "dots", "arrow"].index(v["guide"]), v["care"], v["round"])
        for n, i in enumerate(v["items"]):
            out += pack("<HHBB", ref(i["glyph"]), ref(i.get("word")), n, pic(i.get("picture")))
    elif part == "move":
        throw, power = v.get("throw") or {}, v.get("power") or {}
        out = pack("<BBBBBBBB", len(v["things"]), STEERS.index(v["steer"]), pic(throw.get("picture")),
                   WAYS.index(throw.get("way", "up")), throw.get("many", 1), POWERS.index(power.get("does", "none")),
                   power.get("seconds", 0), COLOURS.index(v["ground"]) + 1 if "ground" in v else 0)
        for t in v["things"]:
            out += pack("<BBBBBBBB", pic(t["picture"]), MOVES.index(t["moves"]), TOUCHES.index(t["touch"]), t["many"],
                        t.get("big", 2), TOUCHES.index(t.get("hit", "nothing")), TOUCHES.index(t.get("away", "nothing")),
                        t.get("rare", False))
    elif part == "board":
        names = sorted(v["legend"])
        out = pack("<BB", len(v["rows"]), len(v["rows"][0]))
        for n in range(6):
            it = v["legend"][names[n]] if n < len(names) else None
            out += pack("<BB", pic(it["picture"]) if it else NO_PIC, IS.index(it["is"]) if it else 0)
        out += bytes({".": 0, "#": 1}.get(c, 2 + names.index(c) if c in names else 0) for r in v["rows"] for c in r)
    elif part == "cards":
        out = pack("<BB", len(v["pairs"]), 0)
        for p in v["pairs"]:
            out += pack("<HHBB", ref(p["a"]), ref(p["b"]), pic(p.get("a_picture")), pic(p.get("b_picture")))
    elif part == "story":
        order = {s["n"]: i for i, s in enumerate(v["scenes"])}
        out = pack("<BB", len(v["scenes"]), 0)
        for s in v["scenes"]:
            out += pack("<HBB", ref(s["text"]), pic(s.get("picture")), len(s["choices"]))
            for c in (s["choices"] + [None, None])[:2]:
                out += pack("<HBB", ref(c["say"]) if c else 0, order[c["to"]] if c else 0, 0)
    elif part == "beat":
        bits = bytearray(4)
        for i, c in enumerate(v["pattern"]):
            bits[i // 8] |= (c == "x") << i % 8
        out = pack("<BBBB", v["tempo"], v["quicken"], len(v["pattern"]), 0) + bytes(bits)
    else:
        out = pack("<BB", len(v["bins"]), len(v["items"]))
        for b in v["bins"]:
            out += pack("<HBB", ref(b["name"]), pic(b.get("picture")), 0)
        for i in v["items"]:
            out += pack("<HBB", ref(i["thing"]), pic(i.get("picture")), i["bin"])
    return out


def pages_section(d, ref, pic):
    out = struct.pack("<H", len(d["pages"]))
    for p in d["pages"]:
        words = [w.replace("{title}", d["title"]) for w in p["words"]]
        out += struct.pack("<BB", KINDS.index(p["kind"]), pic(p.get("picture")))
        out += struct.pack("<HHH", *map(ref, (words + ["", "", ""])[:3]))
        for b in (p["buttons"] + [None, None])[:2]:
            out += struct.pack("<HBB", ref(b["label"]) if b else 0, GOES.index(b["goes"]) if b else 0, 0)
    return out


def pack(d, preview=None):
    """The bytes; `preview` is (page, item) for one still frame."""
    strings, names = Strings(), sorted(d["pictures"])
    ref = strings.ref
    def pic(n):
        return names.index(n) if n else NO_PIC
    parts = [d["parts"]["main"]] + d["parts"]["also"]
    n, look = d["numbers"], d["look"]
    numbered = [PARTS.index(p) for p in parts]
    meta = struct.pack("<HBBBB", ref(d["title"]), *(COLOURS.index(look[c]) for c in ("ground", "ink", "accent")),
                       len(parts)) + bytes((numbered + [0, 0])[:3]) + b"\0"
    harder = {"none": 0, "faster": 1, "more": 2, "both": 3}[n["harder"]]
    sections = [(1, meta), (2, pages_section(d, ref, pic)),
                (3, struct.pack("<BBBBBBH", n["lives"], n["goal"], n["stages"], n["speed"], harder, 0, n["seconds"])),
                (4, bytes(CUES[d["sounds"][s]] for s in ("good", "bad", "win", "lose"))),
                (6, table(b"", [runs(d["pictures"][k]["grid"]) for k in names]))]
    if "trace" in parts:
        sections.append((7, glyphs_section(d["trace"]["items"])))
    sections += [(16 + PARTS.index(p), part_section(p, d, ref, pic)) for p in parts]
    sections.append((5, bytes(strings.data)))
    head, body = b"", b""
    at = -(-(16 + 6 * len(sections)) // 4) * 4
    for kind, data in sections:
        head += struct.pack("<BBHH", kind, 0, at + len(body), len(data))
        body += data + bytes(-len(data) % 4)
    head = head.ljust(at - 16, b"\0")
    page, item = preview or (0, 0)
    return struct.pack("<4sHHHBBBBH", b"BGP1", 1, at + len(body), 0, sum(1 << p for p in numbered),
                       preview is not None, page, item, len(sections)) + head + body


# ---- into an image ----------------------------------------------------------

def _leb(data, at):
    v = shift = 0
    while True:
        b = data[at]
        at += 1
        v |= (b & 127) << shift
        shift += 7
        if b < 128:
            return v, at


def _uleb(v):
    out = bytearray()
    while v > 127:
        out.append(v & 127 | 128)
        v >>= 7
    return bytes(out + bytes([v]))


def _sleb(v):
    out = bytearray()
    while not -64 <= v < 64:
        out.append(v & 127 | 128)
        v >>= 7
    return bytes(out + bytes([v & 127]))


def sections_of(data):
    at = 8
    while at < len(data):
        kind = data[at]
        size, start = _leb(data, at + 1)
        yield kind, data[start:start + size]
        at = start + size


def _globals(body):
    """[(before the value, value, after)] of the global section."""
    n, at = _leb(body, 0)
    out = []
    for _ in range(n):
        if body[at + 2] != 0x41:
            raise ValueError("a global that is not an i32.const")
        v, end = _leb(body, at + 3)
        bits = 7 * (end - at - 3)
        out.append((bytes(body[at:at + 3]), v - (1 << bits) if v >> (bits - 1) else v))
        at = end + 1
    return out


def _heap_index(data):
    for kind, body in sections_of(data):
        if kind == 7:
            n, at = _leb(body, 0)
            for _ in range(n):
                size, at = _leb(body, at)
                name, at = body[at:at + size], at + size
                what, (index, at) = body[at], _leb(body, at + 1)
                if name == b"__heap_base" and what == 3:
                    return index
    raise ValueError("the image does not export __heap_base")


def heap_base_of(data):
    index = _heap_index(data)
    return next(_globals(body)[index][1] for kind, body in sections_of(data) if kind == 6)


def weld(image, packed):
    index, base = _heap_index(image), heap_base_of(image)
    arena = struct.unpack_from("<H", packed, 8)[0]
    out, had_data = bytearray(image[:8]), False
    segment = b"\0" + b"\x41" + _sleb(base) + b"\x0b" + _uleb(len(packed)) + packed
    for kind, body in sections_of(image):
        if kind == 6:
            all_of = _globals(body)
            body = _uleb(len(all_of))
            for i, (before, v) in enumerate(all_of):
                body += before + _sleb(v + (len(packed) + arena if i == index else 0)) + b"\x0b"
        elif kind == 11:
            n, at = _leb(body, 0)
            body, had_data = _uleb(n + 1) + body[at:] + segment, True
        elif kind == 12:
            body = _uleb(_leb(body, 0)[0] + 1)
        out += bytes([kind]) + _uleb(len(body)) + body
    if not had_data:
        out += b"\x0b" + _uleb(len(segment) + 1) + b"\x01" + segment
    return bytes(out)


def listing(d, wasm, api=1):
    import hashlib
    return "".join("%s = %s\n" % kv for kv in (
        ("format", 1), ("api", api), ("id", d["id"]), ("title", d["title"]), ("subtitle", d["subtitle"]),
        ("blurb", d["blurb"]), ("sha256", hashlib.sha256(wasm).hexdigest())))


def image_for(d, images):
    used = [d["parts"]["main"]] + d["parts"]["also"]
    return Path(images) / ("bge-%s.wasm" % "+".join(p for p in PARTS if p in used))


def game_wasm(d, images, preview=None):
    return weld(image_for(d, images).read_bytes(), pack(d, preview))


def main():
    images, apps, *descriptions = sys.argv[1:]
    for path in descriptions:
        d = json.loads(Path(path).read_text(encoding="utf-8"))
        wasm, folder = game_wasm(d, images), Path(apps) / d["id"]
        folder.mkdir(parents=True, exist_ok=True)
        (folder / "game.wasm").write_bytes(wasm)
        (folder / "game.txt").write_text(listing(d, wasm), encoding="utf-8", newline="\n")
        print("%s: %d bytes" % (folder, len(wasm)))


if __name__ == "__main__":
    main()
