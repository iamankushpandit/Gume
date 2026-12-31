# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Is this description a game?

schema.json says what may be written; this says what must be true besides, so
that what passes can be won or comes to an end, and everything in it does
something. Each fault is a sentence for the person who is making the game and,
where there is one plain way to settle it, the edits that would.

    faults(game)   every one, those that refuse first; [] is a game
    refuses(game)  only those a game may not have

    python -m describe.check <description.json>      (in tools/game_maker)

What is true of the whole game is here; what is true of one part (a quiz, a
board) is in check_parts.py.
"""

import json
import re
import sys

from . import check_parts, check_play, colours, letters, parts, pictures, shape
from .check_parts import Fault, same
from .words import PAGE, place, up

SHOWN = 28             # letters of one line of a page, with its live numbers
READ, SEEN = 4.5, 3.0  # WCAG's floors for words and for things

# Where a button may lead from each screen, and the button a screen cannot do
# without: where it may lead, and the one to add.
GOES = {"start": {"play", "home"}, "play": {"start", "again", "home"}, "right": {"play", "start", "home"},
        "wrong": {"play", "start", "home"}, "between": {"play", "start", "home"}, "end": {"again", "start", "home"},
        "lost": {"again", "start", "home"}}
AGAIN = ({"again", "start"}, {"label": "Again", "goes": "again"})
NEEDS = {"start": ({"play"}, {"label": "Start", "goes": "play"}), "end": AGAIN, "lost": AGAIN}
# What is not words for a player to read.
QUIET = {"picture", "a_picture", "b_picture", "glyph", "moves", "touch", "is", "steer", "hand", "guide", "order",
         "pattern", "rows", "ground"}


def strings(value, path=""):
    if isinstance(value, str):
        yield path, value
    elif isinstance(value, (list, dict)):
        for k, v in (enumerate(value) if isinstance(value, list) else value.items()):
            yield from strings(v, "%s/%s" % (path, k))


def shown(game):
    """(path, words) of everything a player reads."""
    for key in ("title", "subtitle", "blurb"):
        yield "/" + key, game[key]
    for i, page in enumerate(game["pages"]):
        yield from strings(page["words"], "/pages/%d/words" % i)
        for j, b in enumerate(page["buttons"]):
            yield "/pages/%d/buttons/%d/label" % (i, j), b["label"]
    for part in parts.of(game):
        for path, text in strings(game.get(part), "/" + part):
            if not QUIET & set(path.split("/")):
                yield path, text


def _own_line(words, where):
    """The page's lines with {it} on one of its own, where three lines are enough."""
    j = int(where.rsplit("/", 1)[1])
    before, after = (s.strip() for s in words[j].split("{it}", 1))
    lines = words[:j] + [before] * bool(before) + ["{it}"] + [after] * bool(re.search(r"\w", after)) + words[j + 1:]
    return [{"set": where.rsplit("/", 1)[0], "to": lines}] if len(lines) <= 3 and "{it}" not in after else []


def _writing(game):
    """Words in letters no console has, said once and not for every line."""
    for path, text in strings({k: v for k, v in game.items() if k not in ("written_by", "read", "pictures")}):
        name = None if QUIET & set(path.split("/")) else letters.writing(text)
        if name:
            more = "Braino can show them one at a time to trace, but it has no words in them. " if name == "Hindi" else ""
            return [Fault(path, "%s is written in %s letters, and a made game can show only the letters of English and the "
                          "accents of French, Spanish and their neighbours. %sWritten as they are said, in those letters, the words will do."
                          % (up(place(game, path)), name, more))]
    return []


def faults(game):
    wrong = _writing(game) if isinstance(game, dict) else []
    if wrong:
        return wrong
    wrong = shape.faults(game)
    if wrong:
        return [Fault(p, "%s %s." % (up(place(game, p)), why)) for p, why, _word, _asks in wrong]
    out = _parts(game)
    if out:
        return out                    # the rest reads the parts' own blocks
    for look in (_numbers, _pages, _pictures, _words, _look):
        out += look(game)
    for part in parts.of(game):
        out += getattr(check_parts, part)(game, game[part])
    out += check_play.faults(game)
    return sorted(out, key=lambda f: f.warn)


def refuses(game):
    return [f for f in faults(game) if not f.warn]


def _parts(game):
    out, chosen = [], parts.of(game)
    if len(set(chosen)) < len(chosen):
        out.append(Fault("/parts/also", "The game has %s twice." % parts.NAMES[game["parts"]["main"]],
                         [{"set": "/parts/also", "to": list(dict.fromkeys(chosen))[1:]}]))
    for part, name in parts.NAMES.items():
        if part in chosen and part not in game:
            out.append(Fault("/" + part, "The game is to have %s, and nothing of it is written yet." % name))
        if part not in chosen and part in game:
            out.append(Fault("/" + part, "%s is written, and the game does not use it." % up(name),
                             [{"remove": "/" + part}]))
    return out


