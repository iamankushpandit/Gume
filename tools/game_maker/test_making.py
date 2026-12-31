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
import re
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
import test_card  # noqa: E402  (its made-up .wasm)
import test_walls  # noqa: E402  (what has been tried)
import versions   # noqa: E402
import walls      # noqa: E402

SPEC = {"title": "Zz Test", "subtitle": "Tap it.", "blurb": "Tap it.", "idea": "A square to tap.",
        "needs": [], "better_with": []}
CHECK = {"say": "A tap counts", "seed": 3, "after": 4, "sees": ["1"],
         "presses": [{"after": 2, "on": "Go", "x": .5, "y": .5}]}


def quiet(_line):
    pass


def _wasm(text):
    """A game any console would take, with its source inside to know it by."""
    return test_card._module() + test_card._section(0, test_card._name("source") + text)


def _build(spec, source, log):
    """Stands in for the compiler."""
    built = scaffold.state_dir(spec["id"]) / "game.wasm"
    built.parent.mkdir(parents=True, exist_ok=True)
    built.write_bytes(_wasm(source.read_bytes()))
    return [], card.pack(spec, built)


def _no_compiler(*_a, **_k):
    raise AssertionError("the compiler was started")


@contextlib.contextmanager
def project():
    kept = [(m, n, getattr(m, n)) for m, n in (
        (scaffold, "ROOT"), (scaffold, "WORK"), (card, "CARD"), (maker, "STATE"), (card, "build"),
        (player, "test"), (walls, "compile"), (agent, "check"), (model, "start"), (model, "chat"),
        (model, "stop"), (model, "estimate"))]
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        scaffold.ROOT, scaffold.WORK = root, root / ".game-maker"
        card.CARD, maker.STATE = root / "card", root / "state.json"
        card.build = _build
        walls.compile = _no_compiler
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


def kept_game(**words):
    spec = a_game(**words)
    versions.add(spec, "One")
    return spec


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
        spec = kept_game(idea="A square for Zzsomebody of Zzstreet.")
        player.save_checks(spec["id"], [CHECK])
        text, data = source(spec["id"]), share.pack(spec["id"])
        built = (versions.kept(spec["id"]) / "game.wasm").read_bytes()
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            held = {i.filename: z.read(i) for i in z.infolist()}
            assert {i.date_time for i in z.infolist()} == {(1980, 1, 1, 0, 0, 0)}
        assert sorted(held) == ["checks.json", "game.c", "game.json", "game.wasm"]
        # Unpacked: in the zip itself every word is squeezed, and never found.
        for name, inside in held.items():
            for private in ("Zzsomebody", "Zzstreet", str(Path.home()), Path.home().as_posix()):
                assert private.encode() not in inside, (name, private)
        assert held["game.wasm"] == built
        scaffold.remove(spec["id"], quiet)
        card.build = _no_compiler
        again = share.open_file(data, quiet)
        assert again["title"] == "Zz Test" and source(again["id"]) == text
        assert (card.folder(again["id"]) / "game.wasm").read_bytes() == built   # as it came
        assert player.load_checks(again["id"])[0]["say"] == "A tap counts"
        other = share.open_file(data, quiet)                       # the name is taken by now
        assert other["title"] == "Zz Test 2" and other["id"] != again["id"]


