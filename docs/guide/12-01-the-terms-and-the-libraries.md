# Credits and licensing, page 1 of 2

[&larr; Back](12-credits.md) &middot; [Credits and licensing](12-credits.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](12-02-the-notices-and-the-artwork.md)

<!-- page -->

## Credits and licensing

Code in this repository is licensed **GPL-3.0-or-later** — see
[LICENSE](../../LICENSE). Copyright © 2026 iamankushpandit.

**How it is built.** Most of the code and the documentation was drafted with
AI coding tools, directed, reviewed and tested on the boards by the author,
who answers for every line. The project says so openly; what it does not do
is name a tool in a commit's `Co-Authored-By:` trailer, because that trailer
is a claim of authorship and copyright that a tool cannot hold.
[NOTICE.md](../../NOTICE.md#how-this-is-built) has the full statement.

**Every file carries that notice itself**, as an SPDX header naming the
licence, the holder and what reuse requires — because the file, not the
repository, is what reaches a stranger who copies one thing out of it.
`tools/check_licenses.py` writes them (`--fix`) and CI fails a file that has
none.

The copyright and the brand are held by different parties on purpose, and
[NOTICE.md](../../NOTICE.md) is the short statement of which is which: the code is
the individual's and comes to you under the GPL, while **Braino!**, the game
names and **GoodTime Micro Company™** are trademarks. The licence does not
grant a name — no licence does — so NOTICE.md also spells out the one thing a
fork is asked to do before shipping: rename. That is a single header,
[`include/AppVersion.h`](../../include/AppVersion.h), because the firmware spells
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

<!-- /page -->

---

[&larr; Back](12-credits.md) &middot; [Credits and licensing](12-credits.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](12-02-the-notices-and-the-artwork.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
