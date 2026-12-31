# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The description of a game: every rule has a game that breaks it, no change
ever gives a game that is not one, and all the maker brings passes its own
check. Standard library only:

    python tools/game_maker/test_describe.py
"""

import copy
import itertools
import json
import random
import re
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

from describe import ROOT, check, colours, draw, edit, history, letters, parts, pictures, ready, shape, start, strokes  # noqa: E402

FIXTURES = {p.stem: json.loads(p.read_text(encoding="utf-8")) for p in sorted((HERE / "describe/fixtures").glob("*.json"))}
DRAGON, FRENCH, DIVER, FROG = (FIXTURES[n] for n in ("dragon_stars", "french_writing", "sea_diver", "frog_puddles"))
QUIZ, BOARD, CARDS, STORY, BEAT, SORT = (start.game(p) for p in ("choose", "board", "cards", "story", "beat", "sort"))


def put(game, *changes):
    """A copy with each (path, value) set, or taken out where value is GONE."""
    game = copy.deepcopy(game)
    for path, value in changes:
        steps = path.split("/")[1:]
        at = game
        for s in steps[:-1]:
            at = at[int(s)] if isinstance(at, list) else at[s]
        key = int(steps[-1]) if isinstance(at, list) else steps[-1]
        if value is GONE:
            del at[key]
        elif isinstance(at, list) and key == len(at):
            at.append(value)
        else:
            at[key] = value
    return game


GONE = object()
CLOUD = {"name": "Cloud", "picture": "rain_cloud", "moves": "falls", "touch": "life", "many": 1}

# (what is wrong, a part of the sentence said, the game)
BROKEN = [
    ("a field nobody knows", "not a part of", put(DRAGON, ("/colour", "red"))),
    ("a field that is missing", "missing", put(DRAGON, ("/title", GONE))),
    ("a version to come", "must be 1", put(DRAGON, ("/braino_game", 2))),
    ("a title too long", "room for 23", put(DRAGON, ("/title", "A dragon who catches all the stars"))),
    ("no block for the part", "nothing of it is written", put(DRAGON, ("/move", GONE))),
    ("a block for no part", "does not use it", put(DRAGON, ("/beat", BEAT["beat"]))),
    ("the same part twice", "twice", put(DRAGON, ("/parts/also", ["move"]))),
    ("no start page", "one first screen", put(DRAGON, ("/pages/0", GONE))),
    ("two end pages", "one last screen", put(DRAGON, ("/pages/4", DRAGON["pages"][2]))),
    ("no play page", "playing screen", put(DRAGON, ("/pages/1", GONE), ("/pages/3", DRAGON["pages"][2]))),
    ("a page never seen", "never be seen", put(DRAGON, ("/pages/4", {"kind": "right", "words": [], "buttons": []}))),
    ("no page for losing", "no screen for it", put(DRAGON, ("/pages/3", GONE))),
    ("a page for losing what cannot be lost", "cannot be lost", put(FRENCH, ("/pages/4", DRAGON["pages"][3] | {"picture": "star"}))),
    ("a dead button", "would do nothing", put(DRAGON, ("/pages/0/buttons/1", {"label": "Again", "goes": "again"}))),
    ("two buttons that do the same", "do the same", put(DRAGON, ("/pages/0/buttons/1", {"label": "Go", "goes": "play"}))),
    ("no way on", "needs a button", put(DRAGON, ("/pages/0/buttons", []))),
    ("a number no game has", "nothing a game can show", put(DRAGON, ("/pages/1/words/0", "Stars {stars}"))),
    ("a number this game has not", "nothing to show", put(DRAGON, ("/pages/1/words/0", "{n} of {of}"))),
    ("the answer in a line of words", "line to itself", put(FRENCH, ("/pages/2/words/0", "This was {it}"))),
    ("a line too long", "too long", put(DRAGON, ("/pages/2/words/0", "You caught {score} stars for the dragon"))),
    ("an open bracket", "left open", put(DRAGON, ("/pages/2/words/0", "Well done {title"))),
    ("a slider for nothing", "changes nothing", put(QUIZ, ("/numbers/speed", 4))),
    ("hearts nothing takes", "do nothing", put(DRAGON, ("/move/things/2/touch", "point"), ("/pages/3", GONE))),
    ("a thing that hurts, and no hearts", "no hearts", put(DRAGON, ("/numbers/lives", 0), ("/pages/3", GONE))),
    ("stages all the same", "all be the same", put(DRAGON, ("/numbers/stages", 3))),
    ("stages with no end", "does not say how many", put(DRAGON, ("/numbers/stages", 3), ("/numbers/harder", "faster"), ("/numbers/goal", 0))),
    ("a game with no end", "never end", put(DRAGON, ("/numbers/goal", 0), ("/numbers/lives", 0), ("/move/things/2", GONE), ("/pages/3", GONE))),
    ("more right answers than questions", "only", put(QUIZ, ("/choose/items", QUIZ["choose"]["items"][:4]), ("/numbers/goal", 9))),
    ("a picture that is not there", "does not have", put(DRAGON, ("/pictures/star", GONE))),
    ("a picture Braino has not", "no picture called", put(DRAGON, ("/pictures/star", {"library": "sparkle"}))),
    ("an empty picture", "is empty", put(DRAGON, ("/pictures/star", {"grid": ["." * 16] * 16}))),
    ("a letter no console draws", "written in Chinese letters", put(DRAGON, ("/title", "Dragon \u661f"))),
    ("a sign no console draws", "cannot show", put(DRAGON, ("/title", "Dragon \u2602"))),
    ("an accent in plain letters", "cannot show", put(DRAGON, ("/title", "Dragon d'été"))),
    ("space around words", "empty space", put(DRAGON, ("/title", "Dragon "))),
    ("words nobody can read", "cannot be read", put(DRAGON, ("/look/ink", "ink"))),
    ("an accent nobody can see", "cannot be told", put(DRAGON, ("/look/accent", "ink"))),
    # a quiz
    ("a question that is its answer", "gives its own answer", put(QUIZ, ("/choose/items/0", {"ask": "Rome", "answer": "Rome", "wrong": ["Paris"]}))),
    ("a wrong answer that is right", "both the right answer", put(QUIZ, ("/choose/items/0/wrong/0", QUIZ["choose"]["items"][0]["answer"].upper()))),
    ("a wrong answer twice", "there twice", put(QUIZ, ("/choose/items/0/wrong", ["x", "x"]))),
    ("a sum that is wrong", "7 x 8 is 56", put(QUIZ, ("/choose/items/0", {"ask": "7 x 8 = ?", "answer": "54", "wrong": ["48"]}))),
    ("counting nothing", "no picture to count", put(QUIZ, ("/choose/items/0", {"ask": "How many?", "answer": "3", "wrong": ["4"], "count": 3}))),
    ("counting wrong", "4 are shown", put(QUIZ, ("/choose/items/0/answer", "3"), ("/choose/items/0/count", 4))),
    ("a question twice", "there twice", put(QUIZ, ("/choose/items/1", QUIZ["choose"]["items"][0]))),
    # tracing
    ("a letter Braino cannot write", "has no joined writing", put(FRENCH, ("/trace/items/0/glyph", "7"))),
    ("a word without its letter", "no a in chien", put(FRENCH, ("/trace/items/0/word", "chien"))),
    ("more letters in a go than there are", "in one go", put(FRENCH, ("/trace/items", FRENCH["trace"]["items"][:3]))),
    ("a letter twice", "twice", put(FRENCH, ("/trace/items/1", FRENCH["trace"]["items"][0]))),
    # moving
    ("no player", "none is", put(DRAGON, ("/move/things/0", dict(CLOUD, name="Puff")))),
    ("two players", "2 are", put(DRAGON, ("/move/things/1/moves", "player"), ("/move/things/1/touch", "nothing"))),
    ("a player that is caught", "is the player", put(DRAGON, ("/move/things/0/touch", "win"))),
    ("three of the player", "there is one", put(DRAGON, ("/move/things/0/many", 3))),
    ("a star that does nothing", "Nothing happens", put(DRAGON, ("/move/things/1/touch", "nothing"))),
    ("a thing never met", "never meet", put(DRAGON, ("/move/steer", "side to side"), ("/move/things/1/moves", "still"))),
    ("a number to reach and nothing counts", "nothing in the game counts", put(DRAGON, ("/move/things/1/touch", "wall"))),
    ("only walls", "nothing to catch", put(DRAGON, ("/move/things/1/touch", "wall"), ("/move/things/2/touch", "wall"), ("/numbers", dict(parts.IDLE, seconds=60)), ("/pages/3", GONE), ("/pages/1/words", []))),
    ("too many at once", "room for 24", put(DRAGON, ("/move/things", DRAGON["move"]["things"][:1] + [dict(CLOUD, name=n, many=6) for n in "abcde"]))),
    ("a thing twice", "twice", put(DRAGON, ("/move/things/3", dict(CLOUD, name="star")))),
    ("hit by nothing", "throws nothing", put(DIVER, ("/move/throw", GONE))),
    ("a harpoon that hits nothing", "hits nothing", put(DIVER, ("/move/things/1/hit", "nothing"), ("/move/things/2/hit", "nothing"))),
    ("a power nothing gives", "gives the power", put(DIVER, ("/move/things/2/hit", "point"))),
    ("a power that is not said", "does not say which", put(DIVER, ("/move/power", GONE))),
    ("a power that does nothing", "would do nothing", put(DIVER, ("/move/throw/many", 3))),
    ("no tap left to throw", "no tap left", put(DIVER, ("/move/steer", "tap to rise"))),
    ("thrown where nobody looks", "throws up or down", put(DIVER, ("/move/throw/way", "right"))),
    ("a still thing that gets away", "never gets away", put(DIVER, ("/move/things/1/moves", "still"))),
    ("nothing to stop it with", "no way to stop", put(DIVER, ("/move/things/1/hit", "nothing"), ("/move/things/1/touch", "life"))),
    ("a rare thing, four at once", "now and then", put(DIVER, ("/move/things/2/many", 4))),
    ("a player that is rare", "is the player", put(DIVER, ("/move/things/0/rare", True))),
    # jumping
    ("no ground to jump from", "needs ground", put(FROG, ("/move/ground", GONE))),
    ("ground nobody can see", "cannot be told", put(FROG, ("/move/ground", "night"))),
    ("ground and no jump", "only for a player who jumps", put(DRAGON, ("/move/ground", "leaf"))),
    ("a puddle and no jump", "only for a player who jumps", put(DRAGON, ("/move/things/2/moves", "along"))),
    ("a jump over what falls", "meets only", put(FROG, ("/move/things/1/moves", "falls"))),
    ("a wall in the road", "cannot walk round", put(FROG, ("/move/things/1/touch", "wall"))),
    ("danger in the air", "cannot turn away", put(FROG, ("/move/things/1/moves", "across"), ("/move/things/1/away", GONE))),
    ("a puddle that must not get by", "nobody stops them all", put(FROG, ("/move/things/1/away", "life"))),
    ("a point whatever happens", "whatever the player does", put(FROG, ("/move/things/1/touch", "nothing"))),
    ("a point for a star that fell", "does not come along the ground", put(DRAGON, ("/move/things/2/away", "point"))),
    ("a coin that comes by itself", "without doing anything", put(FROG, ("/move/things/1/touch", "power"), ("/move/power", {"does": "slow", "seconds": 8}))),
    ("a win that comes by itself", "without doing anything", put(FROG, ("/move/things/2", dict(CLOUD, name="Home", moves="along", touch="win", many=1)))),
    ("no tap left to throw with a jump", "no tap left", put(FROG, ("/move/throw", DIVER["move"]["throw"]), ("/move/things/1/hit", "point"))),
    # a board
    ("a crooked map", "not all of one length", put(BOARD, ("/board/rows/0", "P.."))),
    ("a square nobody knows", "nothing says what it is", put(BOARD, ("/board/rows/0", "P.C..#.Z"))),
    ("a thing not on the map", "nowhere on the map", put(BOARD, ("/board/legend/Z", {"name": "Bat", "picture": "coin", "is": "danger"}))),
    ("no player on the map", "one player", put(BOARD, ("/board/legend/P/is", "danger"))),
    ("no way through", "no safe way", put(BOARD, ("/board/rows/4", "...#..##"), ("/board/rows/5", ".#C.#.#G"), ("/board/rows/3", "C#...D##"))),
    ("a coin behind a wall", "cannot be reached", put(BOARD, ("/board/rows/0", "P#C#.#.."), ("/board/rows/1", ".###...C"))),
    ("speed where nothing moves", "moves by itself", put(BOARD, ("/numbers/speed", 3))),
    # cards, a story, a beat, sorting
    ("a card in two pairs", "in two pairs", put(CARDS, ("/cards/pairs/1", {"a": CARDS["cards"]["pairs"][0]["b"], "b": "moose"}))),
    ("two scenes with one number", "same number", put(STORY, ("/story/scenes/1/n", 1))),
    ("no first scene", "begins at scene 1", put(STORY, ("/story/scenes/0/n", 9))),
    ("a choice that leads nowhere", "there is none", put(STORY, ("/story/scenes/0/choices/0/to", 20))),
    ("two choices that say the same", "say the same", put(STORY, ("/story/scenes/0/choices/1/say", STORY["story"]["scenes"][0]["choices"][0]["say"]))),
    ("a scene nobody reaches", "Nothing leads to", put(STORY, ("/story/scenes/5", {"n": 6, "text": "Nobody is here.", "choices": []}))),
    ("a story that goes round", "never comes to an end", put(STORY, ("/story/scenes/3/choices", [{"say": "Back", "to": 1}]), ("/story/scenes/4/choices", [{"say": "Back", "to": 1}]))),
    ("a beat with no rest", "a rest", put(BEAT, ("/beat/pattern", "xxxxxxxx"))),
    ("a beat that is silent", "two taps", put(BEAT, ("/beat/pattern", "x......."))),
    ("a box that is not there", "goes into box 4", put(SORT, ("/sort/bins/3", GONE))),
    ("a box for nothing", "Nothing goes into", put(SORT, ("/sort/items", [dict(i, bin=0) for i in SORT["sort"]["items"]]))),
]


class Checks(unittest.TestCase):
    def test_the_games_written_out_are_games(self):
        for name, game in FIXTURES.items():
            self.assertEqual(check.faults(game), [], name)

    def test_french_has_every_letter(self):
        glyphs = "".join(i["glyph"] for i in FRENCH["trace"]["items"])
        self.assertEqual(sorted(glyphs), sorted("abcdefghijklmnopqrstuvwxyz" + "éèêàçîôùœ"))
        self.assertEqual([i for i in FRENCH["trace"]["items"] if "word" not in i], [])

    def test_each_rule_has_a_game_that_breaks_it(self):
        for what, say, game in BROKEN:
            with self.subTest(what):
                found = check.refuses(game)
                self.assertTrue(any(say in f.why for f in found), "%s: %r" % (what, [f.why for f in found]))

    def test_what_a_fault_offers_settles_it(self):
        """Taking the edits a fault offers never leaves that fault standing."""
        for what, say, game in BROKEN:
            if shape.faults(game):
                continue
            for f in check.refuses(game):
                if say in f.why and f.fix:
                    with self.subTest(what):
                        new = copy.deepcopy(game)
                        for e in f.fix:
                            edit._one(new, e, "set")
                        self.assertNotIn((f.path, f.why), [(g.path, g.why) for g in check.faults(new)])

    def test_every_fault_is_a_sentence_without_the_makers_words(self):
        for what, _say, game in BROKEN:
            for f in check.faults(game):
                with self.subTest(what):
                    self.assertRegex(f.why, r"^[\"\w{].*[.?]$")
                    self.assertNotRegex(f.why, r"/|JSON|schema|null|None|True|False|\[|_")

    def test_the_limits_are_the_consoles(self):
        text = (ROOT / "src/wasm/CardGame.h").read_text(encoding="utf-8")
        room = {k: int(v) - 1 for k, v in re.findall(r"char (\w+)\[(\d+)\]", text)}
        rule = shape.SCHEMA["properties"]
        self.assertEqual([shape.resolve(rule[k])["maxLength"] for k in ("title", "subtitle", "blurb")],
                         [room[k] for k in ("title", "subtitle", "blurb")])


class Start(unittest.TestCase):
    def test_every_choice_of_parts_is_a_game(self):
        names = list(parts.NAMES)
        for some in itertools.chain(*(itertools.permutations(names, n) for n in (1, 2, 3))):
            game = start.game(some[0], some[1:])
            self.assertEqual([f.why for f in check.faults(game)], [], some)

    def test_what_was_said_is_in_it(self):
        game = start.game("move", title="Ember", player="dragon", others=[{"name": "stars", "is": "good"}, {"name": "rain clouds", "is": "bad"}])
        self.assertEqual([t["picture"] for t in game["move"]["things"]], ["dragon", "star", "rain_cloud"])
        self.assertEqual(game["id"], "ember")
        self.assertEqual(start.game("trace", words="teach french handwriting")["trace"]["items"], FRENCH["trace"]["items"])
        self.assertEqual(len(start.game("choose", words="my seven times table")["choose"]["items"]), 12)

    def test_a_frog_jumps_over_puddles(self):
        game = start.game("move", title="Hop", player="frog", others=[{"name": "puddles", "is": "bad"}], steer=parts.JUMP)
        self.assertEqual(check.faults(game), [])
        frog, puddle, star = game["move"]["things"]
        self.assertEqual((puddle["picture"], puddle["moves"], puddle["touch"], puddle["away"]), ("puddle", "along", "life", "point"))
        self.assertEqual((game["numbers"]["goal"], game["numbers"]["lives"], game["subtitle"]), (20, 3, "Tap to jump."))
        home = start.game("move", player="fox", others=[{"name": "home", "is": "place"}], steer=parts.JUMP)
        self.assertEqual([p.get("picture") for p in home["pages"] if p["kind"] == "end"], ["house"])
        self.assertNotIn("win", [t["touch"] for t in home["move"]["things"]])
        for word in ("", "x" * 60, "puddle", "Star", "a b"):
            for some in (("move",), ("choose", "move"), ("move", "story", "trace")):
                game = start.game(some[0], some[1:], player=word, others=[{"name": word, "is": i} for i in ("good", "place")], steer=parts.JUMP)
                self.assertEqual([f.why for f in check.faults(game)], [], (some, word))

    def test_a_game_can_begin_to_jump_and_stop(self):
        """The one change of how the player moves brings the rest with it."""
        for game in (DRAGON, start.game("move", player="fox")):
            jumps = edit.change(game, [{"set": "/move/steer", "to": parts.JUMP}], settle=True).game
            self.assertIn("ground", jumps["move"])
            for behind in colours.NAMES:       # whatever is behind it, the ground offered is seen
                seen = [f for f in check.faults(put(FROG, ("/look/ground", behind), ("/move/ground", behind))) if f.path == "/move/ground"]
                self.assertGreater(colours.contrast(seen[0].fix[0]["to"], behind), 1.5, behind)
            for steer in ("side to side", "follow finger", "tap to rise"):
                back = edit.change(jumps, [{"set": "/move/steer", "to": steer}], settle=True).game
                self.assertNotIn("ground", back["move"])
                self.assertEqual(check.refuses(back), [])

    def test_odd_words_still_give_a_game(self):
        for word in ("", "\u661f", "x" * 60, "Star", "rain cloud", "l'été \u2013 \u201cici\u201d", "{it}", "1", "a b"):
            for part in parts.NAMES:
                game = start.game(part, title=word, player=word, topic=word, others=[{"name": word, "is": i} for i in ("good", "bad", "place")])
                self.assertEqual([f.why for f in check.faults(game)], [], (part, word))


class Ready(unittest.TestCase):
    def test_every_set_is_a_game(self):
        for s in ready.SETS.values():
            for part, block in s.blocks.items():
                game = start.game(part, words=s.name)
                with self.subTest("%s, %s" % (s.name, part)):
                    self.assertEqual(game[part], block)
                    self.assertEqual([f.why for f in check.faults(game)], [])

    def test_no_wrong_answer_is_right(self):
        for s in ready.SETS.values():
            for item in s.blocks.get("choose", {"items": []})["items"]:
                also = {i["answer"] for i in s.blocks["choose"]["items"] if (i["ask"], i.get("picture"), i.get("count")) ==
                        (item["ask"], item.get("picture"), item.get("count"))}
                self.assertFalse(also & set(item["wrong"]), (s.name, item))
                self.assertEqual(len(set(item["wrong"])), {"spelling": 2, "true or false": 1}.get(s.name, 3), (s.name, item))

    def test_found_by_its_words(self):
        for words, name in (("teach french handwriting", "french letters"), ("I want my times tables", "times tables"),
                            ("the 7 times table", "7 times table"), ("trace the numbers 1 to 9", "writing numbers"),
                            ("a quiz about planets", "planets"), ("animals and their babies", "animals and babies"),
                            ("learn Spanish words", "spanish words"), ("capitals of the world", "capitals")):
            self.assertEqual(ready.find(words).name, name, words)
        self.assertIsNone(ready.find("a dragon who catches stars"))

    def test_capitals_are_those_of_flags(self):
        towns = dict(ready.capitals())
        self.assertEqual((towns["France"], towns["Australia"], towns["Japan"]), ("Paris", "Canberra", "Tokyo"))
        self.assertGreater(len(towns), 35)

    def test_the_number_left_out(self):
        """In nothing the maker brings: no picture, set, first game or fixture."""
        for what in [FIXTURES, {n: s.blocks for n, s in ready.SETS.items()}, {p: start.game(p) for p in parts.NAMES},
                     ready.table(7)]:
            self.assertNotRegex(json.dumps(what, ensure_ascii=False).lower(), r"(?<!\d)13(?!\d)|thirteen")


    def test_asked_for_by_people(self):
        """What people asked the maker for finds its set (talk/bench)."""
        for words, part, name in (
                ("My daughter is learning to write in French. She should trace the small letters", "trace", "french letters"),
                ("a story about a lost penguin where you choose what he does", "story", "lost penguin"),
                ("Put the story pictures in order", "sort", "what comes first"), ("Tell the time on a clock", "choose", "telling the time"),
                ("Match the flag to the country", "cards", "flags"), ("Feed the right food to each animal", "sort", "feed the animals"),
                ("asking the capitals of Europe with four answers", "choose", "capitals"),
                ("draw along the wavy line with your finger", "trace", "drawing shapes"),
                ("socks go in one drawer and shirts in the other", "sort", "laundry"),
                ("a frog jumping across lily pads that sink", None, None), ("a hot air balloon that floats up", None, None)):
            self.assertEqual(getattr(ready.find(words, part), "name", None), name, words)

    def test_a_story_has_more_than_one_end(self):
        for s in ready.SETS.values():
            if "story" in s.blocks:
                self.assertGreater(sum(not scene["choices"] for scene in s.blocks["story"]["scenes"]), 1, s.name)


class Languages(unittest.TestCase):
    def test_spanish_is_written_as_it_is(self):
        """Its two opening signs stay, also in a game that had plain letters, and the answer gets a line to itself."""
        game = copy.deepcopy(FIXTURES["quiz_spanish"])
        self.assertTrue(game["choose"]["items"][0]["ask"].startswith("\u00bf"))
        game["pages"][3]["words"] = ["No, era: {it}."]
        done = edit.mend(game)
        self.assertEqual(done.game["choose"], FIXTURES["quiz_spanish"]["choose"])
        self.assertEqual(done.game["pages"][3]["words"], ["No, era:", "{it}"])
        self.assertEqual(letters.encode("\u00bfQu\u00e9? \u00a1S\u00ed!"), b"\x89Qu\x80e? \x88S\x80i!")
        plain = edit.mend(put(QUIZ, ("/letters", "plain"), ("/choose/items/0/ask", "\u00bfWho?")))
        self.assertEqual((plain.game["letters"], plain.game["choose"]["items"][0]["ask"]), ("latin", "\u00bfWho?"))

    def test_other_writing_is_said_once(self):
        for text, name in (("\u092c\u093f\u0932\u094d\u0932\u0940", "Hindi"), ("\u043a\u043e\u0442", "Cyrillic"), ("\u732b", "Chinese")):
            game = put(QUIZ, ("/title", text), ("/subtitle", text), ("/choose/items/0/ask", text))
            found = check.faults(game)
            self.assertEqual(len(found), 1)
            self.assertIn("written in %s letters" % name, found[0].why)
            self.assertRaises(edit.Refused, edit.mend, game)


class Pictures(unittest.TestCase):
    def test_each_can_be_used(self):
        for name, p in pictures.LIBRARY.items():
            self.assertEqual(shape.faults({"grid": p["grid"]}, shape.SCHEMA["properties"]["pictures"]["additionalProperties"]), [], name)
            self.assertRegex(name, shape.SCHEMA["$defs"]["pic"]["pattern"])
            self.assertGreater(sum(c != "." for row in p["grid"] for c in row), 20, name)

    def test_no_word_means_two(self):
        words = [w for n, p in pictures.LIBRARY.items() for w in [n.replace("_", " ")] + p["words"]]
        self.assertEqual(sorted({w for w in words if words.count(w) > 1}), [])

    def test_found_by_what_people_say(self):
        for said, name in (("the little dragon", "dragon"), ("rain clouds", "rain_cloud"), ("strawberries", "strawberry"),
                           ("foxes", "fox"), ("a big bad wolf", "wolf"), ("gizmo", None)):
            self.assertEqual(pictures.find(said), name, said)

    def test_the_file_is_what_the_drawings_give(self):
        some = ["dragon", "star", "bubble"]
        self.assertEqual({n: draw.library([n])[n] for n in some}, {n: pictures.LIBRARY[n] for n in some})


class Letters(unittest.TestCase):
    def test_every_letter_can_be_packed(self):
        for c in letters.ACCENTED:
            got = letters.encode(c)
            self.assertIn(len(got), (2, 3), c)
        self.assertEqual(letters.encode("{score} été, {title}!", "Œuf"), b"\x01 \x80et\x80e, \x87OEuf!")

    def test_all_35_french_letters_have_strokes(self):
        for hand in ("cursive", "print"):
            for i in FRENCH["trace"]["items"]:
                box = strokes.BOX[hand]
                for s in strokes.glyph(hand, i["glyph"]):
                    self.assertTrue(all(0 <= x <= box[0] and 0 <= y <= box[1] for x, y in s), i["glyph"])


class Edits(unittest.TestCase):
    def test_only_what_was_asked(self):
        got = edit.change(DRAGON, [{"set": "/numbers/speed", "to": 3}])
        self.assertEqual(got.label, "Speed 2 to 3")
        self.assertEqual(got.also, [])
        same = put(got.game, ("/numbers/speed", 2), ("/written_by", DRAGON["written_by"]))
        self.assertEqual(same, DRAGON)
        self.assertEqual(DRAGON["numbers"]["speed"], 2)

    def test_the_storyboards_changes(self):
        n = [i["glyph"] for i in FRENCH["trace"]["items"]].index("k")
        got = edit.change(FRENCH, [{"set": "/trace/items/%d/word" % n, "to": "kiwi"}, {"set": "/trace/items/%d/picture" % n, "to": "kiwi"}])
        self.assertEqual(got.label, "K: koala to kiwi")
        self.assertIn("kiwi", got.game["pictures"])
        self.assertNotIn("koala", got.game["pictures"])
        got = edit.change(got.game, [{"remove": "/trace/items/22"}])
        self.assertEqual((got.label, len(got.game["trace"]["items"])), ("W out", 34))
        self.assertEqual(edit.change(DRAGON, [{"set": "/numbers/lives", "to": 5}]).label, "Hearts 3 to 5")

    def test_refused_and_nothing_changed(self):
        was = copy.deepcopy(DRAGON)
        for edits, say in (([{"set": "/numbers/lives", "to": 0}], "no hearts"), ([{"set": "/numbers/speed", "to": 9}], "the most is 5"),
                           ([{"set": "/move/things/7/many", "to": 1}], "no"), ([{"remove": "/move"}], "nothing of it"),
                           ([{"set": "/written_by/x", "to": "person"}], "own note"), ([{"set": "/numbers/speed"}], "not a change"),
                           ([{"go": "/x"}], "not a change"), (["x"], "not a change"), ([{"set": "", "to": 1}], "no such place"),
                           ([{"add": "/title", "item": 1}], "Nothing can be added"), ([{"move": "/pages/0", "to": 9}], "cannot go"),
                           ([{"add": "/pages", "item": {}, "at": True}], "nothing goes there"), ([{"remove": "/pages/x"}], "no number"),
                           ([{"set": "/numbers/speed", "to": 3}, {"set": "/numbers/speed", "to": True}], "whole number")):
            with self.subTest(edits):
                with self.assertRaises(edit.Refused) as no:
                    edit.change(DRAGON, edits)
                self.assertIn(say, no.exception.why)
                self.assertEqual(DRAGON, was)

    def test_settled_and_said(self):
        got = edit.change(DRAGON, [{"remove": "/move/things/2"}], settle=True)
        self.assertEqual(check.refuses(got.game), [])
        self.assertEqual(got.game["numbers"]["lives"], 0)
        self.assertTrue(got.also)

    def test_who_wrote_what_follows_its_words(self):
        game = put(QUIZ, ("/written_by", {"/choose/items/2/ask": "model", "/choose/items/5": "model"}))
        got = edit.change(game, [{"move": "/choose/items/2", "to": 0}, {"remove": "/choose/items/3"}]).game
        self.assertEqual({k: v for k, v in got["written_by"].items()}, {"/choose/items/0/ask": "model", "/choose/items/4": "model"})
        self.assertEqual(len(edit.unread(got)), 6)
        mine = edit.change(got, [{"set": "/choose/items/4/ask", "to": "Who is this?"}]).game
        self.assertNotIn("/choose/items/4/ask", [p for p, _t in edit.unread(mine)])
        read = edit.read(mine, [p for p, _t in edit.unread(mine)])
        self.assertEqual((edit.unread(read), check.refuses(read)), ([], []))
        self.assertEqual(edit.read(mine, ["/title"])["written_by"], mine["written_by"])

    def test_a_part_taken_out_is_refused_in_words(self):
        for settle in (True, False):
            with self.assertRaises(edit.Refused):
                edit.change(FROG, [{"remove": "/move"}], settle=settle)

    def test_no_list_of_edits_gives_a_game_that_is_not_one(self):
        dice, done, refused = random.Random(20), 0, 0
        games = list(FIXTURES.values()) + [QUIZ, BOARD, CARDS, STORY, BEAT, SORT, start.game("choose", ("sort", "move"))]
        junk = [0, 1, 3, 7, -1, True, "", "star", "Red", "é", None, [], {}, "none", "both", "falls", "life", "wall", ["x"], 2.5]
        for turn in range(1500):
            game = games[dice.randrange(len(games))]
            was, text = copy.deepcopy(game), json.dumps(game)
            paths = [p for p, _v in _all(game)]
            edits = []
            for _ in range(dice.randint(1, 3)):
                p, kind = dice.choice(paths), dice.choice(("set", "set", "set", "add", "remove", "move"))
                value = dice.choice(junk) if dice.random() < 0.7 else copy.deepcopy(dice.choice(list(_all(game)))[1])
                edits.append({"set": {"set": p, "to": value}, "add": {"add": p.rsplit("/", 1)[0] or p, "item": value},
                              "remove": {"remove": p}, "move": {"move": p, "to": dice.randint(0, 5)}}[kind])
            try:
                got = edit.change(game, edits, settle=turn % 2 == 0).game
                self.assertEqual(check.refuses(got), [], edits)
                done += 1
            except edit.Refused as no:
                self.assertTrue(no.why and no.where, edits)
                refused += 1
            self.assertEqual(json.dumps(game), text, edits)
            self.assertEqual(game, was)
        self.assertGreater(min(done, refused), 50)


def _all(value, path=""):
    if path:
        yield path, value
    if isinstance(value, (dict, list)):
        for k, v in (value.items() if isinstance(value, dict) else enumerate(value)):
            yield from _all(v, "%s/%s" % (path, k))


class Kept(unittest.TestCase):
    def test_back_and_forward_and_nothing_lost(self):
        with tempfile.TemporaryDirectory() as tmp:
            h = history.History(Path(tmp) / "dragonstars")
            self.assertEqual((h.now(), h.undo()), ((0, None), None))
            h.keep(DRAGON, "Made", {"game.wasm": b"one"})
            fast = edit.change(DRAGON, [{"set": "/numbers/speed", "to": 3}])
            h.keep(fast.game, fast.label)
            self.assertEqual((h.undo(), h.now()[1], h.undo()), (1, DRAGON, None))
            self.assertEqual((h.redo(), h.now()[1], h.redo()), (2, fast.game, None))
            h.undo()
            other = edit.change(DRAGON, [{"set": "/numbers/lives", "to": 5}])
            self.assertEqual(h.keep(other.game, other.label), 3)
            self.assertEqual((h.redo(), h.undo()), (None, 1))
            self.assertEqual([v["label"] for v in h.versions()], ["Made", "Speed 2 to 3", "Hearts 3 to 5"])
            self.assertEqual([v["from"] for v in h.versions()], [0, 1, 1])
            self.assertEqual((h.open(2), h.now()[1], h.undo()), (2, fast.game, 1))
            self.assertEqual((h.path(1) / "game.wasm").read_bytes(), b"one")

    def test_a_computer_switched_off_in_the_middle(self):
        with tempfile.TemporaryDirectory() as tmp:
            h = history.History(tmp)
            h.keep(DRAGON, "Made")
            (Path(tmp) / "0002.part").mkdir()
            (Path(tmp) / "0002.part/description.json").write_text("{", encoding="utf-8")
            (Path(tmp) / "now.json").write_text('{"n": 9', encoding="utf-8")
            self.assertEqual(h.now(), (1, DRAGON))
            self.assertEqual(h.keep(FRENCH, "Another"), 2)
            self.assertEqual(h.now(), (2, FRENCH))


class Colours(unittest.TestCase):
    def test_a_colour_is_one_colour_everywhere(self):
        """The console draws them, the page shows them to be chosen, and the
        checks measure them: three lists of sixteen, and one set of colours."""
        source = (ROOT / "wasm/engine/pack.h").read_text(encoding="utf-8").split("#define BGE_COLOURS", 1)[1].split("}", 1)[0]
        drawn = [(name, int(value, 16)) for value, name in re.findall(r"0x([0-9A-F]{4}) /\* (\w+)", source)]
        drawn = [(name, ((c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31)) for name, c in drawn]
        page = json.loads((ROOT / "tools/game_maker/web/page.json").read_text(encoding="utf-8"))["colours"]
        self.assertEqual(len(drawn), 16)
        self.assertEqual(drawn, list(colours.RGB.items()))
        self.assertEqual(drawn, [(c["name"], tuple(bytes.fromhex(c["hex"][1:]))) for c in page])


if __name__ == "__main__":
    unittest.main()
