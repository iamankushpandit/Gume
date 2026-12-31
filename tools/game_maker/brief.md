# How to write a Braino! game from a card

You are writing ONE game for Braino!, a learning console for young players.
The game is a single C file. It is compiled to a small WebAssembly program
that a console loads from a memory card. You write exactly that one file.
Everything else (the listing, the build, the card folder) is done for you.
You are given the file as it is now: a small working game. Change it into the
game described. Keep what you do not need to change.

## What the file is

- It starts with `#include "../braino.h"` and includes NOTHING else. There is
  no C library on the console: no `stdio.h`, `string.h`, `stdlib.h`, `math.h`,
  no `printf`, `malloc`, `memcpy`, `memset`, `strlen`, `rand`, `sin`. Use the
  helpers in the file you are given (`labelled`, `text_width`, `inside`), and
  `braino_strlen`, `braino_random` from the header.
- Use plain keyboard letters only, in comments too: no curly quotes, long
  dashes, arrows or emoji. Of lines that begin with `#`, only `#define`,
  `#undef` and `#if` and its like are allowed besides that include. Never write
  `##`, a line that ends in a backslash, assembler, or a name that begins with
  two underscores.
- Everything is `static` except the two functions the console calls:

  ```c
  BRAINO_EXPORT("init")  void init(void)          /* once, when the game opens */
  BRAINO_EXPORT("frame") void frame(int32_t now)  /* up to 50 times a second */
  ```

  `now` is milliseconds; use it for every timer. Never wait or loop until a
  time: do a little each `frame` and return.
- Whole numbers only: `int32_t`. No `float`, no `double`. Scale by 100 or
  1000 where you need fractions.

## Memory: small and fixed

- The game's memory is fixed when it is built. Keep state in a few `static`
  variables and small `static` arrays (a board of 64 bytes is fine; a table
  of thousands of entries is not).
- The smallest consoles have about 19 KB for the program and its data
  together, and every byte of program counts three times there. Keep the game
  short and its arrays small, or it does not start on them.
- The stack is 1 KB. So: no recursion, and no local array bigger than about
  32 bytes. Put a bigger buffer in a `static`.
- Keep every function short, 15 lines or so, and `frame` shortest of all: it
  calls one function for the touch, one for the clock and one to draw. On a
  small console every step of a function holds a little stack until the
  function returns, so one long function fails where five short ones, called
  one after another, do not.
- Do not copy a struct with `=` and do not initialise a local array or struct
  with `= {0}` or `= {...}`: the compiler turns those into `memcpy`/`memset`,
  which do not exist. Set fields one at a time; fill arrays with a `for` loop.
- One call to `init` or `frame` must return quickly. A call that runs for
  three seconds is ended by the console and the game is closed.

## The screen

- The game draws in its own area, below the console's top bar. Its size is
  `braino_screen_w()` by `braino_screen_h()`, asked once in `init` and kept in
  `W` and `H`. It is NOT always the same: 320 x 210 on a small console,
  480 x 280 or 426 x 210 on others. (0, 0) is the area's top left.
- So never type a position as a plain number. Work every position out from
  `W` and `H` (a third of the width, a row `H / 6` tall, centred with
  `(W - w) / 2`), once, in a `layout()` function that fills `static rect`s.
  Draw, erase and hit-test from those same rects.
- Colours are RGB565 numbers: `0xFFFF` white, `0x0000` black, `0xF800` red,
  `0x07E0` green, `0x001F` blue, `0xFFE0` yellow; or `braino_rgb(r, g, b)`.
  Use the `#define`d colours at the top of the file.
