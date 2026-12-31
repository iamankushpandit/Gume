# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The talking page's server: whom it answers, and a whole talk over it.

    python tools/game_maker/test_talk_server.py

No browser, no model and no engine: the storyboard's talks with their pauses
taken out. walk_page.js is the same talk pressed in a browser.
"""

import http.client
import json
import os
import re
import sys
import tempfile
import threading
import time
import unittest
from unittest import mock
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import replay       # noqa: E402
import talk_server  # noqa: E402


class Base(unittest.TestCase):
    adult = True

    def setUp(self):
        self.server = talk_server.Server(replay.Replay(quick=True), 0)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        if self.adult:
            self.server.adult.says(True, True)

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()

    def ask(self, method, path, body=None, kind="application/json", **headers):
        """(status, answer, headers) of one request. A header may be changed or added."""
        c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        data = body if isinstance(body, bytes) else None if body is None else json.dumps(body).encode()
        c.putrequest(method, path, skip_host=True)
        sent = {"Host": "127.0.0.1:%d" % self.port}
        if data is not None:
            sent.update({"Content-Type": kind, "Content-Length": str(len(data))})
        sent.update({k.replace("_", "-"): v for k, v in headers.items()})
        for k, v in sent.items():
            c.putheader(k, v)
        c.endheaders(data)
        r = c.getresponse()
        got = r.status, r.read(), r.headers
        c.close()
        return got

    def post(self, path, **body):
        code, said, _ = self.ask("POST", path, body)
        self.assertIn(code, (200, 204), said)
        return json.loads(said) if said else {}


class WhoIsAnswered(Base):
    def test_listens_on_this_computer_only(self):
        self.assertEqual(self.server.server_address[0], "127.0.0.1")

    def test_its_own_page(self):
        code, page, headers = self.ask("GET", "/")
        self.assertEqual(code, 200)
        self.assertIn(b"Braino", page)
        self.assertIn("default-src 'self'", headers["Content-Security-Policy"])
        self.assertIsNone(headers["Access-Control-Allow-Origin"])

    def test_the_mark_is_the_projects_own(self):
        """The header shows Braino! as it is drawn, with its exclamation mark."""
        page = self.ask("GET", "/")[1].decode()
        self.assertRegex(page, r'<h1[^>]*><img class="mark" src="/mark.svg" alt="Braino!"> Game Maker</h1>')
        self.assertIn("<title>Braino! Game Maker</title>", page)
        drawn = re.findall(r' d="([^"]+)"', (HERE.parent / "braino-badge.svg").read_text(encoding="utf-8"))
        self.assertTrue(drawn)
        for path in ("/mark.svg", "/icon.svg"):
            code, art, headers = self.ask("GET", path)
            self.assertEqual((code, headers["Content-Type"]), (200, "image/svg+xml"))
            self.assertEqual(re.findall(r' d="([^"]+)"', art.decode()), drawn, path)

    def test_another_name_for_this_computer_is_refused(self):
        for host in ("braino.example", "braino.example:%d" % self.port, "127.0.0.1", "127.0.0.1:1", ""):
            for method, path, body in (("GET", "/", None), ("GET", "/api/cards", None), ("POST", "/api/talk/make", {})):
                self.assertEqual(self.ask(method, path, body, Host=host)[0], 403, (host, path))

    def test_another_site_is_refused(self):
        other = "http://127.0.0.1:%d" % (self.port + 1)
        for headers in ({"Origin": "https://site.example"}, {"Origin": "null"}, {"Origin": other},
                        {"Sec_Fetch_Site": "cross-site"}, {"Sec_Fetch_Site": "same-site"}):
            self.assertEqual(self.ask("POST", "/api/talk/text", {"text": "a dragon"}, **headers)[0], 403, headers)
            self.assertEqual(self.ask("GET", "/api/talk/events", **headers)[0], 403, headers)
        self.assertEqual(self.server.talk.state, "welcome")

    def test_a_link_from_another_site_may_open_the_page_and_nothing_else(self):
        way = {"Sec_Fetch_Site": "cross-site", "Sec_Fetch_Mode": "navigate"}
        self.assertEqual(self.ask("GET", "/", **way)[0], 200)
        self.assertEqual(self.ask("GET", "/api/cards", **way)[0], 403)

    def test_only_json_and_only_a_little(self):
        self.assertEqual(self.ask("POST", "/api/talk/text", {"text": "a"}, kind="text/plain")[0], 415)
        self.assertEqual(self.ask("POST", "/api/talk/text", b"[1]")[0], 400)
        self.assertEqual(self.ask("POST", "/api/talk/text", b"{oh")[0], 400)
        self.assertEqual(self.ask("POST", "/api/talk/text", b"x" * (talk_server.MOST_JSON + 1))[0], 413)
        self.assertEqual(self.ask("POST", "/api/talk/hear", b"\0" * (talk_server.MOST_SOUND + 2), kind="audio/pcm")[0], 413)
        self.assertEqual(self.ask("POST", "/api/talk/hear", b"\0\0", kind="audio/wav")[0], 415)

    def test_the_console_is_there_only_where_it_was_built(self):
        """Its two files and no other, to a page that may run it on threads of its own."""
        self.assertEqual(json.loads(self.ask("GET", "/console")[1]), {"here": False})
        self.assertEqual(self.ask("GET", "/console/braino-web.js")[0], 404)
        with tempfile.TemporaryDirectory() as at:
            for name in ("braino-web.js", "braino-web.wasm", "other.js"):
                (Path(at) / name).write_bytes(name.encode())
            half = talk_server.Server(replay.Replay(quick=True), 0, console=at)
            self.server.console = half.console
            half.server_close()
            self.assertEqual(json.loads(self.ask("GET", "/console")[1]), {"here": True})
            for name in ("braino-web.js", "braino-web.wasm"):
                code, body, _ = self.ask("GET", "/console/" + name)
                self.assertEqual((code, body), (200, name.encode()))
            self.assertEqual(self.ask("GET", "/console/other.js")[0], 404)
            (Path(at) / "braino-web.wasm").unlink()
            half = talk_server.Server(replay.Replay(quick=True), 0, console=at)
            self.assertIsNone(half.console)
            half.server_close()
        _, _, told = self.ask("GET", "/")
        told = {k.lower(): v for k, v in dict(told).items()}
        self.assertEqual((told["cross-origin-opener-policy"], told["cross-origin-embedder-policy"]), ("same-origin", "require-corp"))
        self.assertIn("frame-ancestors 'self'", told["content-security-policy"])

    def test_no_file_but_the_pages(self):
        for path in ("/../talk_server.py", "/%2e%2e/talk_server.py", "/..%5cmaker.py", "/web", "/replay",
                     "/api/game/dragon/1/../../x", "/api/game/dragonstars/1/game.txt", "/C:/Windows/win.ini"):
            self.assertEqual(self.ask("GET", path)[0], 404, path)


class AnAdultFirst(Base):
    """Nothing of the talk is answered before an adult's word, or after it ends."""

    adult = False
    ASKED = (("GET", "/api/talk/events", None), ("GET", "/api/say/1.wav", None), ("GET", "/api/cards", None),
             ("GET", "/api/game/dragonstars/1/description.json", None), ("GET", "/api/anything", None),
             ("POST", "/api/talk/start", {}), ("POST", "/api/talk/text", {"text": "a dragon"}),
             ("POST", "/api/talk/pick", {"question": "start", "pick": "catch"}), ("POST", "/api/talk/press", {"what": "card"}),
             ("POST", "/api/talk/edit", {"edits": [{"set": "/title", "to": "x"}]}), ("POST", "/api/talk/read", {"paths": ["/title"]}),
             ("POST", "/api/talk/undo", {}), ("POST", "/api/talk/make", {}), ("POST", "/api/card", {"at": "E:"}))

    def nothing_answers(self):
        for method, path, body in self.ASKED:
            code, said, _ = self.ask(method, path, body)
            self.assertEqual((code, json.loads(said).get("adult")), (403, True), path)
        self.assertEqual(self.ask("POST", "/api/talk/hear", b"\0\0", kind="audio/pcm")[0], 403)
        self.assertEqual(self.server.talk.state, "welcome")

    def here(self):
        return json.loads(self.ask("GET", "/api/adult")[1])["here"]

    def test_nothing_before_the_word_and_everything_after(self):
        self.nothing_answers()
        for less in ({}, {"adult": True}, {"staying": True}, {"adult": True, "staying": False}, {"adult": "yes", "staying": 1}):
            self.assertFalse(self.post("/api/adult", **less)["here"], less)
        self.post("/api/adult/touch")               # touching it is not the word
        self.nothing_answers()
        self.assertTrue(self.post("/api/adult", adult=True, staying=True)["here"])
        self.assertEqual(self.ask("GET", "/api/cards")[0], 200)
        self.post("/api/adult", adult=False)        # "I am leaving"
        self.nothing_answers()

    def test_another_site_cannot_say_it(self):
        self.assertEqual(self.ask("POST", "/api/adult", {"adult": True, "staying": True}, Origin="https://site.example")[0], 403)
        self.assertFalse(self.here())

    def test_it_ends_when_nobody_touches_it(self):
        self.server.adult.rest = 2         # touched for longer than that, with room for a slow computer
        self.post("/api/adult", adult=True, staying=True)
        line = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        line.request("GET", "/api/talk/events")
        for _ in range(4):
            time.sleep(.6)
            self.post("/api/adult/touch")
            self.assertTrue(self.here())
        self.assertIn(b"event: rest", line.getresponse().read())        # the open page is told, and let go
        line.close()
        self.nothing_answers()

    def test_it_ends_when_the_page_was_closed(self):
        self.post("/api/adult", adult=True, staying=True)
        self.server.adult.CLOSED = .1
        time.sleep(.2)
        self.assertFalse(self.here())


