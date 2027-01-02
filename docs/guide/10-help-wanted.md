# Help wanted

*Chapter 10 of the Braino! guide.* [&larr; The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [New in 5.16 &rarr;](11-whats-new.md)

## Help wanted

**Board ports.** Braino is developed and tested against the E32R28T-1, and
every supported board has been run on hardware (see
[Which board do you have?](01-01-install-it-without-a-toolchain.md#which-board-do-you-have)). The Freenove FNK0104B
ships with three peripherals switched off (see
[Freenove FNK0104B](01-01-install-it-without-a-toolchain.md#freenove-fnk0104b-esp32-s3)); the 4-inch **E32R40T**
has had its panel, backlight and touch confirmed on hardware but ships with four
peripherals not yet characterised (see [E32R40T](01-02-e32r40t.md#e32r40t-4-inch-st7796));
the 3.2-inch **E32R32P** has had its display, touch, battery sense and
radios confirmed on hardware, with the RGB LED order and the battery
divider still unverified (see [E32R32P](01-03-esp32-2432s028-dual-usb.md#e32r32p-32-inch-st7789p3)); and one
dual-USB CYD variant whose colours come out inverted has been verified on
hardware (see
[ESP32-2432S028 dual-USB](01-02-e32r40t.md#esp32-2432s028-dual-usb-inverted-panel)); its
ST7789 twin was written from its owner's report in
[issue 200](https://github.com/iamankushpandit/Gume/issues/200), and its
picture, touch and rotations have been confirmed by them on hardware (see
[ESP32-2432S028 dual-USB, ST7789](01-03-esp32-2432s028-dual-usb.md#esp32-2432s028-dual-usb-st7789-panel)). A board
that is not in that list becomes supported when someone who owns one runs
it -- that report is the single most useful thing you can send, and the
board-port issue form asks for photos of the board and of its screen because
the same name is sold with different glass inside. The CYD
family has many variants whose differences fail silently — backlight on GPIO21 versus GPIO27, GPIO34 as a
battery sense here but a light sensor on the ESP32-2432S028R. A board is now described in two
files and nowhere else: a profile header in `include/boards/` and a
`[board_*]` section in `platformio.ini`. No file under `src/` names a GPIO,
and the panel size the games draw on is derived from the profile rather than
stated.

Not every board can be supported. Braino needs a panel of at least 320×240
in landscape, a touch controller (the only input it has), the backlight on a
GPIO, and 4 MB of flash for the 3.5 MB app; a board missing one of those fails
to compile with a message saying which, rather than flashing into something
unreadable. An SD slot, an RGB LED, a speaker and battery sensing are all
genuinely optional — the firmware does without them.

And a board that *can* be supported has to be flashable from
[the web installer](https://iamankushpandit.github.io/Gume/), not just from a
toolchain: the page derives its board list from the same `[board_*]` sections,
and the checks fail a port that CI does not build. [docs/PORTING.md](../../docs/PORTING.md)
is the checklist, and [AGENTS.md](../../AGENTS.md) covers the hardware reference and
bring-up app a port needs before it ships.

**Cases.** A printable shell for the E32R28T-1 is in
[`cases/`](../../cases/README.md), one folder per board. A case is not required for a
board to be supported — but a builder who has never opened a CAD tool should
not be left with a bare board and a battery taped to the back, so ports are
encouraged to bring one. Print notes and fastener sizes are as valuable as the
mesh.

**Tell us what's wrong with the code.** Bug reports and code critique are
genuinely valuable — please
[open an issue](https://github.com/iamankushpandit/Gume/issues), and if you
can, say how you'd fix it. Hardware assumptions that were never measured are
the most valuable of all.

**Something that needs no hardware at all.** The firmware also builds on a
Linux computer as a test bench (see
[The Linux build](07-02-the-linux-build.md#the-linux-build-the-card-images-and-a-test-bench)), and the pure logic --
courses, chess, Go, Backgammon, Ludo, Mirabble, the synthesiser, the radio
payload and more -- has host tests in [`test/host/`](../../test/host/) that CI runs on every pull
request. More of them are always welcome. The rest of what this firmware does
not do yet is [on the tracker](https://github.com/iamankushpandit/Gume/issues).

**A game of your own.** A [game from a card](03-04-games-from-a-card.md#games-from-a-card) is a small
program in a folder on a microSD card: nothing is added to the firmware and
nothing is flashed. It is written in C against
[`wasm/braino.h`](../../wasm/braino.h); [docs/WASM_SPIKE.md](../../docs/WASM_SPIKE.md)
says how, and [Tap Square](../../wasm/tapsquare/) is one to start from. A tool that
writes one with a free coding model on your own computer,
[`tools/game_maker/`](../../tools/game_maker/README.md), is in this repository and
still being worked on.

**Ideas, written down.** Every idea and future plan discussed for Braino --
agreed or not -- is in [docs/IDEAS.md](../../docs/IDEAS.md), a backlog rather than
a plan. Pick one up, argue with one, or add your own.

Found a security problem instead? Don't open an issue —
[SECURITY.md](../../SECURITY.md) has the private route.

---

[&larr; The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [New in 5.16 &rarr;](11-whats-new.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
