# The screens, page 9 of 10

[&larr; Back](04-08-lock-now.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-10-battery.md)

<!-- page -->

### Scores, Profiles, About and System Info

Five more screens, all of them ordinary `Game` subclasses like everything else:

- **Profiles** -- shown at boot; picks whose scores are being written. Carries
  the Braino! product mark at the top, the copyright line centred at its foot
  and the battery beside it. A press on a bubble goes
  straight in; only the administrator also has *Done*, to leave without typing
  the PIN again.
- **Scores** -- three tabs:
  - **Mine** shows bests and worsts for the active player, per game.
  - **Device** shows the device-wide best and its holder across every player on
    the device. The holder's name appears in gold when it is the current player
    — a small recognition for being on top.
  - **Practice** shows how the active player's
    [practice](03-01-spaced-repetition.md#practice-at-one-level) is going, day by day.
- **Progress** -- how each player is getting on, and what to do about it, for
  the administrator alone. Scores is for players, if you give it to them;
  Progress is only for you: it cannot be given to a player by any screen or over
  the cable, no search finds it for one, and it closes when the administrator's
  session ends.
  - The first page is one player. At the top is **the one thing to do**: a game,
    what to do with it, and why. Under it is a word for each of numbers, words,
    the world, puzzles and board games.
  - Press a subject for its own suggestion, the game that goes well, the one
    that is hard, and the last four weeks in numbers. Press the game's name to
    be told where to find it.
  - *Getting better* and *finding it hard* compare the last two weeks with the
    six before, each game with itself, and a right answer on a harder level
    counts for more, so a player who has moved up a level is not told it went
    worse. With fewer than twenty answers on either side it does not compare.
    Practice at a level that is not the player's own is in the last four weeks'
    numbers and in nothing else: easy answers there are not getting better.
  - The suggestions are a short list of rules in `src/engine/PlayInsight.h`, over
    a table of what each level teaches, what comes before it and what shows it
    differently, in `src/engine/PlayTable.h`; both are tested. They name only
    games this console plays, and say so when the player has not been given one.
  - There are no marks and no comparing of players. The record holds counts,
    never a question or an answer, fills in from ordinary play and from
    Practice, and never leaves the console.
- **About** -- what each game is for, in a parent's words, plus a **What the
  radios do** page. Every fact on that page is read from the running system
  rather than typed in: the playable app list comes from `AppRegistry`, the
  version from the firmware constant, Wi-Fi state from `Board`, and beacon
  state and the advertised name from `BleBeacon`. It cannot drift out of date.
  Its first page says how many of the games play on this console, and, where
  some do not, that they are dimmed on the home screen and say why when
  pressed, or that they are hidden.
  On a console where phones can join (an HDMI socket: a Raspberry Pi, the
  RG40XX V), the Wi-Fi line names the phones beside the clock and the daily
  update check,
  and a **Phones in the room** page follows: phones on the same Wi-Fi open a
  page the console serves, as its remote and for group games; nothing leaves
  the network for it, and the code a phone types to be the remote, which
  phone it is and the name a player gives to join a group game are never
  stored, while what a phone types into one of the console's screens is kept
  like anything typed there. Whether the page is up, how many
  phones have it open, whether they are on a network the console made for
  them and the code are read from `PhoneLink`; the administrator has
  **New code** there. Elsewhere the page is not there, and nor is the page
  about games from a card on a console that takes no cards. How the Wi-Fi
  password is kept is asked of the platform too: plain text on an ESP32
  board, sealed on Linux and Android, and not stored at all where there is
  no key to seal it with.
  The last page is **This build** -- the branch, the abbreviated commit and
  the build time, stamped in at compile time by `tools/build_stamp.py`. The
  version number cannot answer "which firmware is on this board?", because
  it is identical across every flash of a release; this can. A build made
  from a source tarball with no git says `unknown` rather than guessing.
- **System Info** -- seven tabs: board, memory, network, BLE, battery, app
  state and traffic. This is a diagnostics screen, not a toy: chip and reset
  reason, heap with a fragmentation meter, NVS usage and namespace counts,
  how full the storage of the players' records is,
  Wi-Fi throughput, watchdog stalls, and the branch, commit and build time
  this firmware was built from. **Traffic** lists every request the console
  made to the internet in the last 31 days -- each NTP time query, time-zone
  lookup and update check -- with when, where it went, the status and size
  of the answer and what it said (a time-zone offset, a version number); see
  [Privacy](06-01-what-the-two-radios-do.md#privacy).

<p align="center">
  <img src="../../docs/screens/scores-mine.png" width="360" alt="Scores: this player">
  <img src="../../docs/screens/scores-device.png" width="360" alt="Scores: device best">
</p>

<p align="center">
  <img src="../../docs/screens/progress-player.png" width="360" alt="Progress, for the administrator: one thing to do, and a word for each subject">
  <img src="../../docs/screens/progress-subject.png" width="360" alt="Progress: a subject's suggestion, what goes well and what is hard">
</p>

<p align="center">
  <img src="../../docs/screens/profiles.png" width="360" alt="Profiles: choose your profile, a bubble for each player">
  <img src="../../docs/screens/profiles-admin.png" width="360" alt="Profiles: the administrator's picker, with a pencil beside each player and Add Player">
  <img src="../../docs/screens/profiles-guest.png" width="360" alt="Profiles: Guest's scores are not saved, said once after a start">
  <img src="../../docs/screens/about-radios.png" width="360" alt="About: what the radios do">
  <img src="../../docs/screens/about-phones.png" width="360" alt="About: phones in the room, on a console they can join">
  <img src="../../docs/screens/about-cards.png" width="360" alt="About: games from a card, how many are in, Wi-Fi off while one is open on a board, and what one can reach">
  <img src="../../docs/screens/about-build.png" width="360" alt="About: which build is on the device">
  <img src="../../docs/screens/about-updates.png" width="360" alt="About: whether a newer firmware exists">
  <img src="../../docs/screens/systeminfo-memory.png" width="360" alt="System Info: heap and CPU">
  <img src="../../docs/screens/systeminfo-battery.png" width="360" alt="System Info: where the battery went">
  <img src="../../docs/screens/systeminfo-traffic.png" width="360" alt="System Info: every request to the internet, kept a month">
</p>

<!-- /page -->

---

[&larr; Back](04-08-lock-now.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-10-battery.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
