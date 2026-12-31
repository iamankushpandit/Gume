# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The game maker's page: a small server on this computer only.

    python tools/game_maker/maker.py            # opens http://127.0.0.1:8765/

It listens on 127.0.0.1 and nowhere else, refuses a request whose Host is not
this machine (so a web page elsewhere cannot reach it through a renamed
address), and takes changes only as JSON posts, which a page on another site
cannot send without asking first. It does one job at a time; the page shows
every line of that job as it happens.
"""

import functools
import io
import json
import os
import re
import signal
import sys
import threading
import time
import traceback
import urllib.request
import webbrowser
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import agent     # noqa: E402
import card      # noqa: E402
import checks    # noqa: E402
import fonts     # noqa: E402
import host      # noqa: E402
import idea      # noqa: E402
import local     # noqa: E402
import model     # noqa: E402
import needs as needs_mod  # noqa: E402
import player    # noqa: E402
import removable  # noqa: E402
import scaffold  # noqa: E402
import setup     # noqa: E402
import share     # noqa: E402
import submit    # noqa: E402
import versions  # noqa: E402

PORT = int(os.environ.get("BRAINO_MAKER_PORT", "8765"))
ALLOWED_HOSTS = {"127.0.0.1:%d" % PORT, "localhost:%d" % PORT}


class Job:
    """The one thing the maker is doing, and every line it has said."""

    def __init__(self):
        self.lock = threading.Lock()
        self.lines = []
        self.name = None
        self.result = None
        self.progress = None     # the first start's download, for the page's bar
        self.about = {}          # what it is for: the game, the words, how long it usually takes
        self.started = 0.0
        self.stopping = False
        self.decided = False     # what it made is kept: too late to stop
        self.thread = None

    def log(self, line):
        with self.lock:
            self.lines.append(str(line))
        print(line, flush=True)
        self.stop_here()

    def stop_here(self):
        """Ends the work, if the person pressed Stop and this is its thread."""
        if self.stopping and threading.current_thread() is self.thread:
            raise local.Cancelled

    def tell(self, stage, done=0.0):
        """How far a game that is being made is, for the page."""
        self.progress = {"stage": stage, "done": round(done, 3)}
        self.stop_here()

    def stop(self):
        with self.lock:
            if not self.name or self.decided:
                return False
            self.stopping = True
        model.stop()             # while the model reads, nothing else would hear of it
        return True

    def decide(self):
        """The last moment to stop: from here on what was made is the game, and
        nobody is told that it is as it was."""
        with self.lock:
            if self.stopping:
                raise local.Cancelled
            self.decided = True

    def while_idle(self, fn):
        """fn(), with no work begun until it is over; None where there is some
        already. For what is done at once. fn must not log."""
        with self.lock:
            return None if self.name else (fn(),)

    def now(self):
        if not self.name:
            return None
        return dict(self.about, name=self.name, seconds=round(time.time() - self.started),
                    progress=self.progress, stopping=self.stopping)

    def start(self, name, fn, **about):
        with self.lock:
            if self.name:
                return False
            self.name = name
            self.result = None
            self.progress = None
            self.about = about
            self.started = time.time()
            self.stopping = self.decided = False
        self.log("== %s ==" % name)

        def run():
            started = time.time()
            try:
                self.result = fn(self.log)
            except local.Cancelled:
                self.result = {"ok": False, "stopped": True}
            except Exception as e:  # noqa: BLE001 -- shown on the page
                self.log("Something went wrong: %s" % e)
                self.log(traceback.format_exc())
                self.result = {"ok": False, "why": str(e)}
            if self.stopping:    # what a stopped model answers is not the game's fault
                self.result = {"ok": False, "stopped": True}
            self.result = dict(self.about, **(self.result or {}))
            self.stopping = False
            self.log("== done in %.0f s ==" % (time.time() - started))
            self.name = None
        self.thread = threading.Thread(target=run, daemon=True)
        self.thread.start()
        return True


JOB = Job()
STATE = local.WORK / "page.json"


def saved():
    try:
        data = json.loads(STATE.read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}


def save(**kw):
    data = saved()
    data.update(kw)
    local.write_text(STATE, json.dumps(data, indent=1))


_room = {}


def room(game_id):
    """How much of what a console gives a game this one takes, in percent:
    the fullest of its file, its memory and its depth."""
    try:
        path = versions.kept(game_id) / "game.wasm"
        key = (str(path), path.stat().st_mtime_ns)
        if _room.get(game_id, (0, 0))[0] != key:
            info, lim = card.inspect(path), card.limits()
            parts = (info["bytes"] / lim["file_bytes"], (info["heap_base"] or 0) / lim["memory_bytes"],
                     (info["depth"] or 0) / card.wasm_depth.GAME_DEPTH)
            _room[game_id] = (key, round(100 * max(parts)))
        return _room[game_id][1]
    except (OSError, card.CardError):
        return None


def game_state(gid, spec):
    def first():                    # a game made before versions were kept
        if not versions.listed(gid) and (card.folder(gid) / "game.wasm").exists():
            versions.add(spec, spec.get("idea") or spec["blurb"])
    JOB.while_idle(first)
    return {"id": gid, "title": spec["title"], "subtitle": spec["subtitle"], "blurb": spec["blurb"],
            "idea": spec.get("idea", ""), "mat": spec.get("mat", "blue"),
            "needs": spec.get("needs", []), "better_with": spec.get("better_with", []),
            "card": card.folder(gid).as_posix(), "source": "wasm/%s/%s.c" % (gid, gid),
            "versions": versions.listed(gid), "now": versions.now(gid),
            "kept": player.load_checks(gid), "room": room(gid)}


@functools.lru_cache(maxsize=1)
def fixed():
    """What the tree says and no work here changes, read once: it is parsed
    from the boards' and the consoles' own files, which takes a second."""
    return {
        "examples": [{k: e[k] for k in ("id", "mat", "title", "subtitle", "idea")}
                     for e in scaffold.examples()],
        "consoles": player.shapes({}),
        "needs": needs_mod.all_needs(),
        "limits": dict(card.limits(), blurb_shown=scaffold.BLURB_SHOWN),
        "can_build_pc": host.can_build(),
        "shapes": [{k: s[k] for k in ("key", "size", "name", "devices")}
                   for s in host.play_shapes()],
        "checks": checks.listed(),
        "installed": local.INSTALLED,
    }


def state():
    mach = local.machine()
    key = model.choose(mach["ram_gb"])
    return dict(fixed(), **{
        "machine": mach,
        "model": {"name": model.MODELS[key]["title"], "licence": model.MODELS[key]["licence"],
                  "installed": bool(os.environ.get("BRAINO_MODEL_URL"))
                  or (model.model_path(key).exists() and model.server_exe() is not None)},
        "games": [game_state(gid, s) for gid, s in scaffold.made_games()],
        "player": player.node() is not None,
        "fonts": fonts.folder() is not None,
        "usual": agent.usual_seconds(),
        "compiler": card.find_clang() is not None,
        "pc_build": host.program() is not None,
        "busy": JOB.name,
        "job": JOB.now(),
        "lines": len(JOB.lines),
        "result": JOB.result,
        "saved": saved(),
        "setup": setup.status(key),
    })


# --- the jobs ----------------------------------------------------------------

def _pc_build(log):
    """The PC build with card games, made the first time it is wanted. A game
    can be made without it; it is then opened in the maker's own player alone."""
    if host.program():
        return True
    if not host.can_build():
        log("This computer cannot make the PC build that runs games from a card, so the game "
            "is opened in the game maker's own player alone. (See the README: What is not done.)")
        return False
    ok, _out = host.build(log)
    return ok and host.program() is not None


