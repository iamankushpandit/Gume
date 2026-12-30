# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The game maker without the page or the model: the same steps, typed.

    python tools/game_maker/cli.py needs [word ...]
        what a game can need, and which consoles play a game needing these
    python tools/game_maker/cli.py new --title "Tap Square" --subtitle "Tap the square." \
            --blurb "Tap the square before time runs out." --idea "..." [--needs word ...]
        scaffold wasm/<id>/ from the starting game
    python tools/game_maker/cli.py build <id>
        compile it, read the file, pack .game-maker/card/apps/<id>/
    python tools/game_maker/cli.py test <id>
        open it in the PC build on every shape of console (host.py); passes
        only where every shape did what the listing asks, and tells a game's
        problem apart from a test that could not be made
    python tools/game_maker/cli.py card <id> --to <folder>
        pack apps/<id>/ under <folder>: a card's top folder, say
    python tools/game_maker/cli.py remove <id>

For somebody writing a game's C file by hand, and for trying the tool's own
steps one at a time. The page (maker.py) calls the same functions.
"""

import argparse
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import card      # noqa: E402
import host      # noqa: E402
import local     # noqa: E402
import needs as needs_mod  # noqa: E402
import scaffold  # noqa: E402


def cmd_needs(args):
    if not args.words:
        print("What a game can need (say which with --needs):")
        for n in needs_mod.all_needs():
            print("  %-12s %s (%s)%s" % (n["word"], n["question"], n["example"],
                                         "  [never dims a game]" if n["extra"] else ""))
        print()
    res = needs_mod.who_plays(args.words)
    print("A game needing: %s" % (" ".join(res["needs"]) or "nothing but presses"))
    for row in res["kinds"] + res["consoles"]:
        print("  %-48s %s" % (row["name"], "plays it" if row["plays"]
                              else "shows it dimmed (no %s)" % ", ".join(row["lacks"]).lower()))
    return 0


def cmd_new(args):
    spec = {"title": args.title, "subtitle": args.subtitle, "blurb": args.blurb,
            "idea": args.idea, "needs": args.needs or []}
    problems = scaffold.validate(spec)
    if problems:
        print("\n".join(problems))
        return 1
    done, _files = scaffold.create(spec)
    print("Made '%s'. Its game is wasm/%s/%s.c." % (done["id"], done["id"], done["id"]))
    return 0


def cmd_build(args):
    spec = scaffold.load_spec(args.id)
    problems, dest = card.build(spec, scaffold.source_path(args.id), print)
    for p in problems:
        print(p)
    if dest:
        print("The card folder is %s" % dest)
    return 1 if problems else 0


def cmd_test(args):
    if args.program:
        os.environ["BRAINO_HOST_BIN"] = os.path.abspath(args.program)
    if args.out:            # everything this run makes, so that two can run at once
        local.WORK = Path(args.out).resolve()
        card.CARD = local.WORK / "card"
        host.RUNS, host.SHOTS = local.WORK / "runs", local.WORK / "preview"
    spec = scaffold.load_spec(args.id)
    problems, _dest = card.build(spec, scaffold.source_path(args.id))
    if problems:
        print("\n".join(problems))
        return 1
    result = host.test(spec, print)
    print("\n".join(host.report(result)))
    return 1 if result["problems"] or result["faults"] else 0


def cmd_card(args):
    spec = scaffold.load_spec(args.id)
    problems, dest = card.build(spec, scaffold.source_path(args.id), base=args.to)
    for p in problems:
        print(p)
    if dest:
        print("Wrote %s" % dest)
    return 1 if problems else 0


def cmd_remove(args):
    scaffold.remove(args.id)
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("needs")
    p.add_argument("words", nargs="*")
    p.set_defaults(fn=cmd_needs)
    p = sub.add_parser("new")
    for flag in ("--title", "--subtitle", "--blurb", "--idea"):
        p.add_argument(flag, required=True)
    p.add_argument("--needs", nargs="*")
    p.set_defaults(fn=cmd_new)
    for name, fn in (("build", cmd_build), ("test", cmd_test), ("remove", cmd_remove)):
        p = sub.add_parser(name)
        p.add_argument("id")
        if name == "test":
            p.add_argument("--program", help="the PC build to open it in, instead of the maker's own")
            p.add_argument("--out", help="a folder for everything the test makes, instead of .game-maker")
        p.set_defaults(fn=fn)
    p = sub.add_parser("card")
    p.add_argument("id")
    p.add_argument("--to", required=True)
    p.set_defaults(fn=cmd_card)
    args = ap.parse_args(argv)
    try:
        return args.fn(args)
    except (scaffold.ScaffoldError, card.CardError, needs_mod.NeedsError, FileNotFoundError) as e:
        print(e)
        return 1


if __name__ == "__main__":
    sys.exit(main())
