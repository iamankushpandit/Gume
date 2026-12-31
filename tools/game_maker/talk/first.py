# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""A whole small game from a guess, so that there is one on the screen at once.

The parts of describe/ready.py put together for this talk. Everything here
is ready-made; nothing waits for a model.
"""

import copy
import re

from . import maps, match

from describe import pictures as _library
from describe import check, colours, letters, parts, ready

FRENCH = [tuple(x.split(":")) for x in (
    "a:avion:plane b:ballon:ball c:chat:cat d:dauphin:dolphin e:escargot:snail f:fleur:flower g:gâteau:cake h:hibou:owl "
    "i:igloo:igloo j:jardin: k:koala:koala l:lune:moon m:maison:house n:nuage:cloud o:oiseau:bird p:pomme:apple q:quatre: "
    "r:robot:robot s:soleil:sun t:tortue:turtle u:usine: v:vélo: w:wagon: x:xylophone: y:yaourt: z:zèbre:zebra "
    "é:étoile:star è:mère: ê:fête: à:voilà: ç:garçon: î:île: ô:hôtel: ù:où: œ:œuf:egg").split()]
SETS = {
    "french letters": FRENCH,
    "alphabet": [(c, "", "") for c in "abcdefghijklmnopqrstuvwxyz"],
    "numbers": [(c, "", "") for c in "123456789"],
    "hindi letters": [(c, "", "") for c in "अआइईउऊएऐओऔकखगघचछजझटठ"],
}
PAIRS = [(p, p, p, p) for p in "cat dog sun moon star tree fish bird".split()]
# What the questions call a ready set, where it has another name there.
READY = {"animals and their babies": "animals and babies", "rubbish": "litter", "animals by where they live": "where animals live",
         "fruit or vegetables": "fruit and vegetables", "sums": "adding"}
START, NEXT, AGAIN = ("Start", "play"), ("Next", "play"), ("Again", "again")
_SHAPES = {"player": "robot", "point": "star", "life": "storm_cloud", "goal": "gem"}


def find(topic, part):
    """The ready block of this part about a topic, or None."""
    found = ready.find(READY.get(topic, topic), part) if topic else None
    return copy.deepcopy(found.blocks[part]) if found else None


def pictures_of(g, items):
    """The pictures these things name, put into the game; the rest go."""
    for item in items:
        for key in ("picture", "a_picture", "b_picture"):
            if key in item:
                g["pictures"].setdefault(item[key], {"library": item[key]})
    drop_unused(g, list(g["pictures"]))


def up(text):
    return text[:1].upper() + text[1:]


def picture(game, name, role="point"):
    """The key of a picture for `name`, put into the game if it was not
    there, and whether it is really that thing."""
    found = _library.find(name)
    key = found or _SHAPES[role]
    game["pictures"].setdefault(key, {"library": key})
    return key, bool(found)


def drop_unused(g, names):
    text = repr({k: v for k, v in g.items() if k != "pictures"})
    for name in names:
        if "'%s'" % name not in text:
            g["pictures"].pop(name, None)


def page(kind, words, button=None, pic=None):
    out = {"kind": kind, "words": words, "buttons": [{"label": button[0], "goes": button[1]}] if button else []}
    if pic:
        out["picture"] = pic
    return out


def call(g, title, subtitle="", blurb=""):
    """Its name, and what the console knows it by."""
    g["title"] = up(title)[:23].strip()
    g["subtitle"], g["blurb"] = subtitle or g["subtitle"], blurb or g["blurb"]
    short = re.sub(r"[^a-z0-9]", "", g["title"].lower()).lstrip("0123456789")[:15]
    g["id"] = short if len(short) > 1 else "mygame"


def nearest(topic, part):
    """The three ready sets closest to what nothing is ready about."""
    return match.near(topic, [n for n, s in ready.SETS.items() if part in s.blocks])


def topic_said(guess):
    """A ready set for what was said, where the topic heard has none. Another
    topic that was really named is the model's to write about."""
    part, topic = guess.main, guess.topic
    if part not in ("choose", "cards", "sort") or guess.set == "times tables" or len(guess.examples) > 1 or topic and find(topic, part):
        return
    found = ready.find(guess.words, part)
    if found and (not topic or topic.split()[-1] in " ".join((found.name,) + tuple(found.asked)).split()):
        guess.topic = found.name
        guess.said.add("topic")


