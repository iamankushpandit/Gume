# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""More ready sets, written after what people asked the maker for
(talk/bench). Taken in by ready.py; nothing else uses this file."""

from . import strokes
from .ready import NUMBERS, SETS, _ask, _near, _pairs, _rows, _set, _sort, _trace, _what


def _own(text):
    """Questions with their own wrong answers: ask | answer | wrong | wrong ... ;
    a last cell "=picture" is the question's picture."""
    items = []
    for ask, answer, *wrong in _rows(text):
        item = {"ask": ask, "answer": answer, "wrong": [w for w in wrong if not w.startswith("=")]}
        for picture in (w[1:] for w in wrong if w.startswith("=")):
            item["picture"] = picture
        items.append(item)
    return {"order": "mixed", "items": items}


# ---- shapes to trace --------------------------------------------------------

_set("drawing shapes", "Trace Shapes", "trace shapes, trace a circle, circle a square, going over the lines, wavy line, zigzag, "
     "zig zag, shape of a star, draw shapes, lines, patterns to trace, first lines",
     trace=_trace("shapes", [(c, name, "") for c, name in strokes.SHAPES]))

# ---- flags and clocks -------------------------------------------------------

FLAGS = [(n, "flag_" + n.lower()) for n in
         "France Italy Ireland Belgium Nigeria Peru Germany Austria Hungary Poland Ukraine Colombia Thailand Japan Bangladesh "
         "Sweden Finland Denmark Switzerland".split()]
SETS["shapes"].blocks["sort"] = _sort([("Round", "circle"), ("Square", "square"), ("Pointed", "triangle")], _rows("""
coin | Round | coin
ball | Round | ball
orange | Round | orange
wheel | Round |
button | Round | button
box | Square | box
present | Square | present
chessboard | Square |
tent | Pointed | tent
mountain | Pointed | mountain
piece of pizza | Pointed | pizza
"""))
_set("flags", "Flags", "flag, flags quiz, flags of the world, match the flag, which flag, flag to the country",
     choose=_what(FLAGS, "Whose flag is this?"), cards=_pairs([(n, n, p, "") for n, p in FLAGS[:10]]))
_set("telling the time", "What Time Is It", "tell the time, time on a clock, clock, clocks, what time, reading the clock",
     choose={"order": "mixed", "items":
             _ask([("What time is it?", "%d o'clock" % n, "clock_%d" % n) for n in range(1, 13)])["items"] + _own("""
Half past two is ... | 2:30 | 2:15 | 3:30 | 2:02
Quarter past four is ... | 4:15 | 4:45 | 4:40 | 5:15
Quarter to six is ... | 5:45 | 6:15 | 6:45 | 5:15
Half past nine is ... | 9:30 | 9:03 | 8:30 | 10:30
Ten past seven is ... | 7:10 | 6:50 | 10:07 | 7:50
Five to eight is ... | 7:55 | 8:05 | 7:05 | 8:55
How many minutes has an hour? | 60 | 30 | 100 | 24
How many hours has a day? | 24 | 12 | 60 | 7
""")["items"]})

# ---- numbers ----------------------------------------------------------------

_STEPS = [(2, 4, 6, 8), (5, 10, 15, 20), (10, 20, 30, 40), (3, 6, 9, 12), (4, 8, 12, 16), (12, 16, 20, 24), (1, 3, 5, 7), (10, 9, 8, 7),
          (20, 18, 16, 14), (6, 12, 18, 24), (50, 45, 40, 35), (7, 14, 21, 28), (8, 16, 24, 32), (9, 18, 27, 36), (24, 28, 32, 36)]
_set("counting in steps", "Number Steps", "count in twos, count in fours, count in fives, count in tens, number patterns, skip counting, "
     "number pattern, what comes next",
     choose={"order": "mixed", "items": [{"ask": "What comes next: %d, %d, %d, ..." % s[:3], "answer": str(s[3]),
                                          "wrong": _near(s[3], (1, abs(s[1] - s[0])))} for s in _STEPS]})
_set("number order", "Number Order", "numbers in order, order numbers, number race, smallest to biggest, "
     "numbers into the right order",
     choose={"order": "mixed", "items":
             [{"ask": "Which number is between %d and %d?" % (n - 1, n + 1), "answer": str(n), "wrong": _near(n, (2, 3))}
              for n in (3, 5, 7, 9, 11, 16, 18, 20, 30, 50)] +
             [{"ask": "Which number is just after %d?" % (n - 1), "answer": str(n), "wrong": _near(n, (2, 1))} for n in (4, 6, 8, 10, 20, 40)]},
     sort=_sort([("1 to 10", ""), ("11 to 20", ""), ("Over 20", "")],
                [(str(n), "1 to 10" if n < 11 else "11 to 20" if n < 21 else "Over 20", "") for n in (3, 7, 9, 10, 12, 15, 18, 20, 21, 35, 60)]))
