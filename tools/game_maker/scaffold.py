# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A new game's three files, written by rule; nothing of the firmware is touched.

A game the maker makes is a game from a card: a WebAssembly file a console
runs from a microSD card (README, "Games from a card"). It is not added to
the firmware, so there is no registry, launcher index, game count or README
table to edit -- the console finds the game in the card's `apps` folder and
makes its tile itself. What a game needs written is small, and all of it is
its own:

    wasm/<id>/<id>.c       the game: C against wasm/braino.h, from templates/
    wasm/<id>/build.sh     how to compile it without the maker
    wasm/<id>/game.txt     its listing: name, words, and what it needs

The model writes only the .c file. The listing is the tool's: it is written
from what the maker answered before the game existed -- what the game needs
of a console comes first, because that decides where it will be played
(needs.py) -- and card.py adds the two lines only a built game can state.
"""

import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TOOLS = ROOT / "tools"
sys.path.insert(0, str(TOOLS))
sys.path.insert(0, str(HERE))

import app_registry_parser  # noqa: E402
import card                 # noqa: E402
import local                # noqa: E402
import needs as needs_mod   # noqa: E402

TEMPLATES = HERE / "templates"
WORK = ROOT / ".game-maker"
# The launcher draws a blurb in a row about 46 letters wide (root CLAUDE.md,
# "Adding a game or an app"); the listing's own field is longer.
BLURB_SHOWN = 46


class ScaffoldError(Exception):
    pass


def game_id_of(title):
    """The id a title gives: its letters and digits, lower case, cut to the
    listing's length. It names the game's folder on the card."""
    return re.sub(r"[^a-z0-9]", "", title.lower())[:card.limits()["id_max"]]


def taken_ids():
    """Ids a card game may not have: a game already in the firmware keeps its
    players' levels and visibility under its id, so a console refuses a card
    game with the same one (src/wasm/WasmShelf.cpp)."""
    ids = {a.id for a in app_registry_parser.playable_apps()}
    ids |= {a.id for a in app_registry_parser.system_apps()}
    return ids | {"wasm", "expansions"}


def source_dir(game_id):
    return ROOT / "wasm" / game_id


def source_path(game_id):
    return source_dir(game_id) / ("%s.c" % game_id)


# What Windows, and a card read there, has for something else.
NOT_FOLDERS = {"con", "prn", "aux", "nul"} | {w + str(n) for w in ("com", "lpt") for n in range(1, 10)}


def versions_left(game_id):
    """True while this computer keeps versions of a game of that name, though
    its folder has gone: git put it away with its branch, say. They are
    somebody's work, so the name is not free."""
    return any((state_dir(game_id) / "versions").glob("*"))


def _plain(text):
    return all(32 <= ord(c) < 127 for c in text)


def validate(spec, new=True):
    """Problems with a game's names, words and needs, in plain sentences."""
    lim, problems = card.limits(), []
    title = spec.get("title", "").strip()
    if not title or len(title) > lim["title_max"]:
        problems.append("The title must be 1 to %d characters." % lim["title_max"])
    sub = spec.get("subtitle", "").strip()
    if not sub.endswith(".") or len(sub) > lim["subtitle_max"]:
        problems.append("The subtitle must be a short sentence ending in a full stop "
                        "(at most %d characters), like \"Catch the stars.\"" % lim["subtitle_max"])
    blurb = spec.get("blurb", "").strip()
    longest = min(BLURB_SHOWN, lim["blurb_max"])
    if not blurb or len(blurb) > longest:
        problems.append("The one-line description must be 1 to %d characters." % longest)
    for label, text in (("title", title), ("subtitle", sub), ("description", blurb)):
        if not _plain(text) or "=" in text or "#" in text:
            problems.append("The %s may use plain letters, digits and punctuation only "
                            "(no accents, '=' or '#'): a game's own words are drawn in the "
                            "console's small fonts." % label)
    if any(c in title for c in "\"$`\\%"):
        problems.append("The title may not hold \", $, `, \\ or %: it is written into the command "
                        "that sends a game.")
    if not spec.get("idea", "").strip():
        problems.append("Say what the game is, in a sentence or two.")
    try:
        needs_mod.split(list(spec.get("needs", [])) + list(spec.get("better_with", [])))
    except needs_mod.NeedsError as e:
        problems.append(str(e))
    if title:
        gid = game_id_of(title)
        if not gid:
            problems.append("The title needs at least one letter or digit.")
        elif gid in taken_ids():
            problems.append("Braino! already has a game called '%s', and a console refuses a "
                            "card game with the same name. Pick another title." % gid)
        elif gid in NOT_FOLDERS:
            problems.append("Windows keeps the name '%s' for itself. Pick another title." % gid)
        elif new and source_dir(gid).exists():
            problems.append("wasm/%s/ already exists. Pick another title." % gid)
        elif new and versions_left(gid):
            problems.append("The versions of an earlier game called '%s' are still kept here. "
                            "Pick another title." % gid)
    return problems


