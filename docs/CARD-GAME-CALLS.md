# What a card game can ask the console for

A game from a card has its own memory and its own folder on the card, and
nothing else. For anything more it asks with one of the calls below. The
console does it and gives back the answer: a number, or a few bytes it copies
into the game's own memory. No call gives a game a place in the console's
memory, a file's path, a setting, a player's name, the network or the radio
itself.

This is the whole list: the table in `src/wasm/CardCalls.cpp`, in plain words.
`tools/check_card_door.py` fails when the two differ, and a call that is not
here does not exist. How a game makes them is in `wasm/braino.h`.

| Call | Kind | The game asks | The console | Comes back |
|---|---|---|---|---|
| `screen_w`, `screen_h` | AboutTheConsole | how wide and how high is my part of the screen | answers | the number |
| `millis` | AboutTheConsole | how long has the console been on | answers | thousandths of a second; not the date or the time of day |
| `random` | AboutTheConsole | a number below this one, by chance | draws one | the number |
| `battery_low` | AboutTheConsole | is the battery low | answers | yes or no |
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
| `console_save`, `console_load`, `console_clear` | OwnFiles | the same for a game between two consoles, one place | a file in the game's folder | the bytes |
| `score_get`, `score_best` | OwnFiles | what is the best score here; is this one better | keeps it in the game's folder and compares | the score; yes or no |
| `sound` | Feedback | play sound number n of the console's own | plays it, unless the sound is off | nothing |
| `light` | Feedback | light the case in this colour | does, for two seconds at most | nothing |
| `near_count` | Nearby | how many consoles are near | answers, 0 while Bluetooth or Nearby is off | the number |
| `near_seat` | Nearby | what is number n of them doing | answers | its four-character tag, whom it invites or plays, and how long it has been silent; never the name the administrator gave it |
| `near_invite` | Nearby | invite this one | sends the invitation | who moves first, or that it could not go out |
| `near_invite_for_us` | Nearby | is somebody inviting us to this game | answers | yes or no, and which console |
| `near_take_join` | Nearby | was Join pressed on the console's own notice | answers, once | yes or no, and which console |
| `near_publish` | Nearby | send my move | sends five small numbers, which can carry no words | nothing |
| `near_end`, `near_stop`, `near_stop_later` | Nearby | I stop; take my last move off the air, now or in a minute | does | nothing |
| `near_turn_from` | Nearby | what was that console's last move | answers | five small numbers, and whether it stopped |
| `near_silent_ms`, `near_away_ms` | Nearby | how long has that console been silent, or out of this game | answers | the time |
| `near_self` | Nearby | what is this console's own tag | answers, while Bluetooth is on | the four characters it already sends to everybody near |
| `near_fresh_session` | Nearby | a number for a new game | picks one that no game still open has | the number |
| `log` | Bench | note this line | puts it on the serial log, four a second at most | nothing |
| `mark` | Bench | I begin this part of a measurement | keeps the times of that part for the log | nothing |

The console calls the game too: `init()` once, `frame()` for every frame, and
`redraw()` when something has drawn over its part of the screen.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
