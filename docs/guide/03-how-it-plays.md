# How it plays

*Chapter 3 of the Braino! guide.* [&larr; The games](02-games.md) &middot; [Contents](../../README.md#the-guide) &middot; [The screens &rarr;](04-screens.md)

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
<game-id>`, see [Diagnostics](07-build.md#diagnostics)).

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

### A game left by mistake is still there

Home is one press -- a tap in the corner, the BOOT key, or on a console with
keys the one beside the key that answers -- and players pressed it by mistake
and lost the game they were in. A game left in the middle is now kept. Open
it again and it asks **Carry on?** or **New game**; Carry on puts back the
question that was on the screen, the score, the puzzle half done. Screens that
hold a place rather than a game come straight back with no question: the
letter being traced, the tab that was open, and most board games, which have
their own End game.

<p>
  <img src="../../docs/screens/carry-on.png" width="280" alt="The Carry on? question: two buttons, Carry on and New game, under the game's own title">
  <img src="../../docs/screens/compatibility.png" width="280" alt="The Compatibility screen: a table of what a game needs and whether this console has it, and the kinds of console that play it">
  <img src="../../docs/screens/search.png" width="280" alt="Search: CH typed in the field, Chess and Word Search found under it, the keypad below">
</p>

It is kept until another game is opened or the console is switched off, and
only for the player who left it: somebody else opening the same game gets a
new one. Chess, Go, Ludo, Backgammon, Sea Battle, Mirabble and Vepoly save
theirs as well, except Guest's, so it is still there after either; so is any
game against another console. Nothing is stored for the rest.

Time away does not count. A countdown or a stopwatch stops while the game
is off the screen, and while the console sleeps or is locked -- before this, a
timed game ran out behind a dark panel.

### Phones as remotes, and group games

On a console with an HDMI socket -- a Raspberry Pi Zero, the RG40XX V on a
television -- the phones in the room can join in. Nothing is installed on
them:

- **Press the phone control** in the header, beside the speaker. The screen
  shows a code to scan. A phone on the same Wi-Fi network as the console
  opens a page the console itself serves. A console with no network to be
  on makes one of its own, and then the code joins the phone to it. The card
  with the code is up for twenty seconds, longer while its buttons are being
  used, and says so while the console is still looking for a network. A
  Raspberry Pi shows it as it starts too, and that one stays until a phone
  has used it or something is pressed. A sleeping console shows no card, so
  that one keeps the console awake as well, for up to half an hour.
- **The phone is a remote.** It has the arrows, OK, Back and Home, a number
  pad when the screen asks for a PIN, the phone's own keyboard when the
  screen asks for a name, and a touch pad that draws for Trace, Cursive and Likho.
  In a group game the arrows, OK and Back are under the answers, on the same
  page; a tap folds them into one line, and they fold by themselves where the
  game needs the whole phone.
  A Raspberry Pi has no controls of its own, so it listens from the moment
  it starts.
- **A phone types a code before it is the remote.** The join card and
  About's **Phones in the room** page show a four-digit code; until a phone
  has typed it, the console ignores that phone's arrows, keys, typing and
  touch pad. All it can do is ask for the join card, open and play the
  group games, and answer a quiz played in a group, which presses one of four
  equal buttons in two rows while a game is on the screen, and nothing on any
  other screen. So a phone that is only on the same Wi-Fi cannot drive the
  console. The code is new each time
  the console starts, and the administrator can change it from About (**New
  code**), which makes every phone type the new one. After three wrong
  codes, or three wrong PINs typed on phones, no phone may try again for 30
  seconds. The console's own controls are never made to wait.
- **Group games** turn every phone into a buzzer and the television into
  the stage: Pin drop, Draw and guess, Bluff quiz, Spelling bee, Number
  race, Which is more?, Name one and Quiz time. **Their tile is the first on
  the home screen.** With nobody in the room it shows a large code and three
  steps -- scan it, type a name, the first to join picks a game -- each ticked
  as it happens, and goes on to the games by itself; with somebody there it
  starts at the games. The search finds the tile by any of the eight names,
  and a console without HDMI has no such tile. The first phone to join
  leads: it picks the game, starts it and moves it on. Eight players fit,
  and every one of them is on the television. **The clock is a ring at the
  top**, large enough to read from the sofa: it empties as the seconds go,
  and turns red and grows for the last five. After the answer it counts down
  to what comes next, and before each question the television says which one
  it is. The phones show the same clock as a bar.
- **Playing keeps the console awake.** Every answer in a group game, from
  a phone that has joined it, and every key a remote phone presses, counts
  as using the console, so the screen saver and the lock screen do not
  come over a game the room is playing. A phone that only opens the page,
  joins or types a code does not count, so a phone left on the page cannot
  keep the console awake. Once the room stops for longer than the idle
  time, the saver comes as usual. **It does not keep the administrator signed
  in**: joining a group game needs no code, so when nobody has pressed
  anything on the console, or on a phone that typed the code, for the idle
  time, the administrator's session ends and the game goes on.

<p>
  <img src="../../docs/screens/tv/start.png" width="420" alt="What the Group games tile opens: a large code, the three steps to join, and the eight games with a line each">
  <img src="../../docs/screens/tv/join.png" width="420" alt="The join card over the home screen on a television: a code to scan, the page's address, and Group games and Close">
  <img src="../../docs/screens/tv/join-own.png" width="420" alt="The join card on a console with no Wi-Fi network: the network it made, its password, the page's address, and one code that joins it">
  <img src="../../docs/screens/tv/games.png" width="420" alt="The eight group games on the television, each with a line on how it is played, and the four players along the foot">
</p>

<p>
  <img src="../../docs/screens/tv/pin-drop.png" width="420" alt="Pin drop: where is a country, four pins on the world map with each player's distance and points">
  <img src="../../docs/screens/tv/draw.png" width="420" alt="Draw and guess: a player's drawing, the word as blanks, and who has got it">
  <img src="../../docs/screens/tv/bluff.png" width="420" alt="Bluff quiz: the real answer among the players' fakes, and who each one fooled">
  <img src="../../docs/screens/tv/spell.png" width="420" alt="Spelling bee: the team's word in a sentence with a gap, the letters so far, and whose letter is next">
  <img src="../../docs/screens/tv/race.png" width="420" alt="Number race: a sum, four answers with who chose each, and who was fastest">
  <img src="../../docs/screens/tv/more.png" width="420" alt="Which is more?: two real things, how big each is, and about how many times as much">
  <img src="../../docs/screens/tv/names.png" width="420" alt="Name one: a fruit or vegetable beginning with S, every player's answers and the points each scored">
  <img src="../../docs/screens/tv/quiz.png" width="420" alt="Quiz time: a question from the Animals quiz, the right answer lit, and who was fastest">
  <img src="../../docs/screens/tv/scores.png" width="420" alt="The final scores of a group game, with Play again and Other game">
</p>

<p>
  <img src="../../docs/screens/phone/pair.png" width="200" alt="The page on a phone that has just joined: type the code the television shows to use it as a remote">
  <img src="../../docs/screens/phone/remote.png" width="200" alt="The page on a phone, as a remote: arrows, OK, Back and Home">
  <img src="../../docs/screens/phone/games.png" width="200" alt="The page on the leading phone: the group games to choose from">
  <img src="../../docs/screens/phone/race.png" width="200" alt="The page on a phone during Number race: four answers to press">
</p>

The television, the join card and the phones' page are all in the
console's language, and change with it. What Draw and
guess, Bluff quiz, Spelling bee and Name one are played with stays English
-- the word to draw, Bluff quiz's questions and their real answers, the word
to spell and the sentence read with it, and the lists Name one's answers are
checked against -- because the answers are typed on a phone, in English, and
the questions belong with them; the lobby says so in the other languages.
No buzzer round opens while the join card is up.

The console joins the network you already have. With none saved, or the
saved one out of reach for a minute and a half, it makes a Wi-Fi network of
its own for the phones and gives it up once it is on Wi-Fi again: WPA2, with
a name and a password drawn afresh each time it starts, shown on the join
card and in its code, and kept nowhere else. If phones are on that network
when the administrator picks another one, or forgets the one they share, the
console asks first: how many phones will disconnect, how they come back, and
**Join** or **Not now**, on the screen and on the phone that is the remote.
The phones are told what to do before the network goes, and the card
afterwards has the two steps: join this phone to the network, by its name,
then scan the code. It never shows that network's password. While a group game
is up nothing asks this: Settings is not reachable from inside one, and the
serial console's `wifi` is refused; at any other time that asks nobody, tells
the phones and changes the network at once. The console also makes its own network when the
one it is on goes while it is on -- a router switched off -- and the card comes
back with the new code if a phone was in use. That network reaches nothing:
the console routes nothing through it and its DNS answers every name with
the console's own address. On a network that gives its devices public
addresses, as some campuses' do, no phone can join, and the card says there
is no network for phones. Everything stays in the room: the phones talk to
the console and the console asks the internet for nothing. A name given to
join a group game is kept in memory only and gone about a minute after its
phone leaves the page, or ten minutes after a phone that fell asleep or went
out of range was last heard from, and the code for the remote is kept in memory only: never
stored and never written to a log. The console
says the same in About, on a **Phones in the room** page after the radios,
with whether the page is up, how many phones have it open, and the code. The ESP32 boards and the
tablets do not offer this: it is for a room looking at one big screen.

### Games from a card

Braino's own games are built in. Most consoles can also play games somebody
else made, from a microSD card, with nothing installed and no restart:

- **Put the card in.** A card holds an `apps` folder with one folder a game:
  the game, a short listing that says what it is called and what it needs,
  and a `saves` folder the game keeps its scores in. Every console reads the
  same layout, from a card formatted FAT32, so one card works in all of
  them: [Putting a game on a card](#putting-a-game-on-a-card) says where it
  goes in each, and [the website shows it](https://iamankushpandit.github.io/Gume/cardgames.html).
- **The administrator sees it first.** A card's games appear on the
  administrator's launcher, marked with a card. Nobody else sees one until
  the administrator ticks it in that player's games list in Profiles, the
  same list that shows and hides the built-in games. Guest is never given
  one.
- **Only the administrator finds new games.** While anybody else is
  playing, Guest included, the console reads only the games on the card
  that the administrator has already given to a player. Any other game's
  folder is passed over by its name: its listing, its code and its saves
  are not opened at all. The next time the administrator plays, the console
  reads the whole card again and the new games appear on their launcher and
  in Expansions.
- **A game given is that file, not just that name.** When the administrator
  gives a game, the console keeps the SHA-256 of its `game.wasm` beside its
  name. If the file on the card changes -- a card swapped, a game copied
  over another with the same name -- the game is new again: the players it
  was given to lose it, and the administrator sees it as *Waiting* in
  Expansions and gives it again. A listing that names its file's SHA-256
  must name this file, or the game is not played at all. A game that keeps
  pictures or questions in files of its own, `data1.bin` and on, names them in
  its `game.wasm`, so the same approval covers them: with one of them changed
  or missing the game does not start.
- **A game Braino has not signed asks first.** Before such a game is a
  player's, the console tells the administrator: Braino has not signed it, give it only if you trust where it came
  from, it may not run well on this console, and it is at your own risk.
  *Not now* gives nothing; *Give it* gives it, and while any
  player has it, that file is given to another without asking. A changed file
  asks again, and so does one that was taken back from every player. Nothing is
  blocked, and a player is never asked. Expansions goes on showing the
  administrator, for each game, *Signed by Braino* or *Not signed by Braino*.
  No game is signed yet, so today every game from a card asks. A game given
  before this was added stays with its players, unasked.
- **What a signature says.** It covers every word of the game's listing, and
  through the SHA-256 in it the game's file, so neither can be changed
  afterwards. The console checks it by itself, with the public keys in
  [`src/wasm/CardKeys.h`](../../src/wasm/CardKeys.h), and asks nobody on the
  internet. A game that says Braino signed it and was changed since is not
  played: *Changed after it was signed. Copy it again.* A signature this
  version does not know is not an error: the game is *Not signed by Braino*.
  There is no key yet; two come first, one of them a spare.
- **A console remembers 32 games given from cards.** One more is refused as
  the administrator ticks it, and a notice says why, until one of them is
  taken back from the players who have it, with its card in the console. A
  game whose SHA-256 the console's storage has no room for is refused too.
- **Expansions** is the list of what the card brought: each game, what it
  needs, and whether this console plays it; for the administrator, which
  games wait to be given. A player sees only the games given to them; with
  none to show, they are asked whether the card is in and sent to the
  administrator. A game that needs something the
  console does not have (a touchscreen on a console with only buttons, say)
  is shown dimmed, and pressing it says what it needs and which consoles
  play it; or it is hidden, if the administrator hides those games.
- **Only a game in its own folder is played.** A game is its folder and its
  listing; a loose `.wasm` file with neither is ignored.
- **A game comes with its data and leaves with it.** Scores and progress are
  written into the game's own folder on the card, never into the console --
  not even a log of how it ran. Each console, and each player on it, has files
  of its own there: on another console the game starts afresh, and when the
  card comes back its scores are there again. A small ESP32 board has too
  little memory to open the card under most games, so it holds the best score
  and writes it as the game closes; switched off before that, it is lost. What
  else a game saves -- a level, a half-played board -- is not kept on such a
  board while its Wi-Fi is set up. Scores lists a card game's best
  while its card is in. An Android tablet keeps a game's saves in another
  place on the same card, because Android lets an app write on a card only
  inside its own folder:
  `Android/data/io.github.iamankushpandit.braino/apps/<game>/saves`. They
  leave with the card too, and Android deletes that folder if Braino is
  uninstalled from the tablet.
- **Take the card out** and its games leave the launcher. A card pulled
  while its game is being played ends that game and goes home, with a
  notice saying why. On an ESP32 board a game that fills the memory is the
  exception: the console cannot look at the card beside it, so the game
  plays on and what it saves after that is not kept. On the Anbernic, the
  Raspberry Pi and an Android tablet whatever a game stores is written out
  to the card before the game goes on, so a card pulled a moment later has
  it.

<p>
  <img src="../../docs/screens/expansions.png" width="280" alt="Expansions as the administrator sees it: the card's games, each with Plays here in green, Not here in red or Waiting in yellow, with Not signed by Braino under its name, and Prev and Next under the list">
  <img src="../../docs/screens/give-card-game.png" width="280" alt="Profiles asks before Tap Square is given: not signed by Braino, give it only if you trust where it came from, it may not run well on this console, at your own risk; Not now and Give it">
  <img src="../../docs/screens/about-cards.png" width="280" alt="About's page on games from a card: somebody else's program, run shut in; how many are in; on a board, that Wi-Fi is off while one is open; what it cannot reach">
</p>

| Console | Where its card games come from | When it looks |
|---|---|---|
| E32R28T-1, ESP32-2432S028, E32R32P, E32R40T, FNK0104B | The microSD slot | Every ten seconds, while the home screen is up |
| Attaky Core | The microSD slot of the module that has one | Every ten seconds, while the home screen is up |
| Anbernic RG40XX V | `apps/` on the `BRAINODATA` partition of the card it starts from, and `apps/` at the top of a FAT32 or exFAT card in the second slot | Every two seconds, while the home screen is up; the second slot's card can be put in and taken out while Braino runs |
| Raspberry Pi Zero | `apps/` at the top of a FAT32 or exFAT card in a USB card reader, or a USB stick, in its USB port; and `apps/` on the `BRAINODATA` partition of the card it starts from | Once, as it starts, and again when the administrator starts or stops playing |
| Android tablets | `apps/` at the top of a microSD card in the tablet's own slot, or a USB stick, as Android mounts it; a tablet with neither has no card games. Saves go to Braino's own folder on the same card, `Android/data/io.github.iamankushpandit.braino/apps/`, which only the tablet reads and Android deletes with Braino; not yet checked on a tablet | Every two seconds, while the home screen is up; a card can be put in and taken out while Braino runs |
| Meta Portal+ | None: it takes games from no card or stick | -- |

A game from a card is a small WebAssembly program, and the console runs it
shut in: it can draw, read the controls, play the console's sounds, keep
files in its own folder and, with Nearby on, play another console the way
the built-in games do. It cannot reach the internet, another game's files, a
player's name or the console's settings, it is given a fixed amount of
memory, and a game that stops answering, or goes
too deep for the console, is stopped. One that needs more memory than the
console has free is not started, and the console says so. The
[Privacy](06-privacy.md#privacy) section says the same in full; how a game is written is
in [docs/WASM_SPIKE.md](../../docs/WASM_SPIKE.md).

When the console wakes from its screen saver, sleep or the lock screen, the
game's screen comes back with it. A game says how it draws its screen again
(`redraw()` in `wasm/braino.h`) and carries on where it was; one that has no
way to, and leaves its screen empty for a second, is started from the
beginning.

On an ESP32 board the card is read and let go each time, never kept open,
so a card costs the console no memory while it sits in the slot. A card that
is not FAT32 is told apart from an empty slot: the console says so once, and
System Info says *Not FAT32*. Each look
also sees whether it is another card, or has other games on it, so a card
changed while Settings or a game was open is read when the home screen comes
back.

**On an ESP32 board without extra memory, Wi-Fi is off while a game from a
card is open.** (The FNK0104B and the Attaky Core have extra memory and keep it
on.) Such a board has little memory, and the memory the Wi-Fi station holds is what
lets a card game load, about 34 KB. So opening one puts Wi-Fi away, and leaving
it, by Home or any other way, brings it back and joins the saved network,
asking again if the router refuses.
Bluetooth stays on, so Nearby and a game's moves to another console carry
on. While the game is open, the clock is not synced, the time-zone lookup
waits and the daily update check waits; each one runs once the game is
closed, as after the console has slept. The clock keeps time meanwhile, and
About's page on games from a card says it on the boards it is true of. The
other consoles leave their Wi-Fi alone: a Raspberry Pi Zero W or Zero 2 W on
a network keeps it on for phones, card game or not. On every console the
update check waits until the card game is closed.

#### Putting a game on a card

A game comes as a folder named after it, holding `game.txt`, `game.wasm`
and, where the game has any, its data files, `data1.bin` and on.

**From 5.16.0, every release carries one ready to copy**:
`braino-<version>-card-games.zip`, on the release's page beside the
firmware, and the site's Install tab links it. Today it holds Tap Square (`wasm/tapsquare/`). Nothing compiled is
kept in this repository for it: CI builds the game from its C source for
every pull request and for the release, and the release is not published
unless it built (`tools/pack_card_games.py`, `.github/workflows/card-games.yml`).
Its `game.txt` names the SHA-256 of its `game.wasm`, and a console checks it
before the game runs. The zip holds an `apps` folder: unzip it at the top
of the card and step 2 below is done. The other folders under
`wasm/` are an example to start from (`wasm/hello/`, the one the website
shows) and test apps for the runtime, not games, and are compiled by the
same job but not shipped.

1. **Use a microSD card formatted FAT32.** Most cards of 32 GB or less come
   that way. A larger card usually comes as exFAT, which the Raspberry Pi
   and the RG40XX V read too; for a card meant for every console, format it
   FAT32 on the computer.
2. **On a computer, make a folder called `apps` at the top of the card** and
   copy the game's folder into it, so the card holds
   `apps/tapsquare/game.txt` and `apps/tapsquare/game.wasm`. The game makes
   its own `saves` folder the first time it keeps something.
3. **Put the card in the console.**
   - **An ESP32 board:** its microSD slot, or on the Attaky Core the slot of
     a module that has one. The game is on the
     administrator's launcher within ten seconds, at the home screen, while
     the administrator is the one playing: for anybody else a new game is
     not read until the administrator plays again.
   - **The Anbernic RG40XX V:** the second slot, on the right, marked
     TF2/EXT. The first, on the left, holds Braino itself.
   - **A Raspberry Pi Zero:** its one slot holds Braino, so the card goes in
     a USB card reader, plugged into the port marked USB (not PWR) through
     an OTG adapter; a USB hub takes the reader and a gamepad together. A
     USB stick formatted FAT32 or exFAT, with `apps` at its top, does the
     same. Plug it in before switching the Pi on: the Pi reads its games
     once, as it starts, so a card plugged in later is read at the next
     start. It reads the card again whenever the administrator starts or
     stops playing, and a console never starts with the administrator
     playing, so a new game on the card is found when the administrator
     first plays. Leave the card in while playing, because the game writes
     its saves to it.
4. **Give the game to a player**, as the administrator, in that player's
   games list in Profiles.

The card's games keep their saves on the card, and each console and each
player on it has their own there: a game played on a Pi starts afresh on a
board, and its scores are there again when the card goes back to the Pi. An
Android tablet keeps them on the card too, but in its own folder there,
`Android/data/io.github.iamankushpandit.braino/apps/<game>/saves`, because
Android lets an app write nowhere else on a card. Uninstalling Braino from
the tablet deletes that folder and the saves in it. If Android gives Braino no folder on a card, the tablet plays
the card's games and keeps nothing; a save is never written to the tablet
itself. The RG40XX V and the Pi also read `apps/` on
the `BRAINODATA` partition of the card they start from, but that partition is
ext4, which Windows and macOS do not write; a game put there stays with that
console.

### Profiles

Up to **five players plus a permanent Guest**, chosen at boot. Scores, mastery
data and per-game visibility are all scoped to the active profile automatically
— games never do anything to opt in.

**Guest deliberately persists nothing.** Every score and mastery write is
dropped while Guest is active. That is what makes it a guest rather than a sixth
player: a visitor can play without leaving results behind or disturbing anyone
else's records.

Deleting a player deletes that player's profile-scoped NVS data and shifts later
players down with their own scores, mastery and visibility intact; deleting the
active player switches the device back to Guest.

Device settings — theme, screen saver, screen position, brightness, Wi-Fi, time
zone, the BLE beacon — stay global. The theme and the saver are the console's
default: the administrator can give a player their own in **Profiles → the
player's pencil → Theme and saver**, where the saver plays in a window as it is chosen, and the
console turns to that player's colours when they are picked. The screen that
asks for a profile is always in the console's, whoever played last. Players
cannot change it themselves; the administrator and Guest always see the
console's.

### Accessibility

Cinnamon originally repainted the **whole screen** on every step, producing a
full-screen flash roughly once a second — uncomfortable generally and a genuine
risk for photosensitive players. It now repaints only the pads that changed, so
there is **no full-area luminance change at all**, and mirrors each colour on
the case LED so the cue doesn't depend on the screen flashing. Each pad also
has its own fixed note, so the sequence can be followed by ear alone — which
is the point of the game and, for a player who cannot easily tell the four
colours apart, the difference between playable and not.

<p align="center">
  <img src="../../docs/screens/cinnamon.png" width="360" alt="Cinnamon Says">
</p>

---

### Sound

The console has a small fixed vocabulary of sounds rather than a beep for yes
and a buzz for no. A point scored, a tile sliding, a level cleared, a personal
best beaten, a mole about to vanish and a game lost each sound different, and
they sound the same in every game that uses them, so a player learns them
once.

**Every supported board plays all of it**, through whatever speaker is plugged
into the board's speaker connector — with nothing plugged in, the console
simply plays silently. One synthesiser feeds three different outputs:

- The [Freenove FNK0104B](01-install.md#freenove-fnk0104b-esp32-s3) plays through an
  **ES8311 audio codec**.
- The E32R28T-1, both dual-USB ESP32-2432S028 boards, the E32R32P and the
  E32R40T have no codec. The **ESP32's built-in DAC** on GPIO26 drives an onboard amplifier
  directly, which gives 8-bit output — coarser than the codec, and the same
  cues, pad notes, piano notes and spoken phrase.
- The [Attaky Core](../../docs/boards/Attaky-Core.md) has no codec either: its
  Media I/O module carries an **NS4168 I2S amplifier**, which is sent plain
  I2S and does its own conversion. Not yet heard on a device.

**None of it is a recording.** There is no WAV, no MP3 and no sample bank
anywhere in this firmware, and there is not going to be one: a single second of
audio would cost more flash than several games. Every sound is generated as it
plays, from a few oscillators, a noise source and three formant filters. A cue
is a short script for those, and costs about forty bytes.

Most cues are pure tones that are struck and left to ring, gliding from one
pitch to another -- rising for a good thing, falling for a wrong one -- and a
run of notes rings on under itself into the chord it spells. The piano holds a
note for as long as a key is held.

The formant filters are there because the console says **"Let's play Braino!"**
when it starts up, in a deliberately robotic voice. That phrase is not a clip
either. It is written down as the phonemes it is made of, and each phoneme is
the first three resonances of a mouth shaped to say it; drive those with a
steady buzz and you get a vowel, drive them with noise and you get a
consonant. It is the same technique that made 1980s home computers talk, which
is exactly why it sounds like one.

All of it can be turned off. **Settings → Sound** holds a mute switch and a
volume slider capped for a device held near a young player's ears — at 85% on
the Freenove, 75% on the built-in-DAC boards and a provisional 50% on the
Attaky Core — plus two buttons to hear the
level while you set it, because setting a volume you cannot hear while you set
it is guesswork.

**On a Raspberry Pi, the RG40XX V, a PC and an Android tablet there are eight
sets of sounds**, chosen on the same tab: **Smooth**, the console's own;
**Wooden**, a warm marimba; **Arcade**, a small handheld game of long ago;
**Bells**, a music box; **Bubbles**, drops falling into water; **Strings**, a
small harp; **Space**, slow glides far away at night; and **Drums**, little
hand drums. `<` and `>` step through them and play a few notes of each, and a
press on the name plays a longer sample. A sound means the same in every set,
and is about as long and as loud.

After them comes **As the theme**, which plays the set that fits the theme that
is on: Bubbles with Ocean, Wooden with Forest, Space with Midnight. A player
with a theme of their own hears that theme's. A console starts with Smooth, and
an update changes nothing. The ESP32 boards have Smooth alone, because their
memory for programs is nearly full.

Sound is in addition to the case LED, not instead of it: on a board with an
RGB LED, right still flashes green and wrong still flashes red, muted or not.

A speaker remains optional hardware as far as the firmware is concerned. A
board with no audio path at all would still build and run: every call to play
a sound becomes a silent no-op, and the Sound tab says the board cannot make
sound rather than showing a muted switch for a speaker that was never there.
No supported board is in that state today.

---

[&larr; The games](02-games.md) &middot; [Contents](../../README.md#the-guide) &middot; [The screens &rarr;](04-screens.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