def test_opening_a_file_and_trying_it_build_nothing():
    """By the page's own way in, as far as every console: the game is the one
    that was given until somebody asks for a change."""
    with project(), Page() as page:
        data = share.pack(kept_game()["id"])
        card.build = _no_compiler
        assert page.ask("/api/open", data, **{"Content-Type": "application/octet-stream"})[0] == 200
        res = page.done()
        assert res["ok"] and versions.now(res["id"]) == 1, res
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            assert (versions.kept(res["id"]) / "game.wasm").read_bytes() == z.read("game.wasm")
        opened, real = [], (maker.host.test, maker._pc_build)
        maker._pc_build = lambda _log: False
        maker.host.test = lambda spec, _log: opened.append(spec["id"]) or {"runs": [], "problems": [], "faults": []}
        try:
            assert page.ask("/api/preview", {"id": res["id"]})[0] == 200
            assert page.done()["ok"] and opened == [res["id"]], maker.JOB.result
        finally:
            maker.host.test, maker._pc_build = real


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
        wasm = _wasm(b"")
        fine = dict(game_json=about, game_c=good, game_wasm=wasm)
        before = sorted(p.name for p in (root / "wasm").iterdir())
        wrong = [b"", b"not a zip", _file(game_json=about), _file(**dict(fine, game_json="[1]")),
                 _file(**dict(fine, game_json=json.dumps(dict(SPEC, format=2)))),
                 _file(**dict(fine, game_json=json.dumps(dict(SPEC, format=1, title="../../x")), game_c="no")),
                 _file(**dict(fine, game_c="/" * (share.MOST["game.c"] + 1))),
                 _file(game_json=about, game_c=good)]
        wrong += [_file(**dict(fine, game_c=good + "\n" + text)) for text in test_walls.TRIED.values()]
        # A built game no console takes: cut off anywhere, or asking for more.
        wrong += [_file(**dict(fine, game_wasm=wasm[:n])) for n in range(0, len(test_card._module()) - 1, 5)]
        wrong += [_file(**dict(fine, game_wasm=w)) for w in (
            b"\0asm\x01\0\0\0\x02\xff\xff\xff\xff\x0f", wasm + bytes(70000), test_card._module(heap=60000),
            test_card._module(imports=[("env", "system")]), test_card._module(exports=("init",)))]
        for data in wrong:
            try:
                share.open_file(data, quiet)
            except share.ShareError as e:
                assert str(e)
            else:
                raise AssertionError("opened: %r" % data[:60])
        assert sorted(p.name for p in (root / "wasm").iterdir()) == before


def test_a_card_is_written_and_nothing_else_on_it_is():
    with project() as root:
        gid = kept_game()["id"]
        sd, files = root / "SD", versions.card_files(gid)
        (sd / "apps" / gid / "saves").mkdir(parents=True)
        (sd / "apps" / gid / "saves" / "p1").write_text("a score")
        (sd / "photo.jpg").write_text("mine")
        os.environ["BRAINO_CARD_DIRS"] = str(sd)
        try:
            assert [c["name"] for c in removable.listed()] == ["SD"]
            removable.write(gid, str(sd), files)
            assert (sd / "apps" / gid / "game.wasm").read_bytes() == \
                (card.folder(gid) / "game.wasm").read_bytes()
            assert (sd / "apps" / gid / "saves" / "p1").read_text() == "a score"
            assert (sd / "photo.jpg").read_text() == "mine"
            assert not list(sd.rglob("*.new")) and removable.listed()[0]["games"] == [gid]
            for wrong in (str(root), str(sd / "apps"), ""):
                try:
                    removable.write(gid, wrong, files)
                except removable.CardProblem:
                    continue
                raise AssertionError("wrote to %r, which is no card" % wrong)
        finally:
            del os.environ["BRAINO_CARD_DIRS"]


def test_only_what_the_words_hint_at_is_asked():
    assert idea.questions("Count the apples and press the number.") == []
    assert idea.questions("The player traces a letter with a finger.") == ["drawing"]
    assert idea.questions("Tap as fast as you can before they vanish") == ["quick-taps"]
    assert scaffold.validate(dict(SPEC, title="Zz Words", **idea.WORDS)) == []


