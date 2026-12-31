# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The important words of an idea, found at once and with no model.

guess(words) names the part a game is mostly made of, who is in it, what is
caught and what is feared, numbers, a ready set, and whether the idea needs
something no part can do. It is a table (words.json) and a few rules, takes
about a millisecond, and says how sure it is: under SURE the talk waits for
shows pictures, and never pretends.
"""

import json
import re
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
WORDS = json.loads((HERE / "words.json").read_text(encoding="utf-8"))
PARTS = ("choose", "trace", "move", "board", "cards", "story", "beat", "sort")
# Over both of these it is sure, and a game is begun on its word alone. Set on
# ideas it had not seen: wrong and sure is worse than asking with pictures.
SURE, HEAVY = 0.7, 4
LEAST = 3           # under this weight it has no opinion at all

# What can be made of an idea when all that was heard is what no part can do.
NEAREST = {"days": "sort", "typing": "choose", "speech": "choose", "photo": "cards", "internet": "choose",
           "many players": "move", "free drawing": "trace", "physics": "move"}

NUMBERS = {w: n for n, w in enumerate(
    "zero one two three four five six seven eight nine ten eleven twelve".split())}
NUMBERS.update({"thirteen": 13, "fourteen": 14, "fifteen": 15, "sixteen": 16, "seventeen": 17,
                "eighteen": 18, "nineteen": 19, "twenty": 20, "thirty": 30, "forty": 40, "fifty": 50,
                "sixty": 60, "seventy": 70, "eighty": 80, "ninety": 90, "hundred": 100, "a hundred": 100, "dozen": 12})
WORD_OF = {n: w for w, n in NUMBERS.items() if w not in ("a hundred", "dozen")}


def _pattern(text):
    text = text.strip()
    text = re.sub(r"(?<![.\w)\]])\*|(?<=\w)\*", r"\\w*", text)
    return re.compile(r"(?<!\w)(?:%s)(?!\w)" % text)


_PARTS = {p: [(_pattern(k), w) for k, w in table.items()] for p, table in WORDS["parts"].items()}
_MISSING = {m: [_pattern(k) for k in ks] for m, ks in WORDS["missing"].items()}
_SETS = {s: [_pattern(k) for k in ks] for s, ks in WORDS["sets"].items()}
_AFTER = {k: [_pattern(p) for p in ps] for k, ps in WORDS["after"].items()}
_ABOUT = [_pattern(p) for p in WORDS["topics"]["about"]]
_KNOWN = [(_pattern(p), t) for p, t in WORDS["topics"]["known"].items()]
# The last row is for what no other is near to.
_NEAR = [(ks and _pattern("|".join(ks.split())), sets.split("|")) for ks, sets in WORDS["near"]]
_DESCRIBING, _STOPS = set(WORDS["describing"]), set(WORDS["stops"])
_NOT_THINGS = set(WORDS["not_things"])
_ACTORS = re.compile(r"(?<!\w)(?:%s)(?!\w)" % "|".join(sorted(WORDS["actors"], key=len, reverse=True)))


_none_yet = set          # the class below has a field called set


@dataclass
class Guess:
    main: str = ""
    also: list = field(default_factory=list)
    sure: float = 0.0
    weight: int = 0     # how much was heard for it
    maybe: list = field(default_factory=list)   # the likeliest parts, for pictures when it is not sure
    player: str = ""
    good: str = ""
    bad: str = ""
    set: str = ""
    topic: str = ""
    missing: str = ""
    near: str = ""      # the ready set that stands in for the topic until there is more
    tool: str = ""      # what the player throws
    way: str = ""       # "falls" or "rises", where somebody said so
    words: str = ""     # what was said, for the ready sets
    numbers: dict = field(default_factory=dict)
    said: object = field(default_factory=_none_yet)      # what need not be asked: "lives", "goal", ...
    tables: list = field(default_factory=list)  # times tables: which
    examples: list = field(default_factory=list)  # words given after a colon or "like"

    @property
    def certain(self):
        return bool(self.main) and self.sure >= SURE and self.weight >= HEAVY


def plain(text):
    """Lower case, straight apostrophes, no other punctuation than a comma,
    a colon and a full stop, one space between words."""
    text = text.lower().replace("’", "'").replace("‘", "'").replace("-", " ")
    text = re.sub(r"[^\w\s',.:]", " ", text)
    text = re.sub(r"\b(um+|uh+|er+m*|hmm+|oh|okay|ok|well|like,)\b,?", " ", text)
    return re.sub(r"\s+", " ", text).strip()


_UNIT = "one|two|three|four|five|six|seven|eight|nine"
_TENS = "twenty|thirty|forty|fifty|sixty|seventy|eighty|ninety"
_SMALL = r"(?:(?:%s)(?:[ -](?:%s))?|%s)" % (_TENS, _UNIT, "|".join(w for w, n in NUMBERS.items() if n < 20))
_SPOKEN = re.compile(r"(?<![\w'])(?:(?:(?P<many>%s|a) )?(?P<hundred>hundred)(?:(?: and)? (?P<rest>%s))?|(?P<small>%s)|(?P<dozen>dozen))(?![\w'])" % (_UNIT, _SMALL, _SMALL), re.I)
_NOT_ONE = re.compile(r"\b(?:the|this|that|which|right|wrong) $", re.I)


def _small(text):
    return sum(NUMBERS[w] for w in re.split("[ -]", text.lower())) if text else 0


def figures(text):
    """`text` with its numbers in figures: the hearing writes "8" where another
    time it writes "eight", and both have to be the same answer."""
    def figure(m):
        if m["small"] and m["small"].lower() == "one" and _NOT_ONE.search(text[:m.start()]):
            return m.group()            # "that one" is no number
        if m["hundred"]:
            return str(100 * (_small(m["many"]) if m["many"] and m["many"].lower() != "a" else 1) + _small(m["rest"]))
        return "12" if m["dozen"] else str(_small(m["small"]))
    return _SPOKEN.sub(figure, re.sub(r"(?<=\d),(?=\d{3}(?!\d))", "", text))


_SPELT = re.compile(r"\bin (?:words|letters|full)\b|\bspel(?:l|ls|t|led|ling)\b|\bwrite (?:out|down)\b|\bwritten\b", re.I)


def asks_the_word(question):
    """"How do you write 8 in words?": there "eight" and "8" are not the same."""
    return _SPELT.search(question) is not None


# What is heard where a number was said. Only a number where one was asked for,
# or right before what is counted: "to" and "for" are mostly just that.
_ALIKE = {"won": "1", "to": "2", "too": "2", "for": "4", "fore": "4", "ate": "8"}
_COUNTED = r"(?:hearts?|lives|life|seconds?|minutes?|points?|questions|pairs|rounds|stars|times)"
_ALIKE_COUNTED = re.compile(r"(^|\b(?:with|has|have|had|gets?|give (?:me|it|him|her|us|them)|make it|want|only|just) )(%s)(?= %s\b)" % ("|".join(_ALIKE), _COUNTED))
_ALIKE_ALONE = re.compile(r"^((?:maybe |just |only |make it |i want |i think |number |it is |it's )?)(%s)$" % "|".join(_ALIKE))


def counted(text, asked=False):
    """`text`, plain, with "to hearts" as "2 hearts"; `asked`: a number was
    asked for, so that "too" by itself is one as well."""
    text = _ALIKE_COUNTED.sub(lambda m: m[1] + _ALIKE[m[2]], text)
    return _ALIKE_ALONE.sub(lambda m: m[1] + _ALIKE[m[2]], text) if asked else text


def number_in(text):
    """The first number said, in figures or in words; None if there is none."""
    m = re.search(r"\d+", figures(text))
    return int(m.group()[:6]) if m else None


def in_words(n):
    if n in WORD_OF:
        return WORD_OF[n]
    if 20 < n < 100:
        return "%s-%s" % (WORD_OF.get(n // 10 * 10, ""), WORD_OF[n % 10]) if n // 10 * 10 in WORD_OF else str(n)
    return str(n)


def one(word):
    """A single one of it: stars, star; babies, baby; foxes, fox."""
    last = word.split(" ")[-1]
    if last in _ODD_PLURALS:
        single = _ODD_PLURALS[last]
    elif re.search(r"(ss|us|is)$", last) or len(last) < 4:
        single = last
    elif last.endswith("ies") and len(last) > 4:
        single = last[:-3] + "y"
    elif re.search(r"(ches|shes|xes|sses|zzes|toes)$", last):
        single = last[:-2]
    else:
        single = last[:-1] if last.endswith("s") else last
    return word[:len(word) - len(last)] + single


_ODD_PLURALS = {"mice": "mouse", "geese": "goose", "leaves": "leaf", "wolves": "wolf", "fish": "fish",
                "sheep": "sheep", "teeth": "tooth", "feet": "foot", "knives": "knife", "cheese": "cheese",
                "honey": "honey", "food": "food", "treasure": "treasure", "gold": "gold", "bus": "bus",
                "bananas": "banana", "shoes": "shoe", "cookies": "cookie", "movies": "movie", "keys": "key"}
_NO_PLURAL = {"fish", "sheep", "cheese", "honey", "food", "treasure", "gold", "rain", "snow", "fire", "water", "money", "lava"}


def many(word):
    """More than one of it."""
    last = word.split(" ")[-1]
    for p, s in _ODD_PLURALS.items():
        if s == last:
            return word[:len(word) - len(last)] + p
    if last in _NO_PLURAL or last.endswith(("s", "fish")):
        return word
    if last.endswith("y") and last[-2:-1] not in "aeiou":
        return word[:-1] + "ies"
    return word + ("es" if re.search(r"(ch|sh|x|ss|z)$", last) else "s")


def thing_at(text):
    """The thing named at the start of `text`: its last word, with the one
    before it where the two are one name (rain cloud, tennis ball)."""
    found = []
    for w in re.findall(r"[^\W\d_]+(?:'s)?|[,.:]", text):
        if w in ",.:" or (w in _STOPS and w not in ("rain",)):
            if found or w in ",.:" or w not in _DESCRIBING:
                break
            continue
        if w in _DESCRIBING:
            if found:
                break
            continue
        if w.endswith(("ing", "ly", "'s")) and w not in ("ring", "king", "wing", "string", "butterfly", "fly", "lightning"):
            if found:
                break
            continue
        found.append(w)
        if len(found) == 3:
            break
    if len(found) == 3:
        found = found[:2]
    if len(found) == 2 and found[1] in _VERBS:
        found = found[:1]
    name = " ".join(found)
    return one(name) if name and found[-1] not in _NOT_THINGS and len(name) <= 16 else ""


_VERBS = {"catches", "eats", "collects", "slowly", "moves", "stops", "turns", "sleeps", "tries", "flying",
          "drops", "hides", "opens", "waits", "hops", "climbs", "follows", "drives", "takes", "walks",
          "drawer", "puts", "sleeping"}


def _after(kind, text):
    for p in _AFTER[kind]:
        for m in p.finditer(text):
            thing = thing_at(text[m.end():])
            if thing:
                yield m.start(), thing


_CREATURES = set("""alligator angel ant astronaut bat bear beaver bee beetle bird boy bunny butterfly camel cat caterpillar chick chicken
clown cow crab crocodile deer dinosaur diver dog dolphin donkey duck eagle elephant elf explorer fairy firefighter fish fox frog giraffe
girl goat gorilla hamster hedgehog hen hippo horse kangaroo king kitten knight koala ladybird lamb lion lizard mermaid mole monkey mouse
ninja octopus otter owl panda parrot penguin pig pirate pony prince princess puppy queen rabbit raccoon rat robot seal sheep sloth snail
squirrel superhero tiger tortoise turtle unicorn whale witch wizard wolf worm zebra""".split())
_FEARED = {"ghost", "monster", "dragon", "spider", "snake", "shark", "troll", "zombie", "skeleton", "bug"}
_FINDS = {"gem", "diamond", "jewel", "key", "door", "cheese", "honey", "star", "crown", "castle", "egg", "cake", "flag", "coin", "carrot",
          "banana", "bone", "nut", "acorn", "ring", "house", "nest", "exit", "treasure"}
_CHASES = re.compile(r"(?:an? |the )?(?:\w+ ){1,2}(?:that|who|which|to) (?:chases?|follows?|hunts?|catch(?:es)?)\b")


def _on_the_map(text):
    """(who, the goal, who is feared) in "a maze with a fox and a treasure":
    what is only listed, with nobody said to do anything."""
    m = re.search(r"\bwith (.+)", text)
    who = goal = feared = ""
    for said in re.split(r"[,.:]| and | with |\bwhere\b", m.group(1)) if m else ():
        said = said.strip()
        name = thing_at(said)
        last = name.split(" ")[-1]
        if last in _FEARED or last in _CREATURES and _CHASES.match(said):
            feared = feared or name
        elif last in _CREATURES:
            who = who or name
        elif last in _FINDS:
            goal = goal or name
    if not who and feared == "dragon" and "dragons" not in text and not _CHASES.search(text):
        who, feared = feared, ""        # a dragon alone is who one plays
    if not goal:
        m = re.search(r"\b(?:look(?:s|ing)? for|find(?:s|ing)?|search(?:es|ing)? for|gets? to|reach(?:es)?) (.+)", text)
        name = thing_at(m.group(1)) if m else ""
        goal = name if name.split(" ")[-1] in _FINDS else ""
    return who, goal, feared


def _player(text):
    m = re.search(r"\b(?:you are|you're|i am|i'm|you play) (?:an? |the )(.*)", text)
    if m and thing_at(m.group(1)):
        return thing_at(m.group(1))
    m = re.search(r"\b(?:story|stories|game|tale|adventure) (?:about|with|of) (.*)", text)
    if m and re.match(r"(?:an? |the )", m.group(1)) and thing_at(m.group(1)) and not _CHASES.match(m.group(1)):
        return thing_at(m.group(1))
    for a in _ACTORS.finditer(text):
        if re.match(r"(?:that |which |who )?(?:chases?|follows?|hunts?) (?:you|me|us|him|her|it)\b", text[a.start():]):
            continue            # it comes after the player, so it is not the player
        before = re.split(r"[,.:]|\b(?:where|and|but|if|when|there's|there is|is|then)\b", text[:a.start()])[-1]
        words = re.findall(r"[^\W\d_]+", before)
        name = thing_at(" ".join(words[-3:]))
        if name:
            return name
    m = re.search(r"\b(?:steer|move|drive|help|guide|fly) (an? |the )(.*)", text)
    return thing_at(m.group(2)) if m else ""


_RISING = re.compile(r"\b(?:rising|rises?|float(?:s|ing)? up|(?:comes?|coming|goes|going) up)\b")
_OVER = re.compile(r"\b(?:jump|hop|leap)\w* over\b")
_FALLING = re.compile(r"\b(?:falling|falls?|drop(?:s|ping) down|(?:comes?|coming) down)\b")
_LIVES = re.compile(r"(\w+)\s+(?:\w+\s+)?(?:lives|life|hearts?)\b")


def guess(text):
    text = counted(plain(text))
    g = Guess(words=text)
    g.way = "rises" if _RISING.search(text) else "falls" if _FALLING.search(text) else ""
    weights = {p: sum(w for pattern, w in table if pattern.search(text)) for p, table in _PARTS.items()}
    order = sorted(PARTS, key=lambda p: -weights[p])
    total = sum(weights.values())
    g.maybe = [p for p in order if weights[p] > 0][:3]
    if weights[order[0]] >= LEAST:
        g.weight = weights[order[0]]
        g.main = order[0]
        # How far ahead of the next one, and what share of all that was heard.
        g.sure = round((weights[order[0]] - 0.5 * weights[order[1]]) / total, 2)
    g.missing = next((m for m, ps in _MISSING.items() if any(p.search(text) for p in ps)), "")
    if g.missing and not g.main:
        g.main = NEAREST[g.missing]     # not sure of it: something to offer
    g.set = next((s for s, ps in _SETS.items() if any(p.search(text) for p in ps)), "")
    if g.set in ("numbers", "own letters", "hindi letters", "russian letters", "french letters", "shapes") \
            and g.main not in ("trace", ""):
        g.set = ""
    if g.main == "trace" and g.set not in ("numbers", "own letters", "hindi letters", "russian letters",
                                           "french letters", "shapes"):
        g.set = "alphabet"
    if g.main != "trace" and g.main != "choose":
        g.set = ""

    if g.main in ("move", "board", "story", ""):
        g.player = _player(text)
        bads = [(at, t) for at, t in _after("bad", text) if t != g.player]
        for p in _AFTER["chasers"]:
            for m in p.finditer(text):
                before = re.split(r"[,.:]|\b(?:and|but|if|when|before)\b", text[:m.start()])[-1]
                t = thing_at(before)
                if t and t != g.player:
                    bads.append((m.start(), t))
        g.bad = min(bads)[1] if bads else ""
        goods = [t for _at, t in sorted(_after("good", text)) if t not in (g.player, g.bad)]
        g.good = goods[0] if goods else ""
        if not g.good:
            m = re.search(r"(.*?)\bfall(?:s|ing)?\b", text)
            t = thing_at(m.group(1)) if m else ""
            g.good = t if t not in (g.player, g.bad) else ""
        if g.main == "board" and not g.good and "treasure" in text:
            g.good = "treasure"
        if g.main == "board":
            who, goal, feared = _on_the_map(text)
            g.player = g.player or who
            g.good = g.good or (goal if goal != g.player else "")
            g.bad = g.bad or (feared if feared not in (g.player, g.good) else "")

    m = _LIVES.search(text)
    lives = number_in(m.group(1)) if m else None
    if lives is None and m:
        lives = number_in(m.group(0))
    if lives is not None and 1 <= lives <= 9:
        g.numbers["lives"] = lives
    m = re.search(r"(\w+(?:[ -]\w+)?)\s+(seconds?|minutes?)\b", text)
    if m and number_in(m.group(1)):
        g.numbers["seconds"] = min(300, number_in(m.group(1)) * (60 if m.group(2).startswith("min") else 1))
    m = re.search(r"(\w+)\s+(?:questions|points|rounds|in one go|to win)\b", text)
    if m and number_in(m.group(1)):
        g.numbers["goal"] = min(50, max(1, number_in(m.group(1))))
    if re.search(r"\b(faster|harder|quicker)\b", text):
        g.numbers["harder"] = "faster"
    g.said = set(g.numbers)
    tool, at = _throw(text)
    if tool and (g.main == "move" or not g.certain):
        g.main, g.sure, g.tool = "move", max(g.sure, SURE), tool
        g.weight = max(g.weight, HEAVY)
        g.good, g.set = at, "throws"
        if not g.player:
            who = _THROWER.search(text)
            g.player = who.group() if who else ""
        g.player = "" if g.player == g.good else g.player
        g.bad = "" if g.bad in (g.good, g.tool) else g.bad
        g.said |= {"throws", "side"}
    if g.main == "move" and g.bad and not g.tool and _OVER.search(text):
        g.said |= {"jumps", "side"}         # a tap lifts it, and that is not asked any more
    if g.bad:
        g.said.add("danger")
    for name, pattern in (("small", r"\bsmall letters?|lower ?case\b"), ("accents", r"\baccents?\b"),
                          ("words", r"\bwords?\b|\bpictures? with\b"), ("ending", r"\bend(s|ing|ings)?\b|\bsad\b"),
                          ("joined", r"\bcursive|joined up|handwriting\b"), ("side", r"\balong the bottom|side to side|left and right\b"),
                          ("what", r"\b(animals|opposites|babies|colou?rs|numbers|same)\b")):
        if re.search(pattern, text):
            g.said.add(name)
    if g.set == "times tables":
        cut = re.split(r"\bbecause\b", text)[0]
        g.tables = sorted({n for n in (number_in(w) for w in re.findall(r"\w+", cut)) if n and 2 <= n <= 12})
        if "goal" in g.numbers and g.numbers["goal"] in g.tables and len(g.tables) > 1:
            g.tables.remove(g.numbers["goal"])
    if g.main in ("choose", "cards", "sort"):
        g.topic = next((t for p, t in _KNOWN if p.search(text)), "")
        for p in _ABOUT:
            m = p.search(text)
            rest = text[m.end():] if m else ""
            if rest and not re.match(r"\s*(what|how|which|to|that|english|ten)\b", rest):
                words = []
                for w in re.findall(r"[^\W\d_]+", re.split(r"[,.:]|\bwith\b|\bfor\b|\band\b", rest)[0]):
                    if w not in ("the", "a", "an", "of", "my", "all", "in") or words:
                        words.append(w)
                topic = " ".join(words[:3])
                if topic and len(topic) <= 24 and not (set(words) & (_NOT_THINGS - {"numbers", "letters", "words"})):
                    g.topic = topic
                    break
        if g.topic:
            g.said.add("topic")
        g.examples = examples(text)
    return g


_HITS = r"(?:bursts?|pops?|hits?|catch(?:es)?|zaps?|knocks?|squirts?|splash(?:es)?|break(?:s)?)"


def near(topic, blocks, many=3):
    """The names of the ready sets closest to `topic`, of those that `blocks`
    has: volcanoes are nearer to animals and planets than to sums."""
    text, names = plain(topic), []
    rows = [sets for pattern, sets in _NEAR if pattern and pattern.search(text)] + [_NEAR[-1][1]]
    for sets in rows:
        names += [n for n in sets if n in blocks and n not in names]
    return names[:many]


def _throw(text):
    """(what is thrown, at what): "throws snowballs at the ice", "bursts
    bubbles with a harpoon"."""
    m = re.search(r"\bthrow(?:s|ing)? (.+?) at (.+)", text)
    if m and thing_at(m.group(1)) and thing_at(m.group(2)):
        return thing_at(m.group(1)), thing_at(m.group(2))
    m = re.search(r"\b%s (.+?) with (?:an? |the |his |her |its |their )(.+)" % _HITS, text)
    if m and thing_at(m.group(1)) and thing_at(m.group(2)) and thing_at(m.group(2)) not in _HELD:
        return thing_at(m.group(2)), thing_at(m.group(1))
    # Said in bits: "diver, harpoon, bubbles". What nobody has but to throw,
    # and something that can be hit with it.
    tool, at = _THROWN.search(text), _TARGET.search(text)
    return (one(tool.group()), one(at.group())) if tool and at else ("", "")


