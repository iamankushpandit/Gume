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
it, and the trailer has to say so, because downstream tooling (and downstream
lawyers) read it literally. So: no `Co-Authored-By:` naming a model, no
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
mock-ups in the same commit: `python tools/gen_screens.py`. `docs/screens/` kept
images of the deleted Countries game for two releases, and the Settings picture
showed a grid that no longer existed. A mock-up of a screen that is not there
any more is a worse lie than a missing one.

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
  third-party ROCKNIX files kept verbatim in `host/rg40xxv/rocknix/` -- are
  listed with their reasons at the top of the checker; add to that list only
  for a reason of the same kind, never for convenience.

The related rule this does not replace: **trademark is not copyright.**
NOTICE.md keeps them apart, and a fork renames the product while keeping the
attribution. See `include/AppVersion.h`.

## Which rules a machine checks

Each check below passes on a clean tree; run them all before you commit.
`ci.yml` runs every one on each pull request -- every `tools/check_*.py`,
found by name, so a new checker is enforced from the commit that adds it --
and each board's build job runs `check_platforms.py --elf` on the image it
just built. A rule a machine cannot check is still a
rule; the last group is the part only reading catches.

| Rule | Checked by |
|---|---|
| Version, game count (README, CONTRIBUTING and every rulebook), system-app count, source listing, build figures, About derives its facts, screenshots, the site, the badges | `check_docs.py` |
| Players are players, young players or the administrator: no word for an age group in a rulebook, the README, `docs/`, the site templates or any string under `src/` | `check_docs.py` |
| `AGENTS.md` links every rulebook in the tree | `check_docs.py` |
| A board is two files; no board flag in `[common]`; every board is flashable from the installer; TFT_eSPI and the profile agree | `check_boards.py` |
| Launcher indices contiguous; no two game ids share a course or visibility key; every game has the icon, title and subtitle its splash is made of; every game is in one subject | `check_catalog.py` |
| Every theme's colour pairs meet the contrast floors | `check_contrast.py` |
| Every string the screens translate is in all of `lang/*.po`, with the English's placeholders, and fits where its width is known; the generated tables match the files; untranslated words on a converted screen (a ratchet: may only fall) | `check_lang.py` |
| The d-pad selector's ring is seen on every control in every theme | `run_host_tests.py` (`ring_colour_test`) |
| No `new`/`malloc`, no `String` per frame, no `delay()` under `src/` (a ratchet: counts may only fall) | `check_frame_rules.py` |
| No MAC address or public IP anywhere in the repository | `check_identifiers.py` |
| Every platform the tree supports is named in the README's opening, the site and the repository's About box; the live About box matches `.github/about.json`; no topic names an age group; every published release has its RG40XX V card release | `check_about.py` |
| `main` takes pull requests from `dev`, `release/<version>` or `hotfix/<topic>` only | `ci.yml`, step "main takes pull requests from..." |
| Every file carries its licence notice | `check_licenses.py` |
| Only the four outbound flows; the update request is anonymous; Linux adds nothing underneath; the router is told one fixed name; no rulebook miscounts the flows | `check_privacy.py` |
| No platform `#if` or SDL include under `src/` or `include/`; every platform interface has a host implementation and `host/cmake/BrainoSources.cmake` leaves out exactly the ESP32 ones; Attaky macros only in its header | `check_platforms.py` |
| No image but the Attaky Core's carries an Attaky-only symbol | `check_platforms.py --elf .pio/build`, after a build |
| Every host test states its build line, builds and passes | `run_host_tests.py` |
| The pin tables and diagrams in `docs/boards/` match the profiles | `gen_board_docs.py --check` |
| Every environment says whether it is product, experimental or diagnostic | `envs.py` |
| No animation shows the number 13, in its text or its timing (a hold, the frame count, the loop length) | `gen_gameplay.py` and `gen_site_anims.py` refuse to write one; `check_animations.py` reads every tracked GIF back |

**Written only -- no machine can tell:** commit trailers and branch names; an
SSID, a hostname, a PIN or a player's name in a diff; whether a full repaint
was earned and a clear rectangle derived; whether a hot-path read has a RAM
mirror; whether docs, mock-ups and theme sheets were updated and *looked at*;
whether a screen still reaches every control by touch; the admin gates; the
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
| Board name | `BOARD_NAME` |
| Wi-Fi status | `Board::hasWifiCredentials()` / `isWifiConnected()` |
| Beacon status and advertised name | `BleBeacon::active()` / `configured()` |
| Whether scores are being shared | `BleBeacon::configured().sharesActivity` |
| Branch, commit and build time | `BuildStamp::branch()` / `commit()` / `builtAt()` |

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
  fails on MAC addresses in either separator style and on public IP addresses.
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
Exactly four things leave the device: an NTP time query, one `ip-api.com`
lookup to guess the timezone on first connect, the opt-in, non-connectable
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
asserts both. It runs only when Wi-Fi is already configured, and it is not
declinable; a device with no Wi-Fi never makes the request at all. See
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

**A screen transition is always a full repaint.** Every screen is a `static`
instance reused for the life of the device, so it arrives carrying the dirty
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
its battery badge, its speaker or its header strip, whichever changed --
it used to return false, which is a full repaint for every badge tick.

**A notice never covers a control.** On every screen with a top bar -- every
game and system app -- it takes the title's place in the bar
(`Ui::drawTopBar()`, through `Ui::setTopBarNoticeQuery()`): Home, the
padlock, the speaker, the gear, Wi-Fi and the battery stay where they are,
the clock gives way as it does to a long title, and nothing of the screen
below is covered -- a game's options, answers or board. Coming or going is a
repaint of the bar alone, and a press on it is taken above the screen
(`Ui::topBarNoticeRect()`). The runtime knows a screen has a top bar because
it drew one (`Ui::topBarDraws()`); the bottom strip is left for the one that
has none, the player picker. In portrait the launcher draws the notice in
its pager row, between Prev and Next, **in the page number's place, never
over it**: the two share one slot (`LauncherApp::drawPagerMiddle()`), the
slot is the notice's box, and it is cleared whole before the number goes
back. The number used to keep an 80x24 clear box of its own, so when a
notice left, "1/9" came back in the middle of what remained of it. Coming or
going repaints that slot alone (`noticeChanged()` sets `pagerOnly_`), not
the tiles and not the rail.

**On the launcher a notice sits in the header's empty space.** In landscape the launcher's header has room
between the player's name (or the copyright under it) and the status icons'
hairline; where that is at least `LauncherApp::NOTICE_MIN_W` (120px) wide --
the Portal+, a tablet -- the notice is drawn there by `drawHeader()` itself,
on two lines, and coming or going is a repaint of the header alone
(`settleNotice()` asks for the chrome). It covers nothing, so it needs no
paint clip; a press on it is taken above the launcher like a press on the
strip. Portrait and narrower panels keep the strip, below.

**Consoles arriving together are one notice.** `NearbyPlay` gathers every
console heard within `NearbyArrivals::GATHER_MS` (5s) of the first and then
raises one notice naming them -- "0BE1, 7E09 and 2 more are nearby", each by
the owner's label where there is one (`src/engine/NearbyArrivals.h`, pure,
`test/host/nearby_arrivals_test.cpp`). A press on it opens Nearby on the
first console it names (`NearbyPlay::requestFocus()`, taken once by
`NearbyApp::begin()`), where the administrator's Name chips are; Nearby
hidden from the player is not opened, like a hidden game. Pokes, finds,
invitations and "is playing" news keep a notice each.

