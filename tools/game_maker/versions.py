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
"""

import json
import shutil
import time

import card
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
        except (OSError, ValueError):
            continue
        out.append(dict(v, picture=(path.parent / "picture.png").exists()))
    return sorted(out, key=lambda v: v["n"])


def now(game_id):
    """Which version the game is, or None."""
    try:
        return json.loads(_note(game_id).read_text(encoding="utf-8"))["n"]
    except (OSError, ValueError, KeyError):
        return None


def _set_now(game_id, n):
    tmp = _note(game_id).with_suffix(".tmp")
    tmp.write_text(json.dumps({"n": n}), encoding="utf-8")
    tmp.replace(_note(game_id))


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
    shutil.copy2(src / (game_id + ".c"), scaffold.source_path(game_id))
    card.pack(spec, src / "game.wasm")
    shutil.copy2(src / "game.wasm", scaffold.state_dir(game_id) / "game.wasm")
    _set_now(game_id, int(n))
