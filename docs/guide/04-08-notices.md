# The screens, page 8 of 9

[&larr; Back](04-07-hold-to-unlock.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-09-battery.md)

<!-- page -->

### Notices

A notice is a line or two that comes up by itself and goes again after a few
seconds: the battery is low, there is a newer Braino, another console nearby
has done something -- arrived, beaten a record, poked this one, asked it to a
game -- or a card of games has been put in or taken out. The offer of a tour,
made once to the administrator of a console that was in use before there was
a [first-time setup](04-01-the-home-screen.md#the-first-time-it-is-switched-on), is one too.

<p>
  <img src="../../docs/screens/notice.png" width="280" alt="Math with a notice in its top bar, where the title was: Battery low, time to charge. Home, the padlock, the speaker and the battery are where they always are, and nothing of the question or its answers is covered">
</p>

In a game, and on every other screen with a top bar, a notice takes **the
title's place in the bar**. Home, the padlock, the speaker, the gear, Wi-Fi
and the battery stay where they are and still work, and nothing of the screen
below is covered. The title and the clock come back when it goes.

On the home screen it is in the header, beside the player's name, where there
is room. On a small panel, or with the console upright, it is between Prev and
Next, where the page number was; and upright on the smallest panel it takes the
row with the Braino! mark, at the top. On the player picker, in a player's
pages in Profiles and in the first-time setup it takes the title's place, or
the copyright's; while the tour shows a picture of a screen, it is on the
tour's card. So a notice covers no button anywhere.

**A press on a notice puts it away**, and nothing under it is pressed. Three
do one thing more: an invitation asks whether to join that game, the arrival
of other consoles opens Nearby, and the offer of a tour starts it. Left
alone, every notice goes by itself.

As it comes and goes a notice redraws its own place and no more, so the rest
of the screen does not blink.

### Scores, Profiles, About and System Info

Four more screens, all of them ordinary `Game` subclasses like everything else:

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
- **About** -- what each game is for, in a parent's words, plus a **What the
  radios do** page. Every fact on that page is read from the running system
  rather than typed in: the playable app list comes from `AppRegistry`, the
  version from the firmware constant, Wi-Fi state from `Board`, and beacon
  state and the advertised name from `BleBeacon`. It cannot drift out of date.
  Its first page says how many of the games play on this console, and, where
  some do not, that they are dimmed on the home screen and say why when
  pressed.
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

[&larr; Back](04-07-hold-to-unlock.md) &middot; [The screens](04-screens.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](04-09-battery.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