_set("fractions", "Fractions", "fraction, halves and quarters, half and quarter, which fraction", choose=_own("""
Which is more than 1/2? | 3/4 | 1/4 | 1/3 | 2/5
Which is less than 1/2? | 1/3 | 2/3 | 3/4 | 4/5
Which is the same as 1/2? | 2/4 | 1/4 | 2/3 | 3/5
Which is a whole one? | 4/4 | 1/4 | 3/4 | 2/3
Which is more than 1/4? | 1/2 | 1/5 | 1/8 | 1/6
Which is less than 1/4? | 1/8 | 1/2 | 1/3 | 3/4
Which is more than 2/3? | 5/6 | 1/2 | 1/3 | 2/5
Which is the same as 1/3? | 2/6 | 1/2 | 3/4 | 2/5
You eat 1 of 4 equal pieces. | 1/4 | 1/2 | 3/4 | 1/3 | =pizza
You eat 2 of 8 equal pieces. | 2/8 | 1/8 | 2/6 | 6/8 | =cake
You eat 1 of 2 equal pieces. | 1/2 | 1/4 | 2/1 | 1/3 | =sandwich
"""))

# ---- things to know ---------------------------------------------------------

_set("true or false", "True or False", "true or false about space, true false, right or wrong, yes or no quiz", choose=_own("""
The Sun is a star. | True | False | =sun
The Moon is larger than the Earth. | False | True | =moon
The Earth goes round the Sun. | True | False | =earth
There is air to breathe on the Moon. | False | True | =astronaut
Saturn has rings. | True | False | =planet
The Sun is cold. | False | True | =sun
People have walked on the Moon. | True | False | =astronaut
Jupiter is the smallest planet. | False | True
A day on Earth has 24 hours. | True | False | =earth
The Earth is flat. | False | True | =earth
"""))
_ROUND = "Mercury Venus Earth Mars Jupiter Saturn Uranus Neptune".split()
_set("planets in order", "Planet Order", "order of the planets, from the sun, order from the sun, planets in the right order",
     choose=_ask([("After %s, going out from the Sun?" % a, b) for a, b in zip(_ROUND, _ROUND[1:])]))
_set("how many legs", "How Many Legs", "legs, number of legs, legs has a spider, count legs", choose=_own("""
How many legs has a spider? | 8 | 6 | 4 | 10 | =spider
How many legs has an ant? | 6 | 8 | 4 | 10 | =ant
How many legs has a dog? | 4 | 2 | 6 | 8 | =dog
How many legs has a duck? | 2 | 4 | 6 | 1 | =duck
How many legs has a snake? | 0 | 2 | 4 | 6 | =snake
How many legs has a crab? | 10 | 8 | 6 | 4 | =crab
How many legs has a butterfly? | 6 | 2 | 4 | 8 | =butterfly
How many legs has a horse? | 4 | 2 | 6 | 8 | =horse
How many legs has a bee? | 6 | 4 | 8 | 2 | =bee
How many arms has an octopus? | 8 | 6 | 10 | 4 | =octopus
"""))
_set("animal records", "Animal Records", "biggest animal, largest animal, animal is biggest, animal is largest, fastest animal, "
     "tallest animal", choose=_own("""
Which is the largest animal of all? | blue whale | elephant | shark | giraffe
Which is the largest animal on land? | elephant | giraffe | bear | horse
Which is the tallest animal? | giraffe | elephant | camel | ostrich
Which is the fastest runner? | cheetah | lion | horse | rabbit
Which is the largest bird? | ostrich | eagle | swan | penguin
Which is the largest cat? | tiger | lion | cheetah | house cat
Which of these is the smallest? | ant | mouse | bee | frog
Which bird cannot fly? | penguin | owl | duck | parrot
Which of these is the slowest? | snail | rabbit | dog | fox
"""))
_SAY = _rows("""
cow | moo
dog | woof
cat | meow
sheep | baa
pig | oink
duck | quack
frog | ribbit
bee | buzz
horse | neigh
donkey | hee-haw
snake | hiss
hen | cluck
""")
_set("animal sounds", "Who Says Moo", "animal sound, animal makes this sound, animal noises, sounds animals make, what does the cow say",
     choose=_ask([("Which animal says %s?" % s, a) for a, s in _SAY]), cards=_pairs([(a, s, a, "") for a, s in _SAY[:10]]))