def test_what_was_typed_is_in_nothing_that_is_given_away():
    """A game whose launcher words nobody wrote, made as the page makes one."""
    typed = "My name is Zzzoe and I live in Zzelm Street. Make a game where I count apples."
    with project(), Page() as page:
        words = json.loads(page.ask("/api/words", {"idea": typed})[1])
        assert not any(w in json.dumps(words) for w in ("Zzzoe", "Zzelm", "apples")), words
        spec = a_game(idea=typed, subtitle=words["subtitle"], blurb=words["blurb"])
        gid = spec["id"]
        versions.add(spec, typed)
        assert "Zzzoe" in page.ask("/api/state")[1].decode()        # it is kept here
        for name in (".braino-game", "-card.zip"):
            with zipfile.ZipFile(io.BytesIO(page.ask("/save/" + gid + name)[1])) as z:
                assert len(z.namelist()) >= 2
                for member in z.namelist():
                    for word in (b"Zzzoe", b"Zzelm", b"apples"):
                        assert word not in z.read(member), (member, word)
        assert not any("Zz" in w for w in maker.submit.pr_body(spec, []).replace("Zz Test", "").split())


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
        gid = kept_game()["id"]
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
        code, data, _h = page.ask("/api/keep", {"id": gid, "add": CHECK})
        assert code == 200 and len(json.loads(data)["kept"]) == 1
        # Another tab, drawn before that, keeps one of its own: both stay.
        other = dict(CHECK, say="Two taps count")
        assert page.ask("/api/keep", {"id": gid, "add": other})[0] == 200
        assert [c["say"] for c in player.load_checks(gid)] == ["A tap counts", "Two taps count"]
        for body in ({"add": {"say": "no more"}}, {"drop": 7}, {"checks": []}, {}):
            assert page.ask("/api/keep", dict(body, id=gid))[0] == 400, body
        for _twice in (1, 2):
            assert page.ask("/api/keep", {"id": gid, "drop": CHECK})[0] == 200
            assert [c["say"] for c in player.load_checks(gid)] == ["Two taps count"]
        player.save_checks(gid, [dict(CHECK, say="Check %d" % n) for n in range(player.MOST_CHECKS)])
        code, data, _h = page.ask("/api/keep", {"id": gid, "add": CHECK})
        assert code == 400 and "Take one away" in json.loads(data)["error"]
        assert page.ask("/api/go-back", {"id": gid, "n": 1})[0] == 200 and versions.now(gid) == 1
        for wrong in ({"id": gid, "n": 9}, {"id": gid, "n": "../1"}, {"id": gid, "n": None}):
            assert page.ask("/api/go-back", wrong)[0] == 400, wrong
        assert page.ask("/api/go-back", {"id": "nogame", "n": 1})[0] == 404
        maker.save(**{"preview_" + gid: {"old": True}})
        assert page.ask("/api/remove", {"id": gid})[0] == 200
        assert page.done()["ok"] and "preview_" + gid not in maker.saved()


def _answer(gid, mark):
    """A whole file, as the model sends one, that can be told by its mark."""
    text = scaffold.without_notice(source(gid)) + "/* %s */\n" % mark
    return "```c\n// FILE: %s.c\n%s```\n" % (gid, text)


STATS = {"tokens": 1, "seconds": 0.0, "tokens_per_second": 1.0}


def _everything(page, gid):
    """Every place the game is in, to compare before and after."""
    sd = scaffold.ROOT / "SD"
    (sd / "apps").mkdir(parents=True, exist_ok=True)
    os.environ["BRAINO_CARD_DIRS"] = str(sd)
    try:
        assert page.ask("/api/card", {"id": gid, "at": str(sd)})[0] == 200
    finally:
        del os.environ["BRAINO_CARD_DIRS"]
    got = {"card/" + n: (sd / "apps" / gid / n).read_bytes() for n in ("game.wasm", "game.txt")}
    for name in ("-card.zip", ".braino-game"):
        code, data, _h = page.ask("/save/" + gid + name)
        assert code == 200, name
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            got.update({name + "/" + n: z.read(n) for n in z.namelist()})
    got["page"] = page.ask("/game/%s/now/game.wasm" % gid)[1]
    for top in (scaffold.source_dir(gid), card.folder(gid), agent.pictures(gid)):
        got.update({str(p): p.read_bytes() for p in sorted(top.rglob("*")) if p.is_file()})
    got["room"] = json.loads(page.ask("/api/state")[1])["games"]
    return got


