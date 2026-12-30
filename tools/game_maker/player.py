# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The maker's own player: a game opened and pressed with no PC build.

web/console.js gives a compiled game the calls of wasm/braino.h and draws it.
The page runs it in a worker, to be played; this runs it in Node
(web/try-game.js), on every shape of console, and says in plain words what
did not work. Node comes with the compiler setup downloads, so every computer
that can build a game can open it.

It is not the console's program. What a game draws and how it answers is
true; how fast it is, what the colours look like and what pressing it feels
like is not, and neither is anything of the console around it. host.py runs
the real one where there is a PC build.
"""

import json
import queue
import shutil
import subprocess
import threading

import card
import devices
import fonts
import host
import local
import scaffold

SCRIPT = local.ROOT / "tools" / "game_maker" / "web" / "try-game.js"
CALL_S = 3                      # how long one call may take on a console
SHAPE_S = 60                    # no shape takes this long unless the game is stuck
NO_NODE = "Node was not found, so the game was not opened. Run setup again."


def node():
    return local.node() or shutil.which("node")


def area(size):
    """The part of a panel a game draws in, below the top bar: the console
    lays out at a whole scale of its canvas, and stretches the bar with it."""
    w, h = (int(n) for n in size.split("x"))
    cw, ch = devices.canvas()
    scale = max(1, min(w // cw, h // ch))
    w, h = w // scale, h // scale
    bar = int(30 * h / ch + 0.5)
    return w, h - bar, bar


def shapes(spec):
    """Each shape of console once, in the words of the page. Two that give a
    game the same area and are held the same way are one shape here."""
    out, seen = [], {}
    boards = sorted({s["size"] for s in host.shapes(spec) if s["how"] == "touch"},
                    key=lambda s: int(s.split("x")[0]))
    for s in host.shapes(spec):
        w, h, bar = area(s["size"])
        kind = {"touch": "touch", "keys": "board-keys", "tv": "tv"}.get(s["how"], "hand")
        if kind == "board-keys":
            continue                            # its touch shape has the same area
        same = (w, h, kind)
        if same in seen:
            seen[same]["devices"] += [d for d in s["devices"] if d not in seen[same]["devices"]]
            seen[same]["plays"] = seen[same]["plays"] or s["plays"]
            continue
        if kind == "touch":
            name = "Small board" if s["size"] == boards[0] else "Large board"
        elif kind == "tv":
            name = "Television, %sp" % s["size"].split("x")[1]
        else:
            name = "Handheld"
        seen[same] = {"key": s["key"], "name": name, "kind": kind, "w": w, "h": h, "bar": bar,
                      "how": "touch" if kind == "touch" else "keys", "size": s["size"],
                      "devices": list(s["devices"]), "plays": s["plays"], "lacks": s["lacks"]}
        out.append(seen[same])
    return out


def checks_path(game_id):
    """The checks a person kept for their game, beside its source: they go
    where the game goes."""
    return scaffold.source_dir(game_id) / "checks.json"


def load_checks(game_id):
    try:
        got = json.loads(checks_path(game_id).read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return []
    return clean_checks(got.get("checks") if isinstance(got, dict) else None)


MOST_CHECKS, MOST_PRESSES = 20, 200


def clean_checks(rows):
    """Only what a check may hold, whoever wrote the file: it comes from the
    page or from somebody else's game."""
    out = []
    for row in rows if isinstance(rows, list) else []:
        try:
            presses = [{"after": max(0, min(int(p["after"]), 3000)), "on": str(p["on"])[:64],
                        "x": min(1.0, max(0.0, float(p["x"]))), "y": min(1.0, max(0.0, float(p["y"])))}
                       for p in row["presses"][:MOST_PRESSES]]
            check = {"say": " ".join(str(row["say"]).split())[:100],
                     "seed": abs(int(row["seed"])) % 2 ** 31, "presses": presses,
                     "after": max(0, min(int(row.get("after", 0)), 3000)),
                     "sees": [str(w)[:64] for w in row["sees"][:8]]}
        except (KeyError, TypeError, ValueError, OverflowError):
            continue
        if check["say"]:
            out.append(check)
    return out[:MOST_CHECKS]


