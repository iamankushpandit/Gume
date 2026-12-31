# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The memory cards in this computer, and one game written onto one of them.

Only a removable drive is ever named, and only apps/<id>/ on it is written:
game.txt and game.wasm, each under another name first and then read back.
Nothing else on a card is changed, and a game written again keeps its saves.
Another game that has the name is never written over: place() finds out whose
folder it is, and gives this one another.
"""

import hashlib
import os
import shutil
import tempfile
from pathlib import Path

import card
import removable
from card import CardError

ROOM = 64 * 1024            # besides the game: its listing, its folder and the first saves


def found(instead=None):
    """[{"at", "name"}]. `instead`: a folder that stands for a card, for tests."""
    if instead:
        return [{"at": str(instead), "name": Path(instead).name}] if Path(instead).is_dir() else []
    return [{"at": c["at"], "name": " ".join(x for x in (c["at"].rstrip("\\") if os.name == "nt" else "", c["name"], c["kind"] and "(%s)" % c["kind"]) if x)}
            for c in removable.listed() if c["fits"]]


def _sha(path):
    try:
        return hashlib.sha256(path.read_bytes()).hexdigest()
    except OSError:
        return ""


def _somebodys(folder):
    """Is anything in it? What a pulled card left half written is nobody's."""
    return any(f.is_file() and f.suffix != ".new" for f in folder.rglob("*"))


def place(at, wanted, ours, free):
    """(id, again): the folder for a game on this card, and whether it is there
    already. `ours`: {folder: [sha256]} of what was ever written of this game;
    `free`: another name, given what is taken here."""
    apps = Path(at) / "apps"
    try:
        for name in sorted(ours, key=lambda n: n != wanted):
            if _sha(apps / name / "game.wasm") in ours[name]:
                return name, True
        here = {d.name.lower() for d in apps.iterdir() if d.is_dir() and _somebodys(d)} if apps.is_dir() else set()
    except OSError as no:
        raise CardError("The card could not be read: %s." % (no.strerror or "it may be damaged")) from None
    return (free(wanted, here) if wanted in here else wanted), False


def look_inside(wasm):
    """What a console would find in the file, or CardError with the first fault."""
    with tempfile.TemporaryDirectory() as there:
        file = Path(there) / "game.wasm"
        file.write_bytes(wasm)
        info = card.inspect(file)
    wrong = card.problems_in(info)
    if wrong:
        raise CardError(wrong[0])
    return info


def _put(path, data):
    part = path.with_name(path.name + ".new")
    with open(part, "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    os.replace(part, path)
    if hashlib.sha256(path.read_bytes()).digest() != hashlib.sha256(data).digest():
        raise CardError("What was written on the card does not read back the same. Try another card.")


def listing(game, wasm):
    """The game's game.txt, as every console reads it."""
    info = look_inside(wasm)
    return card.listing_text(game, card.memory_kb(info), info["sha256"], card.api_for(info)).encode("utf-8")


def write(at, game, wasm, instead=None):
    """Writes the game and says where: apps/<id>."""
    if at not in [c["at"] for c in found(instead)]:
        raise CardError("That card is not here any more.")
    told = listing(game, wasm)
    folder = card.folder(game["id"], at)
    try:
        if shutil.disk_usage(at).free < len(wasm) + ROOM:
            raise CardError("The card is full. Take something off it, or use another card.")
        (folder / "saves").mkdir(parents=True, exist_ok=True)
        _put(folder / "game.wasm", wasm)
        _put(folder / "game.txt", told)
    except OSError as no:
        for left in folder.glob("*.new") if folder.is_dir() else ():
            try:
                left.unlink()
            except OSError:
                pass                    # the card is gone
        raise CardError("The card could not be written: %s." % (no.strerror or "it may be full or locked")) from None
    return "apps/%s" % game["id"]
