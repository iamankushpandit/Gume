# Build it yourself, page 1 of 3

[&larr; Back](07-build.md) &middot; [Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](07-02-the-linux-build.md)

<!-- page -->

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
[Credits and licensing](12-01-the-terms-and-the-libraries.md#credits-and-licensing), with what the ESP32's own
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

The console is on the [web installer](01-01-install-it-without-a-toolchain.md#install-it-without-a-toolchain), one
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

<!-- /page -->

---

[&larr; Back](07-build.md) &middot; [Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](07-02-the-linux-build.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
