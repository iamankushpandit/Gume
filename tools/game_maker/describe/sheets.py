# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Sheets to look at, for whoever changes a letter or a picture:

    python -m describe.sheets letters <out.png>      (in tools/game_maker)
    python -m describe.sheets pictures <out.png>

Needs Pillow, which only this file does: nothing the maker runs imports it.
"""

import sys

from . import strokes


def letters(out):
    from PIL import Image, ImageDraw
    rows = [("cursive", list("abcdefghijklmnopqrstuvwxyz") + list("éèêàçîôùœ")),
            ("cursive", [c for c in strokes.letters("cursive") if ord(c) > 127]),
            ("print", [c for c in strokes.letters("print") if ord(c) > 127]),
            ("hindi", strokes.letters("hindi"))]
    cols, cell = 12, (150, 120)
    height = sum(-(-len(r) // cols) for _h, r in rows) * cell[1]
    im = Image.new("RGB", (cols * cell[0], height), (22, 26, 58))
    draw, top = ImageDraw.Draw(im), 0
    inks = [(255, 214, 0), (140, 200, 244), (248, 160, 176), (164, 212, 72), (250, 250, 250), (244, 142, 44)]
    for hand, chosen in rows:
        w, h = strokes.BOX[hand]
        k = min((cell[0] - 12) / w, (cell[1] - 12) / h)
        for i, c in enumerate(chosen):
            x, y = i % cols * cell[0] + 6, top + i // cols * cell[1] + 6
            draw.rectangle((x - 3, y - 3, x + w * k + 3, y + h * k + 3), outline=(60, 66, 110))
            for n, s in enumerate(strokes.glyph(hand, c)):
                draw.line([(x + a * k, y + b * k) for a, b in s], fill=inks[n % len(inks)], width=3)
                a, b = x + s[0][0] * k, y + s[0][1] * k          # where the hand sets off
                draw.ellipse((a - 3, b - 3, a + 3, b + 3), fill=inks[n % len(inks)])
        top += -(-len(chosen) // cols) * cell[1]
    im.save(out)


def main():
    what, out = sys.argv[1], sys.argv[2]
    if what == "letters":
        letters(out)
    else:
        from . import pictures
        pictures.sheet(out)


if __name__ == "__main__":
    main()
