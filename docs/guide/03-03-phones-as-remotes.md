# How it plays, page 3 of 6

[&larr; Back](03-02-a-game-left-by-mistake-is-still-there.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-04-games-from-a-card.md)

<!-- page -->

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
  screen asks for a name, and a touch pad that draws for Trace and Cursive.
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
  race, Which is more?, Name one and Quiz time. The first phone to join
  leads: it picks the game, starts it and moves it on. Eight players fit,
  and every one of them is on the television.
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
card and in its code, and kept nowhere else. It does the same when the
network goes while it is on -- a router switched off -- and the card comes
back with the new code if a phone was in use. That network reaches nothing:
the console routes nothing through it and its DNS answers every name with
the console's own address. On a network that gives its devices public
addresses, as some campuses' do, no phone can join, and the card says there
is no network for phones. Everything stays in the room: the phones talk to
the console and the console asks the internet for nothing. A name given to
join a group game is kept in memory only and gone about a minute after its
phone leaves, and the code for the remote is kept in memory only: never
stored and never written to a log. The console
says the same in About, on a **Phones in the room** page after the radios,
with whether the page is up, how many phones have it open, and the code. The ESP32 boards and the
tablets do not offer this: it is for a room looking at one big screen.

<!-- /page -->

---

[&larr; Back](03-02-a-game-left-by-mistake-is-still-there.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-04-games-from-a-card.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
