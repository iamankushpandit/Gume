# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""What the real model writes for the talk, and whether it comes in time:

    python tools/game_maker/talk/bench/run_words.py <port of a llama-server> [part ...]

Parts: questions, remarks, titles, quiz, talks; all of them when none is named.
Ten questions and ten remarks are put to it in other words, ten games are given
a title and a quiz is written about each of three things nothing is ready for.
Every line says how long it took and whether the walls let it through. `talks`
plays three talks at the pace of people: a line is spoken at SPEAKS words a
second and answered THINKS seconds later, and each turn is counted as worded by
the model or not. What is written is for a person to judge; nothing here does.
"""

import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent))
from talk import lines, replay, wording, writing  # noqa: E402
from talk.brain import PATIENCE, Brain  # noqa: E402
from talk.talk import BANK, Talk  # noqa: E402

SPEAKS, THINKS = 2.6, 8
DRAGON = {"player": "dragon", "thing": "star", "things": "stars", "Things": "Stars", "topic": "planets", "title": "Dragon Stars"}
HAS = {"choose": ("topic",), "topic": ("topic",), "wrong": ("topic",), "cards": (), "clock": (), "beat": (), "story": ("player",)}
QUESTIONS = ("ask_move_steer_fly", "ask_move_danger", "ask_move_win", "ask_board_size", "ask_board_points", "ask_cards_what",
             "ask_choose_goal", "ask_choose_wrong", "ask_story_end", "ask_beat_quicken")
REMARKS = (("ack_danger", {"thing": "cloud", "things": "clouds", "Things": "Clouds"}), ("ack_win_goal", {"N": "Twenty", "n_word": "twenty", "n": 20}),
           ("ack_steer_side", {}), ("ack_board_big", {}), ("ack_cards_many", {"N": "Six", "n_word": "six", "n": 6}), ("ack_clock", {"n": 60}),
           ("ack_topic", {}), ("ack_wrong_shows", {}), ("ack_story_good", {}), ("ack_beat_quicken", {}))
TITLES = ("A dragon who catches stars", "A diver who bursts bubbles with a harpoon", "A penguin looking for the igloo", "A story with a rabbit",
          "A quiz about planets", "A car who stays away from rocks", "A fox looking for the key", "A quiz about volcanoes", "A bee who catches flowers",
          "A story with a robot")
TOPICS = ("volcanoes", "trains", "castles")
ABOUT = {q["line"]: q["about"] for part in BANK.values() if isinstance(part, list) for q in part}


def timed(work):
    began = time.monotonic()
    got = work(threading.Event())
    return got, time.monotonic() - began


def reword(brain, rows):
    fine = 0
    for key, slots in rows:
        has = next((h for part, h in HAS.items() if part in key), ("player", "thing", "things", "Things"))
        slots = {**{s: DRAGON[s] for s in has}, **slots}      # what a game of this kind has a name for
        meaning = lines.fill(key, **slots)
        subject = ", ".join(str(slots[s]) for s in ("player", "thing", "topic") if s in slots)
        text, took = timed(lambda stop: brain.wording(subject, meaning, stop))
        ok = bool(text) and wording.fit(text, key, slots, ABOUT.get("ask_move_steer" if key == "ask_move_steer_fly" else key, ()))
        fine += ok
        print("%5.1f s  %-4s %s\n                -> %s" % (took, "said" if ok else "out", meaning, text or "(nothing)"), flush=True)
    print("%d of %d would be said\n" % (fine, len(rows)), flush=True)


def titles(brain):
    for about in TITLES:
        text, took = timed(lambda stop: brain.title(about, stop))
        print("%5.1f s  %-45s -> %s" % (took, about, text), flush=True)
    print(flush=True)


def quiz(brain):
    for topic in TOPICS:
        writer, began = writing.Writer("choose", topic), time.monotonic()

        def each(item):
            fits = writer._fit(item)
            if fits:
                writer.items.append(item)
            print("%5.1f s  %-4s %s  = %s  / %s" % (time.monotonic() - began, "in" if fits else "out", item["ask"], item["answer"], ", ".join(item["wrong"])), flush=True)
        brain.content("choose", topic, [], 10, [], threading.Event(), each)
        print("%s: %d kept, after %.0f s\n" % (topic, len(writer.items), time.monotonic() - began), flush=True)


def talks(brain):
    for name, steps in (("french", replay.FRENCH), ("dragon", replay.DRAGON), ("sea diver", replay.SEA_DIVER)):
        told = []
        talk = Talk(lambda n, f: told.append((n, dict(f))), replay.Quick(), brain, wording=True)
        talk.start()
        talk.slot.wait(200)         # the rulebook is read while the adult reads the first screen
        turns = there = asked = questions = 0
        for what, *with_ in steps:
            before = len(told)
            getattr(talk, what)(*with_)
            talk.hands.wait(5)
            said = [f for n, f in told[before:] if n == "say"]
            turns += bool(said)
            there += any(f["by"] == "model" for f in said)
            for f in said:
                if f["kind"] == "question":
                    asked += 1
                    questions += f["by"] == "model"
                if f["by"] == "model":
                    print("   " + f["text"], flush=True)
            time.sleep(sum(len(f["text"].split()) for f in said) / SPEAKS + THINKS)
        talk.close()
        print("%-9s: %d turns, %d with a sentence of the model's; %d questions, %d of them\n" % (name, turns, there, asked, questions), flush=True)


PARTS = {"questions": lambda b: reword(b, [(k, {}) for k in QUESTIONS]), "remarks": lambda b: reword(b, REMARKS), "titles": titles, "quiz": quiz, "talks": talks}


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    brain = Brain(int(sys.argv[1]))
    PATIENCE["wording"] = 60        # to see it whole; in a talk it is dropped when its turn has gone
    print("the rulebook read in %.0f s\n" % timed(brain.warm)[1], flush=True)
    for name in sys.argv[2:] or PARTS:
        print("== %s, %s" % (name, time.strftime("%H:%M")), flush=True)
        PARTS[name](brain)


if __name__ == "__main__":
    main()