def with_notice(rel, text):
    """The file with its licence notice first -- check_licenses.py's own
    wording, so the two cannot drift. A model that drops it gets it back."""
    import check_licenses
    if "SPDX-License-Identifier" in text[:600]:
        return text
    head = check_licenses.header_for(check_licenses.style_ext(rel))
    if text.startswith("#!"):
        first, rest = text.split("\n", 1)
        return first + "\n" + head + "\n" + rest.lstrip("\n")
    return head + "\n" + text.lstrip("\n")


def without_notice(text):
    """A source file as the model is shown it: no licence notice (put back
    word for word afterwards), so a slow computer reads fewer tokens."""
    return re.sub(r"\A(?://[^\n]*\n)+\n?", "", text)


def fill(template, values):
    out = template
    for k, v in values.items():
        out = out.replace("{{%s}}" % k, str(v))
    left = re.findall(r"\{\{[A-Z_]+\}\}", out)
    if left:
        raise ScaffoldError("template left %s unfilled" % ", ".join(sorted(set(left))))
    return out


def c_string(s):
    return s.replace("\\", "\\\\").replace('"', '\\"')


def complete(spec):
    """The spec with its id, and its needs split into what it cannot be
    played without and what it is only better with."""
    need, better = needs_mod.split(list(spec.get("needs", [])) + list(spec.get("better_with", [])))
    return dict(spec, id=game_id_of(spec["title"]), needs=need, better_with=better,
                title=spec["title"].strip(), subtitle=spec["subtitle"].strip(),
                blurb=spec["blurb"].strip())


def write_listing(spec):
    """wasm/<id>/game.txt, from the spec: the copy kept beside the source."""
    rel = "wasm/%s/game.txt" % spec["id"]
    (ROOT / rel).write_text(with_notice(rel, card.listing_text(spec)), encoding="utf-8", newline="\n")
    return rel


def _flag_lines():
    """card.FLAGS as build.sh lays them out: the compiler's, then the
    linker's two to a line."""
    plain = [f for f in card.FLAGS if not f.startswith("-Wl,")]
    linker = [f for f in card.FLAGS if f.startswith("-Wl,")]
    return [" ".join(plain)] + [" ".join(linker[i:i + 2]) for i in range(0, len(linker), 2)]


def free_title(title):
    """The title, with a number after it when the game would clash with one
    that is here or in the firmware."""
    most, n, tried = card.limits()["title_max"], 1, title
    while title and (game_id_of(tried) in taken_ids() or source_dir(game_id_of(tried)).exists()
                     or versions_left(game_id_of(tried))):
        n += 1
        tail = " %d" % n
        # The number has to reach the id, which is cut to its own length.
        keep = min(most - len(tail), len(title))
        while keep > 1 and not game_id_of(title[:keep] + tail).endswith(str(n)):
            keep -= 1
        tried = title[:keep].rstrip() + tail
    return tried


EXAMPLES = HERE / "examples"


def examples():
    """The games that work and are there to be changed: [{id, title, ...}]."""
    out = []
    for path in sorted(EXAMPLES.glob("*/example.json")):
        out.append(dict(json.loads(path.read_text(encoding="utf-8")), id=path.parent.name))
    return sorted(out, key=lambda e: e["place"])


def from_example(example_id, log=print):
    """A new game that starts as one of the examples."""
    e = next((e for e in examples() if e["id"] == example_id), None)
    if e is None:
        raise ScaffoldError("There is no example called '%s'." % example_id)
    spec = {k: e[k] for k in ("title", "subtitle", "blurb", "idea", "needs")}
    spec["title"] = free_title(e["title"])
    source = TEMPLATES / "game.c.tmpl" if e.get("template") else EXAMPLES / example_id / "game.c"
    text = fill(without_notice(source.read_text(encoding="utf-8")),
                {"TITLE": c_string(spec["title"]), "BLURB": spec["blurb"]})
    return create(spec, log, source=text)


