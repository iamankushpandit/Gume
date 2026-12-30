# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every version of a game, each kept whole: its source, its listing, its
compiled file and a picture, in .game-maker/games/<id>/versions/<n>/.

A version is added when a game is made, changed or opened, and never written
again. Going back to one makes it the game once more and throws nothing away:
the next change is a new version with the next number, and says which one it
was made from.

The version the game is, is the game: what goes on a card, into a file for
somebody or into a console's window is read from here, never from the folders a
change is being made in. A change works in those folders inside trying(), which
puts them back unless the change was kept.
"""

import contextlib
import json
import os
import shutil
import time

import card
import local
import scaffold

KEPT = ("game.wasm", "picture.png")


def folder(game_id):
    return scaffold.state_dir(game_id) / "versions"


def _note(game_id):
    return folder(game_id) / "now.json"


def listed(game_id):
    """[{n, said, when, made_from, picture}], oldest first."""
    out = []
    for path in folder(game_id).glob("*/version.json"):
        try:
            v = json.loads(path.read_text(encoding="utf-8"))
            v = {"n": int(v["n"]), "said": str(v["said"]), "when": str(v["when"]),
                 "made_from": v.get("made_from")}
        except (OSError, ValueError, KeyError, TypeError, AttributeError):
            continue
        out.append(dict(v, picture=(path.parent / "picture.png").exists()))
    return sorted(out, key=lambda v: v["n"])


def now(game_id):
    """Which version the game is, or None."""
    try:
        return json.loads(_note(game_id).read_text(encoding="utf-8"))["n"]
    except (OSError, ValueError, KeyError, TypeError):
        # The note is lost and the versions are not: the newest is the game.
        return max([v["n"] for v in listed(game_id)], default=None)


def _set_now(game_id, n):
    local.write_text(_note(game_id), json.dumps({"n": n}))


def kept(game_id):
    """The folder of the version the game is."""
    n = now(game_id)
    if n is None or not (folder(game_id) / str(n) / "game.wasm").exists():
        raise FileNotFoundError("The game has not been built yet.")
    return folder(game_id) / str(n)


def source(game_id):
    return (kept(game_id) / (game_id + ".c")).read_text(encoding="utf-8")


def card_files(game_id):
    """{name: bytes} of apps/<id>/ on a card, for the version the game is."""
    wasm = kept(game_id) / "game.wasm"
    info = card.inspect(wasm)
    wrong = card.problems_in(info)
    if wrong:
        raise card.CardError(" ".join(wrong))
    listing = card.listing_text(scaffold.load_spec(game_id), card.memory_kb(info), info["sha256"])
    return {"game.wasm": wasm.read_bytes(), "game.txt": listing.encode("utf-8")}


_being_tried = set()


class _Attempt:
    kept = False

    def keep(self):
        self.kept = True


@contextlib.contextmanager
def trying(game_id):
    """The game's working folders, to be changed: yields something with a
    keep() to say that what they hold now is the game. Without it, however the
    block ends, they are what they were. They are copied first and moved back,
    so a disk that has filled up meanwhile cannot stop them coming back."""
    if game_id in _being_tried:             # inside another attempt, which decides
        yield _Attempt()
        return
    state = scaffold.state_dir(game_id)
    paths = [scaffold.source_dir(game_id), card.folder(game_id) / "game.wasm",
             card.folder(game_id) / "game.txt", state / "game.wasm", state / "pictures"]
    before = state / "before"
    if before.exists():
        _put_back(before, paths)            # the maker was ended in the middle of a change
    part = state / "before.part"
    shutil.rmtree(part, ignore_errors=True)
    part.mkdir(parents=True)
    for i, path in enumerate(paths):
        if path.is_dir():
            shutil.copytree(path, part / str(i))
        elif path.exists():
            shutil.copy2(path, part / str(i))
    part.replace(before)
    attempt = _Attempt()
    _being_tried.add(game_id)
    try:
        yield attempt
    finally:
        _being_tried.discard(game_id)
        if attempt.kept:
            shutil.rmtree(before, ignore_errors=True)
        else:
            _put_back(before, paths)


def _put_back(before, paths):
    """Each file moved back over what is there. What was not there goes, and
    a folder keeps its place: another program may have it open."""
    def files(top):
        return [p for p in sorted(top.rglob("*")) if p.is_file()] if top.is_dir() else []
    for i, path in enumerate(paths):
        old = before / str(i)
        if old.is_dir():
            had = {p.relative_to(old) for p in files(old)}
            for p in files(path):
                if p.relative_to(path) not in had:
                    p.unlink()
            for name in had:
                (path / name).parent.mkdir(parents=True, exist_ok=True)
                os.replace(old / name, path / name)
        elif old.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            os.replace(old, path)
        elif path.is_dir():
            shutil.rmtree(path, ignore_errors=True)
        else:
            path.unlink(missing_ok=True)
    shutil.rmtree(before, ignore_errors=True)


def mend_after_a_stop():
    """Put back every game the maker was changing when it was ended."""
    for before in (scaffold.WORK / "games").glob("*/before"):
        gid = before.parent.name
        if scaffold.source_dir(gid).is_dir():
            with trying(gid) as attempt:
                attempt.keep()


def add(spec, said, picture=None):
    """Keep the game as it stands now, built, as the next version."""
    gid = spec["id"]
    n = max([v["n"] for v in listed(gid)], default=0) + 1
    before = now(gid)
    dest = folder(gid) / str(n)
    tmp = folder(gid) / ("%d.tmp" % n)
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir(parents=True)
    for path in scaffold.source_dir(gid).iterdir():
        if path.is_file() and path.suffix != ".wasm":
            shutil.copy2(path, tmp / path.name)
    shutil.copy2(card.folder(gid) / "game.wasm", tmp / "game.wasm")
    if picture and picture.exists():
        shutil.copy2(picture, tmp / "picture.png")
    (tmp / "version.json").write_text(json.dumps(
        {"n": n, "said": " ".join(said.split())[:300], "when": time.strftime("%Y-%m-%d %H:%M"),
         "made_from": before}), encoding="utf-8")
    tmp.replace(dest)                       # whole or not at all
    _set_now(gid, n)
    return n


def go_back(game_id, n):
    """Make version n the game again. The checks a person kept stay as they
    are now: they say what the game has to do, not what it was."""
    src = folder(game_id) / str(int(n))
    if not (src / "version.json").exists():
        raise FileNotFoundError("There is no version %s of this game." % n)
    spec = scaffold.load_spec(game_id)
    with trying(game_id) as attempt:
        shutil.copy2(src / (game_id + ".c"), scaffold.source_path(game_id))
        card.pack(spec, src / "game.wasm")
        shutil.copy2(src / "game.wasm", scaffold.state_dir(game_id) / "game.wasm")
        _set_now(game_id, int(n))
        attempt.keep()
