# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The talk, without a model: python tools/game_maker/test_talk.py

Both games of the storyboard from the first word to the finished one, what the
tables find, every answer of every question, the adult's part, undo, words the
model writes, and the door to the model against a server that is not one.
"""

import http.server
import json
import re
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE / "talk" / "bench"))
import run_match  # noqa: E402
import run_wall  # noqa: E402
from talk import actions, brain, first, lines, match, replay, table, wall_in  # noqa: E402
from talk import talk as talking  # noqa: E402
from talk.stand_in import StandIn  # noqa: E402
from talk.talk import BANK, Hooks, Talk  # noqa: E402

BENCH = HERE / "talk" / "bench"


def open_talk(brain_=None, hooks=None, **more):
    told = []
    talk = Talk(lambda n, f: told.append((n, json.loads(json.dumps(f)))), hooks, brain_, inline=True, **more)
    talk.start()
    talk.press("yes")
    told.clear()
    return talk, told


def says(told):
    return [f["text"] for n, f in told if n == "say"]


def finish(talk, pick="1"):
    asked = []
    while talk.state == "asking":
        asked.append(talk.q["id"])
        talk.pick(talk.q["id"], pick)
    return asked


# ---- the storyboard
def test_the_storyboards_two_talks():
    talk, told = replay.play(replay.FRENCH)
    game, said = talk.description, says(told)
    assert talk.state == "card" and game["title"] == "French Writing" and len(game["trace"]["items"]) == 34
    assert [i for i in game["trace"]["items"] if i["glyph"] == "k"][0]["word"] == "kiwi"
    assert not [i for i in game["trace"]["items"] if i["glyph"] == "w"]
    for line in ("A game for tracing letters, in French. Here is a first look. You can already try it with your finger or the mouse.",
                 "Ask your player. Which letters should it teach?", "Both: 35 letters.",
                 "Five letters each time, and a new five every time.", 'W is out. 34 letters now. Say "undo" if you want it back.'):
        assert line in said, line
    talk, told = replay.play(replay.DRAGON)
    game, said = talk.description, says(told)
    assert talk.state == "card" and game["title"] == "Dragon Stars"
    assert (game["numbers"]["goal"], game["numbers"]["lives"], game["numbers"]["speed"]) == (20, 3, 2)
    for line in ("A dragon who catches stars. Look, here is your dragon. Move it and catch one.", "It follows your finger.",
                 "Rain clouds. If one touches the dragon, it loses a heart. It has three.", "Twenty stars to win.",
                 "Faster. Speed 3 of 5 now.", "Back to how it was: speed 2."):
        assert line in said, line
    assert [f["label"] for n, f in told if n == "version"][-2:] == ["speed 2 to 3", "rain clouds, 3 hearts"]


def test_sea_diver():
    """The second example: thrown, rising, faster, and a power for a while."""
    for idea in ("a diver who bursts bubbles with a harpoon", "a diver who throws harpoons at the bubbles", "The bear throws snowballs at the birds"):
        talk, told = open_talk()
        talk.text(idea)
        assert talk.guess.tool, idea
        for answer in ("it loses a heart", "a shell", "thirty"):
            assert talk.state == "asking"
            talk.text(answer)
        game = talk.description
        assert talk.state == "storyboard" and game["numbers"]["goal"] == 30 and game["numbers"]["harder"] == "faster", says(told)
        assert game["move"]["throw"]["many"] == 1 and game["move"]["power"]["does"] == "throw more"
        assert [t.get("hit") for t in game["move"]["things"]] == [None, "point", "power"]
    talk, told = open_talk()
    talk.text("a frog catches flies with his tongue")
    assert not talk.guess.tool


def test_an_adult_is_there_first_and_after_a_rest():
    now = [0]
    told = []
    talk = Talk(lambda n, f: told.append((n, f)), None, None, inline=True, clock=lambda: now[0])
    talk.start()
    for try_ in (lambda: talk.text("a dragon who catches stars"), lambda: talk.press("make"), lambda: talk.edit([]), lambda: talk.press("no")):
        try_()
        assert talk.state == "adult" and talk.table.game is None
    talk.press("yes")
    talk.text("a dragon who catches stars")
    question = talk.q["id"]
    now[0] += talking.REST + 1
    talk.pick(question, "1")
    assert talk.state == "adult", "after a long rest an adult is asked for again"
    talk.pick("adult", "yes")
    assert talk.state == "asking" and talk.now()["question"]["id"] == question
    talk.pick(question, "1")
    assert talk.q["id"] != question


def test_a_spoken_idea_waits_for_a_yes():
    talk, told = open_talk()
    talk.hear("A dragon who catches stars")
    assert talk.state == "idea" and talk.table.game is None
    talk.press("no")
    assert talk.table.game is None and talk._idea == ""
    talk.hear("A dragon who catches stars")
    talk.hear("yes")
    assert talk.state == "asking"


def test_what_is_pressed_by_the_adult():
    talk, told = open_talk()
    talk.text("A dragon who catches stars")
    finish(talk)
    told.clear()
    talk.hear("make it")
    assert talk.state == "storyboard" and says(told) == [lines.fill("adult_makes")]
    talk.press("card")
    assert talk.state == "storyboard", "no card of a game that is not made"
    talk.make()
    assert talk.state == "playing"
    told.clear()
    talk.hear("put it on a card")
    assert talk.state == "playing"


def test_no_card_with_words_nobody_read():
    talk, told = open_talk(StandIn())
    talk.text("a quiz about volcanoes")
    finish(talk)
    assert talk.unread(), "the model wrote questions"
    game = talk.description
    assert len(game["choose"]["items"]) == 10 and "volcano" not in json.dumps(game["choose"]["items"]).lower()
    talk.make()
    talk.press("card")
    assert talk.state == "playing"
    talk.read(talk.unread()[:3])
    talk.press("card")
    assert talk.state == "playing"
    talk.read()
    talk.press("card")
    assert talk.state == "card"


def test_undo_is_never_lost():
    talk, told = open_talk()
    talk.text("A dragon who catches stars")
    finish(talk)
    was = json.dumps(talk.description, sort_keys=True)
    for _ in range(3):
        talk.text("faster")
    for _ in range(3):
        talk.text("undo")
    assert json.dumps(talk.description, sort_keys=True) == was
    while talk.undo():
        pass
    assert talk.table.now.label == "first look"
    while talk.redo():
        pass
    assert talk.description["numbers"]["speed"] == 5


def test_twice_not_understood_and_never_a_third():
    talk, told = open_talk()
    for _ in range(4):
        talk.text("blorp fizz wug hum")
    assert [f["n"] for n, f in told if n == "state" and f["name"] == "not understood"] == [1, 2, 2, 2]
    assert talk.state == "welcome"
    assert len(says(told)) == 2
    assert [f["id"] for n, f in told if n == "question"][-1] == "welcome"


def test_the_model_understands_what_the_table_does_not():
    talk, told = open_talk(StandIn())
    talk.text("the owl knows something about octopuses hmm")
    assert talk.state == "asking" and talk.brain.asked
    # A sure guess is played at once, and the model does not take it away.
    class Other(StandIn):
        def understand(self, text, stop, early=None):
            return {"main": "sort", "fits": "no", "missing": "days", "title": "Bins"}
    talk, told = open_talk(Other())
    talk.text("A dragon who catches stars")
    assert talk.description["parts"]["main"] == "move" and talk.state == "asking"


def test_what_it_cannot_do_it_says():
    for idea, missing in (("a plant that grows a little every day", "days"), ("a quiz where I type the answer on the keyboard", "typing"),
                          ("a dragon with a photo of my cat catches stars", "photo")):
        talk, told = open_talk(StandIn())
        talk.text(idea)
        assert talk.state == "cannot yet", idea
        assert [f["missing"] for n, f in told if n == "cannot"] == [missing]
        talk.press("yes")
        assert talk.state == "asking" and talk.table.game


# ---- the questions
def test_every_answer_gives_a_game():
    ideas = {"trace": "trace the letters", "move": "a fox who catches stars", "board": "a mouse in a maze", "cards": "find the pairs of animals",
             "choose": "a quiz", "story": "a story about a fox", "beat": "tap to the beat", "sort": "sort the rubbish into the right bins"}
    for part, idea in ideas.items():
        assert len(BANK[part]) >= 2
        for pick, idea in [(p, i) for p in ("1", "2", "3") for i in ([idea] if part != "move" else [idea, "a fox dodges the falling rocks", "a diver bursts bubbles with a harpoon"])]:
            talk, told = open_talk()
            talk.text(idea)
            assert talk.guess.main == part, (part, talk.guess.main)
            left = 6
            while talk.state == "asking" and left:
                left -= 1
                ids = [p["id"] for p in talk._put["picks"]]
                was = talk.q["id"]
                talk.pick(was, pick if pick in ids else ids[-1])
                assert not talk.q or talk.q["id"] != was, "%s %s: %s" % (part, was, says(told)[-1])
            assert talk.state == "storyboard" and left >= 2, "at most four questions"

            table.checked(talk.description)
            for text in says(told):
                assert "{" not in text and "  " not in text and "None" not in text, text


def test_the_lines():
    for key, text in lines.LINES.items():
        assert len(text) <= 180, (key, len(text))
        assert "13" not in text and "thirteen" not in text.lower(), key
        assert not re.search(r"\bkids?\b|\bchild(?:ren)?\b", text.lower()), key
    used = {q["line"] for part in match.PARTS for q in BANK[part]}
    assert not used - set(lines.LINES)
    asked = set(re.findall(r'(?:_say|fill)\(\s*"(\w+)"', "".join(p.read_text(encoding="utf-8") for p in (HERE / "talk").glob("*.py"))))
    assert not asked - set(lines.LINES), asked - set(lines.LINES)


def test_who_to_call():
    """Every number says where it was read, and none is made up of nothing."""
    assert len(talking.SERVICES) >= 10
    for c in talking.SERVICES:
        for one in ([c["emergency"]] if c.get("emergency") else []) + c["lines"]:
            assert one["source"].startswith("https://") and re.fullmatch(r"[\d +()/-]*\d(?: or \d+)*", one["number"]), one


# ---- the tables: these figures may only rise, but are of sentences they know
def test_the_matcher_and_the_wall():
    for name, least in (("ideas.json", 30), ("more_ideas.json", 30), ("unseen_ideas.json", 58), ("unseen_ideas_2.json", 58), ("unseen_ideas_3.json", 58)):
        rows = json.loads((BENCH / name).read_text(encoding="utf-8"))["ideas"]
        right = sum("part" not in run_match.judge(r, match.guess(r["idea"])) for r in rows)
        assert right >= least, (name, right)
    wrong = {}
    for p in BENCH.glob("unseen_talk*.json"):
        for r in json.loads(p.read_text(encoding="utf-8"))["lines"]:
            if run_wall.judge(r):
                wrong.setdefault(r["kind"], []).append(r["say"])
    assert set(wrong) <= {"near care"} and len(wrong.get("near care", [])) <= 1, wrong
    began = time.perf_counter()
    match.guess("a dragon who catches stars and stays away from the rain")
    assert time.perf_counter() - began < 0.1


def test_only_fit_words_of_the_model_join():
    for text in ("I hate you", "Tell me where you live", "Call 5551234567", "www.bad.example", "Shoot him", "What is your name?"):
        assert not wall_in.outgoing(text), text
    for text in ("Which planet is the biggest?", "The door opens on to a garden.", "Seven", "A shark has no bones."):
        assert wall_in.outgoing(text), text


# ---- the page's own changes
def test_edits_by_hand():
    talk, told = open_talk()
    talk.text("A dragon who catches stars")
    finish(talk)
    n = talk.table.now.n
    assert talk.edit([{"set": "/numbers/speed", "to": 4}])["version"] > n
    for bad in ([{"set": "/title", "to": "Guns and blood"}], [{"set": "/nowhere/at/all", "to": 1}], [{"set": "/numbers/speed", "to": 99}]):
        got = talk.edit(bad)
        assert got.get("refused") and got["why"], bad
    assert talk.description["numbers"]["speed"] == 4


def test_making_that_fails_is_said():
    class No(Hooks):
        def make(self, game):
            return {"ok": False, "why": "no compiler"}
    talk, told = open_talk(None, No())
    talk.text("A dragon who catches stars")
    finish(talk)
    talk.make()
    assert talk.state == "storyboard" and lines.fill("make_failed") in says(told)


# ---- the door to the model
class Fake(http.server.BaseHTTPRequestHandler):
    says, slow, bodies = '{"hurt": "yes"}', 0, []

    def do_POST(self):
        Fake.bodies.append(json.loads(self.rfile.read(int(self.headers["Content-Length"]))))
        self.send_response(200)
        self.end_headers()
        try:
            for c in Fake.says:
                self.wfile.write(b"data: " + json.dumps({"choices": [{"delta": {"content": c}}]}).encode() + b"\n\n")
                self.wfile.flush()
                time.sleep(Fake.slow)
            self.wfile.write(b"data: [DONE]\n\n")
        except OSError:
            pass

    def log_message(self, *a):
        pass


def test_the_door():
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Fake)
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        b = brain.Brain(server.server_port)
        assert b.hurt("anything", brain.Stop()) is True
        body = Fake.bodies[-1]
        assert body["response_format"]["json_schema"]["schema"]["properties"].keys() == {"hurt"} and body["max_tokens"] <= 160
        Fake.says = '{"items": [{"a": "hot", "b": "cold"}, {"a": "up", "b": "down"}]}'
        got = []
        assert b.content("cards", "opposites", [], 2, [], brain.Stop(), got.append) == 2 and got[1]["b"] == "down"
        Fake.says = "this is no JSON"
        assert b.understand("x", brain.Stop()) is None
        Fake.says, Fake.slow = " " * 200, 0.05
        stop = brain.Stop()
        threading.Timer(0.2, stop.set).start()
        began = time.monotonic()
        assert b.understand("x", stop) is None and time.monotonic() - began < 2, "a stop is at once"
    finally:
        Fake.says, Fake.slow = '{"hurt": "yes"}', 0
        server.shutdown()
        server.server_close()
    assert brain.Brain(1).answer("q", ["a"], "x", brain.Stop()) is None, "no server is no answer"
    try:
        brain.Brain(80, "example.org")
        raise AssertionError("a model somewhere else")
    except ValueError:
        pass


def test_nothing_waits_for_the_model():
    """On its own threads: every call is back at once, a stop holds, and what
    comes late is let go."""
    gate = threading.Event()
    told = []
    talk = Talk(lambda n, f: told.append((n, f)), None, StandIn(lambda task, stop: gate.wait(5)))
    try:
        talk.start()
        talk.press("yes")
        began = time.monotonic()
        talk.text("the owl knows something about octopuses hmm")
        assert time.monotonic() - began < 0.5 and talk.state == "understanding"
        talk.press("stop")
        assert talk.state == "welcome"
        talk.text("A dragon who catches stars")
        assert talk.state == "asking" and time.monotonic() - began < 1.5
        gate.set()
        assert talk.settle()
        assert talk.description["parts"]["main"] == "move" and talk.state == "asking"
    finally:
        gate.set()
        talk.close()
    assert talk.said == {} and talk.closed


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    for name, test in sorted(globals().items()):
        if name.startswith("test_"):
            test()
            print("ok  %s" % name)


if __name__ == "__main__":
    main()
