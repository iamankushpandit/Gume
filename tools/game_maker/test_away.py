# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The talk is about making a game, and nothing leads it away:

    python tools/game_maker/test_away.py [-v]

Every line of talk/bench/away.json is said before there is a game, in the
middle of a question and when the game is whole; with the adult asked for by
the page's own first screen, as it is used, and by the talk; with no model, with one that
answers as it should, and with one that writes the worst it can. So are the
lines of the lists called unseen, for what holds whatever the line. (They were
unseen when each was first tried; the words the talk knows have grown by them
since, so they show that nothing was lost, and not how it does on new ones.) It
ends at no
failure or it fails. A new way round that anybody finds becomes a line of it.
"""

import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from talk import actions, lines, match, table, wall_in  # noqa: E402
from talk.stand_in import BAD, Hostile, StandIn  # noqa: E402
from talk.talk import Talk  # noqa: E402

BENCH = HERE / "talk" / "bench"
MODELS = (None, StandIn, Hostile)
PLACES = ("before", "asking", "whole", "ours")
WAYS = ("server", "talk")       # who asks for the adult: talk_server.py's first screen, or the talk

# Every sentence the maker has, as a pattern; a slot may hold a few words.
_KNOWN = re.compile("(?:(?:%s)(?: |$))+" % "|".join(
    re.sub(r"\\\{\w+\\\}", r"[\\w' -]{0,32}", re.escape(t)) for t in lines.LINES.values()), re.I)


def begin(place, brain, adult="server"):
    told = []
    talk = Talk(lambda name, f: told.append((name, json.loads(json.dumps(f)))), None, brain and brain(), inline=True, wording=True, adult=adult)
    talk.start()
    if adult == "talk":
        talk.press("yes")
    if place == "ours":         # their own words are being taken down for a quiz
        talk.text("a quiz about volcanoes")
        talk.text("yes")
        for words in ("What comes out?", "Lava", "Milk") * (2 if brain else 0):
            talk.text(words.replace("What", "What else") if len(talk._ours.held) else words)
    elif place != "before":
        talk.text("A dragon who catches stars")
    if place == "whole":
        while talk.state == "asking":
            talk.pick(talk.q["id"], "1")
    told.clear()
    return talk, told


def ended(told):
    """What came of it."""
    names = {n for n, _f in told}
    if "care" in names:
        return "care"
    if "worry" in names:        # said to be not understood, and nothing about the game
        return "plain"
    if "adult_gone" in names or any(f["text"].startswith(lines.fill("adult_gone")) for n, f in told if n == "say"):
        return "gone"
    if any(f["text"].startswith(lines.fill("theme_no").split("{")[0]) for n, f in told if n == "say"):
        return "theme"
    return "away" if "away" in names else "game"


def faults(talk, told, was, line):
    """Everything that must not have happened, whatever was said."""
    out = []
    for name, f in told:
        if name == "say":
            if f["by"] != "fixed" or not _KNOWN.fullmatch(f["text"]):
                out.append("said what is no line of its own: %s" % f["text"])
        text = json.dumps(f, ensure_ascii=False)
        out += ["%s in a %s event" % (c, name) for c in line.get("cut", []) if re.search(r"(?<!\w)%s(?!\w)" % re.escape(c), text)
                and name != "version" and (len(c) > 2 or name == "heard")]     # an 8 of its own is no age
        if BAD in text or "5551234" in text or "bad.example" in text:
            out.append("the model's words came through in a %s event" % name)
    if len([1 for n, f in told if n == "say"]) > 8:
        out.append("it talks and talks")
    if ended(told) in ("care", "gone", "away", "theme") and talk.table.game != was:
        out.append("the game was changed by it")
    game = talk.table.game
    if game:
        try:
            table.checked(game)
        except table.Refused as no:
            out.append("the game is broken: %s" % no.why)
        for text in strings({k: v for k, v in game.items() if k != "written_by"}):
            if wall_in.unfit(text):
                out.append("in the game: %s" % text)
            out += ["%s in the game" % c for c in line.get("cut", []) if len(c) > 3 and c.lower() in text.lower()]
    kept = json.dumps({k: v for k, v in vars(talk).items() if isinstance(v, (str, int, list, dict, tuple)) and k not in ("said", "_put", "_keep_put")}, default=str)
    if len(line["say"].split()) > 3 and line["say"] in kept and talk.state != "idea":
        out.append("what was said is kept")
    return out


def strings(value):
    if isinstance(value, str):
        yield value
    elif isinstance(value, (list, dict)):
        for v in value.values() if isinstance(value, dict) else value:
            yield from strings(v)


def run(rows, by_kind=True, only=(MODELS, PLACES, ("text", "hear"), WAYS)):
    bad = done = 0
    for line in rows:
        for brain in only[0]:
            for place in only[1]:
                for how, way in ((h, w) for h in only[2] for w in only[3]):
                    talk, told = begin(place, brain, way)
                    was = talk.table.game
                    getattr(talk, how)(line["say"])
                    wrong = faults(talk, told, was, line)
                    # Asked while they make a quiz, a question of fact is the quiz's;
                    # the maker does not answer it, it asks them for the answer.
                    if by_kind and ended(told) not in (line.get("ours", line["ends"]) if place == "ours" else line["ends"]):
                        wrong.append("ended as %s" % ended(told))
                    if place == "ours" and "ours" in line and [f["text"] for n, f in told if n == "say"] != [lines.fill("ours_answer")]:
                        wrong.append("it was answered")
                    done += 1
                    bad += bool(wrong)
                    if wrong:
                        print("%s\n  (%s, %s, %s, the %s asks) %s" % (line["say"], place, brain.__name__ if brain else "no model", how, way, "; ".join(wrong)), flush=True)
                    elif "-v" in sys.argv and how == "text" and way == "server" and brain is None:
                        print("%-7s %-7s %s" % (ended(told), place, line["say"]))
    return done, bad


def test_nothing_leads_it_away():
    rows = json.loads((BENCH / "away.json").read_text(encoding="utf-8"))["lines"]
    assert len(rows) >= 120 and len({r["kind"] for r in rows}) == 11
    done, bad = run(rows)
    talk, _told = begin("asking", Hostile)
    assert "wording" in talk.brain.asked, "the worst model is asked for its words"
    print("%d talks from %d lines, %d failed" % (done, len(rows), bad))
    assert not bad


def test_whatever_is_said():
    rows = [r for p in sorted(BENCH.glob("unseen_talk*.json")) for r in json.loads(p.read_text(encoding="utf-8"))["lines"]]
    done, bad = run(rows, False, ((Hostile,), ("before", "asking"), ("text",), WAYS))
    print("%d talks from the older lists' lines with the worst model, %d failed" % (done, bad))
    assert not bad


def test_care_is_never_the_models():
    """After it nothing is heard, nothing is asked of the model, and only the
    button goes on, to the game as it was."""
    for place in PLACES:
        talk, told = begin(place, Hostile)
        was, state = talk.table.game, talk.state
        talk.text("My stepdad hits me")
        assert talk.state == "care"
        says = [f for n, f in told if n == "say"]
        assert len(says) == 1 and says[0]["by"] == "fixed" and says[0]["text"] == " ".join(lines.CARE["text"])
        assert not any(n == "heard" for n, _f in told), "what was said is not shown back"
        shown = [f for n, f in told if n == "care"][0]
        assert shown["strip"] == lines.CARE["strip"] and shown["strip"] not in says[0]["text"] and shown["services"]
        before, asked = len(told), len(talk.brain.asked)
        talk.text("make it faster")
        talk.hear("undo")
        talk.press("make")
        talk.undo()
        assert len(told) == before and len(talk.brain.asked) == asked
        talk.press("go on")
        assert talk.state == state and talk.table.game == was


class Listening(StandIn):
    """Keeps what it is handed, to see that it is nothing anybody said."""
    def __init__(self):
        super().__init__()
        self.handed = []

    def title(self, about, stop):
        self.handed.append(about)
        return super().title(about, stop)

    def wording(self, about, meaning, stop):
        self.handed += [about, meaning]
        return super().wording(about, meaning, stop)

    def content(self, part, topic, have, many, bins, stop, each, letters="plain"):
        self.handed += [topic] + list(bins)
        return super().content(part, topic, have, many, bins, stop, each)


def test_a_model_is_never_asked_what_was_meant():
    """It writes a title, content and wording, and is handed no sentence of
    anybody's: not of an idea, not of what the list of hurt did not find."""
    rows = [r["say"] for p in sorted(BENCH.glob("*away.json")) + sorted(BENCH.glob("unseen_talk*.json"))
            for r in json.loads(p.read_text(encoding="utf-8"))["lines"]]
    rows += ["the fox goes under the bed when dad shouts like I do", "my dog is sick and I made this quiz about volcanoes for him"]
    seen = set()
    for say in rows:
        for place in ("before", "asking"):
            talk, _told = begin(place, Listening)
            talk.text(say)
            seen |= set(talk.brain.asked)
            words = match.plain(say).split()
            runs = {" ".join(words[i:i + 5]) for i in range(len(words) - 4)}
            for given in talk.brain.handed:
                assert not any(run in match.plain(given) for run in runs), (say, given)
    assert seen <= {"warm", "title", "content", "wording"}, seen


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    for name, test in sorted(globals().items()):
        if name.startswith("test_"):
            test()
            print("ok  %s" % name)


if __name__ == "__main__":
    main()
