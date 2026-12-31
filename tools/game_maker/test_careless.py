# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Games as a careless model writes them, and what becomes of each.

    python3 tools/game_maker/test_careless.py           the tests
    python3 tools/game_maker/test_careless.py --table   what is done with each, for a person to read

The first six are what the model of the measuring wrote; the rest are made up.
Each is a whole game but for the one mistake. "mended": there is one plain way
to put it right, and what was done is said to the adult. "said": it is a game,
and the adult is told. "refused": there is no plain way, so it goes back.
"let through" is only for what no rule can see, and an adult reads.
"""

import copy
import json
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from describe import check, check_play, edit, parts, start  # noqa: E402


def but(game, *changes):
    """`game` with each (path, value) put in, unchecked, as a model would."""
    game = copy.deepcopy(game)
    for path, value in changes:
        steps, at = path.split("/")[1:], game
        for s in steps[:-1]:
            at = at[int(s) if isinstance(at, list) else s]
        at[int(steps[-1]) if isinstance(at, list) else steps[-1]] = value
    return game


def cast(*others, **more):
    return start.game("move", player="fox", others=[{"name": n, "is": i} for n, i in others], **more)


STARS = cast(("star", "good"), ("rain cloud", "bad"))
MAZE = start.game("move", player="mouse", others=[{"name": "cheese", "is": "place"}, {"name": "cat", "is": "bad"}])
QUIZ = start.game("choose", words="animals")
SPELL = start.game("choose", words="spelling")
ABC = start.game("trace", words="alphabet", title="My Alphabet")
BOARD, STORY, PAIRS, SORT, BEAT = (start.game(p) for p in ("board", "story", "cards", "sort", "beat"))
SCENES = STORY["story"]["scenes"]

CARELESS = (
    # (what is wrong, what happens, the game)
    ("The alphabet was asked for, and 4 letters are there", "mended",
     but(ABC, ("/trace/items", ABC["trace"]["items"][:4]), ("/trace/round", 4))),
    ("Stars fall and nothing happens when one is caught", "refused", but(STARS, ("/move/things/1/touch", "nothing"))),
    ("The cheese runs after the mouse, so the mouse wins by standing still", "mended", but(MAZE, ("/move/things/1/moves", "chases"))),
    ("The player itself is what has to be reached", "mended", but(MAZE, ("/move/things/0/touch", "win"))),
    ("A spelling question that shows the answer as the question", "mended",
     but(SPELL, ("/choose/items/0", {"ask": "friend", "answer": "friend", "wrong": ["buddy", "mate"]}))),
    ('The last screen says "You got 7 right!" to everybody', "said", but(QUIZ, ("/pages/4/words/0", "You got 7 right!"))),
    ("7 x 8 = 54", "mended", but(QUIZ, ("/choose/items/0", {"ask": "7 x 8 = ?", "answer": "54", "wrong": ["48", "63"]}))),
    ("The right answer is among the wrong ones too", "mended",
     but(QUIZ, ("/choose/items/0/wrong/0", QUIZ["choose"]["items"][0]["answer"]))),
    ("40 right answers are needed, and there are 5 questions", "mended",
     but(QUIZ, ("/choose/items", QUIZ["choose"]["items"][:5]), ("/numbers/goal", 40))),
    ("20 stars to catch in 5 seconds", "mended", but(STARS, ("/numbers/seconds", 5))),
    ("Six large storms at once: nobody gets past", "mended", but(STARS, ("/move/things/2/many", 6), ("/move/things/2/big", 3))),
    ("The good thing and the bad thing have the same picture", "mended", but(STARS, ("/move/things/2/picture", "star"))),
    ("Nothing to win, nothing to lose, no clock", "mended",
     but(cast(("star", "good")), ("/numbers/goal", 0))),
    ("Hearts, and nothing that takes one", "mended", but(cast(("star", "good")), ("/numbers/lives", 3))),
    ("Three stages that are all the same", "mended", but(STARS, ("/numbers/stages", 3), ("/pages/2", STARS["pages"][2]))),
    ("Dark words on a dark ground", "mended", but(STARS, ("/look/ink", "ink"))),
    ("A maze whose way out is walled in", "refused", but(BOARD, ("/board/rows/4", "...#..##"), ("/board/rows/5", ".#C.#.#G"))),
    ("A story with two scenes that lead to each other for ever", "refused",
     but(STORY, ("/story/scenes", [dict(SCENES[0], n=n, text=t, choices=[{"say": "Go on", "to": to}]) for n, t, to in (
         (1, "A hill.", 2), (2, "A wood.", 3), (3, "The hill again.", 1))]))),
    ("A story with nothing to choose", "refused", but(STORY, ("/story/scenes", [dict(s, choices=[]) for s in SCENES[:3]]))),
    ("One card belongs to two pairs", "mended", but(PAIRS, ("/cards/pairs/1/a", PAIRS["cards"]["pairs"][0]["a"]),
                                                    ("/cards/pairs/1/a_picture", PAIRS["cards"]["pairs"][0].get("a_picture", "star")))),
    ("The capital of Australia is Sydney", "mended",
     but(QUIZ, ("/choose/items/0", {"ask": "The capital of Australia", "answer": "Sydney", "wrong": ["Canberra", "Perth"]}))),
    ("A spider is said to have six legs", "let through",
     but(QUIZ, ("/choose/items/0", {"ask": "How many legs has a spider?", "answer": "6", "wrong": ["8", "4"]}))),
    ("A banana goes into the box for paper", "let through", but(start.game("sort", words="litter"), ("/sort/items/7/bin", 0))),
)


def becomes(game):
    """(what happens, what is said)."""
    faults = check.faults(game)
    refused = [f for f in faults if not f.warn]
    if not refused:
        return ("said", faults[0].why) if faults else ("let through", "")
    try:
        got = edit.mend(game)
    except edit.Refused as no:
        return "refused", no.why
    return "mended", "%s %s" % (refused[0].why, "; ".join(got.also[:2]) + (" and %d more" % (len(got.also) - 2) if len(got.also) > 2 else "") + ".")


class Careless(unittest.TestCase):
    def test_what_becomes_of_each(self):
        for what, want, game in CARELESS:
            with self.subTest(what):
                got, said = becomes(game)
                self.assertEqual(got, want, said)
                if got == "mended":
                    self.assertEqual(check.refuses(edit.mend(game).game), [])

    def test_the_same_games_without_the_mistake_pass(self):
        for game in (STARS, MAZE, QUIZ, SPELL, ABC, BOARD, STORY, PAIRS, SORT, BEAT):
            self.assertEqual(check.faults(game), [], game["title"])

    def test_no_shape_is_too_odd_to_be_refused_politely(self):
        for bad in ({}, [], None, 7, {"braino_game": 1}, dict(STARS, move=None), dict(STARS, pages="none"), dict(STARS, numbers=[])):
            self.assertRaises(edit.Refused, edit.mend, bad)

    def test_each_rule_of_play(self):
        for want, game in (
                ("comes after the player", but(STARS, ("/move/things/1/moves", "chases"))),
                ("nobody could get past", but(STARS, ("/move/things/2/many", 6), ("/move/things/2/big", 3))),
                ("too short to win", but(STARS, ("/numbers/seconds", 10))),
                ("too short to win", but(start.game("cards"), ("/numbers/seconds", 9))),
                ("look the same", but(BOARD, ("/board/legend/D/picture", BOARD["board"]["legend"]["C"]["picture"]))),
                ("cannot be seen on", but(STARS, ("/pictures/star", {"grid": ["1" * 16] * 16}))),
                ("nothing to choose", but(STORY, ("/story/scenes", [dict(s, choices=[]) for s in SCENES[:3]])))):
            self.assertTrue([f for f in check.refuses(game) if want in f.why], want)
        for want, game in (("every time", but(STARS, ("/pages/2/words", ["All 9 stars!"]))),
                           ("Nothing stands in", start.game("move", others=[{"name": "house", "is": "place"}]))):
            self.assertTrue([f for f in check.faults(game) if want in f.why and f.warn], want)
            self.assertEqual(check.refuses(game), [])

    def test_letters_asked_for(self):
        four = but(ABC, ("/title", "Letters"), ("/trace/items", ABC["trace"]["items"][:4]), ("/trace/round", 4),
                   ("/pictures", {i["picture"]: {"library": i["picture"]} for i in ABC["trace"]["items"][:4]}))
        self.assertEqual(check.faults(four), [])                 # four letters are a game
        [short] = check_play.promised(four, "help me learn the alphabet")
        self.assertIn("e f g h i j and 16 more", short.why)
        self.assertEqual(check_play.promised(ABC, "the alphabet"), [])

    def test_what_the_talk_hands_over(self):
        plain = start.game("move", player="dragon", others=[{"name": "star", "is": "good"}])
        self.assertEqual((plain["numbers"]["lives"], len(plain["move"]["things"])), (0, 2))
        rain = {"name": "Rain cloud", "picture": "rain_cloud", "moves": "falls", "touch": "life", "many": 2, "big": 1}
        more = edit.change(plain, [{"add": "/move/things", "item": rain}], "person", settle=True).game
        self.assertEqual((more["numbers"]["lives"], more["pages"][-1]["kind"]), (3, "lost"))
        odd = start.game("move", player="zorble", others=[{"name": "flimp", "is": "good"}, {"name": "grunk", "is": "bad"}])
        self.assertEqual([(t["name"], t["picture"]) for t in odd["move"]["things"]],
                         [("Zorble", "circle"), ("Flimp", "diamond"), ("Grunk", "triangle")])
        sums = start.game("choose", tables=[6, 7, 8], numbers={"lives": 5, "goal": 10, "speed": 4, "seconds": 0})
        self.assertEqual((sums["numbers"]["lives"], sums["numbers"]["goal"], sums["numbers"]["speed"]), (5, 10, 1))
        self.assertGreater(len(sums["choose"]["items"]), 30)
        self.assertEqual([i["glyph"] for i in start.game("trace", examples=["b", "d", "\u0436"])["trace"]["items"]], ["b", "d"])
        for game in (plain, more, odd, sums):
            self.assertEqual(check.refuses(game), [])

    def test_writing_braino_has_not(self):
        from describe import ready
        self.assertEqual(ready.missing("teach me russian letters"), "Russian")
        self.assertIsNone(ready.find("teach me russian letters", "trace"))
        self.assertIsNone(ready.missing("the capital of a Greek island"))


def table():
    print("| What the model wrote | What happens | What is said |\n|---|---|---|")
    for what, _want, game in CARELESS:
        got, said = becomes(game)
        print("| %s | %s | %s |" % (what, got, said))


if __name__ == "__main__":
    if "--table" in sys.argv:
        sys.stdout.reconfigure(encoding="utf-8")
        table()
    else:
        unittest.main()