def _pages(game):
    out, chosen = [], parts.of(game)
    kinds = [p["kind"] for p in game["pages"]]
    _won, lost = parts.ends(game)
    for kind in ("start", "end"):
        if kinds.count(kind) != 1:
            out.append(Fault("/pages", "A game has one %s, and this one has %d."
                             % (PAGE[kind][4:], kinds.count(kind))))
    if kinds.count("play") != len(chosen):
        out.append(Fault("/pages", "Each part of the game has its own playing screen: %d needed, and %d here."
                         % (len(chosen), kinds.count("play"))))
    idle = {"right": not parts.PAGES["right"] & set(chosen) and "nothing in this game is answered",
            "wrong": not parts.PAGES["wrong"] & set(chosen) and "nothing in this game is answered wrongly",
            "between": len(chosen) == 1 and game["numbers"]["stages"] == 1 and "the game has one stage",
            "lost": not lost and "this game cannot be lost"}
    for kind, why in idle.items():
        last = len(kinds) - 1 - kinds[::-1].index(kind) if kind in kinds else None
        if last is not None and (why or kinds.count(kind) > 1):
            out.append(Fault("/pages/%d" % last, "%s would never be seen: %s." % (up(PAGE[kind]), why) if why else
                             "%s is there twice." % up(PAGE[kind]), [{"remove": "/pages/%d" % last}]))
    if lost and "lost" not in kinds:
        out.append(Fault("/pages", "The game is lost when %s, and has no screen for it." % " or ".join(lost),
                         [{"add": "/pages", "item": {"kind": "lost", "words": ["Try again!"],
                                                     "buttons": [dict(AGAIN[1])]}}]))
    for i, page in enumerate(game["pages"]):
        out += _buttons(i, page) + _live(game, i, page)
    return out


def _buttons(i, page):
    out, kind, went = [], page["kind"], [b["goes"] for b in page["buttons"]]
    where = "/pages/%d/buttons" % i
    for j, to in enumerate(went):
        if to not in GOES[kind]:
            out.append(Fault("%s/%d" % (where, j), 'The button "%s" would do nothing on %s.'
                             % (page["buttons"][j]["label"], PAGE[kind]), [{"remove": "%s/%d" % (where, j)}]))
    if len(set(went)) < len(went):
        out.append(Fault(where + "/1", "Both buttons on %s do the same." % PAGE[kind], [{"remove": where + "/1"}]))
    leads, button = NEEDS.get(kind) or ({"play"}, {"label": "Next", "goes": "play"})
    if kind != "play" and (kind in NEEDS or went) and not leads & set(went):
        out.append(Fault(where, "%s needs a button to go on." % up(PAGE[kind]), [{"add": where, "item": dict(button)}]))
    return out


def _live(game, i, page):
    """The live numbers of a page: known, true of this game, and short enough."""
    out, chosen, n = [], set(parts.of(game)), game["numbers"]
    dead = {"goal": not n["goal"], "lives": not n["lives"],
            "n": not chosen & {"choose", "trace", "sort", "cards"}, "of": not chosen & {"choose", "trace", "sort", "cards"},
            "it": page["kind"] not in ("right", "wrong"), "score": page["kind"] == "start",
            "stage": n["stages"] == 1, "time": not n["seconds"] or page["kind"] != "play"}
    for j, line in enumerate(page["words"]):
        where, room = "/pages/%d/words/%d" % (i, j), line
        for slot in re.findall(r"\{([^{}]*)\}", line):
            if slot != letters.TITLE and slot not in letters.SLOTS:
                out.append(Fault(where, "{%s} is nothing a game can show. It may be {%s} or {title}."
                                 % (slot, "}, {".join(letters.SLOTS))))
                continue
            room = room.replace("{%s}" % slot, game["title"] if slot == letters.TITLE else "0" * letters.ROOM[slot])
            if dead.get(slot):
                out.append(Fault(where, "{%s} has nothing to show on %s of this game." % (slot, PAGE[page["kind"]]),
                                 [{"remove": where}]))
            elif slot == "it" and line != "{it}":
                out.append(Fault(where, "{it} is a letter or an answer of any length, so it has a line to itself.", _own_line(page["words"], where)))
        if re.search(r"[{}]", re.sub(r"\{[^{}]*\}", "", line)):
            out.append(Fault(where, "A curly bracket is left open in %s." % place(game, where)))
        if len(room) > SHOWN:
            out.append(Fault(where, '"%s" is too long: a line has room for %d letters, and it has %d.'
                             % (line, SHOWN, len(room))))
    return out


