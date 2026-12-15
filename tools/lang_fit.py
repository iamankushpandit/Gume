# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How wide a translation is on a board, and where it has to fit.

Reads the tables tools/gen_lang.py wrote (src/ui/LangStrings.cpp and
LangGlyphs.cpp), so it measures exactly the characters the panel will draw --
Hindi's shapes included -- and needs neither a font nor a compiler. The panel
driver's own letters are the two width tables below, copied from TFT_eSPI
2.5.43 (Fonts/Font16.c and Font32rle.c).

A limit is only stated where the source fixes one: a launcher tile, the top
bar, a button whose rectangle is written down. Everywhere else the PC build
says what it cut, with BRAINO_FIT_LOG=1 (host/CLAUDE.md).

Standard library only.
"""

import os
import re

import lang_catalog as catalog

FONT2 = (
    6, 3, 4, 9, 8, 9, 9, 3, 7, 7, 8, 6, 3, 6, 5, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 3, 3, 6, 6, 6, 8,
    9, 8, 8, 8, 8, 8, 8, 8, 8, 4, 8, 8, 7, 10, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 10, 8, 8, 8, 4, 7, 4, 7, 9,
    4, 7, 7, 7, 7, 7, 6, 7, 7, 4, 5, 6, 4, 8, 7, 8,
    7, 8, 6, 6, 5, 7, 8, 8, 6, 7, 7, 5, 3, 5, 8, 6)
FONT4 = (
    5, 8, 8, 19, 14, 21, 17, 6, 8, 8, 12, 10, 7, 8, 7, 8,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 7, 7, 14, 9, 14, 13,
    25, 16, 17, 18, 18, 16, 15, 19, 18, 6, 13, 17, 13, 21, 18, 19,
    16, 19, 17, 16, 14, 18, 15, 23, 15, 16, 16, 9, 13, 9, 12, 13,
    9, 14, 15, 13, 15, 14, 8, 15, 15, 6, 6, 12, 6, 22, 15, 15,
    15, 15, 8, 12, 7, 14, 12, 18, 13, 13, 12, 13, 13, 13, 15, 1)
PRIVATE = 0xE000


def panel_width(code, font):
    if font == 1:
        return 6
    return (FONT2 if font == 2 else FONT4)[code - 32] if 32 <= code < 128 else 0


def _read(name):
    with open(os.path.join(catalog.ROOT, "src", "ui", name), encoding="utf-8") as handle:
        return handle.read()


def _numbers(text, name):
    body = re.search(r"\b%s\[[^\]]*\] = \{(.*?)\};" % name, text, re.S).group(1)
    return [int(n, 0) for n in re.findall(r"0x[0-9a-f]+|\d+", body)]


class Tables:
    """The generated strings and glyph widths."""

    def __init__(self):
        strings, glyphs = _read("LangStrings.cpp"), _read("LangGlyphs.cpp")
        self.digests = [re.search(r"Inputs: (\w+)", t).group(1) for t in (strings, glyphs)]
        self.hashes = _numbers(strings, "LANG_HASHES")
        self.codes = {c: i for i, c in enumerate(_numbers(glyphs, "LANG_CODES"))}
        self.glyphs = {}
        for font in (1, 2, 4):
            body = re.search(r"FONT_%d\[\] = \{(.*?)\n\};" % font, glyphs, re.S).group(1)
            self.glyphs[font] = [
                (int(m.group(1)), m.group(2)) for m in re.finditer(
                    r"\{\d+,\d+,\d+,-?\d+,-?\d+,(\d+),(0|'.')\}", body)]
        self.pages, self.pools = {}, {}
        for code, _ in catalog.LANGUAGES:
            self.pages[code] = _numbers(strings, "PAGE_%s" % code.upper())
            body = re.search(r"POOL_%s\[\] =\n(.*?)\n    ;" % code.upper(), strings, re.S).group(1)
            pool = []
            for line in body.split("\n"):
                literal = re.match(r'\s*("(?:\\.|[^"\\])*") // ', line).group(1)
                pool.append(self._bytes(literal)[:-1])
            self.pools[code] = dict(zip(self.hashes, pool))

    @staticmethod
    def _bytes(literal):
        out = bytearray()
        for m in re.finditer(r"\\([0-7]{3})|\\(.)|([^\\])", literal[1:-1]):
            out.append(int(m.group(1), 8) if m.group(1) else ord(m.group(2) or m.group(3)))
        return bytes(out)

    def decode(self, code, data):
        """The bytes as LangText::next() reads them."""
        out, i = [], 0
        while i < len(data):
            b = data[i]
            if b < 0x80:
                out.append(b)
                i += 1
            elif b < 0xC0:
                out.append(self.pages[code][b & 0x3F])
                i += 1
            elif b >= 0xF8:
                out.append(PRIVATE + ((b & 7) << 6 | data[i + 1] & 0x3F))
                i += 2
            else:
                n = 2 if b < 0xE0 else 3
                out.append(ord(data[i:i + n].decode("utf-8")))
                i += n
        return out

    def text(self, code, key):
        """A translation's characters, or the English's where it has none."""
        data = self.pools[code].get(catalog.hash_of(*key), b"")
        return self.decode(code, data) if data else [ord(c) for c in key[1]]

    def width(self, codes, font):
        total = 0
        for c in codes:
            if c < 0x80:
                total += panel_width(c, font)
                continue
            at = len(self.codes) + c - PRIVATE if c >= PRIVATE else self.codes[c]
            advance, alias = self.glyphs[font][at]
            total += panel_width(ord(alias[1]), font) if alias != "0" else advance
        return total

    def lines(self, codes, font, room):
        """How many lines of `room` pixels word wrapping needs."""
        count = 0
        for part in _split(codes, 10):
            line = []
            count += 1
            for word in _split(part, 32):
                longer = line + [32] + word if line else word
                if line and self.width(longer, font) > room:
                    count += 1
                    longer = word
                line = longer
        return count


def _split(codes, at):
    out = [[]]
    for c in codes:
        if c == at:
            out.append([])
        else:
            out[-1].append(c)
    return out


# ---- where a string has to fit ---------------------------------------------

class Limit:
    """`font` and `room` pixels, on `lines` lines. The narrowest place it is
    drawn, on the smallest panel there is: 320x240, or 240x320 held upright."""

    def __init__(self, where, font, room, lines=1):
        self.where, self.font, self.room, self.lines = where, font, room, lines


# A third of the Settings screen, less the button's edges; a half of it; the
# whole width. SettingsPanels.cpp, gridThird(), gridCell() and gridWide().
THIRD, HALF, WIDE = 90, 136, 296

NAMED = {}


def named(where, font, room, *strings):
    for s in strings:
        NAMED.setdefault(("", s), []).append(Limit(where, font, room))


def limits():
    """{key: [Limit]} for every string whose place is known."""
    import app_registry_parser as registry
    out = {k: list(v) for k, v in NAMED.items()}

    def add(text, *where):
        if text:
            out.setdefault(("", text), []).append(Limit(*where))

    apps = registry.playable_apps()
    for app in apps + registry.system_apps():
        add(app.title, "a launcher tile", 2, 78)
        add(app.title, "the splash", 4, 300)
        add(app.subtitle, "a launcher tile held upright", 1, 85, 2)
        add(app.subtitle, "the splash", 2, 300)
    for app in apps:
        add(app.screen_title or app.title, "the top bar", 2, 121)
        add(app.blurb, "About and Nearby", 1, 292)
    return out


def misfits(tables, code, keys):
    """[(key, limit, width, the English's width)] for what does not fit. A
    string whose English is cut there too is the screen's business, and is
    left out."""
    found = []
    for key, places in limits().items():
        if key not in keys:
            continue
        codes = tables.text(code, key)
        english = [ord(c) for c in key[1]]
        for limit in places:
            def bad(text):
                if limit.lines > 1:
                    return tables.lines(text, limit.font, limit.room) > limit.lines
                return max(tables.width(p, limit.font) for p in _split(text, 10)) > limit.room
            if bad(codes) and not bad(english):
                found.append((key, limit, tables.width(codes, limit.font),
                              tables.width(english, limit.font)))
    return found
