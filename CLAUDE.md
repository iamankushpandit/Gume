# GUme — Braino!

These rules apply to everyone changing this repository, human or agent. `CONTRIBUTING.md` covers how a change reaches the protected `main` and `dev` branches; this file covers what the change itself has to honour.

## Two standing rules — do these without being asked

**A commit trailer names who is accountable; a branch name says what changed.**
This project is built with AI coding tools and says so in the open -- in the
README, in NOTICE.md and on the website -- so nothing in this rule is about
hiding that, and nothing in it may ever be read that way. It is about what a
git trailer *means*. `Co-Authored-By:` is a claim of authorship, and under the
GPL a claim of copyright: a tool cannot hold copyright, cannot accept the
licence, and cannot answer for a defect. The author of every commit here is
the person who directed it, reviewed it, tested it on hardware and licenses
it, and the trailer has to say so, because downstream tooling, and anyone
reading the history, takes it literally. So: no `Co-Authored-By:` naming a model, no
"Generated with..." footer, no sign-off crediting a tool -- in commits, amends,
squashes and PR bodies. If it is worth saying that a change was drafted with a
tool, say it in the commit body in a sentence a reader can weigh ("drafted
with an AI coding assistant; reviewed and tested by hand"), not in a trailer
that machines parse as an author.

Names describe the work, not the workbench. A branch is `feat/<game-id>`,
`fix/<area>` or `docs/<topic>`, never `<tool-name>/fix-the-thing`: that says
which tool was open that day and nothing about the change, and it is permanent
-- it is in the merge commit, the pull request and every clone. The same goes
for file names, identifiers and comments: a comment saying which tool typed a
line is not information about the line. If you find yourself on a branch named
after a tool, rename it before you open the pull request
(`git branch -m <new-name>`).

The `CLAUDE.md` files are the one exception, because that filename is how an
agent finds this rulebook at all. The rule is about what a *change* carries, not
about what the rulebook is called.

**Docs are part of the change, not a follow-up.** If a change alters behaviour,
architecture, dependencies, screens, settings, the game list or the build, then
in the *same* commit update `README.md` (feature set, game count, the flash/RAM
figures from your own `pio run`, version), this file (architecture, invariants,
build), `AGENTS.md` (agent protocol) and the relevant directory `CLAUDE.md`.
A README claiming the wrong game count or a stale flash figure is a defect
belonging to whoever last changed the thing it describes.

**The README is a short page; the rest is the guide.** `README.md` says what
Braino! is, which device to pick and where each chapter is, and stays about
that long. Everything else is a chapter in `docs/guide/`, and where a rule
here or in a checker says "the README", a fact in a chapter counts: the
checks read both through `tools/guide.py`. Write new detail in its chapter,
and only a line in the README when a first-time visitor needs it. A new
chapter goes in the README's list, and `check_docs.py` refuses a chapter that
is not in it and a link or heading that is not there.

**Run every `python tools/check_*.py` before you commit** (and
`python tools/run_host_tests.py` when `src/` changed); the table under
"Which rules a machine checks" below says what each one covers. `check_docs.py`
fails if the version, the game count, the source-tree listing or the build
figures have drifted, and if the About app has started restating facts instead
of deriving them. These
rules existed and the docs went stale anyway -- the README shipped claiming 23
games when there were 26, and the source listing missed three files that had
been added. Asking for vigilance does not work at the end of a long change; the
check does. It is not a substitute for reading the prose, only for the parts a
machine can catch.

If your change alters a screen's layout, or adds or removes one, regenerate the
mock-ups in the same commit: `python tools/gen_screens.py`. What the Linux
host draws or serves itself -- the group games, the join card, the phones'
page -- is not the firmware's and gen_screens cannot draw it; it is taken
from the PC build by `tools/gen_tv_screens.py` into `docs/screens/tv/` and
`docs/screens/phone/` (its docstring says how). `docs/screens/` kept
images of the deleted Countries game for two releases, and the Settings picture
showed a grid that no longer existed. A mock-up of a screen that is not there
any more is a worse lie than a missing one.

**Run gen_screens on Windows or in WSL; on an unchanged tree it changes
nothing.** It draws in Consolas and Arial, which are Windows' own and not
shipped here, so WSL reads them from `/mnt/c/Windows/Fonts`, and anywhere
without them (CI, a bare Linux box) it stops rather than drawing in another
font. Its artwork is map-n-flag at exactly the commit `platformio.ini` pins,
taken from this tree's `.pio/libdeps/app` or from any other worktree's copy
at that commit; with none, it stops and says `pio pkg install -e app`. It
used to fall back to a stale checkout and draw the Sign ABC hands blank. A
picture whose pixels did not change is not rewritten, because the Windows and
Linux Pillows compress the same pixels to different bytes. All of that is in
`tools/screen_art.py`, apart from the drawing, so that `check_screen_art.py`
can try it where the generator cannot run.

## Every diagram has a figure number

**Every diagram has a figure number and says what it shows.** In a document it
is an SVG in `docs/design/` on a line of its own, and the line under it reads
`*Figure 3. What the picture shows.*`: numbered from 1 in each document, then a
sentence or two that a reader who has not read the text around it understands.
A picture that compares two things names both; never only "before" and "now".
Drawing it is `tools/gen_design_art.py`'s, and `tools/doc_pages.py`, which
`check_docs.py` runs, refuses a diagram without its line or out of order.

## Every file says who wrote it, and under what licence

The repository has been GPL-3.0-or-later since it was published, and LICENSE,
NOTICE.md and the README all say so. **None of that travels.** A licence at the
root of a repository is a claim about the repository; the thing that actually
reaches a stranger is one file -- a `.cpp` pasted into a forum answer, a tool
script copied into another tree, a page of documentation lifted into a wiki.
Split from its repository, an unmarked file carries no author, no terms and no
way back to either, and whoever took it is not being dishonest: they have
nothing to go on.

So **every text file that supports a comment carries the notice itself** -- the
SPDX licence identifier, the copyright holder, where the work came from, and
what reuse requires. Source, headers, scripts, workflows, `platformio.ini`, the
site template, the SVGs; documents carry it as a visible footer instead,
because a reader lifting a paragraph out of a rendered page never sees an HTML
comment. It grants nothing new and takes nothing back. It is the licence the
project already had, written where it can be seen.

**`python tools/check_licenses.py` is the check, and `--fix` is the fix.** That
is deliberate: a rule that has to be remembered 250 times is a rule that will
be missed, which is the same reasoning as `check_docs.py`. It runs in CI on
every pull request. Three things follow from it:

- **A new file gets a notice in the commit that adds it.** Run `--fix`; do not
  hand-type one, and do not copy one from a neighbouring file with a different
  extension.
- **A generated file gets its notice from its generator.** `header_for()` in
  `check_licenses.py` is the one definition of the wording and every generator
  imports it, so regenerating a table cannot quietly strip the notice and two
  copies of the header cannot drift apart.
- **The holder in a header is `iamankushpandit` and nothing else.** A header
  that disagrees with LICENSE is worse than no header, because it is the one a
  downstream reader will rely on. The exemptions -- LICENSE itself, files with
  no comment syntax (JSON, binaries), PlatformIO's stub READMEs, and the
  third-party ROCKNIX files kept verbatim in `host/rg40xxv/rocknix/`, and
  Raspberry Pi's own kernel patch in `host/rpizerow/board/patches/` -- are
  listed with their reasons at the top of the checker; add to that list only
  for a reason of the same kind, never for convenience.

The related rule this does not replace: **trademark is not copyright.**
NOTICE.md keeps them apart, and a fork renames the product while keeping the
attribution. See `include/AppVersion.h`.

## Which rules a machine checks

Each check below passes on a clean tree; run them all before you commit.
`ci.yml` runs every one on each pull request -- every `tools/check_*.py`,
found by name, so a new checker is enforced from the commit that adds it --
and each board's build job runs `check_platforms.py --elf` and
`check_credits.py --map` on the image it just built. A rule a machine cannot
check is still a
rule; the last group is the part only reading catches.

| Rule | Checked by |
|---|---|
| Version, game count (README, CONTRIBUTING and every rulebook), system-app count, source listing, build figures, About derives its facts, screenshots, the site, an experimental build's age (warn at 25 days, fail at 30), the badges, which games each console plays (the README's table, and no "every game on every device"), LANGUAGES.md's string counts and free flash, the number of group games wherever prose counts them, no claim that the product images lack games from a card, the number of themes wherever a document counts them, the README's list of how many levels each course has, and the platform table's `custom_env_kind` for each board | `check_docs.py` |
| This version's CHANGELOG section, which is the text of its release, is no longer than `NOTES_LIMIT` in `tools/pack_release.py`, its wrapped lines are joined rightly, and each picture in it is a file of the repository, has words for who cannot see it, and gets the address at the release's own tag | `check_docs.py` |
| Players are players, young players or the administrator: no word for an age group in a rulebook, the README, `docs/`, the site templates or any string under `src/` | `check_docs.py` |
| `AGENTS.md` links every rulebook in the tree | `check_docs.py` |
| The site header is styled once, in `site/nav.css`; no template styles `.nav`; nothing in it is fixed wider than 320px; the mark and Star cannot shrink; its links are written once, in `gen_site.NAV_LINKS`, and no template types its own; every page carries the visit counter in its head | `check_docs.py` (and `gen_site.py`) |
| Every download and install link on the site has a count name in the one scheme | `check_docs.py`, and `gen_site.py` refuses to write the page |
| A board is two files; no board flag in `[common]`; every board is flashable from the installer; TFT_eSPI and the profile agree; no workflow builds a diagnostic environment but the emulator's `qemu` and `qemu_cards`, and README lists every one | `check_boards.py` |
| Launcher indices contiguous; no two game ids share a course or visibility key; every game has the icon, title and subtitle its splash is made of; every game is in one subject; every game either gives questions to Mix Bag or says why not, and Mix Bag names no quiz | `check_catalog.py` |
| Every file in `src/games/` is a game's, several games' or every build's; every game has a seat keyed by its own id; every game that keeps a level (a `Course::Ladder`) shows how far the next one is, with `LevelGoal` | `check_game_libs.py` |
| Every theme's colour pairs meet the contrast floors: words in a status colour on every ground, labels on every status fill, Chess's rings on both woods; no screen draws words in a bare status colour or a fixed ink on a status fill | `check_contrast.py` |
| The phone page's script parses and draws every screen and group game without a throw; no local hides one of its helpers; every element it looks up is in the page | `check_phone_page.py` |
| Every string the screens translate is in all of `lang/*.po`, with the English's placeholders, and fits where its width is known; the generated tables match the files; untranslated words on a converted screen (a ratchet: may only fall) | `check_lang.py` |
| The d-pad selector's ring is seen on every control in every theme | `run_host_tests.py` (`ring_colour_test`) |
| About keeps every line inside its panel and off Prev and Next, and cuts no sentence, in all six languages at 320x240 and 480x320 | `about_fit_test.py` (the `walk-cards` job) |
| Nothing drawn after a line of words covers it in any quiz that keeps a level, with a tablet's text on a 1024x768 panel lying down: Hindi at levels 1, 3, 5 and 9, each other language at one of those a game, three presses each; only Spanish's marked words are allowed six rows (words drawn over something already there, cut short or held upright are not seen) | `quiz_fit_test.py` (the `walk-cards` job), over `fit_log_test.cpp` |
| Forget and Reset device take a console off its Wi-Fi network at once, and what joined it for the console keeps nothing of it; a computer's own network is left alone; a network chosen on the Wi-Fi screen is joined and saved though the screen is left first | `own_network_join_test.cpp`, `internet_requests_test.cpp`, and `phone_guard_test.py` (the `walk` job) |
| On Linux and Android an old copy of the settings or of a practice file is overwritten where it lies, at every change, and a power cut at any step leaves the old file or the new one whole | `erased_on_card_test.cpp`, and `phone_guard_test.py` (the `walk` job) |
| A phone that has not typed the television's code presses nothing but an answer to a quiz played in a group: one of four equal buttons in two rows while a game is on the screen, and nothing on any other screen; three wrong PINs from phones start a wait no phone's PIN gets round, and that never holds up the console's own controls | `phone_guard_test.py` (the `walk` job) and `phone_guard_test.cpp` |
| A room playing on its phones keeps the saver, sleep and the lock screen away, and does not hold an administrator's session open, which ends when nobody has been at the console's controls for the idle time; a press on a dark console wakes it and presses nothing, under a group game too | `idle_clock_test.cpp`, `phone_activity_test.cpp`, and `phone_guard_test.py` (the `walk` job) |
| A sleeping console that another one looks for lights its panel once and keeps it lit for the 20 seconds it rings, then goes back to sleep; Nearby switched off ends the ringing and mutes it again | `walk_test.py` (the `walk` and `walk-cards` jobs) |
| The join card a console raises as it starts stays until a phone uses the console or something on it is pressed, and keeps the console awake for it for half an hour at the most; one asked for has twenty seconds from when it has a code, and is worked with the console's own keys; a network lost while the console is on is looked for again | `party_screen_test.cpp`, `hotspot_policy_test.cpp`, and `phone_guard_test.py` (the `walk` job) |
| No `new`/`malloc`, no `String` per frame, no `delay()` under `src/`, `src/wasm/` included with its heap and wasm3 allocations counted (a ratchet: counts may only fall); no call that reads the whole firmware image, `ESP.getSketchSize()` and its like (refused outright) | `check_frame_rules.py` |
| Text names a role from `src/ui/Type.h` -- Display, Text or Caption -- never a font number (a ratchet: may only fall) | `check_type.py` |
| No MAC address, public IP or home folder anywhere in the repository; no device id and no console's on-air tag in a log | `check_identifiers.py`, and `wasm/sandbox/check.py` for the logs `wasm_bench.py` writes (the `walk-cards` job) |
| Every platform the tree supports -- the ESP32 boards, the Attaky Cyber Deck Plus, the RG40XX V, the Raspberry Pi Zero and Android (experimental: built in CI, in no release), each found from the tree -- is named in the README's opening, the site and the repository's About box, whose description stays within GitHub's 350 characters; the live About box matches `.github/about.json` (a difference fails on a push to `main` or a `v*` tag; on a pull request, a push to `dev`, a manual run or locally it is a notice with the `gh repo edit` command that fixes it); no topic names an age group; every published release has its cards (the RG40XX V's, and from 5.16.0 the Raspberry Pi's) | `check_about.py` |
| Every Linux image of one processor family builds the same Braino program: the marked block of each defconfig is identical, and every image's `build.sh` builds with `host/buildroot/` | `check_linux_images.py` |
| The live website gives the version just released: every Install button, download and update answer names it, answers, and is counted under it | `live_site.py`, the last job of `pages.yml`; `check_release_gate.py` holds that job there and tries the script on a site broken seventeen ways |
| The repository's About box has at most twenty topics, all GitHub takes | `check_about.py` |
| `main` takes pull requests from `dev`, `release/<version>` or `hotfix/<topic>` only | `ci.yml`, step "main takes pull requests from..." |
| Every file carries its licence notice | `check_licenses.py` |
| Every library a build compiles in -- `lib_deps`, Braino's Buildroot packages, FetchContent, `host/third_party/` -- is in `tools/third_party.py` at the pinned version, and README and NOTICE.md name it and its holders; so are the Arduino core and ESP-IDF under the ESP32 images and every part they bring (`ESP32_PARTS`); each has its licence texts in `tools/third_party/licences/` at the SHA-256 recorded, and each text is whole in the licence file a release carries or the game maker's installer does; and nothing is in a board's image that the list does not have | `check_credits.py`, and `check_credits.py --map .pio/build` after a build |
| Every script run directly is 100755 in git: a `#!` file under `host/`, `tools/` or `wasm/`, a workflow's command, a Buildroot post-build or post-image script, a program in an image overlay; none starts with a byte-order mark, which hides the `#!` from Linux | `check_scripts.py` |
| Only the four outbound flows; the update request is anonymous; Linux adds nothing underneath; no card image's packages, init scripts or overlay reach out (no time client, downloader, server, forwarding or upstream DNS; IPv6 compiled out); every call a card game can make is in `wasm/braino.h` and none reaches the network; the phone page answers a private network only and makes no request; the router is told one fixed name; no rulebook miscounts the flows; the beacon reaches no name; no log or console reply carries the Wi-Fi network's name or password but as a length; the phones' pairing code is never printed or stored, and it and the random seed are fixed by an environment variable only in a test build, which no image is or passes one on to; a call a card game makes reaches no player's name, setting, Wi-Fi detail or other game's file; System Info draws the beacon from the bytes that are sent; every image makes the update check, card games or not; every variable a test sets is read in a test build alone, and one a product build reads is on a list; nothing reads a location, and the one Android file that asks whether location is on asks nothing else of it; no OTA or Bluetooth connection service anywhere, and no web server, ESP-NOW, mDNS or access point on a board; the time-zone lookup asks for the offset only | `check_privacy.py` |
| No platform `#if` or SDL include under `src/` or `include/`; every platform interface has a host implementation and `host/cmake/BrainoSources.cmake` leaves out exactly the ESP32 ones; Attaky macros only in its header | `check_platforms.py` |
| Only Progress reads how players get on: it is the administrator's app, the record is given to an administrator alone, no other file names it, and nothing of it is printed | `check_privacy.py` |
| No image but the Attaky Core's carries an Attaky-only symbol, and no board's a sound set beside the default; an image without Mix Bag carries none of the quizzes' providers | `check_platforms.py --elf .pio/build`, after a build |
| The emulator walk tells a dimmed tile from a game whatever the console's clock does meanwhile, waits for the answers the firmware gives, judges every line said while it waits, and reads a panic to its end, with each core's backtrace | `check_emulator_walk.py` |
| A game sent to the emulated ESP32 arrives whole or the run fails: a `wasm-put` with no reply is asked again, never a command that changes anything else, each time is in the log, and more than twelve in a run fail it | `check_on_chip_send.py` |
| A full data partition never restarts an ESP32 board: `DataFiles::write()` asks `DataRoom.h` first, the record written longest ago makes room, and what would have none even so is refused | `data_room_test.cpp`, and `esp32_qemu.py storage` (the `esp32-qemu` job) |
| The QEMU panel, touch, keys, fixed random numbers and flash guard, and the screen's controls said in words (`GUME_SAYS_CONTROLS`), are `env:qemu`'s alone: only it names `include/emulator/esp32-qemu/` or wraps a call (but for `lfs_mount`, which every ESP32 image must wrap: the core's file system restarts a console whose data partition is full), nothing under `src/` includes it, and no product image carries its symbols | `check_platforms.py`, and `--elf` after a build |
| Nothing is published until every image is built and every emulator test has passed: `release.yml`'s one publishing job needs the checks, both walks (as built, and with card games on), Android, the ESP32 builds, the ESP32 images started in QEMU, both card workflows, the card games, the game maker's installers and the Pi card update run on made-up cards; the Pi images must answer `identify` in QEMU; every ESP32 image must start as far as its app in QEMU and `env:qemu` answer `identify` and walk every screen, in a pull request (`verify` judges it) and a release; the site waits for every release; the card workflows refuse a versioned card; the checks run every checker, `check_game_tests.py` among them, and skip none but `check_about.py` | `check_release_gate.py` |
| The card workflows' trigger paths, for a push and for a pull request, and their Buildroot version match `card_inputs.py` and `build.sh`; what a pull request leaves out is built by another job of it; an image that fails after a merge is told in an issue; what they leave out as the ESP32's alone is exactly what the PC build does not compile; an OS base is taken only from a run of `dev` or `main` of this repository and stored only by one, the Raspberry Pi's only after its image answered in QEMU; a weekly build uses none | `check_card_inputs.py` |
| A change to what a job of CI runs starts that job: each script its steps name, what that script uses, the headers a build takes from outside `src/` and the job's own workflow, for every job a pull request may skip (the board builds, the emulator's walk, the PC build, both walks, Android, the game maker's installers) and both card workflows | `check_ci_inputs.py` |
| Every action a workflow uses runs on Node.js 24 | `check_ci_inputs.py` |
| A change leaves out only the screen tests it cannot reach: shared code, and any file nobody has said anything about, walks everything; one game's files walk that game; a result counts a second time only from a pull request of this repository that passed with exactly the same files | `check_choose_tests.py` |
| No check a pull request or a release waits for is switched off: no step or job of one has a condition it may not have, lets a failure through or has lost its command, and `verify` needs and judges every job of `ci.yml`. A release carries the game maker's installers when `PUBLISH_GAME_MAKER` says so and not otherwise, and the documents agree | `check_release_gate.py` |
| A release that stopped part-way is finished whole by starting it again, a draft of it becomes the release, a card never becomes the newest release, and nothing is made while GitHub does not answer or a file does not match its checksum: `publish`'s own steps, taken from `release.yml` and run against a stand-in for GitHub | `check_release_run.py` (in Linux or WSL; on Windows it says it did not run) |
| Every host test states its build line, builds and passes | `run_host_tests.py` |
| `docs/TESTS.md` names every checker and host test, every check it names exists, and its count of promises is the count of its rows | `check_docs.py` |
| A new console's Bluetooth and Nearby are off; the PIN is asked every time; the cable's console names nobody unasked, refuses every change and every read of a player without the PIN, refuses what the screens refuse and locks out after three wrong PINs; Guest leaves no setting or file; started again, the console is Guest's; the screen saver ends an administrator's session; Reset device erases everything and starts as new | `walk_test.py` (the `walk` and `walk-cards` jobs) |
| A new console starts at medium sound and brightness and stays there when those questions are passed by, the setup is left or Reset device is used; one in use that is updated, or set up again, keeps what it has; under a television the brightness is whole | `start_levels_test.cpp`, `android_volume_test.cpp`, `walk_test.py` and `walk_consoles_test.py` (the `walk` and `walk-cards` jobs) |
| A console under a television is never asked or shown which way up it is, whatever is stored; one that takes no cards shows Expansions, a card's games and About's page about them nowhere; About and Expansions tell a player what they have been given; a program that dies as a walk starts it is said at once | `walk_consoles_test.py` (the `walk` and `walk-cards` jobs) |
| A card game's score and slot stay in its own folder's `saves/` and add no key to the console's storage; it draws only in its own area; a bare `.wasm` is neither listed nor run; every card command but the bare list needs the PIN; a refused `wasm <name>` changes nothing; one open as the administrator is not Guest's after the lock; opened over the cable, a game wakes a console that sleeps or shows its saver and never opens over the lock screen; a tick left with no approval, a refused game or a folder sharing a given game's key gets no file approved or read for a player; with 32 given, one more is refused before it is ticked, by the cable and in Profiles; while the storage takes no change, no game is given or approved, no list is taken for changed, no level is said to be saved and nobody is added, renamed or removed, and the first player a new console can keep is its administrator; `tools/wasm_bench.py` always leaves the console locked | `wasm/sandbox/check.py` (the `walk-cards` job) |
| No Wi-Fi set up, or the time off: no request of any kind; a zone picked: no lookup; what the radio is handed is what System Info shows, with no game or score in it while Nearby is off; the notice of a newer release comes once a day, whether the storage keeps that it did or not | `internet_requests_test.cpp`, `beacon_payload_test.cpp` (`run_host_tests.py`) |
| On Linux and Android a card game's save is out on the card before the game goes on, where the platform says saves go; a game two folders hold keeps to the one it was opened from, and the RG40XX V's slot script mounts and lets go of the right card | `card_writes_test.cpp`, `braino_slots_test.cpp` (`run_host_tests.py`), `wasm/sandbox/two_folders.py` (the `walk-cards` job) |
| On Linux and Android a change the settings file does not take -- its card is full, or cannot be written -- is answered as not stored and undone, and the file is what it was | `nvs_writes_test.cpp` (`run_host_tests.py`) |
| One call into a card game ends at three seconds, whatever it loops on: at load, in `init()`, in a frame, on big memory copies or on drawing calls, and a game that goes too deep for the interpreter's stack is ended before it runs out; the console goes home and still answers. One that needs more memory than is free is not started (a board alone: the PC build has room for every game) | `wasm/stuck/check.py` (the `walk-cards` job), and `wasm/stuck/on_chip.py`, which also has the games too big to start, on the ESP32's own code in QEMU (`env:qemu_cards`, the `esp32-qemu` job) |

| A card game's screen is there again after the lock screen and the saver, whether it exports `redraw()`, draws everything every frame or neither; one slow save does not end a game, and a game that does nothing but save is stopped | `wasm/sandbox/wake.py` (the `walk-cards` job), `wasm_picture_test.cpp`, `wasm_guard_test.cpp` |
| Every game and app in `APP_REGISTRY` has a host test naming it (`// Covers: <id>`), counted only if `docs/TESTS.md`, where it exists, names it in a `test` row, and a play in `walk_test.py` by keys and by touch (`@plays`); the ones from before the rule are a list that may only shrink, checked against the list as git first saw it | `check_game_tests.py` |
| Every part of the walk says which game, app or shared screen it covers and what it needs of a platform, and is run by the runner that leaves out, by name and with the reason, what a platform cannot do; every platform's driver does all that a test may ask, or says why not; a platform that builds an image has a driver or a stated reason it has none (`PLATFORMS` in the checker) | `check_walk_parts.py` |
| The pin tables and diagrams in `docs/boards/` match the profiles | `gen_board_docs.py --check` |
| `gen_screens.py` rewrites no picture that did not change, and takes map-n-flag at the pinned commit and Windows' fonts or stops (that a mock-up is up to date is still for whoever changed the screen to see) | `check_screen_art.py` |
| Every environment says whether it is product, experimental or diagnostic | `envs.py` |
| No animation shows the number 13, in its text or its timing (a hold, the frame count, the loop length) | `gen_gameplay.py` and `gen_site_anims.py` refuse to write one; `check_animations.py` reads every tracked GIF back |

**Written only -- no machine can tell:** commit trailers and branch names; an
SSID, a hostname, a PIN or a player's name in a diff; whether a full repaint
was earned and a clear rectangle derived; whether a hot-path read has a RAM
mirror; whether docs, mock-ups and theme sheets were updated and *looked at*;
whether a screen still reaches every control by touch; whether Text was
shrunk to Caption to fit, or a sentence set in Caption; the admin gates; the
`dev` base, the worktree and the board lock. Those are what review is for.

## The About app is user-facing documentation — keep it true

`AboutApp` is the only documentation most owners will ever read, and the only
one they read *while holding the device*. It is part of the deliverable, not a
credits screen. **Update it in the same commit as the change it describes.**

It was already six games out of date once, because it kept a hand-written list.
The fix, and the standing rule, is to **derive rather than restate**:

| About shows | Derived from |
|---|---|
| Version | `FIRMWARE_VERSION` -- `BRAINO_VERSION`, `+`, the board's tag |
| Game count and every game name/blurb | `AppRegistry` playable apps |
| Each game's own version, beside its name | `AppMetadata::version`, through `AppDefinition::version()` |
| Board name | `BOARD_NAME` |
| Wi-Fi status | `Board::hasWifiCredentials()` / `isWifiConnected()` |
| Beacon status and advertised name | `BleBeacon::active()` / `configured()` |
| Whether scores are being shared | `BleBeacon::configured().sharesActivity` |
| Branch, commit and build time | `BuildStamp::branch()` / `commit()` / `builtAt()` |
| How many games came from a card (in a build that runs them), and how many wait or were given | `WasmShelf::onCardCount()`, `waiting()` |
| Whether the page about games from a card is there, and the page about phones | `WasmFiles::takesCards()`, `PhoneLink::offered()`, through `AboutPages::shown()` |
| What the Wi-Fi is used for, and whether the time zone is looked up | `ntpEnabled()`, `updateCheckEnabled()`, `PhoneLink::offered()`, `tzZoneChosen()`, through `AboutPages::wifiLine()` and `zoneLine()` |
| How the Wi-Fi password is kept | `SecretStore::wifiPassword()` |

If you are about to type a fact into About that the firmware already knows, read
it from the firmware instead. Anything genuinely static — the credits, the
privacy statements — must be re-read whenever the thing it describes changes.

## No identifiers in this repository - the rule that cannot be broken

**Nothing that identifies one physical device, one network or one person may
ever be committed to this repository.** Not in a tool file, not in a comment,
not in a test fixture, not "temporarily", and not because a design needs it.
If a workflow needs such a value, it lives on the machine that owns the
hardware and it is gitignored.

This rule is written in the past tense of a failure. `tools/board_registry.json`
mapped six boards' **MAC addresses** to the exact firmware environment each was
running. It was tracked for three commits and shipped inside two release
tarballs before anyone noticed. It was created deliberately, by an agent, as
the sensible core of a tool that answers "which board is on which port" -- and
being sensible is not the test.

**Understand why this particular mistake is unrecoverable.** A MAC is burned
into eFuse. It cannot be changed, regenerated or rotated: it names that board
for the life of the silicon. Deleting the file does not un-publish it, because
git history keeps every version and clones, forks, the API and release
tarballs all keep their copies. And the harm is worse than a bare MAC, because
the file paired each one with the firmware that board runs -- which is a list
of specific devices, in someone's home, and what is on them.

So:

- **Identify a board by `Board::deviceId()`**, not by its MAC. The firmware
  generates it on first boot from the MAC, the clock, 64 bits of `esp_random()`
  and the time since boot, puts all of that through SHA-256, and keeps four
  bytes: `R28T-9F3A2C71`. The hash is what makes it safe -- it cannot be turned
  back into the MAC -- and the `BoardProfile::idTag` prefix says which *model*
  it is, which is a fact about a product rather than about a person's house. A
  factory reset issues a new one, which is the property a MAC can never have.
- **The boot banner prints `device=`, not `mac=`.** That line is what gets
  pasted into a public issue, which is how a "local" identifier stops being
  local. Do not add the MAC back to it.
- **The router is told `braino`, not a name made from the MAC.** Left alone,
  the Arduino core names the Wi-Fi station `esp32-` plus the low three bytes
  of the MAC and sends it as the DHCP host name; every build did that until
  5.14.0, and System Info drew it. `Board::applyWifiHostname()` sets the one
  fixed `Board::WIFI_HOSTNAME` at boot and before every start of the station,
  and `check_privacy.py` fails on a start without it. The MAC is in every
  frame the radio sends and that is accepted; writing part of it into a name
  people read is not. See `src/hal/CLAUDE.md`.
- **`tools/board_registry.json` is gitignored.** `board_registry.example.json`
  ships instead, with placeholder ids, and `ESP32_boardUtil.py --learn` fills
  in the real one per machine. Reading a MAC off a chip with esptool is still
  correct when a board cannot introduce itself -- an empty flash, or after a
  merged-image install wiped NVS -- but it stays on that machine.
- **`python tools/check_identifiers.py` runs in CI on every pull request.** It
  reads every file that is not binary, and fails on MAC addresses in either
  separator style, on public IP addresses and on somebody's home folder. In a
  console's `.log` it also refuses a device id and an on-air tag, which is two
  bytes of a Bluetooth address: `tools/wasm_bench.py` masks both as it writes
  one, and `check_identifiers.py --mask <file>` does it for any other.
  It cannot recognise an SSID, a hostname or a young player's name, so a clean run is
  not permission: it catches the shapes a machine can catch, and this rule
  covers the rest.

Storing is not publishing: a MAC held in NVS on the device, or in a gitignored
file on the maintainer's laptop, is fine. Committing it is not.

**Related, and still open:** `BleBeacon` composes its advertised `deviceId`
from the last two bytes of the BT MAC (`esp_read_mac(mac, ESP_MAC_BT)`). Those
two bytes go out over the air. Moving it to `Board::deviceId()` would be
strictly better, but it changes what the device transmits and what peers key
their saved names on -- so it needs the maintainer's agreement first, like any
other change to the advertisement.

## No data collection - the rule that outranks the feature

Braino collects nothing about the player using it, and no change may alter
that. It is not a setting that ships switched off; it is what the product is.
Exactly four things leave the device: an NTP time query, an `ip-api.com`
lookup to guess the time zone (at each start-up and Sync until a zone is
picked), the opt-in, non-connectable
BLE beacon -- which carries the Nearby fields and pokes when those are switched
on, and is still one flow rather than three -- and the daily update-availability
check.

The fourth was agreed in 5.7.0 as a deliberate change to what the product
promises, which is the only way this list may ever grow. Two properties are
what made it acceptable and both are enforced rather than intended: **the
request says nothing whatsoever about this device** -- no version, no board id,
no query string, which is why the manifest lists every board and the comparison
happens here -- and **the address shown to the owner is compiled in**, never
read out of the response, which bounds a hostile answer to being wrong about a
number rather than being able to send a young player somewhere. `check_privacy.py`
asserts both. It has no switch of its own: it stops when the time is turned off
or Wi-Fi is not set up, and then the request is never made. See
`include/UpdateChannel.h`.

**That list is closed.** Do not add analytics, usage counters,
crash reporting, any other HTTP/UDP/DNS request, any dependency that phones
home at runtime, or anything transmitted that carries a player's name, profile
name, score, progress or typing. A fifth outbound flow needs the maintainer's
agreement in an issue *before* the code exists - it is a change to what the
product promises, not a feature to be reviewed on merit.

Storing is not collecting: scores and profiles live in this device's own NVS
and never leave it. **The device also keeps a record of its own requests**,
and that is storing too: `hal/TrafficLog.h` holds every NTP query, time-zone
lookup and update check of the last 31 days -- when, which compiled-in
server, the result, the size, a four-byte summary -- for System Info's
Traffic tab and About's page after the radios. It is recorded at the one
place each request is made (`BoardNetwork.cpp`, `BoardUpdate.cpp`) and adds
no request of its own. It keeps no reply body and nothing that identifies the
network or the person: no IP address, no network name, no place, and the
servers are an enum, so even a server name typed into Settings is not
stored. A field added to a record is a privacy decision like a field added to
the air: README's Privacy section and About's page say what it keeps, and
change with it. The full statement, including what to update if a
transmitted-data change is ever agreed, is in
[CONTRIBUTING.md](CONTRIBUTING.md#no-data-collection).

**A privacy claim that has drifted from the hardware is worse than none at all,
because it is believed.** If you add or change anything that transmits, stores
or shares data, the About radio page and the README Privacy section are part of
that change. Not a follow-up.

About is also a system app, so it lays out against `tft.width()` /
`tft.height()`, never `SCREEN_WIDTH` / `SCREEN_HEIGHT` (see "Rendering model").

## Responsiveness rule — know what a frame costs

The loop runs at a 20ms budget (`FRAME_BUDGET_MS`) and paces to a deadline: it
sleeps only the remainder, so a slow frame is not punished twice. That budget is
the whole allowance for touch, logic and drawing. Three things have each eaten
most of it at some point in this codebase, and all three look harmless at the
call site:

1. **NVS reads.** `Preferences` is flash-backed — every getter is a hash lookup,
   not a variable read. `screenSaverSeconds()` ran once per loop iteration and
   `gameVisible()` up to ~180 times per launcher repaint. **Anything read more
   than once per screen change gets a write-through RAM mirror in `Board`**:
   the setter updates the mirror and NVS together, so a stale read is not
   possible. Theme, layout, screen flip, brightness, idle timeout, active profile, game
   visibility, Wi-Fi credentials and the NTP hot-path settings all work this
   way now. Add to that list rather than reaching for `prefs_` in a hot path.
2. **Blocking `delay()` inside a getter.** Battery sensing slept 10ms per call
   and `Ui::drawTopBar()` calls two battery getters, so every top bar cost
   ~20ms — a whole frame — before anything was drawn. **No `delay()` in
   anything a render path can reach.** Sample on a cadence and cache.
3. **Rebuilding content that did not change.** System Info reassembled every
   row on every frame while scrolling. Scrolling changes an offset, not
   content. Gate rebuilds behind a stale flag.
4. **Sampling a sensor from a getter.** The battery gauge cached for 2s, which
   made the conversion rare without making it predictable: whichever frame
   found the cache expired paid for it, and that frame was almost always a top
   bar being drawn. **A cache moves the cost off most frames, not off the
   render path.** Sampling belongs on a task -- `Board::sampleBattery()` and
   `Watchdog`'s monitor are the two examples -- publishing a snapshot the loop
   only reads.

Before claiming a screen is fast: System Info's Memory tab shows loop load,
worst work, worst frame and NVS usage, and the watchdog logs a stall past
`STALL_WARN_MS`. A worst frame above ~40ms is a bug, not a heavy screen.

Related: full-screen repaints are ~150KB over SPI and ~30ms of visible blanking,
which is why `Game` has two levels of invalidation. Guard static chrome behind
`needsFullRender()` and repaint only what moved.

**A screen transition is always a full repaint.** Nearly every screen is a
`static` instance reused for the life of the device (a screen in one of the
two arenas may be built afresh, which changes nothing here), so it arrives carrying the dirty
flags its last visit left behind -- and the last thing that visit did was
`clearDirty()`. `launch()`, `goHome()` and `relaunchActiveGame()` therefore all
call `requestRender()`; a screen's `begin()` must never be relied on for it.
Getting this wrong does not look like a lost optimisation, it looks like a
screen with no top bar and the previous one showing through, because
`renderStatic()` is where both `Ui::clear()` and the chrome live. **Partial
repaint is an optimisation within a screen's lifetime. Entering one is not the
place to be greedy** -- a stable picture is worth more than the frame it costs.

**And ask whether the screen needs to repaint at all.** Two things change the
header on their own schedule rather than the screen's -- the clock and the
battery badge -- and the runtime used to answer each with
`requestRender()`, wiping all 240 rows to change something in the top 30. The
battery made that constant: one percent is about 2mV on the LiPo plateau, under
two ADC counts, so the reading crossed a boundary every couple of seconds and
turning the BLE beacon on -- whose supply ripple widened the noise -- made the
console visibly flash. `Game::renderChrome()` repaints the strip alone, an
eighth of the panel and inside the frame budget where a full repaint is 150% of
it, and `PERCENT_DEADBAND` stops the number twitching underneath it. A screen
with its own header overrides `renderChrome()`; one that cannot repaint its
chrome in isolation returns false and gets the old behaviour. **If you add
something to the top bar, route its invalidation through
`requestChromeRender()`, not `requestRender()`.**

**And the minute does not need the strip either.** `Game::renderClock()`
redraws the time alone, over the old one with its background filled, so
nothing is cleared: the top bar's default is `Ui::drawTopBarClock()`, the
launcher has its own, and the player picker, with no clock, says done. It
answers false when the time changed width -- that moves the title's budget
or the sync check beside it -- and only that minute takes the strip. The
picker's `renderChrome()` repaints
its battery badge, its speaker or its rotation lock, whichever changed --
it used to return false, which is a full repaint for every badge tick.

**A notice never covers a control.** On every screen with a top bar -- every
game and system app -- it takes the title's place in the bar
(`Ui::drawTopBar()`, through `Ui::setTopBarNoticeQuery()`): Home, the
padlock, the speaker, the gear, Wi-Fi and the battery stay where they are,
the clock gives way as it does to a long title, and nothing of the screen
below is covered -- a game's options, answers or board. Coming or going is a
repaint of the bar alone, and a press on it is taken above the screen
(`Ui::topBarNoticeRect()`). The runtime knows a screen has a top bar because
it drew one (`Ui::topBarDraws()`).

**A screen with no top bar says where a notice goes**
(`Game::noticeRect()`) **and paints that place alone** (`drawNotice()`): the
notice, or what stands there without one. There are four: the launcher,
Profiles, the first-time setup and the two pages Nearby names a console on,
where it is the heading's place. The places are in `src/ui/NoticePlace.h`,
arithmetic over the rects `LauncherLayout` lays the controls out in, and none
of them holds a control on any panel, either way up
(`test/host/notice_place_test.cpp`; `check_notices()` in `tools/walk_test.py`
raises one on every such screen of a 320x240 console and compares the picture
after it with the one before, pixel by pixel). They used to have the strip
along the bottom, which lay over Prev and Next, Add Player and Done, and the
setup's Back and Next.

- **The launcher: the header's empty space** between the button with the
  player's name (or, where they reach further, the copyright and this console's
  tag under it) and the status icons' hairline, where that is at least
  `NoticePlace::MIN_W` (120px) wide -- the 4-inch board, a tablet, a
  television. **Otherwise the middle of the pager row, between Prev and Next,
  in the page number's place, never over it**: the two share one slot
  (`LauncherApp::drawPagerMiddle()`), cleared whole whichever it holds. The
  number used to keep an 80x24 clear box of its own, so when a notice left,
  "1/9" came back in the middle of what remained of it. Held upright at 240
  wide there are 64px between those buttons, and the notice takes the row with
  the mark in it. `placeNotice()` decides as the header is drawn, and everyone
  reads that one answer.
- **Profiles: the title's place** in every phase, and on the picker the
  copyright's, or the mark's row at 240 wide. **The setup: its title's
  place**, left of the header's controls; on a picture of the tour, the
  card's words, because the rest is the picture.
- **Coming, changing and going repaint that place and no more**, through
  `settleNotice()`. What is put back is drawn by the function that drew it the
  first time, through a viewport of that place, so not a pixel differs.
- **Two lines hold every notice there is but the longest names**:
  `Ui::drawNoticeBox()` leaves its bell out before it cuts a word.
- A press on it is taken above the screen, which never sees it.

A new screen with no top bar answers `noticeRect()`, or it gets the strip
below, over whatever is there.

**Consoles arriving together are one notice.** `NearbyPlay` gathers every
console heard within `NearbyArrivals::GATHER_MS` (5s) of the first and then
raises one notice naming them -- "0BE1, 7E09 and 2 more are nearby", each by
the owner's label where there is one (`src/engine/NearbyArrivals.h`, pure,
`test/host/nearby_arrivals_test.cpp`). A press on it opens Nearby on the
first console it names (`NearbyPlay::requestFocus()`, taken once by
`NearbyApp::begin()`), where the administrator's Name chips are; Nearby
hidden from the player is not opened, like a hidden game. Pokes, finds and
invitations keep a notice each, at once.

