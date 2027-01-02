# How it plays, page 2 of 7

[&larr; Back](03-01-spaced-repetition.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-03-phones-as-remotes-more.md)

<!-- page -->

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

<!-- /page -->

---

[&larr; Back](03-01-spaced-repetition.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-03-phones-as-remotes-more.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
