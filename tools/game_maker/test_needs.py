# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for needs.py: python tools/game_maker/test_needs.py

What a game can need is read from the firmware's own files. These hold the
reading to them: a need added to the firmware that the maker has no question
for fails here, as does a console table that stops parsing.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import needs  # noqa: E402


def test_every_word_has_a_bit_and_a_question():
    listed = needs.all_needs()
    assert len(listed) >= 7
    for n in listed:
        assert n["bit"] and n["question"] and n["example"] and n["label"], n
    assert [n["word"] for n in listed] == [word for word, _bit in needs.words()]


def test_the_firmware_words():
    words = dict(needs.words())
    for word in ("drawing", "dragging", "quick-taps", "typing", "colour", "fast-screen", "nearby"):
        assert word in words, word
    bits = needs.bits()
    assert words["drawing"] == "DRAWING" and words["quick-taps"] == "QUICK_TAPS"
    assert bits["DRAWING"] != bits["NEARBY"]
    assert bits["ALL"] & bits["DRAWING"] and bits["ALL"] & bits["FAST_SCREEN"]


def test_nearby_never_dims():
    need, better = needs.split(["drawing", "nearby"])
    assert need == ["drawing"] and better == ["nearby"]
    for row in needs.who_plays(["nearby"])["kinds"]:
        assert row["plays"], row


def test_nothing_needed_plays_everywhere():
    res = needs.who_plays([])
    assert res["kinds"] and res["consoles"]
    assert all(r["plays"] for r in res["kinds"] + res["consoles"])


def test_kinds_are_the_firmware_table():
    kinds = dict(needs.platforms())
    assert "A touchscreen console" in kinds
    assert kinds["A touchscreen console"] & needs.bits()["ALL"] == needs.bits()["ALL"]
    assert len(kinds) >= 3


def test_a_console_without_drawing_dims_a_drawing_game():
    by_name = {c["name"]: c for c in needs.consoles()}
    handheld = by_name["Anbernic RG40XX V"]
    assert not needs.plays(handheld["gives"], needs.mask(["drawing"]))
    assert needs.missing(handheld["gives"], needs.mask(["drawing"])) == ["Drawing with a finger"]
    assert needs.plays(needs.bits()["ALL"], needs.mask(["drawing", "typing", "colour"]))


def test_every_profile_says_how_it_takes_cards():
    for c in needs.consoles():
        assert c["cards"] in ("watch", "start", "none"), c
        assert c["file"].startswith("host/consoles/") and c["display"], c


def test_an_unknown_word_is_refused():
    try:
        needs.mask(["flying"])
    except needs.NeedsError:
        return
    raise AssertionError("an unknown need was accepted")


if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
