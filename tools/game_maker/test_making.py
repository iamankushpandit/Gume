# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for what the maker keeps and gives away, and for its page's answers:

    python tools/game_maker/test_making.py

Versions and going back, one file to share, a card written and read back,
Stop, and the little server on 127.0.0.1. A made-up project in a temporary
folder: nothing is compiled, downloaded or opened, and no card is touched.
"""

import contextlib
import io
import json
import os
import shutil
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.request
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import agent      # noqa: E402
import card       # noqa: E402
import idea       # noqa: E402
import local      # noqa: E402
import maker      # noqa: E402
import model      # noqa: E402
import player     # noqa: E402
import removable  # noqa: E402
import scaffold   # noqa: E402
import share      # noqa: E402
import versions   # noqa: E402

SPEC = {"title": "Zz Test", "subtitle": "Tap it.", "blurb": "Tap it.", "idea": "A square to tap.",
        "needs": [], "better_with": []}
CHECK = {"say": "A tap counts", "seed": 3, "after": 4, "sees": ["1"],
         "presses": [{"after": 2, "on": "Go", "x": .5, "y": .5}]}


def quiet(_line):
    pass


def _build(spec, source, log):
    """Stands in for the compiler: the game is its source."""
    folder = card.folder(spec["id"])
    (folder / "saves").mkdir(parents=True, exist_ok=True)
    (folder / "game.wasm").write_bytes(b"\0asm" + source.read_bytes())
    (folder / "game.txt").write_text("name = %s\n" % spec["title"])
    return [], folder


@contextlib.contextmanager
def project():
    kept = [(m, n, getattr(m, n)) for m, n in (
        (scaffold, "ROOT"), (scaffold, "WORK"), (card, "CARD"), (maker, "STATE"), (card, "build"),
        (card, "pack"), (player, "test"), (agent, "check"), (model, "start"), (model, "chat"),
        (model, "stop"), (model, "estimate"))]
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        scaffold.ROOT, scaffold.WORK = root, root / ".game-maker"
        card.CARD, maker.STATE = root / "card", root / "state.json"
        card.build = _build
        card.pack = lambda spec, wasm: shutil.copy2(wasm, card.folder(spec["id"]) / "game.wasm")
        player.test = lambda spec, *_a, **_k: {"runs": [], "problems": [], "fault": None, "checks": [
            {"say": c["say"], "ok": True, "why": None} for c in player.load_checks(spec["id"])]}
        agent.check = lambda *_a: ([], True, None)
        model.start, model.stop = lambda *_a: True, lambda: None
        model.estimate = lambda *_a: None
        try:
            yield root
        finally:
            for module, name, value in kept:
                setattr(module, name, value)


def a_game(**words):
    spec, _files = scaffold.create(dict(SPEC, **words), quiet)
    _build(spec, scaffold.source_path(spec["id"]), quiet)
    return spec


def source(gid):
    return scaffold.source_path(gid).read_text(encoding="utf-8")


def test_a_version_is_kept_and_is_the_game_again():
    with project():
        spec = a_game()
        gid, path = spec["id"], scaffold.source_path(spec["id"])
        first = source(gid)
        assert versions.add(spec, "The game it starts from") == 1
        path.write_text(first + "/* two */\n", encoding="utf-8")
        _build(spec, path, quiet)
        assert versions.add(spec, "Two\nof them") == 2
        player.save_checks(gid, [CHECK])
        versions.go_back(gid, 1)
        assert source(gid) == first and versions.now(gid) == 1
        assert b"two" not in (card.folder(gid) / "game.wasm").read_bytes()
        assert [c["say"] for c in player.load_checks(gid)] == ["A tap counts"]   # it stays
        assert versions.add(spec, "Three") == 3                    # none is ever written over
        got = versions.listed(gid)
        assert [(v["n"], v["said"], v["made_from"]) for v in got] == \
            [(1, "The game it starts from", None), (2, "Two of them", 1), (3, "Three", 1)]


def test_a_game_goes_to_another_maker_in_one_file():
    with project():
        spec = a_game()
        player.save_checks(spec["id"], [CHECK])
        text, data = source(spec["id"]), share.pack(spec["id"])
        names = zipfile.ZipFile(io.BytesIO(data)).namelist()
        assert sorted(names) == ["checks.json", "game.c", "game.json"]
        assert str(Path.home().name).encode() not in data
        scaffold.remove(spec["id"], quiet)
        again = share.open_file(data, quiet)
        assert again["title"] == "Zz Test" and source(again["id"]) == text
        assert player.load_checks(again["id"])[0]["say"] == "A tap counts"
        other = share.open_file(data, quiet)                       # the name is taken by now
        assert other["title"] == "Zz Test 2" and other["id"] != again["id"]


def _file(**members):
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name, text in members.items():
            z.writestr(name.replace("_", "."), text)
    return out.getvalue()


def test_a_file_from_somebody_is_doubted():
    with project() as root:
        about = json.dumps(dict(SPEC, format=1))
        good = source(a_game()["id"])
        before = sorted(p.name for p in (root / "wasm").iterdir())
        for data in (b"", b"not a zip", _file(game_json=about), _file(game_json="[1]", game_c=good),
                     _file(game_json=json.dumps(dict(SPEC, format=2)), game_c=good),
                     _file(game_json=about, game_c=good + '\n#include "/etc/passwd"\n'),
                     _file(game_json=about, game_c=good + '\n__asm__(".incbin \\"x\\"");\n'),
                     _file(game_json=about, game_c="/" * (share.MOST["game.c"] + 1)),
                     _file(game_json=json.dumps(dict(SPEC, format=1, title="../../x")), game_c="no")):
            try:
                share.open_file(data, quiet)
            except share.ShareError as e:
                assert str(e)
            else:
                raise AssertionError("opened: %r" % data[:60])
        assert sorted(p.name for p in (root / "wasm").iterdir()) == before


def test_a_card_is_written_and_nothing_else_on_it_is():
    with project() as root:
        gid = a_game()["id"]
        sd = root / "SD"
        (sd / "apps" / gid / "saves").mkdir(parents=True)
        (sd / "apps" / gid / "saves" / "p1").write_text("a score")
        (sd / "photo.jpg").write_text("mine")
        os.environ["BRAINO_CARD_DIRS"] = str(sd)
        try:
            assert [c["name"] for c in removable.listed()] == ["SD"]
            removable.write(gid, str(sd))
            assert (sd / "apps" / gid / "game.wasm").read_bytes() == \
                (card.folder(gid) / "game.wasm").read_bytes()
            assert (sd / "apps" / gid / "saves" / "p1").read_text() == "a score"
            assert (sd / "photo.jpg").read_text() == "mine"
            assert not list(sd.rglob("*.new")) and removable.listed()[0]["games"] == [gid]
            for wrong in (str(root), str(sd / "apps"), ""):
                try:
                    removable.write(gid, wrong)
                except removable.CardProblem:
                    continue
                raise AssertionError("wrote to %r, which is no card" % wrong)
        finally:
            del os.environ["BRAINO_CARD_DIRS"]


def test_only_what_the_words_hint_at_is_asked():
    assert idea.questions("Count the apples and press the number.") == []
    assert idea.questions("The player traces a letter with a finger.") == ["drawing"]
    assert idea.questions("Tap as fast as you can before they vanish") == ["quick-taps"]
    for text in ("", "x" * 300, "A letter, and the player traces it with a finger; then the next one."):
        w = idea.words(text)
        assert scaffold.validate(dict(SPEC, title="Zz Words", **w)) == [], (text, w)


class Page:
    """The maker's server on a port of its own."""

    def __enter__(self):
        self.server = maker.Server(("127.0.0.1", 0), maker.Handler)
        self.port = self.server.server_address[1]
        self.hosts = maker.ALLOWED_HOSTS
        maker.ALLOWED_HOSTS = {"127.0.0.1:%d" % self.port}
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        return self

    def __exit__(self, *_a):
        self.server.shutdown()
        self.server.server_close()
        maker.ALLOWED_HOSTS = self.hosts

    def ask(self, path, body=None, **headers):
        if isinstance(body, dict):
            body, headers = json.dumps(body).encode(), dict({"Content-Type": "application/json"}, **headers)
        req = urllib.request.Request("http://127.0.0.1:%d%s" % (self.port, path), body, headers)
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return r.status, r.read(), r.headers
        except urllib.error.HTTPError as e:
            return e.code, e.read(), e.headers

    def done(self):
        for _ in range(200):
            if not maker.JOB.name:
                return maker.JOB.result
            time.sleep(.05)
        raise AssertionError("the work never ended")


