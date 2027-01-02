# The code, page 4 of 4

[&larr; Back](09-03-the-hardware-layer-the-screens-and-the-pc-build.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](10-help-wanted.md)

<!-- page, the listing goes on -->

```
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

[How Braino works inside](../../docs/DESIGN.md) explains the design of all this, with
diagrams.

`AppRegistry` matters more than it looks: each playable game declares its own
metadata once, including launcher icon, order, default visibility and the game's
own version (`docs/GAME-VERSIONS.md` says what each version changed), and the
registry binds that metadata to its concrete game instance alongside the
launchable system apps. That replaced the old split between `CATALOG_KINDS[]`,
`launchKind()` and the icon switch in `main.cpp`, which could drift silently.

<!-- /page -->

---

[&larr; Back](09-03-the-hardware-layer-the-screens-and-the-pc-build.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](10-help-wanted.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
