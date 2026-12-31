# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""How the matcher does on the ideas: python tools/game_maker/talk/bench/run_match.py"""

import json
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))
from talk import match  # noqa: E402


def judge(want, g):
    """What is wrong with this guess, as a list of words; empty is right."""
    bad = [] if g.main in want["main"] else ["part"]
    if (want.get("missing") or "") != g.missing:
        bad.append("missing")
    for key, value in want.get("wants", {}).items():
        got = g.numbers.get(key) if key in ("lives", "goal", "seconds") else getattr(g, key)
        if got != value:
            bad.append("%s=%r" % (key, got))
    return bad


def main():
    for name in ("ideas.json", "more_ideas.json", "unseen_ideas.json", "unseen_ideas_2.json", "unseen_ideas_3.json"):
        rows = json.loads((HERE / name).read_text(encoding="utf-8"))["ideas"]
        parts = honest = sure_wrong = 0
        started = time.perf_counter()
        for want in rows:
            g = match.guess(want["idea"])
            bad = judge(want, g)
            parts += "part" not in bad
            honest += "missing" not in bad
            sure_wrong += "part" in bad and g.certain
            print("%-14s %-6s %4.2f %s %s" % (want["id"], g.main or "-", g.sure, "sure  " if g.certain else "unsure",
                                              "; ".join(bad) or "ok"))
        ms = (time.perf_counter() - started) * 1000 / len(rows)
        print("== %s: part right %d of %d, what is missing right %d, wrong and sure %d, %.1f ms each\n"
              % (name, parts, len(rows), honest, sure_wrong, ms))


if __name__ == "__main__":
    main()
