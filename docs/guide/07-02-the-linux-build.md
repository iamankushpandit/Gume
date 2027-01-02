# Build it yourself, page 2 of 3

[&larr; Back](07-01-at-a-glance.md) &middot; [Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](07-03-diagnostics.md)

<!-- page -->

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
Compatibility screen (see [The games](02-01-what-each-game-is-and-what-it-builds.md#the-games)).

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

<!-- /page -->

---

[&larr; Back](07-01-at-a-glance.md) &middot; [Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](07-03-diagnostics.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
