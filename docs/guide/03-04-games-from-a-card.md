# How it plays, page 4 of 6

[&larr; Back](03-03-phones-as-remotes.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-05-putting-a-game-on-a-card.md)

<!-- page -->

### Games from a card

Braino's own games are built in. Most consoles can also play games somebody
else made, from a microSD card, with nothing installed and no restart:

- **Put the card in.** A card holds an `apps` folder with one folder a game:
  the game, a short listing that says what it is called and what it needs,
  and a `saves` folder the game keeps its scores in. Every console reads the
  same layout, from a card formatted FAT32, so one card works in all of
  them: [Putting a game on a card](03-05-putting-a-game-on-a-card.md#putting-a-game-on-a-card) says where it
  goes in each, and [the website shows it](https://iamankushpandit.github.io/Gume/cardgames.html).
- **The administrator sees it first.** A card's games appear on the
  administrator's launcher, marked with a card. Nobody else sees one until
  the administrator ticks it in that player's games list in Profiles, the
  same list that shows and hides the built-in games. Guest is never given
  one.
- **Only the administrator finds new games.** While anybody else is
  playing, Guest included, the console reads only the games on the card
  that the administrator has already given to a player. Any other game's
  folder is passed over by its name: its listing, its code and its saves
  are not opened at all. The next time the administrator plays, the console
  reads the whole card again and the new games appear on their launcher and
  in Expansions.
- **A game given is that file, not just that name.** When the administrator
  gives a game, the console keeps the SHA-256 of its `game.wasm` beside its
  name. If the file on the card changes -- a card swapped, a game copied
  over another with the same name -- the game is new again: the players it
  was given to lose it, and the administrator sees it as *Waiting* in
  Expansions and gives it again. A listing that names its file's SHA-256
  must name this file, or the game is not played at all.
- **Expansions** is the list of what the card brought: each game, what it
  needs, and whether this console plays it; for the administrator, which
  games wait to be given. A player sees only the games given to them; with
  none to show, they are asked whether the card is in and sent to the
  administrator. A game that needs something the
  console does not have (a touchscreen on a console with only buttons, say)
  is shown dimmed, and pressing it says what it needs and which consoles
  play it.
- **Only a game in its own folder is played.** A game is its folder and its
  listing; a loose `.wasm` file with neither is ignored.
- **A game comes with its data and leaves with it.** Scores and progress are
  written into the game's own folder on the card, never into the console --
  not even a log of how it ran. Each console, and each player on it, has files
  of its own there: on another console the game starts afresh, and when the
  card comes back its scores are there again. Scores lists a card game's best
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
  <img src="../../docs/screens/expansions.png" width="280" alt="Expansions as the administrator sees it: the card's games, each with Plays here in green, Not here in red or Waiting in yellow, and Prev and Next under the list">
  <img src="../../docs/screens/about-cards.png" width="280" alt="About's page on games from a card: somebody else's program, run shut in; how many are in; on a board, that Wi-Fi is off while one is open; what it cannot reach">
</p>

| Console | Where its card games come from | When it looks |
|---|---|---|
| E32R28T-1, ESP32-2432S028, E32R32P | The microSD slot | Every ten seconds, while the home screen is up |
| Attaky Core | The microSD slot of the module that has one | Every ten seconds, while the home screen is up |
| E32R40T, FNK0104B | No slot the firmware can read yet, so none, and the console shows no card mark and no Expansions; the bench image (`env:wasmspike_e32r40t`) takes one over the USB cable (`tools/wasm_bench.py`) | -- |
| Anbernic RG40XX V | `apps/` on the `BRAINODATA` partition of the card it starts from, and `apps/` at the top of a FAT32 or exFAT card in the second slot | Every two seconds, while the home screen is up; the second slot's card can be put in and taken out while Braino runs |
| Raspberry Pi Zero | `apps/` at the top of a FAT32 or exFAT card in a USB card reader, or a USB stick, in its USB port; and `apps/` on the `BRAINODATA` partition of the card it starts from | Once, as it starts, and again when the administrator starts or stops playing |
| Android tablets | `apps/` at the top of a microSD card in the tablet's own slot, or a USB stick, as Android mounts it; a tablet with neither has no card games. Saves go to Braino's own folder on the same card, `Android/data/io.github.iamankushpandit.braino/apps/`, which only the tablet reads and Android deletes with Braino; not yet checked on a tablet | Every two seconds, while the home screen is up; a card can be put in and taken out while Braino runs |
| Meta Portal+ | None: it takes games from no card or stick | -- |

A game from a card is a small WebAssembly program, and the console runs it
shut in: it can draw, read the controls, play the console's sounds, keep
files in its own folder and, with Nearby on, play another console the way
the built-in games do. It cannot reach the internet, another game's files, a
player's name or the console's settings, it is given a fixed amount of
memory, and a game that stops answering is stopped. The
[Privacy](06-01-what-the-two-radios-do.md#privacy) section says the same in full; how a game is written is
in [docs/WASM_SPIKE.md](../../docs/WASM_SPIKE.md).

When the console wakes from its screen saver, sleep or the lock screen, the
game's screen comes back with it. A game says how it draws its screen again
(`redraw()` in `wasm/braino.h`) and carries on where it was; one that has no
way to, and leaves its screen empty for a second, is started from the
beginning.

On an ESP32 board the card is read and let go each time, never kept open,
so a card costs the console no memory while it sits in the slot. Each look
also sees whether it is another card, or has other games on it, so a card
changed while Settings or a game was open is read when the home screen comes
back.

**On an ESP32 board, Wi-Fi is off while a game from a card is open.** A
board has little memory, and the memory the Wi-Fi station holds is what
lets a card game load. So opening one stops the station, and leaving it, by
Home or any other way, starts the station again and joins the saved network.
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

[&larr; Back](03-03-phones-as-remotes.md) &middot; [How it plays](03-how-it-plays.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](03-05-putting-a-game-on-a-card.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
