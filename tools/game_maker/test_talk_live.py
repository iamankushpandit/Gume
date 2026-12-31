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

import hashlib
import json
import os
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path
from unittest import mock

HERE = Path(__file__).resolve().parent
WORK = HERE.parent.parent / ".game-maker"
if not (HERE / "talk").is_dir():
    sys.path.append(str(WORK / "parts"))
sys.path.insert(0, str(HERE))

import removable                                # noqa: E402
import sdcards                                  # noqa: E402
import talk_server                              # noqa: E402
from talk_api import Refused                    # noqa: E402
from test_talk_server import Base as Served     # noqa: E402

try:
    import kept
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

    def put(self, name, data=b"another game", file="game.wasm"):
        folder = Path(self.at, "apps", name)
        folder.mkdir(parents=True, exist_ok=True)
        (folder / file).write_bytes(data)

    @staticmethod
    def numbered(wanted, there):
        return next(n for n in (wanted + str(i) for i in range(2, 99)) if n not in there)

    def place(self, ours):
        return sdcards.place(self.at, "maze", ours, self.numbered)

    def test_another_game_is_never_taken_for_this_one(self):
        self.assertEqual(self.place({}), ("maze", False))
        self.put("maze")
        self.put("MAZE2", b"best", "game.txt")
        self.assertEqual(self.place({}), ("maze3", False))
        self.assertEqual(self.place({"maze": ["0" * 64]}), ("maze3", False), "a file this maker never wrote")
        mine = {"maze": [hashlib.sha256(b"another game").hexdigest()]}
        self.assertEqual(self.place(mine), ("maze", True))
        self.put("maze3")
        self.assertEqual(self.place({"maze3": mine["maze"]}), ("maze3", True), "its place is where it was put")

    def test_a_half_written_folder_is_nobodys(self):
        self.put("maze", file="game.wasm.new")
        Path(self.at, "apps", "maze", "saves").mkdir()
        self.assertEqual(self.place({}), ("maze", False))
        self.put("maze/saves", b"best", "p1.bin")
        self.assertEqual(self.place({}), ("maze2", False), "scores are somebody's")

    def test_a_full_card_is_said_and_left_clean(self):
        self.put("maze", b"kept")
        with mock.patch("shutil.disk_usage", return_value=mock.Mock(free=1000)), self.assertRaisesRegex(sdcards.CardError, "full"):
            sdcards.write(self.at, ASKED, SHIPPED, self.at)
        with mock.patch("os.fsync", side_effect=OSError(28, "No space left on device")), self.assertRaises(sdcards.CardError):
            sdcards.write(self.at, ASKED, SHIPPED, self.at)
        self.assertEqual([str(f.name) for f in Path(self.at).rglob("*") if f.is_file()], ["game.wasm"])

    def test_nowhere_but_a_card_that_is_there(self):
        for at in ("C:\\", "/", self.at + "/elsewhere", ""):
            with self.assertRaises(sdcards.CardError):
                sdcards.write(at, ASKED, SHIPPED, self.at)

    def test_what_is_no_game_is_not_written(self):
        with self.assertRaises(Exception):
            sdcards.write(self.at, ASKED, b"\0asm\1\0\0\0", self.at)
        self.assertEqual(list(Path(self.at).iterdir()), [])