def save_checks(game_id, rows):
    path = checks_path(game_id)
    rows = clean_checks(rows)
    if rows:
        local.write_text(path, json.dumps({"checks": rows}, indent=1) + "\n")
    elif path.exists():
        path.unlink()
    return rows


def add_check(game_id, row):
    """One more check kept with the game; all of them."""
    new, had = clean_checks([row]), load_checks(game_id)
    if not new:
        raise ValueError("That is not a check.")
    if len(had) >= MOST_CHECKS:
        raise ValueError("A game keeps %d checks. Take one away first." % MOST_CHECKS)
    return had if new[0] in had else save_checks(game_id, had + new)


def drop_check(game_id, row):
    """One check less; one that is not there is gone already."""
    old = clean_checks([row])
    if not old:
        raise ValueError("That is not a check.")
    return save_checks(game_id, [c for c in load_checks(game_id) if c != old[0]])


def _lines(job, log):
    """try-game.js's lines, until it ends or a game does not come back."""
    proc = subprocess.Popen([str(node()), str(SCRIPT)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, text=True, encoding="utf-8", **local.no_window())
    said, q = [], queue.Queue()

    def read():
        for line in proc.stdout:
            q.put(line)
        q.put(None)
    threading.Thread(target=read, daemon=True).start()
    try:
        proc.stdin.write(json.dumps(job))
        proc.stdin.close()
        while True:
            try:
                line = q.get(timeout=SHAPE_S)
            except queue.Empty:
                said.append({"stuck": True})
                return said
            if line is None:
                break
            said.append(json.loads(line))
        if proc.wait(timeout=10) != 0:
            log(proc.stderr.read()[-1500:])
            said.append({"broken": True})
        return said
    finally:
        if proc.poll() is None:
            proc.kill()
        proc.wait()


def test(spec, log=lambda _l: None, only=None, pictures=None):
    """The built game on every shape (or only the first `only`), then the
    checks kept with it. Returns {"runs", "checks", "problems", "fault"}:
    `fault` is what kept it from being tried, which is not the game's doing."""
    gid = spec["id"]
    wasm = card.folder(gid) / "game.wasm"
    if not node():
        return {"runs": [], "checks": [], "problems": [], "fault": NO_NODE}
    rows = shapes(spec)
    asked = [s for s in rows if s["plays"]][:only]
    kept = load_checks(gid)
    if pictures:
        pictures.mkdir(parents=True, exist_ok=True)
    face = fonts.as_file()
    job = {"wasm": str(wasm), "fonts": str(face) if face else None, "checks": kept,
           "shapes": [{"key": s["key"], "w": s["w"], "h": s["h"], "how": s["how"],
                       "picture": str(pictures / (s["key"] + ".png")) if pictures else None}
                      for s in asked]}
    said = _lines(job, log)
    got = {r["key"]: r for r in said if "key" in r}
    results = {r["check"]: r["why"] for r in said if "check" in r}
    stuck = any(r.get("stuck") for r in said)
    if any(r.get("broken") for r in said):
        return {"runs": [], "checks": [], "problems": [],
                "fault": "The maker's own player stopped, which is a fault of the maker."}
    runs, problems = [], []
    for s in rows:
        run = dict(s, result="dimmed", problems=[], presses=0, answered=0)
        if s in asked:
            r = got.get(s["key"])
            if r is None:
                if not stuck:
                    continue
                stuck = False
                r = {"presses": 0, "answered": 0, "problems":
                     ["The game never came back from a loop. A console ends a game after %d "
                      "seconds." % CALL_S]}
            run.update(result="failed" if r["problems"] else "played", problems=r["problems"],
                       presses=r["presses"], answered=r["answered"])
        elif s["plays"]:
            continue
        runs.append(run)
        for p in run["problems"]:
            line = "%s (%dx%d): %s" % (s["name"], s["w"], s["h"], p)
            problems.append(line)
    outcomes = []
    for i, c in enumerate(kept):
        why = results[i] if i in results else "It was not reached, because the game stopped before it."
        outcomes.append({"say": c["say"], "ok": why is None, "why": why})
        if why:
            problems.append('The check "%s" no longer holds: %s' % (c["say"], why))
    return {"runs": runs, "checks": outcomes, "problems": problems, "fault": None}