**What the others are doing is told by `NearbyNews`, and nothing else decides
when** (issue 324; `src/engine/NearbyNews.h`, pure,
`test/host/nearby_news_test.cpp`). A console is an arrival if it was never
heard or has been away an hour, so one that misses a few advertisements and
comes back raises nothing; a change of game or a beaten score waits for one
notice at most every fifteen minutes, and is dropped if it is no longer so.
The administrator's *Who is playing what* (`Board::nearbyNewsShown()`,
`nearby_news`) switches that news off here; it changes nothing on the air.
A new thing to say about a peer goes through the ledger, never `pushEvent()`
from a sighting, unless a person is asking for this player.

**A press on an invitation asks, and Join plays.** `pressNotice()` is where
every press on a notice goes. An invitation ("ANNA wants to play Chess")
opens the Carry on? screen asking "Play Chess?" with Join and Not now
(`askJoin()`); Not now goes home and leaves the invitation unanswered, Join
opens that game with a one-time request to accept that console
(`AppContext::nearbyTakeJoin()`), which every game across consoles takes at
the top of its `update()` as a press on its own Accept -- see
`src/games/CLAUDE.md`. A game hidden from the player is not offered.

**A notice is the third thing on its own schedule, and it is never painted
over the header.** It was once, over the top bar, where it hid Home, the
padlock, the clock and the battery for as long as it was up, and the d-pad's
selector was painted over *it*. A screen that has neither a top bar nor a
place of its own for one -- there is none today -- gets a strip along the
bottom of the panel (`Ui::notificationRect()`), and because there is no framebuffer two things
about that strip are load-bearing:

- **While it is up, its strip is its own.** `BrainoApp::settleNotice()` gives
  the renderer a paint clip that leaves the strip out
  (`Ui::TftRenderer::setPaintClip()`), so the screen, its chrome, the first
  frame of a screen just launched and the selector all draw as they always do
  and none of it lands on the notice. It is painted once. Do not go back to
  painting it again after every repaint of the screen: that flickers on a
  screen that draws often, and loses to any frame drawn outside the loop.
- **Taking it away redraws the strip and nothing else.** The screen is asked
  for a full render with the clip turned round, so the rows that were covered
  come back and the rest of the panel is not touched. A plain
  `requestRender()` there would blank the whole panel every time a notice
  left, which is the flash this file keeps warning about.

The clip comes off wherever something else takes the whole panel
(`enterScreenSaver()`, `enterSleep()`, `enterLock()`) and when the panel turns
(`applyRotation()`), all through `noticeOffPanel()`. **A new way of taking the
panel away from the active screen needs the same call**, or it draws with a
strip missing. A press on the notice puts it away and is swallowed whole, for
the reason Home's is: what is under the strip cannot be seen. The driver has
one viewport, so the clip and a screen's own viewport are resolved into one
(`src/ui/PaintClip.h`, checked by `test/host/paint_clip_test.cpp`); an image
goes through a raw window that no viewport clips, so `TftRenderer::pushPixels()`
cuts it to the clip a row at a time. The PC build's panel keeps a paint clip
of its own instead, apart from the viewport, because it reads the d-pad's
controls off the viewport the *screen* set -- intersecting the two there left
the selector, after a notice went, with only the controls inside the strip.

## Memory rule — there is no garbage collector

C++ gives you no GC, and FreeRTOS gives you a heap that can never be compacted.
So the thing that kills this device is not the leak you are picturing. There is
not one `new`, `delete`, `malloc` or `free` in the screens, the games or
anything they call — every screen is a `static` instance (or in the arena
below) and everything else is stack or a fixed member. **Keep it that way**,
and the classic leak is impossible by construction there.

**The card-game runtime is the one exception, and it is counted, not
excused.** A game from a card is a program whose size the firmware learns
only when the card goes in, so `src/wasm/` takes memory from the heap, in
exactly these places, each with a comment at the site saying why:

- `WasmShelf.cpp` and `WasmFilesEsp32.cpp`: one `calloc` each, for the shelf
  of card games and the card watcher's list. Made once, never freed: static
  RAM by another name, on the heap because the link fails by their size when
  they are static. And the lock round the card's files, a mutex, made once.
- `WasmFilesEsp32.cpp`: the card watcher's task, about 6.5 KB (a 6 KB stack
  and its control block). It is the one thing here made and freed over and
  over outside a game: `WasmFiles::watch()` makes it each time the launcher
  comes up, and deletes it from the loop once the launcher has gone, so a
  card game has those bytes (`WasmApp::start()` waits for that,
  `stopWatching()`: left there it splits the largest free piece in two). Not on a board that takes no cards.
- `WasmStackEsp32.cpp`: `heap_caps_malloc` for the game's own native stack,
  taken first when a game opens, while the heap still has one large block,
  and `heap_caps_free`d when it closes.
- `WasmApp.cpp`: wasm3's allocations -- the game's file (`m3_Malloc`, freed
  once it is compiled), and its environment, runtime and module (`m3_New*`,
  `m3_ParseModule`), all freed by `unload()` when the game closes. Inside
  wasm3 its allocator is `malloc`; that is the library's own and is not
  counted line by line.

