# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Every version of a game, kept. Going back and forward moves one small file;
nothing is ever deleted, here or by anything that calls this.

    <folder>/now.json                 {"n": 3, "back": [1, 2], "forward": []}
    <folder>/0003/description.json    the game
    <folder>/0003/version.json        {"n", "label", "from", "made"}
    <folder>/0003/game.wasm           and whatever else the maker puts beside it

A version's folder is written under another name and gets its own once it is
whole, and now.json is replaced in one step, so a computer switched off in the
middle leaves the version before.
"""

import json
import os
import time
from pathlib import Path


def _write(path, text):
    part = path.with_name(path.name + ".part")
    with open(part, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
        f.flush()
        os.fsync(f.fileno())
    os.replace(part, path)


def _text(value):
    return json.dumps(value, ensure_ascii=False, indent=2) + "\n"


class History:
    def __init__(self, folder):
        self.folder = Path(folder)
        self.folder.mkdir(parents=True, exist_ok=True)

    def _state(self):
        whole = [v["n"] for v in self.versions()]
        try:
            state = json.loads((self.folder / "now.json").read_text(encoding="utf-8"))
            if state["n"] in whole:
                return {"n": state["n"], "back": [n for n in state["back"] if n in whole],
                        "forward": [n for n in state["forward"] if n in whole]}
        except (OSError, ValueError, KeyError, TypeError):
            pass
        return {"n": whole[-1], "back": whole[:-1], "forward": []} if whole else {"n": 0, "back": [], "forward": []}

    def path(self, n=None):
        """The folder of a version: this one, or number n."""
        return self.folder / ("%04d" % (self._state()["n"] if n is None else n))

    def versions(self):
        """[{"n", "label", "from", "made"}], the first first."""
        out = []
        for d in sorted(self.folder.iterdir()):
            if d.name.isdigit() and (d / "description.json").is_file():
                try:
                    out.append(json.loads((d / "version.json").read_text(encoding="utf-8")))
                except (OSError, ValueError):
                    out.append({"n": int(d.name), "label": "", "from": 0, "made": ""})
        return sorted(out, key=lambda v: v["n"])

    def now(self):
        """(number, game), or (0, None) before the first."""
        n = self._state()["n"]
        return (n, self.game(n)) if n else (0, None)

    def game(self, n):
        return json.loads((self.path(n) / "description.json").read_text(encoding="utf-8"))

    def keep(self, game, label, files=None):
        """A new version after this one; its number. `files`: {name: bytes}."""
        state = self._state()
        n = 1 + max([int(d.name) for d in self.folder.iterdir() if d.name.isdigit()], default=0)
        part = self.folder / ("%04d.part" % n)
        part.mkdir(exist_ok=True)
        for name, data in (files or {}).items():
            (part / name).write_bytes(data)
        _write(part / "version.json", _text({"n": n, "label": label, "from": state["n"],
                                             "made": time.strftime("%Y-%m-%dT%H:%M:%S")}))
        _write(part / "description.json", _text(game))
        os.replace(part, self.folder / ("%04d" % n))
        _write(self.folder / "now.json", _text({"n": n, "back": state["back"] + [state["n"]] * bool(state["n"]),
                                                "forward": []}))
        return n

    def amend(self, n, game):
        """What changed inside version n, where no step back leads: a line of the
        AI's that joined, a tick, a name."""
        _write(self.path(n) / "description.json", _text(game))

    def _step(self, take, give):
        state = self._state()
        if not state[take]:
            return None
        state[give].append(state["n"])
        state["n"] = state[take].pop()
        _write(self.folder / "now.json", _text(state))
        return state["n"]

    def undo(self):
        """Back to what was here before the last change; its number, or None."""
        return self._step("back", "forward")

    def redo(self):
        return self._step("forward", "back")

    def open(self, n):
        """Go to any version, as a step that undo takes back."""
        state = self._state()
        if n == state["n"]:
            return n
        self.game(n)
        _write(self.folder / "now.json", _text({"n": n, "back": state["back"] + [state["n"]], "forward": []}))
        return n