def game(guess):
    """The first look for what match.guess() found."""
    topic_said(guess)
    part = guess.main
    g = {"braino_game": 1, "id": "mygame", "title": "My Game", "subtitle": "A game made here.", "blurb": "A game made by talking.",
         "letters": "plain", "look": {"ground": "night", "ink": "white", "accent": "sun"}, "parts": {"main": part, "also": []},
         "pages": [], "numbers": {"lives": 0, "seconds": 0, "goal": 0, "stages": 1, "speed": 1, "harder": "none"},
         "sounds": {"good": "coin", "bad": "wrong", "win": "victory", "lose": "game over"}, "pictures": {},
         "written_by": {}, "fits": {"how": "partly", "missing": guess.missing} if guess.missing else {"how": "yes"}}
    globals()["_" + part](g, guess)
    said = guess.numbers
    if part in ("choose", "cards", "sort", "beat", "board") and "lives" in said:
        lives(g, said["lives"])
    if part not in ("trace", "story") and "seconds" in said:
        clock(g, said["seconds"])
    if part in ("move", "beat") and "goal" in said:
        g["numbers"]["goal"] = said["goal"]
    if "harder" in said and part in ("move", "beat"):
        g["numbers"]["harder"] = "faster"
    return g


# ---- hearts, a clock, and the screen for losing by them
def lost(g, words, pic=None):
    g["pages"] = [p for p in g["pages"] if p["kind"] != "lost"]
    if words:
        g["pages"].append(page("lost", words, AGAIN, pic))


def lives(g, n):
    g["numbers"]["lives"] = n
    lost(g, ["Try again!"] if n or g["numbers"]["seconds"] else None)


def clock(g, n):
    g["numbers"]["seconds"] = n
    hearts = g["numbers"]["lives"]
    if g["parts"]["main"] == "move":
        # Without a number to reach, the clock is how the game ends, not how
        # it is lost.
        if hearts and any(t["touch"] == "life" for t in g["move"]["things"]):
            return
        lost(g, ["Time is up!"] if n and g["numbers"]["goal"] else None)
    elif g["parts"]["main"] == "beat":
        lost(g, ["Time is up!"] if (n or hearts) and g["numbers"]["goal"] else None)
    else:
        lost(g, ["Time is up!"] if n and not hearts else ["Try again!"] if hearts else None)


# ---- tracing
def trace_items(name, words="picture"):
    out = []
    for glyph, word, pic in SETS.get(name, SETS["alphabet"]):
        item = {"glyph": glyph}
        if word and words != "none":
            item["word"] = word
            if pic and words == "picture":
                item["picture"] = pic
        out.append(item)
    return out


def _trace(g, guess):
    name = guess.set or "alphabet"
    french = name == "french letters"
    if name == "shapes":
        _shapes(g, guess)
        return
    items = trace_items(name)[:26]      # the question adds the accents
    call(g, *(("French Writing", "Trace the letters in French.", "Letters in joined writing, each with a French word.") if french
              else ("Number Writing", "Trace each number.", "Follow each number with a finger.") if name == "numbers"
              else ("Letter Writing", "Trace each letter.", "Follow each letter with a finger.")))
    g["letters"] = "latin" if french else "plain"
    for item in items:
        if "picture" in item:
            g["pictures"][item["picture"]] = {"library": item["picture"]}
    hand = "hindi" if name == "hindi letters" else "cursive" if french or "joined" in guess.said else "print"
    g["trace"] = {"hand": hand, "guide": "dots", "care": 1, "round": min(guess.numbers.get("goal", 5), len(items)), "items": items}
    show = "a b c é ç" if french else " ".join(i["glyph"] for i in items[:3])
    g["pages"] = [page("start", ["{title}"] + ([show] if hand != "hindi" else []), START), page("play", ["{n} of {of}"]),
                  page("right", ["{it}", "Bravo !"] if french else ["Well done!"], NEXT), page("end", ["{score} letters traced"], AGAIN)]
    g["sounds"].update(good="correct", bad="none", lose="none")


