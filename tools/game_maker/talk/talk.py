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
_say(), from lines.json, or from wording.py when that is on.

An adult runs it. Before anything else an adult says yes to being there, and
again after a long rest. Making, the card, reading, older versions and closing
are pressed; said aloud they are only answered with who presses them.

Every method may be called from any thread and comes back at once. What needs
the model goes to a Slot (brain.py) and its answer comes back through _back().
"""

import functools
import json
import re
import threading
import time
from pathlib import Path

from describe import edit as editing
from describe import ready as sets

from . import actions, first, grammars, lines, match, quick, reply, table, wall_in, writing
from .brain import Slot
from .wording import Wording

BANK = json.loads((Path(__file__).resolve().parent / "questions.json").read_text(encoding="utf-8"))
MOST = 4                # questions, however much is not said
REST = 20 * 60          # seconds of nothing, after which an adult is asked for again
TRUST = 0.6             # over this the matcher's word stands against the model's
WELCOME = [("Something to throw", "throw", {"pic": "bubble"}), ("Things to catch", "move", {"pic": "star"}),
           ("Questions to answer", "choose", {"pic": "question"}), ("Letters to trace", "trace", {"pic": "pencil"})]
# What each part looks like, when it is not sure which was meant.
LIKE = {"move": ("Things that move", "star"), "choose": ("Questions to answer", "question"), "trace": ("Lines to follow", "pencil"),
        "board": ("Steps on a map", "key"), "cards": ("Cards to turn over", "heart"), "story": ("A story to choose", "book"),
        "beat": ("A beat to tap", "drum"), "sort": ("Things to put in place", "box")}
YES_NO = [("yes", "Yes"), ("no", "No, another idea")]
_ME = re.compile(r"\b(?:i|i'm|im|i've|me|my|mine|we|us|our|he|she|they)\b", re.I)
_YES = re.compile(r"^(?:yes|yeah|yep|yup|right|correct|that's right|it is|ok|okay|sure)\b")
_NO = re.compile(r"^(?:no|nope|wrong|not right|that's not)\b")


class Hooks:
    """What the rest of the maker does for a talk; each may be left out."""

    def keep(self, n, label, game):
        """A version was made. Returns what the page shows of it."""
        return []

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
    def __init__(self, events, hooks=None, brain=None, inline=False, wording=True, clock=time.monotonic, adult="talk"):
        """`adult`: "talk" asks for one itself; "server" when the page's own
        first screen does, which then calls adult_here() when one is back."""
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
        self._idea, self._idea_n, self._put, self._answered = "", 0, None, 0
        self._misses, self._aways, self._titled, self._names_told = 0, 0, False, False
        self._was, self._helped = "", False
        self._writer = None

    # ---- what is told
    def _event(self, event, /, **fields):
        self._tell(event, fields)

    def _go(self, name, n=0, over=False):
        """A state. `over`: only shown over the one it goes back to."""
        if not over:
            self.state = name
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
        self._clear()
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
            self._write()
            return
        self._go("welcome")
        self._say("welcome")
        self._pictures()

    def _pictures(self):
        self._question("welcome", lines.fill("welcome_pictures"),
                       [{"id": part, "text": text, "show": show} for text, part, show in WELCOME])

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
            self._idea_n += 1
            self.slot.drop("understand")
            if pick == "throw":
                self._begin(match.Guess(main="move", sure=1.0, player="diver", good="bubble", tool="harpoon", set="throws", said={"throws", "side"}))
            else:
                self._begin(match.Guess(main=pick, sure=1.0, good="star" if pick == "move" else "", set="alphabet" if pick == "trace" else ""))
        elif question == "which":
            self._idea_n += 1
            self.slot.drop("understand")
            self._begin(self._as(self._offer, pick))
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
                self._write()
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
            self.table.everywhere(lambda game: editing.read(game, [p for p, _t in editing.unread(game) if paths is None or p in paths]))
            self._event("unread", paths=self.unread())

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
        heard = wall_in.listen(words)
        if heard.kind == "care":
            self._care()
            return
        if self.state == "care":
            return
        if heard.kind == "gone":
            self._gone()
            return
        self._event("heard", text=heard.shown, marks=self._marks(heard.text))
        if heard.kind == "theme":
            turned = heard.why if heard.why in lines.FIXED else ""
            if turned and "player" in lines.slots_of(turned) and "player" not in (actions.names(self.table.game) if self.table.game else {}):
                turned = ""
            self._say("theme_no", turned or "theme_no_ask")
            return
        if heard.kind == "away":
            self._away(heard.why)
            return
        if heard.cut and not self._names_told:
            self._names_told = True
            self._say("names_cut", *([] if heard.text else ["names_cut_ask"]))
        if not heard.text:
            if not heard.cut:
                self._not_heard()
            return
        self._feel(heard.text)
        if self.state == "making":
            return
        if self._put and self._put["id"] in ("heard", "instead"):
            low = match.plain(heard.text)
            if _YES.match(low) or _NO.match(low):
                (self._heard_right if self._put["id"] == "heard" else self._instead)(bool(_YES.match(low)))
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
        if self.state == "asking" and self.q:
            took = reply.match(self.q, text)
            return took.marks if took else []
        g, low = match.guess(text), match.plain(text)
        found = [w for t in (g.player, g.good, g.bad, g.topic) if t for w in (match.many(t), t) if w in low]
        found += [m.group().strip() for p, _w in match._PARTS.get(g.main, ()) for m in [p.search(low)] if m]
        found += [m.group().strip() for p in match._SETS.get(g.set, ()) for m in [p.search(low)] if m]
        return sorted(set(found), key=lambda w: low.find(w))[:6]

    def _feel(self, text):
        """The wall knows words of hurt; the model is asked about the rest,
        behind the talk. It can only ever stop the talk, never say anything."""
        if self.brain and len(text.split()) >= 4 and _ME.search(text):
            self.slot.ask(1, lambda stop: self.brain.hurt(text, stop), self._back(lambda hurt: self._care() if hurt else None), "hurt")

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
            else:
                self._say("away_first_question" if self.state == "asking" else "away_first", thing=self._called())
        elif n == 2:
            self._say("away_again")

    def _called(self):
        part = self.table.game["parts"]["main"]
        return actions.names(self.table.game).get("player") or {"trace": "letters", "choose": "quiz", "cards": "cards", "sort": "sorting"}.get(part, "new")

    def _not_heard(self):
        """Once kindly, once with pictures, and never a third time."""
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
            self._pictures()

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
        self._idea_n += 1
        mine = self._idea_n
        self._put = None
        guess = match.guess(idea)
        self._go("understanding")
        garden = re.search(r"\b(?:garden|plants?|flowers?|seeds?)\b", match.plain(idea)) is not None
        strokes = sets.missing(idea)
        if strokes:         # said, never put right with other letters
            guess.main, guess.missing, guess.set = "trace", "strokes", "alphabet"
            self._cannot(guess, name=strokes)
            return
        if guess.missing and guess.main:
            self._cannot(guess, garden)
            return
        if guess.certain:
            self._begin(guess)
        elif not self.brain and not guess.maybe:
            self._not_heard()
            return
        else:
            self._which(guess)
            self._event("busy", what=lines.fill("busy_understand"), done=0, of=0)
        if self.brain:
            self.slot.ask(3 if guess.certain else 0, lambda stop: self.brain.understand(idea, stop),
                          self._back(lambda got: self._understood(got, guess, garden) if mine == self._idea_n else None), "understand")

    def _which(self, guess):
        """Pictures at once, while the model reads: whichever comes first."""
        self._offer = guess
        parts = (guess.maybe + [p for p in ("move", "choose", "board") if p not in guess.maybe])[:3 if len(guess.maybe) == 3 else 2]
        self._say("ask_which")
        self._question("which", lines.fill("ask_which"), [{"id": p, "text": LIKE[p][0], "show": {"pic": LIKE[p][1]}} for p in parts])

    @staticmethod
    def _as(guess, main, sure=1.0):
        """The same words, made of another part."""
        return match.Guess(main=main, sure=sure, player=guess.player, good=guess.good, bad=guess.bad, numbers=guess.numbers, said=set(guess.said),
                           topic=guess.topic, tables=guess.tables, examples=guess.examples, tool=guess.tool if main == "move" else "",
                           way=guess.way, words=guess.words,
                           set=guess.set if main == guess.main else "alphabet" if main == "trace" else "")

    def _understood(self, got, guess, garden):
        started = guess.certain
        if not isinstance(got, dict) or got.get("main") not in match.PARTS:
            return              # the pictures are there already
        agrees = got["main"] == self.guess.main if started and self.guess else False
        if started and not agrees and (self._answered or guess.sure >= TRUST):
            return              # it is being played already, or the table is surer
        if agrees:
            self._event("guess", main=guess.main, sure=1.0)
        else:
            guess = self._as(guess, got["main"], TRUST)
            self._names_from(got, guess)
            if not started and got.get("fits") != "yes" and got.get("missing"):
                guess.missing = got["missing"]
                self._cannot(guess, garden)
                return
            if started:
                self._say("looked_again")
            self._begin(guess)
        self._title(got.get("title"))

    def _names_from(self, got, guess):
        """What the model found, where the table found nothing. A name goes
        no further than the wall lets a sentence."""
        def fit(name):
            name = name.strip().lower() if isinstance(name, str) else ""
            return name if re.fullmatch(r"[a-z][a-z' ]{1,15}", name) and wall_in.outgoing(name) else ""
        guess.player = guess.player or fit(got.get("player"))
        for other in got.get("others") or []:
            name = fit(other.get("name"))
            if name and name != guess.player:
                if other.get("is") == "good" and not guess.good:
                    guess.good = match.one(name)
                elif other.get("is") == "bad" and not guess.bad:
                    guess.bad = match.one(name)
                    guess.said.add("danger")
        guess.topic = guess.topic or fit(got.get("topic"))

    def _title(self, title):
        if self._titled or not isinstance(title, str) or not self.table.game or first.ready_story(self.table.game):
            return              # a ready story was called by its own name
        title = title.strip()
        if not 2 <= len(title) <= 23 or not wall_in.outgoing(title) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 '!?&-]+", title) or "13" in title:
            self._event("left_out", count=1)
            return

        def name(game):
            first.call(game, title)
            game["written_by"]["/title"] = "model"
            return game
        self.table.everywhere(name)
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

    def _begin(self, guess):
        """A game is on the screen, and the first question is put."""
        self.guess, self._answered, self._misses, self._put = guess, 0, 0, None
        for name in ("player", "good", "bad", "topic", "tool"):
            if wall_in.unfit(getattr(guess, name)):
                setattr(guess, name, "")
        try:
            v = self.table.begin(first.game(guess))
        except table.Refused:
            # What was said of it does not go together: the plain one, then.
            guess.numbers, guess.bad = {}, ""
            v = self.table.begin(first.game(guess))
        self._event("guess", main=guess.main, sure=guess.sure)
        self._version(v)
        self._say(*self._look(guess), topic=guess.topic, title=self.table.game["title"])
        if guess.main == "move" and "thing" not in actions.names(self.table.game):
            guess.said.add("goal")      # there is nothing to count to
        said = set(guess.said) | ({"player"} if guess.player else set()) | ({"examples"} if len(guess.examples) > 1 else set())
        self._queue = [q for q in BANK[guess.main] if not said & set(q["unless"]) and ("only" not in q or guess.set in q["only"])][:MOST]
        self._write()
        self._next()

    def _look(self, guess):
        part = guess.main
        if part == "trace":
            return [{"french letters": "look_trace_french", "numbers": "look_trace_numbers", "shapes": "look_trace_shapes"}.get(guess.set, "look_trace")]
        if part == "move":
            if guess.tool:
                return ["look_move_throw"]
            return ["look_move_catch" if "thing" in actions.names(self.table.game) else "look_move_dodge"]
        if part == "story" and first.ready_story(self.table.game):
            return ["look_story_ready"]
        if part == "choose" and guess.topic:
            return ["look_choose_ready" if first.find(guess.topic, "choose") else "look_choose_topic"]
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
            return
        if not self.brain:
            self._not_heard()
            return
        qid, asked = self.q["id"], self._put
        self._say("think")
        self._event("busy", what=lines.fill("busy_answer"), done=0, of=0)
        self.slot.ask(0, lambda stop: self.brain.answer(asked["text"], [p["text"] for p in asked["picks"]], text, stop),
                      self._back(lambda got: self._answered_by(got) if self.state == "asking" and self.q["id"] == qid else None), "answer")

    def _answered_by(self, got):
        how, free = (got or {}).get("is"), self.q.get("free")
        if how in ("1", "2", "3") and int(how) <= len(self.q["picks"]):
            self._took(reply.took(self.q, int(how) - 1))
        elif how == "other" and free and free[0] == "number" and free[1] <= got.get("number", 0) <= free[2]:
            self._took(reply.Took(free[3] + [got["number"]], free[4]))
        elif how == "away":
            self._away()
        else:
            self._not_heard()

    def _took(self, took):
        was, topic = self.table.game, self.q["id"].endswith(".topic") or self.q["id"].endswith(".what")
        self.hands.drop("ready")
        try:
            done = actions.do(was, took.deed, self.guess)
            v = self.table.put(done.game, done.label)
        except table.Refused:
            self._say("refused")
            self._event("question", **self._put)
            return
        self._answered += 1
        if v.game is not was:       # the first look may have been right already
            self._version(v, was)
        self._say(done.ack or took.ack, **done.slots)
        self.q = None
        if topic:
            self.guess.topic = took.deed[-1]
            self._write()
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
            return
        if not self.brain:
            self._not_heard()
            return
        n, summary = self.table.now.n, grammars.summary(self.table.game)
        self._say("think")
        self._event("busy", what=lines.fill("busy_change"), done=0, of=0)
        self.slot.ask(0, lambda stop: self.brain.change(summary, text, stop),
                      self._back(lambda got: self._changed_by(got) if self.table.now.n == n else None), "change")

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
                v = self.table.put(known.game, known.label)
            except table.Refused:
                self._say("refused")
                return
            if v.label.startswith("called "):
                self._titled = True
            self._version(v, was)
            self._say(known.key, **known.slots)
        if self._shown[0] != self.state:
            self._go(self.state)

    def _changed_by(self, got):
        if not isinstance(got, dict):
            self._not_heard()
            return
        if got.get("cannot"):
            missing = "missing_" + str(got["cannot"]).replace(" ", "_")
            self._event("cannot", missing=got["cannot"], instead="")
            self._say("cannot_change", missing if missing in lines.FIXED else "missing_other")
            return
        was, edits = self.table.game, got.get("edits") or []
        try:
            for e in edits:
                path = e.get("set") or e.get("remove") or ""
                if path.split("/")[1:2] not in (["numbers"], ["look"], [was["parts"]["main"]], ["title"]):
                    raise table.Refused(path, "")
                if not all(wall_in.outgoing(t) for t in _strings(e.get("to"))):
                    raise table.Refused(path, "")
            changed = table.change(was, edits, "model", settle=True)
            v = self.table.put(changed.game, changed.label)
        except table.Refused:
            self._say("refused")
            return
        if v.game is was:
            self._say("already")
            return
        self._version(v, was)
        self._say("change_done")

    def _undo(self, again=False):
        if not self.table.game or self.state in ("adult", "care", "making"):
            return None
        was, gone = self.table.game, self.table.now
        v = self.table.redo() if again else self.table.undo()
        if not v:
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
        for name in ("understand", "answer", "change", "wording"):
            self.slot.drop(name)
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
        if not self._writer:
            return
        writer = self._writer

        def one(item):
            with self._lock:
                if self.closed or writer is not self._writer or self.state in ("care", "adult"):
                    return
                paths = writer.take(item, self.table)
                if paths is None:
                    self._event("left_out", count=1)
                for path in paths or []:
                    self._event("item", path=path, value=_at(self.table.game, path), by="model")
        self.slot.ask(4, lambda stop: self.brain.content(writer.part, writer.topic, writer.have(), writer.left(), writer.bins, stop, one),
                      lambda got: None, "content")


FLIES = {"dragon", "bird", "bee", "plane", "rocket", "bat", "butterfly", "ufo", "helicopter", "owl", "eagle", "balloon", "parrot", "ladybird",
         "fairy", "witch", "kite", "robin", "duck", "ghost", "angel", "fly", "moth", "seagull", "pigeon"}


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
