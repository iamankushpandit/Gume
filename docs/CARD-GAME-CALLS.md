# What a card game can ask the console for

A game from a card has its own memory and its own folder on the card, and
nothing else. For anything more it asks with one of the calls below. The
console does it and gives back the answer: a number, or a few bytes it copies
into the game's own memory. No call gives a game a place in the console's
memory, a file's path, a setting, a player's name, the network or the radio
itself, nor who the consoles nearby are: each is a seat, a number from 0 to 7
that is good while the game is open, and the console writes what it is called.

This is the whole list: the table in `src/wasm/CardCalls.cpp`, in plain words.
`tools/check_card_door.py` fails when the two differ, and a call that is not
here does not exist. How a game makes them is in `wasm/braino.h`.

| Call | Kind | The game asks | The console | Comes back |
|---|---|---|---|---|
| `screen_w`, `screen_h` | AboutTheConsole | how wide and how high is my part of the screen | answers | the number |
| `millis` | AboutTheConsole | how long has this game been open | answers | thousandths of a second |
| `random` | AboutTheConsole | a number below this one, by chance | draws one | the number |
| `go_home` | AboutTheConsole | I am finished | goes home after this frame | nothing |
| `fill_rect`, `line`, `fill_circle` | Draw | paint this one | paints it, cut to the game's part of the screen | nothing |
| `fill_rects` | Draw | paint this list of rectangles | paints them, up to four times the game's part of the screen | nothing |
| `fill_shapes` | Draw | paint this list of lines, discs, rings and triangles | the same | nothing |
| `button` | Draw | paint something that can be pressed | paints it, and lets keys, a remote and a phone reach it | nothing |
| `blit`, `sprite` | Draw | paint these pixels of mine; `sprite` leaves one colour out | paints them | nothing |
| `text` | Draw | write these words of mine | writes them | nothing |
| `picture` | Draw | show picture number n of my own file | reads it from the game's file and paints it, or "Picture not found" in its place | shown, not there, damaged, or no memory for it now |
| `touch` | Input | is the screen pressed, and where in my part | answers | yes or no, and the place |
| `keys` | Input | which keys are held | answers 0 for now | 0 |
| `file_read` | OwnFiles | a piece of my data file 1 to 8 | reads it from the game's folder | the piece, and how long it is |
| `store_save`, `store_load` | OwnFiles | keep, or give back, up to 512 bytes in place 0 to 3 | a file in the game's folder for the player who is playing; nothing is kept for Guest, and the game is not told who plays | the bytes |
| `table_save`, `table_load`, `table_clear` | OwnFiles | the same for a game between two consoles, one place, and which seat it is with | a file in the game's folder, for Guest too; the console writes that console's four characters in front, which the game never gets | the game's own bytes |
| `score_get`, `score_best` | OwnFiles | what is the best score here; is this one better | keeps it in the game's folder and compares | the score; yes or no |
| `sound` | Feedback | play sound number n of the console's own | plays it, unless the sound is off | nothing |
| `light` | Feedback | light the case in this colour | does, for two seconds at most | nothing |
| `near_count` | Nearby | how many consoles are near | answers, 0 while Bluetooth or Nearby is off | the number |
| `near_seat` | Nearby | what is the console in this seat doing | answers | whether it is near, free, busy, inviting us, or to be given way to, and how long it has been silent; not who it is, nor whom it plays |
| `near_label` | Nearby | write what that console is called, here | writes the administrator's name for it, or its four characters | nothing |
| `near_seed` | Nearby | a number that both of us work out alike, to deal or roll from | works it out from the game's number and both consoles' characters | the number |
| `near_table` | Nearby | which seat is my saved game with | answers from the game's own file, also while that console is not near | the seat, or none |
| `near_invite` | Nearby | invite this one | sends the invitation | who moves first, or that it could not go out |
| `near_invite_for_us` | Nearby | is somebody inviting us to this game | answers | yes or no, and which seat |
| `near_take_join` | Nearby | was Join pressed on the console's own notice | answers, once | yes or no, and which seat |
| `near_publish` | Nearby | send my move | sends five small numbers, which can carry no words | sent, or not now |
| `near_end` | Nearby | I stop | says so to the other console | sent, or not now |
| `near_stop`, `near_stop_later` | Nearby | take my last move off the air, now or in a minute | does | nothing |
| `near_turn_from` | Nearby | what was that console's last move in our game | answers, for a game it invited to, was asked to, joined or saved | five small numbers, and whether it stopped |
| `near_silent_ms`, `near_away_ms` | Nearby | how long has that console been silent, or out of this game | answers | the time |
| `near_fresh_session` | Nearby | a number for a new game | picks one that no game still open has | the number |
| `log` | Bench | note this line | on a bench, puts it on the serial log; on a player's console, nothing | nothing |
| `mark` | Bench | I begin this part of a measurement | the same | nothing |

The Nearby calls are for a game whose `game.txt` says `nearby`, under `needs` or
under `better-with`. Any other is told that nobody is there, and sends nothing.

## How much it may ask for

Asking for more than this ends a game only where the table says so. Everywhere
else the console does nothing for that one request, and the game goes on.

| What | At most | And past it |
|---|---|---|
| One call of the console into the game | 3 seconds, not counting up to 5 of waiting for the card | the game is ended |
| One call that paints | about four times the game's part of the screen | the rest is not painted |
| What it keeps | 512 bytes in each of five places, and a best score | not kept |
| Sounds | 16 a second | not played |
| The light | one in a third of a second, 2 seconds each | not lit |
| Invitations, moves and endings on the air | 120 a minute; the same move again is not counted | "not now" |
| Lines for a bench's log | 4 a second | counted, not written |

The console calls the game too: `init()` once, `frame()` for every frame,
`redraw()` when something has drawn over its part of the screen, and `leave()`
once before it closes, so that it can save.

## When it closes

A card game closes when the player goes home or opens another game, when it
asks to, when it fails or its card is taken out, and when the console has been
asleep for a quarter of an hour. Every one of those is the same close: its
memory goes back, its move or invitation is taken off the air, and all that the
console noted for it is gone. The next game finds nothing of it. `leave()` is
not called for a game that failed, or whose card is out.

What it saved stays, in its own folder on the card. In the console itself stay
the administrator's approval of the game, the tick in a player's games list, and
the number that names that player's files.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