def test_the_page_answers_itself_and_nobody_else():
    with project() as root, Page() as page:
        gid = a_game()["id"]
        for path in list(maker.WEB) + ["/mark.svg"]:
            code, data, head = page.ask(path)
            assert code == 200 and data, path
            assert "default-src 'self'" in head["Content-Security-Policy"]
            for outside in (b"https://cdn", b"//unpkg", b"googleapis"):
                assert outside not in data, path
        assert page.ask("/", Host="evil.example")[0] == 403
        assert page.ask("/api/stop", {}, Host="evil.example")[0] == 403
        assert page.ask("/api/stop", b"{}", **{"Content-Type": "text/plain"})[0] == 415
        assert page.ask("/api/open", b"PK", **{"Content-Type": "text/plain"})[0] == 415
        # Read before it is refused, or on Windows the answer is lost.
        big = bytes(maker.share.MOST_FILE + 1)
        assert page.ask("/api/open", big, **{"Content-Type": "application/octet-stream"})[0] == 413
        assert page.ask("/api/open", big, **{"Content-Type": "text/plain"})[0] == 415
        assert page.ask("/game/%s/now/game.wasm" % gid)[0] == 200
        (root / "secret.png").write_text("no")
        for wrong in ("/game/%s/now/game.txt" % gid, "/game/%s/../../secret.png" % gid,
                      "/game/%s/try/..%%2f..%%2fsecret.png" % gid, "/game/nogame/now/game.wasm",
                      "/save/nogame.braino-game", "/example/..%2fsecret.png", "/web/maker.js"):
            assert page.ask(wrong)[0] == 404, wrong
        code, data, head = page.ask("/save/%s-card.zip" % gid)
        assert code == 200 and "attachment" in head["Content-Disposition"]
        assert sorted(zipfile.ZipFile(io.BytesIO(data)).namelist()) == \
            ["apps/%s/game.txt" % gid, "apps/%s/game.wasm" % gid]


