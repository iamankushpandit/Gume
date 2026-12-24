#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Word Search's pictures, drawn from src/games/WordPictures*.h themselves.

The table's bytes and the scratching's numbers are read, not restated, and a
picture is worked out a pixel at a time as WordPictures.h does it, so a sheet
shows what a board's panel shows. gen_screens.py and gen_gameplay.py use it.

    python tools/word_pictures.py <folder>            every picture, in the
        smallest box a grid has and on a television, on a dark and a light
        ground
    python tools/word_pictures.py <folder> CRAB EAR   those, stroke by stroke
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image

GAMES = Path(__file__).resolve().parent.parent / "src" / "games"


def _read(name):
    text = (GAMES / name).read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/", "", re.sub(r"//[^\n]*", "", text), flags=re.S)


def _names(text, enum):
    body = re.search(r"enum %s : uint8_t \{(.*?)\}" % enum, text, re.S).group(1)
    return [n.strip() for n in body.split(",") if n.strip()]


_fmt = _read("WordPictures.h")
COLOURS = _names(_fmt, "Colour")[:-1]
RGB = [None, None] + [tuple(map(int, m)) for m in re.findall(
    r"rgb\((\d+), (\d+), (\d+)\)", _fmt[_fmt.index("COLOURS[COLOUR_COUNT] ="):])]
OPS = _names(_fmt, "Op")
OPERANDS = [int(n) for n in re.search(r"OPERANDS\[\] = \{(.*?)\}", _fmt).group(1).split(",")]
assert len(RGB) == len(COLOURS) and len(OPS) == len(OPERANDS)
_KNOWN = {**{n: i for i, n in enumerate(COLOURS)}, **{n: i for i, n in enumerate(OPS)}, "N": 0x40, "M": 0x80}


def pictures():
    """{name: its bytes}, a group at a time."""
    out = {}
    text = "".join(_read(p.name) for p in sorted(GAMES.glob("WordPictures?*.h")))
    for name, body in re.findall(r"constexpr uint8_t W_(\w+)\[\] = \{(.*?)\};", text, re.S):
        data = []
        for item in body.split(","):
            if item.strip():
                data.append(sum(_KNOWN[t.strip()] if not t.strip().isdigit() else int(t) for t in item.split("|")))
        if any(v > 255 for v in data):
            raise ValueError("%s holds a number over 255" % name)
        out[name] = data
    return out


_scratch = _read("WordSearchScratch.h")


def _number(text, name):
    return float(re.search(r"%s = ([\d.]+)" % name, text).group(1))


INK_W, INK_LEAST, BIG = (_number(_fmt, n) for n in ("INK_W", "INK_LEAST", "BIG"))
AFTER_MS, STROKE_MS, STROKES, ENJOY_MS = (int(_number(_scratch, n)) for n in (
    "SCRATCH_AFTER_MS", "STROKE_MS", "STROKES", "ENJOY_MS"))
RAGGED = [int(n) for n in re.search(r"RAGGED\[8\] = \{(.*?)\}", _scratch).group(1).split(",")]


def shapes(data, big):
    """(op, flags, operands) of each shape there is room for."""
    out, i = [], 0
    while OPS[data[i]] != "END":
        if OPS[data[i]] == "MORE":
            if not big:
                break
            i += 1
            continue
        n = OPERANDS[data[i]]
        out.append((OPS[data[i]], data[i + 1], data[i + 2:i + 2 + n]))
        i += 2 + n
    return out


def _turned(a):
    return math.cos(math.radians(2 * a)), math.sin(math.radians(2 * a))


def _box(op, a):
    """What a shape lies in: left, top, right, bottom."""
    x, y = a[0], a[1]
    if op == "ELL":
        c, s = _turned(a[4])
        w, h = math.hypot(a[2] * c, a[3] * s), math.hypot(a[2] * s, a[3] * c)
        return x - w, y - h, x + w, y + h
    if op == "ARC":
        ends = [_turned(a[3]), _turned(a[4])]
        ends += [_turned(q) for q in (0, 45, 90, 135) if (q - a[3]) % 180 <= (a[4] - a[3]) % 180]
        xs, ys = [x + a[2] * e[0] for e in ends], [y + a[2] * e[1] for e in ends]
        return min(xs) - a[5], min(ys) - a[5], max(xs) + a[5], max(ys) + a[5]
    if op == "BOX":
        return x, y, x + a[2], y + a[3]
    w, pts = (a[4], a[:4]) if op == "CAP" else (0, a)
    return min(pts[::2]) - w, min(pts[1::2]) - w, max(pts[::2]) + w, max(pts[1::2]) + w