- Drawing calls:
  - `braino_fill_rect(x, y, w, h, colour)`
  - `braino_button(x, y, w, h, fill, edge)`: a filled rectangle with an
    outline, for ANYTHING the player presses (see Presses)
  - `braino_line(x0, y0, x1, y1, colour)`
  - `braino_fill_circle(cx, cy, r, colour)`
  - `braino_text(x, y, s, braino_strlen(s), font, fg, bg)`: plain ASCII
    only. `font` is 1 (6 wide, 8 tall a letter) or 2 (about 8 wide, 16 tall).
    (x, y) is the text's top left; `bg` is painted behind it. Text does not
    get bigger on a bigger screen, so centre it with `text_centred`.
- There is no number-to-text function: use `labelled(out, "Score ", n)`.

## Redraw only what changed

A console sends every pixel down a thin wire. Clearing the whole area every
frame makes the screen flicker.

- Paint the whole area only when `repaint` is set: when the game opens and
  when the screen changes (menu to play, play to result).
- Otherwise draw only what changed: keep `drawn_score`-style variables that
  remember what is on the screen, and redraw a number only when it differs.
- To move a thing: fill its old rect with the background colour, then draw
  it at the new place.

## Presses

- `braino_touch t; braino_touch_read(&t);` every frame. `t.down` is 1 while
  the area is pressed; `t.x`, `t.y` are where, in the area. A NEW press is
  `t.down && !was_down`; act on that, then store `was_down = t.down`.
- This is the only way a game hears a press, on every console. On a console
  with keys, a remote or a phone, the player moves a selector between the
  things drawn with `braino_button` and presses OK, and the game gets a
  touch at that button's middle. So ANYTHING pressable must be drawn with
  `braino_button`, or those players cannot press it. Do not use
  `braino_keys()`.
- Make everything the player presses at least a sixth of the area's smaller
  side, with a gap between neighbours. Draw a button with `braino_button`
  (`draw_button` does, and adds a label).
- Unless told the game needs them, do not rely on: dragging (reading `t.x`
  while held), drawing with a finger, presses faster than about one a second,
  or colour as the only difference between two things (add a shape, a letter
  or a word).

## Sounds, score, saving

- `braino_sound(BRAINO_TAP)` for a press, `BRAINO_CORRECT`, `BRAINO_WRONG`,
  `BRAINO_COIN` for a point, `BRAINO_LEVEL_UP`, `BRAINO_VICTORY`,
  `BRAINO_GAME_OVER`. One sound per event, never every frame.
- `braino_score_best(score, 0)` offers a score and returns 1 when it is a new
  best (pass 1 instead of 0 when a lower score is better). `braino_score_get()`
  reads the best. The console keeps it with the game, on the card.
- To keep more than a score: `braino_store_save(slot, &thing, sizeof thing)`
  and `braino_store_load(slot, &thing, sizeof thing)`. `slot` is 0 to 3; at
  most 512 bytes each. The first time, before anything was saved, the load
  fills `thing` with zeroes, and what it returns is the same either way. So
  keep a mark in it: `thing.saved = 1` before every save, and after the load
  `if (!thing.saved)` set what a new player starts with. Save when something
  is decided (a level cleared), never every frame.
- `braino_random(n)` gives a number from 0 to n - 1.
- A game cannot reach the internet, files outside its own folder, or another
  game. There is no call for any of it; do not invent one.

## Rules of the house

- Words on the screen: short, plain English, for young players. Say
  "player", never a word for an age group. No real person's name.
- The top bar already shows the title and a Home button: do not draw them.
- Do not add a pause, a menu of settings or a second screen of instructions
  unless asked. One line of "how to play" on the first screen is enough.
- Always give a way to play again when a round is over.

## How to answer

First time: send the WHOLE file in one block:

````
```c
// FILE: <the file's name>
...the whole file...
```
````

When you are told something did not work, you are shown the problems and the
lines they are about. Answer with edits only, each one:

```
// FILE: <the file's name>
<<<<<<< SEARCH
the lines exactly as they are now
=======
the lines as they should be
>>>>>>> REPLACE
```

Keep each SEARCH short, copy it exactly, and change nothing the problems do
not name.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