_set("feed the animals", "Feeding Time", "right food to each animal, food for animals, what animals eat, feed animals, feed the right food",
     sort=_sort([("Rabbit", "rabbit"), ("Penguin", "penguin"), ("Monkey", "monkey"), ("Dog", "dog")], _rows("""
carrot | Rabbit | carrot
lettuce | Rabbit | leaf
fish | Penguin | fish
little crab | Penguin | crab
banana | Monkey | banana
mango | Monkey | mango
bone | Dog | bone
dog biscuit | Dog | cookie
""")),
     cards=_pairs(_rows("""
rabbit | carrot | rabbit | carrot
monkey | banana | monkey | banana
dog | bone | dog | bone
mouse | cheese | mouse | cheese
cat | milk | cat | milk
panda | bamboo | panda |
penguin | fish | penguin | fish
bee | flower | bee | flower
""")))
_set("animal homes", "Farm or Sea", "farm or sea, farm animals, right homes, farm, animals in the right homes",
     sort=_sort([("Farm", "barn"), ("Sea", "ship"), ("Jungle", "tree")], [(p, w, p) for w, ps in (
         ("Farm", "cow pig hen sheep"), ("Sea", "whale shark octopus dolphin"), ("Jungle", "tiger monkey parrot")) for p in ps.split()]))
SETS["where animals live"] = SETS["where animals live"]._replace(title="Land, Sea or Air", blocks={
    "sort": _sort([("Land", "tree"), ("Sea", "whale"), ("Air", "bird")], [(p, w, p) for w, ps in (
        ("Land", "lion elephant camel fox giraffe"), ("Sea", "dolphin octopus shark starfish"), ("Air", "eagle butterfly bat"))
        for p in ps.split()])})
