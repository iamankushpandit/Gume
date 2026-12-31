# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The picture library: pictures.json, made by draw.py. Each picture is
sixteen rows of sixteen colours, with the words a person might ask for it by.
"""

import json
import re
from pathlib import Path

LIBRARY = json.loads(Path(__file__).with_name("pictures.json").read_text(encoding="utf-8"))
_ASKED = {w: name for name, p in LIBRARY.items() for w in [name.replace("_", " ")] + p["words"]}


def grid(game, name):
    """The sixteen rows of a picture of a game."""
    what = game["pictures"][name]
    return LIBRARY[what["library"]]["grid"] if "library" in what else what["grid"]


def _one(word):
    """A word said of several, said of one: "clouds", "foxes", "berries"."""
    yield word
    if word.endswith("ies"):
        yield word[:-3] + "y"
    if word.endswith("ves"):
        yield word[:-3] + "f"
    if word.endswith("es"):
        yield word[:-2]
    if word.endswith("s"):
        yield word[:-1]


def find(words):
    """The library's picture for what a person calls a thing ("the little
    dragon", "rain clouds"), or None: the most words that fit, the last first."""
    said = re.findall(r"[^\W\d_]+", words.lower())
    for long in range(min(3, len(said)), 0, -1):
        for at in range(len(said) - long, -1, -1):
            for last in _one(said[at + long - 1]):
                got = _ASKED.get(" ".join(said[at:at + long - 1] + [last]))
                if got:
                    return got
    return None


def sheet(out, names=None):
    """Every picture with its name, sorted, for a person to look at: as small
    as a thing in a game is, as large as a player, and three times that. Needs Pillow."""
    from PIL import Image, ImageDraw, ImageFont
    from . import colours
    names = sorted(names or LIBRARY)
    cols, cell, sizes = 8, (188, 128), ((1, 6, 6), (2, 6, 32), (6, 50, 6))
    im = Image.new("RGB", (cols * cell[0], -(-len(names) // cols) * cell[1]), colours.RGB["night"])
    draw, font = ImageDraw.Draw(im), ImageFont.load_default(14)
    for i, name in enumerate(names):
        left, top = i % cols * cell[0], i // cols * cell[1]
        for zoom, x, y in sizes:
            for r, row in enumerate(LIBRARY[name]["grid"]):
                for c, colour in enumerate(row):
                    if colour != ".":
                        a, b = left + x + c * zoom, top + y + r * zoom
                        draw.rectangle((a, b, a + zoom - 1, b + zoom - 1), fill=colours.RGB[colours.NAMES[int(colour, 16)]])
        draw.text((left + 50, top + 105), name.replace("_", " "), fill=(250, 250, 250), font=font)
    im.save(out)
