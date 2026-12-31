# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""The ready sets: content a game can have at once, right and spelt right,
with no model.

    ready.find("i want to practise my times tables")  -> the set, or None
    ready.SETS["times tables"].blocks["choose"]       -> a block of a description

What Braino already has is read from its own source, so the two cannot come to
differ: the handwriting (strokes.py), the Spanish words (SpanishCourse.h), the
countries and capitals (CountryDataTable.cpp, CountryNameKeys.cpp). The rest was
written for Braino. All of it is GPL-3.0-or-later like the rest; `source` of
each set says where it is from.
"""

import json
import re
from collections import namedtuple
from pathlib import Path

from . import ROOT, letters, strokes

# title: a name for a game of it; asked: words a person asks for it by; blocks: {part: block}
Set = namedtuple("Set", "name title asked source blocks")
OURS = "written for Braino"
LICENCE = "GPL-3.0-or-later"
SETS = {}


def _set(name, title, asked, source=OURS, **blocks):
    SETS[name] = Set(name, title, [name] + [a.strip() for a in asked.split(",") if a.strip()], source, blocks)


def _rows(text):
    return [[c.strip() for c in line.split("|")] for line in text.strip().splitlines()]


def _trace(hand, rows, care=2, round_=5):
    items = []
    for glyph, word, picture in rows:
        items.append(dict([("glyph", glyph)] + [("word", word)] * bool(word) + [("picture", picture)] * bool(picture)))
    return {"hand": hand, "guide": "dots", "care": care, "round": min(round_, len(items)), "items": items}


def _ask(rows, others=None):
    """Questions with an answer each. The wrong ones are other answers of the
    same set, each question's own three, never one that is right for it too."""
    answers = others or list(dict.fromkeys(r[1] for r in rows))
    items = []
    for i, (ask, answer, *picture) in enumerate(rows):
        pool = [a for a in answers if a != answer]
        step = max(1, len(pool) // 3)
        wrong = list(dict.fromkeys(pool[(i + k * step) % len(pool)] for k in range(3)))
        item = {"ask": ask, "answer": answer, "wrong": wrong}
        if picture and picture[0]:
            item["picture"] = picture[0]
        items.append(item)
    return {"order": "mixed", "items": items}


def _pairs(rows):
    pairs = []
    for a, b, *pics in rows:
        pair = {"a": a, "b": b}
        for key, pic in zip(("a_picture", "b_picture"), pics):
            if pic:
                pair[key] = pic
        pairs.append(pair)
    return {"pairs": pairs}


def _sort(bins, rows):
    names = [b[0] for b in bins]
    return {"bins": [dict({"name": n}, **({"picture": p} if p else {})) for n, p in bins],
            "items": [dict([("thing", thing)] + [("picture", pic)] * bool(pic) + [("bin", names.index(where))])
                      for thing, where, pic in rows]}


# ---- letters to write -------------------------------------------------------

# The French letters and words are the storyboard's game, written out there once.
_FRENCH = json.loads(Path(__file__).with_name("fixtures").joinpath("french_writing.json").read_text(encoding="utf-8"))
ENGLISH = _rows("""
a | apple | apple
b | bee | bee
c | cat | cat
d | dog | dog
e | egg | egg
f | fish | fish
g | goat | goat
h | house | house
i | igloo | igloo
j | jam | jam
k | key | key
l | lion | lion
m | moon | moon
n | nest | nest
o | orange | orange
p | pig | pig
q | queen | queen
r | robot | robot
s | sun | sun
t | tree | tree
u | umbrella | umbrella
v | van | van
w | whale | whale
x | fox | fox
y | yacht | boat
z | zebra | zebra
""")
_set("french letters", "French Writing", "french handwriting, french writing, french alphabet, french cursive, write french",
     "words: written for Braino; letters: Braino's Cursive and Trace",
     trace=_FRENCH["trace"])
_set("joined letters", "Joined Writing", "joined writing, cursive, handwriting, joined up writing, cursive alphabet",
     "words: written for Braino; letters: Braino's Cursive", trace=_trace("cursive", ENGLISH))
_set("letters", "Letters", "alphabet, abc, small letters, trace letters, writing letters, print letters",
     "words: written for Braino; letters: Braino's Trace", trace=_trace("print", ENGLISH))
_set("capital letters", "Big Letters", "capitals, capital letter, upper case, uppercase, big letters",
     "words: written for Braino; letters: Braino's Trace",
     trace=_trace("print", [(g.upper(), w.capitalize(), p) for g, w, p in ENGLISH]))
NUMBERS = ("one two three four five six seven eight nine ten eleven twelve").split()
_set("writing numbers", "Writing Numbers", "trace numbers, trace the numbers, tracing numbers, trace the number, write numbers, digits",
     "numbers: Braino's Trace", trace=_trace("print", [(str(n), NUMBERS[n - 1], "") for n in range(1, 10)]))
# How each Hindi letter is said, in Roman letters, by its place in Likho's own order.
HINDI = ("a aa i ii u uu ri e ai o au an ah ka kha ga gha nga cha chha ja jha nya ta tha da dha na ra rha ta tha da dha na "
         "pa pha ba bha ma ya ra la va sha sha sa ha ksha tra gya shra").split()


def _hindi():
    shown = strokes.letters("hindi")
    return [(c, say, "") for c, say in zip(shown, HINDI, strict=True)][:40]


_set("hindi letters", "Hindi Letters", "hindi, hindi alphabet, hindi writing, devanagari, write hindi",
     "letters: Braino's Likho", trace=_trace("hindi", _hindi()))


# ---- numbers ----------------------------------------------------------------

UNSHOWN = 13           # in nothing the maker brings: the owner's rule


def _near(right, by):
    """Three answers somebody who slipped would give."""
    out = []
    for n in [right + s * b for b in by for s in (1, -1)] + [right + 1, right + 2, right + 3, right + 4]:
        if n > 0 and n not in (right, UNSHOWN) and str(n) not in out:
            out.append(str(n))
    return out[:3]


def _sums(rows):
    return {"order": "mixed", "items": [{"ask": "%d %s %d = ?" % (a, sign, b), "answer": str(n), "wrong": _near(n, by)}
                                        for a, sign, b, n, by in rows if UNSHOWN not in (a, b, n)]}


def table(n):
    """One times table, from 1 to 12."""
    return _sums([(k, "x", n, k * n, (n, 1)) for k in range(1, 13)])


_TABLES = [(a, "x", b, a * b, (b, a)) for a in range(2, 10) for b in range(2, 10) if (a * 3 + b * 5) % 8 in (0, 1, 3, 4, 6)]
_set("times tables", "Times Tables", "times table, multiplication, multiply, multiplying, times", choose=_sums(_TABLES[:40]))
for _n in range(2, 13):
    _set("%d times table" % _n, "%s Times" % NUMBERS[_n - 1].capitalize(),
         "%s times table, times table of %d, times %d, %s times" % (NUMBERS[_n - 1], _n, _n, NUMBERS[_n - 1]), choose=table(_n))
_set("adding", "Adding Up", "add, addition, plus, sums, adding up",
     choose=_sums([(a, "+", b, a + b, (1, 2)) for a in range(1, 11) for b in range(1, 11)
                   if a + b <= 20 and (a * 7 + b * 3) % 5 in (1, 3)][:40]))
_set("taking away", "Taking Away", "subtract, subtraction, minus, take away",
     choose=_sums([(a, "-", b, a - b, (1, 2)) for a in range(3, 21) for b in range(1, 11)
                   if a - b > 0 and (a * 7 + b * 3) % 5 == 1][:40]))
_COUNTED = ("star", "apple", "fish", "balloon", "ladybird", "carrot", "duck", "strawberry", "butterfly", "heart", "key", "bee")
_set("counting", "Count Them", "count, counting things, count to ten, how many",
     choose={"order": "mixed", "items": [
         {"ask": "How many are there?", "picture": _COUNTED[(n - 1 + k * 5) % 12], "count": n, "answer": str(n), "wrong": _near(n, (1, 2))}
         for k in range(2) for n in range(1, 11)]})
_set("number words", "Number Words", "numbers in words, spell numbers, words for numbers",
     cards=_pairs([(str(n), NUMBERS[n - 1]) for n in range(1, 11)]),
     choose=_ask([("Which word is %d?" % n, NUMBERS[n - 1]) for n in range(1, 13)]))


# ---- things to know ---------------------------------------------------------

def _what(rows, ask):
    return _ask([(ask, name, pic) for name, pic in rows])


ANIMALS = [(p.replace("_", " "), p) for p in
           "bat bear bee butterfly camel cat cow crab deer dog dolphin duck elephant fish fox frog giraffe goat hedgehog horse "
           "koala lion monkey mouse octopus owl panda parrot penguin pig rabbit shark sheep snail snake spider swan tiger turtle "
           "zebra".split()]
_set("animals", "Animal Quiz", "animal, animal quiz, animal names, zoo",
     choose=_what(ANIMALS, "What is this animal?"),
     cards=_pairs([(n, n, p, "") for n, p in ANIMALS if p in "bear cat dog duck fox frog lion owl pig rabbit".split()]),
     sort=_sort([("Two legs", "chick"), ("Four legs", "dog"), ("Six legs", "bee"), ("Eight legs", "spider")], _rows("""
duck | Two legs | duck
owl | Two legs | owl
penguin | Two legs | penguin
parrot | Two legs | parrot
cow | Four legs | cow
horse | Four legs | horse
tiger | Four legs | tiger
zebra | Four legs | zebra
ant | Six legs | ant
ladybird | Six legs | ladybird
butterfly | Six legs | butterfly
""") + [["spider", "Eight legs", "spider"]]))
BABIES = _rows("""
dog | puppy | dog
cat | kitten | cat
cow | calf | cow
horse | foal | horse
sheep | lamb | sheep
pig | piglet | pig
duck | duckling | duck
hen | chick | hen
swan | cygnet | swan
lion | cub | lion
""")
_set("animals and babies", "Babies", "baby animals, animal babies, animals and their babies, babies, mother and baby",
     cards=_pairs(BABIES), choose=_ask([("A baby %s is a ..." % a, b, p) for a, b, p in BABIES]))
_set("where animals live", "Land or Sea", "sea animals, land and sea, habitats, where do animals live",
     sort=_sort([("Land", "tree"), ("Sea", "whale")], [(n, w, p) for w, ps in (
         ("Land", "lion elephant camel fox giraffe rabbit tiger zebra"), ("Sea", "dolphin octopus shark starfish whale crab"))
         for p in ps.split() for n in [p]]))
_set("colours", "Colours", "colour, color, colors, colour names",
     choose=_ask(_rows("""
What colour is a banana? | yellow | banana
What colour is a tomato? | red | tomato
What colour is a carrot? | orange | carrot
What colour is a leaf? | green | leaf
What colour is a plum? | purple | plum
What colour is a pig? | pink | pig
What colour is snow? | white | snowman
What colour is a clear sky? | blue | plane
What colour is a strawberry? | red | strawberry
What colour is a lemon? | yellow | lemon
What colour is an elephant? | grey | elephant
""")))
_set("mixing colours", "Colour Mixing", "mix colours, mixing colors, mix paint, colour mixing",
     choose=_ask(_rows("""
Red and yellow make ... | orange | paints
Blue and yellow make ... | green | paints
Red and blue make ... | purple | paints
Red and white make ... | pink | paints
Black and white make ... | grey | paints
""")))
_set("shapes", "Shapes", "shape, shape names, circles and squares",
     choose={"order": "mixed", "items":
             _ask([("Which shape is this?", n, n) for n in "circle square triangle diamond rectangle star heart".split()])["items"] +
             _ask(_rows("""
How many sides has a triangle? | three | triangle
How many sides has a square? | four | square
How many sides has a pentagon? | five
How many sides has a hexagon? | six
"""))["items"]})
_set("fruit and vegetables", "Fruit or Veg", "fruit, vegetables, healthy food, food",
     choose=_what([(p, p) for p in "apple banana lemon mango orange pear plum strawberry tomato carrot pumpkin mushroom".split()],
                  "What is this?"),
     sort=_sort([("Fruit", "apple"), ("Vegetables", "carrot")], _rows("""
banana | Fruit | banana
strawberry | Fruit | strawberry
pear | Fruit | pear
orange | Fruit | orange
grapes | Fruit | grapes
plum | Fruit | plum
corn | Vegetables | corn
carrot | Vegetables | carrot
lettuce | Vegetables | leaf
""")))
_set("litter", "Clean Up", "tidy up, recycling, recycle, rubbish, sort the rubbish, clean up",
     sort=_sort([("Paper", "paper"), ("Glass and cans", "bottle"), ("Food scraps", "apple")], _rows("""
letter | Paper | paper
cardboard box | Paper | box
old map | Paper | map
bottle | Glass and cans | bottle
tin can | Glass and cans | can
jam jar | Glass and cans | jar
apple core | Food scraps | apple
banana skin | Food scraps | banana
egg shell | Food scraps | egg
""")))
_set("planets", "Planets", "planet, space, solar system, planets quiz, stars and planets",
     choose=_ask(_rows("""
Which planet do we live on? | Earth | earth
Which planet is nearest the Sun? | Mercury | sun
Which is the largest planet? | Jupiter
Which is called the red planet? | Mars | rocket
Which planet is the hottest? | Venus
Which has the brightest rings? | Saturn | planet
Which planet is farthest from the Sun? | Neptune
Which planet lies on its side? | Uranus
""")))
_set("days and months", "Days and Months", "days of the week, months, weekdays, months of the year, calendar",
     choose=_ask([("The day after %s is ..." % a, b) for d in ["Monday Tuesday Wednesday Thursday Friday Saturday Sunday".split()]
                  for a, b in zip(d, d[1:] + d[:1])]))
_MONTHS = "January February March April May June July August September October November December".split()
SETS["days and months"].blocks["choose"]["items"] += _ask([("The month after %s is ..." % a, b)
                                                           for a, b in zip(_MONTHS, _MONTHS[1:] + _MONTHS[:1])])["items"]
_set("opposites", "Opposites", "opposite, opposite words",
     cards=_pairs(_rows("""
hot | cold
big | small
day | night
up | down
fast | slow
happy | sad
open | shut
wet | dry
old | new
full | empty
""")))
_set("rhymes", "Rhymes", "rhyme, rhyming, rhyming words, words that rhyme",
     cards=_pairs(_rows("""
cat | hat | cat | hat
star | car | star | car
moon | spoon | moon |
bee | tree | bee | tree
fox | box | fox | box
sock | clock | sock | clock
goat | boat | goat | boat
mouse | house | mouse | house
snail | whale | snail | whale
king | ring | | ring
""")))
_set("spelling", "Spell It Right", "spell, spelling words, spellings, how to spell, spelling quiz",
     choose={"order": "mixed", "items": [{"ask": r[0], "answer": r[1], "wrong": r[2:]} for r in _rows("""
Somebody you like to play with | friend | freind | frend
The day after Tuesday | Wednesday | Wensday | Wednsday
Where you go to learn | school | skool | shcool
The opposite of ugly | beautiful | beautifull | beutiful
What you drink | water | watter | wartar
The number after seven | eight | eigth | ait
Many persons | people | peaple | pepole
The day before today | yesterday | yesturday | yesterdy
Mum, dad and all of you | family | familly | famly
The month after January | February | Febuary | Februery
The meal in the morning | breakfast | brekfast | breakfist
It flashes in a storm | lightning | lightening | litening
A place with many books | library | libary | liberry
The day after today | tomorrow | tommorow | tomorow
An animal with a trunk | elephant | elefant | elephent
It flies from flower to flower | butterfly | buterfly | butterfli
The opposite of same | different | diffrent | diferent
It has a beginning and an end | story | storry | stroy
The opposite of always | never | nevver | nevar
The room you sleep in | bedroom | bedrom | bedrume
""")]})
_set("odd one out", "Odd One Out", "which does not belong, what does not belong, which is different",
     choose={"order": "mixed", "items": [{"ask": "Which is not one of the %s?" % r[0], "answer": r[1], "wrong": r[2:]} for r in _rows("""
animals | chair | cat | dog | cow
things to ride | apple | bus | car | train
birds | fish | eagle | owl | parrot
colours | drum | red | blue | green
months | Monday | June | July | May
clothes | carrot | shoe | hat | coat
shapes | moon | circle | square | triangle
numbers | spoon | seven | two | nine
flowers | lion | rose | daisy | tulip
planets | milk | Mars | Venus | Saturn
""")]})


# ---- what Braino's own source holds -----------------------------------------

def _src(name):
    return (ROOT / "src" / "games" / name).read_text(encoding="utf-8")


FRENCH_WORDS = _rows("""
le chat | the cat | cat
le chien | the dog | dog
la maison | the house | house
la pomme | the apple | apple
le soleil | the sun | sun
la lune | the moon | moon
le poisson | the fish | fish
l'arbre | the tree | tree
la fleur | the flower | flower
le livre | the book | book
la voiture | the car | car
le bateau | the boat | boat
l'oiseau | the bird | bird
la clé | the key | key
""")
_set("french words", "French Words", "french, learn french, words in french",
     choose=_ask([("What is %s?" % fr, en) for fr, en, _p in FRENCH_WORDS]),
     cards=_pairs([(fr, en, "", p) for fr, en, p in FRENCH_WORDS[:10]]))


def _spanish(topic):
    return re.findall(r'\{%d, "([^"]+)", "([^"]+)"\}' % topic, _src("SpanishCourse.h"))


def _spanish_block(*topics):
    items = []
    for t in topics:
        items += _ask([("What is %s?" % es, en) for es, en in _spanish(t)])["items"]
    return {"order": "mixed", "items": items[:40]}


_set("spanish words", "Spanish Words", "spanish, learn spanish, words in spanish", "Braino's Spanish",
     choose=_spanish_block(3, 4, 6), cards=_pairs(_spanish(4)[:10]))
_set("spanish numbers", "Spanish Numbers", "numbers in spanish, spanish counting, count in spanish", "Braino's Spanish",
     choose=_spanish_block(2), cards=_pairs(_spanish(2)[:10]))

COUNTRIES = ("FR DE IT ES PT GB IE NL BE GR PL NO SE FI DK AT HU EG KE NG MA IN CN JP TH VN ID AU NZ CA US MX BR AR CL PE CO CU "
             "TR RU").split()


def capitals():
    """[(country, capital)] of the countries most people have heard of."""
    towns = dict(re.findall(r'\{ "([A-Z]{2})", Lang::key\("([^"]+)"\)', _src("CountryDataTable.cpp")))
    names = dict(re.findall(r'// ([A-Z]{2}): ([^\n]+)', re.sub(r'Lang::key\("([^"]+)"\),\s*// ([A-Z]{2})', r"// \2: \1",
                                                                   _src("CountryNameKeys.cpp"))))
    return [(names[c], towns[c]) for c in COUNTRIES if c in names and c in towns]


_set("capitals", "Capital Cities", "capital cities, capital of, capitals of, countries, geography, cities", "Braino's Flags",
     choose=_ask([("What is the capital of %s?" % a, b) for a, b in capitals()]))


from . import ready_more, ready_stories      # noqa: E402,F401  (they put their sets into SETS)


# ---- finding one ------------------------------------------------------------

# Writing people ask for that Braino has no strokes for.
NOT_HERE = ("Russian", "Cyrillic", "Greek", "Arabic", "Hebrew", "Chinese", "Japanese", "Korean", "Bengali", "Tamil", "Telugu", "Urdu",
            "Thai", "Gujarati", "Punjabi")
_WRITING = {"letters", "letter", "alphabet", "writing", "handwriting", "write", "trace", "tracing"}


def missing(words):
    """The writing somebody asks for that Braino cannot show how to write
    ("Russian"), or None. It is said, never put right with other letters."""
    said = set(re.findall(r"[^\W\d_]+", words.lower()))
    return next((n for n in NOT_HERE if n.lower() in said), None) if said & _WRITING else None


def tables(which):
    """The questions of these times tables, evenly from each, as many as a game holds."""
    chosen = [SETS["%d times table" % n].blocks["choose"]["items"] for n in dict.fromkeys(which) if 2 <= n <= 12]
    each = min(12, 40 // max(1, len(chosen)))
    items, asked = [], set()
    for table_ in chosen:
        # the easy ends of a table are what is left out
        for item in sorted(sorted(table_, key=lambda i: i["ask"].startswith(("1 ", "2 ", "10 ")))[:each], key=table_.index):
            if item["ask"] not in asked:
                asked.add(item["ask"])
                items.append(item)
    return {"order": "mixed", "items": items} if items else None


def find(words, part=None):
    """The set a person means: the longest of its words that is in what they
    said. With `part`, only a set that has something for it."""
    if missing(words):
        return None
    said = " %s " % " ".join(re.findall(r"[^\W_]+", letters.tidy(words).lower()))
    if part in (None, "trace") and " french " in said and _WRITING & set(said.split()):
        return SETS["french letters"]            # "learning to write in French, the small letters"
    best, long = None, 0
    for s in SETS.values():
        if part and part not in s.blocks:
            continue
        for asked in s.asked:
            if len(asked) > long and " %s " % " ".join(re.findall(r"[^\W_]+", asked)) in said:
                best, long = s, len(asked)
    return best
