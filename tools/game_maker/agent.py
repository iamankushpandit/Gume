# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The loop: the model writes the game's one C file, the tool checks it.

The first round gives the model the brief, the idea, what the game may ask
of a console, and the C file of a small working game; it answers with the
whole file. Every round after that is a repair, and a repair is small
(patch.py): the problems, in the compiler's or the console's own words, with
only the lines they name, and the model answers with search-and-replace edits
rather than rewriting what already works. After each answer the tool:

  1. puts the licence notice back, so the model cannot drop the game's terms;
  2. reads the source for what a card game may not do (source_problems());
  3. compiles it to WebAssembly and reads the file it made (card.py): only
     the console's own calls, init and frame, inside the console's limits;
  4. packs the card folder, and -- where this computer has a PC build with
     card games -- opens the game in it and presses across its area, so a
     trap, a call that never returns or an empty screen is caught here. What
     goes wrong with that test rather than with the game (host.py, a fault) is
     told to the person and never to the model, which could only spoil a game
     that has nothing wrong with it.

The first round that passes wins. A round that fails puts its problems into
the next; after MAX_ROUNDS (four) the last file that built is put back, so
the game in the tree always builds. Nothing is sent anywhere but 127.0.0.1.

The console itself is never rebuilt: a game is a file on a card, so a round
costs the model's writing and about a second of compiling.
"""

import json
import os
import re
import shutil
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import card      # noqa: E402
import host      # noqa: E402
import local     # noqa: E402
import model     # noqa: E402
import needs as needs_mod  # noqa: E402
import patch     # noqa: E402
import player    # noqa: E402
import scaffold  # noqa: E402

ROOT = local.ROOT
MAX_ROUNDS = 4
# What each answer usually comes to, for the time estimate.
EXPECT_TOKENS = {"source": 2800, "repair": 450}


def parse_source(answer):
    """The C file out of the model's answer, or None."""
    best = None
    for block in re.findall(r"```[a-zA-Z+]*\n(.*?)```", answer, re.S):
        named = re.match(r"\s*//\s*FILE:\s*(\S+)\s*\n", block)
        body = block[named.end():] if named else block
        if 'BRAINO_EXPORT("frame")' in body and (best is None or len(body) > len(best)):
            best = body
    return best


DIRECTIVES = ("include", "define", "undef", "if", "ifdef", "ifndef", "elif", "else", "endif", "")


def _without_comments(text):
    """The source as the compiler's first steps leave it: joined lines joined,
    comments gone, and a string that looks like a comment kept."""
    joined = re.sub(r"(?:\\|\?\?/)[ \t]*\r?\n", "", text)
    return re.sub(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/',
                  lambda m: m.group(0) if m.group(0)[0] in "\"'" else " ", joined, flags=re.S)


def source_problems(text):
    """What a card game's source may not do, found before the compiler is
    asked: each is a sentence that says what to change."""
    out = []
    plain = _without_comments(text)
    for word, rest in re.findall(r"^\s*(?:#|%:|\?\?=)\s*(\w*)\s*(.*)$", plain, re.M):
        if word == "include" and rest.strip() != '"../braino.h"':
            out.append('`#include %s`: the only header there is on the console is '
                       '"../braino.h". There is no C library.' % rest.strip())
        elif word not in DIRECTIVES:
            out.append("`#%s` cannot be used in a card game. Only #define and #if and their "
                       "like can." % word)
    # Either could put a file of this computer into a game somebody gave away.
    if re.search(r"\b(asm|__asm|__asm__|_Pragma)\b", plain):
        out.append("A card game is written in C alone: it cannot hold assembler or a _Pragma.")
    for name in ("init", "frame"):
        if 'BRAINO_EXPORT("%s")' % name not in plain:
            out.append('The game must define `BRAINO_EXPORT("%s") void %s(%s)`.'
                       % (name, name, "int32_t now" if name == "frame" else "void"))
    return out


def _needs_line(spec):
    """What the model is told about the console the game must be playable
    on, from the listing the maker chose before the game existed."""
    asked = {n["word"]: n for n in needs_mod.all_needs()}
    have = [asked[w]["label"].lower() for w in spec.get("needs", [])]
    lack = [n["label"].lower() for w, n in asked.items()
            if w not in spec.get("needs", []) and not n["extra"]]
    line = ("The game's listing says it needs: %s. " % ", ".join(have)) if have else \
        "The game's listing says it needs nothing special of a console. "
    if lack:
        line += ("So it must be fully playable with single, unhurried presses on things it "
                 "draws, and must NOT depend on: %s." % ", ".join(lack))
    return line