**A press on an invitation asks, and Join plays.** `pressNotice()` is where
every press on a notice goes. An invitation ("ANNA wants to play Chess")
opens the Carry on? screen asking "Play Chess?" with Join and Not now
(`askJoin()`); Not now goes home and leaves the invitation unanswered, Join
opens that game with a one-time request to accept that console
(`AppContext::nearbyTakeJoin()`), which every game across consoles takes at
the top of its `update()` as a press on its own Accept -- see
`src/games/CLAUDE.md`. A game hidden from the player is not offered.

**A notice is the third thing on its own schedule, and it is not in the header
any more.** It was painted over the top bar, where it hid Home, the padlock,
the clock and the battery for as long as it was up, and the d-pad's selector
was painted over *it*. It is a strip along the bottom of the panel now
(`Ui::notificationRect()`), and because there is no framebuffer two things
about it are load-bearing:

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
not one `new`, `delete`, `malloc` or `free` in this firmware — every screen is a
`static` instance and everything else is stack or a fixed member. **Keep it that
way**, and the classic leak is impossible by construction.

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
   Watch the serial log after adding a screen.
6. **Prefer fixed-size members over growth.** A statically sized array that is
   occasionally half empty is cheaper and safer here than anything that grows.
   Trading a few hundred bytes of static RAM for zero heap traffic is nearly
   always the right call on this device — `RowList` cost 864 bytes of RAM and
   *saved* 5.5 KB of flash.
7. **Check the numbers before you claim it is fine.** `pio run` reports RAM and
   flash; System Info's Memory tab reports free heap, minimum free heap,
   largest allocatable block, fragmentation and NVS pressure. Read them.

---

## One firmware, three kinds of platform

Braino! is a handheld educational console for young players: 53 games, all
built in, no accounts, no telemetry, no SD card required. One `src/` (C++17,
written against the Arduino API) builds for every platform below. The rules in
this file are the product's and hold on all of them; a rule that is true of one
platform lives beside that platform, and this file points at it.

| Platform | What it is | Built by | Its rules |
|---|---|---|---|
| **ESP32 boards** | The product boards: E32R28T-1, the inverted-panel ESP32-2432S028, E32R32P, E32R40T and Freenove FNK0104B. Resistive or capacitive touch, 320x240 to 480x320, all published on the web installer | PlatformIO, `custom_env_kind = product` | [src/hal/CLAUDE.md](src/hal/CLAUDE.md) (hardware notes, battery, sound, touch), [docs/PORTING.md](docs/PORTING.md), one page per board in [docs/boards/](docs/boards/) |
| **Attaky Core** | An ESP32-S3 board with an I2C expander, keys, a clip-on keyboard and gamepad and swappable modules. A product, released like the others and also published on Attaky's firmware store | PlatformIO, `custom_env_kind = experimental` | [src/hal/CLAUDE.md](src/hal/CLAUDE.md#the-attaky-core-standing-rules), [docs/boards/Attaky-Core.md](docs/boards/Attaky-Core.md) |
| **Linux** | The same `src/` as a PC program (SDL2), and the Anbernic RG40XX V's whole-device image, which is nothing but Braino | CMake in `host/`; Buildroot in `host/rg40xxv/` | [host/CLAUDE.md](host/CLAUDE.md) |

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
  contract or `src/hal/`, and no board at all for documentation, `tools/`,
  `host/` or `test/`. `envs.py --for-changes` is the one answer;
  `--reaches-host` gives the same answer for the PC build.
- **Every product and experimental build is attached to the run**, packed by
  `pack_release.py --only <env>` exactly as a release would pack it -- four
  parts, one merged image, FLASHING.txt -- and kept for 30 days. That is how
  a build reaches the owner of a board nobody here has, before it is
  released; issue 200's board was the first. `envs.py --matrix` carries
  each environment's `kind` so the step runs for those only: a probe is
  built to prove it still compiles, and nobody flashes one from a download.
- **Each environment builds in its own job, in parallel.** `ci.yml` is four
  jobs: `plan` runs every repository check, asks `envs.py` what to build and
  installs all the toolchains once into the one cache it alone saves; `build`
  is a matrix with one runner per environment and `fail-fast: false`, each
  named after its board (`build E32R28T-1 (app)` -- `envs.py --matrix` reads
  `BOARD_NAME` from the board section, so a red job says which board broke and
  the environment beside it says how to reproduce it), each
  restoring that toolchain cache read-only plus its own per-environment object
  cache; `host` builds the PC program and runs the host tests (below);
  `verify` waits for all three and fails if any did. One runner building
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
  on a pull request or push that touches what the image is built from, on a
  `card-rg40xxv-*` tag, and once a week
  in full from source, ignoring the stored OS base, so a vanished upstream
  tarball is found on a Monday rather than on the day an OS change needs it.
  It is not part of `verify`: it takes an hour when the OS changed, and it
  protects a download rather than the firmware.
- **The card image rebuilds the OS only when an OS input changed.** A full
  build is 50-80 minutes; Braino on a stored OS base is about two and a half.
  **`tools/card_inputs.py` is the one definition of which files are the OS**
  -- every file in `host/rg40xxv/` but Braino's package, the boot menu, the
  card layout, `post-image.sh` and the overlay's contents (its file names
  count) -- and of the workflow's trigger paths. The base is named after the
  hash it prints, the download cache is keyed on the same hash, and
  `tools/check_card_inputs.py` fails if the workflow's paths or Buildroot
  version drift from it or if anything else starts keeping a list. Never key
  the base on `src/`, `host/src/` or a date. A push to `main` or `dev` is
  never cancelled, because the full build after an OS change is the run that
  stores the next base, and a push that finds a base over 60 days old stores
  it again so it does not expire. `host/rg40xxv/README.md` ("In CI") has the
  detail.
- **A diagnostic is built only when its own source or `platformio.ini`
  moves** -- `tools/envs.py --for-changes` derives that from each one's
  `build_src_filter`, so touching `src/battery_diag.cpp` builds the four
  batdiag environments and nothing else. A board header does not trigger one:
  the product environment for that board already compiles the same header, so
  building the probe again is a slower way of learning the same thing.
- **The Pages workflow builds product environments only.** It offers no probe
  for download, so it has no business compiling one.
- **A release publishes product environments only.** Every tag used to attach
  fourteen probe images nobody downloads; whoever needs one has the toolchain
  open and runs `pio run -e batdiag -t upload`, which gives them the current
  build rather than one a tag froze.
- **A new environment with no `custom_env_kind` fails the checks.** An
  unclassified environment cannot be a default in either direction without the
  wrong answer being silent.

Ten diagnostic environments exist for hardware triage. Build one by name
when you need it:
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
  `SystemSuspend`, `SleepPower`, `PanelArt`, `DevicePose`). `tools/check_platforms.py`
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

