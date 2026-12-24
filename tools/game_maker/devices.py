# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Which screens a game has to look right on: derived, never listed.

Every supported ESP32 board states its panel in its profile
(include/boards/<id>.h, nativeWidth x nativeHeight, turned to landscape by its
rotation), and platformio.ini names it. The Linux consoles find their panel at
run time, and the PC build's default -- PHYS_W x PHYS_H in
host/src/HostPlatform.cpp -- is the RG40XX V's, "so a PC window shows what the
handheld will". A board added to the tree appears here with no edit.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "tools"))

import envs  # noqa: E402
try:
    import gen_board_docs  # noqa: E402
except ImportError:
    # No Pillow on this Python. gen_board_docs draws diagrams with it, but
    # what is read here -- boards() and profile() -- is text: stand in for
    # the import, and nothing below ever calls the drawing.
    import types
    for _name in ("PIL", "PIL.Image", "PIL.ImageDraw", "PIL.ImageFont"):
        sys.modules.setdefault(_name, types.ModuleType(_name))
    for _part in ("Image", "ImageDraw", "ImageFont"):
        setattr(sys.modules["PIL"], _part, sys.modules["PIL." + _part])
    import gen_board_docs  # noqa: E402


def _landscape(w, h, rotation):
    if rotation % 2 == 1:
        w, h = h, w
    return (max(w, h), min(w, h))


def boards():
    """[(label, width, height, kind)] for every board the tree supports."""
    ini = envs.read_ini()
    kinds = envs.classify(ini)
    out = []
    for b in gen_board_docs.boards():
        prof = gen_board_docs.profile(b["header"])
        panel = next((v for v in prof.values()
                      if isinstance(v, dict) and "nativeWidth" in v), None)
        if not panel:
            continue
        try:
            w = int(panel["nativeWidth"])
            h = int(panel["nativeHeight"])
            rot = int(panel.get("landscapeRotation", "1"))
        except ValueError:
            continue
        kind = kinds.get(b["env"], "product") if b["env"] else "product"
        out.append((b["name"], *_landscape(w, h, rot), kind))
    return out


def with_keys():
    """The boards whose profile gives them keys as well as touch
    (GUME_HAS_NAV_KEYS 1), by name: the d-pad's selector is theirs too."""
    out = []
    for b in gen_board_docs.boards():
        text = (ROOT / "include" / b["header"]).read_text(encoding="utf-8")   # "boards/<id>.h"
        if re.search(r"^\s*#define\s+GUME_HAS_NAV_KEYS\s+1\b", text, re.M):
            out.append(b["name"])
    return out


def host_default():
    text = (ROOT / "host" / "src" / "HostPlatform.cpp").read_text(encoding="utf-8")
    w = re.search(r"int PHYS_W = (\d+);", text)
    h = re.search(r"int PHYS_H = (\d+);", text)
    return (int(w.group(1)), int(h.group(1))) if w and h else (640, 480)


def board_screens():
    """One entry per distinct panel size the boards have, each naming every
    board that has it."""
    by_size, keyed = {}, {}
    has_keys = set(with_keys())
    for name, w, h, kind in boards():
        label = name + (" (experimental)" if kind == "experimental" else "")
        by_size.setdefault((w, h), []).append(label)
        if name in has_keys:
            keyed.setdefault((w, h), []).append(label)
    return [{"size": "%dx%d" % size, "width": size[0], "height": size[1],
             "devices": names, "keys": keyed.get(size, [])}
            for size, names in sorted(by_size.items())]


def screens():
    """board_screens(), and the PC window's own size where no board has it."""
    out = board_screens()
    w, h = host_default()
    for s in out:
        if (s["width"], s["height"]) == (w, h):
            s["devices"].insert(0, "Anbernic RG40XX V and the PC window")
            return out
    out.append({"size": "%dx%d" % (w, h), "width": w, "height": h,
                "devices": ["Anbernic RG40XX V and the PC window"], "keys": []})
    return sorted(out, key=lambda s: (s["width"], s["height"]))


if __name__ == "__main__":
    for s in screens():
        print(s["size"], "-", ", ".join(s["devices"]))
