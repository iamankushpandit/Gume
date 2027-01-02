# How it plays, page 5 of 7

[&larr; Back](03-04-games-from-a-card.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Index](../../README.md#index) &middot; [Next &rarr;](03-06-putting-a-game-on-a-card.md)

<!-- page -->

- **A game comes with its data and leaves with it.** Scores and progress are
  written into the game's own folder on the card, never into the console --
  not even a log of how it ran. Each console, and each player on it, has files
  of its own there: on another console the game starts afresh, and when the
  card comes back its scores are there again. A small ESP32 board has too
  little memory to open the card under most games, so it holds the best score
  and writes it as the game closes; switched off before that, it is lost. What
  else a game saves -- a level, a half-played board -- is not kept on such a
  board while its Wi-Fi is set up. Scores lists a card game's best
  while its card is in. An Android tablet keeps a game's saves in another
  place on the same card, because Android lets an app write on a card only
  inside its own folder:
  `Android/data/io.github.iamankushpandit.braino/apps/<game>/saves`. They
  leave with the card too, and Android deletes that folder if Braino is
  uninstalled from the tablet.
- **Take the card out** and its games leave the launcher. A card pulled
  while its game is being played ends that game and goes home, with a
  notice saying why. On an ESP32 board a game that fills the memory is the
  exception: the console cannot look at the card beside it, so the game
  plays on and what it saves after that is not kept. On the Anbernic, the
  Raspberry Pi and an Android tablet whatever a game stores is written out
  to the card before the game goes on, so a card pulled a moment later has
  it.

<p>
  <img src="../../docs/screens/expansions.png" width="280" alt="Expansions as the administrator sees it: the card's games, each with Plays here in green, Not here in red or Waiting in yellow, with Not signed by Braino under its name, and Prev and Next under the list">
  <img src="../../docs/screens/give-card-game.png" width="280" alt="Profiles asks before Tap Square is given: not signed by Braino, give it only if you trust where it came from, it may not run well on this console, at your own risk; Not now and Give it">
  <img src="../../docs/screens/about-cards.png" width="280" alt="About's page on games from a card: somebody else's program, run shut in; how many are in; on a board, that Wi-Fi is off while one is open; what it cannot reach">
  <img src="../../docs/screens/card-no-picture.png" width="280" alt="A game from a card whose picture could not be had: in its place a frame with a small torn picture and the words Picture not found, and the game goes on">
</p>

| Console | Where its card games come from | When it looks |
|---|---|---|
| E32R28T-1, ESP32-2432S028, E32R32P, E32R40T, FNK0104B | The microSD slot | Every ten seconds, while the home screen is up |
| Attaky Core | The microSD slot of the module that has one | Every ten seconds, while the home screen is up |
| Anbernic RG40XX V | `apps/` on the `BRAINODATA` partition of the card it starts from, and `apps/` at the top of a FAT32 or exFAT card in the second slot | Every two seconds, while the home screen is up; the second slot's card can be put in and taken out while Braino runs |
| Raspberry Pi Zero | `apps/` at the top of a FAT32 or exFAT card in a USB card reader, or a USB stick, in its USB port; and `apps/` on the `BRAINODATA` partition of the card it starts from | Once, as it starts, and again when the administrator starts or stops playing |
| Android tablets | `apps/` at the top of a microSD card in the tablet's own slot, or a USB stick, as Android mounts it; a tablet with neither has no card games. Saves go to Braino's own folder on the same card, `Android/data/io.github.iamankushpandit.braino/apps/`, which only the tablet reads and Android deletes with Braino; not yet checked on a tablet | Every two seconds, while the home screen is up; a card can be put in and taken out while Braino runs |
| Meta Portal+ | None: it takes games from no card or stick | -- |

A game from a card is a small WebAssembly program, and the console runs it
shut in: it can draw, read the controls, play the console's sounds, keep
files in its own folder and, with Nearby on, play another console the way
the built-in games do. It cannot reach the internet, another game's files, a
player's name or the console's settings, it is given a fixed amount of
memory, and a game that stops answering, or goes
too deep for the console, is stopped. One that needs more memory than the
console has free is not started, and the console says so. The
[Privacy](06-01-what-the-two-radios-do.md#privacy) section says the same in full; how a game is written is
in [docs/WASM_SPIKE.md](../../docs/WASM_SPIKE.md).

When the console wakes from its screen saver, sleep or the lock screen, the
game's screen comes back with it. A game says how it draws its screen again
(`redraw()` in `wasm/braino.h`) and carries on where it was; one that has no
way to, and leaves its screen empty for a second, is started from the
beginning. A console that has been asleep for 15 minutes closes the game,
after letting it save.

On an ESP32 board the card is read and let go each time, never kept open,
so a card costs the console no memory while it sits in the slot. A card that
is not FAT32 is told apart from an empty slot: the console says so once, and
System Info says *Not FAT32*. Each look
also sees whether it is another card, or has other games on it, so a card
changed while Settings or a game was open is read when the home screen comes
back.

**On an ESP32 board without extra memory, Wi-Fi is off while a game from a
card is open.** (The FNK0104B and the Attaky Core have extra memory and keep it
on.) Such a board has little memory, and the memory the Wi-Fi station holds is what
lets a card game load, about 34 KB. So opening one puts Wi-Fi away, and leaving
it, by Home or any other way, brings it back and joins the saved network,
asking again if the router refuses.
Bluetooth stays on, so Nearby and a game's moves to another console carry
on. While the game is open, the clock is not synced, the time-zone lookup
waits and the daily update check waits; each one runs once the game is
closed, as after the console has slept. The clock keeps time meanwhile, and
About's page on games from a card says it on the boards it is true of. The
other consoles leave their Wi-Fi alone: a Raspberry Pi Zero W or Zero 2 W on
a network keeps it on for phones, card game or not. On every console the
update check waits until the card game is closed.

<!-- /page -->

---

[&larr; Back](03-04-games-from-a-card.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Index](../../README.md#index) &middot; [Next &rarr;](03-06-putting-a-game-on-a-card.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
