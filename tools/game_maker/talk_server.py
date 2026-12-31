# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The talking page's server, on this computer only.

    python tools/game_maker/talk_server.py --stand-in   # the real talk, with a stand-in for the AI
    python tools/game_maker/talk_server.py --replay     # the storyboard's talks, replayed

It listens on 127.0.0.1 and nowhere else. A request must name this computer as
its host, and one that a page of another site sent is refused, whatever it
asks. Nothing of the talk, the model, the sound or the game is answered until an
adult has said to be one, to be there and to stay (Adult, below). The page
learns everything of a turn from one stream of events; what the person does
comes in as small posts that only say what was done. The talk itself is an
object with the calls of talk_api.Talk.
"""

import argparse
import json
import os
import queue
import re
import signal
import sys
import threading
import time
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlparse

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import local  # noqa: E402
import removable  # noqa: E402
from talk_api import Refused  # noqa: E402

WEB = HERE / "web"
KINDS = {".js": "text/javascript; charset=utf-8", ".html": "text/html; charset=utf-8",
         ".css": "text/css; charset=utf-8", ".json": "application/json", ".svg": "image/svg+xml",
         ".wasm": "application/wasm", ".txt": "text/plain; charset=utf-8", ".wav": "audio/wav"}
SERVED = {".js", ".html", ".css", ".json", ".svg"}
MOST_JSON = 64 * 1024
MOST_SOUND = 20 * 16000 * 2 + 4096      # twenty seconds at 16 kHz, 16 bits
MOST_PIECE = 64 * 1024                  # two seconds, sent every half second while the button is held
MOST_EDITS = 80
MOST_SAID = 2000                        # letters, as the page's box; the harm list is slow on more
GAME_FILE = re.compile(r"/api/game/([a-z][a-z0-9]{1,14})/([0-9]{1,5}|pick-[a-z0-9-]{1,24})(?:\.[0-9]{1,9})?/"
                       r"(description\.json|game\.txt|game\.wasm|page-[0-9]{1,2}\.wasm)")
RULES = ("default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; img-src 'self' data: blob:; "
         "media-src 'self' blob:; style-src 'self' 'unsafe-inline'; frame-ancestors 'self'; "
         "base-uri 'none'; form-action 'none'; object-src 'none'")


class Adult:
    """The word of an adult who is there: of age, and staying the whole time.

    It is a yes in this program's memory and nothing else: no name, no date, no
    number, and it proves no age. It ends when nobody has touched or said
    anything for `rest` seconds, when no page has been open for a minute, when
    the adult says to be leaving, and with the program."""

    CLOSED = 60

    def __init__(self, rest=20 * 60):
        self.rest, self.lock, self.pages = rest, threading.Lock(), 0
        self.touched = self.left = None

    def here(self):
        with self.lock:
            now = time.monotonic()
            if self.touched is not None and (now - self.touched > self.rest or
                                             not self.pages and now - self.left > self.CLOSED):
                self.touched = None
            return self.touched is not None

    def says(self, adult, staying):
        with self.lock:
            self.touched = self.left = time.monotonic() if adult is True and staying is True else None

    def touch(self):
        if self.here():
            with self.lock:
                self.touched = time.monotonic()

    def page(self, by):
        with self.lock:
            self.pages, self.left = self.pages + by, time.monotonic()


class Stream:
    """The events, to every page that is open. A page that joins is given
    `now` first and then everything after it, with nothing in between lost."""

    def __init__(self, talk):
        self.talk, self.lock, self.pages = talk, threading.Lock(), []
        talk.emit = self.emit

    def emit(self, name, /, **data):
        with self.lock:
            for page in self.pages:
                page.put((name, data))

    def join(self):
        """Joined first and told `now` after: what happens between the two is
        in both, and the page takes the later one."""
        page = queue.Queue()
        with self.lock:
            self.pages.append(page)
        now = self.talk.now()
        return page, now

    def leave(self, page):
        with self.lock:
            self.pages.remove(page)


class Handler(BaseHTTPRequestHandler):
    server_version = "BrainoGameMaker"
    sys_version = ""

    def log_message(self, fmt, *args):
        pass                                # what a person does here is written nowhere

    def _headers(self, code, kind, size=None):
        self.send_response(code)
        self.send_header("Content-Type", kind)
        if size is not None:
            self.send_header("Content-Length", str(size))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        # The console in the page runs on threads of its own, which a browser
        # gives only to a page that shares nothing with any other.
        self.send_header("Cross-Origin-Opener-Policy", "same-origin")
        self.send_header("Cross-Origin-Embedder-Policy", "require-corp")
        self.send_header("Permissions-Policy", "microphone=(self), camera=(), geolocation=()")
        # The page asks nothing of any other place, and could not if it tried.
        self.send_header("Content-Security-Policy", RULES)
        self.end_headers()

    def _send(self, code, body=b"", kind="application/json"):
        data = body if isinstance(body, bytes) else json.dumps(body, ensure_ascii=False).encode("utf-8")
        self._headers(code, kind, len(data))
        self.wfile.write(data)

    def _body(self, most):
        """What was sent, or None if it is too long. It is read either way: on
        Windows an answer is lost with a connection closed on something unread."""
        size = self.headers.get("Content-Length", "")
        size = int(size) if size.isdecimal() else 0
        if size <= most:
            body = bytearray(size)          # sound is overwritten once it was heard
            return body if self.rfile.readinto(body) == size else bytearray()
        left = min(size, 16 * MOST_SOUND)
        while left > 0:
            piece = self.rfile.read(min(left, 65536))
            if not piece:
                break
            left -= len(piece)
        return None

    def _ours(self):
        """Is this from this computer's own page? Refuses it if not."""
        port = self.server.server_address[1]
        hosts = {"%s:%d" % (h, port) for h in ("127.0.0.1", "localhost")}
        origin = self.headers.get("Origin")
        site = self.headers.get("Sec-Fetch-Site", "none")
        opened = self.command == "GET" and self.headers.get("Sec-Fetch-Mode") == "navigate" \
            and self.path.split("?")[0] in ("/", "/talk.html")
        if (self.headers.get("Host", "") in hosts
                and (origin is None or origin in {"http://" + h for h in hosts})
                and (site in ("same-origin", "none") or opened)):
            return True
        self._body(0)
        self._send(403, {"error": "This page only answers this computer."})
        return False

    def _adult(self):
        """Is the adult here? Refuses what was asked if not."""
        if self.server.adult.here():
            return True
        self._body(0)
        self._send(403, {"error": "An adult has to be here first.", "adult": True})
        return False

    def do_GET(self):
        if not self._ours():
            return None
        talk, path = self.server.talk, unquote(urlparse(self.path).path)
        if path == "/api/adult":
            return self._send(200, {"here": self.server.adult.here(), "game": talk.begun()})
        if path.startswith("/api/") and not self._adult():
            return None
        if path == "/api/talk/events":
            return self._events()
        if path == "/api/cards":
            return self._send(200, {"cards": talk.cards(), "share": removable.must_be_shared()})
        if path == "/api/games":
            return self._send(200, {"games": talk.games()})
        said = re.fullmatch(r"/api/say/([0-9]{1,6})\.wav", path)
        if said:
            wav = talk.wav(int(said.group(1)))
            return self._sound(wav) if wav else self._send(204)
        if path == "/pictures.json":
            found = talk.pictures()
            return self._send(200, found or (WEB / "replay" / "pictures.json").read_bytes())
        file = GAME_FILE.fullmatch(path)
        if file:
            data = talk.game_file(*file.groups())
            if data is None:
                return self._send(404, {"error": "no such file"})
            return self._send(200, data, KINDS[Path(path).suffix])
        console = re.fullmatch(r"/console/(braino-web\.(?:js|wasm))", path)
        if console and self.server.console:
            at = self.server.console / console.group(1)
            return self._send(200, at.read_bytes(), KINDS[at.suffix])
        if path == "/console":
            return self._send(200, {"here": bool(self.server.console)})
        at = (WEB / (path.lstrip("/") or "talk.html")).resolve()
        if WEB in at.parents and at.suffix in SERVED and at.is_file():
            return self._send(200, at.read_bytes(), KINDS[at.suffix])
        return self._send(404, {"error": "not found"})

    def _sound(self, pieces):
        """A line's sound as it is made: its length is not known yet."""
        self._headers(200, KINDS[".wav"])
        try:
            for piece in pieces:
                self.wfile.write(piece)
        except OSError:
            pass                            # it was hushed, or the page was closed
        self.close_connection = True

    def _events(self):
        self._headers(200, "text/event-stream")
        page, now = self.server.stream.join()
        name, data, adult = "now", now, self.server.adult
        adult.page(1)
        try:
            while True:
                if not adult.here():
                    self.server.talk.adult(False)
                    self.wfile.write(b"event: rest\ndata: {}\n\n")
                    return
                piece = ": here\n\n" if name is None else \
                    "event: %s\ndata: %s\n\n" % (name, json.dumps(data, ensure_ascii=False))
                self.wfile.write(piece.encode("utf-8"))
                self.wfile.flush()
                try:
                    name, data = page.get(timeout=min(10, adult.rest / 2))
                except queue.Empty:
                    name = None
        except OSError:
            pass                            # the page was closed
        finally:
            adult.page(-1)
            self.server.stream.leave(page)

    def do_POST(self):
        if not self._ours():
            return None
        talk, path = self.server.talk, urlparse(self.path).path
        kind = self.headers.get("Content-Type", "").split(";")[0].strip()
        if not path.startswith("/api/adult"):
            if not self._adult():
                return None
            self.server.adult.touch()
        if path == "/api/talk/hear":
            sound = self._body(MOST_SOUND)
            if kind != "audio/pcm" or not sound:
                return self._send(413 if sound is None else 415, {"error": "a short piece of sound only"})
            talk.hear(sound)
            return self._send(204)
        if path == "/api/talk/hear/piece":
            sound = self._body(MOST_PIECE)
            if kind != "audio/pcm" or not sound:
                return self._send(413 if sound is None else 415, {"error": "a short piece of sound only"})
            return self._send(200, {"more": talk.hear_piece(sound) is not False})
        body = self._body(MOST_JSON)
        if body is None:
            return self._send(413, {"error": "too long"})
        if kind != "application/json":
            return self._send(415, {"error": "JSON only"})
        try:
            asked = json.loads(body.decode("utf-8") or "{}")
        except ValueError:
            asked = None
        if not isinstance(asked, dict):
            return self._send(400, {"error": "not JSON"})
        try:
            return self._act(talk, path, asked)
        except Refused as no:
            return self._send(200, {"refused": True, "field": no.field, "why": no.why, "fix": no.fix})

    def _act(self, talk, path, asked):
        def word(key, most):
            return str(asked.get(key) or "")[:most]
        if path == "/api/adult":
            adult = self.server.adult
            adult.says(asked.get("adult"), asked.get("staying"))
            here = adult.here()
            talk.adult(here)
            if not here:
                self.server.stream.emit("rest")
            return self._send(200, {"here": here})
        if path == "/api/adult/touch":
            self.server.adult.touch()
        elif path == "/api/talk/hear/done":
            talk.hear_done()
        elif path == "/api/talk/hear/drop":
            talk.hear_drop()
        elif path == "/api/voice/install":
            talk.install_voice()
        elif path == "/api/talk/start":
            talk.start(word("game", 24) or None)
        elif path == "/api/talk/text":
            said = str(asked.get("text") or "")
            if len(said) > MOST_SAID:       # not cut: what is said at its end would go unheard
                return self._send(413, {"error": "too long"})
            talk.text(said)                 # the talk looks for care in all of it before it cuts
        elif path == "/api/talk/pick":
            talk.pick(word("question", 24), word("pick", 24))
        elif path == "/api/talk/press":
            talk.press(word("what", 24))
        elif path == "/api/talk/read":
            paths = asked.get("paths")
            if not isinstance(paths, list) or not 0 < len(paths) <= MOST_EDITS or \
                    not all(isinstance(p, str) for p in paths):
                return self._send(400, {"error": "no paths"})
            talk.read(paths)
        elif path == "/api/talk/edit":
            edits = asked.get("edits")
            if not isinstance(edits, list) or not 0 < len(edits) <= MOST_EDITS or \
                    not all(isinstance(e, dict) for e in edits):
                return self._send(400, {"error": "no edits"})
            return self._send(200, {"version": talk.edit(edits)})
        elif path in ("/api/talk/undo", "/api/talk/redo", "/api/talk/make"):
            return self._send(200, {"version": getattr(talk, path.rsplit("/", 1)[1])()})
        elif path == "/api/card":
            return self._send(200, talk.write_card(word("at", 200), asked.get("replace") is True))
        else:
            return self._send(404, {"error": "not found"})
        return self._send(204)


