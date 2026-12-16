#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""
Generate src/games/MirabbleEasyWordTable.cpp for Braino!.

The words the computer plays at Easy. The game checks every play against
ENABLE, eighty thousand words (tools/gen_mirabble_words.py), and that is right
for the player: a real word is a real word. It is wrong for the computer at
Easy. A young player sat opposite a console that plays QI, ZA and XU is not
playing a game they can win or learn from; they are watching a dictionary.
So at Easy the computer plays only words on this list, and every word its
play makes -- the cross-words too -- has to be on it.

The list is the game's first list, written by hand before ENABLE replaced it,
cut to five letters and with the few words a young player would not know
taken out. Every word is one a parent would read aloud without a pause.
Each is also checked against ENABLE: a word the game would not accept from a
player is left out, so the computer never plays one the player could not.

Two lists:

  TAKES_S   nouns and verbs whose -s form is regular. The generator adds it:
            +es after s, x, z, ch and sh; y after a consonant becomes ies;
            otherwise +s. A trailing ? keeps the word and leaves its -s form
            to PLAIN.
  PLAIN     everything else, written exactly.

Output: one block of upper-case letters per length, sorted, so word `i` of
length `n` is at EASY_WORDS_BY_LEN[n] + i * n and a lookup is a binary search
with a fixed stride.

    python tools/gen_mirabble_easy_words.py          # writes the table
    python tools/gen_mirabble_easy_words.py --check  # fails if it is out of date
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_licenses import header_for  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ENABLE = ROOT / "tools" / "third_party" / "wordlist" / "words-2-8.txt"
OUT = ROOT / "src" / "games" / "MirabbleEasyWordTable.cpp"

MIN_LEN = 2
# Easy's longest word. Five letters is APPLE and HOUSE; it also means the
# computer at Easy never empties its rack for the seven-tile bonus.
MAX_LEN = 5

TAKES_S = """
ant ape apple arm art axe baby bag bake ball band bank bark barn bat bead beak
beam bean bear beard bed bee bell belt bench berry bike bird boat bone book
boot bow bowl box boy branch brick bridge brush bubble bucket bug bulb bun
bunny bus bush button cab cabin cake camel camp can candle candy cap car card
cart castle cat cave chair chalk chick chin chip city clam clap class claw
clock cloud clown coat coin comb cone cook cookie cord corn cot couch cow crab
crayon crow crown cub cube cup cupcake dad daisy day den desk dish dog doll
dolphin donkey door dot dragon drawer dream dress drink drum duck eagle ear
egg elbow engine eye face fairy fan farm farmer feather fence fig finger fin
fire fish flag flower fly fork fox friend frog fruit game garden gate gem
ghost gift giraffe girl glass glove goat grape grass hand hat hen hill hippo
hole home hook hop horn horse house hug hut igloo inch ink insect island jar
jacket jeep jet jewel job jug jump kettle key kid king kiss kite kitten
koala ladder lake lamb lamp leg lemon letter lid light lion lip lizard lock
log lunch map mask mat meal melon milk mitten mom monkey moon moth mug nail
name nap neck nest net nose note nut ocean owl paint pan panda paper park
parrot party path paw pea peach pear pen pencil penny pet piano picnic pie pig
pillow pin pizza plan plane plant plate pond pony pool pot puppy purse puzzle
queen quilt rabbit race rain rainbow rat ring river road robin robot rock
rocket roof room root rope rose rug ruler sack sail salad sandal seal seat
seed shape shark sheet shell ship shirt shoe shop sink sister skate ski skirt
sled slide smile snack snail snake sock sofa song soup spoon spot star stick
stone stool store storm story stove street sun swan swing table tail teacher
tent tiger toad toe tooth? top towel tower town toy track train tree truck
tub tulip turtle twig van vase vest wagon walk wall wand watch wave web whale
wheel whistle wig window wing wish wolf? word worm yard yawn year zebra zoo
add ask bend bite blink boil bounce build buzz call camp catch cheer chew
chop clean climb close color count crawl cry cut dance dig dive draw dress
drip drop dust eat fall feed fill find fix float fold go grab grin grow help
hide hold hop hum hunt itch jog kick knit knock laugh lick lift like listen
look love make march melt mix move nod open pack paint pass pat peek pick
pinch plan play pour pull push read rest ride rip roll rub run say scoop
scrub see sew shake share shine shout show sing sip sit skip sleep slip sniff
snow spin splash spill stack stamp stand step stir stop swim talk tap taste
teach tell think throw tickle tie toss touch trace trip turn twist type wake
want wash wave wear wiggle win wink wipe work wrap write yell zip zoom
acorn alarm angel ankle apron arrow badge bagel bunch canoe comet cliff
eraser giant goose? honey hoop kayak ladle leaf? magnet muffin noodle
pebble scarf? skunk sponge stamp tomato?
"""

