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

The table's bytes are read, not restated, and drawn as WordPictures.h draws
them, so a sheet shows the drawing the firmware has. gen_screens.py uses it
for the mock-ups.

    python tools/word_pictures.py <folder>            every picture, on a dark
                                                      and a light ground
    python tools/word_pictures.py <folder> CRAB EAR   those, part by part
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw

GAMES = Path(__file__).resolve().parent.parent / "src" / "games"
INK_W = 1.8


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


def parts(data):
    """The shapes of each part, and those of the blink (or None)."""
    out, blink, i = [[]], None, 0
    into = out[0]
    while OPS[data[i]] != "END":
        op = OPS[data[i]]
        if op == "NEXT":
            into = []
            out.append(into)
            i += 1
        elif op == "BLINK":
            into = blink = []
            i += 1
        else:
            n = OPERANDS[data[i]]
            into.append((op, data[i + 1], data[i + 2:i + 2 + n]))
            i += 2 + n
    return out, blink


def draw(d, box, shapes, ink, ground, scale=1):
    """One part's shapes into (x, y, size) on an ImageDraw, `scale` the
    drawing's pixels to one of the canvas's."""
    x0, y0, size = (v * scale for v in box)
    k = size / 100.0

    def circle(x, y, r, c):
        d.ellipse([x - r, y - r, x + r, y + r], fill=c)

    def stroke(xa, ya, xb, yb, r, c):
        circle(xa, ya, r, c)
        circle(xb, yb, r, c)
        n = math.hypot(xb - xa, yb - ya)
        if n > 0:
            nx, ny = -(yb - ya) / n * r, (xb - xa) / n * r
            d.polygon([(xa + nx, ya + ny), (xa - nx, ya - ny), (xb - nx, yb - ny), (xb + nx, yb + ny)], fill=c)

    def fill(op, a, flip, grow, c):
        def px(x):
            return x0 + (100 - x if flip else x) * k

        def py(y):
            return y0 + y * k
        if op == "ELL":
            rx, ry = a[2] * k + grow, a[3] * k + grow
            t = math.radians(2 * a[4]) * (-1 if flip else 1)
            pts = [(math.cos(i * math.pi / 24) * rx, math.sin(i * math.pi / 24) * ry) for i in range(48)]
            d.polygon([(px(a[0]) + u * math.cos(t) - v * math.sin(t), py(a[1]) + u * math.sin(t) + v * math.cos(t))
                       for u, v in pts], fill=c)
        elif op == "CAP":
            stroke(px(a[0]), py(a[1]), px(a[2]), py(a[3]), a[4] * k + grow, c)
        elif op in ("TRI", "QUAD"):
            pts = [(px(a[i]), py(a[i + 1])) for i in range(0, len(a), 2)]
            if grow:
                for p, q in zip(pts, pts[1:] + pts[:1]):
                    stroke(*p, *q, grow, c)
            else:
                d.polygon(pts, fill=c)
        elif op == "BOX":
            left = px(a[0] + a[2]) if flip else px(a[0])
            d.rounded_rectangle([left - grow, py(a[1]) - grow, left + a[2] * k + grow - 1, py(a[1] + a[3]) + grow - 1],
                                a[4] * k + (grow if a[4] else 0), fill=c)
        elif op == "ARC":
            r, a0, a1 = a[2] * k, math.radians(2 * a[3]), math.radians(2 * a[4])
            if a1 < a0:
                a1 += 2 * math.pi
            steps = 1 + int((a1 - a0) / 0.1)
            pts = [(px(a[0]) + math.cos(a0 + (a1 - a0) * i / steps) * r * (-1 if flip else 1),
                    py(a[1]) + math.sin(a0 + (a1 - a0) * i / steps) * r) for i in range(steps + 1)]
            for p, q in zip(pts, pts[1:]):
                stroke(*p, *q, a[5] * k + grow, c)

    for op, flags, a in shapes:
        name = COLOURS[flags & 0x3F]
        c = ink if name == "INK" else ground if name == "GROUND" else RGB[flags & 0x3F]
        for flip in ((False, True) if flags & 0x80 else (False,)):
            if not flags & 0x40:
                fill(op, a, flip, INK_W * k, ink)
            fill(op, a, flip, 0, c)


def picture(data, size, ink, ground, upto=None, scale=1, smooth=1):
    """A picture on its ground, `size` canvas pixels square; the first `upto`
    parts of it. `smooth` 1 is the hard edge of a board's panel."""
    s = scale * smooth
    im = Image.new("RGB", (size * s, size * s), ground)
    for part in parts(data)[0][:upto]:
        draw(ImageDraw.Draw(im), (4, 4, size - 8), part, ink, ground, s)
    return im if smooth == 1 else im.resize((size * scale, size * scale), Image.LANCZOS)


GROUNDS = {"dark": ((16, 18, 24), (30, 34, 46), (236, 238, 244)),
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
            most = max(len(parts(table[c])[0]) for c in chosen)
            cells = [picture(table[c], 112, ink, ground, n + 1, 2, 3) for c in chosen for n in range(most)]
            grid(cells, most, bg).save(out / ("parts-%s.png" % name))
            continue
        grid([picture(v, 112, ink, ground).resize((224, 224), 0) for v in table.values()], 4, bg).save(
            out / ("console-%s.png" % name))
        grid([picture(v, 112, ink, ground, None, 3, 3) for v in table.values()], 4, bg).save(
            out / ("television-%s.png" % name))


if __name__ == "__main__":
    main()