The last two are one open game's working memory and go back when the game
closes, which `leaveActiveGame()`'s heap comparison sees.
`check_frame_rules.py` scans `src/wasm/` with `heap_caps_`, wasm3's entry
points, `strdup` and FreeRTOS making a task, a lock or a queue counted as
allocations, and its baseline holds today's seventeen lines: an eighteenth
fails, and so does an allocation anywhere else. (The baseline's entries in
`src/hal/` are its tasks and the sound's lock, each made once at boot.)

**Seven system screens share one block of static RAM, and are in it only while
open.** Settings, Wi-Fi, Scores, Progress, About, System Info and Nearby are there; the first six were static
instances for the life of the device, about 14 KB with one of them up at a time
at most. They live in `GameInstances::systemScreens` now
(`src/engine/ScreenArena.h`): `AppDefinition::game()` builds the one being
opened there, `BrainoApp::leaveActiveGame()` destroys it after `end()` and
before the heap is compared, and the arena is as big as the largest of them.
That is a placement new into bytes the arena owns for the life of the device --
not an allocation, nothing on the heap -- and `check_frame_rules.py` allows it
in that one file and catches it everywhere else. Two things follow. **Such a
screen keeps nothing between visits**: its members are new every time, so
anything it must remember goes in `Board` or NVS, as Settings' choices always
have. **And nothing may hold a pointer to one past `end()`**; reach it only as
the runtime's active screen. And one move the runtime makes for them: a screen
in the arena that goes Home, opens another app or the setup from inside its
own `update()` -- Settings' Network button, Wi-Fi's Settings button --
would be destroyed, and the next one built in the same bytes, while that
`update()` is still running. So while an arena screen is updating, the move
is held (`BrainoApp::deferMove()`) and made the moment `update()` returns,
in the same frame (`runDeferredMove()`). A new way to change screens from
inside a screen goes through `goHome()`, `launch()` or `showSetup()`, which
already do this.

**The 56 games share a second arena, and only the last one left is in it.**
They were 24 KB resident, Go alone 5 KB; `GameInstances::playable` is as big
as the largest, which saves about 19 KB. A game is not destroyed when it is
left -- that is what lets Carry on? bring it back -- but opening another game
builds that one in its place (`ScreenArena::use<T>()`), and
`BrainoApp::gameFor()` forgets the kept entry of the one replaced. So **a kept
game lasts until another game is opened**, the owner's decision of 2026-12-21
for what RAM holds. A game that saves itself -- Chess, Go, Ludo, Backgammon,
Sea Battle, Mirabble and Vepoly, and any game across consoles -- is read
back by its `begin()` as after a power cut; any other starts afresh. The rest
of that decision, older kept games in storage, is not built: NVS is 20 KB in
all, so it would be the data partition, and it waits on the owner. **The
bytes are zeroed before a screen is built in either arena**, because a static
starts at zero and a member with no initialiser relied on it; GCC deletes a
plain memset before a constructor (`-flifetime-dse`), so it is followed by a
compiler fence, and `screen_arena_test` holds both. The launcher, the player
picker and the lock screen stay resident.

What actually kills it is **fragmentation**: many small allocations of differing
sizes, made and freed over and over, chop the free space into pieces too small
to satisfy a later request. Free heap looks fine right up to the allocation that
fails, hours in. The only visible symptom beforehand is the fragmentation
percentage, which is why System Info shows it.

The offender is almost always Arduino `String`. Every concatenation allocates,
every assignment may reallocate, and a `String` member that is rewritten each
frame is a long-lived block being freed and re-made 27 times a second.

Rules, in the order they bite:

1. **No raw owning allocation.** No `new`/`delete`, no `malloc`/`free`, no
   owning raw pointers. If something genuinely must be dynamic, justify it in a
   comment and give it an owner with a destructor.
2. **No `String` in anything that runs per frame.** Build text with `snprintf`
   into a stack buffer, or store it in a fixed `char[]`. `RowList` (`src/ui/`)
   is the worked example: it was 48 rows × 2 `String`s rebuilt every frame —
   about 96 long-lived allocations churning at frame rate — and is now flat
   char buffers that allocate nothing, ever.
3. **Don't rebuild content on every frame.** Rebuild when the data changed and
   keep a `stale` flag. Scrolling changes an offset, not the content.
4. **A `String` member on a screen is a smell.** A few exist for genuinely
   user-entered text (`ProfileApp::draft_`, `WifiApp::password_`) — that is
   the bar. Anything derived from state belongs in a fixed buffer.
5. **Give back what you borrowed, in `end()`.** Every screen transition goes
   through `BrainoApp::leaveActiveGame()`, which compares free heap
   against the value captured before that screen's `begin()` and logs
   `[heap] '<screen>' left N bytes short` when a screen does not hand it back.
   Watch the serial log after adding a screen. Both ends of it are
   `Watchdog::screenHeap()`, free heap plus what `heldOutsideScreens()` was
   told is held by something whose life is not a screen's: the card
   watcher's task, made while the launcher is up or the setup gives players
   their games and ended by the loop after, its list, and the data partition's mount, both made once. Every
   return to the launcher logged 6,520 bytes short for that task until it was
   counted out (issue 63). While a look has the card mounted
   (`Watchdog::borrowedOutsideScreens()`) nothing is logged as short: a look
   runs across frames, and how much a mount holds is not known. **Count out only what is said there, by the bytes
   it took**, and never a screen's own allocation.
6. **Prefer fixed-size members over growth.** A statically sized array that is
   occasionally half empty is cheaper and safer here than anything that grows.
   Trading a few hundred bytes of static RAM for zero heap traffic is nearly
   always the right call on this device — `RowList` cost 864 bytes of RAM and
   *saved* 5.5 KB of flash.
7. **Check the numbers before you claim it is fine.** `pio run` reports RAM and
   flash; System Info's Memory tab reports free heap, minimum free heap,
   largest allocatable block, fragmentation and NVS pressure. Read them.

---

## One console, multiple platforms

Braino! is a handheld educational console for young players: 56 games, all
built in (the ESP32 boards carry the code of 51 and show State Flags,
State Maps, Mix Bag, Body Systems and Likho dimmed), no accounts, no telemetry, no SD card required. One `src/` (C++17,
written against the Arduino API) builds for every platform below. The rules in
this file are the product's and hold on all of them; a rule that is true of one
platform lives beside that platform, and this file points at it.

| Platform | What it is | Built by | Its rules |
|---|---|---|---|
| **ESP32 boards** | The product boards: E32R28T-1, the inverted-panel ESP32-2432S028, E32R32P, E32R40T and Freenove FNK0104B. Resistive or capacitive touch, 320x240 to 480x320, all published on the web installer | PlatformIO, `custom_env_kind = product` | [src/hal/CLAUDE.md](src/hal/CLAUDE.md) (hardware notes, battery, sound, touch), [docs/PORTING.md](docs/PORTING.md), one page per board in [docs/boards/](docs/boards/) |
| **Attaky Core** | An ESP32-S3 board with an I2C expander, keys, a clip-on keyboard and gamepad and swappable modules. A product, released like the others and also published on Attaky's firmware store | PlatformIO, `custom_env_kind = product` | [src/hal/CLAUDE.md](src/hal/CLAUDE.md#the-attaky-core-standing-rules), [docs/boards/Attaky-Core.md](docs/boards/Attaky-Core.md) |
| **Linux** | The same `src/` as a PC program (SDL2), and whole-device images that are nothing but Braino: the Anbernic RG40XX V's, and the Raspberry Pi Zero 2 W's and Zero W's on a television (the Zero W has booted on a board; the Zero 2 W has not yet). One program per processor family, chosen per device at start-up | CMake in `host/`; Buildroot in `host/buildroot/` (the program) plus one tree per device (`host/rg40xxv/`, `host/rpizero2w/`, `host/rpizerow/`) | [host/CLAUDE.md](host/CLAUDE.md) |
| **Android** | The same host build as a home-screen app, tried on the Meta Portal+ and a Galaxy Tab A. Experimental: compiled in CI on every pull request that reaches it and on every release, the APK built by hand and offered for download nowhere | CMake and the NDK in `host/android/` (`build.ps1`); `android.yml` | [host/android/CLAUDE.md](host/android/CLAUDE.md) |

The four outbound flows (see "No data collection" above) are the same on
every platform; so are the identifier, licence, memory, frame and redraw
rules. How many boards there are is deliberately not stated anywhere: `tools/envs.py`
and the `[board_*]` sections are the list.

## Build

```bash
pio run                  # build (env:app, the default)
pio run -t upload        # build + flash at 460800 baud
pio device monitor       # serial, 115200 baud
```

### An environment is either the product or a bench probe, and it says which

`platformio.ini` declares one product environment per supported board, and
diagnostic ones besides. No document states how many: two branches that each
add a board make the same edit to such a number, git merges the two edits
silently, and the count goes stale with no conflict to say so.
Each one states which it is, once, beside itself:

```ini
custom_env_kind = product      ; or: experimental, or: diagnostic
```

`tools/envs.py` reads that and is the only place any workflow, checker or
packer learns which environments to build. **Nothing may write a list of
environments into a workflow again.** Three files each kept their own list --
ci.yml, pages.yml and the size-table loop -- all three named eighteen
environments, and none of them named `audiodiag`, `diag32p` or
`audiodiag_e32r32p`, which had been in this file for months. That is exactly
the failure pages.yml warned about in its own comment while committing it: an
environment nobody builds is one that is already broken and has not been told
yet. A hand-kept list can be checked for typos and cannot be checked for
completeness, so it has to be derived.

What follows from the classification:

- **CI builds every product and experimental environment** on a push to
  `main` or `dev` (an experimental one is never published -- see "An
  experimental board is built and never published"),
  and on a pull request builds `app` plus whatever the diff reaches:
  `app` for any firmware source, one board for that board's own
  `include/boards/<id>.h`, every board for `platformio.ini`, the board
  contract or `src/hal/`, and no board at all for documentation, `host/`,
  `test/` or a tool no board job runs. `envs.py --for-changes` is the one
  answer; `--reaches-host` gives the same answer for the PC build.
- **Every product and experimental build is attached to the run**, packed by
  `pack_release.py --only <env>` exactly as a release would pack it -- four
  parts, one merged image, FLASHING.txt -- and kept for 30 days. That is how
  a build reaches the owner of a board nobody here has, before it is
  released; issue 200's board was the first. `envs.py --matrix` carries
  each environment's `kind` so the step runs for those only: a probe is
  built to prove it still compiles, and nobody flashes one from a download.
- **A change to what a job itself runs starts that job.** The scripts its
  steps name, what those use and its own workflow are in `envs.py`'s
  `BOARD_JOBS`, `WALK_INPUTS`, `HOST_JOBS` and `GAME_MAKER`, so a change to
  the emulator's walk walks the emulator. A job left out is skipped, and
  `verify` takes a skip for a pass, so a file missing from those lists is a
  break nobody sees before the merge. `check_ci_inputs.py` follows the steps
  of every job that may be skipped and fails on such a file; it cannot see
  one a script finds by listing a folder.
- **A change runs the screen tests it can reach, and everything runs in the
  night and before a release** (the owner's rules on issue 307).
  `tools/choose_tests.py` decides in `plan` and says at the top of the run,
  in plain words, what runs, what is left out and why. Shared code, and a
  path nobody has said anything about, walks everything. A change to files
  that `tools/game_libs.py` gives to some games alone walks those games and
  the screens every game shares (`GAME_TESTS` in `tools/pc_tests.py`). A push
  to `dev` with exactly the files its pull request passed with is not walked
  again; when GitHub cannot be asked, it is. `verify` takes a missing walk
  only when `plan` said there was nothing to walk. `nightly.yml` runs
  `tools/ready_to_release.py --start`, which starts every board, every screen
  and both kinds of card image on `dev`'s newest commit unless they have run
  on it; started by hand from the Actions page it answers whether `dev` is
  ready to release. **`release.yml` never asks what to leave out.** GitHub
  runs a schedule from `main` alone.
- **The PC build's tests run side by side on one runner.** `tools/pc_tests.py`
  is the one list of them, for the build as it is and with card games on: the
  sections of `walk_test.py` (`SECTIONS`, each from a new console, so none
  needs another), the scenarios of `phone_guard_test.py` in three parts, and
  the rest. A new test of the PC build is a line there, not a step in
  `walk.yml`; `check_release_gate.py` fails when a section, a scenario or a
  test a release rests on is not on it. On Saturdays every one runs three
  times, eight at once on four processors, and those that did not pass each
  time are listed (issue 368): such a test is mended, never run again until
  it passes.
- **The PC build is walked on every pull request that reaches it, and on
  every release tag before anything is published** (the owner's rule of
  2026-12-21: every image built and run in an emulator before a release).
  `walk.yml` builds it with the sanitizers and runs `tools/walk_test.py`;
  `ci.yml`'s `walk` job and `release.yml`'s `gate` job (with the host tests)
  both call it, so a pull request and a release run the same check.
  **It is walked twice, because the card images are not the desktop
  program**: every Linux card image is built with `BRAINO_CARD_GAMES`, which
  the plain walk leaves out, so `ci.yml`'s `walk-cards` and `release.yml`'s
  `gate-cards` call `walk.yml` with `card-games: true`. That build compiles
  `wasm/tapsquare/` with clang and wasm-ld into an apps folder as a card
  holds it, and `walk_test.py --apps` copies it into the run's data folder
  and fails unless the administrator opened the game and Guest and the
  player were not offered it. `verify` judges both walks, `publish` needs
  both gates, and `check_release_gate.py` fails if either is dropped.
  Both walks run as a console that turns and takes whatever cards the build
  does, so each is followed by `walk_consoles_test.py`: a short start from
  the Raspberry Pi's profile, the RG40XX V's (which no emulator has, so this
  is its test) and, with card games on, the Meta Portal+'s, checking what
  must be missing. **A new thing a console may lack gets its
  check there**, beside the start with no profile that shows it is found
  where it should be.
  Each walk takes a free port and a data folder of its own and waits on
  what the program says rather than on the clock, so two can run on one
  machine. The presses the host makes up for a key are held in the
  firmware's frames, not by the clock, so a slow frame does not lose one
  (`host/src/HostFrameTaps.h`, `host/CLAUDE.md`, "Walking every screen").
  **No game a release ships is kept compiled in the repository.**
  `card-games.yml` builds every game under `wasm/` from its C source on
  every pull request and on the release tag (`ci.yml`'s `cardgames`,
  `release.yml`'s `cardgames`), and packs the ones with a `game.txt` --
  that file is the decision to ship one -- with `tools/pack_card_games.py`.
  The `.wasm` files still tracked beside the test apps are fixtures the
  game maker's tests read; none of them is published.
  **The game maker's Windows installer is built from source the same way**
  (issue 43; the owner's decisions of 2026-12-22: one small unsigned
  download, the model and compiler fetched on first start, never a binary
  in the repository). `game-maker-installer.yml` runs
  `tools/game_maker/installer/build.py` with Inno Setup on a Windows runner
  -- the repository at that commit, without `site/`, `docs/`, `cases/`,
  `.claude/` and `.vscode/`, plus the CPython `setup.ps1` pins -- then
  installs the result for one
  user, starts the maker, asks its page what the first start would
  download, uninstalls it and checks the folder is gone. `ci.yml`'s
  `gamemaker` calls it when the diff reaches the game maker
  (`envs.py --reaches-game-maker`) and `verify` judges it; `release.yml`'s
  `gamemaker` calls it on the tag, and `publish` attaches the installer and
  its `.sha256` -- while `PUBLISH_GAME_MAKER` in `tools/release_ready.py` is
  on. It is off: both installers are **held back from the release** (the
  owner, 2026-12-23; see "Cutting a release"), and only the check on pull
  requests runs. The first start is `setup.status()` and `setup.run()`, shown
  by the maker's own page, so any other installer gets the same one.
  **The FydeOS installer (issue 44) is built and tried in the same
  workflow**, job `fydeos`: `installer/build_fydeos.py` packs the same tree
  (`git archive`, with its modes) under `installer/fydeos/install.sh` as
  one shell script -- not a `.deb`, because the maker writes where it is
  installed and so installs per user with no sudo, as on Windows, and
  because its uninstaller must ask before deleting the model and the games,
  which the launcher's Uninstall of a `.deb` cannot. It downloads the Python
  `setup.sh` pins at install (`BRAINO_PYTHON_ARCHIVE` names one already on
  disk) and adds two launcher entries, `open.sh` and `stop.sh`; the maker
  stops its model on SIGTERM as on Ctrl+C. `installer/fydeos/try-in-debian.sh`
  installs, starts, stops and uninstalls it twice in Debian 12 and 13
  containers and fails unless the home folder ends as it began;
  `check_release_gate.py` holds the job, and `publish` attaches the `.sh`
  and its `.sha256` on the same switch. An installed copy has no `.git`, so `check_licenses.py` and
  `check_identifiers.py` list files through `tools/repo_files.py`, which
  walks the folder there and asks git everywhere else. What it is and is
  not, how to install it and how to use it is `site/gamemaker.template.html`,
  with pictures of the maker's own page; change it with the maker.
  `pi-image.yml` boots each Raspberry Pi image in QEMU until Braino answers
  `identify` on its serial console with the commit it was built from
  (`tools/pi_qemu_smoke.sh`, see `host/CLAUDE.md`), and keeps nothing that
  fails; then it packs each board's update that keeps the players out of
  that same image (`tools/pack_pi_update.py`). **The updater that writes it
  is run before anybody is given it**: `card-update.yml`, on Windows,
  runs `tools/pi_update_test.py`, which updates made-up card images with
  `host/card-update/Update-Braino-Card.cmd`, compares the players' partition byte for
  byte and tries every refusal; `ci.yml`'s `card-update` calls it on every
  pull request, `verify` judges it, and `release.yml`'s `publish` needs it, as
  does `pi-image.yml`'s for a `card-rpi-*` test tag.
  A new check in that file gets a case there, and the test never names a
  real disk. `pi-image.yml` runs on every push to `dev` or `main` that reaches `src/`,
  `include/` or the Pi trees (`card_inputs.PI_TRIGGER_PATHS`), and on a pull
  request only when it changes the platform (`PI_PULL_REQUEST_PATHS`; both held
  by `check_card_inputs.py`), 3 to 5 minutes per image on a stored OS base and
  70 to 100 minutes when the OS changed, the two in parallel and outside `verify`. **Every ESP32 image is started in QEMU** too
  (Espressif's fork, the release pinned with its SHA-256 in
  `tools/esp32_qemu.py`; the owner's decision of 2026-12-22 on issue 34),
  by `esp32-qemu.yml`, which `ci.yml` calls after its builds -- `verify`
  judges it -- and `release.yml` on the images it publishes. Four
  checks: each merged image passes only if the app prints its first
  line after the bootloader (`esp_core_dump_flash: No core dump partition
  found!` -- the Arduino core's bootloader prints nothing at all, so the
  app's own first line is the evidence that the bootloader read the
  partition table and verified app0); `env:qemu` is booted until
  Braino answers `identify` with this commit and a few commands that only
  read; its data partition is filled and one more record written
  (`storage`); and **`env:qemu` is walked** -- it draws into QEMU's virtual RGB
  panel and takes taps from the second UART, and `esp32_qemu.py walk`
  skips the setup, opens every game tile as Guest and every system app
  as the administrator, and photographs each screen with QMP's
  `screendump`, failing on a reset, a panic, the watchdog's stall line, a
  blank screen, a press that changed nothing or a count that is not the
  catalogue's (the owner's word of 2026-12-22: not done until Braino
  runs). So TFT_eSPI's drawing, the touch path from the FT6336U's
  registers up, every screen's layout and the frame budget are tested in
  QEMU. **Not tested on any ESP32, and only a board can test them:** the
  real panel's controller and SPI timing (the model replaces TFT_eSPI's
  last step), resistive touch and its calibration, sound, the radios, the
  SD card and the battery. A product image cannot be booted further than
  its app's start in QEMU -- it hangs reading the battery ADC, which QEMU
  does not model, and a resistive board waits for touch calibration --
  which is why `env:qemu` exists. Still not emulated: the RG40XX V's card
  (QEMU has no such machine). The README's "How a
  change is checked and a release is made" says all of this to a reader;
  change it with the workflows.
- **Android is in CI and not in CD** (the owner's decision of 2026-12-21,
  replacing "no Android in CI"). `ci.yml`'s `android` job compiles
  `libbraino.so` for both processors with the runner's NDK and the Java
  against its SDK, when the diff reaches the PC build, and `verify` judges
  it. It keeps and publishes nothing: the APK stays a hand
  build, no release carries one, and no workflow may attach one. It is there
  because the NDK's Clang refuses what GCC lets through -- the arenas' size
  was a constexpr of 2^53 calls that only Clang gave up on. Its `play` job
  runs the shared tests in Google's emulator (`tools/android_emulator.sh`,
  `tools/driver_android.py`): an app for that emulator's processor alone,
  with the test hooks no other Android build may have
  (`check_privacy.py`), gone with the runner.
- **Each environment builds in its own job, in parallel.** `ci.yml` is eleven
  jobs with `walk`, `walk-cards`, `esp32-qemu`, `android`, `cardgames`, `gamemaker` and `card-update`; the other four: `plan` runs every repository check, asks `envs.py` what to build and
  installs all the toolchains once into the one cache it alone saves; `build`
  is a matrix with one runner per environment and `fail-fast: false`, each
  named after its board (`build E32R28T-1 (app)` -- `envs.py --matrix` reads
  `BOARD_NAME` from the board section, so a red job says which board broke and
  the environment beside it says how to reproduce it), each
  restoring that toolchain cache read-only plus its own per-environment object
  cache; `host` builds the PC program and runs the host tests (below);
  `verify` waits for them all and fails if any did. One runner building
  seven boards in turn was 14-15 minutes on a push to `dev`. **`verify` is the
  required status check in the branch rulesets -- never rename it, and never
  make the matrix jobs required instead:** their names carry the environment,
  so the set changes with the diff, and a ruleset can only wait for names it
  knows. `verify` runs `if: always()` so a docs-only pull request, where
  `build` is skipped, still reports.
- **A newer push to a pull request cancels the older run; a push to `main`
  or `dev` is never cancelled.** Each of those is a commit on a protected
  branch and gets its own result.
- **The caches are sized to fit, because GitHub evicts past 10 GB.** On
  2026-11-18 the repository held 11.9 GB: each board's object cache was
  re-saved per commit and never pruned (142 MB growing to 184 MB in a week,
  against 37 MB for one build), every pull request saved five more that only
  it could read, and Pages and release kept a second 1.2 GB toolchain cache
  under another key. So: one toolchain key everywhere
  (`pio-<os>-<platformio.ini hash>`); object caches saved only from a push to
  `main` or `dev`, after the build drops every object it did not read (SCons
  stamps each cache entry it reads, so anything older than the build's start
  is unused); a pull request restores `dev`'s; `release.yml` saves nothing,
  because a cache saved by a tag's run is readable by that tag alone. The
  `host` job keeps Ubuntu's `.deb` files in a weekly cache: the mirror served
  SDL2's 37 MB at 88 kB/s once, and the step took 7.5 minutes.
- **Every test in `test/host/` runs on every pull request**, in the `host`
  job, through `tools/run_host_tests.py`. There is no list of tests: each
  `*_test.cpp` states its own `g++` line in its header, the runner builds it
  with exactly that line and runs it, and a test with no such line fails
  rather than being skipped. **A new host test therefore states its build
  line in that shape** (`//   g++ ... test/host/<name>_test.cpp ... -o <exe>`)
  and is run from the commit that adds it. Every test runs whatever the
  others did, with its whole output, and any failure fails `host` and so
  `verify`; there is no allow-list of known failures, and none may be added
  -- a red test is fixed or the change that broke it waits. The tests run
  even on a docs-only pull request (they need only the runner's g++); the
  SDL build beside them waits for source to change.
- **The RG40XX V's card image is `card-image.yml`, not a check.** It builds
  on a push to `dev` or `main` that touches what the image is built from, on a
  pull request that changes the platform (below), on a
  `card-rg40xxv-*` test tag, when `release.yml` calls it, and once a week
  in full from source, ignoring the stored OS base, so a vanished upstream
  tarball is found on a Monday rather than on the day an OS change needs it.
  It is not part of `verify`: it takes an hour when the OS changed, and it
  protects a download rather than the firmware.
- **A pull request builds a card image only when it changes the platform**:
  the images' own trees, Braino's code for Linux, `src/hal/`, `include/`, the
  wasm3 patch, and the scripts and workflows that build an image
  (`PULL_REQUEST_PATHS` and `PI_PULL_REQUEST_PATHS` in `tools/card_inputs.py`).
  A game, a screen, a translation or a picture builds none: the push that
  merges it does. An image that fails after a push to `dev` or `main`, or in
  the weekly build, opens an issue, which the next run that passes closes
  (`tools/image_news.py`).
- **A card image rebuilds the OS only when an OS input changed**, the
  RG40XX V's and both Raspberry Pi's alike. A full build of the RG40XX V's is
  50-80 minutes and of a Pi's 70 to 100; Braino on a stored OS base is about two
  and a half, and three to five on a Pi's.
  **`tools/card_inputs.py` is the one definition of which files are the OS**
  -- every file in the board's tree but Braino's package (its `Config.in`
  apart: it names libraries), the boot menu, the
  card layout, `post-image.sh` and the overlay's contents (its file names
  count) -- and of the workflows' trigger paths. A base is named after the
  hash it prints, the RG40XX V's download cache is keyed on the same hash,
  `tools/find_os_base.py` says which stored base may be used (only one a run
  of `dev` or `main` here stored), and
  `tools/check_card_inputs.py` fails if a workflow's paths or Buildroot
  version drift from it or if anything else starts keeping a list. Never key
  the base on `src/`, `host/src/` or a date. A push to `main` or `dev` is
  never cancelled, because the full build after an OS change is the run that
  stores the next base, and a push that finds a base over 60 days old stores
  it again so it does not expire. `host/rg40xxv/README.md` ("In CI") has the
  detail.
- **A file only an ESP32 compiles starts no Linux build.** `ESP32_ONLY` in
  `tools/card_inputs.py` is that list -- the ESP32 implementations, the bench
  probes, the boards' own translations, the Attaky Core's modules and the
  board headers -- and both card workflows, the PC build, the two walks and
  Android leave it out. `check_card_inputs.py` holds it to
  `host/cmake/BrainoSources.cmake`, file by file.
- **GitHub builds no diagnostic** (the owner's decision of 25 December
  2026), except that `esp32-qemu.yml` builds `qemu` and
  `qemu_cards` for the emulator's tests itself. A change to `platformio.ini` built twelve probes nobody downloaded.
  So `envs.py --for-changes` never names one, and a probe's own source builds
  nothing. The code stays; README's "Diagnostics" lists every one with its
  board, and says that one may need a small repair first, because nothing
  proves it still compiles. `check_boards.py` holds the workflows and that
  table to this.
- **The Pages workflow builds product environments only.** It offers no probe
  for download, so it has no business compiling one.
- **A release publishes product environments only.** Every tag used to attach
  fourteen probe images nobody downloads; whoever needs one has the toolchain
  open and runs `pio run -e batdiag -t upload`, which gives them the current
  build rather than one a tag froze.
- **A new environment with no `custom_env_kind` fails the checks.** An
  unclassified environment cannot be a default in either direction without the
  wrong answer being silent.

The diagnostic environments are for hardware triage and experiments;
`python tools/envs.py --diagnostic` lists them. Build one by name when you
need it:
- `pio run -e bringup` â€” full tree with `-D CYD_BRINGUP_ONLY`; `main.cpp` compiles a display/touch/SD check instead of the app.
- `pio run -e wifidiag` â€” builds `src/wifi_diag.cpp` **alone** (`build_src_filter = +<wifi_diag.cpp>`), so no TFT/touch/game code can interfere with the radio test.
- `pio run -e batdiag` — builds `src/battery_diag.cpp` **alone**, an eight-page
  battery bring-up and calibration tool. It exists because the questions the
  battery poses cannot be answered from inside the app: the frame budget, the
  watchdog and the 2s telemetry cache are all correct product decisions that
  get in the way of watching an ADC for an hour. BOOT cycles pages; CSV
  (`ms,raw,adc_mv,cell_mv,pct,state`) streams to serial for capturing a full
  discharge. It reads the divider ratio and the ADC fault ceiling from the same
  board profile the product does. It still carries its own charge-inference
  constants, which the product no longer has -- 5.10.0 removed the charging
  display -- so they are a bench aid for watching a charge, not a mirror of
  the firmware.
- `pio run -e s3diag` -- builds `src/s3_diag.cpp` **alone**, a bring-up probe
  for the Freenove FNK0104B. It skips the touch calibration wizard on purpose:
  `env:bringup` runs that on a board with no stored calibration, which on a
  capacitive panel the XPT2046 code cannot read strands the display check
  behind a dead crosshair.
- `pio run -e diag4` -- builds `src/diag4.cpp` **alone**, a eight-page bring-up
  probe for the 4-inch ST7796 board. It exists because every fact that board
  needs stated in a profile is still a guess, and the three ways of being wrong
  -- wrong SPI bus, wrong driver, wrong backlight pin -- all produce the same
  dark screen with a healthy serial log. Page ID reads the controller's ID
  register back over MISO, which separates them without anything being visible;
  page BL sweeps candidate backlight pins in both polarities. **It defines
  neither `TFT_BL` nor `GUME_BOARD_HEADER`, deliberately** -- TFT_eSPI owning
  the backlight would defeat the sweep, and a probe must not depend on the
  board profile it exists to produce. Both are boardless envs, listed in
  `check_boards.py`'s `BOARDLESS_ENVS`, because a `[board_*]` section is a
  claim of support and neither board is supported yet.
- `pio run -e wasmspike` / `-e wasmspike_e32r40t` -- the card-game bench:
  the product image plus what a bench needs. Every ESP32 product image
  carries the card-game runtime now (see "Games from a card" below); these
  two keep `partitions_wasm_spike.csv` (a 384 KB data partition). What was
  measured is [docs/WASM_SPIKE.md](docs/WASM_SPIKE.md);
  `tools/wasm_bench.py` sends an app into the data partition's `/apps` over
  the cable.
- `pio run -e qemu_cards` -- `env:qemu`, below, as a card-game bench: it takes
  a game over the serial console, so `python3 wasm/stuck/on_chip.py --build
  .pio/build/qemu_cards` can send games that go too deep to the ESP32's own
  code. The PC build cannot show that: there wasm3's calls are jumps.
- `pio run -e qemu` -- the whole console for Espressif's QEMU, not for a
  board: the 2.8-inch board's firmware with no battery sense, no SD slot,
  no speaker and no BOOT key, and its touch declared capacitive so the calibration
  wizard is not waited on (`include/emulator/esp32-qemu.h`, a board-style
  profile over `e32r28t1.h`; it reports `+qemu`). Three pieces in
  `include/emulator/esp32-qemu/`, a library only this environment names,
  make it run as a console: `tft_setup.h` and `QemuPanel.h` turn
  TFT_eSPI's writes into an ILI9341 drawing into QEMU's virtual RGB
  panel; `QemuTouch.cpp` answers the FT6336U's I2C address from taps sent
  on UART1 (`tap X Y`, through `-Wl,--wrap`); and `QemuFlash.cpp` keeps a
  flash operation from stopping the other core and switching the cache
  off, which in QEMU throws away every translated instruction and made a
  screen change take 3-4 s, and measures the running app from its headers
  where `ESP.getSketchSize()` would hash all of it again with QEMU's
  register-at-a-time SHA peripheral (3.7 s, on System Info's first
  frame). The speaker is taken away because QEMU has no
  I2S and every cue stalled the loop. `QemuKeys.cpp` is what a test needs
  and no board of this kind has: the Attaky Core's clip-on gamepad, answered
  at its I2C addresses from `key a` on UART1, so the module's own driver, the
  jobs and the selector run as they do there; and random numbers that are the
  same every run. `QemuFiles.cpp` fills the data partition and writes a
  record through `DataFiles`, told by `fill N` and `record NAME` on UART1.
  **`src/` knows one thing for it, `GUME_SAYS_CONTROLS`**
  (`engine/AppRuntimeControlsLog.cpp`): the controls on the screen in words,
  a player's name among them, so it is set in the emulator's profile alone,
  and an image that set it would not link. Nothing else under `src/` knows
  any of this exists. `check_platforms.py` holds all of it, `--elf` on every
  board's image. `python
  tools/esp32_qemu.py console --build .pio/build/qemu` boots it until
  Braino answers `identify`, `storage` fills its data partition and writes
  once more, and `walk` opens every screen;
  `tools/walk_test.py .pio/build/qemu --on esp32 --play wordsearch` plays the
  PC's own tests there. CI does all four in `esp32-qemu.yml`. Never flash it to a board.

### Every build is stamped, and nothing about the stamp is a `-D`

`tools/build_stamp.py` is a pre-build script wired in from `[esp32_common]`, so
every environment gets it. It writes the branch and the abbreviated commit into
a generated `GumeBuildStamp.h` in the build directory, `src/BuildStamp.cpp` is
the only file that includes it, and the firmware reads the values through
`BuildStamp::` -- never the macros directly, outside `include/BuildStamp.h`.
About's last page, System Info's Board tab and the `[boot] build=` serial line
all read the same three accessors, so the answer to "which firmware is on this
board?" is one fact with three viewers.

`BRAINO_VERSION` cannot answer that question: it is identical across every
flash of a release, which is exactly the case where you need to know.

**Nothing whose value changes per build may become a build flag.** PlatformIO
folds the flags into its build signature, and `env.Append(CPPDEFINES=...)` in a
pre-script reaches the Arduino core and NimBLE as well as `src/`. The branch and
the commit were flags until 5.9.x, and the cost was measured rather than
assumed:

```
pio run -e app, nothing changed            66 s,    1 object
pio run -e app, branch name different     333 s,  336 objects
```

Every object, to change a string that one translation unit reads -- and since a
commit hash changes on every commit, that was the cost of committing. It also
meant CI could never cache build output at all, because every CI run is a new
commit. The generated header fixes both: the include *path* is a flag and never
moves, the header's *contents* are not a flag and move freely, and only the file
that includes it is rebuilt.

The same reasoning is why the diagnostic environments carry `-D
CYD_BRINGUP_ONLY` and friends in `build_src_flags` rather than `build_flags`.
Those macros are read only under `src/`, but as global flags they changed
NimBLE's compile command too -- so `env:bringup` measured 306 s, *identical to a
full app build*, to test one `#ifdef` in `main.cpp`. With them src-scoped and
`build_cache_dir` on, it reuses the objects the app build already made.

The build time stays out of all of this: `__DATE__` and `__TIME__` come from the
compiler for free, and the script deletes `BuildStamp.cpp.o` so they are always
current. The consequence to know is that the stamp is the build machine's local
clock in C's format, not UTC and not ISO -- it identifies a build, it is not a
timestamp to compute with.

On GitHub Actions the checkout is a detached HEAD, so the script prefers
`GITHUB_HEAD_REF` / `GITHUB_REF_NAME` over `git rev-parse --abbrev-ref`, which
would otherwise say "HEAD". A tree with no `.git` at all -- a source tarball --
is a supported way to build, and stamps "unknown" rather than inventing
something plausible.

### The Linux platform: the same firmware, on a PC and a handheld

`host/` compiles `src/` unchanged into a desktop program with SDL2 (`cmake -S
host -B build/host && cmake --build build/host -j`), and into the RG40XX V's
whole-device image. Two rules about it bind every change to `src/`, so they
stay here:

- **`host/` adapts to `src/`, never the reverse.** No platform `#if` under
  `src/` or `include/`; a difference between platforms is an interface in
  `src/` with one implementation per platform (`PanelSize`, `PowerProbe`,
  `SystemSuspend`, `SleepPower`, `PanelArt`, `TypeZoom`, `DevicePose`,
  `ScreenTurns`, `PanelLamp`, `SecretStore`, `LevelReach`,
  `ScreenPin`, `HearNearby`). `tools/check_platforms.py`
  checks both, and that `host/cmake/BrainoSources.cmake` (the source list
  every host build shares) leaves out exactly the ESP32
  implementations.
- **A new platform call in `src/` breaks the host build until `host/shim/`
  answers it**, and a shim only answers: it never adds a request, a header or
  a field to what the firmware sends.

Everything else about the Linux platform -- resolution and scale, the
network, the sealed secrets, sleep and the lamp, the RG40XX V image's four
rules, HDMI and the headphone jack -- is in
[host/CLAUDE.md](host/CLAUDE.md#standing-rules-for-the-linux-platform).

### Build gotchas

- **BLE pulls in NimBLE, not Bluedroid.** `h2zero/NimBLE-Arduino` costs ~130 KB of flash for host plus controller, with the roles that make and take connections left out in `[common]` (62 KB of flash and 3 KB of static RAM less, measured; the beacon and the scanner use neither); the core's Bluedroid stack costs several times that and this partition cannot absorb it.
- **NimBLE's log level is set on its own, to warnings.** Left unset, NimBLE-Arduino copies `CORE_DEBUG_LEVEL` (`NimBLELog.h`), so the core's INFO made it print `New advertiser: <MAC>` for every device a Nearby scan heard -- 3.6 KB/s on the bench, 99.9% of all serial output, strangers' Bluetooth addresses in logs that get pasted into issues, and lines interleaved into the middle of `[boot]` and `[ident]` replies. `CONFIG_NIMBLE_CPP_LOG_LEVEL=2` in `[common]` fixes it without touching the core's own level. It did not change the frame rate -- NimBLE prints from its own task -- so do not expect it to explain a slow `worst=`.
- `lib_ldf_mode = deep+` is required on `env:app` — transitive library headers do not resolve without it.
- **TFT_eSPI is configured entirely through `-D` flags in `platformio.ini`** (`USER_SETUP_LOADED=1`, pins, `USE_HSPI_PORT`, fonts, SPI speeds). There is no `User_Setup.h` — editing one would do nothing.
- **One board = one `[board_*]` section plus one profile header.** `platformio.ini` splits into `[common]` (true of every board), `[esp32_common]` (the MCU), and a `[board_*]` section per board holding only the TFT_eSPI macros, `BOARD_NAME` and `GUME_BOARD_HEADER`. An environment composes `${common.build_flags}` with exactly one `${board_*.build_flags}`. Put a board-specific `-D` in `[common]` and it becomes a claim about every board — `check_boards.py` fails on that. The panel is described twice, to TFT_eSPI and to us, and `BoardConfig.h` static_asserts `TFT_WIDTH`, `TFT_HEIGHT` and `TFT_BL` against the profile so the two cannot disagree past the compiler.
- The flash layout is `partitions.csv`, the same on every ESP32 board: a 3.5 MB app and 448 KB of data files. It replaced the core's `huge_app.csv` (3 MB app, 896 KB data) in 5.16.0; `nvs` and `otadata` did not move, so an update keeps every player and setting, and the data partition's new start reformats it once (the practice history). The flash budget every document is checked against is read from its `app0` row (`tools/elf_size.py`), never typed in. Flash is the scarce resource; artwork and data tables dominate.
- `CYD_SCREEN_ROTATION=3` is landscape with the USB edge at the bottom. `Board::pollTouch()` compensates for every rotation, so don't hand-correct coordinates in game code.

## A test firmware first

**When the answer depends on what the hardware does, find it out in a test
firmware of its own before changing Braino.** The owner's rule of 2026-12-30,
and how the screen's colours (`diag4`, `s3diag`), the sound (`audiodiag`), the
battery (`batdiag`) and Wi-Fi (`wifidiag`) were found. It was not written
down, so games bigger than the memory were begun inside Braino, on figures
from one small test. Memory, speed, a radio beside another, a card, a panel,
a sensor: whoever takes on such work proposes the test firmware first, and
does not wait for the owner to ask.

1. **One program for all of it**, a diagnostic environment built from its own
   source alone. Every value that matters is set over the serial cable while
   it runs, so no try needs a new build.
2. **It is a true stress test.** Sizes come from real games and go well past
   them; each value is raised until something fails, and the report says
   where, why, and what gets worse when it is raised or lowered. The card
   games' first stress app was 3.7 KB; it fitted, and real games did not.
3. **It must find a failure that is already known** before its other answers
   are believed, and it says what it did not cover.
4. **The findings go to the owner, and the way is chosen from them.** Then
   Braino changes, and the same tests run once more inside it, because an
   empty board has memory that Braino's does not.

It keeps the board's players and settings: Braino's partition table, NVS
untouched, nothing erased. A fault whose cause is plain in the code, and a
change with nothing to measure, need no test firmware.

## Working alongside other agents

Assume you are **not** the only one editing this tree. Several agents (Claude or otherwise) and the author may be working concurrently, and files can change underneath you mid-task.

**Start by reading `git status`.** Uncommitted work that isn't yours is normal here. If a file you need is already modified, someone is probably mid-change in it — re-read it immediately before editing, and don't assume your earlier read is still accurate.

### Branch per requirement — in your own worktree

When a new requirement arrives, don't start editing the shared tree. Take an isolated copy:

```bash
git worktree add ../GUme-<slug> -b feat/<slug> dev
```

Then work entirely in `../GUme-<slug>`. Branch names: `feat/<game-id>` for a new game, `fix/<area>` for a repair, `docs/<topic>` otherwise.

**Use a worktree, not a bare `git switch`.** Switching branches inside a tree that holds another agent's uncommitted changes either drags their work onto your branch or refuses outright — and if it succeeds, it silently strands their edits somewhere they don't expect. Right now this tree has substantial uncommitted work in it from at least one other agent, so treat the main checkout as occupied. (In Claude Code, worktree isolation can also be requested when spawning the work.)

A separate worktree also gives you your own `.pio/` build directory, which removes the concurrent-build race described below.

**Every feature and every fix starts from `dev`.** Not `main`, not a release
branch, not whatever the last worktree happened to be sitting on. The only
exceptions are a change the maintainer has explicitly asked to be based
elsewhere, and a hotfix onto a release branch that has already been agreed --
in both cases said out loud, in the request, before the work starts. If nobody
said otherwise, the answer is `dev`.

**This rule is not yours to overrule, and in particular it is not overruled by
`dev` looking wrong.** It has already failed once exactly that way: an agent
saw `dev` sitting 55 commits behind `main`, concluded it was stale and
therefore the wrong base, branched from `main` instead, and wrote a paragraph
justifying it. The refs were local and had never been fetched. One
`git fetch origin` showed `dev` was five commits *ahead* with work `main` did
not have -- the reasoning was confident, articulate and built entirely on stale
data. So:

- **`git fetch origin` before you form any opinion about a branch.** A local
  ref is a memory of the remote, not the remote. Compare with
  `git rev-list --left-right --count origin/dev...origin/main`.
- **If `dev` still looks like the wrong base after fetching, stop and ask.**
  Say what you measured and why it looks wrong. Do not decide it yourself, and
  do not proceed while explaining the decision -- an explanation is not an
  approval.
- **Basing on `main` and rebasing onto `dev` later is not a shortcut, it is
  extra work with a hazard in it.** The release commits in `main`'s history
  come along for the ride, so the feature branch quietly carries the version
  bump that drops `-SNAPSHOT` into `dev`, which is meant to keep it. Recovering
  from that means replaying your own commits with `--onto`, and knowing you had
  to is not something the rebase tells you.

Keep branches short-lived and rebase onto `dev` often -- Keep branches short-lived and rebase onto `dev` often — a branch that sits for days turns into exactly the merge this is meant to avoid. Build before you merge, and don't merge or push unless the user asks. `main` and `dev` are protected on GitHub: no force-push, no deletion, and every merge arrives through a pull request with the `verify` CI job green, so a direct `git push origin main` is rejected by the server rather than by convention. Releases go `dev` -> `main` after hardware testing. The full rules are in CONTRIBUTING.md.

**Branching moves the risk rather than removing it.** More parallel branches means more merges, and the failure below is a merge-time failure — so it gets *more* important, not less.

### Clean up once it is merged

**A piece of work is finished when its pull request is merged and its worktree
is gone.** Whoever made a worktree removes it, in the same session, as soon as
its work is on GitHub. Left alone they were 204 on 26 December 2026, and the
disk had 3 GB free.

```bash
git status --porcelain                 # in the worktree: nothing listed
git branch -r --contains HEAD          # its commit is on GitHub. A squash merge
                                       # does not carry it: look for its own pushed
                                       # branch, or the merged pull request's head
git worktree remove <path>             # from the main checkout, never --force
```

- **Never delete what exists nowhere else**: a changed or untracked file, a
  commit on no remote, a stash. Name it to the maintainer and leave it. If
  `git worktree remove` refuses, that is the answer, not an obstacle.
- **Never delete videos, their frames or their renders**, drafts, photos,
  device backups or `tools/board_registry.json`, wherever they lie. They are
  not build output, however large.
- Remove your own only. Another agent's worktree, or one whose pull request is
  open or waits on a tester, stays.
- Build output (`.pio/build`, a CMake folder) of a worktree that has to stay
  can go at any time: it is made again. Not while something is building.
- The branch stays unless the maintainer asks: it costs nothing.

### The one that bites silently

`APP_REGISTRY[]` (`src/engine/AppRegistry.cpp`) is the launcher spine. Each playable game's listing (`AppMetadata`, in `src/catalog/GameListings.cpp`) carries its launcher index, icon and default visibility, while the registry binds that listing to a concrete `GameInstances` member. A bad merge can still duplicate or skip an index inside those listings, and the result still compiles; the symptom is a tile launching the wrong game or appearing in the wrong place.

After any merge, rebase, or conflict resolution touching `AppRegistry.cpp` or `src/catalog/GameListings.cpp`, re-run `python tools/check_catalog.py` before doing anything else.

### Serialise on the spine, parallelise on the leaves

- **Leaves — safe in parallel:** a game's own `src/games/*.{h,cpp}` pair. One agent per game is fine.
- **Spine — expect collisions:** `src/main.cpp`, `src/engine/AppRegistry.*`, `src/hal/Board.*`, `src/ui/Ui.*`. Adding a single game still touches the registry and `PLAYABLE_APP_COUNT`, even though title/icon/index/visibility metadata now lives with the game. Make spine edits tight and land them quickly rather than holding them open across a long task.

### The board is a singleton

There is one physical device and one serial port, and both are exclusive:

- `pio device monitor` holds the COM port; an `upload` from another agent will fail while it's open. Release it when you're not actively reading.
- **Flashing destroys shared physical state.** NVS holds touch calibration, profiles and scores that another agent may be mid-test against, and `factoryReset()` wipes all of it. Never flash or factory-reset on a shared board without saying so first.
- One `.pio/` build directory per working tree. Two concurrent `pio run` invocations in the same tree race on it — use a separate git worktree if you need to build in parallel.

### Take the lock before you build or flash

Worktrees isolate source and `.pio/`, but **not** the board, the serial port, or the toolchain's shared package cache. Those need an explicit lock, and it has to live somewhere every worktree can see — so it goes in the shared git common directory, not in `.pio/`:

```powershell
$lock = Join-Path (git rev-parse --git-common-dir) "gume-board.lock"
```

That path resolves to the same file from every worktree, and is never committed.

**Acquire** before any `pio run`, `pio run -t upload`, or `pio device monitor` — write your PID, the action, the worktree and a timestamp, so the next agent can tell whether you're alive:

```powershell
"$PID|flash|$(Get-Location)|$(Get-Date -Format o)" | Set-Content $lock -Encoding utf8
```

**The lock is per agent, not per board.** Two agents must never flash the
bench at the same time -- that is what it is for. But the one agent holding it
may flash several boards at once, and should: each board is its own USB device
on its own port. `python tools/ESP32_boardUtil.py --flash` does exactly that
under one hold of the lock -- it builds each distinct environment once, all at
the same time, then uploads to every port in parallel -- esptool writing all
four parts, bootloader, partition table, boot_app0 and app, as the web
installer does -- with one log per build and per port in `.pio/`. **Never
flash a board with `pio run -t nobuild -t upload`**: `nobuild` skips the
build scripts that add the bootloader and the partition table, so it writes
the app alone, and since 5.16.0 changed the table that leaves a board on
the old 3 MB layout refusing a 3.2 MB app in a silent reset loop. **When testing, add `--board
<BOARD_NAME>` and flash only the board the change is for**; the whole bench is
for when the owner asks for it, since a new commit makes every environment a
full rebuild. Parallel builds were measured, not
assumed: after a new commit, four environments took 210 s one after another
and 97 s side by side, because each rebuild is mostly single-core dependency
scanning and linking. Do not hand-roll a second parallel flasher; extend that
one.

**Release it in all cases** when the build, flash or monitor session ends — including on failure. `Remove-Item $lock`.

### If the lock is already held

Do not just delete it, and do not build anyway. Work out whether it is live or stale:

1. Read the file and take the PID from the first field.
2. Check whether that process still exists:
   ```powershell
   Get-Process -Id <pid> -ErrorAction SilentlyContinue
   ```
3. Cross-check for any build or flash actually in flight, in case the PID was recycled:
   ```powershell
   Get-Process | Where-Object { $_.Name -match 'platformio|pio|esptool|python' }
   ```

**If a matching process is running, wait** — poll every ~10 s rather than busy-looping, and say what you're waiting on. Builds take a couple of minutes; a flash plus verify is under a minute. Keep waiting while the process lives.

**If no such process exists, the lock is stale — delete it and continue.** Stale locks are normal here: an agent that was interrupted, crashed, or had its command cancelled mid-build never got to release it. A leftover file must not be allowed to block every future agent, so clearing it is the correct action, not a workaround.

Say so plainly when you remove one — note the PID and timestamp you found — so it's visible if a build really was killed halfway and left `.pio/` in a bad state. A lock older than ~15 minutes with no live process is stale beyond doubt.

The same reasoning applies to any lock PlatformIO itself leaves in `~/.platformio` after an interrupted dependency install: confirm nothing is running, then clear it.

### Shared budgets

Flash is global and nearly the binding constraint (3,609,985 / 3,670,016 bytes,
**98.4%**, with the card-game runtime and without State Flags, State Maps, Mix Bag, Body Systems and Likho, which no ESP32 image carries; NimBLE plus the BT controller account for ~130 KB of that, five
languages of the system screens for 131 KB, and the games' `Lang::tr()` calls
for about 19 KB although the boards draw the games in English). RAM sits
at 98,780 / 327,680 (30.1%) -- higher than it was, deliberately: RowList holds
its rows in fixed buffers, wide enough for Hindi at two bytes a letter, for zero
heap traffic, storage diagnostics keep their
profile-move buffers static, and the console's reply and the `[power]` line
are each composed whole in a static buffer (1.5 KB together) so either goes
to the port in one write. On this device that is a good
trade every time. The two screen arenas took it down by about 28 KB: seven
system screens share one screen's worth of RAM, and 56 games one game's. The table of apps
is a constant in flash (`LISTING()` in `GameListings.h`), which gave back
1.5 KB; a row that is not one does not compile. Two agents can each add artwork that fits locally and together overflow it. Read the size line from `pio run` and report it when you add data tables or images.

### Modularity rule

If a file is becoming large (as a rule of thumb, `src/main.cpp` > ~400 lines of active logic in a single function, or any `.cpp` > ~600 lines total), **refactor it into a more modular form first** before making the requested change. Split into helper files, break large functions into smaller ones, or extract a new class — whatever fits the existing architecture. The refactor must not break existing functionality (build must still succeed and behaviour must be unchanged), and it must land as its own commit before the feature change that prompted it.

This keeps diffs reviewable, conflicts locatable, and prevents any single file from becoming a merge hazard.

## Git hygiene

- Stage explicit paths. `git add -A` will sweep up another agent's half-finished work.
- Commit narrowly — one game or one concern per commit — so conflicts stay resolvable.
- Don't rebase or force-push shared branches, and don't revert changes you can't attribute; an unfamiliar edit is more likely someone's in-flight work than a mistake.
- Don't reformat, re-order includes, or opportunistically refactor files you aren't otherwise changing. Cosmetic churn in a spine file turns someone else's small diff into a merge conflict.
- `main` and `dev` are protected branches. Open a pull request against `dev`; never try to force-push or delete either, and do not use an admin bypass to skip a failing check.
- `src/games/CountryDataTable.cpp` is generated. Regenerating it rewrites the whole file — announce it rather than folding it into an unrelated change.

## Architecture

`setup()`/`loop()` in `src/main.cpp` delegate to a `BrainoApp` singleton defined in `src/engine/AppRuntime.*`, which owns every screen as a `static` instance -- six system screens only while they are open, and the games one at a time, in the two screen arenas (`src/engine/ScreenArena.h`, see the memory rule) -- and implements `GameHost`.

Runtime views are now only **Game** (including Launcher, Profiles, Settings and ordinary games), **ScreenSaver** (self-playing Pong that mirrors rally colour onto the case LED), **Asleep** (backlight off, panel in low-power state) and **Locked** (the hold-to-unlock guard between either of those and the screen underneath). Boot opens the first-time setup on a console that has not had it (`BrainoApp::firstScreen()`) and the Profiles app otherwise; after a profile is chosen, `goHome()` activates `LauncherApp` through the same `begin`/`update`/`render` lifecycle as the rest of the screens.

The idle path is driven by `Board::idleAction()`: `SaverThenSleep` runs the
saver and then blanks after `sleepSeconds()`, `SleepOnly` blanks straight away
at `screenSaverSeconds()`, `SaverOnly` never blanks. **`View::Asleep` polls at
`SLEEP_POLL_MS` (100ms) rather than the 20ms frame budget** — there is nothing
to draw, and holding 50Hz behind a dark screen defeats the point. It is panel
sleep, not `esp_deep_sleep`: the CPU must stay up to poll touch, since no wake
source is wired. `Board::displayWake()` blocks ~120ms for the panel, so its
call site sits inside a `Watchdog::Pause` guard.

**Asleep is more than a dark panel, on the ESP32 boards.** Panel sleep used
to be all of it, and an E32R40T with a 3000 mAh pack went from full to about a
tenth overnight: the processor ran at 240 MHz, the Wi-Fi station stayed
associated all night, and the Wi-Fi screen had turned modem sleep off and
nothing turned it back on until a reboot. Three things now, and
`src/hal/SleepPower.h` is the interface, one `.cpp` per platform like
`SystemSuspend` (the host answers no to all of it, because `HostSleep` already
takes its own cores and Wi-Fi down):
- **`WifiApp::end()` puts modem sleep back** (`WiFi.setSleep(true)`). The core
  keeps the choice in a static and re-applies it at every station start, so a
  scan's `setSleep(false)` outlived the screen.
- **The clock drops to `SleepPower::ASLEEP_CPU_MHZ` (80) in `enterSleep()`**
  and is put back in `wakeFromSleep()` before the panel wakes, inside the same
  `Watchdog::Pause`. 80 MHz is the floor at which both radios still run, and
  the APB bus stays at 80 MHz either way, so serial, SPI, LEDC and the
  BLE beacon and Nearby scanner are unaffected. Nothing is drawn at the low
  clock.
- **After `SleepPower::STATION_REST_AFTER_MS` (5 minutes) asleep Wi-Fi is put
  away** (`BrainoApp::tickStationRest()` -> `Board::restWifi()`), driver and
  memory and all, and brought back on wake (`Board::wakeWifi()`). The BT
  controller stays up, so a find from another console still wakes it.
  **Two steps with a rest between them, always**: the station stopped,
  `RadioRest::REST_MS`, then `WiFi.mode(WIFI_OFF)`, from `tickTimeSync()`, so no
  frame waits. For a long time only the first was done, because a de-init
  beside a live Bluetooth controller had panicked this device; what was
  missing was the rest, not the other radio (`src/hal/RadioRest.h` has what
  was measured). While it is away `tickTimeSync()` and `beginTimeSync()` do
  nothing, or the Synced branch's next resync would find the link down and
  rejoin. On wake a Synced clock stays Synced and just rejoins (no NTP query);
  anything else goes back to Idle with no attempt on record, so it joins at
  once. **A join the router refuses is asked for again** (`hal/JoinAgain.h`,
  pure): the core does not, after "authentication failed", and a console back
  from sleep or a card game was then off the network until the next resync.
  The update check needs the link, so it simply waits for it.

**Deep sleep is the one step further, and only where a platform can take
it.** `Board::deepSleepEnabled()` (off by default, global, RAM-mirrored) asks
`BrainoApp::tickDeepSleep()` to suspend the whole device once the panel has
been asleep `SystemSuspend::AFTER_ASLEEP_MS` (15 minutes).
`src/hal/SystemSuspend.h` is the interface, one `.cpp` per platform like
`PowerProbe`: the ESP32 boards answer `supported() == false`, because nothing
on them can wake an ESP32 from deep sleep, so Settings does not draw the row
and the console refuses `set deep_sleep`; the RG40XXV suspends to RAM and its
power button wakes it (`host/src/HostSuspend.cpp`). The runtime decides when,
the platform how, and it may decline -- on the charger, say -- in which case
the runtime asks again a minute later. A wake from suspend is an ordinary
`wakeFromSleep()`, so the lock screen and the admin rule apply unchanged. It is
a Power-tab control like any other, so the Settings admin gate covers it.

`View::Locked` sits between both idle views and the screen underneath, and is
gated on `Board::wakeLockEnabled()` (default on, RAM-mirrored, global like
every device setting). It is an **accidental-touch guard, not access control**:
it is disjoint from the admin PIN, neither granting nor revoking admin, and
`resumeUnderlyingScreen()` -- the single tail shared by `exitScreenSaver()`,
`wakeFromSleep()` and the unlock -- returns to exactly the screen and
orientation that were up before. It used to return the *profile* too; going
idle now ends an admin session, which is the entry paths' doing rather than
this one's -- see the invariant below. Three things about it are load-bearing:

- **The press that got you here is swallowed.** `enterLock()` calls
  `touchSwallow_.change()`, so a press held through a bag can never complete
  the gesture however long it lasts.
- **Text on this screen is measured against the live panel, never trusted.**
  Two different things chop a line and they look different on the device:
  `Ui::fitted()` truncates and ends in a `.`, while TFT_eSPI drops characters
  outright once x reaches the viewport's right edge (`drawChar`: `if (xd >=
  _vpW) return`) -- no mark, cut mid-word. **`tools/gen_screens.py` cannot
  reproduce either**: PIL has its own font metrics and clips nothing, so a
  mock-up showing a sentence whole is not evidence that the panel does. The
  footer therefore picks the longest wording that measures whole and
  `drawSentence()` wraps and clamps it, and `renderLock()` resets the viewport
  because this screen owns the panel and must not inherit anybody's clip.
- **The hold tolerates dropouts.** Resistive contact falls below
  `TOUCH_PRESSURE_THRESHOLD` mid-press as a matter of course, so gaps up to
  `LOCK_CONTACT_GRACE_MS` (150ms) do not restart the timer.
- **The stack is the mark, the clock, "Locked", the button, the footer --
  evenly spaced, and measured against 240px.** `lockLayout()` states it top
  down: the gap above the mark and every gap between those five is the same,
  the hint stays under "Locked" and the bar under the button, and the footer
  keeps 8px from the bottom. **The clock is sized from the mark, never the
  other way round**: the mark is the largest that leaves gaps of at least 6
  -- the whole badge on a tall panel, the mid-size one on the 2.8- and 4-inch
  boards, the wordmark only where neither fits -- and the clock is then no
  wider than twice the mark and never under 150px.
  A six-card clock is several times a mark's area at the same height, which
  is why height alone let it dwarf the brand. The savers follow the same
  rule (`Savers.cpp`, `layoutStill()`). The battery badge is repainted
  whenever its reading or the charger changes, not only with the screen. The clock, the mark and the battery badge
  answer what a person finding a locked device wants to know without
  touching it. Nothing drifts: the saver moves
  its wordmark because it is up for hours, this screen for
  `LOCK_TIMEOUT_MS`, so the header is painted once inside the
  `lockFullPaint_` branch and the progress bar stays the only thing
  repainted per frame. The whole stack hangs off `lockButtonRect()`, whose
  offset below centre went from +12 to +25 to clear the new hairline;
  landscape is the tight case and every gap is stated in the comment there.
  The battery badge is placed off `Ui::batteryBadgeWidth()` rather than a
  constant -- same rule as the launcher header -- because it is absent on a
  board with no battery sense. **It belongs top right, level with the middle of the
  mark**, and it spent a release in the bottom corner instead on the
  reasoning that a status badge should not compete with the brand. The
  measurement disagrees: the footer is drawn centred across the full width
  and `lockFooterText()` deliberately picks the widest wording that measures
  whole, so a badge at the right-hand end of that row is in the footer's
  way. Up beside the mark there is nothing to hit -- the badge is 50px wide
  and centred, and 240px portrait is the tight case and still clears it by
  about 39px. It is centred on the mark's own height rather than a typed-in
  y, so it cannot drift if the logo size changes.
- **`Locked` is excluded from the idle-timeout block** alongside `ScreenSaver`
  and `Asleep`; it runs its own `LOCK_TIMEOUT_MS` and hands back to sleep (or
  to the saver under `SaverOnly`). Leaving it in that block re-arms the saver
  timer against an idle time that is already past. It does not hand back while
  a room plays a group game drawn over it (`IdleClock::playing()`): the game
  takes every press, so nobody could hold the button.

`BrainoApp::lockAndSleepNow()` is the deliberate way in -- the Lock button --
and it is the same guard, not a second one: it sleeps through the ordinary
`enterSleep()`, leaves `activeGame_` alone and comes back through
`resumeUnderlyingScreen()`. Two things go with it:

- **`lockOnWake_` overrides the setting, one time.** Both wake paths gate on
  `wakeLockEnabled() || lockOnWake_`, so pressing Lock produces the lock screen
  even for an owner who has switched Hold to unlock off -- that press *is* the
  request. `resumeUnderlyingScreen()` clears it, because that is already the
  one place that decides the lock is over.
- **The Lock tap is consumed by the runtime, above the active screen**, beside
  the Home and gear routing and for the same reason: a tap delivered to the
  screen as well would press whatever sat under the padlock, and the user would
  find it done when they unlocked. Its slot comes from
  `LauncherLayout::topBarLockRect()` (top bar) or `LauncherLayout::lockRect()`
  (the launcher, which draws no top bar), and both the glyph and the hit test
  read those same helpers. **Any other screen without a top bar overrides
  `Game::headerControls()`** and draws the padlock and speaker itself: the
  player picker does, at `LauncherLayout::pickerLockRect()` /
  `pickerSpeakerRect()`, and the first-time setup, at `setupLockRect()` /
  `setupSpeakerRect()` -- in `LauncherLayout` because the host finds the pair
  for its Lock and Mute keys there (`placeIcons()` in `host/src/HostTft.cpp`).
  Before it, the picker had no padlock and the runtime
  still took taps at the top bar's slot -- the middle of the Braino! mark, an
  invisible Lock with no visible one. An empty rect means "none just now", and
  the runtime then takes nothing there; the picker's menu, rename, games list
  and PIN pad return one.
- **The top bar has no spare pixels, and Lock was paid for.** Home narrowed
  from 42px to 32px and the title's start moved from 48 to 62, costing the
  title 14px. The right-hand cluster is measured, not padded, and cannot give;
  check the longest screen title ("Finger Counting") before spending any more.
- **The BOOT key is Home, and it is a shortcut rather than a route.** It is
  consumed in the runtime above the active screen's `update()`, beside the
  Home, gear and Lock routing and for the same reason. Three deliberate holes
  in it: the launcher does not consume it (you are already home, and taking
  the frame would drop a simultaneous touch), the lock screen ignores it
  entirely (a key pressed through the side of a bag is the accident that
  screen exists to catch), and `View::Asleep` and the saver treat it exactly
  as a touch. With a notice up it is Home as ever, because a notice covers
  nothing; only over the strip along the bottom, which no screen has today,
  does it put the notice away instead. It counts as activity, or the saver would arrive a moment after
  you pressed Home. **Nothing may become reachable only through it** --
  `BOARD.hasBootButton()` can be false and the console has to remain complete.
  It fires on the press edge, which is what a hold gesture would have to
  change first; see `src/hal/BoardButton.cpp`.
- **On a board with keys, a d-pad selector reaches every control on every
  screen -- the RG40XX V's, shared rather than copied.** The firmware has
  no idea what a selected control is: every screen takes one touch point,
  so pressing is an ordinary touch at the control's middle and no screen
  changed for it. Four pieces, two of them dev's own and now in `src/`:
  `ui/FocusMath.h` (where the selector goes next: within a cone, and for
  up and down then the nearest control wholly that way, so a lone control at
  the end of a wide row is never stranded) and `hal/ControlJobs.h`
  (which control does which job, given the controls a console has); the
  Linux host's `HostFocus.h` and `HostControls.h` are one-line forwarders
  to them, so the two consoles cannot come to disagree. The firmware's own
  half is `ui/FocusRecorder.cpp`, which finds the controls as
  `Ui::TftRenderer` draws them -- a fill and an outline of one rectangle,
  the host shim's rule -- plus the tabs, Prev/Next and list scroll bars the
  three helpers that draw them report; and `engine/AppRuntimeSelector.cpp`,
  which moves, presses and draws. The header's Home, padlock, speaker, gear
  and the launcher's player name are the runtime's own rects, not recorded.
  The board reports what is HELD (`Board::pollControls()`, `HeldControls`,
  directions already turned for the rotation); the selector works out
  presses and repeats. Jobs on the Attaky Core with its gamepad:
  `move=dpad press=a home=b page-back=l1 page-on=r1 tab=menu lock=r2
  mute=l2 restart=select+start`, logged at boot as `[controls] jobs:`; a
  short press of the power key is Lock as before, and without the gamepad
  the Core's centre key is A. Three things are load-bearing:
  - **The ring never asks for a repaint.** This panel cannot be read back,
    so the ring is drawn where its colours are known and taken off by
    painting them back: inside a control (its outline and the row inside
    it in the ring's colour, and a keyline on the row inside that -- three
    rows whose colours are all recorded, a button's bevel included; a
    control under 14px, a letter of the launcher's rail, has the outline and
    the keyline alone, `RingColour::rows()`, so its letter is never touched), as a
    bar inside a tab's foot, round a header glyph in the gap the header
    leaves (`Focus::Ring`). The first version
    erased a header ring with `requestChromeRender()`, and on the launcher
    that is a quarter of the panel: every move off a badge flashed the
    screen. Erasing happens only where the control is still drawn exactly
    as recorded (`Focus::stillDrawn()`); anywhere else the screen has
    already painted over the ring.
  - **A selection belongs to one screen.** It is never carried over:
    carried, the ring landed on whatever was nearest the last screen's
    control. A screen is told from the next by the runtime's count of its
    changes of screen (`Ui::screenEpoch()`), never by its title: a game's
    opening card has the game's title, and the Linux host's selector, which
    went by the title, carried the card's ring into the game -- in Number
    Line, whose frog hops before any answer is drawn, onto the header's
    phone. After a finger, a new screen starts with none and the next
    press brings it up, on the control that goes on. **After a key, it is
    already there** (issue 157): a screen names that control as it draws it,
    with `Ui::setNextStop()` (`src/ui/Stops.h`, cleared on every change of
    screen) -- the setup's Next, or what lights a dimmed one, or Skip
    while nothing can, the PIN pad's first key and then OK, the player who
    is up in the picker, and on the launcher the game just left, on the
    page Home shows and no other; in a game whose first control changes
    what is kept, what plays it (issue 176) -- the first answer of Flags,
    State Flags, State Maps, US States and Calendar, not Level or Days;
    Tic-Tac-Toe's first square, not Reset; Mancala's first pit, not New;
    the dot Trace, Cursive and Likho aim at, not a set's tab -- and a screen that
    names nothing starts on its first control below the header and the
    tabs. A game names it through the renderer it draws with
    (`Ui::setNextStop(tft, rect)`), which says where its canvas puts the
    rect on the panel. Never name a control that cannot be undone
    (Remove, Reset device, End game, Leave setup); name the safe
    answer. A change of the named control is a new
    placement, so a step of the setup moves the ring to the next step's
    Next; one still waited for never takes back an arrow the player has
    pressed (issue 368); OK held down is never carried into it, because the ring is placed
    only once the key is let go. **When it is placed is one rule for both
    consoles** (issue 302, `src/ui/StopPlacement.h`, pure): another screen,
    or the screen naming another control, places it; the saver, sleep and
    the lock screen are neither, and it is where it was after them -- unless
    that was the header, whose padlock would lock the console again. Every
    menu, lobby, result and pause card names its control: Settings the first
    setting of a tab, a screen come back to the button that opened the one
    just left (`SettingsApp::cameFrom()`), a result Play again or New game,
    a pause Keep waiting. A screen that moves between phases names it once
    a phase with `Ui::placeNextStop()`, never on a repaint, which would pull
    the ring back. `check_ring_after_changes()` in `tools/walk_test.py`
    walks them.
  - **Its colour is measured against what it sits on and beside**, by
    WCAG contrast, never one fixed accent (`src/ui/RingColour.h`): on a
    control, 3:1 against the ground outside it and 1.5:1 against the
    outline it replaces, with a keyline of the theme's bg or text inside
    it 3:1 from the ring, and the ring or the keyline 3:1 from the fill --
    so a tile's icon drawn in the ring's own colour cannot pass for part
    of it; on a header glyph, 3:1 against the header's ground
    (`Ui::bar()`, `Ui::surface()`) and 1.5:1 against the glyph it frames.
    A theme hue that clears 4.5:1 is taken first, then any theme colour,
    then a theme hue lightened or darkened in quarters; the ring was
    distance-in-RGB from the fill and outline alone, and on the Attaky
    Core's small panel it came out the colour of the padlock it framed.
    `test/host/ring_colour_test.cpp` holds every theme in `Ui.cpp` to
    those floors on every tile fill, button, card, header and tab, and
    `python tools/gen_screens.py --rings` draws them all on one sheet
    (`docs/theme-sheets/selector-rings.png`) -- look at it after touching
    a palette.
  **In a game showing four answers in two columns and two rows, the
  gamepad's four round keys answer them**, each the one in its own
  corner, and each answer wears its key's symbol
  (`GamepadProfile::faceLayout` / `faceShapes`; `Focus::answerGrid()`
  finds the four as drawn, so no quiz changed). Only while
  `Modules::allows(NavKeys)` says the gamepad was found at boot: the
  symbols are a promise about keys that are physically there.
  A real finger puts the selector away. **Every board is drawn as stops**:
  each square of Chess, Go, Backgammon, Ludo, Sea Battle, Mosaic, Mirabble, Tic-Tac-Toe,
  Whack A Mole, Maze, Microku, the Elements table and Piano's keys is a
  fill and an outline of one rectangle in the colours already there, and
  the tracing games put one on the next dot (`src/games/CLAUDE.md` has the
  rule). Where something is drawn over a stop -- a piece, a token, a
  grid line, a symbol -- painting its fill back would notch it, so that
  game's `Game::repaintUnderRing()` redraws the square when the ring
  leaves it. `Focus::MAX_TARGETS` is 160 for the 118-square Elements
  table. A new board does both. Everything is behind
  `GUME_HAS_NAV_KEYS`, so the boards without keys carry none of it -- see
  the next invariant. **Nothing may become reachable only by key**,
  exactly as with BOOT, and every job is also a control on the screen.
  Directions are seen right at the landscape rotation; the sign to change
  if portrait is wrong is in `src/hal/BoardKeys.cpp`.
- **Some boards carry code no other board does, and it compiles only into
  their image.** Today that is the Attaky Core: the I2C expander and its LED,
  the power key, the clip-on keyboard and gamepad, the module table and the
  Expand-slot probe. The five board-header macros, the rules each part keeps
  and how the absence is measured (`nm` on every other image, which
  `tools/check_platforms.py --elf` does) are in
  [src/hal/CLAUDE.md](src/hal/CLAUDE.md#the-attaky-core-standing-rules).

| Layer | Where | Responsibility |
|---|---|---|
| `Game` / `AppGame` / `GameHost` | `src/engine/Game.h` | Screen lifecycle plus the split between ordinary app context and privileged system host |
| `Board` | `src/hal/Board.h` / `BoardAccess.h` | Hardware aggregate plus narrow display/touch/storage/power/network/feedback facades |
| `Ui::Renderer` | `src/ui/Renderer.h` / `TftRenderer.h` | Driver-free RGB565 drawing interface plus the firmware TFT adapter |
| `Ui` | `src/ui/Ui.h` | Stateless themed drawing helpers; owns the colour palette |
| GameCatalog | src/engine/GameCatalog.h | Derived compatibility view over playable-game metadata |
| AppRegistry | src/engine/AppRegistry.h | Single source of truth for launchable apps and instance bindings |
| `Sound` / `BoardAudio` | `src/hal/Sound.h` / `BoardAudioCues.cpp` / `AudioSynth.cpp` / `BoardAudio.cpp` / `BoardAudioBackend.cpp` | The console's sound vocabulary, the synthesiser that generates every one of them a sample at a time, and the codec/I2S/DAC hardware under it |
| `PowerMonitor` / `PowerProbe` / `PowerLedger` | `src/hal/Power*.h` | The battery drain diagnostic: one recorder and one analysis on every platform, over one small interface each platform implements |
| `Watchdog` | `src/hal/Watchdog.h` | Background supervisor: reboots a hung loop, logs stalls and heap, keeps a crash breadcrumb |
| `BleBeacon` | `src/hal/BleBeacon.h` | Opt-in non-connectable BLE presence beacon. Owns the one authoritative advertisement payload, and its inverse `decode()` |
| `BleScan` | `src/hal/BleScanner.h` | Passive observer for other Braino beacons. Radio only -- no opinion about scores |
| `NearbyPlay` | `src/engine/NearbyPlay.h` | Nearby play policy: peer scores, notices, the sharing switch, and the two-player session service |

### Invariants worth knowing before editing

- **The board is described in two files and nowhere else.** `include/boards/<id>.h` holds the whole board -- pins, rotations, the battery divider, which peripherals exist; the `[board_<id>]` section in `platformio.ini` holds only what TFT_eSPI must be told at compile time. **No file under `src/` may name a GPIO number, a panel size or a divider ratio.** If you need one, read it off `BOARD`; if `BOARD` does not have it, add the field to `include/BoardProfile.h` and fill it in for every existing board in the same commit. `tools/check_boards.py` enforces the completeness, and `BoardConfig.h` static_asserts the overlap with TFT_eSPI. See `docs/PORTING.md`.
- **Some boards cannot be supported, and that is a compile error, not a degradation.** Braino needs a panel of at least `GAME_CANVAS_WIDTH`x`GAME_CANVAS_HEIGHT` in landscape, a touch controller, the backlight on a GPIO, and 4 MB of flash. `BoardConfig.h` static_asserts each with a message naming what is missing. Optional hardware -- SD slot, RGB LED, speaker, battery sense -- is `PIN_NONE` plus a `has...()` guard, and the firmware does without it. **Do not blur the two:** turning a requirement into a quiet degradation ships a board that flashes and then cannot be read or pressed.
- **A supported board must be flashable from the web installer.** `tools/gen_site.py` derives the picker's board list from the `[board_*]` sections rather than a hand-kept list, and refuses to generate until a new board has a `BOARD_DETAILS` label, an offered environment and a CI build behind it. `tools/check_boards.py` reports the same gaps without a build. "Supported" means someone who owns the board can flash it from the page, not that it builds here. The one exception is a board whose images are all `custom_env_kind = experimental`: it keeps its label and offered environment so publishing is one word, and `gen_site.py` skips it. Today no board is experimental.
- **`SCREEN_WIDTH` / `SCREEN_HEIGHT` are derived, not stated.** They come out of `BOARD.screenWidth()` / `screenHeight()`, which rotate the panel's native size by the profile's landscape rotation. Do not reintroduce a literal 320 or 240 next to them; a board that states its size twice will eventually state it two different ways.
- **Which way up the screen sits is decided in one function, from two facts with two owners -- and a third that overrules them.** `BrainoApp::effectiveRotation()` takes the board profile's landscape or portrait rotation -- a fact about where the USB socket is -- and adds half a turn when `Board::screenFlipped()` is set, which is a fact about the enclosure the board was put in and therefore the owner's to state, not the profile's. Every caller goes through it (launch, home, the saver, resume), so no screen calls `setRotation()` and a new caller cannot forget the flip. A screen or console command that changes either setting calls `applyOrientation()`, which turns the screen that is up only when its rotation actually changed -- Settings is always landscape, so choosing Portrait from it must not repaint anything. The flip turns games as well as menus; the layout still turns only the menus. Settings shows the two as ONE four-position control and stores them as two, because the layout is what the launcher and every `followsLayout` screen already read. **Rotations 1 and 2 were never reached by the product before this**, so a new board has to be checked for drawing and touch in all four positions, not two. The touch calibration wizard is the one thing that still draws in a fixed rotation of its own. **A screen that cannot turn is landscape and unflipped, whatever is stored** (issue 62): where `ScreenTurns::possible()` is false -- a television, the Raspberry Pi's only screen -- `Board::layoutMode()` answers Horizontal and `screenFlipped()` false, as they answer the pose while Auto decides, and `effectiveRotation()` sets the profile's landscape rotation. The rule is `src/hal/ScreenOrientation.h` (`seen()`, `rotation()`; pure, `test/host/screen_orientation_test.cpp`). Nothing stored is written for it: a Pi that kept Portrait or a flip from before its Settings lost the control is drawn landscape with its stored choice untouched, so a profile that one day says the screen can turn finds it where it was left. Read the stored values only through `Board::storedPortrait()` / `storedFlipped()`, which are private; anything that shows or acts on the orientation reads `layoutMode()` and `screenFlipped()`.
- **Every screen is a `Game`.** Launcher, Settings, Wi-Fi, Profiles, Scores, System Info, About, Nearby and Expansions, and the runtime's own Carry on?, splash, setup, search and Compatibility screens, are all `Game` subclasses with the same `begin`/`update`/`render`/`end` lifecycle.
- **`end()` is called on every screen change** via `BrainoApp::leaveActiveGame()`, before the next screen's `begin()`. Add new transitions through that funnel, not by assigning `activeGame_` directly. Override `end()` for anything a screen holds that outlives a frame: the board games save there, and a card game gives its interpreter's task and stack back (`WasmApp::end()`).
- **Every game opens on a splash, and it is the runtime's, made of the game's metadata.** A tile press on a playable game (`BrainoApp::openApp()`, which the d-pad's selector also reaches) shows `SplashScreen` -- the launcher icon twice its tile size on that tile's colour, the title, the subtitle, a bar filling for `SplashScreen::SHOW_MS` (1.5s), the game's own version beside the hint, and a footer of the small wordmark with a drawn trade mark sign and a drawn copyright sign before the holder's name (`BRAINO_COPYRIGHT_SHORT`, read, never retyped) -- with the game's title in the top bar and its canvas and rotation, then goes on exactly as the press always did: Carry on? for a kept game, straight back, or `begin()` (`proceedInto()`). A press starts it at once; with keys that is OK, because the icon's tile is the card's one stop for the d-pad and is named as the next one (issue 179) -- with no stop of its own the ring was on the header's first control, and OK opened Settings or went Home. Nothing else shows it: coming back from the lock screen, the saver or sleep is not opening a game, and nor is Join, which has just asked its own question. **The trade mark sign is on Braino! and never on a game's name**: most of the names are words anyone may use for a game, and a sign beside them would claim what the project does not own. **No game draws its own splash**, so a new game cannot forget one; what it can get wrong is its metadata, which `check_catalog.py` checks and step 5b of the checklist below has looked at.
- **Leaving a game does not lose it, and that is the runtime's doing, not forty games'.** Home is one press, on a key beside the one that answers, and players pressed it by mistake and lost their game. Every screen is a static instance, so the game was still in memory: it was `begin()`, run again on the way back in, that threw it away. So `leaveActiveGame()` asks the game `keepsGame()` before `end()`, and the next `launch()` of it by the same player calls `resume()` INSTEAD of `begin()` (`AppRuntimeKeep.cpp`). Three answers: **Ask** -- the default, a game with a round, a score or a puzzle in it, and the runtime asks *Carry on? / New game* first on its own screen (`CarryOnScreen`), because leaving and coming back used to be how a player started again and for most games it is the only way there is; **Quietly** -- straight back, for a screen that holds a place rather than a game (the letter being traced, the tab that was open) and for a game with its own way to end one, which is most board games (Mosaic on one console and Tic-Tac-Toe ask); **No** -- a result screen, a menu, a tool. Five things are load-bearing:
  - **Kept until another game is opened, and never across a change of player.** The games share one arena (see the memory rule), so only the last game left is still built: opening a different one builds it in its place, and `gameFor()` forgets the one replaced. The table is RAM, tagged with the player and with `Board::playersEpoch()`, which counts removals -- removing a player moves the ones after down a slot, and a slot number alone would hand the game to whoever sits there now. Another player opening the game gets `begin()`, and that ends the kept one too.
  - **A game opened and left untouched is never kept.** The runtime requires a press since `begin()` (`pressedInGame_`), so a game does not have to test for it.
  - **`resume()` is also what a game gets after the screen saver, sleep and the lock screen**, with how long it was not being updated. A game with a deadline or a stopwatch moves it on (`Game::movedOn()`), so time away is not counted: before this a countdown ran out behind a dark panel. So `resume()` has to be right when nothing was lost at all, and harmless on a result screen.
  - **Quietly is only for a state the player can get out of.** A game that comes straight back with no question and no control of its own to start over is a game the player is shut in until another is opened or the console is switched off. If a state has no such control, the answer is Ask.
  - **The question is the runtime's screen, drawn as the game it stands in front of** -- that game's title in the top bar, its canvas and its rotation -- and neither `begin()` nor `resume()` runs until it is answered. The rotation is the game's own `playsInPortrait()`, which the runtime asks (`BrainoApp::playsUpright()`) and passes to the screen, as the splash passes it on; without it the question lay on its side in front of every game played upright. A game the arena does not hold is built to be asked only when that ends no kept game (`KeptGames::Table::keepsAnother()`); otherwise an invitation in front of it is asked lying down. Leaving it by Home answers nothing and the game goes on waiting.
- **A quiz that teaches is a course, and its level is the player's, not the visit's.** `src/engine/Course.h` is two pieces, pure C++ and host-tested (`test/host/course_test.cpp`). `Course::Ladder` is a player's level in one game: a meter a right answer pushes up by one and a miss pulls down by two, a step up at +6 and down at -6, so two right in three holds a player where they are; the meter starts again every visit and only the level is kept. `Course::QuestionDeck` deals every item of a level once per pass in a new order each pass, holds back the last eighth so the end of a pass cannot be counted down to, and brings a missed item back after `RETRY_AFTER` (three) others. Math, Multiplication, Pencil Math, Counting, Shape Arith, Fingers, Time, Number Line, Calendar, Color Mix, Shapes, Odd One Out, Money, Fractions, Percent, Roman, Sorting, Memory, Cinnamon, Flags, State Flags, State Maps, US States, Space, Spanish, Botany, Human Body, Body Systems, Animals, GRE Words, Elements, Circuits, Word Search, Crossword, Trace, Cursive and Likho are built on them, each over a pure `...Course.h` of levels, questions and wrong options with a host test of its own. Five things are load-bearing:
  - **The level comes from `AppContext::courseLevel()` and goes back through `setCourseLevel()`, never from the score.** All three worked it out of the visit (`1 + score / 5`), so every visit began at level 1 and no level could ever fall. Read it in `begin()` and nowhere else -- `resume()` carries on with the ladder it has -- and store only when `Ladder::answer()` returns Up or Down. That pair is what makes the console's `level` command honest: a level set while the game is open or kept is the one its next `begin()` reads (`applies="next visit"`), and nothing overwrites it on the way out -- only a level move in the game still open, which stores that game's own level over it. New game on the *Carry on?* question starts the score again and keeps the level.
  - **One blob per player holds every game's level** (`AppRuntimeKeep.cpp`): `COURSE_SLOTS` entries of a two-byte key and a level byte, because a stored number per game would be two hundred NVS entries of the five hundred there are, against ten per player. The key is an FNV-1a hash of the game's id with the track in its top `COURSE_TRACK_BITS`, never the launcher index -- a game inserted in the list would slide every later game's level onto its neighbour -- and `tools/check_catalog.py` refuses two ids with one key. The runtime reads the blob once per change of player, so `courseLevel()` is a RAM read. Guest's level is held in memory until another player takes the console, and dropped like every other Guest write.
  - **Only the first try at a question moves the ladder.** These screens have no second try; a game that offers one calls `answer()` for the first press only, or guessing all four buttons would climb.
  - **The deck is for a level that can be numbered, `RecentQuestions` for one that cannot.** Up to 256 items, `QuestionDeck` guarantees coverage. A level of hundreds or millions of questions -- Math from level 6 -- draws at random and draws again while the question is among the last ten. Call `deck_.missed(item)` BEFORE the ladder moves: a step resets the deck, and an item number belongs to the level that dealt it.
  - **Up is announced and down is not.** A step up plays `Sound::LevelUp` with a green `pulseRgb()` in place of `beepOk()` -- a tick armed first is cut off by the flourish -- and the new level's name stands over its first question. A step down says nothing at all; the questions get easier, and that is the whole of it.
- **Never sample the battery on the render path.** A task samples it every `Board::BATTERY_SAMPLE_MS` (2s) and publishes a snapshot; `Board::readBatteryTelemetry()` and every accessor only read that snapshot. Each accessor used to run its own blocking 10ms conversion, and a top bar calls two of them; a 2s cache after that only moved the cost onto whichever frame found it expired. See `src/hal/CLAUDE.md`.
- **Ordinary games should not receive the full board anymore.** Use `AppGame` + `AppContext` for catalog games; that surface is limited to `Ui::Renderer` drawing, content, scoped persistence, feedback and basic navigation. The only screens still on `GameHost&` are Launcher, Settings, Wi-Fi, Profiles, Scores, About, System Info, Nearby and Expansions, and the runtime's own Carry on?, splash, setup, search and Compatibility screens, and system screens must guard privileged actions with `requireCapability()`.
- **Profile scoping is automatic and invisible to games.** `Board::scopedKey()` is **private**; it prefixes `p{N}_` and translates plain game keys into compact app-scoped leaves inside `getScore` / `setScore` / `saveBestScore` / `worstScore` / `loadBlob` / `saveBlob`. `BoardStorage.cpp` owns the schema-versioned migrator from the older key format; `BoardStorageMaintenance.cpp` owns NVS usage telemetry and profile deletion: removing a player clears that slot's `pN_` keys, shifts later slots down with their own persisted data, and clears the old last slot; where the storage takes no change it removes nobody and answers false, before any player's file has gone. Just call the storage API with a plain key and per-profile behaviour comes for free. Guest (`GUEST_INDEX == 5`) silently **drops all writes** — that is what makes it a guest rather than a sixth player. The one exception is the state of a game being played against another console, which is the console's and not a player's (`saveConsoleBlob()`, see below); the card games the administrator approved, with their files' hashes, are kept there too.
- **Device settings are global, not per-profile**: theme, language, layout, screen flip, brightness,
  sound on/off, volume, the set of sounds (not on the ESP32 boards), Wi-Fi credentials, NTP, NTP resync interval, timezone,
  deep sleep, keeping a tablet on Braino, the launcher's letters, whether
  the games this console cannot play are dimmed or hidden.
  Sound belongs on that list for a reason worth stating: the speaker belongs to
  whoever is in the room, and a console that came back loud because a different
  player picked it up is a poor thing to hand a young player in a quiet house. Per-profile: scores, mastery blobs, game visibility, course levels.
- **A screen's words go through `Lang::tr()`, at the moment they are drawn.**
  The screens come in six languages; English is the source's, and a
  string with no translation comes out in English (`src/ui/Lang.h`,
  [docs/LANGUAGES.md](docs/LANGUAGES.md)). `tools/gen_lang.py` writes two
  sets of tables from the same `.po` files: the boards' (`src/ui/Lang*.cpp`,
  the system screens only, for flash) and Linux and Android's
  (`host/src/HostLang*.cpp`, every game as well), which the host build
  compiles in place of the boards' -- so a game is translated there and
  English on a board, with no `#if`. A host-tested header takes the
  translation as `Lang::Words tr = Lang::asIs`. Four rules:
  - **Keep English, draw the translation.** A buffer, a table or a member
    holds the English and `tr()` is called as it is drawn. What `tr()`
    returns is encoded for the language that is current, so a translated
    string kept past a change of language draws as noise.
  - **Never cut text at a byte count.** A letter may be two bytes and a Hindi
    vowel sign belongs to the letter before it: `LangText::copy()` and
    `Ui::shortenInto()` end between characters, `strlcpy()` and
    `String::remove()` do not.
  - **Never `tr()` what a player typed, a network's name, a game id, a log
    line or a console reply.** The serial console speaks English to every
    tool.
  - **Change it through both setters** -- `Board::setLanguage()` and
    `Lang::setCurrent()` -- and nothing else: the runtime sees the change and
    repaints whatever is up (`BrainoApp::tickLanguage()`).

  After changing a string: `python3 tools/gen_lang.py --sync`, translate the
  new entries, `python3 tools/gen_lang.py` (Linux or WSL), then
  `python tools/check_lang.py`.
- **The theme and the saver are the console's, and a player may have their
  own.** The setup and Settings choose the console's; the administrator gives
  a player another in Profiles -> pencil -> *Theme and saver*, in the
  first-time setup's Players step (a Theme button above Rename), or with the
  console's `look`, and the player has no control for it. One `p<N>_look` U16 per
  player, absent meaning "the console's" (`src/hal/PlayerLook.h`, pure,
  `test/host/player_look_test.cpp`), so it moves and clears with the player's
  other keys. **The administrator and Guest have no look of their own**: they
  see the console's, so the console's own setting is always what an
  administrator is looking at when changing it. `Board::activeThemeMode()` /
  `activeSaverStyle()` answer for the active player from a RAM mirror reset
  wherever the visibility mirror is. **The screen that asks for a profile is
  the console's**, whoever played last: they are still the active player while
  it is up, so `BrainoApp::applyPlayerLook()`, the one place that decides the
  theme on the panel, asks `ProfileApp::theme()` there -- the console's, or
  the one being picked while the administrator is on *Theme and saver* -- and
  a saver that starts over it is the console's too. It runs as a screen is
  left, so a change of player is in the new theme before the next screen's
  full paint, once the next has begun, and as idle ends an administrator's
  session.
- **The admin PIN gates every route to admin powers**: switching to the admin
  profile, the picker's first pencil or Add Player of a visit (see the next
  rule), Settings' *Set up again* as it opens (`SetupFlow::asksPinToSetUpAgain()`,
  0000 too; Close there goes back to Settings), *Change admin PIN*, which
  asks the present PIN before the new one twice (`PinTask::Current`),
  *Reset device*, whose *Tap to ERASE* asks it before anything is erased
  (`PinTask::Erase`), and
  the serial console's `unlock` (see "The serial console"). One profile is admin
  (`Board::adminProfileIndex()`, one `uint16_t` PIN beside it in NVS). Add
  another way to become admin and it needs the same gate. It is asked **every
  time**, including when already admin: being admin is not evidence about who
  is holding the device, which is the whole threat model. The console's
  unlock is the one that lasts beyond a single action -- a batch of commands,
  expiring two minutes after the last one -- because a script configuring a
  bench is one decision, not twenty; `lock` ends it and the tool always sends
  it.
