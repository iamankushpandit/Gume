# Notice

Two different things are claimed on this project, under two different bodies of
law, and this file exists to keep them apart. Conflating them is how a project
ends up either giving away a name it meant to keep or appearing to claw back a
licence it already granted.

## Copyright

Copyright © 2026 iamankushpandit.

The code in this repository is licensed **GPL-3.0-or-later** — see
[LICENSE](LICENSE). That grant is the operative one, it is irrevocable for the
versions it has been applied to, and **nothing further down this page takes any
of it back.** You may use, study, modify and redistribute the code, and if you
distribute a modified build or a device running one, you must offer the
corresponding source on the same terms.

The copyright is held by an individual rather than by the brand below. A
trading name that is not an incorporated entity cannot hold a copyright, and a
licence notice naming a holder that does not legally exist is precisely the
notice a downstream user cannot rely on.

**Every file says this itself.** Each source file, script, workflow and
document in the repository carries the same notice in miniature: the SPDX
licence identifier, the copyright holder, a link back here, and what reuse
requires. `tools/check_licenses.py` keeps it that way and CI runs it. Those
headers grant nothing new and take nothing back -- they are this page, written
where a file that has travelled on its own can still be read. Keep them if you
copy a file; that, and the source obligation above, is the whole of what is
asked.

### One additional term, under section 7(b) of the GPL

Section 7(b) of GPL-3.0 allows a licensor to require that "reasonable legal
notices or author attributions" be preserved. This work uses it, once:
**every copy and every modified version must keep the author attributions it
carries** -- the copyright and author lines in each file's notice, and the
credits in this file and in `README.md`. That is the only additional term. It
applies from the version that first carries this section onwards; versions
published before it are unchanged.

### Contribution terms

A contribution is licensed GPL-3.0-or-later like everything else here. In
addition:

> By submitting a contribution, you grant Ankush Pandit (iamankushpandit),
> the project's maintainer and copyright holder, a perpetual, worldwide,
> irrevocable licence to use, modify, distribute and
> relicense it for any purpose, under any terms. You keep your copyright and
> will be credited as its author. Attribution is the sole consideration for
> this grant, and the project has no further obligation to you.

Opening a pull request, and ticking the box for these terms in its template,
is accepting them, and confirms that you are old enough to accept them where
you live.

## How this is built

Most of the code and documentation in this repository was drafted with AI
coding tools, directed, reviewed and tested on the hardware by the copyright
holder above, who is the author of record and answers for every line. That is
said here, in the README and on the website, because it is a fact a reader is
entitled to weigh, and a project that asks to be trusted with a young player's
device does not get to be coy about how it was made.

What the project does *not* do is put a tool's name in a commit's
`Co-Authored-By:` trailer, and the reason is the section above this one. That
trailer is a claim of authorship and, under the GPL, of copyright. A tool holds
neither, cannot accept the licence and cannot answer for a defect, so a trailer
naming one would record something false in exactly the place that downstream
tooling and every reader take literally. The author of each commit is
the person accountable for it. The rule is written out, with this reasoning,
in [CONTRIBUTING.md](CONTRIBUTING.md) and in the agent instructions, and it is
a rule about what a trailer means, not a rule about what may be said: the
disclosure is this section.

## Trademarks

**Braino!** is a product of GoodTime Micro Company™. **Braino!**, **GoodTime
Micro Company™** and the game names are trademarks of GoodTime Micro Company™.
The console has been renamed before; the owner did not change.

Trademark is not copyright, and the GPL does not license a name — it never has,
for any project. So the freedom you have over this code is complete, and it is
simply not the thing this section is about. What this section is about is
whether a stranger holding a device can tell whose firmware is answering them.

## If you fork it

**You are meant to fork this.** Porting Braino! to another board is the single
thing the project most wants from a contributor, and the GPL was chosen exactly
so those ports stay available to the people holding the hardware.
[docs/PORTING.md](docs/PORTING.md) is the checklist. So rather than leave you to
guess where the line is, here it is.

**Rename before you distribute** a modified build, a device running one, or an
installer page serving one:

| | |
|---|---|
| **Change** | The product identity in [`include/AppVersion.h`](include/AppVersion.h) — `BRAINO_PRODUCT_NAME` and both copyright strings. That one header is the only place the firmware spells either, so it is a one-file rename by design. Also the BLE beacon's `FAMILY_ID` and `NAME_PREFIX` in `src/hal/BleBeacon.h`, the Wi-Fi host name `WIFI_HOSTNAME` in `src/hal/Board.h`, the sentences that name the product (About's update line, the phone page in `host/src/HostPhonePage.h`, and their translations in `lang/`), your installer page, and the case artwork. |
| **Keep freely** | Everything else in the source. Game titles as identifiers, file and symbol names, `AppMetadata` strings you have not changed, this repository's documentation, and any factual statement that your work derives from Braino!. |

