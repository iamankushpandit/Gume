# How Braino works inside

Braino is one C++17 program that takes over a whole device. The same source
runs on an ESP32 with 320 KB of RAM and no PSRAM, on a handheld and a
Raspberry Pi with a small Linux under it, and on Android. This page is its
system design from the top down, and then the low-level parts that made it
fit. The rules a change has to keep are in [CLAUDE.md](../CLAUDE.md).

## The whole system

![The layers: games, AppContext, engine, interfaces, platforms](design/layers.svg)
*Figure 1. The layers. A game sees only AppContext; each layer below knows only the one beneath it, and only the last row differs from device to device.*

Write a game once and it runs on everything, because a game never touches a
device. It draws on a 320x240 canvas and is told where it was pressed. All the
rest is somebody else's job.

![One source, three tool chains, five kinds of image](design/write-once.svg)
*Figure 2. One source goes through three tool chains and comes out as an image for every device. A new game is in all of them at once.*

Three ideas hold it together:

- **A game sees very little.** It gets an `AppContext`: a renderer, scoped
  storage, sounds, its level and a few calls to play another console. It
  cannot reach the network, the pins or another game's data.
- **Whatever differs between devices is an interface** with one
  implementation per platform. There is no platform `#ifdef` in the games or
  the engine, and a check in CI refuses one.
- **Facts are read, never repeated.** A board is one header and one section of
  `platformio.ini`. A game's title, icon and score live in one listing, and the
  launcher, the splash, search, Scores and About are all made from it.

### An interface, and an answer per platform

When devices differ, the engine asks a question and each platform has one file
with its answer. A new kind of device is a new set of answers.

![Six questions the engine asks, and the answers of ESP32, Linux and Android](design/interfaces.svg)
*Figure 3. Six of the questions the engine asks, and what each platform answers. A new kind of device is a new column.*

## One loop, twenty milliseconds

The runtime polls touch, updates one screen, draws what changed and sleeps
for the rest of a 20 ms frame. Anything whose deadline is not the frame's
runs on a task of its own and only leaves a result for the loop to read:

| Task | What it does | Why not in the loop |
|---|---|---|
| Sound | makes the samples and feeds the DMA | a full repaint takes longer than the buffer lasts |
| Battery | samples the gauge every two seconds | one reading costs 10 ms, half a frame |
| Watchdog | reboots a hung loop, logs slow frames | it has to run when the loop does not |
| Card watcher | looks at the SD card every ten seconds, on the home screen | mounting a card blocks |

## Drawing without a framebuffer

A 320x240 picture in 16-bit colour is 150 KB. The ESP32 has no room for one,
so everything is drawn straight to the panel, and a full repaint is about
30 ms of visible flicker. So a screen knows two kinds of change: *something
moved*, which repaints that box, and *the scene is new*, which repaints all of
it. A new clock minute redraws only the digits.

Games are written for a 320x240 canvas. `ScaledRenderer` fits it to the panel.
Linux and Android then draw the text from a real typeface and the shapes at
the screen's full resolution.

### The same picture, small and sharp

A board has 4 MB for everything, a Raspberry Pi has a whole card. So a picture
is offered to the platform before the small one is drawn. The boards say no and
stream their mask from flash. Linux and Android say yes and fill the original
outline at the screen's own resolution: the logo, the chess pieces, the clock,
the body and its organs. The game is the same line of code.

![One picture drawn from a small mask on a board and from its outline on Linux](design/pictures.svg)
*Figure 4. The same picture on two kinds of device: a small mask streamed from flash on a board, and the original outline filled at full resolution where there is room.*

### Every press is one touch

**A d-pad on screens made for a finger.** No game knows that keys exist. The
renderer watches what is drawn: a filled box with an outline of the same size
is a control. The selector moves between those boxes, and pressing one is an
ordinary touch in its middle.

