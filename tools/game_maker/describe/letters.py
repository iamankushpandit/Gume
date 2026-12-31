# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The letters a game may use, and how the pack writes them (wasm/engine/pack.h).

ASCII is itself. An accented letter is a mark's byte and its plain letter, and
two letters written as one are 0x87 and both. The signs that open an
exclamation and a question in Spanish are 0x88 and 0x89. The bytes from 1 on are the live
numbers of a page (SLOTS); {title} is put in as the game is packed.
"""

import unicodedata

ACCENTED = ("àáâãäå" "æç" "èéêë" "ìíîï" "ñ" "òóôõö" "ùúûü" "ýÿ" "œ"
            "ÀÁÂÃÄÅ" "ÆÇ" "ÈÉÊË" "ÌÍÎÏ" "Ñ" "ÒÓÔÕÖ" "ÙÚÛÜ" "ÝŸ" "Œ")
SLOTS = ("score", "goal", "lives", "stage", "best", "time", "n", "of", "it")
TITLE = "title"
PLAIN = frozenset(chr(c) for c in range(32, 127))
# How long each live number can get on a page.
ROOM = {"score": 3, "goal": 2, "lives": 1, "stage": 1, "best": 3, "time": 3, "n": 2, "of": 2, "it": 0}
MARKS = {"\u0301": 0x80, "\u0300": 0x81, "\u0302": 0x82, "\u0308": 0x83, "\u0303": 0x84, "\u0327": 0x85, "\u030a": 0x86}
JOINED = {"œ": b"\x87oe", "Œ": b"\x87OE", "æ": b"\x87ae", "Æ": b"\x87AE"}
SIGNS = {"¡": b"\x88", "¿": b"\x89"}      # each a letter of its own, not a mark
# What a person's keyboard or a model writes for a letter that is here.
SAME = {"’": "'", "‘": "'", "“": '"', "”": '"', "–": "-", "—": "-", "…": "...", " ": " ", " ": " ",
        "×": "x", "÷": "/", "−": "-", "ß": "ss"}


def allowed(letters):
    return PLAIN | frozenset(ACCENTED) | frozenset(SIGNS) if letters == "latin" else PLAIN


def tidy(text):
    """`text` with typographer's marks as the ones here, and single spaces."""
    text = unicodedata.normalize("NFC", text)
    return " ".join("".join(SAME.get(c, c) for c in text).split())


def strange(text, letters):
    """The letters of `text` a game cannot show, each once."""
    ok = allowed(letters)
    return "".join(dict.fromkeys(c for c in text if c not in ok))


def writing(text):
    """Whose letters `text` has that are not ours: "Hindi", "Greek", "Cyrillic"; None if there are none."""
    for c in text:
        if c.isalpha() and ord(c) > 0x24F:
            name = unicodedata.name(c, "OTHER").split()[0]
            if name != "LATIN":
                return {"DEVANAGARI": "Hindi", "CJK": "Chinese", "HIRAGANA": "Japanese", "KATAKANA": "Japanese", "HANGUL": "Korean"}.get(name, name.title())
    return None


def encode(text, title="", live=True):
    """A string as the pack holds it; `live`: a page's, where {score} is a number."""
    out = bytearray()
    text = text.replace("{%s}" % TITLE, title) if live else text
    while text:
        for n, slot in enumerate(SLOTS, 1):
            if live and text.startswith("{%s}" % slot):
                out.append(n)
                text = text[len(slot) + 2:]
                break
        else:
            c = unicodedata.normalize("NFD", text[0])
            out += JOINED.get(c) or SIGNS.get(c) or (bytes([MARKS[c[1]]]) if len(c) > 1 else b"") + c[0].encode("ascii")
            text = text[1:]
    return bytes(out)