def _shapes(g, guess):
    """Lines and shapes to go over, before there are letters."""
    guess.said.add("goal")      # the question of how many is about letters
    call(g, "Trace Shapes", "Trace each shape.", "Follow each line with a finger.")
    g["trace"] = dict(find("drawing shapes", "trace"), care=1)
    g["trace"]["round"] = min(guess.numbers.get("goal", 5), len(g["trace"]["items"]))
    g["pages"] = [page("start", ["{title}"], START), page("play", ["{n} of {of}"]), page("right", ["Well done!"], NEXT),
                  page("end", ["{score} shapes traced"], AGAIN)]
    g["sounds"].update(good="correct", bad="none", lose="none")


# ---- moving things
SEA = ("bubble", "fish", "jellyfish", "shell", "squid", "octopus", "crab")


def _throws(g, guess):
    """A player who throws: what is hit counts, what gets away takes a heart."""
    who, what, tool = guess.player or "robot", guess.good or "star", guess.tool
    # As it was said; else up from the seabed, or down from the sky.
    rises = guess.way == "rises" or not guess.way and (what in SEA or who == "diver")
    a, b, c = (picture(g, name, role)[0] for name, role in ((who, "player"), (what, "point"), (tool, "goal")))
    g["move"] = {"steer": "side to side", "things": [
        {"name": up(who)[:16], "picture": a, "moves": "player", "touch": "nothing", "many": 1, "big": 2},
        {"name": up(what)[:16], "picture": b, "moves": "rises" if rises else "falls", "touch": "nothing", "many": 4, "big": 1, "hit": "point", "away": "life"}],
        "throw": {"name": up(tool)[:16], "picture": c, "way": "down" if rises else "up", "many": 1}}
    g["numbers"].update(goal=20, speed=1, lives=guess.numbers.get("lives", 5), stages=3, harder="faster")
    call(g, "%s and %s" % (up(who), up(match.many(what))), "Do not let one get away.", "Hit them before they get away.")
    g["pages"] = [page("start", ["{title}"], START, a), page("play", ["-"]), page("between", ["Well done!", "Now they are faster."], ("Go on", "play"), b),
                  page("end", ["-"], AGAIN, a)]
    away(g, True)
    count(g)


def away(g, costs):
    """What one that gets away costs: nothing, a heart (True), or, with 1, the
    only heart there is."""
    it = next(t for t in g["move"]["things"] if t.get("hit") == "point")
    it["away"] = "life" if costs else "nothing"
    hurts = costs or any(t["touch"] == "life" for t in g["move"]["things"])
    hearts = g["numbers"]["lives"]
    g["numbers"]["lives"] = 0 if not hurts else 1 if costs == 1 and costs is not True else hearts if hearts > 1 else 5
    lost(g, [line("The %s got away." % match.many(it["name"].lower()), "One got away.")] if costs else ["Try again!"] if hurts else None, it["picture"])


HARDER = {"faster": "Now they are faster.", "more": "Now there are more."}


def harder(g, how):
    """How the stages go on; with "none" there is one, and nothing between."""
    pages = [p for p in g["pages"] if p["kind"] != "between"]
    if how != "none":
        it = next(t for t in g["move"]["things"] if t.get("hit") == "point")
        at = next(i for i, p in enumerate(pages) if p["kind"] == "play") + 1
        pages.insert(at, page("between", ["Well done!", HARDER[how]], ("Go on", "play"), it["picture"]))
    g["pages"] = pages
    g["numbers"].update(stages=1 if how == "none" else 3, harder=how)


def power(g, name):
    """Something rare that gives three throws at once for a while."""
    things = g["move"]["things"]
    old = [t["picture"] for t in things if t.get("hit") == "power"]
    things[:] = [t for t in things if t.get("hit") != "power"]
    g["move"].pop("power", None)
    if name:
        way = next(t["moves"] for t in things if t.get("hit") == "point")
        things.append({"name": up(name)[:16], "picture": picture(g, name)[0], "moves": way, "touch": "nothing", "many": 1, "big": 1, "hit": "power", "rare": True})
        g["move"]["power"] = {"does": "throw more", "seconds": 8}
    drop_unused(g, old)


def scores(thing):
    return parts.gives(thing, "point")


def jumps(g):
    return g["parts"]["main"] == "move" and g["move"]["steer"] == parts.JUMP