- **Changing a player is the administrator's alone, and asks the PIN once a
  visit** (the owner's decision of 2026-12-24, issue 188; it replaced
  "renaming is not admin-only"). The picker's pencils and Add Player are
  drawn, pressed and stopped on by the d-pad only in the administrator's
  session; for a player or Guest there are the bubbles alone. There the first
  pencil or Add Player asks for the PIN, and one right PIN is good for that
  visit to the screen: `begin()`, `resume()`, `end()` and choosing a player
  forget it. **Every change asks again by itself** -- rename and add, a
  game's tick, Remove, Theme and saver, and any phase past the picker --
  through `ProfileApp::editAllowed()` over `src/games/PickerEdit.h` (pure,
  `test/host/picker_edit_test.cpp`, which also reads those doors in the
  source). The gate is the *actor* and this visit's PIN, never the profile
  being edited, and never `isAdminProfile(activeProfile())` alone: the
  administrator left on the picker was everybody's way in. A new change to a
  player from this screen goes through `editAllowed()`. The setup's Players
  step and the PIN-gated console are their own doors and stay as they are.
- **Which games a player sees is keyed by the game's id, never by its tile.**
  One blob per player, `p<N>_gvis`, of `GameVisibility::SLOTS` (64) two-byte
  entries: the 14-bit key of the id -- the same FNV-1a fold the course levels
  use, so `check_catalog.py`'s collision check covers both -- and a shown bit;
  a game with no entry is at its default (`src/hal/GameVisibility.h`, tested
  by `test/host/game_visibility_test.cpp`). It was one bool per launcher index
  in a 32-bit RAM mask, so the last eight of forty games could not be hidden,
  and inserting a game slid every later player's setting onto its neighbour.
  `Board` takes a `GameVisibility::Key`, a type of its own, so a caller still
  passing an index does not compile. The old keys are folded in once, by
  storage schema 3: `Board::migrateGameVisibility()`, called by the runtime
  right after `begin()` with each index's key, because the board cannot know
  the catalogue. **Renaming a game's id resets its visibility for every
  player**, as it resets their level in it.
- **Settings, Wi-Fi, System Info and Progress are the admin's alone.** They carry
  `APP_CAP_ADMIN_ONLY`, and `AppDefinition::availableTo()` is the one rule
  that reads it. For anyone but the admin they have no launcher tile; the gear
  is neither drawn nor pressable in the launcher header, the top bar or the
  d-pad selector (`Ui::settingsShown()`, a question the runtime registers at
  boot so it is asked live as each header draws, never a frame stale after a
  profile switch); and `BrainoApp::launch()` refuses them by any other route.
  Waking from an idle that ended an admin session goes Home rather than back
  into one of them (`resumeUnderlyingScreen()`). **Add a way into an
  admin-only app and it must come through `launch()`** -- that is what holds
  if the tile and the gear were the only things hidden. Profiles stays open to
  everyone: it is the way to become admin. `SettingsApp::update()` still
  returns early for a non-admin, a second lock behind the first; a control
  added below that return is covered by it automatically.
- **Progress reads a record no game writes.** `Course::Ladder::answer()` and a
  strategy game's ending leave one note a frame (`engine/Heard.h`), and
  `BrainoApp::noteProgress()` adds it to the player's file for that subject
  (`engine/PlayRecord.h`: weeks of counts, never a question or an answer;
  pure). It is written when a game is left, on going idle, and in a pause after
  twenty answers (`PlayRecord::Pause`), never on the frame of an answer, and Guest
  has none. So a course needs no line of its own; a game with an ending says
  `Heard::finished()` once, where it ends, with Won or Lost only against the
  computer; a game that asks another game's question says
  `Heard::answerOf()` first. What the screen says is `engine/PlayInsight.h`,
  pure too: every suggestion is one of its rules, in its order, over what
  `engine/PlayTable.h` says each level teaches, and a rule or a row changed is
  a test changed (**a course that gains a level gains it in that table**). **Nothing else may read the record**
  (`check_privacy.py`): not the console, the phones, the beacon or a log, and
  both its pages say so. It is given to nobody by any door, a stored tick
  included (`phone_guard_test.py`, `progress`). The screen gives no mark and
  never shows two players.
- **The other system apps are the admin's to give.** About, Nearby, Profiles
  and Scores are hidden from every player but the admin until the admin
  ticks them in that player's games list in Profiles, beside the games
  (`playerChoosableAt()`); the admin always sees them
  (`AppDefinition::visible()`). They are stored like a game's visibility,
  under the app's id. Profiles needs no tile to be reached: the player's
  name in the launcher header opens it, which is how anybody changes who is
  playing. Guest's ticks are dropped like every Guest write, so Guest sees
  none of the four.
- **A new console asks how it is to be set up, once, and one byte says where
  it is.** `Board::setupStage()` is nothing recorded, the step a first run is
  on, "offer the tour", or done (`src/engine/SetupFlow.h`: the order, which
  steps are asked here, where a power cut resumes -- pure, tested by
  `test/host/setup_flow_test.cpp`). `BrainoApp::firstScreen()` reads it at
  boot with whether there were players **before** the first boot made its own
  Admin profile: a console with players and nothing recorded has been in use
  and is never asked, only offered the tour once. The numbers are stored, so
  a step keeps its number for ever; a new one takes a new number and goes into
  `ORDER` wherever it belongs. These are load-bearing:
  - **It stores through the calls the screens make**, each choice as it is
    made, so nothing is applied at the end, a step passed by has stored
    nothing, and *Set up again* has nothing to undo. It removes no player outside a first
    run (`SetupFlow::mayRemovePlayer()`). **A question nobody answered stores
    nothing**, so a console that skipped the time zone, or the whole setup,
    looks it up as any console without a picked zone does: on its first
    connection after each start, and on Sync.
  - **A new console starts at medium sound and medium brightness, and only a
    new one** (the owner's decision of 24 December 2026). `Board::begin()`
    stores the middle of each slider before the first question is drawn
    (`src/hal/StartLevels.h`), so what is heard and seen there is what the
    sliders show, and Skip, Leave setup and a power cut leave the console at
    what it has been showing. `StartLevels::newConsole()` is where
    `SetupFlow::atBoot()` begins the setup at its first question, held to it
    by `test/host/start_levels_test.cpp`. A console in use with neither level
    stored keeps the loudest and the brightest, so the two defaults
    (`AUDIO_VOLUME_DEFAULT` and 100) are never to be lowered instead. Under a
    television the brightness stays whole: that light is not ours
    (`src/hal/PanelLamp.h`, one answer per platform).
  - **It is an administrator's session, and there is one way out**
    (`BrainoApp::closeSetup()`): Guest, at the player picker, whether it was
    finished, skipped, closed or put away over serial. Idle ends it as it
    ends any admin session; a first run carries on at its step, behind the
    PIN once one has been chosen (`Pane::Gate`), with nobody the
    administrator until it is given.
  - **What can be pressed is a `Cell`.** `cell(i)` says where a control is
    and `press(i)` what it does; drawing and hit testing both walk them. Add
    a control as a cell, never as a rectangle of its own.
  - **The tour draws the real screens** (`LauncherApp::drawAsPicture()`,
    `ProfileApp::drawAsPicture()`, `Ui::drawTopBar()`) and rings the rect
    that screen lays the control out in. Move a control and the tour follows;
    type a coordinate into it and it will not. Its pages are
    `SetupFlow::TourPage`, and unlike the steps they are never stored, so a
    page goes in wherever it belongs. The page about games from a card --
    Expansions' tile on the page it is on (`LauncherApp::slotOf()`; the card
    in the header where no tile is found), and in words how a card's games
    are marked --
    is shown only where `GUME_CARD_GAMES` is AND the console takes cards
    (`WasmFiles::takesCards()`, false on the Meta Portal+ and on a board
    whose profile has no card slot), the same two
    answers the launcher's card mark and Expansions' tile follow
    (`SetupFlow::cardsTaken()` into `SetupFlow::Facts::cards`). So does the
    sentence that says a card's games start unticked, on the page about a
    player's list; what a dimmed tile means is on the first page, where a
    game is dimmed on this console and those games are not hidden.
  - **A page of the tour says no more than its card has room for, in any
    language.** The card is as tall as its words, so a long sentence covers
    the thing it is about: in French, upright, the one about Expansions
    needed eight lines, covered the tile and was read past the end of the
    array it was wrapped into. `TourCard::MOST_LINES`
    (`src/engine/TourCard.h`) is how many lines each page may take on the two
    smallest panels; `tour_card_test` works the numbers out from the layouts,
    `check_lang.py` wraps every language's sentence as the panel does and
    names one that is too long, and `drawTour()` never draws a line it did
    not wrap. A sentence that will not fit is said in fewer words or on
    another page.
  - **No one press gives a player a game from a card.** A tick in a player's
    list is the administrator's approval of that game's file
    (`wasm/CardGrant.h`), so it is given where it is named: in Profiles' list,
    in the setup's *One by one*, by its id over the cable. The setup's sets --
    All games, a subject, Scores and other apps -- are `engine/GameSets.h`,
    pure, and `test/host/game_sets_test.cpp` holds that none of them counts or
    ticks one. *Scores and other apps* used to, for every game on the card,
    and named none. A new way to give several at once goes through it.
  - **A screen that cannot turn is not asked which way up it is.**
    `ScreenTurns::possible()` (`src/hal/ScreenTurns.h`, one answer per
    platform) is false for a console whose only screen is a television --
    a profile with `display = hdmi`, the Raspberry Pi -- and there the
    setup leaves out the Orientation step and stores nothing for it
    (`SetupFlow::Facts::turns`). The step keeps its number, 3. Settings
    follows the same answer: no orientation control on its Device tab
    (the theme takes the row), and the console's `set layout` and
    `set flip` answer `err refused this screen cannot turn`. And a
    layout or flip stored before -- by the old control -- is ignored, not
    rewritten: such a console is always drawn landscape and unflipped
    (see "Which way up the screen sits" above).
  - **Only what cannot wait is a notice while it is up** (`noticeText()`):
    the battery, and words from the serial console. It takes the title's
    place in the header, or the card's words on a picture of the tour.
  - **A step that needs another screen opens that screen, and Home comes
    back.** The Wi-Fi step opens Wi-Fi; naming the consoles nearby
    (`Step::NearbyNames`, 16, asked only once Nearby play is on --
    `SetupFlow::Facts::nearby`) opens Nearby, whose Name chips stay the
    administrator's and whose labels never reach the air. The setup never
    grows a second version of a screen that exists. Nearby switched off on
    that screen makes the naming a step nobody is asked, so coming back from
    it goes on (`watchPeers()`) rather than waiting for a console.
  - **A step that has to be answered shows no Skip, and a step that can be
    passed by shows one, beside its Next.** The owner's rules, of 23 and 24
    December 2026. `SetupFlow::answeredBy()` says per step where its answer
    comes from, with the reason beside each, and `offersSkip()` and
    `nextWaits()` are all that follows from it;
    `test/host/setup_flow_test.cpp` holds every step to its decision, so a
    new step does not compile into a decision nobody made. One step has to be
    answered, the administrator's PIN: it is answered by choosing one or by
    saying that 0000 is meant (Next with 0000 asks "Keep 0000?"), never by
    one press that reads like the other steps'. **Next keeps what the step
    shows; Skip passes the step by and stores nothing; Leave setup ends the
    whole setup**: with Back they are four buttons, and none of them changes
    its word or its place to stand in for another. Where a step shows nothing
    to keep yet -- no network set up, nor one joined by the system, no console
    named -- Next is dimmed until `SetupScreen::answered()`: no stop for the
    selector, nothing for the page key, and a press on it does nothing. The
    pages that only say something (Welcome, Privacy, Finish) ask nothing and
    have no Skip, and the tour has End tour. The four share one row out by
    their words in the language that is up (`engine/SetupFooter.h`, pure,
    `test/host/setup_footer_test.cpp`), on a panel 240 wide too. The page key
    presses Next (`Ui::setPageOn()`), and never Finish.