def test_a_change_that_fails_leaves_the_game_everywhere():
    """It built, and stopped by itself when it was tried: it is not the game."""
    with project(), Page() as page:
        gid = kept_game()["id"]
        agent.pictures(gid).mkdir(parents=True)
        (agent.pictures(gid) / "a.png").write_bytes(b"as it was")
        before = _everything(page, gid)
        during = []

        def check(spec, log, *_a):
            _build(spec, scaffold.source_path(gid), log)
            (agent.pictures(gid) / "a.png").write_bytes(b"broken")
            (agent.pictures(gid) / "b.png").write_bytes(b"broken")
            if not during:                      # asked for while the change is being made
                during.append(page.ask("/save/%s-card.zip" % gid)[1])
                during.append(page.ask("/save/%s.braino-game" % gid)[1])
            return ["The game stopped by itself."], True, None
        agent.check = check
        model.chat = lambda *_a, **_k: (_answer(gid, "BROKEN"), STATS)
        assert page.ask("/api/change", {"id": gid, "request": "Bigger."})[0] == 200
        res = page.done()
        assert not res["ok"] and res["plain"] == ["The game stopped by itself."], res
        for data in during:
            with zipfile.ZipFile(io.BytesIO(data)) as z:
                assert all(b"BROKEN" not in z.read(n) for n in z.namelist())
        after = _everything(page, gid)
        assert after == before, [k for k in set(before) | set(after) if before.get(k) != after.get(k)]
        assert len(versions.listed(gid)) == 1


def test_a_change_that_passes_is_the_game_everywhere():
    with project(), Page() as page:
        gid = kept_game()["id"]
        agent.check = lambda spec, log, *_a: (_build(spec, scaffold.source_path(gid), log)[0], True, None)
        model.chat = lambda *_a, **_k: (_answer(gid, "BETTER"), STATS)
        page.ask("/api/change", {"id": gid, "request": "Bigger."})
        res = page.done()
        assert res["ok"] and res["version"] == 2, res
        got = _everything(page, gid)
        for name in ("card/game.wasm", "-card.zip/apps/%s/game.wasm" % gid, ".braino-game/game.wasm",
                     ".braino-game/game.c", "page"):
            assert b"BETTER" in got[name], name
        assert not (scaffold.state_dir(gid) / "before").exists()


def test_stop_is_true_to_its_word():
    """Heard until the version is kept, and refused from then on."""
    with project(), Page() as page:
        gid = kept_game()["id"]
        before = source(gid)
        agent.check = lambda spec, log, *_a: (_build(spec, scaffold.source_path(gid), log)[0], True, None)
        model.chat = lambda *_a, **_k: (_answer(gid, "NEW"), STATS)
        tried, real = player.test, versions.add
        player.test = lambda *a, **k: maker.JOB.stop() and tried(*a, **k)     # in its last tries
        page.ask("/api/change", {"id": gid, "request": "Bigger."})
        assert page.done().get("stopped")
        assert source(gid) == before and len(versions.listed(gid)) == 1
        player.test, stopped = tried, []

        def add(*a, **k):
            stopped.append(maker.JOB.stop())
            return real(*a, **k)
        versions.add = add
        try:
            page.ask("/api/change", {"id": gid, "request": "Bigger."})
            res = page.done()
        finally:
            versions.add = real
        assert stopped == [False] and res["ok"] and not res.get("stopped") and versions.now(gid) == 2, res


