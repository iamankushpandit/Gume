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

import json
import os
import signal
import sys
import threading
import time
import traceback
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import agent     # noqa: E402
import card      # noqa: E402
import checks    # noqa: E402
import host      # noqa: E402
import local     # noqa: E402
import model     # noqa: E402
import needs as needs_mod  # noqa: E402
import scaffold  # noqa: E402
import setup     # noqa: E402
import submit    # noqa: E402

PORT = int(os.environ.get("BRAINO_MAKER_PORT", "8765"))
ALLOWED_HOSTS = {"127.0.0.1:%d" % PORT, "localhost:%d" % PORT}


class Job:
    """The one thing the maker is doing, and every line it has said."""

    def __init__(self):
        self.lock = threading.Lock()
        self.lines = []
        self.name = None
        self.result = None
        self.windows = []
        self.progress = None     # the first start's download, for the page's bar

    def log(self, line):
        with self.lock:
            self.lines.append(str(line))
        print(line, flush=True)

    def busy(self):
        return self.name is not None

    def start(self, name, fn):
        with self.lock:
            if self.name:
                return False
            self.name = name
            self.result = None
            self.progress = None
        self.log("== %s ==" % name)

        def run():
            started = time.time()
            try:
                self.result = fn(self.log)
            except Exception as e:  # noqa: BLE001 -- shown on the page
                self.log("Something went wrong: %s" % e)
                self.log(traceback.format_exc())
                self.result = {"ok": False, "why": str(e)}
            self.log("== done in %.0f s ==" % (time.time() - started))
            self.name = None
        threading.Thread(target=run, daemon=True).start()
        return True


JOB = Job()
STATE = local.WORK / "page.json"


