# How it plays, page 3 of 7

[&larr; Back](03-02-a-game-left-by-mistake-is-still-there.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-04-games-from-a-card.md)

<!-- page -->

<p>
  <img src="../../docs/screens/tv/start.png" width="420" alt="What the Group games tile opens: a large code, the three steps to join, and the eight games with a line each">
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
card and in its code, and kept nowhere else. If phones are on that network
when the administrator picks another one, or forgets the one they share, the
console asks first: how many phones will disconnect, how they come back, and
**Join** or **Not now**, on the screen and on the phone that is the remote.
The phones are told what to do before the network goes, and the card
afterwards has the two steps: join this phone to the network, by its name,
then scan the code. It never shows that network's password. While a group game
is up nothing asks this: Settings is not reachable from inside one, and the
serial console's `wifi` is refused; at any other time that asks nobody, tells
the phones and changes the network at once. The console also makes its own network when the
one it is on goes while it is on -- a router switched off -- and the card comes
back with the new code if a phone was in use. That network reaches nothing:
the console routes nothing through it and its DNS answers every name with
the console's own address. On a network that gives its devices public
addresses, as some campuses' do, no phone can join, and the card says there
is no network for phones. Everything stays in the room: the phones talk to
the console and the console asks the internet for nothing. A name given to
join a group game is kept in memory only and gone about a minute after its
phone leaves the page, or ten minutes after a phone that fell asleep or went
out of range was last heard from, and the code for the remote is kept in memory only: never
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