def test_a_name_whose_versions_are_kept_is_not_free():
    """Offered from a git copy, a game's folder goes with its branch and its
    versions stay. Another of that name took them over, or deleted them."""
    for stops_in in ("write_listing", "save_spec", None):
        with project():
            gid = kept_game()["id"]
            was = {p: p.read_bytes() for p in versions.folder(gid).rglob("*") if p.is_file()}
            shutil.rmtree(scaffold.source_dir(gid))
            real_validate = scaffold.validate
            if stops_in:                        # past the question, as if it had not been asked
                scaffold.validate = lambda *_a, **_k: []
                real = getattr(scaffold, stops_in)

                def stopped(*_a):
                    raise local.Cancelled
                setattr(scaffold, stops_in, stopped)
            try:
                scaffold.create(SPEC, quiet)
            except local.Cancelled:
                assert stops_in and not scaffold.source_dir(gid).exists()
            except scaffold.ScaffoldError as e:
                assert not stops_in and "still kept" in str(e)
            else:
                raise AssertionError("the name was given again")
            finally:
                scaffold.validate = real_validate
                if stops_in:
                    setattr(scaffold, stops_in, real)
            assert {p: p.read_bytes() for p in versions.folder(gid).rglob("*") if p.is_file()} == was
            assert scaffold.free_title(SPEC["title"]) == "Zz Test 2"
    with project():                             # and with nothing kept, half a game leaves nothing
        real, scaffold.save_spec = scaffold.save_spec, lambda *_a: (_ for _ in ()).throw(OSError(28, "full"))
        try:
            scaffold.create(SPEC, quiet)
        except OSError:
            pass
        finally:
            scaffold.save_spec = real
        assert not scaffold.source_dir("zztest").exists() and not scaffold.state_dir("zztest").exists()


def test_a_note_that_is_busy_is_not_a_lost_one():
    with project():
        spec = kept_game()
        gid = spec["id"]
        versions.add(spec, "Two")
        versions.go_back(gid, 1)
        note, real, fails = versions._note(gid), Path.read_text, [3]

        def busy(path, *a, **k):
            if path == note and fails[0]:
                fails[0] -= 1
                raise PermissionError(13, "in use", str(path))
            return real(path, *a, **k)
        windows, local.IS_WINDOWS, Path.read_text = local.IS_WINDOWS, True, busy
        try:
            assert versions.now(gid) == 1 and not fails[0]
            fails[0] = 10 ** 9                  # for good: said, and no other version given
            try:
                versions.card_files(gid)
            except PermissionError:
                pass
            else:
                raise AssertionError("another version was the game")
        finally:
            Path.read_text, local.IS_WINDOWS = real, windows
        note.unlink()
        assert versions.now(gid) == 2           # really lost: the newest


def test_a_shared_file_holds_one_version():
    with project():
        spec = kept_game()
        gid = spec["id"]
        one = source(gid)
        real = share.versions.kept

        def then_a_change(game_id):
            got = real(game_id)
            share.versions.kept = real
            scaffold.source_path(gid).write_text(one + "/* two */\n", encoding="utf-8")
            _build(spec, scaffold.source_path(gid), quiet)
            versions.add(spec, "Two")
            return got
        share.versions.kept = then_a_change
        try:
            with zipfile.ZipFile(io.BytesIO(share.pack(gid))) as z:
                assert z.read("game.c").decode() == one and one.encode() in z.read("game.wasm")
                assert b"two" not in z.read("game.wasm")
        finally:
            share.versions.kept = real


def test_a_games_data_files_are_its_versions_too():
    with project() as root:
        spec = kept_game()
        gid = spec["id"]
        data = scaffold.source_dir(gid) / "data1.bin"
        data.write_bytes(b"first")
        versions.add(spec, "With a file")
        data.write_bytes(b"second")
        versions.add(spec, "Another file")
        versions.go_back(gid, 2)
        assert data.read_bytes() == b"first" == (card.folder(gid) / "data1.bin").read_bytes()
        assert versions.card_files(gid)["data1.bin"] == b"first"
        real, removable.listed = removable.listed, lambda: [{"at": str(root / "SD"), "fits": True}]
        try:
            removable.write(gid, str(root / "SD"), versions.card_files(gid))
        finally:
            removable.listed = real
        assert (root / "SD" / "apps" / gid / "data1.bin").read_bytes() == b"first"
        try:
            share.pack(gid)
        except share.ShareError as e:
            assert "data files" in str(e)
        else:
            raise AssertionError("it went without its files")
        versions.go_back(gid, 1)
        assert not data.exists() and not (card.folder(gid) / "data1.bin").exists()


