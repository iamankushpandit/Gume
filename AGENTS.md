# Agent instructions

This project keeps its rules in **`CLAUDE.md`** files. They apply to everyone
who changes this repository -- every agent, whichever tool you are, and every
human contributor. There is one rulebook, not an agent track and a people
track: [CONTRIBUTING.md](CONTRIBUTING.md) covers how work reaches the protected
`main` and `dev` branches, and these files cover what the change has to
honour. Read them as your instructions.

This file is the door for tools that read `AGENTS.md` rather than `CLAUDE.md`.
It states the rules in brief and says where each is written in full; where the
two ever differ, `CLAUDE.md` is right and this file is the defect.
`tools/check_docs.py` fails if this file stops linking a rulebook.

## The rulebooks

- [`CLAUDE.md`](CLAUDE.md) -- start here: the product's rules, which hold on
  every platform; build, architecture, invariants; working alongside other
  agents; and where each platform's rules live
- [`src/engine/CLAUDE.md`](src/engine/CLAUDE.md) -- screen lifecycle, the app
  registry, courses, progress
- [`src/games/CLAUDE.md`](src/games/CLAUDE.md) -- how to add or change a game
  or a system screen
- [`src/hal/CLAUDE.md`](src/hal/CLAUDE.md) -- hardware, persistence, profiles,
  sound, battery, watchdog; the **ESP32 boards' hardware notes** and the
  **Attaky Core's standing rules**
- [`src/ui/CLAUDE.md`](src/ui/CLAUDE.md) -- theming and drawing helpers
- [`host/CLAUDE.md`](host/CLAUDE.md) -- the **Linux platform**: the same `src/`
  as a PC program and as the whole-device images of the Anbernic RG40XX V and
  the Raspberry Pi Zero W and Zero 2 W
- [`host/android/CLAUDE.md`](host/android/CLAUDE.md) -- the same host build
  as an Android APK that is the device's home screen (the Meta Portal+ and
  the Galaxy Tab A; experimental, not published)
- [`docs/PORTING.md`](docs/PORTING.md) -- adding an ESP32 board, or a platform