def stands(g):
    """The ground under a player who jumps: there, and told from what is behind."""
    if not jumps(g):
        g["move"].pop("ground", None)
    elif colours.contrast(g["move"].get("ground", g["look"]["ground"]), g["look"]["ground"]) < 1.5:
        g["move"]["ground"] = next(c for c in ("leaf", "sand", "night") if colours.contrast(c, g["look"]["ground"]) >= 1.5)


def _move(g, guess):
    if guess.tool:
        _throws(g, guess)
        return
    who, good = guess.player or "robot", guess.good or ("star" if not guess.bad else "")
    player, _ = picture(g, who, "player")
    things = [{"name": up(who)[:16], "picture": player, "moves": "player", "touch": "nothing", "many": 1, "big": 2}]
    if good:
        pic, _ = picture(g, good)
        things.append({"name": up(good)[:16], "picture": pic, "moves": guess.way or "falls", "touch": "point", "many": 3, "big": 1})
    over = "jumps" in guess.said and guess.bad
    if over and good:
        things[-1]["moves"] = parts.comes(parts.JUMP)
    g["move"] = {"steer": parts.JUMP if over else "side to side", "things": things}
    counts = good or over
    g["numbers"].update(goal=20 if counts else 0, speed=2, seconds=0 if counts else 60)
    stands(g)
    if over:
        call(g, "Jump, %s!" % up(who), "Tap to jump.", line("Jump over the %s%s." % (match.many(guess.bad), ", catch the %s" % match.many(good) if good else ""),
                                                            "Jump over what comes."))
    elif good:
        call(g, "%s and %s" % (up(who), up(match.many(good))), "Catch as many as you can.", "Catch what comes %s." % ("up" if guess.way == "rises" else "down"))
    else:
        call(g, "Run, %s!" % up(who), "Stay out of the way.", "Keep away from what falls down.")
    g["pages"] = [page("start", ["{title}"], START, player), page("play", ["-"]), page("end", ["-"], AGAIN, player)]
    danger(g, guess.bad, guess.numbers.get("lives", 3))
    count(g)


def line(*tries):
    """The first of these that a screen has room for whole: a word is never cut."""
    def long(text):
        for slot, room in letters.ROOM.items():
            text = text.replace("{%s}" % slot, "0" * room)
        return len(text)
    return next((t for t in tries if long(t) <= check.SHOWN), tries[-1])


def steered(g):
    """After another way to move: what counts, what ends the game and the words
    that say so are true of it again. A puddle that was jumped over gave points,
    and one that falls gives none."""
    n, things = g["numbers"], g["move"]["things"]
    if jumps(g) and not counted(g):
        for t in things:
            if t["touch"] == "life" and t["moves"] == "along":
                t["away"] = "point"
    if counted(g):
        if not n["goal"] and not n["seconds"]:
            n["goal"] = 20
    else:
        n["goal"], n["seconds"] = 0, n["seconds"] or 60
    hurts = [t for t in things if "life" in (t["touch"], t.get("away"))]
    many = counted(g)
    if hurts and n["goal"]:
        lost(g, [line(("Into the %s!" if jumps(g) else "The %s won.") % hurts[0]["name"].lower(), "Try again!"),
                 line("You %s {score} %s." % (_did(g), many), "You %s {score}." % _did(g))], hurts[0]["picture"])
    count(g)


def counted(g):
    good = [t for t in g["move"]["things"] if scores(t)]
    return match.many(good[0]["name"].lower()) if good else ""


def count(g):
    """The words that count, true of what is caught and of how it ends."""
    many = counted(g)
    for p in g["pages"]:
        if p["kind"] == "play":
            of = "{score}" + (" of {goal}" if g["numbers"]["goal"] else "")
            p["words"] = [line("%s %s" % (up(many), of), of)] if many else ["{time}"]
        if p["kind"] == "end":
            did = _did(g)
            p["words"] = [line("You %s {score} %s!" % (did, many), "You %s {score}!" % did) if many else "You did it!"]


def jumped_over(g):
    """What counts is what was jumped over."""
    return any(t.get("away") == "point" for t in g["move"]["things"])


def _did(g):
    """What was done to the things that count."""
    return "hit" if "throw" in g["move"] else "jumped over" if jumped_over(g) else "caught"


