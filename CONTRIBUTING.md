# Contributing

GUme is the repository behind **Braino!**, a small firmware project with a
large code surface: 56 built-in games, 8
system apps (10 where games from a card run), hardware drivers, generated screenshots, a web installer and CI.
The repo includes explicit instructions and machine checks to keep that
surface consistent. Read those instructions first; they are part of the
engineering process, not side notes.

Everyone taking part here is covered by the
[Code of Conduct](CODE_OF_CONDUCT.md). Security problems go through
[SECURITY.md](SECURITY.md), never a public issue. If you are looking for
something to work on, the [open issues](https://github.com/iamankushpandit/Gume/issues) are the current list of
what this firmware does not do yet -- and
[#44](https://github.com/iamankushpandit/Gume/issues/44) needs no hardware at all.

Start here:

- `AGENTS.md`: the index of the rulebooks, and the rules in brief.
- `CLAUDE.md`: the product's rules -- architecture, build commands,
  invariants, workflow -- and where each platform's rules live.
- `src/engine/CLAUDE.md`: screen lifecycle, app registry, progress tracking.
- `src/games/CLAUDE.md`: how games and system screens are structured.
- `src/hal/CLAUDE.md`: board, storage, profiles, watchdog and hardware rules.
- `src/ui/CLAUDE.md`: renderer, theme, widgets and drawing helpers.
- `host/CLAUDE.md`: the same `src/` on Linux -- the PC build and the
  card images of the Anbernic RG40XX V and the Raspberry Pi Zero W and
  Zero 2 W. `host/` adapts to `src/`, never the reverse.
- `host/android/CLAUDE.md`: the same host build as an Android APK
  (experimental, not published).

These files exist because multiple contributors can work on this repo at the
same time. They are the rules for every contributor, and a pull request is
reviewed against them. They explain how to keep changes small, avoid stepping
on another contributor's work and preserve the firmware's performance and
memory constraints.

## No Data Collection

Braino collects nothing about the player using it, and no contribution may
change that. It is not a default, a setting or an opt-in that happens to be
switched off — it is what the product is. This is the one rule here that a
maintainer cannot wave through in review.

Four things leave the device. This is the complete list:

| Flow | What goes out | Controlled by |
|---|---|---|
| NTP | A time query to `pool.ntp.org`, falling back to `time.google.com` and `time.cloudflare.com` | Only once Wi-Fi is set up, and Wi-Fi can be skipped entirely; the Wi-Fi screen's Time switch turns it off |
| Timezone guess | A request to `ip-api.com` at each start-up and Sync until a zone is picked, which necessarily shows that host the device's public IP | The same Wi-Fi switch and the Time switch; stopped by picking a zone by hand |
| BLE beacon | A device name and two id bytes -- on an ESP32 board the last two of the Bluetooth MAC, on Linux and Android from a random id the console made -- non-connectable. With Nearby play on, also a game index and a best score — and, while a game between consoles is running, the moves: a session number, a move number and two small numbers saying what was played (two board squares; for Ludo a seat and a token; for Backgammon the two points one checker moved between). No name, no profile, no score travels with a move | Off by default, opt-in from *Settings → Device → Beacon* |
| Update check | A bare GET of one static file listing the current version of every supported board. Nothing about this device goes with it: no version, no board id, no query string — so the request is byte-identical from every Braino in the world, and the comparison happens on the device | The same Wi-Fi switch. It has no switch of its own; it waits for a set clock, so the Time switch stops it too, and a device with no Wi-Fi configured never makes the request |

The update check was added in 5.7.0, and it is the example of how this list is
allowed to grow: agreed first as a change to what the product promises, then
built so the promise is enforced rather than asserted. Two properties carry it,
and `tools/check_privacy.py` fails the build if either is lost — the URL may
never gain a query string or a board/version parameter, and the address shown
to the owner is compiled into the firmware rather than read out of the
response. The first keeps the request anonymous; the second means the worst a
hostile network can do is display a wrong version number, rather than point a
young player at an address of its choosing.

Adding a fifth changes what the product promises its owners. Raise it in an
issue and get agreement before writing the code, because a pull request that
adds one gets closed on principle rather than on quality.

Concretely, do not add:

- analytics, usage counters, or crash and error reporting to any server;
- any HTTP, UDP or DNS request beyond the table above;
- a player's name, profile name, score, progress or usage history inside
  anything that is transmitted;
- an identifier derived from something a player typed;
- a dependency that phones home, checks for updates, or fetches remote content
  at runtime;
- a field in the BLE advertisement that identifies a person rather than a
  device — and there is no room for one regardless, the payload with Nearby
  play on is already exactly 31 bytes.

Storing is not collecting. Scores, mastery data and profiles live in the
console's own storage and never leave it, which is the design rather than a
compromise. Nothing needs an account, and there is nothing to sign in to.

If a change to what is transmitted or stored is agreed, four documents are part
of that same commit: the About app's radio page — which must *read* the state
from the firmware, not restate it — the README Privacy section, the privacy
section of `site/index.template.html`, and this file. **A privacy claim that
has drifted from the hardware is worse than no claim at all, because it is
believed.**

The project's own infrastructure holds the same line. The web installer flashes over Web Serial from inside
the browser — no firmware, serial number or board detail is uploaded anywhere.
The site makes two third-party requests: the `esp-web-tools` module it loads
from unpkg.com for the installer, and GoatCounter's visit counter from
`gc.zgo.at`, which counts visits and clicks on the download and install links
without cookies. Each sees a visitor's IP the way any CDN does. YouTube videos
load only when clicked. Do not add another.

## What would help most

**Board ports.** Braino ships on five ESP32 boards (the table is in
[docs/boards/](docs/boards/README.md)), and on the Attaky Core, with
the RG40XX V's and the Raspberry Pi Zeros' card images built from `host/`. The CYD family has many variants whose differences fail
silently — backlight on GPIO21 versus GPIO27, GPIO34 as a battery sense here
but a light sensor on the ESP32-2432S028R. A board is described in two files
and nowhere else — a profile header in `include/boards/` and a `[board_*]`
section in `platformio.ini` — and no file under `src/` names a GPIO. The
mechanics, the bring-up checks and what a port has to land with are in
[docs/PORTING.md](docs/PORTING.md): the profile and the PlatformIO env, then
bring-up on the hardware, then a page in `docs/boards/` saying what was
checked and how. The known problems on that page are not optional. When the
maintainer wants a build flashable from the browser before it ships, its CI run
goes into `site/experimental.json` and the site's Experimental page offers it;
see `CLAUDE.md`. **Nor are the photos in the board-port issue form**: the front
and back of the board with the chip markings readable, and the screen under
any Braino! image already on it. The same name is sold with different glass
inside -- the dual-USB CYD ships with ILI9341 or ST7789 under one listing --
so a port is written from the pictures, not the name. Every pull request's CI
run attaches each product image it built, which is how a build reaches the
owner of a board nobody here has.

**Cases.** [`cases/`](cases/README.md) holds a printable enclosure per board,
in a folder named after the `BOARD_NAME` the firmware reports. A case is
optional — nothing about board support depends on one — but most people
building this have never designed an enclosure, and a port that ships a shell
is a complete package rather than a bare board. Print notes, fastener sizes and
"here is what I got wrong on the first print" are worth as much as the mesh
itself. `cases/README.md` has the layout to follow.

**Tell us what's wrong with the code.** Bug reports and code critique are
genuinely valuable — please
[open an issue](https://github.com/iamankushpandit/Gume/issues), and if you
can, say how you'd fix it. Hardware assumptions that were never measured are
the most valuable of all.

## Branches And Protection

`main` and `dev` are both protected on GitHub. Neither can be force-pushed or
deleted, and changes reach them through a pull request whose CI has passed.

| Branch | What it holds | How work lands |
|---|---|---|
| `main` | Released firmware — what the web installer flashes | Pull request from `dev`, after the build has been tested on hardware; or from `release/<version>` or an agreed `hotfix/<topic>`. CI refuses any other branch |
| `dev` | Integration branch, and the base for everything below | Pull request from a topic branch or a fork |
| `feat/*`, `fix/*`, `docs/*` | One concern each, short-lived | Rebased on `dev` and opened as a pull request |

In force on both branches: a pull request is required, the `verify` job in
`.github/workflows/ci.yml` must pass, the branch must be current with its base
before it can merge, review conversations must be resolved, and force-push and
deletion are blocked. `main` additionally requires linear history, so rebase or
squash rather than merging a stale branch into it. Repository admins can bypass
these rules — that exists for an emergency such as a broken release, not as a
normal route, and using it skips the CI that would have caught the problem.

`verify` also runs on pushes to `main` and `dev`. That is deliberate
belt-and-braces: the pull-request trigger alone left `main` unchecked, and it
stayed red for weeks without anyone seeing it. If an admin bypass ever does
land something on `main`, the push run is what says so. It is scoped to those
two branches rather than to every branch because a topic branch with a pull
request open matches both triggers, and ran the whole job twice for every
commit.

The job always runs on a pull request, whatever the change touches, because
`verify` is the required check: a required check that never runs does not read
as passed, it reads as still expected, and the pull request waits for a status
that will never arrive. So the skipping happens a level down. A pull request
touching only `docs/`, `cases/`, `site/`, Markdown, `LICENSE`, or a tool or
workflow no build runs, skips the firmware build and reports on the repository
checks alone; anything else builds what `tools/envs.py --for-changes` says it
reaches. `paths-ignore:` on the trigger is the
obvious way to do this and is the trap -- it would make every
documentation-only pull request permanently unmergeable.

`git push origin main` will be rejected. That is the protection working; open a
pull request instead.

## Contributing From A Fork

Forking is the normal path, and the only one available if you are not a
collaborator on this repository. Base your work on `dev`, not `main`:

```bash
gh repo fork iamankushpandit/Gume --clone
cd Gume
git remote add upstream https://github.com/iamankushpandit/Gume.git
git fetch upstream
git switch -c fix/<slug> upstream/dev
```

Work, commit, then push to your fork and open the pull request against `dev`:

```bash
git push -u origin fix/<slug>
gh pr create --repo iamankushpandit/Gume --base dev
```

Keep the branch current — `git fetch upstream && git rebase upstream/dev` —
because the protection rules will not let a stale branch merge. Leave "allow
edits by maintainers" ticked so a maintainer can rebase or fix a check for you.
If you point an open pull request at another base branch, close it and open it
again: GitHub starts no check for the change of base, and what is tested depends
on it.

CI runs on pull requests from forks with a read-only token, so `verify` will
report on your PR without any secret being exposed to it. That one job covers
three things, and it is worth knowing which of them your change triggers:

- **The repository checks and site generation always run**, on every pull
  request, including a documentation-only one: `check_docs`, `check_boards`,
  `check_catalog`, `check_frame_rules`, `check_type`, `check_privacy`, `check_identifiers`,
  `check_licenses`, `check_credits`, `gen_board_docs.py --check` and `gen_site.py`. They are
  cheap and are exactly what a docs change can break. So is every test in
  `test/host/`, which the `host` job runs through `tools/run_host_tests.py`.
- **The firmware build is skipped** when a pull request touches only `docs/`,
  `cases/`, `site/`, Markdown or `LICENSE`, or files of `tools/` and `.github/`
  that no build runs. A script or a workflow that a job runs starts that job:
  `tools/envs.py` lists them, and `check_ci_inputs.py` fails when one is
  missing.
- **When it does build, a pull request builds selectively** -- `app` always,
  plus whatever `tools/envs.py --for-changes` says the diff reaches. The bench
  probes are never built there; if you change one, build it yourself
  ([README, Diagnostics](docs/guide/07-03-diagnostics.md#diagnostics)).
  The screen tests are chosen the same way: one game's files play that game
  and the shared screens, anything shared plays everything, and the top of the
  run says what was left out and why (`tools/choose_tests.py`).
  Every product and experimental environment is built on a push to `main` or
  `dev`, which is the safety net rather than the first line of defence. If your change touches something every board shares, build
  the full derived set locally before opening the PR.

What CI cannot do is flash a board: anything touching hardware, touch, storage
or a screen still needs a human with the device, so say in the PR what you
tested and on which board.

Maintainers with push access can branch inside the repository instead of
forking — the worktree flow below — but the pull request and CI requirements
are identical either way. There is no path that merges to `main` or `dev`
without one.

## Working On A Change

1. One concern per branch. Branch from `dev`.
2. Prefer a separate worktree for a new requirement:
   `git worktree add ../GUme-<slug> -b fix/<slug> dev`.
3. Check the worktree before editing: `git status --short --branch`.
4. Read the relevant `CLAUDE.md` file before changing a subsystem.
5. Keep the change scoped. Stage explicit paths; do not use `git add -A` in a
   mixed worktree.
6. The commit author is the person accountable for the change. This project
   is built with AI tools and says so openly (see "How this is built" in
   [NOTICE.md](NOTICE.md)); a `Co-Authored-By` trailer is a different thing --
   a claim of authorship and copyright that a tool cannot hold -- so no
   `Co-Authored-By` naming a model and no generated-by footers. Say it in the
   commit body in plain words if it is worth saying.
7. Update docs in the same commit when behavior, architecture, screens,
   settings, dependencies, build figures or privacy claims change.

## Building And Flashing

Build the app:

```bash
pio run
```

Build every firmware environment. The list is *derived* from `platformio.ini`
rather than typed out, because typing it out is what went wrong: this section
said `pio run -e app -e bringup -e wifidiag` for most of the project's life,
which quietly omitted `batdiag`, and then three more boards arrived and it was
missing seven. `.github/workflows/release.yml` builds the same set the same
derived way.

```bash
pio run $(python tools/envs.py --product --pio-args)
```

`tools/envs.py` is the one list of environments: `--product` is every board
that is published, `--experimental` the ones that are not yet, `--diagnostic`
the bench probes, `--all` everything. For everyday work `pio run -e app` is
usually enough. Build the product set (and `--experimental`) before opening a
pull request that touches the HAL, a board profile, `platformio.ini` or
anything else every board shares -- CI builds them all on a push to `main` or
`dev`, and a break that only shows up on the third board is a break you want
to find here. If you changed `src/`, also build `host/` (see `host/CLAUDE.md`)
and run `python tools/run_host_tests.py`.

Before any build, upload or serial monitor session, take the shared board lock.
It lives in the common git directory so every worktree sees the same lock:

```powershell
$lock = Join-Path (git rev-parse --git-common-dir) "gume-board.lock"
"$PID|build|$(Get-Location)|$(Get-Date -Format o)" | Set-Content $lock -Encoding utf8
```

Release it when the command finishes. If a lock already exists, read
`CLAUDE.md` for the stale-lock protocol before touching it.

Flash the connected board only when you are ready to overwrite the device state:

```bash
pio run -e app -t upload
```

Flashing can disturb calibration, profiles and scores on the shared physical
board. Say what you are doing before flashing in a shared session.

## Checks

Run the checks that match your change. For normal firmware work, run:

```bash
for c in tools/check_*.py; do python "$c" || echo "FAILED: $c"; done
python tools/run_host_tests.py
pio run -e app
```

Every `tools/check_*.py` is listed, with the rules it enforces, under "Which
rules a machine checks" in `CLAUDE.md`. CI's required `verify` job runs those
checks, `gen_board_docs.py --check`, the host tests and site generation on
every pull request, so running them locally is running the gate:

```bash
python tools/gen_site.py --out /tmp/gume-site-check
```

`gen_site.py` writes the landing page and the installer's flash manifests. It
is ungated in CI -- it runs even on a documentation-only pull request, because
changes under `site/`, `docs/`, `tools/` and `.github/` are the ones most likely
to break the installer, and they are exactly the ones the firmware build skips.

If a screen layout changed, regenerate screenshots:

```bash
python tools/gen_screens.py
```

Then inspect the changed PNGs in `docs/screens/`.

## Adding A Game

**Make a game without a subscription.** You do not need a paid AI tool, or
any AI tool, to make a game. [`tools/game_maker/`](tools/game_maker/README.md)
runs a free coding model on your own computer (llama.cpp and a Qwen coding
model, downloaded once by its setup, which installs nothing outside the
repository) and makes a **game from a card**: a small WebAssembly program in
`wasm/<id>/`, written against `wasm/braino.h`, that a console plays from a
microSD card. It asks first what the game needs and shows which consoles
will play it; the model writes only the game's one C file; the tool does the
listing, the build, the checks and the card folder. Nothing in the firmware
changes, so none of the steps below apply to such a game. It shows you the
contribution terms before it commits, and it never pushes: you send the pull
request yourself. It suits simple games -- a quiz, a tapping game, a small
board.

A game built into the firmware is still added by hand:

Use `src/games/CLAUDE.md` and the full checklist in `CLAUDE.md`. The short path
is:

1. Add `src/games/NewGame.h` and `src/games/NewGame.cpp`.
2. Subclass `AppGame` unless the screen needs privileged system access.
3. In `src/catalog/GameListings.cpp`, add the game's listing: one
   `AppMetadata` block with the stable id, title, subtitle, blurb, launcher
   icon, launcher index, default visibility and version (1 for a new game; a
   row in `docs/GAME-VERSIONS.md` for each), and its accessor.
4. Add an `AppScoreInfo` only if the game records a score.
5. Add the game instance to `src/games/GameInstances.h`.
6. Bind metadata and instance in `src/engine/AppRegistry.cpp`.
7. Update `PLAYABLE_APP_COUNT` in `src/engine/AppRegistry.h`.
8. Add README game table text and screenshot references.
9. Add or update a renderer in `tools/gen_screens.py`, then run it.
10. Run catalog, frame, docs and PlatformIO checks.
11. Flash and play the game on the device.
12. Ship its automated tests in the same pull request, or it is not
    released: a host test in `test/host/` whose header says
    `// Covers: <id>`, and a play of the game in `tools/walk_test.py` by keys
    and by touch (`@plays("<id>", "keys")`, `@plays("<id>", "touch")`,
    each with the `@part(covers=, needs=)` line that says what it tests).
    `tools/check_game_tests.py` checks both.

Keep game code on the app-facing API: `AppContext`, `Ui::Renderer`, scoped
storage and feedback helpers. Normal games should not include `Board.h` or draw
directly through `TFT_eSPI`.

## Adding A System App

System apps are screens such as Settings, Wi-Fi, Profiles, Scores,
Progress, About, System Info, Nearby and, where games from a card run, Expansions. They can use `GameHost` only when they truly need privileged board
access.

System apps must:

- Read `tft.width()` and `tft.height()` at render time: the same screen runs
  on every panel size. Portrait is decided screen by screen (issue 22); the
  launcher, the lock screen and the saver support it and must keep doing so.
- Use `requireCapability()` before privileged actions.
- Keep privacy and radio claims in README and About accurate.
- Derive catalog facts from the registry rather than restating them.

## Fixing A Bug

Start from the symptom and keep the repair narrow:

1. Reproduce or inspect the affected game or screen.
2. Read the subsystem `CLAUDE.md` file.
3. Preserve the dirty/full-dirty rendering model. Do not replace it with a
   generic UI framework.
4. Avoid heap churn in hot paths. Prefer fixed buffers and `snprintf` over
   Arduino `String` in per-frame logic.
5. Add or update focused checks when the behavior can be tested on the host.
6. Regenerate screenshots if layout changed.
7. Run the relevant checks and build all environments.
8. Flash and verify on the board when the bug is visual, touch-related,
   storage-related or hardware-related.

Small fixes are preferred. If a file grows past the modularity thresholds in
`AGENTS.md` or `CLAUDE.md`, split it first and keep that refactor separate from
the behavior change when possible.

## Persistence And Profiles

Do not hand-build NVS keys. Use the storage helpers on `AppContext` or `Board`.
Profile prefixing, app scoping, guest write suppression and legacy migrations
are owned by the HAL. If you change persisted formats, update the schema
migration and test profile deletion and slot shifting.

## Cutting a release

A release is a tag, pushed on `main`. Everything else is automatic:

```bash
git tag -a v5.0.1 -m "Braino! 5.0.1" && git push origin v5.0.1
```

`.github/workflows/release.yml` builds every product environment
(`tools/envs.py --product`), packs them with `tools/pack_release.py`, and publishes a GitHub
release carrying, per environment, all four flash parts and a single
`-merged.bin` to write at `0x0`, and the games from a card in one zip --
plus `SHA256SUMS.txt`, `FLASHING.txt` and `THIRD-PARTY-LICENSES.txt`, the
libraries the images contain and their licences.
Release notes are lifted from the `CHANGELOG.md` section for that version,
pictures included, so there is no second set to keep in step. Nothing is published until, in the
same run, every repository check and every host test has passed; the PC
build has been walked with the sanitizers, as it is and with card games on;
Android has compiled; every ESP32 image has started in QEMU, and every
screen has been walked there; both Raspberry Pi images have booted in QEMU
and answered; the RG40XX V's card has been built; and every game from a card
has been compiled from its source. The two cards are then published as their
own releases beside it, and the site last. The game maker's installers are
held back from the release for now. `CLAUDE.md`'s "Cutting a release" has the
jobs, and how a release that stopped part-way is finished.

Check three things before tagging:

1. `include/AppVersion.h` carries the real version, not a `-SNAPSHOT`. The
   workflow refuses to publish a snapshot: `dev` carries one between releases
   by design, and the first mistaken tag would otherwise publish a "release"
   that the firmware itself calls unreleased.
2. `CHANGELOG.md` has a `## <version>` section, dated.
3. The build figures in `README.md` and `CLAUDE.md` came from a build of the
   branch being released. `tools/build_stamp.py` compiles the branch name into
   the image, so a figure measured on a topic branch is a few bytes out on
   `main` -- measure with `GITHUB_REF_NAME=main pio run -e app`.

Run `python tools/board_regression.py --ports <ports> --run <CI run>` on the
boards: before every tag, and after a change to the platform (the radios,
memory, sleep, or what plays a game from a card). It says what is the same,
better, worse or broken beside the last version, and what a person still has
to try. A step it could not try has not passed.

Say too whether the release needs a person to try the hardware, and what. After
the tag, the last job of the Pages run checks the live website, and
`CLAUDE.md`'s "After a release" lists what is left for a person.

The tag and `BRAINO_VERSION` must agree, and the workflow fails if they do
not. A published release cannot be quietly corrected, because people have
already downloaded it.

To rehearse the packing without tagging anything, run it against a local
build:

```bash
pio run $(python tools/envs.py --product --pio-args)
python tools/pack_release.py --out dist --strict
```

Packing refuses to run until every product environment is built, so this
needs the full product build above, not `pio run -e app` alone; `--strict`
also refuses an environment with no description.

Afterwards, open the next version on `dev` as a `-SNAPSHOT`, so a board
flashed from `dev` cannot be mistaken for the release it is ahead of.

## Pull Requests

Open it against `dev` unless you are a maintainer cutting a release, which is
the one case that targets `main`.

A useful PR includes:

- What changed.
- Why it changed.
- How it was tested, including exact `pio` size figures when firmware changed.
- Screenshots or regenerated mockups for UI changes.
- Any hardware validation that was done or still remains.

Before asking for a merge: `verify` green, the branch rebased on its base, and
every review conversation resolved. The protection rules enforce all three, so
a PR that is not ready simply will not offer the merge button.

Firmware that has only been built, never run, does not go to `main`. CI proves
it links and fits in flash; it cannot prove a screen draws, a touch target is
reachable or a battery reading is sane. `dev` is where a change waits for
somebody to hold the board.

## Licensing

This project is licensed **GPL-3.0-or-later** — see [LICENSE](LICENSE), and
**every file says so itself**. Each source file, script, workflow and document
carries a short notice naming the licence (as an SPDX identifier), the
copyright holder, where the work came from, and what reuse requires. Add a new
file and `python tools/check_licenses.py --fix` will write it for you;
`python tools/check_licenses.py` runs in CI and fails on a file that has none.
Do not delete a notice, and do not put a different holder in one -- a file
whose header disagrees with LICENSE is worse than a file with no header,
because it is the header a downstream reader will rely on.

The reason for having them at all is that a licence at the root of a
repository is a claim about the repository, and the thing that actually
reaches a stranger is a single file: one `.cpp` pasted into a forum answer,
one script copied into another tree, one page of documentation lifted into a
wiki. Split from its repository, an unmarked file carries no author, no terms
and no way back to either.

### What you agree to when you contribute

Your contribution is licensed GPL-3.0-or-later, and you also accept the
[contribution terms in NOTICE.md](NOTICE.md#contribution-terms). There is no
separate agreement to sign: opening a pull request, and ticking the box for
those terms in its template, is accepting them. They cover everything you
contribute -- a game, a fix, a test, artwork, documentation.

Contributing to this repository needs no trademark permission -- the names
stay where they are.

Copyright in this source is held by iamankushpandit; **Braino!**, the game
names and **GoodTime Micro Company™** are trademarks of GoodTime Micro
Company™. Those are two different things under two different bodies of
law, and [NOTICE.md](NOTICE.md) keeps them apart. The practical consequence
is one line long and only applies if you *fork and ship*, not if you
contribute here: rename the product before you distribute a build. The name
shown on screen and the copyright lines are one header,
`include/AppVersion.h`; [NOTICE.md](NOTICE.md) lists the few other places
the name appears. If you port Braino to another board
and distribute it, or ship a device running a modified build, GPL-3.0 requires
you to make the corresponding source available under the same licence — which
is the point: ports should stay available to the people holding the hardware.

The bundled libraries and artwork keep their own permissive licences
(`TFT_eSPI` FreeBSD, `ArduinoJson` MIT, `NimBLE-Arduino` Apache-2.0,
`map-n-flag` MIT, `wasm3` MIT), all GPL-3.0-compatible. Do not add a dependency under a
licence that is not — anything GPL-incompatible, or "non-commercial" and
similar source-available terms, cannot ship in this firmware. If you are
unsure, raise it in the issue before writing the code.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