def _numbers(game):
    out, n, used, chosen = [], game["numbers"], parts.uses(game), parts.of(game)

    def bad(key, why, to):
        out.append(Fault("/numbers/" + key, why, [{"set": "/numbers/" + key, "to": to}]))
    for key, idle in parts.IDLE.items():
        if key not in used and n[key] != idle:
            bad(key, "%s changes nothing in %s." % (up(place(game, "/numbers/" + key)),
                                                    " and ".join(parts.NAMES[p] for p in chosen)), idle)
    takes = parts.takes_hearts(game)
    hurts = [t for t in takes if t in parts.HURTS]
    if n["lives"] and "lives" in used and not takes:
        bad("lives", "Nothing in this game takes a heart, so hearts would do nothing.", 0)
    if hurts and not n["lives"]:
        bad("lives", "The game has %s, and no hearts for it to take." % hurts[0], 3)
    reached = "move" in chosen and any(t["touch"] == "win" for t in game["move"]["things"])
    if n["stages"] > 1 and "stages" in used:
        if n["harder"] == "none":
            bad("harder", "The %d stages would all be the same." % n["stages"], "faster")
        if not n["goal"] and not reached:
            bad("goal", "A stage is over when enough has been reached, and this game does not say how many.", 10)
    if not parts.ends(game)[0]:
        counts = "beat" in chosen or any(parts.gives(t, "point") for t in game["move"]["things"])
        out.append(Fault("/numbers", "This game would never end: it needs a number to reach, hearts that can be lost, or "
                         "a clock.", [{"set": "/numbers/goal", "to": 10} if counts else
                                      {"set": "/numbers/seconds", "to": 60}]))
    elif len(chosen) > 1 and not n["goal"]:
        for part in chosen:
            if part not in parts.FINISHES and not (part == "move" and reached):
                bad("goal", "%s would never be over, so the game would stay there." % up(parts.NAMES[part]), 10)
    for part in ("choose", "sort"):
        if part in chosen and n["goal"] > len(game[part]["items"]):
            bad("goal", "%d right answers are needed to win, and there are only %d questions."
                % (n["goal"], len(game[part]["items"])), 0)
    return out


def _pictures(game):
    out, drawn, used = [], game["pictures"], set()
    for path, name in strings({k: v for k, v in game.items() if k not in ("pictures", "written_by", "read")}):
        if path.rsplit("/", 1)[1] in ("picture", "a_picture", "b_picture"):
            used.add(name)
            if name not in drawn:
                out.append(Fault(path, "%s is a picture this game does not have." % up(name.replace("_", " ")),
                                 [{"set": "/pictures/" + name, "to": {"library": name}}] if name in pictures.LIBRARY
                                 else []))
    for name, what in drawn.items():
        where, say = "/pictures/" + name, name.replace("_", " ")
        if "library" in what and what["library"] not in pictures.LIBRARY:
            out.append(Fault(where, "Braino has no picture called %s." % what["library"].replace("_", " ")))
        elif "grid" in what and not any(set(row) - {"."} for row in what["grid"]):
            out.append(Fault(where, "The picture %s is empty." % say))
        elif name not in used:
            out.append(Fault(where, "The picture %s is nowhere in the game." % say, [{"remove": where}], True))
    return out


def _words(game):
    out = []
    title = "" if letters.strange(game["title"], "latin") else game["title"]      # said by itself
    for path, text in shown(game):
        odd, neat = letters.strange(text, game["letters"]), letters.tidy(text)
        if odd and not letters.strange(neat, game["letters"]):
            fix = [{"set": path, "to": neat}]
        elif odd and not letters.strange(text, "latin"):
            fix = [{"set": "/letters", "to": "latin"}]
        else:
            fix = [{"set": path, "to": neat}] if neat and not odd else []
        if odd:
            out.append(Fault(path, "The game cannot show %s, in %s." % (" ".join(odd), place(game, path)), fix))
        elif not letters.strange(text, "latin") and len(letters.encode(text, title)) > 143:
            out.append(Fault(path, "%s has more accents than a line can hold." % up(place(game, path))))
        elif text != text.strip() or "  " in text:
            out.append(Fault(path, "%s has empty space where no word is." % up(place(game, path)), fix))
    return out


def _look(game):
    look, out = game["look"], []

    def best(names):
        return max(names, key=lambda c: colours.contrast(c, look["ground"]))
    if colours.contrast(look["ink"], look["ground"]) < READ:
        out.append(Fault("/look/ink", "Words in %s cannot be read on %s." % (look["ink"], look["ground"]),
                         [{"set": "/look/ink", "to": best(("white", "ink"))}]))
    if colours.contrast(look["accent"], look["ground"]) < SEEN:
        out.append(Fault("/look/accent", "%s cannot be told from %s." % (up(look["accent"]), look["ground"]),
                         [{"set": "/look/accent", "to": best(("sun", "indigo"))}]))
    return out


def main():
    with open(sys.argv[1], encoding="utf-8") as f:
        game = json.load(f)
    found = faults(game)
    for f in found:
        print("%s%s: %s" % ("(may stay) " if f.warn else "", f.path, f.why))
    refused = [f for f in found if not f.warn]
    if not refused:
        won, lost = parts.ends(game)
        print("A game. It ends when %s%s." % (" or ".join(won), "; it is lost when " + " or ".join(lost) if lost else ""))
    return 1 if refused else 0


__all__ = ["Fault", "faults", "refuses", "same", "shown", "strings"]

if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
