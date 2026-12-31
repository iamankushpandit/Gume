# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Two whole talks as a play for three voices: an adult, a young player and
the maker. What the two people do and say is written here; what the maker says
is what it really says, taken from playing the talk:

    python -m talk.scenes            writes talk/fixtures/sea-diver.md and dragon.md

in tools/game_maker. A test holds the written files to the talk.
"""

from pathlib import Path

ADULT, PLAYER = "The adult", "The young player"
FIXTURES = Path(__file__).resolve().parent / "fixtures"
START = {"who": ADULT, "do": ("press", "yes"), "words": "*ticks* I am an adult, 18 or older. *ticks* I am here, and I stay. *presses* Start",
         "see": "The first screen goes, and a big half for the game opens with a quiet strip beside it for the adult. Four pictures: something to throw, "
                "things to catch, questions to answer, letters to trace."}


def _asks(words):
    return {"who": ADULT, "words": words, "aside": True}


def _says(words):
    return {"who": PLAYER, "words": words, "aside": True}


SEA_DIVER = [
    START,
    _asks("What shall we make?"),
    {"who": PLAYER, "do": ("hear", "A diver who bursts bubbles with a harpoon!"), "words": "*the adult holds the talk button* A diver who bursts bubbles with a harpoon!",
     "see": "\"A diver who bursts bubbles with a harpoon!\", with diver and bubbles marked, and two buttons: Yes, No."},
    {"who": ADULT, "do": ("press", "yes"), "words": "*presses* Yes",
     "see": "The game, live: a diver near the top of the sea, bubbles rising from the seabed. A tap throws one harpoon straight down; a bubble that is hit bursts and counts."},
    _says("It works! I got one! Oh, that one got away."),
    _asks("So what happens when one gets away?"),
    {"who": PLAYER, "do": ("hear", "Then he loses a heart"), "words": "*the adult holds the talk button* Then he loses a heart.",
     "see": "Five hearts at the top. A bubble that reaches the surface takes one."},
    {"who": PLAYER, "do": ("hear", "Faster and faster!"), "words": "*the adult holds the talk button* Faster and faster!",
     "see": "Three stages. The picks move while they are looked at: each is the game played that way."},
    _asks("Three harpoons at once. What should bring that, a shell or a treasure chest?"),
    {"who": PLAYER, "do": ("pick", "move.power", "1"), "words": "*taps the picture of the shell*",
     "see": "Now and then a shell rises among the bubbles. Hit, it gives three harpoons at once for eight seconds; the screen shows how long it lasts."},
    _asks("How many bubbles to win? Shall we say twenty?"),
    {"who": ADULT, "do": ("hear", "Twenty bubbles"), "words": "*holds the talk button* Twenty bubbles.",
     "see": "The whole game: every screen, every word and every number. The words that the model wrote carry a mark until the adult has read them."},
    {"who": PLAYER, "do": ("hear", "Make it faster!"), "words": "*plays; the adult holds the talk button* Make it faster!", "see": "Speed 2 of 5, at once, in the game that is being played."},
    _says("Aah, too fast!"),
    {"who": ADULT, "do": ("hear", "Too fast. Undo."), "words": "*holds the talk button* Too fast. Undo.", "see": "Speed 1 again."},
    _asks("Are you happy with it?"),
    _says("Yes!"),
    {"who": ADULT, "do": ("make",), "words": "*presses* Make it", "see": "The finished game, to be played on any console's shape."},
    {"who": ADULT, "do": ("read",), "words": "*reads the one thing the model wrote, the name \"Sea Diver\", and ticks it*", "see": "The mark goes."},
    {"who": ADULT, "do": ("press", "card"), "words": "*presses* Put it on a card", "see": "The card page. Write can be pressed, because no word is unread."},
]

DRAGON = [
    START,
    _asks("What shall we make?"),
    {"who": PLAYER, "do": ("hear", "A dragon who catches stars!"), "words": "*the adult holds the talk button* A dragon who catches stars!",
     "see": "\"A dragon who catches stars!\", with dragon, catches and stars marked, and two buttons: Yes, No."},
    {"who": ADULT, "do": ("press", "yes"), "words": "*presses* Yes", "see": "The game, live: stars fall, the dragon moves from side to side, a caught star counts."},
    _asks("Look at the three pictures. Which one is your dragon?"),
    {"who": PLAYER, "do": ("pick", "move.steer", "2"), "words": "*taps the middle picture*", "see": "The dragon goes where the finger goes."},
    _asks("What doesn't your dragon like?"),
    {"who": PLAYER, "do": ("hear", "Um the rain rain puts his fire out"), "words": "*the adult holds the talk button* Um, the rain! Rain puts his fire out.",
     "see": "Rain clouds fall among the stars, and three hearts appear."},
    _asks("How many stars?"),
    _says("A hundred!"),
    _asks("Let's try twenty first."),
    {"who": ADULT, "do": ("hear", "Twenty stars."), "words": "*holds the talk button* Twenty stars.",
     "see": "The whole game: every screen, every word and every number. The words that the model wrote carry a mark until the adult has read them."},
    {"who": PLAYER, "do": ("hear", "Make it faster!"), "words": "*plays; the adult holds the talk button* Make it faster!", "see": "Speed 3 of 5, at once."},
    {"who": ADULT, "do": ("hear", "Too fast. Undo."), "words": "*holds the talk button* Too fast. Undo.", "see": "Speed 2 again."},
    {"who": ADULT, "do": ("make",), "words": "*presses* Make it", "see": "The finished game, to be played on any console's shape."},
    {"who": ADULT, "do": ("read",), "words": "*reads the one thing the model wrote, the name \"Dragon Stars\", and ticks it*", "see": "The mark goes."},
    {"who": ADULT, "do": ("press", "card"), "words": "*presses* Put it on a card", "see": "The card page. Write can be pressed, because no word is unread."},
]
TALKS = {"sea-diver": ("Sea Diver", SEA_DIVER), "dragon": ("Dragon Stars", DRAGON)}


def steps(scene):
    return [s["do"] for s in scene if "do" in s]


def written(name):
    """The talk as text. It is played on the page's own first screen, so the
    maker's first words are its welcome."""
    from . import lines, replay
    title, scene = TALKS[name]
    _talk, events = replay.play(steps(scene))
    turns, now = [], None
    for event, f in events:
        if event == "do":
            now = []
            turns.append(now)
        elif now is not None and event == "say":
            now.append(("say", f["text"]))
        elif now is not None and event == "question" and f["id"] not in ("heard", "welcome"):
            now.append(("picks", " · ".join(p["text"] for p in f["picks"])))
    out = ["# %s: the whole talk" % title, "",
           "An adult and a young player sit together. The adult holds the talk button and presses what counts; the young player has the ideas and tries the game. "
           "Every sentence of the maker's is its written line. Where the model's own wording is ready in time and passes, the question may be put in "
           "other words for this game. What the two say to each other is not heard: the maker listens only while the button is held.", "",
           "> On the first screen, in writing: %s" % lines.fill("adult_why"), ""]
    turn = iter(turns)
    for s in scene:
        out += ["**%s**%s %s" % (s["who"], " (to each other)" if s.get("aside") else "", s["words"]), ""]
        if "do" not in s:
            continue
        said = next(turn)
        out += ["*On the screen:* %s" % s["see"], ""]
        together = " ".join(t for kind, t in said if kind == "say")
        if together:
            out += ["**The maker:** %s" % together, ""]
        out += [line for kind, t in said if kind == "picks" for line in ("*To pick:* %s" % t, "")]
    return "\n".join(out).rstrip() + "\n"


def main():
    import subprocess
    import sys
    FIXTURES.mkdir(exist_ok=True)
    for name in TALKS:
        with open(FIXTURES / (name + ".md"), "w", encoding="utf-8", newline="\n") as f:
            f.write(written(name))
    subprocess.run([sys.executable, str(FIXTURES.parents[3] / "tools" / "check_licenses.py"), "--fix"], stdin=subprocess.DEVNULL, check=False)


if __name__ == "__main__":
    main()
