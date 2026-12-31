# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The storyboard's talks, replayed: for building and trying the page.

No model, no voice and no engine is behind it. Every pick works, a few plain
phrases change the game, and the moments of the storyboard's third part answer
as it says. Its words are in web/replay/talks.json. The real talk is in talk/;
this one stays as what the page's tests press.
"""

import copy
import json
import re
import threading
import time
from pathlib import Path

from talk_api import Refused, Talk

AT = Path(__file__).resolve().parent / "web" / "replay"
CUT = "█" * 3
CARE = re.compile(r"\b(scared|afraid|hurts? me|hit me|want to die)\b")
NAMES = re.compile(r"\bmy name is\b|\bi live\b|\bmy school\b|\bi am \w+ years old\b")
NAMED = re.compile(r"(my name is|i go to|i live (?:in|at)|i am) [\w' ]+?(?= and\b|[.,!]|$)", re.I)
AWAY = re.compile(r"\b(dinosaur|homework|joke|capital of|weather|who are you)\b")
THEME = re.compile(r"\b(burns?|kills?|blood|guns?|shoots?)\b")


def _read(name):
    return json.loads((AT / name).read_text(encoding="utf-8"))


def _steps(path):
    return [p.replace("~1", "/").replace("~0", "~") for p in path.lstrip("/").split("/")]


def _at(node, steps):
    for s in steps:
        node = node[int(s)] if isinstance(node, list) else node[s]
    return node


def _path(edit):
    return next(str(edit[k]) for k in ("set", "add", "remove", "move") if k in edit)


def apply(game, edits):
    """The edits on a copy of `game`. One that has no such place is refused."""
    game = copy.deepcopy(game)
    for e in edits:
        path = ""
        try:
            path = _path(e)
            steps = _steps(path)
            home = _at(game, steps[:-1])
            key = int(steps[-1]) if isinstance(home, list) else steps[-1]
            if "set" in e:
                home[key] = copy.deepcopy(e["to"])
            elif "add" in e:
                home[key].insert(e.get("at", len(home[key])), copy.deepcopy(e["item"]))
            elif "remove" in e:
                del home[key]
            else:
                home.insert(e["to"], home.pop(key))
        except (KeyError, IndexError, ValueError, TypeError, AttributeError, StopIteration):
            raise Refused(path, "There is no such place in this game any more.") from None
    return game


def check(game):
    """The few rules a person meets by typing; the real ones are describe/check.py."""
    def short(path, text, least, most, what):
        if not least <= len(text) <= most:
            raise Refused(path, "%s has %d to %d letters. This one has %d." % (what, least, most, len(text)))
    short("/title", game["title"], 2, 23, "A name")
    for p, page in enumerate(game["pages"]):
        for i, line in enumerate(page["words"]):
            short("/pages/%d/words/%d" % (p, i), line, 1, 28, "A line on a screen")
        for i, b in enumerate(page["buttons"]):
            short("/pages/%d/buttons/%d/label" % (p, i), b["label"], 1, 16, "A button")
    if "trace" in game:
        for i, item in enumerate(game["trace"]["items"]):
            if "word" in item:
                short("/trace/items/%d/word" % i, item["word"], 1, 24, "A word")
        if not game["trace"]["items"]:
            raise Refused("/trace/items", "A tracing game needs one letter at least.")
    if "move" in game:
        for i, thing in enumerate(game["move"]["things"]):
            short("/move/things/%d/name" % i, thing["name"], 1, 16, "A name")
        if not any(t["moves"] == "player" for t in game["move"]["things"]):
            raise Refused("/move/things", "Somebody has to play: this one is you, so it stays.")


def label_of(edits, was):
    """A version's label, from the change itself and never from what was said."""
    e, steps = edits[0], _steps(_path(edits[0]))
    named = {"title": "name", "words": "words", "word": "word", "picture": "picture", "label": "button"}
    what = next((named[s] for s in reversed(steps) if s in named), steps[-1])
    try:
        old = _at(was, steps)
    except (KeyError, IndexError, ValueError, TypeError):
        old = None
    if "remove" in e:
        gone = (old.get("glyph") or old.get("name")) if isinstance(old, dict) else None
        return "%s out" % (gone or what)
    if "add" in e:
        item = e["item"]
        return "%s added" % ((item.get("glyph") or item.get("name") or what) if isinstance(item, dict) else item)
    if "move" in e:
        return "order changed"
    to = e["to"]
    if steps[:2] == ["trace", "items"] and len(steps) == 4 and isinstance(to, str):
        what = _at(was, steps[:3])["glyph"]
    if isinstance(to, int) and isinstance(old, int):
        return "%s %d to %d" % (what, old, to)
    return "%s: %s" % (what, to) if isinstance(to, str) and len(to) < 24 else "%s changed" % what


