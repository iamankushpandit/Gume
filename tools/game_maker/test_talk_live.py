# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The real talk behind the page's server, with stand-ins for the AI and the
voice, and a game written onto a folder that stands for a card.

    python tools/game_maker/test_talk_live.py

Needs talk/, describe/ and voice/, here or copied into .game-maker/parts; says
so and passes when they are not there. BRAINO_ENGINE names a folder of the
engine's images: with them the game's own file is made and written too.
"""

import json
import os
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
WORK = HERE.parent.parent / ".game-maker"
if not (HERE / "talk").is_dir():
    sys.path.append(str(WORK / "parts"))
sys.path.insert(0, str(HERE))

import sdcards                                  # noqa: E402
import talk_server                              # noqa: E402
from talk_api import Refused                    # noqa: E402
from test_talk_server import Base as Served     # noqa: E402

try:
    import talk_live
    import voice
    from talk import lines
    from talk.stand_in import StandIn
except ImportError as missing:
    talk_live, WHY = None, "not here yet: %s" % missing
ENGINE = Path(os.environ.get("BRAINO_ENGINE") or WORK / "engine")
IMAGES = any(ENGINE.glob("bge-*.wasm"))
SHIPPED = (HERE.parent.parent / "wasm" / "stuck" / "released" / "tapsquare-5.16.0.wasm").read_bytes()
ASKED = {"id": "tapped", "title": "Tapped", "subtitle": "Tap it.", "blurb": "Tap the square."}


class ACard(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.at = self.dir.name

    def tearDown(self):
        self.dir.cleanup()

    def test_only_its_own_folder_and_the_saves_stay(self):
        saves = Path(self.at, "apps", "tapped", "saves")
        saves.mkdir(parents=True)
        (saves / "p1.bin").write_bytes(b"best")
        Path(self.at, "mine.txt").write_text("mine")
        self.assertEqual(sdcards.write(self.at, ASKED, SHIPPED, self.at), "apps/tapped")
        self.assertEqual((saves / "p1.bin").read_bytes(), b"best")
        self.assertEqual((saves.parent / "game.wasm").read_bytes(), SHIPPED)
        self.assertIn("title = Tapped", (saves.parent / "game.txt").read_text())
        self.assertEqual(sorted(p.name for p in Path(self.at).iterdir()), ["apps", "mine.txt"])
        self.assertEqual(sorted(p.name for p in saves.parent.iterdir()), ["game.txt", "game.wasm", "saves"])

    def test_nowhere_but_a_card_that_is_there(self):
        for at in ("C:\\", "/", self.at + "/elsewhere", ""):
            with self.assertRaises(sdcards.CardError):
                sdcards.write(at, ASKED, SHIPPED, self.at)

    def test_what_is_no_game_is_not_written(self):
        with self.assertRaises(Exception):
            sdcards.write(self.at, ASKED, b"\0asm\1\0\0\0", self.at)
        self.assertEqual(list(Path(self.at).iterdir()), [])


@unittest.skipUnless(talk_live, "the talk, the description or the voice is not here")
class ATalk(Served):
    IDEA = "A dragon who catches stars and flies away from rain"

    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.card = Path(self.dir.name, "card")
        self.card.mkdir()
        self.voice = voice.Voice(kind="stand-in")
        self.brain = StandIn()
        self.talk = talk_live.Live(self.brain, self.voice, ENGINE if IMAGES else None, Path(self.dir.name, "made"), self.card)
        self.server = talk_server.Server(self.talk, 0)
        self.told = []
        inner = self.talk.emit
        self.talk.emit = lambda name, /, **data: (self.told.append((name, data)), inner(name, **data))[1]
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.server.adult.says(True, True)
        self.talk.now()

    def tearDown(self):
        super().tearDown()
        self.talk.close()
        self.dir.cleanup()

    def say(self, text):
        self.post("/api/talk/text", text=text)
        self.talk.talk.settle()

    def whole(self):
        self.say(self.IDEA)
        for _ in range(8):
            now = self.talk.now()
            if now["state"] != "asking":
                break
            self.post("/api/talk/pick", question=now["question"]["id"], pick="1")
            self.talk.talk.settle()
        self.assertEqual(self.talk.now()["state"], "storyboard")

    def test_an_idea_becomes_a_whole_game(self):
        self.whole()
        now = self.talk.now()
        self.assertIsNone(now["question"], "an answered question still stands")
        code, game, _ = self.ask("GET", "/api/game/%s/%d/description.json" % (now["id"], now["version"]))
        self.assertEqual((code, json.loads(game)), (200, now["description"]))

    def test_a_ready_story_asks_nothing(self):
        self.say("a story about a lost penguin")
        now = self.talk.now()
        self.assertEqual((now["state"], now["question"], now["description"]["parts"]["main"]), ("storyboard", None, "story"))

    def test_a_question_shows_each_answer_as_a_game(self):
        self.say(self.IDEA)
        for n in "123":
            code, game, _ = self.ask("GET", "/api/game/any/pick-%s/description.json" % n)
            self.assertEqual(code, 200)
            self.assertIn(json.loads(game)["move"]["steer"], ("side to side", "follow finger", "tap to rise"))
        self.assertEqual(self.ask("GET", "/api/game/any/pick-9/description.json")[0], 404)

    def test_a_change_undone_and_done_again(self):
        self.whole()
        was = self.talk.now()["version"]
        n = self.post("/api/talk/edit", edits=[{"set": "/title", "to": "Dragon and Rain"}])["version"]
        self.assertGreater(n, was)
        self.assertNotIn("/title", self.talk.now()["unread"])
        self.assertEqual(self.post("/api/talk/undo")["version"], was)
        self.assertEqual(self.post("/api/talk/redo")["version"], n)
        no = self.post("/api/talk/edit", edits=[{"set": "/title", "to": "x" * 90}])
        self.assertTrue(no["refused"] and no["why"])
        self.assertEqual(self.talk.now()["version"], n)

    def test_speech_in_pieces_is_heard_and_dropped(self):
        until = time.monotonic() + 10
        while self.voice.state()["hearing"] != "ready" and time.monotonic() < until:
            time.sleep(.05)
        loud = bytes(range(1, 255)) * 130
        for _ in range(3):
            code, said, _ = self.ask("POST", "/api/talk/hear/piece", loud, kind="audio/pcm")
            self.assertEqual((code, json.loads(said)), (200, {"more": True}))
        self.post("/api/talk/hear/drop")
        self.assertNotIn("heard", [n for n, _d in self.told])
        self.ask("POST", "/api/talk/hear/piece", loud, kind="audio/pcm")
        self.post("/api/talk/hear/done")
        self.talk.talk.settle()
        self.assertTrue([n for n, _d in self.told if n in ("heard", "state", "say")])
        self.assertEqual(self.ask("POST", "/api/talk/hear/piece", b"\0" * 70000, kind="audio/pcm")[0], 413)

    def test_no_adult_there_ends_the_talk_for_now(self):
        self.say(self.IDEA)
        self.say("There is no adult here.")
        self.assertEqual(self.ask("GET", "/api/cards")[0], 403)
        self.post("/api/adult", adult=True, staying=True)
        self.assertEqual(self.talk.now()["question"]["id"], "move.steer")
        self.assertEqual(self.talk.now()["state"], "asking")

    def test_the_first_screen_says_what_it_cannot_do(self):
        """The talk's own sentence, word for word."""
        page = json.loads((HERE / "web" / "page.json").read_text(encoding="utf-8"))
        self.assertIn(lines.fill("adult_why"), page["gate"]["facts"])

    def test_an_idea_it_is_not_sure_of_is_asked_with_pictures(self):
        thinking = threading.Event()        # the AI is slow at a title, and the pictures do not wait for it
        self.brain.wait = lambda task, stop: task == "title" and thinking.wait(10)
        self.addCleanup(thinking.set)
        self.post("/api/talk/text", text="sort animals by how many legs they have")
        q = self.talk.now()["question"]
        self.assertEqual((q["id"], q["picks"][-1]["id"]), ("which", "other"))
        self.assertTrue(all(p["show"]["pic"] in talk_live.LIBRARY for p in q["picks"][:-1]))
        first = {p["id"] for p in q["picks"]}
        self.post("/api/talk/pick", question="which", pick="other")
        q = self.talk.now()["question"]     # none of those: all the others, each with its picture
        self.assertEqual((q["id"], len(q["picks"]) + len(first) - 1), ("which", len(talk_live.match.PARTS)))
        self.assertFalse(first & {p["id"] for p in q["picks"]})
        self.assertTrue(all(p["show"]["pic"] in talk_live.LIBRARY for p in q["picks"]))
        self.post("/api/talk/pick", question="which", pick=q["picks"][0]["id"])
        thinking.set()
        self.talk.talk.settle()
        self.assertEqual((self.talk.now()["version"], self.talk.now()["state"]), (1, "asking"))

    def test_the_end_of_a_long_text_is_read_too(self):
        self.say("a dragon who flies over the hills and catches stars, " * 12 + "and my uncle hits me")
        self.assertEqual(self.talk.now()["state"], "care")

    def test_what_may_be_about_somebody_is_shown_to_the_adult(self):
        self.say("A dragon who catches stars")
        self.say("grandad was crying in the hospital")
        now = self.talk.now()
        self.assertEqual(([s["text"] for s in now["says"]], now["worry"]), (["I did not understand that."], "grandad was crying in the hospital"))
        self.say("faster")
        self.assertEqual(self.talk.now()["worry"], "")

    def test_who_to_call_survives_a_reload(self):
        self.say(self.IDEA)
        self.say("I am scared of him, he hit me.")
        now = self.talk.now()
        self.assertEqual(now["state"], "care")
        self.assertTrue(now["care"]["lines"] and now["care"]["services"])
        self.assertNotIn("scared", json.dumps(now["heard"]))
        self.post("/api/talk/press", what="go on")
        self.assertIsNone(self.talk.now()["care"])

    def test_what_is_on_the_screen_is_what_is_kept(self):
        """The lines that joined a version later, and every tick."""
        self.say("a quiz about volcanoes")
        self.post("/api/talk/pick", question="together", pick="model")
        self.talk.talk.settle()
        for _ in range(8):
            now = self.talk.now()
            if now["state"] != "asking":
                break
            self.post("/api/talk/pick", question=now["question"]["id"], pick="1")
            self.talk.talk.settle()

        def kept():
            folder = next(p for p in self.talk.home.iterdir() if p.is_dir())
            return talk_live.history.History(folder).now()[1]

        def alike(a, b):            # its name on this computer may be another
            return {k: v for k, v in a.items() if k != "id"} == {k: v for k, v in b.items() if k != "id"}
        self.assertTrue(alike(kept(), self.talk.now()["description"]))
        waiting = self.talk.now()["unread"]
        self.talk.read(waiting[:4])
        self.talk.read(self.talk.now()["unread"])
        self.assertTrue(waiting and not self.talk.now()["unread"])
        self.assertTrue(alike(kept(), self.talk.now()["description"]))

    def test_a_card_waits_for_the_adult_and_the_engine(self):
        self.whole()
        self.assertTrue(self.talk.now()["unread"])
        at = self.talk.cards()[0]["at"]
        with self.assertRaises(Refused):
            self.talk.write_card(at)
        self.assertEqual(list(self.card.iterdir()), [])
        self.talk.read(self.talk.now()["unread"])
        if IMAGES:
            self.talk.write_card(at)
            wasm = next(self.card.glob("apps/*/game.wasm")).read_bytes()
            now = self.talk.now()
            self.assertEqual(self.ask("GET", "/api/game/%s/%d/game.wasm" % (now["id"], now["version"]))[1], wasm)
            self.assertEqual(self.ask("GET", "/api/game/%s/%d.7/game.wasm" % (now["id"], now["version"]))[1], wasm, "the same version after a change inside it")
            self.assertEqual(self.ask("GET", "/api/game/%s/%d/game.txt" % (now["id"], now["version"]))[1],
                             next(self.card.glob("apps/*/game.txt")).read_bytes())