def test_a_full_disk_is_not_called_an_open_file():
    with project():
        gid = kept_game()["id"]
        real = versions._write_over

        def full(*_a):
            raise OSError(28, "No space left on device")
        attempt = versions.trying(gid)
        attempt.__enter__()
        scaffold.source_path(gid).write_text("half a game", encoding="utf-8")
        versions._being_tried.clear()
        versions._write_over = full
        try:
            versions.settle(gid)
        except OSError as e:
            assert "disk is full" in str(e) and "open in another" not in str(e), e
        else:
            raise AssertionError("it was not said")
        finally:
            versions._write_over = real
        versions.settle(gid)
        assert source(gid) != "half a game"


def test_a_full_disk_leaves_the_game():
    with project(), Page() as page:
        gid = kept_game()["id"]
        before = _everything(page, gid)
        agent.check = lambda spec, log, *_a: (_build(spec, scaffold.source_path(gid), log)[0], True, None)
        model.chat = lambda *_a, **_k: (_answer(gid, "NEW"), STATS)
        real = versions.add

        def full(*_a, **_k):
            raise OSError(28, "No space left on device")
        versions.add = full
        try:
            page.ask("/api/change", {"id": gid, "request": "Bigger."})
            assert not page.done()["ok"]
        finally:
            versions.add = real
        assert _everything(page, gid) == before


def test_a_small_file_is_written_whole_or_not_at_all():
    with project():
        spec = kept_game()
        path, real = scaffold.state_dir(spec["id"]) / "spec.json", local.os.fsync
        before = path.read_bytes()

        def full(_fd):
            raise OSError(28, "No space left on device")
        local.os.fsync = full
        try:
            scaffold.save_spec(dict(spec, title="Zz Other"))
        except OSError:
            pass
        else:
            raise AssertionError("a full disk was not said")
        finally:
            local.os.fsync = real
        assert path.read_bytes() == before and not list(path.parent.glob("*.part"))


def test_damaged_notes_keep_nobody_from_the_games():
    with project(), Page() as page:
        gid, other = kept_game()["id"], kept_game(title="Zz Other")["id"]
        state = scaffold.state_dir(gid)
        for damage in ("", "{", "[]", "null", '{"id": 7}', "\0" * 40):
            for name in ("spec.json", "rounds.json", "now.json", "checks.json"):
                (state / name).write_text(damage)
            maker.STATE.write_text(damage)
            code, data, _h = page.ask("/api/state")
            assert code == 200, (damage, data)
            assert {g["id"] for g in json.loads(data)["games"]} == {gid, other}, damage
            assert scaffold.load_spec(gid)["title"] == "Zz Test" and versions.now(gid) == 1, damage
            agent._remember(state / "rounds.json", {"ok": True})
            assert json.loads((state / "rounds.json").read_text()) == [{"ok": True}], damage


class Ended(BaseException):
    """The program is gone: no Exception, so nothing on the way mends anything."""


class Ending:
    """Ends the program before the nth thing it does to the disk, and lets
    nothing be done after it, by whatever clears up on the way out."""
    at, done, over = None, 0, False

    def begin(self, at):
        self.at, self.done, self.over = at, 0, False

    def end(self):
        over, self.at = self.over, None
        self.over = False
        return over

    def step(self):
        if self.at is not None:
            self.done += 1
            if self.over or self.done >= self.at:
                self.over = True
                raise Ended

    def heard(self, event, args):
        if self.at is None:
            return
        if event == "open":
            mode, flags = args[1] or "", args[2] if isinstance(args[2], int) else 0
            if set(mode) & set("wax+") or flags & (os.O_WRONLY | os.O_RDWR):
                self.step()
        elif event in ("os.rename", "os.remove", "os.mkdir", "os.rmdir", "os.truncate"):
            self.step()