class Server(ThreadingHTTPServer):
    # Windows lets a second program take a port that is in use, and then the
    # page talks to whichever of the two answers.
    allow_reuse_address = os.name != "nt"
    daemon_threads = True
    request_queue_size = 64                 # the page asks for all of its files at once

    def __init__(self, talk, port, rest=20 * 60, console=None):
        # The PC build for a browser (host/web/), where somebody has built it.
        at = Path(console) if console else None
        self.console = at if at and (at / "braino-web.js").is_file() and (at / "braino-web.wasm").is_file() else None
        super().__init__(("127.0.0.1", port), Handler)
        self.adult = Adult(rest)
        self.talk, self.stream = talk, Stream(talk)
        talk.adult_gone = self.adult_gone

    def handle_error(self, request, client_address):
        """A page that was closed in the middle of an answer is no fault."""
        if not isinstance(sys.exc_info()[1], ConnectionError):
            super().handle_error(request, client_address)

    def adult_gone(self):
        """Somebody told the talk that no adult is there."""
        self.adult.says(False, False)
        self.stream.emit("rest")


def live(asked):
    """The real talk, the game's file and the voice this computer has."""
    # Until the talk, the description and the voice are in this folder too,
    # copies of them in .game-maker/parts are taken.
    if not (HERE / "talk").is_dir():
        sys.path.append(str(HERE.parent.parent / ".game-maker" / "parts"))
    import talk_live
    import voice
    from talk.stand_in import StandIn
    ears = voice.Voice(lambda line: print(line, flush=True))
    ears.start()
    # No AI was found good enough to lead the talk, so the talk needs none: it
    # goes by the words it knows, and by what is pressed. One that is asked for
    # writes titles and content behind the talk, from whenever it answers.
    brain = StandIn() if asked.stand_in else None
    if asked.model:
        import model
        from talk.brain import Brain
        port, key = model.door()
        starting = threading.Thread(target=model.start, args=(asked.model, lambda line: print(line, flush=True)), daemon=True)
        starting.start()
        brain = Brain(port, coming=starting.is_alive, key=key)
    return talk_live.Live(brain, ears, asked.engine, asked.games, asked.card)