- **BLE pulls in NimBLE, not Bluedroid.** `h2zero/NimBLE-Arduino` costs ~192 KB of flash for host plus controller; the core's Bluedroid stack costs several times that and this partition cannot absorb it.
- **NimBLE's log level is set on its own, to warnings.** Left unset, NimBLE-Arduino copies `CORE_DEBUG_LEVEL` (`NimBLELog.h`), so the core's INFO made it print `New advertiser: <MAC>` for every device a Nearby scan heard -- 3.6 KB/s on the bench, 99.9% of all serial output, strangers' Bluetooth addresses in logs that get pasted into issues, and lines interleaved into the middle of `[boot]` and `[ident]` replies. `CONFIG_NIMBLE_CPP_LOG_LEVEL=2` in `[common]` fixes it without touching the core's own level. It did not change the frame rate -- NimBLE prints from its own task -- so do not expect it to explain a slow `worst=`.
- `lib_ldf_mode = deep+` is required on `env:app` — transitive library headers do not resolve without it.
- **TFT_eSPI is configured entirely through `-D` flags in `platformio.ini`** (`USER_SETUP_LOADED=1`, pins, `USE_HSPI_PORT`, fonts, SPI speeds). There is no `User_Setup.h` — editing one would do nothing.
- **One board = one `[board_*]` section plus one profile header.** `platformio.ini` splits into `[common]` (true of every board), `[esp32_common]` (the MCU), and a `[board_*]` section per board holding only the TFT_eSPI macros, `BOARD_NAME` and `GUME_BOARD_HEADER`. An environment composes `${common.build_flags}` with exactly one `${board_*.build_flags}`. Put a board-specific `-D` in `[common]` and it becomes a claim about every board — `check_boards.py` fails on that. The panel is described twice, to TFT_eSPI and to us, and `BoardConfig.h` static_asserts `TFT_WIDTH`, `TFT_HEIGHT` and `TFT_BL` against the profile so the two cannot disagree past the compiler.
- The flash layout is `partitions.csv`, the same on every ESP32 board: a 3.5 MB app and 448 KB of data files. It replaced the core's `huge_app.csv` (3 MB app, 896 KB data) in 5.16.0; `nvs` and `otadata` did not move, so an update keeps every player and setting, and the data partition's new start reformats it once (the practice history). The flash budget every document is checked against is read from its `app0` row (`tools/elf_size.py`), never typed in. Flash is the scarce resource; artwork and data tables dominate.
- `CYD_SCREEN_ROTATION=3` is landscape with the USB edge at the bottom. `Board::pollTouch()` compensates for every rotation, so don't hand-correct coordinates in game code.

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

### The one that bites silently

`APP_REGISTRY[]` (`src/engine/AppRegistry.cpp`) is the launcher spine. Each playable game's own `AppMetadata` now carries its launcher index, icon and default visibility, while the registry binds that metadata to a concrete `GameInstances` member. A bad merge can still duplicate or skip an index inside those metadata blocks, and the result still compiles; the symptom is a tile launching the wrong game or appearing in the wrong place.

After any merge, rebase, or conflict resolution touching `AppRegistry.cpp` or a game's local `AppMetadata`, re-run `python tools/check_catalog.py` before doing anything else.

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

Flash is global and nearly the binding constraint (3,606,081 / 3,670,016 bytes,
**98.3%**; NimBLE plus the BT controller account for ~192 KB of that, and four
languages of the system screens for 87 KB). RAM sits
at 122,420 / 327,680 (37.4%) -- higher than it was, deliberately: RowList holds
its rows in fixed buffers, wide enough for Hindi at two bytes a letter, for zero
heap traffic, and storage diagnostics keep their
profile-move buffers static. On this device that is a good
trade every time. Two agents can each add artwork that fits locally and together overflow it. Read the size line from `pio run` and report it when you add data tables or images.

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

`setup()`/`loop()` in `src/main.cpp` delegate to a `BrainoApp` singleton defined in `src/engine/AppRuntime.*`, which owns every screen as a `static` instance and implements `GameHost`.

Runtime views are now only **Game** (including Launcher, Profiles, Settings and ordinary games), **ScreenSaver** (self-playing Pong that mirrors rally colour onto the case LED), **Asleep** (backlight off, panel in low-power state) and **Locked** (the hold-to-unlock guard between either of those and the screen underneath). Boot opens the Profiles app first; after a profile is chosen, `goHome()` activates `LauncherApp` through the same `begin`/`update`/`render` lifecycle as the rest of the screens.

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
- **After `SleepPower::STATION_REST_AFTER_MS` (5 minutes) asleep the Wi-Fi
  station is stopped** (`BrainoApp::tickStationRest()` ->
  `Board::restWifiForSleep()`), and started again on wake
  (`Board::wakeWifiFromSleep()`). It is `esp_wifi_stop()`, **never
  `WiFi.mode(WIFI_OFF)`**, which de-initialises the driver -- and a de-init
  beside a live Bluetooth controller is the teardown that has panicked this
  device. The driver, its netif (still named `braino`) and the BT controller
  stay up, so a find from another console still wakes it. While resting,
  `tickTimeSync()` and `beginTimeSync()` do nothing, or the Synced branch's
  next resync would find the link down and rejoin. On wake a Synced clock
  stays Synced and just rejoins (no NTP query); anything else goes back to
  Idle with no attempt on record, so it joins at once. The update check needs
  the link, so it simply waits for it.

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