- **The player picker is six bubbles, laid out and coloured by
  `src/games/PlayerBubbles.h`** (pure, `test/host/player_bubbles_test.cpp`):
  the players, Guest, and Add Player while there is room for one. A bubble is
  a fill and an outline of one square whose corners are round all the way, so
  the d-pad's selector stops on it and rings it round. Nothing is drawn over
  its edge, and its pencil's middle is outside that square, or the selector
  would take the bubble for the panel under the pencil. A player's colour is
  worked out from their place and the theme, never stored, and is never the
  only thing that tells two apart. `profiles_` keeps `guestTold_`: what Guest
  means is said the first time somebody chooses Guest after a start, and never
  when the console goes to Guest by itself. A press on a bubble goes straight
  in, so Done is there for the administrator alone, whose own bubble would ask
  for the PIN again (`doneShown()`). **One axis, the mark first** (issue
  187, the owner's choice of 2026-12-24): the mark at the top with air above
  it, the heading under it, the players one centred group below, and no strip.
  `PlayerBubbles::frame()` places the mark -- the 2.8-inch board's wordmark,
  `Ui::Logo::WordBig` (32 rows) up to the 4-inch board, and on a larger panel
  an eighth of the short side from the artwork -- and the signs: in the corner
  above the mark's line, or beside it in the compact frame a small board and a
  television get. `PlayerBubbles::group()` takes what the picker shows
  (`Look`: how many places, the pencils, Done, the widest name, measured by
  `ProfileApp::lookOf()`) and sets the rows the owner chose: lying up to four
  in one row, five as three and two, six as three and three; upright up to
  three, then two rows; rows of two only where they make a bubble a fifth
  larger. A bubble is no wider than 1.6 marks and never than a quarter of the
  panel; lying the group is in the middle of the room under the heading,
  upright two fifths of the spare rows above it. **In the administrator's look
  a pencil has half as much air again to the next bubble as to its own**
  (`pitchOf()`), twice where the row has room. **A press is judged against
  every pencil before any bubble** (`PlayerBubbles::pick()`): a pencil's stop
  reaches into the next player's cell, and the right half of a pencil once
  picked the player beside it and went Home. The copyright is centred at the
  foot between the battery and Done, or on a line above them where it does
  not fit (`foot()`). The note about Guest is `PlayerBubbles::note()`: the
  bubble, its heading, the sentence and OK as one evenly spaced group, placed
  in the room under the mark as the players are, with no copyright. The test
  holds all of it on every panel, both ways up, for every count and both
  looks, every pixel of a pencil and a bubble included, in under a second.
  `tools/esp32_qemu.py`'s presses on the picker are worked out from the same
  functions, and change with them.
- **Boot must not leave the admin profile active.** `BrainoApp::begin()`
  drops to Guest if it finds admin selected. Home leaves the picker with
  whatever is already active, so a remembered admin selection is a PIN
  bypass, not a convenience. Do not "restore the last profile" here.
- **Going idle must not leave the admin profile active either.** Same fact,
  arriving a different way: the console was put down, and who picked it up is
  not something the device knows -- which is the whole threat model the PIN is
  written against. `endAdminSessionForIdle()` is called by *both* idle
  entries, `enterScreenSaver()` and `enterSleep()`, so the saver, panel sleep,
  the Lock button and the lock screen's own timeout are all covered by one
  line each. Before it, an administrator could open Settings, walk away, and whoever
  touched the panel next had every switch on it with no PIN asked; the lock
  screen does not close that, because it is an accidental-touch guard whose
  hold is deliberately not a secret. It drops on the way *in* rather than on
  the way out so that no exit can forget, and it sets `adminEndedByIdle_` so
  that `resumeUnderlyingScreen()` starts the screen over instead of resuming
  it -- **that part is not tidiness**: Settings' change-PIN pad sits above
  that screen's own admin gate, being reachable only by an admin, so a resumed
  pad would let whoever came back set the PIN.
- **Nor must a console in use with nobody at its controls.** Where phones can
  join, a room playing a group game keeps the saver and sleep away for as long
  as it plays, so neither entry above is reached -- and a seat in one needs no
  code. The session is counted by itself, from a touch, a key and the remote
  of a phone that typed the code (`IdleClock`, `src/engine/IdleClock.h`), and
  `endAdminSessionUnderPlay()` ends it on time with nothing put in front of
  the room: a game goes on as Guest's, and any other screen is what a wake
  from idle makes of it, so one of the administrator's goes Home. **Anything
  new that keeps the picture up without a hand on the console is
  `PhoneLink::Use::room`, never `controls`.**
- **A PIN's digit count is not derivable from its value.** `0000` and an empty
  field are both zero, so every PIN entry point tracks digits separately from
  the number, and only judges an entry once it is exactly four long. Both
  screens got this wrong first time and silently accepted a three-digit prefix.
- **Both PIN pads are laid out against the live `tft.width()`/`height()`.** The
  first version hard-coded rows at y=220 and the action buttons at y=270 on a
  240px-tall panel, so the bottom row, DEL and OK were all drawn off the screen
  and there was physically nothing to press. Anything added to either pad must
  still end above `screenH`.
- **A console plays only the games it plays well, shows the rest dimmed,
  and both sides say so.** A game that needs more than pressing what is on
  the screen says what (`src/engine/GameNeeds.cpp`: drawing, dragging, quick
  taps, typing, a colour screen, a fast screen), and each platform says what
  it gives (`src/hal/PlayAbilities.h`, one answer per platform: the ESP32
  boards everything, Linux the console profile's `plays` plus the panel's
  two). A game whose needs are not met is **never entered** --
  `BrainoApp::launch()` is the one door and it opens the Compatibility
  screen instead -- but it is shown (the owner's decision, 2026-12-21, which
  replaced leaving it out) **unless the administrator hides them** (issue
  465, the owner's decision of 2026-12-31): *Unplayable games* on Settings'
  Device tab and `set unplayable`, `Board::unplayableShown()`, RAM-mirrored,
  the console's, dimmed by default. Hidden, they are left out by
  `appVisibleAt()`, the launcher's list alone (`onLauncher()`, over
  `src/engine/UnplayableGames.h`, pure,
  `test/host/unplayable_games_test.cpp`), and so out of its letters, its
  pages and its search; `visible()` does not move, so a player's list goes
  on naming them with their ticks. Built-in and card games alike, and where
  a console has none of either (`anyUnplayable()`) the button is not drawn
  and the key is refused. Shown, its launcher tile is drawn through `Ui::GreyRenderer`
  (`src/ui/GreyRenderer.h`), which turns every colour into its grey on the way
  to the panel, so no icon, mark or picture on it can keep a colour and none
  has to know (the owner's decision, 2026-12-24;
  `test/host/grey_tile_test.cpp`),
  it keeps its tick in a player's games list and its id in the serial
  console, and `CompatibilityScreen` shows a table of what it needs and
  whether this console has it, **a heading over each column** (the owner's
  decision, 2026-12-24: a Yes or No by itself does not say what it answers),
  what is missing first, and the kinds of console that play it
  (`src/engine/Compatibility.h`, pure, `test/host/compatibility_test.cpp`,
  which holds its table of consoles to `host/consoles/`). The game is never
  built for that screen, so the games' arena and a kept game are untouched.
  About and Scores list the games played here (`playableHereAt()`). It is
  decided at start-up, not by the build, because one program serves every
  console of a processor family. Claim what is practical, not what is
  possible (the owner's decision, 2026-12-17): every game can be reached
  with a d-pad. A new game that needs any of the six is listed in
  `GameNeeds.cpp`, once; `check_catalog.py` holds the ids to real games.
  **A new kind of need is a bit in `PlayAbilities`, a row in
  `Compatibility::NEEDS` and an answer from every platform**, in one commit.
  **A game says two things: what it needs and what it is only better with**
  (`GameNeeds::of()` / `niceOf()`). Only a need dims a game; something it
  is better with -- today another console in the room, `NEARBY`, for the
  nine games played across consoles -- never does, and
  `GameNeeds::missingHere()` says which of them this console lacks. **A
  need a game is unsure of is entered as better-with**, because a wrong
  need hides a game that works (the owner's rule, 2026-12-21: no error of
  judgment on the existing games). `test/host/game_needs_test.cpp` writes
  out which games each kind of console does not play; changing a game's
  needs or a console's `plays` fails it until that list is changed on
  purpose.
- **Each playable game has one listing, and it lives in the catalogue, apart from the game's code.** `AppMetadata` owns id, title, screen title, subtitle, launcher label, blurb, score pointer, launcher icon, launcher index, default visibility and the game's own version; all 56 are in `src/catalog/GameListings.cpp`, in launcher order, each under a `/* <index>: <GameFile> */` line naming the file in `src/games/` that holds its code. `APP_REGISTRY` only binds a listing to the concrete instance. The launcher, the splash, Compatibility, About, Scores, a player's games list and search are made of a listing and nothing else, which is what will let a build list every game and carry the code of only the games it plays (the owner's decision, 2026-12-21: each game a library, inside this repository). A game reads its own listing through the accessor in `catalog/GameListings.h` like everybody else. **No file under `src/games/` declares an `AppMetadata` or an `AppScoreInfo`**: `tools/app_registry_parser.py` refuses one, so every `check_*.py` that reads the catalogue fails. **A game has a version of its own, and it is not the product's** (issue 191): `AppMetadata::version`, a whole number from 1, last in the listing. It goes up when the way the game is played or looks changes so that a player notices -- a new way to play it, a board or a screen a player would call another game -- and never for a mended fault, a translation, keys or a colour. `docs/GAME-VERSIONS.md` has one row for each version of each game saying what it changed, in the CHANGELOG's words, and `check_catalog.py` refuses a listing without a version and a table that does not have a row for each one. The splash shows it beside its hint ("Version 2 · Tap to start") and About's list after the game's name ("v2"), both read from the listing; nothing else reads it, and nothing sends it -- not the update check, the beacon or a game across consoles. A game from a card may say `version = N` in its `game.txt`; with none, none is shown.
- **An image may leave a game's code out, and still lists the game.** The build names the games it does without, once -- `custom_games_out = flags, chess` in a PlatformIO environment, `-DBRAINO_GAMES_OUT="flags;chess"` for the Linux builds -- and the ESP32 environments all name the same five, through `[esp32_games_out]` in `platformio.ini`: State Flags and State Maps (the owner's choice of 2026-12-21, for the room card games need) and Mix Bag, Body Systems and Likho (a new game is only for the consoles where memory is not an issue, the owner's rule of 2026-12-29); the Linux and Android builds name none. A game is left out of every ESP32 board or none, so the boards' catalogue is one thing to explain, and README's "Why the ESP32 boards come without five of the games" changes with that list. Its words go with it: the boards' language table keeps such a game's title and subtitle, which its tile shows, and drops the rest (`device_keys()` in `tools/lang_catalog.py`). So do the providers only Mix Bag asks: `BrainoApp::quizAt()` names none in an image without it. `tools/game_libs.py` is the one definition of which files a game is, worked out from the source: a `.cpp` written against a game's class is that game's, a file several games include is left out only when all of them are (LetterTracer is Trace's, Cursive's and Likho's, NearbyWatch the nine nearby games'), and a file a system screen or anything outside `src/games/` includes is in every build. `tools/games_out.py` and `host/CMakeLists.txt` drop those `.cpp` files and define `GUME_GAMES_OUT`; `include/GameBuild.h` reads it; and `AppRegistry.cpp` seats every game through `Seat<Game, GameBuild::has("id")>`, whose second form names no constructor, so nothing of the game is linked. Such a game is on the launcher dimmed, opens the Compatibility screen saying it was left out (`AppDefinition::built()`, `refusal()`), and is not in About's or Scores' lists. **No file under `src/games/` reads `GUME_GAMES_OUT`**, and a new game is seated through `Seat<>`: `check_game_libs.py` holds both, and that every file in `src/games/` has an owner. Headers are never left out -- the arena needs every game's size -- so the games' arena is as big with a game left out as with it in.
- **Games from a card are in every ESP32 product image, the Linux card images and the Android build, behind `GUME_CARD_GAMES`.** `[card_games]` in `platformio.ini` is the one place the boards' runtime (wasm3 0.5.0) and its three flags are stated, and every product environment composes it; on Linux and Android it is `braino_card_games()` in `host/cmake/BrainoSources.cmake`, which the card images reach through `BRAINO_CARD_GAMES` from Buildroot and the Android build always calls; the PC build leaves it off unless asked. The room on a board is what `[esp32_games_out]` frees. The code is `src/wasm/` and `src/engine/AppRuntimeWasm.cpp`; a build with it has two more registry entries (`SYSTEM_APP_COUNT` is 9 there): **Expansions**, which lists what the card brought and launches nothing, and a hidden `wasm` entry every card game is played in. `tools/app_registry_parser.py` reads the source with `#if GUME_CARD_GAMES` blanked, so the counts the documents state are the catalogue no build is without. The rules: a card is `apps/<id>/` with `game.txt`, `game.wasm` and `saves/` on every console (`wasm/CardGame.h`, pure, host-tested); **a game comes with its data and leaves with it** -- nothing of a card game is kept on the console, and its files are named by the console's id and a number drawn for the player, never a name; a card's games are the administrator's until given to a player in that player's games list, and Guest is given none -- **one rule, `wasm/CardGrant.h` (pure, host-tested), and every door asks it**: the tile (`AppDefinition::visible()`), `openApp()` and `launch()`, the serial console's `wasm <name>` before it changes anything, the end of a splash, the way back from an idle (`resumeUnderlyingScreen()`), the ten-second look while a game is open, and Expansions' list (a game that is open is asked about by its file's name, `WasmShelf::mayRunFile()`, never by its place on the shelf, which `sync()` rewrites in place, and only while the launcher or Expansions is up or the setup gives players their games); **only the administrator's session finds new games** (the owner's decision of 2026-12-22) -- while anybody else plays, Guest included, a look at the card opens only the folders whose id the administrator has given to some player, and passes every other over by its name before anything in it is opened: no listing parsed, no hash, no code read (`CardGrant::mayRead()` and `CardGrant::Readable`, pure and host-tested beside `mayPlay()`; the runtime works the set out on the loop from who is playing and every player's games list, only when one of those moves -- `Board::visibilityEpoch()` counts list writes -- and hands it to `WasmFiles::readOnly()`, which every platform's look asks; a change lists the card again at once, on the Pi too, and quietly); **an approval covers the file as well as the id** (the owner's decision of 2026-12-22): the SHA-256 of the `game.wasm` given is kept beside its whole id in one console blob (`CardGrant::Approvals`, `cardok`, at most 32, one per game given to some player -- the administrator's record, not a game's write) -- the whole id, because a player's list holds 14 bits of it and a folder can be named to share them: such a game is refused as one whose name is taken, cannot be given or taken back in the other's place, and is not read for players (`CardGrant::keyTaken()`), discovery hashes every file it reads (`WasmFiles::codeHash()`, a piece at a time; Linux keeps a hash while the file's inode, size and change time stand still, because it looks on the loop every two seconds) and a listing whose own `sha256` is not its file's is refused there (`Verdict::WrongFile`), the runtime settles every game on the shelf whenever the shelf or the lists move (`BrainoApp::settleCardGames()`, `CardGrant::settleShelf()`), **and a file is approved only by the administrator's own tick, seen as it is made**: the console had that very file on its shelf, given to nobody, and then finds it given. A tick is never by itself a reason to approve what is on the card, because it and the approval are two writes: a game found given with no approval, or whose file changed, is taken out of every player's list, so it is new again and Expansions shows it *Waiting*. So whatever a power cut leaves half done -- a tick with no approval, an approval with no tick -- gives nobody a file the administrator did not give, which the host test holds with the power cut after every single write. Anybody else's session approves nothing and takes nothing back, and simply does not get a changed file; a game the console refuses, or whose name is taken, cannot be ticked, in Profiles or over the cable (`WasmShelf::givable()`), because its file could be another by the time it is not refused; a player's look reads only games with an approval (`Readable::begin()`), and `WasmApp::load()` checks the file again, because a card can be swapped between a look and a tap; games given before any approval was stored keep their players until the administrator's next look takes the file's hash once (`Approvals::upgrade()`) -- but only once a table that says so is really stored: until the storage takes one, no game is approved or any player's -- and approvals stored by key alone are taken over with their hashes (`takeOver()`), while a table that is there and cannot be read approves nothing (`readApprovals()`); **a write of the approvals can fail, and is never taken to have worked**: a game whose approval was not stored is taken back at once, and a notice says which and why; a player's list the storage did not take is read again (`Board::storeVisibility()`), so a tick that could not be cleared is still seen to have no approval; and on Linux and Android a write the card did not take is answered as one, as on a board (`host/src/HostNvs.cpp`); **and a tick whose approval could not be kept is refused where it is made**, because 32 are given already or no table is stored (`CardGrant::roomFor()`), so a screen that ticks a game asks `GameHost::mayGive()` first and the console's `game` answers `err limit` -- but not for the administrator's own list, where a tick gives nothing and where the screens list no game from a card; all of it pure and host-tested; the card-game screen has no list of games of its own to pick from, so a new way in goes through `openApp()` or `launch()`; a card game may draw, read the controls, play sounds, keep files in its own folder and use the same move-shaped nearby service as the built-in games, and has no call that reaches the internet (`check_privacy.py` holds every call the runtime links to `wasm/braino.h`, no call's name to anything of the network, and the runtime to no network header or call); the runtime is the one place the firmware takes memory from the heap, and the memory rule lists each place; **on an ESP32 board without extra memory Wi-Fi is put away while a card game is open** (the two S3 boards have megabytes to spare and keep it, `SleepPower::stationRestsForCardGames()`), for the memory it holds (put away with its driver, 34 KB: `Board::restWifi()` and `putWifiAwayNow()` in `WasmApp::start()`, a quarter of a second under the opening screen; Bluetooth is kept, so Nearby carries on), and `WasmApp::end()` brings it back on every way out, so the time sync, the time-zone lookup and the update check wait for the game to close -- the owner kept this on 2026-12-22, and README's card-games section and About's card page say it; sleep and the game each say they want it away, and it comes back when neither does, so a wake from sleep with the game open does not take the game's memory (`hal/WifiAway.h`, pure, host-tested); on the Raspberry Pi Zero W and Zero 2 W, whose station is on demand, the same call leaves it alone once the console is on a network, because it is kept up for phones (`HostWifiOs::keepStationUp()`); the update check waits while a card game is open on every platform (`UpdateGate::radioWants()`); **it writes nothing to the console's storage** -- no NVS key, and no log outside a bench image -- and **draws only inside its own area**: every drawing call refuses a value outside 16 bits before any sum and cuts to the area before the panel is told where (`wasm/WasmClip.h`, pure, host-tested); **only a game in its own folder with a listing is listed or run** -- a loose `<name>.wasm` is a bench's alone (`wasm/CardBench.h`: `GUME_CARD_BENCH`, set by `env:wasmspike*` and the PC build's `-DBRAINO_CARD_BENCH=ON`), and its log is held to 8 KB a run and one write in five seconds (`wasm/WasmLog.h`, pure, host-tested); one call into a game may take three seconds and no longer, not counting up to five of waiting for the card (`WasmRun::cardWork()`, which every host function that touches the card goes through); **a game that would go past the end of the interpreter's stack is ended before it does** (`wasm/WasmDepth.h`, pure, host-tested): on an ESP32 every instruction keeps 48 bytes until its function returns, so depth is the length of a game's functions, wasm3 looks before each one (`tools/wasm3_patch.py`), and `tools/wasm_depth.py` works the same sum out from the `.wasm` so that the packer and the game maker refuse such a game first; **a card game's best score is read before the game takes its memory, held in RAM, and written at once where the card can be opened or as the game closes where it cannot; a file of a game's that could not be read is never written over** (`wasm/CardSaves.h`, pure, host-tested), and a game's own slots on such a board are still not saved; **a game's data files are part of its `game.wasm`'s approval** (`wasm/CardFiles.h`, pure, host-tested): `data1.bin` to `data8.bin`, read a piece at a time with `file_read()` (API 2), their SHA-256s written into the `game.wasm` by the packing tool and each checked once as the game opens; a file is a number to the game, never a path, and what a listing says its API is, is the lowest it needs; **a game that needs more memory than is free is not started** (`wasm/WasmBudget.h`, pure, host-tested: every number of a game's memory is there and nowhere else, the most any console takes included): `load()` refuses beforehand only a game that cannot fit by the least it can take (`cannotFit()`), so one that fits never is, and then goes by the memory really left as each function is compiled and once the file is freed, of which 2 KB must stay for the radio; the console goes home and says the game is too big; memory here is `MALLOC_CAP_8BIT`'s, because `ESP.getFreeHeap()` counts 6.6 KB of instruction memory no game can use; `tools/wasm_budget.py` does the careful sum (`fits()`) with the same numbers for the smallest board, `pack_card_games.py` refuses a game over it and the game maker says so; **a cleared area is the game's to draw again** -- coming back from the saver, sleep or the lock clears it, and no board can keep a copy -- so the console calls the game's `redraw()` if it exports one, and otherwise starts from the beginning a game whose picture is not whole again within a second (`wasm/WasmPicture.h`, pure, host-tested; every drawing call tells it what was painted, and black is nothing to miss); a card taken out while its game is open ends the game, goes home and says why -- except on an ESP32 board while the game leaves no free block of 24 KB, where the card is not asked after, because asking mounts it (`WasmFiles::stillThere()`) --, and **an open game's files stay in the folder its code was read from** (`WasmFiles::opening()`, forgotten as `WasmApp::end()` closes it), never a same-named game's on another card or `BRAINODATA`; **on an Android tablet a game's saves are in Braino's own folder on that same card**, `Android/data/<package>/apps/<id>/saves/`, because Android lets an app write a removable volume nowhere else (the owner's decision of 2026-12-22): other consoles do not read them and Android deletes them with Braino; where a card's games save is the platform's answer, `HostCardFolders::savesRoot()`, and a card with nowhere to write keeps no saves rather than putting them on the tablet (`host/android/CLAUDE.md`); the same FAT32 card works in every console that takes card games, and **mounting is the image's, never the program's**. The setup's steps that give players their games look for the card as the launcher does (`SetupScreen::givesGames()`, through the same look and in the administrator's session only), because a new console has had no launcher yet; its list one by one takes a card's games while it has none and never changes them under a finger. On a board the slot is looked at every ten seconds while the launcher or those steps are up, on a task (`WasmFiles::watch()`), and the card is listed again when a print of it moved -- each folder's name, its `game.wasm`'s size and time, its `game.txt` -- so one card changed for another is seen whatever screen was up (`wasm/CardLook.h`, pure, host-tested); the Raspberry Pi reads once at start, from a card in a USB reader or a stick (its one slot holds the system), and again when the administrator starts or stops playing; the RG40XX V watches its slots; an Android tablet watches its removable volumes, and one with none has no card games -- decided from the device, never a list of models. **A console may take no cards at all** (`WasmFiles::takesCards()`): then nothing is looked for, the launcher's card mark and Expansions' tile are not drawn, and Expansions is in no player's games list and not on the tour (`neverATile()`). On Linux and Android that is a console profile saying `cards = none`, and the Meta Portal+ is the one that does (the owner's decision of 2026-12-22; `host/android/consoles/`). On an ESP32 board it is a board profile with no card slot -- none of the six today -- and there the card watcher's task is never made; a bench image takes a game over the cable and so answers yes (`CardBench::takesCards()`).
- **Nobody keeps the SD card mounted.** A mounted card holds heap from the mount to the unmount whether a file is open or not -- about 26 KB with the core's five open-file slots, measured -- so `Board::sdHold()` mounts it for one piece of work and `Board::sdLetGo()` gives it back; they nest and are safe from the loop and a task at once. Memory's settings, `drawBmp()` and every look at a card's games go through that pair, and `Board::mountSd()` at boot is only a look. `Board::sdReady()` is what the last look found. That is also why a card put in or taken out is seen with no reboot. **Never call `SD.begin()` or `SD.end()` anywhere else**, and never hold the card across frames: a hold is a blocking mount, tens of milliseconds, so it belongs in `begin()` or on a task. The one exception is a card game's own data files and saves, a piece at a time (`src/hal/CLAUDE.md`).
- **`APP_REGISTRY` holds the 56 playable games plus 8 launchable system apps** (10 where games from a card are built in: Expansions and the hidden `wasm` entry). The launcher itself is not a tile in that table; it is `LauncherApp`, activated by `goHome()`.
- **Metadata launcher indices must stay contiguous and index-aligned.** `check_catalog.py` enforces this now, but the failure mode is still the same: a misalignment launches the wrong game from the right tile. **The index is a game's identity, not its tile's place**: kept games and the catalogue checks key on it, and the launcher shows the games by title.
- **The launcher lists the games A to Z, and a rail of letters finds them.** Before them all, on a console with HDMI, is the group games' tile, which is not in the registry and not in any player's list to tick (`src/engine/GroupGames.h`; a board has none, dimmed or not). `appVisibleAt()` walks the registry in title order (`LetterRail::compareTitles()`: case aside, anything not a letter after Z), games first; the system apps follow on a page of their own (`LauncherApp::slotEntry()` / `slotCount()` lay the grid out in slots, with empty ones to the end of the games' last page). The rail down the right of the grid (`AppRuntimeLauncherRail.cpp`, arithmetic in `ui/LetterRail.h`, `test/host/letter_rail_test.cpp`) has a stop for each first letter the player's visible games have and a computer for the system apps -- **derived every paint from the titles, so nothing about it is typed in**: a game added tomorrow adds its letter by itself, and a hidden game takes its letter away. Pressing a stop, or scrubbing down the rail, turns to that letter's page; the stops on the page up now are lit. It takes another column only where one fewer would make its stops shorter than `LetterRail::MIN_PITCH` (13px), and `Geometry::box()` draws none under 12, because the d-pad's selector ignores anything smaller: **each stop is a fill and an outline of one box, so the Attaky Core's and the Anbernic's keys reach it as they reach any button, with no code that knows keys exist.** The stop above the letters is the search's magnifier (`LetterRail::SEARCH`): a press on it opens `SearchScreen`, the runtime's screen like Carry on?, and a scrub that reaches it stays on its page. Search finds what `GameHost::launcherEntry()` gives that player -- so a hidden game is not found and a dimmed one is -- ranks by `engine/GameSearch.h` (pure, `test/host/game_search_test.cpp`: the title first, then a word of the subtitle or blurb that starts with the letters) and opens through `openApp()`, the tile's own door. **Every match is a stop for the d-pad, however few** (`Ui::setBoardStops()` over the matches' rows, issue 174): a match is a card, and the selectors take one to three cards beside buttons for pictures, so a search that found one game could not be opened by keys. It adds a screen and one stop; **the launcher's tiles, pages and letters are not to change for it** (the owner's decision, 2026-12-21). **The letters can be switched off** (issue 207, `Board::lettersShown()`, RAM-mirrored, the console's; *Letter search* on Settings' Device tab and `set letters`; on by default, and off on a new console whose board can carry a keyboard, `StartLevels::lettersStartOff()`): `LauncherLayout::lettersShown()`, a query the runtime registers at boot like `Ui::settingsShown()`, makes `railWidth()` 0 -- so the tiles take the width and the rail draws and takes nothing -- and adds `searchRect()`, the first control of the header's pressed row, before the padlock. That control is one more in `controlCount()`, so the row packs itself; where it would leave a player's nine letters too little room (the administrator on a console with phones and a rotation lock, or on the RG40XX V with a card), the row's gap closes below the usual 6px, down to 2, and the name is never cut (`launcher_header_test.cpp`). The launcher only: the top bar has no search. The tour's page about the letters is not shown while they are off.
- **The launcher's writing is one size whichever way up the console is.** `LauncherApp::chooseStyles()` measures every title and every subtitle against the tiles of both orientations -- the panel as it is and turned a quarter -- and takes the largest **pair** at which all of them fit in both: Display titles over Text subtitles (26px and 16px), or Text over Caption (16px and 8px), never the two alike (`TileText::PAIRS`, `choosePair()`). They were chosen apart, so a panel with room for Text subtitles and not Display titles set both in Text: on the Tab A lying down a game's name and its subtitle were one size and upright two to one (issue 193). Font 2 doubled is not offered: on the Portal+ in landscape it read as shouting. The icon is doubled only beside a 26px title, so icon and text move together. It logs `[launcher] WxH: titles font F xS, subtitles ...` once per layout, naming the app that held the larger pair and whether by its name or its subtitle. **Android is the one exception**, through `LauncherText::perOrientation()` (`src/hal/LauncherText.h`, one answer per platform: no on a board, yes on Android, `BRAINO_LAUNCHER_TEXT=orientation` on the PC build): a tablet's landscape tiles are far wider than its portrait ones, so there the sizes are measured against the way up the console is now, and the log adds `(this way up only)`. The icon stays its tile size there -- doubled beside the bigger text it read as too big on the Tab A. **The smallest sizes are taken whether they fit or not, so a tall language is held to the tile's height as well** (`src/ui/TileText.h`, `test/host/tile_text_test.cpp`): Hindi's lines are painted whole, signs over and under included, and on a 240px panel its title and two lines of subtitle are taller than a landscape tile, so there every tile takes one line of subtitle, cut with its mark, or the title alone where even that is too tall -- one answer for the whole launcher, logged as `, one line in landscape`. Every other language keeps its two lines, row for row as before.
- **Every subtitle is a short sentence and ends with a full stop.** "Times tables.", "Friend or computer." A new game's subtitle does too.
- **The player's name in the launcher's header is a button, and a whole name always fits in it.** It opens the player picker, and since issue 160 it says so: a box `Ui::CONTROL_H` tall round the name, filled with the theme's panel, with the name in its middle and nothing beside it. Its box is `HeaderLayout::layout()`'s answer, on the lower row: lying down 5 px after the wider of the mark and the copyright, upright 8 px in, and never past the thin line before the signs. What gives way, in turn, is the gap between the signs' columns (9 down to 6), then Text for Caption, then the air either side, **never the name** -- `PROFILE_NAME_MAX` characters fit on every console, which `test/host/header_layout_test.cpp` and `launcher_header_test.cpp` hold at every width. `LauncherApp::nameButton()` is the box as it was last drawn, and the press, both selectors and the tour read that, not the room. Its outline is `LauncherLayout::nameOutline()`, the muted ink, because `Ui::outline()` is under 3:1 on the header's ground in most themes. It is drawn as one round fill inside another and never with `drawRoundRect()`, or a selector would find it a second time as a control of the page. **The mark and the copyright never move to make room**; everything else in the header can.
- **This console's ID is in the header while the beacon is on the air** -- the four characters other consoles see it as, read from `BleBeacon::configured().deviceId`, never retyped, so people in a room can tell each other their numbers. Nothing new goes on the air: it is the tag the beacon already sends. It is small letters in an outline (`LauncherLayout::nameOutline()`, `drawRoundRect`, no fill) and not a button, so the d-pad's selector does not stop on it; Bluetooth is a sign of its own, first in the list. It stands beside the name, 5 px after it, where the panel is 480 or wider and that fits with every sign and the widest name (`HeaderLayout::idBeside()`), and above the name, left edges in line, everywhere else. The runtime repaints the header alone when `BleBeacon::active()` changes. The top bar has no rune and no room, so it carries no ID.
- **The phone control is one of the header's controls, and only where phones can join.** It sits after the speaker, the same size and at the same gap, in the top bar, the launcher, the player picker and the first-time setup; `LauncherLayout` owns its rect, `Ui::drawPhoneIcon()` draws it and the runtime takes its press (`activePhoneRect()`), as with the padlock and speaker. `PhoneLink` (`src/hal/PhoneLink.h`) says whether it is there: no on an ESP32 board, where every rect is empty and nothing moves for it, and yes on Linux and Android, which answer the press with the join card. The host once drew it over the bar in an empty stretch, where it belonged to nothing.
- **The rotation lock is the last of the header's controls, and only where the screen can turn by itself.** It comes after the phone (after the speaker where no phone is offered), at the same size and gap, in the top bar, the launcher, the player picker and the first-time setup. `LauncherLayout` owns its rect (`topBarRotateRect()`, `rotateRect()`, `pickerRotateRect()`, `setupRotateRect()`), `Ui::drawRotateIcon()` draws it (two arrows round a ring, slashed while locked), and the runtime takes its press (`activeRotateRect()`, `toggleRotationLock()`), like the phone. `DevicePose::available()` says whether it is there: no on every ESP32 board, where every rect is empty and nothing moves. **It is `Board::autoRotate()`, not a setting of its own**: locked is Auto off, and `setAutoRotate(false)` while the pose is deciding stores that pose as the layout and the flip, so the screen stays where it is whichever way Auto is turned off -- the lock, Settings or the console's `auto_rotate`. Like Mute it is not admin-only.
- **The launcher header is one rule, `src/ui/HeaderLayout.h`, and no sign is given a place** (issue 207). It is told which signs there are and how wide the time, the battery, the name and the console's ID are, and answers every box, every press area and the line; `LauncherLayout::header()` feeds it from the console and from the widths `LauncherApp::drawHeader()` measured (`setHeaderMeasures()`), and the drawing, `pressAt()`, both selectors, the host's icons, the tour and the notice's room all read that one answer: **never place a header glyph off a constant of your own.** The narrow signs are one list in rank order -- Bluetooth, card, Wi-Fi, gear, search, phone, rotation lock, padlock, speaker -- and only those there count. With the sync check counted, the upper row takes the larger half and the lower the rest: the upper row is the list's first part and then the check, the lower the list's end, each aligned from the right, so every sign stands exactly over or under another. The time over the battery is one column, second from the right, as wide as the wider of the two. A battery with no time stands half way between the rows. **With no battery the rows are not columns** (the owner's drawing, 24 December): the time and the check end the upper row, the list is split, in its order, where the two rows come out nearest in width (a tie gives the lower row the extra sign), the wider row is packed at the gap and the narrower spread to the same two ends with gaps a pixel apart at most, unless it has fewer than three things, which are packed to the right (`detail::spread()`). One gap between every two columns, 9, shrunk for all of them alike down to 6 where the name or the ID needs the room. A thin line in `Ui::outline()` stands between the left part and the signs, half way, never further than 12 from them and with 3 free on both sides. The ID (four small letters in an outline, no fill, so no selector stops on it) is beside the name where the panel is 480 or wider and that fits with every sign and the widest name, and above the name, left edges in line, everywhere else. A press is the sign whose area it is in; the areas meet half way between neighbours and rows and reach the header's edges. The search sign is the letters-off setting's, behind `HeaderMeasures::search`. Lying down at 320, five columns leave no room for a nine-letter name, and no console has them (only a tablet has both the phone and the rotation lock). A change of the time's width is a repaint of the header. `test/host/header_layout_test.cpp` holds the shape over every subset of signs, both ways up, 240 to 640 wide. The battery badge is **one width at every level** -- the width `100` needs, digits centred. The clock is `12:41P`, not `12:41 PM`. The top bar of games is not this and is not touched by it.
- **The BLE advertisement has exactly one description.** `BleBeacon::Advertisement`
  is compiled into a raw AD buffer that is handed to the controller verbatim,
  and the System Info BLE tab reads that same buffer back. `BleBeacon::decode()`
  is the exact inverse and is what the scanner reads peers with -- never write a
  second parser. With Nearby play on the payload is **exactly 31 bytes**, so
  there is no room for another AD structure or a longer name -- which is why
  the poke had to displace a field rather than add one. See
  `docs/BLE_BEACON_SPEC.md`.
