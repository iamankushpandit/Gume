# Checks and releases, page 3 of 3

[&larr; Back](08-02-what-runs-on-every-pull-request.md) &middot; [Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-code.md)

<!-- page -->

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

<!-- /page -->

---

[&larr; Back](08-02-what-runs-on-every-pull-request.md) &middot; [Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-code.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
