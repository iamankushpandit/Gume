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
Nothing else on a card is changed, and a folder of that name keeps its saves.
"""

import hashlib
import os
import re
import tempfile
from pathlib import Path

import card
from card import CardError

ROOM = 4 * 1024 * 1024


def _windows():
    import ctypes
    k = ctypes.windll.kernel32
    k.SetErrorMode(1)                   # an empty reader asks for no disk
    for i in range(26):
        if k.GetLogicalDrives() >> i & 1:
            root = "%s:\\" % chr(65 + i)
            name, kind = ctypes.create_unicode_buffer(261), ctypes.create_unicode_buffer(261)
            if k.GetDriveTypeW(root) == 2 and k.GetVolumeInformationW(root, name, 261, None, None, None, kind, 261):
                yield root, name.value, kind.value


def _linux():
    for line in Path("/proc/mounts").read_text(encoding="utf-8").splitlines():
        what, at, kind = line.split()[:3]
        at = at.encode().decode("unicode_escape")
        disk = re.fullmatch(r"/dev/(?:(sd[a-z])\d*|(mmcblk\d+)p\d+)", what)
        if disk and at.startswith(("/media/", "/run/media/", "/mnt/")):
            removable = Path("/sys/block") / (disk[1] or disk[2]) / "removable"
            if disk[2] or removable.is_file() and removable.read_text().strip() == "1":
                yield at, Path(at).name, "FAT32" if kind == "vfat" else kind


def found(instead=None):
    """[{"at", "name"}]. `instead`: a folder that stands for a card, for tests."""
    if instead:
        return [{"at": str(instead), "name": Path(instead).name}] if Path(instead).is_dir() else []
    try:
        all_of = list(_windows() if os.name == "nt" else _linux())
    except OSError:
        return []
    return [{"at": at, "name": " ".join(x for x in (at.rstrip("\\") if os.name == "nt" else "", label, "(%s)" % kind) if x)}
            for at, label, kind in all_of if kind in ("FAT32", "FAT")]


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
        (folder / "saves").mkdir(parents=True, exist_ok=True)
        _put(folder / "game.wasm", wasm)
        _put(folder / "game.txt", told)
    except OSError as no:
        raise CardError("The card could not be written: %s." % (no.strerror or "it may be full or locked")) from None
    return "apps/%s" % game["id"]
