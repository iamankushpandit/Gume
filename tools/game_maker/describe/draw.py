# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Makes pictures.json, the game maker's picture library:

    python -m describe.draw              (in tools/game_maker; needs Pillow)

The drawings are Word Search's own (src/games/WordPictures*.h) and, in the same
words, the ones in pictures_more.txt that games need and Word Search does not
have. Here they become sixteen rows of sixteen colours: every dot takes the
colour that most of it is covered with, so nothing is blurred. Look at the
sheet afterwards: python -m describe.sheets pictures <out.png>.
"""

import json
import math
import re
import sys
from collections import Counter
from pathlib import Path

from . import ROOT, colours

sys.path.append(str(ROOT / "tools"))
import word_pictures as wp  # noqa: E402  (tools/word_pictures.py; path set just above)

HERE = Path(__file__).parent
SIDE, FINE, THIN = 16, 6, 2.4
# Word Search's colours as the sixteen of a game.
AS = {"INK": "ink", "GROUND": None, "WHITE": "white", "BLACK": "ink", "GREY": "grey", "DGREY": "indigo", "RED": "red",
      "DRED": "red", "PINK": "pink", "ORANGE": "orange", "YELLOW": "sun", "GOLD": "orange", "GREEN": "green",
      "DGREEN": "green", "LIME": "leaf", "BLUE": "blue", "SKY": "sky", "NAVY": "indigo", "PURPLE": "violet",
      "BROWN": "orange", "DBROWN": "ink", "TAN": "sand", "CREAM": "white", "SKIN": "sand", "DSKIN": "orange"}


def grid(data, edge=2.6):
    """A drawing as sixteen rows: "." for nothing, 1 to f for a colour."""
    shapes = wp.shapes(data, False)
    boxes = []
    for op, flags, a in shapes:
        l, t, r, b = wp._box(op, a)
        if flags & 0x80:
            l, r = min(l, 100 - r), max(r, 100 - l)
        boxes.append((l, t, r, b))
    l, t = min(b[0] for b in boxes), min(b[1] for b in boxes)
    r, b = max(b[2] for b in boxes), max(b[3] for b in boxes)
    n = SIDE * FINE
    step = max(r - l, b - t) / (n - 2 * FINE * 0.5)
    x0, y0 = (l + r) / 2 - n * step / 2, (t + b) / 2 - n * step / 2
    dots = [[None] * n for _ in range(n)]
    for op, flags, a in shapes:
        colour, inked = AS[wp.COLOURS[flags & 0x3F]], not flags & 0x40
        if op in ("CAP", "ARC"):              # a line thinner than a dot would fall between the dots
            a = list(a[:-1]) + [max(a[-1], THIN)]
        l, t, r, b = wp._box(op, a)
        for flip in ((False, True) if flags & 0x80 else (False,)):
            for j in range(n):
                y = y0 + (j + 0.5) * step
                if t - edge <= y <= b + edge:
                    for i in range(n):
                        x = x0 + (i + 0.5) * step
                        x = 100 - x if flip else x
                        if l - edge <= x <= r + edge:
                            d = wp._from(op, a, x, y)
                            if d <= 0:
                                dots[j][i] = colour
                            elif inked and d <= edge:
                                dots[j][i] = "ink"
    rows = []
    for j in range(SIDE):
        row = ""
        for i in range(SIDE):
            c = Counter(dots[j * FINE + v][i * FINE + u] for v in range(FINE) for u in range(FINE))
            most = c.most_common(1)[0][0]
            if most is None and sum(k for q, k in c.items() if q) >= FINE * FINE * 0.42:
                most = Counter({q: k for q, k in c.items() if q}).most_common(1)[0][0]
            row += "." if most is None else "%x" % colours.NAMES.index(most)
        rows.append(row)
    return rows


def more():
    """{name: (words, bytes)} of pictures_more.txt."""
    out, text = {}, (HERE / "pictures_more.txt").read_text(encoding="utf-8")
    text = re.sub(r"^#.*$", "", text, flags=re.M)
    for name, words, body in re.findall(r"^(\w+)((?: *, *[\w ]+)*):\n((?:[ \t]+.*\n?)+)", text, re.M):
        data = []
        for item in body.replace("\n", ",").split(","):
            if item.strip():
                data.append(sum(int(t) if t.strip().isdigit() else wp._KNOWN[t.strip()] for t in item.split("|")))
        out[name] = ([w.strip() for w in words.split(",") if w.strip()], data + [wp.OPS.index("END")])
    return out


def dots():
    """{name: (words, rows)} of pictures_dots.txt; rows is None for one left out."""
    out, name = {}, None
    for line in (HERE / "pictures_dots.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith("#") or not line.strip():
            continue
        if ":" in line:
            said, rest = line.split(":")
            name, *words = [w.strip() for w in said.split(",")]
            out[name] = (words, None if rest.strip() == "-" else [])
        else:
            if len(line) != SIDE:
                raise ValueError("%s has a row of %d dots: %s" % (name, len(line), line))
            out[name][1].append(line)
    return {n: (words, rows and _inked(rows)) for n, (words, rows) in out.items()}


def _inked(rows):
    """In the middle from top to bottom, with ink in every empty dot beside a colour."""
    rows = [r for r in rows if set(r) != {"."}]
    if len(rows) > SIDE:
        raise ValueError("more than %d rows" % SIDE)
    above = (SIDE - len(rows)) // 2
    rows = ["." * SIDE] * above + rows + ["." * SIDE] * (SIDE - len(rows) - above)

    def by(x, y):
        return any(0 <= a < SIDE and 0 <= b < SIDE and rows[b][a] not in ".1"
                   for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)))
    return ["".join("1" if c == "." and by(x, y) else c for x, c in enumerate(r)) for y, r in enumerate(rows)]


# down: stripes beside each other; across: over each other; disc and cross: the ground, then the sign.
FLAGS = {"france": "down 992255", "italy": "down cc2255", "ireland": "down cc2244", "belgium": "down 113355", "nigeria": "down cc22cc",
         "peru": "down 552255", "germany": "across 1115553333", "austria": "across 5552222555", "hungary": "across 5552222ccc",
         "poland": "across 2222255555", "ukraine": "across 9999933333", "colombia": "across 3333399555",
         "thailand": "across 5528888255", "japan": "disc 25", "bangladesh": "disc c5", "sweden": "cross 93", "finland": "cross 29",
         "denmark": "cross 52", "switzerland": "plus 52"}


def flags():
    """{name: rows} of the flags that sixteen dots can show truly."""
    def dot(kind, c, x, y):
        if kind == "down":
            return c[x // 5 * 2]
        if kind == "across":
            return c[y]
        if kind == "disc":
            return c[(x - 7) ** 2 + (y - 4.5) ** 2 < 12.2]
        if kind == "cross":
            return c[x in (4, 5) or y in (4, 5)]
        return c[(x in (4, 5) and 1 < y < 8) or (y in (4, 5) and 1 < x < 8)]
    out = {}
    for name, spec in FLAGS.items():
        kind, c = spec.split()
        wide = 10 if kind == "plus" else 15
        out["flag_" + name] = ["".join(dot(kind, c, x, y) for x in range(wide)).center(SIDE, ".") for y in range(10)]
    return out


def clocks():
    """{name: rows}: a clock at each full hour, the long hand up, the short one red."""
    out = {}
    for hour in range(1, 13):
        face = [["."] * SIDE for _ in range(SIDE)]
        for y in range(15):
            for x in range(15):
                far = (x - 7) ** 2 + (y - 7) ** 2
                if far < 57:
                    face[y][x] = "9" if far > 38 else "2"
        for y in range(2, 8):
            face[y][7] = "1"
        a = math.radians(30 * hour)
        for i in range(4, 14 if hour == 12 else 20):      # at twelve both show
            face[round(7 - math.cos(a) * i / 4)][round(7 + math.sin(a) * i / 4)] = "5"
        out["clock_%d" % hour] = ["".join(r) for r in face]
    return out


def library(only=None):
    """{name: {"words", "grid"}}, all of them or those named."""
    own, kept, named = more(), {}, {}
    for line in (HERE / "pictures_words.txt").read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.startswith("#"):
            word, said = line.split(":")
            named[word] = [w.strip() for w in said.split(",") if w.strip()]
    for word, data in wp.pictures().items():
        name, words = word.lower(), named.get(word.lower(), [])
        if words and words[0].startswith("="):
            name, words = words[0][1:], words[1:]
        if words != ["-"] and name not in own and (only is None or name in only):
            kept[name] = {"words": [w for w in words if w != name.replace("_", " ")], "grid": grid(data)}
    for name, (words, data) in own.items():
        if only is None or name in only:
            kept[name] = {"words": words, "grid": grid(data)}
    for name, rows in {**flags(), **clocks()}.items():
        if only is None or name in only:
            kept[name] = {"words": [], "grid": _inked(rows)}
    for name, (words, rows) in dots().items():
        if rows is None:
            kept.pop(name, None)
        elif only is None or name in only:
            kept[name] = {"words": words, "grid": rows}
    return kept


def main():
    kept = library()
    for name, p in kept.items():
        row = next((r for r in p["grid"] if re.search(r"(?<!\d)\d{1,3}(\.\d{1,3}){3}(?!\d)", r)), None)
        if row:
            raise SystemExit("%s: the row %s reads as an internet address, which check_identifiers.py refuses. Draw it otherwise." % (name, row))
    lines = ['%s: {"words": %s, "grid": [\n  %s]}' % (json.dumps(k), json.dumps(v["words"]), ",\n  ".join(
        json.dumps(v["grid"][i:i + 4])[1:-1] for i in range(0, SIDE, 4))) for k, v in sorted(kept.items())]
    (HERE / "pictures.json").write_text("{\n" + ",\n".join(lines) + "\n}\n", encoding="utf-8", newline="\n")
    print("%d pictures" % len(kept))


if __name__ == "__main__":
    main()