def _first_message(spec, request, name, text):
    return (
        "The game: %s\n"
        "Title: %s. Subtitle: %s\n"
        "%s\n\n"
        "%s\n\n"
        "Here is the C file of a small working game. Rewrite it into the game above, "
        "following the brief. Keep its helpers where they are useful.\n\n"
        "```c\n// FILE: %s\n%s```\n\n"
        "Send the new whole %s now, in one ```c block starting // FILE: %s, and nothing else."
        % (spec.get("idea", spec["blurb"]), spec["title"], spec["subtitle"], _needs_line(spec),
           ("The change asked for: " + request) if request else "", name, text, name, name))


def _repair_message(problems, name, text):
    """The problems, and only the lines of the file they name (the whole
    file, shortened, when they name none)."""
    shown = "// FILE: %s (line numbers are for reading, not part of the file)\n%s" % (
        name, patch.excerpt(text, patch.named_lines(problems, name)))
    return (
        "That did not work yet. Fix exactly these problems and change nothing else:\n\n"
        "%s\n\n"
        "The lines concerned:\n\n```\n%s\n```\n\n"
        "Answer with edits only, never the whole file. Each edit is:\n\n"
        "// FILE: %s\n<<<<<<< SEARCH\n<the lines as they are now, copied exactly, without "
        "the numbers>\n=======\n<the lines as they should be>\n>>>>>>> REPLACE\n\n"
        "Keep each SEARCH short: just the lines that change and one either side."
        % ("\n\n".join(problems), shown, name))


def check(spec, log, tell=lambda *_a: None):
    """Everything the tool does to an answer once it is on disk. Returns
    (problems, built, untried): what the model has to mend; whether the game
    at least compiled into a card folder; and, where the game was not tried
    in a console through no fault of its own, why."""
    path = scaffold.source_path(spec["id"])
    problems = source_problems(path.read_text(encoding="utf-8"))
    if problems:
        return problems, False, None
    tell("build")
    log("Compiling it to WebAssembly...")
    problems, dest = card.build(spec, path, lambda _l: None)
    if problems:
        log("  " + problems[0].splitlines()[0])
        return problems, False, None
    tell("try")
    log("  built. Opening it on every shape of console and pressing it...")
    tried = player.test(spec, log, pictures=pictures(spec["id"]))
    # The checks a person kept are not in this list: a change may be meant to
    # end one, and only they can say so. make() hands them on.
    problems = list(dict.fromkeys(p for r in tried["runs"] for p in r["problems"]))
    for p in problems:
        log("  " + p)
    if problems:
        return problems, True, None
    if not host.program():
        return [], True, tried["fault"]
    log("  Opening it in the PC build...")
    run = host.smoke(spec["id"], lambda _l: None)
    for p in run["problems"]:
        log("  " + p.splitlines()[0])
    if run["faults"]:
        log("  " + host.NOT_THE_GAME)
        for f in run["faults"]:
            log("  " + f.splitlines()[0])
    return run["problems"], True, " ".join(run["faults"]) or None


def pictures(game_id):
    """Where the last try left its pictures, one a shape."""
    return scaffold.state_dir(game_id) / "pictures"


def plain(problems):
    """What went wrong, for somebody who does not read C."""
    out = []
    for p in problems:
        first = p.splitlines()[0]
        if p.startswith("The compiler said"):
            out.append("What it wrote could not be built into a game.")
        elif p.startswith(("Your answer", "Some edits")):
            out.append("It answered with something that is not a game.")
        elif re.search(r"braino_|BRAINO_|`|__heap_base|C library|_Pragma", first):
            out.append("What it wrote asks for something no console has.")
        else:
            out.append(first)
    return list(dict.fromkeys(out))