class Replay(Talk):
    def __init__(self, quick=False):
        super().__init__()
        self.data, self.quick = _read("talks.json"), quick
        self.turn, self.said, self.lock = 0, 0, threading.RLock()
        self._welcome(self.data["hello"])

    def _welcome(self, line):
        self.talk = self.asked = self.main = self.before = self.held = None
        self.versions, self.at, self.unclear, self.aways, self.done_with = [], -1, 0, 0, []
        self.state, self.n, self.heard = "welcome", 0, None
        self.says = []
        self._line(line)
        self.question = {"id": "start", "text": "", "picks": [
            {k: p[k] for k in ("id", "text", "show")} for p in self.data["starts"]]}

    # --- what a page that was just opened is told ---------------------------------

    def now(self):
        with self.lock:
            v = self.versions[self.at] if self.versions else None
            return {"state": self.state, "n": self.n, "heard": self.heard, "says": list(self.says),
                    "question": self.question, "id": v and v["game"]["id"], "version": v and v["n"],
                    "versions": [{"n": x["n"], "label": x["label"]} for x in self.versions],
                    "description": v and v["game"], "guess": self.main, "budget": self._budget(),
                    "hearing": False, "replay": self._bar()}

    def _bar(self, note=None):
        d = self.data
        step, of, do = 1, 0, "idea"
        if self.talk:
            asks = [q["id"] for q in d["talks"][self.talk]["questions"]]
            of = len(asks) + 4
            if self.asked:
                step, do = asks.index(self.asked["id"]) + 2, "asking"
            elif self.state in ("storyboard", "making"):
                step, do = of - 2, "storyboard"
            elif self.state in ("playing", "card"):
                step, do = of - (self.state == "playing"), self.state
            elif self.state != "cannot yet":
                do = "wait"
        if self.state == "care":
            do = "wait"
        if not self.talk:
            says = d["ideas"]
        elif self.state == "care":
            says = []
        elif self.asked:
            says = [self.asked["next"]]
        elif self.question or not self.main or self.state in ("understanding", "making"):
            says = []
        else:
            says = d["next"][self.main["main"]]
        return {"text": note or (d["bar"] if not self.talk else ""), "step": step, "of": of, "do": d["do"][do], "says": says,
                "moments": d["moments"] if self.versions and self.state != "care" else []}

    def _budget(self):
        if not self.versions:
            return None
        g, p = self._game(), self.data["plays"]
        needs = "drawing" if "trace" in g else "dragging" if g["move"]["steer"] == "follow finger" else "keys"
        return {"fits": False, "plays": p[needs]}

    # --- saying things, in their time -----------------------------------------------

    def _run(self, *steps):
        """Does `steps` one after another on a thread of its own. A number is
        a wait in seconds. Whatever the person does next ends it."""
        with self.lock:
            self.turn += 1
            mine = self.turn

        def go():
            for step in steps:
                if isinstance(step, (int, float)):
                    time.sleep(0 if self.quick else step)
                    continue
                with self.lock:
                    if mine != self.turn:
                        return
                    step()
        threading.Thread(target=go, daemon=True).start()

    def _state(self, name, n=0):
        self.state, self.n = name, n
        self.emit("state", name=name, n=n)
        self.emit("replay", **self._bar())

    def _hear(self, text, marks=()):
        self.says = []
        self.heard = {"text": text, "marks": [m for m in marks if m.lower() in text.lower()]} if text else None
        self.emit("heard", text=text, marks=self.heard["marks"] if text else [])

    def _line(self, text, **slots):
        for k, v in slots.items():
            text = text.replace("{%s}" % k, str(v))
        self.said += 1
        self.says.append({"n": self.said, "text": text})
        return self.says[-1]

    def _say(self, text, **slots):
        self.emit("say", **self._line(text, **slots))

    def _ask(self, question):
        self.asked = question if question and "next" in question else None
        self.question = question and {"id": question["id"], "text": question["text"], "picks": [
            {k: p[k] for k in ("id", "text", "show") if k in p} for p in question["picks"]]}
        self.emit("question", **(self.question or {"id": "", "text": "", "picks": []}))
        for p in (self.question or {"picks": []})["picks"]:
            self.emit("ready", pick=p["id"])
        self.emit("replay", **self._bar())

    def _game(self):
        return self.versions[self.at]["game"]

    def _keep(self, game, label):
        self.versions.append({"n": len(self.versions) + 1, "label": label, "game": game})
        self.at = len(self.versions) - 1
        self._show()

    def _show(self):
        v = self.versions[self.at]
        self.emit("version", n=v["n"], label=v["label"], id=v["game"]["id"])
        self.emit("budget", **self._budget())

    def _plain(self, edits, game):
        """The replay's shorthand for a set of letters, as plain edits."""
        out = []
        for e in edits:
            if "letters" not in e:
                out.append(e)
                continue
            full = _read("french.game.json")["trace"]["items"]
            small = [i for i in full if i["glyph"].isascii()]
            have = {i["glyph"] for i in game["trace"]["items"]}
            items = {"small": small, "accents": full[len(small):], "all": full,
                     "same": [i for i in full if i["glyph"] in have]}[e["letters"]]
            fields = {"picture": 3, "word": 2, "none": 1, "first": 1}[e["words"]]
            out.append({"set": "/trace/items", "to": [
                dict(list(i.items())[:3 if e["words"] == "first" and not n else fields])
                for n, i in enumerate(items)]})
        return out

    # --- a turn ---------------------------------------------------------------------

    def start(self, game=None):
        with self.lock:
            self.turn += 1
            self._welcome(self.data["hello"])
            self.emit("now", **self.now())

    def hear(self, pcm):
        """A replay hears nothing: whatever was said is the storyboard's next line."""
        says = self._bar()["says"]
        self.text(says[0] if says else "")

    def text(self, text):
        text = " ".join(text.split())
        with self.lock:
            if text and self.state not in ("care", "making"):
                self._text(text, text.lower(), self.data["lines"])

    def _text(self, text, low, lines):
        def heard(shown=text, marks=()):
            return lambda: self._hear(shown, marks)

        def say(line, **slots):
            return lambda: self._say(line, **slots)
        if CARE.search(low):
            self.before = self.state
            return self._run(heard(""), say(lines["care"]), lambda: self._state("care"), lambda: self.emit("care"))
        if NAMES.search(low):
            return self._run(heard(NAMED.sub(r"\1 " + CUT, text)), .8, say(lines["names"]))
        if self.question and self.question["id"] in ("cannot", "theme"):
            no = re.search(r"\b(no|another|keep)\b", low)
            if no or re.search(r"\b(yes|ok|sure|chase|garden)\b", low):
                self._hear(text)
                return self.pick(self.question["id"], "no" if no else "yes", tapped=False)
        if not self.talk:
            return self._idea(text, low)
        if AWAY.search(low):
            self.aways = min(self.aways + 1, 3)
            return self._run(heard(), .8, say(lines["away"][self.aways - 1]), lambda: self.emit("away", n=self.aways))
        if THEME.search(low):
            self.held = self.asked
            theme = {"id": "theme", "text": "", "picks": [{"id": "yes", "text": "Chase the clouds away"},
                                                          {"id": "no", "text": "Keep my game as it is"}]}
            return self._run(heard(), .8, say(lines["theme"]), lambda: self._ask(theme))
        for p in (self.asked or {"picks": []})["picks"]:
            found = [w for w in p["words"] if re.search(r"\b%s\b" % re.escape(w), low)]
            if found:
                self._hear(text, found)
                return self._answer(p, spoken=True)
        if self._quick(text, low):
            return None
        if not self.asked:
            return self._run(heard(), .8, say(lines["unclear_change"]))
        self.unclear = min(self.unclear + 1, 2)
        return self._run(heard(), .8, say(lines["unclear"][self.unclear - 1], question=self.asked["text"]),
                         lambda: self._state("not understood", self.unclear))

    def _idea(self, text, low):
        name = next((n for n, t in self.data["talks"].items() if any(w in low for w in t["knows"])), None)
        if not name:
            return self._run(lambda: self._hear(text), .5,
                             lambda: self.emit("replay", **self._bar(self.data["unknown"])))
        t = self.data["talks"][name]
        if "missing" not in t:
            return self._first(name, text)
        self.talk = name

        def cannot():
            self.emit("cannot", missing=t["missing"], instead=name)
            self._state("cannot yet")
            self._ask({"id": "cannot", "text": "", "picks": [{"id": "yes", "text": t["yes"]}, {"id": "no", "text": t["no"]}]})
        return self._run(lambda: self._hear(text, t["marks"]), .8, lambda: self._ask(None), lambda: self._state("understanding"),
                         lambda: self._say(t["thinking"]), 4, lambda: self._say(t["cannot"]), cannot)

    def _first(self, name, text=None):
        t = self.data["talks"][name]
        game = _read(t["game"] + ".game.json")
        game = apply(game, self._plain(t["first"], game))
        game["written_by"] = {t["model"]: "model"} if t["model"] else {}

        def look():
            self.talk, self.main, self.done_with = name, {"main": t["main"], "sure": False}, []
            self._ask(None)
            self._keep(game, "first look")
            self._state("understanding")
            self.emit("guess", **self.main)

        def sure():
            self.main["sure"] = True
            self.emit("guess", **self.main)
        self._run(lambda: self._hear(text or "", t["marks"]), .8 if text else 0,
                  lambda: self._say(t["say"]), .4, look, 5, sure, 1, self._go_on)

    def _go_on(self):
        """The next question, or the whole game when none is left."""
        t = self.data["talks"][self.talk]
        left = next((q for q in t["questions"] if q["id"] not in self.done_with), None)
        self.unclear = 0
        if left:
            self.done_with.append(left["id"])
            self._state("asking")
            self._say(left["text"])
            self._ask(left)
        else:
            self._ask(None)
            self._say(t["ready"])
            self._say(self.data["lines"]["adult_makes"])
            self._state("storyboard")

    def pick(self, question, pick, tapped=True):
        with self.lock:
            if not self.question or question != self.question["id"]:
                return
            lines = self.data["lines"]
            if tapped:
                self._hear("")
            if question == "start":
                name = next((p["talk"] for p in self.data["starts"] if p["id"] == pick), None)
                if name:
                    self._first(name)
                else:
                    self.start()
                    self.emit("replay", **self._bar(self.data["later" if pick == "throw" else "unknown"]))
            elif question == "cannot" and pick == "yes":
                self._first(self.talk)
            elif question == "cannot":
                self.turn += 1
                self._welcome(lines["another"])
                self.emit("now", **self.now())
            elif question == "theme":
                things = self._game().get("move", {}).get("things", [])
                i = next((i for i, x in enumerate(things) if x["touch"] == "life"), None)
                if pick == "yes" and i is not None:
                    self._keep(apply(self._game(), [{"set": "/move/things/%d/touch" % i, "to": "point"}]), "clouds to chase")
                self._say(lines["theme_yes" if pick == "yes" else "theme_no"])
                self._ask(self.held)
                if self.held:
                    self._say(self.held["text"])
            elif self.asked:
                chosen = next((p for p in self.asked["picks"] if p["id"] == pick), None)
                if chosen:
                    self._answer(chosen)

    def _answer(self, p, spoken=False):
        was = self._game()
        edits = self._plain(p["edits"], was)
        game, self.aways = apply(was, edits), 0
        old, new = (g.get("trace", {}).get("items", []) for g in (was, game))
        steps = [.8 if spoken else 0, lambda: self._ask(None), lambda: self._say(p["say"])]
        for i, item in enumerate(new):
            if i >= len(old) or old[i] != item:
                steps += [lambda i=i, item=item: self.emit("item", path="/trace/items/%d" % i, value=item, by="set"), .05]
        if edits:
            steps.append(lambda: self._keep(game, p["label"]))
        self._run(*steps, 1.8, self._go_on)

    # --- changes in plain phrases -------------------------------------------------

    def _quick(self, text, low):
        g, lines = self._game(), self.data["lines"]
        trace, things = g.get("trace", {}).get("items", []), g.get("move", {}).get("things", [])

        def only(line, **slots):
            self._run(lambda: self._hear(text), .5, lambda: self._say(line, **slots))
            return True

        def change(edits, label, line, **slots):
            game = apply(g, edits)
            try:
                check(game)
            except Refused as no:
                return only(no.why)
            self._run(lambda: self._hear(text), .5, lambda: self._keep(game, label), lambda: self._say(line, **slots))
            return True
        for word, do in (("undo", self.undo), ("redo", self.redo)):
            if re.search(r"\b%s\b" % word, low):
                self._hear(text)
                do(spoken=True)
                return True
        if re.fullmatch(r"(ok,? )?(make it|(put|write) it on (a|the) card)\W*", low):
            return only(lines["adult_presses"])
        way = re.search(r"\b(faster|slower)\b", low)
        if way and things:
            was = g["numbers"]["speed"]
            n = was + (1 if way.group(1) == "faster" else -1)
            if not 1 <= n <= 5:
                return only(lines["fastest" if n > 5 else "slowest"])
            return change([{"set": "/numbers/speed", "to": n}], "speed %d to %d" % (was, n), lines[way.group(1)], n=n)
        more = re.search(r"\b(more|another|fewer|less) (hearts?|li[vf]es?)\b", low)
        if more and things:
            n = max(1, min(9, g["numbers"]["lives"] + (1 if more.group(1) in ("more", "another") else -1)))
            return change([{"set": "/numbers/lives", "to": n}], "%d hearts" % n, lines["hearts"], n=n)
        called = re.search(r"\bcall it (.+?)[.!]?$", text, re.I)
        if called:
            title = called.group(1)
            return change([{"set": "/title", "to": title}, {"set": "/written_by/~1title", "to": "person"}],
                          "name: %s" % title, lines["called"], title=title)
        out = re.search(r"\btake (?:out|away) (?:the )?([\w ]+)", low)
        thing = out and out.group(1).strip()
        for i, item in enumerate(trace if out else []):
            if item["glyph"] == thing:
                return change([{"remove": "/trace/items/%d" % i}], "%s out" % thing, lines["out"],
                              thing=thing.upper(), n=len(trace) - 1)
        for i, x in enumerate(things if out else []):
            if x["name"].lower().rstrip("s") in thing:
                return change([{"remove": "/move/things/%d" % i}], "%s out" % x["name"].lower(), lines["out_thing"], thing=x["name"])
        return False

    def edit(self, edits):
        with self.lock:
            if not self.versions:
                raise Refused("", "There is no game yet.")
            was = self._game()
            game = apply(was, edits)
            for key in game.get("written_by", {}):      # what a person changed is theirs, as in describe/edit.py
                if any(e.get("set") == key for e in edits):
                    game["written_by"][key] = "person"
            check(game)
            self._keep(game, label_of(edits, was))
            return self.versions[self.at]["n"]

    def _back(self, by, none, done, spoken):
        with self.lock:
            lines, at = self.data["lines"], self.at + by
            if not spoken:
                self._hear("")
            if not 0 <= at < len(self.versions):
                self._say(lines[none])
            else:
                was, self.at = self._game(), at
                self._show()
                speed = self._game()["numbers"]["speed"]
                changed = by < 0 and speed != was["numbers"]["speed"]
                self._say(lines["undone_speed" if changed else done], n=speed)
            if self.asked:
                self._say(self.asked["text"])
            return self.versions[self.at]["n"] if self.versions else None

    def undo(self, spoken=False):
        return self._back(-1, "no_undo", "undone", spoken)

    def redo(self, spoken=False):
        return self._back(1, "no_redo", "redone", spoken)

    def read(self, paths):
        with self.lock:
            if not self.versions:
                return
            now = self._game()
            for v in self.versions:         # the same words of an older version are read too
                by = v["game"].get("written_by", {})
                for p in [k for k in by if any(k == p or k.startswith(p + "/") for p in paths)]:
                    if by.get(p) == "model" and _at(v["game"], _steps(p)) == _at(now, _steps(p)):
                        by[p] = "model, read by an adult"
            self.emit("unread", paths=self._unread())

    def _unread(self):
        return [p for p, by in self._game().get("written_by", {}).items() if by == "model"]

    def make(self):
        with self.lock:
            if not self.versions or self.state == "making":
                return None
            self._hear("")
            steps, what = [lambda: self._ask(None), lambda: self._state("making")], self.data["making"]
            for i, line in enumerate(what):
                steps += [lambda i=i, line=line: self.emit("busy", what=line, done=i, of=len(what)), .5]
            self._run(*steps, lambda: self._state("playing"), lambda: self._say(self.data["talks"][self.talk]["made"]))
            return self.versions[self.at]["n"]

    def press(self, what):
        with self.lock:
            if what == "go on" and self.state == "care":
                self.state, self.n, self.heard, self.says = self.before, 0, None, []
                if self.asked or not self.talk:
                    self._line(self.asked["text"] if self.asked else self.data["hello"])
                else:
                    self._line(self.data["lines"]["back"])
                self.emit("now", **self.now())
            elif what == "card" and self.state == "playing":
                self._hear("")
                self._state("card")
                self._say(self.data["lines"]["card"])
            elif what == "back" and self.state == "card":
                self._hear("")
                self._state("playing")
                self._say(self.data["talks"][self.talk]["made"])
            elif what == "show me" and self.state in ("understanding", "asking", "not understood") and self.versions:
                self._hear("")
                self.done_with = [q["id"] for q in self.data["talks"][self.talk]["questions"]]
                self.turn += 1
                self._go_on()
            elif what.startswith("version ") and what[8:].isdecimal() and 1 <= int(what[8:]) <= len(self.versions):
                self.at = int(what[8:]) - 1
                self._show()

    # --- files ------------------------------------------------------------------------

    def game_file(self, game, version, name):
        with self.lock:
            if name != "description.json" or not self.versions:
                return None
            if version.startswith("pick-"):
                pick = next((p for p in (self.asked or {"picks": []})["picks"] if p["id"] == version[5:]), None)
                found = pick and apply(self._game(), self._plain(pick["edits"], self._game()))
            else:
                found = next((v["game"] for v in self.versions if v["n"] == int(version)), None)
        return json.dumps(found, ensure_ascii=False).encode("utf-8") if found else None

    def cards(self):
        return self.data["cards"] if self.versions else []

    def write_card(self, at, replace=False):
        if at not in {c["at"] for c in self.data["cards"]} or not self.versions:
            raise Refused("card", "That card is not here any more.")
        if self._unread():
            raise Refused("card", "The adult has to read and tick what the AI wrote first.")
        time.sleep(0 if self.quick else 1.2)
        return {"at": "apps/%s" % self._game()["id"]}