- **Nearby play is off by default and gated on the beacon.** `NearbyPlay::tick()`
  re-derives that gate every frame rather than trusting an ordering contract with
  Settings, so turning the radio off takes the feature with it. What it shares is
  a game index and a best score, never a name or anything profile-scoped.
- **Two-player-over-the-air is a SERVICE, not a chess feature.** `NearbyPlay`
  plus `AppContext`'s nearby calls are stated in the terms every two-player
  game shares -- who is in the room, who offered whom a game, which of the two
  moves first, one numbered turn at a time, and either side stopping. Nothing
  in it knows what a move means, and the wire layer is named `turn`/`session`
  rather than `chess` for exactly that reason. Two questions are answered
  **once, here**, so the next game cannot answer them differently: **who moves
  first** is a coin toss inside `nearbyInvite()` -- the console that asks for a
  game must not also claim the first move -- and **"I am stopping"** is a
  reserved turn encoding the service owns, surfaced to games as
  `NearbyTurn::ended`. If a future game needs something this cannot say, widen
  it here rather than reaching past it into `BleBeacon`.
- **Peer labels are a display concern that travels one way.** `NearbySeat`
  carries the owner's own name for a console beside the tag it advertises, and
  every notification goes through `NearbyPlay`'s `displayName()`, so naming a
  peer changes what the whole device calls it rather than what one screen does.
  The direction is the invariant: names are read from local NVS towards the
  screen and there is no path back to the radio. `BleBeacon` does not read them
  and must never be given a reason to -- the advertisement is identical byte
  for byte whether every peer is named or none is.
- **Two consoles can play each other, and the moves ride the same beacon.**
  Agreed with the maintainer before the code existed, which is the rule for a
  change to what the device transmits. It is not a new outbound flow: it is the
  existing opt-in beacon, gated on the same two switches, still
  non-connectable. What goes on air is a session number, a move number, two
  square numbers and an ack -- thirty-two bits, in the four bytes the score was
  using, because the payload is already exactly 31 bytes and a move had to
  displace something. **No name, no profile, no label, no score travels with a
  move**, and that is structural: `AppContext`'s nearby surface is move-shaped,
  so a game cannot put arbitrary bytes on the air even if it wanted to. Every
  received move is checked for legality in the receiver's own position, which
  is what stops a hostile advertiser corrupting a board. It is a BROADCAST --
  everyone in range hears the moves, only the two playing act on them -- and
  the docs must keep saying so. **Ending a game rides the move field with
  `from == to`**, which is never a legal move and so cannot be confused with
  one; it adds no bytes to a payload that has none to spare, and it is tested
  before the whose-turn check because a player gives up while they are waiting.
- **Ludo seats up to four consoles on the same turn, and the wire did not
  change.** Agreed by the maintainer in conversation on 2026-09-10, explicitly
  without an issue -- a departure from the rule above, recorded here so it is
  not mistaken for precedent. It needed no new flag and no version bump: a
  console reads every other console's turn by tag (`nearbyTurnFrom()`), the
  host invites them one at a time, and `Ludo::Net` (in `LudoRules.h`) spells
  Ludo's meaning into the same `from`/`to`/`ack` six-and-seven-bit fields --
  a seat and a token, or a presence, or the host's start word. **The die never
  goes on the air**: every console derives each roll from the table's seed and
  `Ludo::Net::accept()` refuses any move that does not fit it. Two things
  differ from two-player play and must stay stated: **who moves first comes
  from the seed**, not from `nearbyInvite()`'s coin toss, because a toss
  between two cannot seat four -- the deal is a shuffle nobody chooses; and
  **a console replaces its turn only once every other console has acked it**
  (`LudoGame::canPublish()`), which is what makes a bonus roll or the host
  playing a computer seat safe on a medium that drops things. The service
  gained two calls for it, neither of which transmits anything:
  `NearbySeat::forThisGame` (an invitation names its game; a lobby must not
  accept another game's) and `nearbySelfId()` (so every console orders the
  table alike). Still a BROADCAST: everyone in range hears every move.
  **A console that goes quiet pauses the whole table**, and once it is Gone
  the host may play on without it: `Ludo::Net::takeoverFrom(seat)` is a
  numbered ply in the `from` values 16..19 that nothing else uses, saying
  that seat is the host's computer seat from here on. Only the host's word
  counts, a guest whose own seat is taken goes to its lobby told why, and it
  is a new meaning for existing bits rather than a payload change -- which
  is the whole of why it needed no fresh agreement about the air.
- **Backgammon's dice do not go on the air either, and that is what made it
  fit.** An earlier plan ruled nearby Backgammon out because the turn has no
  field for dice. It does not need one: as in Ludo, both consoles derive every
  roll from `Bg::tableSeed(session, both tags)`, and a move is one checker --
  `from` a point or BAR (24), `to` a point or OFF (25) -- which is the
  two-player turn exactly as Chess sends it. Every move received is played only
  if `Bg::findMove()` finds it legal with the dice the receiver computed, the
  forced-move rules included. A turn goes on the air on Done, one checker per
  ply, each once the other console has acked the last; a turn with no legal
  move sends nothing, because both consoles compute that it has none.
- **Mosaic's tiles do not go on the air, for the same reason.** Both consoles
  fill the bag from `Mo::tableSeed(session, both tags)` and so deal the same
  plates every round; a move is a source and a colour in `from` (0..44) and
  48 plus a row in `to` (48..53), so it can never be `from == to` or the 0/0
  presence word (`Mo::Net`, static_assert'd). Every move received is played
  only if `Mo::legal()` allows it here. One move per ply, held in an outbox
  until the last is acked, because at a round's end the same seat can move
  twice running. No payload change, and like every nearby game it is the
  existing turn read by a new game.
- **Mirabble's racks do not go on the air, for the same reason.** Both
  consoles deal one bag from `Mb::Net::tableSeed(session, both tags)`, so each
  knows every tile the other holds and will draw. A turn is one ply per tile
  -- letter and square, a twelve-bit word across `from` and `to` -- then a ply
  that says it is complete (or one per tile swapped, then one saying so), and
  the receiver applies it only through `Mb::apply()` / `Mb::swap()` against
  its own copy: a tile the other player does not hold is never played. No new
  field and no new flag -- a new meaning for the turn's existing bits, as Go's
  and Ludo's are; neither of the service's reserved words decodes as a ply.
- **A console that goes quiet pauses the game, and the service says when.**
  The second way a two-player game ends never arrives as a message -- a flat
  battery cannot send `nearbyEnd()` -- so `NearbyPlay::peerSilentMs()` reports
  the silence off the scanner's own `lastSeenMs`, and `NearbyWatch`
  (`src/games/`) turns it into Present / Away / Quiet (`PEER_QUIET_MS`, 15s) /
  Gone (the scanner's 45s TTL) and one card: waiting for whom, for how long,
  Keep waiting or End game. **Away** is the peer that is still heard but has
  said no move in this game for `PEER_AWAY_MS` (20s,
  `NearbyPlay::peerAwayMs()`): it lost the game, started another or switched
  Nearby off. Without it a console that looked perfectly present left the
  other player on "their turn" for ever. Every nearby game hooks the watch at
  the same two places; none may decide "too long" for itself. Nothing
  transmits for it: it is derived from the absence of what is already on the
  air, which is why it needed no agreement about what goes there. See
  `src/games/CLAUDE.md`.
- **A game that persists needs a way to be abandoned.** Chess writes its board
  to NVS after every move and on the way out, which is right -- young players put the
  device down constantly and a game that evaporated is a game they stop
  starting. But it retires the oldest exit there was: before this, walking away
  ended a game nobody could finish, and now walking away brings it straight
  back. So End game is not a nicety bolted on beside persistence, it is the
  other half of it. The same applies to anything else here that learns to
  remember an unfinished state.
- **A game across consoles belongs to the console, and only End game ends
  it.** The other console is playing *this console*, whoever is holding it.
  So Chess, Go, Backgammon, Sea Battle, Ludo, Mancala, Mosaic, Mirabble and Vepoly keep a nearby game's state in
  the console's own storage slot (`AppContext::saveConsoleBlob()`,
  `Board::CONSOLE_SLOT`), not the player's: it survives a change of player,
  it is kept for Guest through a power cut -- **the one thing written while
  Guest is active**, agreed with the maintainer, because the alternative was
  the other console waiting for ever on a game that no longer existed -- and
  it never overwrites a player's own game against the computer, which stays
  in the player's slot. Leaving the screen saves, and leaves the game's last
  move on the air so the other console still receives it; opening the game
  again carries on. `end()` calls `nearbyStop()` only outside a nearby game;
  a nearby game that is over calls `nearbyStopLater()`, which gives its last
  word a minute and then takes it down. Nothing but End game, the other
  console's ending, the game's own rules, or Ludo's host playing on without a
  console ends one: not the screen being left, sleep, the saver, a change of
  player or another game being opened. Each of the six saves under its own
  key; they all used `"game"` once, so playing one destroyed another's save.
  player or another game being opened. Each of them saves under its own
  key; the first five all used `"game"` once, so playing one destroyed another's save.
- **The air holds one turn, and the service knows whose it is.** A game left
  in the middle keeps its move on the air, so the turn can belong to an app
  that is not on screen. `NearbyPlay` records which app published it and
  `nearbyStop()` takes it down only for that app, so one game's lobby cannot
  remove another's kept move. A second nearby game that says a turn replaces
  the first game's -- the payload has room for one -- and the first says it
  again when its screen comes back; meanwhile its peer sees it as Away. A new
  game's session number comes from `nearbyFreshSession()`, which steps past
  every session this console still holds a turn for. **A known gap:** it
  knows only the turns in RAM, so a game kept in the console's slot whose
  turn was since replaced by another game's is in no table, and a later game
  with the same peer can be given its number. When the kept game reopens,
  its ply and legality checks are what refuse the other game's moves.
- **An invitation stands until it is answered.** It used to leave the air
  after six seconds, like a poke; the console that asked then waited for ever
  and the other player's late tap became a second invitation crossing the
  first. Agreed with the maintainer as a change to how long the existing
  broadcast lasts, not to what it says: it stays up until the first turn
  replaces it, `nearbyStop()` withdraws it (leaving the lobby does), or
  another replaces it. No game may time an invitation. Two consoles asking
  each other at once are settled by tag, with no clock: the greater tag
  accepts. And a lobby is told only about an invitation aimed at THIS console
  (`NearbySeat::inviting`); one aimed elsewhere is `asking`, which a lobby
  shows as busy and Ludo shows as a table to sit at.
- **A lobby shows who is there and what they are doing, from what is already
  on the air.** `NearbySeat` says whether a console is inviting us, asking
  somebody else, or in a game and with whom, all worked out from the
  advertisements every console already sends; nothing is transmitted to make
  a lobby. A move does not say which game it belongs to, so "in a game" is
  all a row can say.
- **Go states its rules and board size in the low four bits of the session
  number.** Agreed with the maintainer: it adds no byte and no field, it is
  what the console that invites says with a number it already sends. Each
  console used to play its own chips, so two consoles could play different
  games at each other.
- **A ready-made name is stored in English and translated as it is drawn.**
  `engine/PeerNames.h` holds the twelve, in one table: change a line there and
  in `lang/`. Wherever a console is called something -- a notice, a seat, a
  lobby row, an opponent -- that is `PeerNames::of(name, tag)`, never the
  stored name itself, or it reads English in the other languages. A game
  keeps the stored name in its save, not the drawn one.
- **Local peer names never reach the radio, and that is structural.**
  `Board::peerName()` / `setPeerName()` hold up to 8 labels of 10 characters in
  one NVS blob with a RAM mirror. `BleBeacon` does not read them and must never
  be given a reason to -- `buildPayload()` composes the advertised name from
  the family id and the hardware id, so the payload is identical byte for byte
  whether every peer is named or none is. A label reaching the air is a privacy
  defect, not a bug. They are **global, not profile-scoped**: `saveBlob()` is
  transparently profile-prefixed and Guest silently drops writes, so a guest
  naming a peer would watch it work and lose it. Setting one is **admin-only**,
  enforced in `NearbyApp::update()` rather than by withholding the chip --
  a chip is a drawing decision and enforces nothing, which is how every
  greyed-out Settings row stayed live once already.
- **A poke rides the beacon and displaces the score; it is not a fourth
  outbound flow.** There is no room for one: the sharing payload is *exactly*
  31 bytes, so `FLAG_POKE` swaps the four score bytes for a two-byte target and
  a one-byte nonce for `POKE_ADVERTISE_MS`. Three consequences are
  load-bearing. **Every field is gated on its own length** in `decode()` --
  version 2 tested game and score together, which a poke's shorter block
  answers wrongly for both, which is why `PAYLOAD_VERSION` is 3. **The nonce is
  what makes it an event**: the poke repeats for seconds because scan windows
  have gaps, and a receiver acts on a (device id, nonce) pair exactly once; it
  is never reset, or a second poke to the same peer would read as a repeat.
  **It is a broadcast** -- everyone in range hears who poked whom, only the
  target reacts -- and the docs must keep saying so rather than implying a
  private channel. The one identifier it carries is the target's own advertised
  id, so it adds an event to the radio, not a new kind of data.
- **A find is a poke that asks to be heard, and it spends a reserved flag bit
  rather than a byte or a version.** `FLAG_FIND` (bit 4) makes the target ring
  `Sound::Bell` on a cadence, blink its LED and wake its panel, for
  `ALERT_MS`. It adds nothing to a payload that has nothing to add to. **It
  does not bump `PAYLOAD_VERSION`, and must not**: `decode()` rejects the whole
  manufacturer block on a version mismatch, so a bump makes consoles either
  side of it invisible to each other in Nearby -- worse than the problem. That
  is safe here only because no length and no existing field changed meaning, so
  an older reader sees a poke and blips. **A future flag that moves a field
  does have to bump the version.** It is still a broadcast: everyone in range
  hears who is looking for whom, only the target rings.
- **Where the battery went is measured the same way on every platform, and a
  platform only answers what it can see.** `PowerProbe` is the interface:
  one `.cpp` per platform (`hal/PowerProbeEsp32.cpp`,
  `host/src/HostPowerProbe.cpp`), and an empty one still gets the analysis,
  because `PowerMonitor` falls back to the firmware's gauge and loop load. A
  field a platform cannot answer stays unknown and is shown as not measured,
  never as zero. It runs from boot, because a report of a flat battery arrives
  after the fact. The ledger is RAM and starts over on a reboot; nothing goes
  to NVS and nothing is transmitted. See `src/hal/CLAUDE.md`.
- **There are no audio files, and there must never be one.** Every sound the
  console makes -- the cues in `hal/Sound.h`, the four Cinnamon pad notes, and
  the spoken "Let's play Braino!" at boot -- is *generated* by `AudioSynth.cpp`
  (the cue tables themselves live in `BoardAudioCues.cpp`)
  from a script of struck-note, oscillator, noise and formant segments --
  the cues are the smooth set of pure, gliding tones the owner chose on
  2026-11-15. No WAV, no PCM
  table, no sample bank, and nothing decoded at runtime. This is a flash rule
  before it is an aesthetic one: one second of 16-bit 16kHz mono is 32 KB, so
  the vocabulary as recordings would cost more than the whole game catalogue's
  artwork, on a budget already above 85%. As synthesis it is under a kilobyte.
  The spoken phrase is a phoneme table, not text-to-speech -- there is no
  dictionary and there is no second phrase; adding one means writing its
  phonemes out by hand, which is the intended cost.
- **A set of sounds changes what the words sound like, never what they mean,
  and no board carries one.** Linux and Android have others beside the
  default, one file each in `host/src/soundsets/`, behind `GUME_SOUND_SETS`
  (`src/hal/SoundSets.h`); `host/src/HostSoundSets.cpp` has the one list of
  them and the one table of which set each theme plays under *As the theme*,
  so **a new theme needs a line there** or the build stops. The default's samples are held as they are by
  `test/host/sound_sets_test.cpp`, which also holds each set to its meaning,
  length and loudness, and `check_platforms.py --elf` keeps every symbol of it
  off the boards. A new cue needs a script in each set.
- **Mute is gated in exactly one place, `Board::playSound()`.** Every sound in
  the firmware goes through that door -- both beeps and the boot phrase
  included -- so a switch labelled Mute cannot leave something still audible.
  The RGB pulse is deliberately *not* gated: `beepOk()`/`beepError()` pulse
  before they call it, so muting takes the sound and leaves the light, which is
  the whole of the feedback on a codec-less board anyway. `soundEnabled()` and
  `volume()` are RAM-mirrored write-through settings because the first is on
  the path of every cue in every game.

  **Exactly one thing may change the switch itself, and it puts it back.** A
  find alert (see above) unmutes a muted console so that it can answer, and
  `NearbyPlay::dismissAlert()` restores it -- which is why every way an alert
  can end, a touch, the BOOT key, its own timeout and Nearby going off, funnels
  through that one function. Note what this is *not*: nothing reaches past
  `Board::playSound()`, so the invariant still holds literally -- a muted
  console is silent, and this console is briefly not muted. It is the same
  shape as `lockOnWake_`: a one-time override of a device setting, cleared in
  the one place that already decides the episode is over. If you need a second
  such override, be sure it can say the same two things.
- **A screen makes a noise through `playSound(Sound::...)` and nothing else.**
  `Board::beep(freq, ms)` is private on purpose. A shared vocabulary is the
  point -- `Coin` means the same thing in Whack-a-Mole as in Memory, and a game
  picking its own frequencies is exactly how that stops being true. Cinnamon's
  four pads are the one pitched exception and they are *in* the vocabulary for
  that reason. Adding a cue is adding a word to a language: do it when a game
  has something genuinely new to say, not when an existing cue is nearly right.
- **A cue is armed, never played.** `playSound()` copies a script and returns
  in microseconds; a dedicated task, `braino-audio`, generates the samples.
  Never write a blocking `i2s_write` on a render path -- a 300ms note is
  fifteen frame budgets and `Watchdog` will log the stall. `src/s3_diag.cpp`
  does block, correctly, because a bring-up probe has no frame budget.
- **Audio generation is on a task because a frame is not a deadline it can
  meet.** It used to run from `tickAudio()` in the loop, on the argument that
  the DMA holds 96ms against a 20ms budget. That holds for a typical frame and
  fails for the one that matters: a launcher page turn repaints the whole
  screen, which on the 4-inch panel outlasts the buffer, so the cue armed just
  before it was cut off mid-sound. A deeper buffer only moves the threshold --
  the worst frame is bounded by nothing. The task runs above the loop on the
  same core so it preempts the repaint, generates under `audioLock` and blocks
  *outside* it, so `playSound()` never waits on the DMA. This is the same move
  the responsiveness rule already prescribes for the battery gauge and the
  watchdog: **work whose deadline is not the frame's does not belong on the
  frame.**
- **The loop is watchdogged.** `Watchdog::feed()` is the first statement in `BrainoApp::loop()` and a frame over `TIMEOUT_SECONDS = 12` reboots the device. Anything that blocks the loop task for longer on purpose — a calibration wizard, a network round trip — must sit inside a `Watchdog::Pause` guard, or it will look exactly like a hang. See `src/hal/CLAUDE.md`.

## A theme is not done until every screen has been seen in it

**Adding or changing a theme means running these two, in this order, and
looking at what the second one writes:**

```bash
python tools/check_contrast.py          # every pairing, against the WCAG floors
python tools/gen_screens.py --themes    # docs/theme-sheets/<theme>.png
python tools/gen_screens.py --rings     # docs/theme-sheets/selector-rings.png
```

The check is arithmetic and catches what arithmetic can: text that cannot be
read on what it sits on. It cannot catch a glyph drawn in a colour the palette
never chose, and that is what nine themes shipped with -- a Home button painted
`TFT_WHITE` on Classic's white bar, so the button was simply not there; launcher
tile labels fixed white over a fill the theme picks, unreadable on three of
them; a battery badge in one of two greys chosen for Dark, invisible on
Pocket's green; primary buttons in a hard-coded web blue on all nine. Every one
of those looked perfect in the Dark mock-ups, which were the only mock-ups
there were.

The sheets render a representative set of screens -- launcher, About, Settings,
System Info, Scores, a game, a tracing canvas, the lock screen -- in each
palette. Read them for three things:

1. **Is every glyph still there?** A control that vanishes into its background
   is the failure this exists to catch, and it is invisible in a diff.
2. **Does anything look like it belongs to another theme?** A colour that does
   not move when the palette does is a constant that should be a role.
   `barText`, the tile fills, `radius` and `accent` were each found that way.
3. **Is the ink on a coloured fill readable?** Text over a themed fill takes
   `Ui::onFill()` / `Ui::onFillSoft()`, never a chosen black or white.

**Colour-safe makes one more promise, and it is looked at as well as
measured.** It is the theme for players who see colour differently, so
`check_contrast.py` puts it (every name in `CVD_SAFE_THEMES`) through a
simulation of protanopia, deuteranopia and tritanopia and holds right and
wrong 1.5x apart in luminance in every view, the tiles 1.3x and the accent and
warning 1.2x against both -- the colours, and the words `Ui::readOn()` draws in
them on each ground; and `--themes` writes `colour-safe-<kind>.png`
beside its sheet. Read those three for one thing more: are right and wrong,
and the three tiles, still different things? A screen that says which answer
was right only by naming a colour ("Green is correct") is relying on the one
channel this theme cannot promise -- in Colour-safe the right answer is still a
green, but say it in words or a mark as well when you write a new one.

A palette that passes the checker and fails the sheets is normal. The checker
is a floor; the sheets are the design.

## Adding a game or an app — the whole checklist

The old version of this list had five items, all of them code. Everything that
has since been shipped broken or stale was *outside* those five: the README game
table, the screenshot gallery, `docs/screens/`, the changelog. A game that
launches correctly and is invisible in every document describing the product is
not finished.

Work through all four groups. Nothing here is optional for a screen that ships.

### 1. Code — miss one and it fails silently or won't link

1. `src/games/NewGame.{h,cpp}` — subclass `AppGame` unless it is a privileged system screen.
2. In `src/catalog/GameListings.cpp`, add the game's listing: one `AppMetadata` block under a `/* <index>: <GameFile> */` line, and its accessor, a `LISTING()` line in `GameListings.h` (a constant, so that the table of apps stays in flash; a row that is not one does not compile). Blurbs render at font 1
   across ~292 px, so keep them under ~46 chars. Put the launcher icon,
   launcher index and default visibility in that listing, not in the registry and not in the game's `.cpp`.
2a. Its version, last in the listing: 1 for a new game. Raise it when a change makes the game
   play or look so that a player would call it another version -- never for a fix -- and add the
   row saying what changed to `docs/GAME-VERSIONS.md` in the same commit; `check_catalog.py`
   fails until the two agree. The rule is under "Each playable game has one listing" above.
3. If it records a score, declare one `AppScoreInfo` above the listing and point the listing at it.
3b. Say what the game owes a player who leaves in the middle: `keepsGame()` in every state the screen can be in (Ask, Quietly or No -- the rule is in `src/games/CLAUDE.md`), and `resume()` if it has a deadline or a stopwatch. Then leave it in the middle and come back, on the PC build or a board.
3c. If it asks questions at levels, make it a course rather than working a level out of the score: a `Course::Ladder` started from `courseLevel()` in `begin()`, `setCourseLevel()` when the ladder moves, a `QuestionDeck` for a level that can be numbered or `RecentQuestions` for one that cannot, and the level's real mistakes as the wrong options -- in a pure `<Game>Course.h` with a test in `test/host/`. The wiring is in `src/games/CLAUDE.md`, the invariant under "A quiz that teaches is a course" above.
3d. **A quiz says how it is asked anywhere else.** Give it a provider: a pure `<Game>Quiz.h` that makes one question at a level as a `Quiz::Question` (`src/engine/QuizQuestion.h`) out of the game's own course, and a `GUME_QUIZ(...)` line in `src/engine/QuizProviders.cpp`. Mix Bag then asks it with no change to Mix Bag. A game with no such questions gets a `GUME_NO_QUIZ("<id>", "<why>")` line there. `check_catalog.py` fails a game with neither, and `mix_bag_test.cpp` asks every provider hundreds of questions a level.
4. `src/games/GameInstances.h` — the game's class in the arena's list; `src/engine/AppRegistry.cpp` — its one-line accessor, written `Seat<NewGame, GameBuild::has("<id>")>::in(games)` like the others so a build can leave the game out, and a `metadataCatalogApp(...AppMetadata(), instance)` entry at the intended playable position.
5. `src/engine/AppRegistry.h` — update `PLAYABLE_APP_COUNT`.
5a. `src/engine/GameSubjects.cpp` -- the game's subject, one line. It is what
    puts the game in "Numbers" or "Board games" when the first-time setup gives
    a player a set of games; `check_catalog.py` fails without it.
5b. **The splash comes before the game is added, not after.** Every game
    opens on its own splash (`src/engine/SplashScreen.h`): its launcher icon
    doubled on its tile colour, its title, its subtitle and a bar that fills
    for 1.5 seconds; a press starts it at once. It is drawn from the metadata
    in step 2 and nothing else, so no game draws its own -- but that makes
    the metadata the splash, and a new game is not added to the bunch until
    its splash has been seen: open the game from its launcher tile on the PC
    build (step 14) and **look at it** in landscape and portrait, on the
    320x240 canvas and a large panel. The icon has to hold up at twice the
    tile's size, the title has to fit at font 4 and the subtitle at font 2
    (each drops one size before it is cut). `tools/check_catalog.py` refuses
    a game with no icon, an empty title or a subtitle that is not a sentence
    ending in a full stop, or either too long to fit; it cannot tell whether
    the icon looks right twice as big, which is why the look is a step.

### 2. Docs — the part that actually gets forgotten

6. `README.md` — a row in the right game table (what it is and what it
   builds), or a bullet under the system screens if it is an app.
7. `README.md` — an `<img>` in the matching screenshot gallery.
8. `CHANGELOG.md` — an entry under the unreleased heading.

### 3. Screens

9. `tools/gen_screens.py` — a render function plus an entry in `SCREENS` or
    `EXTRA_SCREENS`. Take the geometry from the game's own `Rect` helpers so
    the mock-up matches the device rather than approximating it.
10. Run `python tools/gen_screens.py` and **look at the PNG**. It is a
    generated image; nothing else will tell you it came out wrong.
10b. `tools/gen_gameplay.py` -- a sequence in `SEQUENCES`, named after the
    game's still, then `python tools/gen_gameplay.py <name>` and **watch the
    GIF**. The site plays it on the game's card (and on Home if the still is
    one of `HERO_STILLS`), and `gen_site.py` refuses to build while a game
    card has no animation or an animation has no card. Draw every state by
    giving the game's own `gen_screens` function a parameter whose default is
    the still -- the stills must regenerate byte-identical, which is how you
    know the parameter changed nothing -- never by redrawing the screen in
    the sequence. **No animation may show the number 13**, the maintainer's
    rule: the generator records every string drawn and refuses one containing
    it, so step a score or counter over it rather than drawing it.
11. `tools/gen_site.py` — nothing, usually. The Games tab shows one card
    per playable game: its still, its blurb from `AppRegistry` and its
    "What it builds" cell read from the README table in step 6, grouped by
    that table's heading. So the README row *is* the site copy -- write it
    for a parent deciding whether the game is worth a young player's time.
    `gen_site.py` and `check_docs.py` both fail when a game has no README
    row or no still. The still is `docs/screens/<game-id>.png` unless the id
    is in `GAME_STILL_ALIASES`, which `check_docs.py` reads too; add an
    alias only when the game's first screen is not named after its id. The
    Home tab is separate: six chosen stills (`HERO_STILLS`). Only if you want
    the new still to be one of those six, add it there with a
    `SCREEN_CAPTIONS` entry and take one out.

### 4. Verify

12. `pio run` — and put the new flash/RAM figures in `README.md` **and**
    `CLAUDE.md`. They are the two places that disagree.
13. `python tools/check_docs.py` — must be clean.
14. Build the host version with `-DBRAINO_TEST_HOOKS=ON` and look at the new screen there --
    `BRAINO_TAPS` walks to it, `BRAINO_SHOTS` photographs the firmware's own
    frame. No board, no lock. A build failure means the game reached for a
    platform call `host/shim/` does not answer yet: add the shim, never an
    `#ifdef` in the game.
15. Flash it and actually play it. Take the board lock first. The host build
    is not the panel: colours, SPI time and touch feel are only true there.
16. **Automated tests come with it, or it is not released** (the owner's
    rule, 2026-12-22). A new game, system app or any other `APP_REGISTRY`
    entry ships in the same change with:
    - a host test in `test/host/` of its rules, its course or its pure
      logic, whose header says which app it tests on a line of its own
      before the first `#include` -- `// Covers: <id>`, several ids
      space-separated -- and which `run_host_tests.py` builds and runs like
      every other. Where `docs/TESTS.md` is in the tree, the test counts
      only if a row whose status is `test` names it: a `hand` or `open` row
      proves nothing;
    - a play of its own in `tools/walk_test.py`, one by the remote's keys
      and one by the phone's touch pad: functions under
      `@plays("<id>", "keys")` and `@plays("<id>", "touch")`, each with
      `@part(covers="game:<id>", needs="keys controls")` under it (or
      `touch`: `tools/walk_parts.py`), which the walk
      runs when it opens the app's tile, so CI plays it on every pull
      request and the release gate before every tag. Opening the tile is
      not a play: every app gets that already.
    `tools/check_game_tests.py` fails on an app missing either. The games
    and apps that predate the rule are in `tools/game_tests_baseline.json`,
    and that list may only shrink: the checker fails on an id the file did
    not hold the day it was added (read from git), and on one that has
    earned its test and is still listed. Never add an id to it; a renamed
    game is a new id and needs its tests. Something only the hardware can
    show -- touch feel, colours on the panel, sound -- is step 15, not a
    reason to leave the rest untested.

### What you do NOT hand-edit

These derive from `AppRegistry` and update themselves. Editing them by hand is
how About fell six games behind in the first place:

- the **About** app's game list, count and blurbs
- the **Settings → Games** visibility list
- the **launcher** tiles and paging
- the **GitHub Pages site** — `tools/gen_site.py` reads the version from
  `AppVersion.h`, the game list and blurbs from `AppRegistry`, the build
  figures from `README.md` and the board name from `platformio.ini`. Edit
  `site/index.template.html` for wording and layout only; `check_docs.py`
  fails if a version number is typed into it. The game list, the game cards
  and the six-still wall are generated too, so do not add an `<img>`, a game
  name or a game description to the template — see step 11 above. The
  header (the mark, the links, Star on GitHub) is styled once, in
  `site/nav.css`, and its links are written once, in `gen_site.py`'s
  `NAV_LINKS`, which `render_nav()` turns into each page's `{{NAV}}` with
  that page marked, for all seven pages; change it there and look at every
  page from 320px to 1920px wide, because no check can see a layout

### If it is a system app rather than a game

Everything above still applies, plus:

- It **lays out against the panel it is on.** Read `tft.width()` /
  `tft.height()` at render time, never `SCREEN_WIDTH` / `SCREEN_HEIGHT`: the
  same screen runs at 320x240, 480x320 and on the Linux panel. Whether it
  also supports portrait is decided for that screen (see "Rendering model").
- If it touches a radio, stores data, or changes what leaves the device, the
  **About radios page** and the **README privacy section** are part of the same
  change — and About must *read* the state, not restate it.

## Rendering model

App-facing rendering uses `Ui::Renderer`: a driver-free RGB565 primitive
interface implemented on hardware by `Ui::TftRenderer` over `TFT_eSPI`. HAL
bring-up, calibration and BMP blitting may still use the raw panel driver, but
games and shared UI helpers should not. There is still no framebuffer. A full
320×240 wipe pushes ~150 KB over SPI — roughly 30 ms of visible blanking —
which is why `Game` carries two levels of invalidation:

- `markDirty()` — content changed; repaint moving parts only.
- `markFullDirty()` — layout changed; repaint background/chrome too.

**A FULL REDRAW IS THE EXCEPTION, IN EVERY GAME. Earn it.**

`markFullDirty()` clears the screen and repaints the chrome: ~150KB over SPI
and roughly 30ms of visible blanking, which is one and a half frame budgets.
Doing it to change a few pixels is not a lost optimisation, it is a **visible
flash** in the player's hand, and on a screen that updates often it is the
first thing anybody notices.

Before reaching for it, ask what actually changed on the panel:

- **Something appeared?** Draw it. Nothing needs erasing, so nothing needs
  clearing: overdraw it and touch nothing else.
- **Something moved?** Erase its own box and repaint the guide over that box.
  Derive the box from the geometry that drew the thing; never type in a
  rectangle. Drawing functions that paint exactly what is already there in the
  same colours are **idempotent**, so re-running one whole is visually a no-op
  outside the box you cleared, which is usually cheaper and always simpler than
  working out precisely which pieces overlapped.
- **Something animating on its own clock?** Make it change colour rather than
  size. A marker that never grows never has to be erased, which is what keeps
  the incremental path available at all.
- **The scene genuinely changed** (a new question, a new letter, a new screen,
  an end-of-game banner)? *Then* repaint fully. A stable picture is worth the
  frame it costs when the whole picture is new.

This is not theoretical. `LetterTracer`'s direction arrow was first written to
`markFullDirty()` whenever it moved, on the reasoning that a moving arrow
changes the picture's shape and turns are rare. Turns are not rare: a
three-letter joined word has about eleven, so tracing one word cleared the
screen eleven times, and it was reported from the device as the screen
flashing. The fix was fifteen lines (erase the arrow's own box, repaint the
ghost and the dots over it) and the reasoning that produced the bug was a guess
about frequency that was never checked.

The same rule holds for the top bar: route clock and battery changes through
`requestChromeRender()`, not `requestRender()`. A notice is neither:
`requestBannerRepaint()` is all it asks for, and `settleNotice()` repaints the
notice's own place and no more.

- `render()` should guard static chrome behind `if (needsFullRender())` and draw dynamic parts unconditionally.

These three are `protected`; the public surface is `needsRender()`, `clearDirty()`, and `requestRender()` (which forces a full repaint, used when returning to a screen). First paint is always full.

**A partial repaint's clear rectangle must be derived from what it has to avoid, never typed in.** This is the most expensive mistake in this codebase to *see*, because the code reads correctly and the wrong pixels appear only after some other element redraws. `TimeGame` has now produced it twice. Its score header cleared two 140px-wide strips -- far wider than the text needed -- while the clock dial spans x=113..207, so every score change erased 37px off each shoulder of the clock and left the face as a narrow strip with square bites out of it. It happened on the first frame, on every board, from the day the screen was written; the 4-inch panel simply made it 48px a side. The same screen had already been caught clearing a prompt strip that took the bottom off two answer buttons.

