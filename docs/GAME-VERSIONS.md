# Each game's own version

Every built-in game has a version of its own, a whole number from 1, in its
listing (`AppMetadata::version`, `src/catalog/GameListings.cpp`). The game's
opening card shows it beside "Tap to start", and About's list of games after
the game's name. It is not the product's version, and nothing sends it: not
the update check, the beacon or a game across consoles.

It goes up when the way a game is played or looks changes so that a player
notices -- a new way to play it, a board or a screen a player would call
another game. A mended fault, a translation, the remote's keys, colours, more
questions or levels, and changes every game had at once (the opening card,
Carry on?, the courses of 5.14.0) do not change it. A game as it first came is
1.

This table has one row for each version of each game, saying what it
changed in the CHANGELOG's words, and `tools/check_catalog.py` fails when it
and the listings disagree. A game from a card may state its version in its
`game.txt` (`version = 2`); with none, none is shown.

| Id | Game | Version | Release | What changed |
|---|---|---|---|---|
| `animals` | Animals | 1 | | The game as it first came. |
| `backgammon` | Backgammon | 1 | | The game as it first came. |
| `bodysystems` | Body Systems | 1 | 5.17.0 | The game as it first came. |
| `botany` | Botany | 1 | | The game as it first came. |
| `calendar` | Calendar | 1 | | The game as it first came. |
| `chess` | Chess | 1 | | The game as it first came. |
| `chess` | Chess | 2 | 5.9.0 | Two consoles can play the same game: the first screen asks how, pass the device or play someone in the room. The game is remembered and has End game. |
| `chess` | Chess | 3 | 5.11.0 | A computer opponent, at two levels, Easy or Medium, and White, Black or Random to choose. |
| `cinnamon` | Cinnamon | 1 | | The game as it first came. |
| `circuits` | Circuits | 1 | | The game as it first came. |
| `coinflip` | Coin Flip | 1 | | The game as it first came. |
| `colormix` | Color Mix | 1 | | The game as it first came. |
| `counting` | Counting | 1 | | The game as it first came. |
| `crossword` | Crossword | 1 | | The game as it first came. |
| `cursive` | Cursive | 1 | | The game as it first came. |
| `dice` | Dice | 1 | | The game as it first came. |
| `elements` | Elements | 1 | | The game as it first came. |
| `fingers` | Fingers | 1 | | The game as it first came. |
| `fingers` | Fingers | 2 | 2.0.0 | Rebuilt: it asks *How many fingers?* and *Show me 7 fingers*, drawn as real hands, where it showed "3 + 4 = ?" and wanted 7 fingers tapped. |
| `flags` | Flags | 1 | | The game as it first came. |
| `fractions` | Fractions | 1 | | The game as it first came. |
| `go` | Go | 1 | | The game as it first came. |
| `grewords` | GRE Words | 1 | | The game as it first came. |
| `humanbody` | Human Body | 1 | | The game as it first came. |
| `likho` | Likho | 1 | | The game as it first came: the letters, the matras, the barakhadi and thirty-two words, to trace. |
| `ludo` | Ludo | 1 | | The game as it first came. |
| `mancala` | Mancala | 1 | | The game as it first came. |
| `math` | Math | 1 | | The game as it first came. |
| `maze` | Maze | 1 | | The game as it first came. |
| `memory` | Memory | 1 | | The game as it first came. |
| `microku` | Microku | 1 | | The game as it first came. |
| `mirabble` | Mirabble | 1 | | The game as it first came. |
| `mixbag` | Mix Bag | 1 | | The game as it first came. |
| `money` | Money | 1 | | The game as it first came. |
| `mosaic` | Mosaic | 1 | | The game as it first came. |
| `multiply` | Multiply | 1 | | The game as it first came. |
| `numberline` | Number Line | 1 | | The game as it first came. |
| `oddone` | Odd One | 1 | | The game as it first came. |
| `oddone` | Odd One | 2 | 5.16.0 | Two modes, Timed and Practice: Timed is the game as it was, with this answer's time against the player's fastest; Practice is the same grids with no clock and a Next button. |
| `pencilmath` | Pencil Math | 1 | | The game as it first came. |
| `percent` | Percent | 1 | | The game as it first came. |
| `piano` | Piano | 1 | | The game as it first came. |
| `roman` | Roman | 1 | | The game as it first came. |
| `seabattle` | Sea Battle | 1 | | The game as it first came. |
| `shapearith` | Shape Arith | 1 | | The game as it first came. |
| `shapecolor` | Shapes | 1 | | The game as it first came. |
| `signs` | Sign ABC | 1 | | The game as it first came. |
| `slide` | Slide | 1 | | The game as it first came. |
| `sort` | Sorting | 1 | | The game as it first came. |
| `space` | Space | 1 | | The game as it first came. |
| `spanish` | Spanish | 1 | | The game as it first came. |
| `stateflags` | State Flags | 1 | | The game as it first came. |
| `statemaps` | State Maps | 1 | | The game as it first came. |
| `tictactoe` | Tic-Tac-Toe | 1 | | The game as it first came. |
| `time` | Time | 1 | | The game as it first came. |
| `trace` | Trace | 1 | | The game as it first came. |
| `trace` | Trace | 2 | 4.0.0 | Redesigned: strokes are traced dot to dot, in order, from a numbered start dot, where one tap finished a stroke; small letters a-z beside the capitals and digits, with ABC / abc / 123 to choose. |
| `states` | US States | 1 | | The game as it first came. |
| `micropoly` | Vepoly | 1 | | The game as it first came. |
| `whack` | Whack | 1 | | The game as it first came. |
| `wordsearch` | Word Search | 1 | | The game as it first came. |
| `wordsearch` | Word Search | 2 | 5.16.0 | Played with a list, with no list and for two; a found word's boxes are scratched free, a picture to a box. |

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