class WhereCardsAre(unittest.TestCase):
    """Linux, a Chromebook and FydeOS, on made-up folders."""

    def setUp(self):
        dir_ = tempfile.TemporaryDirectory()
        self.addCleanup(dir_.cleanup)
        self.at = Path(dir_.name)
        (self.at / "mounts").write_text("")
        shared = mock.patch.object(removable, "SHARED", self.at / "chromeos" / "removable")
        shared.start()
        self.addCleanup(shared.stop)

    def found(self):
        return [(p.as_posix(), name, kind) for p, name, kind in removable._linux_drives(self.at / "mounts", self.at / "block")]

    def test_a_card_shared_with_linux(self):
        """It is a folder there and no mount of its own, so nothing in the list
        of mounts names it."""
        self.assertFalse(removable.must_be_shared())
        card = removable.SHARED / "MY CARD"
        removable.SHARED.mkdir(parents=True)
        self.assertTrue(removable.must_be_shared())
        self.assertEqual(self.found(), [])
        card.mkdir()
        self.assertEqual(self.found(), [(card.as_posix(), "MY CARD", None)])
        with mock.patch.object(removable, "_mounted", lambda: removable._linux_drives(self.at / "mounts", self.at / "block")):
            self.assertEqual([c["at"] for c in sdcards.found()], [str(card)])
            sdcards.write(str(card), ASKED, SHIPPED)
        self.assertTrue((card / "apps" / "tapped" / "game.wasm").is_file())

    def test_only_what_can_be_taken_out(self):
        for disk, flag in (("sda", "0"), ("sdb", "1")):
            (self.at / "block" / disk).mkdir(parents=True)
            (self.at / "block" / disk / "removable").write_text(flag)
        (self.at / "mounts").write_text("/dev/sda2 /media/me/Work ext4 rw 0 0\n/dev/sdb1 /media/me/MY\\040CARD vfat rw 0 0\n"
                                        "/dev/mmcblk0p1 /run/media/me/SD vfat rw 0 0\n/dev/mmcblk1p2 / ext4 rw 0 0\n")
        self.assertEqual(self.found(), [("/media/me/MY CARD", "MY CARD", "FAT32"), ("/run/media/me/SD", "SD", "FAT32")])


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
        # Asked for before it is ready, as a quick page does: waited for.
        late = self.talk.picks.pop("3")
        threading.Timer(.3, self.talk.picks.__setitem__, ("3", late)).start()
        self.assertEqual(self.ask("GET", "/api/game/any/pick-3/description.json")[0], 200)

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

    def test_more_than_the_page_can_send_is_refused_at_once(self):
        """Refused and not cut, or its end would go unheard: the harm list takes half a minute on 62,000 letters."""
        said = "my dad he she they keep " * 100
        began = time.monotonic()
        self.assertEqual(self.ask("POST", "/api/talk/text", {"text": said[:2001]})[0], 413)
        self.assertLess(time.monotonic() - began, 1)
        self.say("a dragon who catches stars " * 72 + "and my uncle hits me")        # as long as the box lets it be
        self.assertEqual(self.talk.now()["state"], "care")
        page = (Path(talk_server.__file__).parent / "web/talk.html").read_text(encoding="utf-8")
        self.assertIn('id="typed" type="text" maxlength="%d"' % talk_server.MOST_SAID, page)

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

    def again(self, idea, *picks):
        self.post("/api/talk/start")
        self.say(idea)
        for _ in range(8):
            now = self.talk.now()
            if now["state"] != "asking":
                break
            self.post("/api/talk/pick", question=now["question"]["id"], pick="1")
            self.talk.talk.settle()
        now = self.talk.now()
        self.talk.read(now["unread"])
        return self.talk.now()

    def test_no_two_games_have_one_name(self):
        ids = [self.again("a maze")["id"] for _ in range(3)]
        self.assertEqual(ids, [ids[0], ids[0] + "2", ids[0] + "3"])
        self.assertEqual({g["id"] for g in [self.talk.now()["description"]]}, {ids[2]})
        self.post("/api/talk/edit", edits=[{"set": "/subtitle", "to": "Find the way."}])
        self.assertEqual(self.talk.now()["id"], ids[2], "a change gave it another name")

    def test_no_name_of_a_game_of_the_consoles(self):
        self.again("a maze")
        for title in ("Chess", "Memory", "Settings", "Con"):
            self.say("call it %s" % title)
            now = self.talk.now()
            self.assertEqual((now["description"]["title"], now["id"]), (title, title.lower() + "2"))
        used = {"abc"}
        with mock.patch.object(kept, "course_key", lambda name: 1 if name in ("abc", "xyz") else hash(name)):
            self.assertEqual(kept.free("xyz", used), "xyz2", "a console takes the two for one")
        with mock.patch("scaffold.taken_ids", side_effect=AssertionError("the firmware is read again for every file")):
            kept.free("dragon", set())
        self.assertEqual(kept.free("a" * 15, {"a" * 15}), "a" * 14 + "2")

    @unittest.skipUnless(IMAGES, "no game's own file is made")
    def test_the_card_keeps_every_game(self):
        at = str(self.card)
        def file(name):
            return (self.card / "apps" / name / "game.txt").read_text()
        first = self.again("a maze")
        self.assertEqual(self.post("/api/card", at=at), {"at": "apps/" + first["id"]})
        (self.card / "apps" / first["id"] / "saves" / "p1.bin").write_bytes(b"best")
        was = file(first["id"])
        # Another maze has a place of its own, and so has one of another computer's.
        second = self.again("a maze")
        self.assertEqual(self.post("/api/card", at=at), {"at": "apps/" + second["id"]})
        self.assertNotEqual(first["id"], second["id"])
        self.assertEqual(file(first["id"]), was)
        # The first, made again: asked for, and its scores stay.
        folder = next(g["at"] for g in self.talk.games() if kept.on_cards(Path(self.talk.home, g["at"]))["id"] == first["id"])
        self.assertEqual(self.ask("POST", "/api/talk/start", json.dumps({"game": folder}).encode())[0], 204)
        self.post("/api/talk/edit", edits=[{"set": "/title", "to": "My Cellar"}])
        self.assertEqual(self.post("/api/card", at=at), {"there": "apps/" + first["id"]})
        self.assertEqual(self.post("/api/card", at=at, replace="yes"), {"there": "apps/" + first["id"]}, "a word is no yes")
        self.assertEqual(file(first["id"]), was, "written before anybody said so")
        self.assertEqual(self.post("/api/card", at=at, replace=True), {"at": "apps/" + first["id"]})
        self.assertIn("title = My Cellar", file(first["id"]))
        self.assertEqual((self.card / "apps" / first["id"] / "saves" / "p1.bin").read_bytes(), b"best")
        self.assertEqual(len(list((self.card / "apps").iterdir())), 2)
        # A card with a game of that name that this computer knows nothing of.
        other = self.card / "apps" / first["id"] / "game.wasm"
        other.write_bytes(b"somebody else's")
        self.assertEqual(self.post("/api/card", at=at, replace=True), {"at": "apps/" + first["id"] + "3"})
        self.assertEqual(other.read_bytes(), b"somebody else's")

    def test_an_earlier_game_is_found_again(self):
        self.assertEqual(self.talk.games(), [])
        first = self.again("a maze")
        self.post("/api/talk/edit", edits=[{"set": "/title", "to": "My Cellar"}])
        n = len(self.talk.now()["versions"])
        self.post("/api/talk/undo")
        self.post("/api/talk/redo")
        self.again(self.IDEA)
        games = json.loads(self.ask("GET", "/api/games")[1])["games"]
        self.assertEqual(sorted(g["part"] for g in games), ["board", "move"])
        cellar = next(g for g in games if g["part"] == "board")
        self.assertEqual(cellar["title"], "My Cellar")
        self.assertEqual(self.ask("POST", "/api/talk/start", json.dumps({"game": cellar["at"]}).encode())[0], 204)
        now = self.talk.now()
        self.assertEqual((now["state"], now["description"]["title"], len(now["versions"])), ("storyboard", "My Cellar", n), "undo and redo made versions of their own")
        self.assertEqual(now["id"][:5], first["id"][:5])
        self.post("/api/talk/undo")
        self.assertEqual(self.talk.now()["description"]["title"], first["description"]["title"])
        self.post("/api/talk/edit", edits=[{"set": "/title", "to": "My Attic"}])
        self.assertEqual(len(self.talk.games()), 2, "a change to it made another game")
        self.assertIn("My Attic", [g["title"] for g in self.talk.games()])

    def test_what_cannot_be_opened_changes_nothing(self):
        was = self.again("a maze")
        at = self.talk.games()[0]["at"]
        for name in ("..", "20000101-000000", at + "/0001"):
            self.assertTrue(self.post("/api/talk/start", game=name)["refused"])
        for file in Path(self.talk.home, at).glob("*/description.json"):
            file.write_text("{")
        self.assertTrue(self.post("/api/talk/start", game=at)["refused"])
        self.assertEqual(self.talk.games(), [])
        self.assertEqual(self.talk.now()["description"], was["description"])

    def test_one_tick_reads_one_line(self):
        """The page names the line; its words are what is read, all of them."""
        self.say("a quiz about volcanoes")
        q = self.talk.now()["question"]
        if q and q["id"] == "together":
            self.post("/api/talk/pick", question="together", pick="model")
            self.talk.talk.settle()
        waits = [p for p in self.talk.now()["unread"] if p.startswith("/choose/items/")]
        self.assertGreater(len(waits), 3)
        line = "/".join(waits[0].split("/")[:4])
        inside = [p for p in waits if p.startswith(line + "/")]
        self.assertGreater(len(inside), 1)
        self.post("/api/talk/read", paths=[line])
        self.assertEqual([p for p in self.talk.now()["unread"] if p.startswith("/choose/items/")], [p for p in waits if p not in inside])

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

        def left():
            folder = next(p for p in self.talk.home.iterdir() if p.is_dir())
            return talk_live.history.History(folder).now()[1]

        def alike(a, b):            # its name on this computer may be another
            return {k: v for k, v in a.items() if k != "id"} == {k: v for k, v in b.items() if k != "id"}
        self.assertTrue(alike(left(), self.talk.now()["description"]))
        waiting = self.talk.now()["unread"]
        self.talk.read(waiting[:4])
        self.talk.read(self.talk.now()["unread"])
        self.assertTrue(waiting and not self.talk.now()["unread"])
        self.assertTrue(alike(left(), self.talk.now()["description"]))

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
                mock.patch.object(parts, "gather", gather), mock.patch.object(setup, "fetch", lambda *a, told: fetched.append(a)), \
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
            # A site that turns it away: why is the last thing said, or the
            # page would clear it again at once.
            here.clear()
            said.clear()
            with mock.patch.object(setup, "fetch", side_effect=setup.Stopped("example.org turned this away.")):
                press()
            self.assertEqual([name for name, _ in said[-2:]], ["needs", "fetching"])
            self.assertEqual(said[-1][1], {"what": "example.org turned this away.", "failed": True})


if __name__ == "__main__":
    if not talk_live:
        print("test_talk_live: only the card is tried; the talk is %s" % WHY)
    print("test_talk_live: the engine's images are %s" % ("in %s" % ENGINE.name if IMAGES else "not here: no game's own file is made"))
    unittest.main()
