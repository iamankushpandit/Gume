# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A whole game in one file, to give to somebody: <id>.braino-game.

It is a zip of game.json (what the game is called, and what it needs of a
console), its C source, the game built, the checks kept with it and a picture,
all of the version the game is. What was typed to have it made is not put in
it: it is somebody's own words, and may say who they are. The launcher's two
lines are not made from it either (idea.WORDS). What a person writes there, and
the words of their checks, do go along; the page says so.

A file from somebody else is data to be doubted. Only the names above are read
from it, up to a size. Opening it compiles nothing: the game in it is held to
everything a console holds a card game to (card.problems_in) and played shut
in, as from a card. The source is only read, by the rules every game's is
(walls.py), and meets the compiler only when the person runs the checks, offers
the game or asks for a change, behind the same walls as one the model wrote.
"""

import io
import json
import tempfile
import zipfile
from pathlib import Path

import agent
import card
import player
import scaffold
import versions
import walls

FORMAT = 1
MOST = {"game.json": 16 << 10, "game.c": 256 << 10, "game.wasm": 1 << 20, "checks.json": 256 << 10, "picture.png": 1 << 20}
MOST_FILE = 4 << 20


class ShareError(Exception):
    pass


def put(z, name, data):
    """A member with no time on it: when it was saved is nobody's business."""
    entry = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
    entry.compress_type = zipfile.ZIP_DEFLATED
    entry.external_attr = 0o644 << 16
    z.writestr(entry, data)


def pack(game_id):
    spec, kept, out = scaffold.load_spec(game_id), versions.kept(game_id), io.BytesIO()
    about = {k: spec.get(k, "") for k in ("title", "subtitle", "blurb")}
    about.update(format=FORMAT, needs=spec.get("needs", []), better_with=spec.get("better_with", []))
    checks = player.load_checks(game_id)
    if card.data_files(kept):
        raise ShareError("A game with data files cannot be given away as one file yet. Put it on a card instead.")
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        put(z, "game.json", json.dumps(about, indent=1))
        put(z, "game.c", (kept / (game_id + ".c")).read_bytes())     # the same version as the game
        put(z, "game.wasm", (kept / "game.wasm").read_bytes())
        if checks:
            put(z, "checks.json", json.dumps({"checks": checks}, indent=1))
        if (kept / "picture.png").exists():
            put(z, "picture.png", (kept / "picture.png").read_bytes())
    return out.getvalue()


def _read(data):
    if len(data) > MOST_FILE:
        raise ShareError("That file is too big to be a game.")
    got = {}
    try:
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            for name, most in MOST.items():
                if name in z.namelist():
                    with z.open(name) as f:
                        got[name] = f.read(most + 1)
                    if len(got[name]) > most:
                        raise ShareError("That file holds more than a game has.")
        about = json.loads(got["game.json"].decode("utf-8"))
        source = walls.cleaned(got["game.c"].decode("utf-8"))
        checks = json.loads(got.get("checks.json", b"{}").decode("utf-8"))
    except (zipfile.BadZipFile, KeyError, ValueError, NotImplementedError, RuntimeError, EOFError,
            zipfile.zlib.error) as e:
        raise ShareError("That is not a game file, or it is damaged.") from e
    if not isinstance(about, dict) or about.get("format") != FORMAT:
        raise ShareError("That game file is from a newer game maker. Get the newest one to open it.")
    return about, source, checks, got.get("game.wasm", b"")


def open_file(data, log=lambda _l: None):
    """The game in the file as a new game here, built as it came; its spec."""
    about, source, checks, built = _read(data)
    spec = {k: str(about.get(k, "")) for k in ("title", "subtitle", "blurb")}
    for k in ("needs", "better_with"):
        spec[k] = [str(w) for w in about.get(k) or []] if isinstance(about.get(k), list) else []
    spec["idea"] = spec["blurb"]
    spec["title"] = scaffold.free_title(spec["title"].strip())
    problems = scaffold.validate(spec) + agent.source_problems(source)
    if problems:
        raise ShareError("That game cannot be opened here. " + " ".join(problems))
    with tempfile.TemporaryDirectory() as tmp:
        wasm = Path(tmp) / "game.wasm"
        wasm.write_bytes(built)
        try:
            problems = card.problems_in(card.inspect(wasm))
        except card.CardError as e:
            problems = [str(e) + "."]
        if problems:
            raise ShareError("No console would run that game. " + problems[0])
        spec, _files = scaffold.create(spec, log, source=source)
        card.pack(spec, wasm)
    if isinstance(checks, dict):
        player.save_checks(spec["id"], checks.get("checks"))
    return spec