def _from(op, a, x, y):
    """How far a point is from a shape's edge, below nothing inside it."""
    dx, dy = x - a[0], y - a[1]
    if op == "ELL":
        if a[2] == a[3]:
            return math.hypot(dx, dy) - a[2]
        c, s = _turned(a[4])
        u, v = (dx * c + dy * s) / a[2], (dy * c - dx * s) / a[3]
        k, g = math.hypot(u, v), math.hypot(u / a[2], v / a[3])
        return -min(a[2], a[3]) if g < 0.0001 else k * (k - 1) / g
    if op == "ARC":
        if (math.degrees(math.atan2(dy, dx)) / 2 - a[3]) % 180 <= (a[4] - a[3]) % 180:
            return abs(math.hypot(dx, dy) - a[2]) - a[5]
        return min(math.hypot(dx - c * a[2], dy - s * a[2]) for c, s in (_turned(a[3]), _turned(a[4]))) - a[5]
    if op == "BOX":
        qx, qy = abs(dx - a[2] / 2) - a[2] / 2 + a[4], abs(dy - a[3] / 2) - a[3] / 2 + a[4]
        return math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0) - a[4]
    pts = [(a[i], a[i + 1]) for i in range(0, 4 if op == "CAP" else len(a), 2)]
    d, sides = 1e9, []
    for (px, py), (qx, qy) in zip(pts, pts[1:] + pts[:1]):
        ex, ey, ux, uy = qx - px, qy - py, x - px, y - py
        n = ex * ex + ey * ey
        t = min(max((ux * ex + uy * ey) / n, 0), 1) if n else 0
        d = min(d, math.hypot(ux - t * ex, uy - t * ey))
        sides.append(ex * uy - ey * ux)
    if op == "CAP":
        return d - a[4]
    return -d if min(sides) >= 0 or max(sides) <= 0 else d


def picture(data, w, h, ink, ground):
    """A picture in a box of `w` by `h` pixels, as WordPictures.h's placeIn()
    and row() draw it."""
    all_ = shapes(data, w >= BIG and h >= BIG)
    boxes = []
    for op, flags, a in all_:
        l, t, r, b = _box(op, a)
        grow = 0 if flags & 0x40 else INK_W
        if flags & 0x80:
            l, r = min(l, 100 - r), max(r, 100 - l)
        boxes.append((l - grow, t - grow, r + grow, b + grow))
    l, t, r, b = min(x[0] for x in boxes), min(x[1] for x in boxes), max(x[2] for x in boxes), max(x[3] for x in boxes)
    step = max((r - l) / w, (b - t) / h)
    x0, y0 = (l + r) / 2 - (w - 1) * step / 2, (t + b) / 2 - (h - 1) * step / 2
    line = max(INK_W, INK_LEAST * step)
    dots = [[ground] * w for _ in range(h)]

    def mix(a, b, part):
        part = min(max(part, 0), 1)
        return tuple(round(p + (q - p) * part) for p, q in zip(a, b))
    for op, flags, a in all_:
        name, inked = COLOURS[flags & 0x3F], not flags & 0x40
        colour = ink if name == "INK" else ground if name == "GROUND" else RGB[flags & 0x3F]
        edge = (line if inked else 0) + step
        l, t, r, b = _box(op, a)
        for flip in ((False, True) if flags & 0x80 else (False,)):
            for j in range(h):
                y = y0 + j * step
                if not t - edge <= y <= b + edge:
                    continue
                for i in range(w):
                    x = x0 + i * step
                    x = 100 - x if flip else x
                    if l - edge <= x <= r + edge:
                        d = _from(op, a, x, y) / step
                        if inked:
                            dots[j][i] = mix(dots[j][i], ink, 0.5 + line / step - d)
                        dots[j][i] = mix(dots[j][i], colour, 0.5 - d)
    im = Image.new("RGB", (w, h))
    im.putdata([dot for row in dots for dot in row])
    return im


def scratched_to(strokes, y, w, h):
    """scratchedTo(): how much of a box's row is rubbed clean."""
    if strokes <= 0:
        return 0
    if strokes >= STROKES:
        return w
    lean = w // 2
    at = (strokes * (w + lean) // STROKES - y * lean // h
          + math.trunc(RAGGED[(y * 10 // h + strokes * 3) & 7] * w / 20))
    return min(max(at, 0), w)


def scratch(im, at, pic, strokes=STROKES):
    """`pic` over the box at `at` as far as so many strokes have cleared."""
    for y in range(pic.height):
        to = scratched_to(strokes, y, pic.width, pic.height)
        if to:
            im.paste(pic.crop((0, y, to, y + 1)), (at[0], at[1] + y))


GROUNDS = {"dark": ((8, 8, 24), (24, 28, 64), (255, 255, 255)),
           "light": ((216, 220, 228), (250, 250, 250), (24, 26, 34))}


def grid(cells, cols, bg, pad=8):
    w, h = cells[0].size
    im = Image.new("RGB", (cols * (w + pad) + pad, -(-len(cells) // cols) * (h + pad) + pad), bg)
    for i, c in enumerate(cells):
        im.paste(c, (pad + i % cols * (w + pad), pad + i // cols * (h + pad)))
    return im


def main():
    out, chosen, table = Path(sys.argv[1]), sys.argv[2:], pictures()
    out.mkdir(parents=True, exist_ok=True)
    sizes = [len(v) for v in table.values()]
    print("%d pictures, %d bytes, %d each on average, %d the largest"
          % (len(sizes), sum(sizes), sum(sizes) // len(sizes), max(sizes)))
    for name, (bg, ground, ink) in GROUNDS.items():
        if chosen:
            cells = []
            for word in chosen:
                for k in range(1, STROKES + 1):
                    box = Image.new("RGB", (18, 18), bg)
                    scratch(box, (0, 0), picture(table[word], 18, 18, ink, ground), k)
                    cells.append(box.resize((144, 144), 0))
            grid(cells, STROKES, bg).save(out / ("strokes-%s.png" % name))
            continue
        for label, size, zoom in (("smallest", 18, 5), ("television", 84, 1)):
            grid([picture(v, size, size, ink, ground).resize((size * zoom, size * zoom), 0)
                  for v in table.values()], 16, bg).save(out / ("%s-%s.png" % (label, name)))


if __name__ == "__main__":
    main()