ENDING = Ending()
sys.addaudithook(ENDING.heard)          # hears every write, whichever module makes it


def _in_step(gid, says, what):
    """The game is version `says`, everywhere at once."""
    v = versions.folder(gid) / str(says)
    assert versions.now(gid) == says and gid in dict(scaffold.made_games())
    assert source(gid).encode() == (v / (gid + ".c")).read_bytes()
    assert (card.folder(gid) / "game.wasm").read_bytes() == (v / "game.wasm").read_bytes()
    assert source(gid).encode() in versions.card_files(gid)["game.wasm"]
    assert (agent.pictures(gid) / "a.png").read_bytes() == b"%d" % says
    assert not (agent.pictures(gid) / "b.png").exists() or says == 2 or what == "goes back"
    assert not (scaffold.state_dir(gid) / "before").exists()


def test_ended_at_any_step_the_game_is_whole():
    """Every write of a change that fails, one that is kept and a going back,
    with the power cut before it; and cut again while that is being mended."""
    real = local.os.fsync
    local.os.fsync = lambda _fd: ENDING.step()          # written, and not yet in its place
    try:
        for what in ("fails", "kept", "goes back"):
            with project() as root:
                spec = a_game()
                gid, path = spec["id"], scaffold.source_path(spec["id"])

                def change(n):
                    path.write_text(source(gid) + "/* %d */\n" % n, encoding="utf-8", newline="\n")
                    _build(spec, path, quiet)
                    agent.pictures(gid).mkdir(parents=True, exist_ok=True)
                    (agent.pictures(gid) / "a.png").write_bytes(b"%d" % n)
                    if n == 2:
                        (agent.pictures(gid) / "b.png").write_bytes(b"2")
                change(1)
                versions.add(spec, "One")
                before = source(gid)
                if what == "goes back":
                    change(2)
                    versions.add(spec, "Two")
                start = {p: p.read_bytes() for p in root.rglob("*") if p.is_file()}
                at, over = 0, True
                while over:
                    at += 1
                    for p in [p for p in root.rglob("*") if p.is_file()]:
                        if p not in start:
                            p.unlink()
                    for top in (versions.folder(gid), scaffold.state_dir(gid)):
                        for p in [p for p in top.iterdir() if p.is_dir() and not any(p.rglob("*.*"))]:
                            versions.shutil.rmtree(p)
                    for p, data in start.items():
                        p.parent.mkdir(parents=True, exist_ok=True)
                        p.write_bytes(data)
                    ENDING.begin(at)
                    try:
                        if what == "goes back":
                            versions.go_back(gid, 1)
                        else:
                            with versions.trying(gid):
                                change(2)
                                if what == "kept":
                                    versions.add(spec, "Two")
                    except Ended:
                        pass
                    over = ENDING.end()
                    versions._being_tried.clear()
                    if over:                        # and started again, in vain the first time
                        ENDING.begin(1 + at % 11)
                        try:
                            versions.mend_after_a_stop()
                        except Ended:
                            pass
                        ENDING.end()
                        versions.mend_after_a_stop()
                    says = versions.now(gid)
                    assert says in {"fails": (1,), "kept": (1, 2), "goes back": (1, 2)}[what], (what, at, says)
                    if what == "goes back":         # its pictures are the last try's, not a version's
                        (agent.pictures(gid) / "a.png").write_bytes(b"%d" % says)
                    _in_step(gid, says, what)
                    assert says == 2 or source(gid) == before
                    if at % 5 and over:
                        continue
                    # And the next change begins from it and is kept.
                    with versions.trying(gid):
                        path.write_text(source(gid) + "/* next */\n", encoding="utf-8", newline="\n")
                        _build(spec, path, quiet)
                        n = versions.add(spec, "Next")
                    assert versions.now(gid) == n and "/* next */" in source(gid)
                assert says == {"fails": 1, "kept": 2, "goes back": 1}[what] and at > 10, (what, at)
                print("   %s: ended at each of %d steps" % (what, at - 1))
    finally:
        ENDING.end()
        local.os.fsync = real