class ATalk(Base):
    """Everything over HTTP, and the events as a page reads them."""

    def setUp(self):
        super().setUp()
        self.line = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        self.line.request("GET", "/api/talk/events")
        self.events = self.line.getresponse()
        self.seen = []
        self.until("now")

    def tearDown(self):
        self.line.close()
        super().tearDown()

    def until(self, name, /, **has):
        """Reads events up to one called `name` with these in it."""
        while True:
            line = self.events.readline().decode()
            self.assertTrue(line, "the events ended before %s %s" % (name, has))
            if not line.startswith("event: "):
                continue
            data = json.loads(self.events.readline().decode()[6:])
            self.seen.append((line[7:].strip(), data))
            if line[7:].strip() == name and all(data.get(k) == v for k, v in has.items()):
                return data

    def game(self):
        now = self.server.talk.now()
        code, said, _ = self.ask("GET", "/api/game/%s/%d/description.json" % (now["id"], now["version"]))
        self.assertEqual(code, 200)
        return json.loads(said)

    def walk(self, first, *picks):
        self.post("/api/talk/text", text=first)
        for pick in picks:
            q = self.until("question", id=pick[0])
            for p in q["picks"]:
                if (p.get("show") or {}).get("play"):
                    path = "/api/game/%s/pick-%s/description.json" % (self.server.talk.now()["id"], p["id"])
                    self.assertEqual(self.ask("GET", path)[0], 200, path)
            self.post("/api/talk/pick", question=pick[0], pick=pick[1])
        self.until("state", name="storyboard")

    def test_the_dragon_from_the_first_word_to_the_card(self):
        self.walk("A dragon who catches stars!", ("steer", "finger"), ("danger", "rain"), ("win", "twenty"))
        g = self.game()
        self.assertEqual((g["move"]["steer"], g["numbers"]["lives"], g["numbers"]["goal"]), ("follow finger", 3, 20))
        self.assertEqual([p["kind"] for p in g["pages"]], ["start", "play", "end", "lost"])
        self.post("/api/talk/make")
        self.until("state", name="playing")
        self.post("/api/talk/text", text="Put it on the card!")      # said is not pressed
        self.until("say")
        self.assertEqual(self.server.talk.state, "playing")
        self.post("/api/talk/press", what="card")
        self.until("state", name="card")
        card = json.loads(self.ask("GET", "/api/cards")[1])["cards"][0]
        self.assertTrue(self.post("/api/card", at=card["at"])["refused"], "written with a word nobody has read")
        self.post("/api/talk/read", paths=["/title", "/no/such/place"])
        self.assertEqual(self.until("unread")["paths"], [])
        self.assertEqual(self.game(), dict(g, written_by={"/title": "model, read by an adult"}))
        self.assertEqual(self.post("/api/card", at=card["at"])["at"], "apps/" + g["id"])
        self.assertTrue(self.post("/api/card", at="Z:")["refused"])

    def test_no_word_comes_before_its_answer(self):
        self.post("/api/talk/text", text="A dragon who catches stars!")
        self.until("question", id="steer")
        self.assertNotIn("rain", json.dumps([self.game()[k] for k in ("subtitle", "blurb", "pages", "move")]).lower())
        self.post("/api/talk/pick", question="steer", pick="side")
        self.until("question", id="danger")
        self.post("/api/talk/pick", question="danger", pick="rain")
        self.until("question", id="win")
        self.assertIn("rain", self.game()["subtitle"])

    def test_every_answer_leads_to_a_whole_game(self):
        for name, talk in self.server.talk.data["talks"].items():
            for n in range(0 if "missing" in talk else 3):
                self.post("/api/talk/start")
                self.until("now")
                self.walk({"dragon": "a dragon", "french": "french letters"}.get(name),
                          *((q["id"], q["picks"][n]["id"]) for q in talk["questions"]))
                replay.check(self.game())

    def test_a_change_makes_one_version_and_undo_takes_it_back(self):
        self.walk("french", ("letters", "both"), ("words", "picture"), ("round", "five"))
        before = self.game()
        n = self.post("/api/talk/edit", edits=[{"set": "/trace/items/10/word", "to": "koala"}])["version"]
        self.assertIn("koala", self.until("version", n=n)["label"])
        after = self.game()
        self.assertEqual(after["trace"]["items"][10]["word"], "koala")
        after["trace"]["items"][10]["word"] = before["trace"]["items"][10]["word"]
        self.assertEqual(after, before, "something else changed")
        self.post("/api/talk/undo")
        self.assertEqual(self.game(), before)
        no = self.post("/api/talk/edit", edits=[{"set": "/trace/items/900/word", "to": "x"}])
        self.assertTrue(no["refused"] and no["why"])
        self.assertEqual(self.game(), before)

    def test_what_should_not_be_kept_is_not(self):
        self.walk("a dragon", ("steer", "side"), ("danger", "none"), ("win", "never"))
        self.post("/api/talk/text", text="My name is Mia Mole and I live in Leeds.")
        self.until("heard")
        self.until("say")
        self.post("/api/talk/text", text="I am scared, he hit me.")
        self.until("state", name="care")
        everything = json.dumps(self.seen) + json.dumps(self.server.talk.now())
        for word in ("Mia", "Leeds", "hit me"):
            self.assertNotIn(word, everything)
        self.post("/api/talk/text", text="make it")          # game making waits for the button
        self.assertEqual(self.server.talk.state, "care")
        self.post("/api/talk/press", what="go on")
        self.assertEqual(self.until("now")["state"], "storyboard")