![Finger, d-pad, TV remote and phone all become one touch](design/one-press.svg)
*Figure 5. A finger, a d-pad, a TV remote and a phone all reach a game as one touch, so no game knows which it was.*

## Memory

There is no garbage collector, and a heap that is cut into small pieces can
never be put together again. So the screens and games allocate nothing:

- **Two arenas.** Only one system screen and one game are ever open, so each
  group shares one block of static memory, as big as its largest member. A
  screen is built in it with placement new and destroyed when it closes. That
  gave back about 28 KB.
- **Fixed buffers** in place of growing strings, in everything that runs each
  frame.
- **The heap is compared** before and after every screen, and a screen that
  does not give back what it took is named in the log.

![Every screen in memory before, and two arenas now](design/memory.svg)
*Figure 6. Left, the simple way, which Braino used to do: every screen and game has memory of its own, used or not. Right, how Braino does it: two shared places, and only what is open is in them.*

A game that was left stays in its arena until another one is opened. That is
why coming back to it can ask *Carry on?*

## Flash

```
  4 MB
  +-----------+----------------------------------+------------------+
  | NVS 20 KB | the program, 3,584 KB            | data, 448 KB     |
  | settings  | code, pictures, five languages   | practice history |
  | players   |                                  |                  |
  +-----------+----------------------------------+------------------+
```

- **Pictures** are tables in flash with small palettes, drawn row by row.
- **There is not one sound file.** Every sound is worked out while it plays,
  from a short script of notes, noise and voice-like tones. The spoken
  "Let's play Braino!" is a table of phonemes.
- **Translations** use one byte for a language's most common letters, and are
  looked up by a hash of the English.
- **Levels, scores and choices** are small records per player. A setting that
  is read often has a copy in RAM, because reading flash costs too much inside
  a frame.

### Sound without sound files

![A cue, its script, the synthesiser, the loudspeaker](design/sound.svg)
*Figure 7. A sound on its way out. A cue names a short script, and the samples are worked out while they play, so there is no sound file to store.*

## Games from a card

