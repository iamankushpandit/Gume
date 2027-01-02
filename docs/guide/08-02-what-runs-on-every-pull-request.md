# Checks and releases, page 2 of 3

[&larr; Back](08-01-from-a-pull-request-to-a-release.md) &middot; [Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](08-03-the-card-images-and-a-release.md)

<!-- page -->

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
  once ([docs/TESTING-A-PLATFORM.md](../../docs/TESTING-A-PLATFORM.md)). The PC build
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

<!-- /page -->

---

[&larr; Back](08-01-from-a-pull-request-to-a-release.md) &middot; [Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](08-03-the-card-images-and-a-release.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
