# The games, page 1 of 4

[&larr; Back](02-games.md) &middot; [The games](02-games.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](02-02-logic-and-the-gallery-numbers-and-early-maths.md)

<!-- page -->

## The games

Every game can be hidden from a player's launcher
in **Profiles → the player's pencil → Games**, so you can pare the list down to what one player
needs without touching anyone else's. Only the admin can change it.

**A console plays only the games its own controls play well, and says so
about the rest.** Every game can be reached with a d-pad, but tracing a
letter with a stick, or catching a mole by remote, is a game a player gives
up on. So a game says what it needs, a console says what it gives, and a
game a console does not play keeps its tile, dimmed to black, white and grey
with no colour left in it. Pressing it opens the
**Compatibility** screen: a table with what the game needs in one column and
whether this console has it in the other, a tick or a cross beside each Yes or
No, and under it the kinds of console that do play it. The administrator can
hide those games instead: **Settings → Device → Unplayable games** goes from
*Dimmed* to *Hidden*, and they leave the home screen, its letters and its
search, games from a card among them. The players' lists of games stay as they
were, and a console that plays every game has no such button.

| Game | Needs | Not played on |
|---|---|---|
| **Trace**, **Cursive** | a finger to draw | the RG40XX V |
| **Maze** | a finger to drag | the RG40XX V, the Raspberry Pi on a TV |
| **Whack** | quick taps anywhere on the screen | the RG40XX V, the Raspberry Pi on a TV |
| **Crossword** | typing | the RG40XX V |
| **State Flags**, **State Maps** | room for their flags and outlines | the ESP32 boards and the Attaky deck, which leave them out |
| **Mix Bag** | room for its questions | the ESP32 boards and the Attaky deck, which leave it out |
| **Body Systems** | room for its questions and drawings | the ESP32 boards and the Attaky deck, which leave it out |
| **Likho** | room for its letters | the ESP32 boards and the Attaky deck, which leave it out |

A game also says whether it needs a colour screen (Color Mix, Shapes, Flags,
State Flags, Mosaic, Ludo, Cinnamon) or a fast one (Trace, Cursive, Likho,
Maze, Whack, Cinnamon, Piano). Every console today has both. Odd One does not need
colour: where its odd card differs only by colour, it has a hole in its middle
as well, drawn on a screen without colour and in the Colour-safe theme.

On a Raspberry Pi the phone is the controller, and its touch pad draws and
its keyboard types, so Trace, Cursive and Crossword stay. Tablets and the
PC build have a touchscreen or a mouse and play every game. The ESP32
boards, the Attaky Core among them, have a touchscreen too and dim none, but
their image leaves five games out.

**Why the ESP32 boards come without five of the games.** An ESP32
board has 4 MB of flash, and Braino's part of it is 3.5 MB. The 53 games of 5.16,
their maps, flags and word lists, five languages and the two radios filled
99.6% of that, so nothing new fitted beside them. Running games from a card
needs a small program of its own on the board, about 81 KB, and the only way
to find that room is for the board's image to carry fewer built-in games. So
the ESP32 images leave out **State Flags** and **State Maps**, whose
fifty flags and fifty outlines are about 300 KB between them. With them out
and the card-game program in, the image is 98.1% of its space. All five games are still listed on those boards:
the tile is dimmed, and pressing it opens the Compatibility screen, which
says the game is not on this console, that it was removed to optimize it, and
which consoles it is now available on. US States, the third of the set, stays
on every board.

**Mix Bag**, **Body Systems** and **Likho** are the other three. They came after them, and a
new game is made for the consoles where memory is not an issue, so the room that
is left on a board stays for what every player there uses. None of the five is
gone: they are in the image of the Raspberry Pi, the RG40XX V, the Android tablets
and the PC build.

### Numbers and early maths

