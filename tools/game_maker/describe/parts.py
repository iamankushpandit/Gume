# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What each part of the engine does with a game's numbers and pages, and how a
game with it ends. check.py and the page read this, so a slider that changes
nothing is never offered and never accepted.
"""

NAMES = {"choose": "a quiz", "trace": "tracing", "move": "moving things", "board": "a board", "cards": "pairs of cards",
         "story": "a story", "beat": "a beat to tap", "sort": "sorting"}

# The numbers that change something. A game of several parts has them all.
USES = {
    "choose": {"lives", "seconds", "goal"},
    "trace": {"seconds"},
    "move": {"lives", "seconds", "goal", "stages", "speed", "harder"},
    "board": {"lives", "seconds", "speed"},
    "cards": {"lives", "seconds"},
    "story": set(),
    "beat": {"lives", "seconds", "goal", "stages", "speed", "harder"},
    "sort": {"lives", "seconds", "goal"},
}
IDLE = {"lives": 0, "seconds": 0, "goal": 0, "stages": 1, "speed": 1, "harder": "none"}

# The parts that show a page of their own after an answer.
PAGES = {"right": {"choose", "trace", "sort", "cards"}, "wrong": {"choose", "sort", "cards"}}

# The parts that are over by themselves when everything in them has been done.
FINISHES = {"choose", "trace", "board", "cards", "story", "sort"}

# How a thing can be met, by the way the player steers. A thing that cannot be
# met does nothing: a still one is out of reach of a player who only goes from
# side to side along the foot of the screen. Things lie on the ground only
# where there is one: under a player who jumps.
JUMP = "tap to jump"
MEETS = {"side to side": {"falls", "rises", "chases"}, "follow finger": {"still", "falls", "rises", "across", "chases"},
         "tap to rise": {"across", "chases"}, JUMP: {"along", "across"}}
STEERS = {"side to side": "goes from side to side", "follow finger": "follows a finger",
          "tap to rise": "rises at a tap", JUMP: "jumps at a tap"}
MOVES = {"player": "is the player", "still": "stands still", "falls": "falls", "rises": "rises", "across": "goes across",
         "chases": "chases the player", "along": "comes along the ground"}


def of(game):
    return [game["parts"]["main"]] + game["parts"]["also"]


def uses(game):
    return set().union(*(USES[p] for p in of(game)))


HURTS = ("a thing that hurts", "a danger on the board", "a thing that must not get away")


def gives(thing, what):
    """Does this thing give a point or a power: touched, hit, or jumped over?"""
    return what in (thing["touch"], thing.get("hit"), thing.get("away"))


def comes(steer, touch="point"):
    """How a thing had better move, to be met by a player who steers so."""
    return "across" if steer == "tap to rise" or steer == JUMP and touch != "life" else "along" if steer == JUMP else "falls"


def takes_hearts(game):
    """What takes a heart in this game, in words; [] when nothing does."""
    out = []
    for part in of(game):
        if part == "move" and any(t["touch"] == "life" for t in game["move"]["things"]):
            out.append(HURTS[0])
        if part == "move" and any(t.get("away") == "life" for t in game["move"]["things"]):
            out.append(HURTS[2])
        if part == "board" and any(t["is"] in ("danger", "walker") for t in game["board"]["legend"].values()):
            out.append(HURTS[1])
        if part in ("choose", "sort", "cards"):
            out.append("a wrong answer")
        if part == "beat":
            out.append("a missed beat")
    return out


def ends(game):
    """(how it can be won or come to its end, how it can be lost), in words.
    With no way to win, running out of hearts or of time is simply the end."""
    n, won, lost = game["numbers"], [], []
    for part in of(game):
        if part in FINISHES:
            won.append("everything has been done")
        if part == "move" and any(t["touch"] == "win" for t in game["move"]["things"]):
            won.append("the player gets there")
    if n["goal"]:
        won.append("%d is reached" % n["goal"])
    out = []
    if n["lives"] and takes_hearts(game):
        out.append("the hearts are gone")
    if n["seconds"]:
        out.append("the time is up")
    return (won, out) if won else (out, [])
