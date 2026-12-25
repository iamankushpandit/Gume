# Changelog

## 5.16.0-SNAPSHOT — Unreleased

In development on `dev`. Nothing here has shipped; the version carries the
`-SNAPSHOT` suffix so a board on a desk cannot be mistaken for a release, and
`release.yml` refuses to publish a tag whose version carries it.

**A sixth board: the dual-USB 2.8-inch CYD with ST7789 glass, the CYD2USB.**
The same board as the inverted-panel ESP32-2432S028, sold under the same
listings, with a different display controller inside -- and under the
inverted-panel image it draws correctly but washed out
([issue 200](https://github.com/iamankushpandit/Gume/issues/200)). The new
`app_esp32_2432s028_st7789` image tells the panel the ST7789 sequence in
BGR order, from the `CYD2USB` setup the reporter runs it with, plus the
runtime inversion the inverted-panel board already uses -- measured from the
reporter's photographs over three builds, because a written "the colours are
swapped" cannot tell inversion from colour order. Every pin is the inverted
board's; the two profiles differ in the driver line alone. The maintainer
does not own this glass, so each build was sent to the reporter to confirm;
`docs/boards/ESP32-2432S028-st7789.md` says what has been checked. The installer offers it beside the inverted image, and both
pages say how to tell the two apart: flash the ST7789 image first, and every
colour wrong means the ILI9341 glass.

**Every pull request attaches its product builds to the run.** A board port
comes from somebody holding a board nobody here has, and until now the only
way to hand them a build to test was to compile it on a laptop and zip it
into a comment. Each `build` job in CI now packs its image the way a release
is packed -- `pack_release.py --only <env>`: the four parts, one merged image
for offset 0x0, and FLASHING.txt -- and attaches it to the run for 30 days, so
a tester downloads what the release will ship. Diagnostic probes are built
and not attached; nobody flashes one from a download.

**The site has an Experimental page.** `experimental.html` offers builds that
are not releases, for the person holding the board they are for. The
maintainer lists a pull request's CI run in `site/experimental.json`; the
Pages workflow downloads that run's attached image, `gen_site.py` publishes
it under `experimental/<id>/` with a manifest, and the card carries the same
flash button as the installer, with the issue that asked for it, the branch
and run it came from, and what to look at. The bytes are the ones CI built,
never a rebuild. A console never offers to update to one, and the page says
how to go back to a release. The first entry is the CYD2USB build above.

**The board-port issue form requires photos.** Front, back with the chip
markings readable, the display's flex label, and the screen under any Braino!
image already on it. The same name is sold with different glass inside, and
the pictures are what a port is written from.

**Keys reach every button and card on a stretched game, and every way to play
Word Search.** With a remote, a d-pad or a phone's keys, the way played last
could not be chosen again: its frame was drawn between the card and its
shadow, by which the selector knows a button. And on the 4-inch board upright
and on a tablet, a button's shadow is stretched with the game and on some
rows lay further away than the selector looked, so a button there could be
passed over. `test/host/mode_cards_test.cpp` holds both.

**The A to Z letters can be switched off (issue 207).** On a small touch
panel such as the Attaky Core's the letters down the home screen's right side
are too small for a finger and take width from the tiles. Settings' Device
tab has a Letters switch, beside the language; off, the rail goes, the tiles
take its width, and the search becomes a magnifier at the start of the
header's controls, before the padlock, the same size, reached by a finger, a
remote and the d-pad alike. On is the default, as before. It is the console's
setting like the theme, and the cable's console sets it as `set letters
on|off`. The tour leaves out its page about the letters while they are off.


**An answer is never cut short in its button (issue 194).** On the 2.8-inch
board Human Body's "Part with a job" read "Part with a j": the game chose the
size by one measure and the button cut the label by a narrower one. One rule
now says which size a label takes so that it is whole -- the size asked for,
then two lines of it where the button is tall enough, then the smaller
letters on one line or two, broken at a space or after a hyphen -- and
`Ui::drawButton()` follows it for every button in every language
(`src/ui/ButtonText.h`). Human Body, Animals, Botany, Space and Roman no
longer measure their answers themselves, and Flags and US States no longer
cut them before the button sees them: "Central African Republic" was
"Central African Repu.". Three translations of Human Body's answers say it
in fewer words, which no size could hold (French "Stops sneezes" and "Helps
food move", Russian "Many small bones"). `test/host/answers_whole_test.cpp`
lays every answer each quiz can deal, and its translations, into that
game's own button with the boards' glyph widths.

**The home screen's header is straight columns (issue 207).** The signs stand in
columns from the right edge, one gap between every two, in two rows that
differ by one sign at most: every sign is exactly over or under another, and
whatever a console lacks leaves no hole. Which sign goes where is one list in
order of rank -- Bluetooth, the card, Wi-Fi, the gear, the search, the phone,
the rotation lock, the padlock, the speaker -- with the time over the battery
second from the right. With no battery the time and the check end the upper
row and the signs split where the two rows come out the same width, the
narrower spread to the same two ends. A thin
line stands between the signs and the name again. The console's ID is four
small letters in an outline, beside the name on a screen 480 wide or more and
above it on a smaller one, and Bluetooth is a sign of its own. Where the name
needs room the gap gives way for every column alike, from 9 down to 6, and a
press goes to the sign whose half of the space it is in. Wi-Fi is drawn as
wide as the other signs, the card a little wider, and the search has a
magnifier, for when the letters down the side are off. It is one rule,
`src/ui/HeaderLayout.h`, read by the drawing, the presses, the d-pad's
stops, the tour and the notice; `test/host/header_layout_test.cpp` holds it
over every set of signs, both ways up, from 240 to 640 wide.

**On Choose your profile, Braino! comes first and the players after it (issue 187).**
On a tablet the bubbles were 96 pixels across beside a mark 26 tall, so the
eye met the players before the name of the console. The picker now stands on
one line down the middle: the mark at the top with air above it, *Choose your
profile* under it, and the players as one group, centred, with a row that is
not full centred too. Lying down, up to four stand in one row, five are three
and two, six three and three; upright, two rows of up to three. The mark is
wider than two bubbles: on the 4-inch board it is a new, larger wordmark of
32 rows, and on a tablet it is drawn from the artwork, an eighth of the short
side. Upright, the group stands a little high in the room under the heading,
so the heading and the players belong together. The padlock and the speaker
are small in the top corner (beside the mark on the 2.8-inch board), the
battery is at the bottom left, Done at the bottom right, and the copyright
centred at the foot. In the administrator's look each pencil has half as much
air again between it and the next bubble as between it and its own, more
where the row has room, so whose pencil it is is never a question, and a
press anywhere on a pencil is that pencil's, never the next player's. The
note about Guest is one group too -- Guest's bubble, *Playing as Guest*, the
sentence and OK, evenly spaced under the mark.


**Only the administrator changes a player, and only with the PIN (issue 188).**
Any player could press any pencil on *Choose your profile*, rename anybody
and add players; and while the administrator was still the player in use,
whoever picked the console up could change everybody's games and theme, or
remove them, without the PIN. Now the pencils and Add Player are there in the
administrator's session alone, and the first of them on each visit asks for
the PIN, which lasts until the picker is left, a player is chosen or the
console goes idle. Every change checks it again by itself, whether it came
from a finger, the keys, a keyboard or a phone. A player or Guest sees the
bubbles and nothing to edit. Three doors in Settings had the same fault and
are closed too: *Set up again* asks for the PIN as it opens, 0000 as well,
*Change admin PIN* asks for the present PIN before the new one, and *Reset
device* asks for it after *Tap to ERASE*, before anything is erased.

**Word Search opens on pictures of its three ways to play (issue 190).** Each
way is a card: Word list shows a small grid with a word marked and crossed
off, No list a magnifying glass over the grid with empty lines beside it,
and 2 players two people, with a word each in the grid. With the picture are
its name, a short line and the player's level in it, and the way played last
has a frame. The game's name stands over them in letter boxes. For two
players, "Extra letters give the word away" is said over the grid when a
game starts, once a visit, instead of at the foot of the first screen.


**Word Search's pictures are never cut short on a slow console.** The 2.4
seconds a found word's pictures stay up are counted from the last stroke
drawn, not from when it was due. The walk's Word Search plays photograph the
glass while they press, so that a slow machine cannot make them miss the
pictures or press after they have gone.


**Word Search with no list says how many words are hidden (issue 189).** It
showed only how many had been found, so a player had to guess how many there
were to find. From the start the panel now has an empty line for each hidden
word and "0 of 3 words" over them, and a word found is written on the next line.
The lines are all alike, so they say nothing about the words. A real word
nobody hid still counts, and fills no line: it is a "+1" beside the count,
and is named below where there is room.

**About says every game's sentence whole (issue 199).** On a 320x240
panel the column beside a game's name holds about thirty letters, and some
twenty sentences were cut short with a mark ("Timed runs, or Practice with
n."), more in a translation. A sentence that does not fit on one line now
takes two, in the same row and the same size, broken between words; three
Hindi sentences, whose lines are too tall for two in a row, are said in
fewer words. `about_fit_test.py` fails on a sentence cut, in every language
at both sizes.

**Every game has a version of its own (issue 191).** Its opening card says
it beside the hint -- "Version 2 · Tap to start" -- and About's list of
games after its name. It goes up when the game is played or looks so that
a player would call it another version, never for a fix, and
`docs/GAME-VERSIONS.md` says what each version changed. Word Search is 2,
for playing with no list and for two and its pictures scratched free; Chess
is 3, for two consoles and the computer; Trace, Fingers and Odd One Out are
2; every other game is 1. A game from a card may say `version = 2` in its
`game.txt`. It is not Braino's version, and nothing sends it.


**Word Search scratches a picture free in each box of a found word (issue 183).**
LEG is three legs, one where each letter was: the word turns green, then box
after box along it the letter is rubbed away in a few strokes, as on a
scratch card, and its picture comes out. They stay a moment and the letters
come back, for the words that cross them. It is the same with a list, with
no list and for two, and it replaces the card that covered the grid. The
boxes are as small as 18 pixels, so a picture is worked out pixel by pixel
rather than drawn small, and 22 of the 159 leave out what only crowds them
there -- GOLD its sparkle, KITE its bows -- and keep it on a television. A
press brings the letters back at once, and one on another letter goes
straight on with the next word.

**Elements draws a line round each family, and marks the gases and the liquids (issue 192).**
On Explore each family of elements now stands as a block with one line round
it, as on a printed chart. A gas has a folded corner and each of the two
liquids waves along its foot, so the two are told apart without colour; the
solids are plain, and a line under the chart says which is which. Before, a
player had to pick Gases in the key to find them. All of it stays when a
group is lit. The Quiz has none: it would answer it. The ring of a square
picked also left a thin line round the square when it moved on; it no longer
does, and `walk_test.py` compares the square before and after.

**With a remote, the ring stays on the board while the computer plays (issue 180).**
A board game said its board took no press while the computer thought or
sowed, and that took its squares off the d-pad's list, so the ring fell to
the nearest button -- in Mancala "1 player", where the next OK made it a
game for two and started it again. A board now says it is waiting: its
squares stay where the ring can be, and an OK on one does nothing until it
is the player's turn. Mancala, Chess, Go, Backgammon, Ludo, Mirabble and
Vepoly (while a token hops) do it; Sea Battle, Mosaic and Tic-Tac-Toe never
lost the ring. `walk_test.py` plays Mancala by keys and presses OK while the
computer sows.


**With a remote, OK on a game's opening card starts the game (issue 179).**
The card a game opens with had nothing on it for the d-pad to stop on, so
the ring was on the header's first control: an OK pressed while the card
was up opened Settings for the administrator, or went Home or locked the
console for a player. The game's icon on its tile is now the card's one
stop, and the ring comes up on it, so OK starts the game at once, as a
touch on the card does; the header's controls are still a press of Up
away. `walk_test.py` opens every game by keys and presses OK on its card.
On Linux and Android the ring is taken off with the card when the game
begins, as on a board: it had stayed and gone to the control nearest the
icon, which in Number Line, whose frog hops before any answer is drawn,
was the header's phone.


**With a remote, a game comes up on what plays it, not on its level (issue 176).**
In Flags, State Flags, State Maps and US States the first control was the
Level button, so the ring came up on it, and an OK too many -- the one that
opened the game, pressed twice -- moved the player to another level, which
is kept. Those four and Calendar now bring the ring up on the first answer,
and leave it where the player put it for the next question. Three more
games had a first control that throws something away: Tic-Tac-Toe's Reset
cleared a game coming back from Carry on?, Mancala's New started the game
over with no question, and a letter set's tab in Trace and Cursive started
the set again from its first letter. Tic-Tac-Toe now starts on its first
square, Mancala on this console's first pit, and the tracers on the dot
being traced, which the ring follows. `walk_test.py` opens each by keys
and checks where the ring is once each is up, and that an OK too
many in the quizzes leaves the level as it was.

**Four board games keep their Hindi lines apart (issue 175).** Hindi's
letters carry marks above and below, so its lines are taller than the
boxes these games had made for two lines of Latin letters. Sea Battle,
lying down: the status's second line sat on the first; the status is now
as tall as its two lines, and the small sea of your own fleet is a cell
smaller to make the room. Backgammon: the message under the pips kept only
its first line; it has room for two now, both ways up. Mosaic: the
status's second line sat on the foot of its box; a sentence that needs two
lines of Text there is set in two of Caption, as a long one already was,
and beside End game it has one line. Vepoly: a player's name and "in
Jail" ran into each other; in Hindi they share one line. A language whose
letters have no marks above or below draws exactly as before.


**A search that finds one game opens it by the remote's keys (issue 174).**
The search's matches are cards, and the selectors on the PC build, the
Raspberry Pi, the RG40XX V, Android and the Attaky Core take one to three
cards beside buttons for something to look at, not a control. So a search
that found one, two or three games, which is what a typed name usually
finds, showed them and could not open any of them with the d-pad. Now
every match is a stop whatever their number, dimmed ones too (they open
the Compatibility screen), and the keypad's top row is one press from
them. The selector stays on the keypad as letters are typed.
`walk_test.py` searches for one game, opens it by keys, and searches for a
name nothing has.

**With a remote, the selector is already on what goes on (issue 157).**
A screen came up with no selector, the first arrow only brought it up, and
it came up on the first control, not on the one that goes on: the PIN pad,
Wi-Fi's step, Finish, the player picker and the launcher each cost presses
to reach what a person was always going to press. Now a screen names the
control that goes on (`Ui::setNextStop()` in `src/ui/Stops.h`) and, when
the last press was a key, the selector is on it as the screen comes up: the
setup's Next on each step, or what lights it where it is dimmed, or Skip
while nothing can (no console heard to name); the PIN pad's first key, then
OK once four are in, and after a DEL it stays on DEL; the bubble of the
player who is up in the picker, and OK on Guest's card; on the launcher,
the game just left, on the page Home shows and no other, so OK on Next
turns page after page. A screen that names nothing starts on its first
control under its tabs, so Settings opens on its first setting. A question
never starts on what cannot be undone. After a finger nothing appears by
itself, and the first key brings the selector up on that same control. OK
held down does not run on into the next screen: the ring is placed once it
is let go. On the PC build, Linux and Android, and on the Attaky Core with
its keys. Counted on the PC build with a remote's keys at 426x240, what the
Raspberry Pi shows: the whole setup with its defaults went from 36 presses
to 27, changing player from 7 to 5, and playing the same game again from 4
to 2. `walk_consoles_test.py` holds the setup to its count, with five
presses to spare.

**Chess's status stays inside its box in Hindi (issue 169).** Held
upright, the second line of the status beside End game ("... की चाल") ran
off the bottom of the screen, and lying down it sat on the button. In a
language whose letters carry marks above and below, the box is now as tall
as its two lines; the rows of captured pieces give up the room and the
board stays as it was. Every other language keeps the box it had.


**Carry on? stands the way its game does (issue 168).** On a console held
upright, the question asked on the way back into a game played upright --
Flags, Math and the other games that turn with the console -- lay on its side,
and so did an invitation's Play ...? in front of one. The splash before it already
turned with its game; the question now does too. An invitation to a game
other than the one kept is still asked lying down, because finding out which
way that game is played would end the kept one. `kept_games_test.cpp` and a
step of `walk_test.py` held upright hold it.


**The signs in every header are one family (issues 149, 150, 152 and 153).**
The padlock, speaker, phone, rotation lock, gear, Home, card, sync check,
Bluetooth, Wi-Fi and battery were 13, 15, 18 and 20 rows tall, in green,
amber, red, grey and two inks. They are all 15 rows now, in lines two pixels
wide, in the theme's own ink, as in a phone's status bar. What a sign says, it
says by its shape: Wi-Fi lights an arc for each step of signal, the clock has
a tick once it is set and an exclamation mark until then, the card is full or
an empty outline, and whatever is off has one slash through it. The one colour
left is the battery's red, at 15% or below, and an exclamation mark beside the
number says it as well, for themes whose red is faint and players who see
colour differently. Wi-Fi's fan is even on both sides,
Bluetooth's two triangles are one size, and the rotation lock is as large and
as heavy as its neighbours, locked or not. What a finger presses has not
moved. `test/host/header_signs_test.cpp` measures the drawn pixels of every
sign in every state, and the mock-ups are drawn from those pixels.

**A game's name always stands a step above its subtitle (issue 193).** The
launcher chose the two sizes apart, so where there was room for larger
subtitles but not larger names both came out one size: on the Galaxy Tab A
lying down, and upright on the Tab A and the Portal+ in four languages. They
are chosen as a pair now, a 26px name over a 16px subtitle or a 16px name
over an 8px one, the largest pair that fits, whichever way up and in every
language. `test/host/tile_text_test.cpp` holds every panel to it.

**The home screen's header is balanced (issue 186).** Six signs shared one
row with only the clock and the gear on the other, and this console's tag was
squeezed under the player's name. Now the top row tells -- the tag, the card,
Wi-Fi, the battery and the clock with its check -- and the row under it is
pressed: the padlock, the speaker, the phone, the rotation lock and the gear.
Both end at the same edge with even gaps, whichever of them a console has, and
the same way whichever way up it is held. The player's name stands by itself
with room round it, lying down always the same step after the Braino! mark;
on the smallest screens it is the first thing in the row that is pressed. The tag is small letters beside its sign instead of a badge.
On a small screen lying down the card's sign stands beside the padlock, where
there is room for it. A press between two controls goes to the nearer one, so
the edge of the gear no longer mutes. `launcher_header_test.cpp` holds the
rows, the gaps, the room round the name and the presses at every width.

**The pencil beside a player looks like a pencil (issue 184).** It was a
slanted wedge in a round badge, which read as a blade. It has a point, a body
and a rubber now, and stands bare beside the player, as tall as the
administrator's shield. More of the screen round it takes a press than
before, and a remote's selector stops on it as it did. In a narrow column a
player's bubble is a little smaller, to keep the two apart.

**The player's name on the home screen is a button (issue 160).** Pressing
the name beside the Braino! mark opened the list of players before, and
nothing showed it: the name was plain text. It stands in a button now, in the
theme's own colours, with the name in its middle and nothing else in it
(issue 182 took away the small arrow it had first). The name is never cut:
the longest one, nine letters, is whole on every screen, for the
administrator too, whose header also has the gear. Where room is short the
space either side of the name goes first, then the larger writing.
`test/host/launcher_header_test.cpp` lays the header out at every width from
240 to 640, both ways up, for names of one to nine letters.

**Android 7 shows a translated line's words, and Roman's hint clears its box
(issue 158).** On a Galaxy Tab A in Hindi, Flags' "Level 1" was an empty
pill and Math's header said "Best --" and nothing else. A translated format
holds the screens' own bytes, which are not UTF-8, and Android 7's C library
gives up on such a format and writes nothing. The Android build now reads a
format that is not ASCII a byte at a time (`host/android/src/HostFormatAndroid.cpp`)
and leaves every number to the library as before; the Linux consoles and
the boards never lost the words. `test/host/byte_format_test.cpp` holds it to
glibc over every translated format in every language. Roman Numerals'
hint, in landscape, stood half under the question's box in Hindi; it now
ends above it, and English is where it was.

**Hindi stays inside the launcher's tiles on a 240px screen (issue 158).**
On the 2.8-inch board, switched to Hindi, the launcher's writing ran out of
its tiles. The launcher takes its smallest writing whether it fits or not,
and nothing asked the height: Hindi's lines are taller than any other
language's, and its title and two lines of subtitle need 55 rows of a
landscape tile 42 high. Now, where the three lines are taller than the
tile, every tile takes one line of subtitle, cut with its mark when it is
too long, and the title alone where even that would not fit; the space
between the title and the subtitle counts the room Hindi's lines already
carry under and over their letters. Upright, the title no longer runs one
row into the subtitle, and the icon stays off the frame. English, Spanish,
French and Russian are laid out exactly as they were.
`test/host/tile_text_test.cpp` holds every language's line heights, the
boards' and the PC build's, to the tiles of 320x240, 341x256, 426x240,
480x320, 512x384 and 640x360, landscape and upright. A page turned in Hindi
left a strip of the old tiles' colour in the gaps between them; it no longer
does.

**Human Body's figure is whole on the 4-inch board (issue 172).** The figure
is drawn a row at a time, and at 480x320 a row of the picture is one or two
rows of the panel, so every third one stayed ground and the body came out
striped. A filled picture's rows now go from edge to edge and meet. Coin
Flip's coin had the same gaps, down instead of across, and is whole too, and
so are the hollows' shade in Mancala and the box lines in Microku. At 320x240
nothing moves. `test/host/filled_picture_test.cpp` holds it on every panel
shape.

**Counting's and Percent's headings are whole at 480x320 (issue 173).** With
the text drawn at the size of a stretched canvas, "How many objects?" lost
the tails of its y and j to the line under it, and Percent's circle covered
the foot of its question. The line under Counting's heading starts three rows
lower, and Percent's circle stands nine rows lower in landscape, clear of the
whole line. A pie's wedges and spokes end on its rim there too, in Percent and
in Fractions: they ran past it at the sides.

**Every quiz shows how far the next level is (issue 161).** Six dots stand
beside the level: a right answer fills one, a miss empties two, and the
sixth is the next level. Where a line is free the screen says it in words
too, "3 more to Level 2", in all five languages; words that do not fit
whole are left out rather than cut, and at the highest level the dots' place
says "Top level", or keeps a full row where that does not fit. In games
where a step is more than one answer -- a board cleared in Memory, a round
in Sorting and Shapes, a row repeated in Cinnamon, a sum in Pencil Math, a
puzzle in Crossword -- the dots stand alone. Trace and Cursive go up by
letters finished and have none. Some screens gave something up for the room:
the streak is gone from Counting upright, from Money upright and wherever
its level's name is long, and from Percent on a narrow screen; Sorting
upright no longer shows its best streak, and Shapes shows its best only
where it fits. All of them are still kept, and Scores still lists the best.
`src/games/LevelGoal.h` draws it for all 33 games that keep a level,
`test/host/level_goal_test.cpp` tests what it says and draws, and
`check_game_libs.py` fails on a game that forgets it.

**On an Android tablet a quiz's words are one family of sizes (card 131).**
A game's 320x240 canvas is stretched by a fraction on a tablet -- 1.6 times
on the Galaxy Tab A -- and since 21 December its text grew with it, all
three sizes alike. That put them 1 : 2 : 3.25 apart: small help lines, a
middling question and very large answers on one screen. Now the platform
says how much of that growth each size takes (`src/ui/TypeZoom.h`, one
answer per platform): on Android Caption takes all of it, Text 0.9 and
Display 0.7, so the help, the question and the answers are 26, 46 and 58 of
the Tab A's pixels high instead of 26, 51 and 83. No size grows more than the
canvas: a game fits its words in the canvas's units, and Caption at 1.1 of
the growth, as first chosen, drew a fitted line a tenth wider than its room
-- Chess's lobby in French by about 11 canvas pixels at each edge. Text is never drawn under
its whole size, and no box moved. Grown words are also placed as the cell
they are drawn in, and a middle datum by the middle of their capitals, so
they are centred in their buttons: Botany's and Space's words sat 10 of the
Tab A's pixels low in a 110-pixel answer, Math's numbers 8, and now sit
within 3 either way. Every other
platform answers all of it and places text as before,
so the boards, the PC build, the Raspberry Pi and the RG40XX V draw exactly
what they drew. The owner chose the sizes from a sheet of Roman Numerals,
Botany, Space, Math and Flags drawn on the PC build at 512x384; tested by
`test/host/type_zoom_test.cpp`; `BRAINO_TYPE_ZOOM=tablet` shows it on the
PC build. Not yet seen on a tablet.

**The brightness and the volume are set with a minus and a plus, and stored
once (issue 185).** On the Galaxy Tab A the screen's brightness changed in
steps half a second to almost two apart. Two things made it: Settings'
sliders moved only where a finger came down, never where it was dragged, and
every level a slider was given was stored at once -- on Linux and Android
that is the whole settings file written again and synced, on the loop's
thread. Now, in Settings and in the first-time setup alike, each level is a
minus at the left end of its bar and a plus at the right: one press is one
step of 10, ending exactly at the lowest and the highest level, and a button
held down goes on a step at a time at a calm pace. The minus and the plus
are drawn as strokes the size of the header's signs, not as letters, which
read as a speck on the 2.8-inch panel. The bar between them shows the level
and takes no touch. Each step is seen or heard at once, and
the level is stored once: a second after the presses stop, when a finger
that held a button lifts, and if the screen is left, the console goes idle
or locks, or the program ends. With a remote, OK on a button is a step, and
Left and Right move the selector between the buttons as anywhere else
instead of sliding the bar; a key held on one, as on the Attaky Core, is
stored once when it is let go, as a finger is. The keys and the serial console store at once
as before, and Reset device stores nothing a press still owed.
`test/host/level_slide_test.cpp` counts the stores. Not yet seen on a
tablet. On Linux and Android a save of the settings that takes longer than
50 ms now says so in the log, `[nvs] slow save: N ms, M bytes`, with nothing
of what was saved, so what the other saves cost can be read off a tablet.

**Time's hour hand is one solid hand on a tablet.** It was two lines a
pixel apart, which on a 320x240 canvas are one hand two pixels wide; on a
canvas stretched by a fraction -- the Galaxy Tab A, the Portal+, the 4-inch
board -- a line stays one pixel of the panel thick while the pixel between
the two grows, so the hand was two thin lines with a gap down the middle.
Both hands are now offered as round-ended strokes, which a stretched
canvas draws in the panel's own pixels, the minute hand as thin beside the
hour hand as on a board. At 1:1 nothing takes them and the lines are drawn
as before: on the PC build at 320x240, sixteen deals of the clock are the
same pixel for pixel. Not yet seen on a tablet.

**On Android, Settings says when its brightness or volume is Braino's alone
(issue 155).** Braino's brightness slider is the tablet's brightness only
where Android lets it write system settings, and its volume the tablet's
media volume only where that is not fixed. Without those the slider still
dims Braino's own window, or scales its own sound, and looked as if it half
worked. Now the caption above it says so in words, and what would change it:
"Brightness: Braino's screen only. Allow Modify system settings", or
"Volume: Braino's sound only. This device's volume is fixed". Once the permission is given the

**Trace's and Cursive's stroke and arrows are solid on a tablet (card
178).** The line a player's finger leaves and the shafts of the arrows
were two or three lines a pixel apart, and on a stretched canvas -- the
Galaxy Tab A, the Portal+, the 4-inch board -- they came apart with a gap
down the middle, as Time's hour hand did. They are drawn now with
`Renderer::drawWideLine()`, which at 1:1 is those lines and on a stretched
canvas is the band they lie in, filled in the panel's own pixels: solid,
the same every time it is drawn, meeting the piece before it at every dot,
inside the box an arrow is erased by, and drawn in fewer runs than the
lines took. `test/host/wide_line_test.cpp` holds all of that on eight
panels; on the PC build at 320x240 Trace is the same pixel for pixel, half
traced. Not yet seen on a tablet.

**On Android, Settings says when its brightness is Braino's alone (issue
155).** Braino's brightness slider is the tablet's brightness only where
Android lets it write system settings. Without that the slider still dims
Braino's own window, and looked as if it half worked. Now the caption above
it says so in words, and what would change it: "Brightness: Braino's screen
only. Allow Modify system settings". Once the permission is given the

caption is "Brightness" again, within two seconds. A new per-platform
interface, `src/hal/LevelReach.h`, answers; the boards, the PC build, the
Raspberry Pis and the RG40XX V answer that both sliders reach the device, so
their Settings are unchanged, and the sentences are in the Linux and Android
translation tables alone. The mapping between the slider and the tablet's
volume steps is now `host/src/SystemLevels.h`, tested both ways by
`test/host/system_levels_test.cpp`. Not yet seen on a tablet.

**An Android tablet can be kept on Braino (issue 156).** Three levels, each
further than the one before, and each one undone from Braino or a cable:
the home app, which Braino asks Android to offer once at its first start
(the role question from Android 10, the page of home apps before it);
screen pinning, asked of the administrator in the first-time setup after
Nearby and in Settings' Admin tab, and then by Android itself at every
start; and a full kiosk, with Braino made the device owner of a reset
tablet over `adb`, which locks the screen with no question and is given
back from Settings. `docs/ANDROID-KIOSK.md` is the guide. The platform
interface is `src/hal/ScreenPin.h`: the ESP32 boards and the Linux consoles
answer that there is nothing to pin, so neither the step nor the button
appears there; the console's `kiosk` setting is refused the same way. The
manifest gains a device-admin receiver and no permission. Written without
a build and not yet tried on a tablet. On a tablet that has Braino already
and whose home app is another, the first start after this update asks once
to choose the home app, and never again.

**A television is always drawn landscape, whatever was stored (issue 62).**
Issue 49 took the orientation control away from a console whose screen
cannot turn -- the Raspberry Pi, `display = hdmi` -- but a Pi that had
stored Portrait or a 180 through the old control kept it, and had no way
back but a factory reset. Now `Board::layoutMode()` and `screenFlipped()`
answer unflipped landscape wherever `ScreenTurns::possible()` is false, as
they answer the pose while Auto decides, and `effectiveRotation()` sets the
profile's landscape rotation there. Nothing stored is rewritten, so a
profile that one day says the screen can turn finds the choice where it was
left. The rule is `src/hal/ScreenOrientation.h`, pure, tested by
`test/host/screen_orientation_test.cpp`. Shown on the PC build with the
Raspberry Pi Zero 2 W's profile at 1280x720, on a data folder whose
`nvs.txt` held Portrait and a flip: the player picker and the launcher drew
landscape and the right way up, `get layout` and `get flip` answered
horizontal and off, and `nvs.txt` still held both afterwards; started
without a profile, the same folder drew the screen turned, as before.

**The site's header fits every width from 320px to 1920px (issue 59).** At
1024px its nine links pushed Star on GitHub 98px past the edge, so the page
scrolled sideways; at 768px it was 462px over, and at 1280px the links ran
under the Braino! mark. The header's rules had been copied into seven
pages with three different breakpoints. They are one file now,
`site/nav.css`: in one row when everything fits, the mark and Star above a
centred row of links when it does not, and the scrolling strip of links on
a phone. `gen_site.py` and `check_docs.py` refuse a page that styles the
header itself, anything in it fixed wider than a phone, and a mark or Star
allowed to shrink. The Featured and Experimental cards and the game
maker's longest inline paths no longer overflow a 320px or 375px phone.

**Every page of the site has the same header links, and the visit counter
(issue 65).** The links had been typed into each page and had drifted: the
Android page had no Learning design, sent Privacy to the home page and
marked Experimental as the page it was on, and Experimental was missing
from four pages. `gen_site.py` now writes the header from one list, marking
the page it is on, and refuses a template that writes its own. The Android,
privacy and learning-design pages lacked the GoatCounter tag every other
page had; they carry it now, the Android page says so beside its link to
the privacy policy, and `gen_site.py` refuses a page without it. The header
was also a few pixels taller on half the pages, which set a different line
height; `site/nav.css` sets its own.

**A right answer's words can be read on a control, in every theme (issue
55).** "Tap for next maze" under *Maze solved!*, "Tap next" under *Microku
solved*, Odd One Out's chart heading and Expansions' "Plays here" are
words in the success colour on a control's panel, and
`tools/check_contrast.py` never measured that pairing: Pocket's green was
3.0:1 there and the light themes' as low as 2.5:1 (Paper), where text needs
4.5. The check now holds it, and the colours moved to pass. The nine light
themes share one deep green, now darker in the same hue (4.65:1 at worst,
on Paper). Pocket has no hue to spend, so right is a deep green just
lighter than its text, 4.58:1 on the panel, and wrong a near-black green
below the text: the two are still told apart by lightness, 1.66:1 where
they were 1.70. A deeper green would have made the black words on a right
answer's button unreadable, so every button filled with the success colour
now takes its words from the fill (`Ui::inkFor()`, as the project's rule
already said): white on the light themes' green, the light green of
Pocket's bar on its own, and black on the dark themes as before. That
covers the answer buttons of Flags, State Flags, State Maps, US States,
Fingers, Number Line, Calendar, Elements' quiz and GRE Words, and the
invitations, Done, Place, Ready and New game buttons of the games across
consoles. Classic and Silver had black on a dark green at about 1.9:1 on
those buttons before any of this.

**`BRAINO_SEED` fixes the group games' questions too (issue 55).** The
seed set the firmware's random numbers, but the group games drew theirs
from a generator the operating system seeded, so with the seed set Pin
drop, Draw and guess, Bluff quiz and the rest still asked different
questions on every run, and `tools/gen_tv_screens.py` could not take the
same picture twice. Every generator whose draws decide what a run shows
now starts from `host/src/HostSeed.h`, each on a stream of its own, and
the firmware's stream is the seed exactly as before. Two runs with the
seed at 7 asked the same questions in all eight group games. The phones'
pairing code, keys and join tokens still never take the seed.

**Pin drop's labels never cover each other (issue 55).** When players
dropped their pins close together, their names and distances were drawn
on top of one another at the reveal and could not be read. Each label is
now laid out in turn, nearest the answer first: beside its pin where
there is room, and otherwise moved up or down, or as far as it must go,
with a line in the player's colour back to the pin. No label covers
another, a pin or the answer's ring, and none leaves the map
(`host/src/PinLabels.h`, held by `test/host/pin_labels_test.cpp` at four
screen sizes with eight pins on one spot, in a row, in the corners and at
random). The group games' pictures in `docs/screens/tv/` are retaken.

**About keeps its words inside its panel, in every language (issue 58).**
In Hindi on a 320x240 board, the controls page drew its last line onto
Prev and Next, and the card-games page and the phones page ran under the
panel's outline. In English the controls, warranty and credits pages
crossed it too. Each page put its lines at fixed rows 14 pixels apart, and
Hindi's letters stand taller than that. Now every block on a page --
heading, paragraph, label, value -- is placed under the one before it, as
far below as the language's letters need (`Lang::above()` / `below()`), by
`AboutPages::Placer` (pure, `test/host/about_pages_test.cpp`). A block
that would end past the panel's foot starts the page's next screen, which
repeats the heading. A label stays on the screen of the value under it,
and the counter counts screens, so Hindi's About is 25 screens at 320x240
where English stays 19. No sentence was shrunk to fit. The phones page's
New code button is as wide as its words. `BRAINO_FIT_LOG` on the PC build
now also says when a line lies under something drawn after it or across an
outline, and `tools/about_fit_test.py` turns every About screen in all five
languages at 320x240 and 480x320 and fails on either: on the old layout it
finds the Hindi pages above and the three English ones; on this one,
nothing.

**No environment can fix the phones' pairing code on a console (issue 57).**
`BRAINO_PHONE_CODE`, which the walk and the game maker use to know the
code, fixed it in every build, card images included, and a card image's
environment can be reached without a tool: the kernel passes every word of
its command line it does not know to init as a variable, and the command
line is a file on the card's FAT boot partition. The variable is now read
only in a build configured with `-DBRAINO_TEST_HOOKS=ON`, which a
cross-compiled build -- every card image -- refuses; so is `BRAINO_SEED`,
which fixed the random numbers the device id is made from, and
`BRAINO_HOTSPOT_SCRIPT`, which chose the program run as root and handed the
hotspot's password. Each image's
`braino-run` also drops the `BRAINO_` variables it was handed before setting
its own. `tools/check_privacy.py` fails on a read outside the test build, an
image that turns it on, and a start script that passes variables through.
The walk's CI build, the game maker's build and `tools/gen_tv_screens.py`
use the test build; the walk stops at once on any other. Shown both ways on
the PC build: without the hooks, a phone typing the variable's value is
refused and the walk stops; with them, it pairs.

**Leaving the launcher no longer reports heap it did not keep (issue 63).**
Every return to the launcher logged `[heap] 'Launcher' left 6520 bytes
short`, and the first about 9.4 KB, on the E32R28T-1 as in QEMU. Nothing
leaked: the free heap in a game and on the launcher was the same after
twenty returns as after the first. The 6,520 bytes were the card watcher's
task, made while the launcher is up and ended about a quarter of a second
after it goes, so the comparison ran while the task still held them; the
first visit added its list and the data partition's mount, made once. The
three now tell the comparison what they hold
(`Watchdog::heldOutsideScreens()`), both ends of it count that back in
(`Watchdog::screenHeap()`), and the watcher, done, waits suspended until
the loop next looks and deletes it, which frees it at once rather than
when the idle task gets to it. A screen's own allocation is still counted.

**System Info opens without a one-second frame (issue 64).** Its Sketch
row was `ESP.getSketchSize()`, which the Arduino core answers by hashing
the whole 3.4 MB app image, and the Board tab builds its rows when it opens
and again on every telemetry tick. Measured on an E32R28T-1, the storage
rows took 970 ms each time and the worst frame went from 50 ms to 1,970 ms.
The length is now read from the image's own headers, the way ESP-IDF works
it out and esptool writes `firmware.bin`, once (`src/hal/AppImage.h`,
tested by `test/host/app_image_test.cpp`): 2.5 ms the first time, 0.3 ms
after, and the worst frame stayed at 53 ms. On that board it worked out
3,483,856 bytes for the image under test, which was that build's
`firmware.bin` to the byte and the core's own answer.
Free app was the size of the whole app partition, because the core reports
the next OTA partition and there is only one; it is now the room left in
it, 181.8 KB. No OTA call is made to find the partition.

**A `[power]` line and a console reply each reach the port in one write (issue 47).**

**Playing from a phone keeps the console awake (issue 50).** Only a touch
or a key moved the idle timer, and a group game is played on the phones,
so a room playing one for longer than the idle time got the screen saver
and then the lock screen over the game. Now every answer in a group game
from a phone seated in it, every buzz and answer in a quiz played in
groups, a key from a phone that typed the television's code, and a press
the group game takes from the console's own controls all count as use
(`host/src/PhoneActivity.h`, tested by `test/host/phone_activity_test.cpp`;
the runtime asks `PhoneLink::takeActivity()` once a loop). Opening the
page, reloading it, joining and typing a code do not, so a phone left on
the page cannot keep a console awake. It holds the idle time off and wakes
nothing. Driven on the PC build with a 30-second idle time: three phones
played 22 rounds of Number race and Which is more? over 92 seconds, then a
paired phone pressed only arrows for 80, with no saver; with only a
stranger's phone opening the page, joining and typing codes, the saver
came 30 seconds after the last key. Built without the runtime's one line,
the same drive got the saver 31 seconds in, in the middle of the play. The
ESP32 boards have no phones and are unchanged.

**The licences travel with the binaries, in full (issue 53).** About's
Artwork credits page now credits Human Body's drawings to DBCLS, under CC BY
4.0, as modified: that licence asks for the credit where the pictures are
shown, and the device is where they are shown. `THIRD-PARTY-LICENSES.txt`
pointed at the Arduino core's and ESP-IDF's licences by URL; it now carries
their texts, and every library's, from copies kept in
`tools/third_party/licences/`, never fetched when a release is made -- with
NimBLE-Arduino's NOTICE and the licences of the NimBLE host and tinycrypt it
bundles, and the licence of TFT_eSPI's free fonts, which it left out.
`tools/check_credits.py` fails when a credited library or the platform has
no kept text, or a kept text is not the bytes recorded. The game maker's
Windows installer does the same (issue 61): its `THIRD-PARTY-LICENSES.txt`
named the libraries its Python is built with and carried none of their
texts; it now carries OpenSSL's, libffi's, SQLite's, zlib's, xz's,
mpdecimal's and Expat's in full beside CPython's and Inno Setup's, written by
`tools/third_party.py installer-notices` from the same kept copies, and
`installer/build.py` refuses a bundled Python whose parts report other
versions, or an Inno Setup whose licence is not the one kept.

**A slow frame no longer swallows a key on Linux (issue 51).** On the PC
build, the RG40XX V and the Raspberry Pis, Back, Tab, Prev, Next and an
arrow on a slider become a tap on the screen's own control, and that tap
lasted 100ms by the clock: a frame longer than that -- a full repaint on a
slow Pi, or any frame under the sanitizers -- went past it and the key did
nothing, whether it came from a gamepad, a keyboard, a TV remote or a
phone. Each tap is now held for a whole frame down and a whole frame up as
well as its 100ms and 60ms (`host/src/HostFrameTaps.h`), and taps queue
instead of cutting each other short; the BOOT press a remote's Back or Home
becomes, and A, are held the same way. Each arrow press is one step of the
selector even when it is let go before the host looks, a step that comes in
the same millisecond as the last or after a long frame is no longer
skipped, and a held arrow repeats only once two frames have passed. New:
`test/host/host_frame_taps_test.cpp`, which plays frames of 5, 20 and 400ms
and checks every press reaches the screen once, and `BRAINO_SLOW_FRAME_MS`
in a `-DBRAINO_TEST_HOOKS=ON` build, which no image is built with. With
frames 300ms slower, Next, Prev, Tab and a slider's arrows were all lost
before and none after. The boards are unchanged.

**Every promise has a row, and most have a test (issue 38).** The owner
asked on 2026-12-22 whether the tests cover everything Braino promises.
`docs/TESTS.md` lists the 149 promises made in the README, the site,
About, PRIVACY.md, SECURITY.md and DATA-FLOWS.md once each, with what
proves it and in which CI job: 107 by a test, 14 only by hand (with the
check a person makes) and 28 still open, each with the test that would
prove it. `tools/check_docs.py` holds the page to the tree. New with it:
six rules in `tools/check_privacy.py` (the beacon reaches no name; no log
or console reply carries the Wi-Fi network's name or password; the
pairing code is never printed or stored; nothing reads a location; no OTA,
Bluetooth connection service, and on a board no web server, ESP-NOW,
mDNS or access point; the time-zone lookup asks for the offset only);
walk steps for a new console's radios, the PIN asked every time, the
cable console's gates and lockout, Guest storing nothing and a restart
leaving Guest active; and `wasm/sandbox/check.py`, which proves a card
game's data stays on its card and had no CI job, now runs in
`walk-cards`. Run again, it found nothing on the card: it played as a
player, and since only the administrator's session finds new games it
needed the games given to that player first, so it now starts with them in
the player's games list.

**A new game or app ships with its automated tests, or it is not released
(issue 39).** The owner's rule of 2026-12-22, now step 16 of "Adding a game
or an app" in `CLAUDE.md` and in `AGENTS.md` and `CONTRIBUTING.md`. Every
entry in `APP_REGISTRY` needs a host test of its logic, whose header names
it on a `// Covers: <id>` line, and a play of its own in `tools/walk_test.py`
by the remote's keys and by the phone's touch pad, written under
`@plays("<id>", "keys")` and `@plays("<id>", "touch")`; the walk runs each
play when it opens the app's tile. A new checker, `tools/check_game_tests.py`,
fails on an app missing either, and runs on every pull request and, with
every other checker, before every release; `tools/check_release_gate.py`
now fails if the checker or its list is taken out of the tree or the
release's checks skip it. The 49 host tests that already test a game or app
say so; where `docs/TESTS.md` lists what proves each promise, a test counts
only if one of its `test` rows names it. The 60 games and apps from before the rule are in
`tools/game_tests_baseline.json`: 13 without a host test (Microku,
Tic-Tac-Toe, Whack A Mole, Maze, Slide Puzzle, Dice, Coin Flip, Piano, Sea
Battle, Sign ABC, Settings, Wi-Fi and Nearby), and all 60 without a play,
since until now the walk only opened each one. That list may only shrink: the
checker refuses an id the file did not hold when git first saw it, and one
that has earned its test and is still listed.

**On an Android tablet a card game's saves go to Braino's own folder on the
same card (issue 48).** Since Android 4.4 an app may write on a removable
card only inside its own `Android/data/<package>/`, so a tablet could read
a card's games but not keep their saves. The owner's decision of
2026-12-22: on a tablet they go to
`Android/data/io.github.iamankushpandit.braino/apps/<id>/saves/` on the
card the game came on, so they still leave with it. Other consoles do not
read them, a tablet does not read the card's own `apps/<id>/saves/`, and
Android deletes the folder if Braino is uninstalled; the README says so.
Android names the folder and the package (`BrainoCards.java`), and
`HostCardFolders::savesRoot()` is the platform's answer for where a card's
games save: beside their code on Linux, unchanged. A folder Android names
anywhere but inside that card is refused, so a save never lands on the
tablet; with none, the game plays and keeps nothing. The path rule is
tested by `test/host/card_saves_test.cpp`. Not yet tried on a tablet.

**The game maker installs on Windows from one small file (issue 43).** The
owner's decisions of 2026-12-22; held back from the release since
2026-12-23. Actions builds `braino-<version>-game-maker-windows-x64.exe` and
its `.sha256`: an Inno
Setup installer for Windows 10 and 11 that installs for one user with no
administrator, carries the game maker and a Python to run it on, and puts
**Braino! Game Maker** in the Start menu. The coding model and the compiler,
about 5.5 GB with the usual model, are not in it: the first start lists
every download with its size and where it comes from, warns how much disk it
needs, and downloads nothing until its button is pressed; then it shows a
bar for each step and each file. That first start is the same Python steps
as setup, run from the maker's page, so another installer can reuse it. The
uninstaller removes everything installed and downloaded, and asks before
deleting the model and the games you made. It is not signed, so Windows
says *Windows protected your PC*: **More info**, then **Run anyway**. An
installed copy has no git, so a finished game is packed into a zip to upload
on GitHub's own page. It is built in Actions from source and never kept in
the repository: `game-maker-installer.yml` builds it, installs it, starts
it, asks it what it would download, uninstalls it and checks nothing is
left, on every pull request that reaches the game maker. The site has a page
of its own for it, **Game maker**, with what it is and what it is not -- slow on a laptop,
rarely right first time, unable to open a game on the consoles on Windows
-- how to install it and how to use it, with pictures of its page. CPython
and Inno Setup are credited in README, NOTICE.md and
`tools/third_party.py`.

**The game maker installs on FydeOS and ChromeOS too (issue 44).** The
owner asked on 2026-12-22; held back from the release like the Windows one.
Actions builds `braino-<version>-game-maker-fydeos.sh` and its `.sha256`: one
shell script,
run with `sh` in the Terminal of their Linux environment, that installs the
game maker for you alone, with no sudo, into
`~/.local/share/braino-game-maker`. It downloads the Python `setup.sh` pins
(about 57 MB, from python-build-standalone on GitHub, checked against its
checksum) and adds **Braino! Game Maker** and **Stop Braino! Game Maker**
to the launcher; the first opens the maker's page in the browser outside
the container, through the system's own port forwarding. The first start is
the Windows installer's: the same list, sizes and button, nothing
downloaded until it is pressed. Its uninstaller removes everything it
installed and downloaded and asks before deleting the model and the games
made. A script, not a `.deb`, because the maker writes where it is
installed, so it installs per user, and because the launcher's Uninstall of
a `.deb` could not ask. Actions builds it from source and tries it in fresh
Debian 12 and 13 containers -- installed, started and stopped from its
launcher entries, its page asked what it would download, uninstalled twice
-- and `verify` waits for it. The maker now stops the model
it started on SIGTERM, as on Ctrl+C. The game maker page and the README have
a FydeOS section. It has been tried in Ubuntu in WSL, not yet on FydeOS.

**The setup offers to name the consoles nearby (issue 36).** The owner asked
on 2026-12-22 that naming them not be left for later. Once Nearby play is
switched on at its step, the next step says how many consoles are heard and
how many have names, and **Name them** opens Nearby's own screen, with its
Name chips and keyboard; **Home** comes back to the setup. Until a console
is heard it says so, and the step can be waited on or passed by with
**Skip**; its **Next** is dimmed until one of them has a name. It is step 16,
stored like the others, so a power cut on it comes back to it, or goes on
past it if Nearby play has been switched off since. Names are still the
administrator's, still kept on the console and never sent.

**Every ESP32 image is started in an emulator before it can be published
(issue 34).** The owner's decision of 2026-12-22, under the rule of
2026-12-21 that every image is run in an emulator before a release. A new
workflow, `esp32-qemu.yml`, puts each merged image -- the file the web
installer writes -- into Espressif's QEMU and passes it only if the
bootloader reads the partition table, verifies the app in its partition
and the app starts; an image whose app does not fit, or whose partition
table does not match it, fails there. That is the check that would have
caught 5.16.0's change of partition table before it reached a board. A
new diagnostic environment, `env:qemu`, is the 2.8-inch board's firmware
with no battery sense and no SD slot, and its touch declared capacitive so
no calibration is waited on; it is booted until Braino answers `identify`
on its serial console with the commit it was built from, and a few
commands that only read. `ci.yml` runs it after its builds and `verify`
judges it; `release.yml`'s `publish` needs it, on the images it publishes;
`tools/check_release_gate.py` holds both. Then **Braino is walked in
QEMU**: `env:qemu` draws with TFT_eSPI into QEMU's virtual panel, reads
taps sent on its second serial port as the FT6336U's registers, and has no
speaker; `tools/esp32_qemu.py walk` skips the first-time setup, opens all
53 game tiles as Guest (the two the boards leave out open the Compatibility
screen), types the administrator's PIN and opens every system app, and
photographs each screen. It fails on a reset, a panic, a frame past the
watchdog's 3 s stall line, a blank screen, a press that changed nothing or
a count that is not the catalogue's, and the pictures are kept with the
run. To make a screen change fit the frame budget in QEMU, `env:qemu`'s
flash operations no longer stop the other core or switch the cache off
(`QemuFlash.cpp`); that one change took the administrator's launcher from
3.4 s to about a second. For the same reason the running app is measured
from its headers rather than hashed again when System Info asks its size:
QEMU's SHA peripheral took 3.7 s over it. What still needs a board: the real panel's
controller and SPI timing, resistive touch and its calibration, sound, the
radios, the SD card and the battery. `tools/esp32_qemu.py` fetches the
emulator (one pinned release, checked against its SHA-256) and runs every
check, the same on a laptop under WSL as in CI.

**A step of the setup can be skipped on its own (issues 37 and 137).** The
owner asked on 2026-12-22 for a way to skip one step as well as the whole
setup, and on 2026-12-24 for it to be a button beside Next rather than
another word on it. A step that asks something now has four buttons under
it: **Back**, **Leave setup**, **Skip** and **Next**. Next goes on and keeps
what the step shows. Where there is nothing to keep yet it is dimmed: on
Wi-Fi until a network is set up or the device is on one already, as a tablet
can be, and on naming the consoles nearby until one has a name. Skip goes on
and changes nothing: a choice already made on the step stays, because each is
stored as it is made. The administrator's PIN is the one question with no
Skip: going on with 0000 is still asked in words ("Keep 0000?"). Welcome,
Privacy and Finish only say something, and the tour has End tour, so they
have none either. Leave setup is what ends the whole setup, the name it
already had behind the PIN, and it still asks before it ends anything.

**A console on a television with no Wi-Fi makes one for the phones.** The
owner's decision of 2026-12-22, which replaces "no console makes a network
of its own" (issue 32). On a console with HDMI -- both Raspberry Pis, the
RG40XX V, and an Android tablet with an HDMI socket -- the hotspot starts
when no network is saved, or when the saved one has not been joined for 90
seconds, and stops as soon as the console is on Wi-Fi. It is WPA2, with a
name and a password drawn from `/dev/urandom` at each start; the join card
shows both and its code is the Wi-Fi code a phone camera reads, so one scan
joins the network and the page opens by itself. The password is handed to
`braino-hotspot` on its standard input and is never logged or stored, which
`tools/check_privacy.py` now holds (`check_hotspot_keeps_its_password()`),
along with WPA2 and one identical script in every image. A join from the
Wi-Fi screen takes the radio from the hotspot; the firmware's own retry
does only while no phone is on the page. When to start and stop is
`host/src/HotspotPolicy.h`, pure and tested by
`test/host/hotspot_policy_test.cpp`. The RG40XX V's image gains hostapd and
dnsmasq. About's phones page says when phones are on the console's own
network. Not yet tried on a board: the access point itself, on each radio,
is for the next card.

**A phone types a code before it is the remote (issue 29).** Any phone on the
console's Wi-Fi could open the page and drive the console. Now the join card
and About's **Phones in the room** page show a four-digit code, and the
console takes a phone's arrows, keys, typing, touch pad and PIN entries only
once that phone has typed it; group games stay open to every phone. The code
is made at each start and kept in memory, never stored or logged, and the
administrator's **New code** on that About page makes a fresh one that every
phone has to type again. A paired phone is given a key, so a reload or a
dropped connection does not ask again. Three wrong codes make every phone
wait 30 seconds, and so do three wrong admin PINs typed on phones -- a count
the serial console's `unlock` now shares (`src/engine/PinTries.h`), so the
cable and the phones cannot each have three tries. The logic is
`host/src/PhonePairing.h`, tested by `test/host/phone_pairing_test.cpp`; the
walk and the game maker type a fixed code they give the program
(`BRAINO_PHONE_CODE`, read only in a test build: see issue 57 above).

**The documents say that an ESP32 board's Wi-Fi is off during a card game
(issue 33).** On a board, opening a game from a card stops the Wi-Fi station
for the memory it holds, and leaving the game starts it again; so while one
is open the clock is not synced, the time-zone lookup waits and the update
check waits. The owner decided on 2026-12-22 to keep that and say it. The
README's "Games from a card" and its update check section say so, and so does
About's page on games from a card, in its paragraph on what a game cannot
reach, only where it is true:
`SleepPower::stationRestsForCardGames()` is the new platform answer it reads,
true on the ESP32 boards and false on Linux and Android. A Raspberry Pi Zero
on a network keeps its Wi-Fi on for phones, so a card game leaves it alone
there. The update check waits for a card game to close on every console.
Nothing else about what the Wi-Fi does has changed.

**A release carries a card game, ready to copy.** Tap Square had a listing
and a build script but no built game, so nobody could put a card game on a
card without a compiler. Every release now carries
`braino-<version>-card-games.zip`: an `apps` folder to unzip at the top of a
microSD card, with Tap Square's `game.txt` naming the SHA-256 of its
`game.wasm`. The game is compiled from its C source in CI
(`.github/workflows/card-games.yml`, `tools/pack_card_games.py`), on every
pull request and as a job the release's publish waits for, so a game that
no longer builds stops the release; every test app under `wasm/` is compiled
by the same job. The site's Install tab and the README say how to put it on
a card and that the administrator gives it to a player before anybody else
sees it. Tap Square's listing no longer says it needs quick taps: a remote's
arrows and OK and a handheld's d-pad play it as well as a finger, so the game
a release ships plays on every console that takes card games. `game.txt`
now carries the licence notice in its comments, which
`tools/check_licenses.py` holds and the game maker writes. `wasm/braino.h`
calls itself API 1, what every console with card games offers, rather than a
spike, as `docs/WASM_SPIKE.md` now says too, and its sound numbers are held
to `src/hal/Sound.h` by `static_assert`s in `src/wasm/WasmPlay.cpp`, so a cue
added in the middle of the vocabulary cannot quietly change what every card
game plays.

**Odd One can be played without telling colours apart.** On the Colour
and Close colours levels, and in the rounds of the later levels that ask a
colour, the odd card differed from the others only by its colour, so a
screen without colour -- or a player who sees colour differently -- was
offered levels with no answer. That odd card now has a hole in the middle of
its shape as well. It is drawn where colour cannot be relied on: in the
Colour-safe theme, and on a screen that says it gives no colour. In every
other theme the colour levels still ask the colour. So Odd One does not need
a colour screen, and the course's host test deals every level with colour
left out and fails if the odd card is not still the only one of its kind.

**Every screen 5.16 added has a picture.** Expansions and About's page on
games from a card have mock-ups in `docs/screens/` and on the theme sheets.
The group games, the join card and the phones' page are drawn by the Linux
host, which the mock-up generator cannot draw, so `tools/gen_tv_screens.py`
takes them from the PC build: the join card, the list of games and each of
the eight games on a 1280x720 television, and the page on a phone, with
four players called Fox, Owl, Bee and Elk. They are in the README, and the
site shows Number race on the television and on a phone under the Raspberry
Pi's group games. `tools/check_docs.py` holds the tool's list, the pictures
and the README to each other.

**wasm3 is credited, and the libraries' licences go with the binaries.**
wasm3, the interpreter that runs games from a card, is in every ESP32
product image, the Linux card images and the Android build, and the README's
dependency table, its licence section and NOTICE.md did not name it. They
now name it, and every other library a build compiles in, with its version,
its licence and who holds it. A release carries `THIRD-PARTY-LICENSES.txt`
beside the ESP32 images, and the web installer serves it beside its
firmware: each library the images contain, with its licence files exactly as
it ships them. `tools/check_credits.py` fails when a build compiles in a
library `tools/third_party.py` does not list, at a version it does not
state, or that README and NOTICE.md do not credit. The README also no longer
says every picture is MIT or public domain: Human Body's drawings are CC BY
4.0, and the capitals are ODbL.

**The phone page answers only phones on a private network, and the
checks reach what 5.16 added.** The page Group games serve now closes, as
it accepts it, any connection from outside a private network, link-local or
the machine itself, so a console given a public address answers nobody.
`tools/check_privacy.py` now holds the four
outbound flows beyond the firmware: every whole-device Linux image under
`host/` -- the RG40XX V's and both Raspberry Pi images -- may carry no
package that reaches out on its own, start no DHCP client at boot, keep
IPv6 compiled out, and have no overlay file that runs a time client or a
downloader, names a server, forwards traffic or lets the hotspot's DNS ask
anyone upstream; every call a game from a card can make must be declared in
`wasm/braino.h`, none may speak of the network, and the card-game runtime
may include no network header and link none of wasm3's own import
libraries; and the phone page, the group games and the hotspot may open no
connection, resolve no name or load anything but the console's own address.
`tools/check_frame_rules.py` now scans `src/wasm/` too, counting the
ESP-IDF's `heap_caps_` allocations and wasm3's, which it had missed; the
fifteen lines that allocate there today, each with its reason, are its
baseline and may only fall, and the memory rule in `CLAUDE.md` names them
rather than saying the firmware has none.

**Android tablets with a card slot play games from a card; the Portal+
takes none.** The Android app carries the card-game runtime the other
consoles have. A tablet reads `apps/` at the top of a microSD card in its
slot, or a USB stick, and watches for one being put in or taken out while
Braino runs, as the RG40XX V watches its second slot; a tablet with no
removable storage has no card games, and nothing about that is a list of
models. The Meta Portal+ takes none, card or stick: its console profile says
so, and it shows no card mark and no Expansions tile. Reading the card needs
Android's storage permission, which `build.ps1 -Install` grants. Android
lets an app write on a removable card only in its own folder there, so a
game from a card is expected to play on a tablet without keeping its files;
that, and the rest, waits to be seen on a real tablet. The log names a card
by its place in the list, never by its path, which carries the card's
serial number.

**The setup does not ask a television which way up it is, and the tour
shows games from a card.** The Raspberry Pi's only screen is a television,
which stands one way up, so its first-time setup no longer asks which way up
the screen goes and stores nothing for that question; every console that can
be turned is still asked. On a console that takes games from a card, the
tour has a page more: Expansions' tile, ringed on the launcher page it is
on, and the card its games have on their tiles. The tour's list of apps
no longer names Apps, the hidden entry every card game is played in, which
has no tile.

**Settings and the console follow the same answers (issue 49).** On a
television, Settings' Device tab no longer offers Landscape, Portrait and
the two turned positions: the theme takes the whole top row, and the
console's `set layout` and `set flip` answer `err refused this screen
cannot turn`. On the Meta Portal+, whose image has card games and whose
profile takes no card, the tour has no page about games from a card, its
list of apps does not name Expansions, and a player's games list does not
offer it; the launcher already drew neither the card mark nor the tile.
Walked on the PC build under the Raspberry Pi's profile, the Portal+'s,
and no profile at all, which is a board's answers.

**About says what the console does for phones.** On a console where phones
can join -- one with an HDMI socket: a Raspberry Pi, the RG40XX V -- About's
radio page said its Wi-Fi was for the clock only, while the console served
phones a page. There it now says "Wi-Fi: clock every 6h, and phones.", and a
new page, **Phones in the room**, follows the radios: phones on the same
Wi-Fi open a page the console serves, to be its remote and to play group
games; nothing leaves the network for it; nothing about a phone, or a name
typed on one, is stored; and whether the page is up and how many phones have
it open, read from `PhoneLink`. A console without phones -- every ESP32
board, a PC or tablet with no HDMI socket -- has no such page, and its radio
page is as it was. In all five languages (machine drafts, marked for a
reader). `test/host/about_pages_test.cpp` holds the paging that steps over
the page where it is not shown.

**The group games speak the console's language, on the television and on
the phones.** The join card, the eight games' titles, instructions,
questions, buttons and results, and Quiz time's questions were English
whatever the console was set to, and the phones' page translated only its
own buttons. Now all of it follows Settings, in all five languages, and
changes the moment the language does. The phones are sent UTF-8, Hindi
included. The words that are played with -- the word drawn, a bluff, a word
spelt, Name one's answers -- stay English, and the lobby says so. The
page's help names all eight games, not four. With eight players the
television shows all eight, made smaller or on two rows where it once left
the last two off. No buzzer round opens while the join card is up.
A ninth phone sees "The group is full." instead of having it wiped by the
next update.

**The site and the README say which games each device does not play.**
They said the same games were on every device and that the RG40XX V traces
letters with its d-pad. The Games tab now lists, per kind of device, the
games left out of its image and the games shown dimmed there, and the
counts on the page are worked out from the code (`tools/console_games.py`),
not typed; `check_docs.py` holds the README's table to the same answer.

**Nothing is released until every image is built and tested.** A release
used to be published by one job, and the card images were started after it
by tagging them, so the release and the site's Install tab named cards that
were still being built -- or, for the Raspberry Pi, not yet known to boot.
Now pushing `v<version>` is one run, from that commit, that walks the PC
build with the sanitizers and runs every host test, compiles Android, builds
every ESP32 board, builds both Raspberry Pi images and boots each in QEMU
until Braino answers on its serial console with that commit, and builds the
RG40XX V's card. Only when all of it has passed are the two cards published,
then the release, then the site, which is not deployed while any of the
three is missing. The Raspberry Pi images are also built and booted on
every pull request that reaches them. `tools/check_release_gate.py` fails if
a release stops waiting for any of it.

**The game maker makes games from a card.** `tools/game_maker/` no longer
adds a game to the firmware. It makes a small WebAssembly game in
`wasm/<id>/` and the `apps/<id>/` folder that goes on a microSD card. It
asks first what the game needs -- drawing, dragging, quick taps, typing,
colour, a fast screen, or nothing but presses -- and shows which consoles
will play it, read from the firmware's own tables; the answer goes into the
game's listing. The local model writes one C file against `wasm/braino.h`
from a new brief and starting game; the tool compiles it, reads the `.wasm`
against the runtime's limits, and, in the PC build with card games, opens it
once for every panel size the boards have and under every console profile,
passing a shape when the program played the game or showed it dimmed as its
listing says. `cli.py` does the same from a terminal without the model, and
`wasm/tapsquare/` is the starting game made that way. The PC build's
`@open` finds a game from the apps folder and answers `dimmed` for one the
console does not play. Not done: the web build has no card-game runtime, so
on Windows without WSL and on macOS a game is compiled and checked but not
opened; and the model has not yet written a game from the new brief.

**The games speak the console's language on Linux and Android.** Every
game's questions, buttons, results and lobbies, the facts in Botany, Animals,
Human Body and Space, and the element, country and capital names now come in
Spanish, French, Hindi and Russian on the PC program, the card images and the
tablets: about 6,400 strings more, all machine drafts awaiting a native
reader. The ESP32 boards keep the games in English, because the four
languages would take about 720 KB, far more than the boards have free (making the
games translatable cost the boards about 19 KB, for the calls alone);
`gen_lang.py` now writes the boards' tables and Linux's from the same `.po`
files, and only Linux's carry the games.

**Games from a card need the PIN on the serial console.** `wasm <name>`,
`wasm stop`, `wasm clear`, `wasm log` and `wasm-put` ran and wrote games
from a cable with no PIN, in every image with card games; they now need
`unlock` like any other change, and only the bare `wasm` list stays open.
`wasm <name>` also opens only what the launcher would give the player using
the console: anything for the administrator, a game given to that player,
nothing for Guest. `tools/wasm_bench.py` asks for the PIN and unlocks first.

**Only the administrator finds new games on a card.** Every look at a card
read every game on it whoever was playing, and a game nobody had approved
was hidden from other players but still parsed, measured and checked. Now,
while anybody but the administrator plays -- Guest included -- the console
reads only the games the administrator has already given to some player; any
other folder is passed over by its name, and its listing, its code and its
saves are never opened. When the administrator plays, the next look reads
the whole card and new games appear on their launcher and in Expansions as
before; the Pi, which reads its cards once at start, reads them again then.
The rule is `CardGrant::mayRead()`, pure and host-tested beside the rule
for who plays what, and the bare `wasm` list on the serial console follows
it. About's card page says so, and for anybody but the administrator counts
the games given to players rather than all the card holds.

**A game given from a card is that file, not just that name.** The
administrator gave a card game by its id, so a different `game.wasm` copied
into the same folder -- a card swapped, a game overwritten -- reached every
player the first was given to. Now the console keeps the SHA-256 of the file
beside each game given (one console blob, at most 32 games), works out each
file's hash as the card is read, and checks it again as the game loads. A
file that changed makes the game new again: players do not get it, the
administrator's next look takes it back from every player's list, and
Expansions shows it as *Waiting* until the administrator gives it again,
which approves the file it has then. A listing that carries a `sha256` must
match its file or the game is refused ("Its file is not the one its listing
names"); one without gets its file's hash when it is given. Games given
before this keep working: they take their file's hash once, at the
administrator's next look. The rules are `CardGrant::Approvals` and
`CardGrant::settle()`, pure and host-tested; About's card page counts the
games waiting for the administrator.

**A game from a card keeps nothing on the console, draws only in its own
part of the screen, and is only played from its own folder.** Three things
the spike left in the product images are gone from them:
- **No log.** Every load and close of a card game added about 1 KB to
  `/apps/<name>.log` on the console's data partition, and a game that called
  `braino_log()` every frame made a write to flash every frame, with no end.
  Product images keep no log at all; the bench images (`env:wasmspike*`, or a
  PC build with `-DBRAINO_CARD_BENCH=ON`) keep one of at most 8 KB a run,
  written at most once every five seconds while the game plays
  (`src/wasm/WasmLog.h`). On every image a game is heard on the serial log
  four lines a second at most, and the rest are counted.
- **No drawing outside the game's area.** A drawing call given a position or
  size outside -32768..32767 is refused before any sum is made, so no sum
  can wrap round; a button and an image are cut to the game's area before
  the panel is told where to draw, so an image can no longer write through
  the panel's raw window off its edge (`src/wasm/WasmClip.h`).
- **Only a game in its own folder.** A loose `<name>.wasm` with no folder
  and no `game.txt` is not listed and not run, and a game with no folder no
  longer falls back to keeping its scores and saves in the console's own
  storage: a card game writes nothing to it, on any image. The bench images
  still run a loose file, which is what `wasm-put` sends; every other image
  answers `wasm-put` with `err bench`.

`test/host/wasm_sandbox_test.cpp` holds the log's limits and the drawing
cuts; `wasm/sandbox/` makes three small games that try each (a flood of log
lines, drawing far off the screen, a loose file) and runs them on the PC
build.

**The update check no longer freezes the screen when memory is short.** A
secure connection needs tens of kilobytes and one large block; started
without them it waited out its timeouts, seconds of a frozen screen, and
then failed anyway. It now looks first, and when the heap cannot carry the
handshake it sends nothing, records the check as not sent on the Traffic
tab, and tries again half an hour later as after any failure. It needs
about 60 KB free. A 2.8-inch board with Wi-Fi and the beacon on had 50 KB
before the two screen arenas below and has 78 KB with them (measured on an
E32R28T-1), so it checks again; a board that is short skips the check rather
than risk a crash. It runs in the images with games from a card as well,
where it had been switched off: it waits while such a game is open, stops
the launcher's look at the card slot for as long as it takes, and gives a
handshake eight seconds where the library's default was two minutes -- the
two minutes the screen used to freeze for. A Raspberry Pi no longer brings
its Wi-Fi up every fifteen minutes for a check that never ran.

**A memory card holds about 12 KB less of the heap.** The card was mounted for
five open files, the core's default, and FATFS keeps a file with its own
sector buffer for each from the mount on, used or not. Nothing here opens
more than two at once, so it is mounted for two: three fewer, at about
4 KB each (measured on the 4-inch board, where a mounted card cost 26 KB).

**The games take RAM one at a time.** All 53 were built at start-up and held
24 KB for as long as the console was on, Go alone 5 KB. They share one game's
worth now: the game open, or the last one left, so Carry on? still works. A
game left in the middle is kept until another game is opened; the board games
save themselves and come back as they always have after a power cut. About
19 KB more for the heap on boards with no PSRAM.

**Settings, Wi-Fi, Scores, About, System Info and Nearby take RAM only while
they are open.** Each was a static instance for the life of the console; now
they share one block, built when the screen opens and taken down when it is
left (`src/engine/ScreenArena.h`). Static RAM fell by about 9 KB,
which is 9 KB more for the heap on boards with no PSRAM. Nothing on screen
changes: each of them already started afresh every visit.

**The first time it is switched on, the console asks how to be set up.** One
question a screen, with Back, Next and a progress bar: which way up, the
administrator's name and PIN, Wi-Fi and the time zone, sound, brightness and
theme, the players, each player's games, nearby play, and what stays on the
console; then a tour of where everything is. Nobody used to be told that the
administrator's PIN was 0000. Now it is asked for, twice, and keeping 0000
takes a second press. Every other question can be skipped, and a time zone nobody
picks is looked up when the console connects, as it always was. The step is
kept, so a console switched off half way carries on where it was, behind the
PIN if one has been chosen.

- **Opening a game after a card game no longer writes past the kept-games
  table.** A game from a card was taken for the game the games' arena held,
  and its launcher index is 0xFF, so the next built-in game opened cleared
  entry 255 of a 53-entry table -- a write into whatever followed it in
  memory. The table is `engine/KeptGames.h` now, reached only through one
  index that is 0xFF for anything but a built-in game, and it ignores any
  index outside it. A card game is not built in the arena, so the game left
  before it can still be carried on after it. `test/host/kept_games_test.cpp`
  holds both.
- **One type scale.** Writing comes in three sizes, each
  with a job -- a headline, the text that is read, and small print for a
  unit or a key -- and a screen names the job rather than a size
  (`src/ui/Type.h`). The system screens and the launcher are on it; most
  games still name sizes, and `tools/check_type.py` lets that count only
  fall. On the PC build, a
  tablet or a television, a game's text now grows with its picture instead
  of staying at its smallest size inside it. On the Portal+ and the Galaxy
  Tab A the screens are laid out at the largest whole scale again (480x270
  and 341x256), so all their writing is bigger; the portrait launcher there
  is 2x2.
- **Every subtitle on the launcher is whole.** A subtitle too wide for its
  tile goes onto two lines in landscape as it did in portrait; on a 320x240
  board one line cut every one of them to about thirteen letters. Go's is
  now "Friend or computer.", like Chess's, and Botany's "How plants grow.",
  the two that did not fit in two lines there.
- **Space in portrait writes its fact in full-size letters.** The sentence
  after an answer was the console's smallest print; it is the size of the
  question now, on up to three lines, and the four answers moved down to
  make room. The first game of the type scale's portrait pass.
- **A console offers only the games its own controls play well.** Trace,
  Cursive, Maze, Whack and Crossword say what they need -- drawing,
  dragging, quick taps, typing -- and each console's profile says what it
  gives (`plays` in `host/consoles/`). The RG40XX V shows all five dimmed
  and plays 48 games; the Raspberry Pis, whose phone remote draws and types,
  dim Maze and Whack and play 51. Tablets and the PC play all 53, and the
  ESP32 boards 51, for want of room (State Flags and State Maps, below).
- **Search, at the top of the launcher's A-Z rail.** A magnifier above the
  letters opens a screen with a field and the keypad: each letter typed
  narrows the matches drawn under the field, best first -- a title that
  starts with the letters, then a word that does, then anything containing
  them, then a game whose subtitle or blurb has a word starting with them
  ("tab" finds Multiplication by "Times tables.") -- and pressing one opens it exactly as its tile would. OK puts the
  keypad away and gives its room to the list. It finds what the launcher
  shows that player and nothing else, in the language the screens are in or
  in English. The launcher itself is unchanged.
- **A game from a card goes through the same doors as a built-in one.**
  Discovery reads each folder's listing, so a card game's tile carries its
  own title and subtitle; one that needs what this console lacks is dimmed
  and opens the Compatibility screen, as does one whose listing is damaged,
  was made for a newer Braino, or has the id of a game already here, each
  saying why. Before a game runs its file is checked against the SHA-256 in
  its listing, and its memory is capped at what the listing asks for, never
  above the console's own cap. What it stores -- its slots, its best score
  and the state of a game across consoles -- is written to its own
  `saves/` folder on the card, never to the console, so a card taken to
  another console takes its scores with it and leaves nothing behind. Guest
  keeps nothing there but a game across consoles, as with a built-in game.
  A card is looked for every ten seconds on the ESP32 boards.
- **The Raspberry Pi Zero is on the site and in a release.** The site's
  Home, Get started and Install tabs have the Pi beside the other devices:
  what to get, both card images and how to write one, the controls and
  group games. A release now publishes `card-rpi-v<version>` beside it,
  with both boards' images, checksums and source, as the RG40XX V's card
  is. The README's device table, its badge and the
  repository's About text name it, and `check_about.py` holds them to it.
  The television in the line-up of platforms is a real one, an LG OLED
  evo G5, drawn in the outline and at the angle of Dennis S. Hurd's
  photograph of it (CC BY 4.0, credited in NOTICE.md and the page's
  footer), with its slim border and stand and the PC build's launcher
  inside the border; the picture comes from `tools/gen_pi_tv.py`.
- **Android is named with the other platforms.** The repository's About
  text says Android, experimental, beside the boards, the handhelds and
  the Pi, and `check_about.py` now holds the README's opening, the site
  and the About text to naming it whenever `host/android/` is in the
  tree. It also fails an About description longer than the 350
  characters GitHub takes.
- **A release is run before it is published.** `release.yml` has a `gate`
  job the release waits for: the PC build from the tag with the sanitizers,
  every host test, and `tools/walk_test.py` pressing a remote's keys through
  every screen. `ci.yml` runs the same walk on every pull request that
  reaches the PC build, and `verify` judges it. A Raspberry Pi image that
  does not boot in QEMU is no longer published. The README has a section on
  how a change is checked and a release made. The workflows have not run on
  GitHub yet.
- **The PC build is walked a second time, with card games on.** Every Linux
  card image runs games from a card and the plain walk's build leaves that
  out, so `ci.yml`'s `walk-cards` and `release.yml`'s `gate-cards` build it
  the way the card images are built, put Tap Square (`wasm/tapsquare/`,
  compiled in the job) in its apps folder, and walk every screen again;
  the walk fails unless the administrator's launcher offers the game and
  it opens and is left, and unless Guest's and a player's do not. A change
  to the walk itself now walks too.
- **The card images run games from a card.** The RG40XX V's and the
  Raspberry Pi's images are built with the runtime (wasm3, 81 KB on a board)
  and read `apps/` at the top of the card's `BRAINODATA` partition, one
  folder a game. The build flag is `GUME_CARD_GAMES` (it was
  `GUME_WASM_SPIKE`). A game that loops calling only its own functions is
  now stopped like one that loops calling the console. The entry the serial
  console opens is no longer offered in a player's games list. The
  Raspberry Pi's image has been built with it and started in QEMU; neither
  image has yet run a card game on a console.
- **The Raspberry Pi takes the same game card as a board, in a USB card
  reader.** A FAT32 or exFAT card or stick with `apps/` at its top, in the
  Pi's USB port as it starts, is read and its games keep their saves on it;
  `BRAINODATA`, which Windows and macOS cannot write, was the only place
  before. A game's files now stay on the card it was opened from: a card
  pulled mid-game ends the game rather than letting it save into another
  card's copy. The README says how to put a game on a card for each console.
  Tried on the PC build with a FAT card; not yet on a Pi.
- **Only a player given a card game can play it, by any way in.** A card
  game the administrator left open when the console went idle came back,
  after the wake, to Guest as a list of every game on the card; a tap on one
  played it. Now the wake goes Home, and a tile, search, the serial
  console's `wasm <name>` and a return to the game all ask the same rule
  (`src/wasm/CardGrant.h`, host-tested): the administrator plays any card
  game, another player only the ones given in their games list, Guest none.
  The list of the card's games on the card-game screen is gone, a game taken
  back while it is open goes Home within ten seconds, and Expansions shows
  a player only the games they were given.
- **Card games: scores, players and slots.** Scores' Mine tab lists the
  best in each game of the card that is in, after the built-in games, read
  from the card as Scores opens. A player's files on a card are named by a
  number the console draws for that player and keeps with their other
  settings, in place of the slot, so they follow the player when another is
  removed and are not handed to the next player in that slot. On the Linux
  build a console's profile says when a card's games are looked for
  (`cards = watch`, `start` or `none`: the Raspberry Pi reads once as it
  starts), and `BRAINO_APPS` may name several folders, one a slot.
- **The RG40XX V reads games from its second card slot.** A FAT32 or exFAT
  card put in the second slot is mounted as it goes in and unmounted as it
  comes out (`braino-slots`), and its `apps/` folder is read beside the one
  on the card the console starts from. Tried on the PC build and against a
  stand-in card; not yet on the console.
- **The ESP32 boards play games from a card.** Every ESP32 image now
  carries the card-game runtime (wasm3), in the room the two games above
  left: put a microSD card with an `apps` folder in the slot and its games
  come onto the administrator's launcher within ten seconds, with no
  restart, and leave when the card does. The 2.8-inch board's image is
  3,460,969 of 3,670,016 bytes (94.3%). The E32R40T and the FNK0104B
  have no slot the firmware can read yet, so on them a game can only be sent
  over the cable. The card-game notices and screens are translated like the
  other system screens. Not yet run on a board.
- **A card game's buttons can be selected with keys.** A game draws what
  it wants pressed with one call, `braino_button`, a filled rectangle with
  an outline, and the d-pad's selector stops on it as on any button in the
  console: keys, a television's remote and a phone's arrows play a card
  game, where only a finger or a pointer could. The game maker's starting
  game and its brief use it.
- **About has a page for games from a card**, in a build that runs them:
  how many the card brought just now, read from the console, and what such
  a game can and cannot reach.
- **The SD card is no longer kept mounted.** A mounted card held about
  26 KB of heap for as long as the console was on. The card is now mounted
  for each read and given back (`Board::sdHold()` / `sdLetGo()`): Memory's
  settings, a card's games and their saves. A console with a card in its
  slot has that memory back, and a card put in or taken out is noticed
  without a restart. System Info's SD row says what the last look found.
- **The site shows the Raspberry Pi as it is used: plugged into a
  television that is showing Braino**, in the line-up of platforms; its
  device card shows the board alone. The board is a photograph by Anil Öztas (CC BY 4.0, Wikimedia Commons; credited in the
  page's footer and in NOTICE.md), and the drawn Pi in the Get started
  scenes has its sockets where the board has them.
- **The ESP32 boards come without State Flags and State Maps.** The
  boards' 3.5 MB was 99.6% full, and running games from a card needs about
  81 KB that was not there. Every ESP32 image now leaves the code of those
  two games out, which frees about 300 KB: the 2.8-inch board's image is
  3,355,329 of 3,670,016 bytes (91.4%) before the card-game runtime went in. Both games stay on the boards'
  launcher, dimmed, and the Compatibility screen says they were
  removed to optimize the console and which consoles have them. The Raspberry Pi, the RG40XX V,
  Android and the PC build carry both. US States stays everywhere.
- **Android is compiled in CI.** `ci.yml` builds the Android library for
  both processors and the Java beside it on every change that reaches the PC
  build, and `verify` judges it. Nothing is packed or published: the APK is
  still built by hand. The arenas' size was a constant only GCC could work
  out (2^53 steps); it is worked out in 53 now, and Android builds again.
- **A build can leave a game's code out and still list the game.** Naming
  game ids in `custom_games_out` (PlatformIO) or `BRAINO_GAMES_OUT` (the
  Linux builds) drops those games' source files from the image;
  `tools/game_libs.py` works out which files a game is, from the source. The
  game stays on the launcher, dimmed, and the Compatibility screen says it
  was removed to optimize this console. Measured
  on the 2.8-inch board's image: without Flags it is 3,138,353 bytes
  (85.5%) against 3,634,745 (99.0%), and without Flags and the three US
  states games 2,832,025 (77.2%).
- **Expansions lists what the card brought.** A system app, in the same
  images as the rest of this: every game found on the card, each with
  "Plays here" or "Not here". It launches none of them. Pressing one opens
  the Compatibility screen for it, whose OK comes back to the list; for a
  game this console does play, that screen now says so, with Yes beside
  each thing it needs, and "Every kind of console" where every kind plays
  it. The administrator's until it is ticked for a player.
- **A card game that stops answering is stopped, and the console stays
  up.** One call into a game from a card may take three seconds, and so may
  loading it -- its start function and the values it fills its memory and
  tables with. Past that the game is ended, the console goes home and says
  "The game stopped answering.", on every console. A loop that calls nothing
  is stopped too: wasm3 now asks at every jump back to the top of a loop
  (`tools/wasm3_patch.py`, applied by every build), where before a board's
  watchdog restarted the board and the Linux build left after ten seconds.
  A line or circle drawn with a huge size is cut to the screen first, so no
  one call to the console can run long either.
- **A card taken out while its game is open ends the game.** The console
  goes home and says "The card was taken out"; what the game had stored is
  already on the card. It is asked every ten seconds, there being no
  card-detect pin. The notices about what a card brought are now the
  administrator's alone.
- **A game from a card is the administrator's to give.** Only the
  administrator sees a card's games at first; each is given to a player in
  that player's games list, or with the console's `game <slot> <id> on`,
  and until then no other player has a tile for it. Guest never does.
  `games <slot>` lists what a player has been given as `given`. A card game
  whose id, or whose key in a player's list, is a built-in game's is
  refused.
- **A card game's folder and listing are defined** (`src/wasm/CardGame.h`):
  `apps/<id>/` holds `game.txt`, `game.wasm`
  and `saves/`, the same on every console. The listing states the game's
  title, what it needs and what it is only better with, the memory it asks
  for and the SHA-256 of its code, and carries a publisher and a signature
  that nothing checks yet, so signing can arrive without a new format. A
  player's file on the card is named by a number the console draws for that
  player, never by a name.
- **Every game's listing is in one catalogue, apart from the game's code.**
  The 53 titles, subtitles, blurbs, icons, scores and places moved,
  unchanged, from each game's source into `src/catalog/GameListings.cpp`.
  Nothing a player sees is different. It is the first step towards each
  game being a library a build may leave out while still listing it.
- **A game says what it needs and what it is only better with.** Only a
  need dims a game. The nine games played across consoles say they are
  better with another console in the room and are never dimmed for want of
  one. A host test writes out which games each kind of console does not
  play for want of what they need -- none on a touchscreen console, Maze and Whack on a Raspberry Pi,
  those and Trace, Cursive and Crossword on the RG40XX V -- so a change
  that moves a game in or out has to be made on purpose.
- **A game a console does not play is shown, dimmed, and says why.** Its
  tile stays on the launcher in the panel's own colour, and pressing it
  opens the new **Compatibility** screen: each thing the game needs with
  this console's Yes or No beside it, and the kinds of console that do play
  it. The game stays in every player's games list and in the serial
  console's; About and Scores list the games played here. A game can also
  say it needs a colour screen or a fast one. Every console has both today;
  the two are there for a screen that will not.

**A rotation lock in the header, where the screen turns by itself.** On a
device with a motion sensor (the Android build, or the PC build with
`BRAINO_POSE`), the header's controls end in two arrows chasing round a ring,
in the top bar, the launcher, the player picker and the first-time setup.
Pressing it holds the screen the way the device is held now; the arrows are
slashed through, as the muted speaker is. Pressing it again lets the screen
turn. It is Settings' Auto, not a second switch: locking turns Auto off and
stores the position on screen, so Settings shows that position, and choosing
Auto there unlocks it. The serial console gains `auto_rotate on|off`, and
`set layout` and `set flip` now turn Auto off, as choosing a position in
Settings does. No ESP32 board has a sensor, so none has the control and their
header has not moved.

- **Elements shows the families of the table, and every atom.** Each
  square is coloured by its family, and the chart's empty corner says what
  the colour means in plain words ("Not metals. Air and every living
  thing."). A tap there lists the groups -- Gases, Liquids, Solids and the
  ten families -- and choosing one lights it up and dims the rest. On a
  480x320 panel or the PC build each square shows its atomic number too,
  and on a 1280x720 television its name. A square's card now draws its atom
  beside its facts: the nucleus labelled with its protons and neutrons, and
  every electron on its shell, going round -- the real shells (silver is
  2, 8, 18, 18, 1), from a table `tools/gen_elements.py` writes and checks.
  The electrons are repainted one small box at a time, never the screen.
- **Human Body draws a real body.** Every organ, bone and muscle the game
  lights is traced from anatomy drawings rather than built from rectangles:
  the brain with its folds, the heart between the lungs left of the middle,
  the windpipe with its rings branching into both lungs, two lobes on the
  left (with the notch for the heart) and three on the right, the food pipe
  curving behind them to the stomach, the spinal cord inside the vertebrae
  with a pair of nerves at every level, the kidneys, the diaphragm under the
  lungs. The skeleton is a skeleton: skull, vertebrae, ribs and breastbone,
  collarbones, shoulder blades, pelvis and every long bone in proportion. On
  the PC build, a tablet or a television they are drawn at the screen's own
  resolution with smooth edges; on a 320x240 board they are the board's own
  pixels. The organs and bones are DBCLS's (CC BY 4.0, see NOTICE.md).
  The stomach is a J-shaped bag under the left of the diaphragm, the food
  pipe entering its top and the duodenum leaving at the bottom, and the
  liver a wedge under the right ribs tapering over it, both drawn for the
  game where the source showed only slivers. The kidneys sit lower, beside
  the spine from the last ribs' vertebra to the third of the lower back,
  the right one a little below the left. The skeleton is fitted to the
  body: each arm, leg, hand and foot follows the figure's own limb, the
  shoulders sit under its shoulders and the skull inside its head, where
  bones used to stick out of the arms, shins and feet.
- **Chess pieces are smooth on a big screen.** They were a 32-pixel picture
  stretched with the board; on the PC build and a television they are now
  drawn at the screen's resolution, the same shapes. A board's picture is
  unchanged.
- **The copyright sign is a proper ©** on the PC build and a television:
  a centred C in its ring, where the typeface's sign read as a broken glyph.
- **Games can be given by subject.** All games, Numbers, Words, World and
  science, Puzzles or Board games in one press each, or one by one as before.
- **The tour shows the real screens.** The home screen, a game's top bar, the
  player picker and a games list are drawn by the code that draws them, with a
  ring round the part being described.
- **A console that already has players is not asked anything.** Its
  administrator is offered the tour once, by a notice on the home screen.
- **Settings → Admin has Set up again and Take the tour.** Setting up again
  removes no players and no scores. A factory reset brings the first-time
  questions back.
- **A player can have a theme and a screen saver of their own.** The setup
  chooses the console's, saver included, and the administrator gives a player
  another in Profiles → Edit → Theme and saver, where the saver plays in a
  window as it is chosen. Picking that player turns the console to their
  colours; the administrator and Guest see the console's. Players have no
  control for it. The serial console's `look` sets it, and
  `tools/configure_boards.py` takes a `looks` list.
- **The serial console has a `setup` setting.** `set setup done` puts the
  questions away and `set setup again` has the next start ask them;
  `tools/configure_boards.py` sends the first to a board that is still
  asking.

**Every screen can be worked from a remote.** On a console with no touch
panel the player's name on the launcher could be selected only by the
administrator, so nobody else could change who was playing, and the gear could
not be selected by anybody: the selector still looked for the old drawing of
it.

- **The name is a stop for every player**, and the phone's remote page has a
  Back button: the screen's own Back or Cancel, or one step out of the group
  games, or Home where there is neither. A TV remote's Back does the same.
- **Back on the administrator's PIN pad goes back to the player list.** On
  every device a press there was taken as the top bar's Home, which is in the
  same corner and not drawn on that screen. Settings' new-PIN pad had the same
  fault, with its Back drawn over Home.
- **Lock leaves the screen dark.** On every device the press on the padlock,
  still held a tenth of a second later, was also the press that woke it.
- **The lock screen has one stop, its button.** The clock's AM or PM could be
  selected instead, and holding OK there unlocked nothing.
- **The gear can be selected again**, so Settings opens from a remote or a
  gamepad.
- **Brightness and Volume are stops**, and left and right move them.
- **A game no longer opens with the selector on the header**, where the first
  OK muted the sound or opened Settings.
- **Up and down no longer skip a wide button under narrow ones, or a small
  one under the header**: a player's *Theme and saver*, and the Level button
  of the flag and state quizzes. This is the Attaky Core's selector too.
- **Crossword's button that takes back a letter says Erase**, because it never
  went back; and Back from a player's games list goes to that player's menu.
- **An arrow past the end of the group games' list no longer ends the game.**
  It pressed the launcher's Next button underneath, which is where the list's
  End is.
- **Three lines of text no longer run into what is beside them**: Maze's
  instruction was cut in half by the level line, Time's "Green is correct" lay
  across two answers, and Chess's "to move" was cut off on a wide screen.
- **The trade mark sign on a game's splash sits against the mark** on a wide
  screen, instead of a letter away.
- **Word Search can be played letter by letter.** A remote's OK is a tap,
  and the second tap of a line was judged at once, so pressing R and then E
  of RED was called wrong. Now a tap holds the first letter, each tap in a
  line from it moves the other end there, and the word is found the moment
  the line is one: R, E, D or R then D. A line that is not a word yet is not
  a slip; a tap off it starts again, a tap on either end lets go. Dragging
  with a finger works as before.
- **`tools/walk_test.py` walks all of it with real key presses** and fails on
  any control the arrows cannot reach.

**The selector follows the theme, keeps a button's shadow, and moves
quickly on a television.**

- **The A-Z rail's letters have the tiles' corners**: square in Silver and
  the period themes, rounded in the rest. Each is still a fill and an outline
  of one box, so the arrows reach it as before.
- **Each letter sits in the middle of its key.** A capital has an odd number
  of rows in the small font and an even number in the larger, so it can sit
  exactly in the middle only of a box of the same parity. Every other key
  was a box of the wrong parity, and on a television, at three screen pixels
  to each of the layout's, every letter sat a pixel and a half low. Each key
  now takes or gives a row to match its letter, and on a board the letter is
  centred on its ink rather than on its advance.
- **The selector's ring has the corners of what it is on**, square on a
  square tile, rounded on a rounded one, on the PC build, the television
  images and the Attaky Core alike; round a header glyph it is rounded where
  the theme rounds.
- **A selected button keeps its shadow.** The ring on the PC build and the
  television images was drawn two pixels outside the control, which is where
  a button's shadow is, so a selected button lost it. It is drawn on the
  control's outline and the row inside it now, with a keyline inside that, as
  the Attaky Core's always was, and in the two tones the Attaky Core's
  selector measures for that control and theme instead of one fixed yellow.
- **Moving the selector on a television redraws the ring, not the screen.**
  Every move converted the whole 1280x720 frame to the screen's format
  before showing it -- nearly a million pixels for a ring that changes none
  of them, on the Raspberry Pi Zero W's one core, in the same loop that reads
  the remote. Each of the two screen buffers now takes only the rows that
  changed since it was last shown and the pixels the ring left behind in it.
  Measured on a PC, a selector move went from converting 921,600 pixels
  (1.4 ms) to about 9,600 (23 us) at 1280x720, and from 3.5 ms to 44 us at
  1920x1080; the Pi's core is several times slower than that PC's, and the
  ratio is what carries over.

**The phone is a better remote, and the television images join a network.**

- **The page has four modes, and the console picks one**: the d-pad, a
  number pad for a PIN, the phone's own keyboard for a player's name or a
  Wi-Fi password, and a touch pad -- the TV's screen, corner for corner --
  in Trace and Cursive. Typing presses the screen's own keys, so every
  keyboard on the console takes it. A mode can still be chosen by hand.
- **It wears the console**: the theme's colours and corners (square in
  Silver), light or dark with it, the Braino! mark in its header, and its
  own words in the console's language.
- **"Party" is "Group games"** on the TV and the phone.
- **Three more group games**, and Quiz time below: eight in all. *Number race*: a sum on the TV
  and four answers on every phone, one try each, and the first right answer
  scores most; the sums go from adding within twenty to the times tables and
  two-digit sums. *Which is more?*: two real things measured the same way --
  two heights, weights, top speeds, rivers or countries' people -- and
  everyone picks the one that is more; the figures come up after, and right
  answers in a row score more. A pair is only asked when one is at least
  half as much again as the other, so a rounded figure cannot change the
  answer. *Name one*: "An animal beginning with B" (or a country, a fruit or
  vegetable, a job); up to three answers each, checked against the
  console's own lists, 3 points for one nobody else gave and 1 for one
  somebody did, and afterwards a few the room missed. The pick screen lays
  the games out in two rows.
- **Quiz time: sixteen of the console's quizzes as a group game.** The
  leader picks a quiz -- Animals, Botany, Elements, Flags, Fractions, GRE
  Words, Human Body, Math, Multiply, Percent, Roman, Space, Spanish, State
  Flags, State Maps or Time -- and how hard: first steps, further on, the
  hardest, or all the way up. Eight questions, each on the TV with its
  flag, map, clock or pie drawn there, and its answers on every phone; one
  try each, and the first right answer scores most, as in Number race. The
  questions are the games' own, from their courses. Money and Odd One Out
  are not in it: neither is a choice of four. Questions that need a
  picture the TV cannot draw cleanly (a lit part of the body, a plant's
  arrow, shading a pie, finding an element in the table) are left out.
- **Phones use the network the console is on.** A Raspberry Pi no longer
  makes a Wi-Fi network of its own for phones: it keeps its station up for
  them on the network it has joined, and with none the card says to join
  one. One radio taking turns between the two was where joins went wrong.
  An Android tablet no longer asks Android for a hotspot either.
- **Phones and group games are offered only on a console with an HDMI
  socket**, whatever the platform: a Raspberry Pi and the RG40XX V have
  them, a tablet or PC only if it has the socket, so the Portal+ and the
  Tab A no longer show the phone control. Looked for once at start-up. Not
  yet tried on an RG40XX V or a tablet.
- **The privacy policy describes phones in the room**: what a phone sends
  the console, that it stays on the local network and in memory, who can
  open the page and when it is served. `docs/DATA-FLOWS.md` has the
  evidence, and no longer says there is no web server anywhere.
- **The start-up script waits for the TV remote, and the TV says
  Braino!** The television's
  remote is reached over HDMI-CEC, and once the HDMI sound fix made the
  picture take ten seconds to come up, the start-up script gave up waiting
  for it after five. It waits a minute now, out of the way. Not yet
  confirmed on a television.
- **The touch pad is for playing, and the TV shows the finger.** Nothing is
  drawn on the phone any more; a pointer on the television follows the
  finger, so Trace and Cursive can be played from the sofa.
- **The phone page's header is the Braino! wordmark alone**, as the
  console's top-left shows it, and a page that loses the console says why
  -- it may be joining a Wi-Fi network, and the phone should follow it.
- **A Raspberry Pi's Wi-Fi handshake is wpa_supplicant's.** A Google router
  left the join stuck at "associated" on both bands: the Wi-Fi chip's own
  handshake and roaming are switched off, so wpa_supplicant does both. Not
  yet confirmed on that router.
- **A new question puts the selector away** on the PC build and the
  television images. It stayed on the answer just given; the next arrow now
  brings it back on the first answer.

**The setup gives each player a theme.** In the first-time setup's Players
step, a player's page has a Theme button above Rename and Remove: each
press steps from the console's theme through every other, as Profiles ->
Edit -> *Theme and saver* does. The administrator's page has none, because
the administrator sees the console's.

**A bonus question only ever adds.** In Flags, State Flags and State Maps a
right answer earns a question on the capital. On the last level a wrong
capital was counted as a wrong answer, taking back what the right flag had
earned on the level ladder. Now the flag or the picture alone moves the
ladder on every level, and the capital, asked as a bonus on every level, adds
to the bonus count when it is right and changes nothing when it is not.
Flags also stops taking a notch out of each top corner of the flag's card
whenever the score changed: the counters cleared a box wider than they are.

**Braino speaks Spanish, French, Hindi and Russian.** *Settings -> Device*
has a language button, and everything that is not a game changes with it at
once: the launcher and every game's name, the card a game opens with, the
player picker, Settings, Wi-Fi, Scores, System Info, About, Nearby, the lock
screen and every notice. The launcher sorts and files the games in that
language's own alphabet. The games themselves are translated on Linux and
Android only (above), and stay in English on the ESP32 boards. Each
translation is a machine draft that nobody who speaks the language has read
yet; `docs/LANGUAGES.md` says how to correct one. An English console draws
what it always did.

**Vepoly: a tower no longer ends a game in one landing.** Rent with houses
was up to sixty times a street's base rent, so a tower on Moon Plaza charged
$1,320 against $1,000 to start with. Rents now go 1, 4, 10, 20 and 30 times
base, half what they were at the top. Starting with more money was tried
first, in 3,000 simulated games, and made it worse: players built towers
sooner. With the new rents a player goes out about 28 rounds after the
first tower rather than 11, and most outs are no longer one crushing bill.
When a player goes out, a card in the middle of the board says what they had
-- cash, and streets and houses -- what they owed and how short they were;
the last card shows every player's cash and property. The board's corners,
Lucky cards, coins, houses and towers are drawn as if seen from above, with
a lit top and a shadow: a stone jail cell, a police car for Go to Jail, a
raised Start arrow, piles of coins.

**A new theme, Coast.** Dusk over a tropical coast: a violet sky going dark,
hot pink, warm white type, and launcher tiles in sunset orange, magenta and
sea turquoise. Right answers are turquoise and wrong ones coral.

**Names can have small letters.** The keyboard for a player's name, and for
naming a console in Nearby, typed capitals only. It has a Shift key now, and
starts each name with a capital and goes on in small letters, as a phone
does.

**Botany, Animals and Space: the question is no longer cut off.** After
every answer the counters above the question were cleared with a strip two
rows deeper than they are, which took the top edge off the question panel.
The strip now ends above the panel.

**Android: nothing under the system's buttons, and Back goes Home.** On a
phone held sideways the three navigation buttons and the accessibility
button sat over the right edge of the screen, on top of the launcher's A to
Z rail and a game's buttons. Braino now asks Android what it keeps of each
edge -- the buttons, the camera cutout -- and lays itself out in the rest.
Back, by button or swipe, now always goes Home; a quick press used to be
missed.

**Android: Wi-Fi on a device that is already connected, and one volume and
one brightness.** Found on a phone and on a tablet kept as a kiosk.
- **The Wi-Fi screen names the network the device is on**, and the scan
  marks it *Connected* instead of asking for its password. With location off
  -- the usual state of a kiosk -- Android hides Wi-Fi names from apps; Braino
  now reads the name from the device's saved networks, and puts the
  connected network in the list even when Android lists nothing else.
- **A failed join no longer leaves Braino offline.** Joining another network
  and failing used to leave Braino reporting "failed" for as long as it ran,
  with Android still connected: no Wi-Fi in the top bar and no clock sync
  until a restart. After a failure the device goes back to the network it
  was on, the half-joined network is not kept, and Braino follows Android's
  connection again. Android 7 also no longer has every other saved network
  switched off by a join.
- **Braino's volume is the device's media volume.** The slider sets
  Android's media volume, end to end, and the sound leaves at full scale;
  the two used to multiply, so the slider at the top on a tablet at a third
  was quiet. The volume keys now turn the media volume while Braino is in
  front, and Braino's slider follows them. At start the device's level stands.
- **Braino's brightness is the device's brightness**, where the install
  lets Braino change system settings (`build.ps1 -Install` grants it):
  Android's own slider and the lock screen agree with Braino's, and adaptive
  brightness is turned off so it cannot move under the slider. Without the
  permission Braino's window alone follows the slider, as before.

**A swipe turns the page on a touchscreen.** On Android, and on the PC
build with a mouse or a touchscreen, a quick swipe left goes to the next
page and a swipe right to the one before, as Next and Prev do -- on the
launcher and every other screen with a Prev and a Next: About, Scores, a
player's games list and the Wi-Fi lists. It is read along the line from Prev
to Next, so it is the player's left and right in portrait too. A tap still
taps, a slow drag or one up and down -- the letter rail, a scroll bar -- is
still a drag, and a screen without Prev and Next sees the finger exactly as
before. The ESP32 boards are unchanged.

**The community moved to r/vibeesp32.** The site, the README and the issue
links point there now; r/gume_braino is gone.

**The site shows Braino on Android.** The Experimental page has one card
for the Meta Portal+ and the Galaxy Tab A, with both turning from landscape
to portrait, and a new page tells how Braino came to them, with a
two-minute demo on each: the home screen, ten games being played, the lock
screen, the screen saver and the turn to portrait. It says what runs
there, not how to put it there: Android is not offered for download yet.
The devices poster shows all five devices, and the site's game count is now
counted from the registry rather than typed in ("40+" had been stale since
the catalogue reached 49).

**Updating no longer wipes the players.** Installing an update from the web
installer erased the whole board first -- every player, score, level, game
list, touch calibration and Wi-Fi network -- because the installer treats a
board it cannot talk to as a new one, and the page never asked it not to.
Now it asks: an *Erase device* box, unticked, and an update keeps everything,
as the page always said it did. The RG40XX V gets the same: beside the card
image, each release now carries an update -- `braino-rg40xxv-update.zip` and
`update-card.ps1` -- that replaces only the system on the card and leaves the
players' partition alone; the Install tab shows it first. The card update has
not yet been tried on a card.

**A card image for the Raspberry Pi Zero W and Zero WH.** The older Zero
has one 32-bit ARMv6 core, so the Zero 2 W's 64-bit image does not start on
it; it gets an image and a Braino program of its own (`host/rpizerow/`),
driving the television at 720p, which a 1080p or 4K set upscales. Built in
CI beside the Zero 2 W's. It boots on a Zero WH with its picture on a
television; Wi-Fi, phones, sound and controls are still to be tried there.

**Group games: phones as buzzers, on a Linux or Android console with an
HDMI socket.** A phone button beside the speaker on every screen shows a code a phone's
camera scans; the phone opens a page Braino serves, with no app to install,
and becomes a buzzer for the quiz on screen. Behind it are four group games
that take the whole screen: Pin drop (where on the world map), Draw and
guess, Bluff quiz and Spelling bee. Up to eight players, who can join late
and reconnect. It adds no request of its own: Braino answers phones in the room
and nothing leaves the room. On a tablet or a PC the page listens only once
the phone button is pressed and stops after ten minutes with no phone.
Phones join the network the console is on. Not on the ESP32 boards. The
group games have not yet been played on a tablet or a television. The phone page's script is checked on every pull
request (`tools/check_phone_page.py` draws every screen of it in Node), after
the Spelling bee stopped drawing on a phone because of a local named like the
page's translation helper.

**Stars are star-shaped.** The filled star -- Mirabble's centre square and
its winner, Ludo's safe squares, and every other game that draws one -- was
painted as a fan of triangles from its top point, which filled in the notches
between the arms and left a lumpy pentagon. It is filled from its centre now,
and its points are rounded rather than truncated, so the arms are even.

**Bigger launcher titles on an Android tablet held sideways.** On the Portal+
and the Galaxy Tab A the launcher's titles and subtitles are now sized for the
way the tablet is held, rather than for whichever way up is tighter, so in
landscape they are as large as the wide tiles allow. The icons stay their
usual size. The ESP32 boards and the RG40XX V are unchanged.

**The Braino! mark on a game's splash is smooth on a tablet.** The footer
under every game's splash drew the wordmark, its trade mark sign and the
copyright sign as one-bit blocks stretched with the game's canvas -- about
three real pixels square on the Galaxy Tab A, the one coarse thing on the
screen. On the Linux and Android builds they are now drawn from the mark's
artwork and the typeface at the panel's own resolution, the copyright the
height of the name beside it. The boards are unchanged: there the mask is
drawn one pixel to one and is the art.

**Vepoly: deals between players, borrowing to buy, and why a game ended.**
Two people at one console can now deal with each other: one makes an offer,
passes the console, and the other agrees, counters or says no. Landing on a
street you cannot quite afford now offers it anyway when the bank would lend
enough on your streets: take the loan and buy it on the same turn (the
computer does the same for a street that completes its pair). When a player
goes out the news says why -- what they owed, to whom, and how short they
were after every loan -- and the game's last card shows who won and why and
how everybody finished; an out player's token stays where it stopped,
crossed out. In a US or Indian time zone the streets are named for states,
each colour a pair of neighbours.

**Vepoly: deals with the computer, loans from the bank.** A game whose
streets were all sold was a game nobody could build in again: building needs
both streets of a colour, and nothing moved a street between players. Now,
on your turn, tap a computer's street and press **Deal** to buy it, sell it
one of yours, or swap, with money either way. The computer weighs the deal
-- more for a street that completes a pair, far more for one that breaks its
own -- and counters an offer that falls short; each new offer softens it a
little. How hard it bargains is a new lobby choice, *Deals: Easy, Fair or
Tough*: Easy takes the price on the second or third try, Tough wants about
double and stops haggling after four offers in a turn. The bank also lends:
**Loan** on one of your streets pays half its price, **Repay** costs that
and ten percent more, and a street with a loan collects no rent and cannot
be built on. When you owe more than you have, the bank now takes loans on
your streets instead of selling them. Loans and deals are for a game on one
console; a game across consoles has neither. A Vepoly game saved before this
starts afresh. The news under the players now wraps to three lines rather
than cutting the second half off.

**The d-pad's selector stands out in every theme.** On the Attaky Core the
ring round the selected control could come out the colour of what it sat on
or framed -- a header padlock, a button, a tile's icon. Its colour is now
measured by contrast against the ground outside it, the fill inside it and
the glyph beside it, and on a button or tile it is two pixels wide with a
keyline of a second tone inside, so it reads on any fill in every
theme; a host test holds every theme to it, and
`docs/theme-sheets/selector-rings.png` shows it.

**The console shows what it asked the internet.** System Info has a seventh
tab, *Traffic*: every request made once Wi-Fi is up -- each NTP time query
(the firmware's own probe and every answer lwIP's SNTP client gets), the
ip-api.com time-zone lookup and the daily update check -- with when, which
server, the HTTP status or why it failed, the size of the answer and what it
said: the offset, the newest version. The same answer from the same server
within a day is one row with a count. Kept in the console's own storage for
31 days, about 2 KB, oldest dropped first past 128 rows; never sent, and it
adds no request of its own. It keeps no reply body and nothing that
identifies the network or the person -- no IP address, no network name, no
place. About has a page for it after *What the radios do*, with the count
read from the log. The same on the ESP32 boards, the PC build and the
handhelds, since the requests are made by the same code on all of them.
On the PC build and the handhelds a stored value longer than about 2 KB used
to be cut in two when the settings file was read back, because each line went
through a fixed 4 KB buffer; the loader now reads a line whole. System Info's
tab strip measures its labels in the font it draws them in, so a narrow strip
shows "Mem" and "Net" whole there as well as on a board.

**A theme for players who see colour differently.** *Colour-safe*, the
twenty-fourth, is built from the Okabe-Ito colours: a right answer is a bright
bluish green and a wrong one a darker vermillion, the warning a pale yellow,
and the three launcher tiles a dark blue, a reddish purple and a light orange
-- each pair apart in lightness as well as hue, so they stay apart for
red-green (deuteranopia, protanopia) and blue-yellow (tritanopia) colour
vision. `tools/check_contrast.py` now puts this theme through a simulation of
each of the three and holds right and wrong 1.5 times apart in luminance in
every view, and `tools/gen_screens.py --themes` writes its sheet as each of
the three sees it, beside the ordinary one.

**Botany, the fifty-first game.** A whole course about plants, in sixteen
levels that build on each other, so that a player who climbs them all has met
every idea a young learner is expected to understand about plants: the parts
of a plant and what each does; what plants need and why; seeds and growing;
water's journey through the plant; photosynthesis and respiration in simple
words; flowers and pollination; fruits and seed dispersal; life cycles; plant
groups and how they differ; adaptations to habitats; food chains; the parts we
eat; plants in our lives; and amazing plants. 390 questions, 20 to 34 a level,
each answer followed by a line or two saying why, so a wrong answer still
teaches. The first level draws a plant in its own patch of sky and soil and
points an arrow at its flower, leaf, stem or root; three levels ask from
tables -- how 16 seeds travel, which group 16 plants are in, which part of 26
foods we eat -- and always offer the answer each is mistaken for: a potato is
offered as a root, and the answer is its stem. Like Space it is a
`Course::Ladder` over a `QuestionDeck`, each player's level kept between
visits, and `test/host/botany_course_test.cpp` holds every level's size,
checks that every question has an explanation and fits the screen in both
orientations, beside the picture too, and that the generated answers are
right.

**No more presses in a corner nobody touched.** On the 2.8-inch boards,
whose touch controller is read over pins of its own, a press was accepted
whenever the controller's pen line read low, even with no pressure behind
it -- and a line that dipped low with nothing on the glass read the
controller's idle position, which lands in a corner of the screen.
Recalibrating only moved the corner. Pressure now decides every press, as it
already did on the 3.2- and 4-inch boards; the pen line is used only to skip
reading the controller when it says nothing is there. Reported on an
ESP32-2432S028 (issue 262); not yet checked on that board.

**Documents for educators and reviewers.** A privacy policy
(`PRIVACY.md`) built only from a new audit of every flow of data off the
device (`docs/DATA-FLOWS.md`); a write-up of the learning research behind the
shared engine (`docs/RESEARCH.md`), with every citation checked against its
DOI; a self-assessed, intended alignment of each game to Common Core, NGSS,
C3 and the ISTE Standards for Students (`docs/STANDARDS-ALIGNMENT.md`); and a
checklist of what three education certification programs ask for
(`docs/CERTIFICATION.md`). The site gains two pages rendered from those
documents, *Learning design* and *Privacy*, linked from every page's
navigation and footer, and the README a "For educators" section. Nothing in
the firmware changed, and nothing has been applied for.

**The audio and battery probes show the colours the app does** (issue 269).
A board profile's `invertColours` says the panel needs inverting under the
driver it is built with, and the app applied it while `audiodiag` and
`batdiag` did not -- so on a board that sets it, a probe and the app each
looked right only under a different driver, which read as two programs
needing two drivers. Both probes now invert exactly as `Board::begin()` does.
No product image changes.

**A clock on the lock screen, six more screen savers, and fourteen more themes.**

- **The Pong saver with the clock no longer rubs out the battery's tip.** The
  right paddle ran in the column where the badge's terminal sat, and a paddle
  repaints only itself, so each pass up the edge took the tip with it. The
  badge now stands clear of the paddle's column.

- **Crossword, a new game.** A small crossword made fresh each time from
  177 everyday words, each asked by a short clue ("A pet that barks."). The
  player presses a word's squares -- or the clue, for the next word -- and
  spells it from a row of letter tiles under the grid; a right word turns
  green, a wrong one shows red and its letters go back. Eight levels, from
  two crossing words to a grid of seven, with extra tiles from level 4. It
  is a course: each player's level is kept and moves with their answers.

- **A word found in Word Search plays what it names.** For about a second,
  across the word's own letters, waves roll over SEA, a fish swims along
  FISH, a star twinkles in STAR, a rock drops into ROCK, a tree grows up
  through TREE, a robin flies along ROBIN whichever way it runs -- diagonals
  and backwards included -- and then the letters settle green as before.
  Every word in the list has a scene (22 kinds, and a passing light for the
  few no picture suits), drawn from shapes rather than images, and only the
  word's own cells are repainted while it plays.

- **Money counts notes as well as coins, in six currencies.** The first time
  it opens it asks which money the player uses -- the US dollar, the euro,
  the Japanese yen, the British pound, the Chinese yuan or the Indian rupee
  -- and every question after is asked in it; a chip at the top changes it.
  Every coin and note is drawn in the colour it has in circulation, two-tone
  and holed coins included, as plain cards and discs with their value rather
  than copies of any design. Notes arrive at level 4, change is paid with a
  note, and the fewest-pieces level uses notes too. The level is the
  player's, the same in every currency.

- **Every game opens on a splash**: its launcher icon, twice the size, on its
  tile's colour, with its name and its one-line description, and a bar that
  fills for a second and a half before the game starts, over the Braino!™
  mark and the copyright line. A tap starts it at once. It is drawn from what each game already declares, so every game has
  one and a new game cannot be added without one being looked at.

- **The clocks are drawn at the panel's own resolution** on the PC build, the
  RG40XX V and Android. Their figures and hands were filled a logical pixel
  at a time, which at twice the layout came out as 2x2 steps; they now go
  through `PanelArt::drawCapsules`, as the mark goes through `drawLogo`. A
  board declines and draws as before.
- **The flip clock is drawn in lines, like the Braino mark**: each card an
  outline, its hinge a short notch at each side, each figure one even line.
  No fills, no shading. It still folds as it turns.
- **The Analog clock is a numbered dial**, light on dark: every hour in the
  flip clock's line figures, a dot a minute, plain hands with round ends and
  a fine amber seconds hand that sweeps rather than ticks.
- **The mark is on top and things are evenly spaced.** The lock screen reads
  mark, clock, "Locked", button, with the same gap above and between them;
  the clock savers are mark, clock, date the same way; Pong + clock has the
  mark at the top and the clock along the bottom.

- **Settings → Power shows the chosen saver playing**, in a window beside
  *Idle after*; its left half steps back through the savers, its right half
  on. The sleep delay and *Hold unlock* moved into the left column for it.
- **The flip clock has a card per digit**, as a real one does: 08:21:45 is
  six cards in three pairs, the hours with their leading zero, and only a
  digit that changes turns. It was a card per pair, so the tens flipped with
  every change of the units and a single-digit hour sat alone on a wide card.
- **A flip card now turns**: the old upper leaf folds down onto the hinge in
  four pictures, then the new lower leaf falls in four more. It was the top
  half changing 110ms before the bottom, which nobody could see.
- **The flip clock is centred as a group**, AM/PM card included; it hung off
  the right of the three cards and read as pushed right of the mark below.
- **The clock is sized from the mark, not the panel**, on the lock screen
  and every saver: the whole badge wherever it fits (a lock-screen clock gives
  up height for it), and the clock then no wider than twice the mark on the
  lock screen and 2.75 times on the Flip saver; the digital figures about two
  thirds of the mark's height, the analog face one and a half marks across.
  Sized from the panel, a six-card clock made the brand a footnote.
  The battery badge follows the charger while the lock is up.
- **Android: the charging bolt goes when the cable comes out.** The battery
  badge took "plugged" from sysfs, and a Galaxy Tab A's `usb/online` stays 1
  after unplugging, so the bolt stayed on a discharging battery. Android's own
  battery broadcast now decides, read in-process and sent nowhere.
- **Every saver shows the whole mark**, brain and name, never the wordmark
  alone. Below ten pixels the AM/PM card says AM or PM in the UI font,
  because drawn letters that small came out as two bars.

- **The lock screen opens with a flip clock** -- hours, minutes and seconds
  on three cards with a hinge, the upper leaf turning a moment before the
  lower -- and the mark sits under it, lower than it was. The figures are
  drawn, not typeset: a geometric face stroked as with a broad nib, full
  weight upright and finer across, so it is the same on a 2.8-inch board, a
  4-inch one, a handheld and a tablet.
- **Seven screen savers**, chosen in Settings -> Power beside *Idle after*,
  or with the console's `saver_style`: Pong with a flip clock across the top
  (the default), Pong alone, a large flip clock, an analog clock, a digital
  clock whose colour changes each minute, the wordmark bouncing off the
  edges, and a field of stars. The still ones move a few pixels every few
  minutes so that nothing stands on the same pixels all night.
- **Fourteen new themes**, twenty-three in all: Ocean, Forest, Aurora, Mocha,
  Slate, Plum, Ember and Neon among the dark ones; Sunset, Candy, Rose,
  Arctic, Mint and Sand among the light. Every one passes the contrast check.

**Every theme now draws the system screens in its own colours.** Photographed
off the PC build's own frames in every theme, which showed what the mock-ups
could not:

- The accent was never switched with the theme, so every theme's primary
  buttons, sliders, scroll bars and launcher letters were Dark's blue.
- Tabs lost their corners -- the outline stopped short of each rounded corner,
  which on Classic and High Contrast read as missing pixels -- were rounded
  on the square themes, and did not join their page. They are redrawn whole,
  and System Info's tabs share the strip by label so "Network" is no longer
  cut to "Networ".
- The gear was outlined teeth on a ring, slightly lopsided at every size, and
  read as a dotted cookie; it is a solid wheel with eight teeth now.
- The sync tick, the Wi-Fi fan, the battery and the notices took black or a
  fixed grey whatever they sat on, and vanished on Classic, Silver and
  Pocket; each takes the ink its ground can carry now. A button's shadow is
  the theme's ground darkened rather than black.
- OK, DEL, Add, Remove and Sync were one green and one red typed into six
  screens, with the theme's text on top; they are the theme's own panel
  taken towards its green or red, labelled in the ink that reads there.
- Chess's and Go's lobby chips put their value's text cell through the
  chip's own outline; they are one shared chip now, tall enough to hold both
  lines.

**The launcher lists the games A to Z, with a rail of letters to find them.**
With 49 games, finding one meant pressing Next page after page. Now the games
run A to Z, and a rail down the right of the grid has a stop for each first
letter there is: press one, or scrub a finger down the rail, and the launcher
turns to that letter's page, with the letters on the page up now lit. The
rail is built from the titles every time it is drawn, so a new game adds its
letter and a hidden one takes it away. The last stop is a small computer: the
system apps -- About, Nearby, Profiles, Scores, Settings, System Info and
Wi-Fi -- come after the games on a page of their own instead of About being
the first tile. Each stop is drawn as a button, so the arrow keys on the
Attaky Core and the Anbernic reach the rail like everything else. A host test
covers the rail's arithmetic.

**Consoles in a room are easier to tell apart.** Several consoles coming
into range at once raise one notice -- "0BE1, 7E09 and 2 more are nearby",
by the owner's name for any that have one -- five seconds after the first,
instead of a notice each; pressing it opens Nearby at the first of them,
where the administrator names consoles. While the beacon is on, the
launcher shows this console's own tag beside the Bluetooth rune, in its
header, so people can tell each other their numbers. And in portrait the page number no longer comes back on top
of a notice between Prev and Next: the two share one slot, and a notice
coming or going repaints that slot alone.

**A notice no longer covers anything, and an invitation can be answered
from it.** A notice (a newer version, a battery warning, Nearby news) used
to lie along the bottom of the screen, over whatever a game had there. Now
it takes the title's place in the top bar, with Home, the padlock, the
speaker and the status icons where they always are; on the launcher it sits
in the header's empty space in landscape and between Prev and Next in
portrait. Pressing "ANNA wants to play Chess", there or on
the bottom strip, now asks "Play Chess?": Not now puts it away, Join opens
Chess already playing ANNA's console, with no lobby to find it in. Every
game across consoles takes the join.

**On Android the brightness slider is the screen's brightness.** It used to
dim the picture on top of Android's own brightness, which drifts, so the
Portal+ came back dim after a while with the slider still at the top. The
slider now sets the screen's brightness itself while Braino is in front.
**System apps are the admin's to give.** Settings, Wi-Fi and System Info
were already the admin's alone; now About, Nearby, Profiles and Scores are
hidden from every other player too, until the admin ticks them for that
player in Profiles, where they sit at the end of the player's games list. A
player still changes who is playing by tapping their name in the launcher's
header.

**One text size on the launcher, whichever way up.** The sizes are chosen
against the tiles of both orientations, so on the Portal+ the names no
longer jump between large in landscape and small in portrait, and an icon is
doubled only beside the larger writing. Portrait is 3x3 on the 4-inch board,
and 2x2 on a 240px panel and on the Android tablets. Every tile's second line now ends with a
full stop.

**Odd One Out has two modes: Timed and Practice.** It opens on the choice,
with the one the player chose last filled in, so carrying on is one tap.
*Timed* is the game as it was -- the reaction clock, the run that five wrong
in a row ends, the ranking against the other players -- and after each right
answer it now shows, for a moment, two bars: this answer's time and the
player's fastest at that level, each in seconds, and how far apart they
are: "0.4 s behind your fastest", or "New fastest! 0.3 s faster", with the
gap drawn as its own stretch of the longer bar. The fastest per level is kept for each player. *Practice* is the
same grids with no clock at all: no time shown or kept, no run to end, and a
Next button for when the player is ready. Both move the player's level, which
counts right answers and never speed.

**Word Search is a new game, and the 44th: find every word hidden in the
letters.** Drag from a word's first letter to its last, or tap one end and
then the other -- which is also how a console with keys plays it. Eight
levels grow the grid from 5x6 to 8x10 and add the ways a word can run:
across, then down, the two slants, backwards and upwards, and finally all
eight. A line that is not a word flashes red; Hint lights the first letter
of a word still to find. A puzzle found with at most one slip counts
towards the level, and each player's level is kept. Every puzzle is built
on the console from a list of 159 words a young player can name, and a
host test builds 24,000 of them to prove each word reads exactly once and
that the filler letters never spell anything unkind. It plays upright as well as on
its side: turned, the grid sits on top and the words go in two columns
beside Hint, and a device pivoted mid-puzzle redraws the same puzzle.

**The launcher's writing stays one size as the pages turn.** On a large
landscape panel the text size was chosen page by page -- double size only
if every label on that page fitted -- so one page with a long subtitle drew
small and the next drew large. Each size is now chosen once for the whole
launcher, and titles and subtitles are chosen apart, since the subtitles are
the long ones: on the Portal+ every name is large and every subtitle the
same smaller size. The log names the app that held a size down, once per
layout.

**Every launcher tile's second line starts with a capital.** "Times tables",
"Read clocks", "Best & worst": the line under each game's and system
app's name was written in lower case, which read as a fragment under a
capitalised title.

**Sign ABC: the American Sign Language hand alphabet.** A new game, the 42nd,
and a course rather than a quiz, because most players will never have seen a
sign: a quiz about something nobody has shown you is a test, not a lesson.
Seven lessons of four letters (Y-Z is two), in alphabetical order. Each first
teaches its new hands one at a time, big, beside the letter, then asks six
questions -- a hand, which letter? and a letter, which hand? -- with two from
earlier lessons from the second lesson on. Five right opens the next lesson;
fewer offers the cards again or another try. Practice, open after the first
lesson, quizzes every letter learnt so far without end. The hands are line
art in the theme's own ink, and J and Z -- the two letters signed by moving
the hand -- carry the motion as an arrow and say so in words. Wrong answers
are only ever hands the player has been taught, and more often the ones that
look alike (the six fists A E M N S T, the raised fingers of K R U V, the
sideways pointers G H P Q, and C/O, D/Z, I/J) as mastery grows; the letters a
player misses come back sooner, through the same spaced repetition the flag
games use. Lesson progress is kept per player. The artwork is WPClipart's public-domain set,
added to the map-n-flag library as `mnf_sign()`; it costs about 52 KB of
flash. `Ui::drawCountryImageTintedScaled()` is new, for drawing a recoloured
image at 2x, and the launcher icons' shared helpers moved to
`LauncherIconArt.cpp` so `LauncherIcons.cpp` stays under the size the
modularity rule allows.
**Mancala, the forty-fifth game.** Kalah on a walnut tray: two rows of six
pits, four seeds in each, a store at either end, against the computer at Easy
or Hard, for two passing one console, or against another console in the room
over the existing nearby service -- the sixth game that can. A move on the
air is one pit in the turn fields every nearby game already uses, so nothing
new is transmitted; each console draws itself at the bottom and sows the
other's move live, and plies count every move so that an extra turn is two
in a row rather than a move that went missing. A move is sown one seed at a time --
a cyan ring follows each seed and the line between the rows counts down the
seeds still in hand -- because counting round the board is the skill, and
seeing where a pit's seeds end is the first step to planning a move. Last
seed in your own store goes again; last seed in an empty pit of your own,
with seeds opposite, captures them. The rules and the computer are pure C++
(`MancalaRules`), checked by `test/host/mancala_rules_test.cpp` against
hand-built positions and thousands of played games: Hard looks five moves
ahead in at most 2,708 positions, a few milliseconds, and wins 396 of 400
against a random player. Each pit repaints alone as a seed lands; a full
repaint is only for entering, New, or changing mode.

`Board::compareVersions()` sorts a pre-release before the release of the same
number, so a console on this build is correctly told that nothing newer
exists rather than being nagged all cycle to install a version it is ahead of.

**Pencil Math: the written methods, on squared paper.** The catalogue is 41.
Adding, taking away, times and dividing are worked out the way they are in an
exercise book -- one digit to a box, on a sheet of squares in the theme's own
paper and ink -- and every step of the method is a box of its own that is
checked before the sum goes on. The 1 carried over the tens is written, and
checked, before the tens are added. A borrow strikes the lending digit through
and writes its new value over it; a 0 crossed on the way becomes 9; the column
that took the ten shows a small 1. Long multiplication asks for the 0 under the
ones before multiplying by the tens, and short division carries what is left
over into the corner of the next box of the dividend. A screen that only
checked the answer would never notice a player who has the answer and not the
method, so a sum earns a star -- and counts towards the level -- only when every
box went in right first time.

Four tracks, each a course of its own and each starting from one digit: six
levels of adding, seven of taking away, seven of times up to three digits by
two, seven of dividing up to four digits with remainders and a 0 in the answer.
The first three levels of each are taught: a sum is worked through first, box
by box, with the boxes each step comes from lit and the working read out on the
strip, and then the player works sums with the question for each box on the
screen. From level four the player works every box unprompted and Hint gives
the question and lights the sources. A wrong digit shows in red and may be
tried again; a second miss writes it in, with the working, and a tap carries
on. The box waiting for a digit blinks, with a caret along its foot like a
text field's, so a young player always knows where the next number goes.

A shorter number gets 0s in front, drawn in the muted ink -- 8 + 6 is set out
as 08 + 06, 47 - 5 as 47 - 05, 16 x 9 as 016 x 9 -- so the column a carry goes
into is an ordinary column, 0 + 0 + the carried 1, and never a special case
to be told about. Where a carry or a borrow goes is shown, not only said: on
the taught levels, in a worked example and on Hint, the carry flashes in the
box it is about to be written in, and what a division leaves over flashes in
the corner of the next digit; at every level, the ten a borrow brings flashes
into the corner of the column that needed it once the borrow is written. And
the commonest slip of all -- writing the 1 of 14 where the 4 goes -- is
explained rather than marked wrong on a taught level: "14 has two digits, and
a box holds one." A column that makes ten or more says "one digit to a box"
before it is answered.

It plays upright as well as on its side, and turning the device in the
middle of a sum redraws the same sum the other way up. A digit entered repaints
the two or three boxes it changed, not the paper.

**Circuits is a new game, and the 43rd: build a circuit, then switch it on.**
A half-built circuit, a tray of parts and a Power button. The player fills
the sockets and powers it, and the circuit is worked out, not compared with
an answer -- bulbs glow bright or dim, live wires light, a short shows red --
so any design that does the job is right, and one that does not is told why.
Twelve levels take the ideas in the order they are taught: a closed loop, the
gap that matters, conductors and insulators, a switch, a bulb (and the short
circuit without one), bulbs on one path and on two, cells in a row, a switch
for one path, resistors, Ohm's law on an ammeter, and resistors side by side.
It is a course like the others: each player's level is kept, only the first
time the power goes on moves it, and after three tries the course shows one
way. The arithmetic and every puzzle are pure C++ with a host test that
builds every circuit each tray allows.
**A security review of what the console takes from a network, and what was
closed.** None of it needed a console to be in somebody's hands; all of it
needed the attacker to run, or sit on, the network a console had joined.

- **The update notice shows a version number and nothing else.** The
  manifest is fetched without checking the server's certificate, on the
  stated ground that a false answer can only be wrong about a number. It
  could be wrong about more: the value was any 23 characters, it compared
  newer than every release if it began with a large enough number, and it
  was drawn as written in the notice strip and on About. A value is now
  taken only if it is a release version, `a.b.c` in digits, and one stored
  by an earlier build that is not is forgotten at start.
- **The timezone lookup reads its answer into fifteen bytes.** It is plain
  HTTP, and the reply went into a heap `String` for as long as the far end
  kept sending. A reply that does not state its length, or states more than
  a number needs, is refused; the whole line has to be the number.
- **A reply has one deadline.** Both HTTP replies were read with a wait of up
  to a second for *each* byte, inside a watchdog pause, so a reply dripped
  out slowly held the console frozen for minutes. The body now has four
  seconds in all. The status line and headers are read by the HTTP library
  before that and still have only a timeout between bytes.
- **Only the server that was asked sets the clock.** The direct NTP query
  took the first 48 bytes anybody sent to its port as the time, and one
  short stray datagram left unread cost the whole wait. A reply is now taken
  only from the address and port that were asked, has to be a server's
  answer (mode 4, stratum 1 to 15), and anything else is thrown away while
  the wait goes on. The query itself is unchanged.
- **On Linux**, a reply past 16 KB stops the transfer, and `nvs.txt` is
  written readable by its owner only: on a desktop its sealed Wi-Fi password
  opens with a key every local account can derive.
- **The installer page loads the Install button's code at one exact
  version** (`INSTALLER_SCRIPT` in `tools/gen_site.py`) instead of "the
  newest 10.x", which put any release published to npm in front of every
  visitor, with Web Serial, unread.
- **CI.** A pull request's branch name and a release's tag name were written
  into shell scripts as text, where `$(...)` in a name is run; both now
  arrive through the environment, and the tag's shape is checked. `ci.yml`
  states a read-only token instead of inheriting the repository's default.
- `tools/fetch_release_firmware.py` refuses a release asset whose board part
  is not a plain word, since that part becomes a directory on the site.

**The Attaky Core is a product, like every other board.** Its firmware is on
Attaky's own firmware store, so it is no longer built and held back:
`[env:app_attaky_core]` is `custom_env_kind = product`, every release
attaches its image, the web installer offers it beside the ESP32 boards, and
its update check reads the manifest's newest release as every board's does.
It drops `-D GUME_EXPERIMENTAL=1`, which made it read only its own line. The
`experimental` kind stays, for the next board that needs one.

**Braino runs on the Meta Portal+ (experimental).** `host/android/` builds
the same host program -- `src/` unchanged -- into an APK whose only code is
`libbraino.so`, run by the system's own `NativeActivity`, and whose manifest
makes it the device's home screen. The Portal's bootloader takes only
Meta-signed images, so an APK is the one way on; as the home activity it is
still what the device boots into. The panel lays out at 480x270 (UI scale 4
on 1920x1080, the largest whole scale that leaves the game's canvas, which
the owner chose over a smaller one with a 3x3 portrait launcher), and libcurl is built HTTP-only, so the update
check (HTTPS) does not run there. The Wi-Fi network and the admin PIN are
sealed with a key kept in the app's private storage, since an app can read
no processor serial. Built with `host/android/build.ps1`; see
`host/android/CLAUDE.md`.

**And on a Samsung Galaxy Tab A 8.0 (SM-T350, experimental)** -- 32-bit,
Android 7.1, with a battery. `build.ps1` gains `-Serial`, to pick the device.
Gravity is turned by the display's rotation before a pose is decided, so a
tablet that is portrait by nature stands the launcher up the right way, and
the tablet's fuel gauge reads into the battery badge. The tablet is made Braino's alone the same way as the
Portal: Braino as home, the stock apps removed for its user, the status bar
hidden and the swipe lock screen off.

**A charger shows where the system says so.** Where the platform is told a
charger is connected -- a handheld's or a tablet's power-supply driver -- the
battery badge puts a small bolt beside the percentage, in the same width, and
the "Battery low" notice stands down while it charges. ESP32 boards have no
charge-status line and are unchanged: nothing infers a charger from the cell
voltage. And where the Bluetooth radio cannot start at all,
Nearby and System Info now say "Bluetooth unavailable" instead of "Radio
starting".

**One Android APK for every device.** The same `braino.apk` now installs on
the Portal+ and the Galaxy Tab A, and on any Android 7.0 or newer on 64-bit
or 32-bit ARM. It carries both processors' code and Android installs the one
it needs; sound is OpenSL ES, which every version has; and whether a battery
is fitted is asked when Braino starts, so the tablet shows its battery and
the Portal shows none, from one build. `build.ps1 -Install` installs on
every device on `adb`. Both
devices also had the background services Braino does not need removed for
their user -- Meta's analytics, Samsung's diagnostics, push and update
agents and their like -- in the same reversible way as their apps. And the
beacon now comes on at boot on the Tab A: Android is still switching
Bluetooth on when Braino starts, and Braino gave up after 5 seconds where
the tablet takes about 9; it now waits for Android rather than asking again.

**Sleep on Android switches the screen off.** An asleep Braino used to draw
black under a lit screen on a device that never slept, because an app may not
turn the backlight off and the window held the screen on. On the Galaxy Tab A
that cost about 80 mA over Android's own screen-off. Now the screen is handed
back to Android while Braino sleeps, and Android switches it off as it would
for any idle app. The power button wakes the tablet and a tap wakes the
Portal+, straight to Braino's own hold-to-unlock; a Nearby poke turns the
screen back on by itself. The tablet's Home button is now BOOT, as Back
already was: it wakes a sleeping Braino and goes Home from a waking one.
Android's "Stay awake" developer option still keeps the screen on while
charging. The activity is now `BrainoActivity`, so a device set up earlier
needs `set-home-activity` run again (see `host/android/CLAUDE.md`).

**Nearby play on Android.** The Galaxy Tab A and the Portal+ now advertise
the beacon and hear other consoles through Android's own Bluetooth stack, in
place of the raw HCI socket Android refuses an app. The Portal's Android does
not declare Bluetooth LE, which leaves every app's advertiser and scanner
without a service behind them, so there Braino binds to the stack's GATT
service itself and makes the same calls. The advertisement is the
beacon's own bytes: the manufacturer block is handed to Android as it is, and
the `Braino-<id>` name, which Android sends only as the device's Bluetooth
name, is lent to the beacon while it is on and given back when it stops.
Android's callbacks need a Java object, so the APK gains one small class,
built by `build.ps1` with `javac` and `d8`; still no Gradle.

The firmware's own source list is now `host/cmake/BrainoSources.cmake`,
shared by every host build, and the boot splash no longer needs SDL.

**Auto-rotate, where the device knows which way up it is.** A new
platform interface, `DevicePose`, says how a device with a motion sensor is
being held. The ESP32 boards have none and are unchanged. Where there is one
-- the Android build -- Settings' orientation button gains a fifth position,
**Auto**, which is the default: the layout and the half turn follow the
device, so the launcher and the system screens stand up in portrait and
everything turns over with a half turn. Games stay landscape in portrait. A
pose counts once it has held for half a second. `Board.cpp`'s layout and flip
accessors moved to `BoardDisplay.cpp` first, the file having passed 600
lines.

**Settings, Wi-Fi and System Info are the admin's alone.** A player who is
not the admin no longer sees them: no tile in the launcher, and no gear in the
launcher's header, the top bar or the d-pad's selector. Signing in as the
admin brings them back. Every route into one of them now comes through
`launch()`, which refuses it for anyone else, and waking from an idle that
ended an admin session goes Home instead of back into one of them. Until now
Settings was readable by every player and writable only by the admin; that
was a deliberate choice, and the owner has reversed it (`docs/IDEAS.md`
9.2). Mute stays open to everyone.

**The launcher header packs itself.** Its badges were placed at fixed
offsets sized for a battery, a Bluetooth rune and a gear, so a board without
a battery, a radio switched off or a player who is not the admin left holes
across the row. The status group -- the clock with its sync check and the
gear on top, the rune, padlock, speaker, Wi-Fi and battery beneath -- is now
packed from the right edge out of only what is there, the same in both
orientations, and the hairline that divides it from the mark and the
player's name is drawn in portrait as well as landscape. The top bar closes
up where the gear was, too.
**Mosaic, the 46th game.** A tile-drafting game for two: against the
computer, passing one console, or against another console in the room over
Bluetooth. Five plates of tiles in five bright colours
sit on the table; tap a colour and you take every tile of it, while the rest
of the plate slides to the middle. Put them on one of your five rows: a full
row sends one tile to its place on your wall at the end of the round, and a
tile scores more the more tiles it touches. What does not fit falls to the
floor and costs points. The game ends after the round in which somebody
fills a whole row of their wall, with bonuses for full rows, full columns
and every tile of a colour.

- **What a tap will do is shown before it is done.** Picking up tiles rings
  them on their plate, outlines every row that can take them, and shows them
  faded in the slots they would fill; a row that cannot take them says why
  (*That wall row has red already*).
- **Every colour has its own shape** -- a diamond, a sun, a cross, a ring and
  four dots -- so a player who cannot tell two of the hues apart can still
  tell the tiles apart.
- **The computer plays at a pace a young player can follow**: a moment's
  thought, its take ringed on the plate, then the move. The end of a round is
  watched a row at a time, each tile ringed on the wall as it lands and its
  points told beside the board.
- The rules are pure C++ and host-tested (`test/host/mosaic_rules_test.cpp`):
  every tile accounted for after every move of 4,500 seeded games, the
  computer only ever playing legal moves, and the computer beating a random
  player in 400 games out of 400.
- **Across consoles it is the nearby service's ordinary two-player turn**,
  with nothing new on the air. The tiles are never sent: both consoles fill
  the bag from the session and their two tags and deal the same plates every
  round. A move is which tiles were taken and the row they went to, and every
  move received is played only if it is legal on the console that receives
  it. The lobby lists the consoles in the room, a quiet console pauses the
  game with the same card every nearby game shows, End game is asked twice,
  and the game is kept in the console's own storage like Chess and Go.
- Fixed 320x240 landscape canvas; a move repaints three or four of the
  table's twelve regions rather than the screen. A game under way is kept if
  Home is pressed by mistake, and *Carry on?* brings it back.
**Mirabble, a crossword game with letter tiles -- one console, the computer,
or a console nearby.** The 47th game. Tap a tile on the rack, tap a square;
Play says what the word will score before it is pressed, a tile laid this
turn goes back with a tap, and Undo takes them all back. The 11x11 board,
its bonus squares and the 82 tiles with their values are Braino's own. All
seven tiles in one turn is a Mirabble, worth 30 more. The console knows
80,368 words: every word of two to eight letters in ENABLE, the
public-domain word-game list, front-coded into 183 KB by
`tools/gen_mirabble_words.py`. A word it does not know -- a typo, or one
longer than eight letters -- is not refused: the news line names it ("SUEZ
not a word"), and Play asks "Play it anyway?" first. A play that breaks a
rule says which one ("Gap in the word", "Touch a word", "Cover the star").
The computer plays only words it knows, from a
search spread across frames, at a level the player picks with the Level chip
beside *Play the computer*. Easy is for the youngest players: it plays only
from a list of about a thousand everyday words of up to five letters (CAT,
TAIL, APPLE), every word its play makes has to be on that list, and it aims
for a small score -- never QI or ZA, never a seven-tile bonus. Medium plays up
to seven letters from the whole list and aims higher; Hard reads the whole
list and plays the best it finds. On the same positions Easy averaged 7
points a word, Medium 20 and Hard 30. Across consoles a turn is one ply per tile -- its letter and
its square -- then one that says it is complete; the racks never go on the
air, because both consoles deal the same bag from the table's seed and refuse
any tile the other player does not hold. Their tiles appear on the board as
they arrive. The rules, the word list and the computer are pure C++, tested
by `test/host/mirabble_rules_test.cpp`: every word of the list found and
every one-letter neighbour judged as the source judges it, the scoring of
hand-worked boards (crossing words, a bonus counted only on the turn it is
covered, double and triple letters and words, a Mirabble), the three levels
against each other, and 40 computer
games replayed through the wire encoding onto a second copy, which has to
agree after every turn. Its first list was 1,800 words written by hand, and
CLUE, GLUE, TRUE and SUE were not on it.
**Vepoly, the forty-eighth game: buy streets, collect rent, build
houses.** A property-trading board game of its own on a ring of 24
squares -- sixteen streets in eight colours, two Lucky squares, two Tolls
that fill a pot for whoever lands on Rest Stop, and Jail. Two to four play on
one console, each seat a player or the computer, or two consoles play each
other over Bluetooth. Owning both streets of a colour doubles its rent and
lets you build three houses and then a tower; a Short game ends after 15
rounds with the richest player winning, a Long one when one player is left.
Tap any square for its card. Across consoles only each player's choice goes
on the air -- roll, buy, pass, build, pay the fine, end the turn -- and both
consoles work out the dice, the cards and the money from the shared seed;
`test/host/micropoly_rules_test.cpp` plays 4,000 games and a twin fed through
that encoding.
**Spanish, the forty-ninth game.** First words of Spanish at an elementary
school level, both ways round: the Spanish word, pick what it means; the
English, pick the Spanish. Ten levels, one topic each -- hello and goodbye,
numbers to ten, colors, animals, family, food, the body, school and home, the
days of the week -- and then all of them mixed, 91 words in all. The nouns
carry their article, and the wrong answers are the other words of the same
topic. Every answer is followed by the pair and a line of grammar for the
topic. It is a course like Space: each player's level is kept, and every word
comes up both ways before any repeats.

The panel's fonts are ASCII, so the accents are drawn: each word is folded to
its plain letters and a list of marks, and the acute, the tilde and the
diaeresis are drawn over the letter the panel actually put down, measured
rather than guessed. `test/host/spanish_course_test.cpp` refuses a word that
cannot be folded, so a capital accented letter or an inverted question mark
cannot reach the panel as a stray glyph.

**Human Body, the fifty-second game.** A whole course in how the body works:
325 questions over twelve levels, each building on the last -- the senses;
what the organs do; where they are; the bones by name; what bones do and
the four kinds of bone; muscles, joints and how a move happens; breathing;
the heart and blood; food and teeth; the brain and nerves, and how seeing,
hearing and touch reach it; skin, hair and growing; and staying healthy.
A body outline, drawn from shapes in the theme's colours, stands beside
every question, with a sixteen-bone skeleton inside it on the bones levels
and for any bone or joint. Where-is-it questions light a part to name; job
questions ask what a part is for and which part does a job; step questions
put the journeys of air, blood, food, light, sound and a touch in order,
both ways round. The wrong answers are the real mix-ups, and every answer,
right or wrong, is followed by a line saying why. It is a course like
Space, and `test/host/humanbody_course_test.cpp` holds every level to at
least twenty questions, every question to an explanation, and every
generated answer to being right.

**Animals, the fifty-third game.** How animals live, as a whole course of
fourteen levels and 366 questions, each level building on the last: the six
groups and which one an animal is in; babies and how parents care for them;
body parts and their jobs; what makes a group a group, and the tricky ones --
whale, bat, penguin, platypus; how animals move and breathe; what they eat;
their senses; homes and habitats; fitting in -- camouflage, hibernation,
migration, keeping warm and cool; food chains and webs; the life cycles of
the frog, the butterfly and the chicken; how animals talk to each other;
keeping animals safe -- endangered, extinct, and how to help; and a level of
amazing animals. Every level holds 20 to 40 questions, so none comes round
again quickly. Four of the levels are made from
tables of animals, one question per animal, so a player meets every one.
The wrong answers are the real mix-ups -- a whale offered as a fish, a bat
as a bird, a frog as a reptile -- and never a second right answer: a
duckling is a chick too, so "Chick" is never offered wrong for a bird, and a
polar bear is never the wrong answer to "lives in the ocean".
Every answer, right or wrong, is followed by one sentence saying why, so a
wrong answer still teaches. `test/host/animals_course_test.cpp` checks all of
it for every question and many seeds: the mix-ups, that every question has
its explanation, and that every level holds 20 to 40 questions. It is Space's screen, and a course like it: each player's level is
kept, and every question of a level comes up before any repeats.

**System Info names the theme on screen.** Its Theme row knew only Light
and Dark, from before there were twenty-four themes, so with Sand chosen it
said Dark. It now gives the theme's name, as Settings does.

**A spike: can the console run WebAssembly apps?** Two diagnostic
environments, `wasmspike` and `wasmspike_e32r40t`, embed the wasm3
interpreter and run `.wasm` apps from `SD:/apps` (or the data partition,
filled over the cable by `tools/wasm_bench.py`) through the serial console's
`wasm` command, with a small drawing, input and timing API so the drawing is
native. A purpose-built stress app (`wasm/stress/`) logs frame rate, frame
time, heap, memory and load time per workload. It ran on an E32R40T, from
its SD card and from flash, and on the PC build. The API then grew by what
the built-in games use -- storage, scores, sound, the light and the nearby
calls -- and a two-console game written as an app (`wasm/duel/`) played
itself across two PC consoles and then across two boards over Bluetooth,
the 4-inch with Wi-Fi up, once the console stopped its Wi-Fi station while
an app ran and freed the file after compiling it. In those images every
app on the card or in flash is a tile of its own, among the games A to Z,
with a card mark on the card's; the card is looked at in the background
while the launcher is up, and a card put in says "Reading the card" and then
how many games it brought. The launcher header shows whether a card
answered. The report also measured where the console's RAM
went: every screen was held for the life of the device, 39 KB of it, which
the games' and the screens' arenas above now share out. What the product
images took from the spike is the card-game entries above. The measurements
and the recommendation are in `docs/WASM_SPIKE.md`.

**The Raspberry Pi Zero W's image builds on GitHub.** Its `build.sh`,
`post-build.sh` and `post-image.sh` were in git without the executable bit,
so the workflow that builds both Pi images stopped at "Permission denied" for
the Zero W alone. Every script that is run directly is executable in git now
-- the muOS launcher and packer, the game maker's two shell scripts, the six
`wasm/*/build.sh` and the Python tools that start with `#!` -- and
`tools/check_scripts.py` fails on one that is not: a `#!` file under
`host/`, `tools/` or `wasm/`, a command a workflow runs, a Buildroot
post-build or post-image script, or a program in an image overlay.

**A Raspberry Pi card can be updated and keep its players.** Writing the
card image again was the only way to a newer Braino on a Pi, and it laid an
empty `BRAINODATA` over the players, their scores and levels, the settings
and the saved Wi-Fi. Each `card-rpi-v<version>` release now carries an
update per board, `braino-rpizero2w-update.zip` and
`braino-rpizerow-update.zip` with their `.sha256`: the card's boot and
system partitions, taken byte for byte out of the image that answered in
QEMU (`tools/pack_pi_update.py`), and a list saying which board, which
version, and where each partition starts and ends. `update-card.ps1`, beside
them, writes those two partitions from Windows and never the third. It
checks the update against its checksum, refuses a card that is not a Braino
Pi card, is the other board's or is laid out differently, reads both
partitions back, and reads `BRAINODATA` before and after to show it did not
change; it was tested on a small made-up card with a marker file in its
data partition, which survived. On Linux and macOS the two parts are
written with `dd`; the Install tab has the commands. Because an update can
only go over a card laid out the same way, `tools/check_release_gate.py` now
holds the boot partition at 64 MB from 4 MB and the system at 320 MB, and
checks that the Pi workflow packs the update after the QEMU boot and the
release checks it before publishing. The Install tab, the README and both
Pi READMEs also say what a Pi needs to be set up and played, since it has no
buttons: the television's remote over HDMI-CEC, a USB keyboard or a USB
gamepad to set it up and join Wi-Fi, and after that a phone on the same
network as well.

## 5.14.0 — 2026-11-20

**Turning the launcher's page leaves nothing of the page before.** On page
3, Cinnamon's highlighted pad left the bottom of its white ring on the tile
that took its place, and every tile lost the four corner pixels of its
outline whenever the page turned, on every board. A page turn repaints only
the inside of each tile, and Cinnamon's ring (and Shape & Color's triangle,
by a pixel) reached past it onto the tile's border; both now stay inside the
icon box their file states, a host test checks all 47 icons against it, and
the erase is rounded to match the border instead of cutting its corners.

**Every game can be switched off for a player now.** Chess, Sea Battle,
Cursive, Ludo, Backgammon, Go, Space and Roman -- the last eight in
the launcher -- could not be hidden, from Profiles or from the console's
`game` command, because which games a player sees was stored one switch per
launcher position and held in a mask with room for 32. It is kept per game
now, by the game's id, in one small record per player with room for 64, so a
game added to the launcher later no longer moves anybody's settings onto the
game next to it. The first start of this firmware carries every player's
existing choices across, and the console's `game` no longer answers
`err limit` for those eight.

**Every build says which device it is for, after one version.** About,
System Info, the `[boot]` line and `identify` now show the version with the
device after a `+` -- `5.14.0+e32r28t1`, `5.14.0+fnk0104b`, `5.14.0+h700` on
the handheld card image -- so a screenshot or a pasted
log says which build it is without a second question. Every platform carries
the same version under the same `v*` tag; the separate release line one board
had, with its own version, tags and changelog heading, is gone. The part after
the `+` decides nothing: the update check, the update manifest, the release
tag and the release notes use the plain version, and the checks refuse a
published version with a `+` in it. On a narrow screen About drops the word
"Version" rather than cut the version short.

**A board can be experimental: built and tested, never published.** Beside
`product` and `diagnostic` there is a third kind of environment. CI builds an
experimental one on every push and attaches its image to the run for testers;
no release, web installer page or update manifest carries it, and its image
ignores the manifest's fallback line, so it is never told of a release it is
not in.

**An asleep console no longer drains its battery overnight.** A tester's
4-inch console went from a full 3000 mAh pack to about a tenth overnight with
the screen dark. Sleep only switched the panel off; three other things kept
running, and all three are fixed on the ESP32 boards:

- **Wi-Fi power saving comes back on when you leave the Wi-Fi screen.**
  Scanning turns it off so that no network is missed, and nothing turned it
  back on until a restart, so a console that had ever had Wi-Fi set up kept
  its radio fully awake from then on.
- **Wi-Fi switches off after five minutes asleep**, and reconnects as soon as
  the screen is touched, while you unlock. The clock keeps time meanwhile and
  is not asked to sync again just for waking. Bluetooth is left alone, so a
  console with the beacon on is still seen in Nearby and can still be found.
- **The processor slows from 240 MHz to 80 MHz while asleep**, and is back at
  full speed before anything is drawn.

None of this has been measured on a board yet.

**A notice is along the bottom of the screen now, and the header stays whole.**
A low battery, a newer firmware and Nearby each raise a one-line strip. It was
painted over the top bar, so for as long as it was up there was no Home, no
padlock, no clock and no battery badge, and on a console with a d-pad the
selector was drawn across it. It lies along the bottom edge instead, and three
things came with the move:

- **A press on it puts it away**, and presses nothing under it. The BOOT key
  (B on a gamepad) does the same, for a console with no touch screen; the
  next press is Home as before.
- **Nothing else is drawn on it.** A game repainting under a notice used to
  paint over it and have it painted back, which flickered. The strip is now
  out of reach of every other painter while a notice is up, the selector
  included: its ring stops at the strip's edge, and a control the notice
  hides completely cannot be selected until the notice has gone.
- **When it goes, only that strip is redrawn.** The rest of the screen does
  not blink.

`notice "<words>"` on the serial console raises one on demand, after
`unlock`, so the strip can be looked at on a panel without running a battery
down.

**The RG40XX V shows Braino on a television, and headphones take the sound
from the speaker.** Neither port had been tried, and neither is on the ESP32
boards or the Attaky Core, which are unchanged. With a TV on the mini HDMI port
the picture moves to it and the console's own screen goes dark, its lamp too:
the room watches the TV and the console in the player's hands is the
controller. It is the panel's 640x480 picture at a whole scale, centred -- 2x
on a 1080p TV. A television plugged in before power-on used to become the size
Braino laid itself out on, so pulling it out left the panel dark; the layout
is now always the panel's, a 4K TV is driven at 1080p rather than in a mode
too big for the kernel's display memory (raised to 64 MB on the boot line for
it), and a TV whose best mode is smaller than the panel is ignored. Sleep turns
off whichever is showing, and a TV unplugged while asleep wakes to the panel.
Sound stays on the console: the H700's HDMI audio needs an audio-hub driver
that mainline Linux does not have. Plugging headphones into the 3.5 mm jack
now silences the speaker and powers its amplifier down; pulling them out
brings it back, and the jack is read at boot too. Volume and Mute are the
same on both, because one line output feeds both and Braino sets its level
before the codec. Neither has been tried on a console yet.

**The RG40XX V draws at the screen's own resolution, with smooth text.**
It drew a 320x240 picture and stretched it to the panel, so
a 640x480 console showed every line and letter as a block of four pixels.
The size is now found when Braino starts -- the display mode on the
handheld, or `BRAINO_PANEL=WxH` -- and every pixel is drawn at it. The menus are laid out
over a whole-number UI scale, 2 on the RG40XX V, so the top bar, the player
buttons and the tiles keep the proportions they have on the 2.8-inch board;
`BRAINO_UI_SCALE=1` lays them out on the full resolution instead. All text
on the Linux build is GNU FreeSans, anti-aliased at the screen's real
resolution, instead of the ESP32's pixel fonts. It sits in the same places
and is measured with the same widths it is drawn with, so nothing is cut
short that was not before: where FreeSans would run wider than the
ESP32's font on a word, it is drawn a little narrower. The Braino! mark is
drawn from its artwork at the screen's resolution too, rather than as
doubled pixels, and so are the icons: on the Linux build every circle,
rounded corner, slanted line and triangle -- the header's padlock, speaker,
gear and Wi-Fi badge, every launcher tile's icon, the pies, the clocks and
the game boards -- is drawn at the screen's own resolution with smooth
edges, where it was a staircase of doubled pixels. Every screen and all forty games were photographed at
640x480 and checked: the eight games that came out small on the first
RG40XX V card (Trace, Counting, Tic-Tac-Toe, Math, Multiply, Time, US States,
State Flags) are the same size as the rest. Games keep their 320x240 canvas, drawn at the
largest whole scale that fits, centred, with their text at that scale. That
is the rule for every platform from here on: it states how big its panel is
(`PanelSize`), and nothing is stretched after the fact. The ESP32 boards'
pictures do not change.

**A new sound set: smooth, pure tones that glide.** Every cue was a tone or a
square wave switched on at one level and switched off, which is heard as a
beep however pleasant the notes. The synthesiser can now strike a note and
let it ring -- a few milliseconds up, then falling away -- glide it from one
pitch to another, and let the next note start while the last still rings, so
a run of notes blooms into the chord it spells. Three directions were offered
on a listening page, and the one chosen is the smooth one: pure sine tones,
most of them gliding.

- **Tap, Select, Correct and Wrong**, the four heard most, glide: Tap and
  Select up, short and soft; Correct up twice, E to B to E; Wrong one slow
  fall instead of two low buzzes.
- **Reveal, Coin, Level Up, Victory, High Score, Countdown, Pop, Step,
  Your Turn, Cinnamon's pads and the piano** keep their notes and their
  shapes and are played the same smooth way. A piano key held down stays
  held, and the same key pressed twice is struck twice.
- **Whoosh** is new: a pure tone swelling in and gliding down, with a breath
  of air under it, where it was the air alone.
- **The Bell** for Find my Braino keeps a soft octave above its note, the one
  sound that is not a pure tone, because it has to be heard through a
  cushion.
- **Game Over and "Let's play Braino!"** are unchanged.

Nothing here is a recording: a note is still a few numbers in a table, and
the struck-note engine and the new cues cost about 2 KB of flash. `test/host/audio_synth_test.cpp`
renders every shape the new notes make -- glides, chords past full scale,
more notes than voices, a held key -- and fails on a click. Nobody has heard
the set on a board yet.

**Three clicks are gone from the sounds, and nothing else about them
changed.** Rendered off the device, sample by sample, each had one cause:

- **Wrong, Your Turn, High Score and the Bell clicked at their rests.** A
  rest output nothing from its first sample, so the sound stopped wherever
  its wave stood -- for Wrong's first buzz a step of nearly the whole
  amplitude. A rest now lets the note before it fade over the same 4ms every
  sound already starts with. The notes, their lengths and their spacing are
  as they were.
- **"Let's play Braino!" ended on a click** for the same reason: its last
  segment is a rest. Its pauses between words are faded the same way.
- **A held piano key went quiet once, about a third of a second in.** The
  sound is made ahead of the speaker, so the first "keep sounding" arrived
  after the note had already ended. Piano now asks again every 120ms, which
  is early enough by a stated margin and changes nothing that is heard.

The synthesiser is now its own file, `src/hal/AudioSynth.cpp`, with no board
in it, and `test/host/audio_synth_test.cpp` renders the cues and fails on any
of the three.

**A game left by mistake is still there.** Home is one press, and on a
console with keys it is the key beside the one that answers; players pressed
it and lost their game. Every game is now kept when it is left in the middle,
until the console is switched off. Opening it again asks *Carry on?* or *New
game*, and Carry on puts back the question, the score or the half-done puzzle
exactly as it was. Trace, Cursive, the Elements table and the board games
come straight back without the question. A game is kept for the player who
left it; another player gets a new one. Time away is no longer counted
either: a countdown or a stopwatch stops while its game is off the screen and
while the console sleeps or is locked, where it used to run out behind a dark
panel.

**Math, Multiply and Counting remember how far each player has got.** All
three started at level 1 on every visit and drew their questions at random,
so the same sums came round again while others never came up at all. Each is
now a course with many more levels -- twelve in Math, from sums to ten
through number bonds, crossing ten, carrying and borrowing to three-digit
sums and missing numbers; twelve in Multiply, from the twos, fives and tens
through every table to missing numbers and division; seven in Counting, from
counting to five through ten-frames, one more and one less, and tens and
ones to counting in twos, fives and tens. Each player's level is kept between
visits. It goes up after a run of right answers, with a flourish and the new
level's name over its first question, and quietly back down after repeated
misses. Every question of a level comes up before any comes back, and one
answered wrong returns three questions later. The wrong buttons are the
mistakes players really make -- a carry forgotten, a borrowed ten never paid
back, the next fact along in a times table -- and the right answer no longer
gives itself away by its last digit or by always sitting in the middle. Math's word problems now start at
level 4 and never have one of anything. Multiply asks "Tap the missing
number" or shows a division sign when that is the question. The bottom edge
of the question panel in Multiply and Counting is no longer rubbed out on
every answer, and Counting no longer reads a number range from an SD card.
The serial console's new `level` command reads or sets the level of the
player in use, and `games` with no slot lists every game id.

**The Attaky Core is ported, as an experimental environment, and not
published.** Its entries are under "The Attaky Core (experimental)" below.
It reports this version with `+attaky`, CI builds it, and no release,
installer or update manifest carries it. Four
things in that work change every board's tree: each CI build of a product
environment is packed and attached to its run for 30 days, so a tester can
flash a pull request's build; a board with no audio path compiles again
(three `using namespace audio;` directives sat outside their guard); the
launcher, Wi-Fi, Profiles, `Board.cpp` and the runtime loop were each split
into smaller files past the size CLAUDE.md allows; and no document states
how many environments there are any more, because two branches adding a
board each changed that number the same way and git merged the two edits
silently. None of the Attaky code is in these images: the only cost to them
is a few hundred bytes of flash from the file splits, and their RAM is
unchanged.

**The player picker shows the battery**, between Add Player and Done, and it
repaints only what changed: the badge when the charge moves, the speaker when
mute is toggled. It used
to answer every header change with a full repaint, which was harmless only
while it showed nothing that changed.

**The minute changes the clock's digits and nothing else.** The header used
to be wiped and redrawn once a minute to change the time; now the new time
is drawn over the old one, on the top bar and on the launcher, and only a
time of a different width -- which moves what sits beside it -- takes the
header repaint. The picker, which has no clock, no longer repaints its
header at all on the minute.

**The selector's arithmetic and job table are shared.** `ui/FocusMath.h` and
`hal/ControlJobs.h` moved from `host/` into `src/` so the Attaky Core's
selector uses the same two pieces as the RG40XX V's; the host keeps its old
names as forwarders. `ControlJobs::bit()` is now `maskOf()`, because Arduino
defines `bit` as a macro.

**The d-pad reaches the Wi-Fi password's Show box.** It was always a stop, but
up from a key went only to a control in that key's column or close beside it,
and Show sits alone at the right end of the field: from the middle of the
keyboard, where the selector arrives, up did nothing at all. Up and down now
go to the nearest control above or below when nothing lies in that column,
once a list that scrolls that way has had its turn, so a control set off to
one side of a wide row is reachable on every screen. The same on the RG40XX V
and the Attaky Core. The RG40XX V's card no longer logs the selector's list.

**Joining Wi-Fi sets the clock to the right time zone straight away.** A
console that joined a network from the Wi-Fi screen synced its clock at once
but in UTC, because that path skipped the timezone lookup the boot connect
makes; it stayed hours out until somebody pressed Sync or restarted it. Seen
on an Attaky Core and on the RG40XX V. Every sync now follows one rule: with
the zone on automatic, the first one after boot looks it up, whichever path
that is -- still the one `ip-api.com` request a boot makes.

**Shape Arith is a course too.** It asked thirty-two questions, sums to eight
and differences to four, and began every visit with squares. It now has eight
levels: adding to five, taking away within five, the same within ten, zero,
how many more fill a frame, adding past ten and taking away back past ten.
Shapes sit in rows of five, as on a ten-frame, up to eighteen in a panel. The
level is shown beside the score and kept between visits, an answer stays on
the screen until the next tap, and the wrong buttons are the mistakes players
make: counting the shapes taken away, not taking any away, or counting only
one of the two groups. The screen no longer clears itself while a question
plays out -- each shape is drawn as it arrives, and only the ones taken away
are repainted as they blink and go.

**Fingers is a course, and showing a number can now be wrong.** "Show me N"
scored the moment N fingers were up, so tapping fingers one after another
without counting always won. Showing a number now ends on Done. The game has
six levels: one hand, raised in order from the thumb; a whole hand and some
more; any fingers; how many are down; both hands added together; and
changing a number already shown. The level is shown in the header and kept
between visits, an answer stays until the next tap, the wrong buttons
include the likeliest mistake -- the fingers that are up when the question
is how many are down, one hand when it is both -- and a finger tapped
repaints its own hand rather than the whole screen.

**Cursive is a course of five stages**, on the same engine as Trace's: small
letters first, since joined writing is built from them, then capitals, then
joined words, each moved on by tracing it through; then less help, without
the arrows; then from memory. It opened at capital A on every visit; now it
opens on the stage's own tab, the stage is kept between visits, and the
letter that moves a player on says so on its badge. Every tab stays open.

**Trace is a course of six stages.** It opened at A on every visit, with
every arrow and dot showing, and remembered nothing. Now a player's stage
says which tab it opens on and how much help is drawn: capitals, small
letters, numbers and words, each moved on by tracing it through (26, 26, 10
and 20 finished); then less help, without the numbered arrows and the guide
arrow (30 finished, in any tab); then from memory, without the ghost line
or the dots not yet reached -- the caption, the start ring and the next dot
stay. Tracing has no wrong answer, so a stage only ever moves forward, and
no tab is ever locked. The stage is kept between visits, and the letter
that moves a player on says so on its "Great job" badge ("Next: Numbers").

**Elements is a course of nine levels.** Its quiz drew one of six kinds of
question at random, and its pool grew once enough elements had been answered
right once, any way -- so a player who could name Iron was taken to know
where it sits. Now each level asks its own kinds, and each element gets each
of them in turn: the 26 famous elements' names, then symbols and states,
then the chart and protons; the 63 common ones the same ways, with families
("Which family is Argon in?", "Which one is a noble gas?") and the element
that comes next; all 118, names and then places (row, column, family); and
last all of it. Every element of a level comes up before any repeats, the
level is kept between visits and moves down as well as up, and a step up is
named on the score line. A family is asked only where its label has one
right answer; a fact that names its own element is not asked, and facts true
of two elements (Polonium and Radium, Rubidium and Cesium, the steel metals)
are never offered against each other. The state buttons are shuffled (Solid
was the answer nineteen times in twenty-six), the prompt says "at room
temperature", the fourth answer button is no longer clipped by the score
line, and "Find it"'s hint is no longer printed over. The Level tab's Easy,
Common and All pin the pool at levels 3, 6 and 9 without moving the level.
The per-element practice record ("elemProg") is no longer kept.

**GRE Words is a course of six levels.** The quiz asked one thing -- a word,
pick its meaning -- with the wrong meanings drawn from anywhere, so a verb's
gloss could often be struck out beside three adjectives' glosses. Now it
asks the meaning with the wrong ones another part of speech, then all four
the same part of speech, then the word from its meaning, then the word that
fills the gap in its own sentence, then a word against its look-alikes (the
words beside it in the alphabet), then all of them mixed. Every word comes
up before any repeats; a word answered wrong, or marked "Didn't" in Study,
returns a few words later. The level is kept between visits and moves down
as well as up, and a step up is named in the footer, which now shows the
level where it showed the word's place in the table. The per-word practice
record ("greProg", 250 bytes a player) is no longer kept.

**Space is a course of eight levels.** It had 41 questions in three levels
worked out from this visit's right answers, so every visit began again with
the same twelve. Now it has 123 written questions and 53 generated from the
planets and the layers of air in order -- 176 in all -- over eight levels:
the Sun, Earth and Moon; the eight planets; rocky worlds and giants; moons
and small worlds; the air above us; days, years and seasons; exploring
space; stars and beyond. Every question of a level comes up before any
repeats, a missed one returns a few questions later, the level is kept
between visits and moves down as well as up, and a new level is named over
its first question. The airliners fact now says they cruise at the bottom of
the stratosphere or just below it.

**US States is a course of eight levels.** It asked a capital or a state at
random from three tiers climbed by six right in a row and never come down
from, and never asked the postal codes in its own table. Now it asks the
nine famous states' capitals, the same nine the other way round, the next
eighteen, those twenty-seven both ways, the last twenty-three, all fifty
both ways, the postal codes both ways, and everything mixed. Every question
of a level comes up before any repeats, a missed one returns a few questions
later, the level is kept between visits and moves down as well as up, a new
level is named over its first question, and from the postal codes on the
wrong answers share the code's first letter where they can. The level
button shows "Level N" and steps up one; a tap on it during feedback no
longer throws the feedback away. The per-state practice record ("stateSrs")
was written and never read, and is no longer kept.

**State Maps is a course of five levels**, the same five as State Flags:
the nine famous states, the next eighteen, the last twenty-three, all fifty,
and all fifty with the capital counting as much as the outline. Every outline
of a level comes up before any repeats, the level is kept between visits and
moves down as well as up, and a new level is named over its first outline.
The capital round used to keep the four options where they were, so the
capital was always on the button that had just been right; it is shuffled
now. Colorado and Wyoming, the same rectangle, are never offered against
each other, and a press near the top of a lower button no longer answers
the one above.

**State Flags is a course of five levels.** Its tiers were climbed by six
right in a row and never come down from, and it dealt from the pool's
positions, so the first tier was the same nine questions in a loop. Now it
asks the nine famous states, then the next eighteen, then the last
twenty-three on their own, then all fifty, then all fifty with the capital
counting as much as the flag. Every flag of a level comes up before any
repeats, a missed one returns a few flags later, the level is kept between
visits and moves down as well as up, and a new level is named over its first
flag; a player who had climbed the old tiers starts at the matching level.
The capital round is a plain shuffle (it used to give one of the four away),
a press near the top of a lower button no longer answers the one above, and
a tap on the level button during feedback no longer throws it away.

**Flags is a course of nine levels.** It had three tiers -- thirty
countries, then sixty, then all 195 at once -- climbed by six right in a row
and never come down from, and its continent column was never read. Now it
deals the famous flags, the well known, then Europe, the Americas, Asia,
Oceania and Africa one at a time, with every wrong answer from the same
continent, then the whole world, then the whole world with the capital
counting as much as the flag. Every flag of a level comes up before any
repeats, a missed flag returns a few flags later, the level is kept between
visits and moves down as well as up, and a new level is named over its first
flag. The level button shows "Level N" and steps up one, as the tier button
did; a player who had climbed the old tiers starts at the matching level.
Look-alike flags are never offered against each other, the capital round's
shuffle no longer moves the answer off the button that was just right
(which gave one of the four away), a press near the top of a lower button
is no longer taken by the button above it, a tap on the level button during
feedback no longer throws the feedback away, and the bonus question for a
long name is shown whole. The per-country practice record ("flagSrs", 195
bytes a player) is no longer read or written.

**Cinnamon is a course of six levels.** Every run began at one step at one
pace, so the first rounds were trivial for a practised player, and at 32
steps the sequence quietly stopped growing. Now it grows one step at a time,
then quicker, then deals a new sequence every round, then the same at speed,
then asks for it backwards, then backwards and new every round. A round of
four steps or more repeated correctly counts as right; a run that ends
before four steps, or on a level's first round, counts as wrong. The level is
kept between visits, a new level is named over its first showing, and 32
steps ends the run as a win. The score and best now update during a run
rather than on the failure screen, the pad pressed by mistake goes dark so
only the one that was owed is bright, a quick tap is no longer dropped while
the last pad is still lit, and the best is kept for forwards levels only.

**Memory is a course of eight levels.** Every board was 24 cards of the same
twelve letters, A to L, for ever: nothing started small and nothing grew. Now
it starts with six cards and grows to the full board, then deals look-alike
faces, then pairs that belong together -- a capital and its small letter, a
number and a sum that makes it. Faces are dealt from a deck, so the next
boards show faces not yet seen. A board cleared in no more than two moves a
pair counts as right, more than three a pair as wrong; the level is kept
between visits and a step up is named on the finished board. The best is
kept for the full board only, the face of a turned card is now readable on
its slate fill, and an SD card's memory.json is read once a visit rather than
on every deal.

**Sorting is a course of ten levels.** Its difficulty was the rounds
finished this visit, the direction ran four boards up and two down in that
order for ever, it never went past two-digit whole numbers, a board could
not be got wrong, and it made no sound at all. Now it orders three small
numbers, to twenty, both ways round, two digits, look-alikes, three digits
made of the same digits, numbers below zero, decimals, fractions, and
decimals and fractions together; from level 3 the direction is drawn at
random, never three boards the same way. A board sorted with no wrong tap
moves the player up, the level is kept between visits, a step up is named
on the finished board, and every tap now sounds.

**Roman is a course of eight levels.** Its level was the visit's score, so
every visit began with I, V and X; its level 3 asked 90 to 99, which need a
C its key did not show; and its last level brought D, CD, CM and M in at
once. Now each level adds one sign -- I V X, tens, L (to 89), C, D, M --
then the whole notation, with one question in four from a lower band so
small numbers come back, and last, spotting the numeral written wrongly: IC
for 99, XXXX for 40, VV for 10. The level is kept between visits, numbers
with a 4 or a 9 come up more often, and the key and its rule cover all
eight levels.

**Percent is a course of ten levels, and no wrong answer is marked right
any more.** It truncated 25% of 10 to 2 and 75% of 50 to 37 and marked them
correct; most rounds showed one wrong percent on two buttons; its level
followed the streak, so one wrong tap fell to level 1, and levels 4 and 5
were level 3 again; and the shading round printed the shaded amount, so the
circle was never read. Now it reads and shades quarters, tens and fives (the
amount hidden from fives on); turns fractions into percents; finds 50% and
10% of a number, 25% and 75%, any ten percent and the fives; asks what
percent one number is of another; and adds or takes a percent off. Every
answer is exact, the level is kept between visits, every question of a level
comes up before any repeats, one try a question, and the answer is shown
beside the circle rather than on a card over it.

**Fractions is a course of twelve levels.** It took its kind of question
from the visit's score, so every visit began with halves in the same order;
its level 4 was its level 3 again; equal fractions were excluded rather than
taught; its wrong answers included 0/4 and 4/4; and tapping all four buttons
still scored. Now it names and finds pies in halves and quarters, thirds,
then fifths, sixths and eighths; compares one piece each, the same bottom
number and the same top number; finds equal fractions; compares any two,
with pies and then without; and works written questions: a fraction of a
number, adding and taking away with the same bottom number, and more than
one whole. The level is kept between visits, every question of a level comes
up before any repeats, the wrong answers are the misreadings players make
-- the empty slices counted, the bottom numbers added -- and none is ever
equal to the right one. One try a question, with the answer on the line
under the header rather than on a panel over it.

**Money is a course of eight levels.** Its level and its kind of question
both came from the visit's score -- Total, Make, More, Change in that order
for ever -- and a wrong tap could be tried again without limit, so the level
counted rounds played. In Change the answer was the only amount ending in 0
or 5. Now the levels are ones and fives; tens and making an amount; quarters
and which pile is worth more; a whole dollar; change in fives; change to the
cent; the fewest coins; and change from two prices. The kinds of question
are mixed within a level, every question comes up before any repeats, and
the level is kept between visits. The wrong amounts are a coin missed or
counted twice, every coin counted as one cent, the price given back as the
change, ten out. One try a question -- Make can still be put right, but
only its first Done counts -- with the answer on the line under the header
rather than on a panel over the buttons, and Make now shows a second row of
coins.

**Odd One Out is a course of eight levels.** It worked its difficulty out
of the visit's score, so every visit began with colour again; the odd size
was always the bigger one, the odd turn always the upside-down one, the
colours never came closer, and tapping round the grid always found the
answer. Now the levels are colour, shape, size and turned, each on its own;
any of them without saying which; a colour a shade lighter or darker; the
cards differing among themselves in a way that does not matter, with one
differing in a way that does; and the smallest steps. Every grid has
exactly one card that is alone in anything that can be seen. A grid has
one try: the odd card is ringed green and a wrong tap red, then the next
grid. The level is kept between visits.

**Shapes is a course of seven levels.** It matched a filled shape to its own
outline -- the same picture twice -- so the name on the row was never asked,
and its level was the rounds played this visit, so every visit dealt the
same three rounds in the same order. A round is still four shapes and four
targets, and the level decides what a target is: the outline, in any
colour; the lookalikes (with a parallelogram and a kite added); how many
sides the shape has; its name, with none on the picture; its outline turned
a quarter or half way round; concave or convex; and the sides of any shape,
the stars and the cross included. A round with no wrong match moves the
player up, one with two or more moves them down, the level is kept between
visits, every shape of a level comes up before any repeats, and the targets
are never in the rows' own order.

**Color Mix is a course of six levels.** It had six questions, and its
wrong buttons came from seven names one of which, brown, was never the
answer, so a player learned to skip it; "pink" was a magenta swatch. It now
mixes the first six, then lighter and darker with white or black, then the
same mixes backwards ("red + ? = pink"), the colours in between a primary
and its neighbour, opposite colours that make brown, and mixing light, where
red and green make yellow. The level is kept between visits and every
question of a level comes up before any repeats. The wrong buttons are the
colours a mix is mistaken for -- another mix sharing one of its colours,
darker for lighter, and for light what the same two colours make as paint --
never a second right answer, and never two look-alike shades on one
question. A question has one try: the right colour is ringed and the line
says what the pair makes, where any number of taps used to find it. Button
labels take their ink from the colour they sit on.

**Calendar is two courses, days and months, with a level each.** It had
thirty-four questions and no levels, never asked across the join -- after
Sunday, after December -- and offered wrong tiles drawn at random, so most
questions could be answered by striking out the far-away names. The Days
button now runs the next day, round the week, two or three days on, and a
week and more; the Months button the next month, round the year, which
month is which number, how many days a month (and a week, a year, a leap
year) has, and several months on. Each track's level is kept between
visits, every question of a level comes up before any repeats, the wrong
tiles are the mistakes players make -- the day before given for the day
after, the starting day counted as the first, the month one out on a
number -- and answering repaints the tiles rather than the whole screen.

**Number Line is a course of nine levels, and no longer gives the answer
away.** The frog used to hop to the answer and stand on it with the number
written inside before the buttons appeared, so a player who could read a
numeral could not be wrong, and there were thirty questions. Now only the
first level shows the hops first and asks where the frog landed; from the
second the question comes first and the frog hops afterwards to check it.
The levels: adding within five, adding and taking away within ten, how many
hops from one mark to another, crossing ten in two hops -- to ten and then
the rest -- hops of ten to a hundred, which ten a number is nearest, equal
hops from zero, and the line from -5 to 5. The level is kept between visits,
every question of a level comes up before any repeats, the wrong buttons are
the mistakes the line invites -- the starting mark counted as a hop, the
hop count read off as the answer, a ten lost crossing ten -- and a hop
repaints the line and nothing else, where it used to clear everything under
the top bar.

**Time is a course of ten levels.** It used to work its level out of the
visit's score, so every visit began at o'clock, and its wrong answers were
whole hours away on the first two levels -- the minute hand was never tested
-- and a single minute away on the last, closer than the dial can show. It
now goes o'clock, half past, quarter past and quarter to, minutes past and
minutes to in fives, and any minute, with the sixty minutes marked round the
rim; then the time in words, in 24-hour time, twenty minutes later or
fifteen earlier, and how many minutes until the next o'clock. The level is
kept between visits, every question of a level comes up before any repeats,
and the wrong buttons are the readings players really make: the hands read
the wrong way round, the hour hand read as the next number when it is nearly
there, 2:20 read as 2:04, "past" and "to" mixed up, 3 p.m. as 13:00. The
question above the buttons changes with the level, and a new level is named
over its first question.

**A nearby game no longer pauses for a console that is right there.** Chess
and the other games played across two consoles kept showing the "waiting
for" card between moves. The scan listened 300ms in every 900ms against a
beacon sent every second, so the two drifted in and out of step: three
advertisements heard, then six in a row missed, and six seconds of silence
was exactly when a game decided the other console had gone quiet. The scan
now runs 260ms in every 780ms -- the same share of the radio's time -- which
never lets the two fall out of step for long, and a game waits fifteen
seconds rather than six before pausing.

**Every game played across consoles has a lobby that shows the room.**
Chess, Go, Backgammon, Sea Battle and Ludo list every console nearby and what
it is doing: inviting you, asking somebody else, playing whom, or free. A row
that only describes a console is not drawn as a button. Three changes, each
agreed with the maintainer as a change to how the existing beacon is used and
none adding a byte to it:

- **An invitation stands until it is answered** (issue 232). It left the air
  after six seconds, so the console that asked waited for ever and a late tap
  on the other became a second invitation crossing the first. It now stays up
  until it is accepted, taken back or replaced; two consoles that ask each
  other at once are settled by tag, with no clock.
- **A game across consoles is the console's.** It is saved in the console's
  own slot rather than the player's, kept through a change of player and a
  power cut -- Guest included -- and never written over a player's own game
  against the computer. Each game saves under its own key; all five shared
  one, so playing Ludo destroyed a Chess game in the middle.
- **Go states its rules and board in the session number**, so two consoles
  with different chips can no longer play different games at each other.

A console that is heard but has left the game -- lost it, started another,
switched Nearby off -- now pauses the game like one gone quiet, with "Not in
this game" on the card. On the other player's turn the board takes no press
and the d-pad's selector does not stop on it. In Go the press that left the
lobby no longer goes on to put a stone's ghost on the board, and the console
that asked for a game of Go now takes in the answer. Go and Backgammon now
take an ending that arrives after a move they never heard, and Sea Battle
refuses a shot sent out of turn. A console you are playing no longer raises
"is playing" notices over the board -- one sat on Sea Battle's End game --
and the waiting card's *Keep waiting* is no longer cut short. Walked on two
and three consoles of the Linux test build through the loopback radio; not yet on two real radios.

**Leaving a nearby game no longer ends it.** Going Home in the middle of a
game of Chess, Go, Backgammon, Sea Battle or Ludo played across consoles
saves it and keeps its last move on the air, so the other console still
receives it; coming back carries on where it was. A game across consoles
ends only when a player presses End game.

**The RG40XX V's Bluetooth should now come up at boot.** The built-in driver
probed the Bluetooth half of the Wi-Fi chip before the chip had power, so no
radio appeared and Nearby stayed on "Radio starting". `S05hardware` now
rebinds the driver once the chip is up and waits for the radio. Card images
with the fix have been built; it is not yet confirmed on the device.

**A change to Braino builds the RG40XX V's card in minutes, not an hour.**
Every card-image build compiled the toolchain, glibc, the kernel and every
library from scratch, 58 to 79 minutes a run, though a change to a game
touches none of them. A full build on `dev` or `main` now stores its output,
cut from 17 GB to 3 GB by `host/rg40xxv/os-base.sh`, as an artifact named
after a hash of everything the OS is built from, and a later run with the
same hash builds Braino on top of it and relinks the kernel around the new
root filesystem -- 57 seconds on a desk. A change to the OS itself still
builds everything. Only bases stored by pushes to `dev` or `main` are used,
never one a pull request made, since a base goes into published images. The
source bundle of a build on a base is the base's, with Braino's source,
licence and manifest row replaced by the commit's own.

**CI runs every host test, and builds the card image weekly from source.**
`ci.yml`'s `host` job ran one of the thirteen tests in `test/host/`; it now
runs all of them on every pull request, documentation-only ones included,
through `tools/run_host_tests.py`. The runner has no list: it builds each
test with the `g++` line its own header gives a reader, so the documented
command and CI's cannot drift, and a test with no such line fails rather than
being skipped. Each test runs whatever the others did and prints its whole
output, and the summary names every one. `card-image.yml` gained a weekly
run that builds the whole image from source, ignoring the stored OS base,
so a source tarball that disappears upstream is found within a week rather
than on the day an OS change needs a full build; it also keeps the stored
base fresh. Its Buildroot output now goes to the log in full as it runs,
rather than only the step names.

**CI builds the RG40XX V's card image, and a tag publishes it.**
`card-image.yml` builds the image with Buildroot on every change to what it is
made from, and uploads it with its source bundle: Buildroot's `legal-info`,
the source, patches and licence of everything on the card, as the GPL asks of
whoever offers the binary. Pushing a `card-rg40xxv-*` tag publishes both as a
GitHub pre-release, which needs no sign-in to download and does not expire.
`ci.yml` gained a `host` job that builds the Linux test build and runs the console
profile tests, and `verify` waits for it.

**The RG40XX V's card can be written safely from Windows.**
`host/rg40xxv/write-card.ps1` writes the image to a microSD card, reads it
back and keeps every volume on the card locked until it is pulled out,
because with some card readers Windows writes over a card's partition table
the moment it mounts it -- and an ordinary image writer lets go of the card
when it finishes. It offers only removable disks, never the one Windows runs
from, and asks for the disk number twice. The image README now has the steps
for Linux and macOS as well. The download is gzip rather than xz, which
every writer and Windows itself can unpack.

**The RG40XX V gets a card image that is nothing but Braino.** `host/rg40xxv/`
builds it with Buildroot from source: mainline Linux 7.2 with ROCKNIX's H700
patches and device trees, U-Boot 2026.01 and TF-A 2.12, and a busybox system
built into the kernel, so it runs from RAM and writes only to a small partition
for Braino's settings and scores. It is 97 MB on the card and 17 MB to
download, against 1.6 GB and 209 MB for the muOS card, and unlike that card it
can be published: nothing on it is closed except the Realtek Wi-Fi/Bluetooth
firmware, which is redistributable. There is no other system underneath, no
login, shell or network service, and no text on the screen from power-on to
Braino's splash. Braino draws straight to the panel through the kernel's DRM
driver (`BRAINO_HOST_DRM`, off for desktops), with no GPU driver at all, and
moves to an HDMI screen when one is plugged in. The power key turns the
console off and the volume keys set the codec's level. The light ring works
on the mainline kernel too: its controller is UART5, which 7.2 names
`5001400.serial:0.0` rather than muOS's `ttyS5`. Settings, profiles and scores
are kept on the card's data partition across power-offs, and the CPU clock
follows the load (`schedutil`) where the kernel's default held it at 1.4 GHz.
Each boot leaves a hardware report and the kernel log on the card, for
diagnosing a console that misbehaves. Asleep it already used less battery than
muOS -- about 6.9% an hour, and 4.4% in Deep sleep, against muOS's 9% -- and it
now also switches the display output off, reads the joypad every 50 ms instead
of every 10, cuts the light ring controller's supply, and no longer runs SDL's
sound-card watcher. `tools/check_licenses.py` now covers
Buildroot's file types and extension-less scripts, and exempts ROCKNIX's
files, which keep their own licences.

**The handheld works out which console it is, and what each button is for.**
One card image is meant to serve a family of consoles that share a processor
and differ in what is on the case, so the controls are no longer written into
the program. At start-up Braino reads the model from the kernel's device tree
and loads that console's profile from `host/consoles/` -- a name, the model
string it answers to, and the controls it has. Each control then gets one
job, handed out in the order the jobs are missed: moving the selector and
pressing, Home, the page buttons, the next tab, Lock and Mute, the stick's
crosshair. A console with fewer controls loses the jobs at the end of that
list, and none is lost for good, because every one of them is also a button
on the screen that the d-pad's selector reaches. A control left over once
every job has one now does nothing: **on the RG40XX V, X and Y no longer turn
pages (L1 and R1 do) and Start no longer goes Home (B does).** Select and
Start held together still restart Braino. The RG40XX V's profile lists one
stick, as the console has: its driver reads a second stick's axes that
nothing is wired to. An H700 console with no profile of
its own gets the family's buttons and no stick, since a stick input with
nothing wired to it would send the crosshair wandering; the log says which
profile was used and which controls have no job. The image build refuses a
device tree that no profile answers to. The README now says which games need
a stick and why -- their boards are drawn as one picture, with no button for
the selector to stop at -- and that is left as it is. Tested on the Linux test build for every
combination of controls (`test/host/host_controls_test.cpp`); not yet run on
the console.

**The RG40XX V's card image no longer has an address made from its Wi-Fi
chip.** Its kernel was built with IPv6 and left at Linux's defaults, which on
a network that offers IPv6 gives the console an address built from the radio's
hardware address (EUI-64), and libcurl prefers IPv6: the timezone lookup and
the update check would have carried that address to the servers they reach.
No image was published with it. The kernel is now built without IPv6 and the
build fails if it comes back; Braino's HTTP requests are IPv4 only on every
Linux build, as a board's are; the DHCP client sends no client identifier
(its default is the hardware address), no vendor string and no hostname; the
image ships its own `wpa_supplicant.conf` in place of Buildroot's, which
joins any open network in range; busybox's DNS server is no longer built; and
the hardware report and kernel log each boot leaves on the card have anything
shaped like a hardware address blanked. `tools/check_privacy.py` asserts the
kernel fragment, the IPv4-only request and the DHCP client's arguments. The
ESP32 boards were checked and are not affected: the firmware never enables
IPv6 and the core's clients open IPv4 sockets only.

**The handheld's d-pad reaches the tabs.** Settings, Wi-Fi, System Info and
About draw their tabs as a strip rather than as buttons, so the selector could
reach every control on those screens except the tabs that move between them.

**The launcher's header has its hairline back, at the side.** The rearranged
header lost the vertical line that set the mark, the name and the copyright
apart from the clock and the badges. It now stands just before the badge
row's first glyph, down both rows, and the name stops short of it: 62px on a
320px panel, still enough for a nine-letter name in the smaller font.

**The launcher's header gives the player's name room.** A nine-letter name ran
over the header's divider and under the padlock, because every control added
to the badge row had taken its pixels from the name. In landscape the name now
sits beside the Braino! mark, in the larger font when it fits and the smaller
one when it does not, so a whole name always shows. The badges are ordered by
how often they are there: the clock keeps its sync check beside it, Bluetooth,
which shows only while the beacon is on, goes to the outer end, and the
padlock, speaker, Wi-Fi and battery sit together at the right. The gear is the
same size as in every app instead of half again as big, and it is kept apart
from the padlock and speaker so that a tap on its edge cannot mute the
console. The clock reads `12:41P` instead of `12:41 PM` everywhere, which is
what bought the name its width. On the handheld the d-pad's selector now
leaves a little air round the name instead of drawing over its letters.

**The battery icon keeps its size.** It used to grow and shrink with the
number inside it, so it narrowed as the charge fell from 10% to 9% -- the same
moment it turned red -- and widened again at 100%. It is now one size at every
level, the size `100` needs, with the number centred. It still turns red when
the battery is low.

**The Wi-Fi password is hidden while it is typed.** The field shows one `*`
per character, so a missed or doubled key can still be counted, and a Show
checkbox at its right-hand end reveals the password for as long as it is
ticked. It is unticked again each time a network is chosen.

**The player picker can lock the console.** It has no top bar, so it had no
padlock -- and the runtime still took taps where the top bar's would be,
which on that screen was the middle of the Braino! mark: an invisible Lock
button and no visible one. It now carries its own padlock and speaker at the
end of the "Who is playing?" row, the handheld's R2 and d-pad reach them, and
the mark is only a mark.

**The console can say where its battery went.** System Info has a Batt tab and
the serial console a `power` command, both reading one recorder that runs from
boot: time on battery is divided between the states the console was in (awake,
saver, asleep; the lamp; Wi-Fi, Bluetooth, the lights) and each collects what it
cost, most costly first. Where a handheld's battery reports its current, that is
measured within seconds; the RG40XXV's does not, so it gets the slope like a
board, plus the fuel gauge's own time-to-empty turned into a current, with the
real lamp level and the busiest processes beside it. Its log also says, once a
minute, what woke the processor and how often, how deeply the cores slept,
whether the audio device was open, how many frames went to the screen and
whether Wi-Fi was allowed to doze. On the ESP32 boards,
which have no current sensor, it is the charge lost per hour once a state has run
for twenty minutes, with whether Wi-Fi's modem sleep is on. Each platform
implements one small interface, `PowerProbe`, and the analysis is shared and
tested off the device. It is held in RAM, stored nowhere and sent nowhere.

**The RG40XXV stops keeping things running that nobody is using.** Measured
there first: asleep with the lamp off it still lost 11-12% an hour, because the
processor was woken over four thousand times a second. Braino now sends a frame
to the screen only when the picture changed, where it sent sixty a second over
an untouched launcher; waits out each frame in one sleep instead of waking
every 4ms, and asleep waits out the whole poll; closes the audio device, and so
the codec and the speaker amplifier, two seconds after the last sound, where it
held them open from boot; lets Wi-Fi doze between beacons once it has joined;
and slows the light ring's thread while the screen sleeps and the ring is dark.
It also reads the power chip at most once a second, where the battery code
asked it seven or eight times a second over a bus already busy with it, and
the firmware's audio task now sleeps until a sound is armed instead of waking
every 25ms -- which helps the ESP32 boards with an amplifier switch as well.
On the Linux test build, idle on the launcher, Braino's wakeups fell from about 330 a
second to about 90 and its frames from 58 a second to none. Over 3.6 hours on
the handheld, asleep now costs about 9% an hour.

**Asleep, the RG40XXV switches off more than the backlight, and can suspend.**
The 3.6-hour run showed the rest of the sleep drain was the platform, not
Braino, so sleep now also takes down the Wi-Fi interface and three of the four
cores, and waking brings them back; Wi-Fi rejoins in about twelve seconds. A
run that ends asleep leaves a note so the next start undoes both. Switching
the display output off as well was tried for one night and dropped: the
console woke mirrored with its colours inverted, which muOS also warns about,
and the gauge read the same current asleep with every saver on as with none.
**Settings → Power → Deep sleep** (admin only, off by
default) goes one step further: after 15 minutes asleep the whole console
suspends to RAM, which saves the most battery, and the power button wakes it to
the lock screen. It stays up on the charger. The ESP32 boards do not offer it,
because nothing on them can wake an ESP32 from deep sleep. The console's
`set deep_sleep on|off` mirrors the row.

**Quitting no longer crashes the handheld build.** Quitting while the firmware
was waiting between frames, which is most of the time, skipped the Bluetooth
shutdown, and the program ended in an abort with the beacon still on the air.
Every way out now takes the same path. The battery diagnostic also says what
the Wi-Fi packets are (broadcast or addressed, which protocol, and which
processes hold a network socket) and whether the GPU is powered, since a clock
of 360 MHz with the screen off turned out to be the bottom of its range rather
than a load.

**The firmware builds for Linux, unchanged.** `host/` builds it with SDL2,
with no edits to `src/`, as a test bench for developers -- it is not a
release, and nothing publishes it -- the launcher, all 40 games
and every system screen run from the same code as on a board. Small stand-ins
for the ESP32 libraries replace the hardware. Touch reaches the firmware
through an emulated FT6336U, so `BoardTouch.cpp` runs its capacitive path
unchanged. Storage is one typed key-value store behind both Preferences and
the NVS API, so profile moves run the real code. The synthesiser plays
through an SDL audio queue sized like the codec board's DMA. A mouse is a
finger. A gamepad or the keyboard drives a cursor, and B is the BOOT key.
Wi-Fi is the computer's own radio. The Wi-Fi screen scans and joins through
NetworkManager (`nmcli`) or wpa_supplicant (`wpa_cli`), started with no shell
so an SSID cannot run anything. The firmware's three requests then run for
real: NTP over UDP, and the timezone lookup and update check over libcurl,
with TLS verified and no header added. Nearby works over Bluetooth LE: the
firmware's own beacon and scanner run on a NimBLE stand-in over Linux's raw
HCI socket, advertising from a random static address rather than the chip's.
`BRAINO_SHOTS` and `BRAINO_TAPS` save screenshots and replay taps, so a
screen can be checked without anyone at the window. Unlike
`tools/gen_screens.py`, those pictures are the firmware's own drawing. It is what
the Anbernic RG40XX V runs. `tools/check_licenses.py` now also requires the notice in CMake files.

**The Anbernic RG40XXV boots into Braino.** The host build cross-compiles for
aarch64 (clang against a glibc 2.31 sysroot), and `host/muos/` packs it for
muOS 2606 as a port. Launched once, it makes the console an appliance:
Startup becomes Last Content, so every boot goes straight to Braino; Braino's
splash replaces muOS's boot logo; and muOS's safe-mode counter is cleared, so
that the autostart does not give way to the menu on every third boot. The
D-pad moves a selector from button to button, tile to tile and key to key, the
header's Home, padlock, speaker and gear included, and the launcher's player name, which opens the player picker, and the stick moves a crosshair for what has no buttons, such as a chess board. A
taps under whichever is showing, B and Start go Home, X or R1 and Y or
L1 turn the launcher's pages forward and back, as does pushing either past
the right or left side, M moves to the next tab (or opens Settings where there are no tabs), L2 mutes,
R2 locks, pushing either against the top or
bottom of a list with a scroll bar scrolls it, and holding Select + Start for
three seconds leaves for muOS's menu. The splash is new: the
mark drawn from its vector artwork at the panel's own resolution, with a glow
that breathes while a loading bar fills, and the copyright line. Braino's
own volume on the volume keys is not done yet. The light ring around the sticks is Braino's status
LED: a rainbow by default, the firmware's green, red and rally colours over
it, dark when switched off in Settings or while the screen sleeps. It is also a
battery gauge, for as long as the charger is in and for ten seconds after it
comes out or a stick is pushed,
screen off included: lit as far round as the percentage in three bands, red,
orange and green, every LED at full strength, with one light stepping across the part yet to charge while plugged
in. Pulling the
charger opens it with a mood: angry red below 50%, a warm
orange breath from there, and a happy green run at 100%. The battery
badge shows the console's own fuel gauge, read through Linux's power-supply
driver, rather than a guess from the voltage. The power button turns the
console off, and Wi-Fi comes back if muOS stopped it. On the
console, Braino switches off muOS's web dashboard, mDNS, SSH, SFTP, terminal
and Syncthing and stops its time daemon, so only the firmware's declared
flows leave the device. Because its settings file is on a microSD card any
laptop can read, the Wi-Fi network's name and password and the admin PIN are
encrypted in it, with a key derived from the console's processor serial that
is never written down; the network is no longer saved in muOS's own Wi-Fi
settings, and a copy an older build left there is removed. When Braino
sleeps, the console's backlight is switched off rather than left lit behind a
black screen, and any button wakes it.

**The router is told `braino`, not half of the board's MAC.** Nothing in the
firmware named the Wi-Fi station, and the Arduino core does not leave it
unnamed: it sent `esp32-` (or `esp32s3-`) plus the low three bytes of the
Wi-Fi MAC as the DHCP host name, so every console wrote the identifying half
of its hardware address into the router's client list, and *System Info ->
Network* drew the same name on a screen that gets photographed for bug
reports. Every console now gives the one fixed name `braino`, set at boot and
again before each start of the station (`Board::applyWifiHostname()`), which
is where the core applies it. The Hostname row stays, reading what the Wi-Fi
stack actually holds, so it is the name to look for in a router's list.
`tools/check_privacy.py` fails if the name stops being a literal, if anything
else names an interface, or if the station is started without it. The Wi-Fi
MAC itself is still in every frame the radio sends; a router sees that for
any device. The bench probes are unchanged: they scan and never join a
network, so they give no router a name.

**The boards on the landing page launch games.** The picture of Braino on
three bare boards now plays: each board taps a tile on its launcher, the game
opens sideways as it does on a board standing upright, the board turns to
play it, and Home turns it back -- each in its own theme, a third of a loop
apart. `tools/gen_board_launch.py` draws every screen with `gen_screens.py`;
the still remains for reduced motion.

**The site's games move.** Every game card on the Games tab, and the six
stills on Home, now play a few seconds of the game -- a question answered
under a finger, a letter traced, the maze walked, a pair found, a piece
moved, the dice thrown -- with the still kept for readers who ask for
reduced motion. `tools/gen_gameplay.py` draws them with the same
`gen_screens.py` functions that draw the stills, given the state as a
parameter whose default is the still, so the 93 stills regenerate
byte-identical; `gen_site.py` refuses to build while a game has no
animation.

**The site's Privacy and Get started cards are animated.** Every Privacy card
-- Wi-Fi, Bluetooth, Nearby, games between consoles, the poke, local names,
scores and the page itself -- has a short loop showing what goes where and
what never leaves, and Get started's three steps and three extras show the
board, the data cable, the install, the speaker, the case and which way round
a battery plugs in. They are drawn by `tools/gen_site_anims.py` in the page's
own colours, and a reader whose system asks for reduced motion gets each
one's last frame as a still instead.

**The site's Games tab shows every game.** Each of the 40 has a card with
its screen, its one-line blurb and what it builds, grouped as the README
groups them; the row of names above links to each card. The "What it builds"
text is read from the README's game tables by `gen_site.py` rather than
written a second time, so the page and the README cannot disagree, and both
`gen_site.py` and `check_docs.py` fail when a game has no row or no still.

**The site has a Featured page.** `featured.html` lists every article, video and
listing about Braino -- Hackaday, FabScene, Geeky Gadgets, Hacktuber's video,
and the hubs and lists that accepted it -- each with the date it was
published, a screenshot taken on a stated date, the SHA-256 of that screenshot
and a Wayback Machine copy where one could be made, so a piece that later
moves or disappears is still shown rather than claimed. The data is
`site/featured.json`, the images are `site/featured/`, `gen_site.py` renders and
validates both, and `check_docs.py` fails a hash that no longer matches its
file. The landing page gained a Featured tab and a strip naming the
coverage.

**The attribution rule now says what it is for.** The agent instructions,
`CONTRIBUTING.md` and the pull-request template told contributors not to name
an AI tool in a commit's `Co-Authored-By:` trailer, and said it in words --
"leaves a trace", "records a human author" -- that read, cold, as an
instruction to hide the tools. A reader asked exactly that, in
[discussion 199](https://github.com/iamankushpandit/Gume/discussions/199)
and under the Hackaday article. The rule now states its reason: a trailer is a
claim of authorship and, under the GPL, of copyright, which a tool cannot
hold, and the accountable author is the person. The disclosure that the
project is built with AI tools, which the website already made, is now in
`NOTICE.md` ("How this is built") and the README as well, and the website
says it in plainer words.

**Go's info box says the whole message.** On the 9x9 board the box under
Captured showed one line of about fifteen characters and dropped the rest with
no sign, so "Tap groups that cannot live" read "Tap groups that" and "Waiting
for them to agree" read "Waiting for"
([issue 231](https://github.com/iamankushpandit/Gume/issues/231)). It now
wraps the message against the panel into two lines, centred in the box, and a
message too long even for two ends in a mark rather than losing words. The
message buffer was one character short for the two longest messages, which
had lost their last letter; it is now sized to what the box can show.

Percent's answer buttons also take their ink from the theme now. A right or
wrong answer was written in black on the green or red fill whatever the
theme, so on the themes whose success and error colours are dark the number
on the button went dark with them. It is `Ui::onFill()` of the fill, as on
every other quiz. And "Try again" was written in small type across the
middle of the question for as long as the red flash lasted; it is in the
strip along the bottom now, beside the score. The read-the-circle mock-up
draws the question where the game does, large and centred over the buttons.

**Scores shows whose scores they are.** The player's name and the `best` /
`worst` headings were drawn inside the first row, which was painted after
them, so on every board and in both orientations the screen showed five rows
and no name ([issue 143](https://github.com/iamankushpandit/Gume/issues/143)).
The rows already use all the height there is, so the name moved up to the tab
row, right-aligned beside the Mine and Device tabs, and the headings are gone:
best is green, worst is grey, and a game where lower is better says so in its
row. All five rows a page are kept. The Device tab's "Add a player to compete"
moved to the same place, and is left out on a panel too narrow to hold it
whole. The mock-ups had drawn the rows a row lower than the device does, which
is how this went unseen; they now match it. "lower is better" sat at a fixed
place in its row and ran under a best score as wide as `35moves`; it now goes
in the gap between the game's name and the score, as "lower wins" where that
is all that fits, and not at all where nothing does.

The same screen ignored the theme in two places: Switch player was a fixed
blue with white text, and the record holder's name, when it is you, a fixed
gold that disappeared on the light themes' cards. They are the theme's accent
and warning colours now. Scores is also on the theme sheets again -- they
asked for a screen called `scores` that no longer existed, and left it out
without saying so.

### The Attaky Core (experimental)

The same console on Attaky's modular handhelds. It reports this version as
`5.14.0+attaky` and is an experimental environment: CI builds it and
attaches the image to the run, and no release, installer or update manifest
carries it. First run on a Cyber Deck Plus on 2026-11-12.

**With the keyboard clipped on, the text fields leave the on-screen keypad
off.** A player's name, a Nearby peer's name, both admin PIN pads and the
Wi-Fi password used to draw the whole on-screen keypad beside a keyboard that
was already typing into them. When boot found the keyboard, those screens now
draw the field larger -- the PIN's dots too -- with "Type on the keyboard"
under it, and keep only what is not a key: OK or JOIN, Cancel or Back, and
Show on the password. The keyboard has its own Delete, so no DEL is drawn.
The module comes off and is looked for only at boot, so nothing is reachable
only by typing: a small button with a keyboard on it brings the keypad back
for the rest of that visit, and if the keyboard stops answering -- five
frames of failed scans, counted on the scan that already runs every frame --
the keypad comes back by itself and the log says `[keyboard] not answering`.
Other boards carry none of it.

**The Wi-Fi password keeps its symbols on screen beside the keyboard.** The
keyboard types letters in both cases, digits, space, and of the punctuation
only `,` `.` and `#`; it has no symbol layer. With the keypad off, the Wi-Fi
password screen therefore keeps the on-screen keypad's whole symbol page --
three rows, `!@#$%^&*()`, `-_=+[]{};:` and `'",.<>/?~\` -- in the space the
keys used, under the hint, reachable by touch and by the d-pad's selector, so
a password with `@`, `_` or `-` in it can be typed without bringing the
keypad back. Its field keeps its size. The names and the PINs take only
capitals, digits and space, all on the keyboard, so they need no such row.
The Wi-Fi screen's password phase moved into `WifiPassword.cpp` first: the
file had passed the 600 lines CLAUDE.md allows.

**Locked, the Attaky Core's own lights go out, and it stops holding sixteen
lines low.** With a Cyber Deck Plus locked and its panel dark, three lights
stayed on: one above the display, one on the gamepad, one on the battery
pack. Three things changed, and one cannot. The status LED's off is now
certain: the firmware used to record the colour before writing it, so a
single I2C write the expander did not take would leave the LED lit with
every later "off" skipped as already done; it now records only what the
expander took,
reads the LED's state back as the panel goes to sleep, and keeps asking on
every poll of the sleeping console until off is confirmed. The keyboard's
caps-lock light goes out while the panel sleeps and comes back on wake, by a
new `panelSleep` hook every module driver can take. The gamepad's lights are
left inputs, which is off as Attaky document their wiring, and since one was
seen lit the boot log now reports what those lines read -- `[gamepad] leds
as inputs: left P1=0x.. right P1=0x..` -- so they are driven only once that
has been read on a device. The battery pack's light is the charging
hardware's own, with no line the Core can reach.

With that build on the console all three lights were still on when it was
locked. The serial console's new `lights` command asks the hardware which of
them the firmware reaches: it blinks one light at a time, names each on the
log, tries the gamepad's undriven lines both low and high, and ends with
every light at rest. It works on every board, where it blinks the status
LED's three channels by name -- which is how a red and a green declared the
wrong way round is found.

Looking for those lights found something else. The Core has a second AW9523
expander, at 0x58, carrying the other chips' interrupt lines -- touch, the
motion sensor, the power module's gauge, the gamepad's and keyboard's
halves. The firmware reads none of them and had never written to that part,
but an AW9523 at that address powers up with all sixteen ports as outputs
driving low, so every one of those lines was held low against the chip on
its other end for as long as the console ran. Boot now makes them inputs and
switches that expander's interrupt output off, before the touch controller
leaves reset, and logs `[expander] 0x58 inputs P0=0x.. P1=0x..`. The board
profile gained `parkedExpander` for it, 0 on every other board, whose images
carry none of this. Not yet run on a device.

**Its keys work every screen, the way the RG40XX V's do.** The D-pad moves a
selector to every control -- buttons, tiles, keyboard keys, tabs, and the
header's Home, padlock, speaker, gear and player name -- and A presses it, as
a touch at its middle, so no screen changed. B is Home, L1 and R1 turn
pages, L2 mutes, R2 locks, Menu goes to the next tab, and Select with Start
held restarts: the RG40XX V's job table, now shared. Past a row's end is the
next page and past a list's end scrolls it. The selector's ring is painted
and unpainted in colours it knows, never by asking a screen to repaint --
the first version did that on the header and flashed the launcher -- and
takes the theme colour that stands out most against what it is on. This
replaces the launcher-only focus ring. The gamepad is read in full, from
Attaky's own Retro-Go map rather than the datasheet's six keys.

**In a quiz, the gamepad's four round keys answer, and the answers show
which.** Four answers in two columns and two rows are answered by the four
round keys between the D-pad and the face buttons, each the one in its own
corner, and every answer wears its key's symbol -- triangle, upside-down
triangle, circle, square -- so a young player can see which key to press.
No game changed for it: the runtime finds the four answers as they are
drawn and presses one as a tap. Only with the gamepad clipped on. Option,
the circle, had no name before and now does. The d-pad selector also
keeps System Info's tabs within reach after its list has been scrolled.

**The d-pad plays every game.** Every board's squares are stops for the
selector, so all 40 games play from the keys: Chess, Go, Backgammon and
Ludo pick up and put down with A, Tic-Tac-Toe, Whack A Mole, Microku, Piano
and the Elements table press the square selected, Maze steps the dot towards
it, and in Trace and Cursive the selector waits on the next dot and A draws
to it. Ludo's die, the GRE study card and Sea Battle's hand-over screen can
be pressed too. Every screen looks as it did, and a square is redrawn whole
when the selector moves on, so no piece, token or grid line is left with a
notch in it.

**A sixth board: the Attaky Core, as built into the Cyber Deck Plus -- not yet
run on hardware.** Attaky's modular handhelds are an ESP32-S3 (the same N16R8
module as the Freenove board) with a 2.0-inch ST7789 at 240x320 and an FT6636
capacitive touch controller, so Braino's four hard requirements are met as
they stand. The profile, `include/boards/attaky-core.h`, was written from
Attaky's published datasheets and hardware catalog before a device was
available here, and every pin agrees with the two firmwares Attaky ship for
it; `docs/boards/Attaky-Core.md` lists the four things a person holding one
has to confirm. Touch, the display and the SD slot are wired. The keyboard's
up-arrow Shift, tapped on its own, now turns caps lock on and off, with the
left half's LED green while it is on; held with a letter it still shifts
that one letter. On the first
device red and blue came out exchanged, so the panel's colour order is BGR,
not the RGB that Attaky's Retro-Go init suggested.

**One firmware for every Attaky build: what is clipped on is found at boot.**
Every Attaky module this firmware knows -- the keyboard, the gamepad, the
Power module's fuel gauge, and each Expand module (Media I/O, LoRa/GPS,
FM/AM) -- is now one entry in a module table (`src/hal/modules/`), with a
name, a boot-time probe and what it gives the console. The board profile says
where each module could be; boot decides whether it is there, and nothing a
module gives is used unless its probe found it. The keyboard, gauge and
Expand checks moved behind the table and behave as they did -- the same
probes, the same `[keyboard]`, `[battery]` and `[expand]` log lines -- and a
module Attaky adds later is one driver file plus its addresses in the profile,
with nothing else changed. **System Info -> Board** and a new **About ->
Modules** page list every module and whether it was found, read from the
table. Not yet run on a device.

**The Attaky Core reads its gamepad.** Every key, held, joins the Core's own
keys as one set that turns with the screen exactly as the Core's do. One
register a half per frame, from the two TCA9555s at 0x22 and 0x26, and only
when the module answered at boot.

**No Attaky code in any other image.** The key routing, the keyboard and
gamepad, the expander LED, the fuel gauge and the module table are behind
board-header macros defined only for the Attaky Core, so the other five
product images carry none of it: no symbol of it in their ELF, and their RAM
is back to `dev`'s figure.

**The Attaky Core's battery badge reads its power module.** It has no
divider: the power module reports the cell on the touch bus, through a
MAX17048 fuel gauge on the Standard Cell 1.0, an INA219 on the Standard Cell
1.1 (the one seen on the first device) or an INA226 on the 18650 Cell. The
firmware identifies whichever is fitted, as Attaky's Retro-Go does, and an
INA's voltage goes through the LiPo curve. A full Standard Cell 1.1 reads
4.07 V -- its full-charge light was lit and the deck showed 87% -- so for that
module the curve's top is 4.07 V, measured; below 70% nothing changed. `BatteryProfile` gained `fuelGaugeAddress` (0 on every other
board), and on a board that names one the battery task reads the gauge's
cell voltage and state of charge instead of the ADC, and shows the state of
charge directly rather than through the LiPo curve -- with the same deadband
and the same low and critical thresholds. A gauge that does not answer, which
is what an unclipped power module looks like, is no reading: no badge and no
warning, never an empty cell. The five ADC boards sample, filter and display
exactly as before. Not yet run on a device.

One thing about it was new to the board contract. Its touch reset is a port
on an AW9523 I2C expander rather than a GPIO, so `TouchProfile` gained
`resetExpanderAddress` and `resetExpanderPort`, every board fills them in,
and `Board::begin()` drives the reset through the expander with the same
hold-then-release a GPIO reset gets. Every CI build of a product environment
is now also packed as a release would be and attached to its run for 30
days, so someone holding a board nobody here has can flash the build its
pull request was checked against.

**The Attaky Core's keys come through `KeysProfile` and
`Board::pollControls()`**, which reports what is held and turns each
direction for the current screen rotation the way touch already is; boards
without keys compile the key paths away.

**The Attaky Core makes sound -- not yet heard.** Its Media I/O module has an
NS4168 class-D amplifier that decodes I2S itself, with no codec, no MCLK and no
enable line, which neither audio backend could drive. A third,
`GUME_HAS_AUDIO_I2S`, is the codec path with the codec taken out: the same
synthesiser, the same `braino-audio` task and the same `generateBlock()`, into
standard 16-bit I2S on BCLK IO17, word select IO21 and data IO18 at 16 kHz,
with volume applied as a linear multiplier in software as the built-in DAC
does. The volume ceiling is a cautious 50% until it has been set by ear on
the device. `GUME_HAS_AUDIO` now answers "does this board have sound?" in one
place, and `BoardConfig.h` refuses a board that states two backends.

**A clip-on keyboard types into the text fields.** On a board that can carry
one -- the Attaky Core, with Attaky's keyboard module -- a player's name, a
Nearby peer's name, both admin PIN pads and the Wi-Fi password take typing,
with Delete and Enter as DEL and OK. The name fields accept what their
on-screen keypad offers, capitals, digits and spaces; the password takes
exactly what is typed. The on-screen keypad stays everywhere: the module
clips off, so the firmware probes for it at boot. The keyboard is read in
the loop at one register a half while nobody types. Boards without one carry
400 bytes for it. Not yet run on a device. The Wi-Fi and Profiles screens
were each split into two files first, past the size CLAUDE.md allows.

**The Attaky Core's power key locks it.** A short press of the power key
does what the on-screen Lock button does: the panel goes dark and wakes to
Hold to unlock. It is read beside the D-pad, from P0_7 of the same expander,
through a new `KeysProfile::keyPower`, and follows BOOT's rules -- it wakes
the panel and stops the saver like any key, does nothing on the lock screen,
and reaches nothing touch cannot. The long press is Attaky's hardware power
switch and is left alone. Not yet run on a device.

**The Attaky Core's status LED lights.** The LED is on the same AW9523 as
the keys (red P1_0, green P1_1, blue P1_2, common anode), so `RgbLedProfile`
gained `expander`: 0 for an LED on GPIOs, as every other board has, or the
expander's address, in which case `r`/`g`/`b` are its ports. It is driven in
the expander's GPIO mode, each channel on or off, so a colour shows as the
channels at least half as bright as its brightest; the `beepOk()`/
`beepError()` pulses and the saver's rally colour work as on the other
boards. The driver reads, modifies and writes only those three bits, and
`BoardConfig.h` refuses an LED port that is the touch reset, which sits
beside them on P1_3. The bus is written only when the colour changes. Not
yet run on a device.

**The Attaky Core leaves the SD slot and the speaker alone if another module
owns their lines.** Three of Attaky's Expand modules share IO5-8, and this build is for
Media I/O, so on a Core wearing the LoRa/GPS or FM/AM module the SD slot's
bring-up would clock someone else's chip. Before the slot -- and before
audio -- the firmware now looks for both, without driving anything they own,
as Attaky's module-detection guide sets out: the FM/AM tuner answers at 0x64
on that module's own I2C bus, and the GPS sends checksummed NMEA on IO17
unasked, which is listened to for 1.5 s with the pin an input. Finding either,
or being unable to ask, skips the SD slot and the I2S amplifier for the boot
-- the amplifier's IO17/IO18/IO21 are the GPS UART and LoRa interrupt on one
module and the tuner's I2S on the other -- and logs `[expand] module=...
sd=skipped audio=skipped`, so the firmware runs on Attaky's LoRa and radio
builds of the Core, silent and without SD. Media I/O cannot be recognised, so
finding neither brings both up as before. A new `ExpandProbeProfile` says what to look
for; every other board fills it with nothing and pays nothing. It adds 1.5 s
to the Core's boot. Not yet run on a device.

## 5.12.4 — 2026-10-12

**The screen turns to all four positions.** *Settings → Device* offered
Landscape and Portrait, which are the two positions with the USB socket where
the board profile puts it. An enclosure that holds the board the other way up
had no answer, and there are many such enclosures for these boards (asked for
in [issue 191](https://github.com/iamankushpandit/Gume/issues/191)). The same
button now steps through four -- Landscape, Portrait, Landscape 180, Portrait
180 -- split left and right like the theme button beside it, so one tap too
many is one tap to undo.

Portrait still applies to the menus only, because every game is drawn for
landscape. The half turn applies to everything, games included: landscape
turned over is still landscape. Touch needed no change -- `pollTouch()` has
mapped all four rotations since the first board, and two of them had simply
never been asked for.

It is one new global setting beside the layout, off by default, so a console
that upgrades sits exactly as it did. `set flip on|off` sets it from the
serial console, the boot banner prints `flip=`, and System Info's Layout row
names the position. Nothing about it is transmitted. The touch calibration
wizard is unchanged and still draws in its own fixed rotation.

**Percent stops announcing the answer.** In the round that asks a player to
shade the circle, the OK button turned green the moment the shaded amount
matched the target -- before anybody had pressed it -- so the round could be
finished by tapping + until a button lit up, and nothing was being asked
([issue 183](https://github.com/iamankushpandit/Gume/issues/183)). OK is now
one colour whatever the circle shows. Pressing it on the wrong amount turns it
red for half a second; before, a wrong press there changed nothing on the panel
at all. The minus and the tick on that round's buttons were characters the
panel's font does not carry, so they are now `-` and `OK`.

The same game gave the answer away in two more places, and both are closed.
The round that asks "25% of 40 = ?" printed 10 in the middle of the circle,
beside the four buttons asking for it; the circle now carries only its shading.
And in both multiple-choice rounds a wrong tap flashed the *correct* button --
in red, so it told the answer and mislabelled it at once. The button that was
pressed is the one that flashes now.

## 5.12.3 — 2026-09-15

**No ages.** The documents put numbers on the people using the console: a
range beside every game in the README, and ages throughout the design notes.
They are gone. A game's row now says what it is and what it builds. Where a
note compared two players, it compares a younger player with an older one;
elsewhere it says young player. The checklist in `CLAUDE.md` and `AGENTS.md`
no longer asks for an age with a new game. Prose only: nothing on the panel
ever showed one.

**Players are players.** The comments and documents described the people
holding the console by age rather than by what they are doing on it. They
now say player, or young player where the age is the point of the sentence --
a finger on a resistive panel, a first chess game, a word being traced. It is
prose throughout: no string on the panel changed, so the console behaves
exactly as before and its image differs only in the build stamp.

Four occurrences are not about people and are left as they are: the NVS key
that stores how many profiles exist, which a rename would reset to zero on
every console that upgrades; a search-tree variable in the chess engine; a
CSS selector in the landing page; and one of the short words Trace asks a
player to write.

## 5.12.2 — 2026-09-15

**Administrator, not adult.** The nearby-play lobbies told a player that
"an adult" could switch Beacon and Nearby on, and the docs said the same about
whoever holds the admin PIN. The role is the administrator -- it is what the
PIN, the profile and Settings already call it -- so that is the word now,
everywhere it names the role.

The lobby note could not simply take the longer word. It is drawn in font 1,
six pixels a character and unfitted, on a 320-pixel canvas, and four of the
five were already wider than that: "Nobody nearby. An adult can switch Beacon
and Nearby on." is 336px, so Chess and Sea Battle were losing characters off
both ends of the panel before this change, and Backgammon and Go at 324px
were losing one. All five now carry Ludo's shorter wording, "An administrator
can switch Beacon and Nearby on." -- 294px, inside the canvas with room to
spare.

Two occurrences are left alone because they are not the role: `adulterate`
in the GRE word list, and a comment in `ChessGame.h` about chess programs
written for adults.

**A licence notice may not break the file it is written into.** Three of the
repository's four SVGs did not parse, and `tools/check_licenses.py` -- the
tool that exists to protect them -- is what broke them. Two faults: `--`
cannot appear inside an XML comment, and the notice uses it as an em dash;
and `prologue_len()` counted lines, so an SVG whose DOCTYPE wraps across two
got the notice spliced into the middle of it. A browser neither renders a
malformed SVG nor reports one, so the image is simply absent -- the landing
page's header logo shipped as a broken image beside its own wordmark, and
`tools/braino-badge.svg`, which the firmware's product mark is generated
from, was unreadable too. The checker now parses every tracked SVG and fails
on one that will not render.

**The mock-ups draw the real Home and Settings icons.** The generator drew
the word "home" in a box and a bare circle for the gear; the device draws a
house and an eight-toothed gear. The top bar is on every still, so the
placeholder appeared 91 times in the strip a reader looks at first. Both are
now ported from `Ui::drawHomeIcon()` and `Ui::drawGearIcon()` rather than
approximated -- the same repair as the launcher tiles above, one level up.

**The landing page shows the product, on the boards people own.** A lineup
of the supported sizes built from the case meshes, so the proportions are the
hardware's rather than a drawing's; and Braino running on bare boards,
composited onto the manufacturers' own front views, three boards in three
different themes. A board needs neither case nor battery to run this, and the
page now shows that instead of claiming it. The header carries the product
mark itself. `in-hand-flags.jpg` was shot under an orange lamp and has been
relit. The flasher is untouched: the same pickers, the same ids, the same
manifest.


**The launcher mock-ups draw the real icons.** Every launcher still -- the
wide one, the tall one and the 3x3 portrait grid -- drew a plain blue circle
in each tile, where the device draws cards, coins, a tricolour, a sudoku grid,
a ruler. Those three images are the picture of the product in the README
gallery, on the installer page and in every theme sheet, so the front page has
been showing a launcher that does not exist. `tools/gen_screens.py` now ports
the nine front-page icons from `src/ui/LauncherIcons.cpp`, keeping that file's
palette, its two-pixel stroke rule and its 36px box rather than inventing new
ones.

It was found by trying to composite a generated still onto a photograph of a
real device: the photo showed icons and the mock-up showed circles, which is
the comparison no check performs.

An icon that is not ported yet now **stops the build** rather than falling
back to a circle. The silent fallback is exactly how this shipped -- a
placeholder that looks deliberate is indistinguishable from art, and it sat on
the landing page for months.

**There is no 5.13.0, and there will not be one.** 5.13.0-SNAPSHOT was opened
after 5.12.1 and then published to `main` as the landing-page change rather
than as a release, so the number was spent without a tag ever carrying it.
Reusing it would mean two different sets of bytes answering to one version --
the snapshot some people flashed from the installer, and a later release --
which is the one thing a version number exists to prevent. The next minor
release is 5.14.0; this one is a patch on 5.12, so it is 5.12.2. A gap in
the sequence costs nothing; an ambiguous number cannot be repaired after the
fact.

**A new landing page.** The installer page now leads with what the thing is
rather than with a wall of mock-ups: the 4 MB line, a one-minute video served
from the site itself, and one chapter per question a reader actually arrives
with -- which board, what it teaches, who decides what a young player can open, what
two consoles do in the same room, and what the case costs to print. The
flasher is unchanged behaviour for behaviour: the same board/firmware/version
pickers driven by the same generated `BUILDS` list, the same per-board
`esptool` command, the same warning when an older release is selected.

**Ninety-one mock-ups became six.** The old page showed every generated still
it had -- a wall of twelve at the top, three on each of the forty game cards,
three on each of the nine system screens. They were honest and they were
exhausting, and a reader deciding whether to buy a board does not need to see
the Settings sound tab. The page now shows six chosen ones, larger, and the
game list is simply every game's name, set as type. The README gallery is
still the place for all of them, and it is linked from the section.

Nothing became hand-written in the move. The names, the counts, the board
list, the version, the build figures and the six stills are all still filled
by `tools/gen_site.py` from the firmware, and `check_docs.py` still fails if a
placeholder is dropped or a version number is typed into the template. One
check did change meaning: a still on disk that the site does not show is no
longer an error, because the site deliberately does not show most of them.
What that rule protected has not moved -- `check_screens()` still fails when a
still has no generator entry, when a generated one is missing, and when a
playable game has no screenshot at all.

**The page says how to reach a person.** A Contact section, and the same two
addresses in the footer: the GitHub account and `esp32.gume@proton.me`, with
an issue named first because it is public and the next person with the same
board finds the answer.

The photos, the hero video and the A2 poster live in `site/assets/` and are
published from the Pages origin, so the page still fetches nothing from a
third party on load except the Install button's own code. YouTube is a
click-to-play facade: nothing from Google is requested until the reader
presses play, and then from `youtube-nocookie.com`. `gen_site.py` checks the
asset folder both ways, the way it already checked the stills -- a referenced
file that is not there is a broken image on the landing page, and a file
nothing references is weight in every clone.

## 5.12.1 — 2026-09-13

**A licence release. The console does exactly what 5.12.0 does.** Across
`src/`, `include/`, `lib/` and `test/` this change removes no line and adds
only comments, so nothing compiled behaves differently -- what moves in the
image is the version string and the build stamp, and the flash figure is
5.12.0's to the byte. It is tagged rather than held on `dev` because a
notice nobody has a copy of is not a notice.

**Every file now states its own licence.** The repository has been
GPL-3.0-or-later since it was published and LICENSE, NOTICE.md and the README
all said so, but none of that travels: what reaches a stranger is one file --
a `.cpp` pasted into a forum answer, a script copied into another tree, a page
of documentation lifted into a wiki -- and an unmarked file carries no author,
no terms and no way back to either. Every source file, header, script,
workflow, `platformio.ini`, the site template and the SVGs now carry an SPDX
notice naming the licence, the holder (iamankushpandit), where the work came
from and what reuse requires; documents carry the same four facts as a visible
footer, because a reader lifting a paragraph out of a rendered page never sees
an HTML comment. Nothing about the licence itself changed -- the grant is the
one that was already there, written where it can be seen.

`tools/check_licenses.py` is both the check and the fix (`--fix`), runs in CI
on every pull request and at release, and is imported by every generator so
that regenerating a table cannot quietly strip the notice.

## 5.12.0 — 2026-09-13

**Two new games, and two old ones taught to get harder.** The catalogue is 40.

**Space** asks forty-four questions about the solar system and the layers of
air above it, and answers every one of them. Right or wrong, the tap is
followed by a plain sentence: that Venus beats Mercury because its clouds hold
the heat in, that the ozone doing the work is in the stratosphere, that the
Space Station orbits inside the thermosphere. The atmosphere is in there with
the planets deliberately -- "where does space start" and "how far up does the
air go" are one question, and a quiz that answers one and not the other leaves
the join out. Three levels, so a younger player is asked which planet is red and
never about the Karman line.

**Roman** runs both ways: read a numeral, or write a number as one. The symbol
key and the rule for the level stay on the screen the whole time, because at
this age reading the notation is the skill and remembering seven letters is
not. Every answer is followed by the number taken apart -- `XIV = X + IV = 10 +
4` -- and the wrong answers are the mistakes young players actually make rather than
four numbers picked at random: XIV read as 10 + 1 + 5, and 44 written as
XXXXIV. Five levels, each adding the next letter.

**Math now asks word problems.** From level 2, about one question in three
arrives as a sentence -- "Nia has 21 shells and gives 8 away. How many are
left?" -- over the same arithmetic, the same four buttons and the same scoring.
Level 1 stays pure sums on purpose: a young player still working out that 3 + 4 is 7
is being asked to read as well, and at that stage the reading is the harder half.

**Shapes has four rounds instead of one**, each taking an easy cue away. The
four everyone knows, then four told apart by side count -- pentagon, hexagon,
heptagon, octagon -- then the lookalikes a young player calls circle and square until
somebody makes them look twice, and finally concave against convex with the
word on the row. Level 4 always deals two of each family, because the word is
only a lesson when it tells two rows apart.

**Going idle ends an admin session.** An administrator who unlocked the admin profile
kept it across the screen saver and across panel sleep, so the console could be
put down with Settings open and picked up by anybody: every device switch, the
per-player game lists and the profile controls, with no PIN asked. `begin()`
already refused to *boot* into admin for exactly this reason -- being admin is
not evidence about who is holding the device -- and an idle timeout is the same
fact arriving a different way. Both idle entries now drop to Guest, so the
saver, panel sleep, the Lock button and the lock screen's own timeout are all
covered. The lock screen never closed this and was never meant to: it is an
accidental-touch guard whose hold is deliberately not a secret.

Coming back therefore starts the screen over rather than resuming it, which is
the answer the serial console already gave when a profile changed underneath a
screen. That is not tidiness. Settings' change-PIN pad sits *above* that
screen's own admin gate, because only an admin can reach it -- a resumed pad
would have handed the next person the PIN itself.

**And the Math question panel stopped eating its own border.** The panel
occupied rows 76..129 and the prompt strip below it was cleared from row 125,
so every answer erased the bottom five rows of the question -- its border
included -- and nothing put them back until the next question. It had been
there since the screen was split, on every board, and it cannot appear in
`docs/screens/` at all, because a mock-up draws elements in isolation with no
clear rectangles. The stack is derived from one set of constants now, with two
`static_assert`s that fail if the overlap is reintroduced.

## 5.11.0 — 2026-09-12

**About calls two-console play experimental, on the device.** It is the one
thing shipping here that has not been exercised end to end on two boards since
the defects in it were fixed, and the note below has now carried that check
over three releases. Saying so where the owner reads it is the honest way to
ship it: a feature that sometimes fails to connect is a disappointment when it
was promised and a curiosity when it was labelled. The claim being qualified is
two consoles, not the radio -- the beacon, the Nearby list and a poke are
mature. The line comes out when the check has actually been run.

**Chess has a computer opponent, at two levels.** It is the only strategy
game here that did not -- Go has two levels, Ludo two, Backgammon one -- so a
young player with nobody to play sat in front of a board that could not move. The
lobby gains a *Play the computer* row and two chips: Level (Easy or Medium) and
which colour you take (White, Black or Random, resolved once at the start and
then stored as the colour, so a restored game cannot hand you the other side).

`ChessGame.h` used to state that there was no computer opponent and that this
was a decision rather than an omission, because a search worth playing "would
have to run across frames or on its own task". That was the answer rather than
the objection: Go had already shipped exactly it. Medium is alpha-beta to three
plies, split at the root so one root move is scored per slice and the screen
stops when the frame's 4ms budget is spent -- a partial result can never be
mistaken for a finished one. Easy is one ply plus a look at what can be taken
straight back, so it will not hang its queen on move four, and it chooses at
random among moves that score alike so it does not open identically every game.

Both are deliberately weak. A console that beats a young player every time is
a worse product than one they beat half the time.

**The rules are now pure, and provably.** `ChessRules.cpp` carried a comment
claiming it could be compiled on the host "if it were ever needed to" while
including `ChessGame.h`, and therefore `Game.h`, `Ui.h` and TFT_eSPI -- the
function bodies were honest, the translation unit was not, and nothing could
tell the difference until something tried. The rules moved into `namespace Ch`
in `ChessRules.h` with the engine beside them in `ChessAi.cpp`, both including
`<stdint.h>` and `<string.h>` and nothing else, and
`test/host/chess_rules_test.cpp` compiles them with a host g++. The test is
what proves the purity, since it will not build if an Arduino header returns.

Chess saves grow two bytes and `SAVE_VERSION` goes to 4, so a game in progress
across the upgrade is retired rather than misread -- which is what the fixed
layout is for.

**Find my Braino.** The Nearby screen's peer list gains a *Find* beside each
*Poke*. A poke was only ever a blip and a banner -- fine for nudging somebody
who is holding their console, useless for the case everybody actually has,
which is a console down the back of a sofa. A find makes the far end ring a
bell every 1.5s for 20s, blink its case LED and wake its screen, and any touch
or the BOOT key stops it.

Nothing new goes on the air. A find is the same poke with one reserved flag bit
set -- the payload is already exactly 31 bytes and had nothing to give -- so
what changed is entirely what the receiving console does about it. The layout
version is deliberately *not* bumped: a reader rejects the whole manufacturer
block on a version mismatch, so bumping it would have made consoles either side
of this release invisible to each other in Nearby, while a console that does
not know the bit simply pokes as it always did.

**A find will unmute a muted console, and mute it again when the alert ends.**
A console that has been silenced is precisely the one that cannot be found, so
the alert flips the switch to answer and `NearbyPlay::dismissAlert()` -- the
single place an alert can end, whether by touch, by the BOOT key or by timing
out -- puts it back. The one-gate mute rule is intact: nothing reaches past
`Board::playSound()`; the switch itself genuinely changes and genuinely
returns. **Settings > Sound > Find alert: Quiet** opts out, leaving the banner
and the LED.

`Sound::Bell` is the first cue in the vocabulary meant to be heard from another
room rather than by whoever is holding the device.

**Three refactors landed first**, each its own commit and none of them changing
behaviour: `BleBeacon.cpp` (648 lines) splits into the radio and
`BleBeaconPayload.cpp`, which now holds the advertisement's one description and
`decode()`, its exact inverse, alone in one file; `AppRuntime.cpp` (671) gives
up the header banner to `AppRuntimeNotify.cpp`, where the three things that can
raise one and the priority between them sit together; and `BoardAudio.cpp`
(1456) becomes the synthesiser, `BoardAudioBackend.cpp` for the codec, I2S,
amplifier and DAC, and `BoardAudioCues.cpp` for the vocabulary -- so adding a
sound now touches one file and no hardware.

**The Wi-Fi badge no longer floats away from the network it describes.** On
the Wi-Fi screen it was pinned at the right-hand edge of the design while the
SSID was left-aligned, so it sat alone with the width of the row empty between
them -- it was reported off the panel as an icon hanging in air, and portrait
made it worse, because that screen stretches a 320x240 design onto the panel
one axis at a time while the glyph stays a fixed 15px. It is now placed off
the measured width of the SSID and clamped at the right, which is what the
sync badge on the row below already did.

**The system apps have portrait mock-ups.** `docs/screens/` had exactly one
portrait image out of 73 -- the launcher -- while CLAUDE.md requires every
system app to work in both orientations, so for Wi-Fi, Settings, Scores,
About, System Info and Profiles the portrait half of that rule could not be
checked without flashing a board. `tools/gen_screens.py` now renders all six,
each restating its own screen's layout arithmetic at 240x320 rather than
re-imagining it, so a number that does not survive a narrow panel shows up as
a broken picture instead of a plausible one. Two already do: the Scores best
and worst columns are drawn at a hard-coded x=244 and x=306, both off a 240px
panel, and the top bar's title floor lets the title run under the clock.
Neither is fixed here; the mock-ups are what make them visible.

**Both of those are now fixed.** Scores draws its value columns off the row's
own right edge rather than at a typed-in x, and offers the second column only
when the row can hold two numbers beside a game name -- a truncated score is
not a smaller score, it is a wrong one, so a 240px panel shows bests alone
rather than two half-numbers. The Device tab had the same fault at x = 236 and
x = 312 and is fixed with it. The top bar no longer floors the title width at
32px: on a narrow panel that floor was wider than the gap before the clock, so
the floor won and the two were drawn on the same pixels. Where there is not
room for both, the clock gives way -- it is repeated on the launcher header
and in Wi-Fi, while the title is the only thing that says which screen you are
on -- and its sync badge goes with it, since a tick with nothing to qualify
says nothing. Landscape is untouched: at 320px the gap is never that small.

**The system apps are no longer called games.** `WifiGame`, `SettingsGame`,
`ProfileGame`, `ScoresGame`, `AboutGame`, `SystemInfoGame`, `NearbyGame` and
`LauncherGame` are `WifiApp`, `SettingsApp` and so on, files included. They
are `Game` subclasses because that is the screen lifecycle every screen here
shares, and they always will be -- but Wi-Fi is not a game, and a reader has
no way to tell which of the names in `GameInstances` are things a young player plays
and which are the console's own screens. The playable catalogue keeps `Game`,
so the distinction now shows in the names. No behaviour changes.

**Two placements the mock-ups and the panel disagreed about.** The mute
control in the launcher's portrait header sat at `lW-96`, beside nothing and
above nothing, and read off both the 2.8-inch and the 4-inch as an icon
floating in an empty row; it now takes the padlock's column, derived from
`lockRect()` so the pair cannot drift apart. It stays on the profile-name row
rather than joining the badges, because at 240px that row is full by x=155 and
the padlock starts at `lW-64` -- about 20px for an 18px glyph. And the lock
screen's battery badge is back at the top right, level with the middle of the
mark: in the bottom corner it shared a row with a footer that is centred across
the full width and deliberately picks the widest wording that fits, so the two
were laid over each other on a narrow panel.

**Go.** The thirty-eighth game: 9x9 everywhere, 19x19 on the 4-inch console
only (`GoGame::BIG_BOARD_AVAILABLE`, from the panel's physical width -- a
point on 19x19 is ten logical pixels from its neighbours and only a big
panel makes that a target). Five rule sets on one chip -- *Capture 1*, *3*
and *5*, first to take that many stones, the form taught in schools; *Area*,
stones plus surrounded points plus 5.5 komi; *Territory*, which ends with a
marking phase where both players agree which groups cannot live -- and two
computer levels: Easy is heuristics that never fill an own eye, Medium plays
random games from the best dozen points, a few per frame so a move takes a
moment and never a frame, and the same playouts are its opinion of the dead
stones. A stone is placed in two taps, ghost then confirm, because a
misplaced stone is for ever and a resistive panel misplaces; on 19x19 the
panel magnifies the five-by-five around the ghost and has a Place button.
Repaint is per point. Undo takes back your move and the computer's reply.
Nearby play rides the existing two-player service with an eleven-bit word
across its two six-bit fields, so a 19x19 point fits and the service's own
presence and ending words cannot read as a move (`Go::Net`,
static_assert'd); the marking phase travels as dead-group toggles and an
accept from each side. Score is wins against the computer, per profile. The
rules and the computer are pure C++ with a host test beside Backgammon's.

**A nearby game whose other console goes quiet now pauses and says so.** A
flat battery or a young player walking out of range cannot send anything, and until
now Chess, Sea Battle and Backgammon sat on "is thinking" for ever when it
happened. The nearby service now reports how long each peer has been silent
(`nearbyPeerSilentMs()`, from the scanner's own `lastSeenMs`, which it had
been recording all along) and a shared `NearbyWatch` turns that into the same
three states in every game: heard within six seconds, play on; quiet longer
than that, the game pauses under a card naming who it is waiting for and for
how long, with *Keep waiting* and *End game*; dropped by the scanner after 45
seconds, out of range. Waiting has no time limit, and a console that comes
back resumes where it stopped -- the moves were on the air all along, so
nothing is re-sent. Nothing new is transmitted for any of this. Chess and Sea
Battle were split into several files first, along Backgammon's lines, because
both had passed the size the modularity rule allows.

A Ludo table pauses whole for one quiet console, because a seat that cannot
acknowledge the last turn stalls everyone anyway. Once that console has been
gone 45 seconds the host is offered *Play without* it: the seat becomes a
computer seat the host plays, said to the table as a numbered turn
(`Ludo::Net::takeoverFrom`, a new meaning for the field the moves already use,
no payload change), and the console that left is sent to its lobby if it
returns, told why. Ludo's save format is version 3 for the dropped chairs.

The one silence that can be seen coming is your own, so every nearby lobby's
footer says "Battery low: a nearby game may not finish" when the board's own
low-battery threshold is crossed (`AppContext::batteryLow()`, from the
published snapshot, never the ADC).

**Every supported board has its own page, and its pin table cannot drift from
the firmware.** `docs/boards/` has a page per board: how to recognise it by
screen size, touch and USB ports, what has been checked on hardware, and its
sources -- LCDWIKI, Freenove, Random Nerd Tutorials -- each with the date
checked and a Wayback Machine copy where one exists, because vendor pages
move and vanish. The facts table, the GPIO table and a pin diagram on each
page are generated by `tools/gen_board_docs.py` from the board's profile and
its `platformio.ini` section, the same two files the firmware is built
from; `--check` runs in CI. The pictures are our own: the vendors state no
licence for theirs, so they are linked rather than copied. Photos of the
boards can be added to `docs/boards/img/`; the tool strips their metadata --
EXIF can hold a GPS position or a name -- and CI refuses one that still
carries any.

**Still outstanding, carried over from 5.9.0 and 5.10.0:** a two-console
regression check of nearby play -- which is why About now calls two-console
play experimental rather than letting the owner find out. Two defects in that path were fixed late in
5.9.0 — the acceptor never published its ply-0 answer, and a peer's turn was
recorded only on the sighting that first brought it into range — so the code
that shipped is not the code that was exercised on two boards, and it is the
headline feature of that release.

**Also outstanding: the boot banner should carry the device's stored STATE,
not just its identity.** Diagnosing the 5.9.1 panel bug took far longer than it should
have, because four boards on one commit produced four healthy, nearly
identical logs while looking different from each other. Everything that
changes what a screen shows — theme, brightness, layout, idle timeouts, mute
— lives in NVS, survives a flash, and appeared nowhere in the log. A
`[boot] state=` line was written during that investigation and used to rule
out the theme hypothesis; it wants committing properly, with profile names
deliberately left out for the same reason the SSID already is.

## 5.10.0 — 2026-09-11

**Two new games, both playable across the room, on five boards that have
each been run on hardware.** Ludo seats two to four -- any of them the
computer -- and plays across up to four consoles; Backgammon plays on one
console, against the computer or against a console nearby. Neither changed
what goes on the air: the dice are worked out on every console from a shared
seed and never sent. The two 2.8-inch resistive boards gained sound, the
battery badge shows its percentage and nothing it had to guess -- and none
at all on the dual-USB CYD, which has no battery hardware -- and a board can
now be asked what it is, or set up entirely, over its USB cable. 37 games.

**Only boards that have run on hardware are supported: five, down from
seven.** The ESP32-2432S028R (micro-USB, ILI9341) and the ESP32-2432S028Rv3
(ST7789) profiles were written from published pin maps on 2026-08-26, while
the dual-USB CYD was being brought up. That board turned out to be neither and
got its own profile, `esp32-2432s028-inv`, and the two guesses stayed behind:
built by CI, offered by the web installer as supported, and never once run on
a board. Their profiles, board sections, product and bench environments, and
installer entries are gone. What is left is exactly what was flashed and
checked for this release, and the README and the installer's picker now
describe each by what you can see on it:

| Screen | Touch | USB | Board |
|---|---|---|---|
| 4-inch | resistive | one USB-C | E32R40T |
| 3.2-inch | resistive | one USB-C | E32R32P |
| 2.8-inch | capacitive | one USB-C | Freenove FNK0104B, also sold as LCDWIKI ES3C28P |
| 2.8-inch | resistive | one USB-C | E32R28T-1 |
| 2.8-inch | resistive | USB-C and micro-USB | ESP32-2432S028, inverted panel |

A board comes back when someone who owns one runs it.

**The dual-USB ESP32-2432S028 has no battery badge, because it has no
battery hardware.** Its battery and RGB LED pins had been copied from the
E32R28T-1. Measured on the board with a pack and USB connected, GPIO34 read a
steady 0.21 V where a battery behind the assumed 2:1 divider would read about
2 V -- on a CYD that pin is the light sensor -- so the gauge had been showing
a light level as a charge. Its profile now declares no battery sense, and a
board without it shows no battery badge anywhere -- top bar, launcher, lock
screen, screen saver -- no low-battery warning, and one "None - use USB
power" row in System Info instead of four readings of nothing. The header
layouts, which already pack themselves off the badge's measured width,
close the gap on their own. Run this board from USB power; the README
suggests a power bank for portable use. The LED now follows the published
CYD order, red IO4, green IO16, blue IO17.

**Mute is one tap from wherever you are.** A speaker on the header, beside the
padlock, on every screen and on the launcher: it shows a slash when the console
is muted and waves when it is not, so "is it muted?" is answered by looking
rather than by making a noise. It is deliberately **not** behind the admin PIN.
The reason sound is a device setting rather than a per-profile one was always
that the speaker belongs to whoever is in the room, and the room -- a parent on
a call, a sibling asleep, a bus -- is exactly who needs it; the alternative to a
tap was taking the console away. It is also the safest thing here to hand over:
instantly reversible by the same tap, with its state on the screen. The pixels
came out of the screen title, which is now shorter in a game.

**One size for a status glyph, one size for a control.** `Ui::BADGE_H` is 13 and
the sync dot, the Wi-Fi fan and the Bluetooth rune all measure against it -- the
rune was 17 among 13s, chosen on its own. `Ui::CONTROL_H` is 18 and the padlock,
the speaker and the gear all measure against it -- the gear was 26x24 beside an
18px padlock, and shrinking it paid for most of what the speaker cost. The
battery badge stays 15, and is the documented exception: it is a shell holding
digits rather than a glyph.

**The Bluetooth rune is no longer painted Bluetooth blue.** It takes the ink of
what it sits on, like every other glyph in that row. The blue was a brand
colour rather than a meaning -- the rune already says Bluetooth -- and no
palette chose it, so it read as a foreign object on eight of the nine.

**Settings repaints the control you touched, not the whole app.** Every tap used
to clear everything below the tab strip and repaint the tab whole, so nudging
the volume blanked and redrew the mute row, both test buttons and two lines of
prose -- reported off the device as the app flashing. A change now records the
rect of the control that moved and the repaint is clipped to it. The tab
renderers did not have to change: they are idempotent, so the one that runs is
simply drawn and discarded outside the box.

**The sliders were the last hard-coded blue.** `Ui::drawSlider` painted its
track and handle `rgb(36,132,204)` -- the same web blue the primary buttons had
already been cured of -- so brightness and volume were the one blue thing on
eight palettes, inches from a button that matched the theme. Both take `accent`
now, and the labels on a themed fill take `Ui::onFill()` rather than white.

**Cinnamon honours the theme.** It forced Light for the duration of every render
and put the palette back afterwards -- a decision from when there were two
themes and the pad colours had been chosen against white. It was the one screen
that ignored the owner's choice, and it announced itself by flashing white on
the way in from a dark launcher. What made it look necessary was two hard-coded
colours inside the pad drawing, a black ring and a grey outline; those are
`Ui::text()` and `Ui::outline()` and the forcing is gone. The four pad hues stay
fixed, because they are the game rather than decoration.

**The trade mark is smaller, lighter, and absent where it cannot be read.** It
was bold at 30% of the name's height with a five-pixel floor, and at that floor
the two letters are four pixels of ink that read as dirt on the panel. It is
regular weight at 22% now, and below six pixels it is left off entirely: the big
badge and the launcher wordmark carry it, the lock screen's mid badge and
About's small wordmark do not. A claim is made by the prominent use of a mark,
not by repeating it illegibly.

**Every Settings tab is in the theme sheets, and the mock-ups stopped lying.**
Only the Device tab was ever pictured, so the slider's blue survived a pass that
fixed everything around it. The sheets now carry all four tabs and the PIN pad,
and the top-bar mock truncates its title exactly as the panel does -- it used to
draw the title straight through the clock, which is how a bar that does not fit
looked fine in review.

**The Wi-Fi password is stored once, not twice.** The ESP-IDF Wi-Fi stack keeps
its own plain-text copy of whatever it is handed, in its own NVS namespace --
so the password was written to flash twice, and `Forget` cleared only one of
them. Persistence is off now: the firmware always connects from its own stored
credentials, so the copy it owns is the only one there is. It is still plain
text, and the README now says so and says what it would take to change it.

**Every screen has now been looked at in every theme, and several were
broken.** The mock-ups were all Dark, so the other eight were never seen: the
Home button was painted white and vanished on Classic's white bar, the battery
badge used one of two greys chosen for Dark and disappeared on Silver's silver
and Pocket's green, and the primary buttons were a hard-coded web blue on all
nine. `python tools/gen_screens.py --themes` renders a representative set of
screens in each palette to `docs/theme-sheets/`, and CLAUDE.md now requires it
whenever a theme is added or changed. The Home glyph and the battery badge take
the ink of whatever they sit on; `accent` is a palette role, so a primary
action is the theme's colour rather than one blue for everybody.

**Secondary text is held to the same contrast as any other text.** It had a
looser floor on the bare ground, which was reported from the device as grey
text on Silver's teal being hard to read. It is 4.5:1 everywhere now; on Silver
that means secondary text is the same black as primary, because nothing lighter
is readable on that desktop, and size does the separating instead.

**The mark carries a trade mark sign, and it is everywhere the name was.** The
generator cuts the wordmark out of the badge artwork and stamps a proportional
TM beside it, so every place that used to set "Braino!" in the UI font -- the
launcher, Profiles, the lock screen, About -- now draws the real letterforms
with the sign. About and the lock screen also show the brain itself.

**The lock screen leads with the brand.** The mark is centred at two thirds
size instead of a small wordmark in the corner, the padlock moved onto the
"Locked" line where it labels the state, and the battery moved to the bottom
corner out of the brand's way.

**A battery badge with no reading is not drawn at all.** It used to draw an
empty shell, which was read off the device as an SD-card icon -- a symbol for
something this console does not have. No reading means no badge and no width,
so the headers close the gap. It is not a claim that no pack is fitted: nothing
here can tell a missing pack from a present one.

**About says where the Wi-Fi password is kept.** Two pages: that it is stored
in plain text, that anyone holding the device with a cable can read it, that
this is how nearly every ESP32 device works rather than something particular to
this one -- and that the console is provided as is, with no warranty and no
responsibility accepted, which using it accepts.

**Settings says Landscape and Portrait** where it said Horizontal and Vertical.
The code keeps its own names; those two words are what an owner calls a screen
turned on its side.

**The launcher's player name no longer touches the byline.** In landscape the
name started at exactly the x the copyright ends at.

**Joining a network no longer costs you the one you had.** The Wi-Fi screen
saved the SSID and password *before* trying them, so mistyping a password on
another network destroyed the working credentials -- and there was no way to
find out what they had been. Nothing is written now until the association
succeeds. Every way out of the scan also left the radio associated with
nothing, because scanning cycles the interface off and on: the console stayed
off the air until it was rebooted, which looks exactly like having lost the
network. It rejoins the saved one on the way back out, and after a failed
attempt.

**The password keyboard stopped flashing.** Every keystroke repainted the whole
screen -- forty-five buttons redrawn to change one character in the field above
them. The field repaints; the keys are drawn when the keyboard appears and when
you switch to caps or symbols.

**Every theme's colours are measured now, and nine of them were failing.**
The palettes were chosen by eye, which is how a pairing like grey-on-grey
survives: each colour looks right alone and the combination is never checked.
`tools/check_contrast.py` measures every pairing the firmware can draw against
the WCAG floors and found **sixty-five** below them -- greyed text at 1.2:1 on
Silver's desktop, Classic's green tick at 1.1:1 on its grey one, and a Pocket
warning colour that *was* the background colour, 1.0:1. All nine themes pass
now, with the same hues: only lightness moved.

**Text drawn on a themed fill picks its own ink.** The launcher's tile labels
were a fixed white over a colour the theme chooses, so Classic drew white on
light grey at 1.3:1 and Pocket white on pale green at 2.6:1 -- unreadable, and
unreadable only on the themes nobody screenshots. `Ui::onFill()` returns black
or white by luminance and `Ui::onFillSoft()` the softened version for a
subtitle, falling back to full ink where the fill is too mid-tone to allow the
step. The tile labels and the tracer's "Great job" badge use them. On the
standard tiles that means black labels where there were white ones: 6.7:1
against 3.1:1.

**The product name is the mark everywhere but the launcher.** The lock screen
header, the Profiles header and About's first page drew "Braino!" in the UI
font; they now draw the real letterforms, cut out of the badge artwork and
rasterised at the size that text was -- 26px for a font-4 heading, 16px for a
font-2 row. The launcher keeps its text for now: its header is laid out to the
pixel around a measured string.

**The screen saver shows the product mark.** The brain badge with the wordmark
under it -- the same artwork the case badge is cut from -- instead of "Braino!"
in a font. It is carried as a one-bit silhouette generated from the SVG by
`tools/gen_logo_mask.py`, 810 bytes, painted in whatever colour the caller
likes: on the saver that is the dim shade of the rally colour it always was, so
the mark still changes with every paddle hit.

**The tracing guide arrow follows the finger again, beside the line.** Moving
the arrows off the path and numbering them made the plan for a letter readable,
and lost the thing an arrow is for while you are part way along a stroke:
players reported an arrow that shows up at the start and then does not move. So
there are two kinds now. The numbered ones are the plan -- placed once, never
moving, all muted. One more, in the highlight colour, follows the dot being
aimed at and points where the stroke goes next, drawn beside the line rather
than on it so it never covers the dots. It is not drawn at all where neither
side of the line is clear.

**Cursive's dots are half the size.** Its letterforms are loops, and inside a
tight one -- the eye of an `l`, the crossing of a `k` -- two runs of dots pass
within a few pixels of each other, so at the printed letters' radius they
merged into a blob and the shape was lost. Cursive draws them at a radius of
one, print keeps two, and the dot being aimed at is unchanged in both.

**Sounds no longer click on and off.** A recording of Piano on a DAC board
showed a sharp click as every note started and another about 300ms later as
it stopped -- and the same happened to every beep on the device. The I2S
driver was filling an idle DMA with zero words, which is silence for a codec
but 0 V for the ESP32's built-in DAC, whose silence is mid-scale: the speaker
line dropped to ground whenever a sound ended and jumped back when the next
began. The DAC's idle buffers are now filled with mid-scale instead. Every
sound, on every board, also fades out over about 25ms rather than stopping
mid-waveform, Mute fades rather than cuts, and the CYD boards' amplifier stays
on for two seconds after a sound instead of 150ms, so playing notes does not
switch it on and off between each one.

**Trace and Cursive mark each stroke the way a handwriting workbook does.**
The direction arrow used to sit on the path itself, one at a time, and jump to
the next turn as the finger reached it. User testing with young players said
plainly that it confused them: it covered the dots it was pointing along, and
it was one more thing moving while they concentrated. Now every stroke has a
short numbered arrow *beside* it, outside the letter, showing where it starts
and which way it goes -- all of them visible from the start, the current
stroke's lit and the rest muted, and none of them moving. Printed letters also
get an arrow at a sharp reversal such as the top of an A or the points of an
M; cursive gets none, because a joined letter is loops all the way through. A
ring on the first dot of the current stroke replaces the numbered badge that
covered it. Where each arrow goes is measured, not assumed: outside the letter
if that is clear of every stroke, otherwise a little further along, further
off, or inside. Finishing a stroke no longer clears the screen -- the ring
moves and two strokes' arrows recolour in place.

**Trace has a Words tab.** Fifty-four short printed words -- cat, dog, sun,
the, you -- covering every letter but q, spelled out at runtime from the same
lowercase letters, so a young player writes "cat" with exactly the strokes they
practised on c, a and t, and the words cost nothing in flash but their
spelling. Prev moves down to make room for the fourth tab, in Cursive too, so
it sits in the same place in both games.

**Cursive's words are shorter and a third larger.** Players found the old
words too small to follow, and they were: every word shares one scale and the
widest of the old list -- mostly four- and five-letter sight words -- left an
x-height of about 25 pixels. The new list is forty-nine two- and
three-letter words a young player knows, and they are drawn at about 35.
Nothing with a q fits, so q is practised on the abc tab. The generator also
stopped measuring its group width from the leftmost point of any word to the
rightmost of any other, which had been shrinking every word by a further 7%.

**`ESP32_boardUtil.py --flash` no longer uploads to a port whose board has
changed.** Ports were identified before the builds and uploaded to after them,
up to twenty minutes later, and COM numbers move in that time -- a replug, or a
USB power surge renumbering everything. A 4-inch E32R40T came back on the port
an E32R28T-1 had been identified on and received the 2.8-inch image: a dark
panel with a working speaker. Every port is now asked again immediately before
its upload and skipped unless it gives the same device id. And a board whose
device id was issued by one model's firmware (`R40T-...`) while it reports
another model (`board=E32R28T-1`) is refused as probably carrying the wrong
image, rather than being flashed with that wrong image again; the tags are
read from the board profiles through `platformio.ini`, not listed.

**`ESP32_boardUtil.py --flash` checks that every board booted, and brings a
stuck 4-inch board back by itself.** The reset at the end of an upload
regularly left the E32R40T in a ROM boot loop -- `invalid header` or `flash
read err`, panel dark -- with an intact image in flash. After the uploads, still
holding the board lock, the tool now asks each board it flashed which build it
is running, without resetting it. One that is silent and whose serial shows the
loop gets a reset from download mode (esptool `flash_id` staying in the
bootloader, then `read_mac` with a hard reset), up to three times, which is
what had been bringing it back by hand; it writes nothing, and the MAC esptool
prints is discarded unread. A board still looping is reported as FAILED; one
running a build other than the commit just built is flagged.

**Nearby stops repainting its list for every beacon it hears.** The peer
table's change counter moves on every advertisement received, not only when
something about a peer changed, so with a few consoles in the room the list was
wiped and refilled several times a second to show the same words -- and each
refill looked up this player's score for every peer. `RowList::drawChanged()`
now remembers a hash of what each row drew and repaints only rows whose text
moved, overdrawing text rather than clearing it first; the list rect is wiped
only when rows arrive, leave or scroll, and a refresh that changed nothing
draws nothing. A heard advertisement rebuilds the list at most four times a
second, and pressing the Sharing switch no longer repaints the top bar. The
one-second refresh now runs with nobody in range too, so "Listening" no longer
sits on "Radio starting" until a peer turns up.

**Ludo, for two to four -- and any of them can be the computer.** The classic
race round the cross-shaped board, on one console. Each of the four seats is a
Player, a Computer or Empty; at least two seats and at least one person. The
computer plays at **Easy** (a random legal move, except that it always brings a
token out when it can) or **Normal** (capture, get home, come out, reach
safety, escape a threat, advance the leader -- one step of lookahead, no
search). The rules as played are stated in `LudoRules.h`; the ones that are
choices rather than the only reading are that the third six forfeits only that
roll, a capture earns a roll but reaching home does not, and blocks do not form
on safe squares, so no start square can be walled off.

- **The dice are a function of the game's seed, not a stream.** Roll *k* is
  `die(seed, k)`, so a move only has to name a token and anything that knows
  the seed can check it. That is what a later, connected version needs, and it
  costs nothing now: the rules are pure C++ with no Arduino in them.
- **A 13px cell is too small to aim at**, so the tokens that can move light up
  and a tap picks the nearest one; a move that is the only one plays itself.
- **Every colour has its own token shape** -- circle, square, diamond,
  triangle -- so the game does not depend on telling red from green.
- **Remembered, like Chess**: saved after every roll and every move, including
  a roll not yet used, so putting the device down is not a free reroll. End
  game asks twice.
- **Ludo cannot be hidden per player**, like Chess, Sea Battle and Cursive: its
  launcher index is past the 32-bit visibility mask.

**Backgammon, for two -- one console, the computer, or a console nearby.** The
full race: roll, tap a checker and the points it can reach light up, Undo until
Done. Every forced-move rule is enforced -- as many dice as possible, the higher
die when only one of two can be played -- and a game ends as a single, a gammon
or a backgammon. The pip count shows how far each side has to go. No doubling
cube, and no score: a win is not a number.

- **The computer** plays every complete legal sequence through a position score
  -- pip lead, made points (home points and runs of them more), opponents on
  the bar, blots weighted by how many checkers can reach them -- and shows its
  moves one at a time so a young player can follow them. One level.
- **Nearby play is the lobby's third way to play**, and it needed no change to
  what is transmitted. An earlier plan ruled it out because the turn has no
  field for dice; it does not need one. As in Ludo, both consoles derive every
  roll from the session and their two tags, a move is the checker's two points
  in the same turn Chess sends, and each move received is played only if it is
  legal with the dice the receiver computed.
- **Pure rules, host-tested.** `test/host/backgammon_rules_test.cpp` plays 400
  games computer against computer and compares the legal moves with a
  brute-force search over every move order on thousands of positions: 117,242
  checks, 0 failures.
- **Backgammon cannot be hidden per player** either; its launcher index is 36.

**Ludo across up to four consoles, over the beacon Chess already uses.** Nearby
in the Ludo lobby lists the consoles in the room; tap them to invite, add up to
two computers, and Start once at least one has joined. The console being asked
sees the invitation in its header and joins from its own Ludo lobby.

- **Nothing new goes on the air.** No new flag, no version bump, and consoles
  on older 5.x firmware can still see this one. A Ludo turn is the same turn
  Chess sends -- session, move number, two six-bit numbers and an ack -- read
  as a seat and a token. The die is never sent: every console works each roll
  out from the table's seed and refuses any move that does not fit it. Agreed
  by the maintainer on 2026-09-10 in conversation rather than in an issue; see
  the invariant in `CLAUDE.md`.
- **Who sits where and who moves first come from the seed**, not from the
  invitation's coin toss, so the console that set the table up does not choose.
- **A console replaces its move only once every other console has it**, which
  is what makes a bonus roll -- or the host playing a computer straight after
  itself -- survive a scan window that missed something.
- **The service can now say which game an invitation is for**
  (`NearbySeat::forThisGame`), and every lobby now checks it. Before, the Chess
  and Sea Battle lobbies showed any invitation in the room as "A4F2 invites
  you" -- a Sea Battle invitation included -- and accepting it left two
  consoles playing different games at each other. An invitation to another
  game now reads as an ordinary "Play A4F2" row.
- **One console ending the game ends it for the table**: every console goes
  back to its lobby, and the others say who ended it until tapped.
- **Whose turn it is blinks.** A dot beside that seat in the panel, and the
  die's frame on the console whose person has to roll; another console's turn
  reads "Waiting for" and that seat's token. Only the dot and the die are
  repainted -- the seat list no longer redraws on every turn.
- **You can hear a move and hear your turn.** A token ticks once for every
  square it lands on, so a move can be counted by ear, and a two-note chime
  plays when the die comes round to a person holding this console -- after a
  computer's move, another console's, or the other player's on the same one.
  Not on a bonus roll, which is the same turn continuing, and never over the
  top of a capture's or a finish's own cue. Two new words in the sound
  vocabulary, `Step` and `YourTurn`, both synthesised like every other.
- A console that walks out of range stalls the game rather than
  being dropped: the radio cannot tell gone from slow.
- The host test now also plays 600 tables of separate consoles and requires
  every copy of the game to be identical after every roll.
- Flash 2,462,145 bytes (78.3%, +13,260), RAM 76,868 (23.5%, +208).

**Hardware identifiers are out of this repository, and a check now keeps them
out.** `tools/board_registry.json` mapped six development boards' MAC
addresses to the exact firmware environment each one was running. It was
tracked for three commits and shipped inside two release tarballs before
anybody noticed.

A MAC is burned into eFuse. It cannot be changed, rotated or regenerated, so
publishing one names that board for the life of the silicon — and this file
published each one *beside the firmware that board runs*, which is a list of
specific devices in somebody's home and what is on them. Deleting the file
does not undo it: history, clones, forks and the release tarballs all keep
their copies. Whether to rewrite history is the maintainer's call; what is
fixed here is the tree, and the possibility of a repeat.

- **A board now identifies itself with an id the firmware owns.**
  `Board::deviceId()` generates `R28T-9F3A2C71` on first boot from the MAC, the
  wall clock, 64 bits of `esp_random()` and the time since boot, runs the lot
  through SHA-256 and keeps four bytes. The MAC makes a collision between two
  devices impossible; the clock separates successive ids on one board after a
  reset; the random bits are what make the digest un-guessable. The hash is the
  point — it is one-way, so the id cannot be turned back into a MAC. The
  `BoardProfile::idTag` prefix names the *model*, so an id still tells you
  which firmware a board wants, and a factory reset issues a new one, which is
  the property a MAC can never have.
- **The boot banner prints `device=` instead of `mac=`.** That line is the one
  people paste into public issues, which is how a local identifier stops being
  local.
- **The registry is gitignored**, with `board_registry.example.json` shipping
  placeholders and `ESP32_boardUtil.py --learn` filling in the real one per
  machine. esptool still reads a MAC off the chip when a board cannot
  introduce itself — an empty flash, or after a merged-image install wiped
  NVS — and it stays on that machine.
- **`tools/check_identifiers.py` runs in CI on every pull request**, failing on
  MAC addresses in either separator style and on public IP addresses. It was
  tested against both before being wired in. It cannot recognise an SSID, a
  hostname or a young player's name, so the rule in `CLAUDE.md` covers what a machine
  cannot.

**Still open, and needing a decision rather than code:** `BleBeacon` composes
its advertised `deviceId` from the last two bytes of the BT MAC, so those two
bytes go out over the air. Moving it to `Board::deviceId()` would be strictly
better, but it changes what the device transmits and what peers key their saved
names on, so it needs agreement first — like any other change to the
advertisement.

**A running board can be asked what it is, without being reset.** The boot
banner prints once, at power-up, so `ESP32_boardUtil.py` used to reset every
board on the desk to hear it — discarding whatever each was doing, and not even
reliably: one bench board's USB bridge drops off the bus for a moment as the
app starts, taking the banner with it, and a 4-inch board reset from its
button can refuse to boot until its battery is pulled.

- **The firmware answers `identify?` on the serial port** with one line:
  `[ident] v="1" device="…" board="…" version="…" build="…" built="…"
  chip="…" panel="…" up="…"`. Every value is quoted, because board names and
  the build time contain spaces. It is read-only by construction — no
  arguments, no state change, nothing granted — and carries the banner's facts
  only: never the MAC, a profile, a score or an SSID. A query does not count as
  activity, so a tool polling the desk does not keep screens awake.
- **`ESP32_boardUtil.py` asks first** and falls back to reset-and-listen only
  for a board that does not answer (older firmware, a diag build, a blank
  flash). It now prints each board's firmware version and whether the board was
  *asked* or *reset*. `--no-reset` asks and never resets.
- **The boot banner moved to `AppRuntimeIdentity.cpp`**, taking
  `AppRuntime.cpp` from 816 lines to under 700, as its own commit.

**A board can be set up from a cable.** Configuring a bench meant setting
profiles, theme, brightness, Nearby and Wi-Fi on every board by hand, through
a resistive touchscreen, after every flash. The serial port that answers
`identify?` is now a small console, built as the first piece of a shell that
calls the same services the UI does:

- **One line reader, one command table, one reply grammar.** A command is a
  row in `AppRuntimeConsole.cpp` (name, usage, help, capability, handler), and
  `help` is derived from the table. Every command answers with exactly one
  line: `ok key="value" ...` or `err <code> <message>`. `identify` now answers
  in that grammar too (`ok v="1" device=...` instead of `[ident] v="1" ...`);
  `identify?` and `settings?` still work as aliases, and `ESP32_boardUtil.py`
  accepts both reply forms.
- **CRUD, where the entity has it.** `get [key]` / `set <key> <value>` cover
  every setting the Settings and Wi-Fi screens offer — theme, brightness,
  layout, sound, volume, saver, sleep, idle, wakelock, light, beacon, nearby,
  ntp, ntp_hours, timezone — with those screens' choices; `get <key>` lists
  what it accepts. Players: `profiles`, `profile-add`, `profile-rename`,
  `profile-remove`. Games per player: `games <slot>` and
  `game <slot|all> <game-id> on|off`, so a teacher can switch a game off for
  every player at once. Wi-Fi: `wifi "<network>" "<password>"`, `wifi clear`.
- **Device reads are open; changes, and reading player names, need the admin
  PIN.** The gate is keyed on each row's capability, so a new command cannot
  forget it. Each change goes through the same code the screens use, with the
  same refusals, and the screen showing the old value repaints. The admin
  profile and the player currently in use cannot be removed; two players
  cannot share a name. The password is never echoed, and the line buffer is
  wiped after every command. Three wrong PINs lock the console for 30
  seconds; the unlock lapses two minutes after the last command.
- Serial only: a console over Wi-Fi or Bluetooth would be a new outbound flow.
- `tools/configure_boards.py` applies one config file to every board that
  answers — `tools/bench_config.json`, gitignored, from the committed
  `bench_config.example.json` — addressing players by name, since slots shift.
  It is safe to re-run.
- Deliberately absent: factory reset, reading or clearing scores, changing the
  admin PIN or which profile is admin, peer labels.
- Known limit, not fixed here: per-player visibility holds 32 games and the
  catalogue has 35, so Chess, Sea Battle and Cursive cannot be hidden — on the
  device as well. The console refuses with `err limit` rather than answering
  ok for a change that did not happen.
- Fixed on the way: `Board::setBrightness()` lit the backlight even while the
  panel slept. The slider cannot reach that state; a cable can. `Board` also
  gains `char*` forms of `setWifiCredentials()` and `setProfileName()` and a
  `copyProfileName()`, so the console handles names without allocating.

**Nearby scanning no longer floods the serial log.** NimBLE-Arduino takes its
log level from the Arduino core's when it is not given one, and the core runs
at INFO, so every advertiser a Nearby scan heard printed
`I NimBLEScan: New advertiser: <MAC>`. Measured on an E32R40T with Nearby on:
3,604 bytes a second of serial output, 73.5 of those lines a second, and 99.9%
of everything the board printed — burying the `[boot]` and `[wdt]` lines, and
putting other people's Bluetooth addresses into logs that get pasted into
issues. `CONFIG_NIMBLE_CPP_LOG_LEVEL=2` keeps NimBLE's warnings and errors;
the same board now prints 2 bytes a second. It was not the cause of slow
frames: the loop ran at 48.9 frames a second before and 49.6 after, and the
~150 ms worst frame is unchanged, so that is a separate question.

**The two 2.8-inch boards have sound.** The E32R28T-1 and the inverted-panel
ESP32-2432S028 both have a JST 1.25 speaker connector fed from GPIO26 through
an onboard amplifier, and both were silent by construction since 5.5.1. Two
things kept them that way. Their touch clock is GPIO25, the other built-in DAC
pad, and 5.5.0 lost touch there -- so `beginAudio()` now powers the unused DAC
channel down and hands its pad back to the GPIO matrix once the driver is up,
logs the pad's state either side (`[audio] GPIO25 released: ...`), and
`Board::begin()` re-applies the touch pins after it. And on the E32R28T-1, IO4
was declared as the green LED when it is the FM8002E amplifier's enable,
active low, so turning the "LED" off every boot held the amplifier in
shutdown. IO4 is now the amplifier enable and the LED uses the vendor's pins,
red IO22, green IO16, blue IO17. `BoardConfig.h` allows a touch pin on the DAC
pad the speaker does not use, and still refuses everything else there.

**The battery shows its percentage and nothing else.** No board here has a
charge-status line, so "charging" was inferred from how the cell voltage
moved, and a lightning bolt drew that guess as a fact. The inference, the bolt,
`getChargingState()`, `getPowerSource()` and System Info's Source and Charging
rows are gone. The low-battery warning stays -- at 15%, escalating at 5% -- and
is now the percentage alone, so on the charger it clears once the reading
climbs back over the threshold rather than the moment a cable is sensed.

**The screen saver keeps still.** "Braino!" and the copyright sit centred on
whichever way the panel is held, instead of bobbing; "Braino!" takes a dim
shade of the rally colour and changes with each hit, which is an overdraw
rather than an erase. The battery was erased and redrawn every frame and so
visibly flickered; it now repaints only when its number changes or the ball
crosses it. The net skips the stretches behind both.

**`tools/identify_boards.py` is now `tools/ESP32_boardUtil.py`.** It stopped
being only an identifier when it learned to flash: `--flash` builds each
connected board's environment once, all at the same time, then uploads to
every port in parallel under one hold of the board lock. The old name
described half of what it does. `configure_boards.py` imports it under the new
name; entries for earlier releases below keep the name it had then.
`--flash --board E32R40T` flashes only that board, which is what testing a
change should use: flashing the whole bench to test a 4-inch change rebuilt
four environments from scratch.

**The 4-inch launcher shows nine apps a page in portrait.** A 3x3 grid of
96x112 tiles instead of 2x2, so the catalogue is five pages rather than eleven.
Landscape keeps its 2x3, and every smaller panel is unchanged: the grid is
chosen from the panel's size by `LauncherLayout::grid()`, which the tile
rects, the page size and the tile colours all read. Tile colours step by row as
well as column on a three-wide grid, since `slot % 3` would have painted each
column one colour. At 88px a subtitle no longer fits five of the apps -- Math's
"addition & subtraction" is the widest -- and font 1 is already the smallest
font the firmware carries, so there a subtitle that does not fit goes onto two
lines; every title on the page moves up one line to match, so the grid stays
even.

**A low battery no longer flashes the whole screen.** The battery and update
notices asked for a full repaint to show their banner and another to take it
away, and the battery one repeated for as long as the cell stayed low. They
now repaint only the header, as the Nearby banner already did.

**The screen saver's paddles stop flickering.** Both were blanked and redrawn
on every frame, including the one standing still for half of each rally, and
the wordmark's full-width erase band cut through both as it bobbed. The band
now stops short of the paddles, and a paddle repaints only when it moves,
changes colour or the ball passes through it -- erasing only the rows it has
left, so it does not blink on its way past.

**CI and releases build the console, not the bench probes.** `platformio.ini`
declares twenty-one environments and seven of them are Braino!; the other
fourteen are hardware probes — `bringup`, `batdiag`, `audiodiag`, `wifidiag`,
`s3diag`, `diag4`, `diag32p` and their per-board copies. Every workflow was
building all of them anyway: eighteen on a push to `main` or `dev`, eighteen
again on the Pages deploy minutes later, and all twenty-one on a tag, where
fourteen probe images were attached as downloads nobody had a use for.

Each environment now says which it is, once, with `custom_env_kind`, and
`tools/envs.py` is the only place a workflow, checker or packer reads it. A
probe is built when its own source or `platformio.ini` moves and not otherwise,
and it is still one command away when a board needs triaging: `pio run -e
batdiag -t upload`.

**The build stamp is a generated header, not two `-D` flags — and a commit no
longer rebuilds the world.** `tools/build_stamp.py` appended
`GUME_BUILD_BRANCH`/`GUME_BUILD_COMMIT` to the global `CPPDEFINES`, which
reaches the Arduino core and NimBLE as well as our own sources. Measured:

| | before | after |
|---|---|---|
| `pio run -e app`, nothing changed | 66 s, 1 object | **45 s, 0 objects** |
| `pio run -e app`, different commit | 333 s, 336 objects | **63 s, 4 objects** |

336 objects to change a string that one translation unit reads — and a commit
hash changes on every commit, so that was the standing cost of committing. The
old comment defended it as "that is when the tree needed rebuilding anyway";
89 of those 336 objects are ours, and usually one of them is what moved. It
also meant CI could never cache build output, because every CI run is a new
commit.

**The build time moved into that header too, and had to.** It came from the
compiler's `__DATE__`/`__TIME__` with the script deleting `BuildStamp.cpp.o`
to keep it fresh. That stops working the moment an object cache exists: SCons
restores the object instead of recompiling it — a legitimate hit, the source
has not changed — and the reported build time freezes at whenever the first
build happened. It was caught doing exactly that. A stale build time is worse
than none, because it is believed.

**The diagnostic defines are source-scoped.** `-D CYD_BRINGUP_ONLY` and its
siblings are read only under `src/`, so they are now `build_src_flags` rather
than global flags that also reached NimBLE and the core.

**`[platformio] build_cache_dir` caches objects per environment — and only per
environment.** Measured on this branch, each case starting from an empty build
directory with the cache already warm:

| | compiled | from cache | time |
|---|---|---|---|
| `app`, after `app` had been built | 1 | 351 | **49 s** |
| `bringup` (same board), after `app` | 343 | 0 | 338 s |
| `app_esp32_2432s028r`, after three other boards | 340 | 0 | 367 s |

So a fresh checkout of an environment that has been built before — which is
exactly what a CI job with a restored cache is — rebuilds in under a minute.
Two environments never share, not even two for the same board: each builds
into its own directory, and the output path is part of the cache key. An
earlier draft of this change measured `bringup` reusing `app`'s objects; that
did not reproduce, and limiting the board macros to TFT_eSPI to let boards
share was tried and reverted for the same reason — it saved nothing.

All three workflows now cache `.pio/build_cache` between runs, one cache per
environment, which was pointless before the stamp changed and is the point
now.

Flash is 52 bytes smaller and RAM 24 bytes smaller: `builtAt()` returns a
generated literal instead of assembling one into an 18-byte static buffer with
`snprintf`.

**Three hand-kept lists of environments went away, and they had already
drifted.** `ci.yml` and `pages.yml` each named eighteen and neither named
`audiodiag`, `diag32p` or `audiodiag_e32r32p`, which had been in
`platformio.ini` for months — exactly the "an environment nobody builds is one
that is already broken and has not been told yet" failure `pages.yml` warns
about in its own comment. A list written into a workflow can be checked for
typos and cannot be checked for completeness. `check_boards.py` now fails a
workflow that runs `pio run` without asking `envs.py`.

## 5.9.1 — 2026-09-08

**A hotfix. 5.9.0 was withdrawn: it broke the display on two of the seven
supported boards, and its Freenove image could not boot at all.** Three
defects, every one of them shipped by a change meant to make diagnosis easier.

**The boot log's panel-ID read corrupted the display.** 5.9.0 printed the
controller's ID register at boot. On the 2.8-inch E32R28T-1 and the Freenove
FNK0104B the result was a screen with the top bar crushed into a band at the
bottom edge and the rest of it never painted. TFT_eSPI's `readcommand8()` is
not a read: it writes an undocumented `0xD9` index command, toggles CS
mid-sequence, and restores neither the address window nor `MADCTL`. A panel
that answers gives you an ID; a panel whose MISO is not wired back is left
mid-command, and the next write inherits it.

What made this expensive to find is worth recording. The firmware was *healthy
throughout* — 48fps, a 23ms worst frame against a 20ms budget, a flat heap, no
stall, no panic, sitting on `ctx='Profiles'`, a screen whose drawing code is
byte-identical between the two releases. Every instrument said the software
was fine and every instrument was right: the corruption was in the panel, put
there by the diagnostic. The field was worthless even where it appeared to
work — across all seven boards it only ever answered `00:00:00` (MISO absent)
or `FF:FF:FF` (floating high), and not one returned a real ID. It is removed
rather than guarded, and `AppRuntime.cpp` records what a future board would
have to do to earn it back.

**The Freenove's merged image and its web-installer entry put the bootloader
at the wrong offset.** `pack_release.py` hardcoded `--chip esp32` and a
`0x1000` bootloader offset for every environment, and `gen_site.py` wrote that
same offset into the manifest esp-web-tools consumes. The ESP32-S3 reads its
bootloader from `0x0`, found padding there, and looped on `invalid header:
0xff`. Every part downloads, every hash verifies, the progress bar completes,
and the board is dead — so **nobody could install the Freenove from the web
page for as long as it was offered**, and the failure looked like a successful
install. Both tools now derive the offset per chip: `pack_release.py` reads
the chip id out of the ESP image header of the bootloader it is packing, so it
cannot drift when a board is added, and `gen_site.py` keys off the same `chip`
field it already hands over as `chipFamily`. An unknown chip is a hard failure
in both, because quietly defaulting to `0x1000` is exactly how this shipped.

**`FLASHING.txt` claimed flashing preserves NVS. That is false for the merged
image.** The four separate parts do leave it alone — nothing is written between
`0x9000` and `0xe000`. The merged image is one contiguous blob from `0x0`, so
it necessarily paves that region with `0xFF`, erasing profiles, scores and the
touch calibration. Right for installing onto a new board, wrong for updating
one somebody is using, and the file now says so per path. It was believed
during this very investigation and cost a development board its stored state.

**Still outstanding, carried over from 5.9.0:** a two-console regression check
of nearby play. Two defects in that path were fixed late in 5.9.0 — the
acceptor never published its ply-0 answer, and a peer's turn was recorded only
on the sighting that first brought it into range — so the code that shipped is
not the code that was exercised on two boards.

## 5.9.0 — 2026-09-08

**Two consoles can play each other.** Chess and the new Sea Battle both run
across the room over the beacon that was already there, and the machinery is a
service rather than a chess feature — the next two-player game needs no new
wire format.

**Cursive** — trace joined-up handwriting, in three modes: capitals,
lowercase, and **easy words**. Words are the point of cursive: a young player who can
draw a lone `c` still has to learn that `cat` is one movement across the page.

**A word is one unbroken stroke**, which took two attempts. The first kept one
stroke per letter, so the game asked for a pen lift between every letter —
print in a fancy hand, not cursive, and it was rightly called out as such. What
made that look defensible was a bad measurement: the gap between where one
glyph's dot run *ends* and the next one's *begins* is 185–408 font units, which
looked like proof the letters do not touch. Those are drawing-order endpoints,
not where the ink meets — an `a` is written from the top right of its oval, so
its first dot is nowhere near its left edge. The shapes were always joined; only
the stroke list was not.

**The arrow moves without repainting the screen.** It was first written to
mark the whole screen dirty whenever it moved, on the reasoning that a moving
arrow changes the picture's shape and turns are rare. Turns are not rare: a
three-letter joined word has about eleven of them, so tracing one word cleared
the screen eleven times and the device visibly flashed. It now erases the
arrow's own box and repaints the guide over it, which works because those draw
functions are idempotent -- re-running them whole is a no-op everywhere except
inside the box just cleared.

That misjudgement is now a written rule in `CLAUDE.md`, `AGENTS.md` and
`src/games/CLAUDE.md`, for every game and not just this one: **a full redraw is
the exception and has to be earned.** Something appeared, draw it; something
moved, erase its own derived box; something animating on its own clock, change
its colour rather than its size so it never needs erasing; repaint fully only
when the scene genuinely changed.

**Trace and Cursive show a direction arrow at every turn.** A small arrow
appears just past the next point where the stroke changes direction, pointing
where to go — the dot says *where* and the arrow says *which way*. Only one is
shown at a time, always the next one, so it never becomes clutter.

Which points count as turns is measured rather than authored: the angle between
arriving at a waypoint and leaving it. A gentle curve bends about
step-over-radius per dot, so at 10px spacing a 50px radius bends 11° and gets
nothing, while the tight bottom of a cursive undercurve bends past 45° and gets
an arrow. The first point of every stroke always gets one, because "which way
do I set off?" is the question at that moment — in cursive a letter can begin
by going up, down or sideways.

A turn also cannot be marked within three dots of the last one. Without that a
tight curve fired on three or four consecutive waypoints and marked "you are on
a curve" rather than "now turn": cursive `o` produced seven arrows in eighteen
dots. With the gap, `o` gets two and printed `A` gets exactly the three that
matter — the start, the apex and the crossbar.

**Every glyph was being drawn 22% too short, and that was the real cause of
the flatness.** The tracer scaled x by canvas-width/200 and y by
canvas-height/200 — two different numbers. At the old 164x160 canvas they were
0.82 and 0.80 and nobody noticed; widening it to 200x156 made them 1.00 and
0.78, so every letter and word was squashed. A short word like `six` has no
ascender and no descender, so the squash was all there was to see and no amount
of choosing better words would have fixed it.

There is now one scale for both axes, and a glyph table declares the box it was
authored in so the tracer can letterbox rather than stretch. Trace's letters
are authored square and get margins; Cursive's are authored to the canvas's own
shape, so a joined word gets the full width. **The preview sheet's cells are at
the panel's aspect too** — they were square, which is precisely why the sheet
said the words were fine while the device disagreed. A preview that does not
share the target's proportions is not a preview.

**One scale for every word**, which also matters. Words
were each fitted to the canvas on their own to win back some size, and on the
device that put `way` on screen at half the x-height of `dog` — a word with no
ascender and no descender is wide and short, so fitting it alone blows it up
horizontally and squashes it. Every word now shares one scale and one baseline,
the way a handwriting workbook does. The cost is that the widest word sets the
size for all of them, so the list is deliberately short and narrow — cursive
letters are not equally wide, `t` is 224 font units against `m` at 841, so
two-letter words like `be` and `we` are in there to cover their letters without
making everything else smaller. A guard fails the build if any word exceeds the
width cap, because one wide word shrinks the whole set and the symptom is just
"the letters got small" with nothing to point at.

**Forty-eight words, two for every letter**, taken from the practice sheets
the maintainer supplied — 166 of them across 24 pages, the ordinary Dolch sight
words. Two filters cut that to 48 and both are worth stating.

*Width*, which is arithmetic. Every word shares one scale so the widest sets
the size for all, and the touch radius is 16px, so below about a 25px x-height
the waypoints sit closer together than a finger can distinguish. That caps a
word at 1900 font units and keeps 84 of the 166 — everything dropped is five
letters or more (`always`, `elephant`, `kangaroo`, `umbrella`). Supporting
those wants a canvas that scrolls under the finger so word length stops
mattering, which is a feature and not a constant.

Within a letter the *shortest* words win, not the sheets' own order — that is
arbitrary, and taking the first two that fit under `d` gave `do` and `done`
while dropping `dog`. A three-letter word a young player already reads beats a
four-letter one they do not, and it is cheaper in flash too, so both things
this filter cares about agree.

*Budget*, because a word costs about 230 bytes of flash and more apps are
coming. All 84 would be ~19KB on a partition already three quarters full, and
no young player works through 84 words — past the first couple per letter the extra
ones buy variety rather than learning. Two per letter covers the alphabet for
about 11KB. The full 166 stay in the generator so the choice can be re-run if
the budget ever loosens.

Words are shuffled rather than alphabetical so the Words tab does not spend its first entries on `a` and
`b`, and opening the tab lands on a random one. Four letters — b, o, v, w — end
high, where cursive joins them from, so a word that follows one of those with a
letter starting on the baseline leaves a spare loop that reads as an extra
letter: `box` came out as "borx" and `one` as "ovne". The font has alternate
glyphs for that join; wiring up contextual selection is not implemented, so the
word list avoids the pairs that need it.

**The tracing screen was rebuilt around the letter**, after seeing it on the
device. The control columns went from 68px to 52px and their buttons from 26px
to 22px, which grows the canvas from 164x160 to 200x156 — a fifth more area,
most of it in the direction a joined word needs. The word or letter is now
**printed in ordinary type above the canvas**: there was only a font-1
watermark behind the dots before, illegible at word size, so a young player tracing
`quiz` had no way to read what the word was. The dots shrank from radius 3 to
2, because at the word set's 12px spacing the old ones merged the letters into
a chain of blobs. And **the finished shape is drawn faintly underneath** — the
thing a young player is matching, the way a handwriting workbook prints a grey letter.

**It also stopped repainting the whole canvas to move one dot.** Every dirty
frame used to wipe 200x156 pixels and redraw the ghost, every dot and the
badge — and the pulsing next-dot made that happen twice a second whether or not
anybody was tracing. What actually changes is additive: a dot goes green, a
short line appears, the next dot changes colour. So a partial frame overdraws
those and the progress bar and touches nothing else. That is also why the pulse
now changes colour instead of size: a dot that never grows never has to be
erased. Full repaints are kept for the events that change the picture's shape —
a new glyph, a new alphabet, a stroke finishing, completion.

**Scoring counts practice and never ends.** Every letter and every word finished
adds one, for as long as a young player keeps going. A count rather than a best,
because there is nothing to win here and nothing to lose — inventing a win
condition would turn handwriting practice into a test. It is written through on
every completion, so a console taken away mid-session keeps what was done.

The letterforms are **taken from a real cursive hand**, not invented here. The
first attempt authored all 52 by hand as Bezier curves and it was not close —
almost every capital came out as a print letter with rounded corners, `n` read
as `m`, and `a` read as `or`. Cursive has real proportions and guessing control
points for it blind does not work.

They now come from *FRB American Cursive ArrowPath* by Fredrick R. Brennan,
which is **GPLv3, the same licence as Braino** — which is the only reason it
could be used. It is a teaching font whose glyphs are drawn as evenly spaced
**dots along the stroke path**, and that is exactly what a tracing game needs:
an ordinary cursive font's glyph is the *outline* of a thick stroke, so
following it traces around the letter rather than along it. Here the dot
centres, in the order the font stores them, are the centreline. The font itself
is not shipped — Braino carries the geometry, not the font.

Stroke order came out of the same data. Within a stroke the dots are 36 units
apart; where the hand lifts — the dot on an `i`, the crossbar of a `t` — the
gap jumps to between 190 and 600, so pen lifts are found by measurement rather
than by anybody deciding where they are. One thing did have to be corrected:
the font stores those small marks *before* the letter they belong to, which
would ask a young player to place the dot in mid-air and then hang a stem under it.
The body now comes first.

**The finger-tracing engine is now shared.** Everything Trace did — the
waypoint resampling, the pulsing next-dot, the side columns of controls, the
progress bar — moved to `LetterTracer`, unchanged in behaviour, before Cursive
was written. Both games are now three facts each: which glyph table, which
alphabets, and their own name. The alternative was copying four hundred lines.

**Sea Battle** — battleships, and the second game to use the nearby
two-player service. Play it by passing one console between two people, or
against another console in the room.

It needed **no new wire format and no new call**, which was the point of making
that a service rather than part of Chess: an invitation, a coin toss for who
fires first, a numbered turn each way, and an ending. A turn says "I fire at
square S" and "your last shot was a miss, a hit, or a hit that sank something".

The grid is **eight by eight rather than the usual ten**, and that is the radio
deciding: the service carries two six-bit values per turn, which is 0–63, which
is exactly a square on an 8×8 board. Ten by ten would need a seventh bit and the
advertisement is already full at 31 bytes. Eight also gives 25-pixel cells on
the smallest panel, which is what a young player's finger on a resistive screen needs.

**Nothing about a fleet is ever transmitted.** Each console keeps its own ships
and answers questions about them one square at a time — which is exactly how the
board game works, and happens to make this the most private thing the device
does. A win is derived on both sides by counting, so no result is sent either.

Ships are placed for you, with a **Shuffle** button. Tap-to-place with a rotate
control is four more controls and a lot of mis-taps at 25 pixels a cell, and the
interesting half of battleships is the guessing. On one console a full-screen
curtain between turns keeps each player's sea their own.

It is **landscape only**, and that is a fit rather than a shortcut: battleships
is two grids, and a screen wider than it is tall is the shape that holds both.
The board takes the height and the column beside it carries a small live picture
of your own sea, so you can watch shots land on you without changing screens.

**Chess now calls a draw a draw.** Two bare kings is the position beginners
reach constantly -- they trade everything off -- and the console did not know it
was over. It sat saying "White to move" for a game the rules had already ended,
and the only way out was End game, which then reported "no result" for what
chess calls a draw. A young player learning the game would have taken that as the
truth, which is the worst kind of defect this console can carry.

Both draws that can be decided by counting are now detected and named:
**too few pieces** (king against king, king and one minor piece against a bare
king, or one bishop each on same-shaded squares) and **fifty moves with no
capture and no pawn moved**. Stalemate now reads "Draw / stalemate" rather than
burying the word. Every one of them says *why*: "Draw" on its own teaches
nothing, and the reason is the whole lesson of the endgame they have just
reached.

Threefold repetition is **not** detected -- it needs a history of positions
rather than a counter, and it is the rarest of the three for beginners. A game
that repeats forever can still be stopped with End game.

A game somebody stopped is still called "Game ended", never a draw. Those are
different things and blurring them would teach the wrong lesson in the other
direction.

**The captured pieces are easier to tell apart.** Both strips used the same
background, which on a photographed 4-inch panel made White's losses and
Black's losses nearly indistinguishable -- defeating the point of showing them
separately. Each strip is now backed by the shade its pieces are not, borrowing
the board's own two square colours.

**A third 2.8-inch CYD variant is supported, and this one is verified on
hardware.** Flash `app_esp32_2432s028_inv` if your board draws everything
perfectly with every colour wrong. The 2.8-inch "cheap yellow display" ships
with at least three combinations of panel and backlight behind the same
silkscreen and they are not distinguishable by eye; this one wants the ILI9341
sequence with a runtime inversion and its backlight on GPIO21. Every
combination was flashed onto one board and the screen looked at, which is the
only way any of it could have been established.

The existing ST7789 profile was deliberately **left alone**. It has never been
verified on hardware and overwriting it with measurements from a different
board would have been the same mistake in reverse.

**The boot log now says what the board is, from the chip rather than the
build.** Four boards on one desk, COM numbers that Windows reshuffles on every
replug, and a banner that only carried the board *name* — which is compiled in,
so it reports which firmware is on the chip and not which panel is under it.
Between them those cost most of a session: a 2.8-inch board reported itself as
a 4-inch quite happily, and a board nobody had seen before was identified from
an image that had been put on it half an hour earlier.

It now prints the MAC (burned into eFuse, unique per chip, and the only
identifier that survives being flashed with the wrong image), the chip model
and revision, the real flash and PSRAM sizes, the panel driver this binary was
*built* with, its size, rotation and backlight pin, the display controller's
own ID register where MISO is wired back to read it, and the touch controller
with its pins. "Which board is this?" is now a paste rather than an afternoon.

**Also fixed: `identify_boards.py` truncated board names at whitespace.** A
board called `ESP32-2432S028Rv3 (ST7789)` read back as `ESP32-2432S028Rv3` and
the tool then reported a mismatch against its own registry. Board names are
single tokens now and `BoardProfile.h` says why.

**Playing another console nearby is a service, not a chess feature.** The
invitations, the turns, who moves first and either side stopping are all stated
in terms every two-player game shares, and the transport is named for turns and
sessions rather than for chess. Backgammon will not need a byte of new wire
format. Two questions are settled once, in the service, so that the next game
cannot settle them differently: **who moves first is a coin toss**, made by the
console being asked to decide rather than by the one doing the asking, and
carried on the invitation so there is nothing to negotiate; and **"I am
stopping"** is a reserved turn the service owns, which games see as a flag.

**Consoles you have named are called by their name.** Give a console a label in
the Nearby app and it is what every screen calls it -- the poke, the arrival
banner, the chess lobby, the status line while you wait for their move. The
label is resolved on this device from its own storage and is still never
transmitted; the advertisement is identical byte for byte whether every peer is
named or none is.

**Games without a score are no longer invisible to the room.** Which game a
console has open and what its best score is are two facts, and the beacon was
treating them as one: an app with no score -- Chess, Piano, Dice, Trace --
advertised no game at all, so a peer playing one showed as "Choosing a game".
The game index now goes out whenever there is a game, with a zero score when
there is nothing to be best at. An invitation also states its own game rather
than inheriting whatever the activity block was advertising, which is what
turned "RAVI wants to play Chess" into "RAVI wants to play".

**An invitation now reaches you wherever you are.** It raises a banner and
makes a noise, exactly as a poke does, saying who wants to play and which game.
Before this an invitation only appeared if the other player happened to be
sitting in that game's lobby already, which made a two-player game close to
impossible to start. The game is named from what the peer advertises, so this
works for the next two-player game without a line of new code.

**Fixed: a peer's moves were recorded exactly once, ever.** The peer table
copied session traffic across inside the branch that handles a console *first
coming into range*, so the first sighting was recorded and every move after it
was dropped. Nothing complained: the scanner saw the moves and the payload
decoded correctly. Together with the handshake defect below, nearby play could
not have worked at all.

**Two consoles can play the same game of chess.** Open Chess and the first
screen now asks how: pass the device, or play someone in the room. The moves
ride the beacon that is already there -- the same opt-in switch, still
non-connectable, still not a new outbound flow. What goes on air is a session
number, a move number, two square numbers and an acknowledgement: thirty-two
bits, in the four bytes the best score was using, because the advertisement is
already exactly 31 bytes and a move had to displace something rather than
follow it. No name, no profile and no score travels with a move, and that is
structural rather than careful -- the surface a game is given is move-shaped,
so a game could not put arbitrary bytes on the air if it wanted to. It is a
**broadcast**: everyone in range hears the moves, and only the two playing act
on them. Every move received is checked for legality on the receiver's own
board and discarded unless it is legal there, so a confused or hostile
advertiser cannot force a position that is not reachable by playing chess.

**Chess remembers the game.** The board is written to NVS after every move and
again on the way out, so pressing Lock, going Home or running the battery flat
brings the same position back. This was the wrong way round before: young players
put the device down constantly, and a game that evaporated because somebody
pressed a button is a game they stop starting. A remote game is saved too,
session and all -- the moves are advertised state rather than messages, so the
opponent's board is still on the air when you come back and there is nothing to
re-sync. Guest keeps no game, for the same reason Guest keeps no scores.

**Chess has an End game button, which is also how you reset one.** Once a board
survives leaving the screen, walking away stops being a way to abandon a game
nobody can finish -- so there is now a way to say so. It asks twice, relabelling
itself rather than opening a dialog, and once the game is over the same button
offers a new one. In a remote game the declaration reaches the opponent on the
move field with `from` equal to `to`, which is never a legal move and therefore
cannot be confused with one; it costs no extra bytes on a payload with none to
spare. It is tested before the whose-turn check, because a player gives up when
they are stuck, which is usually while they are waiting for you.

**Chess uses the whole screen in landscape.** The board was square, sized from
the shorter axis, and left two empty gutters either side of it on a landscape
panel. It is now sized from the full height -- 200px instead of 176 on a
320x240 console -- and the column that buys carries the pieces each side has
lost, the status and the button. In portrait the same four rectangles become a
band underneath. **Captured pieces are shown for both sides**, as silhouettes
rather than letters, in the order they were taken.

**Fixed: a remote game could never start.** The console accepting an invitation
publishes ply 0 as its answer -- there is no separate acceptance message,
because a separate message is one that can go missing -- but the publish was
gated on having already made a move, and the acceptor plays Black. So the
inviter waited forever for an answer the acceptor was never going to send.

**Fixed: the piano's tone broke up while a key was held.** Two causes, both
real. A resistive panel loses contact mid-press as a matter of course, which
the runtime reports as a release; the note was dropped and restarted a few
milliseconds later, several times a second. The lock screen already allowed for
exactly this and the piano now uses the same grace period. Separately, holding a
key re-arms the note before the last one runs out, and the synthesiser was
snapping the oscillator phase back to zero at that seam -- a step in the
waveform, which is a click. `arm()` now recognises the same script arriving
again while it is still sounding and carries the phase across.

**Fixed: sounds were cut off by the repaint that followed them.** Audio
generation has moved from the frame loop to its own task. The old arrangement
argued that the DMA is far deeper than a frame -- 96ms against a 20ms budget --
which is true of a typical frame and false of the one that matters: a launcher
page turn repaints the whole screen, and on the 4-inch panel that is comfortably
longer than the buffer it has to outlast. So the cue was armed, the DMA filled,
and the buffer ran dry in the middle of the repaint. This is what Previous and
Next sounded like, and it was reported twice. Deepening the buffer would only
have moved the threshold; the worst frame is not bounded by anything. A task
is, and it refills *during* the repaint. It runs above the loop task on the
same core so that it can preempt one, generates under a mutex and blocks
outside it, so `playSound()` never waits on the DMA.

## 5.8.0 — 2026-09-07

**Piano and Chess** — the first two apps here that are not drills, and the
first that adapt to both orientations.

**Piano** is one octave, C to C, with the note name on every key. No score, no
round, no right answer. Hold a key and it keeps sounding. It is offered on every
board: where there is no speaker the key still lights and still names the note.

**Chess** is the full rules for two players sharing the device — there is no
computer opponent. Tap a piece and every square it may legally move to is
ringed, which is both the answer to 26-pixel squares on a resistive panel and
the way you teach the game. Castling, en passant, promotion, check, checkmate
and stalemate are all there; legality is decided by playing each move and asking
whether it leaves your own king attacked, so pins and discovered checks need no
rule of their own. The pieces are silhouettes rather than letters, because a
letter is a literacy test — useless to the youngest players and to anyone whose
sight makes a small glyph hard.

## 5.7.0 — 2026-09-06

**The sound was broken on two boards, the beacon could crash the device, and
now the console tells you when there is a newer version.**

**Cues on the 3.2-inch and 4-inch boards played at a fifth of their length.**
The ESP32's built-in DAC cannot clock at 16 kHz -- its divider wraps rather than
saturating below 22050 Hz -- so the synthesiser generated 16000 samples a second
while the hardware consumed nearly 89000. Every beep came out a fifth as long
and an octave and a half sharp, which is not heard as "too fast" but as a click,
or as a speaker that is failing. Measured on the bench across nine rates; the
rate is now 24 kHz on those boards, where it is exact. The Freenove is untouched
at 16 kHz -- its codec clocks off the APLL and was never affected. The spoken
boot phrase is intelligible on a DAC board for the first time.

Nothing in a log would have shown this. `i2s_get_clk()` reported a healthy
16000.0 Hz in every wrong case, because it returns what the driver was asked
for rather than what the peripheral does.

**Switching the Bluetooth beacon off while the clock was syncing could panic the
device.** Tearing the BLE controller down underneath live Wi-Fi coexistence
callbacks is a race -- consecutive runs alternated between a crash and a
survivable warning. Advertising now stops immediately, as it always did, and the
controller is released later, once Wi-Fi is idle. "Off" still means off on the
air the instant you ask for it.

**A new "Updates" page in About, and a once-a-day notice.** With Wi-Fi
configured, the console downloads one small file listing the current version of
every supported board, compares it with its own, and tells whoever is holding
the device: `5.8.0 available - ask admin to update`. About shows what is
installed, what is available and where to get it.

**Braino still does not update itself, and this is not a step towards it.** No
firmware is downloaded and nothing is installed; a person decides, and does it
from the web installer.

This is the fourth thing that leaves the device, and the first added since the
BLE beacon. It was agreed as a change to what the product promises rather than
reviewed as a feature, and it was built so the promise is enforced rather than
stated. The request carries **nothing about your device** -- no version, no
board, no query string, so it is byte-identical to the one every other Braino
makes, which is why the file lists all boards and the comparison happens on the
device. And the address shown to you is compiled into the firmware, never read
out of the response, so a tampered answer can at worst display a wrong number.
`check_privacy.py` fails the build if either property is lost. The check is not
separately declinable: it runs when Wi-Fi is configured, and a console with no
Wi-Fi never makes the request.

**Nine display themes.** Dark and Light, plus Midnight, Dusk, Paper and a
high-contrast option -- and three period looks: Classic, Silver and Pocket.
They are palettes rather than skins, so they cost about 500 bytes in total. The
theme button now steps back on its left half and forward on its right, because
nine is too many to cycle one way.

Three things had to stop being constants to make those possible, and each had
been quietly closing off a whole class of theme: the top bar's text colour
(which is why Light kept a dark bar), the three launcher tile fills, and the
button corner radius. All are palette entries now.

**Changing the theme left the old one behind.** Settings marked only its
content dirty, so the tab strip -- painted with the background, not with the
content -- kept the palette it was drawn in. Going from Light to Dark gave you
light tabs above a dark screen. It repaints in full now.

**The launcher left ghost tiles on a short last page.** The empty slots were
erased, but `drawButton` paints its shadow offset down and to the right at the
same size, so it overhangs the tile it belongs to -- and the erase covered only
the tile. What survived was a two-pixel-wide, three-pixel-tall L in each empty
slot, belonging to a tile from the previous page.

**The 4-inch board could not wake from sleep.** It went dark and stayed dark,
and the only way back was the reset button -- which, on a console handed to a
young player, is indistinguishable from a broken device. The firmware was awake the
whole time: touch was being read, the wake path ran, and the log reported a
normal panel delay. The panel simply was not switched back on. Waking sent
Sleep Out but never Display ON, which is sufficient on the ILI9341 the code was
written against and not on the ST7796. Display ON is now sent on every wake,
for every board -- it costs one byte on a panel that is already lit.

**The launcher leads with different games.** Page 1 is now Memory, Money,
Flags, Microku, Trace and Counting. It opened with Tic-Tac-Toe and closed with
Whack-a-Mole, neither of which says anything about what a young player learns, and
Trace -- letters and handwriting -- was on page 4 where nobody would find it.
The launcher shows six tiles in landscape and four in portrait, so the first
four are the front page. The README gallery, the About game list and the
installer page all derive their order from the same place, so they move with
it.

**If you have hidden games for a player, check that list.** Per-profile
visibility is stored by launcher position rather than by game, so reordering
reassigns those choices. Every game ships visible, so this affects only a device
where someone has hidden something by hand.

**The clock in Time was drawn over its own screen, twice.** The dial covered the
question printed beneath it -- worst at the centre, where a circle reaches
lowest and a centred sentence has its middle -- and the score header cleared two
strips wide enough to erase 37px off each shoulder of the dial every time the
score changed, leaving the face as a strip with square bites out of it. Both
were present on every board since the screen was written; the 4-inch panel made
them unmissable. Radii on a panel that is not the canvas size now scale by the
smaller of the two axis scales rather than their mean, which was adding another
6% of overhang on the vertical.

**Also fixed:** `env:audiodiag` had been unusable -- its direct-DAC test
uninstalled the I2S driver and never put it back, so every interactive page
crashed on its first note after a completely healthy log. It gains a silent
RATE page that measures the DAC's true rate without needing ears.
`identify_boards.py` could not learn the first board of a new model, because it
could only copy an environment from another board already recorded; it now
derives it from `platformio.ini`.

## 5.6.0 — 2026-09-06

**A new board, and two things to do with the consoles around you.** The
3.2-inch LCDWIKI E32R32P is supported and flashable from the web installer;
Nearby gains a Poke button, and the admin can give the devices in the room
names that never leave this one.

**Name the devices around you.** A tag like `A4F2` says nothing about whose
console it is, so the admin can label one -- up to 10 characters -- and both
the Nearby list and the poke notification then say the name. The tag stays
visible beside it: it is what actually travels, and it is the only way to
notice a label sitting on the wrong device.

The label never leaves the device. `BleBeacon` does not read the table and must
never be given a reason to -- what goes on air is identical byte for byte
whether every peer is named or none is. It is your word for someone else's
console, held in your own console's NVS, the way a contact name works in a
phone. Storing is not collecting, and the list of what leaves the device is
unchanged.

Names are global to the device rather than per player, because the consoles in
the room are the same consoles whoever is holding this one -- and profile-scoped
storage would have failed silently for Guest, which drops all writes. Setting
one is admin-only, on the reasoning that a label every player sees should not be
writable by any player. An empty name forgets the device.

**The on-screen keyboard is now QWERTY, and there is one of it.** Profile
renaming had its own keyboard, Wi-Fi password entry had another, and peer
naming would have been a third. `ui/Keypad` computes the layout once, so the
function that draws a key and the function that decides what a finger hit are
the same function and cannot disagree. It is anchored to the bottom of the
panel rather than placed from the top with a per-orientation constant -- the
old constants were right for the two 320x240-class panels and would have left
the 4-inch board's keyboard floating 84px above its own Cancel button.

**Poke somebody from the Nearby list.** Every peer now carries a *Poke*
button. Press it and that console raises a notification saying who poked it and
makes a sound -- the one Nearby notification that does, because the rest is
ambient news about the room and a poke is a person asking for your attention.

It rides the existing beacon rather than opening anything new, and it had to
displace something to do it: the payload with Nearby on is *exactly* the 31
legal advertising bytes. While a poke is on air the four best-score bytes are
not sent and a two-byte target plus a one-byte counter take their place. The
game stays visible, peers keep the last score they heard rather than showing a
zero, and the score comes back six seconds later.

Two things worth knowing about the mechanism. **A poke is a broadcast, not a
message** -- non-connectable advertising has no addressing, so every Braino in
range hears that one tag poked another, and only the addressed one reacts. And
**the payload layout version is now 3**, so this firmware and 5.5.x ignore each
other's advertisements rather than misreading them; both consoles need updating
for Nearby to work between them.

The Nearby list scrolls with a scroll bar once the peers overflow the screen.
That was already true of every `RowList` screen; what is new is that the list is
now long enough to reach it, and that action chips are hit-tested individually
so one button per peer resolves to the right peer.

**New board: the LCDWIKI E32R32P, 3.2-inch ST7789P3.** The middle sibling of
the family Braino already supports, and the first port whose display, touch,
battery sense and radios were all confirmed on hardware before the profile was
written. It follows the 4-inch board's wiring, not the 2.8-inch one: touch
shares the display's SPI bus with its own CS on GPIO33. The panel is BGR and
does not want inversion, both measured -- which is why the board reads as
broken under a 2.8-inch firmware, drawing a stable picture in wrong colours
with completely dead touch. Audio is enabled, making this the first CYD variant
here with working sound: GPIO26 into an onboard amplifier whose shutdown input
is IO4. Flash it from the web installer, or `pio run -e app_e32r32p`; the
bring-up probe is `pio run -e diag32p`.

The RGB LED channel order and the battery divider ratio are the two facts still
taken from the vendor's pin table rather than measured, and the profile says so
at each field. A vendor table has already been wrong about exactly the LED
field once, on the E32R28T-1.

**Six quiz screens no longer clear the screen between questions.** Math,
Multiplication, Counting, Time, Flags and Percent Circle classified their
question panel as static, and only a full repaint replaces a static element --
so moving to the next question cost a 320x240 wipe, a top bar redraw and a
battery read, every time. The panel is now dynamic: repainted when the question
changes, without clearing the screen.

Percent Circle still clears when it needs to. Its three round types have
genuinely different layouts, so it compares the type across a new round and
asks for a full repaint only when it actually changed.

**The PIN pads no longer flash on every digit.** Entering the admin PIN
repainted the entire screen once per keypress -- in Profiles that was a literal
`Ui::clear()`, a 320x240 wipe costing ~150 KB over SPI and ~30 ms of blanking,
on the one screen where you are deliberately tapping four times in a row.

Both pads are now split by what a digit actually changes: four small circles.
The heading, the Back button and all twelve keys are painted once when the pad
opens. The dots erase themselves, each fill covering its predecessor exactly,
so nothing is left behind when one empties on DEL or on a rejected PIN.

**The web installer can now flash older releases.** It offered exactly one
firmware -- whatever `main` last built -- so when 5.5.0 shipped a defect that
made the two 2.8-inch boards untouchable, the only thing anyone could install
was the broken one. The page now carries a Version selector alongside Board and
Firmware, offering the last few published releases per board.

The binaries are the ones that were actually published under each tag, copied
rather than rebuilt, so an old version cannot quietly become a new build of old
source. They are served from the Pages origin because GitHub's release asset
host sends no CORS header, which blocks the browser's read *after* the flash has
begun. A board that did not exist yet in an older release simply has no entry
for it.

Two things 5.5.1 left open, both worth more than a feature:

The **E32R28T-1 and ESP32-2432S028R are silent** even though they compile the
DAC audio backend. IO4 is declared as the RGB green channel in their board
profiles while the vendor pin table calls it the amplifier enable, and both
cannot be true. Whatever drives IO4 as an LED holds the amplifier in shutdown,
exactly as it did on the 4-inch before that board was fixed. It needs a meter
or one test build, not an argument.

The **two ESP32-2432S028 variants have still never been run** on the hardware
they name, and are still offered from the installer page. That has been open
since 5.2.0.

Also outstanding, and recorded in `docs/RENDER_AUDIT.md`: nine quiz screens
carry only the mechanical half of the render split and still redraw their whole
body on a tap, and the Wi-Fi keyboard repaints thirty keys to change one
character of a password.

## 5.5.1 — 2026-09-05

**Fixes a 5.5.0 defect that made the two 2.8-inch boards untouchable.** If you
flashed 5.5.0 to an E32R28T-1 or an ESP32-2432S028R, the screen drew correctly
and nothing responded to a finger. Flash this.

GPIO25 is ESP32 DAC channel 1, and it is also the bit-banged SPI clock for the
XPT2046 resistive touch controller on both of those boards. 5.5.0 enabled the
built-in DAC audio backend on them; bringing I2S up in I2S_MODE_DAC_BUILT_IN
routes the DAC subsystem onto both of its pads and takes them off the GPIO
matrix. Narrowing the channel with `i2s_set_dac_mode()` picks which pad carries
samples, not which pads are claimed. `Board::begin()` configures touch and then
calls `beginAudio()` forty lines later, so audio took the touch clock.

Nothing is lost by turning it off there: the speaker on those boards never
worked anyway, because IO4 is declared as the RGB green channel while the
vendor pin table calls it the amplifier enable, so the amplifier sat in
shutdown. Sound on them needs both facts resolved on hardware.

**The combination is now a compile error.** `BoardConfig.h` refuses any board
that enables `GUME_HAS_AUDIO_DAC` while a touch, SD, backlight, RGB, battery or
BOOT pin sits on GPIO25 or GPIO26, and requires the speaker to be on one of
them. The 4-inch E32R40T keeps its audio -- its touch clock is GPIO14.

The 4-inch was the only board the audio work was tested on, and it is the one
board this could not happen to. That is the whole lesson.

## 5.5.0 — 2026-09-05

Sound on a second family of boards, and a console that stops redrawing the
whole screen to change one thing on it.

The 4-inch E32R40T now makes noise. It has no codec -- GPIO26 is an ESP32
built-in DAC feeding an onboard power amplifier -- so the existing synthesiser
gained a second output backend rather than a second voice: every cue, and
Cinnamon's pitched pads, come from the same code the Freenove uses. The spoken
boot phrase does not survive 8-bit quantisation and is not expected to.

Every screen used to wipe and redraw all of itself for any change at all. A
full repaint is about 150 KB over SPI and 30 ms of blanking against a 20 ms
frame budget, and twice that on the 4-inch panel -- so three frame budgets to
recolour one button. Screens now paint what changed: one card of twenty-four in
Memory, one cell of eighty-one in Whack-a-Mole, the tiles but not the header
when the launcher pages.

The open question from 5.2.0 is still open: the two ESP32-2432S028 variants are
offered from the installer page and have never been run on the hardware they
name. A report from anybody who owns one is worth more than any feature here --
`docs/PORTING.md` is the checklist.

Known: the E32R28T-1 and ESP32-2432S028R compile the DAC backend but stay
silent, because IO4 is declared as the RGB green channel there and the vendor
pin table calls it the amplifier enable. The two cannot both be true, and it is
not resolved on hardware yet.

### Added

- **Screens repaint what changed, not the whole panel.** `Game` and `AppGame`
  gained a two-phase render: `renderStatic()` runs only when the layout changed,
  `renderDynamic()` runs on every repaint. `Ui::clear()` belongs in the first
  and only the first. The old `render()` is now a default that dispatches
  between them, so a screen that has not been converted behaves exactly as it
  did and conversion happens per screen.

  This was always the intent -- `markDirty()` and `markFullDirty()` have said
  which was needed since the beginning -- but a single `render()` opening with
  an unconditional `Ui::clear()` threw the distinction away one line later, on
  29 of the 40 screens that clear. A full repaint is ~150KB over SPI and about
  30ms of blanking against a 20ms budget; on the 480x320 board it is twice that,
  so three frame budgets to change one tile. The bigger panel did not introduce
  this, it removed the margin that was hiding it.

  **The launcher is converted and is the reference for the pattern.** Paging
  already called `markDirty()`, so the invalidation was correct and was being
  discarded. Next/previous now leaves the header alone, and does not redraw the
  tile chrome either: a tile's rect comes from its slot and its colour from
  `slot % 3`, so the button is pixel-identical between pages while its contents
  are not. `Ui::drawButton` pushes two full tile areas plus a bevel and an
  outline; on a content change the interior is erased with one plain fillRect
  instead.

  Converting it turned up the two things that do not erase themselves once the
  screen stops being wiped, which is what the per-screen work has to look for:
  an empty tile slot on a short last page used to `break` out of the loop and
  now has to be painted over, and the `"%u/%u"` pager text is drawn with an
  opaque background that only covers the glyphs it draws, so `10/12` -> `9/12`
  left the trailing character behind.

- **Sound on the 4-inch E32R40T, from the same synthesiser as the Freenove.**
  GPIO26 is ESP32 DAC channel 2, and the LCDWIKI schematic for this board runs
  it through an RC filter into an onboard 8002-series mono power amp whose
  shutdown input is GPIO4, active low. So the I2S peripheral drives the DAC
  directly via `I2S_DAC_BUILT_IN` and the amplifier does the rest -- no codec,
  no extra wiring, and no second sound vocabulary: every cue in `Sound::` and
  Cinnamon's four pitched pads come from the existing synthesiser, unchanged.
  Volume is linear amplitude scaling, not the dB curve the ES8311 register
  needs.

  **Validated by ear on the E32R40T only.** The E32R28T-1 and ESP32-2432S028R
  compile the same backend and are expected to work -- the vendor pin table is
  the same family -- but neither has been heard, and neither has its amplifier
  enable described yet. On the E32R28T-1 that is blocked on a real
  contradiction: the vendor table gives RGB as IO22/IO16/IO17 with IO4 as the
  audio enable, while this repo's profile claims IO4 is the green LED on
  measured grounds. Both cannot be true, and until it is resolved that board
  stays silent, because whatever drives IO4 as an LED holds the amplifier in
  shutdown.

  **The spoken boot phrase does not survive an 8-bit DAC.** The cue vocabulary
  does. The voice is formant synthesis, and it depends on quiet resonator
  ringing between excitation impulses; at 8 bits, scaled by a volume setting,
  that detail quantises away. The Freenove's codec is 16-bit -- 256 times the
  resolution -- so the two boards genuinely do not sound alike and no amount of
  tuning here will make them. This is a property of the hardware, not a defect
  to chase.

  The audio backend is now three-state rather than binary:
  `GUME_HAS_AUDIO_CODEC` for the codec path, `GUME_HAS_AUDIO_DAC` for the
  built-in DAC, and neither for boards with no speaker path. The two macros
  default to 0 in `BoardConfig.h`, so any file can test them.

  `AUDIO_VOLUME_MAX` moved from a hard-coded constant into `BoardProfile`
  (`audio.maxVolume`), so each board states its own ceiling: 85 for the
  Freenove (unchanged, set by listening), 75 for the DAC boards (not yet set
  by listening -- the vendor rates the amp at 1.5W into 8 ohms).

  `env:audiodiag` is a new standalone probe (same pattern as `batdiag`). It
  answers the three questions silence cannot distinguish, in one reset and
  without the panel or a button: a PWM burst that uses no DAC at all proves the
  speaker, the amp and the enable line; an I2S tone proves the DAC path; and a
  software-timed direct `dacWrite()` tone separates the I2S framing from the
  DAC peripheral itself.

## 5.4.0 — 2026-09-04

A fifth board, and the first one bigger than the canvas the games are drawn
on. Supporting it meant finding every place the firmware had quietly assumed
those two were the same size, which was most of the places that draw.

### Added

- **The 4-inch E32R40T is supported, measured on hardware.** An ST7796
  320x480 panel running 480x320 in landscape, with XPT2046 resistive touch
  sharing the display's SPI bus. It is offered by the web installer and all 31
  games run on it.

  This board is here for a particular audience: a physically bigger, plainer
  screen for players who need one. That is also why playable games reach it
  through `Ui::ScaledRenderer`, which stretches their fixed canvas to fill the
  panel, and why the launcher grows its tiles and the type inside them rather
  than leaving small writing in a large box.

  Every panel fact was measured with a new standalone probe rather than
  inherited: the display bus turns out to be identical to the 2.8-inch board's,
  pin for pin, and **exactly one pin differs -- the backlight is GPIO27.**
  GPIO21, the obvious assumption and the value the 2.8-inch board uses, was
  measured dark twice. That is the pin that fails silently: with the wrong one
  the panel is black while Wi-Fi, BLE, NVS and the screen saver all run
  perfectly, so the log looks healthy and it reads as a dead screen.

  Four peripherals are declared absent rather than guessed -- the SD slot,
  and until measured the LED, speaker and battery sense, which are inherited
  from the E32R28T-1 and annotated with what would disprove each. A wrong
  battery pin does not fail loudly; it reports a plausible fiction.

- **`env:diag4`, a bring-up probe for that board.** Eight pages over serial:
  who is on the SPI bus, a backlight sweep across candidate pins in both
  polarities, geometry and colour order, rotation, both touch wirings, ADC
  candidates, and Wi-Fi and BLE separately and then together. It defines
  neither `TFT_BL` nor `GUME_BOARD_HEADER` on purpose -- a probe must not
  depend on the answer it exists to find.

- **Braino has a voice and a sound vocabulary.** On a board whose profile
  describes a codec it says "Let's play Braino!" at boot and has a vocabulary
  beyond right and wrong. Nothing is a recording and nothing may become one:
  every sound is generated a sample at a time, because a second of 16-bit
  16kHz mono is 32 KB and the app partition is already three quarters full.
  The voice is formant synthesis -- the phrase spelled out as phonemes, three
  resonators driven by a buzz for vowels and by noise for consonants -- which
  is why it sounds like a 1980s home computer. Boards with a bare speaker pin
  are unchanged: the LED pulse is still the whole of the feedback.

- **A way back from a bad touch calibration, and BOOT as a Home key.** The
  wizard only ran when nothing was stored, so a calibration that was present
  but wrong reported as fine and never re-ran -- leaving reflashing over USB
  as the entire recovery path. Settings -> Admin -> Recalibrate touch is the
  control. The BOOT key returns to the launcher, wakes the panel and dismisses
  the saver; a board that wires no key behaves exactly as before.

### Fixed

- **Wi-Fi rebooted the console whenever the beacon was on.** `esp_wifi` will
  not share the radio with a Bluetooth controller unless Wi-Fi is
  power-saving, and it does not degrade or return an error -- it calls
  `abort()`. Scanning disabled modem sleep to get a complete network list, so
  opening the Wi-Fi screen with the beacon enabled rebooted the device, and
  rebooted it again on the retry. The beacon is off by default, which is why
  this survived: it only bit an owner who had turned it on.

- **Games were laid out against the panel instead of their own canvas.** A
  playable game draws into a fixed 320x240 canvas that is then stretched, so
  `SCREEN_WIDTH / 2` asked for the panel's midpoint in canvas units and landed
  half as far again across. Every centred element sat 120px right on the
  4-inch board. Corrected across 29 files.

- **The launcher tile grid never adapted.** Its gear, profile chip, lock and
  top bar all measured the live panel; the tiles alone were fixed at the
  320px geometry, so they stopped two-thirds of the way across on the first
  screen anyone sees.

- **Artwork tore into bands.** Image blits are one scanline per address
  window, so through a scaling renderer each 1px row became 1.33px and
  consecutive rows alternately overlapped and gapped. Flags and maps now blit
  1:1 to the panel and are centred in the space the layout gives them; they
  are never resampled, so an enlargement is a whole-pixel replication.

- **Pie slices detached from their circles.** `fillCircle` uses the averaged
  axis scale so it stays a circle, while the wedge points were scaled per axis
  and landed on an ellipse -- bulging past the rim at the sides and falling
  short top and bottom.

- **Scores, Settings and Wi-Fi were drawn for one screen size.** Scores had
  not a single reference to the panel's size. Wi-Fi wrote seventeen of its
  rects out twice, once to hit-test and once to draw, so any change had two
  places to go wrong -- its geometry is stated once now. All three fill the
  panel, and portrait becomes possible for them for the first time.

- **A sync badge that had been wrong since before this board.** Its x was a
  design-space origin added to a measured text width. At 320 the two spaces
  coincide and it looked right; anywhere else the badge lands short of the
  text it belongs to.

### Changed

- `TouchProfile` gains `irqUsable`. The resistive gate accepts a press when
  the IRQ reads low **or** pressure is high, so an IRQ with no pull-up fitted
  does not degrade touch -- it defeats it, reporting a touch on every poll
  forever. Whether the resistor is fitted is a property of the board, so it is
  stated rather than inferred, and filled in for all five boards.

- `CLAUDE.md` and `AGENTS.md` now say that features and fixes start from `dev`
  and that the rule is not an agent's to overrule -- with the specific
  instruction to `git fetch` before forming an opinion about a branch, after
  an agent branched from `main` on the strength of local refs it had never
  fetched.

## 5.3.0 — 2026-09-02

A fourth board, and the first one this project can honestly say it has run.

The Freenove FNK0104B is an ESP32-S3 with a capacitive touch panel, and
supporting it meant the board contract had to stop assuming a resistive
controller — so `TouchProfile` now describes either kind, and `AudioProfile`
grew from a single speaker pin into something that can describe a codec.
Braino makes sounds for the first time.

Unlike the two ESP32-2432S028 variants, this port was not built from a
published pin map. Display, backlight, touch at all four rotations, battery
sense, the codec and the speaker were each confirmed on a device before the
values were written down, using a new bring-up probe that ships with it.

Three of that board's peripherals are switched off rather than half-wired,
each because the profile cannot yet describe the hardware, and each with an
issue carrying the pin map and the measurements needed to finish it. The
README says plainly what a user will notice.

The older open question is unchanged and still worth more than any feature
here: the two ESP32-2432S028 variants are offered from the installer page and
have never been run on the hardware they name. If you own one, telling us
whether it works is the most useful thing you can send — `docs/PORTING.md` is
the checklist, and the board-port issue template asks for the pin map and its
source.

### Added

- **The Freenove FNK0104B is supported, on real hardware.** A 2.8-inch
  ESP32-S3 board with the same ILI9341 240x320 panel, an FT6336U *capacitive*
  touch controller, 16 MB flash and 8 MB PSRAM. It is offered by the web
  installer and all 31 games run on it. Unlike the two CYD variants, this port
  was brought up on a device rather than from a published pin map: display,
  backlight, touch at all four rotations, battery sense and the audio path were
  each confirmed by measurement.

  Three peripherals are deliberately switched off rather than half-wired, each
  because the board profile cannot yet describe the hardware: **sound** (an
  ES8311 codec, not a speaker pin), the **status LED** (one WS2812, not three
  PWM channels) and the **SD card** (SDMMC, not SPI). Each degrades quietly and
  each has an issue with the pin map and the measurements needed to finish it.
  The battery percentage is correct; the charging verdict is not yet validated
  on this board's charger.

- **Braino makes sounds, on a board whose profile describes a codec.**
  `beepOk()` and `beepError()` play a rising two-tone and a low double buzz
  through the ES8311 on the Freenove FNK0104B, as well as pulsing the LED where
  one exists. `AudioProfile` grew from a single speaker pin to something that
  can describe a codec: an I2C control address, the five I2S lines and an
  amplifier enable with its polarity.

  A beep is *rendered* into a static buffer when it is asked for and *fed* to
  the I2S DMA a slice at a time by `tickAudio()`, which the runtime calls once
  per frame beside `tickRgb()`. It has to work that way: `beepOk()` is called
  from game code inside a 20ms frame budget, and playing a 200ms note the way
  the bring-up probe does would blow that budget on every correct answer in
  every game. Volume is capped at `AUDIO_VOLUME_MAX = 80` -- a ceiling in the
  same spirit as `BRIGHTNESS_MIN`, for a handheld held near a young player's ears --
  and the amplifier is powered only while something is playing.

  Boards with a bare `speakerPin` are unchanged: `beep()` is still a stub and
  the LED pulse is still the whole of the feedback.

- **The board contract describes capacitive touch.** `TouchProfile` carried an
  XPT2046 and nothing else, so a board wiring an I2C controller could not be
  described at all. It now carries a `TouchKind` and both pin sets, and
  `BoardConfig.h` asserts per arm rather than demanding SPI lines of every
  board. A capacitive panel reports pixels, so it never enters the calibration
  wizard -- a screen its owner could not otherwise get past.

- **`pio run -e s3diag`**, a standalone bring-up probe for ESP32-S3 boards:
  panel, rotation, I2C scan, live touch mapping, battery, and the full audio
  path including a record-and-playback microphone test. Built alone, in the
  same spirit as `wifidiag` and `batdiag`.

### Fixed

- **Turning the BLE beacon on made the screen flash every couple of seconds.**
  Three things change the header on their own schedule rather than the screen's
  -- the clock, the battery badge and the notification banner -- and each was
  answered with a full repaint: ~150 KB over SPI and about 30 ms of visible
  blanking, to change something in the top 30 pixels of a 240-pixel panel.

  The battery is what made it constant. One percent is roughly 2 mV on the
  mid-discharge plateau, and with the divider halving the cell before the ADC
  sees it, a single ADC count is worth most of a percentage point -- so the
  mapped percentage crossed a boundary far more often than the pack actually
  discharged. Switching the beacon on widened the supply ripple enough to make
  that continuous, which is why it looked like a BLE fault rather than a gauge
  one.

  Both halves are fixed. `Game::renderChrome()` repaints the header strip
  alone, an eighth of the panel and comfortably inside the 20 ms frame budget
  where a full repaint is 150% of it; screens carrying their own header
  override it, and one that cannot repaint its chrome in isolation asks for the
  old behaviour. And the displayed percentage now carries a two-point deadband,
  so the number itself stops twitching. Both endpoints are exempt -- "100%" on
  the charger and "0%" about to die are the readings people act on. A side
  effect worth having: the low-battery banner can no longer flap on and off
  while the reading sits on its threshold.

- **The battery gauge was sampled from the render path.** Eight ADC reads and
  both filters ran inside whichever frame found the 2 s cache expired, and that
  frame was almost always a top bar being drawn -- so the filters advanced on
  the UI's cadence rather than on a clock. Sampling now runs on its own
  priority-1 task pinned to core 0, the same shape as the watchdog monitor, and
  every accessor does nothing but copy the published snapshot. Readers take the
  voltage, the charge verdict and the percentage from one sample rather than
  three, so a "battery low" can no longer be reported about a pack the same
  sample knows is charging.

- **Opening the Wi-Fi screen with the BLE beacon on rebooted the device.**
  `WifiGame::runScan()` disabled Wi-Fi modem sleep before scanning, because a
  sleeping radio misses probe responses and the network list came back short.
  That is true, and esp_wifi also refuses to share the radio with a Bluetooth
  controller unless Wi-Fi is power-saving -- and it does not degrade or return
  an error, it calls `abort()`:

  ```
  E wifi: Should enable WiFi modem sleep when both WiFi and Bluetooth are enabled!!!!!!
  abort() was called
  ```

  From the outside this looked like "Wi-Fi is broken": the console restarted
  every time the owner tried to connect, and restarted again on the retry. The
  beacon is off by default, which is why this survived since it was introduced
  -- it only bites someone who turned the beacon on and then went to the Wi-Fi
  screen, and then it bites every single time.

  Modem sleep now stays on whenever the BT controller is up. The condition is
  asked of the controller directly rather than of `BleBeacon`, because that is
  the exact thing esp_wifi tests and the two cannot then drift; going through
  the beacon's own state would leave a gap wherever the controller is up for
  another reason, such as the Nearby scanner. The cost is a scan that may miss
  a distant access point while the beacon is on, which is the right trade
  against a reboot.

  `src/wifi_diag.cpp` has the same line and keeps it: that environment is built
  alone, with no BLE in the image, so there is no controller to conflict with.

- **The console was almost inaudible, and it was a unit bug.** ES8311 register
  0x32 is the DAC volume and it is linear in **decibels** -- half a decibel per
  step, `0xBF` unity, `0x00` silence. Both the firmware and `src/s3_diag.cpp`
  scaled the percentage straight onto the byte, which treats a logarithmic
  register as a linear one and is wrong by up to 25 dB. The default 60% was
  landing on `0x98`, which is **-19.5 dB** -- a tenth of the amplitude the
  number implied, and too quiet to hear across a room. The error was worst
  exactly where people leave a volume control, in the middle; at the far end it
  failed the other way, with 100% mapping to `0xFF`, **+32 dB**, which would
  have clipped every sound into a square wave.

  A percentage is now a fraction of amplitude -- 100% unity, 50% -6 dB, 10%
  -20 dB -- clamped at unity, since above 0 dB the register is digital gain on
  a signal already near full scale and buys only clipping. The probe was
  corrected in the same change: a bench instrument that disagrees with the
  product about what "80" means is worse than no instrument.

  Three other things were quiet independently, and all three are fixed:
  the synthesiser's output scale (26000 to 32000, with every cue's amplitude
  raised in proportion -- topping out at 55 on a 1-inch driver was leaving
  range unused); the formant bandwidth (90 Hz to 60 Hz, which is a *loudness*
  control here, because the excitation is one impulse every 143 samples and
  what fills the gap is the resonators ringing -- at 90 Hz the ring had decayed
  to a tenth before the next pulse, so most of every vowel was near-silence);
  and the fricative makeup gain, which is what the S in "Let's" was losing.

- **"Let's play Braino!" is slower, and now intelligible.** 1.45 to 2.4 seconds
  for four syllables, about half conversational rate. Synthetic speech with no
  pitch movement carries none of the prosody a listener leans on, so duration
  is the only cue left for where one sound ends and the next begins. The
  stressed vowels are now the long ones, and each diphthong is three steps
  rather than two -- F2 climbs around 550 Hz across an "EY" and the ear tracks
  that sweep, where a single jump was audible as a click at the join and read
  as two vowels.

- **The profile name entry has a way out.** The keyboard shared by **Add
  Player** and **Rename** could only be left by committing: `DEL` clears
  characters and `OK` commits, and `OK` on an empty field created a
  default-named profile -- so the give-up gesture a player reaches for made
  the very profile they were trying to avoid, and removal is admin-only. There
  is now a **Cancel** in the corner the admin PIN's Back button already owns,
  and `OK` on an empty field errors instead of writing. The name entry also
  gets its first mock-up in `docs/screens/`, now on the site with the rest of
  the Profiles screens.

## 5.2.0 — 2026-08-27

The release that stops assuming one board. The installer picker now offers
three, the build is pinned so the figures below mean something to somebody who
did not measure them, and the privacy claim says what the firmware actually
does rather than an absolute the same page then contradicts.

**Read this before flashing a CYD.** The **E32R28T-1 / ESP32-32E** is the board
this firmware is developed and tested against, and it is the only one that has
been. The two **ESP32-2432S028** variants are ports built from published pin
maps and vendor board definitions; nobody has run this build on either. They
are offered rather than held back because a port that no owner can try never
gets tested — but "offered" is not "supported", and the page and the README both
say so. If you own one, a report either way is the most useful thing you can
send. `docs/PORTING.md` is the checklist.

Two boards sold under the same name can carry different display controllers, so
the picker asks which variant you have. Flashing the wrong image gives inverted
colours, dead touch or a blank screen — not an error message.

Flash 2,353,205 / 3,145,728 (74.8%), RAM 72,588 / 327,680 (22.2%), measured on
`env:app` for the E32R28T-1.

### Added

- **The ESP32-2432S028 joins the picker, as two entries rather than one.** The
  marketplace name covers at least three display revisions, and they differ in
  ways that fail silently: the original micro-USB board is an ILI9341 with the
  backlight on GPIO21, MISO on GPIO12, SPI mode 0 and BGR order, while the Rv3
  dual-USB board is an ST7789 with the backlight on GPIO27, no MISO wired, SPI
  mode 3 and RGB. One profile covering both would be wrong for whoever owns the
  other. Battery sense is GPIO35 on this family, not the GPIO34 the E32R28T-1
  uses — GPIO34 is the light sensor there, which is exactly the class of
  difference that produces a plausible wrong reading instead of a failure. The
  classic variant also has the RGB LED and speaker the Rv3 lacks. Each is a
  profile header under `include/boards/` plus a `[board_*]` section, per
  `docs/PORTING.md`; no file under `src/` learned a new pin number.

- **Ten environments, built and offered.** `app`, `bringup` and `batdiag` now
  exist for each of the three boards, alongside the board-independent
  `wifidiag`. CI and Pages build the set, and `gen_site.py` derives the picker
  from the `[board_*]` sections, so a board cannot be added to the tree without
  becoming flashable from the page — or failing the check that says it is not.

### Changed

- **CI builds what the change can break, not everything, on a pull request.**
  `app` always builds because it is the product; `bringup`, `batdiag` and
  `wifidiag` build when HAL, board, battery or Wi-Fi files are touched. Pushes
  to `main` and `dev` stay conservative and build the lot. Ten environments per
  documentation typo was the alternative, and it is the reason nobody wanted to
  wait for CI.

- **The build is reproducible.** `platform = espressif32` was bare and every
  library carried a caret range, so a checkout of a fixed commit resolved to
  whatever was newest that day -- a different Arduino core, a different Xtensa
  toolchain, a different ArduinoJson. `^7.0.4` had already floated to 7.4.3 in
  practice. Worse, `map-n-flag` tracked its default branch, so the flag and
  outline artwork could change under a release build without a byte changing
  here. Everything is now pinned to what the documented flash and RAM figures
  were actually measured on: `platformio/espressif32@7.0.1` (Arduino core
  3.20017.241212, toolchain-xtensa-esp32 8.4.0+2021r2-patch5), TFT_eSPI 2.5.43,
  ArduinoJson 7.4.3, NimBLE-Arduino 1.4.3, and `map-n-flag` at commit
  `3c412cb` -- the upstream carries no tags, so the commit is the only
  immutable handle. Nothing is upgraded; this pins the known-working build so
  the size figures in `README.md` and `CLAUDE.md` mean something to a
  contributor who did not measure them. A clean-slate resolution reproduces
  `env:app` at 2,353,205 bytes flash and 72,588 bytes RAM on the machine the
  documented figures were read from. It is not bit-identical across hosts: the
  same commit built on the Linux runner comes out 172 bytes smaller in flash
  and 48 smaller in RAM. Pinning fixes what the build is made of, not which
  toolchain binary assembles it, and `check_docs.py` compares the documents
  against your own `.pio` ELF -- so the figures here are a local reading, not a
  claim about the image CI publishes.

- **The privacy claim no longer overstates itself.** The README, the installer
  page and the About app's credits page each said some form of "the device
  sends nothing anywhere" -- while the same documents described NTP, the
  `ip-api.com` time-zone lookup and the BLE beacon a few lines below, and
  About's own radio page shows the beacon broadcasting live. Nothing about
  what the firmware does has changed, and the strong claims are all still
  made: no accounts, no analytics, no telemetry, no personal-data collection.
  The absolute one is gone, replaced by wording that names the optional
  exchanges it excepts. On the device, the credits page now points at *What
  the radios do* rather than restating a promise -- the same derive-rather-
  than-restate rule as the game list. `tools/check_privacy.py` now fails the
  build on the absolute forms, and equally on a public document that drops the
  strong claims instead of correcting them.

- **Contributor build instructions match the tree again.** `CONTRIBUTING.md`
  claimed `pio run -e app -e bringup -e wifidiag` built "every firmware
  environment". It omitted `batdiag` for most of the project's life, and once
  two more boards arrived it was missing seven of ten. The command is now
  derived from `platformio.ini` the same way `release.yml` derives it, so it
  cannot drift again, with the default board's four given separately for
  everyday work.

- **The site's board-porting guidance describes the current architecture.** It
  said Braino targets one board and pointed at `AGENTS.md`; it now says a board
  is a profile under `include/boards/<id>.h` plus a `[board_<id>]` section in
  `platformio.ini`, and links `docs/PORTING.md`. Stale references calling
  `include/BoardConfig.h` the place pins are defined are corrected in
  `BOARD_E32R28T-1.md` and `cases/README.md` -- that file selects a profile and
  static_asserts against it, and holds no pin of its own.

- **The installer's site generator now runs on every pull request.**
  `tools/gen_site.py` writes the landing page and the esp-web-tools manifests
  behind the flash button, and until now nothing but the Pages workflow ever
  executed it -- so a generator failure was found after merge to `main`, as a
  dead installer rather than a red pull request. It is now a step in the
  required `verify` job, and deliberately **ungated**: it runs even when the
  firmware build is skipped, because changes under `site/`, `docs/`, `tools/`
  and `.github/` are both the ones that gate skips and the ones most likely to
  break the installer. It needs no PlatformIO and adds seconds.

- **Pages fails fast.** The Pages workflow generated the site *after* building
  ten firmware environments. Site generation now runs first, so a missing
  placeholder or an orphaned still is caught in seconds instead of after
  twenty minutes of compiling. The firmware set it builds is unchanged.

### Fixed

- **The installer page generates again with more than one board.** Generalising
  `site/index.template.html` for multiple boards removed the `{{BOARD}}` and
  `{{BOARD_BUY_URL}}` placeholders but left `tools/gen_site.py` substituting
  them, so `check_docs.py` failed and `gen_site.py` itself refused to run --
  its single-board guard fired the moment a second `[board_*]` section
  appeared. Both halves are now consistent: the substitutions are gone, and so
  is the guard, whose stated precondition was exactly the generalisation that
  has since happened. The guards that matter are untouched -- a board still
  needs an environment that builds it and a `BOARD_DETAILS` entry naming it,
  so "supported" still means "flashable from the page".

## 5.1.0 — 2026-08-27

The release that opens the project up. Everything a stranger needs in order to
build it, port it, report a fault or send a change is now in the repository:
a security policy, a code of conduct, issue and pull-request templates, a
licence split that says plainly what the GPL grants and what the name does not,
and a release that is cut by pushing a tag rather than assembled by hand.

Also here: the lock screen says which device it is, the battery reports its
charging state honestly, and the firmware can say which build it is carrying.

**Supported hardware is the E32R28T-1 / ESP32-32E alone.** Support for further
CYD variants exists on `dev` and is deliberately held back from this release.
Supported means someone holding that board can flash it from the installer page
and have it work; no second board has cleared that bar yet, and shipping one
that has not is how a project acquires users it cannot help. Porting is the
single most useful thing a contributor can do here — see
[docs/PORTING.md](docs/PORTING.md).

Flash 2,353,221 / 3,145,728 (74.8%), RAM 72,588 / 327,680 (22.2%).

### Added

- **Releasing is a tag now.** `.github/workflows/release.yml` builds every
  environment `platformio.ini` declares, packs them with the new
  `tools/pack_release.py`, and publishes a GitHub release carrying all four
  flash parts plus a single `-merged.bin` per environment, `SHA256SUMS.txt`
  and `FLASHING.txt`. 5.0.0 was assembled by hand -- four builds, sixteen
  copies, four `esptool` invocations and notes typed out beside a changelog
  that already said the same thing.

  Two things are derived rather than restated, both because the hand-kept
  version of each has already failed here. The environment list comes out of
  `platformio.ini`, since `pages.yml` hard-coded its own and every Pages
  deploy died silently for two pushes. The flash mode, frequency and size are
  `keep`, so `esptool` reads them from the bootloader the build just produced
  rather than from a fourth copy of the board's description -- verified
  byte-identical to the explicit flags.

  The packing is a script rather than workflow YAML so it can be run against a
  local build: `python tools/pack_release.py --out dist`. YAML is only ever
  executed on a tag, which is the worst moment to learn it was wrong.

  The workflow refuses to publish if the tag disagrees with `BRAINO_VERSION`,
  or if the version is a `-SNAPSHOT`. `dev` carries a snapshot between
  releases by design, so without that guard the first mistaken tag would
  publish a "release" the firmware itself describes as unreleased -- and a
  published release cannot be quietly corrected.

- **The lock screen carries a header.** The **Braino!** wordmark and the
  battery level, with the copyright line beneath them. Somebody who finds the
  device locked in a bag can now see what it is and whether it is about to die
  without touching anything -- previously the only screen they could reach
  without unlocking said nothing at all. Nothing drifts the way the screen
  saver's wordmark does: the saver is up for hours and has to worry about the
  panel, this screen is up for `LOCK_TIMEOUT_MS`, so the header is painted once
  and the progress bar remains the only thing repainted per frame.

  The copyright gets its own row rather than sharing the wordmark's, because
  the battery badge is variable width -- 22px at 72%, 36px at 100% on the
  charger -- and on the 240px portrait panel the three do not fit across one
  line at the badge's widest. That collision would have appeared only on a
  charging device at full battery, which is exactly the kind that ships.

- **`SECURITY.md`**, with a private reporting route and, more usefully, an
  explicit out-of-scope list. The admin PIN is a parental control and not a
  security boundary; saying so in the policy is kinder than saying it in a
  reply to somebody's first report.
- **`CODE_OF_CONDUCT.md`** (Contributor Covenant 2.1), with one addition
  particular to this project: screenshots and issues here carry young players'
  profile names, so redaction is treated as an ordinary part of review.
- **Issue and pull request templates.** The bug report asks which board and
  which build, because those are the two things a firmware report is useless
  without. The board-port template asks for a pin map and its *source*, since a
  confident wrong pin map costs more time than a partial one.
- **The open list moved to the issue tracker.**
  `code_review_remaining_things_to_fix.md` is gone, and its contents were
  re-checked against the tree and filed as #44-#51. Three of its twelve items
  were already tracked (#7, #8, #30), one had quietly become true and was
  dropped, and three others had partly landed and were narrowed to what is
  actually still open. A file whose name read like leftover scaffolding was
  holding the most contributor-facing content in the repository.

### Changed

- **The copyright holder is now stated as an individual**, in `AppVersion.h`,
  on the device, and in every document. It named the brand before, which cannot
  be right: a trading name that is not an incorporated entity cannot hold a
  copyright, and a GPL notice naming a holder that does not legally exist is
  precisely the notice a downstream user cannot rely on. `NOTICE.md` was
  rewritten to keep copyright and trademark apart, and to state the one thing a
  fork is asked to do before shipping -- rename, which is an edit to a single
  header.
- **CI builds `batdiag`.** All four PlatformIO environments now build in both
  workflows. `batdiag` was built by neither for its whole life: `check_docs.py`
  only validates environments the installer offers, and a bench tool is
  deliberately not offered, so it fell through every net. It builds today; that
  was luck, not a check.

### Fixed

- **Network names no longer reach the serial console.** The saved SSID was
  printed at boot, on save, on connect, on the Wi-Fi join screen and on its
  readback line, and the scan picker logged the *neighbours'* network names as
  well. A serial log is the one artifact of this device that routinely leaves
  the house -- pasted into a bug report, or read by whoever plugs in a cable --
  and the network's name belongs to the household, not the firmware.

  Every diagnostic those lines carried is preserved without the name: whether
  credentials exist, the byte counts NVS actually wrote, and a round-trip
  verdict on the readback that says strictly more than printing the name did.
  The name is still on the device, in System Info and the network activity
  list, where the person reading it is the person holding it. `env:wifidiag` is
  the one deliberate exception and now says so in a comment: a bench radio
  scanner that redacted its own results would answer nothing.


## 5.0.0 — 2026-08-26

An admin profile behind a four-digit PIN, so device settings and one profile
are out of a player's reach -- and Elements, the periodic table, as game 31.

The major bump is deliberate: this is the first release where an existing
device changes behaviour under its owner rather than only gaining features.
A console that upgrades to this gains an Admin profile it did not have, stops
booting into whatever profile was last used if that profile is the admin, and
starts refusing settings changes to everyone else in the house.

Flash 2,353,001 / 3,145,728 (74.8%), RAM 72,572 / 327,680 (22.1%).

### Added

- **Every build says which build it is.** `BRAINO_VERSION` is 5.0.0 across every
  flash of this release, so it cannot answer the question anyone actually asks
  of a board on a desk: *is this the release, or the branch I was part-way
  through an hour ago?* A pre-build script now stamps the branch and the
  abbreviated commit into the firmware, and the compiler supplies the build
  time. Three places read it and none of them restates it: About's new last
  page, **This build**; System Info's Device tab, as `Branch`, `Commit` and
  `Built` rows; and a `[boot] build=` line in the serial log, so a log pasted
  into an issue identifies its own firmware. A build from a source tarball with
  no git reads `unknown` rather than inventing a plausible commit.

  The build time is deliberately **not** a compiler flag like the other two.
  PlatformIO folds build flags into its build signature, so a flag that changes
  on every invocation would invalidate every object in the tree and make
  `pio run` a permanent full rebuild -- about 100 seconds instead of 25, for
  everyone. It comes from `__DATE__`/`__TIME__` in one small translation unit
  that the script deletes before each build, so exactly one file recompiles.
- **A Lock button.** A padlock beside Home on the top bar, and on the
  launcher's own header in both layouts, blanks the panel immediately; the next
  touch lands on the existing Hold to unlock screen and a completed hold
  resumes exactly what was open. It reuses the wake lock rather than adding a
  second lock state, and an explicit press produces the lock screen even for an
  owner who has switched Hold to unlock off -- that press is the request. The
  tap is consumed by the shell above the active screen, so nothing under the
  padlock is pressed as well. Making room for it narrowed the top bar's Home
  slot from 42px to 32px and moved the title's start from 48 to 62.

### Fixed

- **The lock screen's footer is no longer cut mid-word on the device.** It went
  through `Ui::fitted()`, which truncates and ends in a `.`; past that, a line
  wider than the panel loses its tail silently, because TFT_eSPI drops
  characters once x reaches the viewport's right edge. The footer now takes the
  longest wording that measures whole against the live panel, wraps at a word
  break if none fits, and clamps both lines inside the screen; `renderLock()`
  also resets the viewport, since the lock screen owns the panel and should not
  inherit another screen's clip. The mock-ups could not have caught this -- PIL
  has its own metrics and clips nothing -- so the generator now draws the
  portrait lock screen too, where the sentence is tightest, and the firmware
  logs the panel size and the measured footer width once per lock paint.
- **Profiles are players throughout the firmware, UI and docs.** The profile
  APIs are now `playerCount()`, `addPlayer()` and `removePlayer()`, the runtime
  singleton is `BrainoApp`, and on-device text talks about players. The
  persisted NVS namespace and profile-count key keep their old names so
  existing devices do not orphan profiles or scores.
- **Flag capital bonus answers no longer stay on the same button.** Flags and
  State Flags now reshuffle the fixed option array when entering the capital
  bonus phase, move `correctBtn_` with the answer, and force the answer off the
  just-pressed slot.
- **The battery badge has real clearance and a bordered level strip.** The
  shell is taller so the percentage digits no longer touch the outline, and the
  internal level strip is drawn inside its own border without changing the
  width contract used by the launcher header.
- **The hold-to-unlock footer now fits in both orientations.** Lock-screen
  strings are measured and fitted against the live panel width, and the footer
  is anchored to the bottom of the panel instead of inheriting all the stacked
  spacing above it.
- **Automatic NTP resync is now configurable.** Settings → Device shows a
  global `Sync: Nh` control, admin-writable from 1 to 24 hours with a 6-hour
  default. The value is mirrored in RAM for `tickTimeSync()`, while boot sync,
  manual **Sync now** and failure retries keep their existing paths.
- **`verify` was red on `dev` for every pull request**, whatever the request
  contained. `tools/check_frame_rules.py` is a ratchet over the memory and
  frame-budget rules, and its baseline had fallen behind four files, so the
  job failed before it could say anything about the change under review. A
  check that is always red teaches people to ignore it, so the counts are
  brought back under the baseline rather than the baseline raised to meet
  them:
  - `SettingsGame.cpp` was never in debt at all -- the `new` arm of the heap
    rule was matching *inside a string literal*, so `renderPinPad(host, "Enter
    new PIN")` read as two raw allocations. The checker now blanks string
    literals before matching, which also stops a `"http://..."` URL being
    mistaken for a trailing `//` comment. `GreWordTable.cpp` was a false
    positive of the same kind.
  - `Board::addPlayer()` grew a `const char*` form that builds the stored name in
    a stack buffer, so boot's default Admin profile allocates nothing and the
    empty-name fallback no longer builds `String("Player ") + n` only to throw
    it away. The `String` overload stays for `ProfileGame`, whose draft name
    genuinely is one.
  - `NearbyGame`'s `scoreText()` returned a `String` per row -- four heap
    blocks per rebuild with two peers on screen, churning while the scanner
    keeps the list moving. It writes into a caller-owned buffer now, which is
    what `RowList` itself was rewritten to do.
  - `SystemInfoGame`'s loop-load, worst-work, worst-frame, loops, boot-count,
    fragmentation, RSSI, channel, brightness, saver and stall rows build with
    `snprintf` into a reused stack buffer. These are the rows somebody watches
    *while* chasing a slow frame, so they were the worst possible place to be
    churning the heap.

  The ratchet has been lowered to the new counts, so none of it can climb
  back. Flash is 884 bytes smaller as a side effect.

### Added

- **Board profiles — a board is now two files, and nothing else.** The
  firmware was tied to the E32R28T-1 by construction: `include/BoardConfig.h`
  held one board's pins as global constants, `SCREEN_WIDTH`/`SCREEN_HEIGHT`
  were literal 320 and 240, and a second board meant copying thirty `-D` flags
  into a second `platformio.ini` section. Now `include/boards/<id>.h` holds the
  whole board — pins, rotations, the battery divider, which peripherals exist
  at all — and a `[board_<id>]` section carries only the macros TFT_eSPI
  insists on being told at compile time. **No file under `src/` names a GPIO
  number any more.** The landscape canvas is derived from the panel and its
  rotation rather than stated, so a differently sized board gets the right
  constants without an edit. A peripheral a board does not wire is `PIN_NONE`
  and the firmware degrades quietly, so a board with no SD slot, no LED or no
  battery needs no code change. `docs/PORTING.md` is the checklist.
- **A statement of which boards *cannot* be supported.** Optional hardware and
  missing hardware are different answers and used to be blurred together. Four
  things are now hard requirements — a panel of at least 320×240 in landscape,
  a touch controller, the backlight on a GPIO, and 4 MB of flash for the 3 MB
  app — and a board missing one fails to compile with a message naming it,
  rather than flashing into a screen nobody can read or press. The SD slot, the
  RGB LED, the speaker and battery sensing stay genuinely optional.
- **The web installer now derives its board list from `platformio.ini`.** A
  board that can be supported has to be flashable by the person who owns it,
  not only by someone with a toolchain, so "supported" and "offered on the
  page" are now the same set by construction. `gen_site.py` reads the
  `[board_*]` sections and refuses to generate until a new board has a label, a
  firmware entry and a CI build behind it; `check_boards.py` reports the same
  gaps without needing to build.
- **`tools/check_boards.py`, and a compile-time cross-check.** The panel is
  necessarily described twice — once to TFT_eSPI, once to us — so
  `BoardConfig.h` static_asserts `TFT_WIDTH`, `TFT_HEIGHT` and `TFT_BL` against
  the profile. The backlight one matters most: with the wrong `TFT_BL` the
  panel is completely dark while Wi-Fi, BLE, NVS, the LED and the screen saver
  all run perfectly, so it reads as a dead screen rather than a wrong pin. The
  script catches what the compiler cannot — a profile field a board never
  filled in, a header no section points at, a board-specific flag that has
  drifted into `[common]` where it would silently apply to every board.
- **Hold to unlock, coming out of the screen saver or panel sleep.** A single
  stray press used to dismiss the saver and land straight on whatever screen
  was underneath -- mid-game, or on Settings -- which in a bag or a coat
  pocket meant phantom taps on live UI. `swallowTouch_` suppressed the *next*
  press, which never helped: the press that dismissed the saver was itself the
  unintended one. A touch now lights the screen and nothing else, onto a lock
  screen whose unlock button has to be held for about a second, with a
  progress bar so it is obvious what the device is waiting for. It covers both
  the saver and panel sleep, works in both orientations, and returns you to
  exactly the screen, profile and orientation you left.

  It is **not** a PIN and is disjoint from the admin PIN: unlocking neither
  grants nor revokes admin. The hold forgives up to 150ms of lost contact,
  because a held press on a resistive panel drops out intermittently as a
  matter of course -- a detector that reset on the first gap would feel broken
  while looking correct in code. Nobody unlocking within 12 seconds sends the
  device back to sleep rather than leaving it lit. On by default; switch it off
  in **Settings -> Power -> Hold to unlock**, which like every device setting
  is global and admin-writable only.
- **`cases/` — printable enclosures, one folder per board.** The first is
  `cases/E32R28T-1/`: a two-part screwed shell for the 2.8-inch board, as STL
  and as a Bambu Studio project with the print profile intact, plus the notes a
  slicer cannot infer. A case is explicitly **not** required for a board to be
  supported; the folder exists because someone who has never opened a CAD tool
  should not be handed a bare board and told to improvise. Ports are encouraged
  to add their own folder.
- **A licence.** The repo had none, which meant default copyright -- all
  rights reserved -- so nobody could legally contribute to a project that was
  asking for contributions. It is now **GPL-3.0-or-later**, so ports and
  modified builds stay available to the people holding the hardware. The
  bundled libraries keep their own permissive, GPL-compatible licences.
- **Help wanted sections** in `README.md`, `CONTRIBUTING.md` and on the Pages
  site, asking for the two things the project actually needs: board ports, and
  people willing to say what is wrong with the code.
- **Elements, the periodic table (game 31).** Three tabs, and the order is the
  argument: *Explore* first, because a quiz about something you have never seen
  is a test rather than a lesson. Explore draws the real 118-cell wall chart --
  nine rows, including the lanthanide and actinide strips lifted out from under
  periods 6 and 7, coloured by family. Tapping a square selects it; tapping the
  strip above opens a card with the name, the atomic number, what kind of
  element it is, whether it is solid, liquid or gas, and one plain line about
  where the player has already met it: *Helium -- fills balloons and makes them
  float*. From the card, **Quiz me** starts a round about that element.
- **Six question shapes, all derived from the table.** Symbol to name, name to
  symbol, find it on the chart, how many protons, which element does this, and
  solid/liquid/gas. Over 118 elements that is upwards of seven hundred distinct
  questions, and -- the point -- a bank that cannot drift from the data behind
  it, the same reason About derives its game list instead of restating it.
  Wrong answers hold the right one on screen for 1.2s rather than just scoring
  the player. Selection is weighted by `Progress`, so a missed element comes
  back soon and a known one fades out.
- **A Level tab, because auto alone was not enough.** Auto follows measured
  mastery: the famous 26 until 80% of them are known, then the everyday 63,
  then all 118. *Easy / Common / All* pin it instead, persisted per profile, so
  a parent can set an older sibling to the whole table. The level only ever
  narrows the **quiz** -- Explore always shows and opens all 118, with
  out-of-level squares dimmed rather than hidden. A player who wants to go and
  read about Oganesson is doing exactly the thing the screen is for.
- **`tools/gen_elements.py`** generates `src/games/ElementDataTable.cpp`, and
  is where the checking lives: unique chart cells, every element covered once,
  facts inside the 46 characters the card can render, tier lists naming only
  real symbols. A hand-edited 118-row C++ table hides all four until it is on
  the device.
- **An admin profile, guarded by a four-digit PIN.** One profile is the admin
  (`Board::adminProfileIndex()`, with the PIN beside it in NVS). A fresh device
  gets the profile **Admin** and the PIN **0000** created on first boot — there
  is no setup wizard to sit through, and the PIN is changeable afterwards. The
  admin row carries a padlock in the profile picker, so the lock is visible
  before the tap rather than after it.
- **The PIN is asked for on the two routes into the admin profile**: switching
  to it, and opening its Edit menu (which reaches rename and that profile's
  per-player game list). It is asked **every time**, including straight after a
  correct entry — "already admin" says nothing about who is holding the device
  now, which is exactly the case this is for.
- **Per-player game visibility is the admin's to set, and now actually is.**
  The list at *Profiles → Edit → Games* is readable by anyone and changeable
  only by the admin. Previously it enforced nothing: a player opened their own
  row and switched back on every game that had been hidden from them, which
  made the whole per-player feature decorative.
- **Removing a player is admin-only.** It destroys that player's scores and
  mastery data permanently, and any player could previously delete a sibling in
  two taps with no confirmation. Renaming stays open to everyone: it is
  harmless and reversible.
- **Settings is readable by everyone, writable only by the admin.** No PIN to
  open it: there is nothing secret on those pages, and a player who cannot see
  why the screen dims is worse off than one who can read it. Every control
  greys out for a non-admin and, more to the point, is refused.
- **Settings → Admin → Change admin PIN.** The new PIN is entered twice and is
  written only if both entries match. A mistyped PIN stored anyway locks the
  owner out of their own device, and there is no recovery short of a factory
  reset. Settings grew a third tab for it, and its tab strip now divides the
  live width instead of assuming 160px halves.

### Changed

- **The battery icon shows the percentage.** It carries the number as numerals
  inside the shell, the way iOS and Android status bars do, over a two-pixel
  level gauge that keeps the analogue cue the fill used to give. Eleven pixels
  of fill is not a figure anybody can read, and "how long have I got?" is a
  number question. The bolt moved inside the shell while charging, so plugged-in
  and how-full are one glance rather than two. Red at or below 15% now colours
  the digits as well as the shell, and still nothing else colours the shell --
  that signal only works while it is rare.
- **The status rows are laid out from measured widths, not constants.** The
  badge is variable width now (22px at `72`, 36px at `100` on the charger), so
  the top bar and both launcher headers place the clock, sync, Wi-Fi, battery
  and beacon badges right-to-left off `Ui::batteryBadgeWidth()` and the measured
  clock string. The landscape launcher's status hairline moved from `lW-110` to
  `lW-116` to buy the pixels, and `LauncherLayout::profileRect()` gave them up;
  in the widest state that row has about 4px of slack left. The portrait top bar
  is measured now too, which happens to *reduce* an existing title/clock overlap
  at 240px rather than making it worse.

### Notes

- Neither Elements tab commits on a single tap. A chart cell is 16x14 px, well
  under the 30 px touch minimum, so the first tap aims and the second confirms
  -- in the quiz too, where the aimed square is ringed in amber and the strip
  says so. Moving the selection repaints two cells, not 118: a full chart is
  ~20 ms of SPI, which is a whole frame budget for a one-square move.

### Fixed

- **The Wi-Fi icon was drawn as mobile-signal bars.** Four ascending bars is
  the cellular convention, on a device with no cellular radio -- it read as
  data signal rather than Wi-Fi. It is now the usual fan: a dot with three
  arcs radiating from it, still driven by the real RSSI (the dot alone is the
  weakest level, each further arc one step up), still greyed and struck
  through when the radio is down. The arcs are a precomputed table of pixel
  offsets rather than trig in the render path, since the top bar is on every
  screen and `Ui::Renderer` has no arc primitive. `tools/gen_screens.py`
  carries the same table, so all 50 mock-ups with a top bar were regenerated.
- **The battery gauge claimed it could tell whether a pack was fitted. It
  cannot.** Measured on hardware with the `batdiag` wizard, 8s averaged: pack
  plus USB 4.224 V, USB with no pack 4.159 V, pack alone 4.066 V. The no-pack
  case sits *between* the other two, because the TP4054 holds its BAT output at
  float voltage whether or not a cell is attached, so no threshold separates
  them in either direction. `V_NO_BATTERY = 4.35 V` was above anything this
  board produces and never fired: `isBatteryPresent()` was a constant `true`,
  `getPowerSource()`'s no-pack branch was dead, `getBatteryPercent()` could not
  return -1, and the blank-digit rendering in the badge was unreachable.
  `isBatteryPresent()` has been removed rather than left as a function that
  structurally cannot be right; the ceiling is now `V_SENSOR_MAX = 4.50 V` and
  means *the ADC is faulty*, not *no pack*. With no pack fitted the gauge reads
  high, near full -- the README and System Info now say so instead of promising
  a state the hardware cannot reach.
- **A console booted on USB reported "on battery" after 45 seconds.** Three
  charge-inference faults, all proven on hardware and now shared by
  `BoardPower.cpp` and `battery_diag.cpp`: `V_CHARGER_HELD` was 4.24 V, above
  the 4.238 V maximum the board actually produces, so the held-high signal
  never fired; the flat-window fallback described itself as "flat and low" but
  never tested for low, so a full pack sitting at float voltage fell into it;
  and the held-high level was tested before the negative step, so a falling
  cell that was still above the trip could be called charging. The step test
  now runs first, the level is 4.21 V, and the fallback is guarded by
  `chargeSmoothV_ < CHARGE_FULL_V`. Plug/unplug detection was never at fault
  and is unchanged.
- **Every greyed-out Settings control was still live.** Both tabs have drawn
  their controls greyed for a non-admin for some time, but nothing checked who
  was tapping: a player could change the theme, the layout, the brightness, the
  radios and the idle policy, and could trigger a factory reset. Settings now
  refuses the change as well as drawing it grey.
- **The device no longer boots into the admin profile.** First boot used to
  leave admin selected, and the picker's *Done* button goes home with whatever
  profile is already active — so the PIN could be skipped entirely by pressing
  Done. Boot now drops to Guest if it finds admin active.
- **Both PIN pads were drawn off the bottom of the screen.** Rows were
  hard-coded at y=220 and the DEL/OK buttons at y=270 on a 240px-tall panel:
  the bottom row and both actions were outside the display, so there was
  nothing to press and no way to submit a PIN. Both pads are now laid out
  against the live panel size, as a standard 3x4 pad with DEL / 0 / OK on the
  last row.
- **A PIN of `0000` could not be entered.** Digit count was inferred from the
  numeric value, and `0000` is zero — indistinguishable from an empty field. It
  is tracked separately now, and an entry is only judged once it is exactly
  four digits, so a short prefix cannot be tested against the stored PIN.
- **The Settings PIN pad printed the PIN in plain text** in a box above the
  keys, and labelled its keys `0`–`11`. It shows masked dots and the digits
  `0`–`9`.
- **The PIN screen had no way out.** Tapping the admin row left a player stuck
  on it; there is a Back button now.

## 4.2.0 — 2026-08-17

Battery status the user can act on: the console now works out whether it is
charging, and asks to be plugged in before it dies.

Flash 2,325,045 / 3,145,728 (73.9%), RAM 72,020 / 327,680 (22.0%).

### Added

- **Charging is detected, where it used to be reported as unknown.** This board
  brings no charge-status line out to a GPIO, so `ChargingState` had exactly one
  value and the System Info row said "Unknown" forever. It is now inferred from
  the cell voltage on GPIO34, which is the only thing the firmware can see:
  a step between consecutive samples catches the cable going in or out within
  about two seconds, a voltage held above 4.24V is a charger holding it there
  because no resting cell reaches that, and a 45-second trend covers everything
  in between. A window that comes out flat keeps the previous verdict rather
  than flapping — mid-discharge a LiPo plateau spans about 20mV across 40% of
  the capacity, so "no movement" is not evidence of anything. `FULL` is only
  ever reached from `CHARGING`, because a rested full pack and a finished charge
  look identical from one sample.
- **A charge-me warning at 15%.** `Board::isBatteryLow()` and
  `isBatteryCritical()` (15% and 5%) drive a strip across the top of whatever
  screen is open: *Battery low — time to charge*, escalating to *Battery empty —
  plug in the charger*. It shows for six seconds and repeats every two minutes,
  which is often enough to be a warning and rare enough not to become furniture
  a player learns to ignore. Crossing either threshold restarts the cycle, so low
  becoming critical says so at once. Both predicates are false while charging,
  so plugging in clears the warning immediately rather than waiting for the
  percentage to climb back over the line.
- System Info's Power section now reports the charge verdict and a plain-English
  charge level beside the voltage.

### Changed

- **The battery icon says something at a glance.** The lowest colour band began
  at 30%, so it said nothing new at the level the user is actually asked to act
  on; the bands are now red at or below 15%, amber to 40%, green above. At or
  below 15% the *outline* goes red as well as the fill, because a nearly empty
  battery and a nearly full one differ by 11 pixels of fill and that is not
  something anyone reads across a room. The emphasis drops the moment the
  charger is attached — by then the user has done the thing it was asking for.
- The bolt now means "the charger is attached", derived from the charge verdict
  rather than from a voltage above 4.35V — with a pack fitted that threshold was
  never crossed, so the bolt could not appear while charging a real battery. An
  empty bolt alone still means USB with no pack.
- `Ui::drawBatteryBadge()` takes a `Ui::PowerHint` rather than an
  `isExternalPower` bool. `Ui::powerHint(board)` is the single place the drawing
  layer and the HAL enum meet, which keeps `Ui.h` free of the HAL.
- The runtime's notification strip is now `drawHeaderBanner()`, and the battery
  warning outranks a Nearby event on it: one of them is a nicety, the other is
  the reason the console is about to switch off.

## 4.1.0 — 2026-08-15

A major console refresh with a new product name, redesigned launcher icons,
two new games (Dice, Coin Flip), the BLE beacon renamed to **Braino**, and an
opt-in anonymous score exchange with other consoles in the room.

Flash 2,323,937 / 3,145,728 (73.9%), RAM 71,980 / 327,680 (22.0%).

### Changed

- **The console is now Braino!** The product was renamed; it is Braino!
  from this release. The owner did not change: every copyright line still reads
  GoodTime Micro Company, and the trademark notice states that continuity
  directly. The name and both copyright forms now live only in
  `include/AppVersion.h` -- they had been typed out in five places,
  which is the same shape of drift that once left About six games behind.
  The version macro is now `BRAINO_VERSION`.
- **The launcher icons are drawn to a design system now.** What made the old
  set look homemade was not any single icon but that they disagreed: some were
  outlines and some solids, strokes ran from one to three pixels, several sat
  timidly in the middle of a tile while others filled it, and a few spent four
  colours where one would do. Every icon is now a solid light silhouette with
  detail in one near-black and at most one accent hue, filling a 36x36 box, with
  a two-pixel minimum stroke and a single corner radius. Five games are exempt
  from the one-accent rule because colour is their subject.
- **Every launcher icon was reworked.** Three pairs of tiles were effectively
  the same picture -- Fractions and Percent were both a white circle with a
  yellow wedge, Flags and State Flags the same flag in two colours, Tic-Tac-Toe
  and Whack A Mole both a white grid -- and six more drew font 1 text that is a
  smudge at tile size. Icons now have a documented 36x36 budget, since the
  landscape tile is only 46px tall.
- **The beacon now advertises as `Braino-<id>`.** The family id is `Braino` and
  the two-letter manufacturer tag is `BR`; the device id is unchanged — the last
  two bytes of the factory Bluetooth MAC, rendered as four hex digits. The
  manufacturer-data layout version goes to `2`, so a device running the previous
  firmware is ignored rather than mis-decoded.
- The web installer offers only the console firmware. The bring-up and Wi-Fi
  diagnostics are still built by CI and still documented in the README, but they
  are no longer in the browser flasher's picker, where choosing one replaces a
  working console with a serial test.

### Added

- **Dice.** Pick one, two or three dice and throw them; the faces tumble for a
  second before they settle. No score is kept -- a best total here would be
  luck, reachable in a few taps and then frozen at 18 forever, so it would only
  add a dead row to the Scores app.
- **Coin Flip.** Best of one, three or five spins. Each coin squashes edge-on
  and back as it spins, then lands, and a pip row fills in as the round goes on.
  No score, for the same reason as Dice.
- **Nearby — an anonymous score exchange.** A new system app, **off by
  default**, that listens for other Braino devices and shows who is in range,
  which game they have open and their best score for it. When a peer's score
  beats the record on this device, the header says so.

  - Sharing is opt-in twice over: it does nothing unless the BLE beacon is on,
    and then only once *Settings → Nearby* (or the switch on the Nearby screen
    itself) is turned on. Turning the beacon off stands it down.
  - What travels is a game index and a best score, added to the existing
    beacon payload. **No player name, no profile name, no progress, nothing
    profile-scoped.** A peer is four hex digits of its own MAC and nothing
    else, which is the whole design: a leaderboard with no way to find out who
    is on it.
  - The scan is **passive** — it never transmits a scan request, so listening
    adds nothing to what the device puts on air.
  - Peers are decoded with the exact inverse of the function that builds our
    own payload, so there is one description of the wire format rather than a
    transmit copy and a receive copy that can drift.

- **Header notifications.** Nearby events (a console arriving, changing game,
  or beating a record) paint a strip over the header for five seconds and are
  then removed — the screen underneath repaints itself. They are not collected
  into a list, because a notification nobody clears is furniture.

- **`Settings → Device` gains a Nearby switch.** Network moves to a full-width
  row to make space; the switch greys out and says *needs Beacon* while the
  radio is off, rather than flipping and doing nothing.

- The GitHub Pages installer now showcases every generated still for the games,
  launcher, settings, profiles, Wi-Fi/time, scores, About, System Info and the
  screen saver instead of showing only the launcher mock-ups.

### Fixed

- **Every game was drawing from a software PRNG, not the hardware RNG.**
  `AppRuntime::begin()` called `randomSeed(esp_random())`, which reads like an
  improvement and is the opposite on this core: arduino-esp32 defaults
  `random()` to `esp_random()`, and `randomSeed()` switches it to newlib `rand()`
  for the rest of the boot. One good number bought, then 123 draws across 25
  games spent on a once-seeded LCG. The call is gone. Dice and Coin Flip
  additionally draw through `engine/Entropy.h`, straight from `esp_random()`
  with the modulo bias rejected, because for those two the draw is the product.
- **The device could stop waking from a long sleep.** `applyTimeConfig()` handed
  lwIP's SNTP client `ntpServer().c_str()` -- the buffer of a `String` temporary
  destroyed at the end of that statement. `sntp_setservername()` keeps the
  pointer rather than copying the string, so the daemon was left holding freed
  heap and dereferenced it on its own poll cadence. That block survives while
  nothing reuses it, which is why the fault needed hours of idling to appear.
  The name now lives in a `Board` member. The same call was also being re-issued
  every five minutes forever, stopping and restarting the daemon each time for
  no benefit; it is idempotent now.
- The ILI9341 ignores Sleep Out within 120ms of a Sleep In. `displayWake()` now
  waits out the remainder, which a tap arriving just after the saver handed over
  to sleep could otherwise land inside.
- The Wi-Fi tile drew outside its own tile. It painted the bottom halves of two
  full circles out with a rectangle in the tile colour, and the mask was three
  pixels short, so the base of the outer ring survived at `cy + 24` -- past the
  bottom edge of a 46px landscape tile. It is drawn as real arcs now.
- The Coin Flip tile had the same overflow, from its edge-on sliver.
- Several icons set the text datum to `MC_DATUM` and returned without restoring
  it, re-aligning whatever the launcher drew next.
- **Profiles and System Info came back from the screen saver in the wrong
  orientation.** Both opt into `followsLayout`, and both were laid out correctly
  when opened -- but `wakeFromSleep()` and `exitScreenSaver()` tested
  `activeApp_ != nullptr`, which is true for *every* launched app, and forced
  landscape. Boot into Profiles in Vertical layout looked right; idle until the
  saver came on, touch to dismiss, and it came back landscape and stayed there.
  All three call sites now share one `rotationForActiveScreen()`; the rule was
  written out three times and one copy was wrong.
- **The launcher never drew the copyright in Vertical layout.** The landscape
  branch drew it and the portrait branch did not, so owners running the device
  in portrait never saw it on the home screen. It now shares the top row with
  the title, right-aligned, which costs portrait its centred title and makes the
  launcher and Profiles headers agree.
- **Profiles.** "Who is playing?" and the guest hint overlapped each other in
  both orientations, and in portrait the hint ran straight through the first
  profile row. In portrait the copyright line also collided with the title,
  which is too wide at 240px to share that line. "Braino!" is half the width, so
  both orientations went back to sharing one 30px header bar.

### Privacy surfaces updated in the same change

- *System Info → BLE* decodes the two new Nearby fields and reports **Open game** and
  **Best score** as `Broadcast` / `Not Broadcast` from `sharesActivity` — read
  off the same struct the controller was handed, not from UI copy.
- The **About** radio page and the README/installer privacy sections say what
  Nearby adds, and say it only while it is actually on.
- `docs/BLE_BEACON_SPEC.md` records the v2 payload and the anonymity argument.

### Other updates

- The installer page and README now call out the exact E32R28T-1 / ESP32-32E
  Amazon board needed for the ready-made flash image.

## 4.0.0 — 2026-08-15

Browser flashing, screen sleep, GRE Words, Percent Circle, Scores device bests,
app/runtime refactors, storage telemetry, safer profile deletion, and a pass
over touch/redraw bugs found on the physical board.

Flash 2,307,681 / 3,145,728 (73.4%), RAM 68,036 / 327,680 (20.8%).

### Added

- **Device-wide best scores on the Scores screen.** A new **Device** tab shows
  the best score across every player on the device for each game, and who holds
  it. The holder's name appears in gold when it is the current player. Scores
  are computed once at screen entry and cached, so scrolling and paging add no
  NVS reads. Ties go to the lowest profile index.

- **A GitHub Pages site with a browser-based flasher.**
  <https://iamankushpandit.github.io/Gume/> describes the firmware and installs
  it over Web Serial: pick the board and the firmware, plug in the USB cable,
  press the button. No PlatformIO, no toolchain, nothing to download by hand.
  Desktop Chrome, Edge and Opera only -- Firefox and Safari do not implement
  Web Serial, so the page falls back to `esptool` instructions and direct
  `.bin` links.

  The firmware picker offers all three environments: the console itself, the
  bring-up diagnostic for a board that shows nothing, and the isolated Wi-Fi
  radio test. Each one gets its own esp-web-tools manifest.

- **`tools/gen_site.py`.** The page is generated, not written: version from
  `AppVersion.h`, the game list and blurbs from `AppRegistry`, the build
  figures from `README.md`, the board name from `platformio.ini`. Same reason
  About derives its list -- a hand-written copy of the game list has fallen six
  games behind before. `site/index.template.html` holds wording and layout
  only.

- **Percent Circle.** Three modes: read the circle, make the circle, percent of
  a number. Teaches percentages as a portion of a whole, with circle-based
  visualization and adaptive difficulty.

- **GRE Words.** A vocabulary trainer with 250 GRE-level words in two modes:
  **Study** flips a card from the word to its meaning and an example sentence,
  and **Quiz** asks for the right gloss out of four. Both feed the same
  spaced-repetition data (`engine/Progress`), so a missed word comes back soon
  and a known one fades out. The odd screen out in this catalog -- it is aimed
  at whoever is sitting the test, not at the youngest audience.

- **Screen sleep.** The device now blanks the panel when it has been left
  alone, which is what actually conserves the battery: the screen saver was
  keeping the backlight lit indefinitely. **Settings -> Power** carries three
  policies -- saver then sleep, sleep only, or saver only -- with both the idle
  delay and the sleep delay configurable. The main loop drops from 50Hz to 10Hz
  while asleep and any touch wakes it, returning to whatever screen was open.

  This is panel sleep, not `esp_deep_sleep`: the CPU stays up to poll the touch
  controller, because no wake source is wired for a true deep sleep on this
  board.

- **Settings has tabs.** Device and Power. The grid was already seven buttons
  and a slider, with nowhere to put the three idle controls.

- **`.github/workflows/pages.yml`.** Builds `app`, `bringup` and `wifidiag` on
  every push to `main`, generates the site around them, and copies the four
  flash images beside each manifest. It rewrites the machine-local `map-n-flag`
  path in its own working copy, because CI is just another checkout. A final
  step refuses to publish a manifest whose binaries are missing -- that failure
  would otherwise land in a user's browser, halfway through writing their
  board.

- **`check_docs.py` now checks the site.** It fails if a version number is
  typed into the template, if the template loses a placeholder the generator
  fills, or if the page offers a firmware that platformio.ini does not define
  or the workflow does not build.

- **NVS storage telemetry.** System Info now reports NVS entry use, free
  entries and namespace counts, with soft warning/critical thresholds so future
  apps cannot quietly exhaust the shared partition.

- **`CONTRIBUTING.md`.** Contributor workflow is now written down for humans
  and agents: branch/worktree use, board locking, adding games/apps, fixing
  bugs, checks, docs and flashing.

### Changed

- **Trace game completely redesigned.** The old version let a single tap
  anywhere complete an entire stroke; tap a few times and the letter was done,
  with no requirement to follow a path. The new version enforces ordered
  dot-to-dot tracing: strokes must be followed in order from a numbered start
  dot, with each dot claimed only by dragging through them in sequence. Added
  26 lowercase letters (a–z) alongside the existing uppercase and digits,
  with a three-way mode selector (ABC / abc / 123) at the top. Waypoints are
  now calculated at glyph load and displayed as pulsing dots that guide the
  player through the correct path, teaching both letter formation and stroke
  order before a pencil is involved. The final device-tested pass improved
  lowercase `f` and `g`, added Again/Next controls, and moved completion
  feedback out of the drawing field so the player can see the finished
  character.

- **Apps and games now launch through one registry.** Playable games declare
  their id, title, subtitle, blurb, score info, icon, launcher index and
  default visibility in one metadata block, while `AppRegistry` binds that
  metadata to the concrete instance.

- **Rendering now goes through `Ui::Renderer`.** Normal games draw against a
  driver-free RGB565 interface instead of directly taking `TFT_eSPI`, while the
  firmware runtime adapts it back to the panel.

- **`main.cpp`, runtime and `Board` were split by concern.** The app runtime,
  launcher, screen saver/sleep path, HAL access facades, display, touch,
  storage, power, network and feedback implementations now live in smaller
  units.

- **Shape Arith subtraction is clearer.** Subtraction now shows a `left` box and
  a `take away` box, keeps the removed group visible, and asks the player to
  count what remains instead of showing an unused mystery box.

### Fixed

- **Profile deletion now moves persisted data, not only names.** Removing a
  player clears that slot's `pN_` keys, shifts later profile data down with the
  player, clears the old last slot and keeps the active player pointing at the
  same real profile where possible.

- **Percent, Maze, Trace, Shape & Color, Cinnamon and Profiles redraw bugs.**
  Percent clears the previous question before the next round, Maze now redraws
  only moved cells instead of flashing the whole screen, filled stars match
  their outline geometry, Cinnamon shows feedback for the final correct input,
  and the wide Profile picker no longer squeezes the helper text into the
  player rows.


## 3.0.0 — 2026-08-13

BLE beacon with full on-device transparency, a System Info app, an About
app that reports what the radios are actually doing, and a pass over
everything that was making the UI feel slow.

Flash 2,254,141 / 3,145,728 (71.7%), RAM 64,940 / 327,680 (19.8%).

### Added

- **BLE beacon.** An opt-in, non-connectable presence broadcast, off by
  default and switched from *Settings -> Beacon*. It advertises a device name
  (`LearnKey-<id>`) and a manufacturer-data block holding a family tag, a
  layout version and two bytes of the factory Bluetooth MAC. 27 of the 31
  legal payload bytes. Nothing profile-scoped is reachable from the radio path.

  NimBLE rather than the core's Bluedroid stack: advertise-only needs a
  fraction of the host, and flash is the scarce resource here. Host plus
  controller cost ~192 KB.

- **System Info BLE tab.** Shows whether advertising is currently active, the
  advertised name, every decoded field of the manufacturer data, a privacy
  list of what is *not* broadcast, and under *Show advanced* the interval, TX
  power, advertising type, controller address and a hex dump of the exact
  bytes on air.

  Everything on that screen is read back from the same structure the radio was
  configured from -- `BleBeacon::Advertisement`, compiled into a raw buffer and
  handed to the controller verbatim. There is no second, hand-written UI
  description of the payload, so the display and the radio cannot drift apart.
  Contract written down in `docs/BLE_BEACON_SPEC.md`.

- **Beacon badge in the launcher header.** The Bluetooth rune, drawn only
  while the radio is genuinely advertising -- there is no greyed-out variant,
  because "is it transmitting?" should not be a question of shade. Placed
  per layout mode: landscape puts it on the clock's line, positioned off the
  measured width of the clock string, because the badge row there has about
  8px of slack; portrait simply extends the badge row.

- **System Info screen** (five tabs: board, memory, network, BLE, app state)
  with live telemetry, scrolling rows and a scroll bar.

- **About gained a "What the radios do" page**, and every fact on it is read
  from the running system rather than typed in: Wi-Fi status from
  `Board::hasWifiCredentials()` / `isWifiConnected()`, beacon status and the
  advertised name from `BleBeacon::active()` / `configured()`. A privacy
  claim that has drifted from the hardware is worse than none at all, because
  it is believed -- so About now cannot drift. It also points at
  *System Info > BLE* for the exact bytes on air.

  About is also now orientation-aware, as the system-app rule already
  required: it laid out against `SCREEN_WIDTH` and would have overflowed a
  240px portrait screen.

### Performance

The board felt sluggish, and it was not one thing. Each of these looked
harmless at the call site and each was eating most of a 20ms frame.

- **NVS reads in hot paths.** `Preferences` is flash-backed -- every getter is
  a hash lookup, not a variable read. `screenSaverSeconds()` ran once per loop
  iteration, about 50 times a second. Worse, `gameVisible()` ran up to ~180
  times per launcher repaint and each call was two NVS reads plus three
  `String` temporaries, so a single launcher repaint could mean ~360 flash
  lookups and ~550 allocations.

  Theme, layout, brightness, idle timeout and active profile now have
  write-through RAM mirrors, and game visibility is a 32-bit mask loaded once
  per profile. `gameVisible()` went from two NVS reads and three allocations
  to a shift and a mask.

- **A blocking `delay()` reachable from a render path.** Battery sensing slept
  10ms per call and `Ui::drawTopBar()` calls two battery getters, so every top
  bar cost ~20ms of pure `delay()` before anything was drawn. Now one cached
  sample set with a 2s lifetime and no delays at all.

- **Frame pacing was a fixed nap, not a deadline.** The loop ended in an
  unconditional `delay(18)`, so the frame period was work + 18ms and a heavy
  frame was punished twice. It now sleeps only the remainder of a 20ms budget,
  so touch latency tracks how long the work actually took.

- **Content rebuilt every frame.** System Info reassembled every row on every
  frame while scrolling. Scrolling changes an offset, not content; rebuilds
  are now gated behind a stale flag.

### Fixed

- **"Adding a game" became "Adding a game or an app", and grew from five items
  to fourteen.** The old list was five code edits, and everything that has
  since been shipped broken or stale was outside those five: the README game
  table, the screenshot gallery, `docs/screens/`, the changelog. Four games
  reached a release listed in the catalog and named nowhere in the README.

  The list now covers code, docs, screens and verification, states which
  surfaces derive from `GAME_CATALOG` and must *not* be hand-edited, and adds
  the extra obligations for a system app (both orientations; the About radios
  page if it touches a radio). `check_docs.py` enforces the two items a machine
  can see: every catalogued game is named in the README, and every catalogued
  game has a screenshot.

- **Regenerated the README mock-ups, which had drifted badly.**
  `docs/screens/` still held `countries-outline.png` and
  `countries-continent.png` for a game deleted two releases ago; the launcher
  images showed a profile chip that no longer exists, no battery or beacon
  badge, and a Countries tile; and the Settings picture showed a three-row
  grid that had become four rows with a beacon toggle.

  Added screens for the four games that had none -- US States, State Flags,
  State Maps and Trace -- plus System Info's BLE and memory tabs and the About
  radios page. State flags and outlines render from the real `map-n-flag`
  pixel data, so those are the actual pixels the device draws.

  `check_docs.py` now fails if a generated screen is missing, if a PNG has no
  generator entry (i.e. it outlived its screen), if README references an image
  that does not exist, or if a catalogued game has no screenshot at all.

- **Corrected the artwork licensing, which had been wrong since the Countries
  game was removed.** README carried a warning that the country outlines came
  from `djaiss/mapsicon` -- whose terms are *"don't resell them - I forbid
  it!"* -- and told readers that anyone wanting to monetise the project must
  first swap them for Natural Earth. About credited mapsicon too.

  That artwork went with the Countries game. The binary contains no mapsicon
  data and no reference to it: `mnf_map()` is never called, the library ships
  no country-outline arrays, and `nm` on the firmware finds zero matching
  symbols. The US state outlines that replaced them are Natural Earth, public
  domain. **Every asset now compiled in is MIT or public domain.**

  A credit that outlives its asset is not harmless -- this one misrepresented
  what the owner was allowed to do with their own project. `check_docs.py`
  now fails if mapsicon is credited while nothing calls `mnf_map()`.

- **The boot counter was stuck.** `"boots"` was persisted only inside the
  unclean-reset branch, so a cold boot -- which is every power cycle, since
  RTC memory does not survive one -- read back whatever the last crash had
  left and reported the same number forever. The device sat on "boot #4"
  across many power cycles, quietly undermining the crash report it appears
  next to. Now written on every boot.

- **The System Info row list no longer churns the heap.** It held 48 rows of
  two Arduino `String`s each and rebuilt every one on every frame -- roughly
  96 long-lived allocations freed and re-made at frame rate, interleaved with
  every transient `String` the row builders create. On a heap that cannot be
  compacted that is a fragmentation engine: free heap looks healthy right up
  to the allocation that fails.

  Extracted to `src/ui/RowList` with fixed `char` buffers, so it now allocates
  nothing at all, and rebuilds are gated on a stale flag rather than running
  per frame. Costs 864 bytes of static RAM and *saves* 5.5 KB of flash.

- **Heap accounting per screen.** Every transition compares free heap against
  the value captured before that screen's `begin()` and logs
  `[heap] '<screen>' left N bytes short` when a screen does not hand it back.
  Fragmentation is logged past 60% and shown on the System Info memory tab,
  since free heap alone will not reveal it.

- **Battery sensing made ~20-30ms cheaper per frame, and more honest.**
  `getBatteryPercent()` and `getPowerSource()` each ran their own 10-sample
  ADC conversion with a `delay(1)` between samples, and `Ui::drawTopBar()`
  calls both -- so every top bar cost ~20ms of blocking delay and the System
  Info board tab ~30ms per repaint. That is most of a frame, and it is what
  made scrolling that screen feel sluggish. One cached sample set, 2s
  lifetime, no delays, shared by every accessor.

  Three wrong assumptions went with it: the conversion claimed "3.3V reference
  with 11dB attenuation" (mutually exclusive -- at 11dB the ADC is linear only
  to ~2.45V and its reference varies 1000-1200mV per chip, so it now goes
  through `esp_adc_cal` and the eFuse calibration); percentage was linear from
  3.2-4.2V, which reads ~20 points high through a LiPo's flat middle, and is
  now a piecewise curve; and `isBatteryPresent()` returned false whenever the
  device was on external power, which reads as "no battery fitted".

  The 100k/100k divider ratio remains assumed and still wants a meter.

- **System Info no longer smears text into its tab strip while scrolling.**
  Rows entirely outside the content rect were skipped, but the row straddling
  the top edge was still drawn in full. The row loop now clips to a viewport.

### Changed

- **Profiles screen now carries the product mark.** A branded
  header at the top shows the product name and "(C) GoodTime Micro" in the same
  visual language as the launcher and screen saver. The Pick phase geometry is
  recalculated to accommodate the header without collision.

- **Screens now have an `end()` lifecycle hook**, called on every transition
  through a single `leaveActiveGame()` funnel so no path can skip it. Nothing
  in the firmware runs off a task or timer, so no screen keeps consuming
  cycles after you leave it -- the hook is what keeps that true as screens
  grow. System Info uses it to release its row list.

- **The launcher header shows the profile name as plain text, not a button.**
  The framed chip was what overlapped the clock and status badges on a 240px
  portrait header; the name itself was wanted. In landscape it now sits after
  the byline rather than across it. The rect is both where it draws and the
  touch target, so the two cannot drift apart.

- Settings moved to a four-row grid to fit the beacon toggle, with Reset
  spanning both columns.

- `README.md`, `CLAUDE.md`, `AGENTS.md` and the per-directory `CLAUDE.md`
  files brought back in sync: the game count (23 -> 26), the removed Countries
  game, the added US States / State Flags / State Maps / Trace games,
  profiles, the watchdog, and current flash and RAM figures.

## 2.0.1 — 2026-08-11

Display and theming fixes, all reported from the device.

### Added

- **Screen brightness.** The backlight moves from a plain `digitalWrite` to
  LEDC PWM, with the level persisted and a web-style slider in Settings
  (rounded track, filled portion, round handle).

  The floor is **25%, not 0** — deliberately. At very low duty the panel is
  unreadable, and a player who dragged it to the bottom would have no way to
  *see* the control needed to undo it. The slider's full travel maps to
  25–100, so the unusable range cannot be reached at all.

- **Screen flip.** A Settings toggle turns the display 180° for whichever
  layout is active — landscape 1↔3, portrait 0↔2, i.e. base XOR 2. All five
  rotation call sites now go through a single `effectiveRotation()` helper, so
  they cannot drift apart. Rotation and layout are logged at boot *after*
  `goHome()`, which is what actually applies them.

### Fixed

- **Light theme was partly invisible.** The launcher header is
  `Ui::surface()` — near-white on the light theme — but the gear icon defaulted
  to **white**, so it could not be seen at all. Status colours were also
  theme-*independent* brights: pale yellow on white barely registered and the
  green washed out. Each now has a darker light-theme counterpart, badge glyphs
  flip to white over those darker fills, and unlit Wi-Fi bars lighten so they
  still read. The top bar stays dark in both themes, so its gear is explicitly
  white.

- **Wi-Fi badge overlapped the gear** in the wide launcher header by 2px. The
  header is rebuilt as two rows: branding on the left across two lines, the
  status block on the right behind a hairline divider. A font-4 title is about
  190px wide, so it was never going to share one line with a clock, two badges
  and a gear without crowding.

- **Counting overlapped itself.** The font-4 question spans roughly 60–260px
  when centred, while the right-aligned score started around 213px — both drawn
  at the same y. Score and streak now share one small line beneath the question.

### Changed

- **Settings tabs look like tabs.** `Ui::drawTab` draws browser-style tabs: the
  active one is page-coloured with rounded top corners only and breaks the
  baseline beneath itself so it merges into the content area. Inactive tabs sit
  lower and darker. They previously rendered as ordinary buttons.

- Settings rows tightened from 40px to 36 to make room for the slider; verified
  clear down to the slider ending at y=232 of 240.

- README now pictures **every one of the 23 games** — 33 generated screens in
  total. `tools/gen_screens.py` takes each game's geometry from its own `Rect`
  helpers in `src/games/`.

## 2.0.0 — 2026-08-11

The geography release. Three new games, real country artwork, spaced
repetition, and a working clock.

Flash 2,302,437 / 3,145,728 bytes (73.2%) · RAM 50,312 / 327,680 (15.4%)

### New games

- **Flags** — a real flag, name the country; correct answers unlock a
  **capital-city bonus** round. 195 flags.
- **Countries** — a real country outline, alternating *"which country?"* and
  *"which continent is it in?"*. 191 outlines.
- **Number Line** — a marker hops along a number line to reach the answer.

All three existed as source files but were **never registered** in `main.cpp` —
no include, no enum entry, no member — so they were unreachable. The launcher
went from 20 to 23 games.

Artwork comes from a new companion library,
[**map-n-flag**](https://github.com/iamankushpandit/map-n-flag): 4-bit indexed
images totalling 1.11 MiB, costing **zero RAM** because they stream from flash.

### Learning behaviour

- **Spaced repetition.** Questions were drawn uniformly at random, so a player
  saw Brazil as often as Bhutan and got no extra practice on misses. Flags and
  Countries now keep a mastery score per country; a miss costs **twice** what a
  correct answer earns, and selection weights a recently-missed country **8×**
  against **1×** for a mastered one. The two games track separately.
- **Adaptive difficulty.** Easy (30 countries) / Medium (62) / Hard (195), with
  six correct in a row promoting a tier automatically.
- **Finger Counting rebuilt.** It previously showed "3 + 4 = ?" and expected the
  player to tap 7 fingers — which requires already knowing the answer, so it
  tested arithmetic rather than teaching counting. It now alternates *"How many
  fingers?"* and *"Show me 7 fingers"*, drawn as real hands.
- **Subtraction animation loops** in Shape Arith, so a player who looks away can
  re-watch it.

### Accessibility

- **Cinnamon no longer flashes the screen.** It repainted the entire display on
  every step, producing a full-screen flash about once a second —
  uncomfortable generally and a genuine risk for photosensitive players. It now
  repaints only the pads that changed, so there is **no full-area luminance
  change at all**, and mirrors each colour on the case LED.

### Wi-Fi and clock

Every one of these was found by instrumenting the device over serial.

- **Scanning worked, then silently returned nothing.** The async
  `scanNetworks()` / `scanComplete()` pair was failing on this board. An
  isolated radio test (`pio run -e wifidiag`) found **58 access points** with a
  blocking scan, proving the hardware was fine. The app now uses the blocking
  form, dedupes by SSID keeping the strongest signal, and sorts strongest first.
- **Credentials were never saved.** The SSID was re-derived from
  `WiFi.SSID(index)` at JOIN time; once the driver's scan table was freed that
  returned an empty string, so an empty SSID was stored while the connection
  still succeeded from the ESP32's own copy. The name is now captured when the
  row is tapped.
- **NTP never answered.** lwIP's SNTP stays silent on some networks, so the
  clock is now set by a direct UDP query, with SNTP kept configured across three
  servers as a backup.
- **The clock was pinned to UTC.** `configTime(0, 0, ...)` hardcoded a zero
  offset. A single `applyTimeConfig()` now programs it, using **POSIX TZ rules**
  (`CST6CDT,M3.2.0,M11.1.0`) so daylight saving is handled automatically.
- **"Sync now" was blocked by the Auto-time switch** — an explicit request now
  ignores it.
- Time zone is auto-detected from the public IP, overridable from a paged
  picker of named zones.

### Interface

- **Wi-Fi and NTP consolidated** into one **Network & Time** screen.
- **Clock-sync and Wi-Fi badges** in the top bar and both launcher headers; the
  Wi-Fi one shows real signal strength (4/3/2/1 bars from RSSI).
- **Date shown** alongside the time.
- **Portrait launcher**: 2×2 tiles, four per page, USB edge at the bottom.
  Landscape flipped to match.
- **3D bevel** added centrally in `Ui::drawButton`, so every button in every
  game gained it from one change.
- **Screen saver** returns to whatever you were doing rather than the home
  screen, and swallows the wake-up touch — which previously landed as a phantom
  press and launched a random game. Paddles sweep opposite ways, and each rally
  speeds the ball up and changes colour, mirrored on the case LED.
- **RGB LED** driven by PWM and hooked into `beepOk`/`beepError`, so all 23
  games signal right and wrong without any per-game change.
- **About** is generated from the game catalogue; it had fallen six games behind.

### Fixes

- **The build was broken.** `ObjectAddGame.cpp` referenced a `Phase` enumerator
  that did not exist in its header.
- **Finger Counting could ask for 11 fingers** — `1 + random(6)` allowed totals
  above ten.
- **Blank launcher.** Switching Wide → Tall shrinks the page size, which could
  leave the page index past the end.
- Overlapping rectangles in Settings, the Wi-Fi list and Finger Counting.
- Duplicate answer options were possible in Flags and Countries.
- Continent names truncated to "North Americ." in the answer buttons.

### Internal

- **`engine/GameCatalog`** is the single source of truth for the game list. Ids,
  titles and labels previously lived in **two arrays coupled by index**, with
  nothing enforcing agreement.
- **`engine/Progress`** — reusable per-item mastery tracking.
- **`Game::markFullDirty()` / `needsFullRender()`** — the groundwork for partial
  redraw. Cinnamon is converted; the other games still clear the whole screen.
- **`pio run -e wifidiag`** — an isolated radio test that builds with no
  display, touch or game code.

### Known limitations

- 22 of 23 games still repaint the whole screen on every change, which is
  visible as flicker. Only Cinnamon has been converted.
- The country outlines (mapsicon) are **not licensed for resale**. Anything
  commercial needs them swapped for Natural Earth first.
- Tall layout applies to the launcher only; every game is authored against the
  fixed 320×240 landscape canvas.

---

## 1.0.1

Launcher company line layout fix.

## 1.0.0

Initial firmware: 20 games, theme and layout settings, touch calibration,
optional SD-card content, Pong screen saver.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