def job_setup():
    """The first start: every download setup.py would make, started from the
    page by the person, after the page has shown what and how much."""
    def run(log):
        def report(p):
            JOB.progress = dict(JOB.progress or {}, **p)
            JOB.stop_here()
        return setup.run(model.choose(local.machine()["ram_gb"]), log, report)
    return run


def job_new(spec):
    def run(log):
        problems = scaffold.validate(spec)
        if problems:
            return {"ok": False, "why": " ".join(problems)}
        if not card.find_clang():
            return {"ok": False, "why": "No compiler that can make a card game was found. "
                                        "Run setup again."}
        done, _files = scaffold.create(dict(spec, mat=_mat()), log)
        gid = done["id"]
        log("Building the starting game into a card folder...")
        why = _first_version(done, "The game it starts from", log)
        if why:
            return {"ok": False, "why": why}
        JOB.about["id"] = gid           # the page goes to it now: it can be played
        _pc_build(log)
        return _write(gid, None, spec["idea"], log, "made")
    return run


MATS = ("blue", "indigo", "red", "green")


def _mat():
    """The next game's colour on the page."""
    return MATS[len(scaffold.made_games()) % len(MATS)]


def _first_version(spec, said, log, built=False):
    """Build a game that has just been put here, unless it came built, and
    keep it as version 1. Why it could not be, or None; a game that could not
    be, or was stopped on the way, is not left behind."""
    problems = ["It was not finished."]
    try:
        problems = [] if built else card.build(spec, scaffold.source_path(spec["id"]), log)[0]
        if problems:
            return " ".join(agent.plain(problems))
        player.test(spec, log, only=1, pictures=agent.pictures(spec["id"]))
        versions.add(spec, said, _picture(spec["id"]))
    finally:
        if not versions.listed(spec["id"]):
            scaffold.remove(spec["id"], lambda _l: None)
    save(last_game=spec["id"])
    return None


