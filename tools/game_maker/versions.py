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
change is being made in.

One small file, now.json, says which version that is, and it is only ever
replaced whole. A change works in the folders inside trying(): they are copied
first, and only then does now.json also name that copy, as what to put back. It
stops naming it in the one write that makes the new version the game, or once
everything has been copied back. So wherever the maker is ended, the next start
reads one file and knows: it names a copy, and the folders are made from that
again; or it does not, and they are right as they are. Nothing is deleted
before that write, and what it names never is.
"""

import contextlib
import errno
import json
import os
import re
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


def _read_note(game_id):
    """{"n", "back"} as now.json has it, or None when it is not there or makes
    no sense. One that is there and cannot be opened raises OSError: to take
    that for a lost note would make another version the game."""
    try:
        got = json.loads(local.patiently(lambda: _note(game_id).read_text(encoding="utf-8")))
        back = got.get("back")
        return {"n": None if got["n"] is None else int(got["n"]),
                "back": back if isinstance(back, str) and re.fullmatch(r"\d{1,9}", back) else None}
    except (FileNotFoundError, NotADirectoryError, ValueError, KeyError, TypeError, AttributeError):
        return None


def now(game_id):
    """Which version the game is, or None."""
    note = _read_note(game_id)
    if note and note["n"] is not None:
        return note["n"]
    # The note is lost and the versions are not: the newest is the game.
    return max([v["n"] for v in listed(game_id)], default=None)


def _point(game_id, n, back=None):
    """The one write that decides what the game is, and whether its folders
    are to be put back."""
    note = {"n": n}
    if back is not None:
        note["back"] = back
    local.write_text(_note(game_id), json.dumps(note))


def kept(game_id):
    """The folder of the version the game is."""
    n = now(game_id)
    if n is None or not (folder(game_id) / str(n) / "game.wasm").exists():
        raise FileNotFoundError("The game has not been built yet.")
    return folder(game_id) / str(n)


def card_files(game_id):
    """{name: bytes} of apps/<id>/ on a card, for the version the game is."""
    src = kept(game_id)
    wasm = src / "game.wasm"
    info = card.inspect(wasm)
    wrong = card.problems_in(info)
    if wrong:
        raise card.CardError(" ".join(wrong))
    listing = card.listing_text(scaffold.load_spec(game_id), card.memory_kb(info), info["sha256"],
                                card.api_for(info))
    return dict({f.name: f.read_bytes() for f in card.data_files(src)},
                **{"game.wasm": wasm.read_bytes(), "game.txt": listing.encode("utf-8")})


_being_tried = set()


class _Attempt:
    def __init__(self, game_id=None):
        self.game_id = game_id

    def keep(self):
        """What the folders hold now is the game. (A version that was added
        inside has said so already.)"""
        if self.game_id:
            _point(self.game_id, now(self.game_id))


def _paths(game_id):
    """The folders and files a change works in."""
    state = scaffold.state_dir(game_id)
    return [scaffold.source_dir(game_id), card.folder(game_id) / "game.wasm",
            card.folder(game_id) / "game.txt", state / "game.wasm", state / "pictures"] + [
            card.folder(game_id) / ("data%d.bin" % n) for n in range(1, card.limits()["files_most"] + 1)]


def _files(path):
    """{its name under the path: the file}; a file by itself has no name."""
    if path.is_dir():
        return {p.relative_to(path).as_posix(): p for p in sorted(path.rglob("*")) if p.is_file()}
    return {"": path} if path.is_file() else {}


@contextlib.contextmanager
def trying(game_id):
    """The game's working folders, to be changed: yields something with a
    keep() to say that what they hold now is the game. Without it, or a
    version added, they are what they were, however the block ends."""
    if game_id in _being_tried:             # inside another attempt, which decides
        yield _Attempt()
        return
    settle(game_id)
    copies = scaffold.state_dir(game_id) / "before"
    name = str(1 + max([int(p.name) for p in copies.glob("*") if p.name.isdigit()], default=0))
    had = []
    for i, path in enumerate(_paths(game_id)):
        for file, whole in _files(path).items():
            local.write_bytes(copies / name / str(len(had)), whole.read_bytes())
            had.append([i, file])
    # Last, so that a copy with this list in it is a whole one.
    local.write_text(copies / name / "had.json", json.dumps(had))
    _point(game_id, now(game_id), name)
    _being_tried.add(game_id)
    try:
        yield _Attempt(game_id)
    finally:
        _being_tried.discard(game_id)
        try:
            settle(game_id)
        except OSError:
            pass            # another program has a file of it open: it is tried again before
                            # the folders are next used, and the game is the kept version anyway


def settle(game_id):
    """The working folders as now.json says they should be: put back when it
    names a copy, and left alone when it does not. Doing it twice, or half and
    then again, comes to the same. Raises OSError when a file cannot be put
    back yet; nothing is lost by that."""
    if game_id in _being_tried:
        return
    note = _read_note(game_id)
    copies = scaffold.state_dir(game_id) / "before"
    if note and note["back"]:
        copy = copies / note["back"]
        try:
            if (copy / "had.json").exists():
                _put_back(copy, _paths(game_id))
            else:                       # somebody cleared it away: the version is still whole
                _from_version(game_id)
        except PermissionError as e:
            raise OSError("The game could not be put back as it was: %s is open in another program. "
                          "Close it and try again." % os.path.basename(str(e.filename or "a file"))) from e
        except OSError as e:
            raise OSError("The game could not be put back as it was: %s. It will be put back before it is "
                          "next changed." % ("this computer's disk is full" if e.errno == errno.ENOSPC
                                             else e.strerror or "a file could not be written")) from e
        _point(game_id, note["n"])
    if copies.is_dir() and (note or not _note(game_id).exists()):
        shutil.rmtree(copies, ignore_errors=True)       # nothing names one any more


def _put_back(copy, paths):
    """Each file copied back over what is there; then what was not there goes.
    The copy stays whole: only settle() clears it away, afterwards."""
    had = json.loads((copy / "had.json").read_text(encoding="utf-8"))
    for n, (i, file) in enumerate(had):
        _write_over(paths[i] / file if file else paths[i], (copy / str(n)).read_bytes())
    kept_files = {(i, file) for i, file in had}
    for i, path in enumerate(paths):
        for file, whole in _files(path).items():
            if (i, file) not in kept_files:
                whole.unlink(missing_ok=True)


def _from_version(game_id, src=None):
    """The working folders made from a kept version: its source, the data
    files beside it, and the game on its card."""
    src = src or kept(game_id)
    data = card.data_files(src)
    for old in scaffold.source_dir(game_id).glob("data*.bin"):
        if old.name not in {f.name for f in data}:
            old.unlink()
    for f in data:
        _write_over(scaffold.source_dir(game_id) / f.name, f.read_bytes())
    _write_over(scaffold.source_path(game_id), (src / (game_id + ".c")).read_bytes())
    card.pack(scaffold.load_spec(game_id), src / "game.wasm", files=data)


def _write_over(path, data):
    if path.is_file() and path.read_bytes() == data:
        return
    try:
        local.write_bytes(path, data)
    except PermissionError:
        # Windows lets nobody replace a file another program has open, but
        # mostly lets it be written. A half written one is put back again.
        with open(path, "wb") as f:
            f.write(data)


def mend_after_a_stop():
    """Put back every game the maker was changing when it was ended."""
    for note in (scaffold.WORK / "games").glob("*/versions/now.json"):
        gid = note.parent.parent.name
        if scaffold.source_dir(gid).is_dir():
            try:
                settle(gid)
            except (OSError, ValueError):
                continue                # tried again before it is next changed


def add(spec, said, picture=None):
    """Keep the game as it stands now, built, as the next version."""
    gid = spec["id"]
    # Past every folder that is there, whatever is the matter with it.
    n = max([int(p.name) for p in folder(gid).glob("*") if p.name.isdigit()], default=0) + 1
    before = now(gid)
    dest = folder(gid) / str(n)
    tmp = folder(gid) / ("%d.tmp" % n)
    shutil.rmtree(tmp, ignore_errors=True)
    tmp.mkdir(parents=True)
    for path in scaffold.source_dir(gid).iterdir():
        if path.is_file() and path.suffix != ".wasm":
            local.write_bytes(tmp / path.name, path.read_bytes())
    local.write_bytes(tmp / "game.wasm", (card.folder(gid) / "game.wasm").read_bytes())
    if picture and picture.exists():
        local.write_bytes(tmp / "picture.png", picture.read_bytes())
    local.write_text(tmp / "version.json", json.dumps(
        {"n": n, "said": " ".join(said.split())[:300], "when": time.strftime("%Y-%m-%d %H:%M"),
         "made_from": before}))
    tmp.replace(dest)                       # whole or not at all
    _point(gid, n)                          # and from here on it is the game
    return n


def go_back(game_id, n):
    """Make version n the game again. The checks a person kept stay as they
    are now: they say what the game has to do, not what it was."""
    src = folder(game_id) / str(int(n))
    if not (src / "version.json").exists():
        raise FileNotFoundError("There is no version %s of this game." % n)
    with trying(game_id):
        _from_version(game_id, src)
        _point(game_id, int(n))
