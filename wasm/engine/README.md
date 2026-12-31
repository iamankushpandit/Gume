# The game maker's engine

A game somebody makes by talking is a description, not a program. This folder
is the program that plays any of them: C for a card game's API
([`../braino.h`](../braino.h)), linked in CI into one `.wasm` for every set of
one to three of its eight parts. The maker puts a game into one of those images
as a single stretch of data, the *pack*, and that is the card game. Nobody who
makes a game needs a compiler.

| File | What it is |
|---|---|
| `pack.h` | the one definition of the pack's bytes |
| `engine.h` | what a part and the core are to each other |
| `core.c` | the pages, the buttons, points, hearts, clock and stages; what is drawn again after a wake |
| `text.c` | words in lines, live numbers in them, letters with accents |
| `pic.c` | the sixteen colours, pictures of 16 by 16 |
| `deck.c` | things asked one after another, a missed one again later |
| `m_<part>.c` | choose, trace, move, board, cards, story, beat, sort |

## Rules

- **What can be pressed is drawn with `braino_button()`**, so that a d-pad, a
  remote and a phone find it as a finger does. Tracing and following a finger
  are for a finger.
- **Everything is laid out from the size of the area**, lying or upright, 320
  wide or a television. (A console gives a game from a card a lying area only,
  so upright is tried in `test_engine.py` and nowhere else.) Nothing is drawn over the top or the foot of it.
- **The accent is for what is pressed.** A wall is bricks, whatever the game's
  colours, so that it is not taken for a square to go to.
- **A game on the ground is fair by how it is measured** (`m_move.c`). How far
  and how high a jump goes follows the widest and the tallest thing in the game,
  and it is counted along the ground, so a jump clears every one of them at
  every speed. Two things never come closer than a jump and time to land. A
  picture no higher than half its square (a puddle, a hole) lies in the ground;
  any other stands on it. `test_engine.py` tries every size and speed.
- **A long function costs a small board its stack.** An instruction keeps its
  place there until its function returns, so depth is the length of the
  functions one inside the other. `build.py` refuses an image deeper than every
  console allows, and `--functions` says which way through it is the longest.
  What a part cannot draw from where it is, it leaves for later with
  `bge_next()`.
- **A round's numbers are 32-bit**: a load of a smaller one is longer code.
- **A game may be made with an engine of another day.** A change that an older
  pack would be read wrongly by raises `BGE_FORMAT`.

## What it weighs

`build.py --sizes` prints it. A small board keeps code three times over once it
is ready to run, 88 bytes more for each function, and the pack as it is; the
sum is `tools/wasm_budget.py`'s. The images with one part hold about 41 to 74 KB
before there is a game in them, and one with three parts some 94 KB. The smallest
boards have 19 KB for a game once their Wi-Fi is set up, so no made game runs
there; the console says that it is too big. This has been worked out, and not
measured on a board.

## Trying it

```
python3 tools/game_maker/engine/build.py --out <folder>
python3 tools/game_maker/engine/test_engine.py
python3 tools/game_maker/engine/play.py <braino> <folder> <pictures>
```

`test_engine.py` compiles the engine for the computer it runs on and plays the
games in `tools/game_maker/engine/fixtures/` to their won and their lost page.
`play.py` puts them on a card and plays them in Braino's PC build.
`test/host/engine_play_test.cpp` plays a pack written by hand.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
