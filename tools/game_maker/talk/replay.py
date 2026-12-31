# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The storyboard's two talks, played through on the stand-in model.

    python -m talk.replay            read it here
    python -m talk.replay <folder>   french.jsonl and dragon.jsonl, one event a
                                     line, for building the page against

in tools/game_maker. `do` lines are what the person did.
"""

import json
import sys
from pathlib import Path

from .stand_in import StandIn
from .talk import Hooks, Talk

FRENCH = [("press", "yes"), ("text", "A game to practise French handwriting."), ("text", "Both."), ("hear", "Yes, with a word and a picture."),
          ("hear", "Five."), ("edit", [{"set": "/trace/items/10/word", "to": "kiwi"}, {"set": "/trace/items/10/picture", "to": "kiwi"},
                                       {"set": "/pictures/kiwi", "to": {"library": "kiwi"}}, {"remove": "/pictures/koala"}]),
          ("hear", "Take out w."), ("make",), ("read",), ("press", "card")]
DRAGON = [("press", "yes"), ("hear", "A dragon who catches stars!"), ("press", "yes"), ("pick", "move.steer", "2"),
          ("hear", "Um the rain rain puts his fire out"), ("hear", "Twenty stars."), ("hear", "Make it faster!"), ("hear", "Too fast. Undo."),
          ("make",), ("read",), ("press", "card")]


class Quick(Hooks):
    def prepare(self, question, pick, game):
        return True


def play(steps, brain=None, tell=None):
    """(the talk, every event as (name, fields))"""
    events = []

    def told(name, fields):
        events.append((name, json.loads(json.dumps(fields, ensure_ascii=False))))
        if tell:
            tell(*events[-1])
    talk = Talk(told, Quick(), brain or StandIn(), inline=True)
    talk.start()
    for what, *with_ in steps:
        told("do", {"what": what, "with": with_})
        getattr(talk, what)(*with_)
    return talk, events


def main():
    folder = Path(sys.argv[1]) if len(sys.argv) > 1 else None
    for name, steps in (("french", FRENCH), ("dragon", DRAGON)):
        talk, events = play(steps)
        if folder:
            folder.mkdir(parents=True, exist_ok=True)
            with open(folder / (name + ".jsonl"), "w", encoding="utf-8", newline="\n") as f:
                f.writelines(json.dumps({"event": n, **fields}, ensure_ascii=False) + "\n" for n, fields in events)
            continue
        print("\n== %s" % name)
        for n, f in events:
            if n == "do":
                print("  > %s %s" % (f["what"], " ".join(str(x)[:70] for x in f["with"])))
            elif n == "say":
                print("    MAKER  %s" % f["text"])
            elif n in ("state", "version", "heard", "question", "guess"):
                print("    %-7s%s" % (n, f.get("name") or f.get("label") or f.get("main") or f.get("text")
                                      + (" / ".join([""] + [p["text"] for p in f["picks"]]) if "picks" in f else " %s" % f.get("marks", ""))))
        print(json.dumps(talk.description, ensure_ascii=False)[:900])


if __name__ == "__main__":
    main()
