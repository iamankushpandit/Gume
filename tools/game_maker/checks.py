# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A game's checks, in words a young game maker can read.

Two kinds. The game's own -- it compiles into a card game the console will
load, and the PC build did what its listing says on every shape of console --
are run by card.py and host.py. The repository's are every tools/check_*.py,
found by name as CI finds them, so a new checker is shown from the day it is
added; this file only says, for the ones it knows, what passing means for
somebody who added one folder under wasm/. One it does not know is still run
and shown by its file name.

A game from a card changes nothing in the console itself, so the firmware's
own tests (tools/run_host_tests.py) are not part of a game's checks.
"""

import hashlib

import local

ROOT = local.ROOT

PLAIN = {
    "build": ("Your game compiles into a card game",
              "only the console's own calls, an init and a frame, and inside the size and "
              "memory a console gives a game"),
    "player": ("It opens and answers on every shape of console",
               "in the game maker's own player, which draws what a console draws"),
    "kept": ("The checks you kept still hold", "what you pressed once, pressed again"),
    "shapes": ("Every shape of console does what your game's listing says",
               "the PC build plays it at every panel size, and shows it dimmed on a console "
               "that lacks something it needs"),
    "check_licenses.py": ("Every file says who made it and how it can be shared",
                          "the GPL notice at the top of your game's C file and build script"),
    "check_identifiers.py": ("Nothing that identifies a device or a person is in the files",
                             "no hardware (MAC) addresses or internet addresses"),
    "check_catalog.py": ("The built-in games are as they were", ""),
    "check_game_libs.py": ("The built-in games' files are as they were", ""),
    "check_frame_rules.py": ("The console's own code is as it was", ""),
    "check_docs.py": ("The README still describes the console", ""),
    "check_privacy.py": ("The console still sends nothing new over the internet",
                         "a game from a card has no call that reaches it"),
    "check_platforms.py": ("The console's code still builds for every platform", ""),
    "check_contrast.py": ("Every colour theme is still readable", ""),
    "check_boards.py": ("Every board is still described correctly", ""),
    "check_lang.py": ("The translations still fit", ""),
    "check_type.py": ("The console's text sizes are as they were", ""),
    "check_about.py": ("The project's page on GitHub is still described correctly",
                       "this one asks GitHub, so it does not pass without the internet"),
    "check_animations.py": ("The website's animations are as they were", ""),
    "check_card_inputs.py": ("The handheld's system image is still built from the right files", ""),
}


# What an installed copy (local.INSTALLED) runs besides the game's own:
# the checks that read the game's files. The others check the console's own
# code and documents, which the copy leaves as the release had them; some
# need git, which the copy has none of, and check_about.py asks GitHub, and
# the game maker reaches the internet for nothing but its first download.
# They all run on GitHub when the game is sent, as for every pull request.
INSTALLED_CHECKS = ("check_identifiers.py", "check_licenses.py")
AT_SENDING = {"name": "at-sending", "title": "Every other check of the repository",
              "detail": "runs on GitHub when you send the game: they check the console's own "
                        "code and documents, which the game maker left as the release had them"}


def checkers():
    found = sorted(p.name for p in (ROOT / "tools").glob("check_*.py"))
    return [n for n in found if n in INSTALLED_CHECKS] if local.INSTALLED else found


def describe(name):
    title, detail = PLAIN.get(name, ("Another repository check", ""))
    return {"name": name, "title": title, "detail": detail}


def listed():
    """Every check a game goes through, in the order they run."""
    return [describe(n) for n in ("build", "player", "kept", "shapes")] + [describe(n) for n in checkers()] \
        + ([dict(AT_SENDING)] if local.INSTALLED else [])


def run_python_check(name, log):
    """A check runs on this computer's Python, as the maker's own PC."""
    code, out = local.run_tool(name, [], log, timeout=600)
    return code == 0, out


def run_player(spec, log):
    """[player, kept]: the game in the maker's own player."""
    import player
    tried = player.test(spec, log)
    if tried["fault"]:
        return [dict(describe(n), ok=None, output=tried["fault"]) for n in ("player", "kept")]
    lines = ["%s: %s" % (r["name"], " ".join(r["problems"]) or r["result"]) for r in tried["runs"]]
    kept = ["%s: %s" % (c["say"], c["why"] or "holds") for c in tried["checks"]]
    return [dict(describe("player"), output="\n".join(lines),
                 ok=not any(r["problems"] for r in tried["runs"])),
            dict(describe("kept"), output="\n".join(kept) or "None are kept with this game.",
                 ok=all(c["ok"] for c in tried["checks"]))]


def run_game(spec, log):
    """The game's own checks: [build, player, kept, shapes]."""
    import card
    import host
    import scaffold
    problems, _dest = card.build(spec, scaffold.source_path(spec["id"]), log)
    results = [dict(describe("build"), ok=not problems, output="\n".join(problems))]
    if problems:
        results += [dict(describe(n), ok=False, output="Not tried: the game did not build.")
                    for n in ("player", "kept", "shapes")]
        return results
    results += run_player(spec, log)
    tried = host.test(spec, log)
    lines = []
    for r in tried["runs"]:
        lines.append("%s: %s" % (r["name"], r["result"]))
        lines += ["  " + line for line in host.describe(r)]
    lines += host.report(tried)
    if tried["faults"] == [host.NO_PROGRAM] and not tried["problems"]:
        # Nothing here can open a game: no fault of the game, and nobody could
        # ever send one from such a computer if it counted as one. It is not
        # said to have passed either (submit.py puts it into the request).
        results.append(dict(describe("shapes"), ok=None, runs=[], output=host.NO_PROGRAM))
        return results
    results.append(dict(describe("shapes"), output="\n".join(lines), runs=tried["runs"],
                        ok=bool(tried["runs"]) and not tried["problems"] and not tried["faults"]))
    return results


def failed(results):
    """The checks that said no. `ok` is None for one this computer cannot run."""
    return [r for r in results if r["ok"] is False]


def print_of(game_id):
    """What the checks were run on: the game's source and its listing. Results
    kept with another print are of a game that has changed since."""
    import scaffold
    folder, h = scaffold.source_dir(game_id), hashlib.sha256()
    for path in sorted(folder.iterdir()):
        if path.is_file() and path.suffix != ".wasm":
            h.update(path.name.encode("utf-8") + b"\0" + path.read_bytes() + b"\0")
    return h.hexdigest()


def run_all(log, spec=None, on_result=None):
    results = run_game(spec, log) if spec else []
    for r in results:
        if on_result:
            on_result(r)
    for name in checkers():
        ok, out = run_python_check(name, log)
        r = dict(describe(name), ok=ok, output=_tail(out))
        results.append(r)
        if on_result:
            on_result(r)
    return results


def _tail(text, lines=25):
    return "\n".join(text.splitlines()[-lines:])