def _picture(game_id):
    """The smallest console's picture of the last try."""
    return agent.pictures(game_id) / (player.shapes({})[0]["key"] + ".png")


def _write(game_id, request, said, log, step):
    """Have the model write the game or change it, and keep what comes of it."""
    if not model.start(model.choose(local.machine()["ram_gb"]), log):
        JOB.stop_here()
        return {"ok": False, "why": "What writes the game did not start. Start the game maker again."}
    with versions.trying(game_id) as attempt:
        res = agent.make(game_id, log, request=request, tell=JOB.tell)
        if res["ok"]:
            spec = scaffold.load_spec(game_id)
            res["kept"] = [c for c in player.test(spec, log)["checks"] if not c["ok"]]
            JOB.decide()
            res["version"] = versions.add(spec, said, _picture(game_id))
            attempt.keep()
    return dict(res, step=step)


def job_example(example_id):
    def run(log):
        spec, _files = scaffold.from_example(example_id, log)
        spec["mat"] = next(e["mat"] for e in scaffold.examples() if e["id"] == example_id)
        scaffold.save_spec(spec)
        why = _first_version(spec, "As it came", log)
        return {"ok": not why, "why": why, "id": spec["id"], "step": "example"}
    return run


def job_open(data):
    def run(log):
        try:
            spec = share.open_file(data, log)
        except (share.ShareError, scaffold.ScaffoldError) as e:
            return {"ok": False, "why": str(e), "step": "opened"}
        spec["mat"] = _mat()
        scaffold.save_spec(spec)
        why = _first_version(spec, "As it was given to you", log, built=True)
        return {"ok": not why, "why": why, "id": spec["id"], "step": "opened"}
    return run


def job_change(game_id, request):
    def run(log):
        return _write(game_id, request, request, log, "changed")
    return run


def job_preview(game_id):
    """The game on every shape of console (host.test), as it was kept: nothing
    is built for it, so a game somebody gave is not either."""
    def run(log):
        spec = scaffold.load_spec(game_id)
        versions.kept(game_id)
        versions.settle(game_id)
        own = player.test(spec, log, pictures=agent.pictures(game_id))
        _pc_build(log)
        res = host.test(spec, log)              # which says so where there is no PC build
        # No PC build is not a fault where the maker's own player has tried it.
        res["faults"] = [f for f in res["faults"] if f != host.NO_PROGRAM or own["fault"]]
        res.update(ok=not res["problems"] and not res["faults"] and not own["problems"],
                   id=game_id, step="preview", own=own, version=versions.now(game_id))
        save(**{"preview_" + game_id: res})
        return res
    return run


def job_checks(game_id):
    def run(log):
        _pc_build(log)
        with versions.trying(game_id):          # it builds the game again, to see that it can be
            results = checks.run_all(log, scaffold.load_spec(game_id))
        save(**{"checks_" + game_id: results, "checked_" + game_id: checks.print_of(game_id)})
        return {"ok": not checks.failed(results), "checks": results, "id": game_id,
                "step": "checks"}
    return run


def job_submit(game_id, accepted):
    def run(log):
        versions.settle(game_id)
        # Results of the game as it was before a change say nothing of it now.
        same = saved().get("checked_" + game_id) == checks.print_of(game_id)
        ran = saved().get("checks_" + game_id) if same else None
        if accepted and ran is None:
            with versions.trying(game_id):
                ran = checks.run_all(log, scaffold.load_spec(game_id))
        res = submit.prepare(game_id, log, accepted, ran_checks=ran)
        return dict(res, id=game_id, step="submit")
    return run


