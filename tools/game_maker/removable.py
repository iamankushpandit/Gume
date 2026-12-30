# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The memory cards in this computer, and a game written to one.

A card is a removable drive the system has mounted. Only apps/<id>/ is
written, the players' saves/ in it is left alone, and what was written is read
back before anybody is told it is there.
"""

import hashlib
import os
import shutil
from pathlib import Path

import card
import local


class CardProblem(Exception):
    pass


def _windows_drives():
    import ctypes
    k = ctypes.windll.kernel32
    mask = k.GetLogicalDrives()
    for i in range(26):
        root = "%s:\\" % chr(65 + i)
        if not mask >> i & 1 or k.GetDriveTypeW(root) != 2:         # DRIVE_REMOVABLE
            continue
        name, kind = ctypes.create_unicode_buffer(261), ctypes.create_unicode_buffer(261)
        if k.GetVolumeInformationW(root, name, 261, None, None, None, kind, 261):
            yield Path(root), name.value or "Card", kind.value      # an empty reader says no


def _mounted():
    """(folder, name, kind or None) for each removable volume."""
    if os.environ.get("BRAINO_CARD_DIRS"):                          # the tests' made-up cards
        for d in os.environ["BRAINO_CARD_DIRS"].split(os.pathsep):
            yield Path(d), Path(d).name, None
        return
    if local.IS_WINDOWS:
        yield from _windows_drives()
        return
    user = Path.home().name
    places = [Path("/Volumes")] if local.IS_MAC else \
        [Path("/media") / user, Path("/run/media") / user, Path("/mnt/chromeos/removable")]
    for place in places:
        for d in sorted(place.iterdir()) if place.is_dir() else []:
            if d.is_dir() and not d.is_symlink() and os.path.ismount(d):
                yield d, d.name, None


def _games_on(root):
    try:
        return sorted(d.name for d in (root / "apps").iterdir() if (d / "game.txt").exists())
    except OSError:
        return []


def listed():
    out = []
    for root, name, kind in _mounted():
        try:
            free = shutil.disk_usage(root).free
        except OSError:
            continue
        out.append({"at": str(root), "name": name, "free": free, "games": _games_on(root),
                    "kind": kind, "fits": kind in (None, "FAT32", "FAT")})
    return out


def _sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write(game_id, at):
    """The game onto the card mounted at `at`, one of listed()'s."""
    here = next((c for c in listed() if c["at"] == at), None)
    if here is None:
        raise CardProblem("That card is not in this computer any more. Put it back in and try again.")
    if not here["fits"]:
        raise CardProblem("That card is formatted as %s, and a console reads FAT32. Format it as "
                          "FAT32 first; that empties it." % here["kind"])
    src, dest = card.folder(game_id), Path(at) / "apps" / game_id
    try:
        (dest / "saves").mkdir(parents=True, exist_ok=True)
        # The game first and its listing last: a card pulled out half way has
        # a listing whose checksum is not its game's, which a console refuses.
        for name in ("game.wasm", "game.txt"):
            part = dest / (name + ".new")
            with open(part, "wb") as f:
                f.write((src / name).read_bytes())
                f.flush()
                os.fsync(f.fileno())
            part.replace(dest / name)
            if _sha(dest / name) != _sha(src / name):
                raise CardProblem("What was read back from the card is not what was written. "
                                  "Try another card.")
    except OSError as e:
        raise CardProblem("The card did not take it: %s." % (e.strerror or e)) from e
    return str(dest)