So: write the geometry once, at file scope, and derive every clear rectangle from it with a few pixels of daylight -- `HEADER_W = CLOCK_CX - CLOCK_OUTER - MARGIN - GAP` rather than `140`. Leave a `static_assert` where the derivation could collapse. Exact adjacency is not good enough on a scaled panel: positions scale by their axis and radii by the smaller of the two, and each rounds independently.

**And note that `tools/gen_screens.py` cannot catch any of this.** A mock-up draws elements in isolation, in the order the generator happens to use, with no clear rectangles at all -- so an ordering bug or an erase-over is invisible in it by construction. The Time mock-up also omitted the question label entirely, which is how a dial printed over that sentence survived every screenshot review. When a screen looks right in `docs/screens/` and wrong on the panel, this is the first thing to suspect.

**Clip scrolling content with `tft.setViewport(x, y, w, h, false)`** and reset it after. Skipping rows that fall entirely outside the viewport is not enough — the row straddling the edge still draws in full and smears into the chrome above it, which is what System Info did into its own tab strip. `vpDatum=false` keeps drawing coordinates absolute, so nothing else in the draw loop changes.

Most games still repaint wholesale. Cinnamon is the reference for partial redraw — it was also a photosensitivity concern at full-flash rates, so prefer partial redraw for anything that updates rapidly.

Playable games are authored against a fixed 320×240 landscape canvas, which `ScaledRenderer` fits to the panel `PanelSize` reports -- a whole scale centred from twice the canvas up, the fractional fill below it. Launcher and system/UI apps support portrait (`LayoutMode::Vertical`; the launcher is 2x3 in landscape and square in portrait: 3x3 where three columns beside the A-Z rail are each at least `MIN_DENSE_TILE_W` (85px) wide -- the 4-inch board, and the Android tablets, whose UI scale comes down until the layout's short side is 320 (`AndroidWindowFit::SHORT_SIDE_MIN`: 512x384 on the Galaxy Tab A, 640x360 on the Portal+) -- and 2x2 on a 240px panel; `LauncherLayout::grid()` is the one answer to "how many columns and rows", read by the tile rects, the page size and the tile colouring alike; in either orientation a subtitle too wide for its tile goes onto two lines rather than being chopped -- landscape had one line, which on a 320x240 board cut every subtitle to about thirteen letters, and two subtitles that still did not fit in two lines there were said in fewer words, the type scale's last resort).

**System/UI apps** (Settings, Wi-Fi, System Info, Profiles, Scores, Progress, About, Nearby, and any future app-style screen beyond the playable game catalog) read `tft.width()` / `tft.height()` at render time rather than the compile-time constants `SCREEN_WIDTH` / `SCREEN_HEIGHT`, and lay themselves out against them: the same screen runs on every panel size.

**Portrait is decided screen by screen, not owed by every screen.** The rule used to be that every system app must work in both orientations, and Settings and Wi-Fi were listed as violating it. The maintainer withdrew it when closing issue 22 as not planned: no supported board has a gyro, so orientation is a setting somebody chooses rather than how the console is held, and some screens -- the status row is the clearest -- are better in landscape because of screen space, not taste. So a screen that reads better in one orientation may say so (Settings is always landscape). What already works stays working: the launcher, the lock screen and the saver lay out against the live size in both orientations and must keep doing so. Reopening portrait for a screen is its own issue for that screen. Use `Ui::drawTab()` + `Ui::drawTabBaseline()` for multi-section content; the tab strip width adapts by dividing `tft.width()` at render time.

## Layout

```
include/BoardProfile.h    the contract every board fills in
include/BoardConfig.h     selects one profile; derives SCREEN_* from it
include/BuildStamp.h      branch/commit/build-time accessors
include/GameBuild.h       which games this image carries the code of
include/FirmwareVersion.h FIRMWARE_VERSION: the version plus +<device>
include/boards/           one header per supported board -- the ONLY place
                          in the tree that names a GPIO
include/emulator/         esp32-qemu.h: env:qemu's profile, a board for
                          Espressif's QEMU rather than a real one;
                          esp32-qemu/: its panel, touch, keys, flash
                          guard and what fills its storage
include/AppVersion.h      the version and the product's name
include/UpdateChannel.h   the update check's one compiled-in address
src/main.cpp              bringup entrypoint + normal app setup/loop
src/BuildStamp.cpp        which build this is; recompiled every build
src/wifi_diag.cpp         standalone radio test (env:wifidiag only)
src/s3_diag.cpp           standalone ESP32-S3 bring-up probe (env:s3diag only)
src/diag4.cpp             standalone 4-inch ST7796 bring-up probe (env:diag4 only)
src/battery_diag.cpp      standalone battery bring-up and calibration tool
                          (env:batdiag and its siblings only)
src/audiodiag.cpp         standalone DAC audio bring-up probe (env:audiodiag
                          and its siblings only)
src/catalog/              GameListings: every game's listing (title, icon,
                          blurb, score, place), apart from the game's code
src/engine/               Game, LauncherApp, GameCatalog, AppRegistry,
                          AppCapabilities.h (what an app may do, and who
                          may open it), NearbyPlay + NearbySession (the
                          two-player half; both over NearbyPlayState.h) +
                          NearbyArrivals (one notice for the consoles that
                          arrive together) + NearbyNews (when an arrival or
                          another console's game is told; both pure,
                          host-tested), PartyRoom (the group games'
                          seats and buzzes; pure, host-tested), PinTries
                          (three wrong PINs, then a wait, from the serial
                          console or a phone), IdleClock (when the console
                          goes idle and when an administrator's session
                          ends, which a room playing on its phones does not
                          put off; pure, host-tested), ScreenKind (is a game up, or
                          a pad that asks for the PIN; pure, host-tested) +
                          AppRuntimeOnScreen (the runtime's answer, which the
                          host asks before a phone may press), TouchSwallow
                          (which touches are the new screen's after a change
                          of screen; pure, host-tested), Entropy (the
                          hardware RNG, for the games that are randomness),
                          AppRuntime, AppRuntimeLock, AppRuntimeNotify (which
                          notice is up, and where it goes),
                          AppRuntimeIdentity,
                          AppRuntimeSelector (the d-pad's selector, on a
                          board with keys), AppRuntimeControlsLog (the
                          screen in words, for a test in the emulator
                          alone), AppRuntimeLights (the
                          console's light test),
                          AppRuntimeConsole (+Settings, +Profiles),
                          AppRuntimeContext (the calls every screen makes,
                          mostly hand-offs to Board), AppRuntimeLauncher
                          (+Tiles, +Rail: the home screen, one tile, the
                          A-Z rail), AppRuntimeScreenSaver (the saver and
                          the idle path), AppRuntimePose (the screen
                          turning with the device), AppRuntimeNearby (the
                          nearby calls, forwarded), AppRuntimeWasm (games
                          from a card, and the console's `wasm`),
                          AppRuntimeProgress (what was played, into the
                          player's record) + Heard (the note a game leaves) +
                          PlayRecord (weeks of counts) + PlayTable (what each
                          level teaches) + PlayInsight (what
                          Progress says of them, and its rules; all pure,
                          host-tested),
                          AppRuntimePractice (which practice record, and
                          when it is written) + PracticeLog (a player's
                          days at each level; pure, host-tested),
                          AppRuntimeKeep (the game a player left) +
                          KeptGames (the table of games left, and
                          which one the arena holds; pure,
                          host-tested) +
                          CarryOnScreen (the question asked on the way
                          back into it), SplashScreen (the card a game
                          opens with, made of its metadata),
                          AppRuntimeSetup (when the first-time setup opens,
                          and the one way it ends) + SetupFlow (its order,
                          resume and who is asked; pure, host-tested) +
                          SetupScreen, SetupDraw, SetupSteps, SetupEntry,
                          SetupPlayers and SetupTour (one screen: steps and
                          presses, the frame, the one-choice steps, names and
                          PINs, players and their games, the tour) +
                          SetupFooter (the four buttons under a step in one
                          row; pure, host-tested) +
                          TourCard (where a page's card goes and how many
                          lines it holds; pure, host-tested) +
                          GameSubjects (the subject each game is in) +
                          GameSets (what one press gives a player: never a
                          game from a card; pure, host-tested),
                          GameNeeds (what a game needs beyond pressing),
                          UnplayableGames (which are not played here, and
                          whether the launcher lists them; pure,
                          host-tested),
                          GroupGames (+GroupGamesEsp32: the group games'
                          tile, on a console with HDMI and no board),
                          Compatibility (the words for each need and the
                          consoles that give them; pure, host-tested) +
                          CompatibilityScreen (what a dimmed tile opens),
                          SearchScreen (the launcher's search) + GameSearch
                          (which titles the letters find; pure, host-tested),
                          ConsoleText, ConsoleReply (a reply a line in
                          one write),
                          ScoreCatalog, Progress,
                          Savers (the screen savers beside Pong),
                          ScreenArena (the static RAM the open system
                          screen, and the game open or last left, are
                          built in; pure, host-tested),
                          RecentQuestions, Course (the kept level and
                          the deck that turn a quiz into a course; pure,
                          host-tested), QuizQuestion (one question of any
                          quiz, in one form; pure) + QuizProviders (which
                          games give them), ContentLoader
src/games/                one or more files per game (tools/game_libs.py
                          says which) + GameInstances.h +
                          LetterTracer (the finger-tracing engine Trace,
                          Cursive and Likho share: logic, Draw, Arrows, Words, Copy
                          (the copy where the hand is not) and a Layout
                          header, over TracingHand (which hand, and when the
                          buttons sleep; pure, host-tested)), CursiveGlyphData and
                          LikhoGlyphData (generated) + LikhoRows (which rows of
                          the barakhadi are written; pure, host-tested) +
                          Country/State, Maze and Trace data.
                          Wi-Fi is WifiApp (phases, input, drawing),
                          WifiPassword (the password phase) and
                          WifiConnect (scan, join, rejoin); Profiles is
                          ProfileApp, ProfileDraw, PlayerBubbles (where the
                          picker's bubbles stand and their colours; pure,
                          host-tested), ProfileRename,
                          ProfilePin (the admin PIN pad) and ProfileLook (a player's own
                          theme and saver).
                          MathCourse, MultiplicationCourse and
                          CountingCourse are those three courses'
                          levels, questions and wrong options -- pure
                          headers, host-tested beside Course in
                          test/host/.
                          Money is MoneyGame (flow, input, the money a
                          player picks) and MoneyDraw over MoneyLayout,
                          MoneyArt (every coin's and note's colour in
                          circulation) and MoneyCourse (six currencies'
                          coins, notes and levels; pure, host-tested).
                          Circuits is two .cpp against one header --
                          CircuitsGame (flow, input) and CircuitsDraw,
                          sharing CircuitsLayout.h -- over CircuitSim (the
                          circuit worked out by nodal analysis) and
                          CircuitsCourse (levels, puzzles, verdicts),
                          both pure and host-tested.
                          Each quiz's provider is its ...Quiz.h (Elements'
                          is ElementsQuestions.h), with a .cpp where it
                          has a picture. Mix Bag is MixBagGame (flow),
                          MixBagDraw and MixBagResult (the chart, the last
                          thirty days) over MixBagLayout, MixBagDeal (whose
                          question is next) and MixBagRun (its levels, the
                          misses, the clock, the score); the last two pure,
                          host-tested.
                          SystemInfoPower is System Info's Batt tab,
                          SystemInfoTraffic its Traffic tab (every request
                          to the internet in the last 31 days).
                          Settings is three .cpp against one header --
                          SettingsApp (tabs + routing), SettingsPanels
                          (the tab bodies), SettingsPin (the PIN pad).
                          Ludo is six .cpp against one header -- LudoGame
                          (flow, input), LudoBoard (the board), LudoPanel
                          (the side panel), LudoLobby (both lobbies),
                          LudoTable (play across consoles) and LudoSave --
                          over LudoRules (the rules, the computer player and
                          the table protocol, pure C++ with no Arduino).
                          Backgammon likewise: BackgammonGame (flow, input),
                          BackgammonDraw, BackgammonNet (the nearby game),
                          BackgammonSave, over BackgammonRules and
                          BackgammonAi (pure, host-tested).
                          Chess is seven .cpp against four headers -- ChessGame
                          (flow, input), ChessDraw, ChessSprites (the pieces),
                          ChessNet (the lobby and the nearby game), ChessSave,
                          over ChessRules (the rules) and ChessAi (both
                          computer levels), which are pure
                          C++ with no Arduino and are host-tested; Sea Battle is four: SeaBattleGame
                          (flow, input, the fleet), SeaBattleDraw,
                          SeaBattleNet, SeaBattleSave.
                          LevelGoal is the six dots, and the words, that
                          say how far a course's next level is; every game
                          with a Course::Ladder draws it.
                          NearbyWatch is the pause every nearby game shares
                          when the other console goes quiet.
                          GoRules (the rules, scoring and the wire encoding)
                          and GoAi (both computer levels and the dead-stone
                          estimate) are pure and host-tested, like
                          Backgammon's.
                          MancalaRules (the sowing, captures and the
                          computer) is pure and host-tested too; the
                          screen is MancalaGame (flow), MancalaDraw and
                          MancalaNet (the nearby game) over MancalaLayout.
                          Mosaic is MosaicGame (flow, input), MosaicDraw
                          (the table), MosaicScreens (lobby, How to play,
                          result), MosaicNet (the nearby game) and
                          MosaicSave, over MosaicArt.h (every rectangle and
                          the tile hues) and MosaicRules (the rules, the
                          computer and the wire encoding; pure and
                          host-tested).
                          Mirabble likewise: MirabbleGame (flow, input),
                          MirabbleDraw, MirabbleNet (the nearby game),
                          MirabbleSave, over MirabbleRules (the rules, the
                          computer's search and the wire encoding) and
                          MirabbleWordTable (generated by
                          tools/gen_mirabble_words.py) and
                          MirabbleEasyWordTable (Easy's everyday words,
                          generated by tools/gen_mirabble_easy_words.py),
                          pure and host-tested.
                          Vepoly likewise (its files and id keep its first
                          name): MicroPolyGame (flow, input,
                          the hop), MicroPolyDraw, MicroPolyNet (the lobby
                          and the nearby game), MicroPolySave, MicroPolyTrade
                          (the deal sheet), over MicroPolyRules (the rules,
                          the Lucky deck, the bank's loans, the computer and
                          the wire encoding) and MicroPolyDeal (how a
                          computer haggles over a street), pure and
                          host-tested.
src/hal/                  Board bring-up, BleBeacon (the radio) +
                          BleBeaconPayload (the one description of what goes
                          on air, and decode(), its exact inverse),
                          BleScanner, BoardAccess facades,
                          per-concern HAL units, AudioSynth (the synthesiser,
                          pure and host-tested) + BoardAudio (its task) +
                          BoardAudioBackend (codec, I2S, amp) + BoardAudioCues
                          (every cue and the spoken phrase),
                          Sound.h (the cue vocabulary), SoundSets.h (the
                          sets beside the default, on Linux and Android;
                          constants on a board), BoardButton (the BOOT
                          key), GameVisibility (which games a player sees,
                          keyed by id; pure, host-tested), PixelLed (the
                          status LED where it is one WS2812 pixel) +
                          PixelCode (what it is sent; pure, host-tested),
                          DataFiles (whole
                          files for what is too big for NVS: the practice
                          records) + DataRoom (is there room for one more,
                          and which goes if not; pure, host-tested),
                          UpdateGate (when the update check may
                          run; pure, host-tested), BoardUpdate (is a newer
                          firmware available -- a notice, never an OTA),
                          PlayerLook (a
                          player's own theme and saver, or the console's;
                          pure and host-tested), StartLevels (a new
                          console's sound and brightness; pure,
                          host-tested), LevelSlide (a level's
                          minus and plus: each step applied at
                          once, stored once; pure, host-tested), TrafficLog (every
                          request to the internet, kept 31 days; pure and
                          host-tested) + BoardTraffic (its NVS key and
                          lwIP's SNTP answers), PowerProbe (what each
                          platform implements) + PowerMonitor + PowerLedger
                          (where the battery went) + PowerLogLine (its
                          `[power]` line, in one write), SystemSuspend (Deep
                          sleep, where a platform can), CardProbe
                          (what is in the card slot before a card is
                          mounted) over CardFormat (is it FAT32; pure,
                          host-tested), RadioRest (the
                          rest between a radio going quiet and its memory
                          given back; pure, host-tested), WifiAway (who
                          wants Wi-Fi away) and JoinAgain (a join the router
                          refused, asked for again; both pure, host-tested),
                          SleepPower (the
                          clock and the Wi-Fi station while the panel
                          sleeps), RadioDuty (+BoardRadioDuty: whether the
                          station stays joined or starts only for the
                          firmware's own network work), DevicePose (which
                          way up a device with a motion sensor is held),
                          ScreenTurns (whether the screen can be turned at
                          all), PanelLamp (whether the light behind the
                          screen is ours to set), LevelReach (whether
                          Settings' brightness and volume reach the whole
                          device, and the words where they do not),
                          SecretStore (how the Wi-Fi password is
                          kept, for About), ScreenPin (keeping the screen
                          on Braino: Android's pinning and device owner;
                          the answer is BoardKiosk), HearNearby (whether the
                          platform lets this console listen for others, and
                          the words where Android does not; its decisions
                          pure, host-tested), LauncherText (the launcher's writing sized
                          for one way up or both), PhoneLink (whether
                          phones are offered as controllers), SystemFacts
                          (what System Info says about the machine) -- each
                          of these interfaces with its ...Esp32.cpp here
                          and its host one in host/src/, BoardStorage, storage
                          maintenance, TouchTypes, BoardKeys (the keys,
                          as one held set: HeldControls), ControlJobs
                          (what each button is for -- shared with the
                          Linux host), BoardExpander (the Core's AW9523s:
                          one driven, one parked as inputs),
                          PlayAbilities (what the platform's controls do
                          comfortably: every game's needs on a board, the
                          console profile's `plays` on Linux),
                          PanelSize (how big the panel is: the profile's
                          on a board, found at start-up on the host),
                          BoardModules + modules/ (what is clipped on,
                          found at boot: the module table and one driver
                          file a module -- keyboard, gamepad, fuel gauge,
                          the three Expand modules), Clock, Watchdog
src/ui/                   Renderer, TftRenderer, Type (the type scale:
                          Display, Text, Caption), ButtonText (the size and
                          lines a button's label takes so it is whole; pure,
                          host-tested), WrapLines (Ui::wrapLines(), apart
                          from Ui.cpp so a host test can wrap by it),
                          Lang (the language the screens
                          are in, and tr()) + LangText (how translated text
                          is encoded and where it may be cut; pure,
                          host-tested) + LangFont (draws the letters the
                          panel's fonts lack) + LangStrings and LangGlyphs
                          (generated from lang/*.po by tools/gen_lang.py,
                          read through LangTable.h),
                          ClockArt (the drawn clocks:
                          stroked figures, flip, analog, digital),
                          PaintClip (the arithmetic of
                          the renderer's paint clip), TypeZoom (how much
                          each size of text grows on a stretched game
                          canvas: less for the larger on Android), Ui,
                          HeaderSigns (every sign of a header, drawn by one
                          rule; host-tested), Keypad, NamePad (naming a console
                          nearby: the ready-made names and a keyboard for
                          a d-pad; pure, host-tested),
                          TypingPanel (a text field with the keyboard
                          typing: no keypad, and the button that brings it
                          back), ModeCards (the ways to play a game, a
                          card with a picture for each),
                          LauncherIcons + LauncherIconArt (the
                          palette, box and strokes they are drawn in),
                          LetterRail (the A-Z rail as arithmetic; pure,
                          host-tested), RowList (System Info's scrolling
                          rows, in fixed buffers), ScaledRenderer (the game
                          canvas stretched to the panel),
                          FocusRecorder (the controls on the panel, as
                          drawn), FocusMath (where the selector goes next) and
                          StopPlacement (when it is put somewhere; both
                          shared with the Linux host), RingColour (the
                          selector ring's two tones, measured; pure,
                          host-tested), GreyRenderer (a dimmed tile in black,
                          white and grey; host-tested),
                          LauncherLayout, TileText (where a tile's title
                          and subtitle stand, and how many lines a tall
                          language's subtitle takes; pure, host-tested),
                          LogoMask (generated -- the product
                          mark, as a one-bit silhouette), PanelArt (the mark
                          drawn by a platform that can do better than the
                          mask), Stops (what a
                          screen says about its board: whether the d-pad's
                          selector may stop on it just now)
src/wasm/                 games from a card (behind GUME_CARD_GAMES):
                          CardGame (the listing and the save names) and
                          CardGrant (who may play one; both pure,
                          host-tested), CardLook (when a board lists its
                          card again; pure, host-tested), WasmApp (loads a game and links what
                          it may call), WasmDraw and WasmPlay (those calls),
                          WasmGuard (the three-second limit), WasmDepth (how
                          deep a game may go, and how much stack a board
                          gives it; pure, host-tested), CardSaves (the best
                          score, held until there is room to write it;
                          pure, host-tested), CardFiles (a game's
                          data files; pure, host-tested), WasmBudget (how
                          much of a console's memory a game takes and what
                          must stay free; pure, host-tested), WasmMemory
                          (what is free, the chip's own and a board's extra),
                          WasmPicture
                          (did a game draw its screen again after a wake;
                          both pure, host-tested), WasmShelf and
                          WasmFiles (what the card holds, and watching it),
                          WasmStack (the interpreter's task), WasmRun (the
                          run the screen and its calls share), WasmClip,
                          WasmLog and CardBench (where a drawing
                          call may land, how much a game may make the
                          console write, what a bench console does
                          differently; pure, host-tested), SdMark (the SD card drawn on a
                          card game's tile; the header's is a sign,
                          src/ui/HeaderSigns), ExpansionsApp, CardScores
wasm/                     braino.h, the API a card game is written against,
                          and example card games
lang/                     the translations, one .po a language; every entry
                          marked fuzzy is a machine draft nobody has read
tools/                    gen_screens.py + header_signs.txt (the header's
                          signs, as header_signs_test drew them, for the
                          mock-ups) + screen_art.py (its fonts and
                          artwork, and how a picture is saved) +
                          check_screen_art.py, gen_site.py, check_docs.py,
                          console_games.py (which games each kind of
                          console plays: the images' custom_games_out and
                          GameNeeds against each console's abilities; the
                          site's counts come from it),
                          gen_lang.py (lang/*.po into the firmware's tables;
                          needs HarfBuzz and FreeType, so Linux or WSL) +
                          check_lang.py + lang_catalog.py (the strings the
                          source asks for) + lang_fit.py (how wide each may
                          be) + lang_font5x7.py (the small font's accented
                          and Cyrillic letters),
                          doc_pages.py (PRIVACY.md and docs/RESEARCH.md
                          rendered as site pages; a broken relative link
                          fails it),
                          gen_site_anims.py (the animations on the site's
                          Privacy and Get started cards -- look at every one
                          after regenerating),
                          gen_board_launch.py (Home's three boards, each
                          launching a game -- site/assets/boards-launch.webp,
                          drawn over boards-braino.png),
                          gen_pi_tv.py (the Pi beside an LG OLED drawn
                          from a photograph, showing the PC build's launcher --
                          site/assets/devices-lineup5.jpg, from
                          tools/lineup/),
                          gen_gameplay.py (each game's mock-up, played --
                          docs/gameplay/*.gif, shown on the site; watch
                          every one after regenerating),
                          gen_tv_screens.py (the group games, the join card
                          and the phones' page, taken from the PC build
                          into docs/screens/tv/ and phone/ -- look at every
                          one after retaking),
                          gen_design_art.py (the diagrams of docs/DESIGN.md,
                          docs/design/*.svg),
                          gen_logo_mask.py (the product mark, from
                          tools/braino-badge.svg -- writes a preview that MUST
                          be looked at),
                          gen_cursive_glyphs.py (cursive letterforms, from a
                          GPLv3 dotted teaching font -- writes a preview sheet
                          that MUST be looked at),
                          gen_likho_glyphs.py (Likho's letters, matras and
                          words, from the strokes in hindi_strokes.py) +
                          gen_hindi_sheet.py (those strokes on one sheet, for
                          a person who writes Hindi to look at),
                          gen_board_docs.py (each board's pin table and
                          diagram in docs/boards/; --check fails if stale),
                          gen_country_facts.py, gen_country_names.py and
                          gen_elements.py (the country and element tables
                          under src/games/), gen_chess_sprites.py and
                          gen_body_art.py (Chess's pieces and Human Body's
                          figure, from the SVGs beside them) +
                          host_shape_art.py (the same shapes as vectors for
                          the PC build), gen_party_world.py (the group
                          games' world map, host/src/PartyWorldMap.cpp),
                          gen_sharp_art.py (the flags and state outlines,
                          large, for Linux and Android only, from the
                          original drawings),
                          gen_poster.py (the site's A2 posters),
                          gif_timing.py + check_animations.py (no 13 in an
                          animation's timing either),
                          check_boards.py, check_catalog.py +
                          app_registry_parser.py (the registry and the
                          listings, read for the checkers),
                          game_libs.py (which files make up each game --
                          the only list) + games_out.py (leaves the games an
                          environment names out of its image) +
                          check_game_libs.py,
                          check_contrast.py (every theme's colours against
                          the WCAG floors),
                          check_platforms.py (one src/ for every platform:
                          no platform #if, an implementation per platform,
                          Attaky code only in the Attaky image),
                          check_privacy.py (the closed list of outbound
                          flows), run_host_tests.py (every test in
                          test/host/),
                          check_frame_rules.py, check_type.py (a screen
                          names a type role, never a font number; a
                          ratchet; each ratchet's counts are its
                          *_baseline.json, lang_baseline.json among them),
                          check_about.py (every platform named in the
                          README's opening, the site and the About box;
                          every release has its cards),
                          check_linux_images.py (every Linux image of one
                          processor family builds the same Braino),
                          check_phone_page.py (the phone page's script runs
                          on every screen and group game),
                          elf_size.py (the flash and RAM figures, read out
                          of a built ELF), check_identifiers.py (no MAC,
                          public IP or home folder may reach this repo, nor
                          a log that names a console -- see the rule
                          above),
                          check_licenses.py (every file states its licence,
                          its holder and what reuse requires; --fix writes
                          the missing ones, and every generator imports its
                          header_for()), check_credits.py (every
                          library a build compiles in, and every part of
                          the ESP32's platform, is credited, with its
                          holders, and its licence texts are kept; --map
                          reads what is in an image from its linker map;
                          third_party.py is the list, and writes
                          THIRD-PARTY-LICENSES.txt for a release and the
                          installer from third_party/licences/, the texts
                          byte for byte), check_scripts.py (every
                          script that is run directly is executable in
                          git; fix one with git update-index --chmod=+x),
                          build_stamp.py,
                          envs.py (which environments are the product and
                          which are bench probes -- the only list),
                          card_inputs.py (which files of each card image
                          are the OS, and which only an ESP32 compiles --
                          the only lists) + find_os_base.py (which stored
                          base a run may build on) +
                          check_card_inputs.py,
                          check_ci_inputs.py (a change to what a CI job
                          runs starts that job),
                          choose_tests.py (how much of the PC build a change
                          walks, and why, in plain words) +
                          check_choose_tests.py,
                          pc_tests.py (every test of the PC build, run side
                          by side -- the only list),
                          ready_to_release.py (has everything run on dev's
                          newest commit; the night starts what has not),
                          build_pi_images.sh (both Raspberry Pi card images
                          from one commit, never one without the other),
                          about_fit_test.py (every About screen of the PC
                          build, each language, both board sizes: no line
                          on a control or under the outline),
                          quiz_fit_test.py (every quiz with a level, each
                          language, a tablet's text: nothing over a line of
                          words),
                          walk_test.py (every screen of the PC build walked
                          with a remote's keys; run before handing anybody a
                          Linux image) over driver.py (what a test may ask
                          of a platform) + driver_pc.py (the PC build's) and
                          driver_esp32.py (env:qemu's),
                          driver_android.py (Google's emulator, started by
                          android_emulator.sh) and driver_pi.py (a Pi card
                          in QEMU); android_crash_test.py and
                          pi_crash_test.py kill Braino to show that a
                          crash on each is seen; and
                          walk_parts.py (what each part covers and needs,
                          and the runner that leaves out and says so) +
                          check_walk_parts.py,
                          walk_consoles_test.py (short starts of it as a
                          Raspberry Pi and as a console that takes no
                          cards, checking what each must not show),
                          phone_guard_test.py (what a phone may do to the PC
                          build: one that never typed the code on every
                          screen, and every way to get PINs past the wait;
                          the join card it gets there by; what a room
                          playing does to the idle time; and what a phone
                          sends a slow console),
                          test_switches_test.py (every variable a test sets:
                          ignored by a product build, honoured by a test
                          build),
                          pi_qemu_smoke.sh (boots a Pi image in QEMU until
                          Braino answers `identify`),
                          esp32_qemu.py (fetches Espressif's QEMU, starts
                          an ESP32 image as far as its app, boots
                          env:qemu until Braino answers `identify`, and
                          walks every screen of it with screendumps, and
                          fills its data storage and writes once more),
                          check_emulator_walk.py (that walk, run on a
                          stand-in for the console with its clock turning),
                          check_on_chip_send.py (how on_chip.py sends a game
                          over a serial port that loses a line),
                          pack_pi_update.py (a Pi card's update that keeps
                          the players: its boot and system partitions,
                          which host/card-update/ writes),
                          pi_update_test.py (runs that updater on made-up
                          card images, on Windows, never on a disk),
                          live_site.py (does the live website give the
                          version just released, and count it),
                          release_ready.py (a version's releases -- the
                          only list -- whether all are out, and the one
                          switch for the game maker in a release),
                          card_notes.py (a card release's title and notes),
                          check_release_gate.py (nothing is published until
                          every image is built and tested, and none of
                          those checks is switched off),
                          check_release_run.py (publish's own steps, run
                          against a stand-in for GitHub),
                          check_game_tests.py + game_tests_baseline.json
                          (every game and app has a host test and a play
                          in walk_test.py, by keys and by touch; the list
                          of those from before the rule may only shrink),
                          game_maker/ (a game from a card without a
                          subscription: needs.py asks what the game needs
                          and reads who plays it from PlayAbilities.h,
                          Compatibility.h and host/consoles/; a free local
                          model through llama.cpp writes the one C file
                          against wasm/braino.h; card.py compiles it,
                          reads the .wasm against the runtime's limits and
                          packs apps/<id>/; host.py opens it in the PC
                          build with card games on every shape of console;
                          a page on 127.0.0.1 only; adds nothing to the
                          firmware; never pushes; installer/ builds its
                          Windows installer with Inno Setup in Actions,
                          and its FydeOS one, a shell script, beside it),
                          repo_files.py (the repository's files: git's
                          list, or the folder in an installed game maker),
                          wasm3_patch.py (the one change Braino makes to
                          wasm3: a loop that calls nothing, or that copies a
                          lot of memory, can be stopped, and so can a game
                          about to run out of stack), wasm_depth.py (how deep
                          a card game goes, worked out from its .wasm),
                          wasm_budget.py (how much of a small board's
                          memory it takes, by WasmBudget.h's numbers),
                          wasm_bench.py (runs a card game on a bench board
                          and keeps its log),
                          pack_release.py, pack_card_games.py (the card
                          games a release ships, built from wasm/ and
                          zipped as apps/), split_render.py,
                          fetch_release_firmware.py (past releases, for the
                          installer's version picker),
                          configure_boards.py + bench_config.example.json
                          (set every board up from one config over the
                          serial console; the real config is gitignored),
                          ESP32_boardUtil.py + board_registry.example.json
                          (which board is on which port, keyed by the
                          firmware's own Board::deviceId(); the real registry
                          is gitignored because it names one person's boards)
site/                     index.template.html — the GitHub Pages landing page;
                          assets/ — its photos, hero video and poster PDF,
                          the only part of the page not derived from firmware
                          colours.js — the page's colour follows the reader,
                          on every page but Home, whose chapters name their
                          own; gen_site.py puts it at the end of each,
                          with depth.js — shapes at three distances behind
                          the page
                          nav.css — the header every page shares; each
                          template says {{NAV_CSS}} and none styles .nav
                          itself, and says {{NAV}} for the links, which
                          gen_site.py writes from NAV_LINKS (gen_site.py
                          and check_docs.py refuse a page that does not)
                          doc.template.html — the shell for privacy.html and
                          learning.html and design.html, which tools/doc_pages.py renders
                          from PRIVACY.md and docs/RESEARCH.md, so the policy
                          and the research basis are written once
                          featured.template.html + featured.json + featured/ — the
                          Featured page: every piece of coverage with the
                          date it ran, a dated screenshot, its SHA-256 and
                          a Wayback Machine copy
                          experimental.template.html — builds waiting for a
                          tester, and the two Android devices;
                          android.template.html — Braino on the Portal+ and
                          the Tab A: what runs there, never how to put it there;
                          gamemaker.template.html — the game maker: what it
                          is and is not, installing it on Windows, using it,
                          with pictures of its page (site/assets/gamemaker-*)
.github/workflows/        ci.yml validates checks, then builds one job per
                          environment in parallel (`verify` is the required
                          check that judges them), builds the PC program
                          and runs every test in test/host/; pages.yml publishes
                          the site from the same firmware set, once every
                          release of main's version is out;
                          release.yml builds every image and runs every
                          emulator test as jobs one publish job needs,
                          then publishes the cards and the release;
                          walk.yml (the PC build walked with the
                          sanitizers, as built and with card games on),
                          esp32-qemu.yml (every ESP32 image started in
                          QEMU as far as its app, and env:qemu booted to
                          its serial console, its storage filled, and
                          walked screen by screen),
                          android.yml (Android compiled, and played in
                          Google's emulator,
                          nothing kept), card-games.yml (every game
                          under wasm/ built from source, the shipped ones
                          packed) and game-maker-installer.yml (the game
                          maker's Windows and FydeOS installers built,
                          installed, started and uninstalled) and card-update.yml
                          (the card updater run on made-up cards, on
                          Windows) are called by ci.yml
                          and release.yml alike; pi-image.yml builds both
                          Raspberry Pi images and boots each in QEMU
                          until Braino answers; card-image.yml
                          builds the RG40XX V's card image and its source
                          bundle -- Braino alone, on an OS base a full build
                          on dev or main stored, unless the OS changed --
                          and also runs in full once a week;
                          nightly.yml runs everything on dev once a night
                          if it changed, and the timing tests on Saturdays
docs/                     SD_CONTENT_SPEC.md, PORTING.md, screens/,
                          LANGUAGES.md (correcting a language, adding one,
                          converting a game, and what it costs in flash),
                          ANDROID-KIOSK.md (keeping a tablet on Braino:
                          the home app, pinning and the device owner),
                          lang-sheets/ (every system screen in each
                          language, from the PC build),
                          DATA-FLOWS.md (every flow off the device, with
                          file:line -- PRIVACY.md at the root rests on it),
                          TESTS.md (every promise the documents and the
                          site make, and the check or test that proves
                          it -- check_docs.py holds it to the tree),
                          TESTING-A-PLATFORM.md (the tests are written once:
                          a platform's driver, and what it leaves out),
                          RESEARCH.md, STANDARDS-ALIGNMENT.md and
                          CERTIFICATION.md (for educators and reviewers;
                          no claim of certification or proven effect),
                          IDEAS.md (every idea and future plan -- a
                          backlog, nothing in it agreed unless it says so),
                          gameplay/ (the stills played, from gen_gameplay.py),
                          boards/ (one page per supported board; the pin
                          tables and diagrams in it are generated)
cases/                    printable enclosures, one folder per BOARD_NAME;
                          optional -- a board is supported without one
host/                     src/ built unchanged as an SDL desktop program:
                          boards/host.h (virtual pins), shim/ (only what
                          src/ calls), src/ (window, input -- what a press
                          means is HostInput, with no SDL in it -- NVS
                          file with its secrets sealed, audio, the
                          backlight, emulated FT6336U, Wi-Fi through the
                          OS, boot splash),
                          sound/ (every cue rendered to WAV,
                          through the firmware's own synthesiser),
                          CMakeLists.txt (the PC program: the firmware's
                          src/ against shim/ and host/src/), fonts/ (the typeface every
                          Linux build draws in, and the boards' extra
                          letters are drawn from), art/ (every flag,
                          large: gen_sharp_art.py's), web/ (the same build
                          for WebAssembly with Emscripten, for a browser
                          and for Node: the game maker's previews),
                          cmake/ (aarch64 toolchain, the shared
                          source list), android/ (the APK for the Portal+
                          and Android tablets: the same build as a
                          home-screen app), muos/ (the
                          RG40XXV launcher and card packer), buildroot/
                          (the Braino program every card image shares),
                          rg40xxv/ (the RG40XX V's Braino-only Buildroot
                          image: build.sh, configs/, board/, and rocknix/ --
                          ROCKNIX's H700 patches and device trees,
                          verbatim), rpizero2w/ (the Raspberry Pi Zero 2
                          W's, on a television), rpizerow/ (the Zero W's
                          and WH's: 32-bit, its own boot layer),
                          card-update/ (the one file people double-click in
                          Windows to update either card and keep the players)
```