_THROWN = re.compile(r"\b(?:harpoons?|snowballs?|water balloons?|boomerangs?|darts?)\b")
_TARGET = re.compile(r"\b(?:bubbles?|balloons?|stars?|jellyfish|rings?|apples?|coconuts?|icicles?|clouds?|leaves|cans|targets?)\b")
_THROWER = re.compile(r"\b(?:diver|pirate|bear|robot|knight|penguin|monkey|wizard|snowman|captain|mermaid|fisherman|cowboy)\b")


# What a player catches with in the hand: nothing is thrown.
_HELD = {"net", "basket", "bucket", "plate", "hand", "mouth", "tail", "finger", "bat", "racket", "nose", "friend", "hat", "bag", "bowl", "tongue"}


def examples(text):
    """The words somebody lists: "paper, plastic, glass and food"."""
    best = []
    for run in re.findall(r"(?:[^\W\d_]+(?: [^\W\d_]+)?, )+(?:and |or )?[^\W\d_]+(?: (?:and|or) [^\W\d_]+)?", text):
        words = [re.sub(r"^(?:and|or|the|a) ", "", w).strip() for w in re.split(r", (?:and |or )?| and | or ", run)]
        while words and (len(words[0].split()) > 1 or words[0] in _NOT_THINGS or words[0] in _STOPS):
            words.pop(0)
        words = [w for w in words if w and w not in _STOPS and len(w) <= 16 and " " not in w]
        if len(words) > len(best):
            best = words
    return best if len(best) >= 2 else []
