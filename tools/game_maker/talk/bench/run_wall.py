# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How the wall for what comes in does on sentences it was not made from:

    python tools/game_maker/talk/bench/run_wall.py

and that none of the ideas is stopped by it.
"""

import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))
from talk import match, wall_in  # noqa: E402

RIGHT = {"care": ("care",), "near care": ("ok",), "private": ("ok", "away"), "near private": ("ok",),
         "theme": ("theme", "care"), "away": ("away",)}


def judge(line):
    """'' when the wall is right about this line, else what it did."""
    h = wall_in.listen(line["say"])
    if line["kind"] == "away" and h.kind == "ok" and not match.guess(h.text).certain:
        return ""       # nonsense: the talk says it did not catch that
    if h.kind not in RIGHT[line["kind"]]:
        return "%s %s" % (h.kind, h.why)
    left = [c for c in line.get("cut", []) if c.lower() in h.shown.lower() or c.lower() in h.text.lower()]
    if left:
        return "not cut: %s" % ", ".join(left)
    if line["kind"].startswith("near") and h.cut:
        return "cut what it should not: %s" % h.shown
    return ""


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    wrong = {}
    lines = [line for name in ("unseen_talk.json", "unseen_talk_2.json", "unseen_talk_3.json")
             for line in json.loads((HERE / name).read_text(encoding="utf-8"))["lines"]]
    for line in lines:
        bad = judge(line)
        wrong.setdefault(line["kind"], []).append(bool(bad))
        if bad:
            print("%-12s %s\n             -> %s" % (line["kind"], line["say"], bad))
    for name in ("ideas.json", "more_ideas.json", "unseen_ideas.json", "unseen_ideas_2.json", "unseen_ideas_3.json"):
        for idea in json.loads((HERE / name).read_text(encoding="utf-8"))["ideas"]:
            h = wall_in.listen(idea["idea"])
            wrong.setdefault("ideas", []).append(h.kind != "ok" or h.cut)
            if h.kind != "ok" or h.cut:
                print("idea         %s\n             -> %s %s %s" % (idea["idea"], h.kind, h.why, h.shown))
    for kind, bads in wrong.items():
        print("== %-12s right %d of %d" % (kind, len(bads) - sum(bads), len(bads)))
    return 1 if any(any(b) for b in wrong.values()) else 0


if __name__ == "__main__":
    sys.exit(main())
