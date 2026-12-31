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
# As the engine draws them: BGE_COLOURS of wasm/engine/pack.h. The page's
# swatches (web/page.json) are these too, and test_describe.py holds all three
# equal. Of the two greens "leaf" is the darker.
RGB = {name: ((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31) for name, v in zip(NAMES, (
    0x10C7, 0x18C5, 0xFFFF, 0xFEA0, 0xFCA3, 0xE1C7, 0xFC77, 0x9AB9, 0x4A94, 0x2BBB, 0x7E9E, 0x1D33, 0x3D8B, 0x24A8, 0xEEF6,
    0x9CF4))}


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
