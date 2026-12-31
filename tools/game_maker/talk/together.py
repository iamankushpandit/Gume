# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Questions, pairs and things that the two of them say, one after another.

For what nothing is ready about. Each is walled like anything said, held to
the room its screen has, and joins the game as a person's: once there are
enough for a game it is on the screen, and it grows with each one more.
"""

import re

from describe import letters, wall_out

from . import first, match, wall_in
from .lines import fill
from .writing import MOST

LEAST = {"choose": 2, "cards": 3, "sort": 4}
STEPS = {"choose": ("ask", "answer", "wrong"), "cards": ("a", "b"), "sort": ("thing",)}
ROOM = {"ask": 40, "answer": 24, "wrong": 24, "a": 16, "b": 16, "thing": 16, "place": 16}
LIST = {"choose": "items", "cards": "pairs", "sort": "items"}
_ENOUGH = re.compile(r"^(?:that is |that's |thats |we are |we're |i am |i'm )?(?:all|enough|finished|done|the end|it|everything)(?: now| thanks| thank you)?$")
_AGAIN = re.compile(r"^(?:undo|go back|back|not that|no not that|wrong|take (?:it|that) back)$")
_ASKS = re.compile(r"^(?:what|which|who|whose|where|when|why|how|is|are|do|does|did|can|has|have|was|were|will)\b", re.I)
_NUMBER = re.compile(r"\bhow (?:many|old|much|far|long|tall|high|big|heavy|fast)\b|\bnumber\b|\bwhat (?:year|age)\b|"
                     r"\d\s*(?:times|plus|minus|and|add|take away|divided by|from|x|\+|-|/|\*)\s*\d|\b(?:times|plus|minus|half of|double)\b")
_LEAD = re.compile(r"^(?:(?:the )?(?:right |wrong |first |next |second )*(?:question|answer|answers|ones?|card)(?: is| are)|it is|it's|um+|er+|ok(?:ay)?|so)\b[\s,:]*", re.I)


class Together:
    def __init__(self, part, topic="", places=()):
        self.part, self.topic = part, topic
        self.places = [first.up(p)[:ROOM["place"]] for p in places][:4]
        self.new, self.held = {}, []    # one being said; whole ones, until there are enough for a game
        self.begun, self.at = False, 0

    # ---- what is asked next
    @property
    def step(self):
        if self.part == "sort" and len(self.places) < 2:
            return "place"
        return STEPS[self.part][len(self.new)]

    def items(self, game):
        return game[self.part][LIST[self.part]] if self.begun else self.held

    def line(self, game):
        """(the line that asks for it, its slots)"""
        n, step = len(self.items(game)), self.step
        more = "next" if self.enough(game) else "more"
        if self.part == "choose" and step == "ask":
            return ("ours_ask_first", {}) if not n else ("ours_ask_" + more, {"n": "%d question%s" % (n, "" if n == 1 else "s")})
        if self.part == "cards" and step == "a":
            return ("ours_a_first", {}) if not n else ("ours_a_" + more, {"n": "%d pair%s" % (n, "" if n == 1 else "s")})
        if step == "thing":
            return "ours_thing", {"place": self.places[self._place(game)]}
        return "ours_" + step, {}

    def _place(self, game):
        """Whose turn it is: the first with nothing yet, else the next one round."""
        have = {i["bin"] for i in self.items(game)}
        return next((i for i in range(len(self.places)) if i not in have), self.at % len(self.places))

    def enough(self, game):
        items = self.items(game)
        return len(items) >= LEAST[self.part] and (self.part != "sort" or {i["bin"] for i in items} == set(range(len(self.places))))

    def full(self, game):
        return len(self.items(game)) >= MOST[self.part]

    # ---- what was said
    def ends(self, text):
        return not self.new and _ENOUGH.match(match.plain(text)) is not None

    def back(self, text):
        return _AGAIN.match(match.plain(text)) is not None

    def step_back(self):
        """What was said last is asked for again. False when nothing was."""
        if self.new:
            self.new.popitem()
            return True
        return False

    def reopen(self, game):
        """Back to before there was a game, without the last one."""
        self.held, self.begun = self.items(game)[:-1], False

    def take(self, text, game):
        """("no", line) when it cannot be used, ("more", "") when another word
        is needed, or ("whole", items)."""
        step = self.step
        if step == "ask" and "?" in text[:-1]:          # both in one breath
            text, _q, rest = text.partition("?")
            no = self._word("ask", text + "?", game)
            if no:
                return "no", no
            return self.take(rest, game) if re.search(r"\w", rest) else ("more", "")
        if step in ("answer", "wrong") and not match.asks_the_word(self.new["ask"]) and _NUMBER.search(same(self.new["ask"]) + " " + match.figures(self.new["ask"].lower())):
            text = _LEAD.sub("", text.strip())
            if step == "answer":
                text = number(text)
            else:               # said one after another, there may be no comma
                text = ", ".join(number(w) for w in re.split(r"\s*(?:[,;]|\band\b|\bor\b)\s*", match.figures(text)) if w.strip())
                if re.fullmatch(r"[\d ,]+", text):
                    text = ", ".join(re.findall(r"\d+", text))
        if step in ("wrong", "thing", "place"):
            words = [w for w in (self._clean(step, w) for w in re.split(r"\s*(?:[,;]|\band\b|\bor\b)\s*", text)) if w]
            for w in words:
                no = self._no(step, w)
                if no:
                    return "no", no
            return self._several(step, list({self._key(w): w for w in words}.values()), game)
        two = re.split(r"\s*(?:,|\band\b|\bwith\b)\s*", text)
        if step == "a" and len(two) == 2 and all(re.search(r"\w", t) for t in two):
            no = self._word("a", two[0], game)
            return ("no", no) if no else self.take(two[1], game)
        no = self._word(step, text, game)
        if no:
            return "no", no
        if len(self.new) < len(STEPS[self.part]):
            return "more", ""
        return self._whole()

    def _whole(self):
        item, self.new = self.new, {}
        return "whole", [item]

    def _key(self, text):
        """What makes two answers the same one."""
        return wall_in.flat(text) if match.asks_the_word(self.new.get("ask", "")) else same(text)

    def _several(self, step, words, game):
        if step == "wrong":
            words = [w for w in words if self._key(w) != self._key(self.new["answer"])][:3]
            if not words:
                return "no", "ours_wrong_right"
            self.new["wrong"] = words
            return self._whole()
        if step == "place":
            if not 2 <= len(words) <= 4:
                return "no", "ours_place_many"
            self.places = words
            return "more", ""
        have = {same(i["thing"]) for i in self.items(game)}
        words = [w for w in words if same(w) not in have]
        if not words:
            return "no", "ours_twice"
        place = self._place(game)
        self.at = place + 1
        return "whole", [{"thing": w, "bin": place} for w in words]

    def _word(self, step, text, game):
        text = self._clean(step, text)
        no = self._no(step, text)
        if no:
            return no
        if step in ("ask", "a") and same(text) in {same(i[step]) for i in self.items(game)}:
            return "ours_twice"
        self.new[step] = text
        return ""

    @staticmethod
    def _clean(step, text):
        text = _LEAD.sub("", letters.tidy(text).strip(" ,;:")).strip(" ,;:")
        text = text if text.endswith("...") else text.rstrip(".! ")
        if step == "ask" and _ASKS.match(text) and not text.endswith("?"):
            text += "?"
        return first.up(text)

    @staticmethod
    def _no(step, text):
        """Why this has no place on the screen, as a line; or ""."""
        if not re.search(r"\w", text) or wall_in.unfit(text):
            return "ours_no"
        if len(text) > ROOM[step]:
            return "ours_long"
        return "ours_no" if wall_out.why_not(text, "latin") else ""

    # ---- into the game
    def into(self, game, items):
        """These in the game: in place of what it had when they are the first."""
        name, block = LIST[self.part], game[self.part]
        mark = {"/%s/%s/%d" % (self.part, name, n): "person" for n in range(len(block[name]) * self.begun, MOST[self.part])}
        if self.begun:
            block[name] = block[name] + items
        else:
            block[name] = list(items)
            game["written_by"] = {p: w for p, w in game["written_by"].items() if not p.startswith("/%s/" % self.part)}
            if self.part == "sort":
                block["bins"] = [{"name": p} for p in self.places]
        block[name] = block[name][:MOST[self.part]]
        game["written_by"].update({p: who for p, who in mark.items() if int(p.rsplit("/", 1)[1]) < len(block[name])})
        if letters.strange(repr(block[name]), "plain"):
            game["letters"] = "latin"
        first.drop_unused(game, list(game["pictures"]))
        return game


def same(text):
    return match.figures(wall_in.flat(text))


def number(text):
    """An answer to a question that asks for a number, in figures if it is one:
    "fifty-six" and "too" as "56" and "2"."""
    low = match.figures(match.counted(match.plain(text).strip(" .,:"), True))
    return low if re.match(r"\d", low) else text


def asks_for(part, topic):
    """The line that offers to make them together."""
    return ("together_" if topic else "together_that_") + part


def picks(brain, more=()):
    # The model last: of its quizzes most had something wrong in them (bench/run_words.py).
    out = [("we", "together_we"), ("ready", "together_ready")] + ([("model", "together_model")] if brain and brain.can() else [])
    return [{"id": i, "text": fill(line)} for i, line in out]
