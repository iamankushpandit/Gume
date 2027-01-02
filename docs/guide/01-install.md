# Install it

*Chapter 1 of the Braino! guide.* [Contents](../../README.md#the-guide) &middot; [The games &rarr;](02-games.md)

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
| 2.8-inch | resistive | one USB-C | E32R28T-1 (LCDWIKI E32R28T) | [E32R28T-1](../../BOARD_E32R28T-1.md) | [LCDWIKI 2.8inch ESP32-32E](https://www.lcdwiki.com/2.8inch_ESP32-32E_Display) |
| 2.8-inch | resistive | USB-C **and** micro-USB | ESP32-2432S028, inverted panel -- **no battery; run it from USB power** | [ESP32-2432S028 dual-USB](#esp32-2432s028-dual-usb-inverted-panel) | none found |
| 2.0-inch | capacitive | one USB-C | Attaky Core 1.0, in the Cyber Deck Plus -- installed from [Attaky's firmware store](https://fwstore.attaky.com/en/), or from this installer | [Attaky Core](../../docs/boards/Attaky-Core.md) | [Attaky manual](https://manuals.attaky.com/docs/complete-builds/cyber/deck-plus) |
| 2.8-inch | resistive | USB-C **and** micro-USB | ESP32-2432S028, ST7789 panel (the CYD2USB) -- **no battery; run it from USB power** | [ESP32-2432S028 dual-USB, ST7789](#esp32-2432s028-dual-usb-st7789-panel) | [witnessmenow CYD2USB](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/tree/main/DisplayConfig/CYD2USB) |

Every board has its own page in [docs/boards/](../../docs/boards/): how to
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

**Sound works**, and it is the whole of the [sound vocabulary](03-how-it-plays.md#sound) —
including the spoken "Let's play Braino!" at boot. This is the one board that
plays it through a codec, the ES8311, rather than the ESP32's built-in DAC,
and its volume is capped at 85%.

**The status light and the card slot are new in 5.17, and neither has been
tried on this board yet.** The light is one WS2812 pixel on GPIO42, which most
other boards do with three pins. It flashes green and red with the beeps and
follows the rally in the screen saver, a quarter as bright as the pixel can go.

The microSD slot is wired for SDMMC, and Braino reads it over SPI on the same
contacts (CS 47, MOSI 40, MISO 39, SCLK 38), which is meant to let the board
take [games from a card](03-how-it-plays.md#games-from-a-card) like the others.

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
SCLK 18), so the board takes [games from a card](03-how-it-plays.md#games-from-a-card).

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
the About app does — see [Layout of the code](09-code.md#layout-of-the-code).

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
[host/rpizero2w/README.md](../../host/rpizero2w/README.md) for the Zero 2 W, and
[host/rpizerow/README.md](../../host/rpizerow/README.md) for what differs on the
Zero W and Zero WH.

---

> **About the images in this README.** These are **rendered mock-ups**, not
> device photos. They are redrawn on a PC by `tools/gen_screens.py` using the
> exact rectangles, fonts and colours from the C++ source, so the layout is
> accurate. The flag and outline artwork *is* the real pixel data, decoded from
> the generated arrays the device draws from. True screenshots aren't possible
> because the target board doesn't wire the panel's MISO line for read-back.

---

[Contents](../../README.md#the-guide) &middot; [The games &rarr;](02-games.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