class TheModel(unittest.TestCase):
    """--model: what the page asks of the model goes to model.py's own server."""

    def test_it_is_asked_there_and_no_model_is_none(self):
        import argparse
        import http.server
        import model
        from unittest import mock
        asked_of, keys = [], []

        class Stub(http.server.BaseHTTPRequestHandler):
            def log_message(self, *a):
                pass

            def do_GET(self):
                self.send_response(200)
                self.end_headers()

            def do_POST(self):
                keys.append(self.headers["Authorization"])
                asked_of.append(json.loads(self.rfile.read(int(self.headers["Content-Length"]))))
                self.send_response(200)
                self.end_headers()
                said = json.dumps({"choices": [{"delta": {"content": json.dumps({"title": "Puddle Hop"})}}]})
                self.wfile.write(("data: %s\n\ndata: [DONE]\n\n" % said).encode())

        stub = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Stub)
        threading.Thread(target=stub.serve_forever, daemon=True).start()
        with tempfile.TemporaryDirectory() as home, mock.patch.object(model, "_door", (stub.server_address[1], "a key")), \
                mock.patch.dict(os.environ, {"BRAINO_VOICE": "stand-in"}):
            os.environ.pop("BRAINO_MODEL_URL", None)
            for key, title in ((None, None), ("default", "Puddle Hop")):
                live = talk_server.live(argparse.Namespace(stand_in=False, model=key, engine=home, games=home, card=home))
                try:
                    brain = live.talk.brain
                    self.assertEqual(brain.title("a frog", threading.Event()) if brain else None, title)
                finally:
                    live.close()
        stub.shutdown()
        self.assertEqual((len(asked_of), keys), (1, ["Bearer a key"]))

    def test_every_launcher_opens_this_page(self):
        """The older page (maker.py) asks for no adult: nothing starts it."""
        here = Path(talk_server.__file__).parent
        for name in ("start-windows.cmd", "start.sh", "installer/fydeos/open.sh", "npm/bin/braino-game-maker.js"):
            text = (here / name).read_text(encoding="utf-8")
            self.assertIn("talk_server.py", text, name)
            self.assertNotIn("maker.py", text.replace("talk_server.py", ""), name)
        import maker
        with mock.patch.object(maker.local, "INSTALLED", True), mock.patch.object(maker, "Server", side_effect=AssertionError("it opened")), \
                mock.patch.object(maker.local, "console_never_pauses", lambda: None), mock.patch.object(maker.signal, "signal"):
            self.assertEqual(maker.main(), 1)

    def test_the_installers_check_of_the_page(self):
        """installer/ask_page.py passes this page, says no to one that is open
        to anybody, and a second start finds the first."""
        sys.path.insert(0, str(Path(talk_server.__file__).parent / "installer"))
        import ask_page
        server = talk_server.Server(replay.Replay(quick=True), 0)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        url = "http://127.0.0.1:%d/" % server.server_address[1]
        try:
            self.assertIsNone(ask_page.tried(url))
            self.assertTrue(talk_server._open_already(url))
            argv = ["talk_server.py", "--no-browser", "--port", str(server.server_address[1])]
            with mock.patch.object(sys, "argv", argv), mock.patch.object(talk_server, "live", side_effect=AssertionError("started twice")), \
                    mock.patch.object(talk_server.signal, "signal"), mock.patch.object(talk_server.local, "console_never_pauses", lambda: None):
                self.assertEqual(talk_server.main(), 0)
            with mock.patch.object(talk_server.Adult, "here", lambda self: True):
                self.assertIn("adult", ask_page.tried(url))
        finally:
            server.shutdown()
            server.server_close()
        self.assertFalse(talk_server._open_already(url))

    def test_the_models_server_has_a_new_port_and_key_at_each_start(self):
        """No website open in the same browser can guess them, and the key is
        on no command line."""
        import model
        seen = []

        class Program:
            returncode = 1

            def __init__(self, argv, env=None, **_k):
                seen.append((argv, env["LLAMA_API_KEY"]))

            def poll(self):
                return 1
        with tempfile.TemporaryDirectory() as home, mock.patch.dict(os.environ), mock.patch.object(model.subprocess, "Popen", Program), \
                mock.patch.object(model.local, "ends_with_this_process", lambda p: None), mock.patch.object(model, "_server", None), \
                mock.patch.object(model, "server_exe", lambda: Path(home) / "llama-server"), mock.patch.object(model, "model_path", lambda k: Path(home)), \
                mock.patch.object(model, "_door", None):
            os.environ.pop("BRAINO_MODEL_URL", None)
            for _ in range(3):
                self.assertFalse(model.start("small", lambda line: None))
        self.assertEqual(len({key for _argv, key in seen}), 3)
        self.assertGreater(len({argv[argv.index("--port") + 1] for argv, _key in seen}), 1)
        for argv, key in seen:
            self.assertGreaterEqual(len(key), 32)
            self.assertNotIn(key, " ".join(argv))


if __name__ == "__main__":
    unittest.main()
