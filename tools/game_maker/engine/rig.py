# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The engine on this computer, turned by hand: a game is opened from its
description, frames are run as fast as they come, a finger is put down, and what
was drawn, said and sounded is there to look at.

    python3 tools/game_maker/engine/rig.py <description.json> <folder>

writes each of a game's pages, as a preview shows it, into the folder.
"""

import ctypes
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import packs          # noqa: E402

SOURCE = HERE.parent.parent.parent / "wasm" / "engine"
SLOTS = ("score", "goal", "lives", "stage", "best", "left", "n", "of", "it")


class State(ctypes.Structure):       # bge_state, engine.h
    _fields_ = [(n, ctypes.c_int32) for n in ("now", "dt", "w", "h", "fx", "fy", "fw", "fh", "bx", "by", "bw", "bh", "tap", "down", "x", "y")
                + SLOTS + ("speed", "more", "item", "preview", "left_out")] \
        + [(n, ctypes.c_uint16) for n in ("ground", "ink", "accent", "soft")]


RGB = dict(zip(packs.COLOURS, (0x10C7, 0x18C5, 0xFFFF, 0xFEA0, 0xFCA3, 0xE1C7, 0xFC77, 0x9AB9, 0x4A94, 0x2BBB, 0x7E9E,
                               0x1D33, 0x3D8B, 0x24A8, 0xEEF6, 0x9CF4)))


def brightest(d, thing):
    """The colour a thing has most of."""
    digits = [c for row in d["pictures"][thing["picture"]]["grid"] for c in row if c != "."]
    return RGB[packs.COLOURS[int(max(set(digits), key=digits.count), 16)]]


class Button(ctypes.Structure):
    _fields_ = [(n, ctypes.c_int32) for n in ("x", "y", "w", "h", "fill")]

    def middle(self):
        return self.x + self.w // 2, self.y + self.h // 2


class Text(ctypes.Structure):
    _fields_ = [("x", ctypes.c_int32), ("y", ctypes.c_int32), ("len", ctypes.c_int32), ("s", ctypes.c_char * 64),
                ("bg", ctypes.c_int32)]


def library(folder):
    """The engine with every part in it that is written."""
    folder = Path(folder)
    parts = [p for p in packs.PARTS if (SOURCE / ("m_%s.c" % p)).exists()]
    table = folder / "parts_all.c"
    table.write_text('#include "%s"\nconst bge_part* const bge_parts[BGE_PARTS] = {%s};\n' % (
        (SOURCE / "engine.h").as_posix(),
        ", ".join("[BGE_P_%s] = &bge_%s_part" % (p.upper(), p) for p in parts)), encoding="utf-8")
    made = folder / "engine.so"
    subprocess.run([os.environ.get("CC", "gcc"), "-std=c17", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                    "-Wno-parentheses", "-fsanitize=undefined", "-fno-sanitize-recover=all", "-shared", "-fPIC", "-o", made,
                    table, HERE / "rig.c", *(SOURCE / (n + ".c") for n in ("core", "text", "pic", "deck")),
                    *(SOURCE / ("m_%s.c" % p) for p in parts)], check=True)
    return made


class Rig:
    """One game open. The library is copied so that each starts from nothing."""
    made = None

    def __init__(self, description, width=320, height=208, seed=1, preview=None, best=0):
        if Rig.made is None:
            Rig.folder = tempfile.TemporaryDirectory()
            Rig.made = library(Rig.folder.name)
        with tempfile.NamedTemporaryFile(suffix=".so", dir=Rig.folder.name, delete=False) as f:
            f.write(Rig.made.read_bytes())
        self.lib = ctypes.CDLL(f.name)
        os.unlink(f.name)
        packed = packs.pack(description, preview)
        ctypes.memmove(ctypes.addressof(ctypes.c_uint8.in_dll(self.lib, "__heap_base")), packed, len(packed))
        self.packed = packed
        self.set("rig_w", width)
        self.set("rig_h", height)
        self.set("rig_seed", seed)
        self.set("rig_best", best)
        self.w, self.h = width, height
        self.bge = State.in_dll(self.lib, "bge")
        self.now, self.down, self.at = 1000, 0, (0, 0)
        self.lib.init()

    def get(self, name):
        return ctypes.c_int32.in_dll(self.lib, name).value

    def set(self, name, value):
        ctypes.c_int32.in_dll(self.lib, name).value = value

    def frame(self, at=None, ms=20):
        """One frame, with the finger at `at` or away."""
        self.set("rig_sound_count", 0)
        self.down, self.at = at is not None, at or self.at
        self.lib.rig_finger(int(self.down), *map(int, self.at))
        self.now += ms
        self.lib.frame(self.now)

    def frames(self, n, at=None):
        for _ in range(n):
            self.frame(at)

    def press(self, at):
        """A finger down and up again."""
        self.frame(at)
        self.frames(2)

    def buttons(self):
        """What can be pressed now, as it was drawn."""
        return list((Button * 256).in_dll(self.lib, "rig_buttons")[:self.get("rig_button_count")])

    def texts(self):
        return list((Text * 512).in_dll(self.lib, "rig_texts")[:self.get("rig_text_count")])

    def lines(self):
        """The words on the screen, a line each, from the top."""
        rows = {}
        for t in sorted(self.texts(), key=lambda t: t.x):
            rows.setdefault(t.y, []).append(t.s.decode())
        return ["".join(rows[y]) for y in sorted(rows)]

    def words_on(self, button):
        """What a button says."""
        inside = [t for t in self.texts() if button.x <= t.x < button.x + button.w
                  and button.y <= t.y < button.y + button.h]
        return " ".join(t.s.decode() for t in sorted(inside, key=lambda t: (t.y, t.x)))

    def sounds(self):
        return list((ctypes.c_int32 * 256).in_dll(self.lib, "rig_sounds")[:self.get("rig_sound_count")])

    def pixels(self):
        return (ctypes.c_uint16 * (self.w * self.h)).in_dll(self.lib, "rig_pixels")

    def find(self, colour, box=None):
        """None, or the box round every pixel of that colour and the lowest of
        them: (x0, y0, x1, y1, x, y)."""
        out = (ctypes.c_int32 * 6)()
        return tuple(out) if self.lib.rig_find(colour, *(box or (0, 24, self.w, self.h)), out) else None

    def picture(self, path):
        rgb = bytearray()
        for v in self.pixels():
            rgb += bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31))
        Path(path).write_bytes(b"P6 %d %d 255\n" % (self.w, self.h) + rgb)


def main():
    game = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
    out = Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    for i, page in enumerate(game["pages"]):
        rig = Rig(game, preview=(i, 0))
        rig.frames(2)
        rig.picture(out / ("%s-%d-%s.ppm" % (game["id"], i, page["kind"])))


if __name__ == "__main__":
    main()
