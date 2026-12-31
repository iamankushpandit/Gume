# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""In how many turns the model's sentence would be there in time, worked out
and not measured: python tools/game_maker/talk/bench/run_ahead.py

Both storyboard talks and Sea Diver are played on a clock of its own. The
maker's line is spoken at SPEAKS words a second, the person then takes
`thinks` seconds, and the model writes a sentence in `writes`. A turn counts
when its sentence had come by then; whether it was fit to be said is left out.
"""

import json
import sys
import threading
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))
from talk import replay, wording  # noqa: E402
from talk.stand_in import StandIn  # noqa: E402
from talk.talk import Talk  # noqa: E402

SPEAKS = 2.6
# How long each task takes, in sentences.
COSTS = {"wording": 1, "hurt": 0.4, "understand": 2, "answer": 0.6, "change": 2, "content": 8, "warm": 6}


class Clock:
    """A Slot that runs on made-up time."""
    def __init__(self, writes):
        self.writes, self.jobs, self.n = writes, [], 0

    def ask(self, rank, work, then, name=""):
        self.n += 1
        if self.jobs and rank < self.jobs[0][0] and (rank == 0 or self.jobs[0][0] > 2):
            self.jobs[0][3] = COSTS[self.jobs[0][2]] * self.writes      # begun again later
        running = self.jobs[:1] if self.jobs and not (rank == 0 or self.jobs[0][0] > 2) else []
        rest = self.jobs[len(running):] + [[rank, self.n, name, COSTS[name] * self.writes, work, then]]
        self.jobs = running + sorted(rest, key=lambda j: j[:2])

    def drop(self, name="", all_of=False):
        self.jobs = [j for j in self.jobs if not (all_of or j[2] == name)]

    def goes(self, seconds):
        while self.jobs and seconds > 0:
            job = self.jobs[0]
            used = min(seconds, job[3])
            job[3] -= used
            seconds -= used
            if job[3] <= 0:
                self.jobs.pop(0)
                job[5](job[4](threading.Event()))


class Same(StandIn):
    def wording(self, about, meaning, stop):
        return meaning


def run(steps, writes, thinks):
    told = []
    talk = Talk(lambda n, f: told.append((n, json.loads(json.dumps(f)))), replay.Quick(), Same(), inline=True)
    talk.slot = talk.wording.slot = clock = Clock(writes)
    clock.run = lambda: None
    talk.start()
    clock.goes(20)          # the adult reads the first screen
    turns = there = questions = asked = 0
    for what, *with_ in steps:
        before = len(told)
        getattr(talk, what)(*with_)
        said = [f for n, f in told[before:] if n == "say"]
        turns += bool(said)
        there += any(f["by"] == "model" for f in said)
        for f in said:
            if f["kind"] == "question":
                asked += 1
                questions += f["by"] == "model"
        clock.goes(sum(len(f["text"].split()) for f in said) / SPEAKS + thinks)
    return turns, there, asked, questions


def main():
    wording.fit = lambda *a, **k: True
    for writes in (5, 15):
        for thinks in (4, 8, 15):
            for name, steps in (("french", replay.FRENCH), ("dragon", replay.DRAGON), ("sea diver", replay.SEA_DIVER)):
                print("%2d s a sentence, %2d s to answer, %-9s: %d turns, %d with a prepared sentence; %d questions, %d prepared"
                      % ((writes, thinks, name) + run(steps, writes, thinks)))


if __name__ == "__main__":
    main()
