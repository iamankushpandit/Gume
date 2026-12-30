# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A whole game in one file, to give to somebody: <id>.braino-game.

It is a zip of game.json (what the game is called and what was asked for),
its C source, the checks kept with it and a picture. No compiled game is in
it: whoever opens it builds it on their own computer. Nothing of the maker's
own is in it either, no log, no earlier version and no name of a computer.

A file from somebody else is data to be doubted. Only the names above are read
from it, up to a size; the source goes through the rules every game's does
(agent.source_problems), which let it name no other file; and it is built
here, so it can do what a game from a card can and nothing more.
"""

import io
import json
import zipfile

import agent
import card
import player
import scaffold

FORMAT = 1
MOST = {"game.json": 16 << 10, "game.c": 256 << 10, "checks.json": 256 << 10, "picture.png": 1 << 20}
MOST_FILE = 4 << 20


class ShareError(Exception):
    pass


def pack(game_id, picture=None):
    spec = scaffold.load_spec(game_id)
    words = {k: spec.get(k, "") for k in ("title", "subtitle", "blurb", "idea")}
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("game.json", json.dumps(dict(
            words, format=FORMAT, needs=spec.get("needs", []),
            better_with=spec.get("better_with", [])), indent=1))
        z.writestr("game.c", scaffold.source_path(game_id).read_text(encoding="utf-8"))
        checks = player.load_checks(game_id)
        if checks:
            z.writestr("checks.json", json.dumps({"checks": checks}, indent=1))
        if picture and picture.exists():
            z.writestr("picture.png", picture.read_bytes())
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
        source = got["game.c"].decode("utf-8")
        checks = json.loads(got.get("checks.json", b"{}").decode("utf-8"))
    except (zipfile.BadZipFile, KeyError, ValueError, NotImplementedError, RuntimeError, EOFError,
            zipfile.zlib.error) as e:
        raise ShareError("That is not a game file, or it is damaged.") from e
    if not isinstance(about, dict) or about.get("format") != FORMAT:
        raise ShareError("That game file is from a newer game maker. Get the newest one to open it.")
    return about, source, checks


def open_file(data, log=lambda _l: None):
    """The game in the file as a new game here; its spec."""
    about, source, checks = _read(data)
    spec = {k: str(about.get(k, "")) for k in ("title", "subtitle", "blurb", "idea")}
    for k in ("needs", "better_with"):
        spec[k] = [str(w) for w in about.get(k) or []] if isinstance(about.get(k), list) else []
    spec["idea"] = spec["idea"][:4000] or spec["blurb"]
    spec["title"] = scaffold.free_title(spec["title"].strip())
    problems = scaffold.validate(spec) + agent.source_problems(source)
    if problems:
        raise ShareError("That game cannot be opened here. " + " ".join(problems))
    spec, _files = scaffold.create(spec, log, source=source)
    problems, _dest = card.build(spec, scaffold.source_path(spec["id"]), log)
    if problems:
        scaffold.remove(spec["id"], log)
        raise ShareError("That game does not build here. " + problems[0].splitlines()[0])
    if isinstance(checks, dict):
        player.save_checks(spec["id"], checks.get("checks"))
    return spec


def name_of(game_id):
    return game_id + ".braino-game"