def _stopped(signum, frame):
    """A stop asked for from outside (the FydeOS launcher's Stop entry, its
    uninstaller, npx) ends it the way Ctrl+C does, so that the programs it
    started for the voice and the model end with it."""
    raise KeyboardInterrupt


def _open_already(url):
    """Is it this game maker that has the port?"""
    try:
        with urllib.request.urlopen(url, timeout=10) as r:
            return b"<title>Braino! Game Maker</title>" in r.read(4096)
    except (OSError, ValueError):
        return False


def main():
    local.console_never_pauses()
    if not local.IS_WINDOWS:
        signal.signal(signal.SIGTERM, _stopped)
    ask = argparse.ArgumentParser(description="Braino Game Maker, on this computer only")
    ask.add_argument("--port", type=int, default=int(os.environ.get("BRAINO_MAKER_PORT", "8765")))
    ask.add_argument("--replay", action="store_true", help="the storyboard's talks, with no model and no engine")
    ask.add_argument("--stand-in", action="store_true", help="a stand-in for the AI beside the talk; without it there is none")
    ask.add_argument("--model", choices=("small", "default", "big"), help="the model that writes behind the talk (model.py), once it is downloaded; "
                     "without it there is none, and a computer with 8 GB of memory has no room for one")
    ask.add_argument("--engine", default=str(HERE.parent.parent / ".game-maker" / "engine"), help="the folder of the engine's images")
    ask.add_argument("--console", default=str(HERE.parent.parent / ".game-maker" / "console"), help="the folder of braino-web.js and .wasm (host/web/), to play the game in a whole console")
    ask.add_argument("--games", default=str(HERE.parent.parent / ".game-maker" / "made"), help="where the games made here are kept")
    ask.add_argument("--card", help="a folder that stands for a memory card, for trying it")
    ask.add_argument("--quick", action="store_true", help="a replay without its pauses, for tests")
    ask.add_argument("--no-browser", action="store_true")
    asked = ask.parse_args()
    url = "http://127.0.0.1:%d/" % asked.port
    if _open_already(url):                  # asked before the voice and the model are started
        print("The game maker is open already: %s" % url, flush=True)
        if not asked.no_browser:
            webbrowser.open(url)
        return 0
    if asked.replay:
        import replay
        talk = replay.Replay(quick=asked.quick)
    else:
        talk = live(asked)
    try:
        server = Server(talk, asked.port, console=asked.console)
    except OSError as e:
        getattr(talk, "close", lambda: None)()
        print("The game maker could not start: port %d is in use by another program (%s). "
              "Set BRAINO_MAKER_PORT to another number." % (asked.port, e), flush=True)
        return 1
    print("Braino Game Maker: %s  (Ctrl+C to stop)" % url, flush=True)
    if not asked.no_browser:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        getattr(talk, "close", lambda: None)()
        if asked.model and not asked.replay:
            sys.modules["model"].stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
