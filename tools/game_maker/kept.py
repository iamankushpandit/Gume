# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The games kept on this computer, one folder each, and what each is called on
a card.

A title is no name for a folder: every maze is "Treasure Hunt". So a game gets
an id no other game here has, and none the console has a game of its own under;
and beside its versions is written down which files of it went onto which
folder of a card. That is how a game made again finds its own place on a card,
and how another game of the same name is never taken for it.

    <home>/<20261231-101500>/     describe/history.py's folder
    <home>/<20261231-101500>/card.json    {"id": ..., "on": {folder: [sha256]}}
"""

import functools
import json
import re
import time
from pathlib import Path

import scaffold
from check_catalog import course_key
from describe import history, upgrade
from talk import table

FOLDER = re.compile(r"[0-9]{8}-[0-9]{6}(-[0-9]{1,3})?")
LONGEST = 15        # an id, in the description and in every console's listing


def _folders(home):
    return [d for d in (home.iterdir() if home and home.is_dir() else ()) if d.is_dir() and FOLDER.fullmatch(d.name)]


def _read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def _now(folder):
    """The game as it was left, or None. The one file is read, not every version."""
    try:
        return _read(folder / ("%04d" % _read(folder / "now.json")["n"]) / "description.json")
    except (OSError, ValueError, KeyError, TypeError):
        pass
    try:
        return history.History(folder).now()[1]
    except (OSError, ValueError):
        return None


def _changed(folder):
    try:
        return (folder / "now.json").stat().st_mtime
    except OSError:
        return 0


def new_folder(home):
    """One of its own, for two games begun in the same second too."""
    name = first = time.strftime("%Y%m%d-%H%M%S")
    n = 1
    while (home / name).exists():
        n += 1
        name = "%s-%d" % (first, n)
    return home / name


def listed(home):
    """[{"at", "title", "part", "changed"}], the one changed last first."""
    out = []
    for folder in sorted(_folders(home), key=_changed, reverse=True):
        try:
            game = _now(folder)
            out.append({"at": folder.name, "title": game["title"], "part": game["parts"]["main"],
                        "changed": time.strftime("%Y-%m-%dT%H:%M", time.localtime(_changed(folder)))})
        except (KeyError, TypeError):
            pass                        # nothing in it that can be opened
    return out


def opened(home, at):
    """(its folder, [(number, label, game)] of every version, the place in that list of
    the one it was left at). ValueError, in words, if it cannot be opened."""
    folder = next((d for d in _folders(home) if d.name == at), None)
    if not folder:
        raise ValueError("That game is not here any more.")
    kept, out, place = history.History(folder), [], None
    left = kept.now()[0]
    for v in kept.versions():
        try:
            game = table.checked(upgrade.upgrade(kept.game(v["n"])))
        except (OSError, ValueError, KeyError, upgrade.TooNew, table.Refused) as no:
            if v["n"] == left:
                raise ValueError(str(no) if isinstance(no, upgrade.TooNew) else "That game cannot be opened: its file is damaged.") from None
            continue
        if v["n"] == left:
            place = len(out)
        out.append((v["n"], v["label"], game))
    if place is None:
        raise ValueError("That game cannot be opened: its file is damaged.")
    return folder, out, place


def same(kept, n, game):
    """Is version `n` this game? What was read since, and the name it goes by,
    are written into it."""
    was = kept.game(n)
    if any(was.get(k) != v for k, v in game.items() if k not in ("written_by", "id")) or set(was) != set(game):
        return False
    if was != game:
        history._write(kept.path(n) / "description.json", history._text(game))
    return True


def on_cards(folder):
    """{"id", "on"} of what went onto a card."""
    try:
        got = _read(folder / "card.json")
        return {"id": str(got["id"]), "on": {str(k): [str(s) for s in v] for k, v in got["on"].items()}}
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        return {"id": "", "on": {}}


def note(folder, was):
    history._write(folder / "card.json", history._text(was))


def taken(home, but=None):
    """What the other games kept here are called, on this computer and on a card."""
    out = set()
    for folder in _folders(home):
        if folder.name != but:
            cards, game = on_cards(folder), _now(folder)
            out |= {cards["id"], *cards["on"], game.get("id", "") if isinstance(game, dict) else ""}
    return out - {""}


@functools.lru_cache(None)
def _brainos():
    """What the console has itself. Read once: it takes a third of a second, and
    free() is asked at every file of a game that the page fetches."""
    return frozenset(scaffold.taken_ids())


def free(wanted, used):
    """`wanted`, or with the first number after it that makes it nobody's: not
    in `used`, no game of Braino's own, no word Windows keeps, and none a
    console would mistake for one of those (it stores a game under a number
    made of its id, and refuses a second one with the same)."""
    used = {u.lower() for u in used} | _brainos()
    keys = {course_key(u) for u in used}
    tried, n = wanted, 1
    while tried in used or tried in scaffold.NOT_FOLDERS or course_key(tried) in keys:
        n += 1
        tried = wanted[:LONGEST - len(str(n))] + str(n)
    return tried
