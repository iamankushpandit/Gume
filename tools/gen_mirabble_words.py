#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""
Generate src/games/MirabbleWordTable.cpp for Braino!.

Mirabble's word list: the words the console knows, which is what it checks a
play against and what the computer player builds its plays from.

The words are ENABLE, the public-domain word-game list, cut to two to eight
letters: tools/third_party/wordlist/words-2-8.txt, about 80,000 words (see the
README beside it). The game's first list was some 1,800 everyday words written
out here by hand, and it was far too short -- CLUE, GLUE, TRUE and SUE were
not on it, so a player making them was asked "Sure?" as though they had made
a typo. Before the game was released the owner chose the whole list,
unfiltered, for the player and the computer alike (2026-12-01).

THE PACKING. 80,000 words as plain letters would be over half a megabyte, so
the table is bits, read by MirabbleRules.cpp:

  - One block per word length, 2..8, each sorted; a word's index in the whole
    list is shortest first, then alphabetical.
  - Each block is cut into buckets of BUCKET words. The first word of a
    bucket is its letters, 5 bits each (A = 0). Every other word is 3 bits
    saying how many letters it shares with the word before -- at most seven,
    since no two words are the same and none is longer than eight -- then its
    remaining letters, 5 bits each. That is front coding.
  - BUCKET_START gives each bucket's first bit, so a lookup binary-searches
    the buckets of its length by their first words and then reads at most one
    bucket; and the buckets are written one after another, so the computer can
    read the whole list in order without ever going back to the index.
  - Bits are most significant first within each byte.

    python tools/gen_mirabble_words.py          # writes the table
    python tools/gen_mirabble_words.py --check  # fails if it is out of date
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_licenses import header_for  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "tools" / "third_party" / "wordlist" / "words-2-8.txt"
OUT = ROOT / "src" / "games" / "MirabbleWordTable.cpp"

MIN_LEN = 2
# The longest word the table holds. The board is eleven across; words of nine
# to eleven letters would more than double the table for plays that almost
# never happen, so a longer word is played with "Sure?" instead.
MAX_LEN = 8
BUCKET = 32
PREFIX_BITS = 3
LETTER_BITS = 5


def load() -> list[str]:
    words = [w.strip() for w in SOURCE.read_text(encoding="ascii").splitlines() if w.strip()]
    bad = [w for w in words if not (w.isalpha() and w.islower() and w.isascii())]
    if bad:
        raise SystemExit(f"{SOURCE.name}: not a lower-case word: {bad[:10]}")
    if len(set(words)) != len(words):
        raise SystemExit(f"{SOURCE.name}: a word appears twice")
    return sorted(w.upper() for w in words if MIN_LEN <= len(w) <= MAX_LEN)


class BitWriter:
    def __init__(self) -> None:
        self.bits: list[int] = []

    def put(self, value: int, n: int) -> None:
        for i in range(n - 1, -1, -1):
            self.bits.append((value >> i) & 1)

    def bytes(self) -> bytes:
        out = bytearray()
        for i in range(0, len(self.bits), 8):
            chunk = self.bits[i:i + 8] + [0] * (8 - len(self.bits[i:i + 8]))
            out.append(int("".join(map(str, chunk)), 2))
        return bytes(out)


def pack(words: list[str]):
    by_len: dict[int, list[str]] = {n: [] for n in range(MAX_LEN + 1)}
    for w in words:
        by_len[len(w)].append(w)
    bw = BitWriter()
    starts: list[int] = []
    first_bucket = [0] * (MAX_LEN + 2)
    for n in range(MIN_LEN, MAX_LEN + 1):
        first_bucket[n] = len(starts)
        prev = ""
        for i, w in enumerate(by_len[n]):
            if i % BUCKET == 0:
                starts.append(len(bw.bits))
                shared = 0
            else:
                shared = 0
                while shared < n and prev[shared] == w[shared]:
                    shared += 1
                assert shared < n and shared < (1 << PREFIX_BITS)
                bw.put(shared, PREFIX_BITS)
            for ch in w[shared:]:
                bw.put(ord(ch) - ord("A"), LETTER_BITS)
            prev = w
    first_bucket[MAX_LEN + 1] = len(starts)
    for n in range(0, MIN_LEN):
        first_bucket[n] = 0
    assert len(starts) < 65536, "bucket numbers are 16-bit"
    return by_len, bw.bytes(), len(bw.bits), starts, first_bucket


def render(words: list[str]) -> str:
    by_len, data, nbits, starts, first_bucket = pack(words)
    out = [header_for(".cpp")]
    out.append("// GENERATED by tools/gen_mirabble_words.py -- edit the script or the list, not this file.\n")
    out.append("//\n// Mirabble's word list: ENABLE (public domain), two to eight letters,\n")
    out.append(f"// {len(words)} words front-coded into {len(data)} bytes. Read by Mb::isWord(),\n")
    out.append("// Mb::wordAt() and Mb::WordCursor (MirabbleWords.h); the packing is\n")
    out.append("// described in the generator.\n\n")
    out.append('#include "MirabbleWords.h"\n\nnamespace Mb {\n\n')
    out.append(f"const uint8_t WORD_BITS[{len(data)}] = {{\n")
    for i in range(0, len(data), 20):
        out.append("    " + ",".join(str(b) for b in data[i:i + 20]) + ",\n")
    out.append("};\n\n")
    out.append(f"const uint32_t BUCKET_START[{len(starts)}] = {{\n")
    for i in range(0, len(starts), 10):
        out.append("    " + ",".join(str(s) for s in starts[i:i + 10]) + ",\n")
    out.append("};\n\n")
    out.append("const uint16_t FIRST_BUCKET_BY_LEN[MAX_WORD_LEN + 2] = {\n    ")
    out.append(", ".join(str(b) for b in first_bucket) + ",\n};\n\n")
    out.append("const uint16_t WORD_COUNT_BY_LEN[MAX_WORD_LEN + 1] = {\n    ")
    out.append(", ".join(str(len(by_len[n])) for n in range(MAX_LEN + 1)) + ",\n};\n\n")
    out.append(f"const uint32_t WORD_COUNT = {len(words)};\n")
    out.append(f"const uint32_t WORD_BIT_COUNT = {nbits};\n\n}}   // namespace Mb\n")
    return "".join(out)


def main() -> int:
    words = load()
    text = render(words)
    if "--check" in sys.argv:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print(f"{OUT.relative_to(ROOT)} is out of date: run tools/gen_mirabble_words.py")
            return 1
        print(f"{OUT.relative_to(ROOT)}: up to date ({len(words)} words)")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}: {len(words)} words")
    return 0


if __name__ == "__main__":
    sys.exit(main())
