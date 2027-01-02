# Credits and licensing, page 2 of 2

[&larr; Back](12-01-the-terms-and-the-libraries.md) &middot; [Credits and licensing](12-credits.md) &middot; [Contents](../../README.md#the-guide)

<!-- page -->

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
| Accented, Cyrillic and Hindi letters; all text on the PC, handheld and Android builds | [GNU FreeSans](https://www.gnu.org/software/freefont/), by the GNU FreeFont contributors, cut down; see [host/fonts](../../host/fonts/README.md) | GPL-3.0-or-later with the font exception — same licence as this project |
| Mirabble's word list | [ENABLE](https://github.com/dolph/dictionary) (`enable1.txt`), cut to two to eight letters; see [tools/third_party/wordlist](../../tools/third_party/wordlist/README.md) | Public domain |

**Every picture compiled into this firmware is MIT, public domain or CC BY
4.0, the capitals and regions are ODbL, and the letters are under the
project's own GPL.** CC BY 4.0 and ODbL both ask for credit, which is why
Human Body's drawings and the capitals are named here and in
[NOTICE.md](../../NOTICE.md#bundled-work).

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

<!-- /page -->

---

[&larr; Back](12-01-the-terms-and-the-libraries.md) &middot; [Credits and licensing](12-credits.md) &middot; [Contents](../../README.md#the-guide)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