def danger(g, name, hearts=3):
    """The thing that takes a heart, in place of the one there was."""
    things = g["move"]["things"]
    old = [t["picture"] for t in things if t["touch"] == "life"]
    things[:] = [t for t in things if t["touch"] != "life"]
    if name:
        pic, _ = picture(g, name, "life")
        things.append({"name": up(name)[:16], "picture": pic, "moves": parts.comes(g["move"]["steer"], "life"), "touch": "life", "many": 2, "big": 2})
        if jumps(g) and not counted(g):
            things[-1].update(away="point", many=3)     # nothing to catch: what is jumped over counts
        many = counted(g)
        word = name.split()[0] if name in ("rain cloud", "storm cloud") else name
        lost(g, [line(("Into the %s!" if jumps(g) else "The %s won.") % word, "Try again!")] + ([line("You %s {score} %s." % (_did(g), many), "You %s {score}." % _did(g))] if many else []), pic)
    else:
        lost(g, ["Time is up!"] if g["numbers"]["seconds"] and g["numbers"]["goal"] else None)
    g["numbers"]["lives"] = hearts if name else 0
    drop_unused(g, old)


# ---- a board
def _board(g, guess):
    who, goal = guess.player or "robot", guess.good or "treasure"
    a, _ = picture(g, who, "player")
    b, _ = picture(g, goal, "goal")
    g["board"] = {"rows": maps.make(7, 7, {}), "legend": {"P": {"name": up(who)[:16], "picture": a, "is": "player"},
                                                         "G": {"name": up(goal)[:16], "picture": b, "is": "goal"}}}
    call(g, "%s Hunt" % goal.title(), "Find the way there.", "Step by step across a little map.")
    g["pages"] = [page("start", ["{title}"], START, a), page("play", ["Find the %s" % goal]), page("end", ["You found it!"], AGAIN, b)]
    if guess.bad:
        beside(g, "walker", guess.bad)


def beside(g, role, name):
    """A thing of this role on the map, in place of the ones there were."""
    legend = g["board"]["legend"]
    kinds = ("danger", "walker") if role in ("danger", "walker") else (role,)
    old = [legend.pop(k)["picture"] for k in list(legend) if legend[k]["is"] in kinds]
    if name:
        pic, _ = picture(g, name, "point" if role == "point" else "life")
        legend[{"danger": "D", "walker": "W", "point": "C"}[role]] = {"name": up(name)[:16], "picture": pic, "is": role}
    redraw(g)
    drop_unused(g, old)
    risky = any(t["is"] in ("danger", "walker") for t in legend.values())
    g["numbers"]["lives"] = (g["numbers"]["lives"] or 3) if risky else 0
    lost(g, ["Try another way."] if risky else ["Time is up!"] if g["numbers"]["seconds"] else None)


def redraw(g, wide=0, high=0):
    rows, legend = g["board"]["rows"], g["board"]["legend"]
    many = {"danger": 3, "walker": 1, "point": 3}
    g["board"]["rows"] = maps.make(wide or len(rows[0]), high or len(rows), {k: many[t["is"]] for k, t in legend.items() if t["is"] in many})


# ---- cards
def _cards(g, guess):
    pairs_of(g, guess.topic if find(guess.topic, "cards") else guess.near, min(max(guess.numbers.get("goal", 6), 3), 8))
    call(g, "Find the Pairs", "Turn two over.", "Turn two cards over and find the pairs.")
    g["pages"] = [page("start", ["{title}"], START), page("play", ["{score} pairs"]), page("end", ["All found!"], AGAIN)]


def pairs_of(g, topic, many=0):
    old = g.get("cards", {}).get("pairs", [])
    block = find(topic, "cards") or {"pairs": [{"a": up(a), "b": up(b), "a_picture": pa, "b_picture": pb} for a, b, pa, pb in PAIRS]}
    block["pairs"] = block["pairs"][:many or len(old)]
    g["cards"] = block
    pictures_of(g, block["pairs"])


def pairs_topic(g):
    """The ready set these pairs are of, or ""."""
    have = g["cards"]["pairs"][0]
    return next((name for name, s in ready.SETS.items() if have in s.blocks.get("cards", {}).get("pairs", [])), "")


# ---- a quiz
def ask(g, topic, tables=()):
    g["choose"] = (ready.tables(tables) if tables else None) or find(topic, "choose") or find("adding", "choose")
    pictures_of(g, g["choose"]["items"])