SETS["where animals live"].asked.extend(["on land in the sea or in the air", "land sea and air", "live on land"])
_set("float or sink", "Float or Sink", "which float, which sink, which things float, which things sink", sort=_sort([("Floats", "boat"), ("Sinks", "rock")], _rows("""
leaf | Floats | leaf
beach ball | Floats | ball
toy duck | Floats | duck
wooden stick | Floats |
apple | Floats | apple
coin | Sinks | coin
key | Sinks | key
metal spoon | Sinks |
stone | Sinks | rock
gold ring | Sinks | ring
""")))
_set("getting dressed", "Getting Dressed", "clothes, get dressed, where do you wear it",
     sort=_sort([("Feet", "sock"), ("Head", "hat"), ("Hands", "hand")], _rows("""
socks | Feet | sock
shoes | Feet | shoe
boots | Feet | boots
sun hat | Head | hat
crown | Head | crown
helmet | Head |
ring | Hands | ring
gloves | Hands |
mittens | Hands |
""")))
_set("laundry", "Laundry Day", "socks, sort the socks, washing, socks and shirts, socks go in one drawer",
     sort=_sort([("Socks", "sock"), ("Shirts", "")], _rows("""
a long sock | Socks | sock
a football sock | Socks |
a woolly sock | Socks |
a striped sock | Socks |
a T-shirt | Shirts |
a school shirt | Shirts |
a football shirt | Shirts |
a checked shirt | Shirts |
""")))
_set("tidy the room", "Tidy Your Room", "toys, tidy up the toys, tidy the toys, bedroom, tidy my room, toy box, cars here and dolls there",
     sort=_sort([("Toy box", "robot"), ("Wardrobe", "coat"), ("Desk", "pencil")], _rows("""
ball | Toy box | ball
toy car | Toy box | car
kite | Toy box | kite
doll | Toy box | girl
hat | Wardrobe | hat
socks | Wardrobe | sock
boots | Wardrobe | boots
pen | Desk | pen
book | Desk | book
paints | Desk | paints
""")))
_set("what comes first", "First, Next, Last", "order the story, first then next, what happens first, "
     "story pictures in order, pictures in order, first next last", sort=_sort([("First", ""), ("Next", ""), ("Last", "")], _rows("""
an egg | First | egg
a chick | Next | chick
a hen | Last | hen
an acorn | First | acorn
a little plant | Next | plant
an oak tree | Last | tree
breakfast | First | bread
lunch | Next | sandwich
supper | Last | rice
the morning | First | sun
the afternoon | Next |
the night | Last | moon
""")))
_set("what to take", "What to Take", "weather, what to wear, pick what to wear, clothes for the weather", choose=_own("""
What do you take in the rain? | umbrella | sun hat | kite | sandals | =rain_cloud
What do you wear in the snow? | warm coat | swimsuit | sandals | sun hat | =snowflake
What do you wear in the hot sun? | sun hat | thick scarf | snow boots | warm gloves | =sun
What do you wear in puddles? | rubber boots | sandals | slippers | socks only | =puddle
What do you take in the dark? | torch | umbrella | sun hat | bucket | =moon
What can you fly in the wind? | kite | sledge | boat | bicycle | =cloud
What do you wear for a swim? | swimsuit | warm coat | rubber boots | thick scarf
"""))
_set("riddles", "Riddles", "riddle, guess what i am, what am i, brain teasers", choose=_ask(_rows("""
I have hands, but I cannot clap. | a clock
I have teeth, but I cannot bite. | a comb
I have a neck, but no head. | a bottle
I have leaves, but I am not a tree. | a book
I have keys, but I open no door. | a piano
I have four legs, but I never walk. | a table
I get wet while I dry you. | a towel
I go up when the rain comes down. | an umbrella
I am full of holes and still hold water. | a sponge
I follow you by day and hide at night. | your shadow
""")))
_set("general knowledge", "Know It All", "trivia, quiz about everything, general quiz, a bit of everything, mixed quiz, pub quiz", choose=_own("""
What do bees make? | honey | milk | bread | silk | =bee
What is frozen water called? | ice | steam | sand | glass | =ice
How many days has a week? | 7 | 5 | 10 | 12
How many months has a year? | 12 | 10 | 7 | 24
What do plants need to grow? | light and water | sweets | snow only | salt | =plant
Which is the largest ocean? | Pacific | Atlantic | Indian | Arctic
What do we breathe with? | lungs | ears | knees | teeth
Which season comes after winter? | spring | autumn | summer | another winter
What is a young frog called? | tadpole | kitten | chick | foal | =frog
What does a doctor do? | helps sick people | bakes bread | flies planes | drives trains
How many wheels has a bicycle? | 2 | 3 | 4 | 6 | =bicycle
What comes out of a volcano? | lava | milk | honey | snow | =volcano
What pulls a compass needle? | magnetism | wind | light | sound
What is melted snow? | water | sand | smoke | salt | =snowman
Which sense uses your nose? | smell | touch | sight | hearing
"""))
SETS["mixing colours"].asked.extend(["what colour do you get", "colours together"])
SETS["animals and babies"].asked.extend(["baby animal", "baby animal to its mummy"])

# ---- words and pairs --------------------------------------------------------

_FIRST = "apple ball boat book bus cake car cat chair clock cup dog egg fish flower hat house key milk moon shoe sun train tree".split()
_set("first words", "First Words", "english words, learning english, words with their pictures, picture and choose the word, match the words, "
     "see a picture, first english words, words and pictures",
     choose=_what([(w, w) for w in _FIRST], "Which word is it?"), cards=_pairs([(w, w, "", w) for w in _FIRST[:10]]))
_set("picture pairs", "Find the Pairs", "same pictures, same picture, find the same, two that are the same, memory game, memory pairs, "
     "matching pairs, matching pictures, find the pairs, pairs of pictures, snap, which two are alike",
     cards=_pairs([(p, p, p, p) for p in "cat rocket star tree fish cake robot dinosaur boat sun".split()]))
_set("number pairs", "Number Pairs", "snap with numbers, snap but with numbers, matching numbers, number snap",
     cards=_pairs([(str(n), NUMBERS[n - 1]) for n in range(1, 11)]))
_HINDI_WORDS = _rows("""
billi | cat | cat
kutta | dog | dog
gaay | cow | cow
haathi | elephant | elephant
machhli | fish | fish
ghar | house | house
ped | tree | tree
phool | flower | flower
suraj | sun | sun
chaand | moon | moon
kitaab | book | book
doodh | milk | milk
seb | apple | apple
naav | boat | boat
""")
_set("hindi words", "Hindi Words", "words in hindi, learn hindi, hindi quiz, hindi vocabulary",
     "written for Braino, in Roman letters",
     choose=_ask([("What is %s?" % a, b) for a, b, _p in _HINDI_WORDS]), cards=_pairs([(a, b, "", p) for a, b, p in _HINDI_WORDS[:10]]))