def create(spec, log=print, source=None):
    """Scaffold a new game, with the starting game as its source or the one
    given. Returns (the completed spec, the files written)."""
    problems = validate(spec)
    if problems:
        raise ScaffoldError("\n".join(problems))
    spec = complete(spec)
    gid = spec["id"]
    ours = [source_dir(gid)] + ([] if state_dir(gid).exists() else [state_dir(gid)])
    source_dir(gid).mkdir(parents=True)
    try:
        return _create(spec, log, source)
    except BaseException:       # Stop, a full disk: half a game is not left behind
        for path in ours:       # and nothing that was here before it is taken away
            shutil.rmtree(path, ignore_errors=True)
        raise


def _create(spec, log, source):
    gid = spec["id"]
    values = {"ID": gid, "TITLE": c_string(spec["title"]), "BLURB": spec["blurb"],
              "FLAGS": " \\\n  ".join(_flag_lines())}
    written = []
    for rel, template in (("wasm/%s/%s.c" % (gid, gid), "game.c.tmpl"),
                          # No #! line: it is run as `sh build.sh`, and a file sent
                          # from GitHub's own page cannot be made executable, which
                          # check_scripts.py asks of every file that has one.
                          ("wasm/%s/build.sh" % gid, "build.sh.tmpl")):
        body = source if source and rel.endswith(".c") else fill((TEMPLATES / template).read_text(encoding="utf-8"), values)
        (ROOT / rel).write_text(with_notice(rel, body), encoding="utf-8", newline="\n")
        written.append(rel)
        log("  wrote %s" % rel)
    written.append(write_listing(spec))
    log("  wrote %s" % written[-1])
    save_spec(dict(spec, changed=written))
    return spec, written


def remove(game_id, log=print):
    """Take a game the maker made out of the tree: its folder under wasm/,
    its card folder and the maker's notes. Only a game the maker scaffolded
    here (it has a spec) is ever removed."""
    if not (state_dir(game_id) / "spec.json").exists():
        raise ScaffoldError("'%s' was not made here, so it is not the maker's to remove." % game_id)
    (state_dir(game_id) / "spec.json").unlink()     # so that half a game is never listed
    for path in (source_dir(game_id), card.folder(game_id), state_dir(game_id)):
        if path.exists():
            shutil.rmtree(path)
            log("  removed %s" % path.relative_to(ROOT).as_posix())


def state_dir(game_id):
    return WORK / "games" / game_id


def save_spec(spec):
    local.write_text(state_dir(spec["id"]) / "spec.json", json.dumps(spec, indent=1))


def spec_from_listing(game_id):
    """A game's spec read back from wasm/<id>/game.txt: what somebody has who
    was given the game's folder and not the maker's notes -- a reviewer, say."""
    path = source_dir(game_id) / "game.txt"
    if not path.exists():
        raise FileNotFoundError("There is no game called '%s' here (no %s)."
                                % (game_id, path.relative_to(ROOT).as_posix()))
    got = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        key, eq, value = line.partition("=")
        if eq and not line.lstrip().startswith("#"):
            got[key.strip()] = value.strip()
    return {"id": game_id, "title": got.get("title", game_id), "subtitle": got.get("subtitle", ""),
            "blurb": got.get("blurb", ""), "idea": "", "needs": got.get("needs", "").split(),
            "better_with": got.get("better-with", "").split()}


def load_spec(game_id):
    """The maker's notes for a game it made here; else the game's own listing."""
    try:
        spec = json.loads((state_dir(game_id) / "spec.json").read_text(encoding="utf-8"))
        if spec["id"] == game_id and all(isinstance(spec[k], str) for k in ("title", "subtitle", "blurb")):
            return spec
    except (OSError, ValueError, KeyError, TypeError):
        pass                    # no notes, or damaged ones: the listing says what matters
    return spec_from_listing(game_id)


def made_games():
    """Games this tree has scaffolded and not removed: [(id, spec)]."""
    out = []
    for path in sorted((WORK / "games").glob("*/spec.json")):
        gid = path.parent.name
        try:
            if source_path(gid).exists():
                out.append((gid, load_spec(gid)))
        except (OSError, ValueError):
            continue            # one game that cannot be read keeps nobody from the others
    return out
