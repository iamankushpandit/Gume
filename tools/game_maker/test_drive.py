# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for drive.py: python tools/game_maker/test_drive.py

Pure: no PC build is run. How each shape of console is held, and what is read
off a console to find a control and to tell whether a game answered. The runs
themselves, and the player a game is given to, are test_host.py's.
"""

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import drive   # noqa: E402
import host    # noqa: E402
import needs   # noqa: E402


# ---- how each console is held -----------------------------------------------

def test_every_shape_is_held_its_own_way():
    rows = host.shapes({"needs": []})
    by_key = {r["key"]: r for r in rows}
    touch = [r for r in rows if r["how"] == "touch"]
    assert touch and all(r["routes"] == ["taps"] for r in touch)
    # A board with keys beside its touch is tried with its keys as well.
    keyed = [r for r in rows if r["how"] == "keys"]
    assert keyed and all(r["routes"] == ["pad"] for r in keyed)
    assert any("Attaky-Core" in r["name"] for r in keyed)
    handheld = next(r for k, r in by_key.items() if k.startswith("anbernic-rg40xx-v-"))
    assert handheld["routes"] == ["pad"], handheld
    pis = [r for k, r in by_key.items() if k.startswith("raspberrypi-")]
    assert pis and all(r["how"] == "tv" and r["routes"] == ["remote"] for r in pis)
    for r in rows:
        assert r["held"], r


def test_a_drawing_game_is_drawn_with_a_phone_on_a_television():
    rows = host.shapes({"needs": ["drawing"]})
    pis = [r for r in rows if r["how"] == "tv"]
    assert pis and all(r["routes"] == ["remote", "phone-pad"] for r in pis)
    assert all(r["plays"] for r in pis)            # a Pi plays drawing: its phone is the finger
    pads = [r for r in rows if r["how"] == "pad" and r["profile"]]
    assert pads and not any(r["plays"] for r in pads)


def test_how_a_profile_is_held_comes_from_the_profile():
    for con in needs.consoles():
        how = drive.controls(con)
        if con["display"] == "hdmi":
            assert how == "tv" and con["controls"] == ["attached"], con
        else:
            assert how == "pad" and "dpad" in con["controls"], con


def test_unknown_holding_is_refused():
    try:
        drive.routes("telepathy", [])
    except ValueError:
        return
    raise AssertionError("an unknown way of holding a console was accepted")


# ---- the walk log and the selector ---------------------------------------------

WALK = ('[walk] {"screen":"Tap Square","slide":-1,"stage":0,"sel":2,"back":0,"more":[0,0],'
        '"boxes":[{"b":[4,2,30,20],"h":1,"n":"","to":[-1,-1,-1,-1]},'
        '{"b":[100,60,160,90],"h":0,"n":"Start","to":[0,3,2,-1]},'
        '{"b":[10,60,60,90],"h":0,"n":"Help","to":[0,3,-1,1]},'
        '{"b":[10,120,160,150],"h":0,"n":"Quit","to":[2,-1,-1,-1]}]}')


def test_the_walk_line_is_read():
    state = drive.walk_state("noise before " + WALK)
    assert state["screen"] == "Tap Square" and state["sel"] == 2
    assert [b["n"] for _i, b in drive.own(state)] == ["Start", "Help", "Quit"]
    assert drive.boxes_of(state) == ((10, 60, 60, 90), (10, 120, 160, 150), (100, 60, 160, 90))
    assert drive.walk_state("[host] @open tapsquare ok") is None
    assert drive.walk_state("[walk] {broken") is None


def test_the_selector_goes_to_the_nearest_control_not_yet_pressed():
    state = drive.walk_state(WALK)
    assert drive.path(state, 2, 1) == ["right"]
    assert drive.path(state, 1, 3) == ["down"]
    i, way = drive.next_goal(state, set())
    assert i == 2 and way == []                          # where it is: press it now
    i, way = drive.next_goal(state, {(10, 60, 60, 90)})
    assert way == ["right"] or way == ["down"]
    assert drive.next_goal(state, set(drive.boxes_of(state))) is None
    assert drive.next_goal(dict(state, sel=-1), set()) is None


# ---- four answers -------------------------------------------------------------

def test_four_answers_in_two_rows_of_two():
    grid = [(10, 100, 150, 140), (170, 100, 310, 140), (10, 150, 150, 190), (170, 150, 310, 190)]
    assert drive.answer_grid(grid[::-1] + [(120, 200, 200, 230)]) == grid
    assert drive.answer_grid(grid[:3]) is None                       # three is not a quiz
    assert drive.answer_grid(grid + [(10, 200, 150, 240)]) is None   # a fifth of that size
    row = [(10 + 80 * i, 100, 80 + 80 * i, 140) for i in range(4)]
    assert drive.answer_grid(row) is None                            # one row of four


# ---- comparing two frames ----------------------------------------------------------

def _frame(width, height, paint=()):
    rows = [bytearray(width * 2) for _ in range(height)]
    for x, y in paint:
        rows[y][x * 2] = 0xFF
    return width, height, 2, [bytes(r) for r in rows]


def test_a_change_under_the_ring_is_not_an_answer():
    a = _frame(40, 30)
    ring = drive.ring_masks([(10, 10, 20, 20)], 1)
    assert not drive.differs(a, _frame(40, 30, [(10, 15)]), 0, ring)       # on its edge
    assert drive.differs(a, _frame(40, 30, [(15, 15)]), 0, ring)           # in its middle
    assert drive.differs(a, _frame(40, 30, [(35, 25)]), 0, ring)           # elsewhere
    assert not drive.differs(a, _frame(40, 30, [(35, 2)]), 5, ring)        # above the area
    assert not drive.differs(a, a, 0)
    assert drive.differs(a, _frame(41, 30), 0)                             # another size


def test_a_pad_point_is_in_thousandths_of_the_screen():
    assert drive.pad_point(160, 120, 320, 240) == (500, 500)
    assert drive.pad_point(-5, 999, 320, 240) == (0, 1000)


def test_the_phones_card_is_put_away_by_a_press_off_its_buttons():
    """Only a screen of wordless stops is the card; the press misses them."""
    card = {"boxes": [{"b": [100, 150, 220, 180], "n": ""}, {"b": [100, 190, 220, 220], "n": ""}]}
    x, y = drive.card_spot(card)
    assert y == 130 and 100 <= x <= 220
    for b in card["boxes"]:
        x0, y0, x1, y1 = b["b"]
        assert not (x0 <= x <= x1 and y0 <= y <= y1)
    picker = {"boxes": [{"b": [10, 40, 150, 70], "n": "Tester"}, {"b": [10, 80, 150, 110], "n": ""}]}
    assert drive.card_spot(picker) is None
    assert drive.card_spot({"boxes": []}) is None
    assert drive.card_spot({"boxes": [{"b": [0, 5, 50, 40]}]}) == (25, 60)


if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
