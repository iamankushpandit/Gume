# Build it yourself

*Chapter 7 of the Braino! guide.* [&larr; Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Checks and releases &rarr;](08-releases.md)

## At a glance

| | |
|---|---|
| Games | 56 |
| Flash | 3,600,409 / 3,670,016 bytes of the app partition (**98.1%**) |
| RAM | 98,780 / 327,680 bytes (**30.1%**) |
| Artwork | 195 country flags and the 26 hands of Sign ABC — about 520 KB (15% of the image) |

## Build and flash

```bash
pio run -e app -t upload
```

Requires **PlatformIO**. The partition table, `partitions.csv` (3.5 MB for the app), is already set in
`platformio.ini` — the default 4 MB scheme gives the app only 1.31 MB, which is
less than half of what Braino needs.

Dependencies resolve automatically. These are all the libraries of other
people's that any build compiles in; their licences and holders are under
[Credits and licensing](12-credits.md#credits-and-licensing), with what the ESP32's own
platform brings into its images.
[`tools/third_party.py`](../../tools/third_party.py) is the list, and
`tools/check_credits.py` fails when a build starts compiling in a library
the list does not have:

| Library | Purpose | Compiled into |
|---|---|---|
| `bodmer/TFT_eSPI` | Display and touch | Every build |
| `bblanchon/ArduinoJson` | Optional SD content configs | Every build |
| `h2zero/NimBLE-Arduino` | BLE beacon -- ~130 KB for host plus controller, with the parts that connect left out, against several times that for the core's Bluedroid stack | ESP32 images |
| [`map-n-flag`](https://github.com/iamankushpandit/map-n-flag) | Flag, outline and ASL hand artwork | Every build |
| [`Mbed TLS`](https://github.com/Mbed-TLS/mbedtls) 3.6.7 | Checks whether a game from a card is signed by Braino, and nothing else | The Linux card images (Buildroot's own, which curl uses too), the Android build, and a PC build with card games. The ESP32 has the 2.28.7 of its platform |
| [`wasm3`](https://github.com/wasm3/wasm3) | Games from a card: the WebAssembly interpreter that runs them | Every ESP32 product image, the Linux card images, the Android build, and a PC build that asks for it |
| `stb_truetype` | Draws the font on the PC, handheld and Android builds | Linux and Android builds |
| `flag-icons` | The country flags, drawn large | Linux and Android builds |
| `curl` | Wi-Fi requests on Android, which ships no HTTP library | The Android build |
| `CPython` | The Python the game maker runs on, as python-build-standalone builds it | The game maker's Windows installer; its FydeOS installer downloads the same build |
| `Inno Setup` | Makes the game maker's Windows installer and its uninstaller | The game maker's Windows installer |

The console is on the [web installer](01-install.md#install-it-without-a-toolchain), one
firmware per supported board — useful when the board is not on the machine that
has PlatformIO. The diagnostics below are **not** offered there and are not
attached to releases: they are bench tools, built from source by whoever is
holding the board, and a copy frozen into a release would only ever be older
than the one in the tree.

Every platform carries one version, and every image says which device it was
built for after a `+`: `5.14.0+e32r28t1` on the E32R28T-1, `5.14.0+linux-aarch64` on the
handheld card image. That is what the `[boot]` line,
`identify`, About and System Info show. The part after the `+` names the
device and nothing else: releases, tags and the update check use the plain
version. A board that is still experimental is built by CI, with its image
attached to the run for testers, and is not in a release or on the web
installer until it is published.

To check the page itself before pushing:

```bash
python tools/gen_site.py
```

That writes `site/_build/` (git-ignored) with the page, one manifest per
firmware, the stills the page shows (six on Home, one per game on the
Games tab) and a copy of `site/assets/`. The
binaries are *not* built locally; the flash button only works against the
published site, where CI has put them there. `gen_site.py` refuses to generate
if the page references an asset that is missing, or if an asset in the tree is
referenced by nothing -- a broken image on the landing page and dead weight in
every clone are both worth failing a build over.

### The Linux build: the card images, and a test bench

The RG40XX V and the Raspberry Pi Zeros run the same firmware built for Linux,
each from a card image that is nothing but Braino and the Linux under it. For
developers, the same build runs on a Linux computer (or WSL) with no board
attached, which is how a screen is checked without flashing anything. On a
computer it is a test bench, not a release: Braino is published for the ESP32
boards, the Attaky Cyber Deck Plus, the RG40XX V, and the Raspberry Pi Zero W,
Zero WH and Zero 2 W.

```bash
sudo apt install build-essential cmake pkg-config libsdl2-dev libcurl4-openssl-dev
cmake -S host -B build/host -DCMAKE_BUILD_TYPE=Release
cmake --build build/host -j
./build/host/braino
```

On the test bench, all 56 games, the launcher and every system screen run
from the same code as on a board. The mouse is a finger on the glass, and a
quick swipe left or right with it turns the page wherever there are Prev and
Next buttons, as on an Android tablet, but never inside a game. With a gamepad or the arrow
keys, a cursor moves and A or Enter presses. B or Escape goes Home, and L1 and
R1 (PageUp, PageDown) turn the launcher's pages; R1 also goes on from a step
of the first-time setup. Settings
and scores are kept in `~/.local/share/braino` on that computer. Wi-Fi is the
computer's own radio: the Wi-Fi screen scans and joins through the system's
network manager (NetworkManager or wpa_supplicant), so the clock, the
timezone lookup and the update check behave as they do on a board. Nearby
play works over Bluetooth wherever Linux has a Bluetooth controller.

The same build cross-compiles for the **Anbernic RG40XXV**, where
it turns the console into a Braino appliance: it boots straight into Braino
behind a Braino splash. The D-pad moves a selector from button to button and
square to square, and the stick moves a crosshair anywhere on the screen. A is the
tap, B goes Home, L1 and R1 turn pages, and a list scrolls when either the
selector or the crosshair is pushed against its end.

**Braino works out which console it is on, and what each button is for.** The
kernel says which model booted, and each console Braino knows has a few lines
in [host/consoles/](../../host/consoles/) listing the controls on its case. Each
control gets one job, handed out in the order the jobs are missed: moving the
selector and pressing first, then Home, the page buttons, the next tab, Lock
and Mute, and the stick's crosshair. A console with fewer controls loses the
jobs at the end of that list, and a control left over once every job has one
does nothing -- on the RG40XX V that is X, Y and the click of the right
stick. Nothing is lost with a job, because a button is only ever a shortcut:
Home, the padlock, the speaker, the gear, the tabs and the page buttons are
all on the screen, and the D-pad's selector reaches every one.

**The board games play from the D-pad, with or without a stick.** The
squares of every board -- Chess, Go, Sea Battle, Backgammon, Ludo, Mirabble,
Tic-Tac-Toe, Microku, the Elements table and Piano's keys -- are each a stop
for the selector, and A presses the one it is on. Trace, Cursive, Maze, Whack
and Crossword are not played on the RG40XX V: they need a finger on a screen
or a keyboard, so their tiles are dimmed, and pressing one opens the
Compatibility screen (see [The games](02-games.md#the-games)).

When Braino sleeps it switches off the console's backlight, its Wi-Fi
and three of its four cores, and any button wakes it; Wi-Fi
takes a few seconds longer to come back. With **Deep sleep** on, 15 minutes
asleep suspends the whole console, and the power button wakes it. The light ring around the sticks doubles as a battery
gauge, red through orange to green, shown while the charger is in and for a few
seconds after it comes out or a stick is pushed. [host/CLAUDE.md](../../host/CLAUDE.md) explains how it works, how to put it on
a card, and what differs from a board.

The RG40XX V also has a **card image that is nothing but Braino**: no muOS
or any other system underneath, no menu, no login, and no text on the screen
from power-on to the splash. It is built from source with Buildroot --
mainline Linux 7.2 with ROCKNIX's H700 support, U-Boot, and Braino drawing
straight to the panel with no GPU driver -- and is 17 MB to download.
[host/rg40xxv/README.md](../../host/rg40xxv/README.md) explains how to build it and
what is on it.

The **Raspberry Pi Zeros** have card images of the same kind, built from
source the same way: a 32-bit one for the Zero W and Zero WH, and a 64-bit
one for the Zero 2 W. [host/rpizerow/README.md](../../host/rpizerow/README.md) and
[host/rpizero2w/README.md](../../host/rpizero2w/README.md) explain them.

### Diagnostics

Some environments in `platformio.ini` are for the bench and not for players:

| Environment | Board | What it is for |
|---|---|---|
| `bringup`, `bringup_e32r32p` | E32R28T-1, E32R32P | Does the display, the touch and the SD card answer? |
| `batdiag`, `batdiag_e32r32p` | E32R28T-1, E32R32P | Measuring the battery and its gauge against a meter |
| `audiodiag`, `audiodiag_e32r32p` | E32R28T-1, E32R32P | The speaker: a sine, a sweep and every sound of the console |
| `wifidiag` | any ESP32 | The Wi-Fi radio alone, with nothing else running |
| `s3diag` | Freenove FNK0104B | Panel, touch and sound of that board |
| `diag4` | E32R40T | Which bus, driver and backlight pin a 4-inch panel uses |
| `diag32p` | E32R32P | The same probe on the 3.2-inch board's pins |
| `wasmspike`, `wasmspike_e32r40t` | E32R28T-1, E32R40T | Measuring [games from a card](03-how-it-plays.md#games-from-a-card) |
| `qemu` | none | Braino in the emulator, for the automatic tests |
| `qemu_cards` | none | The same, taking games from a card over the cable, for the tests of games that go too deep |

Build one yourself, with the board on USB:

```bash
pio run -e batdiag -t upload
pio device monitor
```

To put Braino back, upload the board's own environment (`pio run -e app -t
upload` for the E32R28T-1). GitHub builds none of these and no release
carries one, except that the tests build `qemu` and `qemu_cards` for
themselves. So a probe
that nobody has built for a while may need a small repair first.

Each environment declares which kind it is with `custom_env_kind`, and
`tools/envs.py` is what every workflow asks:

```bash
python tools/envs.py --product        # Braino!, one environment a board
python tools/envs.py --experimental   # Braino! for a board not offered yet
python tools/envs.py --diagnostic     # the ones for the bench
```

The Wi-Fi probe is built with **no** display, touch or game code:

```bash
pio run -e wifidiag -t upload
```

It scans and prints every network with RSSI, channel and encryption. This is
what proved the radio was fine when the app's scan was returning nothing — the
async `scanNetworks()`/`scanComplete()` pair was silently failing on this board,
while a blocking scan found 58 access points.

The same serial port (115200) is a small console, and a running board answers
it without being reset. One command per line; every reply is one line,
`ok key="value" ...` or `err <code> <message>`:

```
identify      ok v="1" device="R28T-9F3A2C71" board="E32R28T-1" version="…" build="…" …
get           ok v="1" theme="Dark" brightness="80" layout="horizontal" flip="off" sound="on" …
get theme     ok key="theme" value="Dark" values="Dark|Light|Midnight|…"
help          ok commands="identify get set wifi profiles profile-add …"
```

Those are open, and carry only facts about the device — never a player's name,
a score, the Wi-Fi network's name or the MAC. Everything else needs the admin
PIN: after `unlock <PIN>`,

| What | Commands |
|---|---|
| Settings | `set <key> <value>` for every setting the Settings and Wi-Fi screens offer: theme, language, brightness, layout, flip, letters, unplayable (`dimmed` or `hidden`; only where a game is not played), sound, volume, sound_set (not on the ESP32 boards), saver, saver_style, sleep, idle, wakelock, deep_sleep (only where the device can suspend), kiosk (only on Android), light, beacon, nearby, ntp, ntp_hours, timezone |
| Wi-Fi | `wifi "<network>" "<password>"`, `wifi clear` |
| Players | `profiles` (list), `profile-add "<name>"`, `profile-rename <slot> "<name>"`, `profile-remove <slot>`. `err limit`: the storage did not take the change, and the players are who they were |
| Games per player | `games` (every game id), `games <slot>` (which are switched off), `game <slot\|all> <game-id> on\|off`. A game from a card is given only as Profiles gives one. `err unsigned`: Braino has not signed it and this file was never given before; the answer says what the administrator answers for, and adding the word `unsigned` after `on` gives it. `games <slot>` names the player's unsigned ones. `err refused`: the console refuses the game, cannot tell its id from another's, or finds it new while the administrator is not the player using the console. `err limit`: 32 games from cards are given already, or the storage has no room to keep its approval, and nothing is ticked; or, for the profile it names, the storage did not take the change |
| A player's look | `look <slot>` (their theme and saver, or `console`), `look <slot> theme <name>`, `look <slot> saver <key>`, `look <slot> console` (back to the console's). Not for the administrator or Guest, who see the console's |
| A notice | `notice "<words>"` shows the words as a [notice](04-screens.md#notices) for six seconds, to look at one on a panel; `notice ""` takes it down |
| Levels | `level <game-id>` (the level the player in use has reached in that game; 0 if never set), `level <game-id> <1-63>` (put them on that level), `level <game-id>:<track> [<level>]` for a game that keeps more than one, tracks 0-3 |
| Games from a card | In an image with card games: `wasm <name>` opens one for the player using the console -- only a game the launcher would give that player, anything for the administrator, nothing for Guest; a refusal leaves the game that is open as it was, and a game this console does not play opens the page that says why. For a game that player may open, a console that is asleep or shows its saver is woken first, as by a touch, and nothing opens over the lock screen: hold its button, then send it again. Going idle ends the administrator's session, so a console that was the administrator's is Guest's by then: it answers `err hidden` and stays dark until somebody wakes it and picks the administrator again. `wasm stop` goes Home, or ends the game without lighting a console that is asleep or locked. On a bench image only (`env:wasmspike*`, or a PC build with `-DBRAINO_CARD_BENCH=ON`), `wasm log <name>` and `wasm clear <name>` read and delete its measurements and `wasm-put <name> <offset> <hex>` writes part of a game over the cable (`tools/wasm_bench.py` sends a whole one); every other image keeps no log and answers `wasm-put` with `err bench`. `wasm` alone lists the apps folder and needs no PIN |
| Lights | `lights` blinks every light the firmware drives, one at a time and each for four seconds: the status LED's red, green and blue, then the lights of any module clipped on, and last of all every light at rest. The serial log names each step as it starts. `lights <step>` holds one step for twelve seconds, `lights off` stops |

then `lock`. Every change goes through the same code the screens use, with the
same refusals: the admin profile and the player currently in use cannot be
removed, and Nearby needs the beacon. The password is never echoed, and three
wrong PINs lock the console for 30 seconds. `game all <id> off` switches one
game off for every player at once. A level set while that game is open, or
kept to carry on, is where the next game of it starts (the reply says
`applies="next visit"`); the one in progress keeps its own. `saved="0"` is a
level that lasts only until another player takes over, because it is Guest's
or the storage did not take it. Every game can be switched off, and the
setting follows the game rather than its place in the launcher.

`python tools/ESP32_boardUtil.py` uses `identify` to say which board is on
which port. To set up several boards at once, copy
`tools/bench_config.example.json` to `tools/bench_config.json` (gitignored)
and run `python tools/configure_boards.py`.

The main firmware also traces the clock over serial at 115200:

```
[boot] ntp=1 creds=1 tzmin=-360
[time] wifi up, ip=192.168.1.142 rssi=-57
[time] configTzTime US Central (CST6CDT,M3.2.0,M11.1.0)
[time] UDP NTP OK, clock set from pool.ntp.org
[time] SYNCED 2026-08-11 01:00:16 (US Central)
```

---

[&larr; Privacy](06-privacy.md) &middot; [Contents](../../README.md#the-guide) &middot; [Checks and releases &rarr;](08-releases.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
