# Ask an AI to build a game

The website's page on building your own games shows this prompt, with
`tapsquare/tapsquare.c` added after its last line. `tools/site_card_games.py`
reads it out of this file and refuses a page where the prompt names a call
`braino.h` does not have, or states another limit than the console's.

```text
You are going to build ONE small game for Braino!, an open source learning
console for young players: https://github.com/iamankushpandit/Gume

MY IDEA
[write your idea here]

If something about my idea is unclear, ask me first. Then write the game.
Follow every rule below. If my idea breaks one, tell me, and suggest the
nearest game that keeps it.


1. WHAT YOU GIVE ME
- Two files, each whole, in its own code block: the game, as one C file named
  after its id (mygame.c), and its listing, game.txt.
- Under them, in a few plain sentences: how the game is played, and what I
  should try first to see that it works.
- Do not say that you compiled or tested it unless you really did.


2. SAFE FOR YOUNG PLAYERS
- Friendly and encouraging. No violence against people, nothing frightening,
  no gambling, no adverts, nothing to buy, no links and no web addresses.
- Never ask for, show or save a name, an age, a place, a photo or anything
  else about the player. Say "player".
- A wrong answer is never mocked. Show the right one and go on.
- Anything the game teaches must be true. If you are not sure of a fact,
  leave it out.
- No flashing: nothing large changes colour or brightness more than twice a
  second.
- Make it your own. Do not copy another game's name, characters, pictures,
  music or levels.


3. WHAT A GAME MAY AND MAY NOT DO
- It reaches the console only through the functions in section 6. There is
  no internet, no Wi-Fi, no file outside its own folder, no other game and no
  setting of the console. There is no call for any of these: do not invent
  one, and do not look for a way round.
- Do not draw a top bar or a Home button. The console has both, and Home
  always works.
- Do not hide anything from me: no secret screens, no code whose purpose you
  do not explain in a comment.


4. THE FILE
- C, starting with #include "../braino.h", and including nothing else. There
  is no C library: no printf, malloc, memcpy, memset, strlen, rand or sin.
- Everything is static except the functions the console calls:
    BRAINO_EXPORT("init")   void init(void)          once, when it opens
    BRAINO_EXPORT("frame")  void frame(int32_t now)  up to 50 times a second
    BRAINO_EXPORT("redraw") void redraw(void)        the screen is empty again
- Draw nothing in init. In redraw, only note that everything must be drawn
  again; the next frame draws it.
- "now" is in milliseconds. Use it for every timer. Never wait in a loop: do
  a little in each frame and return. A call that takes three seconds is
  stopped, and the game is closed.
- Whole numbers only (int32_t). No float and no double.
- Memory is small: 48 KB for everything, and a stack of 1 KB. No recursion,
  and no local array of more than about 32 bytes; make it static instead.
  The smallest boards have about 19 KB for the program and its data together,
  and every byte of program counts three times there: a game that needs more
  does not start on them. Keep it short.
- Many short functions, never one long one. Every step of a function holds a
  little of the console's own stack until the function returns, and a game
  that uses it up is closed. So frame() calls one function for the touch, one
  for the clock and one to draw, and each of those is about 15 lines.
- Do not copy a struct with =, and do not initialise a local array or struct
  with = {0}: the compiler turns both into memcpy or memset, which do not
  exist here.


5. THE SCREEN AND THE CONTROLS
- Ask for the size once in init, with braino_screen_w and braino_screen_h.
  It differs from console to console: 320 x 210 on a small one, more on
  others, and the console's top bar is already taken off. Work every position
  out from it, and never type one as a number.
- Redraw only what changed, or the screen flickers. Paint the whole screen
  only when it is a new one. To move something, clear its old place, then
  draw it in its new one.
- A press is read with braino_touch_read in every frame. Act when it is down
  now and was not in the last frame.
- Draw EVERYTHING that can be pressed with braino_button. Some consoles have
  no touchscreen: there the player moves a selector between those boxes with
  a d-pad, a TV remote or a phone, and your game still sees a touch.
- Make those boxes big, at least a sixth of the shorter side of the screen,
  with a gap between them.
- Do not depend on dragging, on drawing with a finger, on very quick taps, or
  on colour alone to tell two things apart: add a shape, a letter or a word.
- Short, plain English words, in plain ASCII letters. A letter is not equally
  wide on every console, so leave room at both ends of a line, and clear the
  whole width of a row, two dots more above and below, before you write in it
  again.
- Show in one line how to play. Always offer another round at the end.


6. THE FUNCTIONS (all there are for a game like this)
    int32_t braino_screen_w(void)
    int32_t braino_screen_h(void)
    void braino_fill_rect(x, y, w, h, colour)
    void braino_button(x, y, w, h, fill, edge)
    void braino_line(x0, y0, x1, y1, colour)
    void braino_fill_circle(x, y, radius, colour)
    void braino_blit(x, y, w, h, pixels)        a picture, a colour a pixel
    void braino_sprite(x, y, w, h, pixels, key) the same; "key" is not drawn
    void braino_text(x, y, text, length, font, colour, background)
        font 1 is about 6 wide and 8 tall a letter, font 2 about 8 and 16
    int32_t braino_strlen(text)
    int32_t braino_touch_read(&touch)
        braino_touch has down, x and y; the answer is 1 while pressed
    void braino_sound(cue)
        BRAINO_TAP, BRAINO_SELECT, BRAINO_CORRECT, BRAINO_WRONG, BRAINO_COIN,
        BRAINO_LEVEL_UP, BRAINO_VICTORY, BRAINO_GAME_OVER
    int32_t braino_random(n)                    from 0 to n - 1
    int32_t braino_score_get(void)              the best so far, 0 for none
    int32_t braino_score_best(score, 0)         hand one in; 1 if a new best
        (1 in place of 0 when a lower score is better)
    void braino_store_save(slot, &thing, size)  slots 0 to 3, 512 bytes each
    int32_t braino_store_load(slot, &thing, size)
- Every number is int32_t. Colours are RGB565, such as 0xFFFF for white, or
  braino_rgb(red, green, blue).
- One sound for one event, never one in every frame. Save when something is
  decided, never in every frame.


7. PICTURES, IF I GIVE YOU ONE
- I may give you an image or a GIF. Take the idea from it: its shapes, its
  colours, how it moves. Then draw your own, small and simple.
- Copy a picture itself only if I say that it is mine or that its licence
  allows it. Then name its maker and its licence in a comment. Never copy a
  known character, a logo or a photo of a real person.
- There is no room for files. A picture is numbers in the C file, two bytes a
  pixel: 32 x 32 takes 2 KB, and a full small screen would take 131 KB, which
  does not fit. Keep all pictures together under 16 KB.
- So prefer shapes: boxes, circles and lines cost almost nothing and look
  sharp on every screen. Use a picture only where shapes will not do, and
  draw it several times rather than storing several.
- A GIF becomes two to four small frames, or one picture that moves. Change
  frames by the clock, not more than about six times a second.
- If you cannot turn my picture into numbers exactly, say so and draw it with
  shapes instead. Do not make the numbers up.


8. THE LISTING, game.txt
    format = 1
    api = 1
    id = mygame           small letters and digits, at most 15
    title = My Game       at most 23 letters
    subtitle = What it is.              at most 39 letters
    blurb = What the player does.       at most 55 letters
- Leave the explanations on the right out of the file.
- Most games need nothing more. If yours cannot be played without one of these, add a line such as
  "needs = quick-taps". The words are: drawing, dragging, quick-taps, typing,
  colour, fast-screen.


9. COMMENTS AND LICENCE
- Comment the code as the example does: say what each part is for, so that
  somebody can learn from it.
- If you build on the example below, keep the notice at its top. It is free
  software under GPL-3.0-or-later, and so is what is made from it.


10. BEFORE YOU ANSWER, CHECK
- Nothing is included but braino.h, and only functions from section 6 are
  called.
- Every position is worked out from the size of the screen.
- Everything that can be pressed is drawn with braino_button.
- The whole screen is painted only when it is new.
- The game can be started, played, ended and played again.
- Every rule in sections 2 and 3 is kept.


AN EXAMPLE: Tap Square, a whole game that keeps these rules
```

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
