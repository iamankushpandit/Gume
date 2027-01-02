# How it plays, page 6 of 7

[&larr; Back](03-05-games-from-a-card-more.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Index](../../README.md#index) &middot; [Next &rarr;](03-07-sound.md)

<!-- page -->

#### Putting a game on a card

A game comes as a folder named after it, holding `game.txt`, `game.wasm`
and, where the game has any, its data files, `data1.bin` and on.

**From 5.16.0, every release carries one ready to copy**:
`braino-<version>-card-games.zip`, on the release's page beside the
firmware, and the site's Install tab links it. Today it holds Tap Square (`wasm/tapsquare/`). Nothing compiled is
kept in this repository for it: CI builds the game from its C source for
every pull request and for the release, and the release is not published
unless it built (`tools/pack_card_games.py`, `.github/workflows/card-games.yml`).
Its `game.txt` names the SHA-256 of its `game.wasm`, and a console checks it
before the game runs. The zip holds an `apps` folder: unzip it at the top
of the card and step 2 below is done. The other folders under
`wasm/` are an example to start from (`wasm/hello/`, the one the website
shows) and test apps for the runtime, not games, and are compiled by the
same job but not shipped.

1. **Use a microSD card formatted FAT32.** Most cards of 32 GB or less come
   that way. A larger card usually comes as exFAT, which the Raspberry Pi
   and the RG40XX V read too; for a card meant for every console, format it
   FAT32 on the computer.
2. **On a computer, make a folder called `apps` at the top of the card** and
   copy the game's folder into it, so the card holds
   `apps/tapsquare/game.txt` and `apps/tapsquare/game.wasm`. The game makes
   its own `saves` folder the first time it keeps something.
3. **Put the card in the console.**
   - **An ESP32 board:** its microSD slot, or on the Attaky Core the slot of
     a module that has one. The game is on the
     administrator's launcher within ten seconds, at the home screen, while
     the administrator is the one playing: for anybody else a new game is
     not read until the administrator plays again.
   - **The Anbernic RG40XX V:** the second slot, on the right, marked
     TF2/EXT. The first, on the left, holds Braino itself.
   - **A Raspberry Pi Zero:** its one slot holds Braino, so the card goes in
     a USB card reader, plugged into the port marked USB (not PWR) through
     an OTG adapter; a USB hub takes the reader and a gamepad together. A
     USB stick formatted FAT32 or exFAT, with `apps` at its top, does the
     same. Plug it in before switching the Pi on: the Pi reads its games
     once, as it starts, so a card plugged in later is read at the next
     start. It reads the card again whenever the administrator starts or
     stops playing, and a console never starts with the administrator
     playing, so a new game on the card is found when the administrator
     first plays. Leave the card in while playing, because the game writes
     its saves to it.
4. **Give the game to a player**, as the administrator, in that player's
   games list in Profiles.

The card's games keep their saves on the card, and each console and each
player on it has their own there: a game played on a Pi starts afresh on a
board, and its scores are there again when the card goes back to the Pi. A
game between two consoles keeps the other console's four-character ID with its
save, to find it again: the ID every console in range hears, never a player's
name or what the administrator calls that console. An
Android tablet keeps them on the card too, but in its own folder there,
`Android/data/io.github.iamankushpandit.braino/apps/<game>/saves`, because
Android lets an app write nowhere else on a card. Uninstalling Braino from
the tablet deletes that folder and the saves in it. If Android gives Braino no folder on a card, the tablet plays
the card's games and keeps nothing; a save is never written to the tablet
itself. The RG40XX V and the Pi also read `apps/` on
the `BRAINODATA` partition of the card they start from, but that partition is
ext4, which Windows and macOS do not write; a game put there stays with that
console.

### Profiles

Up to **five players plus a permanent Guest**, chosen at boot. Scores, mastery
data and per-game visibility are all scoped to the active profile automatically
— games never do anything to opt in.

**Guest deliberately persists nothing.** Every score and mastery write is
dropped while Guest is active. That is what makes it a guest rather than a sixth
player: a visitor can play without leaving results behind or disturbing anyone
else's records.

Deleting a player deletes that player's profile-scoped NVS data and shifts later
players down with their own scores, mastery and visibility intact; deleting the
active player switches the device back to Guest.

Device settings — theme, screen saver, screen position, brightness, Wi-Fi, time
zone, the BLE beacon — stay global. The theme and the saver are the console's
default: the administrator can give a player their own in **Profiles → the
player's pencil → Theme and saver**, where the saver plays in a window as it is chosen, and the
console turns to that player's colours when they are picked. The screen that
asks for a profile is always in the console's, whoever played last. Players
cannot change it themselves; the administrator and Guest always see the
console's.

### Accessibility

Cinnamon originally repainted the **whole screen** on every step, producing a
full-screen flash roughly once a second — uncomfortable generally and a genuine
risk for photosensitive players. It now repaints only the pads that changed, so
there is **no full-area luminance change at all**, and mirrors each colour on
the case LED so the cue doesn't depend on the screen flashing. Each pad also
has its own fixed note, so the sequence can be followed by ear alone — which
is the point of the game and, for a player who cannot easily tell the four
colours apart, the difference between playable and not.

<p align="center">
  <img src="../../docs/screens/cinnamon.png" width="360" alt="Cinnamon Says">
</p>

---

<!-- /page -->

---

[&larr; Back](03-05-games-from-a-card-more.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Index](../../README.md#index) &middot; [Next &rarr;](03-07-sound.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