| Game | What it is | What it builds |
|---|---|---|
| **Counting** | "How many objects?" — tap the matching number, over seven levels: to five in a row, to ten on a ten-frame, scattered with no pattern (none at all included), to twenty in two rows of ten, one more and one less, tens and ones to 99 with rods of ten, and counting in twos, fives and tens | One-to-one correspondence first — counting means one number for each object — then seeing five and ten at a glance, place value and skip counting, which adding and the times tables are built on. Each player's level is kept between visits and moves up or down with their answers. Every question of a level comes up before any repeats, and one answered wrong comes back a few questions later |
| **Fingers** | Numbers to ten on two hands, over six levels: one hand, raised in order from the thumb; a whole hand and some more; any fingers; how many are down; both hands added together; and changing a number already shown (*"Make it 4"*). Each level asks *"How many fingers?"* and the player taps the number, or *"Show me 7 fingers"* and the player raises them and taps Done | Counting on hands in **both** directions — recognising a quantity and producing one — then five as a whole hand, the partners of ten, adding on two hands and counting on and back. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and showing a number ends on Done, so tapping fingers without counting can be wrong |
| **Shape Arith** | Adding and taking away with shapes the player can count, over eight levels: adding to five, taking away within five, the same within ten in rows of five, zero (adding nothing, taking nothing, taking everything), how many more fill a frame of five to ten, adding past ten and taking away back past ten. A second group arrives a shape at a time; a group taken away blinks, goes, and stays in view beside what is left | Makes adding and taking away concrete before they are written: joining two groups and removing one, with every answer there to be counted, through zero and the step across ten that Math then asks with numerals only. Each player's level is kept between visits and moves up or down with their answers. Every question of a level comes up before any repeats, one answered wrong comes back a few questions later, and the wrong buttons are the mistakes players really make, such as counting the shapes taken away instead of the ones left |
| **Number Line** | A frog hops along a number line, over nine levels: first the player watches the hops and reads where it landed; from then on the question comes first and the frog checks the answer. Adding and taking away within ten, how many hops from one mark to another (*3 + ? = 8*), crossing ten in two hops — to ten, then the rest — hops of ten to a hundred, which ten a number is nearest, equal hops from zero, and the line below zero | Turns addition and subtraction into *movement* — the mental model behind mental arithmetic — then the strategies built on it: bridging through ten, counting in tens, rounding, skip counting and negative numbers. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong buttons are the mistakes the line invites, such as counting the starting mark as the first hop |
| **Math** | "Tap the answer" — adding and taking away in twelve levels, numerals only: sums to ten, number bonds (4 + ? = 10), crossing ten, tens and ones, carrying, borrowing, three-digit sums and two-digit missing numbers (? + 38 = 75). From level 4 about a third of the questions arrive as **word problems**: "Nia has 21 shells and gives 8 away. How many are left?" | Quick, sure recall of the adding and taking-away facts, then carrying, borrowing and finding a missing number, and working out which sum a sentence is asking for. Each player's level is kept: it goes up with steady right answers and quietly back down after repeated misses. On the first five levels every question comes up before any repeats and a missed one comes back a few questions later, and the wrong buttons are the mistakes players really make, such as forgetting to carry |
| **Multiply** | "Tap the product" — the times tables in teaching order, twelve levels: twos, fives and tens; threes and fours; 0 and 1; sixes and eights; sevens and nines; elevens and twelves; all of them mixed. Then missing numbers (? x 7 = 56) and division as the same facts backwards, up to 144 ÷ 12 | Fluent recall of the multiplication facts, then the link between multiplying and dividing. Each player's level is kept and goes up or down with their answers, every fact in a level comes up before any repeats, and a missed one comes back a few questions later. The wrong buttons are the neighbouring facts, such as 49 offered for 7 x 8 |
| **Fractions** | Twelve levels, from pies to written sums: name a pie and find the pie for a fraction, in halves and quarters, then thirds, then fifths, sixths and eighths; which of two is bigger — one piece each, the same bottom number, the same top number; equal fractions (*6/8 is 3/4*); comparing any two, with pies and then without; a fraction of a number (*3/4 of 12*); adding and taking away with the same bottom number; and more than one whole (*7/4 = 1 3/4*) | Connects the written fraction to the amount it represents, then the reasoning that comes after: that a bigger bottom number means a smaller piece, that two fractions can be the same amount, and how fractions add. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong answers are the misreadings players make — the empty slices counted, the bottom numbers added (*3/8 + 2/8 = 5/16*) — never a second right answer |
| **Money** | Coins and notes in the money the player uses -- the US dollar, the euro, the Japanese yen, the British pound, the Chinese yuan or the Indian rupee, picked the first time and changed from the chip at the top -- every coin and note in the colour it has in circulation. Eight levels in each: the smallest coins; more coins, and making an amount from a tray; all the coins, and which of two piles is worth more; notes; change in round steps; change exactly; making an amount with the fewest coins and notes; and change from two prices at the shop | Coin and note values and everyday arithmetic in the player's own money -- and that more pieces is not more money, which the piles are built to show. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong amounts are the slips players make: a piece missed or counted twice, every piece counted as the smallest, the price given back as the change |
| **Percent** | Ten levels on a circle and then off it: read and shade quarters, tens and fives (from fives on the shaded amount is not printed, so the circle is what is read); fractions as percents (*3/4 = 75%*); 50% and 10% of a number, then 25% and 75%, then any ten percent, then the fives; what percent one number is of another; and adding or taking a percent off | Percentage as a portion of a whole, before it is an algorithm, then the arithmetic built on it. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, every answer is a whole number, and the wrong answers are the mistakes players make — the top of a fraction taken as the percent, the part left over, the other direction |
| **Sorting** | "Tap smallest to largest" (or the reverse), over ten levels: three small numbers, to twenty, both ways round, two digits, look-alikes (*36* and *63*), three digits made of the same three digits, below zero, decimals (*0.45* is less than *0.5*), fractions, and decimals and fractions together | Ordering and magnitude comparison, then place value, negative numbers and the size of a decimal or a fraction. Each player's level is kept between visits and moves on a board sorted with no wrong tap, and from level 3 the direction is chosen at random, never three boards the same way |
| **Roman** | Roman numerals, both ways round: read one, or write a number as one. The symbol key and the rule for the level stay on the screen, and every answer is followed by the number taken apart — `XIV = X + IV = 10 + 4`. The wrong answers are the real mistakes: reading XIV as 10 + 1 + 5, or writing 4 as IIII | Place value in a system that has none, and the habit of checking a smaller symbol before a bigger one. Eight levels, one sign at a time — I V X, tens, L, C, D, M — then the whole notation, with small numbers still coming back, and last, spotting the numeral written wrongly (*IC* for 99, *XXXX* for 40). Each player's level is kept between visits and moves up or down with their answers, and numbers with a 4 or a 9, the subtractive pairs, come up more often |
| **Pencil Math** | Adding, taking away, times and dividing worked out on **squared paper**, one digit to a box, the way they are in an exercise book. Every step of the method is a box of its own and is checked before the sum goes on: the 1 carried over the tens, the digit a borrow leaves behind (struck through, with the new one written over it, and a 0 crossed on the way becoming 9), the 0 under the ones before multiplying by the tens, and in short division what is left over, carried into the corner of the next box. The box waiting for a digit blinks, with a caret, so there is never a question of where the next number goes. A shorter number gets 0s in front, in a muted ink (8 + 6 is 08 + 06), so the column a carry goes into is an ordinary column, 0 + 0 + the carried 1; a carry flashes in the box it goes into, a borrowed ten flashes into place, and writing the 1 of 14 where the 4 goes is explained, not marked wrong. A wrong digit shows in red and may be tried again; a second miss writes it in with the working. A sum earns a star only if every box went in right first time. Plays upright as well as on its side | The written methods themselves, not just the answers. Four tracks, each from one digit: six levels of adding, seven each of taking away, times (to long multiplication, three digits by two) and dividing (to four digits, remainders and a 0 in the answer). The first three levels of each are taught: a sum is worked through first, box by box, with the boxes each step comes from lit, and the question for every box stays on the screen. From level four the player works every box unprompted and can ask for a hint. Each player's level in each track is kept between visits |

<!-- /page -->

---

[&larr; Back](02-games.md) &middot; [The games](02-games.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](02-02-logic-and-the-gallery-numbers-and-early-maths.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