def test_a_file_another_program_has_open_loses_nothing():
    with project():
        spec = kept_game()
        gid, before = spec["id"], source(spec["id"])
        wasm = card.folder(gid) / "game.wasm"
        was = wasm.read_bytes()

        def fails():
            with versions.trying(gid):
                scaffold.source_path(gid).write_text(before + "/* half */", encoding="utf-8")
                _build(spec, scaffold.source_path(gid), quiet)
        with open(wasm, "rb"):                      # Windows replaces no file that is open
            fails()
        assert source(gid) == before and wasm.read_bytes() == was
        # One that cannot even be written: put back later, and lost by nobody.
        real = versions._write_over

        def held(path, data):
            if path == wasm:
                raise PermissionError(13, "in use", str(path))
            real(path, data)
        versions._write_over = held
        try:
            fails()
            assert versions.now(gid) == 1 and versions.card_files(gid)["game.wasm"] == was
            versions.mend_after_a_stop()
            for again in (versions.settle, lambda g: versions.trying(g).__enter__()):
                try:
                    again(gid)
                except OSError as e:
                    assert "game.wasm is open in another program" in str(e)
                else:
                    raise AssertionError("it went on with half a game")
            assert gid in dict(scaffold.made_games())
        finally:
            versions._write_over = real
        versions.mend_after_a_stop()
        assert source(gid) == before and wasm.read_bytes() == was
        assert not (scaffold.state_dir(gid) / "before").exists()


def test_a_copy_that_was_cleared_away_is_made_from_the_version():
    with project():
        gid = kept_game()["id"]
        before = source(gid)
        ended = versions.trying(gid)            # held on to: let go, it would end as it should
        ended.__enter__()
        scaffold.source_path(gid).write_text("half a game", encoding="utf-8")
        versions._being_tried.clear()
        versions.shutil.rmtree(scaffold.state_dir(gid) / "before")
        versions.mend_after_a_stop()
        assert source(gid) == before and versions.now(gid) == 1


def _contrast(a, b):
    def light(colour):
        parts = [int(colour[i:i + 2], 16) / 255 for i in (1, 3, 5)]
        r, g, b = (c / 12.92 if c <= .03928 else ((c + .055) / 1.055) ** 2.4 for c in parts)
        return .2126 * r + .7152 * g + .0722 * b
    a, b = sorted((light(a), light(b)), reverse=True)
    return (a + .05) / (b + .05)


def test_what_is_on_a_games_colour_can_be_seen():
    """White words on the buttons' colours, and the keys' ring on every mat."""
    css = (Path(maker.__file__).parent / "web" / "maker.css").read_text(encoding="utf-8")
    fills = re.findall(r"--(blue|green):(#[0-9a-f]{6})", css)
    assert len(fills) >= 2
    for name, colour in fills:
        if "color:#fff" in css:
            assert _contrast(colour, "#ffffff") >= 4.5, (name, colour, _contrast(colour, "#ffffff"))
    ring = re.search(r"\.stage :focus-visible\{([^}]*)\}", css).group(1)
    light, dark = re.search(r"outline-color:#(\w+)", ring).group(1), re.search(r"0 0 0 7px (#\w+)", ring).group(1)
    light = "#" + (light if len(light) == 6 else "".join(c * 2 for c in light))
    assert _contrast(light, dark) >= 3
    for red in range(0, 256, 51):               # whatever is under it, one of the two is seen
        for green in range(0, 256, 51):
            for blue in range(0, 256, 51):
                mat = "#%02x%02x%02x" % (red, green, blue)
                assert max(_contrast(light, mat), _contrast(dark, mat)) >= 3, mat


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