def usual_seconds():
    """How long a change took on this computer lately; None before the first."""
    took = []
    for path in (local.WORK / "games").glob("*/rounds.json"):
        try:
            took += [(r["when"], r["seconds"]) for r in json.loads(path.read_text(encoding="utf-8"))
                     if r.get("ok")]
        except (OSError, ValueError, KeyError):
            continue
    took = sorted(s for _w, s in sorted(took)[-7:])
    if took:
        return took[len(took) // 2]
    return model.estimate(4000, EXPECT_TOKENS["source"])


def make(game_id, log, request=None, model_name=None, max_rounds=MAX_ROUNDS, tell=lambda *_a: None):
    """Have the model write (or change) a scaffolded game until it passes.

    Returns a dict: ok, rounds, seconds, model, opened (the last answer was
    opened in a console) or untried (why it was not), a record per round, and,
    when it did not pass, plain: why, for somebody who does not read C.
    tell(stage, done) hears "read", "write", "build" and "try" as they start.
    Stopped by the person, it puts the game back as it was and says stopped.
    """
    spec = scaffold.load_spec(game_id)
    path = scaffold.source_path(game_id)
    before = path.read_bytes()
    try:
        return _make(spec, path, log, request, model_name, max_rounds, tell)
    except local.Cancelled:
        path.write_bytes(before)
        card.build(spec, path, lambda _l: None)
        return {"ok": False, "stopped": True}


def _make(spec, path, log, request, model_name, max_rounds, tell):
    game_id = spec["id"]
    name = path.name
    if not model_name:
        model_name = model.choose(local.machine()["ram_gb"])
    brief = (HERE / "brief.md").read_text(encoding="utf-8").split("\n<!-- SPDX", 1)[0]
    state = scaffold.state_dir(game_id)
    good = state / "last-good.c"
    shutil.copy2(path, good)                # what the tree had: it built

    started = time.time()
    record = {"model": os.environ.get("BRAINO_MODEL") or model.MODELS[model_name]["title"],
              "rounds": [], "ok": False, "opened": False, "untried": None}
    problems = []
    first = model.estimate(4000, EXPECT_TOKENS["source"])
    if first:
        log("From this computer's last measured speeds, the first round should take about "
            "%s, and each repair about %s." % (model._minutes(first),
                                               model._minutes(model.estimate(1500, 450))))
    for rnd in range(1, max_rounds + 1):
        on_disk = path.read_text(encoding="utf-8")
        msg = (_first_message(spec, request, name, scaffold.without_notice(on_disk)) if rnd == 1
               else _repair_message(problems, name, on_disk))
        log("Round %d of %d: asking %s..." % (rnd, max_rounds, model.MODELS[model_name]["title"]))
        convo = [{"role": "system", "content": brief}, {"role": "user", "content": msg}]
        entry = {"round": rnd, "tokens": 0, "seconds": 0.0}
        tell("read")
        try:
            answer, stats = model.chat(model_name, convo, log, tell=lambda done: tell("write", done),
                                       expect_tokens=EXPECT_TOKENS["repair" if rnd > 1 else "source"])
        except Exception as e:  # noqa: BLE001 -- shown to the maker, in words
            log("The model could not be reached: %s" % e)
            record["error"] = "The model could not be reached: %s" % e
            break
        entry.update(tokens=stats["tokens"], seconds=stats["seconds"],
                     tokens_per_second=stats["tokens_per_second"])
        log("  wrote %d tokens in %.0f s (%.1f a second)" % (
            stats["tokens"], stats["seconds"], stats["tokens_per_second"]))

        (state / ("answer-%d.md" % rnd)).write_text(answer, encoding="utf-8")
        edits = patch.parse(answer) if rnd > 1 else []
        if edits:
            fixed, failed = patch.apply({name: on_disk}, edits)
            log("  %d edit%s, %d placed" % (len(edits), "" if len(edits) == 1 else "s",
                                           len(edits) - len(failed)))
            if failed:
                problems = (["Some edits could not be placed, so none were made. Copy each "
                             "SEARCH exactly from the lines shown.\n\n" + "\n\n".join(failed)]
                            + [p for p in problems if not p.startswith("Some edits")])
                entry["result"] = "edits did not match"
                record["rounds"].append(entry)
                continue
            source = fixed[name]
        else:
            source = parse_source(answer)
        if not source:
            problems = ["Your answer did not contain the game. Send the whole %s in one ```c "
                        "block starting // FILE: %s." % (name, name)] if rnd == 1 else \
                       ["Your answer held no edit that could be read. Use the SEARCH / REPLACE "
                        "form exactly."] + [p for p in problems if not p.startswith("Your answer")]
            entry["result"] = "answer had no file"
            log("  the answer did not hold the game; asking again")
            record["rounds"].append(entry)
            continue
        path.write_text(scaffold.with_notice(str(path), source), encoding="utf-8", newline="\n")

        problems, built, untried = check(spec, log, tell)
        record.update(opened=built and not untried, untried=untried)
        if built:
            shutil.copy2(path, good)
        entry["result"] = "passed" if not problems else problems[0].splitlines()[0][:200]
        record["rounds"].append(entry)
        if not problems:
            record["ok"] = True
            log("Round %d passed." % rnd)
            break

    if not record["ok"]:
        log("Putting back the last version that built.")
        shutil.copy2(good, path)
        card.build(spec, path, lambda _l: None)
        record["problems"] = problems
        record["plain"] = plain(problems)
    record["seconds"] = round(time.time() - started, 1)
    history = state / "rounds.json"
    past = json.loads(history.read_text(encoding="utf-8")) if history.exists() else []
    past.append(dict(record, when=time.strftime("%Y-%m-%d %H:%M"), request=request))
    history.write_text(json.dumps(past, indent=1), encoding="utf-8")
    return record
