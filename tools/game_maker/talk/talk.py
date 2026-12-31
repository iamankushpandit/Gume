# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""One talk: from the first word to a game, and nothing of it kept.

    talk = Talk(events, hooks, brain)      events(name, fields) is told everything
    talk.start()

A Talk is what is on the table, the question in hand and a few counts. What
was said is read by wall_in, matched, and let go: it is in no field, no event
but `heard`, no file and no log. Everything the maker says comes through
_say(), from lines.json, or from wording.py when that is switched on.

An adult runs it. Before anything else an adult says yes to being there, and
again after a long rest. Making, the card, reading, older versions and closing
are pressed; said aloud they are only answered with who presses them.

Every method may be called from any thread and comes back at once. What needs
a model writes goes through a Slot (brain.py) and comes back through _back().

No model decides anything here. The words of an idea are found by match.py, what
cannot be made by its word table, an answer by reply.py and a change by quick.py;
hurt and fear by wall_in.py. A model is handed no sentence that anybody said. It
may write a title and the game's own content; without one the talk is whole,
with what is ready and what the two of them say or write themselves.
"""

import copy
import functools
import json
import re
import threading
import time
from pathlib import Path

from describe import edit as editing
from describe import parts
from describe import ready as sets

from . import actions, first, lines, match, quick, reply, table, together, wall_in, writing
from .brain import Slot
from .wording import Wording

BANK = json.loads((Path(__file__).resolve().parent / "questions.json").read_text(encoding="utf-8"))
MOST = 4                # questions, however much is not said
REST = 20 * 60          # seconds of nothing, after which an adult is asked for again
WELCOME = [("Something to throw", "throw", {"pic": "bubble"}), ("Things to catch", "move", {"pic": "star"}),
           ("Questions to answer", "choose", {"pic": "question"}), ("Letters to trace", "trace", {"pic": "pencil"})]
# What each part looks like, when it is not sure which was meant.
LIKE = {"move": ("Things that move", "star"), "choose": ("Questions to answer", "question"), "trace": ("Lines to follow", "pencil"),
        "board": ("Steps on a map", "key"), "cards": ("Cards to turn over", "heart"), "story": ("A story to choose", "book"),
        "beat": ("A beat to tap", "drum"), "sort": ("Things to put in place", "box")}
OTHER = {"id": "other", "text": "Something else"}
YES_NO = [("yes", "Yes"), ("no", "No, another idea")]
_YES = re.compile(r"^(?:yes|yeah|yep|yup|right|correct|that's right|it is|ok|okay|sure)\b")
_NO = re.compile(r"^(?:no|nope|wrong|not right|that's not)\b")


class Hooks:
    """What the rest of the maker does for a talk; each may be left out."""

    def keep(self, n, label, game):
        """A version was made. Returns what the page shows of it."""
        return []

    def amend(self, n, game):
        """Version n has more in it than when it was kept: a line that joined,
        a tick, a name. What is on the disk has to be what is on the screen."""

    def prepare(self, question, pick, game):
        """The game as this pick would make it; True when it can be played."""
        return False

    def make(self, game):
        return {"ok": True, "why": ""}

    def voice(self, texts):
        """Sentences that are likely to be said next: the voice may make them
        ready. Some are the model's, so no list made beforehand has them."""


def turn(method):
    """One thing at a time; and an adult is asked for again after a rest."""
    @functools.wraps(method)
    def held(self, *a, **k):
        with self._lock:
            now, was = self._clock(), self._last
            self._last = now
            if self.closed:
                return None
            if not self._server and self.state not in ("", "adult") and now - was > REST:
                self._ask_adult()
                return None
            got = method(self, *a, **k)
            if self._inline and not self._running:
                self._running = True
                try:
                    self.slot.run()
                    self.hands.run()
                finally:
                    self._running = False
            return got
    return held


