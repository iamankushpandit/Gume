# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The sixteen colours of a game, in the schema's order, which is their number
in the pack. A picture's grid writes them 1 to f; "." is nothing drawn."""

from .shape import SCHEMA

NAMES = tuple(SCHEMA["$defs"]["colour"]["enum"])
# As the console draws them: BGE_COLOURS in wasm/engine/pack.h, sixteen bits
# made eight a part. The page's swatches (web/page.json) are these too.
RGB = dict(zip(NAMES, (
    (16, 24, 57), (24, 24, 41), (255, 255, 255), (255, 214, 0), (255, 149, 24), (230, 56, 57),
    (255, 141, 189), (156, 85, 205), (74, 80, 164), (41, 117, 222), (123, 210, 246), (24, 165, 156),
    (57, 178, 90), (32, 149, 65), (238, 222, 180), (156, 157, 164))))


def _light(name):
    def one(v):
        v /= 255
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = (one(v) for v in RGB[name])
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    """WCAG's contrast of two of the colours, 1 to 21."""
    hi, lo = sorted((_light(a), _light(b)), reverse=True)
    return (hi + 0.05) / (lo + 0.05)
