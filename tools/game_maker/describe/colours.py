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
RGB = dict(zip(NAMES, (
    (22, 26, 58), (18, 20, 26), (250, 250, 250), (255, 214, 0), (244, 142, 44), (226, 60, 54), (248, 160, 176),
    (146, 84, 186), (72, 80, 190), (52, 120, 216), (140, 200, 244), (31, 165, 160), (47, 158, 80), (164, 212, 72),
    (214, 172, 116), (160, 166, 176))))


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