def job_remove(game_id):
    def run(log):
        scaffold.remove(game_id, log)
        # Nor may a new game of the same name start with what this one's tries said.
        kept = {k: v for k, v in saved().items()
                if k not in [n + game_id for n in ("preview_", "checks_", "checked_")]}
        local.write_text(STATE, json.dumps(kept, indent=1))
        return {"ok": True, "id": game_id, "step": "removed"}
    return run


# --- what the page may read ----------------------------------------------------

WEB = {"/": ("web/index.html", "text/html; charset=utf-8"),
       "/maker.css": ("web/maker.css", "text/css; charset=utf-8"),
       "/maker.js": ("web/maker.js", "text/javascript; charset=utf-8"),
       "/console.js": ("web/console.js", "text/javascript; charset=utf-8"),
       "/memory.js": ("web/memory.js", "text/javascript; charset=utf-8"),
       "/player-worker.js": ("web/player-worker.js", "text/javascript; charset=utf-8")}
KINDS = {".wasm": "application/wasm", ".png": "image/png", ".bmp": "image/bmp"}


def game_file(path):
    """The file behind /game/<id>/<version or "now" or "try">/<name>, or None.
    Every part is looked up, never joined as it came."""
    m = re.fullmatch(r"/game/([a-z0-9]{1,32})/(now|try|\d{1,6})/([A-Za-z0-9._-]{1,80})", path)
    if not m or m.group(1) not in {g for g, _s in scaffold.made_games()}:
        return None
    gid, which, name = m.groups()
    if which == "try":
        folder, names = agent.pictures(gid), {s["key"] + ".png" for s in player.shapes({})}
    elif which == "now":
        folder, names = versions.folder(gid) / str(versions.now(gid)), {"game.wasm"}
    else:
        folder, names = versions.folder(gid) / which, set(versions.KEPT)
    return folder / name if name in names and (folder / name).is_file() else None


def mark():
    """Braino's mark without its slogan and in its yellow, as the website has
    it, made from the drawing every other one is made from."""
    text = (HERE.parent / "braino-badge.svg").read_text(encoding="utf-8")
    return re.sub(r"<svg [^>]*>", '<svg xmlns="http://www.w3.org/2000/svg" '
                  'viewBox="14.09 -10.50 357.22 313.50">', text, count=1).replace("#000000", "#ffd600")


def example_picture(path):
    m = re.fullmatch(r"/example/([a-z0-9]+)\.png", path)
    known = {e["id"] for e in scaffold.examples()}
    return scaffold.EXAMPLES / m.group(1) / "picture.png" if m and m.group(1) in known else None


def card_zip(game_id):
    """apps/<id>/ as a card has it, for a computer that cannot see the card."""
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name, data in sorted(versions.card_files(game_id).items()):
            share.put(z, "apps/%s/%s" % (game_id, name), data)
    return out.getvalue()


# --- the server --------------------------------------------------------------

