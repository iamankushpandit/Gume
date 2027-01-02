# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Everything a card game can ask of the console is written down whole.

A game from a card has its own memory and its own folder, and asks for the
rest through the calls in src/wasm/CardCalls.cpp. What that file leaves out
is not allowed, so a call added there without saying what it is must fail
here:

  - every call has a kind (CardCalls::Kind), and the same one in
    docs/CARD-GAME-CALLS.md, which says in plain words what the game asks,
    what the console does and what comes back;
  - every number that is a place in the game is written with how much lies
    there and which way the bytes go, as wasm/braino.h declares it: nothing
    but whole numbers and such places may pass;
  - words go only to the calls that show or note them, so that no call can be
    handed the name of a file;
  - no structure a game is given has letters in it, and the calls give a game
    neither who a console nearby is nor what it is called;
  - no call is named after something a game is never given;
  - the files the calls are in include nothing of the console's storage, nor
    its game surface, which has a player's scores and saved games in it:
    src/wasm/CardDoor.h is all of the console they have.

What those files may include and ask the console for is held, name by name,
by check_privacy.py. The checker tries itself on made-up calls every time.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KINDS = ("Draw", "Input", "OwnFiles", "Feedback", "Nearby", "AboutTheConsole", "Bench")
DOC = "docs/CARD-GAME-CALLS.md"
CALL_FILES = ("CardCalls.cpp", "CardCalls.h", "WasmDraw.cpp", "WasmPlay.cpp")
STORAGE = re.compile(r'#\s*include\s*[<"](?:hal/Board\w*\.h|Preferences\.h|nvs\w*\.h|hal/DataFiles\.h|'
                     r'hal/SecretStore\.h|engine/Game\.h)[>"]')
# The structures wasm/braino.h lays out, in bytes.
SIZES = {"braino_rect": 12, "braino_shape": 12, "braino_touch": 12, "braino_seat": 8, "braino_turn": 8,
         "uint16_t": 2, "char": 1, "void": 1}
WORDS_TAKEN = {"text", "log", "mark"}
NEVER = {"name", "names", "path", "folder", "level", "setting", "settings", "language", "theme", "profile", "player",
         "wifi", "ssid", "network", "date", "clock", "time", "zone", "nvs", "pin", "location"}
ONE = re.compile(r"i|[rw](\d+)(?:#<(\d+)|(@))?")


def rows(text: str) -> list[dict]:
    table = re.search(r"const\s+Link\s+CALLS\[\]\s*=\s*\{(.*?)\};", text, re.S)
    found = []
    for m in re.finditer(r'\{\s*"(\w+)"\s*,\s*"([^"]*)"\s*,\s*&[\w:]+\s*(?:,\s*([\w:]+)\s*(?:,\s*-?\d+\s*)?)?\}', table.group(1) if table else ""):
        found.append({"name": m[1], "shape": m[2], "kind": (m[3] or "").split("::")[-1]})
    return found


def declared(text: str) -> dict[str, list[tuple[str, str]]]:
    """name -> [(type, parameter name)] from wasm/braino.h."""
    calls = {}
    for m in re.finditer(r'BRAINO_IMPORT\("(\w+)"\)\s*[\w ]+?\bbraino_\w+\(([^)]*)\)', text):
        given = [] if m[2].strip() in ("", "void") else [re.sub(r"\s+", " ", p).strip() for p in m[2].split(",")]
        calls[m[1]] = [(p[:p.rfind(re.split(r"[ *]", p)[-1])].strip(), re.split(r"[ *]", p)[-1]) for p in given]
    return calls


def pieces(shape: str) -> list[tuple[str, str]] | None:
    """Each number of a shape, as (letter, how much), or None if it is none."""
    m = re.fullmatch(r"[vi]\((.*)\)", shape)
    if not m:
        return None
    out, at = [], 0
    while at < len(m[1]):
        one = ONE.match(m[1], at)
        if not one:
            return None
        if one[0] == "i":
            out.append(("i", ""))
        else:
            if one[3] and [p[0] for p in out[-2:]] != ["i", "i"]:
                return None
            out.append((one[0][0], one[1]))
            if one[2]:
                out.append(("#", one[2]))
        at = one.end()
    return out


def wrong_with(row: dict, given: list[tuple[str, str]] | None, said: dict[str, str]) -> list[str]:
    name, problems = row["name"], []
    if row["kind"] not in KINDS:
        problems.append("has no kind" if not row["kind"] else f"is of the kind {row['kind']}, which is none of them")
    elif said.get(name) is None:
        problems.append(f"is not in {DOC}")
    elif said[name] != row["kind"]:
        problems.append(f"is {row['kind']} in the table and {said[name]} in {DOC}")
    for word in sorted(set(name.split("_")) & NEVER):
        problems.append(f"is named after something a game is never given ({word})")
    shape = pieces(row["shape"])
    if shape is None:
        problems.append(f'has the shape "{row["shape"]}": a place is written with how much lies there, '
                        "and nothing but numbers and places may pass")
        return problems
    if given is None:
        problems.append("is not declared in wasm/braino.h")
        return problems
    if len(given) != len(shape):
        problems.append(f"takes {len(shape)} numbers in the table and {len(given)} in wasm/braino.h")
        return problems
    for (letter, much), (kind, called) in zip(shape, given):
        if "*" not in kind:
            if letter in "rw":
                problems.append(f"calls `{called}` a place, and wasm/braino.h a number")
            elif kind != "int32_t":
                problems.append(f"passes `{called}` as {kind}: whole numbers and places only")
            continue
        base = kind.replace("const", "").replace("*", "").strip()
        if letter not in "rw":
            problems.append(f"hands over the place `{called}` as a bare number")
        elif (letter == "r") != ("const" in kind):
            problems.append(f"has the bytes at `{called}` going the other way than wasm/braino.h")
        elif base not in SIZES:
            problems.append(f"passes a {base}, whose size this checker does not know")
        elif SIZES[base] != int(much):
            problems.append(f"says {much} bytes at `{called}`, and a {base} is {SIZES[base]}")
        elif base == "char" and letter == "r" and much == "1" and name not in WORDS_TAKEN:
            problems.append(f"is handed words at `{called}`: a game names no file and no thing of the console's")
    return problems


