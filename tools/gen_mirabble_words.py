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
Generate src/games/MirabbleWordTable.cpp for Braino!.

Mirabble's word list: the words the console knows, which is what it checks a
play against and what the computer player builds its plays from.

The list is written here by hand, word by word, and that is the point of it.
The players are as young as five, so every word on it is one a parent would
read aloud without a pause -- no borrowed dictionary dump with whatever it
happens to contain. A word that is missing is not a refusal: a player can
still play it, the game only asks "Sure?" first (MirabbleGame.cpp).

Two lists:

  TAKES_S   nouns and verbs whose plural or -s form is regular. The generator
            adds it: +es after s, x, z, ch and sh; y after a consonant becomes
            ies; otherwise +s. A word whose -s form is not regular (leaf,
            mouse, sheep) goes in PLAIN, with the right form beside it.
  PLAIN     everything else, written exactly.

Output: one block of upper-case letters per word length, sorted, so a lookup
is a binary search with a fixed stride and no pointers (MirabbleWords.h).

    python tools/gen_mirabble_words.py          # writes the table
    python tools/gen_mirabble_words.py --check  # fails if it is out of date
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check_licenses import header_for  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "src" / "games" / "MirabbleWordTable.cpp"

MIN_LEN = 2
# The longest word the table holds. The board is eleven across, but a word
# longer than eight is one nobody on this console is going to make, and the
# computer's search is per word.
MAX_LEN = 8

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
acorn alarm angel animal ankle apron arrow attic badge bagel banana bandage
barrel basket beach bean beetle bench blanket blossom bonnet bottle bracelet
bubble buckle bunch butter cactus camera canoe carrot cherry chicken circle
cliff closet coconut collar comet cotton cousin cracker cricket cushion dancer
desert diamond dinner dragon eagle elephant envelope eraser fossil fountain
gadget garage giant glider goose? gorilla guitar hammer hamster harbor helmet
hero? honey hoop jungle kayak kitchen ladle lantern laptop leaf? lobster magnet
marble meadow mirror muffin museum napkin needle noodle number orange oven
paddle palace parade pebble pepper pickle pillar planet pocket poster potato?
present pretzel pumpkin puppet rattle ribbon riddle saddle scarf? school
scooter shadow shovel signal singer skater skunk spider sponge squirrel
stable stamp sticker sweater teapot thimble ticket toaster tomato? tongue
trumpet tunnel turkey umbrella unicorn valley violin wallet walrus whisker
wizard yogurt
"""

PLAIN = """
ah am an as at aw ax be by do go ha he hi ho if in is it lo ma me my no of oh
on or ow ox pa pi so to um up us we ye
all and any are big but can did fun got had has her him his how its let may
new not now old one our out own put ran red saw see she six ten the too two
was who why yes yet you sad mad glad tall wet dry hot icy cold warm cool soft
hard fast slow tiny huge long short happy funny silly sunny windy rainy
snowy shy brave kind nice good best better great small little pretty quiet
loud bright dark clean dirty early late empty full fresh green blue pink
purple yellow white black brown gray grey gold silver orange
about after again also always away back because before below beside between
both down each every first from here into just last left many more most much
near never next once only other over right same some soon still such than
that their them then there these they this those very what when where which
while will with without would your yours ours mine
three four five seven eight nine eleven twelve twenty thirty forty fifty
hundred zero dozen
children child feet foot geese goose men man women woman mice mouse teeth
tooth sheep fish deer moose people person leaves leaf wolves wolf halves half
knives knife scarves scarf heroes hero potatoes potato tomatoes tomato
ate ran sat sang swam drew grew threw flew went came gave took made said told
won saw ate fed hid met bit dug fell held kept knew left lost read rode sent
slept spun stood stuck swept wore wrote woke broke chose froze spoke
played jumped helped looked walked talked laughed baked liked loved hugged
hopped skipped clapped smiled waved
playing jumping helping looking walking talking reading singing running
swimming eating sleeping drawing dancing
air ice sky sea sand mud dew fog hay jam gum tea rice bread meat corn soup
math art music
oops wow yay hello bye thanks please sorry okay
quiz quack quick quilt queen quiet quite
jazz fizz buzz zigzag
ace ago aid aim arc bay bib bin boa bud cod cog dab dim dip doe eel elf elk emu
fee few fib fit flu foe fry fur gap gas gel gnu hem hip hit hum ivy jab jaw
jay jig jot joy lab lad lap law lay led lit low lug mix mow nib nip nod oak
oar oat odd oil orb ore owe pad pal pat peg pod pop pry pun rag ram rap raw
rid rim rot row rub sap sip sly sob sow soy spa spy sum tab tag tan tar tin
tip tot tow tug urn use vat vet vow wag wax wit wok yak yam yap zap
oaks oars oats pads pals pegs pods pops rags rams rims rows tabs tags tins
tips tots tows tugs urns vets wags yaks yams
"""


def plural(word: str) -> str:
    if word.endswith(("s", "x", "z", "ch", "sh")):
        return word + "es"
    if word.endswith("y") and len(word) > 1 and word[-2] not in "aeiou":
        return word[:-1] + "ies"
    return word + "s"


def build() -> list[str]:
    words: set[str] = set()
    for token in TAKES_S.split():
        # A trailing '?' marks a word whose -s form is irregular: it is kept
        # as itself and its plural comes from PLAIN.
        irregular = token.endswith("?")
        word = token.rstrip("?")
        words.add(word)
        if not irregular:
            words.add(plural(word))
    for token in PLAIN.split():
        words.add(token)
    bad = [w for w in words if not w.isalpha() or not w.islower()]
    if bad:
        raise SystemExit(f"not a lower-case word: {sorted(bad)}")
    return sorted(w for w in words if MIN_LEN <= len(w) <= MAX_LEN)


def render(words: list[str]) -> str:
    by_len: dict[int, list[str]] = {n: [] for n in range(MAX_LEN + 1)}
    for w in words:
        by_len[len(w)].append(w.upper())
    out = [header_for(".cpp")]
    out.append("// GENERATED by tools/gen_mirabble_words.py -- edit the script, not this file.\n")
    out.append("//\n// Mirabble's word list: one block of letters per word length, sorted,\n")
    out.append("// read by Mb::isWord() and Mb::wordAt() (MirabbleWords.h).\n\n")
    out.append('#include "MirabbleWords.h"\n\nnamespace Mb {\n\n')
    for n in range(MIN_LEN, MAX_LEN + 1):
        block = by_len[n]
        out.append(f"// {len(block)} words of {n} letters\n")
        out.append(f"static const char LEN_{n}[] =\n")
        line = ""
        for w in block:
            if len(line) + len(w) > 72:
                out.append(f'    "{line}"\n')
                line = ""
            line += w
        out.append(f'    "{line}";\n\n')
    out.append("const char* const WORDS_BY_LEN[MAX_WORD_LEN + 1] = {\n    nullptr, nullptr,\n")
    for n in range(MIN_LEN, MAX_LEN + 1):
        out.append(f"    LEN_{n},\n")
    out.append("};\n\nconst uint16_t WORD_COUNT_BY_LEN[MAX_WORD_LEN + 1] = {\n    0, 0,\n")
    for n in range(MIN_LEN, MAX_LEN + 1):
        out.append(f"    {len(by_len[n])},\n")
    out.append("};\n\n")
    out.append(f"const uint16_t WORD_COUNT = {len(words)};\n\n}}   // namespace Mb\n")
    return "".join(out)


def main() -> int:
    words = build()
    text = render(words)
    if "--check" in sys.argv:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print(f"{OUT.relative_to(ROOT)} is out of date: run tools/gen_mirabble_words.py")
            return 1
        print(f"{OUT.relative_to(ROOT)}: up to date ({len(words)} words)")
        return 0
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUT.relative_to(ROOT)}: {len(words)} words")
    return 0


if __name__ == "__main__":
    sys.exit(main())
