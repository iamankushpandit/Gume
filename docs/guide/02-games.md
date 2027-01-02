# The games

*Chapter 2 of the Braino! guide.* [&larr; Install it](01-install.md) &middot; [Contents](../../README.md#the-guide) &middot; [How it plays &rarr;](03-how-it-plays.md)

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
No, and under it the kinds of console that do play it.

| Game | Needs | Not played on |
|---|---|---|
| **Trace**, **Cursive** | a finger to draw | the RG40XX V |
| **Maze** | a finger to drag | the RG40XX V, the Raspberry Pi on a TV |
| **Whack** | quick taps anywhere on the screen | the RG40XX V, the Raspberry Pi on a TV |
| **Crossword** | typing | the RG40XX V |
| **State Flags**, **State Maps** | room for their flags and outlines | the ESP32 boards and the Attaky deck, which leave them out |

A game also says whether it needs a colour screen (Color Mix, Shapes, Flags,
State Flags, Mosaic, Ludo, Cinnamon) or a fast one (Trace, Cursive, Maze,
Whack, Cinnamon, Piano). Every console today has both. Odd One does not need
colour: where its odd card differs only by colour, it has a hole in its middle
as well, drawn on a screen without colour and in the Colour-safe theme.

On a Raspberry Pi the phone is the controller, and its touch pad draws and
its keyboard types, so Trace, Cursive and Crossword stay. Tablets and the
PC build have a touchscreen or a mouse and play every game. The ESP32
boards, the Attaky Core among them, have a touchscreen too and dim none, but
their image leaves two games out.

**Why the ESP32 boards come without State Flags and State Maps.** An ESP32
board has 4 MB of flash, and Braino's part of it is 3.5 MB. The 53 games,
their maps, flags and word lists, five languages and the two radios filled
99.6% of that, so nothing new fitted beside them. Running games from a card
needs a small program of its own on the board, about 81 KB, and the only way
to find that room is for the board's image to carry fewer built-in games. So
the ESP32 images leave out two: **State Flags** and **State Maps**, whose
fifty flags and fifty outlines are about 300 KB between them. With them out
and the card-game program in, the image is 97.2% of its space. Both are still listed on those boards:
the tile is dimmed, and pressing it opens the Compatibility screen, which
says the game is not on this console, that it was removed to optimize it, and
which consoles it is now available on. Neither game is gone. Both are in the image of every console
with the room for them: the Raspberry Pi, the RG40XX V, the Android tablets
and the PC build. US States, the third of the set, stays on every board.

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

### World knowledge

| Game | What it is | What it builds |
|---|---|---|
| **Flags** | A real flag, name the country. Correct answers unlock a **capital-city bonus**. Nine levels: the famous flags, the well known, then Europe, the Americas, Asia, Oceania and Africa one at a time with every wrong answer from the same continent, the whole world, and last the whole world with every wrong answer from the flag's own continent | 195 flags with a genuine reward loop; capitals arrive as a bonus rather than a chore. Each player's level is kept between visits and moves up or down with their answers, every flag of a level comes up before any repeats, a missed flag comes back a few flags later, and flags that cannot be told apart at this size (Indonesia and Monaco, Chad and Romania) are never offered against each other |
| **US States** | Name the state, then its capital, over eight levels: the nine famous states' capitals, the same nine the other way round, the next eighteen, those twenty-seven both ways, the last twenty-three, all fifty both ways, the postal codes (*TX*), and everything mixed | US geography as a name-then-capital pair, the same loop as Flags, then the postal codes. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong codes share a first letter where they can (the eight *M* states) |
| **State Flags** | A real state flag, name the state, then its capital. Five levels: the nine famous states, the next eighteen, the last twenty-three, all fifty, and all fifty again. The capital is a bonus: it can only add | Fifty more flags with the same reward loop. Each player's level is kept between visits and moves up or down with their answers, and every flag of a level comes up before any repeats. Played on the Raspberry Pi, the RG40XX V and Android; left out of the ESP32 boards and the Attaky deck for room. |
| **State Maps** | A real state outline, name the state, then its capital. Five levels: the nine famous states, the next eighteen, the last twenty-three, all fifty, and all fifty again. The capital is a bonus: it can only add | Map-shape recognition. Each player's level is kept between visits and moves up or down with their answers, every outline of a level comes up before any repeats, and Colorado and Wyoming, the same rectangle, are never offered against each other. Played on the Raspberry Pi, the RG40XX V and Android; left out of the ESP32 boards and the Attaky deck for room. |
| **Calendar** | Days and months in order, as two courses with a level each. Days: the next day, then round the week (*after Sunday*), two or three days on, then a week and more (*10 days after Wednesday*). Months: the next month, round the year, which month is number 9, how many days a month has — and a week, a year and a leap year — then several months on | Sequence and cyclical time: the week and the year as circles rather than lists, a week on bringing the same day back, and the facts a calendar is built from. Each player's level on each is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong tiles are the mistakes players make — the day before given for the day after, the starting day counted as the first |
| **Time** | Reading an analogue clock, over ten levels: o'clock, half past, quarter past and quarter to, minutes past and minutes to in fives, then any minute with the minutes marked round the rim; then the same clock said in words (*"quarter to 4"*), in 24-hour time, twenty minutes later or fifteen earlier, and how many minutes until the next o'clock | Telling the time from the hands, then saying it the ways people say it and working with it. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong buttons are the readings players really make: the hands read the wrong way round, the hour hand read as the next number when it is nearly there, 2:20 read as 2:04, "past" and "to" mixed up, 3 p.m. written as 13:00 |
| **Space** | 176 questions about the solar system and the layers of air above it, over eight levels: the Sun, Earth and Moon; the eight planets, in order (*Which planet is fifth from the Sun?*); rocky worlds and giants; moons and small worlds; the air above us; days, years and seasons; exploring space; stars and beyond. Every answer, right or wrong, is followed by one plain sentence saying why | The sky as one continuous thing: "where does space start" and "how far up does the air go" are the same question, and a quiz that answers one and not the other leaves the join out. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the order of the planets and of the layers of air is asked every way round rather than learned as a list |
| **Spanish** | First words of Spanish, both ways round: the Spanish word, pick what it means; the English, pick the Spanish. Ten levels, one topic each: hello and goodbye, the numbers to ten, colors, animals, family, food, the body, school and home, the days of the week, and all of them mixed. Every answer, right or wrong, is followed by the pair (*el perro = the dog*) and one line of grammar for the topic, such as a color coming after the thing it describes | An elementary-school vocabulary, 91 words with their accents, and the nouns with their article, because *el* or *la* is part of the word in Spanish. The wrong answers are the other words of the same topic, which are the ones a beginner mixes up. Each player's level is kept between visits and moves up or down with their answers, and every word comes up both ways before any repeats |
| **Botany** | A whole course about plants: 390 questions over sixteen levels, each building on the last -- the parts of a plant (with a drawn plant and an arrow at its flower, leaf, stem or root) and what each part does; what plants need and why; seeds and growing; water's journey from root hairs to the leaves; making food from light; using food, day and night; flowers and pollen; fruits and seeds on the move; life cycles; plant groups, from flowering plants and conifers to ferns and mosses; plants and their habitats; food chains; the parts we eat (*Which part of a potato do we eat?*); plants in our lives; and amazing plants. Every answer, right or wrong, is followed by a line or two saying why | How a plant works as one living thing, and why: from naming its parts up through photosynthesis and respiration in simple words, water rising through a stem, pollination, seed dispersal and adaptations to desert, rainforest, pond and mountain. The wrong answers are the mistakes people make -- a potato is always offered as a root, and Spanish moss as a moss. Each player's level is kept between visits and moves up or down with their answers, and every question of a level comes up before any repeats |
| **Human Body** | A whole course in how the body works, 325 questions over twelve levels that each build on the last: the five senses; what each organ does; where the organs are; the skeleton's sixteen main bones by name, the longest and the smallest, and how many there are; what bones do and the four kinds of bone; muscles, tendons, ligaments and joints, and how a move goes from brain to nerve to muscle to bone; breathing, step by step down to the air sacs; the heart, its chambers and valves, and what blood is made of; food's journey and the kinds of teeth; the brain, nerves, reflexes, and how seeing, hearing and touch reach the brain; skin, hair, healing and growing; and staying healthy, with true-or-false facts. A body outline stands beside every question, with its skeleton inside on the bones levels and for any bone or joint: where-is-it questions light a part to name, and every other question lights its part once answered. Every answer, right or wrong, is followed by a line saying why | The body as parts that each have a job and a place, the journeys of air, blood, food, light, sound and a touch put in order step by step, both ways round, and the habits that keep it well. The wrong answers are the real mix-ups: the parts nearest the lit one, the jobs of its neighbours, the other steps of the same journey. Each player's level is kept between visits and moves up or down with their answers, and every question of a level comes up before any repeats |
| **Animals** | A whole course on how animals live: 366 questions over fourteen levels, each building on the last. The six groups (*What kind of animal is a whale?*); babies and how parents care for them; body parts and their jobs; what makes a group a group, and the tricky ones -- whale, bat, penguin, platypus; how animals move and breathe; what they eat; their senses; homes and habitats; fitting in -- camouflage, hibernation, migration, keeping warm and cool; food chains and webs; life cycles of the frog, the butterfly and the chicken; how animals talk to each other; keeping animals safe -- endangered, extinct and how to help; and amazing animals. Every answer, right or wrong, is followed by one plain sentence saying why | How animals are sorted and why, and how each one's body, food and home fit together. The wrong answers are the mistakes players make -- a whale offered as a fish, a bat as a bird, a frog as a reptile -- and never a second right answer. Each player's level is kept between visits and moves up or down with their answers, and every question of a level comes up before any repeats |
| **Elements** | **Explore** the real 118-cell periodic table, every square coloured by its family, with a key in the chart's empty corner that says in plain words what the colour means; tap the key to light up one group -- the gases, the liquids, the solids, or a family -- and dim the rest. A line goes round each family's whole area, as on a printed chart, a gas has a folded corner and a liquid waves along its foot, all with nothing picked, and a line under the chart says so. On a bigger screen each square also shows its atomic number, and on a television its name. Tap any square to read what it is and where you have met it, and to watch its atom: the nucleus with its protons and neutrons, and every electron going round on its own shell (silver's 2, 8, 18, 18 and 1); **Quiz** is a course of nine levels: the 26 famous elements' names, then their symbols and states, then where they sit and their protons; the 63 common elements the same ways, with families and which element comes next; then all 118, names and then places -- row, column and family; then all of it. **Level** follows the player, or pins the easy, common or whole table | The periodic table as a place rather than a list — a player who has never taken chemistry can find Oxygen on the chart, learn that Helium is what makes balloons float, and never be asked about an element they have not seen |
| **Circuits** | A half-built circuit, a tray of parts and a Power button: fill the sockets, switch on, and see what the circuit does — bulbs glow bright or dim, live wires light up, a short circuit shows red. Twelve levels, from the first idea to the last: close the loop; find the gap that matters; what conducts (a coin, a nail) and what does not (an eraser, a stick); add a switch; add the bulb, and find out that wire alone is a short circuit; two bulbs on one path, then a path each; cells in a row, the right way round; a switch for one path only; resistors that protect a bulb from 6, 9 and 12 V; Ohm's law, read on an ammeter; and resistors side by side. A circuit that does not work is told why (*"Too dim: the bulbs share one path"*), and after three tries the course shows one way | What a circuit is, and then how to design one: closed loops, conductors and insulators, series and parallel, voltage, current and resistance, as far as *amps = volts / ohms*. The answer is built rather than picked from four, and it is judged by working the circuit out, so any design that does the job is right. Each player's level is kept |
| **Piano** | One octave, C to C, with the note name on every key; tap or hold a key and it sounds for as long as you hold it | The first thing here with no right answer — a young player can make something rather than be tested on it, and the note names are on the keys so the naming comes for free |
| **Chess** | The full rules, against a friend or against the console — on one device, on two in the same room over Bluetooth, or on your own at Easy or Medium. Tap a piece and every square it may legally move to is ringed, including castling and en passant. Check and checkmate are called out, and so are the draws, each with its reason: stalemate, too few pieces to mate with, and fifty moves without a capture. Captured pieces are shown for both sides, the game is remembered if you put the device down, and either player can end one nobody can finish | Learning chess by seeing what is legal rather than being told when you are wrong — and the one game here two people play against each other — or, on your own, an opponent that is beatable on purpose |
| **Sea Battle** | Battleships on an 8x8 sea, for two players — passing one console, or against another in the room over Bluetooth. Your fleet is shuffled for you; hunt theirs a square at a time, watching your own sea take damage beside the board | Deduction with a memory: every miss narrows the search, and a young player works out that hits come in lines long before anyone explains it |
| **Cursive** | Joined-up handwriting, traced with a finger: capitals, lowercase, and forty-nine short words a young player knows, covering every letter but q. A word is one unbroken stroke, not a letter at a time, with the stroke order a hand actually uses, drawn a third larger than the first version because young players found it too small to follow. A numbered arrow beside each stroke shows where it starts and which way it goes, the way a handwriting workbook marks it. Five stages: small letters, capitals and joined words, each finished by tracing it through; then less help, with no arrows; then from memory, with only the start ring and the next dot. Every tab is open at every stage, and each player's stage is kept between visits. The score counts how much has been practised and never stops going up | Cursive is a different skill from printing, not a decoration on it — the joins are the skill, and there is nothing here to win or lose, only practice |
| **Ludo** | The classic race round the cross-shaped board for two to four — on one console, where each seat is a player or the computer at Easy or Normal, or across up to four consoles in the same room over Bluetooth, with computers filling any empty seats. A 6 brings a token out and rolls again, three 6s in a row lose the turn, landing on a lone token sends it home, and two tokens together make a block nobody can pass. The tokens that can move light up and a tap picks the nearest one; when there is only one move it plays itself. Every colour has its own shape as well, so the game works for a young player who cannot tell red from green, and it is remembered if you put the device down | Counting on from where you stand, and the first real decisions about risk — whether to run a token home or wait on a safe square — against a computer that plays fair: it cannot choose its dice any more than you can |
| **Backgammon** | The race for two, with the full rules — on one console, against the computer, or against another console in the room over Bluetooth. Roll, tap a checker and the points it can reach light up; take a move back with Undo until you press Done. Every forced-move rule is enforced — as many dice as possible, the higher die when only one can be played — and a game ends as a single, a gammon or a backgammon. The pip count shows how far each side has to go, and the game is remembered if you put the device down | Counting and adding on every turn, then the first real strategy: when to run, when to hold a point, and when a blot is worth the risk |
| **Mirabble** | A crossword game with letter tiles, for two — on one console, against the computer, or against another console in the room over Bluetooth. Tap a tile on your rack, tap a square; Play shows what the word will score before you press it. An 11×11 board of Braino's own design with bonus squares for a letter or a whole word counted twice or three times, and all seven tiles in one turn is a *Mirabble*, worth 30 more. The console knows 80,368 words -- every word of two to eight letters in the public-domain ENABLE list -- and a word it does not know is still allowed, after it names the word and asks "Play it anyway?". The computer plays only words it knows and misses some on purpose. Swap tiles or pass when nothing fits, and the game is remembered if you put the device down | Spelling and vocabulary, with arithmetic on every turn: which letters are worth most, and where a short word scores more than a long one |
| **Go** | The oldest board game there is, on a 9x9 board (19x19 on the 4-inch console), for two on one console, against the computer at Easy or Medium, or against another console in the room over Bluetooth. Five rule sets, chosen before the game: *Capture 1*, *3* or *5* -- first to take that many stones wins, the way it is taught in schools -- *Area*, and *Territory*, which ends with both players marking the groups that cannot live. A stone is placed in two taps, the first a ghost so a misplaced finger costs nothing, and on 19x19 the panel magnifies the five-by-five around it. Undo takes back your move and the computer's reply; the game is remembered if you put the device down | Surrounding rather than attacking, and the idea that a group lives or dies by its liberties -- the computer never fills its own eye, and a young player who watches it learns why |
| **Mancala** | The seed-sowing game played on boards like this for well over a thousand years, in its Kalah form: two rows of six pits, four seeds in each, a store at either end -- against the computer at Easy or Hard, for two passing one console, or against another console in the room over Bluetooth, each console seeing its own row at the bottom and the other's move sown live. Tap a pit and its seeds are sown one at a time round the board, a glowing ring following each seed and the seeds still in hand counted down above it. Last seed in your own store and you go again; last seed in an empty pit on your side and you capture the seeds opposite | Counting on every move, and planning: working out where a pit's seeds will end before tapping it, which is the first step from counting to thinking ahead |
| **Vepoly** | A property-trading board game on a small ring of 24 squares, for two to four on one console -- each seat a player or the computer -- or two consoles in the room over Bluetooth. Roll and walk your token round; buy the streets you land on, pay rent on everybody else's, own both streets of a colour to double the rent and build three houses and then a tower. Two Lucky squares turn over a card, Tolls fill a pot that whoever lands on Rest Stop collects, and Jail waits for three doubles in a row. Tap any square for its card -- price, rent, houses, owner. The bank lends half a street's price on it (**Loan**), repaid with ten percent on top, and a street with a loan collects no rent. Tap another player's street and press **Deal** to buy it, sell one of yours, or swap, with money either way: a computer counters an offer that is too low and gives way a little with each new one -- how much is the lobby's *Deals* choice, Easy, Fair or Tough -- and two people at one console pass it to answer Agree, Counter or No deal. Short of a street's price, borrow on your own streets and buy it the same turn. When a player goes out the news says why -- what they owed and how short they were after loans -- and the last card ranks everyone. The streets take the names of US or Indian states when the console's clock is in those time zones. A Short game ends after 15 rounds and the richest player wins; a Long one is played until one player is left. Every colour of token has its own shape, and the game is remembered if you put the device down | Money as a running total: adding rent, taking away prices, and deciding whether a street is worth what it costs now for what it may earn later -- keeping enough back to pay your way, because the bank sells your houses for half if you cannot; borrowing and paying it back with interest; and bargaining -- what a street is worth to you and to the other side |
| **Sign ABC** | The American Sign Language (ASL) hand alphabet as a course of seven short lessons, A–D to Y–Z. Each lesson first **teaches** its new hands one at a time, big, beside their letters, then **quizzes** them six times -- a hand, which letter? and a letter, which hand? -- with two questions from earlier lessons from the second lesson on. Five right opens the next lesson; fewer offers the cards again. **Practice** quizzes every letter learnt so far, for as long as you like. J and Z are signed by moving the hand, and their drawings carry the motion as an arrow | Fingerspelling, the way into signing, taught before it is tested. The wrong answers are only ever hands the player has been shown, and more often the ones that look alike -- the six fists A E M N S T, the raised fingers of K R U V -- as the alphabet is learnt |

The quizzes here keep a level for each player, and Sign ABC a score for each
letter, so what a player misses comes back: see
[What makes it more than a quiz](03-how-it-plays.md#what-makes-it-more-than-a-quiz).

### Logic, memory and attention

| Game | What it is | What it builds |
|---|---|---|
| **Cinnamon** | Repeat the colour sequence, over six levels: one step at a time, then quicker, then a new sequence every round so it cannot be learned by heart, then the same at speed, then backwards, last pad first, and backwards with a new sequence every round | Working memory and sustained attention, then holding a sequence well enough to turn it round. Each player's level is kept between visits and moves on rounds of four steps or more repeated correctly; the pace never reaches three flashes a second |
| **Memory** | Match pairs face-down, over eight levels: six cards, eight, twelve, sixteen, twenty, the full board of 24, look-alike faces (*O* and *Q*, *6* and *9*), and pairs that belong together rather than match (*G* with *g*, *7* with *3+4*) | Visual working memory. The faces change every board, each player's level is kept between visits, and a board cleared in no more than two moves a pair moves the player on |
| **Odd One** | "Tap the one that is different", over eight levels: a different colour, then a different shape, size and turn, each on its own; any of them without saying which; a colour only a shade away; one difference hidden among cards that differ in a way that does not matter; and the smallest steps | Categorisation — spotting the attribute that doesn't fit, then holding on to the one that matters while others vary. Each player's level is kept between visits and moves up or down with their answers, and the odd card can be bigger or smaller, upside down or the right way up, so no rule but looking finds it. Two modes: *Timed* races the clock and shows each right answer's time beside the player's fastest at that level as two bars, and how far behind or ahead of it they were; *Practice* has no clock and a Next button. In the Colour-safe theme, and on a screen without colour, a card that differs only by its colour has a hole in its middle as well, so every level can be answered |
| **Shapes** | Match four shapes to four targets, over seven levels that each ask something new about a shape: its outline, in any colour (*"purple star"*); the **lookalikes** a young player calls circle and square (oval, rectangle, diamond, trapezium, parallelogram, kite); how many **sides** it has; its **name**, with none on the picture; its outline **turned**; **concave or convex**, with the word on the row; and the sides of any shape, stars and the cross included | Holding two attributes in mind at once, then shape vocabulary a young player can use: that a hexagon is a hexagon because it has six sides, that an oval is not a circle, that a triangle is still a triangle upside down, and that concave and convex are the names for bending in and bulging out. Each player's level is kept between visits and moves on a round with no wrong match, every shape of a level comes up before any repeats, and a shape matched wrongly comes back a few shapes later |
| **Color Mix** | Mixing paint, over six levels: the first mixes (*red + yellow*), lighter and darker with white or black, the same mixes backwards (*red + ? = pink*), the colours between a primary and its neighbour, opposite colours that make brown, and last mixing light, where red and green make yellow | Colour theory, and that mixing is predictable — then that it can be run backwards, and that light does not mix like paint. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong buttons are the colours a mix is mistaken for — another mix sharing one of its colours, darker for lighter, and for light, what the same two make as paint |
| **Microku** | 2×2 up to 6×6 grids | Constraint reasoning, scaled to a player's level |
| **Slide** | Slide numbered tiles into order | Planning several moves ahead |
| **Maze** | Drag a dot to the exit | Fine motor control and route planning |
| **Whack** | Tap the smiles before they vanish | Reaction time and visual scanning |
| **Tic-Tac-Toe** | Two players | Turn-taking and blocking |
| **Trace** | Trace uppercase, lowercase, digits and fifty-four short printed words following dots. A numbered arrow beside each stroke, outside the letter, shows where it starts and which way it goes, with an extra arrow at a sharp turn like the top of an A. Words are spelled out of the same lowercase letters, so a young player writes 'cat' with the strokes they practised on c, a and t. Six stages: capitals, small letters, numbers and words, each finished by tracing it through; then less help, with no arrows; then from memory, with only the start ring and the next dot. Every tab is open at every stage, and each player's stage is kept between visits | Letter formation and stroke order, with Again and Next controls so a player can repeat any character, then putting letters together into words |
| **GRE Words** | **Study** flips a card to its meaning and an example; **Quiz** asks over six levels: pick the meaning, with the wrong ones another part of speech; pick it from four of the same part of speech; pick the word from its meaning; pick the word that fills the gap in its own sentence; tell a word from its look-alikes, the words beside it in the alphabet; and all of them mixed | 250 GRE-level words: uncommon ones, such as *laconic* and *ephemeral*, met more in books than in talk. Each player's level is kept between visits and moves up or down with their quiz answers, every word comes up before any repeats, and a word missed or marked *Didn't* comes back a few words later |
| **Crossword** | A small crossword made fresh each time from everyday words, each asked by a clue a parent would give ("A pet that barks."). Press a word's squares, or the clue to go to the next word; a row of letter tiles under the grid holds that word's letters, shuffled, and pressing one puts it in the next square. A right word turns green and stays, a wrong one shows red and its letters go back. Eight levels: two crossing words, then three and four; extra tiles that are not in the word; five words; longer words; six; and a grid of seven. **Hint** fills a square. A puzzle finished with no more than one slip counts towards the level | Reading a short clue and spelling the answer: choosing the right letters among a few and putting them in order, with the crossing letters as a check. Each player's level is kept |
| **Word Search** | Every word in the list is hidden in a grid of letters: drag from its first letter to its last, or tap one end and then the other. Eight levels, each a bigger grid or a new way for a word to run: across only in a 5×6 grid; down as well; longer words; the downward slant; both slants; backwards and upwards; every one of the eight ways; and an 8×10 grid of eight words. A line that is not a word flashes red, and **Hint** lights a word's first letter. A word found shows what it names: box after box along it the letter is scratched away, as on a scratch card, and a picture comes out from under it, so LEG is three legs. All 159 words have their own; a press brings the letters back at once, and one on another letter goes straight on with the next word. A puzzle cleared with no more than one slip counts towards the level, and six dots and a number say how many more the next level takes. **No list** deals the same grids and says how many words are hidden, an empty line for each, but not which: any real word of three letters or more counts, hidden there or not, and Done lights the ones that were missed; it has a level of its own. Two players can pass one console and take turns instead, over four words, each with a colour and a shape of their own: a word marked exactly is a point, one marked with extra letters goes to the other player, and two each is a draw. It plays upright as well as on its side, with the words under the grid | Visual scanning and spelling: holding a word in mind while the eye sweeps rows, columns and diagonals for it, and reading a word backwards. Each player's level is kept |
| **Dice** | Pick one, two or three dice and throw them | A physical randomiser to play board games with when the real dice are lost. Keeps no score, because a best total would be luck |
| **Coin Flip** | Spin a coin, best of one, three or five | Settling an argument fairly, and seeing that best-of-five is not the same as one toss. Keeps no score, for the same reason |
| **Mosaic** | A tile-drafting game for two — against the computer, passing one console, or against another console in the room over Bluetooth. Five plates of bright tiles sit on the table: tap a colour and you take every tile of it, while the rest slide to the middle. Put them on one of your five rows; a full row sends one tile to its place on your wall at the end of the round, scoring more the more it touches. Tiles that do not fit fall to the floor and cost points. The rows that can take your tiles light up, with the tiles shown where they would land, and every colour has its own shape as well as its hue | Planning a turn ahead, weighing a sure point now against a bigger one later, and counting what a choice leaves for the other player. Bonuses for a full row, column or colour reward a plan over a whole game |

## Every game

One screen per game, in launcher order.

### Numbers and early maths

<p align="center">
  <img src="../../docs/screens/counting.png" width="300" alt="Counting: tens and ones, rods of ten and the ones beside them">
  <img src="../../docs/screens/fingers-count.png" width="300" alt="Finger Counting: count them">
  <img src="../../docs/screens/fingers-show.png" width="300" alt="Finger Counting: show me N">
  <img src="../../docs/screens/shapearith.png" width="300" alt="Shape Arith">
</p>
<p align="center">
  <img src="../../docs/screens/numberline.png" width="300" alt="Number Line">
  <img src="../../docs/screens/math.png" width="300" alt="Math: a missing number on level 12">
  <img src="../../docs/screens/multiply.png" width="300" alt="Multiplication: a division on level 10">
</p>
<p align="center">
  <img src="../../docs/screens/fractions.png" width="300" alt="Fractions">
  <img src="../../docs/screens/money.png" width="300" alt="Money: a five and a one dollar note over a quarter and two dimes">
  <img src="../../docs/screens/money-picker.png" width="300" alt="Money: which money do you use? Six currencies to choose from">
  <img src="../../docs/screens/money-rupee.png" width="300" alt="Money: rupee notes and coins">
  <img src="../../docs/screens/percent.png" width="300" alt="Percent">
  <img src="../../docs/screens/percent-make.png" width="300" alt="Percent: shade the circle">
</p>
<p align="center">
  <img src="../../docs/screens/sorting.png" width="300" alt="Sorting">
  <img src="../../docs/screens/math-words.png" width="300" alt="Math: a word problem">
  <img src="../../docs/screens/roman.png" width="300" alt="Roman Numerals: read the numeral">
</p>
<p align="center">
  <img src="../../docs/screens/roman-write.png" width="300" alt="Roman Numerals: write the number">
  <img src="../../docs/screens/pencilmath.png" width="300" alt="Pencil Math: a borrow across a 0">
  <img src="../../docs/screens/pencilmath-times.png" width="300" alt="Pencil Math: long multiplication">
</p>

### World knowledge

<p align="center">
  <img src="../../docs/screens/flags-country.png" width="300" alt="Flags: name the country">
  <img src="../../docs/screens/flags-capital.png" width="300" alt="Flags: capital bonus">
  <img src="../../docs/screens/states.png" width="300" alt="US States: name the capital">
</p>
<p align="center">
  <img src="../../docs/screens/stateflags.png" width="300" alt="State Flags: name the state">
  <img src="../../docs/screens/statemaps.png" width="300" alt="State Maps: name the outline">
  <img src="../../docs/screens/calendar.png" width="300" alt="Calendar">
</p>
<p align="center">
  <img src="../../docs/screens/time.png" width="300" alt="Time">
  <img src="../../docs/screens/elements.png" width="300" alt="Elements: the periodic table">
  <img src="../../docs/screens/elements-card.png" width="300" alt="Elements: one element up close">
</p>
<p align="center">
  <img src="../../docs/screens/elements-quiz.png" width="300" alt="Elements: find it in the table">
  <img src="../../docs/screens/elements-groups.png" width="300" alt="Elements: the gases lit up">
  <img src="../../docs/screens/elements-picker.png" width="300" alt="Elements: the groups to light up">
  <img src="../../docs/screens/space.png" width="300" alt="Space: the solar system and the air above us">
</p>
<p align="center">
  <img src="../../docs/screens/space-answered.png" width="300" alt="Space: the fact after an answer">
  <img src="../../docs/screens/spanish.png" width="300" alt="Spanish: what does the word mean?">
  <img src="../../docs/screens/spanish-say.png" width="300" alt="Spanish: say it in Spanish">
  <img src="../../docs/screens/botany.png" width="300" alt="Botany: what is the arrow pointing at?">
  <img src="../../docs/screens/botany-eat.png" width="300" alt="Botany: which part of a potato do we eat?">
  <img src="../../docs/screens/piano.png" width="300" alt="Piano: one octave">
</p>
<p align="center">
  <img src="../../docs/screens/chess.png" width="300" alt="Chess: legal moves ringed, captures beside the board">
  <img src="../../docs/screens/seabattle.png" width="300" alt="Sea Battle: hunting the fleet, your sea beside it">
  <img src="../../docs/screens/cursive.png" width="300" alt="Cursive: tracing the word dog">
</p>
<p align="center">
  <img src="../../docs/screens/signs.png" width="300" alt="Sign ABC: seven lessons, each opened by passing the last">
  <img src="../../docs/screens/signs-teach.png" width="300" alt="Sign ABC: a lesson shows each new hand first">
  <img src="../../docs/screens/signs-quiz.png" width="300" alt="Sign ABC: the lesson quiz, which letter is this hand?">
</p>
<p align="center">
  <img src="../../docs/screens/signs-find.png" width="300" alt="Sign ABC: the lesson quiz, which hand is this letter?">
  <img src="../../docs/screens/signs-result.png" width="300" alt="Sign ABC: a lesson passed, the next one open">
</p>
<p align="center">
  <img src="../../docs/screens/ludo.png" width="300" alt="Ludo: tokens racing round the board, the die beside it">
  <img src="../../docs/screens/ludo-lobby.png" width="300" alt="Ludo: choosing who sits in each seat">
</p>
<p align="center">
  <img src="../../docs/screens/ludo-table.png" width="300" alt="Ludo: inviting consoles in the room">
</p>
<p align="center">
  <img src="../../docs/screens/backgammon.png" width="300" alt="Backgammon: a checker picked up, where it can go">
  <img src="../../docs/screens/backgammon-lobby.png" width="300" alt="Backgammon: one console, the computer, or nearby">
  <img src="../../docs/screens/mirabble.png" width="300" alt="Mirabble: tiles laid, and what they will score">
  <img src="../../docs/screens/mirabble-lobby.png" width="300" alt="Mirabble: one console, the computer, or nearby">
</p>
<p align="center">
  <img src="../../docs/screens/go.png" width="300" alt="Go: a ghost stone where the finger landed, the panel saying what it takes">
  <img src="../../docs/screens/go-lobby.png" width="300" alt="Go: rules and level chips, one console, the computer, or nearby">
  <img src="../../docs/screens/mancala.png" width="300" alt="Mancala: the last seed in the store, so it is your turn again">
  <img src="../../docs/screens/mancala-lobby.png" width="300" alt="Mancala: consoles in the room, one inviting you">
</p>
<p align="center">
  <img src="../../docs/screens/circuits.png" width="300" alt="Circuits: two bulbs, a path each, powered">
</p>
<p align="center">
  <img src="../../docs/screens/micropoly.png" width="300" alt="Vepoly: a street's card in the middle of the board, Buy or Pass beside it">
  <img src="../../docs/screens/micropoly-lobby.png" width="300" alt="Vepoly: four seats, each a player, the computer or off">
</p>

### Logic, memory and attention

<p align="center">
  <img src="../../docs/screens/cinnamon.png" width="300" alt="Cinnamon Says">
  <img src="../../docs/screens/memory.png" width="300" alt="Memory Match">
  <img src="../../docs/screens/oddone.png" width="300" alt="Odd One Out">
  <img src="../../docs/screens/oddone-marked.png" width="300" alt="Odd One Out in the Colour-safe theme: nine circles, one a shade lighter, and that one has a hole in its middle as well">
</p>
<p align="center">
  <img src="../../docs/screens/shapes.png" width="300" alt="Shape & Color">
  <img src="../../docs/screens/shapes-concave.png" width="300" alt="Shape & Color: concave against convex">
  <img src="../../docs/screens/colormix.png" width="300" alt="Color Mix">
  <img src="../../docs/screens/microku.png" width="300" alt="Microku">
</p>
<p align="center">
  <img src="../../docs/screens/slide.png" width="300" alt="Slide Puzzle">
  <img src="../../docs/screens/maze.png" width="300" alt="Maze">
  <img src="../../docs/screens/whack.png" width="300" alt="Whack A Mole">
</p>
<p align="center">
  <img src="../../docs/screens/tictactoe.png" width="300" alt="Tic-Tac-Toe">
  <img src="../../docs/screens/trace.png" width="300" alt="Trace: uppercase and digits">
  <img src="../../docs/screens/trace-lower.png" width="300" alt="Trace: lowercase letters">
  <img src="../../docs/screens/trace-words.png" width="300" alt="Trace: printed words">
  <img src="../../docs/screens/grewords.png" width="300" alt="GRE Words: pick the meaning">
  <img src="../../docs/screens/grewords-study.png" width="300" alt="GRE Words: study card">
  <img src="../../docs/screens/dice.png" width="300" alt="Dice: three dice thrown">
  <img src="../../docs/screens/coinflip.png" width="300" alt="Coin Flip: best of five">
  <img src="../../docs/screens/wordsearch.png" width="300" alt="Word Search: two words found, one line being dragged">
  <img src="../../docs/screens/wordsearch-tall.png" width="225" alt="Word Search, Tall layout">
  <img src="../../docs/screens/wordsearch-picture.png" width="300" alt="Word Search: ROBIN is found, and a robin has been scratched free in each of its five boxes">
  <img src="../../docs/screens/wordsearch-choose.png" width="300" alt="Word Search: with the list, without it, or two players">
  <img src="../../docs/screens/wordsearch-no-list.png" width="300" alt="Word Search with no list: two of six words found, a line waiting for each of the others">
  <img src="../../docs/screens/wordsearch-no-list-over.png" width="300" alt="Word Search with no list: the words that were missed are lit">
  <img src="../../docs/screens/wordsearch-two.png" width="300" alt="Word Search, two players: a line waiting for Check">
  <img src="../../docs/screens/wordsearch-two-miss.png" width="300" alt="Word Search, two players: a letter too many gives the word away">
  <img src="../../docs/screens/wordsearch-two-result.png" width="300" alt="Word Search, two players: the result">
  <img src="../../docs/screens/crossword.png" width="300" alt="Crossword: one word in, the next being spelled">
</p>
<p align="center">
  <img src="../../docs/screens/mosaic.png" width="300" alt="Mosaic: tiles picked up, the rows that can take them lit">
  <img src="../../docs/screens/mosaic-lobby.png" width="300" alt="Mosaic: the computer, two players here, or a console nearby">
  <img src="../../docs/screens/mosaic-nearby.png" width="300" alt="Mosaic: against another console in the room">
</p>

---

[&larr; Install it](01-install.md) &middot; [Contents](../../README.md#the-guide) &middot; [How it plays &rarr;](03-how-it-plays.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