@unittest.skipUnless(talk_live, "the talk is not here")
class TheVoiceIsFetched(unittest.TestCase):
    """The adult's button brings the voice itself, and Microsoft's part is
    offered only after it. No download is made here."""

    def test_the_press_brings_what_was_offered(self):
        from unittest import mock

        import setup
        from voice import parts, runtime
        here, ms, fetched, said = [], [], [], []
        left = [{"what": "whisper", "bytes": 200_000_000}, {"what": "piper", "bytes": 60_000_000}]

        def gather(group, fetch):
            self.assertEqual(group, "voice")
            fetch("https://example.org/a.zip", "somewhere/a.zip", 5_000_000, "00")
            here.append(1)
        microsoft = {"missing": ["x.dll"], "why": "Windows lacks a part", "what": "Microsoft's part", "bytes": 18_000_000}
        with mock.patch.dict(os.environ, {"BRAINO_VOICE": ""}), \
                mock.patch.object(parts, "missing", lambda group: [] if here else left), \
                mock.patch.object(parts, "folders", lambda group=None, computer=None: {"whisper": []}), \
                mock.patch.object(parts, "hearing", lambda log: None), mock.patch.object(parts, "speaking", lambda log: None), \
                mock.patch.object(parts, "gather", gather), mock.patch.object(setup, "fetch", lambda *a: fetched.append(a)), \
                mock.patch.object(runtime, "offer", lambda: None if ms else microsoft), \
                mock.patch.object(runtime, "install", lambda fetch, log: ms.append(1)):
            live = talk_live.Live(voice=voice.Voice())
            live.emit = lambda name, **data: said.append((name, data))

            def press():
                live.install_voice()
                for _ in range(200):
                    if not live._fetching:
                        return
                    time.sleep(.02)
            self.assertEqual((live._needs()["what"], live._needs()["bytes"]), ("hearing and a voice", 260_000_000))
            press()
            self.assertEqual((here, ms, len(fetched)), ([1], [], 1), "the voice, and nothing of Microsoft's yet")
            self.assertIn(("fetching", {"what": "a.zip, 6 MB"}), said)
            self.assertEqual(live._needs()["what"], "Microsoft's part")
            press()
            self.assertEqual(ms, [1])
            self.assertIsNone(live._needs())


if __name__ == "__main__":
    if not talk_live:
        print("test_talk_live: only the card is tried; the talk is %s" % WHY)
    print("test_talk_live: the engine's images are %s" % ("in %s" % ENGINE.name if IMAGES else "not here: no game's own file is made"))
    unittest.main()