def _choose(g, guess):
    topic = "times tables" if guess.set == "times tables" else guess.topic or "adding"
    ask(g, topic if guess.set == "times tables" or find(topic, "choose") else guess.near, tuple(guess.tables))
    call(g, "%s Quiz" % topic, "Pick the right answer.", "Questions with answers to pick from.")
    g["pages"] = [page("start", ["{title}"], START), page("play", ["{n} of {of}"]), page("right", ["Yes!", "{it}"], NEXT),
                  page("wrong", ["It is this one:", "{it}"], NEXT), page("end", ["{score} right"], AGAIN)]
    if "goal" in guess.numbers:
        g["numbers"]["goal"] = min(guess.numbers["goal"], len(g["choose"]["items"]))


# ---- a story
def tale(who, pic, end="good"):
    last = {"both": "It gets dark. The %s goes home and will try again tomorrow." % who,
            "surprise": "Surprise! It is a party, and it is for the %s." % who}.get(end, "A door opens. It is warm inside, and there is soup.")
    return [{"n": 1, "text": "A %s wakes up and hears a sound outside." % who, "picture": pic,
             "choices": [{"say": "Go and look", "to": 2}, {"say": "Stay and listen", "to": 3}]},
            {"n": 2, "text": "There is a path with small footprints on it.",
             "choices": [{"say": "Follow them", "to": 4}, {"say": "Go the other way", "to": 5}]},
            {"n": 3, "text": "Somebody is singing, not far away.", "choices": [{"say": "Sing too", "to": 4}, {"say": "Stay quiet", "to": 5}]},
            {"n": 4, "text": "Somebody waves. The %s has found a friend." % who, "choices": []},
            {"n": 5, "text": last, "choices": []}]


def ready_story(g):
    """The ready set this story is, or ""."""
    have = g.get("story", {}).get("scenes")
    return next((name for name, s in ready.SETS.items() if have and have == s.blocks.get("story", {}).get("scenes")), "")


def _story(g, guess):
    who = guess.player or "robot"
    found = ready.find(guess.words, "story")
    text = " ".join(s["text"].lower() for s in found.blocks["story"]["scenes"]) if found else ""
    if found and (not guess.player or guess.player.split()[-1] in text):       # their hero is in it
        g["story"] = copy.deepcopy(found.blocks["story"])
        pictures_of(g, g["story"]["scenes"])
        pic = next(s["picture"] for s in g["story"]["scenes"] if "picture" in s)
        call(g, found.title, "You choose what happens.", "A story where you choose what happens.")
        g["pages"] = [page("start", ["{title}"], START, pic), page("play", ["{title}"]), page("end", ["The end."], AGAIN, pic)]
        guess.said |= {"player", "ending"}      # it has its own hero, and more than one end
        return
    pic, _ = picture(g, who, "player")
    g["story"] = {"scenes": tale(who, pic)}
    call(g, "The %s's Day" % who.title(), "You choose what happens.", "A story where you choose what happens.")
    g["pages"] = [page("start", ["{title}"], START, pic), page("play", ["{title}"]), page("end", ["The end."], AGAIN, pic)]


# ---- a beat
def _beat(g, guess):
    g["beat"] = {"pattern": "x.x.x.x.", "tempo": 100, "quicken": False}
    g["numbers"]["goal"] = 20
    call(g, "Tap the Beat", "Tap in time.", "Listen, and tap along in time.")
    g["pages"] = [page("start", ["{title}"], START), page("play", ["{score} of {goal}"]), page("end", ["{score} in time!"], AGAIN)]


# ---- sorting
def bins_of(g, topic):
    g["sort"] = find(topic, "sort") or find("rubbish", "sort")
    pictures_of(g, g["sort"]["items"])


def _sort(g, guess):
    bins_of(g, guess.near or " ".join([guess.topic] + guess.examples))
    call(g, "Where Does It Go?", "Put each where it belongs.", "Put each thing where it belongs.")
    g["pages"] = [page("start", ["{title}"], START), page("play", ["{n} of {of}"]), page("right", ["Yes!"], NEXT),
                  page("wrong", ["Not there."], NEXT), page("end", ["{score} right"], AGAIN)]
