# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The whole talk with no model at all, for every idea there is:

    python tools/game_maker/talk/bench/run_alone.py [-v]

Each idea is said, the pictures are pressed where it was not sure, what
nothing is ready about is made together or taken from the closest, and every
question is answered: with the first pick, the second, the last, and by saying
the words of one. Then the game is changed, made and put on a card. A model
that is there, a good one or the worst, must not have changed what was decided.
It ends at no fault or it fails; how often the right kind of game came at once
is counted beside it.
"""

import json
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))
from describe import check  # noqa: E402
from talk import lines, match, writing  # noqa: E402
from talk.stand_in import Hostile, StandIn  # noqa: E402
from talk.talk import MOST, Talk  # noqa: E402

WAYS = ("first", "second", "last", "said")


def ideas():
    return [r for p in sorted(HERE.glob("*ideas*.json")) for r in json.loads(p.read_text(encoding="utf-8"))["ideas"]]


def begun(idea, brain=None):
    told = []
    talk = Talk(lambda n, f: told.append((n, f)), None, brain, inline=True)
    talk.start()
    talk.press("yes")
    told.clear()
    talk.text(idea)
    return talk, told


def decided(talk):
    """What the talk made of an idea, without the words in it."""
    game = talk.table.game
    return talk.state, sorted(f for f in (talk.guess and [talk.guess.main]) or []), game and game["numbers"]["lives"], \
        [p["id"] for p in talk._put["picks"]] if talk._put and not game else None


OWN = {"ask": "What is number %d?", "answer": "Number %d", "wrong": "None and all", "a": "left %d", "b": "right %d", "place": "here and there", "thing": "red %d, blue %d"}


def offered(talk, way):
    """What nothing is ready about: they say it, or take what is closest."""
    if way in ("first", "said"):
        talk.pick("together", "we")
        for n in range(20):
            if "done" in [p["id"] for p in talk._put["picks"]] or not talk._ours:
                break
            words = OWN[talk._ours.step]
            talk.text(words.replace("%d", match.in_words(n % 12 + 1)))
        talk.text("that is all")
    else:
        talk.pick("together", "ready")
        talk.pick("nearest", talk._put["picks"][1 if way == "second" else 2]["id"])


def to_a_game(talk, want, way):
    """Presses until there is a game; how it was reached."""
    how = "at once"
    if talk.state == "cannot yet":
        talk.press("yes")
        if talk._put["id"] == "together":
            offered(talk, way)
        return "it says what cannot be made"
    for _ in range(3):
        if talk._put and talk._put["id"] == "together":
            offered(talk, way)
            return "it offers to make it together" + ("" if how == "at once" else ", after the pictures")
        if talk.table.game:
            return how
        ids = [p["id"] for p in talk._put["picks"]]
        right = [p for p in want if p in ids]
        how = "among the first pictures" if right and how == "at once" else "behind Something else"
        talk.pick(talk._put["id"], right[0] if right else "other")
    if talk._put and talk._put["id"] == "together":
        offered(talk, way)
    return how


def answers(talk, way):
    asked = []
    while talk.state == "asking" and len(asked) <= MOST + 1:
        q, picks = talk.q, talk._put["picks"]
        asked.append(q["id"])
        i = {"first": 0, "second": 1}.get(way, len(picks) - 1)
        if way == "said":
            talk.text(picks[i]["text"])
        else:
            talk.pick(q["id"], picks[i]["id"])
        if talk.q is q:
            return asked, "%s: its own answer \"%s\" was not taken" % (q["id"], picks[i]["text"])
    return asked, "" if talk.state == "storyboard" else "it does not come to an end"


def faults(row, way):
    talk, told = begun(row["idea"])
    out = []
    if not talk.table.game and not talk._put:
        return "", ["nothing to press and no game, in %s" % talk.state]
    how = to_a_game(talk, row["main"], way)
    if not talk.table.game:
        return how, ["no game came of it"]
    if talk._writer:
        out.append("it waits for somebody to write about %s" % talk.guess.topic)
    asked, wrong = answers(talk, way)
    out += [wrong] if wrong else []
    game = talk.table.game
    out += ["the game: %s" % f.why for f in check.refuses(game)]
    if "model" in game["written_by"].values() or talk.unread():
        out.append("something is marked as a model's")
    talk.text("faster" if "speed" in game["numbers"] and game["parts"]["main"] == "move" else "undo")
    talk.text("undo")
    talk.make()
    if talk.state != "playing":
        out.append("it cannot be made, in %s" % talk.state)
    talk.press("card")
    if talk.state != "card":
        out.append("it cannot be put on a card")
    for name, f in told:
        if name == "busy" or f.get("by") == "model":
            out.append("a %s event of a model that is not there" % name)
    return how, out


def run(every_way=True):
    """How many faults. Without `every_way` each idea is answered in one."""
    rows, ways, parts, bad, talks = ideas(), Counter(), Counter(), 0, 0
    for n, row in enumerate(rows):
        for way in WAYS if every_way else WAYS[n % 4:n % 4 + 1]:
            try:
                how, wrong = faults(row, way)
            except Exception as e:      # the bench goes on, and says so
                how, wrong = "", ["it broke: %s" % e]
            talks += 1
            bad += bool(wrong)
            if wrong:
                print("%s\n  (%s) %s" % (row["idea"], way, "; ".join(wrong)), flush=True)
        ways[how] += 1
        g = match.guess(row["idea"])
        if how == "at once":
            parts["right" if g.main in row["main"] else "wrong"] += 1
        alone = decided(begun(row["idea"])[0])
        for brain in (StandIn, Hostile):
            if not writing.wants_content(g) and decided(begun(row["idea"], brain())[0]) != alone:
                bad += 1
                print("%s\n  a model changed what was decided (%s)" % (row["idea"], brain.__name__))
        if "-v" in sys.argv:
            print("%-28s %s" % (how, row["idea"]))
    print("%d ideas, %d talks with no model, %d with a fault" % (len(rows), talks, bad))
    print("  how the game was reached: %s" % ", ".join("%s %d" % (k, n) for k, n in ways.most_common()))
    print("  at once: %s" % ", ".join("%d %s" % (n, k) for k, n in parts.items()))
    return bad


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    return run()


if __name__ == "__main__":
    sys.exit(1 if main() else 0)