def saved():
    try:
        return json.loads(STATE.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def save(**kw):
    data = saved()
    data.update(kw)
    STATE.parent.mkdir(parents=True, exist_ok=True)
    STATE.write_text(json.dumps(data, indent=1), encoding="utf-8")


def state():
    mach = local.machine()
    key = model.choose(mach["ram_gb"])
    return {
        "machine": mach,
        "model": {"name": model.MODELS[key]["title"], "licence": model.MODELS[key]["licence"],
                  "installed": bool(os.environ.get("BRAINO_MODEL_URL"))
                  or (model.model_path(key).exists() and model.server_exe() is not None)},
        "games": [{"id": gid, "title": s["title"], "subtitle": s["subtitle"],
                   "needs": s.get("needs", []), "better_with": s.get("better_with", []),
                   "card": card.folder(gid).as_posix(),
                   "source": "wasm/%s/%s.c" % (gid, gid)} for gid, s in scaffold.made_games()],
        "needs": needs_mod.all_needs(),
        "limits": dict(card.limits(), blurb_shown=scaffold.BLURB_SHOWN),
        "compiler": card.find_clang() is not None,
        "pc_build": host.program() is not None,
        "can_build_pc": host.can_build(),
        "shapes": [{k: s[k] for k in ("key", "size", "name", "devices")}
                   for s in host.play_shapes()],
        "busy": JOB.name,
        "lines": len(JOB.lines),
        "result": JOB.result,
        "saved": saved(),
        "checks": checks.listed(),
        "setup": setup.status(key),
        "installed": local.INSTALLED,
    }


# --- the jobs ----------------------------------------------------------------

def _pc_build(log):
    """The PC build with card games, made the first time it is wanted. A game
    can be made without it; it is then compiled and read, but not opened."""
    if host.program():
        return True
    if not host.can_build():
        log("This computer cannot make the PC build that runs games from a card, so the game "
            "will be compiled and read but not opened. (See the README: What is not done.)")
        return False
    ok, _out = host.build(log)
    return ok and host.program() is not None


def job_setup():
    """The first start: every download setup.py would make, started from the
    page by the person, after the page has shown what and how much."""
    def run(log):
        def report(p):
            JOB.progress = dict(JOB.progress or {}, **p)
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
        done, _files = scaffold.create(spec, log)
        gid = done["id"]
        log("Building the starting game into a card folder...")
        problems, _dest = card.build(done, scaffold.source_path(gid), log)
        if problems:
            return {"ok": False, "why": " ".join(problems)}
        _pc_build(log)
        save(last_game=gid)
        if not model.start(model.choose(local.machine()["ram_gb"]), log):
            return {"ok": False, "id": gid, "step": "made",
                    "why": "The model did not start. Run setup again."}
        return dict(agent.make(gid, log), id=gid, step="made")
    return run


def job_change(game_id, request):
    def run(log):
        if not model.start(model.choose(local.machine()["ram_gb"]), log):
            return {"ok": False, "why": "The model did not start. Run setup again."}
        return dict(agent.make(game_id, log, request=request), id=game_id, step="changed")
    return run


def job_preview(game_id):
    """The game on every shape of console (host.test)."""
    def run(log):
        spec = scaffold.load_spec(game_id)
        problems, _dest = card.build(spec, scaffold.source_path(game_id), log)
        if problems:
            res = {"runs": [], "problems": problems, "faults": []}
        else:
            _pc_build(log)
            res = host.test(spec, log)          # which says so where there is no PC build
        res.update(ok=not res["problems"] and not res["faults"], id=game_id, step="preview")
        save(**{"preview_" + game_id: res})
        return res
    return run


def job_checks(game_id):
    def run(log):
        _pc_build(log)
        results = checks.run_all(log, scaffold.load_spec(game_id))
        save(**{"checks_" + game_id: results, "checked_" + game_id: checks.print_of(game_id)})
        return {"ok": not checks.failed(results), "checks": results, "id": game_id,
                "step": "checks"}
    return run


def job_submit(game_id, accepted):
    def run(log):
        # Results of the game as it was before a change say nothing of it now.
        same = saved().get("checked_" + game_id) == checks.print_of(game_id)
        ran = saved().get("checks_" + game_id) if same else None
        res = submit.prepare(game_id, log, accepted, ran_checks=ran)
        return dict(res, id=game_id, step="submit")
    return run


def job_remove(game_id):
    def run(log):
        scaffold.remove(game_id, log)
        return {"ok": True, "id": game_id, "step": "removed"}
    return run


# --- the server --------------------------------------------------------------

class Handler(BaseHTTPRequestHandler):
    server_version = "BrainoGameMaker"

    def log_message(self, fmt, *args):
        pass

    def _send(self, code, body, kind="application/json"):
        data = body if isinstance(body, bytes) else json.dumps(body).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.end_headers()
        self.wfile.write(data)

    def _allowed(self):
        if self.headers.get("Host", "") not in ALLOWED_HOSTS:
            self._send(403, {"error": "This page only answers on 127.0.0.1."})
            return False
        return True

    def do_GET(self):
        if not self._allowed():
            return
        url = urlparse(self.path)
        if url.path in ("/", "/index.html"):
            return self._send(200, (HERE / "web" / "index.html").read_bytes(),
                              "text/html; charset=utf-8")
        if url.path == "/api/state":
            return self._send(200, state())
        if url.path == "/api/log":
            since = int(parse_qs(url.query).get("since", ["0"])[0])
            with JOB.lock:
                lines = JOB.lines[since:]
            return self._send(200, {"lines": lines, "next": since + len(lines),
                                    "busy": JOB.name, "result": JOB.result,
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
        if not self.headers.get("Content-Type", "").startswith("application/json"):
            return self._send(415, {"error": "JSON only"})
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
        if path == "/api/play":
            if gid not in known:
                return self._send(404, {"error": "no such game"})
            shape = str(body.get("shape", ""))
            if shape not in {s["key"] for s in host.play_shapes()}:
                return self._send(400, {"error": "no such shape of console"})
            why = host.play(gid, shape, JOB.log)
            return self._send(409, {"error": why}) if why else self._send(200, {"ok": True})
        if path == "/api/setup":
            if not JOB.start("Getting this computer ready", job_setup()):
                return self._send(409, {"error": "Busy with: %s" % JOB.name})
            return self._send(200, {"ok": True})
        jobs = {
            "/api/new": lambda: ("Making a new game", job_new(body.get("spec", {}))),
            "/api/change": lambda: ("Changing " + gid, job_change(gid, str(body.get("request", "")))),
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
        if not JOB.start(name, fn):
            return self._send(409, {"error": "Busy with: %s" % JOB.name})
        return self._send(200, {"ok": True})


def _stopped(signum, frame):
    """A stop asked for from outside -- the FydeOS launcher's Stop entry, its
    uninstaller, the container shutting down -- ends the maker the way Ctrl+C
    does, so the model server it started stops with it."""
    raise KeyboardInterrupt


def main():
    local.console_never_pauses()
    if not local.IS_WINDOWS:
        signal.signal(signal.SIGTERM, _stopped)
    server = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    url = "http://127.0.0.1:%d/" % PORT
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