A folder on a microSD card holds a listing, a WebAssembly program and its
saves. The console runs it in [wasm3](https://github.com/wasm3/wasm3):

- **It can call only what the console offers**: draw, read the controls, play
  a sound, save in its own folder, play another console. There is no call that
  reaches the network, a player's name or a setting.
- **It draws only in its own area**, and every number it passes is checked
  before it is used.
- **One call may take three seconds.** Then the game is ended and the console
  goes home, whatever the game was doing. A game about to run out of the
  stack it runs on ends the same way, before it can harm the console.
- **The administrator approves a file, not a name.** The SHA-256 of the
  approved program is kept, so another file under the same name is not run.
- **Nothing of it stays behind** when the card is taken out.

![From the card to the screen: look, read, check, show, run, end](design/card-game.svg)
*Figure 8. A game from a card, from the first look to the last: checked before its tile appears, shut in while it runs, and gone when the card is taken out.*

The same compiled game runs on every console that takes cards.

## The devices of a room, together

![Consoles over Bluetooth, phones over Wi-Fi, one card for all](design/together.svg)
*Figure 9. The devices of one room. Consoles play each other over Bluetooth, phones join a television over Wi-Fi, and one card fits every console that takes cards.*

## Two consoles, no connection

Consoles in one room play each other over Bluetooth Low Energy without ever
connecting. Each one repeats an advertisement of at most 31 bytes, off until
the administrator switches it on.

```
  console A                                  console B
  "ply 7: 12 -> 28, I have seen your 6"  ->  legal on my board? play it
  legal on my board? play it             <-  "ply 8: 52 -> 36, I have seen your 7"
```

- **A turn is 32 bits:** the game's number, the turn's number, two squares and
  what was last heard. It is repeated until the other side has seen it, so a
  lost packet costs a moment and not the game.
- **Every move is checked** on the receiver's own board. A wrong one is not
  played.
- **Dice and tiles are never sent.** Both consoles work out the same rolls
  from the same seed, so nobody can claim a better one.
- **No name, score or level** travels with a move.

## Phones as controllers

A console with a television shows a code. A phone that scans it opens a page
the console itself serves, in the room's own network. The page asks nothing of
the internet. A phone is a buzzer at once; to press things on the console it
has to type the four digits the television shows. Three wrong tries start a
wait that no phone gets round.

## Privacy, as part of the design

Four things ever leave a console: a question for the time, one for the time
zone until a zone is chosen, a daily look for a newer version, and the
Bluetooth beacon if it is switched on. The list is closed. A check in CI reads
the source for anything that would add a fifth, and the console keeps a log of
its own requests that its owner can read. The details, with file and line, are
in [DATA-FLOWS.md](DATA-FLOWS.md).

![What stays on the console, and the four things that leave it](design/privacy.svg)
*Figure 10. What stays on the console, and the only four things that ever leave it.*

## Levels that follow the player

Most quizzes are courses. A right answer moves a meter up by one, a wrong one
down by two, and at six either way the level changes. So a player who gets two
in three right stays where they are. The questions of a level come like cards
from a shuffled deck: each once before any returns, and a missed one again
after three others. The reasons are in [the learning design](RESEARCH.md).

![A meter from minus six to plus six moves the level](design/level.svg)
*Figure 11. How a level moves. A right answer is one step to the right, a wrong one two to the left; either end changes the level.*

## One source, five kinds of image

| Device | Under Braino | How it is built |
|---|---|---|
| ESP32 boards, Attaky deck | Arduino and FreeRTOS | PlatformIO |
| Anbernic RG40XX V | a mainline Linux with nothing else on it | Buildroot, 64-bit |
| Raspberry Pi Zero W, WH | the same idea, on a read-only system | Buildroot, 32-bit |
| Raspberry Pi Zero 2 W | the same | Buildroot, 64-bit |
| Android (experimental) | the tablet's own system | CMake and the NDK |

On Linux and Android a thin layer answers the calls the firmware makes to the
Arduino core. It adapts to the firmware, never the other way round.

## Where you can change things

| You want | You change | Everything else stays |
|---|---|---|
| A new game | one class in `src/games/`, one listing with its title, icon and blurb | launcher, splash, search, Scores and About find it by themselves |
| A game with no flashing at all | one C file against `wasm/braino.h`, on a card | the console |
| A new ESP32 board | one header in `include/boards/`, one section in `platformio.ini` | no line under `src/` names a pin |
| A new kind of device | one file per interface: screen, power, art, keys, storage | the games and the engine |
| Sharper pictures where there is room | the platform's `PanelArt` answer, and the outline its generator writes | the boards keep their small ones |
| Fewer games where there is none | `custom_games_out` for that image | the game is still listed, and says where it can be played |
| A new language | one `.po` file | the tables are generated, and a check measures that every word fits |
| A new theme | one row of colours | a check measures the contrast on every ground |
| A new sound | a few lines of script | under 1 KB for a whole set |

## How a change is tested

- **Rules as programs.** 25 checkers read the source: memory, privacy, colours
  that can be read, words in five languages that fit.
- **138 small test programs** run the pure parts on a computer: chess, courses,
  layouts, the radio's bytes.
- **A walk through every screen**, by keys and by touch, in the PC build.
- **Emulators.** Every ESP32 image is started in Espressif's QEMU, and one
  build has every screen opened there. The Raspberry Pi images are started in
  QEMU until Braino answers.

Nothing is published until all of it has passed.

## Read on

- [The code](https://github.com/iamankushpandit/Gume), GPL-3.0-or-later
- [Adding a board](PORTING.md)
- [Writing a game for a card](WASM_SPIKE.md)
- [What the beacon sends, byte by byte](BLE_BEACON_SPEC.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