Attribute to the author, not to the brand. A fork that says

> based on [Braino!](https://github.com/iamankushpandit/Gume) by
> [iamankushpandit](https://github.com/iamankushpandit)

is accurate attribution and is always fine — that is nominative use, and no
permission is needed for it. Naming the author rather than the company is
also the more useful line for whoever reads it: the copyright, the code and
the person who will answer an issue are all in the same place, and the link
goes somewhere a reader can actually follow. The one thing asked of you is
that you not ship to strangers *as* Braino!.

Contributions **to this repository** need no trademark permission at all. The
names stay where they are. What opening a pull request does grant is under
[Contribution terms](#contribution-terms) above.

## Bundled work

The artwork compiled into the firmware is MIT, public domain or CC BY 4.0,
the letters are under the GPL like the code, and the libraries keep their own
permissive licences. The full table, including the ODbL data
(`mledoze/countries`), is in the README's
[Credits and licensing](README.md#credits-and-licensing) section.

**The libraries compiled in are other people's work, under their own
licences:**

- **TFT_eSPI** 2.5.43, copyright Bodmer, under the FreeBSD licence
  (BSD-2-Clause), with parts taken from Adafruit's libraries, copyright
  Adafruit Industries, under the BSD and MIT licences. Every build.
- **ArduinoJson** 7.4.3, copyright Benoit Blanchon, MIT. Every build.
- **map-n-flag**, copyright iamankushpandit, MIT. Every build.
- **NimBLE-Arduino** 1.4.3, copyright h2zero, and the NimBLE stack it
  carries, from Apache Mynewt, copyright the Apache Software Foundation;
  Apache-2.0. The ESP32 images.
- **wasm3** 0.5.0, the WebAssembly interpreter that runs games from a card,
  copyright Steven Massey and Volodymyr Shymanskyy, MIT. Every ESP32 product
  image, the Linux card images and the Android build.
- **stb_truetype** 1.26, by Sean Barrett, public domain or MIT at your
  choice. The Linux and Android builds.
- **flag-icons** at commit 293bf30c, copyright Panayiotis Lipiridis, MIT: the
  drawings of the country flags. The Linux and Android builds carry them
  large; every build has them small, in map-n-flag.
- **The flags of Minnesota and Utah since 2024**, on Linux and Android, are
  public domain files of Wikimedia Commons: Flag of Minnesota, by the State
  Emblems Redesign Commission, and Flag of Utah, by the State of Utah.
- **curl** 8.11.1, copyright Daniel Stenberg and the curl contributors, under
  the curl licence. The Android build.
- **CPython** 3.12.16, copyright the Python Software Foundation, under the
  PSF License Version 2, as python-build-standalone builds it, with the
  parts its Windows build carries under their own licences: OpenSSL,
  libffi, SQLite, zlib, xz, mpdecimal and Expat, whose licence texts are
  kept in `tools/third_party/licences/` and travel in full in the
  installer's `THIRD-PARTY-LICENSES.txt`. The game maker's Windows
  installer, which carries it to run the game maker on, and its FydeOS
  installer, which downloads the same build when it installs.
- **Inno Setup** 6, copyright Jordan Russell and Martijn Laan, under the
  Inno Setup licence. It makes the game maker's Windows installer, which
  carries its uninstaller.
- **Emscripten** 7.0.5, copyright the Emscripten authors, MIT or NCSA, with
  musl, copyright Rich Felker and others, MIT, and libc++, libc++abi,
  compiler-rt and LLVM libc, copyright the LLVM Project contributors,
  Apache-2.0 with LLVM Exceptions. Braino for a browser is built with it and
  has these libraries in it; the game maker's installers carry that.

**The ESP32 images are built on Espressif Systems' Arduino core for the
ESP32** (arduino-esp32 2.0.17, LGPL-2.1-or-later, with Apache-2.0 and MIT
parts) **and ESP-IDF** 4.4.7 (Apache-2.0), which bring other people's work
into every one of those images:

- **FreeRTOS** 10.4.3, copyright Amazon.com, Inc. or its affiliates, MIT.
- **Xtensa HAL** 12.0.9, with FreeRTOS's port to the processor, copyright
  Cadence Design Systems, Inc., MIT.
- **lwIP** 2.1.2, copyright the Swedish Institute of Computer Science,
  BSD-3-Clause.
- **Mbed TLS** 2.28.7, copyright the Mbed TLS Contributors, Apache-2.0 or
  GPL-2.0-or-later at your choice.
- **wpa_supplicant**, copyright Jouni Malinen and contributors,
  BSD-3-Clause, and inside it **fastpbkdf2**, by Joseph Birr-Pixton,
  CC0-1.0.
- **net80211**, from FreeBSD, inside Espressif's Wi-Fi library, copyright
  Sam Leffler, Errno Consulting, BSD-2-Clause.
- **littlefs** 2.9.0, copyright the littlefs authors and Arm Limited,
  BSD-3-Clause, and **esp_littlefs** 1.14.1, which joins it to ESP-IDF,
  copyright Brian Pugh, MIT.
- **FatFs** R0.13c, copyright ChaN, under its own BSD-style licence of one
  condition.
- **cJSON** 1.7.17, copyright Dave Gamble and cJSON contributors, MIT.
- **TLSF** 3.1, copyright Matthew Conte, BSD-3-Clause.
- **UBSAN runtime**, copyright Linaro Limited, modified by Jiří Zárevúcky
  and by Espressif Systems, BSD-2-Clause.
- **ESP Insights**, copyright Espressif Systems, Apache-2.0.
- **newlib** 3.3.0, copyright Red Hat, Inc., the University of California,
  Berkeley, and the others its licence file names, under BSD and other
  permissive licences, file by file.
- **GCC runtime** 8.4.0 (libgcc and libstdc++), copyright the Free Software
  Foundation, Inc., GPL-3.0-or-later with the GCC Runtime Library Exception.

**The game maker fetches other people's programs, models and voices**, from
their own publishers, when a person presses its button; none of them is in
this repository or in an installer:

- **whisper.cpp** 1.9.2, which hears, copyright the ggml authors, MIT, with
  **Whisper**'s base model, copyright OpenAI, MIT, in the form the ggml
  authors made of it.
- **libgomp** 12.2.0, which the two need on Linux, copyright the Free Software
  Foundation, GPL-3.0-or-later with the GCC Runtime Library Exception 3.1, as
  Debian packages it.
- **Piper** (piper-tts) 1.9.3, which speaks, by the Home Assistant Authors,
  GPL-3.0-or-later, with **espeak-ng** inside it, by its authors,
  GPL-3.0-or-later.
- **The voice, en_US-ljspeech-medium**, trained by Bryce Beattie, MIT, from
  LJ Speech, read by Linda Johnson and put together by Keith Ito, public
  domain.
- **ONNX Runtime** (onnxruntime) 1.28.0, copyright Microsoft Corporation, MIT.
- **NumPy** (numpy) 2.6.0, copyright the NumPy Developers, BSD-3-Clause, with
  parts under 0BSD, MIT and CC0-1.0.
- **Protocol Buffers** (protobuf) 7.37.1, copyright Google, BSD-3-Clause.
- **FlatBuffers** (flatbuffers) 26.12.11, copyright Google, Apache-2.0.
- **packaging** 26.4, copyright Donald Stufft and individual contributors,
  Apache-2.0 or BSD-2-Clause at your choice.
- **pathvalidate** 3.3.1, copyright Tsuyoshi Hombashi, MIT.
- **Node.js** 24.19.0, copyright its contributors, MIT, with the parts it
  carries under their own licences.
- **llama.cpp**, which runs the writing model, copyright the ggml authors,
  MIT, and the model, **Qwen2.5-Coder**, copyright Alibaba Cloud, Apache-2.0.

On a Windows that lacks **Microsoft's Visual C++ runtime**, which some of
these need to start, the maker offers to fetch Microsoft's own installer for
it, from Microsoft. It is Microsoft Corporation's, under its own terms, which
its installer shows; it is not a part of the game maker and is not free
software.

[`versions.lock.json`](tools/game_maker/versions.lock.json) says where each
comes from, with its checksum.

A copy of a binary has to carry these notices. A release carries them in
`THIRD-PARTY-LICENSES.txt` beside the ESP32 images, each licence in full,
the web installer beside its firmware, and a card image's source bundle in
`licenses/`.
[`tools/third_party.py`](tools/third_party.py) is the list, the texts are
kept in `tools/third_party/licences/`, and `tools/check_credits.py` fails if
a build compiles in a library that this page and the README do not name, one
whose licence text is not kept or is not whole in `THIRD-PARTY-LICENSES.txt`,
or, reading each board's image, anything the list does not have.

**The typeface is GNU FreeSans**, from GNU FreeFont 20120503, copyright the
GNU FreeFont contributors, under the GNU GPL version 3 or any later version
with the font exception. It is modified: cut down to the alphabets the screens
use. The PC, handheld and Android builds carry it as a font file
([host/fonts/](host/fonts/README.md), which has the source, the changes and
the licence); every ESP32 image carries small pictures of its accented,
Cyrillic and Devanagari letters, drawn from that file by `tools/gen_lang.py`
(`src/ui/LangGlyphs.cpp`).

**Human Body's organs and skeleton are traced from DBCLS's anatomy
drawings**, under Creative Commons Attribution 4.0
(<https://creativecommons.org/licenses/by/4.0/>): "202403 human anatomy
skeleton.svg" and the DBCLS organ drawings, by the Database Center for Life
Science (DBCLS), from Wikimedia Commons
(<https://commons.wikimedia.org/wiki/File:202403_human_anatomy_skeleton.svg>).
They are modified: the skin removed, each organ and bone separated, scaled to
the game's figure, each limb's bones fitted to the figure's limb, and reduced
to outlines and one-bit masks by
`tools/gen_body_art.py`, which `tools/human_organs.svg` and
`tools/human_skeleton.svg` are the inputs to. The liver, stomach, kidneys,
food pipe, spinal cord, diaphragm and muscles are not DBCLS's: the generator
draws them itself. The body's outline and the heart
are public domain (Wikimedia Commons; the heart is from Mikael Häggström's
"Surface anatomy of the heart.svg"). A copy of the game's pictures has to keep
this attribution.

**The website's photograph of the Raspberry Pi Zero 2 W is Anil Öztas's**, under
Creative Commons Attribution 4.0 (<https://creativecommons.org/licenses/by/4.0/>):
"Raspberry Pi Zero 2 W -- 2024 -- 0008.jpg", from Wikimedia Commons
(<https://commons.wikimedia.org/wiki/File:Raspberry_Pi_Zero_2_W_--_2024_--_0008.jpg>).
It is scaled down and otherwise unchanged in `site/assets/device-pi-zero.jpg`,
the Pi's device card. In `site/assets/devices-lineup5.jpg` it is changed: cut
out of its white background and set beside a drawn television, beside the
other consoles. The cut-out is kept as `tools/lineup/pi-zero-2w.png`, which
`tools/gen_pi_tv.py` builds that picture from. The same picture is on the poster
`site/assets/braino-poster-A2-devices.pdf`, which prints both names. It is not part of
the firmware, and is not covered by the
project's GPL: a copy has to keep this attribution.

**The case for the Raspberry Pi Zero 2 W is TheGreengo's**, under Creative
Commons Attribution-NonCommercial 4.0
(<https://creativecommons.org/licenses/by-nc/4.0/>): "Raspberry Pi Zero 2W Case
w/ Ventilation (no gpio)", from MakerWorld
(<https://makerworld.com/en/models/957909-raspberry-pi-zero-2w-case-w-ventilation-no-gpio>).
The designer's photograph of it is in `cases/RaspberryPi-Zero/preview.jpg`,
cropped and scaled down. Neither the case nor
the photograph is covered by the project's GPL: a copy has to keep this
attribution and may not be used commercially.

**The picture of six coloured Raspberry Pi Zero cases on the website is
VICLER's**, and so is the design: "Raspberry Pi Zero (W / WH) Slim Snap-Fit
Case", on MakerWorld
(<https://makerworld.com/en/models/440843-raspberry-pi-zero-w-wh-slim-snap-fit-case>),
under MakerWorld's Standard Digital File License. It is
`site/assets/case-pi-zero-vicler.jpg`, a cropped screenshot shown to lead to
the designer's page, and all rights in it stay with VICLER. The project's GPL
does not cover it, and it comes down if VICLER asks. The print files are not
copied here.

**The website's LG OLED television is drawn from Dennis S. Hurd's
photograph**, under Creative Commons Attribution 4.0
(<https://creativecommons.org/licenses/by/4.0/>): "No Live YouTube the Last
Time", 6 April 2026, from Flickr
(<https://www.flickr.com/photos/dennissylvesterhurd/55191445713/>). The
television is an LG OLED evo G5. The photograph is kept unchanged, at
Flickr's 2048x1152 size, as `tools/lineup/lg-oled-g5-hurd.jpg`. In
`site/assets/devices-lineup5.jpg` the television is drawn in its outline and at its angle -- the set's corners
were measured on it -- with a metal rim, a black border, a stand and
Braino's home screen in place of what it showed, on black, with the
Raspberry Pi beside it on two cables. It is not part of the firmware, and is
not covered by the project's GPL: a copy has to keep this attribution.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