def test_the_page_keeps_checks_and_goes_back():
    with project(), Page() as page:
        spec = a_game()
        gid = spec["id"]
        versions.add(spec, "One")
        versions.add(spec, "Two")
        code, data, _h = page.ask("/api/keep", {"id": gid, "checks": [CHECK, {"say": "no more"}]})
        assert code == 200 and len(json.loads(data)["kept"]) == 1
        assert page.ask("/api/go-back", {"id": gid, "n": 1})[0] == 200 and versions.now(gid) == 1
        for wrong in ({"id": gid, "n": 9}, {"id": gid, "n": "../1"}, {"id": gid, "n": None}):
            assert page.ask("/api/go-back", wrong)[0] == 400, wrong
        assert page.ask("/api/go-back", {"id": "nogame", "n": 1})[0] == 404
        maker.save(**{"preview_" + gid: {"old": True}})
        assert page.ask("/api/remove", {"id": gid})[0] == 200
        assert page.done()["ok"] and "preview_" + gid not in maker.saved()


def test_stop_puts_the_game_back():
    with project(), Page() as page:
        spec = a_game()
        gid, before = spec["id"], source(spec["id"])
        versions.add(spec, "One")
        writing = threading.Event()

        def chat(_name, _messages, log, tell=None, **_kw):
            scaffold.source_path(gid).write_text("half a game", encoding="utf-8")
            tell(0)
            writing.set()
            for _ in range(400):
                time.sleep(.02)
                tell(.1)
            raise AssertionError("Stop was not heard")
        model.chat = chat
        assert page.ask("/api/change", {"id": gid, "request": "Bigger."})[0] == 200
        assert writing.wait(10)
        assert page.ask("/api/change", {"id": gid, "request": "Two at once."})[0] == 409
        now = json.loads(page.ask("/api/log?since=0")[1])["job"]
        assert now["id"] == gid and now["request"] == "Bigger." and now["progress"]["stage"] == "write"
        assert page.ask("/api/stop", {})[0] == 200
        res = page.done()
        assert res["stopped"] and not res["ok"], res
        assert source(gid) == before and versions.now(gid) == 1 and len(versions.listed(gid)) == 1


if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_") and callable(fn):
            fn()
            print("ok", name)