- **The press that got you here is swallowed.** `enterLock()` sets
  `swallowTouch_`, so a press held through a bag can never complete the
  gesture however long it lasts.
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
  timer against an already-expired `lastActivityMs_`.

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
  as a touch. With a notice up it puts the notice away instead of going Home,
  on the launcher too: a console with no touch panel has nothing else to press
  a notice with. It counts as activity, or the saver would arrive a moment after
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
    rows whose colours are all recorded, a button's bevel included), as a
    bar inside a tab's foot, round a header glyph in the gap the header
    leaves (`Focus::Ring`). The first version
    erased a header ring with `requestChromeRender()`, and on the launcher
    that is a quarter of the panel: every move off a badge flashed the
    screen. Erasing happens only where the control is still drawn exactly
    as recorded (`Focus::stillDrawn()`); anywhere else the screen has
    already painted over the ring.
  - **A selection belongs to one screen.** A new screen starts with none
    and the next press brings it up afresh; carried over, the ring landed
    on whatever was nearest the last screen's control.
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
- **A supported board must be flashable from the web installer.** `tools/gen_site.py` derives the picker's board list from the `[board_*]` sections rather than a hand-kept list, and refuses to generate until a new board has a `BOARD_DETAILS` label, an offered environment and a CI build behind it. `tools/check_boards.py` reports the same gaps without a build. "Supported" means someone who owns the board can flash it from the page, not that it builds here. The one exception is a board whose images are all `custom_env_kind = experimental`: it keeps its label and offered environment so publishing is one word, and `gen_site.py` skips it -- today, the Attaky Core.
- **`SCREEN_WIDTH` / `SCREEN_HEIGHT` are derived, not stated.** They come out of `BOARD.screenWidth()` / `screenHeight()`, which rotate the panel's native size by the profile's landscape rotation. Do not reintroduce a literal 320 or 240 next to them; a board that states its size twice will eventually state it two different ways.
- **Which way up the screen sits is decided in one function, from two facts with two owners.** `BrainoApp::effectiveRotation()` takes the board profile's landscape or portrait rotation -- a fact about where the USB socket is -- and adds half a turn when `Board::screenFlipped()` is set, which is a fact about the enclosure the board was put in and therefore the owner's to state, not the profile's. Every caller goes through it (launch, home, the saver, resume), so no screen calls `setRotation()` and a new caller cannot forget the flip. A screen or console command that changes either setting calls `applyOrientation()`, which turns the screen that is up only when its rotation actually changed -- Settings is always landscape, so choosing Portrait from it must not repaint anything. The flip turns games as well as menus; the layout still turns only the menus. Settings shows the two as ONE four-position control and stores them as two, because the layout is what the launcher and every `followsLayout` screen already read. **Rotations 1 and 2 were never reached by the product before this**, so a new board has to be checked for drawing and touch in all four positions, not two. The touch calibration wizard is the one thing that still draws in a fixed rotation of its own.
- **Every screen is a `Game`.** Launcher, Settings, Wi-Fi, Profiles, Scores, System Info and About are all `Game` subclasses with the same `begin`/`update`/`render`/`end` lifecycle.
- **`end()` is called on every screen change** via `BrainoApp::leaveActiveGame()`, before the next screen's `begin()`. Add new transitions through that funnel, not by assigning `activeGame_` directly. Override `end()` for anything a screen holds that outlives a frame; nothing here runs off a task or timer, and the hook is what keeps that true.
- **Every game opens on a splash, and it is the runtime's, made of the game's metadata.** A tile press on a playable game (`BrainoApp::openApp()`, which the d-pad's selector also reaches) shows `SplashScreen` -- the launcher icon twice its tile size on that tile's colour, the title, the subtitle, a bar filling for `SplashScreen::SHOW_MS` (1.5s), and a footer of the small wordmark with a drawn trade mark sign and a drawn copyright sign before the holder's name (`BRAINO_COPYRIGHT_SHORT`, read, never retyped) -- with the game's title in the top bar and its canvas and rotation, then goes on exactly as the press always did: Carry on? for a kept game, straight back, or `begin()` (`proceedInto()`). A press starts it at once. Nothing else shows it: coming back from the lock screen, the saver or sleep is not opening a game, and nor is Join, which has just asked its own question. **The trade mark sign is on Braino! and never on a game's name**: most of the names are words anyone may use for a game, and a sign beside them would claim what the project does not own. **No game draws its own splash**, so a new game cannot forget one; what it can get wrong is its metadata, which `check_catalog.py` checks and step 5b of the checklist below has looked at.
- **Leaving a game does not lose it, and that is the runtime's doing, not forty games'.** Home is one press, on a key beside the one that answers, and players pressed it by mistake and lost their game. Every screen is a static instance, so the game was still in memory: it was `begin()`, run again on the way back in, that threw it away. So `leaveActiveGame()` asks the game `keepsGame()` before `end()`, and the next `launch()` of it by the same player calls `resume()` INSTEAD of `begin()` (`AppRuntimeKeep.cpp`). Three answers: **Ask** -- the default, a game with a round, a score or a puzzle in it, and the runtime asks *Carry on? / New game* first on its own screen (`CarryOnScreen`), because leaving and coming back used to be how a player started again and for most games it is the only way there is; **Quietly** -- straight back, for a screen that holds a place rather than a game (the letter being traced, the tab that was open) and for a game with its own way to end one, which is every board game; **No** -- a result screen, a menu, a tool. Five things are load-bearing:
  - **Kept until the console is switched off, and never across a change of player.** The table is RAM, tagged with the player and with `Board::playersEpoch()`, which counts removals -- removing a player moves the ones after down a slot, and a slot number alone would hand the game to whoever sits there now. Another player opening the game gets `begin()`, and that is what ends the kept one: there is one instance of each game.
  - **A game opened and left untouched is never kept.** The runtime requires a press since `begin()` (`pressedInGame_`), so a game does not have to test for it.
  - **`resume()` is also what a game gets after the screen saver, sleep and the lock screen**, with how long it was not being updated. A game with a deadline or a stopwatch moves it on (`Game::movedOn()`), so time away is not counted: before this a countdown ran out behind a dark panel. So `resume()` has to be right when nothing was lost at all, and harmless on a result screen.
  - **Quietly is only for a state the player can get out of.** A game that comes straight back with no question and no control of its own to start over is a game the player is shut in until the console is switched off. If a state has no such control, the answer is Ask.
  - **The question is the runtime's screen, drawn as the game it stands in front of** -- that game's title in the top bar, its canvas and its rotation -- and neither `begin()` nor `resume()` runs until it is answered. Leaving it by Home answers nothing and the game goes on waiting.
- **A quiz that teaches is a course, and its level is the player's, not the visit's.** `src/engine/Course.h` is two pieces, pure C++ and host-tested (`test/host/course_test.cpp`). `Course::Ladder` is a player's level in one game: a meter a right answer pushes up by one and a miss pulls down by two, a step up at +6 and down at -6, so two right in three holds a player where they are; the meter starts again every visit and only the level is kept. `Course::QuestionDeck` deals every item of a level once per pass in a new order each pass, holds back the last eighth so the end of a pass cannot be counted down to, and brings a missed item back after `RETRY_AFTER` (three) others. Math, Multiplication, Counting, Shape Arith, Fingers, Time, Number Line, Calendar, Color Mix, Shapes, Odd One Out, Money, Fractions, Percent, Roman, Sorting, Memory, Cinnamon, Flags, State Flags, State Maps, US States, Space, Spanish, Botany, Human Body, Animals, GRE Words, Elements, Circuits, Word Search, Crossword, Trace and Cursive are built on them, each over a pure `...Course.h` of levels, questions and wrong options with a host test of its own. Five things are load-bearing:
  - **The level comes from `AppContext::courseLevel()` and goes back through `setCourseLevel()`, never from the score.** All three worked it out of the visit (`1 + score / 5`), so every visit began at level 1 and no level could ever fall. Read it in `begin()` and nowhere else -- `resume()` carries on with the ladder it has -- and store only when `Ladder::answer()` returns Up or Down. That pair is what makes the console's `level` command honest: a level set while the game is open or kept is the one its next `begin()` reads (`applies="next visit"`), and nothing overwrites it on the way out -- only a level move in the game still open, which stores that game's own level over it. New game on the *Carry on?* question starts the score again and keeps the level.
  - **One blob per player holds every game's level** (`AppRuntimeKeep.cpp`): `COURSE_SLOTS` entries of a two-byte key and a level byte, because a stored number per game would be two hundred NVS entries of the five hundred there are, against ten per player. The key is an FNV-1a hash of the game's id with the track in its top `COURSE_TRACK_BITS`, never the launcher index -- a game inserted in the list would slide every later game's level onto its neighbour -- and `tools/check_catalog.py` refuses two ids with one key. The runtime reads the blob once per change of player, so `courseLevel()` is a RAM read. Guest's level is held in memory until another player takes the console, and dropped like every other Guest write.
  - **Only the first try at a question moves the ladder.** These screens have no second try; a game that offers one calls `answer()` for the first press only, or guessing all four buttons would climb.
  - **The deck is for a level that can be numbered, `RecentQuestions` for one that cannot.** Up to 256 items, `QuestionDeck` guarantees coverage. A level of hundreds or millions of questions -- Math from level 6 -- draws at random and draws again while the question is among the last ten. Call `deck_.missed(item)` BEFORE the ladder moves: a step resets the deck, and an item number belongs to the level that dealt it.
  - **Up is announced and down is not.** A step up plays `Sound::LevelUp` with a green `pulseRgb()` in place of `beepOk()` -- a tick armed first is cut off by the flourish -- and the new level's name stands over its first question. A step down says nothing at all; the questions get easier, and that is the whole of it.
- **Never sample the battery on the render path.** A task samples it every `Board::BATTERY_SAMPLE_MS` (2s) and publishes a snapshot; `Board::readBatteryTelemetry()` and every accessor only read that snapshot. Each accessor used to run its own blocking 10ms conversion, and a top bar calls two of them; a 2s cache after that only moved the cost onto whichever frame found it expired. See `src/hal/CLAUDE.md`.
- **Ordinary games should not receive the full board anymore.** Use `AppGame` + `AppContext` for catalog games; that surface is limited to `Ui::Renderer` drawing, content, scoped persistence, feedback and basic navigation. The only screens still on `GameHost&` are Launcher, Settings, Wi-Fi, Profiles, Scores, About and System Info, and system screens must guard privileged actions with `requireCapability()`.
- **Profile scoping is automatic and invisible to games.** `Board::scopedKey()` is **private**; it prefixes `p{N}_` and translates plain game keys into compact app-scoped leaves inside `getScore` / `setScore` / `saveBestScore` / `worstScore` / `loadBlob` / `saveBlob`. `BoardStorage.cpp` owns the schema-versioned migrator from the older key format; `BoardStorageMaintenance.cpp` owns NVS usage telemetry and profile deletion: removing a player clears that slot's `pN_` keys, shifts later slots down with their own persisted data, and clears the old last slot. Just call the storage API with a plain key and per-profile behaviour comes for free. Guest (`GUEST_INDEX == 5`) silently **drops all writes** — that is what makes it a guest rather than a sixth player. The one exception is the state of a game being played against another console, which is the console's and not a player's (`saveConsoleBlob()`, see below).
- **Device settings are global, not per-profile**: theme, language, layout, screen flip, brightness,
  sound on/off, volume, Wi-Fi credentials, NTP, NTP resync interval, timezone,
  deep sleep.
  Sound belongs on that list for a reason worth stating: the speaker belongs to
  whoever is in the room, and a console that came back loud because a different
  player picked it up is a poor thing to hand a young player in a quiet house. Per-profile: scores, mastery blobs, game visibility, course levels.
- **A screen's words go through `Lang::tr()`, at the moment they are drawn.**
  The system screens come in five languages; English is the source's, and a
  string with no translation comes out in English (`src/ui/Lang.h`,
  [docs/LANGUAGES.md](docs/LANGUAGES.md)). Four rules:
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
  a player another in Profiles -> Edit -> *Theme and saver* (or the console's
  `look`), and the player has no control for it. One `p<N>_look` U16 per
  player, absent meaning "the console's" (`src/hal/PlayerLook.h`, pure,
  `test/host/player_look_test.cpp`), so it moves and clears with the player's
  other keys. **The administrator and Guest have no look of their own**: they
  see the console's, so the console's own setting is always what an
  administrator is looking at when changing it. `Board::activeThemeMode()` /
  `activeSaverStyle()` answer for the active player from a RAM mirror reset
  wherever the visibility mirror is; `BrainoApp::applyPlayerLook()` sets the
  theme in `leaveActiveGame()`, so a change of player is in the new theme
  before the next screen's full paint, and the saver reads
  `activeSaverStyle()` as it starts.
- **The admin PIN gates every route to admin powers**: switching to the admin
  profile, opening its Edit menu (rename plus its per-player game list), and
  the serial console's `unlock` (see "The serial console"). One profile is admin
  (`Board::adminProfileIndex()`, one `uint16_t` PIN beside it in NVS). Add
  another way to become admin and it needs the same gate. It is asked **every
  time**, including when already admin: being admin is not evidence about who
  is holding the device, which is the whole threat model. The console's
  unlock is the one that lasts beyond a single action -- a batch of commands,
  expiring two minutes after the last one -- because a script configuring a
  bench is one decision, not twenty; `lock` ends it and the tool always sends
  it.
- **Per-player game visibility and profile removal are admin-only; renaming is
  not.** `ProfileApp` gates on `board.isAdminProfile(board.activeProfile())`
  — the *actor*, not the profile being edited. Those two are different
  questions and conflating them is exactly how Remove ended up available to
  every player. The Games list stays readable by anyone on purpose: a player who
  can see a game is switched off is better served than one facing a launcher
  that is short for unexplained reasons.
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
- **Settings, Wi-Fi and System Info are the admin's alone.** They carry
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
  `ORDER` wherever it belongs. Five things are load-bearing:
  - **It stores through the calls the screens make**, each choice as it is
    made, so nothing is applied at the end, any step can be skipped, and
    *Set up again* has nothing to undo. It removes no player outside a first
    run (`SetupFlow::mayRemovePlayer()`). **A question nobody answered stores
    nothing**, so a console that skipped the time zone, or the whole setup,
    looks it up as any console without a picked zone does: on its first
    connection after each start, and on Sync.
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
    type a coordinate into it and it will not.
  - **Only what cannot wait is a notice while it is up** (`noticeText()`):
    the battery, and words from the serial console.
- **Boot must not leave the admin profile active.** `BrainoApp::begin()`
  drops to Guest if it finds admin selected. The picker's Done button goes home
  with whatever is already active, so a remembered admin selection is a PIN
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
- **A PIN's digit count is not derivable from its value.** `0000` and an empty
  field are both zero, so every PIN entry point tracks digits separately from
  the number, and only judges an entry once it is exactly four long. Both
  screens got this wrong first time and silently accepted a three-digit prefix.
- **Both PIN pads are laid out against the live `tft.width()`/`height()`.** The
  first version hard-coded rows at y=220 and the action buttons at y=270 on a
  240px-tall panel, so the bottom row, DEL and OK were all drawn off the screen
  and there was physically nothing to press. Anything added to either pad must
  still end above `screenH`.
- **Each playable game declares its own metadata once.** `AppMetadata` owns id, title, screen title, subtitle, launcher label, blurb, score pointer, launcher icon, launcher index and default visibility. `APP_REGISTRY` only binds that metadata to the concrete static instance.
- **`APP_REGISTRY` holds the 53 playable games plus 7 launchable system apps.** The launcher itself is not a tile in that table; it is `LauncherApp`, activated by `goHome()`.
- **Metadata launcher indices must stay contiguous and index-aligned.** `check_catalog.py` enforces this now, but the failure mode is still the same: a misalignment launches the wrong game from the right tile. **The index is a game's identity, not its tile's place**: kept games and the catalogue checks key on it, and the launcher shows the games by title.
- **The launcher lists the games A to Z, and a rail of letters finds them.** `appVisibleAt()` walks the registry in title order (`LetterRail::compareTitles()`: case aside, anything not a letter after Z), games first; the system apps follow on a page of their own (`LauncherApp::slotEntry()` / `slotCount()` lay the grid out in slots, with empty ones to the end of the games' last page). The rail down the right of the grid (`AppRuntimeLauncherRail.cpp`, arithmetic in `ui/LetterRail.h`, `test/host/letter_rail_test.cpp`) has a stop for each first letter the player's visible games have and a computer for the system apps -- **derived every paint from the titles, so nothing about it is typed in**: a game added tomorrow adds its letter by itself, and a hidden game takes its letter away. Pressing a stop, or scrubbing down the rail, turns to that letter's page; the stops on the page up now are lit. It takes a second column only where one would make its stops shorter than `LetterRail::MIN_PITCH` (13px), because the d-pad's selector ignores anything under 12: **each stop is a fill and an outline of one box, so the Attaky Core's and the Anbernic's keys reach it as they reach any button, with no code that knows keys exist.**
- **The launcher's writing is one size whichever way up the console is.** `LauncherApp::chooseStyles()` measures every title and every subtitle against the tiles of both orientations -- the panel as it is and turned a quarter -- and each kind takes the largest size at which all of its kind fit in both: titles font 4 (26px) or font 2, subtitles font 2 or font 1. Font 2 doubled is not offered: on the Portal+ in landscape it read as shouting. The icon is doubled only beside a 26px title, so icon and text move together. It logs `[launcher] WxH: titles font F xS, subtitles ...` once per layout, naming the app that held a size down. **Android is the one exception**, through `LauncherText::perOrientation()` (`src/hal/LauncherText.h`, one answer per platform: no on a board, yes on Android, `BRAINO_LAUNCHER_TEXT=orientation` on the PC build): a tablet's landscape tiles are far wider than its portrait ones, so there the sizes are measured against the way up the console is now, and the log adds `(this way up only)`. The icon stays its tile size there -- doubled beside the bigger text it read as too big on the Tab A.
- **Every subtitle is a short sentence and ends with a full stop.** "Times tables.", "Friend or computer." A new game's subtitle does too.
- **The launcher shows the profile name as plain text, not a button, and a whole name always fits.** `LauncherLayout::profileRect()` is both where it draws and the touch target. In landscape it shares the mark's row, not the copyright's: after the copyright it lost pixels to every control added to the badge row until a nine-letter name ran over the hairline and under the padlock. Beside the mark it runs to 4px short of the header's hairline (`LauncherLayout::headerDividerX()`, the status group's left edge, so it divides both rows) and `drawProfileName()` uses font 2 when the name fits and font 1 when it does not -- `PROFILE_NAME_MAX` characters of font 1 always fit -- so a short name reads large and a long one is made smaller rather than cut. In portrait it has the second row up to the same hairline. **The mark and the copyright never move to make room**; everything else in the header can.
- **This console's tag sits left of the rune while the beacon is on the air** -- the four characters other consoles see it as, read from `BleBeacon::configured().deviceId`, never retyped, so people in a room can tell each other their numbers. Nothing new goes on the air: it is the tag the beacon already sends. It is text and nothing else -- not pressable, and never a fill and an outline of one rectangle, so the d-pad's selector does not stop on it -- and it is drawn only where `LauncherLayout::beaconIdShown()` measures room: the name beside the mark must still hold `PROFILE_NAME_MAX` characters of font 1 with the tag in the badge row. On a 320px panel in landscape that is false for the administrator (the gear takes the room) and true for every other player. The runtime repaints the header alone when `BleBeacon::active()` changes. The top bar has no rune and no room, so it carries no tag.
- **The launcher header's status group is packed, not placed.** The clock with its sync check (and the gear, for the admin) on the top row, and the Bluetooth rune, padlock, speaker, Wi-Fi and battery on the badge row, are packed from the right edge out of only what is there -- no gear for a non-admin, no battery on a board without battery sense, no rune while the beacon is off -- so nothing missing leaves a hole. The group is the same shape in both orientations, with the hairline at its left edge in both. All of it is `LauncherLayout` (`clockRight()`, `syncCx()`, `wifiCx()`, `batteryLeft()`, `bleCx()`, `lockRect()`, `speakerRect()`, `gearRect()`, `headerDivider*()`), read by the drawing, the runtime's padlock and speaker hit tests and the d-pad selector alike: **never place a header glyph off a constant of your own.** While the gear is drawn, the speaker's touch slop ends two slops short of it, because the runtime takes padlock and speaker presses before the launcher sees the gear's; the controls therefore move when the gear comes or goes, which is only ever a change of player and a whole repaint. The battery is drawn left-aligned in a slot as wide as its widest reading, so a minute's change of percentage never moves a control. The clock is right-aligned against its check, and the hairline allows for the widest time, so the minute repaint never moves it either.
- **The launcher header is laid out by `LauncherLayout`, in one place, and ordered by how often each thing is there.** Landscape: the mark and the name, then the clock with its sync check and the gear, on the top row; the copyright, then Bluetooth, padlock, speaker, Wi-Fi and battery on the bottom row, right-aligned under the gear. Portrait: the mark and the copyright; the name and the gear; the clock and its sync check on the left of the third row and the same badge group on its right. Four rules hold it together. **The sync check sits with the clock**, because on its own it means nothing. **Bluetooth is outermost**, because it is drawn only while the beacon is on and its absence must leave a gap rather than move the rest. **The gear is the top bar's** -- `Ui::CONTROL_H`, 8px in from the right edge -- because at 26px here and 18px in every app it looked like two controls. **And the gear is kept away from the padlock and the speaker**: the runtime takes their taps before the launcher sees the gear's, so a speaker under the gear would turn taps on the gear's lower edge into Mute; Wi-Fi and the battery sit between them. The battery badge is **one width at every level** -- the width `100` needs, digits centred -- because a badge that shrank from 10% to 9%, just as it turned red, looked like a glitch. The badge group is still laid out right-to-left off `Ui::batteryBadgeWidth()`, which is 0 on a board with no battery sense, and the padlock's position (`screenW-110`) leaves room for it. The clock is `12:41P`, not `12:41 PM`, which is what bought the name its width. Anything new in that header: measure, don't guess.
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
  can end, a touch and the BOOT key and its own timeout, funnels through that
  one function. Note what this is *not*: nothing reaches past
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
warning 1.2x against both; and `--themes` writes `colour-safe-<kind>.png`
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
2. In the game's `.cpp`, declare one `AppMetadata` block. Blurbs render at font 1
   across ~292 px, so keep them under ~46 chars. Put the launcher icon,
   launcher index and default visibility in that metadata block, not in the registry.
3. If it records a score, declare one local `AppScoreInfo` and point the metadata at it.
3b. Say what the game owes a player who leaves in the middle: `keepsGame()` in every state the screen can be in (Ask, Quietly or No -- the rule is in `src/games/CLAUDE.md`), and `resume()` if it has a deadline or a stopwatch. Then leave it in the middle and come back, on the PC build or a board.
3c. If it asks questions at levels, make it a course rather than working a level out of the score: a `Course::Ladder` started from `courseLevel()` in `begin()`, `setCourseLevel()` when the ladder moves, a `QuestionDeck` for a level that can be numbered or `RecentQuestions` for one that cannot, and the level's real mistakes as the wrong options -- in a pure `<Game>Course.h` with a test in `test/host/`. The wiring is in `src/games/CLAUDE.md`, the invariant under "A quiz that teaches is a course" above.
4. `src/games/GameInstances.h` — the game's instance as a member; `src/engine/AppRegistry.cpp` — its one-line accessor, and a `metadataCatalogApp(...AppMetadata(), instance)` entry at the intended playable position.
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
14. Build the host version and look at the new screen there --
    `BRAINO_TAPS` walks to it, `BRAINO_SHOTS` photographs the firmware's own
    frame. No board, no lock. A build failure means the game reached for a
    platform call `host/shim/` does not answer yet: add the shim, never an
    `#ifdef` in the game.
15. Flash it and actually play it. Take the board lock first. The host build
    is not the panel: colours, SPI time and touch feel are only true there.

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
  name or a game description to the template — see step 11 above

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
`requestChromeRender()`, not `requestRender()`. A notice is neither. It has
its own strip along the bottom, and `requestBannerRepaint()` is all it asks
for.

- `render()` should guard static chrome behind `if (needsFullRender())` and draw dynamic parts unconditionally.

These three are `protected`; the public surface is `needsRender()`, `clearDirty()`, and `requestRender()` (which forces a full repaint, used when returning to a screen). First paint is always full.

**A partial repaint's clear rectangle must be derived from what it has to avoid, never typed in.** This is the most expensive mistake in this codebase to *see*, because the code reads correctly and the wrong pixels appear only after some other element redraws. `TimeGame` has now produced it twice. Its score header cleared two 140px-wide strips -- far wider than the text needed -- while the clock dial spans x=113..207, so every score change erased 37px off each shoulder of the clock and left the face as a narrow strip with square bites out of it. It happened on the first frame, on every board, from the day the screen was written; the 4-inch panel simply made it 48px a side. The same screen had already been caught clearing a prompt strip that took the bottom off two answer buttons.

So: write the geometry once, at file scope, and derive every clear rectangle from it with a few pixels of daylight -- `HEADER_W = CLOCK_CX - CLOCK_OUTER - MARGIN - GAP` rather than `140`. Leave a `static_assert` where the derivation could collapse. Exact adjacency is not good enough on a scaled panel: positions scale by their axis and radii by the smaller of the two, and each rounds independently.

**And note that `tools/gen_screens.py` cannot catch any of this.** A mock-up draws elements in isolation, in the order the generator happens to use, with no clear rectangles at all -- so an ordering bug or an erase-over is invisible in it by construction. The Time mock-up also omitted the question label entirely, which is how a dial printed over that sentence survived every screenshot review. When a screen looks right in `docs/screens/` and wrong on the panel, this is the first thing to suspect.

**Clip scrolling content with `tft.setViewport(x, y, w, h, false)`** and reset it after. Skipping rows that fall entirely outside the viewport is not enough — the row straddling the edge still draws in full and smears into the chrome above it, which is what System Info did into its own tab strip. `vpDatum=false` keeps drawing coordinates absolute, so nothing else in the draw loop changes.

Most games still repaint wholesale. Cinnamon is the reference for partial redraw — it was also a photosensitivity concern at full-flash rates, so prefer partial redraw for anything that updates rapidly.

Playable games are authored against a fixed 320×240 landscape canvas, which `ScaledRenderer` fits to the panel `PanelSize` reports -- a whole scale centred from twice the canvas up, the fractional fill below it. Launcher and system/UI apps support portrait (`LayoutMode::Vertical`; the launcher is 2x3 in landscape and square in portrait: 3x3 where three columns beside the A-Z rail are each at least `MIN_DENSE_TILE_W` (85px) wide -- the 4-inch board and the Android frames, on the Portal+ and the Galaxy Tab A -- and 2x2 on a 240px panel. `LauncherLayout::grid()` is the one answer to "how many columns and rows", read by the tile rects, the page size and the tile colouring alike; in portrait a subtitle too wide for its tile goes onto two lines rather than being chopped).

**System/UI apps** (Settings, Wi-Fi, System Info, Profiles, Scores, About, Nearby, and any future app-style screen beyond the playable game catalog) read `tft.width()` / `tft.height()` at render time rather than the compile-time constants `SCREEN_WIDTH` / `SCREEN_HEIGHT`, and lay themselves out against them: the same screen runs on every panel size.

**Portrait is decided screen by screen, not owed by every screen.** The rule used to be that every system app must work in both orientations, and Settings and Wi-Fi were listed as violating it. The maintainer withdrew it when closing issue 22 as not planned: no supported board has a gyro, so orientation is a setting somebody chooses rather than how the console is held, and some screens -- the status row is the clearest -- are better in landscape because of screen space, not taste. So a screen that reads better in one orientation may say so (Settings is always landscape). What already works stays working: the launcher, the lock screen and the saver lay out against the live size in both orientations and must keep doing so. Reopening portrait for a screen is its own issue for that screen. Use `Ui::drawTab()` + `Ui::drawTabBaseline()` for multi-section content; the tab strip width adapts by dividing `tft.width()` at render time.

## Layout

```
include/BoardProfile.h    the contract every board fills in
include/BoardConfig.h     selects one profile; derives SCREEN_* from it
include/BuildStamp.h      branch/commit/build-time accessors
include/FirmwareVersion.h FIRMWARE_VERSION: the version plus +<device>
include/boards/           one header per supported board -- the ONLY place
                          in the tree that names a GPIO      include/AppVersion.h
src/main.cpp              bringup entrypoint + normal app setup/loop
src/BuildStamp.cpp        which build this is; recompiled every build
src/wifi_diag.cpp         standalone radio test (env:wifidiag only)
src/s3_diag.cpp           standalone ESP32-S3 bring-up probe (env:s3diag only)
src/diag4.cpp             standalone 4-inch ST7796 bring-up probe (env:diag4 only)
src/engine/               Game, LauncherApp, GameCatalog, AppRegistry, NearbyPlay,
                          AppRuntime, AppRuntimeLock, AppRuntimeNotify (the
                          notice strip), AppRuntimeIdentity,
                          AppRuntimeSelector (the d-pad's selector, on a
                          board with keys), AppRuntimeLights (the
                          console's light test),
                          AppRuntimeConsole (+Settings, +Profiles),
                          AppRuntimeKeep (the game a player left) +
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
                          GameSubjects (the subject each game is in),
                          ConsoleText,
                          ScoreCatalog, Progress,
                          Savers (the screen savers beside Pong),
                          RecentQuestions, Course (the kept level and
                          the deck that turn a quiz into a course; pure,
                          host-tested), ContentLoader
src/games/                one .h/.cpp pair per game + GameInstances.h +
                          LetterTracer (the finger-tracing engine Trace and
                          Cursive share: logic, Draw, Arrows, Words and a
                          Layout header), CursiveGlyphData (generated) +
                          Country/State, Maze and Trace data.
                          Wi-Fi is WifiApp (phases, input, drawing),
                          WifiPassword (the password phase) and
                          WifiConnect (scan, join, rejoin); Profiles is
                          ProfileApp, ProfileDraw, ProfileRename,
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
                          Chess is six .cpp against two headers -- ChessGame
                          (flow, input), ChessDraw, ChessNet (the lobby and the
                          nearby game), ChessSave, over ChessRules (the rules)
                          and ChessAi (both computer levels), which are pure
                          C++ with no Arduino and are host-tested; Sea Battle is four: SeaBattleGame
                          (flow, input, the fleet), SeaBattleDraw,
                          SeaBattleNet, SeaBattleSave.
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
                          Sound.h (the cue vocabulary), BoardButton (the BOOT
                          key), BoardUpdate (is a newer firmware available --
                          a notice, never an OTA), PlayerLook (a
                          player's own theme and saver, or the console's;
                          pure and host-tested), TrafficLog (every
                          request to the internet, kept 31 days; pure and
                          host-tested) + BoardTraffic (its NVS key and
                          lwIP's SNTP answers), PowerProbe (what each
                          platform implements) + PowerMonitor + PowerLedger
                          (where the battery went), SystemSuspend (Deep
                          sleep, where a platform can), SleepPower (the
                          clock and the Wi-Fi station while the panel
                          sleeps), BoardStorage, storage
                          maintenance, TouchTypes, BoardKeys (the keys,
                          as one held set: HeldControls), ControlJobs
                          (what each button is for -- shared with the
                          Linux host), BoardExpander (the Core's AW9523s:
                          one driven, one parked as inputs),
                          PanelSize (how big the panel is: the profile's
                          on a board, found at start-up on the host),
                          BoardModules + modules/ (what is clipped on,
                          found at boot: the module table and one driver
                          file a module -- keyboard, gamepad, fuel gauge,
                          the three Expand modules), Clock, Watchdog
src/ui/                   Renderer, TftRenderer, Lang (the language the screens
                          are in, and tr()) + LangText (how translated text
                          is encoded and where it may be cut; pure,
                          host-tested) + LangFont (draws the letters the
                          panel's fonts lack) + LangStrings and LangGlyphs
                          (generated from lang/*.po by tools/gen_lang.py),
                          ClockArt (the drawn clocks:
                          stroked figures, flip, analog, digital),
                          PaintClip (the arithmetic of
                          the renderer's paint clip), Ui, Keypad,
                          TypingPanel (a text field with the keyboard
                          typing: no keypad, and the button that brings it
                          back), LauncherIcons,
                          FocusRecorder (the controls on the panel, as
                          drawn), FocusMath (where the selector goes next;
                          shared with the Linux host), RingColour (the
                          selector ring's two tones, measured; pure,
                          host-tested),
                          LauncherLayout, LogoMask (generated -- the product
                          mark, as a one-bit silhouette), PanelArt (the mark
                          drawn by a platform that can do better than the
                          mask), Stops (what a
                          screen says about its board: whether the d-pad's
                          selector may stop on it just now)
lang/                     the translations, one .po a language; every entry
                          marked fuzzy is a machine draft nobody has read
tools/                    gen_screens.py, gen_site.py, check_docs.py,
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
                          gen_gameplay.py (each game's mock-up, played --
                          docs/gameplay/*.gif, shown on the site; watch
                          every one after regenerating),
                          gen_logo_mask.py (the product mark, from
                          tools/braino-badge.svg -- writes a preview that MUST
                          be looked at),
                          gen_cursive_glyphs.py (cursive letterforms, from a
                          GPLv3 dotted teaching font -- writes a preview sheet
                          that MUST be looked at),
                          check_boards.py, check_catalog.py,
                          check_contrast.py (every theme's colours against
                          the WCAG floors),
                          check_platforms.py (one src/ for every platform:
                          no platform #if, an implementation per platform,
                          Attaky code only in the Attaky image),
                          check_privacy.py (the closed list of outbound
                          flows), run_host_tests.py (every test in
                          test/host/),
                          check_frame_rules.py, check_identifiers.py (no MAC
                          or public IP may reach this repo -- see the rule
                          above),
                          check_licenses.py (every file states its licence,
                          its holder and what reuse requires; --fix writes
                          the missing ones, and every generator imports its
                          header_for()), build_stamp.py,
                          envs.py (which environments are the product and
                          which are bench probes -- the only list),
                          card_inputs.py (which files of the card image
                          are the OS -- the only list) +
                          check_card_inputs.py,
                          pack_release.py, split_render.py,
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
                          doc.template.html — the shell for privacy.html and
                          learning.html, which tools/doc_pages.py renders
                          from PRIVACY.md and docs/RESEARCH.md, so the policy
                          and the research basis are written once
                          featured.template.html + featured.json + featured/ — the
                          Featured page: every piece of coverage with the
                          date it ran, a dated screenshot, its SHA-256 and
                          a Wayback Machine copy
                          experimental.template.html — builds waiting for a
                          tester, and the two Android devices;
                          android.template.html — Braino on the Portal+ and
                          the Tab A: what runs there, never how to put it there
.github/workflows/        ci.yml validates checks, then builds one job per
                          environment in parallel (`verify` is the required
                          check that judges them), builds the PC program
                          and runs every test in test/host/; pages.yml publishes
                          the site from the same firmware set;
                          release.yml publishes a tagged release with
                          every firmware image attached; card-image.yml
                          builds the RG40XX V's card image and its source
                          bundle -- Braino alone, on an OS base a full build
                          on dev or main stored, unless the OS changed --
                          and card-rg40xxv-v<version>, which release.yml
                          tags beside every release, publishes both as
                          that version's card; it also runs in full once a week
docs/                     SD_CONTENT_SPEC.md, PORTING.md, screens/,
                          LANGUAGES.md (correcting a language, adding one,
                          converting a game, and what it costs in flash),
                          lang-sheets/ (every system screen in each
                          language, from the PC build),
                          DATA-FLOWS.md (every flow off the device, with
                          file:line -- PRIVACY.md at the root rests on it),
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
                          cmake/ (aarch64 toolchain, the shared
                          source list), android/ (the Portal+ APK:
                          the same build as a home-screen app), muos/ (the
                          RG40XXV launcher and card packer), rg40xxv/ (the
                          RG40XX V's Braino-only Buildroot image: build.sh,
                          configs/, board/, package/, and rocknix/ --
                          ROCKNIX's H700 patches and device trees, verbatim)
```

## Cutting a release

A release is a tag. Everything else is automatic:

```bash
git tag -a v5.0.1 -m "Braino! 5.0.1" && git push origin v5.0.1
```

`.github/workflows/release.yml` then builds every product environment --
`tools/envs.py --product`, never a list in the YAML -- packs them with
`tools/pack_release.py`, and publishes a GitHub release with all four parts
plus a single `-merged.bin` per environment, `SHA256SUMS.txt` and
`FLASHING.txt`. The diagnostics are deliberately not attached; they are built
from source by whoever is holding the board.

**The release is not done until the RG40XX V's card is published beside
it.** The same workflow tags `card-rg40xxv-v<version>` on the same commit and
starts `card-image.yml` on it, which publishes the image, `write-card.ps1`,
the update for a card that has Braino (`braino-rg40xxv-update.zip` and
`update-card.ps1`, which keep the players' `BRAINODATA`), the checksums and
the corresponding source as a release of its own, never
marked latest. The site's Install tab links to that tag by name
(`gen_site.py`'s `card_tag()`), so a version with no card is a dead link on
the page. 5.14.0 shipped without one because the card was a second tag
somebody had to remember to push; check the card release exists before
calling a release finished. Any other `card-rg40xxv-*` tag publishes a test
build as a pre-release.

Before tagging, on `main`:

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
   release notes are lifted from it verbatim -- notes written by hand are a
   second changelog that agrees with the first only on the day it is written.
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
`5.14.0+h700`, `5.14.0+host`. The owner decided it on 2026-11-13: one release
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
  handheld image names its family from CMake (`-DBRAINO_VERSION_TAG=h700`
  in `host/rg40xxv/package/braino/braino.mk`).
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

Afterwards, open the next version on `dev` as a `-SNAPSHOT`, so a board
flashed from `dev` cannot be mistaken for the release it is ahead of.

## The web installer is part of the deliverable

`https://iamankushpandit.github.io/Gume/` flashes a board from the browser over
Web Serial. `.github/workflows/pages.yml` builds every product environment
(`tools/envs.py --product`) on every push to `main`, runs `tools/gen_site.py`,
and drops the resulting `.bin` files beside the manifest that points at them.
It offers the ESP32 boards and the Attaky Core (which Attaky's firmware store
also offers); the RG40XX V ships as a card image, not over Web Serial. Nobody regenerates it by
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

7. **Touching the visit counter.** The website -- not the firmware -- may
   count visits and clicks on its download and install links with
   GoatCounter, cookie-free. `GOATCOUNTER_CODE` in `gen_site.py` is the one
   switch: empty emits no script, and setting it adds the script to every
   page *and* the Privacy sentences that describe it, in the same generation,
   so the page never carries a counter it does not mention. A new download or
   install link gets a `data-goatcounter-click` name of the form
   `download-<thing>` or `install-<thing>`. The counter is a fact about the
   page and changes nothing in the console's four outbound flows; the
   Privacy tab's "This page" card and its animation must stay true to it.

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
issue, the branch, the CI run id and the artifact name, and what to look at. The Pages workflow runs `gh run download` into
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
  reminder, not a bug.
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
    match**, and never give it a second reply shape. `identify?`, `settings`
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
    `profile-remove`. Per-player games are Read and Update: `games <slot>`,
    `game <slot|all> <id> on|off` (`all` is the classroom case); `games`
    with no slot lists every id. A player's level in a game is Read and
    Update, for the ACTIVE player, Guest included (in memory only):
    `level <id>` reads, `level <id> <1..63>` sets, and a track rides on the
    id as `level money:2 5`, because a separate track argument would make
    `level money 2` mean two things. It acts on the game named, never the
    one open, and does not reach into an open game: the reply's
    `applies="next visit"` says the game on screen or kept to carry on goes
    on at the level it has, `applies="next start"` that nothing holds it.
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
    only exactly four digits are judged.
  - **The same refusals as the screens, and two more.** The admin profile
    cannot be removed; the *active* player cannot be removed either (from a
    cable that would pull a profile out from under a running game); two
    players cannot share a name. Every game can be hidden; the one refusal
    `game` has left is a player whose visibility table is full of other games
    (`err limit`), which the catalogue would have to grow past 64 to reach.
  - **Serial only.** A console over Wi-Fi or BLE would be a new outbound flow
    under the closed privacy list.
  - **It goes through the same doors as the screens**: the same `Board`
    setters and the same refusals (Nearby without the beacon), then a repaint
    of whatever screen is showing the old value.
  - **Nothing personal comes back unasked**: `get` and `identify` carry no
    name; player names only from the PIN-gated `profiles`; never the network's
    name or password; and the line buffer is wiped after every command.
  - **It is not activity**: nothing touches `lastActivityMs_`, and
    `Board::setBrightness()` no longer lights the backlight over a sleeping
    panel -- unreachable from the slider, reachable from a cable.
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
- Draw through `Ui::` helpers so every theme is respected; avoid hardcoded colours outside icon art. There are twenty-four, and `Ui::setTheme()` fills the live palette from one table -- so a screen that reaches past the accessors is a screen that looks wrong in most of them. Bar text, the three launcher tile fills and the button corner radius are palette entries too, for exactly that reason: each was a constant, and each made a theme impossible until it moved.
- `src/games/CountryDataTable.cpp` is generated — edit `tools/gen_country_facts.py` and regenerate.
- `swallowTouch_` in `main.cpp` suppresses the first press after a rotation change or screen-saver dismissal, preventing a phantom tap on freshly drawn UI.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