## Cutting a release

A release is a tag. Everything else is automatic:

```bash
git tag -a v5.0.1 -m "Braino! 5.0.1" && git push origin v5.0.1
```

**Nothing is published until every image is built and every emulator test
has passed** (the owner's rule of 2026-12-21). `.github/workflows/release.yml`
is one run, from the tag's commit, of jobs that one `publish` job needs:

| Job | What must pass |
|---|---|
| `checks` | the tag is `v<BRAINO_VERSION>`, no snapshot, no `+`; every `tools/check_*.py`; `check_about.py --release` (the live About box must match `.github/about.json`) |
| `gate` | `walk.yml`: the PC build with the sanitizers, every screen walked, every host test |
| `gate-cards` | `walk.yml` with `card-games: true`: the same walk of the PC build with card games on, as the Linux card images are built, opening a card game as the administrator |
| `android` | `android.yml`: Android compiles for both processors, and the shared tests play Word Search in Google's emulator; nothing of it is kept |
| `esp32` | every product environment (`tools/envs.py --product`, never a list in the YAML), packed by `tools/pack_release.py`, its checksums verified |
| `esp32-qemu` | `esp32-qemu.yml`: every image `esp32` packed, started in Espressif's QEMU until the bootloader has verified the app and the app has started; `env:qemu` booted until Braino answers `identify` with this commit, its data storage filled and written to once more, then every game and system app opened on QEMU's panel and photographed. The real panel's SPI timing, resistive touch, sound, the radios, the SD card and the battery are not tested |
| `pi` | `pi-image.yml`: both Raspberry Pi images built and booted in QEMU until Braino answers `identify` with this commit |
| `card` | `card-image.yml`: the RG40XX V's card built (not booted: QEMU has no such machine) |
| `gamemaker` | `game-maker-installer.yml`: the game maker's Windows installer built with Inno Setup from the tag, installed, started until its page answers, and uninstalled; and its FydeOS installer built from the tag and tried the same way in Debian 12 and 13 containers; `publish` attaches both with their `.sha256` files and adds them to `SHA256SUMS.txt`. **Held back from the release** (below): while it is, this job builds nothing and passes, and `publish` attaches nothing of it |
| `cardgames` | `card-games.yml`: every game under `wasm/` compiled from its C source, and the ones with a `game.txt` (Tap Square) packed by `tools/pack_card_games.py` into `braino-<version>-card-games.zip`, its checksum verified |
| `card-update` | `card-update.yml`: `Update-Braino-Card.cmd` run on made-up card images on Windows, started as a double-click starts it (`tools/pi_update_test.py`): an update for each Raspberry Pi board with the players' partition the same byte for byte, the RG40XX V's, and every wrong update, wrong card and disk of the computer's own refused with nothing written. No real card or reader is tested |

`publish` then makes the cards first -- `card-rg40xxv-v<version>` and
`card-rpi-v<version>`, each its own release on a tag at the same commit,
never marked latest, its notes from `tools/card_notes.py` -- and last the
`v<version>` release: all four parts plus a single `-merged.bin` per
environment, the card games' zip (an `apps/` folder to unzip at the top of
a card; each `game.txt` carries its `game.wasm`'s SHA-256), `SHA256SUMS.txt`, `FLASHING.txt` and `THIRD-PARTY-LICENSES.txt`
(every library the images compile in, the Arduino core and ESP-IDF under
them, and what those bring, with their licence texts in full --
`tools/third_party.py`,
which `check_credits.py` holds to the build; the texts are kept in
`tools/third_party/licences/<name>-<version>/` with their SHA-256 and never
fetched, and a version bump fails the check until the new text is in), the
notes lifted from the CHANGELOG. The diagnostics are deliberately not attached; they are built
from source by whoever is holding the board. Last it starts `pages.yml`.
**Never go back to tagging the cards and starting their workflows
afterwards**: that is how 5.14.0 shipped without a card, and how the Pi's
cards would go out before anybody knew they booted.
`tools/check_release_gate.py` fails if `publish` stops needing any of those
eleven jobs, if it gains a job-level `if:`, if any other job publishes, if the
Pi boot check stops waiting for Braino's answer, if a check inside any of
those jobs is switched off, or if a card workflow stops refusing a versioned
tag. `tools/check_release_run.py` runs `publish`'s own steps against a
stand-in for GitHub, whole, stopped part-way and finished by hand.

**The game maker is held back from the release** (the owner, 2026-12-23: it
waits until after 5.16). One line decides it, `PUBLISH_GAME_MAKER` in
`tools/release_ready.py`. While it is `False`, a tag builds neither
installer, and neither is attached, listed in `SHA256SUMS.txt` or named in
the release's text. `publish` still needs the `gamemaker` job, because
GitHub has no way to leave a job out of `needs:` on a condition; the job
says that it is held back and passes. The code and its check on pull
requests stay as they are. **To publish it, set that line to `True`**:
`check_release_gate.py` then lists every document that still says it is held
back, and while it is `False` it refuses a release whose CHANGELOG section
names the game maker.

**The release is not done until both cards are published beside it.** The
RG40XX V's card carries the image, `write-card.ps1`, the update for a card
that has Braino (`braino-rg40xxv-update.zip` and `Update-Braino-Card.cmd`, which
keep the players' `BRAINODATA`), the checksums and the corresponding source;
the Raspberry Pi's carries both boards' images (`braino-rpizerow.img.gz`,
`braino-rpizero2w.img.gz`), each board's update that keeps the players
(`braino-rpizerow-update.zip`, `braino-rpizero2w-update.zip`, and
the same `Update-Braino-Card.cmd`), their checksums and corresponding source. The
site's Install tab links to each by name (`gen_site.py`'s `card_tag()` and
`pi_card_tag()`), and `tools/release_ready.py` is the one list of a
version's releases: `pages.yml` deploys nothing while one is missing, and
`check_about.py` fails while a published release lacks a card. A `card-rg40xxv-*` or `card-rpi-*`
tag that does not name a version publishes a test build as a pre-release;
the card workflows refuse a versioned one.

**Finishing a release that stopped part-way**, either way:

- Re-run the failed job of that run, within seven days, while the files the
  other jobs built are kept.
- Or start `release.yml` by hand from `main` with the tag, and leave the
  *draft* box unticked, as it is offered. Everything is built and tested
  again from the tag; `publish` then makes whatever is missing, turns
  whatever was left as a draft into the release, and replaces the files of
  whatever is already out, so a file downloaded before then no longer
  matches the checksums on the release.

With the box ticked nothing goes public: `v<version>` is made as a draft,
with no card and no site. Start it again unticked to publish. A version that
is already out is never turned back into a draft.

**The live About box is changed just before `dev` is merged into `main`.**
The push to `main` already fails while the box differs from
`.github/about.json`, and the tag's `checks` fail after it. The pull request
from `dev` carries a notice with the `gh repo edit` command that makes them
match: run it, then merge.

Before tagging, on `main`:

**First say whether the release needs a person to try the hardware**, in the
pull request that brings it to `main`: which console, what to try, and who has
one, or "nothing here needs it" with the reason. No emulator has a board's
panel, touch, sound, radios, card slot or battery, nor a television, and none
starts the RG40XX V's card, so a change to any of those needs it. The tag
waits for the answer.

0. **Everything the release is meant to carry is in it, including work that
   was never committed.** List every linked session and every worktree
   (`git worktree list`), and read each one's last report and `git status`.
   Look in `braino-work/` and any local preview for drafts too. Each piece is
   brought in or named to the maintainer -- never noted and left. 5.14.0 was
   tagged with the owner's chosen multi-platform site sitting uncommitted in a
   detached checkout, and the old ESP32-only site, README opening and
   repository description went out with the release. Then look at what a
   visitor reads first, which is not the firmware: the site as Pages will
   build it, the README's opening and the About box. `check_about.py` catches
   a platform missing from them; only reading catches the rest.

1. `include/AppVersion.h` carries the real version -- **not** a `-SNAPSHOT`.
   The workflow refuses to publish one, because `dev` carries a snapshot
   between releases by design and the first mistaken tag would otherwise
   publish a "release" the firmware itself calls unreleased.
2. `CHANGELOG.md` has a `## <version>` section with that day's date. The
   release notes are lifted from it word for word, with its wrapped lines
   joined, because GitHub shows every line end as a line break -- notes
   written by hand are a second changelog that agrees with the first only on
   the day it is written. `check_docs.py` refuses a section longer than
   `NOTES_LIMIT` in `tools/pack_release.py`: 5.16's had grown to 171,000
   characters, which nobody would have read and GitHub would have refused.
   **The section carries its own pictures**, by their path in the repository
   (`![Mancala](docs/gameplay/mancala.gif)`, or an `<img>` with a width and
   words for who cannot see it); the release shows each at its own tag, and a
   picture is not counted as words. Never add one to the release's page by
   hand: publishing it again drops it, as it would have for 5.16.0.
3. The build figures in `README.md` and `CLAUDE.md` are from a build of the
   branch being released. **`tools/build_stamp.py` compiles the branch name
   into the image**, so a figure measured on a feature branch is a few bytes
   out on `main`; measure with `GITHUB_REF_NAME=main pio run -e app`, which is
   what CI does.

   **`BRAINO_VERSION` is in the image too, so measure after the version bump,
   not before.** Dropping `-SNAPSHOT` is nine characters and moved the 5.2.0
   figure by 16 bytes, which shipped to `main` wrong because the build was run
   on the tree as it stood before the release commit. The consequence is that
   `dev` and `main` legitimately carry different numbers between releases --
   2,376,053 on `5.6.0-SNAPSHOT` against 2,371,981 on `5.5.1` -- and that is
   not drift to be reconciled. `check_docs.py` compares each document against
   whatever `.pio/build/app/firmware.elf` is sitting in *your* tree, so each
   branch has to state its own figure or the checks fail for anyone who builds
   it.

   The figure is also not portable across hosts: the same commit is 172 bytes
   smaller in flash and 48 smaller in RAM on the Linux runner than on the
   Windows machine these numbers were read from. Pinning the platform and the
   libraries fixes what the build is made of, not which toolchain binary
   assembles it. Read the number from your own `pio run`; do not copy one out
   of a CI log.

The tag and `BRAINO_VERSION` must agree, and the workflow fails if they do
not. That check exists because a published release cannot be quietly
corrected: people have already downloaded it.

### One version, and the device it was built for

Every platform ships the same `BRAINO_VERSION` under the same `v*` tag, and
what an image *reports* is `FIRMWARE_VERSION`: that version, a `+`, and the
board's `GUME_VERSION_TAG` -- `5.14.0+e32r28t1`, `5.14.0+attaky`,
`5.14.0+linux-aarch64`, `5.14.0+host`. The owner decided it on 2026-11-13: one release
number everywhere, and a version string that says which device it is for and
nothing else. It replaced a separate release line one board had, with its own
version constant, its own tags and its own CHANGELOG headings; none of that
exists any more, and `check_docs.py` refuses a second version constant.

- **`FIRMWARE_VERSION` is the one accessor** (`include/FirmwareVersion.h`).
  The `[boot]` line, `identify`, About and System Info read it. Under `src/`
  only the update comparison in `BoardUpdate.cpp` reads `BRAINO_VERSION`,
  and `check_docs.py` holds that line. It stays a macro and a string
  literal, so a screen can put it beside other text without allocating, and
  `BRAINO_VERSION` stays a plain literal in `AppVersion.h` because the tools
  read it there.
- **The tag is a board fact**, declared in each `include/boards/<id>.h`
  beside the other `GUME_` macros, lower case `[0-9a-z-]`, one per board;
  `FirmwareVersion.h` refuses to build without it and `check_docs.py`
  refuses two boards with one. The host build defaults to `host`, and a
  card image names its processor family from CMake
  (`-DBRAINO_VERSION_TAG=linux-<arch>` in
  `host/buildroot/package/braino/braino.mk`), since every image of one
  architecture runs the same program.
- **Nothing that compares or publishes uses the part after the `+`.** It is
  semver build metadata, so it never decides which version is newer. The
  update check compares `BRAINO_VERSION`; the manifest, the release tag and
  the release notes carry only that. A published version never carries a
  `+`: `check_docs.py` (AppVersion.h and every CHANGELOG heading),
  `pack_release.py`, `gen_site.py`'s `latest.txt` and `release.yml` each
  refuse one. `check_privacy.py` refuses the update URL if it is ever
  parameterised with `FIRMWARE_VERSION` or the tag, which would make the
  request say which board asked.

### An experimental board is built and never published

`custom_env_kind = experimental` is the third kind, beside `product` and
`diagnostic`, for Braino! on a board that is not offered yet. CI builds it
on every push to `main` or `dev` exactly as it builds a product, and attaches
its image to the run so a tester holding the board can flash it. Nothing
public carries it: `release.yml` and `pack_release.py` take `--product` only,
the Pages workflow builds `--product` only, and `gen_site.py` skips a board
whose every image is experimental -- not in the picker, the buying table or
`latest.txt`. It keeps its `BOARD_DETAILS` label and its `VARIANTS` entry,
so publishing it is changing the one word.

The firmware has to know one thing about it, and it is stated once more
beside the word: `-D GUME_EXPERIMENTAL=1`. An experimental image reads only
the manifest line naming its own board, never the `*` line, which is the
newest release -- a release it is not in. `envs.py` refuses an experimental
environment without the flag and a flag on any other kind, so the two
cannot drift. Today there is no experimental environment. The Attaky Core
was one until 5.16.0, and is a product now: its firmware is on Attaky's own
firmware store, so it is released, offered by the installer and answered by
the update manifest like every other board. Which board starts experimental
and when it is published is the maintainer's call.

### After a release

It is finished when the website gives it to people and it is on the maintainer's
own devices, not when the tag's run is green.

1. **See the Pages run that `release.yml` started end green.** Its last job,
   `live`, runs `tools/live_site.py` on the live site: `latest.txt` names the
   version for every board, every Install button offers it first, every
   firmware part and every download answers, and each is counted under this
   version. It can be run again at any time, on any machine. It also says so
   when no run of `release.yml` used the tag's own workflow files: started by
   hand, choose the tag under *Use workflow from*, unless the workflow is what
   had to be mended. **A cancelled check has not passed**: a newer push to
   `main` cancels the Pages run it was in, and then the newer run's `live`
   job is the one to see green.
2. **Press one Install and one card download on the live site, and see both in
   the visit counter under the new version.** The script cannot: a press by a
   machine would count as a visitor's.
3. **Read the release's notes once more on its page**, against the CHANGELOG:
   short, nothing important missing, and its links and pictures work.
4. **The same day, put the published files on every connected device** -- the
   files from the release, not a build of this tree -- and list each device
   that could not be updated, and why. A board is updated with its four parts,
   which keep its players, and a card with its update; the board lock and the
   rule about saying so first hold as ever.
5. Open the next version on `dev` as a `-SNAPSHOT`, so a board flashed from
   `dev` cannot be mistaken for the release it is ahead of.

## The web installer is part of the deliverable

`https://iamankushpandit.github.io/Gume/` flashes a board from the browser over
Web Serial. `.github/workflows/pages.yml` builds every product environment
(`tools/envs.py --product`) on every push to `main`, runs `tools/gen_site.py`,
and drops the resulting `.bin` files beside the manifest that points at them.
It offers the ESP32 boards and the Attaky Core (which Attaky's firmware store
also offers); the RG40XX V and the Raspberry Pi Zeros ship as card images,
not over Web Serial, and the Android page offers no download. Nobody regenerates it by
hand, so it cannot go stale on its own — but these things break it, and all
of them fail in someone else's browser rather than here:

1. **Adding or renaming a PlatformIO environment.** The page offers one
   firmware per entry in `gen_site.py`'s `VARIANTS`; if the workflow does not
   build that env, its manifest points at binaries that do not exist and the
   flash fails partway. `check_docs.py` cross-checks `VARIANTS` against
   `platformio.ini` and the workflow.
2. **Changing what the firmware transmits or stores.** The page carries a
   privacy section, and the same rule applies to it as to the About radio page
   and the README: a privacy claim that has drifted from the hardware is worse
   than none, because it is believed.
3. **Making CI unable to build.** `platformio.ini` is expected to build on a
   clean checkout, locally and in GitHub Actions. If `lib_deps` changes shape,
   the workflows still build every environment `tools/envs.py` names; check
   the change builds there in the same commit.
4. **Touching `site/assets/`.** The photos, the one-minute hero video and the
   A2 poster are the one part of the page that is *not* derived from the
   firmware, so they are the one part that can rot with nothing noticing. Both
   directions are checked, for the same reason the stills are: `gen_site.py`
   refuses to generate when the page references an asset that is not there
   (a broken image on the landing page) or when an asset nobody references is
   sitting in the tree (weight in every clone, forever). `gen_site.py` copies
   the folder into the build, so nothing on the page reaches outside the Pages
   origin for a picture.

   `boards-launch.webp` is generated too, by `tools/gen_board_launch.py`:
   the three boards from `boards-braino.png`, each launching a game, its
   screens drawn by `gen_screens.py` in that board's theme. Its screen
   rectangles were fitted to the still, so **recompositing
   `boards-braino.png` means refitting them** (the docstring says how), and
   the still stays as the reduced-motion fallback.

   `devices-lineup5.jpg` is generated too, by `tools/gen_pi_tv.py`: an LG OLED evo G5 drawn in the outline and at the
   angle of Dennis S. Hurd's photograph of one (CC BY 4.0, credited in
   NOTICE.md and the page's footer) -- its rim, a black border round the
   picture as thick as reviewers measure the G5's, its stand -- with the PC
   build's own launcher inside the border in perspective, the Pi beside it
   on a cable, and `tools/poster-devices-lineup3.jpg` beside it for the
   line-up. The television is in the line-up only, under "One console.
   Multiple platforms."; the Pi's device card is the board's photograph
   alone (`device-pi-zero.jpg`). The set is drawn because the photograph's rim, cut out onto
   black, came out ragged with window light and the picture looked laid on
   top of the set. Its sources are in `tools/lineup/`. The set's corners
   were measured on that one photograph, so **a new photograph means
   measuring them again**, and a changed launcher means retaking the frame
   (`gen_pi_tv.py frame`, in Linux or WSL).

   The other exception is `privacy-*` and `start-*`: one animation per card on the
   Privacy and Get started tabs, each a GIF plus its last frame as a PNG that
   readers who ask for reduced motion get instead. They are drawn by
   `tools/gen_site_anims.py` in the page's own palette, never by hand, and
   every label in one is a claim the card beside it also makes in words -- so
   **changing a card's text means rereading its scene**, and changing what
   the firmware sends means both. Labels are drawn no smaller than 19px
   because the card shows a scene at about half size; check a regenerated
   scene at phone width, not only on a desktop.

5. **Adding coverage to `site/featured.json`.** The Featured page shows other
   people's pages, which move, paywall and vanish, so an entry is not a link:
   it is the date the piece was published, a screenshot of it in `site/featured/`
   taken on a stated date, that file's SHA-256, and a Wayback Machine copy
   where one could be made. `gen_site.featured_entries()` validates all of it --
   a missing or orphaned screenshot, a hash that no longer matches, a capture
   dated before publication -- and `check_docs.py` runs the same validator, so
   a swapped image fails CI rather than quietly replacing the evidence.
   Capture with a headless browser at 1280px wide, convert to JPEG, and record
   the capture time in UTC and the hash. Only pieces by people unconnected to
   the project go in; a page the project posted itself is not coverage.

6. **Raising the Install button's code.** The page runs one script that is
   not this project's: esp-web-tools, from the unpkg CDN, and it is the code
   that writes to a visitor's board. Both templates load it through
   `{{INSTALLER_SCRIPT}}`, and `gen_site.py`'s `INSTALLER_SCRIPT` names **one
   exact version**. It used to be `@10`, the newest 10.x on the day of each
   page load, so whatever was last published to npm ran in every visitor's
   browser unread. Raise the version on purpose, after reading its release
   notes and flashing a board from a locally generated page. The pin does not
   cover that package's own dependencies, which the CDN resolves by range;
   serving a reviewed copy from `site/assets/` would.

   **One message stands before the first install or card download of a
   visit** (`#ask` in `index.template.html`): thanks, a star, the
   discussions page, and Continue. It holds the click in the capture phase
   and Continue clicks the same control again, so the installer still gets
   the reader's own press, which Web Serial requires, and GoatCounter counts
   the install once. It stores nothing, and its star and discussion
   links are counted like every other link on the site. Continue
   opens after fifteen seconds, the maintainer's choice. It may never
   need an account or a star to get past.
   Its pair, `#done` ("Happy learning!"), opens when the installer's window
   closes after a finished install, read from the pinned package's own
   `_installState`; check it again whenever that pin moves.

7. **Touching the visit counter.** The website -- not the firmware -- may
   count what its visitors do, cookie-free: visits, tabs, every link and
   button, which headings are read and for how long (the maintainer's choice
   on 2 January 2027; `ALSO_COUNT` in `gen_site.py` is the script and says
   the names). Nothing typed is read, nothing is stored in the browser, our
   script gives no visitor an identifier (the services make their own from the
   IP address, and `PRIVACY.md` says so), and none of it may reach `src/`. `GOATCOUNTER_CODE` in `gen_site.py` is the one
   switch: empty emits no script, and setting it adds the script to every
   page *and* the Privacy sentences that describe it, in the same generation,
   so the page never carries a counter it does not mention. Every download
   and install link is counted under one scheme,
   `<install|download>-<channel>-<target>[-<file>]` -- channel `firmware`,
   `card`, `cardgames`, `experimental`, `poster` or `gamemaker`; target the board as its
   release asset spells it (a Pi board is its architecture too: `rpizerow`
   is 32-bit, `rpizero2w` 64-bit); a link that belongs to a release carries
   its version after an `@` (`install-firmware-e32r28t1-app@5.16.0`). It was
   the title alone once, and GoatCounter keeps the first title it sees for a
   name, so every install after 5.16.0 still read 5.14.0; one board's count
   over all releases is now the sum of its rows. The comment above
   `count_click()` is the full statement. **A link in a template is written
   `<a {{DOWNLOAD:<key>}}>`, never with an address and a name typed in**:
   `download_links()` holds each one's address, name and title, and a link
   the generator writes goes through `count_click()`. `gen_site.py` refuses
   to write a page with a download or install link that has no name in the
   scheme, and `check_docs.py` runs the same check over the templates. The
   counter is a fact about the page and changes nothing in the console's
   four outbound flows; the Privacy tab's "This page" card and its animation
   must stay true to it. **Other counters run beside it to be compared**, the
   maintainer's choice on 1 January 2027: `UMAMI_ID` and
   `CLOUDFLARE_TOKEN`, each off while empty. Umami gets the same click names, the
   Privacy sentences name whichever are on, and the build stops if one is on
   that `PRIVACY.md` does not name. Cloudflare's counts no clicks. Once one is
   chosen, take the others out.

`python tools/gen_site.py` writes `site/_build/` locally so you can look at the
page. The flash button will 404 there — the binaries only exist in CI.

### The Experimental page offers a CI run's build, and only while the run has it

`experimental.html` is where a build goes when the maintainer wants somebody
with a particular board to flash it before it ships -- the first was issue
200's CYD2USB, held by its reporter and by nobody here. `site/experimental.json`
lists each one: the board and environment, its chip and the installer label
(carried by the entry, because the board may not be in this tree yet -- the
first one was a new board on a branch, and the page publishes from `main`;
when the tree does know the board they must agree with `BOARD_DETAILS`), the
issue, the branch, the CI run id, the day that run was created
(`run_created`), the artifact name, and what to look at. The Pages workflow runs `gh run download` into
`site/_experimental/<id>/`, `gen_site.py` publishes the four parts and a
manifest under `experimental/<id>/`, and the card gets the same esp-web-tools
button as the installer. Three things are load-bearing:

- **The bytes are the run's, never rebuilt here.** A tester flashes exactly
  what the pull request's checks ran against, which is the point of asking
  them.
- **The download step is not `continue-on-error`.** A missing release drops
  the installer back to the newest build, which is still a working page; a
  card with no image fails the one reader who came for it. Artifacts expire
  30 days after the run, so an entry left past that fails every Pages deploy
  until it is removed or pointed at a fresh run. That is the intended
  reminder, not a bug -- but it used to be the only one, and the first
  entry was found that way, 34 days after its run. So `check_docs.py` ages
  every entry on every pull request: a warning from 25 days, a failure from
  30, counted from `run_created` (`gh api
  repos/<repo>/actions/runs/<run> --jq .created_at`), or, for an entry
  without it, from `added` less five days. It also holds
  `gen_site.EXPERIMENTAL_RETENTION_DAYS` to ci.yml's `retention-days`.
  Pointing an entry at a newer run means changing `run` and `run_created`
  together.
- **The page is published from `main`**, like the rest of the site. An entry
  added on `dev` reaches readers with the next merge to `main`; until then the
  tester downloads the artifact from the run itself, which needs a GitHub
  sign-in. `check_docs.py` keeps the three pieces joined -- the workflow
  step, the generator reading the file, the data validating -- the same way
  it does for older releases.

### The page offers older releases, and must keep doing so

The installer used to offer exactly one firmware: whatever `main` last built.
When 5.5.0 shipped a defect that made the two 2.8-inch boards untouchable, the
only thing anyone could install was the broken one. **A page that can only
install the newest build has no way back from a bad release**, which is the one
moment somebody needs one.

`tools/fetch_release_firmware.py` downloads recent published releases' binaries
into `site/_releases/`; `gen_site.py` publishes each under
`firmware/<board>/<env>/v/<version>/` with its own manifest, and the page grows
a Version selector. Four things about it are load-bearing:

- **The bytes are copied, never rebuilt.** What is served for 5.4.0 is what was
  published as 5.4.0, so an old version cannot quietly become a new build of
  old source, and a tag that no longer compiles today is still installable.
- **They are copied rather than linked because of CORS.** The obvious
  implementation -- a manifest pointing at
  `github.com/.../releases/download/...` -- does not work: GitHub's asset host
  sends no `Access-Control-Allow-Origin` header at either hop (measured), so
  esp-web-tools' `fetch()` is blocked *after* the board is connected and the
  flash has begun. Serving from the Pages origin removes the question.
- **The version list belongs to the board, not the page.** A board added in
  5.4.0 has no 5.2.0 build, and a release that predates it must not appear in
  its dropdown. Switching to a board that lacks the selected version falls back
  to latest rather than leaving a stale manifest armed -- the same failure the
  firmware dropdown had once already.
- **A release missing any of the four parts is skipped entirely** rather than
  half-published. A partial build fails after the erase has started.

`check_docs.py` enforces the three pieces staying joined up: the workflow step,
the template's selector, and `gen_site.py` reading the cache. Dropping any one
of them leaves a page that still generates, still deploys and still flashes the
current version perfectly; the symptom appears only on the day somebody needs
an older one.

## The serial console

Every platform answers on its serial port (the PC build and the RG40XX V
on standard input); the rules are the same everywhere.

**The serial port is a console, and it was widened on purpose.** The
  maintainer asked for bench boards to be set up from a cable rather than by
  hand, and plans a layered framework whose shell reaches every service the UI
  does (`docs/FRAMEWORK_PLAN.md` on the platform-separation branch), so the
  console is built to grow. It is three files: `AppRuntimeConsole.cpp` (the
  reader, the command table, the session and Wi-Fi),
  `AppRuntimeConsoleSettings.cpp` (every device setting) and
  `AppRuntimeConsoleProfiles.cpp` (players and their games), with parsing in
  `ConsoleText.h`.
  - **One line reader, one command table, one reply grammar.** A command is a
    row -- name, usage, help, `AppCapability`, argument counts, handler -- and
    `help` is derived from the table. Every reply is exactly one line,
    `ok key="value" ...` or `err <code> <message>`, and **reply keys are word
    characters only** (`ntp_hours`, not `ntp-hours`), because every tool
    matches `(\w+)="..."`. **Add a command as a row, never as another string
    match**, and never give it a second reply shape. **A line on the port
    is one write**: the reader hands a command `WholeLines`
    (`ConsoleReply.h`), which keeps the reply until its line ends and
    writes it in one call, and a log line from another task is composed
    whole and written once too (`PowerLogLine.h` is the example), because
    the port keeps a write whole and nothing more -- the power task's line
    in pieces once had a reply landing inside it. `identify?`, `settings`
    and `settings?` are kept as aliases because tools on `dev` already send
    them; `ESP32_boardUtil.py` also accepts the `[ident] ...` reply that
    pre-console snapshot builds give.
  - **CRUD, where the entity has it.** Settings are fixed keys, so they are
    Read and Update: `get [key]` and `set <key> <value>` over one settings
    table whose rows are exactly the settings the Settings and Wi-Fi screens
    offer, with those screens' choices -- a new setting is a row there too.
    The one row that is no screen's setting is `setup`: `done` puts the
    first-time setup away, so a bench can be set up from here, and `again` has
    the next start run it; it never opens it on the glass, where it would hand
    an administrator's session to whoever is holding the console.
    Players are full CRUD: `profiles`, `profile-add`, `profile-rename`,
    `profile-remove` -- `err limit`, with every player as they were, where
    the storage does not take the change. Per-player games are Read and Update: `games <slot>`,
    `game <slot|all> <id> on|off` (`all` is the classroom case); `games`
    with no slot lists every id. A game from a card is given only as the
    screens give one: never one the console refuses, and a new one only
    while the administrator is the player using the console, which is when
    its file is approved (`err refused`), and never one whose approval there
    is no place left for (`err limit`). Its file is approved before the
    answer, so `ok` means the player has it. A player's level in a game is
    Read and Update, for the ACTIVE player, Guest included (in memory only):
    `level <id>` reads, `level <id> <1..63>` sets, and a track rides on the
    id as `level money:2 5`, because a separate track argument would make
    `level money 2` mean two things. It acts on the game named, never the
    one open, and does not reach into an open game: the reply's
    `applies="next visit"` says the game on screen or kept to carry on goes
    on at the level it has, `applies="next start"` that nothing holds it, and
    `saved="0"` that it is Guest's or the storage did not take it.
    Wi-Fi is create/update and delete (`wifi`, `wifi clear`), read only as
    a flag.
  - **One command puts words on the screen, and it is gated like a change.**
    `notice "<words>"` raises a notice with those words, because there is no
    other way to see one when it is wanted: a battery has to run down, a newer
    firmware has to exist, or another console has to be in the room. It reads
    nothing and stores nothing, and it needs the PIN because words on a
    player's screen are not a status read.
  - **Device reads are open; writes, and reads of player data, need the
    PIN.** `needsUnlock()` keys on the row's capability (settings, network,
    profiles, scores, factory reset), so a new row cannot forget the gate.
    `profiles` prints names and `level` how far a player has got, so both
    carry the profiles capability and are gated like a change. Three wrong PINs lock the console out for 30s, and
    only exactly four digits are judged. **The count is shared with the
    phones' remote** (`src/engine/PinTries.h`, `PinTries::shared()`): a
    wrong admin PIN typed on a phone counts toward it, and the wait stops
    both, so the cable and the phones cannot each have three tries. The
    glass is never counted. On a console where phones join, the remote is
    taken only from a phone that typed the pairing code the TV shows, and
    each press of it is judged as it lands (`host/CLAUDE.md`).
  - **Games from a card are gated like a change, all but the list.** In an
    image with card games, `wasm` with no argument lists the apps folder
    openly; running, stopping, clearing a log and `wasm-put` carry
    `APP_CAP_CARD_GAMES`. The log and `wasm-put` are a bench's alone
    (`wasm/CardBench.h`): any other image keeps no log and answers
    `wasm-put` with `err bench`. The one row whose gate depends on its arguments
    says so itself (`ConsoleCommand::bareIsRead`), never a string match.
    `wasm <name>` opens the game for whoever is playing, so it opens only
    what the launcher would give them: anything for the administrator, a
    game from the card given to that player, nothing for Guest. It asks
    before it changes anything, so a refusal leaves the game that is open,
    its name and its saves as they were, and it answers from what opened:
    `err hidden`, `err dimmed` for a game this console does not play (the
    Compatibility screen comes up, as from its tile) or `err failed` for
    one that would not start. **A console that is asleep or shows its saver
    is woken first, as by a touch, and the cable is no way round the lock
    screen** (`BrainoApp::wakeForCommand()`): where that comes up, or was up
    already, nothing opens and the answer is `err lockscreen`. That is for a
    game the player may open, which is asked first: going idle has made the
    administrator Guest, so a console left as the administrator's answers
    `err hidden` and stays dark, lock screen or none. A game opened
    behind the dark panel ran there, and after it closed the Wi-Fi station
    the sleep had stopped stayed off. `wasm stop` under any of the three
    ends the card game there and lights nothing (`endCoveredCardGame()`).
    `tools/wasm_bench.py` asks for the PIN and unlocks first, and sends
    `lock` however it ends.
  - **The same refusals as the screens, and two more.** The admin profile
    cannot be removed; the *active* player cannot be removed either (from a
    cable that would pull a profile out from under a running game); two
    players cannot share a name. Every game can be hidden; what `game` still
    refuses for a built-in one (`err limit`) is a change the storage does not
    take, and a player whose visibility table is full of other games, which
    the catalogue would have to grow past 64 to reach.
  - **Serial only.** A console over Wi-Fi or BLE would be a new outbound flow
    under the closed privacy list.
  - **It goes through the same doors as the screens**: the same `Board`
    setters and the same refusals (Nearby without the beacon), then a repaint
    of whatever screen is showing the old value.
  - **Nothing personal comes back unasked**: `get` and `identify` carry no
    name; player names only from the PIN-gated `profiles`; never the network's
    name or password; and the line buffer is wiped after every command.
  - **It is not activity**: nothing there is told to `idle_`, and
    `Board::setBrightness()` no longer lights the backlight over a sleeping
    panel -- unreachable from the slider, reachable from a cable. The one
    exception opens a screen, `wasm <name>`: it counts as a press, through
    `wakeForCommand()`, and **a new command that opens a screen goes through
    it too**.
  - **`lights` is for a pair of eyes.** It blinks every light the firmware
    drives, one at a time, and names each on the log: the status LED's three
    channels through `Board::setRgbColor()`, then each module's own through
    its driver's `lightStep` hook, and last every light at rest. A profile
    says which pin is called red; only somebody looking can say which light
    answers, whether low or high lights it, and which lights are not the
    firmware's at all. It is gated like a change because it drives outputs.
  - **Deliberately absent**: factory reset, reading or clearing scores,
    changing the admin PIN or which profile is admin, peer labels, the update
    check and the NTP server. Each is a decision for the maintainer, not a
    convenience.
## Hardware notes

The ESP32 boards' hardware notes -- inverted panels, the boot banner,
`identify`, the E32R40T's reset loop, the RGB LED, touch wiring, the fuel
gauges, the speaker and DAC, Wi-Fi/NTP -- are in
[src/hal/CLAUDE.md](src/hal/CLAUDE.md#esp32-boards-hardware-notes). Pins live
only in `include/boards/<board>.h`; `docs/PORTING.md` adds a board.

## Conventions

- Hit testing: `Rect{...}.contains(touch.x, touch.y, TOUCH_HIT_SLOP)`. `Rect` is in `Ui.h`, `TouchPoint` in `hal/TouchTypes.h`.
- Board facts come from `BOARD` (`include/BoardProfile.h`), never from a literal. A peripheral a board does not wire is `PIN_NONE`, and the caller guards with `BOARD.hasSdSlot()`, `hasRgbLed()`, `hasSpeaker()`, `hasBatterySense()` or `hasBacklightControl()`.
- Feedback: `board.beepOk()` / `board.beepError()`.
- Draw through `Ui::` helpers so every theme is respected; avoid hardcoded colours outside icon art. There are twenty-five themes, and `Ui::setTheme()` fills the live palette from one table -- so a screen that reaches past the accessors is a screen that looks wrong in most of them. Bar text, the three launcher tile fills and the button corner radius are palette entries too, for exactly that reason: each was a constant, and each made a theme impossible until it moved.
- `src/games/CountryDataTable.cpp` is generated — edit `tools/gen_country_facts.py` and regenerate.
- `TouchSwallow` (`src/engine/TouchSwallow.h`) keeps the press that brought a screen up from pressing something on it: every change of screen, a wake, a notice put away and the Lock button call `change()`. It swallows only the finger that was already down. A press that lands while the new screen is still drawing is a real one and must reach it (issue 109), so never go back to "nothing until no finger is found". Nor to `justPressed`: turning the panel resets that, and a finger held from a portrait launcher would press the game it opened.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