def who_is_told(given: str) -> bool:
    """Whether a line hands a game a console's characters or its name."""
    return bool(re.search(r"\bchar\b(?!\s*\*>)|idOf|deviceId|partner|SelfId|consoleName|peerName|\bname\b", given))


TRIED = (
    ({"name": "wave", "shape": "v(ii)", "kind": "Draw"}, [("int32_t", "x"), ("int32_t", "y")], False),
    ({"name": "wave", "shape": "v(ii)", "kind": ""}, [("int32_t", "x"), ("int32_t", "y")], True),
    ({"name": "wave", "shape": "v(ii)", "kind": "Other"}, [("int32_t", "x"), ("int32_t", "y")], True),
    ({"name": "wave", "shape": "v(ri)", "kind": "Draw"}, [("const void*", "p"), ("int32_t", "n")], True),
    ({"name": "wave", "shape": "v(ii)", "kind": "Draw"}, [("const void*", "p"), ("int32_t", "n")], True),
    ({"name": "wave", "shape": "v(r1#<9)", "kind": "Draw"}, [("const void*", "p"), ("int32_t", "n")], False),
    ({"name": "wave", "shape": "v(w1#<9)", "kind": "Draw"}, [("const void*", "p"), ("int32_t", "n")], True),
    ({"name": "wave", "shape": "v(r1#<9)", "kind": "Draw"}, [("const char*", "file"), ("int32_t", "n")], True),
    ({"name": "wave", "shape": "v(r2@)", "kind": "Draw"}, [("const uint16_t*", "p")], True),
    ({"name": "player_name", "shape": "i()", "kind": "Draw"}, [], True),
    ({"name": "wave", "shape": "v(i)", "kind": "Draw"}, [("void (*)", "back")], True),
)


def main() -> int:
    problems = []
    folder = ROOT / "src" / "wasm"
    table = rows((folder / "CardCalls.cpp").read_text(encoding="utf-8"))
    header = declared((ROOT / "wasm" / "braino.h").read_text(encoding="utf-8"))
    doc = (ROOT / DOC).read_text(encoding="utf-8") if (ROOT / DOC).exists() else ""
    said: dict[str, str] = {}
    for line in re.findall(r"^\| `[^\n]*$", doc, re.M):
        cells = [c.strip() for c in line.strip("|").split("|")]
        if len(cells) != 5 or not all(cells):
            problems.append(f"{DOC}: a line of the list is not whole: {line[:60]}")
            continue
        for name in re.findall(r"`(\w+)`", cells[0]):
            if name in said:
                problems.append(f"{DOC}: `{name}` is in the list twice")
            said[name] = cells[1]
    if not table:
        problems.append("src/wasm/CardCalls.cpp has no table of calls this can read")
    for row in table:
        problems += [f"the call `{row['name']}` {what}" for what in wrong_with(row, header.get(row["name"]), said)]
    for name in sorted(set(said) - {r["name"] for r in table}):
        problems.append(f"{DOC} lists `{name}`, and there is no such call")
    for name in CALL_FILES:
        for number, line in enumerate((folder / name).read_text(encoding="utf-8").splitlines(), 1):
            if STORAGE.search(line):
                problems.append(f"src/wasm/{name}:{number}: a card game's calls include {line.split()[-1]}")
    for layout in re.findall(r"typedef struct \{(.*?)\}", (ROOT / "wasm" / "braino.h").read_text(encoding="utf-8"), re.S):
        if re.search(r"\bchar\b", layout):
            problems.append("wasm/braino.h gives a game a structure with letters in it")
    play = (folder / "WasmPlay.cpp").read_text(encoding="utf-8")
    for given in re.findall(r"\b(?:game|g)\.(?:write|memory)\([^;]*;|struct Guest\w+ \{.*?\};", play, re.S):
        if who_is_told(given):
            problems.append("src/wasm/WasmPlay.cpp gives a game who a console is: " + " ".join(given.split())[:70])
    for given, refused in (("g.write(out, run.seats.idOf(a[0]), 4);", True), ("g.write(out, &seat, sizeof(seat));", False),
                           ("struct GuestSeat { char id[4]; };", True), ("struct GuestSeat { uint8_t seat; };", False)):
        if who_is_told(given) != refused:
            problems.append(f"this checker does not hold {given}")
    for row, given, refused in TRIED:
        if bool(wrong_with(row, given, {row["name"]: row["kind"]})) != refused:
            problems.append(f"this checker no longer {'refuses' if refused else 'takes'} {row}")
    for p in problems:
        print("FAIL:", p)
    if not problems:
        print(f"Card game calls: {len(table)}, each with its kind, its places and its words.")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
