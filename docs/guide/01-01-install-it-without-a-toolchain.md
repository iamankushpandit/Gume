# Install it, page 1 of 4

[&larr; Back](01-install.md) &middot; [Install it](01-install.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](01-02-e32r40t.md)

<!-- page -->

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

Six boards are supported, and all six have run on hardware -- the Attaky Core
most recently, on a Cyber Deck Plus; its page says what is still unchecked on
it. Tell them apart by screen size, touch type and USB ports:

| Screen | Touch | USB | Board | Pick in the installer | Vendor page |
|---|---|---|---|---|---|
| 4-inch | resistive | one USB-C | E32R40T | [E32R40T](01-02-e32r40t.md#e32r40t-4-inch-st7796) | [LCDWIKI 4.0inch ESP32-32E](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display) |
| 3.2-inch | resistive | one USB-C | E32R32P | [E32R32P](01-03-e32r32p.md#e32r32p-32-inch-st7789p3) | [LCDWIKI 3.2inch ESP32-32E](https://www.lcdwiki.com/3.2inch_ESP32-32E_Display) |
| 2.8-inch | capacitive | one USB-C | Freenove FNK0104B, also sold as LCDWIKI ES3C28P | [FNK0104B](#freenove-fnk0104b-esp32-s3) | [LCDWIKI 2.8inch ESP32-S3](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display), [Freenove](https://store.freenove.com/products/fnk0104) |
| 2.8-inch | resistive | one USB-C | E32R28T-1 (LCDWIKI E32R28T) | [E32R28T-1](../../BOARD_E32R28T-1.md) | [LCDWIKI 2.8inch ESP32-32E](https://www.lcdwiki.com/2.8inch_ESP32-32E_Display) |
| 2.8-inch | resistive | USB-C **and** micro-USB | ESP32-2432S028, inverted panel -- **no battery; run it from USB power** | [ESP32-2432S028 dual-USB](01-02-e32r40t.md#esp32-2432s028-dual-usb-inverted-panel) | none found |
| 2.0-inch | capacitive | one USB-C | Attaky Core 1.0, in the Cyber Deck Plus -- installed from [Attaky's firmware store](https://fwstore.attaky.com/en/), or from this installer | [Attaky Core](../../docs/boards/Attaky-Core.md) | [Attaky manual](https://manuals.attaky.com/docs/complete-builds/cyber/deck-plus) |

Every board has its own page in [docs/boards/](../../docs/boards/): how to
recognise it, what has been checked on it, its sources, and a pin table and
diagram generated from the firmware itself.

The two 2.8-inch resistive boards look alike; the second USB socket is the
difference -- and so is power. The dual-USB board has **no battery hardware**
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

**Sound works**, and it is the whole of the [sound vocabulary](03-06-sound.md#sound) —
including the spoken "Let's play Braino!" at boot. This is the one board that
plays it through a codec, the ES8311, rather than the ESP32's built-in DAC,
and its volume is capped at 85%. **Two things do not work yet, and they are
switched off rather than broken:**

| Not working | Why | Issue |
|---|---|---|
| Status LED | One **WS2812** addressable pixel on GPIO42; `RgbLedProfile` describes three PWM channels. The colour half of the feedback is a no-op — the sounds still play — and the screen saver loses its rally colour | [#72](https://github.com/iamankushpandit/Gume/issues/72) |
| SD card | The slot is **SDMMC 4-bit**; `SdProfile` describes an SPI card. Optional SD content is simply not loaded, which everything has defaults for | [#73](https://github.com/iamankushpandit/Gume/issues/73) |

The battery **percentage** is correct. The firmware no longer shows a
charging state on any board, so the old question of whether this board's
charger fooled the inference ([#74](https://github.com/iamankushpandit/Gume/issues/74))
no longer arises. Partition sizing on the 16 MB part and a first-frame time worth checking are
tracked in [#75](https://github.com/iamankushpandit/Gume/issues/75).

`pio run -e s3diag` is a standalone bring-up probe for this board: panel,
rotation, I²C scan, live touch, battery, and the full audio path including a
record-and-playback microphone test.

<!-- /page -->

---

[&larr; Back](01-install.md) &middot; [Install it](01-install.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](01-02-e32r40t.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