PLAIN = """
am an as at be by do go he hi if in is it me my no of oh on or ox so to up
us we
all and any are big but can did fun got had has her him his how its let may
new not now old one our out own put ran red saw see she six ten the too two
was who why yes yet you sad mad glad tall wet dry hot icy cold warm cool soft
hard fast slow tiny huge long short happy funny silly sunny windy rainy
snowy shy brave kind nice good best great small quiet loud dark clean dirty
early late empty full fresh green blue pink white black brown gray grey gold
about after again also away back below both down each every first from here
into just last left many more most much near never next once only other over
right same some soon still such than that their them then there these they
this those very what when where which while will with your yours ours mine
three four five seven eight nine zero dozen
child feet foot geese goose men man women woman mice mouse teeth tooth sheep
fish deer moose leaves leaf wolf half knife scarf hero tomato
ate ran sat sang swam drew grew threw flew went came gave took made said told
won saw fed hid met bit dug fell held kept knew left lost read rode sent
slept spun stood stuck swept wore wrote woke broke chose froze spoke
baked liked loved hugged hopped waved
air ice sky sea sand mud dew fog hay jam gum tea rice bread meat corn soup
math art music
oops wow hello bye thanks okay
quiz quack quick quilt queen quiet quite
fizz buzz
ace ago aid aim bay bib bin bud dim dip eel elf few fit flu fry fur gap gas
hem hip hit hum jaw jay jig joy lab lap lay led lit low mix mow nip nod oak
oar oat odd oil pad pal pat peg pod pop rag ram rap raw rid rot row rub sip
spa spy sum tab tag tan tin tip tot tow tug use vet wag wax yak yam zap
oaks oars oats pads pals pegs pods pops rags rams rows tabs tags tins tips
tows tugs vets wags yaks yams
"""


def plural(word: str) -> str:
    if word.endswith(("s", "x", "z", "ch", "sh")):
        return word + "es"
    if word.endswith("y") and len(word) > 1 and word[-2] not in "aeiou":
        return word[:-1] + "ies"
    return word + "s"


def build() -> tuple[list[str], list[str]]:
    words: set[str] = set()
    for token in TAKES_S.split():
        irregular = token.endswith("?")
        word = token.rstrip("?")
        words.add(word)
        if not irregular:
            words.add(plural(word))
    words.update(PLAIN.split())
    bad = [w for w in words if not (w.isalpha() and w.islower() and w.isascii())]
    if bad:
        raise SystemExit(f"not a lower-case word: {sorted(bad)}")
    enable = {w.strip() for w in ENABLE.read_text(encoding="ascii").splitlines() if w.strip()}
    fits = sorted(w for w in words if MIN_LEN <= len(w) <= MAX_LEN)
    kept = [w.upper() for w in fits if w in enable]
    dropped = [w for w in fits if w not in enable]
    return kept, dropped


def render(words: list[str]) -> str:
    by_len: dict[int, list[str]] = {n: [] for n in range(MAX_LEN + 1)}
    for w in words:
        by_len[len(w)].append(w)
    out = [header_for(".cpp")]
    out.append("// GENERATED by tools/gen_mirabble_easy_words.py -- edit the script, not this file.\n")
    out.append("//\n// The words the computer plays at Easy: one block of letters per length,\n")
    out.append("// sorted, read by Mb::isEasyWord() and Mb::easyWordAt() (MirabbleWords.h).\n\n")
    out.append('#include "MirabbleWords.h"\n\nnamespace Mb {\n\n')
    for n in range(MIN_LEN, MAX_LEN + 1):
        block = by_len[n]
        out.append(f"// {len(block)} words of {n} letters\n")
        out.append(f"static const char EASY_LEN_{n}[] =\n")
        line = ""
        for w in block:
            if len(line) + len(w) > 72:
                out.append(f'    "{line}"\n')
                line = ""
            line += w
        out.append(f'    "{line}";\n\n')
    out.append("const char* const EASY_WORDS_BY_LEN[EASY_MAX_WORD_LEN + 1] = {\n    nullptr, nullptr,\n")
    for n in range(MIN_LEN, MAX_LEN + 1):
        out.append(f"    EASY_LEN_{n},\n")
    out.append("};\n\nconst uint16_t EASY_COUNT_BY_LEN[EASY_MAX_WORD_LEN + 1] = {\n    ")
    out.append(", ".join(str(len(by_len[n])) for n in range(MAX_LEN + 1)) + ",\n};\n\n")
    out.append(f"const uint16_t EASY_WORD_COUNT = {len(words)};\n\n}}   // namespace Mb\n")
    return "".join(out)


def main() -> int:
    words, dropped = build()
    text = render(words)
    if "--check" in sys.argv:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print(f"{OUT.relative_to(ROOT)} is out of date: run tools/gen_mirabble_easy_words.py")
            return 1
        print(f"{OUT.relative_to(ROOT)}: up to date ({len(words)} words)")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}: {len(words)} words")
    if dropped:
        print(f"not in ENABLE, left out: {' '.join(dropped)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