**The game maker restates the card-game rules for a small model.**
[`tools/game_maker/`](tools/game_maker/README.md) makes games from a card,
not firmware games: it gives a local model a short digest of the guest API
(`brief.md`) and a starting game (`templates/game.c.tmpl`), and reads the
rest from the source -- the calls from `wasm/braino.h`, the limits from
`src/wasm/WasmApp.cpp` and `CardGame.h`, the needs and consoles from
`PlayAbilities.h`, `Compatibility.h` and `host/consoles/`. Change a guest
call, a limit, the listing's keys or what a game can need, and run
`python tools/game_maker/run_tests.py`, then update
those two files in the same commit -- otherwise the tool keeps teaching the
old rule. **A guest call is read a second time, in JavaScript, by
`web/console.js`**: the maker's own player, which opens a game where there is
no PC build. A new call, or one that behaves differently, is written there too. It opens a game in the PC build with card games through
`BRAINO_HOST_COMMANDS` (a test build's alone), so a change to those commands changes the tool.
Its Windows and FydeOS installers (`tools/game_maker/installer/`) are
built, installed, started and uninstalled in Actions by
`game-maker-installer.yml` (FydeOS's in Debian containers, by
`installer/fydeos/try-in-debian.sh`), and held back from the release by
`PUBLISH_GAME_MAKER` in `tools/release_ready.py`; the first
start is `setup.status()` / `setup.run()` behind the maker's own page, so a
change to what setup downloads is a change to both, and the site's
`gamemaker.html` (its pictures are of the maker's page) changes with them.
The page asks nothing of any other place: `maker.py` sends a policy that
forbids it, and `test_making.py` reads every file it serves.

## One console, multiple platforms

| Platform | Rules |
|---|---|
| ESP32 boards (the published product) | `src/hal/CLAUDE.md`, `docs/PORTING.md`, `docs/boards/` |
| Attaky Core (ESP32-S3, the Cyber Deck Plus; a product) | `src/hal/CLAUDE.md`, `docs/boards/Attaky-Core.md` |
| Linux: the PC build, the RG40XX V's card image and the Raspberry Pi Zero W and Zero 2 W card images | `host/CLAUDE.md` |
| Android: the same host build as an APK, on the Meta Portal+ and the Galaxy Tab A (experimental, compiled in CI, not published) | `host/android/CLAUDE.md`, `docs/ANDROID-KIOSK.md` |

One `src/` builds for all of them. **`host/` adapts to `src/`, never the
reverse**: no platform `#if` under `src/`; a difference is an interface with
one implementation per platform. Code only one board carries compiles only
into that board's image. `tools/check_platforms.py` checks both.

## The rules in brief

Each is written in full in the root `CLAUDE.md` under the heading given.

**A commit trailer names who is accountable; a branch name says what
changed.** ("Two standing rules") This project is built with AI coding tools
and says so openly -- in the README, in NOTICE.md and on the website. Nothing
in this rule hides that, and nothing in it may be read as asking you to. It is
about what a git trailer *means*. `Co-Authored-By:` is a claim of authorship
and, under the GPL, of copyright; a tool can hold neither, cannot accept the
licence and cannot answer for a defect. The author of record is the person who
directed the change, reviewed it, tested it and licenses it. So do not add
`Co-Authored-By:` naming a model, a "Generated with..." footer, or any
sign-off crediting a tool -- in commits, amends, squashes or PR bodies. If a
change was substantially drafted by a tool and that is worth recording, write
it as a plain sentence in the commit body ("drafted with an AI coding
assistant; reviewed and tested by hand"). Branches are `feat/<game-id>`,
`fix/<area>`, `docs/<topic>`, never named after a tool; rename one before
opening the PR (`git branch -m`). The `CLAUDE.md` filename is the one
exception.

**Docs are part of the change, not a follow-up.** ("Two standing rules")
README, the rulebooks, About, the mock-ups, the changelog -- in the same
commit as the change they describe. Run every `tools/check_*.py` before you
commit; "Which rules a machine checks" in `CLAUDE.md` says what each covers
and which rules only review can catch.

**Every diagram has a figure number and says what it shows.** ("Every diagram has a figure number") In a document it
is an SVG in `docs/design/` on a line of its own, and the line under it reads
`*Figure 3. What the picture shows.*`: numbered from 1 in each document, then a
sentence or two that a reader who has not read the text around it understands.
A picture that compares two things names both; never only "before" and "now".
Drawing it is `tools/gen_design_art.py`'s, and `tools/doc_pages.py`, which
`check_docs.py` runs, refuses a diagram without its line or out of order.

**Every file says who wrote it, and under what licence.** Run
`python tools/check_licenses.py --fix` on a new file; never hand-type a notice.
The holder is `iamankushpandit` and nothing else.

**No identifiers in this repository.** ("No identifiers in this repository")
Nothing that identifies one physical device, one network or one person: no
MAC, no SSID, no PIN, no player's name -- not in a tool file, a comment or a
fixture. Identify a board by `Board::deviceId()`; the boot banner prints
`device=`, never `mac=`. `check_identifiers.py` catches MACs, public IPs, home
folders and the ids in a console's log, and nothing else, so a clean run is
not permission.

**No data collection.** ("No data collection") Exactly four things leave the
device: an NTP time query, an `ip-api.com` lookup to guess the time zone, at each start-up and Sync until a zone is picked, the opt-in, non-connectable BLE beacon, and the daily
update-availability check. **That list is closed**, on every platform. A fifth
outbound flow needs the maintainer's agreement in an issue *before* the code
exists. Anything that transmits, stores or shares data changes the About radio
page and the README privacy section in the same commit.

**Players.** The people holding the console are players, young players and the
administrator -- never a word for an age group. `check_docs.py` checks it.

**Know what a frame costs.** ("Responsiveness rule") A 20ms budget. No NVS
read in a hot path (RAM mirror in `Board`), no `delay()` on a render path, no
sampling a sensor from a getter, no rebuilding content that did not change.

**A full redraw is the exception.** ("Rendering model") Draw what appeared;
erase only what moved, with a clear rectangle derived from the geometry; route
header changes through `requestChromeRender()`. A screen transition is always a
full repaint.

**There is no garbage collector.** ("Memory rule") No `new`/`malloc`, no
`String` in anything that runs per frame, fixed buffers, give back what you
borrowed in `end()`. The card-game runtime (`src/wasm/`) is the one place
that allocates, at the seventeen lines the memory rule names;
`check_frame_rules.py` counts them and refuses an eighteenth.

**Refactor a large file first.** ("Modularity rule") A `.cpp` past ~600 lines,
or a function in `src/main.cpp` past ~400 lines of logic, is split before the
requested change, in a commit of its own that changes no behaviour.

**Find out in a test firmware of its own, before you change Braino.** (the
owner's rule, 2026-12-30; "A test firmware first") When the answer depends on
what the hardware does -- memory, speed, a radio, a card, a screen's colours,
sound -- write a small firmware that is only the test, with every value set
over the cable, push it until it fails, and show the owner the findings.
Only then does Braino change. Propose it yourself; do not wait to be asked.

**Lay out against the panel you are on.** System screens read
`tft.width()`/`tft.height()`, never `SCREEN_WIDTH`/`SCREEN_HEIGHT`. Portrait is
decided screen by screen (issue 22); the launcher, lock screen and saver
support it and must keep doing so.

**Adding a game or an app** has a whole checklist -- code, docs, screens,
verification -- under "Adding a game or an app" in `CLAUDE.md`. A game's
listing (`AppMetadata`) is in `src/catalog/GameListings.cpp`, apart from its
code; `APP_REGISTRY` binds it; nothing derived from the
registry (About, the launcher, Settings' games list, the site) is hand-edited.

**A new game or app ships with its automated tests, or it is not released.**
(the owner's rule, 2026-12-22; "Adding a game or an app", step 16) Anything
added to the image -- a game, a system app, any new `APP_REGISTRY` entry --
comes with automated tests in the same change: a host test in `test/host/` of
its rules, its course or its pure logic, whose header names the app's id on a
`// Covers: <id>` line (and, where `docs/TESTS.md` exists, named in one of
its `test` rows), and a play of it in `tools/walk_test.py` by the
remote's keys and by the phone's touch pad (`@plays("<id>", "keys")` and
`@plays("<id>", "touch")`, each with its `@part(covers=, needs=)`;
[`docs/TESTING-A-PLATFORM.md`](docs/TESTING-A-PLATFORM.md)).
`tools/check_game_tests.py` fails on an app with
neither, and runs on every pull request and before every release. The games
and apps that came before the rule are in `tools/game_tests_baseline.json`, a
list that may only shrink: never add an id to it, and take one off in the
change that brings its test.

**Words on a system screen go through `Lang::tr()`.** ("Invariants worth
knowing") Keep the English and translate as it is drawn; never cut text at a
byte count; never translate a typed name, a log line or a console reply. Then
`tools/gen_lang.py` and `tools/check_lang.py`:
[docs/LANGUAGES.md](docs/LANGUAGES.md).

**Adding a board** is [docs/PORTING.md](docs/PORTING.md): a profile header and
a `[board_*]` section, bring-up checked on the hardware, a page in
`docs/boards/`, and on the web installer -- a board people cannot flash from
the page is not supported.

## Working alongside other agents

("Working alongside other agents" in `CLAUDE.md` has the whole protocol.)

1. **Start in your own worktree, from `dev`**:
   `git worktree add ../GUme-<slug> -b feat/<slug> dev`. Never `git switch`
   inside the main checkout. `git fetch origin` before forming any opinion
   about a branch; if `dev` still looks like the wrong base, say what you
   measured and ask -- an explanation is not an approval.
2. **Read `git status` first.** Uncommitted work that is not yours is normal.
   Stage explicit paths, never `git add -A`. Don't merge or push unless asked.
   `main` and `dev` are protected: every merge is a pull request with `verify`
   green.
3. **After touching `AppRegistry.cpp` or `src/catalog/GameListings.cpp`**, run
   `python tools/check_catalog.py` before anything else.
4. **One board, one serial port, shared by everyone.** Take the lock at
   `$(git rev-parse --git-common-dir)/gume-board.lock` before any build, flash
   or monitor; release it even on failure; a lock with no live process behind
   it is stale -- delete it and say so. Never flash or factory-reset without
   saying so first.
5. **A release is a `v*` tag on `main`.** `release.yml` does the rest and
   refuses a `-SNAPSHOT` or a tag that disagrees with `BRAINO_VERSION`. It
   builds every image and runs every emulator test before it publishes
   anything, then publishes the cards and the release in that one run;
   never tag a versioned card by hand (`tools/check_release_gate.py`).
   On the ESP32 boards that test is QEMU: each image must start as far as
   its app, and `env:qemu` must answer `identify` and walk every game and
   system app on QEMU's panel, and outlive a full data storage
   (`tools/esp32_qemu.py`). It does not test
   the real panel's SPI timing, resistive touch, sound, the radios, the SD
   card or the battery, so a change to any of those is still checked on a
   board.
6. **Clean up once it is merged.** When your work is on GitHub, remove your
   worktree and its build output in the same session (`git worktree remove`,
   never `--force`). Never delete what exists nowhere else, nor videos, their
   frames or renders; the steps are in `CLAUDE.md`, "Clean up once it is
   merged".

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
