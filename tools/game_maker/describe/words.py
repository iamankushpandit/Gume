# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A place in a description, in words a person knows: "/move/things/1/many" is
"how many there are of Star"."""

FIELDS = {
    "title": "the name", "subtitle": "the line under the name", "blurb": "the few words about the game",
    "braino_game": "the kind of file", "id": "the folder's name", "letters": "the letters it uses", "look": "the colours", "ground": "the colour behind",
    "ink": "the colour of the words", "accent": "the bright colour", "parts": "the parts", "main": "the main part",
    "also": "the other parts", "pages": "the screens", "numbers": "the numbers", "lives": "hearts",
    "seconds": "the clock", "goal": "how many to win", "stages": "stages", "speed": "speed",
    "harder": "how it gets harder", "sounds": "the sounds", "pictures": "the pictures", "words": "the words",
    "buttons": "the buttons", "picture": "the picture", "kind": "the kind of screen", "label": "the word on the button",
    "goes": "where the button goes", "ask": "the question", "answer": "the right answer", "wrong": "the wrong answers",
    "count": "how many are shown", "order": "the order", "items": "the list", "hand": "the handwriting",
    "guide": "the help on the letter", "care": "how exact the tracing must be", "round": "how many in one go",
    "glyph": "the letter", "word": "the word", "steer": "how the player moves", "things": "the things",
    "hit": "what hitting it does", "away": "what it does when it gets away", "rare": "how often it comes",
    "throw": "what is thrown", "way": "which way it is thrown", "power": "the power", "does": "what the power does",
    "name": "the name", "moves": "how it moves", "touch": "what touching it does", "many": "how many there are",
    "big": "the size", "rows": "the map", "legend": "what is on the map", "is": "what it is", "pairs": "the pairs",
    "a": "the first card", "b": "the second card", "a_picture": "the first card's picture",
    "b_picture": "the second card's picture", "scenes": "the scenes", "text": "the words", "choices": "the choices",
    "say": "the words of the choice", "to": "where the choice leads", "pattern": "the beat", "tempo": "the tempo",
    "quicken": "getting quicker", "bins": "the boxes", "bin": "the box", "thing": "the thing", "library": "the picture",
    "grid": "the drawing", "good": "the sound for right", "bad": "the sound for wrong", "win": "the sound for winning",
    "lose": "the sound for losing", "n": "the scene's number", "written_by": "who wrote what", "read": "the lines an adult has read", "fits": "what is missing",
    "choose": "the quiz", "trace": "the tracing", "move": "the moving things", "board": "the board",
    "cards": "the cards", "story": "the story", "beat": "the beat", "sort": "the sorting",
}
PAGE = {"start": "the first screen", "play": "the playing screen", "right": "the screen after a right answer",
        "wrong": "the screen after a wrong answer", "between": "the screen between stages", "end": "the last screen",
        "lost": "the screen for losing"}


def up(text):
    return text[:1].upper() + text[1:]


def at(game, path):
    """What `path` finds, or None."""
    for step in path.split("/")[1:]:
        try:
            game = game[int(step)] if isinstance(game, list) else game[step]
        except (KeyError, IndexError, ValueError, TypeError):
            return None
    return game


def called(item):
    """What a person calls one thing of a list."""
    if not isinstance(item, dict):
        return '"%s"' % item if isinstance(item, str) else None
    if isinstance(item.get("kind"), str) and item["kind"] in PAGE:
        return PAGE[item["kind"]]
    for key in ("name", "ask", "thing", "a", "label", "say"):
        if isinstance(item.get(key), str):
            return item[key]
    if isinstance(item.get("glyph"), str):
        return item["glyph"] + (" (%s)" % item["word"] if isinstance(item.get("word"), str) else "")
    return "scene %s" % item["n"] if "n" in item else None


def place(game, path):
    """`path` in words."""
    steps = path.split("/")[1:]
    if not steps:
        return "the game"
    owner = None
    for i, step in enumerate(steps):
        if step.isdigit() or (i and steps[i - 1] in ("legend", "pictures")):
            got = called(at(game, "/" + "/".join(steps[:i + 1])))
            if steps[i - 1] == "pictures":
                got = "the picture %s" % step.replace("_", " ")
            owner = got or owner
            if i == len(steps) - 1:
                return got or "%s of %s" % ("number %d" % (int(step) + 1) if step.isdigit() else step, FIELDS.get(steps[i - 1], steps[i - 1]))
    say = FIELDS.get(steps[-1], steps[-1])
    return "%s of %s" % (say, owner) if owner else say