class Handler(BaseHTTPRequestHandler):
    server_version = "BrainoGameMaker"

    def log_message(self, fmt, *args):
        pass

    def _send(self, code, body, kind="application/json", save_as=None):
        data = body if isinstance(body, bytes) else json.dumps(body).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        # The page asks nothing of any other place, and could not if it tried.
        self.send_header("Content-Security-Policy", "default-src 'self'; script-src 'self' "
                         "'wasm-unsafe-eval'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; "
                         "frame-ancestors 'none'; base-uri 'none'; form-action 'none'")
        self.send_header("Referrer-Policy", "no-referrer")
        if save_as:
            self.send_header("Content-Disposition", 'attachment; filename="%s"' % save_as)
        self.end_headers()
        self.wfile.write(data)

    def _refuse(self, code, body):
        """Say no to what was sent, having read it: on Windows an answer is
        lost with a connection closed on something unread."""
        size = self.headers.get("Content-Length", "")
        left = min(int(size), 4 * share.MOST_FILE) if size.isdecimal() else 0
        while left > 0:
            piece = self.rfile.read(min(left, 64 * 1024))
            if not piece:
                break
            left -= len(piece)
        self._send(code, body)

    def _allowed(self):
        if self.headers.get("Host", "") not in ALLOWED_HOSTS:
            self._refuse(403, {"error": "This page only answers on 127.0.0.1."})
            return False
        return True

    def do_GET(self):
        if not self._allowed():
            return
        url = urlparse(self.path)
        if url.path in WEB:
            rel, kind = WEB[url.path]
            return self._send(200, (HERE / rel).read_bytes(), kind)
        if url.path == "/mark.svg":
            return self._send(200, mark().encode("utf-8"), "image/svg+xml")
        if url.path == "/fonts.json":
            face = fonts.as_file()
            return self._send(200, face.read_bytes() if face else b"null")
        if url.path == "/api/cards":
            return self._send(200, {"cards": removable.listed()})
        found = game_file(url.path) or example_picture(url.path)
        if found and found.is_file():
            return self._send(200, found.read_bytes(), KINDS[found.suffix])
        m = re.fullmatch(r"/save/([a-z0-9]{1,32})(\.braino-game|-card\.zip)", url.path)
        if m and m.group(1) in {g for g, _s in scaffold.made_games()}:
            gid = m.group(1)
            try:
                data = card_zip(gid) if m.group(2) == "-card.zip" else share.pack(gid)
            except (OSError, card.CardError, share.ShareError) as e:
                return self._send(409, {"error": str(e)})
            return self._send(200, data, "application/octet-stream", gid + m.group(2))
        if url.path == "/api/state":
            return self._send(200, state())
        if url.path == "/api/log":
            since = int(parse_qs(url.query).get("since", ["0"])[0])
            with JOB.lock:
                lines = JOB.lines[since:]
            return self._send(200, {"lines": lines, "next": since + len(lines),
                                    "busy": JOB.name, "job": JOB.now(), "result": JOB.result,
                                    "progress": JOB.progress})
        if url.path == "/api/terms":
            return self._send(200, submit.terms())
        if url.path.startswith("/shots/"):
            rel = url.path[len("/shots/"):]
            path = (local.WORK / "preview" / rel).resolve()
            base = (local.WORK / "preview").resolve()
            if base in path.parents and path.suffix == ".bmp" and path.exists():
                return self._send(200, path.read_bytes(), "image/bmp")
            return self._send(404, {"error": "no such picture"})
        return self._send(404, {"error": "not found"})

    def do_POST(self):
        if not self._allowed():
            return
        if urlparse(self.path).path == "/api/open":
            # Not a type another site's page can send without asking first.
            if self.headers.get("Content-Type", "") != "application/octet-stream":
                return self._refuse(415, {"error": "A game file only"})
            size = int(self.headers.get("Content-Length", "0"))
            if not 0 < size <= share.MOST_FILE:
                return self._refuse(413, {"error": "That file is too big to be a game."})
            if not JOB.start("Opening a game", job_open(self.rfile.read(size))):
                return self._send(409, {"error": "Busy with: %s" % JOB.name})
            return self._send(200, {"ok": True})
        if not self.headers.get("Content-Type", "").startswith("application/json"):
            return self._refuse(415, {"error": "JSON only"})
        length = min(int(self.headers.get("Content-Length", "0")), 64 * 1024)
        try:
            body = json.loads(self.rfile.read(length).decode("utf-8") or "{}")
        except ValueError:
            return self._send(400, {"error": "not JSON"})
        path = urlparse(self.path).path
        gid = str(body.get("id", ""))
        known = {g for g, _s in scaffold.made_games()}
        if path == "/api/check-words":
            return self._send(200, {"problems": scaffold.validate(body.get("spec", {}))})
        if path == "/api/who-plays":
            try:
                return self._send(200, needs_mod.who_plays([str(w) for w in body.get("needs", [])]))
            except needs_mod.NeedsError as e:
                return self._send(400, {"error": str(e)})
        if path == "/api/words":
            text = str(body.get("idea", ""))[:4000]
            return self._send(200, dict(idea.WORDS, questions=idea.questions(text)))
        if path == "/api/stop":
            return self._send(200, {"ok": JOB.stop()})
        if path == "/api/example":
            if not JOB.start("Opening an example", job_example(str(body.get("example", "")))):
                return self._send(409, {"error": "Busy with: %s" % JOB.name})
            return self._send(200, {"ok": True})
        if path in ("/api/card", "/api/keep", "/api/go-back"):
            return self._game_now(path, gid, known, body)
        if path == "/api/play":
            if gid not in known:
                return self._send(404, {"error": "no such game"})
            shape = str(body.get("shape", ""))
            if shape not in {s["key"] for s in host.play_shapes()}:
                return self._send(400, {"error": "no such shape of console"})
            try:
                files = versions.card_files(gid)
            except (OSError, card.CardError) as e:
                return self._send(409, {"error": str(e)})
            why = host.play(gid, shape, JOB.log, files)
            return self._send(409, {"error": why}) if why else self._send(200, {"ok": True})
        if path == "/api/setup":
            if not JOB.start("Getting this computer ready", job_setup()):
                return self._send(409, {"error": "Busy with: %s" % JOB.name})
            return self._send(200, {"ok": True})
        jobs = {
            "/api/new": lambda: ("Making a new game", job_new(body.get("spec", {}))),
            "/api/change": lambda: ("Changing " + gid, job_change(gid, str(body.get("request", ""))[:4000])),
            "/api/preview": lambda: ("Previewing " + gid, job_preview(gid)),
            "/api/checks": lambda: ("Checking " + gid, job_checks(gid)),
            "/api/submit": lambda: ("Getting " + gid + " ready to send",
                                    job_submit(gid, bool(body.get("accepted")))),
            "/api/remove": lambda: ("Removing " + gid, job_remove(gid)),
        }
        if path not in jobs:
            return self._send(404, {"error": "not found"})
        if path != "/api/new" and gid not in known:
            return self._send(404, {"error": "no such game"})
        name, fn = jobs[path]()
        about = {"usual": agent.usual_seconds()} if path in ("/api/new", "/api/change") else {}
        if gid:
            about["id"] = gid
        if path in ("/api/new", "/api/change"):
            about["request"] = str(body.get("request") or body.get("spec", {}).get("idea", ""))[:4000]
        if not JOB.start(name, fn, **about):
            return self._send(409, {"error": "Busy with: %s" % JOB.name})
        return self._send(200, {"ok": True})

    def _game_now(self, path, gid, known, body):
        """What is done at once, and only while the game is not being changed."""
        if gid not in known:
            return self._send(404, {"error": "no such game"})
        def keep():
            """One check more or one less, never the whole list: another tab
            may have kept one since this one was drawn."""
            if "add" in body:
                return player.add_check(gid, body["add"])
            return player.drop_check(gid, body.get("drop"))
        try:
            if path == "/api/card":         # the kept version, whatever is being made meanwhile
                return self._send(200, {"ok": True, "at": removable.write(
                    gid, str(body.get("at", "")), versions.card_files(gid))})
            if path == "/api/go-back":
                n = int(body.get("n", 0))
                done = JOB.while_idle(lambda: versions.go_back(gid, n))
            else:
                done = JOB.while_idle(keep)
            if done is None:
                return self._send(409, {"error": "Busy with: %s" % JOB.name})
            return self._send(200, {"ok": True, "kept": player.load_checks(gid)})
        except (removable.CardProblem, card.CardError, OSError, ValueError, TypeError) as e:
            return self._send(400, {"error": str(e)})