class Talk:
    def __init__(self, events, hooks=None, brain=None, inline=False, wording=False, clock=time.monotonic, adult="talk"):
        """`adult`: "talk" asks for one itself; "server" when the page's own
        first screen does, which then calls adult_here() when one is back.
        `wording`: the model may put questions and remarks in other words. Off:
        bench/run_words.py says why."""
        self._server = adult == "server"
        self._tell, self.hooks, self.brain = events, hooks or Hooks(), brain
        self._lock, self._clock, self._last = threading.RLock(), clock, 0
        self._inline, self._running = inline, False
        self.slot, self.hands = Slot(inline), Slot(inline)
        self.wording = Wording(brain, self.slot, wording, lambda text: self.hooks.voice([text]))
        self.closed, self.state, self._shown = False, "", ("", 0)
        self.table = table.Table()
        self.said, self._says = {}, 0
        self._clear()

    def _clear(self):
        self.guess, self.q, self._queue = None, None, []
        self._idea, self._put = "", None
        self._misses, self._aways, self._titled, self._names_told = 0, 0, False, False
        self._was, self._helped = "", False
        self._worry = ""        # what was said just now may be about somebody
        self._writer, self._ours, self._title_was = None, None, None

    # ---- what is told
    def _event(self, event, /, **fields):
        self._tell(event, fields)

    def _go(self, name, n=0, over=False):
        """A state. `over`: only shown over the one it goes back to."""
        if not over:
            was, self.state = self.state, name
            if was in FIXED and name in ("asking", "storyboard"):
                self._write_on()        # it stood still while the game was played
        if (name, n) != self._shown:
            self._shown = (name, n)
            self._event("state", name=name, n=n)

    def _say(self, *keys, kind="", slow=False, **slots):
        """One utterance of one or more lines."""
        slots = {**(actions.names(self.table.game) if self.table.game else {}), **slots}
        texts, by = zip(*(self.wording.say(k, slots) for k in keys))
        self._speak(" ".join(texts), "model" if "model" in by else "fixed", kind, slow)

    def _speak(self, text, by="fixed", kind="", slow=False):
        self._says += 1
        self.said[self._says] = text
        self._event("say", n=self._says, text=text, by=by, kind=kind, slow=slow)

    def saying(self, n):
        return self.said.get(n, "")

    def _version(self, v, was=None):
        if was:
            for path, value in table.differences(was, v.game)[:60]:
                if not path.startswith("/written_by"):
                    self._event("field", path=path, value=value, by=v.game["written_by"].get(path, "person"))
        self._event("version", n=v.n, label=v.label, frames=self.hooks.keep(v.n, v.label, v.game))

    def _question(self, qid, text, picks):
        self._put = {"id": qid, "text": text, "picks": picks}
        self._event("question", **self._put)

    def now(self):
        """All a page that has just been opened needs."""
        with self._lock:
            v = self.table.now
            return {"state": self._shown[0], "n": self._shown[1], "says": [self.said[self._says]] if self._says else [],
                    "question": self._put, "version": v.n if v else 0, "description": v.game if v else None,
                    "id": v.game["id"] if v else "", "versions": [{"n": x.n, "label": x.label} for x in self.table.versions]}

    @property
    def description(self):
        return self.table.game

    # ---- from the page
    @turn
    def start(self, game=None):
        """A new talk, or one about a game that is there already."""
        self.slot.drop(all_of=True)         # what is being written for the game before is not this one's
        self._clear()
        self.state = ""                     # nor is what was being asked about it
        self.table = table.Table()
        if game:
            self.table.begin(game, "as it was")
            self.guess = match.Guess(main=game["parts"]["main"], sure=1.0)
            self._was = "storyboard"
        if self.brain:
            self.slot.ask(5, self.brain.warm, lambda got: None, "warm")
        self._keep_put = None
        if self._server:
            self._adult(True)
        else:
            self._ask_adult()

    @turn
    def adult_here(self):
        """The page's first screen has been answered again."""
        if self.state == "adult":
            self._adult(True)

    def _back_to(self):
        """Where the talk goes on after it was stopped."""
        if self.state in ("understanding", "idea", "making"):
            return "storyboard" if self.table.game else "welcome"
        return self.state

    def _gone(self):
        """Somebody says that no adult is there: nothing goes on without one."""
        self.slot.drop(all_of=True)
        self.hands.drop("ready")
        self._idea = ""
        self._ask_adult("adult_gone")

    def _ask_adult(self, line="adult_ask"):
        if self.state and self.state != "adult":
            self._was = self._back_to()
            if self._was == "welcome":
                self._was = ""
        self._go("adult")
        self._say(line)
        if self._server:
            self._keep_put, self._put = self._put, None
            self._event("adult_gone")
            return
        self._keep_put = self._put
        self._question("adult", lines.fill("adult_ask"), [{"id": "yes", "text": lines.fill("adult_yes")}, {"id": "no", "text": lines.fill("adult_no")}])

    def _adult(self, yes):
        if not yes:
            self._say("adult_wait")
            return
        if self._was:                   # after a rest, or a game that was opened
            back, self._was = self._was, ""
            self._return(back, self._keep_put)
            self._write_on()
            return
        self._go("welcome")
        self._say("welcome")
        self._pictures()

    def _pictures(self, more=False):
        self._question("welcome", lines.fill("welcome_pictures"),
                       [{"id": part, "text": text, "show": show} for text, part, show in WELCOME] + ([OTHER] if more else []))

    def _return(self, state, put):
        self._put = put
        self._go(state)
        if put:
            self._event("question", **put)

    @turn
    def text(self, words):
        """Typed words."""
        self._words(words, False)

    @turn
    def hear(self, words):
        """Spoken words, as the voice part wrote them down."""
        self._words(words, True)

    @turn
    def pick(self, question, pick):
        put = self._put
        if not put or put["id"] != question or not any(p["id"] == str(pick) for p in put["picks"]):
            return              # a press on a question that has gone
        pick = str(pick)
        if question == "adult":
            self._adult(pick == "yes")
        elif self.state == "care":
            return
        elif question == "heard":
            self._heard_right(pick == "yes")
        elif question == "instead":
            self._instead(pick == "yes")
        elif question == "welcome":
            if pick == "other":
                self._offer = match.Guess()
                self._others()
            elif pick == "throw":
                self._begin(match.Guess(main="move", sure=1.0, player="diver", good="bubble", tool="harpoon", set="throws", said={"throws", "side"}))
            else:
                self._begin(match.Guess(main=pick, sure=1.0, good="star" if pick == "move" else "", set="alphabet" if pick == "trace" else ""))
        elif question == "which":
            if pick == "other":
                self._others()
            else:
                self._begin(self._as(self._offer, pick))
        elif question == "together":
            self._offered(pick)
        elif question == "nearest":
            self._near(pick)
        elif question == "ours":
            self._ours_pick(pick)
        elif self.q and question == self.q["id"]:
            self._took(reply.took(self.q, int(pick) - 1))

    @turn
    def press(self, what):
        if what in ("yes", "no") and self._put and self._put["id"] in ("adult", "heard", "instead"):
            {"adult": self._adult, "heard": self._heard_right, "instead": self._instead}[self._put["id"]](what == "yes")
        elif self.state == "adult":
            return
        elif self.state == "care":
            if what == "go on":
                back, self._was = self._was, ""
                self._return(back, self._put)
                self._write_on()
        elif what == "stop":
            self._stop()
        elif what == "show me" and self.table.game:
            self._whole("whole_now")
        elif what == "back" and self.state in ("card", "playing"):
            self._go("playing" if self.state == "card" else "storyboard")
        elif what == "card":
            self._card()
        elif what == "make":
            self._make()

    @turn
    def make(self):
        self._make()

    @turn
    def undo(self):
        return self._undo()

    @turn
    def redo(self):
        return self._undo(True)

    @turn
    def open(self, n):
        """An older version, by the adult's press."""
        if self.state in ("adult", "care", "making"):
            return None
        was, v = self.table.game, self.table.open(n)
        if v:
            self._version(v, was)
        return v and {"version": v.n}

    @turn
    def edit(self, edits):
        """A change made by hand. Said back, so the page can show why not."""
        if not self.table.game or self.state in ("adult", "care", "making"):
            return {"refused": True, "field": "", "why": lines.fill("refused")}
        was = self.table.game
        try:
            for e in edits:
                for text in _strings([e.get("to"), e.get("item")]):
                    if wall_in.unfit(text):
                        raise table.Refused(e.get("set") or e.get("add") or "", lines.fill("theme_no"))
            e = edits[0] if len(edits) == 1 else {}
            if e.get("set") == "/move/steer" and "move" in was and e.get("to") in parts.MEETS:
                changed = actions.do(was, ("set", e["set"], e["to"]), self.guess)      # by hand as when it is said: what comes has to suit it
            else:
                changed = table.change(was, edits)
            v = self.table.put(changed.game, changed.label)
        except table.Refused as no:
            return {"refused": True, "field": no.field, "why": no.why, "fix": no.fix}
        self._titled = self._titled or was["title"] != v.game["title"]
        self._version(v, was)
        return {"version": v.n}

    @turn
    def read(self, paths=None):
        """The adult has read these words of the model's; None is all."""
        if self.table.game:
            # What was read is these words: in another version it is read where
            # it says the same, and nowhere else.
            game = self.table.game
            made = editing.sums(game, [p for p, _t in editing.unread(game)] if paths is None else paths)
            self.table.everywhere(lambda game: editing.seen(game, made))
            self._amended()
            self._event("unread", paths=self.unread())

    def _amended(self):
        """Something came into versions that are kept already."""
        for v in self.table.versions:
            self.hooks.amend(v.n, v.game)

    def unread(self):
        return [p for p, _text in editing.unread(self.table.game)] if self.table.game else []

    def close(self):
        with self._lock:
            self.closed = True
            self._clear()
            self.said = {}
        self.slot.close()
        self.hands.close()

    def settle(self, seconds=10):
        """Until nothing is being thought about or made. For tests."""
        return self.slot.wait(seconds) and self.hands.wait(seconds)

    # ---- words that came in
    def _words(self, words, spoken):
        if self.state in ("", "adult"):
            return
        ours = self._ours if self.state == "asking" and self._put and self._put["id"] == "ours" else None
        heard = wall_in.listen(words, bool(ours))
        if heard.kind == "care":
            self._care()
            return
        if self.state == "care":
            return
        if heard.kind == "gone":
            self._gone()
            return
        self._event("heard", text=heard.shown, marks=self._marks(heard.text))
        self._worry = heard.worry
        if heard.kind in ("theme", "away") and heard.worry == "yes":
            self._plainly()
            return
        if heard.kind == "theme":
            turned = heard.why if heard.why in lines.FIXED else ""
            if turned and "player" in lines.slots_of(turned) and "player" not in (actions.names(self.table.game) if self.table.game else {}):
                turned = ""
            self._say("theme_no", turned or "theme_no_ask")
            return
        if heard.kind == "away":
            self._away(heard.why)
            return
        if ours and heard.cut:          # with a hole in it, it is no question
            self._say("names_cut")
            self._ask_ours()
            return
        if heard.cut and not self._names_told:
            self._names_told = True
            self._say("names_cut", *([] if heard.text else ["names_cut_ask"]))
        if not heard.text:
            if not heard.cut:
                self._not_heard()
            return
        if self.state == "making":
            return
        if ours:
            self._ours_said(heard.text)
            return
        if self._put and self._put["id"] in ("heard", "instead"):
            low = match.plain(heard.text)
            if _YES.match(low) or _NO.match(low):
                (self._heard_right if self._put["id"] == "heard" else self._instead)(bool(_YES.match(low)))
                return
        if self._put and self._put["id"] in ("which", "welcome", "together", "nearest"):
            pick = self._which_one(heard.text)
            if pick:
                self.pick(self._put["id"], pick)
                return
            if self._put["id"] in ("together", "nearest"):
                self._offer_answered(heard.text)
                return
        if self.state == "asking":
            self._answer(heard.text)
        elif self.table.game and self.state != "cannot yet":
            self._change(heard.text)
        elif spoken:
            # An idea counts when an adult has seen that it was heard right.
            self._idea = heard.text
            self._go("idea")
            self._say("heard_right")
            self._question("heard", lines.fill("heard_right"), [{"id": "yes", "text": "Yes"}, {"id": "no", "text": "No"}])
        else:
            self._think_of(heard.text)

    def _marks(self, text):
        """The words that were used, for the page to mark."""
        if not text:
            return []
        if self._ours and self._put and self._put["id"] == "ours":
            return []
        if self.state == "asking" and self.q:
            took = reply.match(self.q, text)
            return took.marks if took else []
        g, low = match.guess(text), match.plain(text)
        found = [w for t in (g.player, g.good, g.bad, g.topic) if t for w in (match.many(t), t) if w in low]
        found += [m.group().strip() for p, _w in match._PARTS.get(g.main, ()) for m in [p.search(low)] if m]
        found += [m.group().strip() for p in match._SETS.get(g.set, ()) for m in [p.search(low)] if m]
        return sorted(set(found), key=lambda w: low.find(w))[:6]

    def _back(self, then):
        """An answer from another thread, let in like anything else."""
        def come(got):
            with self._lock:
                if not self.closed and self.state not in ("care", "adult"):
                    then(got)
        return come

    def _care(self):
        if self.state == "care":
            return
        self.slot.drop(all_of=True)
        self._idea = ""
        self._was = self._back_to()
        if self._was == "welcome":
            self._put = None
        self._go("care")
        keys, care = ("care", "care_now"), lines.CARE
        self._event("care", lines=care["text"], strip=care["strip"], button=care["button"], elsewhere=care["elsewhere"], services=care["countries"])
        self._say(*keys, kind="care", slow=True)

    def _away(self, why=""):
        self._aways += 1
        n = min(self._aways, 3)
        self._go("away", n, over=True)
        self._event("away", n=n)
        if why == "who":
            self._say("what_i_am")
        elif n == 1:
            if not self.table.game:
                self._say("away_first_no_game")
                if self.state == "welcome":
                    self._pictures(True)
            else:
                self._say("away_first_question" if self.state == "asking" else "away_first", thing=self._called())
        elif n == 2:
            self._say("away_again")

    def _called(self):
        part = self.table.game["parts"]["main"]
        return actions.names(self.table.game).get("player") or {"trace": "letters", "choose": "quiz", "cards": "cards", "sort": "sorting"}.get(part, "new")

    def _plainly(self):
        """It was not understood, and it may be about somebody who is hurt or
        afraid: no question, no picture, nothing about the game. The adult's
        side shows the words until the next ones come."""
        if self.state in ("understanding", "idea"):
            self.state = "storyboard" if self.table.game else "welcome"
        self._go("not understood", 1, over=True)
        self._event("worry")            # and what was heard is what the page has already
        self._say("not_understood")

    def _not_heard(self):
        """Once kindly, once with pictures, and never a third time."""
        if self._worry:
            self._plainly()
            return
        self._misses += 1
        n = min(self._misses, 2)
        if self.state == "understanding":
            self.state = "welcome"
        self._go("not understood", n, over=True)
        if self._misses > 2:
            return
        if self.state == "asking":
            if n == 1:
                self._speak(" ".join((lines.fill("not_heard"), self._put["text"], lines.fill("not_heard_tap"))))
            else:
                self._say("not_heard_twice")
        elif self.table.game:
            self._say("not_heard_change" if n == 1 else "not_heard_change_twice")
        else:
            self._say("not_heard_idea" if n == 1 else "not_heard_twice")
            self._pictures(True)

    # ---- the idea
    def _heard_right(self, yes):
        idea, self._idea, self._put = self._idea, "", None
        if yes and idea:
            self._think_of(idea)
        else:
            self._go("welcome")
            self._say("not_heard_idea")
            self._pictures()

    def _think_of(self, idea):
        self._put = None
        guess = match.guess(idea)
        self._go("understanding")
        garden = re.search(r"\b(?:garden|plants?|flowers?|seeds?)\b", match.plain(idea)) is not None
        strokes = sets.missing(idea)
        if self._worry == "yes" and not guess.certain or self._worry and not (guess.certain or guess.maybe or guess.missing or strokes):
            self._plainly()
            return
        if strokes:         # said, never put right with other letters
            guess.main, guess.missing, guess.set = "trace", "strokes", "alphabet"
            self._cannot(guess, name=strokes)
            return
        if guess.missing and guess.main:
            self._cannot(guess, garden)
            return
        if guess.certain:
            self._begin(guess)
        elif not guess.maybe:
            self._not_heard()
        else:
            self._which(guess)

    def _which(self, guess):
        """The likeliest parts as pictures, and a way to all the others."""
        self._offer = guess
        parts = (guess.maybe + [p for p in ("move", "choose", "board") if p not in guess.maybe])[:3 if len(guess.maybe) == 3 else 2]
        self._say("ask_which")
        self._question("which", lines.fill("ask_which"), [_like(p) for p in parts] + [OTHER])

    def _others(self):
        """None of those: every other part there is."""
        shown = {"move" if p["id"] == "throw" else p["id"] for p in self._put["picks"]}
        self._question("which", lines.fill("ask_which_other"), [_like(p) for p in match.PARTS if p not in shown])
        self._say("ask_which_other")

    def _which_one(self, text):
        """The picture that a short answer means: "the second one", "a story"."""
        picks = self._put["picks"]
        if self._put["id"] == "together":
            low = match.plain(text)
            if _YES.match(low) or re.search(r"\b(?:we|us|ourselves|together)\b", low):
                return "we"
            if _NO.match(low) or re.search(r"\bready\b|\bshow\b", low):
                return "ready"
            return "model" if len(picks) > 2 and re.search(r"\b(?:you|yourself|computer)\b", low) else ""
        if len(text.split()) > 5 or match.guess(text).certain:
            return ""
        if re.search(r"\b(?:something else|other(?: ones?)?|neither|none)\b", match.plain(text)) or _NO.match(match.plain(text)):
            return "other" if picks[-1]["id"] == "other" else ""
        took = reply.match({"picks": [{"text": p["text"], "words": [WORDS.get(p["id"], p["id"])], "do": [p["id"]], "ack": ""} for p in picks]}, text)
        return took.deed[0] if took else ""

    @staticmethod
    def _as(guess, main, sure=1.0):
        """The same words, made of another part."""
        return match.Guess(main=main, sure=sure, player=guess.player, good=guess.good, bad=guess.bad, numbers=guess.numbers, said=set(guess.said),
                           topic=guess.topic, tables=guess.tables, examples=guess.examples, tool=guess.tool if main == "move" else "",
                           way=guess.way, words=guess.words,
                           set=guess.set if main == guess.main else "alphabet" if main == "trace" else "")

    def _title_for(self, look):
        """A name for it from the model, of what the table found: it is told
        "A dragon who catches stars", never what was said."""
        names = actions.names(self.table.game)
        about = [names[k] for k in ("player", "things") if k in names] or [self.guess.topic]
        if self.brain and look in lines.OPEN and about[0] and self.guess.main in ("move", "board", "story", "choose"):
            what, guess = lines.fill(look, **{**names, "topic": self.guess.topic}).split(". ")[0], self.guess
            # Only for the game it was asked for, and not once that is made: the
            # one on the card is the one that was played.
            self.slot.ask(3, lambda stop: self.brain.title(what, stop), self._back(
                lambda title: self._title(title) if self.guess is guess and self.state not in FIXED else None), "title")

    def _title(self, title):
        if self._titled or not isinstance(title, str) or not self.table.game or first.ready_story(self.table.game):
            return              # a ready story was called by its own name
        title = title.strip()
        if not 2 <= len(title) <= 23 or not wall_in.outgoing(title) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 '!?&-]+", title) or "13" in title:
            self._event("left_out", count=1)
            return

        def name(game):
            if game["written_by"].get("/title") == "person":
                return None
            first.call(game, title)
            game["written_by"]["/title"] = "model"
            return game
        self.table.everywhere(name)
        self._amended()
        self._event("field", path="/title", value=self.table.game["title"], by="model")

    def _cannot(self, guess, garden=False, name=""):
        self._offer = guess
        missing = "missing_" + guess.missing.replace(" ", "_")
        instead = "instead_garden" if guess.missing == "days" and garden else "instead_" + guess.main
        self._go("cannot yet")
        self._event("cannot", missing=guess.missing, instead=lines.fill(instead))
        self._say("cannot_start", missing if missing in lines.FIXED else "missing_other", instead, name=name)
        self._question("instead", lines.fill(instead), [{"id": i, "text": t} for i, t in YES_NO])

    def _instead(self, yes):
        self._put = None
        if yes:
            self._begin(self._offer)
        else:
            self._go("idea")
            self._say("another_idea")
            self._pictures()

    # ---- what nothing is ready about
    def _together(self, guess):
        """It says so, and offers to make it: by those who are here, or by
        the model for the adult to read. What is ready comes only after that."""
        part = guess.main
        self._offer, self.guess, self._ours, self.q, self._queue = guess, guess, None, None, []
        self.slot.drop("content")
        self._go("asking")
        line = together.asks_for(part, guess.topic)
        text = lines.fill(line, topic=guess.topic)
        self._event("guess", main=part, sure=guess.sure)
        self._say(line, topic=guess.topic, kind="question")
        self._question("together", text, together.picks(self.brain))

    def _offered(self, pick):
        guess = self._offer
        if pick == "we":
            self._ours = together.Together(guess.main, guess.topic, guess.examples)
            self._ask_ours(*(["ours_goes_in"] if guess.main == "sort" else []))
        elif pick == "model":
            guess.near = first.nearest(self._about(guess), guess.main)[0]
            self._begin(guess, True)
        else:
            near = [(n, sets.SETS[n]) for n in first.nearest(self._about(guess), guess.main)]
            self._say("nearest", kind="question")
            self._question("nearest", lines.fill("nearest"), [{"id": n, "text": s.title} for n, s in near] + [OTHER])

    @staticmethod
    def _about(guess):
        return guess.topic or ", ".join(guess.examples[:4])

    def _near(self, pick):
        guess = self._offer
        if pick == "other":
            self._go("idea")
            self._say("another_idea")
            self._pictures()
            return
        guess.topic, guess.examples, guess.near = pick, [], ""
        guess.said.add("topic")
        self._begin(guess, True)

    def _offer_answered(self, text):
        """None of the picks: something that is ready was said, or an idea."""
        guess = match.guess(text)
        found = sets.find(text, self._offer.main)
        if found:
            self._near(found.name)
        elif guess.certain or guess.missing:
            self._think_of(text)
        else:
            self._not_heard()

    def _ask_ours(self, *before):
        ours, game = self._ours, self.table.game
        line, slots = ours.line(game)
        picks = [("done", "ours_done")] if ours.enough(game) and not ours.new else []
        picks += [("again", "ours_again")] if ours.new or ours.begun else []
        picks += [("ready", "together_ready")] if not ours.begun else []
        self._go("asking")
        self._question("ours", lines.fill(line, **slots), [{"id": i, "text": lines.fill(t)} for i, t in picks])
        self._say(*before, line, kind="question", **slots)

    def _ours_said(self, text):
        ours, game = self._ours, self.table.game
        self._misses = 0
        if ours.ends(text):
            if ours.enough(game):
                self._ours_pick("done")
            else:
                self._ask_ours("ours_few")
            return
        if ours.back(text):
            self._ours_pick("again")
            return
        what, got = ours.take(text, game)
        if what == "no":
            self._ask_ours(got)
        elif what == "more":
            self._ask_ours()
        else:
            self._join_ours(got)

    def _join_ours(self, items):
        """One more in the game; the game itself, once there are enough."""
        ours, was = self._ours, self.table.game
        many = {"choose": "%d questions", "cards": "%d pairs", "sort": "%d things"}[ours.part]
        try:
            if ours.begun:
                v = self.table.put(ours.into(copy.deepcopy(was), items), "")
            else:
                ours.held += items
                if not ours.enough(None):
                    self._ask_ours()
                    return
                guess = self._offer
                guess.near = first.nearest(self._about(guess), guess.main)[0]
                v = self.table.begin(ours.into(first.game(guess), ours.held))
        except table.Refused:
            if not ours.begun:
                del ours.held[-len(items):]
            self._ask_ours("ours_no")
            return
        v.label, begun, ours.begun = many % len(v.game[ours.part][together.LIST[ours.part]]), ours.begun, True
        self._version(v, was if begun else None)
        if ours.full(v.game):
            self._ours_pick("done")
        else:
            self._ask_ours(*([] if begun else ["ours_begun"]))

    def _ours_pick(self, pick):
        ours = self._ours
        if pick == "again":
            if not ours.step_back() and ours.begun and not self._undo(quiet=True):
                ours.reopen(self.table.game)    # the last of those it began with
            self._ask_ours()
        elif pick == "ready":
            self._offered("ready")
        else:
            guess, self._ours = self._offer, None
            guess.said |= {"topic", "examples", "what"}
            if guess.main == "cards" or len(ours.items(self.table.game)) <= 5:
                guess.said.add("goal")      # all of them, then
            self._say("ours_all")
            self._questions_of(guess)
            self._next()

    def _begin(self, guess, offered=False):
        """A game is on the screen, and the first question is put."""
        self.slot.drop("title")
        first.topic_said(guess)
        if not offered and writing.wants_content(guess) and not wall_in.unfit(guess.topic):
            self._together(guess)
            return
        self.guess, self._misses, self._put, self._ours = guess, 0, None, None
        for name in ("player", "good", "bad", "topic", "tool"):
            if wall_in.unfit(getattr(guess, name)):
                setattr(guess, name, "")
        try:
            v = self.table.begin(first.game(guess))
        except table.Refused:
            # What was said of it does not go together: the plain one, then.
            guess.numbers, guess.bad = {}, ""
            try:
                v = self.table.begin(first.game(guess))
            except table.Refused:
                guess = self.guess = match.Guess(main=guess.main, sure=guess.sure, set=guess.set if guess.main in ("trace", "choose") else "")
                v = self.table.begin(first.game(guess))
        self._event("guess", main=guess.main, sure=guess.sure)
        self._version(v)
        look = self._look(guess)
        near = sets.SETS[guess.near].title if guess.near else ""
        self._say(*look, topic=self._about(guess), title=self.table.game["title"], near=near)
        if guess.main == "move" and "thing" not in actions.names(self.table.game):
            guess.said.add("goal")      # there is nothing to count to
        self._title_for(look[0])
        self._questions_of(guess)
        self._write()
        self._next()

    def _questions_of(self, guess):
        said = set(guess.said) | ({"player"} if guess.player else set()) | ({"examples"} if len(guess.examples) > 1 else set())
        self._queue = [q for q in BANK[guess.main] if not said & set(q["unless"]) and ("only" not in q or guess.set in q["only"])][:MOST]

    def _look(self, guess):
        part = guess.main
        if part == "trace":
            return [{"french letters": "look_trace_french", "numbers": "look_trace_numbers", "shapes": "look_trace_shapes"}.get(guess.set, "look_trace")]
        if part == "move":
            if guess.tool:
                return ["look_move_throw"]
            if first.jumps(self.table.game):
                return ["look_move_over" if first.jumped_over(self.table.game) else "look_move_over_catch"]
            return ["look_move_catch" if "thing" in actions.names(self.table.game) else "look_move_dodge"]
        if part == "story" and first.ready_story(self.table.game):
            return ["look_story_ready"]
        if guess.near:
            return ["writing_now"]
        if part == "choose" and guess.topic:
            return ["look_choose_ready"]
        return ["look_" + part]

    # ---- the questions
    def _next(self):
        self._misses = 0
        if not self._queue:
            self._whole("whole_letters" if self.guess.main == "trace" and self.guess.set != "shapes" else "whole")
            return
        self.q = self._queue.pop(0)
        self.wording.forget()
        self._ask_it()

    def _line_of(self, q, game=None):
        slots = actions.names(game or self.table.game)
        line = q["line"]
        return ("ask_move_steer_fly" if line == "ask_move_steer" and slots.get("player") in FLIES else line), slots

    def _ask_it(self):
        q, slots = self.q, actions.names(self.table.game)
        self._go("asking")
        text, by = self.wording.say(*self._line_of(q))
        picks = []
        for i, p in enumerate(q["picks"], 1):
            label = lines.SLOT.sub(lambda m: str(slots.get(m.group(1), "")), p["text"]).replace(", just ", ", just " if "thing" in slots else "").strip(" ,")
            show = {"pic": p["picture"]} if "picture" in p else {"play": True} if q["id"] == "move.steer" else {}
            picks.append({"id": str(i), "text": label, **({"show": show} if show else {})})
        self._question(q["id"], text, picks)
        first_time = not self._helped
        self._helped = True
        self._speak((lines.fill("ask_player") + " " if first_time else "") + text, by, "question")
        after = []
        for i, p in enumerate(q["picks"], 1):
            done = self._prepare(q["id"], str(i), p["do"])
            if done:
                after.append((p, done))
        # Worded now, while it is being answered: the next question for each
        # answer (mostly the same one), then what is said back to each.
        ahead = [(*self._line_of(later, done.game), later["about"]) for later in self._queue[:1] for _p, done in after]
        ahead += [(done.ack or p["ack"], {**actions.names(done.game), **done.slots}, ()) for p, done in after]
        for key, slots, about in ahead:
            self.wording.ahead(key, slots, about)
        self.hooks.voice(list(dict.fromkeys(lines.fill(key, **slots) for key, slots, _about in ahead)))

    def _prepare(self, qid, pick, deed):
        try:
            done = actions.do(self.table.game, deed, self.guess)
            game = done.game = table.checked(done.game)
        except table.Refused:
            return None
        self.hands.ask(1, lambda stop: self.hooks.prepare(qid, pick, game),
                       self._back(lambda ok: self._event("ready", question=qid, pick=pick) if ok and self.q and self.q["id"] == qid else None), "ready")
        return done

    def hints(self):
        """Words the hearing may expect: those of the picks on the screen."""
        with self._lock:
            return [p["text"] for p in self._put["picks"]] if self._put and self.state not in ("adult", "care") else []

    def _answer(self, text):
        took = reply.match(self.q, text)
        if took:
            self._took(took)
            return
        known = quick.match(text, self.table.game)
        if known:
            self._do_quick(known)
            if self.state == "asking" and known.what in ("change", "undo", "redo", "no"):
                self._event("question", **self._put)
        elif not self._cannot_change(text):
            self._not_heard()

    def _took(self, took):
        was, topic = self.table.game, self.q["id"].endswith(".topic") or self.q["id"].endswith(".what")
        if topic and took.pick < 0 and not first.find(took.deed[-1], was["parts"]["main"]):
            self.hands.drop("ready")
            guess = self.guess
            guess.topic, guess.examples = took.deed[-1], []
            guess.said.add("topic")
            self._together(guess)
            return
        self.hands.drop("ready")
        try:
            done = actions.do(was, took.deed, self.guess)
            v = self.table.put(done.game, done.label)
        except table.Refused:
            self._say("refused")
            self._event("question", **self._put)
            return
        if v.game is not was:       # the first look may have been right already
            self._version(v, was)
        self._say(done.ack or took.ack, **done.slots)
        self.q = None
        if topic:
            self.guess.topic = took.deed[-1]
        self._next()

    def _whole(self, key):
        self.wording.forget()
        self._queue, self.q, self._put = [], None, None
        self.hands.drop("ready")
        self._go("storyboard")
        self._say(key)
        self._say("adult_makes", kind="adult")

    # ---- changes
    def _change(self, text):
        known = quick.match(text, self.table.game)
        if known:
            self._do_quick(known)
        elif not self._cannot_change(text):
            self._not_heard()

    def _cannot_change(self, text):
        """Something no part can do was asked for: said, by the word table."""
        missing = "" if self._worry == "yes" else match.guess(text).missing
        if missing:
            self._event("cannot", missing=missing, instead="")
            self._say("cannot_change", "missing_" + missing.replace(" ", "_"))
        return bool(missing)

    def _do_quick(self, known):
        self._misses = 0
        if known.what in ("undo", "redo"):
            self._undo(known.what == "redo")
        elif known.what == "show":
            self._whole("whole_now")
        elif known.what in ("make", "card"):
            self._say("adult_makes" if known.what == "make" else "adult_presses", kind="adult")
        elif known.what == "no":
            self._say(known.key)
        else:
            was = self.table.game
            try:
                v = self.table.put(editing.by_hand(was, known.game), known.label)
            except table.Refused:
                self._say("refused")
                return
            if v.label.startswith("called "):
                self._titled = True
            self._version(v, was)
            self._say(known.key, **known.slots)
        if self._shown[0] != self.state:
            self._go(self.state)

    def _undo(self, again=False, quiet=False):
        if not self.table.game or self.state in ("adult", "care", "making"):
            return None
        was, gone = self.table.game, self.table.now
        v = self.table.redo() if again else self.table.undo()
        if not v:
            if quiet:
                return None
            self._say("nothing_to_redo" if again else "nothing_to_undo")
            return None
        self._version(v, was)
        m = re.fullmatch(r"(speed|hearts) (\d+) to \d+", gone.label)
        if again:
            self._say("redo")
        elif m:
            self._say("undo_to", pick="%s %s" % m.groups())
        else:
            self._say("undo")
        return {"version": v.n}

    def _stop(self):
        self.slot.drop("wording")
        self._say("stopped")
        if self.state == "understanding":
            self._go("welcome")
            self._pictures()
        elif self._shown[0] != self.state:
            self._go(self.state)

    # ---- made, and put on a card
    def _make(self):
        if not self.table.game or self.state in ("adult", "care", "making", "cannot yet", "understanding"):
            return
        self._queue, self.q, self._put = [], None, None
        self.hands.drop("ready")
        self.slot.drop("content")       # what is played is what goes on the card
        if self._writer and self._writer.part != "story" and len(self._writer.items) < writing.ENOUGH[self._writer.part]:
            self._title_was = self.table.game["title"]
            self._plain_name(self.guess.topic, self._writer.part)
        before, game = self.state, self.table.game
        self._go("making")
        self.hands.ask(0, lambda stop: self.hooks.make(game), self._back(lambda got: self._made(got, before)), "make")

    def _made(self, got, before):
        if not got or not got.get("ok"):
            self._go("storyboard" if before == "asking" else before)
            self._say("make_failed")
            return
        self._go("playing")
        self._event("made", version=self.table.now.n)
        self._say("made" if self.table.game["parts"]["main"] in ("move", "beat") else "made_show")

    def _card(self):
        if self.state != "playing":
            return
        unread = self.unread()
        self._go("card")
        if unread:              # the page lists them above Write, which waits
            self._event("unread", paths=unread)
        self._say(*(["read_first"] if unread else []), "card", "card_until", kind="adult")

    # ---- what the model writes behind the talk
    def _write(self):
        self.slot.drop("content")
        self._writer = None
        if self.brain and self.guess and self.table.game:
            self._writer = writing.for_game(self.table.game, self.guess)
        self._write_on()

    def _write_on(self):
        """The rest of what was begun: after a stop, or for the first time.
        What is there already is never written anew."""
        writer = self._writer
        if not writer or len(writer.items) >= writing.WANTED[writer.part]:
            return

        def one(item):
            with self._lock:
                if self.closed or writer is not self._writer or self.state in ("care", "adult") + FIXED:
                    return
                paths = writer.take(item, self.table)
                if paths:
                    self._amended()
                if paths and self._title_was:
                    self._name(self._title_was)        # now it is about that
                    self._title_was = None
                if paths is None:
                    self._event("left_out", count=1)
                for path in paths or []:
                    self._event("item", path=path, value=_at(self.table.game, path), by="model")
        self.slot.ask(4, lambda stop: self.brain.content(writer.part, writer.topic, writer.have(), writer.left(), writer.bins, stop, one, writer.letters),
                      self._back(lambda got: self._written(writer)), "content")

    def _written(self, writer):
        """The model has had its turn. When too little of it was fit, the game
        still has only what is ready: it is said, and it is called that."""
        if writer is not self._writer or self.state in FIXED or writer.part == "story" or len(writer.items) >= writing.ENOUGH[writer.part]:
            return
        self._writer = None
        asked, self.guess.topic, self.guess.examples = self.guess.topic, "", []
        self._plain_name(asked, writer.part)
        self._say(*(["nothing_ready"] if asked else ["nothing_ready_that"]), topic=asked)

    def _plain_name(self, asked, part):
        """What has nothing in it about volcanoes is not called after them."""
        game = self.table.game
        if game["title"] == first.up("%s Quiz" % asked)[:23].strip() or game["written_by"].get("/title") == "model":
            self._name("My Quiz" if part == "choose" else "My Game")

    def _name(self, title):
        def named(game):
            if game["written_by"].get("/title") == "person":
                return None
            first.call(game, title)
            game["written_by"].pop("/title", None)
            return game
        self.table.everywhere(named)
        self._amended()
        self._event("field", path="/title", value=self.table.game["title"], by="person")


# The game stands still: what is made is what is played and goes on a card.
FIXED = ("making", "playing", "card")
FLIES = {"dragon", "bird", "bee", "plane", "rocket", "bat", "butterfly", "ufo", "helicopter", "owl", "eagle", "balloon", "parrot", "ladybird",
         "fairy", "witch", "kite", "robin", "duck", "ghost", "angel", "fly", "moth", "seagull", "pigeon"}


# What each picture is called when somebody says it.
WORDS = {"throw": "throw", "move": "catch", "choose": "quiz", "trace": "letters", "board": "map", "cards": "cards", "story": "story", "beat": "drum", "sort": "tidy"}


def _like(part):
    return {"id": part, "text": LIKE[part][0], "show": {"pic": LIKE[part][1]}}


def _strings(value):
    if isinstance(value, str):
        yield value
    elif isinstance(value, (list, dict)):
        for v in value.values() if isinstance(value, dict) else value:
            yield from _strings(v)


def _at(game, path):
    for step in path.split("/")[1:]:
        game = game[int(step)] if isinstance(game, list) else game[step]
    return game
