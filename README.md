# Braino!

[![CI](https://github.com/iamankushpandit/Gume/actions/workflows/ci.yml/badge.svg)](https://github.com/iamankushpandit/Gume/actions/workflows/ci.yml)
[![Pages](https://github.com/iamankushpandit/Gume/actions/workflows/pages.yml/badge.svg)](https://github.com/iamankushpandit/Gume/actions/workflows/pages.yml)
[![Flash in browser](https://img.shields.io/badge/flash%20in%20browser-Web%20Serial-6f42c1)](https://iamankushpandit.github.io/Gume/)
[![Version](https://img.shields.io/badge/version-5.17.0--SNAPSHOT-9a6700)](CHANGELOG.md)
[![Games](https://img.shields.io/badge/games-56-2d7d9a)](#the-games)
[![Platforms](https://img.shields.io/badge/runs%20on-ESP32%20boards%20%7C%20Attaky%20Cyber%20Deck%20Plus%20%7C%20Anbernic%20RG40XX%20V%20%7C%20Raspberry%20Pi%20Zero-e25822)](#pick-your-device)
[![Framework](https://img.shields.io/badge/framework-Arduino%20%7C%20PlatformIO-orange)](https://platformio.org/)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599c)](platformio.ini)
[![Flash](https://img.shields.io/badge/flash-98.3%25%20of%203.5%20MB%20app%20partition-yellow)](#build-and-flash)
[![No telemetry](https://img.shields.io/badge/telemetry-none-brightgreen)](#privacy)
[![License: GPL v3](https://img.shields.io/badge/license-GPLv3-blue)](LICENSE)

[![The Braino film: different devices, same console](https://img.youtube.com/vi/wSSd0LfBNXs/maxresdefault.jpg)](https://www.youtube.com/watch?v=wSSd0LfBNXs)

**Set it up:** [on a Raspberry Pi Zero](https://www.youtube.com/watch?v=TH2CZlMC_JU) (a minute and a half) and [on the Anbernic RG40XX V](https://www.youtube.com/watch?v=1CQ-U838KlI) (one minute).

<p align="center">
  <img src="site/assets/devices-lineup5.jpg" width="100%" alt="Braino's four platforms, each on the home screen: an ESP32 board in a pink case, the Attaky Cyber Deck Plus, the Anbernic RG40XX V, and a television with a Raspberry Pi Zero; beside them a dashed outline: more to come">
</p>
<p align="center">
  <img src="site/assets/in-hand-flags.jpg" width="360" alt="A Braino console in a pink printed case on a table, showing the home screen">
</p>

**See it running.**

| [![A one-minute Short of Braino on a board](https://img.youtube.com/vi/uudDh8QGjKI/hqdefault.jpg)](https://www.youtube.com/shorts/uudDh8QGjKI) | [![The six-minute walkthrough](https://img.youtube.com/vi/bESbkhq6tcc/hqdefault.jpg)](https://www.youtube.com/watch?v=bESbkhq6tcc) | [![Hacktuber's showcase](https://img.youtube.com/vi/xvjQwQaIYu8/hqdefault.jpg)](https://www.youtube.com/watch?v=xvjQwQaIYu8&t=14) |
|---|---|---|
| One minute on a board | The six-minute walkthrough | [Hacktuber](https://www.youtube.com/@Hacktuber)'s showcase |

**Discussion is open on Reddit:** [r/vibeesp32](https://www.reddit.com/r/vibeesp32/) —
questions, ideas and feedback, in public, where the next person finds them.

**New in 5.16.**

- **Thirteen new games since 5.14** -- Pencil Math, Sign ABC, Circuits, Word
  Search, Mancala, Mosaic, Mirabble, Vepoly, Spanish, Crossword, Botany, Human Body and Animals -- and the
  launcher lists every game from A to Z, with a rail of letters to jump to and
  a search at the top of it: type a few letters, open the game from what is
  found.
- **Braino on a television.** A Raspberry Pi Zero W, WH or Zero 2 W becomes
  a Braino console on any TV with HDMI: write a card, plug it in. Phones in
  the room are its remotes, with nothing to install, and its buzzers in
  group games.
- **Games from a card.** Most consoles play games somebody else made, from
  a microSD card, with no restart. The administrator sees them first and
  decides who else may play. See [Games from a card](#games-from-a-card).
- **Six languages.** The screens come in English, Spanish, French, Hindi,
  Russian and Brazilian Portuguese, and on the Raspberry Pi, the RG40XX V and Android the games
  do too.
- **The Attaky Cyber Deck Plus is a full product**, installed like any other
  board, and Braino also runs, experimentally, on the Meta Portal+ and a
  Samsung Galaxy Tab A.
- **Updating keeps the players.** An update from the browser, or the RG40XX
  V's new card update, keeps every player, score and level.

- **Every game opens on its own card** -- its icon, name and what it is --
  and **Money counts notes as well as coins, in six currencies**, the player's
  own picked first.
- **Seven screen savers and twenty-five themes**, one of them for players
  who see colour differently, a clock on the lock
  screen, and clocks drawn in lines like the mark. See them moving under
  [Screen saver and sleep](#screen-saver-and-sleep) and [Settings](#settings).

What else is new, what was fixed and what to know before updating is in
[CHANGELOG.md](CHANGELOG.md).

A 56-game learning console for young players. Hand it over and it boots into
learning games and nothing else. One console, on multiple platforms:

## Pick your device

| Device | What it is | How to get Braino on it |
|---|---|---|
| **ESP32 touchscreen boards** | The Cheap Yellow Display family and its relatives, 2.8 to 4 inch, resistive or capacitive touch | [Install from the browser](https://iamankushpandit.github.io/Gume/), no toolchain. See [Which board do you have?](#which-board-do-you-have) |
| **Attaky Cyber Deck Plus** | Attaky's handheld deck on the ESP32-S3 Attaky Core, with a keyboard and a gamepad | [Attaky's firmware store](https://fwstore.attaky.com/en/), or the [browser installer](https://iamankushpandit.github.io/Gume/) from 5.16.0. See [the Attaky Core](docs/boards/Attaky-Core.md) |
| **Anbernic RG40XX V** | A handheld games console; Braino replaces its whole system | A card image that boots straight into Braino, from [the releases page](https://github.com/iamankushpandit/Gume/releases). See [the RG40XX V card](host/rg40xxv/README.md) |
| **Raspberry Pi Zero** | A Zero W, Zero WH or Zero 2 W on a television, with phones in the room as remotes and as buzzers in group games; Braino is the whole card | A card image per board, from [the releases page](https://github.com/iamankushpandit/Gume/releases), and an update that keeps the players. Set up with a TV remote over HDMI-CEC, a USB keyboard, a USB gamepad or a phone. There is a 32-bit image for the Zero W and WH and a 64-bit one for the Zero 2 W. See [A Raspberry Pi Zero, on a television](#a-raspberry-pi-zero-on-a-television) |

Braino also runs on two Android devices, the Meta Portal+ and the Samsung
Galaxy Tab A, as an
[experimental build](https://iamankushpandit.github.io/Gume/android.html)
that is not offered for download.

Everything is baked into the firmware: **no SD card needed, no accounts, no
telemetry, no data collection.** A card is only for [games somebody else
made](#games-from-a-card). Two radios exist and both are narrow by design:

- **Wi-Fi** makes three requests, and none is about the player: the time
  from an NTP server, a public-IP lookup to guess the time zone at each start
  until a zone is picked, and a
  daily check for a newer Braino that says nothing about the device. See
  [The update check](#the-update-check).
- **Bluetooth LE** is **off by default**. Turned on, it broadcasts a device
  name (`Braino-<id>`) and a hardware id. Turn on **Nearby** as well and it also
  broadcasts which game is open and the best score for it — anonymously, with no
  name or profile attached. The device shows you the exact bytes it is
  transmitting either way. See [Privacy](#privacy).

| | |
|---|---|
| Games | 56 |
| Flash | 3,608,525 / 3,670,016 bytes of the app partition (**98.3%**) |
| RAM | 98,780 / 327,680 bytes (**30.1%**) |
| Artwork | 195 country flags and the 26 hands of Sign ABC — about 520 KB (15% of the image) |

Contribution workflow lives in [CONTRIBUTING.md](CONTRIBUTING.md), alongside
a [code of conduct](CODE_OF_CONDUCT.md), a
[security policy](SECURITY.md) and [NOTICE.md](NOTICE.md) on copyright, on
how the project is built, and the one thing a fork is asked to do. What the
firmware does *not* do yet is written down too, as
[open issues](https://github.com/iamankushpandit/Gume/issues).

**Featured in.** Where Braino has been written about, filmed and listed is
kept on the site's [Featured page](https://iamankushpandit.github.io/Gume/featured.html),
each piece with the date it was published, a screenshot taken on a stated
date, that screenshot's SHA-256 and an archived copy, so the record outlives
the page. The data is [`site/featured.json`](site/featured.json).

## Help wanted

**Board ports.** Braino is developed and tested against the E32R28T-1, and
every supported board has been run on hardware (see
[Which board do you have?](#which-board-do-you-have)). The Freenove FNK0104B
ships with three peripherals switched off (see
[Freenove FNK0104B](#freenove-fnk0104b-esp32-s3)); the 4-inch **E32R40T**
has had its panel, backlight and touch confirmed on hardware but ships with four
peripherals not yet characterised (see [E32R40T](#e32r40t-4-inch-st7796));
the 3.2-inch **E32R32P** has had its display, touch, battery sense and
radios confirmed on hardware, with the RGB LED order and the battery
divider still unverified (see [E32R32P](#e32r32p-32-inch-st7789p3)); and one
dual-USB CYD variant whose colours come out inverted has been verified on
hardware (see
[ESP32-2432S028 dual-USB](#esp32-2432s028-dual-usb-inverted-panel)); its
ST7789 twin was written from its owner's report in
[issue 200](https://github.com/iamankushpandit/Gume/issues/200), and its
picture, touch and rotations have been confirmed by them on hardware (see
[ESP32-2432S028 dual-USB, ST7789](#esp32-2432s028-dual-usb-st7789-panel)). A board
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
and the checks fail a port that CI does not build. [docs/PORTING.md](docs/PORTING.md)
is the checklist, and [AGENTS.md](AGENTS.md) covers the hardware reference and
bring-up app a port needs before it ships.

**Cases.** A printable shell for the E32R28T-1 is in
[`cases/`](cases/README.md), one folder per board. A case is not required for a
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
[The Linux build](#the-linux-build-the-card-images-and-a-test-bench)), and the pure logic --
courses, chess, Go, Backgammon, Ludo, Mirabble, the synthesiser, the radio
payload and more -- has host tests in [`test/host/`](test/host/) that CI runs on every pull
request. More of them are always welcome. The rest of what this firmware does
not do yet is [on the tracker](https://github.com/iamankushpandit/Gume/issues).

**A game of your own.** A [game from a card](#games-from-a-card) is a small
program in a folder on a microSD card: nothing is added to the firmware and
nothing is flashed. It is written in C against
[`wasm/braino.h`](wasm/braino.h); [docs/WASM_SPIKE.md](docs/WASM_SPIKE.md)
says how, and [Tap Square](wasm/tapsquare/) is one to start from. A tool that
writes one with a free coding model on your own computer,
[`tools/game_maker/`](tools/game_maker/README.md), is in this repository and
still being worked on.

**Ideas, written down.** Every idea and future plan discussed for Braino --
agreed or not -- is in [docs/IDEAS.md](docs/IDEAS.md), a backlog rather than
a plan. Pick one up, argue with one, or add your own.

Found a security problem instead? Don't open an issue —
[SECURITY.md](SECURITY.md) has the private route.

**Finding a game.** The launcher lists the games A to Z, and a rail of
letters runs down its right-hand side, the way a phone's contacts do: press a
letter, or run a finger down the rail, and the launcher turns to the games
that start with it. The letters come from the games themselves, so a new game
adds its own. The last stop, a small computer, opens About, Settings, Wi-Fi,
Nearby and the other system screens, which sit after the games on a page of
their own. On the Attaky Core and the Anbernic the arrow keys reach every
letter like any other button. Where the letters are more in the way than
useful -- a small touch panel -- **Settings → Device → Letter search**
switches them off: the tiles take their width, and the search moves to a magnifier at the
start of the header's controls. A new Attaky Core starts with them off,
because it has a small screen and a keyboard to search with. The writing on the tiles is one size in
portrait and landscape alike, chosen so that every name fits both ways.

**Changing player.** The button at the top of the home screen has the name of
whoever is playing. Press it for the list of players. The whole name is always
in it, on every panel.

<p align="center">
  <img src="docs/screens/launcher-wide.png" width="420" alt="Home screen, Wide layout">
  <img src="docs/screens/launcher-tall.png" width="315" alt="Home screen, Tall layout">
</p>

## Install it without a toolchain

**<https://iamankushpandit.github.io/Gume/>** flashes the board from a browser
over Web Serial — pick the board and the firmware, plug the device into USB, and
press the button. Nothing to install; desktop Chrome, Edge or Opera only, since
Firefox and Safari do not implement Web Serial.

The picker offers one image per board, and you have to choose the one that
matches yours: two boards sold under the same name can carry different display
controllers, and the wrong image gives inverted colours, dead touch or a blank
screen rather than an error.

### Which board do you have?

Seven boards are supported. Six have run on hardware -- the Attaky Core
most recently, on a Cyber Deck Plus; its page says what is still unchecked on
it -- and the seventh, the ST7789 dual-USB CYD, is being confirmed by its
owner. Tell them apart by screen size, touch type and USB ports:

| Screen | Touch | USB | Board | Pick in the installer | Vendor page |
|---|---|---|---|---|---|
| 4-inch | resistive | one USB-C | E32R40T | [E32R40T](#e32r40t-4-inch-st7796) | [LCDWIKI 4.0inch ESP32-32E](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display) |
| 3.2-inch | resistive | one USB-C | E32R32P | [E32R32P](#e32r32p-32-inch-st7789p3) | [LCDWIKI 3.2inch ESP32-32E](https://www.lcdwiki.com/3.2inch_ESP32-32E_Display) |
| 2.8-inch | capacitive | one USB-C | Freenove FNK0104B, also sold as LCDWIKI ES3C28P | [FNK0104B](#freenove-fnk0104b-esp32-s3) | [LCDWIKI 2.8inch ESP32-S3](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display), [Freenove](https://store.freenove.com/products/fnk0104) |
| 2.8-inch | resistive | one USB-C | E32R28T-1 (LCDWIKI E32R28T) | [E32R28T-1](BOARD_E32R28T-1.md) | [LCDWIKI 2.8inch ESP32-32E](https://www.lcdwiki.com/2.8inch_ESP32-32E_Display) |
| 2.8-inch | resistive | USB-C **and** micro-USB | ESP32-2432S028, inverted panel -- **no battery; run it from USB power** | [ESP32-2432S028 dual-USB](#esp32-2432s028-dual-usb-inverted-panel) | none found |
| 2.0-inch | capacitive | one USB-C | Attaky Core 1.0, in the Cyber Deck Plus -- installed from [Attaky's firmware store](https://fwstore.attaky.com/en/), or from this installer | [Attaky Core](docs/boards/Attaky-Core.md) | [Attaky manual](https://manuals.attaky.com/docs/complete-builds/cyber/deck-plus) |
| 2.8-inch | resistive | USB-C **and** micro-USB | ESP32-2432S028, ST7789 panel (the CYD2USB) -- **no battery; run it from USB power** | [ESP32-2432S028 dual-USB, ST7789](#esp32-2432s028-dual-usb-st7789-panel) | [witnessmenow CYD2USB](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/tree/main/DisplayConfig/CYD2USB) |

Every board has its own page in [docs/boards/](docs/boards/): how to
recognise it, what has been checked on it, its sources, and a pin table and
diagram generated from the firmware itself.

The three 2.8-inch resistive boards look alike; the second USB socket is the
difference -- and so is power. The two dual-USB boards are told apart only by
the screen: flash the ST7789 image first, and if every colour is wrong you
have the inverted ILI9341 glass. The dual-USB board has **no battery hardware**
the firmware can use: no battery sense line, so no battery badge and no
low-battery warning. Run it from USB: a wall adapter, a computer, or a USB
power bank for a portable console (for example
[this 5,000 mAh bank](https://www.walmart.com/ip/5K-PWR-BNK/14769668232) -- a suggestion,
not something we have tested with this board). The capacitive board is the same design under two brands: the
LCDWIKI ES3C28P's published pins match the Freenove FNK0104B profile pin for
pin -- display, touch, audio and battery -- so the one image runs both. If your board is not in this table, it is not supported -- a
different image is likely to give a blank or wrongly coloured screen.

### Freenove FNK0104B (ESP32-S3)

**The Freenove FNK0104B** is a 2.8-inch ESP32-S3 board with the same ILI9341
240×320 panel, an **FT6336U capacitive** touch controller, 16 MB flash and
8 MB PSRAM. It is flashable from the web installer and every game the ESP32
boards carry works on it. It was brought up on real hardware rather than
from a published pin map: display, backlight, touch at all four rotations,
battery sense and the audio path were each confirmed on a device.

Its USB-C is on a short edge, so unlike the other boards no landscape rotation
puts the socket at the bottom — Braino uses rotation 3, which puts the cable on
the left.

**Sound works**, and it is the whole of the [sound vocabulary](#sound) —
including the spoken "Let's play Braino!" at boot. This is the one board that
plays it through a codec, the ES8311, rather than the ESP32's built-in DAC,
and its volume is capped at 85%.

**The status light and the card slot are new in 5.17, and neither has been
tried on this board yet.** The light is one WS2812 pixel on GPIO42, which most
other boards do with three pins. It flashes green and red with the beeps and
follows the rally in the screen saver, a quarter as bright as the pixel can go.

The microSD slot is wired for SDMMC, and Braino reads it over SPI on the same
contacts (CS 47, MOSI 40, MISO 39, SCLK 38), which is meant to let the board
take [games from a card](#games-from-a-card) like the others.

The battery **percentage** is correct. The firmware no longer shows a
charging state on any board, so the old question of whether this board's
charger fooled the inference ([#74](https://github.com/iamankushpandit/Gume/issues/74))
no longer arises. Partition sizing on the 16 MB part and a first-frame time worth checking are
tracked in [#75](https://github.com/iamankushpandit/Gume/issues/75).

`pio run -e s3diag` is a standalone bring-up probe for this board: panel,
rotation, I²C scan, live touch, battery, and the full audio path including a
record-and-playback microphone test.

### E32R40T (4-inch ST7796)

**The E32R40T** is the 4-inch board, and it is here for a reason the other
ports are not: a physically bigger, plainer screen for players who need one.
Braino stretches the games onto it rather than leaving them small in a corner
— playable games draw through `Ui::ScaledRenderer`, which maps the fixed
320×240 game canvas onto the panel's 480×320 and renders text at double glyph
scale, so text gains on its boxes rather than merely keeping pace.

It is the same reference PCB family as the E32R28T-1 and shares its display bus
exactly — MISO 12, MOSI 13, SCLK 14, CS 15, DC 2, HSPI at 40 MHz. **One pin
differs, and it is the one that fails silently: the backlight is GPIO27, not
GPIO21.** With the wrong value the panel is black while Wi-Fi, BLE, NVS and the
screen saver all run perfectly, so the serial log looks healthy and it reads as
a dead screen. Both values were measured rather than assumed — 21 was confirmed
dark from a clean reset — and `BoardConfig.h` static_asserts the profile
against `TFT_BL` so they cannot drift apart again.

Touch is an XPT2046 **sharing the display's SPI bus** with its own CS on
GPIO33, driven through TFT_eSPI's touch extension rather than a bit-banged bus
of its own. Its IRQ on GPIO36 is wired but **unusable** — an input-only pin
with no internal pull and no external pull-up fitted, so it floats low and
reports a permanent false pen-down. The profile says so (`irqUsable`) and the
firmware gates on pressure alone, which is clean here: idle noise reads 10–20
and a real press 2000+.

The microSD slot is on the 2.8-inch board's pins (CS 5, MOSI 23, MISO 19,
SCLK 18), so the board takes [games from a card](#games-from-a-card).

**Sound is on.** The vendor schematic runs GPIO26 — ESP32 DAC channel 2 —
into an onboard 8002-series amplifier whose shutdown input is IO4, active low.
That pin is why the speaker was once silent with the DAC driving it correctly:
an inherited profile declared IO4 as the green LED, so switching that "LED"
off on every boot held the amplifier in shutdown. The volume ceiling of 75% is
inherited from the 2.8-inch board and has not yet been set by listening on this
one.

**The status light** is on the pins the maker's table gives, red 22, green 16
and blue 17, since 5.17; no board has confirmed them with the console's
`lights` command yet.

**Battery sense on GPIO34 is inherited from the E32R28T-1 rather than measured
here.** The display bus turning out identical pin for pin makes that evidence
rather than hope — and "plausibly" is still exactly the reasoning that produced a backlight pin nobody had
checked. A wrong battery pin reports a percentage that is fiction and looks
entirely plausible. If you own one and can check the battery badge against a
meter, that is the most useful thing you can send.

`pio run -e diag4` is the standalone bring-up probe for this board: panel
identity over SPI, a backlight sweep, geometry and colour, rotation, both touch
wirings, ADC candidates, and a Wi-Fi/BLE coexistence test.

### ESP32-2432S028 dual-USB (inverted panel)

**If your 2.8-inch CYD draws everything perfectly but every colour is wrong,
this is your build.** Flash `app_esp32_2432s028_inv`.

The 2.8-inch "cheap yellow display" ships with several different
combinations of panel and backlight behind the same silkscreen, and you cannot
tell them apart by looking. This firmware supports exactly one of them, the
dual-USB board with an ILI9341 panel wanting runtime inversion and its
backlight on GPIO21 (`esp32-2432s028-inv.h`), because that is the one that has
been run on hardware -- plus, since 5.14.0, the same board with ST7789 glass
(see the next section). Other CYD variants -- the micro-USB ESP32-2432S028R
-- are not supported.

The symptom that identifies this one is specific and easy to misread: the board
comes up with the backlight on, touch working, the layout correct and a
completely clean serial log — and **every** colour channel inverted. The dark
theme draws white, green draws purple, blue draws salmon. It reads as a theme
bug rather than a wrong board.

Two things are worth knowing if you are porting another variant:

- **A wrong backlight pin gives you a dark panel and a healthy log.** Wi-Fi,
  BLE, NVS, touch and the screen saver all run perfectly. It reads as a dead
  board. The other dual-USB profile has its backlight on GPIO27; on this one
  GPIO27 gives nothing and GPIO21 lights it.
- **TFT_eSPI's `TFT_INVERT_COLORS` will not fix inverted colours on an ILI9341
  build.** That macro is read *only* by its ST7789 and ST7735 init sequences,
  so on an ILI9341 build it is silently inert — it was tried twice here and
  looked like the flag being ignored. The board profile carries
  `invertColours`, which `Board::begin()` turns into a runtime
  `invertDisplay()` and which works under any driver.

Confirmed on hardware: panel, colour inversion, backlight, touch, rotation,
flash size, and **no battery sense**: with a pack and USB connected, GPIO34
read a steady 0.21 V where a battery behind a 2:1 divider would read about
2 V. On a CYD that pin is the light sensor. So this board shows **no battery
badge, no low-battery warning and no battery rows in System Info**, and it
should be run from USB power -- a wall adapter, a computer, or a power bank
(for example [this 5,000 mAh one](https://www.walmart.com/ip/5K-PWR-BNK/14769668232), a
suggestion we have not tested with this board). Until 5.10.0 the battery and
the RGB LED were copied from the E32R28T-1, and the gauge read a light level
as a charge. The RGB LED now follows the published CYD pin map (red IO4,
green IO16, blue IO17). Inherited and not exercised: the SD card. **Sound** comes from GPIO26 into the onboard SC8002B
amplifier and the JST 1.25 speaker connector. Its touch clock is GPIO25, the
other DAC pad -- the conflict that made 5.5.1 switch sound off on the 2.8-inch
boards -- so the firmware hands GPIO25 back to touch once audio is up.

### ESP32-2432S028 dual-USB (ST7789 panel)

**If your dual-USB 2.8-inch CYD draws correctly under the inverted-panel build
but the colours are washed out -- flat rather than vivid -- this is your
build.** Flash `app_esp32_2432s028_st7789`. The community calls this board the
CYD2USB.

It is the same PCB as the inverted-panel board above, sold under the same
listings, and nothing on it says which glass is inside: the owner who reported
it in [issue 200](https://github.com/iamankushpandit/Gume/issues/200) and
another owner in the same thread had the two controllers from the same
supplier. The profile (`esp32-2432s028-st7789.h`) is the inverted profile
with the display told the ST7789 sequence in BGR order with inversion off --
witnessmenow's `CYD2USB` setup, which is what the reporter runs the board
with. Only the display's own settings differ. Every pin
is the inverted board's, including the backlight on GPIO21, and so is
everything measured there: no battery sense, DAC audio on GPIO26, the RGB
LED order.

**Checked on hardware by the reporter, and by the maintainer on a board with
the same glass.** Each build was handed to the reporter from the pull
request's CI run, which attaches every product image to the run for exactly
this. Touch and all four rotations are right. Three builds drew every colour as its opposite: the display library
turns inversion on by itself for this controller, and none of the three
turned it off again. The fourth does, and shows the right colours on both
boards.

### E32R32P (3.2-inch ST7789P3)

**The E32R32P** is the 3.2-inch board of the same LCDWIKI family, and it is the
first port whose display, touch, battery sense and radios were all confirmed on
hardware before the profile was written. It follows the **4-inch** board's
wiring rather than the 2.8-inch one on the fact that matters most: touch is an
XPT2046 **sharing the display's SPI bus** with its own CS on GPIO33, not a
separate bit-banged bus. Its IRQ on GPIO36 is unusable for the same reason as
on the 4-inch board, so the firmware gates on pressure alone -- measured idle
noise is 12-18 against a threshold of 350.

**The panel is BGR, and it does not want inversion.** Both were measured with
the probe's pattern page: with the driver default the red block drew blue, blue
drew red, green stayed green and yellow drew cyan -- red and blue exchanged
with green untouched -- while the black background stayed black, which rules
inversion out. This matters because the board arrives looking like it nearly
works under a 2.8-inch firmware: flashed with the ESP32-2432S028Rv3 profile it
draws a perfectly stable picture in wrong colours and has completely dead
touch, which is easy to read as a broken board rather than a wrong profile.

Everything else is vendor-documented in the LCDWIKI pin table and cross-checked
here: backlight GPIO27 active high, battery sense GPIO34 behind a 2:1 divider
(measured 1910 mV at the pin), the SD slot on 5/23/18/19, and the RGB LED on
IO22/IO16/IO17. Like the rest of the family it **cannot detect a missing
battery** -- attaching the pack moved the reading by 11 mV.

**Audio is wired and enabled on this board**, which makes it the first CYD
variant here with sound. GPIO26 is DAC channel 2 feeding an onboard amplifier
whose shutdown input is IO4, active low. Two things that have each cost a
release cannot happen here: the 5.5.0 DAC-versus-touch-clock collision needs
GPIO25, and this board's touch clock is GPIO14; and the amplifier cannot be
held in shutdown by the LED driver, because IO4 is not also an LED channel here
(green is IO16). `maxVolume` is still inherited at 75 and wants confirming by
ear.

Two things remain unverified and are flagged in the profile: the RGB LED
channel order -- a vendor pin table has already been wrong about exactly that
field on the E32R28T-1 -- and the battery divider ratio against a meter.

`pio run -e diag32p` is the standalone bring-up probe for this board. It builds
the same `src/diag4.cpp` as the 4-inch probe rather than a fourth copy, pointed
at this board's pins.

**The E32R28T-1 / ESP32-32E** 2.8-inch resistive-touch board is the one this
firmware is developed and tested against — use
[this Amazon board](https://www.amazon.com/dp/B0D92C9MMH?ref=ppx_yo2ov_dt_b_fed_asin_title&th=1).
Every board offered but one has been flashed and run on hardware: the
E32R28T-1, the dual-USB ESP32-2432S028 with the inverted panel, the E32R32P,
the E32R40T and the Freenove FNK0104B; the dual-USB ESP32-2432S028 with the
ST7789 panel is being confirmed by its owner. Other ESP32 boards may accept a binary, but their
display and touch pins will not match.

The site also has an **Experimental** page, `experimental.html`, for a build
that is not a release: when a board port or a fix needs somebody holding a
particular board to test it, the maintainer lists the pull request's CI run
in `site/experimental.json`, the Pages workflow downloads that run's image,
and the page offers it with the same flash button, what it is, which issue
asked for it and what to look at. The bytes are the ones CI built, never a
rebuild. The console never offers to update to one.

That page is generated by `tools/gen_site.py` and published by
`.github/workflows/pages.yml`, which builds every product environment in
`platformio.ini` and puts the real binaries behind the button: at the end of
a release, and on a push to `main` once every release of that version is out.
The page derives its version, game list and blurbs from the firmware for the same reason
the About app does — see [Layout of the code](#layout-of-the-code).

Flashing replaces the firmware and leaves NVS alone; *erasing* throws away the
touch calibration, the profiles, the scores and the mastery data.

### A Raspberry Pi Zero, on a television

A Zero W or Zero WH takes the 32-bit image, `braino-rpizerow.img.gz`, a Zero 2 W
the 64-bit one, `braino-rpizero2w.img.gz`, from the `card-rpi-v<version>` release; the
[Install tab](https://iamankushpandit.github.io/Gume/#flash-pi) has the
commands. The Pi has no buttons and no screen of its own, so besides a
microSD card of 1 GB or more, a television with HDMI and a power supply,
**it needs something to press with**:

- **To set it up**, one of: the **television's remote**, if the television
  passes its keys on over HDMI-CEC (not every one does); a **USB keyboard**;
  or a **USB gamepad**. A keyboard or gamepad goes in the port marked USB,
  not PWR, through a micro-USB OTG adapter. The first-time setup and joining
  Wi-Fi are done with it. Each screen comes up with the selector already on
  the button that goes on, so going on is OK.
- **To play**, the same, or **a phone on the same Wi-Fi network** as the
  console, with nothing to install: it scans the code the television shows
  and is the buzzer in group games, and a remote as well once the four digits
  beside that code are typed into it. With no Wi-Fi network saved, the
  console makes one of its own and the code joins the phone to it, so a phone
  can set the console up too. The code is on the
  television from the start, until a phone has used it or something else is
  pressed, and the console stays awake for it for up to half an hour. Then
  it goes to sleep like any console nobody is using: with only a phone to
  press with, turn it off and on to see the code again.
- Bluetooth gamepads are not supported yet.

**Updating keeps the players.** Writing the card image again replaces
everything on the card: the players, their scores and levels, the settings
and the Wi-Fi network. A card that already has Braino takes the update
instead, from the same release: `braino-rpizerow-update.zip` or
`braino-rpizero2w-update.zip`, with its `.sha256`. It holds the card's boot
partition and its system partition, byte for byte, and replaces only those;
the third partition, `BRAINODATA`, where everything the players have is
kept, is not written. On Windows, download `Update-Braino-Card.cmd` from the
same release and double-click it: it asks for administrator rights, shows the
cards in the PC with a number beside yours, downloads the update for that
board and asks before it writes. The PC's own disks are never listed. It
checks the update against its checksum, refuses a card that is not a Braino Pi
card or is the other board's, and reads `BRAINODATA` before and after to show
it did not change. The same file updates an RG40XX V's card. If Windows blocks
it, press *More info*, then *Run anyway*; or right-click the file, choose
*Properties*, tick *Unblock* and press OK. On Linux and macOS the two parts
are written to the card's first and
second partitions with `dd`. Changes made by hand to `config.txt` on the
boot partition are replaced too.

How the card is built, what each control does, what to check at the first
start and what has been tried on a board are in
[host/rpizero2w/README.md](host/rpizero2w/README.md) for the Zero 2 W, and
[host/rpizerow/README.md](host/rpizerow/README.md) for what differs on the
Zero W and Zero WH.

---

> **About the images in this README.** These are **rendered mock-ups**, not
> device photos. They are redrawn on a PC by `tools/gen_screens.py` using the
> exact rectangles, fonts and colours from the C++ source, so the layout is
> accurate. The flag and outline artwork *is* the real pixel data, decoded from
> the generated arrays the device draws from. True screenshots aren't possible
> because the target board doesn't wire the panel's MISO line for read-back.

---

## The games

Every game can be hidden from a player's launcher
in **Profiles → the player's pencil → Games**, so you can pare the list down to what one player
needs without touching anyone else's. Only the admin can change it.

**A console plays only the games its own controls play well, and says so
about the rest.** Every game can be reached with a d-pad, but tracing a
letter with a stick, or catching a mole by remote, is a game a player gives
up on. So a game says what it needs, a console says what it gives, and a
game a console does not play keeps its tile, dimmed to black, white and grey
with no colour left in it. Pressing it opens the
**Compatibility** screen: a table with what the game needs in one column and
whether this console has it in the other, a tick or a cross beside each Yes or
No, and under it the kinds of console that do play it. The administrator can
hide those games instead: **Settings → Device → Unplayable games** goes from
*Dimmed* to *Hidden*, and they leave the home screen, its letters and its
search, games from a card among them. The players' lists of games stay as they
were, and a console that plays every game has no such button.

| Game | Needs | Not played on |
|---|---|---|
| **Trace**, **Cursive** | a finger to draw | the RG40XX V |
| **Maze** | a finger to drag | the RG40XX V, the Raspberry Pi on a TV |
| **Whack** | quick taps anywhere on the screen | the RG40XX V, the Raspberry Pi on a TV |
| **Crossword** | typing | the RG40XX V |
| **State Flags**, **State Maps** | room for their flags and outlines | the ESP32 boards and the Attaky deck, which leave them out |
| **Mix Bag** | room for its questions | the ESP32 boards and the Attaky deck, which leave it out |
| **Body Systems** | room for its questions and drawings | the ESP32 boards and the Attaky deck, which leave it out |
| **Likho** | room for its letters | the ESP32 boards and the Attaky deck, which leave it out |

A game also says whether it needs a colour screen (Color Mix, Shapes, Flags,
State Flags, Mosaic, Ludo, Cinnamon) or a fast one (Trace, Cursive, Likho,
Maze, Whack, Cinnamon, Piano). Every console today has both. Odd One does not need
colour: where its odd card differs only by colour, it has a hole in its middle
as well, drawn on a screen without colour and in the Colour-safe theme.

On a Raspberry Pi the phone is the controller, and its touch pad draws and
its keyboard types, so Trace, Cursive and Crossword stay. Tablets and the
PC build have a touchscreen or a mouse and play every game. The ESP32
boards, the Attaky Core among them, have a touchscreen too and dim none, but
their image leaves five games out.

**Why the ESP32 boards come without five of the games.** An ESP32
board has 4 MB of flash, and Braino's part of it is 3.5 MB. The 53 games of 5.16,
their maps, flags and word lists, five languages and the two radios filled
99.6% of that, so nothing new fitted beside them. Running games from a card
needs a small program of its own on the board, about 81 KB, and the only way
to find that room is for the board's image to carry fewer built-in games. So
the ESP32 images leave out **State Flags** and **State Maps**, whose
fifty flags and fifty outlines are about 300 KB between them. With them out
and the card-game program in, the image is 98.3% of its space. All five games are still listed on those boards:
the tile is dimmed, and pressing it opens the Compatibility screen, which
says the game is not on this console, that it was removed to optimize it, and
which consoles it is now available on. US States, the third of the set, stays
on every board.

**Mix Bag**, **Body Systems** and **Likho** are the other three. They came after them, and a
new game is made for the consoles where memory is not an issue, so the room that
is left on a board stays for what every player there uses. None of the five is
gone: they are in the image of the Raspberry Pi, the RG40XX V, the Android tablets
and the PC build.

### Numbers and early maths

| Game | What it is | What it builds |
|---|---|---|
| **Counting** | "How many objects?" — tap the matching number, over seven levels: to five in a row, to ten on a ten-frame, scattered with no pattern (none at all included), to twenty in two rows of ten, one more and one less, tens and ones to 99 with rods of ten, and counting in twos, fives and tens | One-to-one correspondence first — counting means one number for each object — then seeing five and ten at a glance, place value and skip counting, which adding and the times tables are built on. Each player's level is kept between visits and moves up or down with their answers. Every question of a level comes up before any repeats, and one answered wrong comes back a few questions later |
| **Fingers** | Numbers to ten on two hands, over six levels: one hand, raised in order from the thumb; a whole hand and some more; any fingers; how many are down; both hands added together; and changing a number already shown (*"Make it 4"*). Each level asks *"How many fingers?"* and the player taps the number, or *"Show me 7 fingers"* and the player raises them and taps Done | Counting on hands in **both** directions — recognising a quantity and producing one — then five as a whole hand, the partners of ten, adding on two hands and counting on and back. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and showing a number ends on Done, so tapping fingers without counting can be wrong |
| **Shape Arith** | Adding and taking away with shapes the player can count, over eight levels: adding to five, taking away within five, the same within ten in rows of five, zero (adding nothing, taking nothing, taking everything), how many more fill a frame of five to ten, adding past ten and taking away back past ten. A second group arrives a shape at a time; a group taken away blinks, goes, and stays in view beside what is left | Makes adding and taking away concrete before they are written: joining two groups and removing one, with every answer there to be counted, through zero and the step across ten that Math then asks with numerals only. Each player's level is kept between visits and moves up or down with their answers. Every question of a level comes up before any repeats, one answered wrong comes back a few questions later, and the wrong buttons are the mistakes players really make, such as counting the shapes taken away instead of the ones left |
| **Number Line** | A frog hops along a number line, over nine levels: first the player watches the hops and reads where it landed; from then on the question comes first and the frog checks the answer. Adding and taking away within ten, how many hops from one mark to another (*3 + ? = 8*), crossing ten in two hops — to ten, then the rest — hops of ten to a hundred, which ten a number is nearest, equal hops from zero, and the line below zero | Turns addition and subtraction into *movement* — the mental model behind mental arithmetic — then the strategies built on it: bridging through ten, counting in tens, rounding, skip counting and negative numbers. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong buttons are the mistakes the line invites, such as counting the starting mark as the first hop |
| **Math** | "Tap the answer" — adding and taking away in twelve levels, numerals only: sums to ten, number bonds (4 + ? = 10), crossing ten, tens and ones, carrying, borrowing, three-digit sums and two-digit missing numbers (? + 38 = 75). From level 4 about a third of the questions arrive as **word problems**: "Nia has 21 shells and gives 8 away. How many are left?" | Quick, sure recall of the adding and taking-away facts, then carrying, borrowing and finding a missing number, and working out which sum a sentence is asking for. Each player's level is kept: it goes up with steady right answers and quietly back down after repeated misses. On the first five levels every question comes up before any repeats and a missed one comes back a few questions later, and the wrong buttons are the mistakes players really make, such as forgetting to carry |
| **Multiply** | "Tap the product" — the times tables in teaching order, twelve levels: twos, fives and tens; threes and fours; 0 and 1; sixes and eights; sevens and nines; elevens and twelves; all of them mixed. Then missing numbers (? x 7 = 56) and division as the same facts backwards, up to 144 ÷ 12 | Fluent recall of the multiplication facts, then the link between multiplying and dividing. Each player's level is kept and goes up or down with their answers, every fact in a level comes up before any repeats, and a missed one comes back a few questions later. The wrong buttons are the neighbouring facts, such as 49 offered for 7 x 8 |
| **Fractions** | Twelve levels, from pies to written sums: name a pie and find the pie for a fraction, in halves and quarters, then thirds, then fifths, sixths and eighths; which of two is bigger — one piece each, the same bottom number, the same top number; equal fractions (*6/8 is 3/4*); comparing any two, with pies and then without; a fraction of a number (*3/4 of 12*); adding and taking away with the same bottom number; and more than one whole (*7/4 = 1 3/4*) | Connects the written fraction to the amount it represents, then the reasoning that comes after: that a bigger bottom number means a smaller piece, that two fractions can be the same amount, and how fractions add. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong answers are the misreadings players make — the empty slices counted, the bottom numbers added (*3/8 + 2/8 = 5/16*) — never a second right answer |
| **Money** | Coins and notes in the money the player uses -- the US dollar, the euro, the Japanese yen, the British pound, the Chinese yuan or the Indian rupee, picked the first time and changed from the chip at the top -- every coin and note in the colour it has in circulation. Eight levels in each: the smallest coins; more coins, and making an amount from a tray; all the coins, and which of two piles is worth more; notes; change in round steps; change exactly; making an amount with the fewest coins and notes; and change from two prices at the shop | Coin and note values and everyday arithmetic in the player's own money -- and that more pieces is not more money, which the piles are built to show. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong amounts are the slips players make: a piece missed or counted twice, every piece counted as the smallest, the price given back as the change |
| **Percent** | Ten levels on a circle and then off it: read and shade quarters, tens and fives (from fives on the shaded amount is not printed, so the circle is what is read); fractions as percents (*3/4 = 75%*); 50% and 10% of a number, then 25% and 75%, then any ten percent, then the fives; what percent one number is of another; and adding or taking a percent off | Percentage as a portion of a whole, before it is an algorithm, then the arithmetic built on it. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, every answer is a whole number, and the wrong answers are the mistakes players make — the top of a fraction taken as the percent, the part left over, the other direction |
| **Sorting** | "Tap smallest to largest" (or the reverse), over ten levels: three small numbers, to twenty, both ways round, two digits, look-alikes (*36* and *63*), three digits made of the same three digits, below zero, decimals (*0.45* is less than *0.5*), fractions, and decimals and fractions together | Ordering and magnitude comparison, then place value, negative numbers and the size of a decimal or a fraction. Each player's level is kept between visits and moves on a board sorted with no wrong tap, and from level 3 the direction is chosen at random, never three boards the same way |
| **Roman** | Roman numerals, both ways round: read one, or write a number as one. The symbol key and the rule for the level stay on the screen, and every answer is followed by the number taken apart — `XIV = X + IV = 10 + 4`. The wrong answers are the real mistakes: reading XIV as 10 + 1 + 5, or writing 4 as IIII | Place value in a system that has none, and the habit of checking a smaller symbol before a bigger one. Eight levels, one sign at a time — I V X, tens, L, C, D, M — then the whole notation, with small numbers still coming back, and last, spotting the numeral written wrongly (*IC* for 99, *XXXX* for 40). Each player's level is kept between visits and moves up or down with their answers, and numbers with a 4 or a 9, the subtractive pairs, come up more often |
| **Pencil Math** | Adding, taking away, times and dividing worked out on **squared paper**, one digit to a box, the way they are in an exercise book. Every step of the method is a box of its own and is checked before the sum goes on: the 1 carried over the tens, the digit a borrow leaves behind (struck through, with the new one written over it, and a 0 crossed on the way becoming 9), the 0 under the ones before multiplying by the tens, and in short division what is left over, carried into the corner of the next box. The box waiting for a digit blinks, with a caret, so there is never a question of where the next number goes. A shorter number gets 0s in front, in a muted ink (8 + 6 is 08 + 06), so the column a carry goes into is an ordinary column, 0 + 0 + the carried 1; a carry flashes in the box it goes into, a borrowed ten flashes into place, and writing the 1 of 14 where the 4 goes is explained, not marked wrong. A wrong digit shows in red and may be tried again; a second miss writes it in with the working. A sum earns a star only if every box went in right first time. Plays upright as well as on its side | The written methods themselves, not just the answers. Four tracks, each from one digit: six levels of adding, seven each of taking away, times (to long multiplication, three digits by two) and dividing (to four digits, remainders and a 0 in the answer). The first three levels of each are taught: a sum is worked through first, box by box, with the boxes each step comes from lit, and the question for every box stays on the screen. From level four the player works every box unprompted and can ask for a hint. Each player's level in each track is kept between visits |

### World knowledge

| Game | What it is | What it builds |
|---|---|---|
| **Flags** | A real flag, name the country. Correct answers unlock a **capital-city bonus**. Nine levels: the famous flags, the well known, then Europe, the Americas, Asia, Oceania and Africa one at a time with every wrong answer from the same continent, the whole world, and last the whole world with every wrong answer from the flag's own continent | 195 flags with a genuine reward loop; capitals arrive as a bonus rather than a chore. Each player's level is kept between visits and moves up or down with their answers, every flag of a level comes up before any repeats, a missed flag comes back a few flags later, and flags that cannot be told apart at this size (Indonesia and Monaco, Chad and Romania) are never offered against each other |
| **US States** | Name the state, then its capital, over eight levels: the nine famous states' capitals, the same nine the other way round, the next eighteen, those twenty-seven both ways, the last twenty-three, all fifty both ways, the postal codes (*TX*), and everything mixed | US geography as a name-then-capital pair, the same loop as Flags, then the postal codes. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong codes share a first letter where they can (the eight *M* states) |
| **State Flags** | A real state flag, name the state, then its capital. Five levels: the nine famous states, the next eighteen, the last twenty-three, all fifty, and all fifty again. The capital is a bonus: it can only add | Fifty more flags with the same reward loop. Each player's level is kept between visits and moves up or down with their answers, and every flag of a level comes up before any repeats. Played on the Raspberry Pi, the RG40XX V and Android; left out of the ESP32 boards and the Attaky deck for room. |
| **State Maps** | A real state outline, name the state, then its capital. Five levels: the nine famous states, the next eighteen, the last twenty-three, all fifty, and all fifty again. The capital is a bonus: it can only add | Map-shape recognition. Each player's level is kept between visits and moves up or down with their answers, every outline of a level comes up before any repeats, and Colorado and Wyoming, the same rectangle, are never offered against each other. Played on the Raspberry Pi, the RG40XX V and Android; left out of the ESP32 boards and the Attaky deck for room. |
| **Calendar** | Days and months in order, as two courses with a level each. Days: the next day, then round the week (*after Sunday*), two or three days on, then a week and more (*10 days after Wednesday*). Months: the next month, round the year, which month is number 9, how many days a month has — and a week, a year and a leap year — then several months on | Sequence and cyclical time: the week and the year as circles rather than lists, a week on bringing the same day back, and the facts a calendar is built from. Each player's level on each is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong tiles are the mistakes players make — the day before given for the day after, the starting day counted as the first |
| **Time** | Reading an analogue clock, over ten levels: o'clock, half past, quarter past and quarter to, minutes past and minutes to in fives, then any minute with the minutes marked round the rim; then the same clock said in words (*"quarter to 4"*), in 24-hour time, twenty minutes later or fifteen earlier, and how many minutes until the next o'clock | Telling the time from the hands, then saying it the ways people say it and working with it. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong buttons are the readings players really make: the hands read the wrong way round, the hour hand read as the next number when it is nearly there, 2:20 read as 2:04, "past" and "to" mixed up, 3 p.m. written as 13:00 |
| **Space** | 176 questions about the solar system and the layers of air above it, over eight levels: the Sun, Earth and Moon; the eight planets, in order (*Which planet is fifth from the Sun?*); rocky worlds and giants; moons and small worlds; the air above us; days, years and seasons; exploring space; stars and beyond. Every answer, right or wrong, is followed by one plain sentence saying why | The sky as one continuous thing: "where does space start" and "how far up does the air go" are the same question, and a quiz that answers one and not the other leaves the join out. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the order of the planets and of the layers of air is asked every way round rather than learned as a list |
| **Spanish** | First words of Spanish, both ways round: the Spanish word, pick what it means; the English, pick the Spanish. Ten levels, one topic each: hello and goodbye, the numbers to ten, colors, animals, family, food, the body, school and home, the days of the week, and all of them mixed. Every answer, right or wrong, is followed by the pair (*el perro = the dog*) and one line of grammar for the topic, such as a color coming after the thing it describes | An elementary-school vocabulary, 91 words with their accents, and the nouns with their article, because *el* or *la* is part of the word in Spanish. The wrong answers are the other words of the same topic, which are the ones a beginner mixes up. Each player's level is kept between visits and moves up or down with their answers, and every word comes up both ways before any repeats |
| **Botany** | A whole course about plants: 390 questions over sixteen levels, each building on the last -- the parts of a plant (with a drawn plant and an arrow at its flower, leaf, stem or root) and what each part does; what plants need and why; seeds and growing; water's journey from root hairs to the leaves; making food from light; using food, day and night; flowers and pollen; fruits and seeds on the move; life cycles; plant groups, from flowering plants and conifers to ferns and mosses; plants and their habitats; food chains; the parts we eat (*Which part of a potato do we eat?*); plants in our lives; and amazing plants. Every answer, right or wrong, is followed by a line or two saying why | How a plant works as one living thing, and why: from naming its parts up through photosynthesis and respiration in simple words, water rising through a stem, pollination, seed dispersal and adaptations to desert, rainforest, pond and mountain. The wrong answers are the mistakes people make -- a potato is always offered as a root, and Spanish moss as a moss. Each player's level is kept between visits and moves up or down with their answers, and every question of a level comes up before any repeats |
| **Human Body** | A whole course in how the body works, 325 questions over twelve levels that each build on the last: the five senses; what each organ does; where the organs are; the skeleton's sixteen main bones by name, the longest and the smallest, and how many there are; what bones do and the four kinds of bone; muscles, tendons, ligaments and joints, and how a move goes from brain to nerve to muscle to bone; breathing, step by step down to the air sacs; the heart, its chambers and valves, and what blood is made of; food's journey and the kinds of teeth; the brain, nerves, reflexes, and how seeing, hearing and touch reach the brain; skin, hair, healing and growing; and staying healthy, with true-or-false facts. A body outline stands beside every question, with its skeleton inside on the bones levels and for any bone or joint: where-is-it questions light a part to name, and every other question lights its part once answered. Every answer, right or wrong, is followed by a line saying why | The body as parts that each have a job and a place, the journeys of air, blood, food, light, sound and a touch put in order step by step, both ways round, and the habits that keep it well. The wrong answers are the real mix-ups: the parts nearest the lit one, the jobs of its neighbours, the other steps of the same journey. Each player's level is kept between visits and moves up or down with their answers, and every question of a level comes up before any repeats |
| **Body Systems** | How the body's systems work as a team, 238 questions over twelve levels: meet the systems; bones; muscles; breathing; heart and blood; digestion; nerves; skin and senses; kidneys and water; defences; hormones; and all of them together. Each level opens with its system over the body in its own colour, with something travelling through it -- air, blood, food, a message. Then most questions are done with the hands: follow the blood, the food or a germ by tapping where it goes next on the body; put the steps of a journey in order; find the system for a job; find the part that does not belong. A wrong tap is marked and the question goes on, nothing is timed, and every answer is followed by a line saying why. Lying down and upright | The body as a team, where Human Body is its parts: which system does a job, what comes next in a journey, and what three systems do together to run, eat or fight a cold. The wrong answers are the real mix-ups: the neighbour on the way, the system that helps but does not do the job, the next step taken too early. Each player's level is kept between visits and moves up or down with their first try, and every question of a level comes up before any repeats |
| **Animals** | A whole course on how animals live: 366 questions over fourteen levels, each building on the last. The six groups (*What kind of animal is a whale?*); babies and how parents care for them; body parts and their jobs; what makes a group a group, and the tricky ones -- whale, bat, penguin, platypus; how animals move and breathe; what they eat; their senses; homes and habitats; fitting in -- camouflage, hibernation, migration, keeping warm and cool; food chains and webs; life cycles of the frog, the butterfly and the chicken; how animals talk to each other; keeping animals safe -- endangered, extinct and how to help; and amazing animals. Every answer, right or wrong, is followed by one plain sentence saying why | How animals are sorted and why, and how each one's body, food and home fit together. The wrong answers are the mistakes players make -- a whale offered as a fish, a bat as a bird, a frog as a reptile -- and never a second right answer. Each player's level is kept between visits and moves up or down with their answers, and every question of a level comes up before any repeats |
| **Elements** | **Explore** the real 118-cell periodic table, every square coloured by its family, with a key in the chart's empty corner that says in plain words what the colour means; tap the key to light up one group -- the gases, the liquids, the solids, or a family -- and dim the rest. A line goes round each family's whole area, as on a printed chart, a gas has a folded corner and a liquid waves along its foot, all with nothing picked, and a line under the chart says so. On a bigger screen each square also shows its atomic number, and on a television its name. Tap any square to read what it is and where you have met it, and to watch its atom: the nucleus with its protons and neutrons, and every electron going round on its own shell (silver's 2, 8, 18, 18 and 1); **Quiz** is a course of nine levels: the 26 famous elements' names, then their symbols and states, then where they sit and their protons; the 63 common elements the same ways, with families and which element comes next; then all 118, names and then places -- row, column and family; then all of it. **Level** follows the player, or pins the easy, common or whole table | The periodic table as a place rather than a list — a player who has never taken chemistry can find Oxygen on the chart, learn that Helium is what makes balloons float, and never be asked about an element they have not seen |
| **Circuits** | A half-built circuit, a tray of parts and a Power button: fill the sockets, switch on, and see what the circuit does — bulbs glow bright or dim, live wires light up, a short circuit shows red. Twelve levels, from the first idea to the last: close the loop; find the gap that matters; what conducts (a coin, a nail) and what does not (an eraser, a stick); add a switch; add the bulb, and find out that wire alone is a short circuit; two bulbs on one path, then a path each; cells in a row, the right way round; a switch for one path only; resistors that protect a bulb from 6, 9 and 12 V; Ohm's law, read on an ammeter; and resistors side by side. A circuit that does not work is told why (*"Too dim: the bulbs share one path"*), and after three tries the course shows one way | What a circuit is, and then how to design one: closed loops, conductors and insulators, series and parallel, voltage, current and resistance, as far as *amps = volts / ohms*. The answer is built rather than picked from four, and it is judged by working the circuit out, so any design that does the job is right. Each player's level is kept |
| **Piano** | One octave, C to C, with the note name on every key; tap or hold a key and it sounds for as long as you hold it | The first thing here with no right answer — a young player can make something rather than be tested on it, and the note names are on the keys so the naming comes for free |
| **Chess** | The full rules, against a friend or against the console — on one device, on two in the same room over Bluetooth, or on your own at Easy or Medium. Tap a piece and every square it may legally move to is ringed, including castling and en passant. Check and checkmate are called out, and so are the draws, each with its reason: stalemate, too few pieces to mate with, and fifty moves without a capture. Captured pieces are shown for both sides, the game is remembered if you put the device down, and either player can end one nobody can finish | Learning chess by seeing what is legal rather than being told when you are wrong — and the one game here two people play against each other — or, on your own, an opponent that is beatable on purpose |
| **Sea Battle** | Battleships on an 8x8 sea, for two players — passing one console, or against another in the room over Bluetooth. Your fleet is shuffled for you; hunt theirs a square at a time, watching your own sea take damage beside the board | Deduction with a memory: every miss narrows the search, and a young player works out that hits come in lines long before anyone explains it |
| **Cursive** | Joined-up handwriting, traced with a finger: capitals, lowercase, and forty-nine short words a young player knows, covering every letter but q. A word is one unbroken stroke, not a letter at a time, with the stroke order a hand actually uses, drawn a third larger than the first version because young players found it too small to follow. A numbered arrow beside each stroke shows where it starts and which way it goes, the way a handwriting workbook marks it, and as in Trace a ball shows the way once and a copy stands where the hand does not cover it -- of a word, the part being written. Five stages: small letters, capitals and joined words, each finished by tracing it through; then less help, with no arrows; then from memory, with only the start ring and the next dot. Every tab is open at every stage, and each player's stage is kept between visits. The score counts how much has been practised and never stops going up | Cursive is a different skill from printing, not a decoration on it — the joins are the skill, and there is nothing here to win or lose, only practice |
| **Ludo** | The classic race round the cross-shaped board for two to four — on one console, where each seat is a player or the computer at Easy or Normal, or across up to four consoles in the same room over Bluetooth, with computers filling any empty seats. A 6 brings a token out and rolls again, three 6s in a row lose the turn, landing on a lone token sends it home, and two tokens together make a block nobody can pass. The tokens that can move light up and a tap picks the nearest one; when there is only one move it plays itself. Every colour has its own shape as well, so the game works for a young player who cannot tell red from green, and it is remembered if you put the device down | Counting on from where you stand, and the first real decisions about risk — whether to run a token home or wait on a safe square — against a computer that plays fair: it cannot choose its dice any more than you can |
| **Backgammon** | The race for two, with the full rules — on one console, against the computer, or against another console in the room over Bluetooth. Roll, tap a checker and the points it can reach light up; take a move back with Undo until you press Done. Every forced-move rule is enforced — as many dice as possible, the higher die when only one can be played — and a game ends as a single, a gammon or a backgammon. The pip count shows how far each side has to go, and the game is remembered if you put the device down | Counting and adding on every turn, then the first real strategy: when to run, when to hold a point, and when a blot is worth the risk |
| **Mirabble** | A crossword game with letter tiles, for two — on one console, against the computer, or against another console in the room over Bluetooth. Tap a tile on your rack, tap a square; Play shows what the word will score before you press it. An 11×11 board of Braino's own design with bonus squares for a letter or a whole word counted twice or three times, and all seven tiles in one turn is a *Mirabble*, worth 30 more. The console knows 80,368 words -- every word of two to eight letters in the public-domain ENABLE list -- and a word it does not know is still allowed, after it names the word and asks "Play it anyway?". The computer plays only words it knows and misses some on purpose. Swap tiles or pass when nothing fits, and the game is remembered if you put the device down | Spelling and vocabulary, with arithmetic on every turn: which letters are worth most, and where a short word scores more than a long one |
| **Go** | The oldest board game there is, on a 9x9 board (19x19 on the 4-inch console), for two on one console, against the computer at Easy or Medium, or against another console in the room over Bluetooth. Five rule sets, chosen before the game: *Capture 1*, *3* or *5* -- first to take that many stones wins, the way it is taught in schools -- *Area*, and *Territory*, which ends with both players marking the groups that cannot live. A stone is placed in two taps, the first a ghost so a misplaced finger costs nothing, and on 19x19 the panel magnifies the five-by-five around it. Undo takes back your move and the computer's reply; the game is remembered if you put the device down | Surrounding rather than attacking, and the idea that a group lives or dies by its liberties -- the computer never fills its own eye, and a young player who watches it learns why |
| **Mancala** | The seed-sowing game played on boards like this for well over a thousand years, in its Kalah form: two rows of six pits, four seeds in each, a store at either end -- against the computer at Easy or Hard, for two passing one console, or against another console in the room over Bluetooth, each console seeing its own row at the bottom and the other's move sown live. Tap a pit and its seeds are sown one at a time round the board, a glowing ring following each seed and the seeds still in hand counted down above it. Last seed in your own store and you go again; last seed in an empty pit on your side and you capture the seeds opposite | Counting on every move, and planning: working out where a pit's seeds will end before tapping it, which is the first step from counting to thinking ahead |
| **Vepoly** | A property-trading board game on a small ring of 24 squares, for two to four on one console -- each seat a player or the computer -- or two consoles in the room over Bluetooth. Roll and walk your token round; buy the streets you land on, pay rent on everybody else's, own both streets of a colour to double the rent and build three houses and then a tower. Two Lucky squares turn over a card, Tolls fill a pot that whoever lands on Rest Stop collects, and Jail waits for three doubles in a row. Tap any square for its card -- price, rent, houses, owner. The bank lends half a street's price on it (**Loan**), repaid with ten percent on top, and a street with a loan collects no rent. Tap another player's street and press **Deal** to buy it, sell one of yours, or swap, with money either way: a computer counters an offer that is too low and gives way a little with each new one -- how much is the lobby's *Deals* choice, Easy, Fair or Tough -- and two people at one console pass it to answer Agree, Counter or No deal. Short of a street's price, borrow on your own streets and buy it the same turn. When a player goes out the news says why -- what they owed and how short they were after loans -- and the last card ranks everyone. The streets take the names of US or Indian states when the console's clock is in those time zones. A Short game ends after 15 rounds and the richest player wins; a Long one is played until one player is left. Every colour of token has its own shape, and the game is remembered if you put the device down | Money as a running total: adding rent, taking away prices, and deciding whether a street is worth what it costs now for what it may earn later -- keeping enough back to pay your way, because the bank sells your houses for half if you cannot; borrowing and paying it back with interest; and bargaining -- what a street is worth to you and to the other side |
| **Sign ABC** | The American Sign Language (ASL) hand alphabet as a course of seven short lessons, A–D to Y–Z. Each lesson first **teaches** its new hands one at a time, big, beside their letters, then **quizzes** them six times -- a hand, which letter? and a letter, which hand? -- with two questions from earlier lessons from the second lesson on. Five right opens the next lesson; fewer offers the cards again. **Practice** quizzes every letter learnt so far, for as long as you like. J and Z are signed by moving the hand, and their drawings carry the motion as an arrow | Fingerspelling, the way into signing, taught before it is tested. The wrong answers are only ever hands the player has been shown, and more often the ones that look alike -- the six fists A E M N S T, the raised fingers of K R U V -- as the alphabet is learnt |

The quizzes here keep a level for each player, and Sign ABC a score for each
letter, so what a player misses comes back: see
[What makes it more than a quiz](#what-makes-it-more-than-a-quiz).

### Logic, memory and attention

| Game | What it is | What it builds |
|---|---|---|
| **Cinnamon** | Repeat the colour sequence, over six levels: one step at a time, then quicker, then a new sequence every round so it cannot be learned by heart, then the same at speed, then backwards, last pad first, and backwards with a new sequence every round | Working memory and sustained attention, then holding a sequence well enough to turn it round. Each player's level is kept between visits and moves on rounds of four steps or more repeated correctly; the pace never reaches three flashes a second |
| **Memory** | Match pairs face-down, over eight levels: six cards, eight, twelve, sixteen, twenty, the full board of 24, look-alike faces (*O* and *Q*, *6* and *9*), and pairs that belong together rather than match (*G* with *g*, *7* with *3+4*) | Visual working memory. The faces change every board, each player's level is kept between visits, and a board cleared in no more than two moves a pair moves the player on |
| **Odd One** | "Tap the one that is different", over eight levels: a different colour, then a different shape, size and turn, each on its own; any of them without saying which; a colour only a shade away; one difference hidden among cards that differ in a way that does not matter; and the smallest steps | Categorisation — spotting the attribute that doesn't fit, then holding on to the one that matters while others vary. Each player's level is kept between visits and moves up or down with their answers, and the odd card can be bigger or smaller, upside down or the right way up, so no rule but looking finds it. Two modes: *Timed* races the clock and shows each right answer's time beside the player's fastest at that level as two bars, and how far behind or ahead of it they were; *Practice* has no clock and a Next button. In the Colour-safe theme, and on a screen without colour, a card that differs only by its colour has a hole in its middle as well, so every level can be answered |
| **Mix Bag** | Questions from all the quizzes, one after another: a sum, then a clock, then a planet. Each says which quiz it is from and has four answers. It has ten levels of its own: at the first, every question comes at the player's own level in its quiz, and each level up asks all of them one harder. The subjects take turns, no quiz comes twice running, and a question missed comes back later. **Practice** has no clock and waits for a press; **Timed** is as many as you can get in two minutes. The fifth wrong answer ends either; the score is how many were right, on a chart of right out of asked in each subject, with a page of the last thirty days behind it. Quizzes hidden from a player are not asked | Remembering something once the lesson is over: mixed questions are harder than ten of a kind, because each one has to be recognised before it can be answered. Played on the Raspberry Pi, the RG40XX V, Android and the PC build; left out of the ESP32 boards and the Attaky deck for room. |
| **Shapes** | Match four shapes to four targets, over seven levels that each ask something new about a shape: its outline, in any colour (*"purple star"*); the **lookalikes** a young player calls circle and square (oval, rectangle, diamond, trapezium, parallelogram, kite); how many **sides** it has; its **name**, with none on the picture; its outline **turned**; **concave or convex**, with the word on the row; and the sides of any shape, stars and the cross included | Holding two attributes in mind at once, then shape vocabulary a young player can use: that a hexagon is a hexagon because it has six sides, that an oval is not a circle, that a triangle is still a triangle upside down, and that concave and convex are the names for bending in and bulging out. Each player's level is kept between visits and moves on a round with no wrong match, every shape of a level comes up before any repeats, and a shape matched wrongly comes back a few shapes later |
| **Color Mix** | Mixing paint, over six levels: the first mixes (*red + yellow*), lighter and darker with white or black, the same mixes backwards (*red + ? = pink*), the colours between a primary and its neighbour, opposite colours that make brown, and last mixing light, where red and green make yellow | Colour theory, and that mixing is predictable — then that it can be run backwards, and that light does not mix like paint. Each player's level is kept between visits and moves up or down with their answers, every question of a level comes up before any repeats, and the wrong buttons are the colours a mix is mistaken for — another mix sharing one of its colours, darker for lighter, and for light, what the same two make as paint |
| **Microku** | 2×2 up to 6×6 grids | Constraint reasoning, scaled to a player's level |
| **Slide** | Slide numbered tiles into order | Planning several moves ahead |
| **Maze** | Drag a dot to the exit | Fine motor control and route planning |
| **Whack** | Tap the smiles before they vanish | Reaction time and visual scanning |
| **Tic-Tac-Toe** | Two players | Turn-taking and blocking |
| **Trace** | Trace uppercase, lowercase, digits and fifty-four short printed words following dots. A numbered arrow beside each stroke, outside the letter, shows where it starts and which way it goes, with an extra arrow at a sharp turn like the points of an M. Letters and digits begin where they begin in school, at the top, with the strokes in the order published handwriting guides give. The first time, each player says which hand they use, from pictures: a small copy of the letter then stands where that hand is not, green for what is done and yellow for where to go next, and all the buttons stand on the hand's side, where they sleep while somebody traces and for half a second after. Before the first touch a ball runs the whole way once. A press on the copy asks again; Cursive uses the same answer, and Guest is asked each time. Words are spelled out of the same lowercase letters, so a young player writes 'cat' with the strokes they practised on c, a and t. Six stages: capitals, small letters, numbers and words, each finished by tracing it through; then less help, with no arrows; then from memory, with only the start ring and the next dot. Every tab is open at every stage, and each player's stage is kept between visits | Letter formation and stroke order, with Again and Next controls so a player can repeat any character, then putting letters together into words |
| **Likho** | Learn to write Hindi by tracing it. It is a first version. Four parts, each behind a picture of what is in it: the letters, thirteen vowels and then thirty-nine consonants; the matras, which are the signs a vowel becomes beside a consonant; the barakhadi, where a player picks a letter and writes it with every matra; and thirty-two everyday words. Every letter is written stroke by stroke, with a numbered arrow beside each stroke; the line on top always comes last, but for the dot below ड़ and ढ़, and a curve is one stroke. The order of the strokes follows two teachers who write them by hand on video, one the letters and one the matras: their order and direction alone, none of their drawings. Neither shows the sign ँ, whose order is this project's own, and `tools/hindi_strokes.py` lists the few letters written another way on purpose. A matra comes in steps: the vowel, its sign beside a letter already there, the whole syllable, then the sign with other letters. The barakhadi has a row for thirty-seven letters, 459 signs in all, *ka kaa ki kee* and so on to *kah*, a row at a time: a row written is marked with a bar, one left in the middle opens again at the same sign, and the next letter follows. It leaves out ङ and ञ, which stand alone in no word of Hindi today, and the sign ृ on the letters Hindi does not write it with. Every matra is written after its letter, the short i too, although it stands before it. A word is written a syllable at a time, then one line over all of it, and its meaning stands beside how it is read: *ghar: house*. How a letter is read is spelled the way the console's language spells. It asks which hand a player uses, as Trace does, and keeps the same answer. Nine stages: vowels, consonants, matras in three parts, four rows of the barakhadi, words, then less help, then from memory. Played on the Raspberry Pi, the RG40XX V and Android; left out of the ESP32 boards and the Attaky deck for room. | Writing Hindi by hand: the shape of each letter and the order of its strokes, how a vowel changes its form beside a consonant, and putting syllables together into words. Each player's stage is kept between visits |
| **GRE Words** | **Study** flips a card to its meaning and an example; **Quiz** asks over six levels: pick the meaning, with the wrong ones another part of speech; pick it from four of the same part of speech; pick the word from its meaning; pick the word that fills the gap in its own sentence; tell a word from its look-alikes, the words beside it in the alphabet; and all of them mixed | 250 GRE-level words: uncommon ones, such as *laconic* and *ephemeral*, met more in books than in talk. Each player's level is kept between visits and moves up or down with their quiz answers, every word comes up before any repeats, and a word missed or marked *Didn't* comes back a few words later |
| **Crossword** | A small crossword made fresh each time from everyday words, each asked by a clue a parent would give ("A pet that barks."). Press a word's squares, or the clue to go to the next word; a row of letter tiles under the grid holds that word's letters, shuffled, and pressing one puts it in the next square. A right word turns green and stays, a wrong one shows red and its letters go back. Eight levels: two crossing words, then three and four; extra tiles that are not in the word; five words; longer words; six; and a grid of seven. **Hint** fills a square. A puzzle finished with no more than one slip counts towards the level | Reading a short clue and spelling the answer: choosing the right letters among a few and putting them in order, with the crossing letters as a check. Each player's level is kept |
| **Word Search** | Every word in the list is hidden in a grid of letters: drag from its first letter to its last, or tap one end and then the other. Eight levels, each a bigger grid or a new way for a word to run: across only in a 5×6 grid; down as well; longer words; the downward slant; both slants; backwards and upwards; every one of the eight ways; and an 8×10 grid of eight words. A line that is not a word flashes red, and **Hint** lights a word's first letter. A word found shows what it names: box after box along it the letter is scratched away, as on a scratch card, and a picture comes out from under it, so LEG is three legs. All 159 words have their own; a press brings the letters back at once, and one on another letter goes straight on with the next word. A puzzle cleared with no more than one slip counts towards the level, and six dots and a number say how many more the next level takes. **No list** deals the same grids and says how many words are hidden, an empty line for each, but not which: any real word of three letters or more counts, hidden there or not, and Done lights the ones that were missed; it has a level of its own. Two players can pass one console and take turns instead, over four words, each with a colour and a shape of their own: a word marked exactly is a point, one marked with extra letters goes to the other player, and two each is a draw. It plays upright as well as on its side, with the words under the grid | Visual scanning and spelling: holding a word in mind while the eye sweeps rows, columns and diagonals for it, and reading a word backwards. Each player's level is kept |
| **Dice** | Pick one, two or three dice and throw them | A physical randomiser to play board games with when the real dice are lost. Keeps no score, because a best total would be luck |
| **Coin Flip** | Spin a coin, best of one, three or five | Settling an argument fairly, and seeing that best-of-five is not the same as one toss. Keeps no score, for the same reason |
| **Mosaic** | A tile-drafting game for two — against the computer, passing one console, or against another console in the room over Bluetooth. Five plates of bright tiles sit on the table: tap a colour and you take every tile of it, while the rest slide to the middle. Put them on one of your five rows; a full row sends one tile to its place on your wall at the end of the round, scoring more the more it touches. Tiles that do not fit fall to the floor and cost points. The rows that can take your tiles light up, with the tiles shown where they would land, and every colour has its own shape as well as its hue | Planning a turn ahead, weighing a sure point now against a bigger one later, and counting what a choice leaves for the other player. Bonuses for a full row, column or colour reward a plan over a whole game |

---

## What makes it more than a quiz

### Spaced repetition

In a course (see [A level kept for each player](#a-level-kept-for-each-player))
a question answered wrong comes back after three others, until it is answered
right.

**Sign ABC** also remembers from one visit to the next. It keeps a score for
each letter, for each player (`src/engine/Progress.cpp`): a right answer adds
one and a miss takes off two. Those scores choose the letters from earlier
lessons in each lesson's quiz, and every letter in **Practice**. A letter
missed often is **8 times** as likely to come up as one the player knows
well, and one never asked is three times as likely. A letter they know still
comes up, just rarely.

### A level kept for each player

**Math**, **Multiply**, **Counting**, **Shape Arith**, **Fingers**, **Time**,
**Number Line**, **Calendar**, **Color Mix**, **Shapes**, **Odd One**,
**Money**, **Fractions**, **Percent**, **Roman**, **Pencil Math**, **Sorting**, **Memory**,
**Cinnamon**, **Flags**, **State Flags**, **State Maps**, **US States**,
**Space**, **Spanish**, **Botany**, **Human Body**, **Body Systems**, **Animals**, **GRE Words**, **Elements**, **Circuits**, **Word Search**, **Crossword**, **Mix Bag**, **Trace**, **Cursive** and **Likho** are courses:
twelve levels of adding and taking away, twelve of times tables and division,
seven of counting, eight of adding and taking away with shapes, six of numbers
to ten on the hands, ten of reading a clock, nine on the number line, four of
days and five of months, six of mixing colours, seven of shapes, eight of
spotting a difference, eight of coins and change, twelve of fractions, ten of
percents, eight of Roman numerals, twenty-seven of written sums in four tracks, ten
of putting numbers in order, eight of
remembering where cards are, six of repeating a sequence, nine of flags and
capitals, five of state flags, five of state outlines, eight of states,
capitals and postal codes, eight of the solar system and the sky, ten of
first words in Spanish, sixteen of plants, twelve of the human body, twelve of how the body works together, fourteen of how animals live, six of vocabulary, nine of the periodic table, twelve of electric circuits, eight of word searches, eight of crosswords, ten of questions from every quiz, six stages of tracing letters, numbers
and words, five stages of joined-up writing, nine stages of writing Hindi. Each
player's level in each of them is kept between visits, so a player starts
where they left off, not at the first level.

The level moves both ways. Right answers move the player up -- six in a row
from the start of a level -- with a flourish and the new level's name over its
first question. A miss counts twice as much as a right answer, and enough of
them move the player down one, with no message: the questions just get
easier. Two right answers in three keep a player where they are.

Six dots beside the level say how far the next one is: each right answer
fills one, a miss empties two, and the sixth is the next level. Where a
screen has a line to spare it says so in words too, "3 more to Level 5"; after
a run of misses the number is higher than six and the dots are all empty. In
some games a dot is more than one answer, and there the dots stand alone: a
board cleared in few moves in Memory, a round sorted without a slip in
Sorting, a row of four or more repeated in Cinnamon, a sum with every box
right first time in Pencil Math, a round matched in Shapes, a whole puzzle in
Crossword. At the highest level it says "Top level". Trace, Cursive and Likho
go up by finishing letters and have no dots.

Within a level, every question comes up once before any comes back, in a new
order each time round, and a question answered wrong comes back after three
others until it is answered right. Math's levels from tens and ones upwards
have hundreds of questions or more each, so there a question is drawn at
random instead and never comes back within ten.

The wrong buttons are the mistakes players make at that level: a carry
forgotten, the smaller digit taken from the larger, the sign in `4 + ? = 10`
done instead of undone, the neighbouring fact in a times table, the tens and
ones digits swapped, a clock's hands read the wrong way round.

The level is stored per player like a score, and Guest's lasts only until
another player takes the console. Starting a new game on the *Carry on?*
question starts the score again and keeps the level. With the admin PIN, the
serial console reads or sets the level of the player in use (`level
<game-id>`, see [Diagnostics](#diagnostics)).

### Practice at one level

**Math**, **Counting** and **Fingers** first ask how to play. *Play* is the
climb described above. *Practice* lets the player pick any level and stay on
it for as long as they like: nobody moves up or down, and no best score is
set.

Each player's practice is kept on the console: for every level, the last
thirty days it was practised, with how many questions, how many right and how
long they took. The **Practice** tab in Scores charts it, a game or a level at
a time. Guest's practice is not kept.

On the ESP32 boards these records, and those *Progress* reads, have a storage
of their own, 448 KB. Five players with every record they can have take up
about four fifths of it, and a record is replaced by its next, never added to,
so a year of play fills it no further. Should something else fill it, the
record written longest ago is given up for the new one, whichever player's it
is. *System Info -> Memory* shows the administrator how full it is.

**Mix Bag** keeps a level of its own and moves nobody else's: an answer there
never changes the player's level in the quiz the question came from. Its
rounds are kept by subject, so its chart says which subjects are going well.

### Every game opens on its own card

Pressing a game's tile shows its card first: the game's icon, large, on its
tile's colour, with its name, what it is in a sentence, and a bar that fills
for a second and a half, over the Braino!™ mark and the copyright line. Then
the game starts; a tap starts it straight away.

<p>
  <img src="docs/screens/game-splash.png" width="280" alt="Chess's opening card: the chessboard icon large on a red tile, Chess, Friend or computer, a bar filling, and the Braino mark with the copyright line at the foot">
</p>

### A game left by mistake is still there

Home is one press -- a tap in the corner, the BOOT key, or on a console with
keys the one beside the key that answers -- and players pressed it by mistake
and lost the game they were in. A game left in the middle is now kept. Open
it again and it asks **Carry on?** or **New game**; Carry on puts back the
question that was on the screen, the score, the puzzle half done. Screens that
hold a place rather than a game come straight back with no question: the
letter being traced, the tab that was open, and most board games, which have
their own End game.

<p>
  <img src="docs/screens/carry-on.png" width="280" alt="The Carry on? question: two buttons, Carry on and New game, under the game's own title">
  <img src="docs/screens/compatibility.png" width="280" alt="The Compatibility screen: a table of what a game needs and whether this console has it, and the kinds of console that play it">
  <img src="docs/screens/search.png" width="280" alt="Search: CH typed in the field, Chess and Word Search found under it, the keypad below">
</p>

It is kept until another game is opened or the console is switched off, and
only for the player who left it: somebody else opening the same game gets a
new one. Chess, Go, Ludo, Backgammon, Sea Battle, Mirabble and Vepoly save
theirs as well, except Guest's, so it is still there after either; so is any
game against another console. Nothing is stored for the rest.

Time away does not count. A countdown or a stopwatch stops while the game
is off the screen, and while the console sleeps or is locked -- before this, a
timed game ran out behind a dark panel.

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
  screen asks for a name, and a touch pad that draws for Trace, Cursive and Likho.
  In a group game the arrows, OK and Back are under the answers, on the same
  page; a tap folds them into one line, and they fold by themselves where the
  game needs the whole phone.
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
  race, Which is more?, Name one and Quiz time. **Their tile is the first on
  the home screen.** With nobody in the room it shows a large code and three
  steps -- scan it, type a name, the first to join picks a game -- each ticked
  as it happens, and goes on to the games by itself; with somebody there it
  starts at the games. The search finds the tile by any of the eight names,
  and a console without HDMI has no such tile. The first phone to join
  leads: it picks the game, starts it and moves it on. Eight players fit,
  and every one of them is on the television. **The clock is a ring at the
  top**, large enough to read from the sofa: it empties as the seconds go,
  and turns red and grows for the last five. After the answer it counts down
  to what comes next, and before each question the television says which one
  it is. The phones show the same clock as a bar.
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
  <img src="docs/screens/tv/start.png" width="420" alt="What the Group games tile opens: a large code, the three steps to join, and the eight games with a line each">
  <img src="docs/screens/tv/join.png" width="420" alt="The join card over the home screen on a television: a code to scan, the page's address, and Group games and Close">
  <img src="docs/screens/tv/join-own.png" width="420" alt="The join card on a console with no Wi-Fi network: the network it made, its password, the page's address, and one code that joins it">
  <img src="docs/screens/tv/games.png" width="420" alt="The eight group games on the television, each with a line on how it is played, and the four players along the foot">
</p>

<p>
  <img src="docs/screens/tv/pin-drop.png" width="420" alt="Pin drop: where is a country, four pins on the world map with each player's distance and points">
  <img src="docs/screens/tv/draw.png" width="420" alt="Draw and guess: a player's drawing, the word as blanks, and who has got it">
  <img src="docs/screens/tv/bluff.png" width="420" alt="Bluff quiz: the real answer among the players' fakes, and who each one fooled">
  <img src="docs/screens/tv/spell.png" width="420" alt="Spelling bee: the team's word in a sentence with a gap, the letters so far, and whose letter is next">
  <img src="docs/screens/tv/race.png" width="420" alt="Number race: a sum, four answers with who chose each, and who was fastest">
  <img src="docs/screens/tv/more.png" width="420" alt="Which is more?: two real things, how big each is, and about how many times as much">
  <img src="docs/screens/tv/names.png" width="420" alt="Name one: a fruit or vegetable beginning with S, every player's answers and the points each scored">
  <img src="docs/screens/tv/quiz.png" width="420" alt="Quiz time: a question from the Animals quiz, the right answer lit, and who was fastest">
  <img src="docs/screens/tv/scores.png" width="420" alt="The final scores of a group game, with Play again and Other game">
</p>

<p>
  <img src="docs/screens/phone/pair.png" width="200" alt="The page on a phone that has just joined: type the code the television shows to use it as a remote">
  <img src="docs/screens/phone/remote.png" width="200" alt="The page on a phone, as a remote: arrows, OK, Back and Home">
  <img src="docs/screens/phone/games.png" width="200" alt="The page on the leading phone: the group games to choose from">
  <img src="docs/screens/phone/race.png" width="200" alt="The page on a phone during Number race: four answers to press">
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

### Games from a card

Braino's own games are built in. Most consoles can also play games somebody
else made, from a microSD card, with nothing installed and no restart:

- **Put the card in.** A card holds an `apps` folder with one folder a game:
  the game, a short listing that says what it is called and what it needs,
  and a `saves` folder the game keeps its scores in. Every console reads the
  same layout, from a card formatted FAT32, so one card works in all of
  them: [Putting a game on a card](#putting-a-game-on-a-card) says where it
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
  must name this file, or the game is not played at all. A game that keeps
  pictures or questions in files of its own, `data1.bin` and on, names them in
  its `game.wasm`, so the same approval covers them: with one of them changed
  or missing the game does not start.
- **A game Braino has not signed asks first.** Before such a game is a
  player's, the console tells the administrator: Braino has not signed it, give it only if you trust where it came
  from, it may not run well on this console, and it is at your own risk.
  *Not now* gives nothing; *Give it* gives it, and while any
  player has it, that file is given to another without asking. A changed file
  asks again, and so does one that was taken back from every player. Nothing is
  blocked, and a player is never asked. Expansions goes on showing the
  administrator, for each game, *Signed by Braino* or *Not signed by Braino*.
  No game is signed yet, so today every game from a card asks. A game given
  before this was added stays with its players, unasked.
- **What a signature says.** It covers every word of the game's listing, and
  through the SHA-256 in it the game's file, so neither can be changed
  afterwards. The console checks it by itself, with the public keys in
  [`src/wasm/CardKeys.h`](src/wasm/CardKeys.h), and asks nobody on the
  internet. A game that says Braino signed it and was changed since is not
  played: *Changed after it was signed. Copy it again.* A signature this
  version does not know is not an error: the game is *Not signed by Braino*.
  There is no key yet; two come first, one of them a spare.
- **A console remembers 32 games given from cards.** One more is refused as
  the administrator ticks it, and a notice says why, until one of them is
  taken back from the players who have it, with its card in the console. A
  game whose SHA-256 the console's storage has no room for is refused too.
- **Expansions** is the list of what the card brought: each game, what it
  needs, and whether this console plays it; for the administrator, which
  games wait to be given. A player sees only the games given to them; with
  none to show, they are asked whether the card is in and sent to the
  administrator. A game that needs something the
  console does not have (a touchscreen on a console with only buttons, say)
  is shown dimmed, and pressing it says what it needs and which consoles
  play it; or it is hidden, if the administrator hides those games.
- **Only a game in its own folder is played.** A game is its folder and its
  listing; a loose `.wasm` file with neither is ignored.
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
  <img src="docs/screens/expansions.png" width="280" alt="Expansions as the administrator sees it: the card's games, each with Plays here in green, Not here in red or Waiting in yellow, with Not signed by Braino under its name, and Prev and Next under the list">
  <img src="docs/screens/give-card-game.png" width="280" alt="Profiles asks before Tap Square is given: not signed by Braino, give it only if you trust where it came from, it may not run well on this console, at your own risk; Not now and Give it">
  <img src="docs/screens/about-cards.png" width="280" alt="About's page on games from a card: somebody else's program, run shut in; how many are in; on a board, that Wi-Fi is off while one is open; what it cannot reach">
  <img src="docs/screens/card-no-picture.png" width="280" alt="A game from a card whose picture could not be had: in its place a frame with a small torn picture and the words Picture not found, and the game goes on">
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
[Privacy](#privacy) section says the same in full; how a game is written is
in [docs/WASM_SPIKE.md](docs/WASM_SPIKE.md).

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
  <img src="docs/screens/cinnamon.png" width="360" alt="Cinnamon Says">
</p>

---

### Sound

The console has a small fixed vocabulary of sounds rather than a beep for yes
and a buzz for no. A point scored, a tile sliding, a level cleared, a personal
best beaten, a mole about to vanish and a game lost each sound different, and
they sound the same in every game that uses them, so a player learns them
once.

**Every supported board plays all of it**, through whatever speaker is plugged
into the board's speaker connector — with nothing plugged in, the console
simply plays silently. One synthesiser feeds three different outputs:

- The [Freenove FNK0104B](#freenove-fnk0104b-esp32-s3) plays through an
  **ES8311 audio codec**.
- The E32R28T-1, both dual-USB ESP32-2432S028 boards, the E32R32P and the
  E32R40T have no codec. The **ESP32's built-in DAC** on GPIO26 drives an onboard amplifier
  directly, which gives 8-bit output — coarser than the codec, and the same
  cues, pad notes, piano notes and spoken phrase.
- The [Attaky Core](docs/boards/Attaky-Core.md) has no codec either: its
  Media I/O module carries an **NS4168 I2S amplifier**, which is sent plain
  I2S and does its own conversion. Not yet heard on a device.

**None of it is a recording.** There is no WAV, no MP3 and no sample bank
anywhere in this firmware, and there is not going to be one: a single second of
audio would cost more flash than several games. Every sound is generated as it
plays, from a few oscillators, a noise source and three formant filters. A cue
is a short script for those, and costs about forty bytes.

Most cues are pure tones that are struck and left to ring, gliding from one
pitch to another -- rising for a good thing, falling for a wrong one -- and a
run of notes rings on under itself into the chord it spells. The piano holds a
note for as long as a key is held.

The formant filters are there because the console says **"Let's play Braino!"**
when it starts up, in a deliberately robotic voice. That phrase is not a clip
either. It is written down as the phonemes it is made of, and each phoneme is
the first three resonances of a mouth shaped to say it; drive those with a
steady buzz and you get a vowel, drive them with noise and you get a
consonant. It is the same technique that made 1980s home computers talk, which
is exactly why it sounds like one.

All of it can be turned off. **Settings → Sound** holds a mute switch and a
volume slider capped for a device held near a young player's ears — at 85% on
the Freenove, 75% on the built-in-DAC boards and a provisional 50% on the
Attaky Core — plus two buttons to hear the
level while you set it, because setting a volume you cannot hear while you set
it is guesswork.

**On a Raspberry Pi, the RG40XX V, a PC and an Android tablet there are eight
sets of sounds**, chosen on the same tab: **Smooth**, the console's own;
**Wooden**, a warm marimba; **Arcade**, a small handheld game of long ago;
**Bells**, a music box; **Bubbles**, drops falling into water; **Strings**, a
small harp; **Space**, slow glides far away at night; and **Drums**, little
hand drums. `<` and `>` step through them and play a few notes of each, and a
press on the name plays a longer sample. A sound means the same in every set,
and is about as long and as loud.

After them comes **As the theme**, which plays the set that fits the theme that
is on: Bubbles with Ocean, Wooden with Forest, Space with Midnight. A player
with a theme of their own hears that theme's. A console starts with Smooth, and
an update changes nothing. The ESP32 boards have Smooth alone, because their
memory for programs is nearly full.

Sound is in addition to the case LED, not instead of it: on a board with an
RGB LED, right still flashes green and wrong still flashes red, muted or not.

A speaker remains optional hardware as far as the firmware is concerned. A
board with no audio path at all would still build and run: every call to play
a sound becomes a silent no-op, and the Sound tab says the board cannot make
sound rather than showing a muted switch for a speaker that was never there.
No supported board is in that state today.

---

## Every game

One screen per game, in launcher order.

### Numbers and early maths

<p align="center">
  <img src="docs/screens/counting.png" width="300" alt="Counting: tens and ones, rods of ten and the ones beside them">
  <img src="docs/screens/fingers-count.png" width="300" alt="Finger Counting: count them">
  <img src="docs/screens/fingers-show.png" width="300" alt="Finger Counting: show me N">
  <img src="docs/screens/shapearith.png" width="300" alt="Shape Arith">
</p>
<p align="center">
  <img src="docs/screens/numberline.png" width="300" alt="Number Line">
  <img src="docs/screens/math.png" width="300" alt="Math: a missing number on level 12">
  <img src="docs/screens/multiply.png" width="300" alt="Multiplication: a division on level 10">
</p>
<p align="center">
  <img src="docs/screens/fractions.png" width="300" alt="Fractions">
  <img src="docs/screens/fractions-pies.png" width="300" alt="Fractions: which pie is 2/4, each pie in a box of its own">
  <img src="docs/screens/money.png" width="300" alt="Money: a five and a one dollar note over a quarter and two dimes">
  <img src="docs/screens/money-picker.png" width="300" alt="Money: which money do you use? Six currencies to choose from">
  <img src="docs/screens/money-rupee.png" width="300" alt="Money: rupee notes and coins">
  <img src="docs/screens/percent.png" width="300" alt="Percent">
  <img src="docs/screens/percent-make.png" width="300" alt="Percent: shade the circle">
</p>
<p align="center">
  <img src="docs/screens/sorting.png" width="300" alt="Sorting">
  <img src="docs/screens/math-words.png" width="300" alt="Math: a word problem">
  <img src="docs/screens/roman.png" width="300" alt="Roman Numerals: read the numeral">
</p>
<p align="center">
  <img src="docs/screens/roman-write.png" width="300" alt="Roman Numerals: write the number">
  <img src="docs/screens/pencilmath.png" width="300" alt="Pencil Math: a borrow across a 0">
  <img src="docs/screens/pencilmath-times.png" width="300" alt="Pencil Math: long multiplication">
</p>

### World knowledge

<p align="center">
  <img src="docs/screens/flags-country.png" width="300" alt="Flags: name the country">
  <img src="docs/screens/flags-capital.png" width="300" alt="Flags: capital bonus">
  <img src="docs/screens/states.png" width="300" alt="US States: name the capital">
</p>
<p align="center">
  <img src="docs/screens/stateflags.png" width="300" alt="State Flags: name the state">
  <img src="docs/screens/statemaps.png" width="300" alt="State Maps: name the outline">
  <img src="docs/screens/calendar.png" width="300" alt="Calendar">
</p>
<p align="center">
  <img src="docs/screens/time.png" width="300" alt="Time">
  <img src="docs/screens/elements.png" width="300" alt="Elements: the periodic table">
  <img src="docs/screens/elements-card.png" width="300" alt="Elements: one element up close">
</p>
<p align="center">
  <img src="docs/screens/elements-quiz.png" width="300" alt="Elements: find it in the table">
  <img src="docs/screens/elements-groups.png" width="300" alt="Elements: the gases lit up">
  <img src="docs/screens/elements-picker.png" width="300" alt="Elements: the groups to light up">
  <img src="docs/screens/space.png" width="300" alt="Space: the solar system and the air above us">
</p>
<p align="center">
  <img src="docs/screens/space-answered.png" width="300" alt="Space: the fact after an answer">
  <img src="docs/screens/spanish.png" width="300" alt="Spanish: what does the word mean?">
  <img src="docs/screens/spanish-say.png" width="300" alt="Spanish: say it in Spanish">
  <img src="docs/screens/botany.png" width="300" alt="Botany: what is the arrow pointing at?">
  <img src="docs/screens/botany-eat.png" width="300" alt="Botany: which part of a potato do we eat?">
  <img src="docs/screens/bodysystems.png" width="300" alt="Body Systems: the blood's way, put in order">
  <img src="docs/screens/bodysystems-next.png" width="300" alt="Body Systems: tap where the message goes next">
  <img src="docs/screens/piano.png" width="300" alt="Piano: one octave">
</p>
<p align="center">
  <img src="docs/screens/chess.png" width="300" alt="Chess: legal moves ringed, captures beside the board">
  <img src="docs/screens/seabattle.png" width="300" alt="Sea Battle: hunting the fleet, your sea beside it">
  <img src="docs/screens/cursive.png" width="300" alt="Cursive: tracing the word dog">
  <img src="docs/screens/likho.png" width="300" alt="Likho: tracing ka, the first letter of Hindi">
</p>
<p align="center">
  <img src="docs/screens/signs.png" width="300" alt="Sign ABC: seven lessons, each opened by passing the last">
  <img src="docs/screens/signs-teach.png" width="300" alt="Sign ABC: a lesson shows each new hand first">
  <img src="docs/screens/signs-quiz.png" width="300" alt="Sign ABC: the lesson quiz, which letter is this hand?">
</p>
<p align="center">
  <img src="docs/screens/signs-find.png" width="300" alt="Sign ABC: the lesson quiz, which hand is this letter?">
  <img src="docs/screens/signs-result.png" width="300" alt="Sign ABC: a lesson passed, the next one open">
</p>
<p align="center">
  <img src="docs/screens/ludo.png" width="300" alt="Ludo: tokens racing round the board, the die beside it">
  <img src="docs/screens/ludo-lobby.png" width="300" alt="Ludo: choosing who sits in each seat">
</p>
<p align="center">
  <img src="docs/screens/ludo-table.png" width="300" alt="Ludo: inviting consoles in the room">
</p>
<p align="center">
  <img src="docs/screens/backgammon.png" width="300" alt="Backgammon: a checker picked up, where it can go">
  <img src="docs/screens/backgammon-lobby.png" width="300" alt="Backgammon: one console, the computer, or nearby">
  <img src="docs/screens/mirabble.png" width="300" alt="Mirabble: tiles laid, and what they will score">
  <img src="docs/screens/mirabble-lobby.png" width="300" alt="Mirabble: one console, the computer, or nearby">
</p>
<p align="center">
  <img src="docs/screens/go.png" width="300" alt="Go: a ghost stone where the finger landed, the panel saying what it takes">
  <img src="docs/screens/go-lobby.png" width="300" alt="Go: rules and level chips, one console, the computer, or nearby">
  <img src="docs/screens/mancala.png" width="300" alt="Mancala: the last seed in the store, so it is your turn again">
  <img src="docs/screens/mancala-lobby.png" width="300" alt="Mancala: consoles in the room, one inviting you">
</p>
<p align="center">
  <img src="docs/screens/circuits.png" width="300" alt="Circuits: two bulbs, a path each, powered">
</p>
<p align="center">
  <img src="docs/screens/micropoly.png" width="300" alt="Vepoly: a street's card in the middle of the board, Buy or Pass beside it">
  <img src="docs/screens/micropoly-lobby.png" width="300" alt="Vepoly: four seats, each a player, the computer or off">
</p>

### Logic, memory and attention

<p align="center">
  <img src="docs/screens/cinnamon.png" width="300" alt="Cinnamon Says">
  <img src="docs/screens/memory.png" width="300" alt="Memory Match">
  <img src="docs/screens/oddone.png" width="300" alt="Odd One Out">
  <img src="docs/screens/oddone-marked.png" width="300" alt="Odd One Out in the Colour-safe theme: nine circles, one a shade lighter, and that one has a hole in its middle as well">
</p>
<p align="center">
  <img src="docs/screens/shapes.png" width="300" alt="Shape & Color">
  <img src="docs/screens/shapes-concave.png" width="300" alt="Shape & Color: concave against convex">
  <img src="docs/screens/colormix.png" width="300" alt="Color Mix">
  <img src="docs/screens/microku.png" width="300" alt="Microku">
</p>
<p align="center">
  <img src="docs/screens/slide.png" width="300" alt="Slide Puzzle">
  <img src="docs/screens/maze.png" width="300" alt="Maze">
  <img src="docs/screens/whack.png" width="300" alt="Whack A Mole">
</p>
<p align="center">
  <img src="docs/screens/tictactoe.png" width="300" alt="Tic-Tac-Toe">
  <img src="docs/screens/trace.png" width="300" alt="Trace: uppercase and digits">
  <img src="docs/screens/trace-lower.png" width="300" alt="Trace: lowercase letters">
  <img src="docs/screens/trace-words.png" width="300" alt="Trace: printed words">
  <img src="docs/screens/trace-hand.png" width="300" alt="Trace: which hand do you use?">
  <img src="docs/screens/trace-both.png" width="300" alt="Trace, both sides: a copy beside either hand">
  <img src="docs/screens/trace-tall.png" width="225" alt="Trace held upright">
  <img src="docs/screens/trace-hand-tall.png" width="225" alt="Trace held upright: which hand do you use?">
  <img src="docs/screens/grewords.png" width="300" alt="GRE Words: pick the meaning">
  <img src="docs/screens/grewords-study.png" width="300" alt="GRE Words: study card">
  <img src="docs/screens/dice.png" width="300" alt="Dice: three dice thrown">
  <img src="docs/screens/coinflip.png" width="300" alt="Coin Flip: best of five">
  <img src="docs/screens/wordsearch.png" width="300" alt="Word Search: two words found, one line being dragged">
  <img src="docs/screens/wordsearch-tall.png" width="225" alt="Word Search, Tall layout">
  <img src="docs/screens/wordsearch-picture.png" width="300" alt="Word Search: ROBIN is found, and a robin has been scratched free in each of its five boxes">
  <img src="docs/screens/wordsearch-choose.png" width="300" alt="Word Search: with the list, without it, or two players">
  <img src="docs/screens/wordsearch-no-list.png" width="300" alt="Word Search with no list: two of six words found, a line waiting for each of the others">
  <img src="docs/screens/wordsearch-no-list-over.png" width="300" alt="Word Search with no list: the words that were missed are lit">
  <img src="docs/screens/wordsearch-two.png" width="300" alt="Word Search, two players: a line waiting for Check">
  <img src="docs/screens/wordsearch-two-miss.png" width="300" alt="Word Search, two players: a letter too many gives the word away">
  <img src="docs/screens/wordsearch-two-result.png" width="300" alt="Word Search, two players: the result">
  <img src="docs/screens/crossword.png" width="300" alt="Crossword: one word in, the next being spelled">
  <img src="docs/screens/mixbag.png" width="300" alt="Mix Bag: a question from the Space quiz">
  <img src="docs/screens/mixbag-result.png" width="300" alt="Mix Bag: right out of asked in each subject">
</p>
<p align="center">
  <img src="docs/screens/mosaic.png" width="300" alt="Mosaic: tiles picked up, the rows that can take them lit">
  <img src="docs/screens/mosaic-lobby.png" width="300" alt="Mosaic: the computer, two players here, or a console nearby">
  <img src="docs/screens/mosaic-nearby.png" width="300" alt="Mosaic: against another console in the room">
</p>

---

## System screens

### The first time it is switched on

<p align="center">
  <img src="docs/screens/setup-welcome.png" width="360" alt="First-time setup: welcome">
  <img src="docs/screens/setup-pin.png" width="360" alt="First-time setup: choosing the administrator's PIN">
  <img src="docs/screens/setup-games.png" width="360" alt="First-time setup: games for one player, by subject">
  <img src="docs/screens/setup-tour-gear.png" width="360" alt="The tour: the gear that opens Settings">
</p>

A new console asks how it is to be set up, one question a screen, with
**Back**, **Leave setup**, **Skip** and **Next** under it and a bar that shows
how far along it is:

1. the language, when the firmware carries more than one;
2. which way up the screen goes, where it can be turned -- not under a
   television, which stands one way up, so the Raspberry Pi is not asked;
3. the administrator's name, and a PIN typed twice. Keeping 0000 is possible,
   and takes a second press;
4. Wi-Fi, which is optional, and the time zone once there is a network. The
   step says whether the console is connected, and changes by itself while it
   is still joining. If nobody picks a zone, here or later, the console looks
   it up when it connects;
5. sound, brightness, the theme and the screen saver;
6. the players: add, rename or remove them, up to five with the
   administrator;
7. each player's games: all of them, by subject (Numbers, Words, World and
   science, Puzzles, Board games), or one by one. Scores, About, Nearby and
   Profiles can be given to a player there too. A game from a card is given
   one by one only, by its name, because giving it is also the
   administrator's approval of that game, and one that Braino has not signed
   asks first. With the card in, its games are in
   that list from the first setup on;
8. nearby play, which uses Bluetooth and stays off unless it is switched on.
   Switched on, the next question offers to name the consoles in the room
   there and then, on Nearby's own screen, with **Home** to come back. Until
   a console is heard it says so, and the step can be waited on or skipped;
9. what stays on the console and what leaves it;
10. a tour: the games, and what a dimmed tile means where this console does
    not play one of them; then the player's name, the padlock, the speaker,
    the gear, Home, the player picker and the games lists. On a console that
    takes games from a card it says too that a player's list starts with
    those unticked, where Expansions is, and that their tiles have a card in
    the corner.

A new console starts at medium sound and medium brightness, the middle of each
slider. Under a television only the sound does: the light there is the
television's own.

Each choice is in force as it is made. **Next** goes on and keeps what the
screen shows. Where there is nothing to keep yet -- no Wi-Fi network, no
console in the room named -- it is dimmed until there is. **Skip** goes on to
the next question and changes nothing: a choice already made on the screen
stays, because each is stored as it is made. The PIN is the one question that
has to be answered, so it has no Skip: going on with 0000 is asked in words
("Keep 0000?"). The pages that only say something have nothing to skip.
**Leave setup** asks once, then ends the whole setup. What is not answered
stays as a new console has it, the sound and the brightness at medium, and the
last screen opens the player picker with Guest in use.

It runs once. The step it has reached is kept, so a console switched off half
way carries on there, and asks for the PIN first if one has been chosen. A
console that already had players when it was updated is not asked anything,
and is as loud and as bright as it was; its administrator is offered the tour,
once, by a notice on the home screen.
*Settings → Admin* has **Set up again** and **Take the tour**. Setting up
again asks for the admin PIN as it opens, 0000 as well, because its steps
change the players, their games and the PIN; Close there goes back to
Settings. It removes no players and no scores, and shows the sound and the
brightness the console has. A factory reset brings the first-time questions back, and
medium with them.

### Settings

<p align="center">
  <img src="docs/screens/settings-device.png" width="360" alt="Settings: device">
  <img src="docs/screens/settings-device-180.png" width="360" alt="Settings: the screen turned half a turn">
  <img src="docs/screens/settings-nearby.png" width="360" alt="Settings: other consoles nearby">
  <img src="docs/screens/settings-power.png" width="360" alt="Settings: power and sleep">
  <img src="docs/screens/settings-sound.png" width="360" alt="Settings: sound and volume">
  <img src="docs/screens/settings-sound-sets.png" width="360" alt="Settings: the set of sounds, on Linux and Android">
  <img src="docs/screens/settings-admin.png" width="360" alt="Settings: the admin PIN">
</p>

**Twenty-five themes**, chosen with the button beside *Theme* on the
**Device** tab; every screen follows the one chosen. **Colour-safe** is for
players who see colour differently -- red-green (deuteranopia, protanopia) or
blue-yellow (tritanopia): a right answer, a wrong one and the three kinds of
launcher tile differ in lightness as well as colour, and are checked through a
simulation of each of the three. The animation below is older than it and
than Coast:

<p align="center">
  <img src="docs/showcase/themes.gif" width="480" alt="The home screen in twenty-three of the themes in turn">
</p>

Five tabs. **Device** holds theme, the screen position, the Network button, the
[language](#languages), the case light, the NTP resync interval, the letters on
the home screen, screen brightness, and a factory reset on a row of its own,
behind a two-tap confirm and the admin PIN.

**Nearby** holds everything about other consoles: the [Beacon](#the-ble-beacon)
switch, *Nearby play*, *Who is playing what*, *Find alert*, and *Who is here*, which opens the
[Nearby](#nearby) screen. Under them it says what the beacon does and which
four characters this console goes by. All of it rides on the beacon, so with
that off the other switches are greyed and refuse a press. **Find alert**
decides whether a *Find* from another console makes this one ring. It stays
live while the console is muted, because muted is exactly the state it governs:
on **Ring** a find briefly unmutes the console so it can answer and mutes it
again afterwards; on **Quiet** the console still shows the notice and blinks
its LED and never makes a sound. See [Find my Braino](#nearby).

Automatic NTP resync is **1–24 hours**, default **6 hours**; boot-time sync and
the Network screen's **Sync now** action stay immediate. **Power** holds
the idle policy, its two delays and the hold-to-unlock guard — see [Screen
saver and sleep](#screen-saver-and-sleep). They were one screen until the sleep settings
arrived and there was nowhere left to put them. On a device that can suspend
— the RG40XXV, not the ESP32 boards, which have no way to be woken from it —
Power also has **Deep sleep**, off by default and changeable only by the
admin: after 15 minutes asleep the whole console suspends, which saves
battery, and then only the power button wakes it.

**Sound** holds the mute switch and the volume. Mute is a switch of its own
rather than volume zero, so the level survives being silenced and comes back
where it was; muting takes *everything*, including the startup phrase, and
leaves the case LED still flashing green and red. The volume slider is capped
below 100% and says so — **85** on the Freenove, **75** on the boards that
play through the ESP32's built-in DAC, **50** on the Attaky Core until
somebody has listened to it — because a control that relabelled its
ceiling as 100% would read better and lie. That ceiling is a hearing-safety
limit for a device held near a young player's ears, the counterpart of the 25%
brightness floor. It is stated per board because it depends on the amplifier
and the speaker: 85 was set by listening on the Freenove's own driver, and 75
by ear on the 2.8-inch boards, above which the speaker distorts without
getting meaningfully louder. Two test buttons sit under it, because setting a
volume you cannot hear while you set it is guesswork: one plays a cue, the
other says "Let's play Braino!". Each press of the minus or the plus beside it
plays a note at the new level. Under the volume, on every console but the
ESP32 boards, *Sound set* chooses what all of it sounds like. On a board with no audio path at all the tab says so plainly
rather than offering controls that do nothing — "this board cannot" and "you
have muted it" are different things to tell an owner — though every supported
board has one today. See [Sound](#sound).

**Admin** holds the PIN and **Recalibrate touch**. The calibration wizard runs
on its own only when nothing is stored, which leaves one hole it cannot fill: a
calibration that is *present but wrong* — drifted, or captured by a young player
tapping past the three targets — reports as fine and never re-runs, and the
only cure was a factory reset behind a touch target nobody could hit. This is
the way back. It is safe to press by mistake, because the wizard reads the
panel raw and replaces what is stored only if the new three-point fit succeeds;
time it out and the old calibration is still there. Boards with capacitive
panels have nothing to fit and say so instead of offering the button.

Game visibility is **not** here — it is per player, so it lives with the player,
under *Profiles → the player's pencil → Games*. See [The admin profile](#the-admin-profile).

Brightness floors at **25%, not 0**, deliberately: at lower duty the panel is
unreadable and a player who took it to the bottom could not see the control
needed to undo it.

**The screen has four positions**, on one split button: *Landscape*,
*Portrait*, *Landscape 180* and *Portrait 180*. The right half of the button
turns the screen a quarter on and the left half a quarter back, so a step too
far is one tap to undo. The first two are the board the way its profile
describes it; the two marked 180 are the same pictures turned half a turn, for
an enclosure that holds the board the other way up. A case decides which way
up a board sits, and there are far more cases for these boards than this
project will ever draw. Touch follows the screen in all four.

**A device that knows which way up it is held has a fifth: Auto.** None of
the ESP32 boards has a motion sensor, so they never offer it. The Meta Portal+
does -- its stand pivots the screen -- and there Auto is the default: the
launcher and the system screens stand up when the device is turned to
portrait, and everything turns over with a half turn, exactly as if the
matching one of the four had been chosen. Games stay landscape in portrait,
as they do on every board. A device carried across a room does not turn at
every step: a pose counts once it has held for half a second, and a device
lying flat keeps the last one. Choosing any of the four turns Auto off and
fixes the screen there.

**A television has none.** It stands one way up, so a console whose only
screen is one -- the Raspberry Pi -- offers no orientation in Settings or the
setup, and is always drawn landscape and the right way up. A Pi that stored
*Portrait* or a 180 before that control went is drawn landscape too; what it
stored is left as it was, not rewritten.

On a device with a motion sensor the header also has a **rotation lock**,
beside the padlock and the speaker: two arrows chasing round a ring. Pressing
it stops the screen turning and keeps it the way it is held now; the arrows get
a slash through them, and Settings reads that position rather than Auto.
Pressing it again lets the screen turn again. It is Auto itself, not a second
switch, so it needs no PIN and the two cannot disagree; on the serial console it is
`set auto_rotate on|off`. The ESP32 boards have no motion sensor, so they have
no rotation lock either and their header is laid out as before.

To turn the screen for a case:

1. Choose the admin profile and open **Settings** (the gear).
2. On the **Device** tab, find the button beside the theme: it reads
   `< Landscape >` on a console that has never been changed.
3. Tap its **right half**. Each tap is a quarter turn: Portrait, Landscape 180,
   Portrait 180, and back to Landscape. The left half goes the other way.
4. Stop when the picture is the right way up for the case. Settings itself is
   always landscape, so it turns over on every second tap -- into Landscape
   180, and back out of Portrait 180 -- and stays put on the taps between.
5. Leave Settings. The choice is kept across restarts.

A console that is already upside down in its case can still be set this way:
touch lands where the picture is, whichever way up it is drawn.

**Portrait is for the menus; the half turn is for everything.** Every game is
authored against the fixed 320×240 landscape canvas, so Portrait changes the
home screen and the screens that follow it, and a game still opens in
landscape. Turning the screen over applies to the games too — landscape turned
over is still landscape. The setting is kept across restarts and cleared by a
factory reset; over a cable it is `set flip on` on the serial console.

**Admin** holds the PIN that guards the admin profile (see below), **Set up
again**, **Take the tour** and, on a resistive panel, the touch calibration.

Like everything else in Settings, the sound controls are **the admin's** —
the speaker belongs to whoever is in the room, so volume is a device setting
rather than a per-player one. Mute, beside the padlock on every screen, is
the exception: anyone can silence the console.

### Languages

The launcher, Settings and every other system screen come in **English,
Spanish, French, Hindi, Russian and Brazilian Portuguese**. *Settings -> Device* has a button with
the language's own name on it -- *Español*, *Français*, *हिन्दी*, *Русский*, *Português* -- and
pressing it changes every screen at once, with no restart. It is the console's
setting, like the theme, not a player's. The launcher sorts the games by their
names in that language, and its rail of letters follows.

**On Linux and Android the games are translated too** -- every question,
button, fact and result, the element, country and capital names included,
and the group games on the television and on the phones.
**On the ESP32 boards the games stay in English**, apart from their names and
the card each one opens with: the flash has no room for them
([docs/LANGUAGES.md](docs/LANGUAGES.md#what-the-games-cost) has the numbers).
What a game teaches stays as it is in every language: the GRE and Spanish
words, the crossword's words, the letters traced and signed. The keyboard is
Latin too: a player's name is typed in Latin letters whatever the language.
An answer is never cut short in its button, in any language: one that is too
long for a line goes onto two, and only then into the smaller letters.

**The translations are machine drafts that no native speaker has read yet**,
and every one is marked so in the files. If you speak one of these languages,
correcting it needs no programming: [docs/LANGUAGES.md](docs/LANGUAGES.md)
says how.

### The admin profile

<p align="center">
  <img src="docs/screens/profiles-pin.png" width="360" alt="The admin PIN prompt">
  <img src="docs/screens/settings-pin.png" width="360" alt="Setting a new admin PIN">
</p>

One profile is the **admin**, and it is guarded by a four-digit PIN. It carries
a small shield with a star in the profile picker, so the player who will be
asked for a PIN is seen before the tap rather than after it. The picker,
*Choose your profile*, shows each player as a round bubble with their first
letter in a colour of its own and their name below; the profile in use has a
ring round it. The Braino! mark is at the top and the players stand centred
under it as one group. There is always one for Guest. The first time Guest is chosen
after a start, the console says once that Guest's scores are not saved.

**Changing a player is the admin's alone.** In the admin's session -- the admin
the player in use -- the picker has a pencil beside each bubble, which opens
that player's menu, and a bubble with a plus that adds a player. For every
other player and for Guest there are only the bubbles: no pencil, no Add
Player, and nothing to press where they would be.

The PIN is asked for on the two routes *into* the admin's powers:

- switching to the admin profile,
- the first **pencil** or **Add Player** of each visit to the picker, which
  reach renaming, adding, each player's games, their theme and saver, and
  removing them. That PIN is good until the picker is left, a player is
  chosen or the console goes idle; every change checks it again by itself.

It is asked **every time**, including immediately after a correct entry.
"Already admin" is not evidence that the person now holding the device is the
one who typed the PIN — which is the entire situation this guards against, a
device handed to a player mid-session.

**The admin decides who plays what.** Game visibility is per player, set from
*Profiles → the player's pencil → Games*, and only the admin can change it. Anyone can open
the list and see which games are on or off — a player seeing that something is
switched off is fine, and better than a launcher that is mysteriously short —
and the checkboxes only respond to the admin who gave the PIN on that visit.
Before this the feature enforced nothing: a player opened their own row and
turned back on everything that had been hidden from them.

**Removing a player is also the admin's call**, because it destroys that
player's scores and mastery data permanently. Any player could previously delete
a sibling in two taps. Renaming and adding players were left open once; they
are the admin's too now, since a name is what the whole console calls a player.

**Settings is the admin's.** A player who is not the admin does not see
Settings, Wi-Fi or System Info at all: no tile for them in the launcher, and
no gear in the launcher's header or the top bar. The console is handed to a
player as a set of games, and the controls that change the device are not
part of that set. Signing in as the admin — Profiles, then the PIN — brings
all three back; leaving the admin profile takes them away again, and so does
the device going idle, which ends an admin session — a screen that was open
for the admin is not where the next player wakes up. A room playing on its
phones keeps the picture on, and the session ends at the idle time all the
same. Profiles stays visible to everyone, because it is how the admin gets
back in.

The device also refuses to **boot** into the admin profile: if admin was active
at power-off, the next boot drops to Guest. Home leaves the picker
with whatever profile is already active, so a remembered admin selection would
have handed out admin with no PIN at all.

The admin profile **cannot be removed** — the Remove button greys out on that
row and says why.

A fresh device ships with the admin profile **Admin** and the PIN **0000**,
and the [first-time setup](#the-first-time-it-is-switched-on) asks for both.
Change the PIN later from *Settings → Admin → Change admin PIN*: the present PIN is
asked first, then the new PIN is entered twice and is only written if both
entries match. A mistyped PIN stored anyway
would lock the owner out of their own device with no recovery short of a
factory reset.

What the PIN is **not**: it is a parental control, not a security boundary. It
is four digits, and anyone who can reflash the board can clear it. Three wrong
PINs over the USB cable or from phones mean a 30-second wait; on the console's
own screen there is no limit. It is sized to stop a player changing settings, not an
adversary.

### Nearby

<p align="center">
  <img src="docs/screens/nearby.png" width="420" alt="Nearby: who else is playing">
  <img src="docs/screens/nearby-pick.png" width="420" alt="Nearby: twelve ready-made names for a console, one of them already another's">
  <img src="docs/screens/nearby-name.png" width="420" alt="Nearby: typing a name, on a keyboard made for a d-pad">
  <img src="docs/screens/nearby-pick-tall.png" width="240" alt="Nearby: the ready-made names held upright">
  <img src="docs/screens/nearby-name-tall.png" width="240" alt="Nearby: the keyboard held upright">
</p>

**Off by default.** Turned on, the console listens for other Brainos in range
and shows who is there, which game they have open, and their best score for it.
When somebody's score beats the record on this device, a
[notice](#notices) says so for a few seconds.

**The notices leave a game alone.** The console says who is nearby once, a few
seconds after it starts. After that:

| What happens | What a player sees |
|---|---|
| A console turns up that has not been heard for an hour or more | A notice within seconds |
| One already known drops out and comes back | Nothing |
| Somebody changes game, or beats a score | Kept for one notice, at most every fifteen minutes, and only if it is still so |
| An invitation, a poke, a *Find* | A notice at once |

An administrator who would rather nobody is told what others play switches
**Settings → Nearby → Who is playing what** off (`set nearby_news off` on the
serial console). It changes what this console says, not what it sends, and the
list on the Nearby screen stays. Which consoles were heard, and when, is kept
in memory only and is gone when the console is switched off.

It is anonymous by construction. A peer is **four hex digits of its own
Bluetooth MAC** — the same id already used to name the device — and the only
other things that travel are a game index and a score. No player name, no
profile name, nothing profile-scoped is read by the feature at all. Two
players learn that *someone with a Braino nearby has 9 on Maze* and nothing
whatever about each other.

Two switches guard it, in this order: the **BLE beacon** must be on, and then
**Nearby** must be on. Turning the beacon off stands Nearby down with it. The
scan is passive, so listening never transmits anything.

**Consoles arriving together get one notice.** When several consoles come into
range at once -- a classroom switching on -- the console waits five seconds for
the rest and then says so once: *0BE1, 7E09 and 2 more are nearby*, with the
owner's own name for any console that has one. Pressing that notice opens
Nearby at the first console it named, which is where the administrator names
consoles. Pokes, finds and invitations still have a notice each.

**Your own tag is on the home screen.** While the beacon is on, the launcher
shows the four characters other consoles see this one as, beside the
Bluetooth rune at the head of the header's top row, so people in a room can tell
each other their numbers. It is read from what the beacon already sends, and
every player sees it, on every panel.

<p align="center">
  <img src="docs/screens/launcher-nearby.png" width="420" alt="Home screen on a 480x320 panel: the header's top row with this console's tag beside the Bluetooth rune, Wi-Fi, the battery and the clock, the padlock, speaker and gear under them, and between Prev and Next one notice naming three consoles that came into range">
</p>

**Poke.** Each peer in the list carries a *Poke* button. Pressing it nudges that
console: a [notice](#notices) on it says who poked it, and it makes a sound. So
do an invitation to a game and a *Find*, below: each is a person asking for
your attention. Everything else Nearby raises is news about the room, and
silent.

Two honest details about how it works, because the mechanism is visible and
should be:

- **A poke is a broadcast, not a message.** The beacon is non-connectable
  advertising, which has no addressing at all: every Braino in range hears that
  `A4F2` poked `B1C3`, and only `B1C3` reacts. The only identifier involved is
  the target's own four hex digits — the id that device is already broadcasting
  about itself every second.
- **It borrows the score's bytes for six seconds.** The payload with Nearby on
  is *exactly* the 31 legal bytes, so there is nowhere to append a poke. While
  one is on air the best-score field is simply not sent; the game stays visible
  and peers keep the last score they heard rather than showing a zero. It is
  transmitted repeatedly for those seconds because a listener's scan windows
  have gaps, and a nonce makes sure the target reacts exactly once no matter how
  many copies it hears.

**Find my Braino.** Beside each peer's *Poke* there is a *Find*, and it is the
one to press when the console is not in the room you are in. The far end does
not blip once and hope somebody is looking at it: it **rings a bell every
second and a half for twenty seconds, blinks its case LED, and lights its
screen**, so you can walk towards it. Any touch, or the BOOT key, stops it; so
does the twenty seconds running out.

Three things worth knowing, because they are the difference between a feature
that works when you need it and one that does not:

- **It will unmute a muted console, and mute it again afterwards.** A console
  that has been silenced is exactly the one you cannot find, so a find flips
  the switch to answer and puts it back the moment the alert ends. If you would
  rather it never did that, **Settings > Nearby > Find alert: Quiet** leaves the
  notice and the LED and takes the bell -- and with it the unmuting.
- **It wakes the screen even from sleep**, arriving at the lock screen if you
  use hold-to-unlock, which is the screen that shows the wordmark and the
  battery, and which stays up for as long as it rings. It puts itself back to
  sleep if nobody picks it up.
- **It sends nothing new.** A find is the same poke on the same beacon with one
  spare flag bit set: no extra bytes, no new kind of data, and the same
  broadcast caveat as a poke -- everyone in range hears who is looking for
  whom, and only the named console rings.

**Naming a device.** A tag like `A4F2` says nothing about whose console it is,
so the admin can label one, and the list and the poke notification then say the
name instead. **Twelve names are ready to pick with one press** -- Fox, Panda,
Kitchen, School -- drawn in the console's language, with one that another
console already has dimmed. *Type a name* opens a keyboard for anything else,
up to 10 characters, laid out for a remote or a d-pad: an arrow past an edge
comes in at the other side, Delete and OK end the rows of letters, and the
digits are behind *123*. "Panda" takes 22 presses there instead of 41. The **tag stays visible beside it**,
because the tag is what actually travels and what that console calls itself; if
a label ends up on the wrong device, the tag is the only way to notice.

That label **never leaves this device**. The beacon builds its advertised name
from the family id and the hardware id and does not read the label table at
all, so what goes on air is identical byte for byte whether every peer is named
or none is. It is the same idea as naming a contact in your own phone: your
word for someone else's device, held locally. Storing is not collecting, and
the list of what leaves the device is unchanged.

Names are **global to the device and admin-only**: the other consoles in the
room are the same consoles whoever is holding this one, and a label every
player sees should not be writable by any player. OK on an empty name forgets
the console's. A name typed earlier that is the same as a ready-made one
is shown translated too.

The list scrolls, with a scroll bar, once there are more peers than fit.

### Network & Time

<p align="center">
  <img src="docs/screens/network-time.png" width="360" alt="Network and Time">
  <img src="docs/screens/timezone.png" width="360" alt="Time zone picker">
</p>

Wi-Fi exists **only** to set the clock, and the check mark beside the time says
that it has been checked since the console was started. The time zone is detected from the
public IP at each start-up and Sync until a zone is picked; the picker overrides it with named zones carrying
POSIX rules (`CST6CDT,M3.2.0,M11.1.0`), so daylight saving is handled without
anyone touching it in March and November.

### Screen saver and sleep

<p align="center">
  <img src="docs/screens/screensaver.png" width="360" alt="Pong screen saver, with its clock">
  <img src="docs/screens/screensaver-flip.png" width="360" alt="The Flip clock screen saver">
  <img src="docs/screens/wakelock.png" width="360" alt="Hold to unlock">
  <img src="docs/screens/wakelock-tall.png" width="200" alt="Hold to unlock, Tall layout">
</p>

Seven savers, chosen in **Settings → Power**, where the one chosen plays in
a small window beside *Idle after* -- tap its left half for the previous one,
its right half for the next (or use the console's `saver_style`). That is the
console's saver; a player the administrator has given one of their own in
Profiles sees theirs:

| Saver | What it shows |
|---|---|
| **Pong + clock** (the default) | Pong that plays itself, the mark at the top and a flip clock along the bottom |
| **Pong** | The rally alone |
| **Flip clock** | A flip clock drawn in lines like the mark, one outlined card per digit (08:21:45) |
| **Analog clock** | A numbered dial, light on dark, with plain hands and a seconds hand that sweeps |
| **Digital clock** | Large figures in a colour that changes each minute, mirrored on the case LED |
| **Bounce** | The product mark on a card, bouncing off the edges and changing colour at each one |
| **Stars** | Flying through a field of stars |

<p align="center">
  <img src="docs/showcase/saver-pong-clock.gif" width="260" alt="Pong + clock: the rally, the mark at the top and a flip clock along the bottom">
  <img src="docs/showcase/saver-pong.gif" width="260" alt="Pong: the rally alone">
  <img src="docs/showcase/saver-flip.gif" width="260" alt="Flip clock: one outlined card per digit, the seconds card folding over">
  <img src="docs/showcase/saver-analog.gif" width="260" alt="Analog clock: a numbered dial with a sweeping seconds hand">
  <img src="docs/showcase/saver-digital.gif" width="260" alt="Digital clock: large figures with the seconds beside them">
  <img src="docs/showcase/saver-bounce.gif" width="260" alt="Bounce: the mark on a card, bouncing off the edges and changing colour">
  <img src="docs/showcase/saver-stars.gif" width="260" alt="Stars: flying through a field of stars">
</p>

In Pong the paddles sweep opposite ways; every rally speeds the ball up and
advances the colour, mirrored on the case LED. The **product mark** sits still,
in a dim shade of the rally colour, so it changes with every paddle hit; it is
the same artwork the case badge is cut from, carried in the firmware as a
one-bit mask. The clocks are drawn rather than typeset -- figures stroked with
a broad nib, full weight upright and finer across -- and only the card or the
figure that changed is repainted. A flip card turns as a flip card does: the
old upper leaf folds down onto the hinge, then the new lower leaf falls over
the old one. Under every clock is the whole mark, the brain with the name,
and the date; the still savers move a few pixels every few
minutes so that nothing stands on the same pixels all night. Touching any of
them returns you to **whatever you were doing** — not the home screen.

After the saver, the device **sleeps**: the backlight goes off and the panel
drops into its low-power state, which is what actually saves the battery — a
lit screen playing Pong to an empty room does not. A touch anywhere wakes it,
and you land back on the screen you left.

Three policies, set in **Settings → Power**:

| Policy | What happens after the idle delay |
|---|---|
| **Saver then sleep** | Pong runs, then the screen blanks after the sleep delay |
| **Sleep only** | The screen blanks straight away — no Pong |
| **Saver only** | Pong runs and the screen never blanks |

Both delays are configurable: **Idle after** (30s / 1m / 2m / 5m) is the wait
from the last touch, key or push of a stick, and **Sleep after** (15s / 30s /
1m / 2m / 5m) is how long the saver runs before the screen goes dark.

**Sleep is not `esp_deep_sleep`.** The CPU stays up so it can poll the touch
panel — there is no wake source wired for a true deep sleep on this board. But
it does less while asleep: the main loop drops from 50 Hz to 10 Hz, the
processor slows from 240 MHz to 80 MHz, and after five minutes asleep **Wi-Fi
switches off** until the next touch, which reconnects it while you unlock.
Bluetooth is left as it was, so a console that has the beacon on still shows
up in Nearby and can still be found. Leaving the Wi-Fi screen also puts the
radio's power saving back on; until 5.14.0 it stayed off until a restart. The
battery still drains while asleep, just far more slowly than with the screen
on.

#### Hold to unlock

A console in a bag or a coat pocket gets pressed constantly. A touch therefore
**lights the screen and nothing else**: it lands on a lock screen, and only a
deliberate **press-and-hold of about a second** on the unlock button hands the
device back to the screen underneath. A progress bar fills while you hold, so
it is obvious what the device is waiting for. The screen carries the
**Braino!** mark, a **flip clock** under it -- hours, minutes and seconds --
and the **battery level** in the corner, so somebody who finds the
device locked can see the time, what it is and whether it is about to die
without touching anything. Nothing drifts around the panel the way the
screen saver's wordmark does — this screen is up for seconds, not hours.

This is an accidental-touch guard, not a password. It is **nothing to do with
the admin PIN** — unlocking neither grants nor revokes admin, and you come back
to exactly the profile and screen you left, in the orientation you left them in.
It guards the screen saver and panel sleep alike, and it is deliberately
tolerant of the way a resistive panel drops contact mid-press: gaps of up to
150 ms do not restart the hold. If nobody unlocks within 12 seconds the device
goes back to sleep on its own.

On a television -- the Raspberry Pi -- **one press of OK** unlocks it. Many
televisions pass on a key of their remote as one short press, however long it
is held, and a console under a television is in no bag.

Turn it off in **Settings → Power → Hold to unlock** if you would rather any
touch went straight through. It is on by default, and like every device
setting it is global and admin-writable only.

#### Lock now

The padlock beside **Home** — and on the launcher's own header, in both
layouts — blanks the screen at once, without waiting for an idle timeout. It
is the same guard, reached deliberately: for a console being carried, handed
across a car seat, or dropped into a bag with a game still open.

The next touch lands on the same **Hold to unlock** screen above, and a
completed hold puts back the exact screen that was open. Pressing Lock
yourself is a request, so it produces the lock screen even if **Hold to
unlock** is switched off. Nothing is stored, no profile or score is touched,
and the tap is consumed by the shell — whatever sat under the padlock is not
pressed as well.

### The BOOT key is a Home button

The small **BOOT** key on the board — the one the ROM uses for serial download
mode — goes back to the launcher from any screen. It also wakes the panel and
dismisses the screen saver, exactly as a touch does. Useful when a small player
has wandered into a game and cannot find the way out, or when the top bar's
Home glyph is simply harder to hit than a physical key.

It is a shortcut and never the only way to do anything. Everything it reaches
is reachable by touch, so a board that does not wire the key behaves as it
always did. Two places ignore it on purpose: the **Hold to unlock** screen,
because a key pressed through the side of a bag is the accident that screen
exists to catch, and the launcher, where you are already home.

Holding it while the console starts is unchanged and has nothing to do with
this — that is a message to the chip's own ROM, which reads the pin at reset,
long before this firmware runs. **RESET**, beside it, cannot be given a job at
all: it pulls the chip's enable line, so there is no software on either side of
it to notice.

On the **Attaky Core** the power key's short press does what the on-screen
Lock button does: the screen goes dark and comes back to **Hold to unlock**.
Its long press switches the console off in hardware, as Attaky built it; the
firmware never sees that press and does nothing with it.

**Its keys work every screen, the way the RG40XX V's do.** The D-pad --
the gamepad's, or the Core's own -- moves a selector from control to control:
every button, tile, keyboard key and tab, and the header's Home, padlock,
speaker, gear and player name. **A** presses what it is on, **B** is Home,
**L1** and **R1** turn pages (**R1** goes on from a step of the first-time
setup too), **L2** mutes, **R2** locks, **Menu** goes to
the next tab (or Settings), and **Select + Start** held for three seconds
restarts. Pushing past the end of a row turns the page, and past the end of a
list scrolls it. A finger on the glass puts the selector away. It stops on
every square of every board too, so the board games play from the keys.

### Notices

A notice is a line or two that comes up by itself and goes again after a few
seconds: the battery is low, there is a newer Braino, another console nearby
has done something -- arrived, changed game, beaten a record, poked this one, asked it to a
game -- or a card of games has been put in or taken out. The offer of a tour,
made once to the administrator of a console that was in use before there was
a [first-time setup](#the-first-time-it-is-switched-on), is one too.

<p>
  <img src="docs/screens/notice.png" width="280" alt="Math with a notice in its top bar, where the title was: Battery low, time to charge. Home, the padlock, the speaker and the battery are where they always are, and nothing of the question or its answers is covered">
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
    [practice](#practice-at-one-level) is going, day by day.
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
  [Privacy](#privacy).

<p align="center">
  <img src="docs/screens/scores-mine.png" width="360" alt="Scores: this player">
  <img src="docs/screens/scores-device.png" width="360" alt="Scores: device best">
</p>

<p align="center">
  <img src="docs/screens/progress-player.png" width="360" alt="Progress, for the administrator: one thing to do, and a word for each subject">
  <img src="docs/screens/progress-subject.png" width="360" alt="Progress: a subject's suggestion, what goes well and what is hard">
</p>

<p align="center">
  <img src="docs/screens/profiles.png" width="360" alt="Profiles: choose your profile, a bubble for each player">
  <img src="docs/screens/profiles-admin.png" width="360" alt="Profiles: the administrator's picker, with a pencil beside each player and Add Player">
  <img src="docs/screens/profiles-guest.png" width="360" alt="Profiles: Guest's scores are not saved, said once after a start">
  <img src="docs/screens/about-radios.png" width="360" alt="About: what the radios do">
  <img src="docs/screens/about-phones.png" width="360" alt="About: phones in the room, on a console they can join">
  <img src="docs/screens/about-cards.png" width="360" alt="About: games from a card, how many are in, Wi-Fi off while one is open on a board, and what one can reach">
  <img src="docs/screens/about-build.png" width="360" alt="About: which build is on the device">
  <img src="docs/screens/about-updates.png" width="360" alt="About: whether a newer firmware exists">
  <img src="docs/screens/systeminfo-memory.png" width="360" alt="System Info: heap and CPU">
  <img src="docs/screens/systeminfo-battery.png" width="360" alt="System Info: where the battery went">
  <img src="docs/screens/systeminfo-traffic.png" width="360" alt="System Info: every request to the internet, kept a month">
</p>

### Battery

The gauge reads GPIO34 through the board's divider, converted with the ESP32's
own eFuse ADC calibration rather than a nominal 3.3V reference — at 11dB
attenuation the converter is only linear to about 2.45V and its reference varies
part to part, so the naive `raw / 4095 × 3.3` is wrong twice over.

Percentage comes off a piecewise LiPo discharge curve, not a straight line: a
cell sits near 3.7V for most of its life, so a linear map reads about 20 points
high through the middle.

**There is no charging indicator on this board, because it has no
charge-status line** (a handheld or a tablet whose system reports its charger
shows a bolt beside the number). The charger's CHRG pin never reaches a GPIO, so the only thing the
firmware can see is the cell voltage on GPIO34. It used to infer "charging"
from how that voltage moved; that was a guess shown as a fact, so since 5.10.0
the icon shows the percentage and nothing else.

The **battery icon shows the percentage as a number**, inside the shell, the
way an iPhone or an Android status bar does it — because eleven pixels of fill
is not a figure anyone can read, and "how long have I got?" is a number
question. Underneath the digits a two-pixel gauge still runs along the inside
of the shell, so the analogue cue is there too. It is in the same ink as
every other sign in the header until the battery is at **15%** or below, when
shell and digits go red: it is the only colour up there, which is what makes
*charge me* visible across a room.

**The header's signs are one family**, as in a phone's status bar: the same
height, the same line and the theme's own ink, on every console. Each says its
state by its shape. Wi-Fi lights an arc for each step of signal, the clock has
a tick once it is set and an exclamation mark until then, the card is full or
an empty outline, and whatever is off has one slash through it.

**This board cannot tell whether a battery is fitted, and the gauge does not
claim to.** The charger holds its BAT output at float voltage whether or not a
cell is attached, so running on USB with no pack reads *between* the two
states a real pack produces — measured here as 4.159 V with no pack, against
4.066 V on a pack alone and 4.224 V on a pack plus USB. No threshold can
separate them in either direction. With no pack fitted the gauge therefore
reads **high, close to full**, rather than showing an empty or absent battery.
The digits blank only when the ADC reads outside a plausible range, which means
a sensor fault, not a missing pack.

**The Attaky Core is the exception: its Power module reports the cell over
I²C, not through a divider.** Attaky make three, with three different chips,
and the firmware finds whichever is fitted: on the Standard Cell 1.0 a
MAX17048 fuel gauge, whose own state of charge the badge shows; on the
Standard Cell 1.1 an INA219 and on the 18650 Cell an INA226, which measure
the voltage, so the badge uses the same LiPo curve as every other board. The
thresholds and the steadying are the same either way. Unclip the module
and the gauge stops answering, so the badge disappears and no warning is raised
-- the console does not mistake a missing module for an empty battery.

The icon is **one size at every level**, the width `100` needs, with the
number centred inside it, so it does not shrink as the battery drops from 10%
to 9%. The status rows around it are still laid out from its measured width,
because a board with no battery sense shows no icon at all.

At **15% or less** it turns red, and an exclamation mark stands behind the
number in place of the gauge, unless the console knows it is on the charger
and shows its bolt there. A [notice](#notices) says so too, on whatever
screen is open: *Battery low - time to charge*, and *Battery empty - plug in
the charger* at 5%. It shows for six seconds and repeats every two minutes, so it
stays a warning rather than becoming furniture. A board cannot tell that it is
charging, so there the notice goes by the percentage alone and stops once the
reading climbs back above 15%. A console that can tell shows none while it is
on the charger.

The divider ratio itself is still an assumption pending a meter on the board.

### Reliability

A background **watchdog** supervises the main loop (`src/hal/Watchdog.cpp`). The
ESP32 hardware task watchdog reboots the device if any frame takes longer than
12 seconds, so a hung game cannot leave a player staring at a frozen screen, and
a low-priority monitor task samples frame times and heap once a second, logging
a stall long before that. After an unclean reset the breadcrumb -- which screen
was up, uptime, heap low-water mark -- survives the reboot and is printed on the
next boot.

---

## For educators

Braino is designed using research on how people learn, and these documents
set that out with sources. None of them claims Braino is certified, endorsed
or proven to work: no efficacy study has been done yet, and educators or
researchers who would like to run one are invited to
[open an issue](https://github.com/iamankushpandit/Gume/issues).

- [Learning design](docs/RESEARCH.md) -- the research behind the shared
  learning engine (spaced practice, retrieval, adaptive levels, feedback),
  with the code that implements each part and its limits. On the site as
  [Learning design](https://iamankushpandit.github.io/Gume/learning.html).
- [Standards alignment](docs/STANDARDS-ALIGNMENT.md) -- each game's
  learning objective and a self-assessed, intended mapping to Common Core,
  NGSS, C3 and the ISTE Standards for Students.
- [Privacy policy](PRIVACY.md) -- what is stored, what is sent, and how to
  erase it, built from [an audit of the code](docs/DATA-FLOWS.md). On the
  site as [Privacy](https://iamankushpandit.github.io/Gume/privacy.html).
- [What we promise, and what proves it](docs/TESTS.md) -- every promise
  these documents and the site make, with the test that proves it, the
  check a person makes where only a device can prove it, and the ones
  still open.
- [Certification checklist](docs/CERTIFICATION.md) -- what education
  certification programs ask for, what is covered, and how a reviewer can
  try Braino on a computer without any hardware.

## Privacy

No accounts, analytics, telemetry, or personal-data collection. The optional
Wi-Fi and Bluetooth LE features make only the limited exchanges described
below, and each one is listed. Scores, mastery data and the eight-week record
behind [Progress](#scores-profiles-about-and-system-info), which only the
administrator can open, live in the console's own storage and never leave it.

Wi-Fi connects only to reach an NTP server, to ask `ip-api.com`
to guess the time zone at each start-up until one is picked (the picker overrides it), and to make
the daily [update check](#the-update-check), which says nothing about the
device. You can skip Wi-Fi entirely. After the first clock set, automatic NTP resync is configurable
from 1 to 24 hours and defaults to 6 hours.

The battery diagnostic (*System Info -> Batt*) is held in memory and starts over
at every restart. It stores nothing in flash and adds nothing to what leaves the
device; its log lines go to the serial cable, or on a handheld to the log file
on its own card.

Group games, on a console with an HDMI socket (a Raspberry Pi Zero, the
RG40XX V, or a PC or tablet that has one, never an ESP32 board) -- Pin drop,
Draw and guess, Bluff quiz, Spelling bee, Number race, Which is more?, Name one
and Quiz time, played on the television with phones as the controllers --
answer phones in the room and add no request: the phones open a
page Braino serves, which turns away any connection from outside a private
network, a name given to join one is kept in memory only and gone about a
minute after its phone leaves the page, or ten minutes after a phone that fell
asleep or went out of range was last heard from, and
nothing leaves the room. It is not a fifth outbound flow, because
Braino makes no request for it. The page listens only once somebody presses
the phone button or the Group games tile, and stops again after ten minutes with no phone;
a television device with no other controls is the exception, and listens
from start-up so a phone can be its remote. Being on the same network is not
enough to drive the console: a phone becomes the remote only after typing the
four-digit code the television shows, and until then the one thing it can
press is an answer to a quiz played in a group: one of four equal buttons in
two rows while a game is on the screen, and nothing on any other screen. The
code is drawn afresh at each start, held in memory only and never stored or
logged; the
administrator can draw a new one from About, and three wrong codes, or three
wrong PINs typed on phones, make every phone wait 30 seconds. Such a console,
with no Wi-Fi network to be on, makes one of its own for the phones: WPA2,
its name and password drawn afresh at each start and shown only on the
television -- never logged or stored, and handed to the system's access point
on a pipe rather than in a command line -- and it forwards nothing, its DNS
answering every name with the console's own address; it stops once the console
is on Wi-Fi. On such a console About's radio page says the Wi-Fi is for the clock
and the phones, and its **Phones in the room** page says the rest, reading
whether the page is up, whether it is on the console's own network, and the
code from the console.

Games from a card, on the builds that run them (the ESP32 boards, the
RG40XX V's and the Raspberry Pi's card images, and Android tablets with a
card slot; never the Meta Portal+), are
programs somebody else wrote, so they are run shut in. A game can draw, read
the controls, play the console's sounds and keep files in its own folder on
its card, and that is all: it has no way to ask the internet for anything, to
read another game's folder, a player's name, the Wi-Fi settings or anything
in the console's storage, to write to the console's storage -- nothing it
does is kept there, not even a log -- or to draw outside its own part of
the screen. With Bluetooth and Nearby both on, a game for two
consoles sends its moves the way the built-in ones do -- a game number and a
few small numbers, on the same beacon -- and nothing else. Its files are
named by the console's generated id and a number the console drew for the
player, never a name, and they leave with the card (on an Android tablet,
in Braino's own folder on that card, which Android deletes if Braino is
uninstalled). Only the administrator
is shown a card's games until the administrator gives one to a player, and
while anybody else plays a game nobody was given is not even read. What is
given is that file: if it changes on the card, no player has it until the
administrator gives it again.

**The console keeps a record of what it asked the internet, and shows it to
you.** *System Info -> Traffic* lists every NTP time query, time-zone lookup
and update check from the last 31 days: when, which server, the status and
size of the answer, and a short summary of it -- the offset ip-api.com gave,
the version the update check found. It is kept in the console's own storage
(about 2 KB), the oldest dropped first after 31 days or past 128 entries, and
it is never sent anywhere: it adds nothing to what leaves the device. It
keeps summaries, not replies, and nothing that identifies your network or
you -- no IP address, no network name, no place. The time-zone lookup asks
ip-api.com for the offset alone, so no address or place comes back to keep.
The Bluetooth beacon is not a request and is not listed; see below. Only an
administrator can open System Info, and a factory reset clears the record.

On your own network every ESP32 board gives the router the same name,
`braino`, so the router's list of connected devices says what it is and not
which one. A console started from a card image gives the router no name.
The router also sees the console's Wi-Fi hardware address, as it does for
anything that joins it.

### Where the Wi-Fi password is kept, and what that is worth

In the ESP32's own flash, **in plain text**. It is stored once -- the Wi-Fi
stack's habit of keeping a second copy of its own is switched off, and `Forget`
removes the one that releases up to 5.10.0 let it keep -- and nothing ever
sends it anywhere: not over the radio, not over the cable, not to the screen.

`Forget` and *Reset device* also take the console off the network there and
then. What `Forget` removes can still be read out of the flash, over a cable
and with the right tools, until something else is stored in its place; *Reset
device* erases all of that flash. So reset a console before you give it away.

It is not encrypted, and saying it plainly is better than implying otherwise.
Encrypting it would need a key, and a key stored in the same flash protects
nothing at all: this firmware is open source and published as a binary anyone
can download, so a key inside it is a key everybody has. Real protection here
means the ESP32's own flash encryption, whose key lives in one-time fuses the
CPU can use and software cannot read -- the same shape of answer a phone gives,
where the file is encrypted with a key held in hardware rather than by the app
that wrote it. That is not switched on: it is burned into each chip
individually, cannot be undone, and would stop the web installer from being
able to flash that board again.

So: someone who picks the device up, opens the case and attaches a USB cable
can read the network password out of it, the same as they could from most
hobbyist hardware and from a router's own flash. Someone across the network
cannot. If that trade is wrong for where you keep yours, the honest fix is
flash encryption rather than a scrambled string, and it is worth opening an
issue about.

### The USB cable

A computer connected by USB can ask the device what it is (board, firmware
version, an id the firmware generated) and what its settings are (as counts
and on/off flags), and gets nothing about a player. With the admin PIN, the
same one the device asks for on screen, it can also change settings, list the
players' names, and read or set the level of the player in use. It never
answers with a score, the Wi-Fi network's name or its password, PIN or no
PIN. Nothing about this involves a radio.

### The card images (the RG40XX V and the Raspberry Pi)

Each card holds Braino and the Linux under it, and nothing else: no other
program on it uses the network, and there is no login or remote access of any
kind. Only Braino starts Wi-Fi: to join the network chosen on its Wi-Fi
screen, or, on a television with no network to be on, to make its own for the
phones, which reaches nothing beyond the console. The one thing that answers a
connection is the phones' page described above.

On a network it makes the same three requests a board makes over Wi-Fi -- the
clock sync, the time-zone lookup at each start until a zone is picked, and
the daily update check -- from the same code, and sends nothing in them that
a board would not. Its Bluetooth beacon is a board's opt-in beacon, built by
the same code and off until it is switched on in Settings; it advertises from
a random address the device made up, never the chip's own. The card has no
IPv6 at all, because a Linux system's default IPv6 address is built from the
Wi-Fi chip's hardware address, and when it asks the router for an address it
sends no name, no client identifier and no software version. The router and
other devices on the same network still see the Wi-Fi chip's hardware
address, as they do for a board and for every other Wi-Fi device; it does not
leave that network.

Profiles and scores are kept on the microSD card, which any laptop can read,
so the Wi-Fi network's name and password and the admin PIN are **encrypted**
before they are written to it. The key is derived from the console's own
processor serial, read each time Braino starts and never written down, so the
card read on a computer, or moved to another console, shows only scrambled
bytes. What this does not stop is someone with the whole console who knows
where to look: the code is open, so they can derive the same key -- about the
same effort as reading a board's flash. If the processor serial cannot be
read, the console does not fall back to writing the password readably; it
asks for it again after a restart. The part of Linux that holds the network
has the password in memory only, and `Forget` and *Reset device* clear it
there too, so the console leaves the network at once. What they erase is also
written over on the card, as every setting and score is when it changes; what
a memory card keeps for itself as it moves data about, no program can reach.

### The update check

Once a day, a console with Wi-Fi configured downloads one small file listing the
current firmware version of every supported board, compares it with its own
version, and — if there is something newer — says so in a notice and on
*About -> Updates*. **Braino never updates itself.** Nothing is downloaded,
nothing is installed, and no firmware image is fetched; a person decides, and
does it from the web installer.

The request **says nothing about your device**. It carries no version, no board
model, no profile and no query string, so it is byte-identical to the request
every other Braino makes — which is exactly why the file lists all boards rather
than being fetched per board. What it unavoidably reveals is the same thing any
web request reveals: an IP address, and that something asked.

While a [game from a card](#games-from-a-card) is open the check waits,
and it runs once the game is closed.

Three honest notes. The check has no switch of its own: it stops when the time
is turned off or Wi-Fi is not set up. On an ESP32 board it needs about 60 KB
of free memory; with less it is not made, *System Info → Traffic* lists it as
*not sent*, and the console tries again half an hour later. And the address
shown to you is compiled into the firmware, never taken from the downloaded
file, so a tampered response can at worst display a wrong version number; it
cannot point you somewhere else.

### Android (the Galaxy Tab A and the Meta Portal+)

On Android, Braino is the device's home screen and makes the same requests a
board makes, from the same code. Its Bluetooth beacon is a board's opt-in
beacon, built by the same code, off until it is switched on in Settings, and
carrying the same bytes. Android lays the advertisement out itself, so two
things differ: it advertises from a private address Android makes and rotates,
never the radio's own, and the beacon's `Braino-<id>` name is sent as the
tablet's Bluetooth name, which Braino sets while the beacon is on and puts back
when it stops. Listening for other consoles needs Android's location
permission and the device's location switched on, which Android puts in front
of Bluetooth and Wi-Fi scans. Where one is missing Nearby, Settings and the
first-time setup say so, with a button to Android's question or page. Braino
looks whether location is on and never reads where the device is.

Two settings are the device's own rather than copies of them, and nothing
about either leaves the device: Braino's volume slider sets Android's media
volume (and follows the volume keys), and its brightness slider sets Android's
screen brightness when the install has let it change system settings. A new
install starts both at medium, like any new console. The
Wi-Fi screen reads the network Android is on from the device's own list of
saved networks, so it can name it with location switched off.

On a tablet with a card slot, Braino holds Android's storage permission to
read a card's `apps/` folder. It keeps those games' saves in its own folder on
the same card, and reads nothing else on the card or in the tablet's own
storage. Its log names a card by its place in the list, never by
the path Android mounts it at, which carries the card's serial number. The
Portal+ takes no cards and looks at no storage.

### The BLE beacon

The beacon is **off by default** and opt-in from *Settings -> Nearby -> Beacon*. When it is
on, the launcher header shows the Bluetooth sign -- drawn **only** while the radio
is genuinely advertising, so it is never a question of whether an icon looks
greyed out. It stands with this console's tag at the head of the header's
top row, in both orientations, and nothing else in the header moves as
it comes or goes.

With Nearby off, what goes on air is a device name and a hardware id. That is
all:

| AD type | Contents |
|---|---|
| Flags | LE General Discoverable, BR/EDR not supported |
| Complete Local Name | `Braino-A4F2` |
| Manufacturer Data | company `0xFFFF`, `"BR"`, layout version, two MAC bytes, flags |

The id is the last two bytes of the factory Bluetooth MAC -- a hardware serial,
stable so you can recognise your own device in a scanner. Nobody types it and it
is not derived from anything a player entered. Advertising is **non-connectable**:
there is no GATT server, so there is nothing to connect to.

**Consoles can play each other over it.** When players start a game from the
Chess, Go, Sea Battle, Ludo, Backgammon, Mancala, Mosaic, Mirabble or Vepoly lobby, each console advertises its latest turn: a
session number, a move number, two small numbers saying what was played, and
how far it has caught up with everyone else. In Chess the two numbers are
squares; in Ludo they are a seat and a token, in Backgammon the point a checker
left and the point it reached, in Mancala the pit that was sown, in Mosaic
which tiles were taken and the row they went to (the tiles themselves are never
sent), in Vepoly the choice made -- roll, buy,
pass, build, pay the Jail fine or end the turn -- and the street built on;
money and Lucky cards are never sent, and the dice are never sent at all
-- every console at the table works each roll out for itself and checks every
move against it. In Mirabble they are one tile's letter and square at a time,
and the racks are never sent: both consoles deal the same bag and refuse any
tile the other player does not hold. Nothing about the format is specific to one game, which is why
it talks about turns rather than pieces. That is all — no name, no profile and no
score travels with a move, and the moves occupy the same four bytes the best
score normally uses, because the advertisement is already full at 31 bytes.
Ludo seats up to four consoles; that uses the same turn, read by more consoles,
and adds nothing to what any one of them transmits.

**Each lobby shows the room.** Every console nearby is a row saying what it is
doing -- inviting you, asking somebody else, playing whom, or free -- all read
from what consoles already advertise. An invitation stays on the air until it
is answered or taken back, so the other player can take their time; Go's says
which rules and board it offers, inside the session number it already carries.
A game across consoles is saved as the console's, not the player's, so it is
still there after a change of player or a power cut, for Guest too.

**If the other console goes quiet, the game pauses and says so.** A battery
going flat or a young player walking into the next room cannot send anything, so the
only sign is that the beacon stopped. After about fifteen seconds without hearing
the other console every nearby game pauses, names who it is waiting for and
for how long, and offers Keep waiting or End game; after 45 seconds it says out
of range. Waiting has no limit -- the game is saved after every move -- and a
console that comes back into range picks the game up where it stopped, because
each console's latest move is still on the air. Going Home does not end a
game either: it is saved, the last move stays on the air, and opening the game
again carries on. Only End game ends it. Ending from that card tells the
other console, if it returns, that the game is over. At a Ludo table the whole
table pauses for one quiet console, and once it has been out of range for 45
seconds the host is offered *Play without* it: that seat becomes a computer
seat the host plays, announced to the table as an ordinary numbered turn, and
the console that left is sent back to its lobby if it returns, told why.
Nothing new is transmitted for any of this: it is worked out from the beacon
not being there, and the takeover is a new meaning for a field the moves
already use. The one silence that can be seen coming is your own: when the
battery is low, every nearby lobby says so before a game starts.

Consoles can be given names, and a name is what you see on screen -- but a name
is stored on your own device and is never transmitted. The advertisement is
identical byte for byte whether every console you know is named or none is.

It is a **broadcast**, and worth being plain about: anyone in range with the
right software hears the moves, exactly as they can already hear that a device
is present. Only the consoles in the game act on them. Every move received
is checked against the receiver's own board and discarded unless it is legal
there, so a bad actor cannot corrupt a game — at worst they can be ignored.

**Not broadcast:** player information, player name, profile name, location, Wi-Fi
credentials, Wi-Fi SSID, IP address, game progress, usage history.

That list is structural rather than a promise. `buildPayload()` emits a name AD
and a manufacturer AD and nothing else, and nothing profile-scoped is reachable
from the radio path at all.

### What Nearby adds, and only while it is on

[Nearby](#nearby) is a second opt-in on top of the beacon. While it is on, two
more fields join the manufacturer data:

| Field | Contents |
|---|---|
| Open game | An index into the playable-game list — `12` is Maze |
| Best score | This device's best score for that game |

While it is off, those fields are **absent from the payload** rather than
present and zeroed: the manufacturer block is five bytes shorter and the flag
bit is clear. "Not transmitted" has to be structural to be worth claiming.

A **poke** adds one more thing, and only for the few seconds it is on air: the
device id being poked, plus a counter that lets the target tell a repeat from a
new poke. A **find** is that same poke with one spare flag bit set, so it adds
nothing further at all -- what differs is entirely what the *receiving* console
does about it. That id is not new information on the radio — it is the same id that
device is already broadcasting as its own name. Because the payload is already
full, the poke *replaces* the best-score bytes while it is live rather than
being added to them.

Neither field says who is playing. There is no name, no profile, and no way to
get from a score back to a player — the exchange is a leaderboard with nobody's
name on it. Listening is passive, so a console that is only watching transmits
nothing extra.

*System Info -> BLE* reports **Open game** and **Best score** as `Broadcast` or
`Not Broadcast` read from the same structure the controller was handed, so that
row cannot disagree with the radio — including the moment a poke has displaced
the score, where it reports the truth rather than the setting.

### You can check all of this on the device

<p align="center">
  <img src="docs/screens/systeminfo-ble.png" width="420" alt="System Info: what BLE is broadcasting">
</p>

*System Info -> BLE* shows whether advertising is currently active, the actual
name being advertised, every decoded field of the manufacturer data, the privacy
list above, and -- under *Show advanced* -- the interval, TX power, advertising
type, controller address and a **hex dump of the bytes actually on air** (27 of
the 31 legal bytes with Nearby off, all 31 with it on, 30 while a poke is being
transmitted).

Turn the beacon off and the same screen says *Broadcasting: Nothing*, relabelling
the identity block as configuration so nothing reads as being transmitted when it
is not.

None of that is UI copy describing the payload from memory. There is one
authoritative structure -- `BleBeacon::Advertisement` -- which is compiled into a
raw byte buffer, handed to the controller verbatim, and read back by the screen.
The display and the radio cannot drift apart. The contract is written down in
[`docs/BLE_BEACON_SPEC.md`](docs/BLE_BEACON_SPEC.md).

The governing principle: **if the device transmits something wirelessly, the
owner should be able to see what it is transmitting, from the device itself.**

---

## Version

Current release: **5.17.0-SNAPSHOT**. See
[CHANGELOG.md](CHANGELOG.md) for what has changed since.

---

## Build and flash

```bash
pio run -e app -t upload
```

Requires **PlatformIO**. The partition table, `partitions.csv` (3.5 MB for the app), is already set in
`platformio.ini` — the default 4 MB scheme gives the app only 1.31 MB, which is
less than half of what Braino needs.

Dependencies resolve automatically. These are all the libraries of other
people's that any build compiles in; their licences and holders are under
[Credits and licensing](#credits-and-licensing), with what the ESP32's own
platform brings into its images.
[`tools/third_party.py`](tools/third_party.py) is the list, and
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

The console is on the [web installer](#install-it-without-a-toolchain), one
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
in [host/consoles/](host/consoles/) listing the controls on its case. Each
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
Compatibility screen (see [The games](#the-games)).

When Braino sleeps it switches off the console's backlight, its Wi-Fi
and three of its four cores, and any button wakes it; Wi-Fi
takes a few seconds longer to come back. With **Deep sleep** on, 15 minutes
asleep suspends the whole console, and the power button wakes it. The light ring around the sticks doubles as a battery
gauge, red through orange to green, shown while the charger is in and for a few
seconds after it comes out or a stick is pushed. [host/CLAUDE.md](host/CLAUDE.md) explains how it works, how to put it on
a card, and what differs from a board.

The RG40XX V also has a **card image that is nothing but Braino**: no muOS
or any other system underneath, no menu, no login, and no text on the screen
from power-on to the splash. It is built from source with Buildroot --
mainline Linux 7.2 with ROCKNIX's H700 support, U-Boot, and Braino drawing
straight to the panel with no GPU driver -- and is 17 MB to download.
[host/rg40xxv/README.md](host/rg40xxv/README.md) explains how to build it and
what is on it.

The **Raspberry Pi Zeros** have card images of the same kind, built from
source the same way: a 32-bit one for the Zero W and Zero WH, and a 64-bit
one for the Zero 2 W. [host/rpizerow/README.md](host/rpizerow/README.md) and
[host/rpizero2w/README.md](host/rpizero2w/README.md) explain them.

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
| `wasmspike`, `wasmspike_e32r40t` | E32R28T-1, E32R40T | Measuring [games from a card](#games-from-a-card) |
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
| A notice | `notice "<words>"` shows the words as a [notice](#notices) for six seconds, to look at one on a panel; `notice ""` takes it down |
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

## How a change is checked and a release is made

Everything runs in GitHub Actions, on a clean runner, from the commit itself.
Nothing is built on a maintainer's machine and uploaded.

The whole way, from a pull request to a release:

```mermaid
%%{init: {"flowchart": {"nodeSpacing": 14, "rankSpacing": 20, "padding": 9, "wrappingWidth": 260, "subGraphTitleMargin": {"top": 0, "bottom": 6}}}}%%
flowchart TB
  accTitle: How a change is checked and a release is made
  accDescr: From a pull request into dev, through its checks, to main, and from a version tag to what is published. The text below the chart says the same in words.

  pr(["A pull request into <b>dev</b>"])
  first["First: the repository's<br/>rules, and which jobs<br/>the change needs"]
  subgraph together["Then, at the same time"]
    direction TB
    boards["Boards built, each<br/>started in an<br/>emulator, and every<br/>screen opened there"]
    pc["PC program: every<br/>screen opened,<br/>without and with<br/>card games"]
    host["Every host test"]
    android["Android compiled"]
    games["Card games built"]
    update["Raspberry Pi update<br/>tried on made-up<br/>cards"]
    pi["Raspberry Pi images<br/>built, and started<br/>in an emulator"]
    rg["RG40XX V image<br/>built, not started"]
    boards ~~~ host ~~~ games ~~~ pi
    pc ~~~ android ~~~ update ~~~ rg
  end
  verify["<b>verify</b>: did it all pass?<br/>The dashed boxes run on<br/>their own, for a change<br/>to the platform, and it<br/>does not wait for them"]
  dev(["<b>dev</b>: checked again,<br/>with every board"])
  hand["By hand, on real devices:<br/>touch, sound, radios,<br/>the RG40XX V's start"]
  prmain(["A pull request into <b>main</b>:<br/>the same checks"])
  main(["<b>main</b>: the website is<br/>built from it alone"])
  tag(["A version tag"])
  again["All of it again from the<br/>tag, dashed boxes too"]
  publish["Everything passed:<br/>one job publishes"]
  images["1. the card images"]
  release["2. the release, with<br/>every board's firmware"]
  site["3. the website"]
  pr --> first --> together --> verify --> dev --> hand --> prmain --> main
  main --> tag --> again --> publish --> images --> release --> site

  classDef branch fill:#0969da,stroke:#0969da,color:#ffffff
  classDef gate fill:#1a7f37,stroke:#1a7f37,color:#ffffff
  classDef person fill:#9a6700,stroke:#9a6700,color:#ffffff
  classDef dashed stroke-dasharray:6 4,stroke-width:2px
  classDef frame fill:none,stroke:#848d97
  class pr,dev,prmain,main,tag branch
  class verify,publish gate
  class hand person
  class pi,rg dashed
  class together frame
```

GitHub keeps the toolchains, the compiled objects and the RG40XX V's finished
operating system between runs, so a run need not start from nothing. A pull
request that changes only documents builds no board.

**On every pull request**

- **The repository's own rules.** Every `tools/check_*.py` runs, found by
  name, so a new rule is enforced from the commit that adds it: the docs
  against the firmware (version, game count, build figures, screenshots, the
  site), every file's licence notice, the closed list of what leaves the
  device, no hardware address or public IP anywhere in the tree, theme
  contrast, translations, the frame and memory rules, the game catalogue.
- **The repository's About box against `.github/about.json`.** The file is
  changed in a pull request and the live box by the maintainer when the
  change is released, so on a pull request, a push to `dev` or a manual run
  a difference is a notice carrying the `gh repo edit` command that fixes
  it. On a push to `main` or a `v*` tag it fails.
- **Every board the change reaches**, each in its own job in parallel, named
  after the board. Which environments exist is read from `platformio.ini` by
  `tools/envs.py`; no workflow keeps a list. A change to a tool or a workflow
  that one of the checks below runs starts that check as well, so none is
  skipped over a change to itself (`tools/check_ci_inputs.py`).
- **Every ESP32 image it built, started in QEMU, and Braino walked in
  it.** Espressif's emulator models the chip, its flash, its serial ports
  and a plain virtual screen. Each merged image, the
  file the web installer writes, is put at the start of an emulated flash;
  it passes only if the bootloader reads the partition table, finds and
  verifies the app in its partition, and the app starts and prints its
  first line. An app too big for its partition, a partition table that
  does not match the app, or a missing part fails here, before anybody
  flashes it. Then a build made for the emulator, `env:qemu` (the 2.8-inch
  board's firmware with nothing the emulator cannot answer), is booted
  until Braino answers `identify` on its serial console with the commit it
  was built from, and a few commands that only read. Then the same build
  is walked: it draws into the emulator's screen and takes taps from its
  second serial port, and every game is opened as Guest and every system
  app as the administrator, each screen photographed. A reset, a crash, a
  frame past the watchdog's stall line, a screen that leaves memory short, a
  blank screen or a press that changed nothing fails it, and the pictures
  are kept with the run. The chip's own watchdogs are switched off there,
  because on a busy machine the emulator's clock runs late and they reset a
  console that is well; a hang is found by Braino's stall line and by the
  check's time limits instead. Last, Word Search is played there by the very
  test that plays it on the PC, once by keys and once by touch; the setup is
  gone through first, and whatever that chip lacks -- phones, radios, a
  speaker -- is listed as left out, with the reason. And the storage the
  players' records are in is filled to the last block, and one more record is
  written: the console must stay up and keep it. **What still needs a
  board:**
  the real panel's controller and its SPI timing, resistive touch and its
  calibration, sound, the radios, the SD card and the battery, none of which the emulator has (`tools/esp32_qemu.py`).
- **Every host test.** The rules of the games, the courses, the audio
  synthesiser, the layouts and the wire encodings are plain C++ and are
  compiled and run as they are: each test in `test/host/` states its own
  build line, and a test without one fails.
- **Every screen, walked.** The PC build is `src/` unchanged, which makes it
  the emulator every platform shares. `tools/walk_test.py` starts it with
  the sanitizers on and presses a remote's keys through the first-time
  setup, every game, every system screen, the PIN pads, the lock screen and
  the group games, as Guest, as a player and as the administrator. A control
  that cannot be reached, a screen that cannot be left, a crash or a
  sanitizer's report fails the pull request. Each walk uses a port and a
  folder of its own, so two on one machine cannot press each other's
  keys, and it waits for the program rather than for the clock. The tests
  themselves say only "press this, expect that": what starts Braino and
  presses is a driver, one for each kind of machine, so a test is written
  once ([docs/TESTING-A-PLATFORM.md](docs/TESTING-A-PLATFORM.md)). The PC build
  has one and the emulated ESP32 has one.
- **Every screen walked again, with card games on.** Every Linux card image
  runs games from a card, which the desktop program leaves out, so a second
  walk builds it the way the card images do and puts a card game in its
  apps folder: Tap Square, the game maker's starting game, compiled from
  `wasm/tapsquare/`. It fails unless the administrator's launcher offers
  the game and it opens and is left like any other, and unless Guest's and
  a player's launcher do not offer it.
- **Only what the change can reach.** Both walks run when a change reaches
  the PC build or the walk itself. A change to shared code, or to a file the
  checks do not know, walks every screen. A change to one game walks that
  game, the screens every game shares and any other test that plays it. A
  change to documents walks nothing. Only a pull request into `dev` is
  measured this way: one into another branch, and a bundle of several
  (`integration/...`), is tested whole, because its result stays with it when
  it is pointed at `dev`. The top of each run says in plain words what runs, what is left
  out and why (`tools/choose_tests.py`), and a push to `dev` does not walk
  again what its pull request has just passed with. **Everything runs
  together every night** on `dev`, if it has changed, and always before a
  release. A night that finds a fault ends red. GitHub starts a nightly run
  from `main` alone, so there is none until the release that brings
  `nightly.yml` to `main`; until then `ci.yml`, started by hand on `dev`, walks
  everything.
- **Side by side.** The tests of the PC build share one runner, four at a
  time (`tools/pc_tests.py`), because most of their time is waiting for the
  console. Once a week each runs three times on a computer kept busier than
  usual, and any that does not pass every time is named, so that it is
  mended rather than run again.
- **Started as the consoles that lack something.** After each walk
  `tools/walk_consoles_test.py` starts the same program as a Raspberry Pi,
  whose only screen is a television, as an Anbernic RG40XX V on a panel of
  its size, and with card games on as a Meta Portal+, which takes no cards.
  No emulator has the RG40XX V, so this start is its test. It fails if the first is asked or offered
  which way up its screen is, or if the second shows Expansions, a card's
  game or About's page about them.
- **The Android build.** The same `src/` is compiled for both Android
  processors with the NDK, and the Java beside it against the SDK. Its
  compiler refuses things the others let through. Then it is compiled once
  more for the processor of Google's Android emulator, and Word Search is
  played there by the test that plays it on the PC, with a finger's touch
  going through Android itself. That app is thrown away with the machine it
  ran on. At night and before a release the rest of the walk is played there
  too, in five parts side by side: every game as Guest, the administrator's
  screens, the group games, the opening cards and the ring. The longest takes
  about half an hour, so a change does not wait for them.
  Nothing is published: the APK for a tablet is built by hand.
- **Every game from a card.** Each game under `wasm/` is compiled from its C
  source, and the ones a release ships are packed as they go on a card
  (`tools/pack_card_games.py`). One that no longer builds fails the pull
  request.
- **The game maker's two installers**, when a change reaches the game
  maker. The Windows one is built from source with Inno Setup on a Windows
  runner, then installed as a person would, without an administrator; the
  game maker is started and its page asked what its first start would
  download; then it is uninstalled, and the run fails if anything of it is
  left. The FydeOS one is built from source and tried the same way in
  fresh Debian 12 and 13 containers, as an ordinary user, started and
  stopped from its launcher entries, and uninstalled twice -- keeping the
  model and the games, then deleting them -- until the home folder is as it
  was.
- **The card updater, run on made-up cards.** On a Windows runner,
  `tools/pi_update_test.py` makes small card images with a players'
  partition on them and updates them with the file a release ships, started
  as a double-click starts it. The
  players' partition must be the same byte for byte afterwards, and an
  update with a wrong checksum, the other board's update, a card that is not
  Braino's, a card laid out another way and a disk of the computer's own must
  each be refused with nothing written. It uses no real card, so finding one
  in a reader, locking it and Windows' own questions are tried by hand.
- **One required check, `verify`,** judges all of it, so a documentation-only
  change and a change to every board wait on the same name.

**The card images**

- The Raspberry Pi's two images, 32- and 64-bit, are built from source with
  Buildroot on every push to `dev` or `main` that reaches what they are made
  of. **A pull request builds them only when it changes the platform**: the
  images' own trees, Braino's code for Linux, `src/hal/`, `include/`, a
  library's version or the scripts that build them (`tools/card_inputs.py`).
  A game, a screen or a translation is the same program on every console, and
  the walk above has tried it. If an image then fails on `dev`, the run opens
  an issue saying so, and closes it once the image is built again. Usually
  only Braino is built, on a system an earlier run on `dev` or `main` stored,
  which takes three to five minutes; when the system
  itself changed, and every Monday, everything is, in 70 to 100 minutes.
  The two run side by side, and nothing waits on them: they are not part of
  `verify`.
- Each Raspberry Pi image is then **booted in QEMU until Braino answers**:
  the kernel starts, the read-only system mounts, the image's own scripts
  run, Braino starts with no screen, and it replies to `identify` on its
  serial console with the commit it was built from. An image that does not
  answer is not kept. The update that keeps the players is then taken out
  of that same image (`tools/pack_pi_update.py`): its boot and system
  partitions, byte for byte, with their checksums.
- The RG40XX V's image is built by the same rule, and in
  full once a week, so an upstream download that has vanished is found on a
  Monday. QEMU has no model of the RG40XX V, so its card is built and not
  booted; the Braino program on it is the one the Zero 2 W's image boots.

**A release is a tag, and nothing is published until everything has passed**

- Pushing `v<version>` starts one run that does all of it from the tag's
  commit: it refuses a version the firmware itself calls a snapshot or a
  tag that disagrees with it, runs every repository check and compares the
  About box; walks the PC build with the sanitizers, as it is and with
  card games on, and runs every host test; compiles Android; builds every product board
  and starts each image in QEMU as far as its app, boots `env:qemu`
  until Braino answers and walks every screen of it; builds both Raspberry
  Pi images and boots each until Braino answers; builds the RG40XX V's
  card; runs the Raspberry Pi card update on made-up cards; and builds
  every game from a card. The game maker's Windows and FydeOS installers
  are held back from the release: a tag does not build them, and nothing
  of them is published.
- Only when every one of those has passed is anything published. The cards
  go first, each its own release on its own tag at the same commit, with
  the update that keeps a card's players and its corresponding source: the
  RG40XX V's and both Raspberry Pi cards. Then the release itself, with the
  notes lifted from `CHANGELOG.md`, every ESP32 image and the games from a
  card, with their checksums, and the licences of every library in the
  images.
- The website is rebuilt last, from the same firmware, with the installer
  and the older releases it still offers. It is not deployed while any
  release of the version on `main` is missing, so the Install tab never
  links to a card that is still being built, and no console is told about
  an update before it can be downloaded.
- A tool, `tools/check_release_gate.py`, fails if the release stops waiting
  for any of these, if one of them is switched off, or if anything else
  starts publishing. Another, `tools/check_release_run.py`, runs the
  publishing steps themselves against a stand-in for GitHub: a release that
  goes through, and one that stops part-way and is finished by hand.

**What is not emulated yet.** On the ESP32 boards the emulator has a plain
virtual screen that takes taps, and nothing else a player sees, touches or
hears: not the board's own panel or touch, no sound, no Wi-Fi or
Bluetooth, no battery, no SD card. The RG40XX V's card is built and not
started. A Raspberry Pi card is started, and its console tried over the
serial port, but the emulator has no television, Wi-Fi or sound for it.
Android's emulator is not the Portal+ or the Tab A: no Bluetooth, no sound,
no turning. All of them are checked on the devices before a release. For the
ESP32 boards `python tools/board_regression.py` does the part a cable can, on
all of them side by side: Bluetooth and Wi-Fi away and back, sleep, and a card
game opened fifty times, beside the figures of the last version.

## Layout of the code

```
include/
  BoardProfile.h        the contract every supported board fills in
  BuildStamp.h          which build this is, and why the time is not a -D
  BoardConfig.h         selects one board profile; derives the screen constants
  boards/
    e32r28t1.h          the 2.8-inch board: pins, rotations, battery divider
src/
  main.cpp              bringup entrypoint + normal app setup/loop
  BuildStamp.cpp        branch/commit/build time; rebuilt every build
  wifi_diag.cpp         standalone radio test (env:wifidiag only)
  battery_diag.cpp      standalone battery/ADC calibration tool (env:batdiag only)
  s3_diag.cpp           standalone ESP32-S3 bring-up probe (env:s3diag only)
  diag4.cpp             standalone bring-up probe: 4-inch ST7796 and
                        3.2-inch ST7789P3 (env:diag4, env:diag32p)
  audiodiag.cpp         standalone DAC audio bring-up probe (env:audiodiag only)
  catalog/
    GameListings.cpp    every game's listing -- title, icon, blurb, score,
                        place -- apart from the game's code
    GameListings.h      one accessor a game
  engine/
    AppCapabilities.h   system-app capability flags
    AppRegistry.cpp     authoritative app registry + instance bindings
    AppRuntime.cpp      runtime loop, transitions, view state
    AppRuntimeContext.cpp  what screens call: storage, sound, capabilities
    AppRuntimeLauncher.cpp  LauncherApp paging, grid, header UI
    AppRuntimeLauncherTiles.cpp  one tile's icon and labels
    AppRuntimeLauncherRail.cpp  the A-Z rail, and the one text size
    AppRuntimeSelector.cpp  the d-pad's selector, on a board with keys
    AppRuntimeControlsLog.cpp  the screen in words, for a test in the
                        emulator alone; in no image for a board
    AppRuntimeScreenSaver.cpp  screen saver and panel sleep/wake
    AppRuntimeLock.cpp  hold-to-unlock guard on the way back
    AppRuntimePose.cpp  auto-rotate: the screen turns when the device does
    AppRuntimeKeep.cpp  the game a player left, kept until another opens
    AppRuntimeProgress.cpp  what was played, into a player's weekly record
    AppRuntimePractice.cpp  each player's practice record, kept per game
    CarryOnScreen.cpp  the Carry on? / New game question on the way back in
    SplashScreen.cpp  the card every game opens with: icon, title, subtitle
    SearchScreen.cpp  the launcher's search: a field, the matches, the keypad
    GameSearch.h      which titles a few typed letters find, and in what
                      order (pure, host-tested)
    SetupFlow.h         the first-time setup's order, resume and who is asked
    SetupScreen.cpp     the setup and the tour as one screen: steps and presses
    SetupDraw.cpp       its frame, progress bar and controls
    SetupFooter.h       the row of four buttons under a step, shared out by
                        the words of each language; pure, host-tested
    SetupSteps.cpp      its one-choice steps: screen, Wi-Fi, sound, nearby
    SetupEntry.cpp      its typed steps: a name, and the administrator's PIN
    SetupPlayers.cpp    its players, and the games each of them sees
    SetupTour.cpp       the administrator's tour, drawn over the real screens
    GameSubjects.cpp    the subject each game is in, for giving games by subject
    GameSets.h          what one press of the setup gives a player: a subject,
                        all the games, the apps, never a game from a card;
                        pure, host-tested
    TourCard.h          the card on a page of the tour: where it goes and how
                        many lines it has room for; pure, host-tested
    GroupGames.h        the group games' tile, first on the launcher where a
                        console has HDMI
    GroupGamesEsp32.cpp   a board's answer: there is none
    GameNeeds.cpp       what a game needs beyond pressing (drawing, dragging,
                        quick taps, typing, colour, a fast screen)
    UnplayableGames.h   which games this console cannot play, and whether the
                        launcher lists them; pure, host-tested
    Compatibility.h     the words for each need and the consoles that give
                        them; pure, host-tested
    CompatibilityScreen.cpp  what a dimmed tile opens: needs, this console's
                        answers, where the game does play
    AppRuntimeSetup.cpp  when the setup opens, and the one way it ends
    AppRuntimeNotify.cpp  notices: where one goes, and what a press on it does
    AppRuntimeIdentity.cpp  boot banner: which board, which build
    AppRuntimeOnScreen.cpp  what kind of screen is up, for code outside the
                        runtime that has to know
    ScreenKind.h        the rules it is asked by: a game, or a pad that asks
                        for the PIN (pure, host-tested)
    AppRuntimeLights.cpp  the console's light test: each light, by name
    AppRuntimeNearby.cpp  the nearby-play calls an app is given, forwarded
    AppRuntimeConsole.cpp  serial console: one command table, PIN-gated writes
    AppRuntimeConsoleSettings.cpp  console: get/set over one settings table
    AppRuntimeConsoleProfiles.cpp  console: players and their games (CRUD)
    AppRuntimeWasm.cpp  games from a card: finding them, the notices, `wasm` and `wasm-put`
    ConsoleText.h       console argument parsing, allocation-free
    Game.h              base class; lifecycle + full vs partial invalidation
    LauncherApp.h      home screen lifecycle object
    GameCatalog.cpp     derived playable-game catalog view
    ScoreCatalog.cpp    derived scored-app catalog view
    NearbyPlay.cpp      anonymous peer scores, notifications, sharing switch
    NearbySession.cpp   games on nearby consoles: seats, invites, turns
    PeerNames.h         the ready-made names for a console, and how one is drawn
    Progress.cpp        per-item mastery, spaced repetition
    Savers.cpp          the screen savers beside Pong: flip, analog, digital, bounce, stars
    ScreenArena.h       the static RAM the open system screen and game are built in
    TouchSwallow.h      keeps the press that opened a screen from pressing it
    Course.h            a quiz as a course: the kept level, and a deck that
                        deals all of a level before anything repeats
    QuizQuestion.h      one question of any quiz, in one form (pure, host-tested)
    QuizProviders.cpp   which games give Mix Bag questions, or why not
    Heard.h             the note a game leaves: an answer, or a game finished
    PlayInsight.cpp     what Progress says of a record, and its rules (pure)
    PlayTable.h         what each level teaches, and what goes with it (pure)
    PlayRecord.cpp      eight weeks of play per game: how many, how right (pure)
    PracticeLog.cpp     thirty days of practice per level: right, wrong, time
    ContentLoader.cpp   optional SD-card config (everything has defaults)
  vm/                   what the console draws for a card game (pure, host-tested)
    Picture.h           a picture from a game's own file, row by row
    Shapes.h            a list of lines, discs, rings and triangles, filled
    Pages.h             the pieces of a file in memory, each held to its sum
    Vm.h                what the console lends a game: memory, a clock
  wasm/                 games from a card: WebAssembly games run by wasm3
                        (GUME_CARD_GAMES) -- see docs/WASM_SPIKE.md
    CardGame.h          a card game's folder and its listing (pure, host-tested)
    CardSign.h          who signed a card game, and what the administrator is
                        told of one Braino has not signed (pure, host-tested)
    CardKeys.h          the public keys a signed card game is checked with
    SignCheck.cpp       does a signature hold: Mbed TLS, on every platform
    CardLook.h          when an ESP32 board lists its card again (pure, host-tested)
    WasmShelf.cpp       the card's games as launcher tiles
    ExpansionsApp.cpp   Expansions: what the card brought, and whether it plays here
    CardScores.cpp      a card game's best scores, read for the Scores app
    CardBench.h         what only a bench image does: bare files, wasm-put, the log
    WasmApp.cpp         loads, links and runs one app; the log, on a bench
    WasmLog.h           how much an app may make the console log (pure, host-tested)
    WasmClip.h          where an app's drawing may land (pure, host-tested)
    WasmMemory.h        free memory, the chip's own and a board's extra
    CardCalls.cpp       every call a card game can make, in one table, by number
    NoPicture.h         "Picture not found", where a card game's picture is missing
    WasmDraw.cpp        the host API's drawing, input and time
    WasmPlay.cpp        the host API's storage, sound and nearby play
    WasmFiles*.cpp      where the games are: the card's /apps, else the data partition's
    WasmStack*.cpp      the interpreter's own native stack
    WasmDepth.h         how deep an app may go before it is ended (pure, host-tested)
    CardSaves.h         the best score, held until there is room to write it (pure, host-tested)
    CardFiles.h         a game's data files, named in its game.wasm (pure, host-tested)
    WasmBudget.h        how much memory an app takes, and must leave (pure, host-tested)
  games/                one .cpp/.h pair per game and per system app; a quiz's
                        ...Quiz.h is how it is asked outside its own screen
    MixBagDeal.h        whose question comes next (pure, host-tested)
    MixBagRun.h         the misses, the clock, the score (pure, host-tested)
    SettingsApp.cpp    Settings: lifecycle, the five tabs, touch routing
    SettingsPanels.cpp  the Device, Nearby, Power and Sound tab bodies
    SettingsPin.cpp     the admin PIN pad and the Admin tab
    CountryData.cpp     capitals, continents, difficulty tiers
    CountryDataTable.cpp  generated -- see tools/gen_country_facts.py
    ElementData.cpp     lookups over the 118-element table
    ElementDataTable.cpp  generated -- see tools/gen_elements.py
    ElementAtomTable.cpp  generated -- each element's shells and neutrons
    MazeData.cpp        maze layouts kept out of the redraw logic
    StateData.cpp       50 US states: code, name, capital, tier
    TraceGlyphData.cpp  letter/number stroke guides
    LetterTracer.cpp    finger-tracing engine shared by Trace, Cursive and Likho
    LikhoGlyphData.cpp  generated -- see tools/gen_likho_glyphs.py
    LikhoRowScreens.cpp the barakhadi: the letters to pick from, a row written
    LikhoRows.h         which rows are written and the sign left at (pure)
    LetterTracerArrows.cpp  where the numbered direction arrows go
    LetterTracerWords.cpp   printed words spelled out of the alphabet
    LetterTracerCopy.cpp    the copy beside the letter, the ball, which hand
    TracingHand.h           which hand, and when the buttons sleep (pure)
    CircuitSim.h        Circuits' arithmetic: nodal analysis of a small lattice
    CircuitsCourse.h    its twelve levels, every puzzle, and the verdicts
    MathCourse.h, MultiplicationCourse.h, CountingCourse.h
                        each course's levels, questions and wrong answers;
                        no Arduino, tested on a PC in test/host/
  hal/
    Board.cpp           board bring-up, profiles, layout/idle settings
    BoardAccess.h       narrow display/touch/storage/power/network/feedback facades
    BoardDisplay.cpp    TFT access, rotation, BMP blitting
    BoardTouch.cpp      touch ADC, calibration, coordinate mapping
    BoardButton.cpp     the BOOT key, debounced by the frame rate
    BoardExpander.cpp   AW9523 I2C expanders: the Attaky Core's touch reset, LED, parked ports
    BoardKeys.cpp       navigation keys (D-pad, Enter, Back): the board's and a gamepad's
    BoardModules.cpp    Board's side of the module table: battery, typed keys
    modules/            what is clipped on, found at boot -- one file a module
      Modules.cpp         the module table: probes, slots, what each provides
      KeyboardModule.cpp  a clip-on typing keyboard, scanned as two matrices
      GamepadModule.cpp   a clip-on gamepad: every key, held, as controls
      FuelGaugeModule.cpp the power module's gauge: MAX17048, INA226 or INA219
      ExpandFmAm.cpp      Expand: FM/AM, found by its tuner on its own bus
      ExpandLoraGps.cpp   Expand: LoRa/GPS, found by its GPS's sentences
      ExpandMediaIo.cpp   Expand: Media I/O (SD, sound), found by elimination
    HeldControls.h      the keys held this frame, directions in screen terms
    ControlJobs.h       which button does which job (shared with host/)
    BoardPower.cpp      battery telemetry, backlight, panel sleep/wake
    BoardNetwork.cpp    Wi-Fi credentials, timezone, NTP sync
    RadioRest.h         a radio given back a step at a time (pure, host-tested)
    CardFormat.h        can a card be read, from its first sectors (pure, host-tested)
    CardProbe.h         what is in the slot, asked before a card is mounted
    CardProbeEsp32.cpp  the boards' answer
    WifiAway.h          who wants Wi-Fi away: sleep, a card game (pure, host-tested)
    WifiHeld.h          how much memory Wi-Fi holds just now (pure, host-tested)
    JoinAgain.h         a refused join asked for again (pure, host-tested)
    BoardRadioDuty.cpp  Wi-Fi on demand: up for the time and the update check only
    BoardUpdate.cpp     is a newer firmware available (a notice, not an OTA)
    TrafficLog.cpp      every request to the internet, kept 31 days (pure)
    PlayerLook.h        a player's own theme and saver, or the console's (pure)
    BoardTraffic.cpp    where the traffic log is kept, and lwIP's SNTP answers
    PowerMonitor.cpp    where the battery went: the recorder
    PowerLedger.cpp     where the battery went: the analysis
    PowerProbeEsp32.cpp what an ESP32 board can measure of it
    PanelSize.h         how big the panel is: every platform's own answer
    PanelSizeEsp32.cpp  a board's: the profile's panel
    DevicePose.h        which way up the device is held, where a sensor knows
    DevicePoseEsp32.cpp a board's: no sensor, so no Auto
    ScreenTurns.h       whether the screen can be turned at all (a television cannot)
    ScreenTurnsEsp32.cpp  a board's: yes
    PanelLamp.h         whether the light behind the screen is ours to set (a television's is not)
    PanelLampEsp32.cpp  a board's: yes, with a backlight pin in its profile
    LevelReach.h        whether Settings' brightness and volume reach the whole device
    SoundSets.h         the sets of sounds beside the console's own, on Linux and Android
    LevelReachEsp32.cpp a board's: they do
    StartLevels.h       the sound and brightness a new console starts with (pure)
    SecretStore.h       how the Wi-Fi password is kept, for About's page on it
    SecretStoreEsp32.cpp  a board's: readable, in plain flash
    ScreenPin.h         keeping the screen on Braino, where a platform can pin it
    ScreenPinEsp32.cpp  a board's: nothing to pin
    HearNearby.h        whether the platform lets this console hear the
                        others, and the words where Android does not
    HearNearbyEsp32.cpp  a board's: nothing is in the way
    BoardKiosk.cpp      the administrator's answer to keeping it on Braino
    ScreenOrientation.h which way up the screen is read and turned, from all of those (pure)
    DataFilesEsp32.cpp  a small file store on the spare flash partition
    DataRoom.h          is there room on it, and which record goes if not (pure)
    SystemFactsEsp32.cpp  what System Info says about the machine: a board's answer
    AppImage.h          how long the running app is, read from its headers (pure)
    SystemSuspendEsp32.cpp  Deep sleep: a board cannot be woken from it, so no
    SleepPowerEsp32.cpp what sleep switches off: a slower clock, the station
    RadioDutyEsp32.cpp  a board's: the station stays joined while awake
    LauncherText.h      whether launcher text is sized for this way up alone
    LauncherTextEsp32.cpp  a board's: no, one size for both ways up
    PhoneLink.h         whether phones can join as controllers, and the press that asks
    PhoneLinkEsp32.cpp  a board's: no, so no phone control in the header
    PlayAbilities.h     what this platform's controls do comfortably
    PlayAbilitiesEsp32.cpp  a board's: everything, it has a touchscreen
    BoardFeedback.cpp   RGB LED, BLE and Nearby toggles
    PixelLed.cpp        the status LED where it is one WS2812 pixel (the
                        FNK0104B); PixelCode.h is what it is sent
    AudioSynth.cpp      the synthesiser: script, oscillator, resonators (pure)
    BoardAudio.cpp      arming the synthesiser, and the task that runs it
    BoardAudioBackend.cpp  the hardware under it: codec, I2S, amp, DAC idle
    BoardAudioCues.cpp  the vocabulary: every cue, and the spoken phrase
    Sound.h             the console's sound vocabulary, as an enum
    BoardStorage.cpp    schema migration + app-scoped NVS keys
    BoardStorageMaintenance.cpp  profile moves + NVS telemetry
    TouchTypes.h        TouchPoint event type shared without display deps
    BleBeacon.cpp       the beacon radio: bring-up, advertise, poke, turns
    BleBeaconPayload.cpp  the one authoritative advertisement payload,
                        and decode(), its exact inverse
    BleScanner.cpp      passive observer for other Braino beacons
    Clock.cpp           time and date formatting
    Watchdog.cpp        loop supervisor, stall logging, crash breadcrumb
  ui/
    Renderer.h          app-facing drawing interface, no TFT driver include
    TftRenderer.h       TFT_eSPI adapter used by firmware runtime
    PaintClip.h         the arithmetic of that adapter's paint clip
    HeaderSigns.cpp     the header's signs, one family: padlock, Wi-Fi, battery
    LauncherIcons.cpp   launcher tile icon drawing
    LauncherIconArt.cpp the icons' shared palette and stroke helpers
    LogoMask.cpp        the product mark, generated -- see tools/gen_logo_mask.py
    PanelArt.h          the mark drawn by a platform that can do better than the mask
    PanelArtEsp32.cpp   a board's: it cannot, the mask is the art
    TypeZoom.h          how much each size of text grows on a stretched game canvas
    TypeZoomEsp32.cpp   a board's: every size alike, as the canvas
    LauncherLayout.cpp  launcher header, profile and tile geometry
    HeaderLayout.h      the home screen's header as one rule (pure, host-tested)
    GreyRenderer.h      a dimmed tile in black, white and grey (host-tested)
    ButtonText.h        the size and lines a button's label takes so it is whole
    WrapLines.cpp       words wrapped to a width, into the caller's own lines
    LetterRail.h        the A-Z rail's arithmetic (pure, host-tested)
    ListChips.h         where a list's chips take a press (pure, host-tested)
    FocusRecorder.cpp   the controls on the panel, as drawn, for the selector
    FocusMath.h         where the selector goes next (shared with host/)
    Ui.cpp              theme, widgets, badges, map-n-flag blitting
    ClockArt.cpp        drawn clocks: the stroked figures, flip, analog and digital
    Lang.cpp            the language the screens are in, and tr()
    LangText.cpp        how translated text is encoded, and where it may be cut
    LangFont.cpp        draws the letters the panel's own fonts lack
    LangStrings.cpp     the translations, generated from lang/*.po
    LangGlyphs.cpp      the letters themselves, generated by tools/gen_lang.py
    Keypad.cpp          the on-screen QWERTY keyboard, bottom-anchored
    NamePad.h           naming a console: ready names, a keyboard for a d-pad
    TypingPanel.cpp     a text field with a clip-on keyboard typing: no keypad
    RowList.cpp         scrolling label/value list; fixed buffers, no heap
    ModeCards.cpp       the ways to play a game, a card with a picture for each
    Stops.cpp           whether a board takes a press now, for the d-pad
host/
  CMakeLists.txt        builds src/ unchanged as a desktop program (SDL2)
  boards/host.h         the virtual board: every pin answered by host/src
  shim/                 Arduino, TFT_eSPI, Preferences, FreeRTOS, Wi-Fi...
                        -- only what src/ calls
  src/                  window, input, NVS file, audio, emulated touch,
                        Wi-Fi through the system's network manager, the
                        boot splash
  cmake/                the aarch64 cross toolchain, the build stamp,
                        the firmware source list every host build shares
  consoles/             one profile per handheld: the controls on its case,
                        found at boot from the kernel's device tree
  muos/                 the RG40XXV launcher and the card packer
  android/              the same build as one Android APK, for every
                        device from Android 7.0 on 64- or 32-bit ARM, that
                        is the device's home screen (tried on the Meta
                        Portal+ and a Galaxy Tab A 8.0; experimental),
                        packed without Gradle; five small Java classes, for
                        the Home key, Bluetooth's callbacks, the screen, a
                        hotspot for phones, and the volumes a card is on
  rg40xxv/              the RG40XX V's Braino-only card image (Buildroot):
                        mainline Linux with ROCKNIX's H700 support, U-Boot,
                        Braino drawing through DRM, nothing else
tools/
  gen_country_facts.py  regenerates the capital/continent table
  gen_elements.py       regenerates the 118-element table, checking it
  gen_screens.py        regenerates the images in this README
  screen_art.py         its fonts and artwork, and how it saves a picture
  check_screen_art.py   fails if a run would rewrite a picture over nothing
  gen_gameplay.py       plays them: a few seconds of every game, for the site
  gen_board_launch.py   animates the landing page's three boards launching games
  gen_card_games.py     the pictures on the site's page about games from a card
  site_card_games.py    what that page reads from the tree: the games that ship,
                        the consoles that take a card, and the example
  gen_site.py           builds the GitHub Pages site and its flash manifests
  console_games.py      which games each kind of console plays, from the code
  gen_site_anims.py     draws the site's Privacy and Get started animations
  doc_pages.py          renders PRIVACY.md and docs/RESEARCH.md as site pages,
                        and fails on a relative link that leads nowhere
  check_docs.py         fails if these docs have drifted from the code
  check_boards.py       fails if a board is described inconsistently
  check_catalog.py      fails if launcher metadata indices misalign
  check_frame_rules.py  ratchet on heap/String/delay in render paths; no
                        call that hashes the whole image
  check_type.py         ratchet on font numbers: a screen names a type role
  gen_lang.py           turns lang/*.po into the firmware's strings and letters
  check_lang.py         fails if a screen string is untranslated or will not fit
  game_maker/           make a game from a card with a free local coding model:
                        what it needs and who plays it first, one C file
                        against wasm/braino.h, compiled, checked, tried on
                        every shape of console in the PC build, packed as
                        apps/<id>/ for a card (see its README)
lang/
  es.po fr.po hi.po ru.po pt.po  the translations, one file a language; any .po
                        editor opens them
site/
  index.template.html   the landing page, with {{PLACEHOLDERS}} gen_site fills
  doc.template.html     the shell the privacy and learning-design pages share
  assets/               its photos, hero video, poster and the product
                        lineup -- the only part of the page not derived
                        from the firmware
  experimental.template.html, android.template.html
                        builds waiting for a tester, and Braino on the two
                        Android devices
  cardgames.template.html  games from a card: put one on, who takes one, write one
.github/
  workflows/ci.yml      runs checks and builds every firmware on a clean runner
  workflows/pages.yml   publishes the site with the same built firmware
  ISSUE_TEMPLATE/       bug report, board port, game or feature idea
  pull_request_template.md
docs/
  BLE_BEACON_SPEC.md    what the beacon broadcasts, and why that is checkable
  DATA-FLOWS.md         every flow of data off the device, with code references
  TESTS.md              every promise made to players, and what proves it
  REGRESSION-5.17.md    what 5.17's change of platform can break, and what would notice
  RESEARCH.md           the learning research behind the shared engine
  STANDARDS-ALIGNMENT.md  self-assessed, intended alignment to standards
  CERTIFICATION.md      what certification programs ask for, and what is missing
  PORTING.md            adding a board: the two files, and the bring-up order
  TESTING-A-PLATFORM.md giving a platform the tests there are: its driver
  LANGUAGES.md          the languages: correcting one, adding one, and putting
                        a game's words through them
  ANDROID-KIOSK.md      keeping an Android tablet on Braino: three levels, set up and undone
  SD_CONTENT_SPEC.md    optional SD content format
cases/
  <BOARD_NAME>/         printable enclosure for that board -- STL, 3MF, print notes
```

[How Braino works inside](docs/DESIGN.md) explains the design of all this, with
diagrams.

`AppRegistry` matters more than it looks: each playable game declares its own
metadata once, including launcher icon, order, default visibility and the game's
own version (`docs/GAME-VERSIONS.md` says what each version changed), and the
registry binds that metadata to its concrete game instance alongside the
launchable system apps. That replaced the old split between `CATALOG_KINDS[]`,
`launchKind()` and the icon switch in `main.cpp`, which could drift silently.

---

## Credits and licensing

Code in this repository is licensed **GPL-3.0-or-later** — see
[LICENSE](LICENSE). Copyright © 2026 iamankushpandit.

**How it is built.** Most of the code and the documentation was drafted with
AI coding tools, directed, reviewed and tested on the boards by the author,
who answers for every line. The project says so openly; what it does not do
is name a tool in a commit's `Co-Authored-By:` trailer, because that trailer
is a claim of authorship and copyright that a tool cannot hold.
[NOTICE.md](NOTICE.md#how-this-is-built) has the full statement.

**Every file carries that notice itself**, as an SPDX header naming the
licence, the holder and what reuse requires — because the file, not the
repository, is what reaches a stranger who copies one thing out of it.
`tools/check_licenses.py` writes them (`--fix`) and CI fails a file that has
none.

The copyright and the brand are held by different parties on purpose, and
[NOTICE.md](NOTICE.md) is the short statement of which is which: the code is
the individual's and comes to you under the GPL, while **Braino!**, the game
names and **GoodTime Micro Company™** are trademarks. The licence does not
grant a name — no licence does — so NOTICE.md also spells out the one thing a
fork is asked to do before shipping: rename. That is a single header,
[`include/AppVersion.h`](include/AppVersion.h), because the firmware spells
the product exactly once.

In short: you may use, study, modify and redistribute it, but if you
distribute a modified version or a device running one, you must offer the
corresponding source under the same terms. That is deliberate — this is a
project for players' hardware that people are invited to port, and the ports
should stay available to the people who own the devices.

The bundled libraries and artwork keep their own licences, all of which are
compatible with GPL-3.0. Combining them under GPL-3.0 does not relicense
them; it licenses *this* work. The libraries, and who holds each:

| Library | Version | Copyright | Licence |
|---|---|---|---|
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) | 2.5.43 | Bodmer; the parts taken from Adafruit's libraries, Adafruit Industries | FreeBSD (BSD-2-Clause), with BSD and MIT parts from Adafruit |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | 7.4.3 | Benoit Blanchon | MIT |
| [map-n-flag](https://github.com/iamankushpandit/map-n-flag) | pinned commit | iamankushpandit | MIT |
| [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | 1.4.3 | h2zero; the NimBLE stack it carries, the Apache Software Foundation | Apache-2.0, which is GPLv3-compatible |
| [wasm3](https://github.com/wasm3/wasm3) | 0.5.0 | Steven Massey, Volodymyr Shymanskyy | MIT |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) (Linux and Android; the ESP32's own is below) | 3.6.7 | the Mbed TLS Contributors | Apache-2.0 or GPL-2.0-or-later, at your choice |
| [stb_truetype](https://github.com/nothings/stb) (Linux and Android) | 1.26 | Sean Barrett | Public domain or MIT, at your choice |
| [flag-icons](https://github.com/lipis/flag-icons) (its flags, Linux and Android) | 293bf30c | Panayiotis Lipiridis | MIT |
| [curl](https://curl.se) (Android) | 8.11.1 | Daniel Stenberg, and the curl contributors | curl, an MIT-style licence |
| [CPython](https://github.com/astral-sh/python-build-standalone) (the game maker's Windows installer, and the one its FydeOS installer downloads) | 3.12.16 | the Python Software Foundation; the parts its Windows build carries (OpenSSL, libffi, SQLite, zlib, xz, mpdecimal, Expat, bzip2), their own authors | PSF License Version 2, with its parts' own licences |
| [Inno Setup](https://jrsoftware.org/isinfo.php) (the game maker's Windows installer) | 6 | Jordan Russell, Martijn Laan | the Inno Setup licence, a permissive one |

The ESP32 images are built on two more, Espressif's Arduino core and
ESP-IDF, which arrive already compiled and bring other people's work into
every one of those images:

| In every ESP32 image | Version | Copyright | Licence |
|---|---|---|---|
| [arduino-esp32](https://github.com/espressif/arduino-esp32), Espressif's Arduino core | 2.0.17 | Espressif Systems | LGPL-2.1-or-later, with Apache-2.0 and MIT parts |
| [ESP-IDF](https://github.com/espressif/esp-idf), Espressif's own framework under it | 4.4.7 | Espressif Systems | Apache-2.0 |
| [FreeRTOS](https://www.freertos.org), which runs the tasks | 10.4.3 | Amazon.com, Inc. or its affiliates | MIT |
| Xtensa HAL, the processor's own layer, with FreeRTOS's port to it | 12.0.9 | Cadence Design Systems, Inc. | MIT |
| [lwIP](https://savannah.nongnu.org/projects/lwip/), the network stack | 2.1.2 | the Swedish Institute of Computer Science | BSD-3-Clause |
| [Mbed TLS](https://www.trustedfirmware.org/projects/mbed-tls/), encryption | 2.28.7 | the Mbed TLS Contributors | Apache-2.0 or GPL-2.0-or-later, at your choice |
| [wpa_supplicant](https://w1.fi/wpa_supplicant/), joining a Wi-Fi network | as in ESP-IDF 4.4.7 | Jouni Malinen and contributors | BSD-3-Clause |
| [fastpbkdf2](https://github.com/ctz/fastpbkdf2), inside it | as in ESP-IDF 4.4.7 | Joseph Birr-Pixton | CC0-1.0 |
| net80211, from FreeBSD, inside Espressif's Wi-Fi library | as in ESP-IDF 4.4.7 | Sam Leffler, Errno Consulting | BSD-2-Clause |
| [littlefs](https://github.com/littlefs-project/littlefs), the file system the practice records are kept on | 2.9.0 | the littlefs authors, Arm Limited | BSD-3-Clause |
| [esp_littlefs](https://github.com/joltwallet/esp_littlefs), which joins it to ESP-IDF | 1.14.1 | Brian Pugh | MIT |
| [FatFs](http://elm-chan.org/fsw/ff/), reading an SD card | R0.13c | ChaN | its own, a BSD-style licence of one condition |
| [cJSON](https://github.com/DaveGamble/cJSON) | 1.7.17 | Dave Gamble and cJSON contributors | MIT |
| [TLSF](https://github.com/mattconte/tlsf), the memory allocator | 3.1 | Matthew Conte | BSD-3-Clause |
| UBSAN runtime | as in ESP-IDF 4.4.7 | Linaro Limited, Jiří Zárevúcky | BSD-2-Clause |
| [ESP Insights](https://github.com/espressif/esp-insights) | 203a87f6 | Espressif Systems | Apache-2.0 |
| [newlib](https://sourceware.org/newlib/), the C library | 3.3.0 | Red Hat, Inc., the University of California, Berkeley, and the others its licence file names | BSD and other permissive licences, file by file |
| [GCC runtime](https://gcc.gnu.org), libgcc and libstdc++ | 8.4.0 | the Free Software Foundation, Inc. | GPL-3.0-or-later with the GCC Runtime Library Exception |

Their notices go with the binaries. Each release carries
`THIRD-PARTY-LICENSES.txt` beside the ESP32 images, and the web installer
serves the same file beside its firmware: every library the images contain,
the Arduino core and ESP-IDF they are built on, and what those bring, each
followed by its licence texts in full, exactly as the project ships them
(`tools/third_party.py notices`). The texts are those of the versions the
images were built from, but for two, and the file says so: the UBSAN
runtime's is from ESP-IDF 6.1, and net80211's from FreeBSD 8.0.0. They are kept
in this repository, in `tools/third_party/licences/`, each with its SHA-256
recorded, rather than fetched when a release is made. What finds a part
nobody listed is the image itself: `tools/check_credits.py --map` reads the
linker's own record of each board's image, on every pull request that builds
one, and fails on anything in it that the list does not have. Each
card image's source bundle has every package's licence files in `licenses/`,
put there by Buildroot's `make legal-info`; wasm3 is the `braino-wasm3`
package there. The game maker's Windows installer puts its own
`THIRD-PARTY-LICENSES.txt` in the folder it installs: CPython's licence and
Inno Setup's, as each ships them, and in full the licences of the libraries
python-build-standalone builds that Python with -- OpenSSL, libffi, SQLite,
zlib, xz, mpdecimal and Expat -- whose files its archive leaves out. They are
kept in `tools/third_party/licences/` like the rest
(`tools/third_party.py installer-notices`), and the build refuses a Python
or an Inno Setup that is not the one those texts are for.
`tools/check_credits.py` writes both files as they are given out and fails
if a licence text kept here is missing from one or cut short.
Its FydeOS installer carries nobody else's software:
the Python it downloads at install brings its own licence, in
`.game-maker/runtime/python/` in the folder it installs.

| Asset | Source | Licence |
|---|---|---|
| Country flags | [lipis/flag-icons](https://github.com/lipis/flag-icons), in map-n-flag on every build and large, at commit `293bf30c`, on Linux and Android (`tools/gen_sharp_art.py`) | MIT, copyright Panayiotis Lipiridis |
| US state flags | [fonttools/region-flags](https://github.com/fonttools/region-flags), the same two ways, at commit `c7f54514` | Public domain |
| Minnesota's and Utah's flags since 2024 (Linux and Android) | Wikimedia Commons: [Flag of Minnesota](https://commons.wikimedia.org/wiki/File:Flag_of_Minnesota.svg), by its State Emblems Redesign Commission, and [Flag of Utah](https://commons.wikimedia.org/wiki/File:Flag_of_Utah.svg), by the State of Utah | Public domain |
| US state outlines | [Natural Earth](https://www.naturalearthdata.com/), the same two ways, from its 1:10m states and provinces, version 5.1.2 | Public domain (ODC PDDL) |
| Group games' world map (Linux and Android builds only) | [Natural Earth](https://www.naturalearthdata.com/) 1:110m countries, via `tools/gen_party_world.py` | Public domain |
| Capitals / regions | [mledoze/countries](https://github.com/mledoze/countries) | ODbL |
| Human Body's organs and skeleton | DBCLS (Database Center for Life Science), via [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:202403_human_anatomy_skeleton.svg), traced by `tools/gen_body_art.py` | CC BY 4.0 |
| Human Body's heart | "Surface anatomy of the heart", by Mikael Häggström, via Wikimedia Commons | Public domain |
| Chess piece silhouettes | [svgsilh.com](https://svgsilh.com/image/26774.html) | CC0 (public domain) |
| ASL hand alphabet | WPClipart, via [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Sign_language_A.svg), in map-n-flag | Public domain (CC0) |
| Cursive letterforms | FRB American Cursive ArrowPath, by Fredrick R. Brennan | GPLv3 — same licence as this project |
| Accented, Cyrillic and Hindi letters; all text on the PC, handheld and Android builds | [GNU FreeSans](https://www.gnu.org/software/freefont/), by the GNU FreeFont contributors, cut down; see [host/fonts](host/fonts/README.md) | GPL-3.0-or-later with the font exception — same licence as this project |
| Mirabble's word list | [ENABLE](https://github.com/dolph/dictionary) (`enable1.txt`), cut to two to eight letters; see [tools/third_party/wordlist](tools/third_party/wordlist/README.md) | Public domain |

**Every picture compiled into this firmware is MIT, public domain or CC BY
4.0, the capitals and regions are ODbL, and the letters are under the
project's own GPL.** CC BY 4.0 and ODbL both ask for credit, which is why
Human Body's drawings and the capitals are named here and in
[NOTICE.md](NOTICE.md#bundled-work).

This used to carry a warning that the country outlines came from
[djaiss/mapsicon](https://github.com/djaiss/mapsicon), whose terms are *"don't
resell them - I forbid it!"*, making the build unsuitable for commercial use.
That artwork went when the Countries game was removed. The current binary
contains **no mapsicon data and no reference to it** — `mnf_map()` is never
called and the library ships no country-outline arrays. The US state outlines
that replaced them are Natural Earth, which is public domain.

The remaining obligation is attribution, not restriction: `mledoze/countries`
is ODbL, so the capital/region data must keep its credit. Note also that the
Arduino-ESP32 core is **LGPL** — distributing a statically-linked binary
carries relinking obligations.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
