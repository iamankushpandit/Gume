# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Questions, pairs, things and scenes that the model writes behind the talk.

One item at a time joins the game, each through the wall. Until there are
enough of them the game plays with ready ones, so it can always be played.
"""

import re

from describe import edit as editing
from describe import wall_out

from . import first, match, wall_in

ENOUGH = {"choose": 4, "cards": 4, "sort": 4, "story": 7}
MOST = {"choose": 40, "cards": 10, "sort": 40}       # as many as a game may have
WANTED = {"choose": 10, "cards": 6, "sort": 10, "story": 7}
_LETTERS = re.compile(r"[\w ,.!?¿¡'\"()+=:&%/-]+")
# Written with accents, which a game then has to be told of.
_CUT = re.compile(r"\b(?:a|an|the|of|with|and|or|to|in|on|at|for|from|is|are|that|which|by|its)$")
_ACCENTED = re.compile(r"\b(?:spanish|french|german|italian|portuguese)\b")


def _binned(examples):
    """Whether the ready sorting set that these words find has a place for each."""
    block = first.find(" ".join(examples), "sort")
    places = " ".join(b["name"].lower() for b in block["bins"]) if block else ""
    return bool(block) and all(w in places for w in examples)


def wants_content(guess):
    """Whether what was asked for is not there until somebody writes it."""
    if guess.main == "sort":
        return len(guess.examples) >= 2 and not _binned(guess.examples) or bool(guess.topic) and not first.find(guess.topic, "sort")
    return guess.main in ("choose", "cards") and bool(guess.topic) and guess.set != "times tables" and not first.find(guess.topic, guess.main)


def _list(game, base):
    _, part, name = base.split("/")
    return game[part][name]


def for_game(game, guess):
    """A Writer, or None when what is ready is all it needs."""
    part, topic = game["parts"]["main"], guess.topic
    if part == "choose" and topic and not first.find(topic, "choose"):
        return Writer(part, topic)
    if part == "cards" and topic and not first.find(topic, "cards"):
        return Writer(part, topic)
    if part == "sort" and len(guess.examples) >= 2 and not _binned(guess.examples):
        return Writer(part, topic or "things that go in " + ", ".join(guess.examples[:4]), [first.up(w)[:16] for w in guess.examples[:4]])
    if part == "story" and not first.ready_story(game):
        return Writer(part, "a %s" % guess.player if guess.player else "a journey")
    return None


class Writer:
    def __init__(self, part, topic, bins=()):
        self.part, self.topic, self.bins, self.items = part, topic, list(bins), []
        self.letters = "latin" if _ACCENTED.search(topic.lower()) else "plain"

    def have(self):
        return [i.get("ask") or i.get("a") or i.get("thing") or i.get("text", "")[:40] for i in self.items]

    def left(self):
        return max(1, WANTED[self.part] - len(self.items))

    def take(self, item, table):
        """The paths that are new in the game; [] while too few have come;
        None when the item was left out."""
        if not isinstance(item, dict) or len(self.items) >= WANTED[self.part] or not self._fit(item):
            return None
        self.items.append(item)
        if len(self.items) < ENOUGH[self.part]:
            return []
        joined = len(self.items) == ENOUGH[self.part]
        items = self.items if joined else self.items[-1:]
        table.everywhere(lambda game: self._join(game, items, joined))
        base = "/story/scenes" if self.part == "story" else "/%s/%s" % (self.part, self._name())
        there = table.game.get(self.part, {}).get(base.rsplit("/", 1)[1], [])
        if self.part == "story":
            return ["%s/%d" % (base, i) for i in range(len(there)) if there[i]["text"] == self.items[i]["text"]]
        return ["%s/%d" % (base, i) for i, one in enumerate(there) if one in items]

    def _name(self):
        return "pairs" if self.part == "cards" else "items"

    @staticmethod
    def _theirs(game, base):
        """The places in the list `base` that somebody has written or changed."""
        out = set()
        for p, who in game["written_by"].items():
            if who == "person" and (p + "/").startswith(base + "/"):
                rest = p[len(base) + 1:].split("/")[0]
                out |= {int(rest)} if rest else set(range(len(_list(game, base))))
        return out

    def _fit(self, item):
        texts = [t for v in item.values() for t in (v if isinstance(v, list) else [v]) if isinstance(t, str)]
        if not texts or not all(t.strip() == t and t and _LETTERS.fullmatch(t) and wall_in.outgoing(t) for t in texts):
            return False
        if any(wall_out.why_not(t, self.letters, self.part == "story") for t in texts):
            return False            # both walls: what the talk may say, and what a game may show
        if "13" in " ".join(texts):
            return False
        flat = [wall_in.flat(t) for t in texts]
        if self.part == "choose":
            figures = str if match.asks_the_word(item.get("ask", "")) else match.figures
            wrong = [figures(wall_in.flat(w)) for w in item.get("wrong", [])]
            right = figures(wall_in.flat(item.get("answer", "")))
            # The answer must not stand in its own question, nor among the wrong ones.
            if not item["ask"].rstrip().endswith(("?", "...", ".")):
                return False        # cut off by the form
            if any(len(t) >= 24 or _CUT.search(t) for t in [item["answer"]] + item.get("wrong", [])):
                return False
            if right in wrong or len(set(wrong)) != len(wrong) or not wrong or " %s " % right in " %s " % figures(flat[0]):
                return False
        if self.part == "sort" and not 0 <= item.get("bin", -1) < len(self.bins):
            return False
        if self.part == "cards" and flat[0] == flat[1]:
            return False
        key = "ask" if self.part == "choose" else "a" if self.part == "cards" else "thing" if self.part == "sort" else "text"
        return wall_in.flat(item[key]) not in [wall_in.flat(i[key]) for i in self.items]

    def _join(self, game, items, joined):
        """These in one version of the game. The first ones take the place of
        what was ready; what a person made stays, in every version."""
        if game["parts"]["main"] != self.part:
            return None
        if self.letters == "latin":
            game["letters"] = "latin"
        if self.part == "story":
            if self._theirs(game, "/story/scenes"):
                return None             # a story is one tree: theirs is not cut up for another
            game["story"]["scenes"] = self._tree(game["story"]["scenes"][0].get("picture"))
            game["written_by"].update({"/story/scenes/%d" % i: "model" for i in range(len(self.items))})
            return game
        name = self._name()
        base, into = "/%s/%s" % (self.part, name), game[self.part][name]
        if self.part == "sort" and [b["name"] for b in game["sort"]["bins"]] != self.bins:
            if not joined or self._theirs(game, base) or self._theirs(game, "/sort/bins"):
                return None             # their things belong in their own places
            game["sort"]["bins"] = [{"name": b} for b in self.bins]
        if joined:
            theirs = self._theirs(game, base)
            editing.taken_out(game, base, [n for n in range(len(into)) if n not in theirs])
            into[:] = [one for n, one in enumerate(into) if n in theirs]
        key = {"choose": "ask", "cards": "a", "sort": "thing"}[self.part]
        have = {wall_in.flat(str(one.get(key, ""))) for one in into}
        for item in items:
            if len(into) >= MOST[self.part] or wall_in.flat(item[key]) in have:
                continue
            into.append(dict(item))
            game["written_by"]["/%s/%s/%d" % (self.part, name, len(into) - 1)] = "model"
        first.drop_unused(game, list(game["pictures"]))
        return game

    def _tree(self, picture):
        """Seven scenes: one, then two, then four ends."""
        out = []
        for i, s in enumerate(self.items):
            scene = {"n": i + 1, "text": s["text"], "choices": []}
            if i < 3:
                scene["choices"] = [{"say": s["first"], "to": 2 * i + 2}, {"say": s["second"], "to": 2 * i + 3}]
            out.append(scene)
        if picture:
            out[0]["picture"] = picture
        return out
