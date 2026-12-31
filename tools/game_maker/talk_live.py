# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The talk, the game's file, the voice and the card, joined for the page.

    Live(brain, voice, images, home, cards)

talk/ leads the talk, describe/ holds the game and makes its .wasm out of the
engine's images, voice/ hears and speaks. Each may be missing: without a voice
the words are read, without the images the page draws a sketch of the game.
What is said in a talk is kept nowhere; the versions of a game are, in `home`.
"""

import hashlib
import json
import threading
import time
from collections import OrderedDict
from pathlib import Path

import kept as here
import sdcards
from describe import budget, weld
from describe import check as rules
from describe import history
from describe.pictures import LIBRARY
from talk import match
from talk.talk import Hooks
from talk.talk import Talk as Leading
from talk_api import Refused, Talk

MAKING = ("Checking every screen", "Putting the game together", "Opening it as a console would")
FILES_KEPT = 60
SETTLED = ("storyboard", "making", "playing", "card")


class Asked(Hooks):
    """What the talk asks the rest of the maker for."""

    def __init__(self, live):
        self.live = live

    def keep(self, n, label, game):
        live = self.live
        if live.home:
            try:
                if not live.kept:
                    live.home.mkdir(parents=True, exist_ok=True)
                    live.kept = history.History(here.new_folder(live.home))
                if n in live.numbers:
                    live.kept.open(live.numbers[n])         # undone, or opened again: no new one
                    self.amend(n, game)
                else:
                    live.numbers[n] = live.kept.keep(live.named(game), label)
            except (OSError, ValueError):
                live.emit("not_kept")   # a full disk stops no talk
        if live.images:
            live.weigh(game)
        return []

    def amend(self, n, game):
        live = self.live
        if live.kept and n in live.numbers:
            try:
                live.kept.amend(live.numbers[n], live.named(game))
            except OSError:
                live.emit("not_kept")

    def prepare(self, question, pick, game):
        self.live.picks[pick] = game
        try:
            return bool(self.live.images and self.live.wasm(game))
        except (ValueError, weld.WeldError):
            return False

    def make(self, game):
        """Each step says what is being done, and does it."""
        steps = [lambda: rules.refuses(game)]
        if self.live.images:
            steps += [lambda: self.live.wasm(game) and None, lambda: sdcards.look_inside(self.live.wasm(game)) and None]
        try:
            for i, (what, step) in enumerate(zip(MAKING, steps)):
                self.live.emit("busy", what=what, done=i, of=len(steps))
                bad = step()
                if bad:
                    return {"ok": False, "why": bad[0].why}
        except (ValueError, weld.WeldError, sdcards.CardError) as no:
            return {"ok": False, "why": str(no)}
        return {"ok": True, "why": ""}

    def voice(self, texts):
        if self.live.voice:
            self.live.voice.prepare(texts)


class Live(Talk):
    def __init__(self, brain=None, voice=None, images=None, home=None, cards=None):
        super().__init__()
        self.voice, self.home, self.cards_at = voice, home and Path(home), cards
        self.images = Path(images) if images and any(Path(images).glob("bge-*.wasm")) else None
        self._files, self._lock = OrderedDict(), threading.Lock()
        self._forget()
        self.talk = Leading(self._told, Asked(self), brain, adult="server")
        here.brainos()                  # read now, not while the first game is being shown
        self._begun, self._hearing, self._fetching = False, None, False
        if voice:
            threading.Thread(target=self._watch_voice, daemon=True).start()

    def _forget(self):
        self._says, self._heard, self._guess, self._budget, self._question = [], None, None, None, None
        self.picks, self._sounds, self.kept, self._care, self._speaking, self._worry = {}, {}, None, None, False, ""
        self._taken, self._cards = None, {"id": "", "on": {}}
        self.numbers = {}               # a version of the talk: its number among the kept

    def named(self, game):
        """The game under an id of its own. It follows the title until the game
        is on a card, and is what the talk calls it only where nobody else is."""
        if not game:
            return game
        if self._taken is None:
            self._taken = here.taken(self.home, self.kept and self.kept.folder.name)
        return {**game, "id": self._cards["id"] or here.free(game["id"], self._taken)}

    # ---- what the talk tells, as the page wants it
    def _told(self, name, fields):
        if name == "say":
            if self.voice:
                self._sounds[fields["n"]] = self.voice.say(fields["text"], fields["slow"])
            self._says.append({"n": fields["n"], "text": fields["text"]})
        elif name == "heard":
            self._heard, self._says, self._worry = dict(fields), [], ""
        elif name == "worry":
            self._worry = (self._heard or {}).get("text", "")
            fields = {"text": self._worry}
        elif name == "guess":
            self._guess = fields = {"main": fields["main"], "sure": fields["sure"] >= match.SURE}
        elif name == "version":
            fields = {**fields, "id": self.named(self.talk.description)["id"], "unread": self.talk.unread()}
        elif name == "field" and fields["path"] == "/id":
            return                      # the page is told the one it goes by
        elif name == "question":
            self._question = dict(fields)
        elif name == "state" and fields["name"] in SETTLED and self._question:
            self._question = None       # it was answered, and no other follows it
            self.emit("question", id="", text="", picks=[])
        elif name == "care":
            self._care = dict(fields)
        elif name == "adult_gone":
            self.adult_gone()
            return
        self.emit(name, **fields)
        if name == "item":              # a line of the AI's joined: it waits to be read
            self.emit("unread", paths=self.talk.unread())

    def _turn(self):
        """Something was pressed: what was said before it is over."""
        if self.voice:
            self.voice.hush()
        self._heard, self._says, self._worry = None, [], ""
        self.emit("heard", text="", marks=[])

    def adult_gone(self):
        """Set by the server: the talk was told that no adult is there."""

    def adult(self, here):
        if here:
            self.talk.adult_here()
        elif self.voice:
            self.voice.drop()
            self.voice.hush(everything=True)

    def begun(self):
        return self._begun and bool(self.talk.description)

    def now(self):
        if not self._begun:             # the first page, once an adult is here
            self.start()
        now = self.talk.now()
        now["description"] = self.named(now["description"])
        now["id"] = (now["description"] or now)["id"]
        now.update(says=list(self._says), question=self._question, heard=self._heard, guess=self._guess, budget=self._budget, replay=None,
                   hearing=bool(self._hearing), engine=bool(self.images), needs=self._needs(), unread=self.talk.unread(), worry=self._worry,
                   care=self._care if now["state"] == "care" else None)
        return now

    # ---- what the page asks for
    def make(self):
        self._turn()
        self.talk.make()

    def games(self):
        return here.listed(self.home)

    def start(self, game=None):
        """A new talk; or the kept game in the folder `game`, with every version
        it has, as it was left."""
        try:
            folder, versions, place = here.opened(self.home, game) if game else (None, [], 0)
        except ValueError as no:
            raise Refused("game", str(no)) from None
        self._begun = True
        if self.voice:
            self.voice.hush(everything=True)
        self._forget()
        if folder:
            self.kept, self._cards = history.History(folder), here.on_cards(folder)
            self.numbers = {i: n for i, (n, _label, _game) in enumerate(versions, 1)}
        self.talk.start(versions[place][2] if folder else None)
        if folder:
            with self.talk._lock:
                self.talk.table.recall([v[1:] for v in versions], place)
            if self.images:
                self.weigh(self.talk.description)
        self.emit("now", **self.now())

    def text(self, text):
        self.talk.text(text)

    def hear(self, pcm):
        if self.voice:
            self.voice.hush()
            self._understood(self.voice.hear(pcm, self.talk.hints()))

    def hear_piece(self, pcm):
        if not self.voice:
            return False
        if not self._speaking:          # the talk button is down: the maker is quiet
            self._speaking = True
            self.voice.hush()
        return self.voice.feed(pcm)

    def hear_done(self):
        self._speaking = False
        if self.voice:
            self._understood(self.voice.done(self.talk.hints()))

    def hear_drop(self):
        self._speaking = False
        if self.voice:
            self.voice.drop()

    def _understood(self, heard):
        if heard.why in ("loading", "stopped", "absent"):
            self.emit("deaf")
        elif heard.why != "short":
            self.talk.hear(heard.text)

    def pick(self, question, pick):
        self._turn()
        self.talk.pick(question, pick)

    def press(self, what):
        self._turn()
        if what.startswith("version ") and what[8:].isdecimal():
            self.talk.open(int(what[8:]))
        else:
            self.talk.press(what)

    def edit(self, edits):
        got = self.talk.edit(edits) or {"refused": True, "field": "", "why": ""}
        if got.get("refused"):
            raise Refused(got["field"], got["why"], got.get("fix"))
        return got["version"]

    def read(self, paths):
        self.talk.read(paths)

    def undo(self):
        self._turn()
        return (self.talk.undo() or {}).get("version")

    def redo(self):
        self._turn()
        return (self.talk.redo() or {}).get("version")

    def close(self):
        self.talk.close()
        if self.voice:
            self.voice.stop()

    # ---- the voice
    def wav(self, n):
        number = self._sounds.get(n)
        return self.voice.sound(number) if number is not None else None

    def _watch_voice(self):
        while True:
            ready = self.voice.state()["hearing"] == "ready"
            if ready != self._hearing:
                self._hearing = ready
                self.emit("hearing", on=ready)
            time.sleep(1)

    def _needs(self):
        needs = self.voice and self.voice.needs()
        return needs and {k: needs[k] for k in ("why", "what", "bytes")}

    def install_voice(self):
        """The adult's press: what was offered is fetched, and no more. The
        voice's programs first; Microsoft's part is offered after them."""
        if self._fetching or not self._needs():
            return
        self._fetching = True

        def go():
            import setup
            from voice import parts, runtime
            def fetch(url, dest, size=None, sha256=None):
                self.emit("fetching", what="%s, %d MB" % (Path(dest).name, (size or 0) / 1e6 + 1))
                return setup.fetch(url, dest, size, sha256, told=lambda line: self.emit("fetching", what=line))
            why = None
            try:
                if parts.missing("voice"):
                    parts.gather("voice", fetch)
                else:
                    runtime.install(fetch, lambda line: self.emit("fetching", what=line))
                self.voice.start()
            except setup.Stopped as e:  # no network, or the site turned it away
                why = str(e)
            except Exception:           # the installer was closed
                why = ""
            finally:
                # What is still needed first: it clears the line about the fetch.
                self.emit("needs", **{"needs": self._needs()})
                if why is not None:
                    self.emit("fetching", what=why, failed=True)
                self._fetching = False
        threading.Thread(target=go, daemon=True).start()

    # ---- the game's files
    def weigh(self, game):
        """Where it plays, in words, from the file itself."""
        try:
            said, rows = budget.words(game, self.wasm(game))
        except (ValueError, weld.WeldError):
            said, rows = "", []
        self._budget = {"plays": said, "rows": [list(r) for r in rows]} if said else None
        self.emit("budget", **(self._budget or {"plays": ""}))

    def wasm(self, game, preview=None):
        key = json.dumps([game, preview], sort_keys=True)
        with self._lock:
            if key in self._files:
                self._files.move_to_end(key)
                return self._files[key]
        made = weld.game(game, self.images, preview=preview)
        with self._lock:
            self._files[key] = made
            while len(self._files) > FILES_KEPT:
                self._files.popitem(last=False)
        return made

    def _picked(self, pick):
        """The game an answer would make. A question is shown and said before
        the last of these is ready, so one that belongs to it is waited for:
        without that its button had no picture on a quick computer."""
        until = time.monotonic() + 3
        while pick not in self.picks and time.monotonic() < until \
                and any(p["id"] == pick for p in (self.talk._put or {}).get("picks", ())):
            time.sleep(.02)
        return self.picks.get(pick)

    def game_file(self, game, version, name):
        if version.startswith("pick-"):
            found = self._picked(version[5:])
        else:
            found = next((v.game for v in self.talk.table.versions if v.n == int(version)), None)
        if not found:                   # its name may have been changed since: the number is enough
            return None
        found = self.named(found)
        if name == "description.json":
            return json.dumps(found, ensure_ascii=False).encode("utf-8")
        if not self.images:
            return None
        if name == "game.txt":
            try:
                return sdcards.listing(found, self.wasm(found))
            except (ValueError, weld.WeldError, sdcards.CardError):
                return None
        page = None if name == "game.wasm" else int(name[5:-5])
        if page is not None and page >= len(found["pages"]):
            return None
        try:
            return self.wasm(found, page if page is None else (page, 0))
        except (ValueError, weld.WeldError):
            return None

    def pictures(self):
        return LIBRARY

    # ---- the card
    def cards(self):
        return sdcards.found(self.cards_at) if self.begun() else []

    def write_card(self, at, replace=False):
        game = self.talk.description
        if not game:
            raise Refused("card", "There is no game yet.")
        if not self.images:
            raise Refused("card", "The part that makes the game's file is not on this computer yet.")
        try:
            wasm = weld.for_card(game, self.images)
            if at not in [c["at"] for c in self.cards()]:
                raise sdcards.CardError("That card is not here any more.")
            game = self.named(game)
            name, again = sdcards.place(at, game["id"], self._cards["on"], lambda wanted, there: here.free(wanted, there | self._taken))
            if again and not replace:
                return {"there": "apps/" + name}
            self._written(name, hashlib.sha256(wasm).hexdigest())
            return {"at": sdcards.write(at, {**game, "id": name}, wasm, self.cards_at)}
        except weld.Unread:
            raise Refused("card", "The adult has to read and tick what the AI wrote first.") from None
        except (ValueError, weld.WeldError, sdcards.CardError) as no:
            raise Refused("card", str(no)) from None

    def _written(self, name, sha):
        """Noted before it is written: a card pulled out half way holds this game
        too, and it is this one's place when it comes back."""
        self._cards["id"] = self._cards["id"] or name
        on = self._cards["on"].setdefault(name, [])
        if sha not in on:
            on.append(sha)
        if self.kept:
            try:
                here.note(self.kept.folder, self._cards)
            except OSError:
                self.emit("not_kept")
