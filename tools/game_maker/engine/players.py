# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Somebody who plays the example games by looking at the screen: no word from
inside the engine. rig.py's screen and play.py's (Braino's own) are the same to
it: look(), find(colour), stops(), press(x, y), keep(name).
"""

import packs

RGB = dict(zip(packs.COLOURS, (0x10C7, 0x18C5, 0xFFFF, 0xFEA0, 0xFCA3, 0xE1C7, 0xFC77, 0x9AB9, 0x4A94, 0x2BBB, 0x7E9E,
                               0x1D33, 0x3D8B, 0x24A8, 0xEEF6, 0x9CF4)))
MOST = 900           # looks at the screen before a game is said never to end


def middle(box):
    return (box[0] + box[2]) // 2, (box[1] + box[3]) // 2


def page_up(d, screen):
    """Is a page up, and not a round? Its top edge is a strip of the accent,
    right across, where a round has its line of words."""
    strip = screen.find(RGB[d["look"]["accent"]], (0, 0, screen.w, screen.h // 5))
    return bool(strip) and strip[0] <= 1 and strip[2] >= screen.w - 2 and strip[3] - strip[1] < screen.h // 12


def play(d, screen):
    """From the start page to the last one: "played ..." or what went wrong."""
    if not page_up(d, screen):
        return "there is no start page"
    screen.keep("start")
    screen.press(*middle(screen.stops()[0]))
    part = d["parts"]["main"]
    way = globals()["at_" + part]
    seen, rounds = 0, 0
    memory = {}
    for looks in range(MOST):
        if page_up(d, screen):
            screen.keep("page")
            stops = screen.stops()
            seen += 1
            if is_last(d, screen, stops, memory):
                return "played to the end: %d pages, %d looks" % (seen, looks)
            if stops:
                screen.press(*middle(stops[-1]))
            else:
                screen.press(screen.w // 2, screen.h // 2)
            continue
        if rounds in (0, 12, 40):
            screen.keep("play")
        rounds += 1
        way(d, screen, memory)
    return "it does not end"


def is_last(d, screen, stops, memory):
    """The last page is the one a press takes back to the first round, so it is
    told by how often a page can come before it."""
    after = [p for p in d["pages"] if p["kind"] in ("right", "wrong", "between")]
    if not after:
        return True
    memory["pages"] = memory.get("pages", 0) + 1
    return memory["pages"] > memory.get("answers", 0)


def at_move(d, screen, memory):
    v = d["move"]
    kinds = {t["touch"]: t for t in v["things"]}
    ground = int(screen.h * 0.22)
    want = next(t for t in v["things"] if "point" in (t["touch"], t.get("hit")))
    colour = brightest(d, want)
    box = (0, ground, screen.w, screen.h)
    if v["steer"] == "side to side":
        stops = sorted(screen.stops())
        box = (0, ground, screen.w, min(s[1] for s in stops) - 2)
        found = screen.find(colour, box)
        if found:
            screen.press(max(2, min(screen.w - 3, found[4])), box[3] - 4, 120)
            screen.press(*middle(stops[len(stops) // 2]))
        else:
            screen.press(*middle(stops[memory.setdefault("n", 0) % len(stops)]))
            memory["n"] += 1
        return
    found = screen.find(colour, box)
    if not found:
        screen.press(screen.w // 2, screen.h - 30)
        return
    x, y = found[4], found[5]
    if "life" in kinds:
        cloud = screen.find(brightest(d, kinds["life"]), (x - screen.w // 8, y - screen.h // 6, x + screen.w // 8,
                                                         y + screen.h // 8))
        if cloud:
            x = screen.w - x                    # not that one
    screen.press(x, y, 100)


def brightest(d, thing):
    """The colour a thing has most of."""
    digits = [c for row in d["pictures"][thing["picture"]]["grid"] for c in row if c != "."]
    return RGB[packs.COLOURS[int(max(set(digits), key=digits.count), 16)]]


def at_trace(d, screen, memory):
    """To the mark, wherever it is on the paper, until there is none."""
    paper = screen.find(RGB["white"], (0, int(screen.h * 0.2), screen.w, screen.h))
    accent = RGB[d["look"]["accent"]]
    upright = screen.h > screen.w
    right = screen.w * 9 // 16 if not upright else screen.w - 12
    foot = screen.h - 12 if not upright else screen.h * 11 // 16
    mark = screen.find(accent, (12, (paper[1] if paper else 60) + 4, right, foot))
    if mark:
        memory["answers"] = max(memory.get("answers", 0), memory.get("pages", 0) + 1)
        screen.press(*middle(mark), 60)
    else:
        screen.press(2, screen.h - 2, 60)
