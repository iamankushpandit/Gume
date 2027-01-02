# How it plays, page 1 of 7

[&larr; Back](03-how-it-plays.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-02-a-game-left-by-mistake-is-still-there.md)

<!-- page -->

## What makes it more than a quiz

### Spaced repetition

In a course (see [A level kept for each player](#a-level-kept-for-each-player))
a question answered wrong comes back after three others, until it is answered
right.

**Sign ABC** also remembers from one visit to the next. It keeps a score for
each letter, for each player (`src/engine/Progress.cpp`): a right answer adds
one and a miss takes off two. Those scores choose the letters from earlier
lessons in each lesson's quiz, and every letter in **Practice**. A letter
missed often is **8 times** as likely to come up as one the player knows
well, and one never asked is three times as likely. A letter they know still
comes up, just rarely.

### A level kept for each player

**Math**, **Multiply**, **Counting**, **Shape Arith**, **Fingers**, **Time**,
**Number Line**, **Calendar**, **Color Mix**, **Shapes**, **Odd One**,
**Money**, **Fractions**, **Percent**, **Roman**, **Pencil Math**, **Sorting**, **Memory**,
**Cinnamon**, **Flags**, **State Flags**, **State Maps**, **US States**,
**Space**, **Spanish**, **Botany**, **Human Body**, **Body Systems**, **Animals**, **GRE Words**, **Elements**, **Circuits**, **Word Search**, **Crossword**, **Mix Bag**, **Trace**, **Cursive** and **Likho** are courses:
twelve levels of adding and taking away, twelve of times tables and division,
seven of counting, eight of adding and taking away with shapes, six of numbers
to ten on the hands, ten of reading a clock, nine on the number line, four of
days and five of months, six of mixing colours, seven of shapes, eight of
spotting a difference, eight of coins and change, twelve of fractions, ten of
percents, eight of Roman numerals, twenty-seven of written sums in four tracks, ten
of putting numbers in order, eight of
remembering where cards are, six of repeating a sequence, nine of flags and
capitals, five of state flags, five of state outlines, eight of states,
capitals and postal codes, eight of the solar system and the sky, ten of
first words in Spanish, sixteen of plants, twelve of the human body, twelve of how the body works together, fourteen of how animals live, six of vocabulary, nine of the periodic table, twelve of electric circuits, eight of word searches, eight of crosswords, ten of questions from every quiz, six stages of tracing letters, numbers
and words, five stages of joined-up writing, nine stages of writing Hindi. Each
player's level in each of them is kept between visits, so a player starts
where they left off, not at the first level.

The level moves both ways. Right answers move the player up -- six in a row
from the start of a level -- with a flourish and the new level's name over its
first question. A miss counts twice as much as a right answer, and enough of
them move the player down one, with no message: the questions just get
easier. Two right answers in three keep a player where they are.

Six dots beside the level say how far the next one is: each right answer
fills one, a miss empties two, and the sixth is the next level. Where a
screen has a line to spare it says so in words too, "3 more to Level 5"; after
a run of misses the number is higher than six and the dots are all empty. In
some games a dot is more than one answer, and there the dots stand alone: a
board cleared in few moves in Memory, a round sorted without a slip in
Sorting, a row of four or more repeated in Cinnamon, a sum with every box
right first time in Pencil Math, a round matched in Shapes, a whole puzzle in
Crossword. At the highest level it says "Top level". Trace, Cursive and Likho
go up by finishing letters and have no dots.

Within a level, every question comes up once before any comes back, in a new
order each time round, and a question answered wrong comes back after three
others until it is answered right. Math's levels from tens and ones upwards
have hundreds of questions or more each, so there a question is drawn at
random instead and never comes back within ten.

The wrong buttons are the mistakes players make at that level: a carry
forgotten, the smaller digit taken from the larger, the sign in `4 + ? = 10`
done instead of undone, the neighbouring fact in a times table, the tens and
ones digits swapped, a clock's hands read the wrong way round.

The level is stored per player like a score, and Guest's lasts only until
another player takes the console. Starting a new game on the *Carry on?*
question starts the score again and keeps the level. With the admin PIN, the
serial console reads or sets the level of the player in use (`level
<game-id>`, see [Diagnostics](07-03-diagnostics.md#diagnostics)).

### Practice at one level

**Math**, **Counting** and **Fingers** first ask how to play. *Play* is the
climb described above. *Practice* lets the player pick any level and stay on
it for as long as they like: nobody moves up or down, and no best score is
set.

Each player's practice is kept on the console: for every level, the last
thirty days it was practised, with how many questions, how many right and how
long they took. The **Practice** tab in Scores charts it, a game or a level at
a time. Guest's practice is not kept.

On the ESP32 boards these records, and those *Progress* reads, have a storage
of their own, 448 KB. Five players with every record they can have take up
about four fifths of it, and a record is replaced by its next, never added to,
so a year of play fills it no further. Should something else fill it, the
record written longest ago is given up for the new one, whichever player's it
is. *System Info -> Memory* shows the administrator how full it is.

**Mix Bag** keeps a level of its own and moves nobody else's: an answer there
never changes the player's level in the quiz the question came from. Its
rounds are kept by subject, so its chart says which subjects are going well.

### Every game opens on its own card

Pressing a game's tile shows its card first: the game's icon, large, on its
tile's colour, with its name, what it is in a sentence, and a bar that fills
for a second and a half, over the Braino!™ mark and the copyright line. Then
the game starts; a tap starts it straight away.

<p>
  <img src="../../docs/screens/game-splash.png" width="280" alt="Chess's opening card: the chessboard icon large on a red tile, Chess, Friend or computer, a bar filling, and the Braino mark with the copyright line at the foot">
</p>

<!-- /page -->

---

[&larr; Back](03-how-it-plays.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-02-a-game-left-by-mistake-is-still-there.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
