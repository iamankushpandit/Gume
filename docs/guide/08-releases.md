# Checks and releases

*Chapter 8 of the Braino! guide.* [&larr; Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [The code &rarr;](09-code.md)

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

---

[&larr; Build it yourself](07-build.md) &middot; [Contents](../../README.md#the-guide) &middot; [The code &rarr;](09-code.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
