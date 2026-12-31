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


def sheet(out, names=None, zoom=5):
    """Every picture with its name, for a person to look at. Needs Pillow."""
    from PIL import Image, ImageDraw
    from . import colours
    names = names or sorted(LIBRARY)
    cols, cell = 12, (16 * zoom + 24, 16 * zoom + 26)
    im = Image.new("RGB", (cols * cell[0], -(-len(names) // cols) * cell[1]), colours.RGB["night"])
    draw = ImageDraw.Draw(im)
    for i, name in enumerate(names):
        x, y = i % cols * cell[0] + 12, i // cols * cell[1] + 6
        for j, row in enumerate(LIBRARY[name]["grid"]):
            for k, c in enumerate(row):
                if c != ".":
                    draw.rectangle((x + k * zoom, y + j * zoom, x + (k + 1) * zoom - 1, y + (j + 1) * zoom - 1),
                                   fill=colours.RGB[colours.NAMES[int(c, 16)]])
        draw.text((x, y + 16 * zoom + 3), name.replace("_", " "), fill=(200, 206, 224))
    im.save(out)