def _stopped(signum, frame):
    """A stop asked for from outside -- the FydeOS launcher's Stop entry, its
    uninstaller, the container shutting down -- ends the maker the way Ctrl+C
    does, so the model server it started stops with it."""
    raise KeyboardInterrupt


class Server(ThreadingHTTPServer):
    # Windows lets a second program take a port that is in use, and then the
    # page talks to whichever of the two answers.
    allow_reuse_address = not local.IS_WINDOWS
    daemon_threads = True


def _running(url):
    """Is it a game maker that has the port?"""
    try:
        with urllib.request.urlopen(url, timeout=10) as r:
            return b"Braino! game maker" in r.read(4096)
    except OSError:
        return False


def main():
    local.console_never_pauses()
    if local.INSTALLED:
        # This page asks for no adult, and nobody reads what its model wrote
        # before it is on a card. It is for a checkout; an installed copy has
        # the talking page alone.
        print("An installed game maker opens the talking page: talk_server.py. "
              "This page is in a checkout of the repository only.", flush=True)
        return 1
    if not local.IS_WINDOWS:
        signal.signal(signal.SIGTERM, _stopped)
    url = "http://127.0.0.1:%d/" % PORT
    try:
        server = Server(("127.0.0.1", PORT), Handler)
    except OSError as e:
        if _running(url):
            print("The game maker is open already: %s" % url, flush=True)
            if "--no-browser" not in sys.argv:
                webbrowser.open(url)
            return 0
        print("The game maker could not start: port %d is in use by another program (%s). "
              "Set BRAINO_MAKER_PORT to another number." % (PORT, e), flush=True)
        return 1
    versions.mend_after_a_stop()
    print("Braino game maker: %s  (Ctrl+C to stop)" % url, flush=True)
    if "--no-browser" not in sys.argv:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    model.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
