# host/

Braino! as a desktop program. The firmware under `src/` is compiled
**unchanged** against small stand-ins for the ESP32 libraries, and an SDL
window plays the part of the panel, the touch controller, the BOOT key and
the speaker. The first use is seeing and playing the real screens on a PC;
it is also the whole device on the Anbernic RG40XX V (`rg40xxv/`) and on the
Raspberry Pi Zero W and Zero 2 W on a television (`rpizerow/`,
`rpizero2w/`), and the same sources build the Android program (`android/`)
and a WebAssembly build (`web/`), all below.

```bash
# In Linux or WSL, with build-essential, cmake, pkg-config, libsdl2-dev
# and libcurl4-openssl-dev:
cmake -S host -B build/host -DCMAKE_BUILD_TYPE=Release
cmake --build build/host -j
./build/host/braino
```

CI does the same on every pull request that touches source (`ci.yml`'s
`host` job, with `verify` waiting on it), and runs every test in
`test/host/` beside it on every pull request through
`tools/run_host_tests.py` -- the same command, from Linux or WSL:

```bash
python3 tools/run_host_tests.py               # every test
python3 tools/run_host_tests.py go_rules_test # one
```

The runner builds each test with the `g++` line written in its own header,
so a new test states that line or fails. The card image is
`.github/workflows/card-image.yml`: on a push to `dev` or `main` that
changes `host/`, `src/` or `include/`, on a pull request that changes the
platform (`PULL_REQUEST_PATHS` in `tools/card_inputs.py`; a game or a screen
does not), on a `card-rg40xxv-*` test tag, in full every Monday, and on
every release, where `release.yml` calls it and publishes nothing until it
and every other image has passed. The Raspberry Pi images are
`pi-image.yml`, on the same pushes and pull requests (`PI_PULL_REQUEST_PATHS`).
Both build only Braino, on a stored OS base, unless a file of the OS moved
(`tools/card_inputs.py`), and neither starts for a file only an ESP32
compiles (`ESP32_ONLY` there).

A mouse click is a finger on the glass, and a quick swipe of it left or right
turns the page (see "A swipe turns the page" below). With a gamepad, the left stick moves a
crosshair, the d-pad (the arrow keys) moves a selector from control to control,
and A (Enter, Space) presses under whichever is showing; see "The d-pad's
selector" below. Which control does which job is decided per console -- see
"Which console, and which button does what" -- and what follows is a console
with every control. B (Escape, Backspace) is the BOOT key, so it goes
Home. L1 (PageUp) and R1 (PageDown) press the screen's own Prev and
Next buttons, so they turn the launcher's pages and every other pager drawn with
`Ui::drawPagerButton()`; the panel shim learns where those are from the labels
it draws, and on a screen without one the keys do nothing rather than press
whatever sits in that corner. The first-time setup has no pager and one button
that goes on, Next, which reads Start on its first page: the screen says where
it is (`Ui::setPageOn()`, read by `TFT_eSPI::pageOnTarget()`), and R1 presses it
whatever it reads. Dimmed, it takes no press, R1's included. The selector
walked off the end of a row turns the page too, but only where there is a Prev
as well as a Next: the first-time
setup's footer has a Next, and a held d-pad would run through its questions.
Pushing the cursor against the left or right side of the screen does the same after a 250 ms dwell, and again every 700 ms while
it is held there; the dwell is so that a cursor swept across to a tile by the
edge does not turn the page under it. Pushing the cursor against the top or bottom of a
list that has a scroll bar scrolls it: the cursor stays at the edge and the host
drags the list's scroll track as a finger would, starting 20px inside the list
because a grab within `TOUCH_HIT_SLOP` of a tab strip presses the tab. The
panel shim recognises `RowList`'s scroll bar by how it is drawn, and its thumb
says when there is nothing more to scroll, so the cursor then carries on past
the edge. Not in portrait, where the list's up and down are the frame's left
and right. M (SDL's Guide button; the M key) moves to the next tab on a screen
with a tab strip, wrapping round -- the shim recognises `Ui::drawTab()` by its
radius-6 fill and 7px square-off, and the selected tab by its extra height --
and on a screen with none opens Settings. R2 (L) locks and L2
(K) mutes, by tapping the header's own gear, padlock and speaker: the panel
shim recognises each by the primitives `Ui` draws it with, inside the rect
`LauncherLayout` gives it in the top bar or the launcher header, so on a screen
that has not drawn one the button does nothing. A button SDL reports but
nothing maps is logged once (`[host] button N is not mapped`), which is how to
map a handheld whose M is not Guide. Holding Select + Start for three seconds quits -- long, so that nobody
leaves by accident on a handheld where Braino is all there is. F10 or closing
the window quits at once. `BRAINO_FULLSCREEN=1` fills
the screen. Settings and scores go in `$BRAINO_DATA_DIR`, else
`$XDG_DATA_HOME/braino`, else `~/.local/share/braino`.

## A swipe turns the page

On a screen outside the games with both a Prev and a Next -- the launcher, About, Scores, a
player's games list, the Wi-Fi lists: every pager `Ui::drawPagerButton()`
draws -- a quick swipe presses one of them: away from Next is the next page,
as a page of a book is turned, so right to left in landscape. It is the
finger's way to what L1 and R1 do, and it lives in the same place, the host's
touch path: `src/HostSwipe.h`, pure and shared by the SDL build
(`HostInput.cpp`, the mouse and `BRAINO_TAPS` drags) and Android
(`android/src/HostPlatformAndroid.cpp`, the touchscreen), tested by
`test/host/host_swipe_test.cpp`. `src/` does not know. Five rules hold it:

- **On a pager screen the finger is held back until it says what it is.**
  The launcher opens a game on the press itself, so a swipe that began on a
  tile would open that game before it was a swipe. A finger lifted where it
  landed is given to the firmware as a tap where it landed (100 ms, on the
  lift); one that crosses a sixth of the frame's short side along the pager's
  line within 500 ms is a swipe, and the firmware sees only the Prev or Next
  press; one held still for 200 ms, moved more up and down than across, or
  moved across slowly becomes a press where it landed (for 40 ms, so the
  frame that sees the press sees it there) and then follows the finger -- the
  letter rail's scrub and a scroll bar's drag. A finger that moved and is
  none of those when it lifts is nothing. The cost is that a tap on a pager
  screen lands on the lift rather than the touch.
- **A game has no pages, whatever its buttons are called**
  (`HostSwipe::outsideGames()`, asked with `HostRuntime::gameUp()` by both
  touch paths, by a d-pad run past the end of a row and by a stick held
  against the side; L1 and R1 are keys for it and still work). Trace's Prev and
  Next are letters, and the bar of an A, drawn quickly, used to open the Z.
- **A screen without both Prev and Next is given the finger as before**, with
  nothing held back: Settings' sliders see no change. The first-time setup's footer has a
  Next and no Prev, and is not a pager for this either. The pager is read when
  the finger lands (`TFT_eSPI::pagerTarget()`), and a sleeping panel has none.
- **Across is the line from Prev to Next, not the frame's x.** A screen laid
  out in portrait is drawn turned on the frame, and so is one turned over by
  the screen flip; the pager's two buttons are always at the player's left
  and right.
- **One swipe is one page**, and the finger must lift before the next. Each
  is logged as `[host] swipe: next page` or `previous page`.

`BRAINO_TAPS="12000:250,120>100,120,120"` drags a finger in a straight line
from the first point to the second over 120 ms, then lifts: through the same
recogniser as the mouse, so it is how a swipe is scripted.

The ESP32 boards do not have it. Their touch path could (the arithmetic is a
few integer operations a poll, nothing against the frame budget), but it
would hold back every press on a pager screen on every board, the pager's
position is only recorded on boards with keys (`Focus::notePager()`, behind
`GUME_HAS_NAV_KEYS`), and a resistive panel drops contact mid-stroke, which
is the gesture's whole signal. That is a change to the product on the
boards, for the maintainer to ask for.

## Standing rules for the Linux platform

*Moved here from the root `CLAUDE.md`, which keeps only the two rules that
bind every change to `src/`. The sections after this one are the detail.*

`host/` compiles `src/` unchanged into a desktop program with SDL2, in Linux
or WSL (`cmake -S host -B build/host && cmake --build build/host -j`). It is
what the RG40XX V and the Raspberry Pi images run, and the quickest way to see a real screen
without a board. These hold it together:

- **Every platform draws at its own resolution, found at run time.** The
  panel's size is `PanelSize` (`src/hal/PanelSize.h`), one implementation per
  platform: a board answers from its profile (`hal/PanelSizeEsp32.cpp`), the
  host from the display it found when it started -- 640x480 on the RG40XX V,
  or `BRAINO_PANEL=WxH` -- divided by a whole-number UI scale, 2 there, so
  text and controls keep the 2.8-inch board's proportions
  (`host/src/HostPanelSize.cpp`). Every pixel is still drawn at the panel's
  own resolution: nothing draws a 320x240 picture to be stretched by somebody
  else, and on Linux text is GNU FreeSans, anti-aliased at that resolution,
  measured with the advances that draw it, in the bitmap fonts' cells, and
  narrowed where its widest word would outrun the bitmap font's
  (`host/src/HostText.cpp`). Circles, rounded corners, slanted lines and
  triangles are drawn at the real resolution with smooth edges too, and a
  redraw stays a no-op (`host/src/HostTftShapes.cpp`). The product mark and
  the few arcs plotted pixel by pixel are offered to the platform through
  `PanelArt` (`src/ui/PanelArt.h`): a board's answer declines, and the
  one-bit `LogoMask` and the plotted pixels stay the art, one pixel to one. Anything that means "the
  panel in front of the player" -- the canvas fit, touch mapping, the boot
  banner -- reads `PanelSize`, never `SCREEN_WIDTH` / `SCREEN_HEIGHT`, which
  are the profile's compile-time panel and on the host only the floor the
  static_asserts check. System screens read `tft.width()` / `tft.height()`,
  which is the same size turned to their rotation. Games keep their 320x240
  canvas and `ScaledRenderer` fits it: the largest whole scale, centred, with
  text at that scale, on a panel at least twice the canvas both ways (640x480
  is exactly 2x); the fractional fill below that (the 4-inch board's
  480x320). **A new platform implements `PanelSize` and gets the rest.**
- **`host/` adapts to `src/`, never the reverse.** There is no host `#ifdef`
  under `src/`. The board is `host/boards/host.h`, whose pins are virtual and
  answered by `host/src/`. It is deliberately outside `include/boards/`,
  because a header there is a claim of support. The hardware watchdog, the
  codec/DAC backend and the ESP32 implementation of each platform interface
  are replaced, and `cmake/BrainoSources.cmake` -- the source list every host
  build includes -- names them; the
  radios are the firmware's own code over shims (Wi-Fi through the OS, BLE
  through `host/shim/NimBLEDevice.h` on a raw HCI socket).
- **A new platform call in `src/` breaks the host build until `host/shim/`
  answers it.** The shims hold only what `src/` calls. CI builds the host
  on every pull request that touches source (`ci.yml`'s `host` job, which
  `verify` waits for), so a missing shim is a red pull request; building it
  yourself first is still quicker than waiting for CI to say so.
- **The host's network is the firmware's, and nothing more.** Wi-Fi is the
  computer's own radio, driven through NetworkManager or wpa_supplicant
  (`host/src/HostWifiOs.cpp`), and UDP and HTTP are real sockets. But the
  shims only answer: every packet that leaves is one the firmware's own code
  chose to send, behind its own `WL_CONNECTED` checks, so the closed list of
  outbound flows holds for this program unchanged. A shim must never add a
  request, a header or a field. `esp_read_mac()` returns random bytes rather
  than the PC's MAC, and `WiFi.macAddress()` answers `--`.
- **On a handheld the settings file is on a card any laptop reads, so the
  Wi-Fi name and password and the admin PIN are sealed in it**
  (`host/src/HostSecret.h`), with a key derived from the processor serial and
  never stored. With no processor-bound key, a handheld build keeps the
  network in memory rather than write it readably. muOS's
  `wpa_supplicant.conf` is never given a copy. A new secret setting in `src/`
  belongs in `SECRET_KEYS` in `host/src/HostNvs.cpp` in the same commit.
- **Sleep must switch the real lamp off.** The backlight PWM is only a
  brightness multiplier on the window here, so `host/src/HostScreenPower.cpp`
  follows the panel's Sleep In and Sleep Out and switches the handheld's own
  backlight. While the panel sleeps, any button press becomes a BOOT press
  that wakes it and reaches nothing else. Sleep also takes the Wi-Fi
  interface and three of the four cores down and slows polled input such as
  the joypad (`host/src/HostSleep.cpp`), and a run that ends asleep leaves
  markers in `/run/braino` so the next start puts them back. **Never the
  display output under muOS**: re-enabling its vendor driver's output woke the
  RG40XXV mirrored with inverted colours, and muOS ships that toggle off. The
  whole-device image's mainline DRM driver is a different driver, and there
  sleep does switch the output off (`HostDrm::setPower()`).
- **The RG40XX V has a whole-device image that is nothing but Braino**
  (`host/rg40xxv/`, a Buildroot external tree; its README is the guide).
  Mainline Linux 7.2 with ROCKNIX's H700 patches, U-Boot and TF-A built from
  source, the whole system in RAM, no GPU driver: `BRAINO_HOST_DRM` draws
  through the kernel's DRM driver (`host/src/HostDrm.cpp`) and keeps SDL for
  the gamepad and sound only. Four rules hold it together. **Nothing but
  Braino draws on the panel** -- no text console, boot messages on the serial
  port only -- so the screen is dark until the splash. **No service, login or
  shell exists**: init runs the scripts in `board/overlay/etc/init.d` and
  Braino, and the closed list of outbound flows covers the whole device;
  `check_privacy.py` holds every image under `host/` to it -- the RG40XX
  V's and both Raspberry Pi images: no package that reaches out on its own
  (a time client, mDNS, a login, a network manager, a downloader, a
  server), no DHCP client at boot, IPv6 compiled out, and no overlay file
  that runs a time client or downloader, names a server, forwards traffic
  or lets the hotspot's dnsmasq ask anyone upstream.
  **`host/rg40xxv/rocknix/` is ROCKNIX's, verbatim** (fetched by `fetch.sh`
  from one pinned commit, recorded in `PROVENANCE.txt`), applied in ROCKNIX's
  order with patch's default fuzz, and stops the build on any hunk that does
  not apply. **The image is a release asset, never in git**, and it ships
  with Buildroot's `legal-info` as its source offer.
  **A television on HDMI takes the picture from the panel, and headphones
  take the sound from the speaker** -- both RG40XX V only, so nothing else
  changes. The TV shows the panel's frame at a whole scale and the layout
  never moves to the TV's size; the panel's lamp follows the picture; sleep
  turns off whichever output shows. The jack is the kernel's and the image's
  init scripts' (`acpid` switching the codec's `Speaker` pin), so no line of
  `src/` knows about it. There is no HDMI sound: the H700's audio hub has no
  mainline driver. See `host/CLAUDE.md` and `host/rg40xxv/README.md`.

In a test build (`-DBRAINO_TEST_HOOKS=ON`) `BRAINO_SHOTS` and `BRAINO_TAPS`
photograph the firmware's own frame and replay taps. Unlike `tools/gen_screens.py`, those pictures do show clipping,
overdraw and partial-repaint mistakes.

What only this platform draws -- the group games, the join card and the
phones' page -- has its pictures taken that way, by `tools/gen_tv_screens.py`,
into `docs/screens/tv/` and `docs/screens/phone/`. A change to any of those
screens retakes them in the same commit; `check_docs.py` holds the tool's
list, the folders and the README to each other. The television's pictures
are taken in a network namespace whose one address is `192.168.1.20`, so the
join card never shows the address of the machine they were taken on.

## The d-pad's selector

**Its arithmetic and its job table are shared with the firmware.**
`src/ui/FocusMath.h` and `src/hal/ControlJobs.h` are the one copy; the
`HostFocus.h` and `HostControls.h` here are forwarders that keep the old names
(by relative path, so the controls test still builds with `-Ihost/src`
alone). The Attaky Core's selector (`src/engine/AppRuntimeSelector.cpp`)
moves and assigns jobs with them, so a change to either is a change to both
consoles. `ControlJobs::maskOf()` was `bit()`, which Arduino defines as a
macro.

The firmware has no idea what a selected control is: every screen takes one
touch point. So the selector is the host's, and pressing A is an ordinary touch
at the middle of the selected control. No screen changed for it.

`src/HostTftFocus.cpp` reads the controls off the panel as they are drawn: a
round fill and an outline of the same rectangle, which is how `Ui::drawButton()`
ends and so every button, launcher tile and keyboard key. `src/ui/FocusMath.h` (through
`HostFocus.h`) is where the selector goes next, and is pure arithmetic. It is drawn over the
window like the crosshair, never into the panel's frame.

**It is drawn only inside the panel's paint clip** (`selectorField()`). While
a notice is up the runtime keeps every painter out of the notice's strip
through `Ui::TftRenderer::setPaintClip()`, and the selector is the one thing
not painted through the panel, so it asks the shim (`paintClipFrame()`) and
stops at the strip's edge. The shim keeps that clip apart from the viewport:
controls are read off what a screen draws against the viewport the *screen*
set, and a clip laid over it for a notice has to hide pixels and nothing else.
A control whose middle the notice covers drops out of the list like any
control painted over, and comes back when the strip is redrawn.

**A fill takes a control away only where the screen's own viewport let it
land** (`forgetMarksUnder()`, as `Focus::noteFill()` does on a board).
Settings repaints one control by drawing its whole tab inside a viewport round
it; counted whole, those fills took away every other control on the tab, and
after one press of Reset device the selector stood on nothing and the way back
disarmed it. `walk_test.py`'s Reset device step holds it.

- **A button has a shadow; a card does not, and that is the whole test for what
  gets a stop.** A fill and outline with no shadow might be a control (Memory's
  cards, Cinnamon's pads, Ludo's seats) or something to look at (a quiz's
  question box, Color Mix's two colours). Beside buttons, one to three cards
  were always the second kind, so they get no stop, and from the fourth they are
  a grid of controls. That is measured off every screen by opening each with a
  d-pad press and photographing it (`BRAINO_SHOTS` logs how many controls it
  found), so a new screen needs the same look.
- **Every board is drawn as stops.** A fill and an outline of one rectangle
  is noted whether its corners are square or rounded -- `fillRect()` and
  `drawRect()` as well as the rounded pair, as the firmware's own recorder
  does -- and the shim's own primitives fill through `fillRectQuiet()` so a
  rounded fill or a glyph's pixels are not a second fill. Each game draws its
  squares that way, the outline in the fill's own colour or the pair under
  what sits on it, so the panel is unchanged (`src/games/CLAUDE.md` has the
  rule). The tracing games' stop is a square round the next dot, moved as the
  dot is claimed. `MAX_FOCUS` is 160 because the Elements table is 118
  squares. Go's 19x19 board, on a 480px panel only, has 10px points, under
  `SMALLEST_CONTROL`, so it is the one board the selector cannot cross.
- **A screen says when its board takes a press.** What is drawn stays drawn
  while the other player thinks, so `focusTargets()` asks `Ui::stopRuleAt()`
  (`src/ui/Stops.h`) about each mark's middle: *Quiet* drops it, *Live* keeps
  a plain square as a control however few there are (the count that decides
  whether cards are controls left a Ludo endgame with a die and two tokens
  unplayable), and a card put up over the board makes everything outside it
  Quiet. The header's controls are never asked about. The firmware says it;
  the host only obeys, so there is nothing here to keep in step.
- **Up and down reach a control off to one side.** Within a cone first, so
  a press does not slide sideways; then, when nothing is there and no list
  scrolls that way, the nearest control wholly above or below
  (`stepBeyond()`). Left and right never fall back: nothing in the cone
  there is the next page.
- **The first press only brings it up**, on the control nearest the crosshair,
  because nobody has seen where it is yet. Pushing the stick puts it away.
- **Past the end of a row is the next page and past the end of a column is the
  rest of the list**, through the same Prev and Next buttons and scroll drag the
  crosshair uses. Holding down on a list with nothing to select, like System
  Info's, scrolls it too.
- **The header's Home, padlock, speaker, phone, rotation lock and gear are
  stops as well**, found the way M, R2 and L2 find them (`iconTarget()`, Home
  added for this; `Icon::Rotate` is the ring of two arrows, there only where a
  pose turns the screen). Up from the
  top of a list with more above it scrolls the list before it reaches them, and
  going past the end of the header's row turns no page.
- **A new screen starts on its own controls, never the header's.** The card a
  game opens with has nothing but the header to stop on, and a selector left
  there made the first OK in every game Mute, or Settings for the
  administrator. Until an arrow is pressed, `stepFocus()` moves it to the
  nearest control of the screen's own as soon as there is one.
- **A new screen is a change of `Ui::screenEpoch()`, not of the title.**
  `stepFocus()` takes the selector off when the runtime has left a screen,
  as the boards' selector does, and places it again as below. It went by
  `Watchdog::context()` alone, which a game's opening card shares with its
  game, so the ring on the card's icon was carried into the game and
  followed to the nearest control -- in Number Line, whose frog hops
  before an answer is drawn, the header's phone, and an OK opened the
  phone card.
- **After a key, a new screen comes up with the selector on what goes on**
  (issue 157). The screen names it (`Ui::setNextStop()`, read through
  `TFT_eSPI::nextStopTarget()`); `stepFocus()` places the ring on the box
  holding its centre, a frame after the screen changed or the named control
  did, and with nothing named on the first control below the header and the
  tabs. A screen that is still drawing is given `PLACE_WAIT_MS` (400ms) to
  name one. It is placed only while OK and the phone's OK are up, so a held
  key cannot press through a second screen, and never after a finger: the
  mouse, the touch pad and the stick put it away until the next key, which
  brings it up on the named control rather than by the crosshair.
  `host_input_keys_test.cpp`'s `namedControl()` holds all five.
- **After the saver, sleep and the lock screen it is where it was**
  (issue 302). `Ui::StopPlacement` says when it is placed, for this selector
  and the boards'; `stepFocus()` lets it go for a screen drawn over the one it
  was on, puts it on the lock's button, and puts it back after. Not on the
  header, whose padlock is how the console was locked: then it is placed as on
  a new screen. It was placed anew here and stayed on a board.
- **Under a group game or the join card, nothing of the firmware's is pressed**
  (`HostPhones::covers()`, asked by `screenUp()`): not by paging, scrolling,
  tabs or the Lock and Mute buttons. An arrow past the end of the group games'
  list pressed the launcher's hidden Next, and the press landed on End.
- **A new question puts it away.** OK on an answer, then that button back
  in its own colour or the screen repainted whole, or most of the screen's
  words changing at once with the selected one among them, on the same
  screen and not by the d-pad's own paging -- and the next arrow brings it
  back on the first control, topmost then leftmost (`noticeAnswered()`,
  `noticeNewContent()`). Left where it was, it pointed at an answer nobody
  had chosen yet.
- **A level's bar is no stop; its minus and plus are** (`Ui::drawLevel()`,
  issue 185). Left and Right go between them as between any two controls,
  and OK on one is a step. The bar was a stop once, whose Left and Right
  pressed its track a tenth lower or higher. Their signs are strokes, so
  their names, "-" and "+", are drawn in each button's own fill
  (`Ui::drawLevelButton()`): that is where `noteFocusLabel()` reads them,
  and the walk finds them by those names.
- **An icon is recognised by what it is drawn from, so redrawing one in `Ui`
  can lose it here.** The gear went from lines to triangles and no remote
  could open Settings until `iconDrawn()` followed. `tools/walk_test.py`
  fails on it.
- **So is the launcher's player name**, which switches player. It is a button,
  but drawn like the header's icons -- one round fill inside another, with no
  outline drawn after them -- so that it is a header control and not a second
  stop of the page. The shim takes those two fills inside
  `LauncherLayout::profileRect()` while that layout's launcher padlock is drawn.
  Never the gear: it is there for the administrator alone, and hanging the name
  on it left every other player unable to change who was playing.
  The stop is the box as drawn, which hugs the name, and never the whole of
  `profileRect()`. It has an outline of its own (`FocusBox::edged`), so its
  ring is measured against that and takes its corners.

## Which console, and which button does what

One card image serves a family of consoles, so nothing about the controls is
compiled in. Two files decide it at start-up, and `HostPlatform.cpp` only
carries out what they say.

**`HostConsole` finds the console.** The kernel's device tree names the model
(`/proc/device-tree/compatible`, most specific string first), and each console
has a profile in `host/consoles/`, installed to `/etc/braino/consoles/`: a
name, the `compatible` string it answers to, and the controls on its case.
The console's own profile wins; failing that the family's
(`allwinner-h700.conf`: the buttons the family shares and **no stick**, since
an input with no stick wired to it reads whatever it likes); failing that the
d-pad, A and B. With no device tree, or no profiles installed -- a PC, the
muOS package -- every control is assumed. `BRAINO_CONSOLE_PROFILE=<file>`
uses a profile outright, which is how to try a console nobody here owns.

**`HostControls` gives each control one job**, from a list read top to
bottom (`WANTS`): move the selector and press, then Home, the page pair, the
next tab, Lock and Mute, the crosshair, the battery on the light ring, and the
restart hold. A job whose usual control is missing takes the next one down its
own lines; when those run out the job has no button. A control left over has
no job -- X and Y on the RG40XX V. The log says both, once
(`[console] jobs:` and `[console] no job:`).

- **A button is a shortcut, never the only way to do something.** This is
  what makes it safe to stop when the buttons run out: Home, the padlock, the
  speaker, the gear, the tabs and both page buttons are selector stops, so a
  d-pad and one button reach everything. It is the firmware's own rule for
  the BOOT key. **Do not add a job that has no stop on the screen.**
- **No job is given to two controls.** X and Y used to turn pages beside L1
  and R1, and Start went Home beside B. A duplicate teaches a player nothing
  and is missing on the next console.
- **Pairs go together or not at all.** A page-back button with no page-forward
  is half a control, and the restart hold needs both of its buttons free.
- **The crosshair has no stand-in, and needs none.** Every board is drawn as
  stops for the selector (see "The d-pad's selector"), so a console with no
  stick reaches every game. The maintainer once decided to leave those boards
  stick-only, and reversed it on 2026-11-13: every game reachable from keys.
  Reaching a game is not playing it well: which games a console plays is its
  profile's `plays`, and the rest are dimmed (root CLAUDE.md, "A console
  plays only the games it plays well"). On the RG40XX V that is Trace,
  Cursive, Maze, Whack and Crossword: no d-pad tracing, the owner's
  decision. `tools/console_games.py` prints each console's list.
- **Adding a console is a profile, and a profile is a claim.** Write
  `controls` from the console's device tree or from the console itself,
  never from a product page, and say in the file which it was.
  `test/host/host_controls_test.cpp` reads every shipped profile, and
  `rg40xxv/board/post-build.sh` refuses to build an image holding a device
  tree no profile answers to.

**A profile also says what the device is, beyond its buttons**, so one
program serves a handheld and a box under a television alike. Each key has a
default that is the RG40XX V's, so a handheld's profile says none of them:

| Key | Values | What follows |
|---|---|---|
| `display` | `panel` (default), `hdmi` | `hdmi`: there is no panel. `HostDrm` waits for a television and lays Braino out on its mode, at a UI scale chosen as for any panel. A television stands one way up, so `ScreenTurns::possible()` is false (`src/HostScreenTurns.cpp`) the first-time setup does not ask which way up the screen is, Settings draws no orientation control, the console refuses `set layout` and `set flip`, and a layout or flip stored before (a data file from an older build) is ignored rather than rewritten: the television is drawn landscape and unflipped (`src/hal/ScreenOrientation.h`). Its light is its own, so a new console starts at the whole brightness there rather than at medium (`src/HostPanelLamp.cpp`) |
| `display_max` | `WxH`, default `1920x1080` | The largest television mode picked (`HostTvMode::pick()`). A device that can drive 4K says `3840x2160` and gets native 4K at scale 9 |
| `controls` | the list, or `attached` | `attached`: nothing on the case; whatever is plugged in is the controls, every job assumed |
| `wifi` | `always` (default), `on-demand` | `on-demand`: the station runs only while there is a job for it (`RadioDuty`, below) |
| `hotspot` | `no` (default), `yes` | `yes`, with HDMI: when no Wi-Fi network is saved, or the saved one has not been joined for 90 s, the console makes a WPA2 network of its own for phones with the image's `braino-hotspot`, and gives it up once it is on Wi-Fi (`HotspotPolicy.h`). Both Raspberry Pis and the RG40XX V say yes |
| `cards` | `watch` (default), `start`, `none` | When games on a card are looked for: while the launcher is up or the setup gives players their games, once (the first of those after Braino starts, and again when who may read the card changes), or never |
| `plays` | any of `drawing dragging quick-taps typing`, or nothing; unsaid is all four | What the console's own controls do comfortably (`src/hal/PlayAbilities.h`). A game that needs one it does not give (`src/engine/GameNeeds.cpp`) is not played here: its tile is dimmed and opens the Compatibility screen. The panel's two, a colour screen and a fast one, are not in the profile; `HostPlayAbilities.cpp` gives both. Claim what is practical, not what is possible: the RG40XX V's stick could trace a letter and the profile says nothing (owner, 2026-12-17) |

**Games from a card.** The card images build Braino with
`-DBRAINO_CARD_GAMES=ON` (wasm3, the package `braino-wasm3`), and
`braino-run` sets `BRAINO_APPS`: `apps/` at the top of the card's data
partition, one folder a game, the layout every console uses
([docs/WASM_SPIKE.md](../docs/WASM_SPIKE.md)). `BRAINO_APPS` may name several
folders with `:` between them, one a slot, and a name two of them hold is
the first one's. Removable cards are named first, so a card put in wins
over the console's own copy. The RG40XX V names two,
`/media/slot2/apps:/data/apps`:
its image's `braino-slots` (started by `S30slots`) mounts a FAT32 or exFAT
card in the second slot at `/media/slot2` as it goes in and unmounts it as it
comes out, so the folder comes and goes with the card and the program needs
nothing more. **Mounting is the image's, never the program's**: Braino only
lists folders, and a folder that is not there is a slot with no card. Where
the folders come from is `HostCardFolders` (`src/HostCardFolders.h`), one
implementation per platform: `$BRAINO_APPS` here, and on Android `apps/` on
each removable volume Android has mounted, told as cards come and go
(`android/CLAUDE.md`, "Games from a card"). It also says where a card's games
save (`savesRoot()`): beside their code here, `<folder>/<id>/saves/`, and on
Android in Braino's own `Android/data/<package>/apps/` on the same volume,
the one place Android lets an app write a removable card. Empty means
nowhere: the game plays and saves nothing, and nothing goes to the console.
And it says whether a card is in, for the launcher's card mark (`cardIn()`):
on Linux, whether one of the folders is on a mount of its own other than the
console's data, so neither the card Braino started from nor an empty slot
counts; a computer's folder stands for a card. **A save is synced before the
game goes on** (`saveWrite()` in `HostWasmFiles.cpp`) -- the new file before
the rename, the same file again after it, then the folder -- because a game
card comes out, and a Pi loses its power, with no warning. The second sync of
the file is FAT32's: the kernel's rename there leaves the new entry with no
size and no start until the file is next written out, and syncing the folder
does not do that. The `flush` the images mount FAT32 with replaces none of
it. Up to five seconds of that waiting in one call are not charged to
the game's three (`WasmGuard::CARD_WAIT_MS`), the ten-second last resort
below starts again round each piece of card work (`WasmStack::onCard()`),
and bytes the file already holds are not written again. In a test build
`BRAINO_SLOW_CARD_MS=<ms>` makes every save that much slower.
`wasm/sandbox/wake.py` uses it, and shows a game's screen is there again
after the lock and the saver.
`test/host/card_writes_test.cpp` holds all of this,
`test/host/braino_slots_test.cpp` runs the image's `braino-slots` with
stand-in cards, and `wasm/sandbox/two_folders.py` plays one game that two
folders hold. The profile's `cards` says when
they are read, and `cards = none` that the console takes none at all
(`WasmFiles::takesCards()`: no card mark on the launcher, no Expansions tile,
no Expansions in a player's games list, no card page in the tour).
A desktop build asks for the option, and the Android build always has it;
the runtime is `braino_card_games()` in `cmake/BrainoSources.cmake`, one
definition for both. A game that holds a call past three
seconds is ended and the console goes home, as on a board
(`src/wasm/WasmGuard.h`; `tools/wasm3_patch.py` makes a loop that calls
nothing, or copies a lot of memory, stop too), and so is one that calls
itself for ever (`src/wasm/WasmDepth.h`: a floor half a megabyte down). Ten seconds ends the program (`HostWasmStack.cpp`), a
last resort nothing should reach; the image's `respawn` starts it again, so
do not remove that line from an image's inittab.

**`RadioDuty` is the firmware's half of `wifi = on-demand`** (`src/hal/RadioDuty.h`,
`BoardRadioDuty.cpp`; the ESP32 answers no, `src/HostRadioDuty.cpp` reads the
profile). The runtime's `tickRadioDuty()` starts the station through the same
`wakeWifiFromSleep()` sleep uses when the clock is unsynced or due a resync,
when the daily update check is due, or while a screen holds it
(`Board::holdWifi()`, the Wi-Fi screen), and rests it with
`restWifiForSleep()` after at least `MIN_UP_MS` once nothing is due, or after
`MAX_UP_MS` with a retry `RETRY_AFTER_MS` later. On the host both go through
`HostWifiOs::sleepRadio()`. It adds no request: the jobs are the firmware's
existing ones.

**Phones as a remote and as buzzers in group games** (`src/HostPhones.cpp`;
what each message from a phone does is `HostPhonesMessages.cpp`, how phones
are asked and told when their network goes is `HostPhonesMove.cpp`, what the
press it becomes may do `HostPhonesGuard.cpp`, and how long one that is
typed, answered or touched lasts `HostPhonesPress.cpp`). **Only
on a device with an HDMI socket, whatever the platform** (the owner's
decision, 2026-12-21: phones and group games are for a room looking at one
big screen): the profile says `display = hdmi`, or `hasHdmiSocket()` finds
an HDMI connector in `/sys/class/drm` at start-up, plugged in or not, so a Raspberry Pi and the RG40XX V
offer them, a tablet or a PC only if it has the socket, and
`BRAINO_PHONES=1` forces it in a PC test build; never on an ESP32 board.
Without one the log says `[phones] not offered` and no header has a phone
control. A small web server (`HostPhoneServer`, HTTP and WebSocket,
one thread) serves one self-contained page (`HostPhonePage.h`); a phone's
remote keys go to the same handler a keyboard's do, and a group game's
answers are a press at the middle of the answer the screen drew. The header's phone
control is the firmware's, beside the speaker (`src/hal/PhoneLink.h`,
answered by `src/HostPhoneLink.cpp`); pressing it shows the QR card
(`HostQr`, `HostPhonesCard`). **What takes the card down follows from who
put it up** (issue 82; `PhoneJoinCard.h`, pure, tested by
`test/host/party_screen_test.cpp`):
- **Asked for** -- the phone control, a phone's "show", group games opened
  -- it is up for twenty seconds from when it has a code. Finding a network
  for phones can take a minute and a half, and until then the card says
  "Looking for networks"; its time ran from the press once, and was over
  before there was anything to see. The console's own arrows, OK and Back
  work its buttons, and each starts its time again
  (`HostInput::forTheCard()`). Any other press here puts it away.
- **Raised by the console itself** -- as it starts, where the page listens
  from start-up, and when the network phones use has changed
  (`PhoneJoinCard::afterChange()`) -- it is not drawn until there is a code.
  Where a phone may be all there is to press with, it then **stays until a
  phone uses the console** (types the code, takes a seat, comes back with
  its key) or something on the console is pressed. It went after twenty
  seconds like the other once, and a Raspberry Pi with only a phone to hand
  had nothing to bring it back with.
  **And it keeps the console awake meanwhile, for half an hour at the most**
  (`HOLD_AWAKE_MS`, asked by `HostPhones::takeUse()`): a sleeping console
  draws nothing and wakes for no phone that has yet to type the code, so the
  card that was to stay went with the picture, six minutes after the start.
  The half hour runs from the first tick after it was raised, the search for
  a network included, and another network found while the card stays does not
  start it again. Then the console goes idle as any other does. What brings
  the picture back is a press on the console, a phone that has the code
  already, or turning the console off and on. **A document that says this
  card stays says that too**: "until a phone uses it" alone was untrue from
  the sixth minute on.

A press that puts a card away does nothing else, because what is under it
cannot be seen, and no buzzer round opens while a card is up or on its way
(`PhoneJoinCard::roundMayOpen()`). What a phone types is not a press on the
card: it is meant for the keyboard underneath, so the card goes and it is
typed (`typeNext()`). The players who have
joined are listed four names a line. With no network there is no address a phone could
open, so the card says that instead of offering a code, and the next press
of the control looks again. **Phones use the network the console is on,
and a console with HDMI makes one of its own only when it has none** (the
owner's decision of 2026-12-22, which replaced "no console makes one of its
own"). A console that rests its station between jobs (`wifi = on-demand`)
wakes it for phones and keeps it up (`HostHotspot::managesNetwork()`,
`HostWifiOs::keepStationUp()`), and `HostPhones::tick()` finds the address
when one appears.

**The console's own network is a fallback, and `HotspotPolicy.h` says
when** (pure, `test/host/hotspot_policy_test.cpp`). Where the profile says
`hotspot = yes` and phones are offered because of HDMI
(`HostHotspot::offer()`, from `HostPhones::begin()`), `HostHotspot::start()`
asks it every half second: on Wi-Fi, no hotspot (and one that is up stops);
the Wi-Fi screen scanning or joining (`HostWifiOs::stationBusy()`), wait; no
network saved in Settings (`HostSavedWifi::any()`, which only asks whether
there is one), the hotspot at once; a saved network not joined for
`JOIN_GRACE_MS` (90 s), the hotspot. Each start draws a new name
(`Braino-` and four letters) and password (three groups of four) from
`/dev/urandom` (`HotspotPolicy::credentials()`), runs
`/usr/bin/braino-hotspot start <name>` with the password **on its standard
input**, never an argument, and forgets both when it stops; neither is
logged or written to the settings, which `check_privacy.py` holds. The card
shows the name, the password and the page's address, and its code is the
Wi-Fi code a phone camera reads, name and password both
(`HotspotPolicy::wifiQrText()`). **One radio, so the two take turns**: a
join while the hotspot is up takes the radio (`HostHotspot::yieldRadio()`)
if somebody said yes to it (`HostWifiOs::ownerSaysYes()`, below) or if no
phone is on the page; any other join with phones playing waits
(`HotspotPolicy::joinTakesRadio()`). A scan in the Wi-Fi screen only holds
the station for `OWNER_WINDOW_MS` (10 minutes): it was once taken for the
yes, and the screen's Back rejoined the saved network and took the phones'
away with nobody asked. A scan while phones are on it lists
what was read just before the hotspot went up (`rememberNetworks()`); with
nobody on it the scan takes the radio. **`HostPhones::tick()` asks every
three seconds whether the network phones were given is still there**
(`networkGone()`): the console's own may have given the radio to a join, and
the one the console was on has gone when its address is another, or when the
station has been on no network for three looks running
(`HotspotPolicy::StationWatch`). The station, because a lease outlives its
router by hours: the console used to go on giving phones an address nobody
could reach. Then it looks again, from the top -- the owner's network once
joined, or a new hotspot with a new password -- and the card comes up with
the new code where a phone was on the page or may be the only way in. The
same address again brings no card, since open pages come back by
themselves.

What a rest, a wake, a join or a scan of the station does is one pure
function, `HotspotPolicy::turn()`, asked through one door (`askRadio()` in
`HostWifiOs.cpp`). Five rules hold it (issue 73): **while the hotspot is up
no station is asleep**, whatever was asked before. A join of a station at
rest is dropped, because waking it rejoins; and the mark of a rest used to
outlive a hotspot made after it, where a wake had nothing to do, so every
join the owner made from then on was dropped without a word. **The station
is awake before the hotspot is made and held so until it is up**, network
saved or not: `start()` wakes it, reads what is around and only then runs
the script, with `keepStationUp()` refusing a rest meanwhile. **Whatever
waits is the join's own thread's** (`takeRadio()`): stopping the hotspot
and wpa_supplicant coming back are seconds, and `join()` is called from the
frame loop. Those seconds are not the join's, so the Wi-Fi screen, which
calls a join failed after 15, gives it 20 while there is a hotspot to stop,
one still being made included (`src/games/WifiConnect.cpp`, asking
`PhoneLink::holdsRadio()`; `ownNetwork()` is only what phones are on).
**Whether phones keep the hotspot is asked again after that wait**
(`HostHotspot::yieldRadio()`): one that was only being made when a retry or
a scan began was no hotspot to ask about yet, and is one with a phone's page
open by the time the script is done. The retry then ends as failed, and the
scan lists what was read before the hotspot. **The 90
seconds are counted only while phones are being served**: `stop()` ends the
wait, and the next one starts from nothing. A hotspot a crashed run left up
counts as one (its mark in `/run/braino`), so a join takes that down too.
`test/host/own_network_join_test.cpp` runs `HostWifiOs.cpp` and
`HostHotspot.cpp` themselves through these sequences, over scripts that only
pretend to be the radio.

**A network is not taken from the phones on it before somebody has said
yes** (issue 413; `src/HostPhonesMove.cpp`). The Wi-Fi screen asks
`PhoneLink::question()` before a join and before Forget. With a phone on a
network that would go, it says how many, what stops and how they come back,
with **Not now** first and Join or Forget beside it; with none, or on a
board, there is no question. The same question is on the page of a phone
that typed the code (`ask` in its state, answered `say yes` or `say no`),
because the phone may be all there is to press with. No group game opens
while it is up or while phones are being told (`mayOpenGames()`), since the
stage would cover it; and none is up when it is asked, because Settings is
not reachable from inside one and the serial console refuses `wifi` there
(`PhoneLink::groupGameUp()`). The group games' tile asks `mayOpenGames()` as a
phone's `pick` does, a phone whose pick is refused is told why, and no phone
brings the join card up over the question (`questionUp()`). Two things follow a yes:
- **Every phone is told before the radio changes hands**
  (`PhoneLink::leaving()`, the `moving` message): the network goes
  `TELL_MS` (1.5 s) later, waited for in the join's own thread, never in a
  frame. `wifi` on the serial console, which asks nobody, tells them
  too, and joins there and then (`Board::joinChosenNetwork()`): only saved, the
  network was joined some time later, from under phones nobody had told.
- **The card after it has two steps**: join this phone to the network, by
  its name, then scan the code. The code opens the page and nothing else. No
  saved network's password is on the card, in a code or on a phone. It says so
  until as many phones are back as were there. **Back is a phone that has
  connected, or said something, since the network went** (`Phone::heardMs`),
  never one that is only still in the list: a phone whose Wi-Fi goes closes
  nothing, and the server finds the dead connection after 22 s.
- **A join that fails says which it was.** wpa_supplicant only goes on
  scanning for a network that is not there, so a join somebody waits for ends
  as `NoSuchNetwork` after `NOT_FOUND_MS` (12 s) with no answer from it, which
  has to be under the Wi-Fi screen's 15. One that answered is the password's,
  as far as this can tell: a router that gives no address says the same.
A phone that comes back has another address, and so none of what its browser
kept: it types its name, and the code if it is the remote, again.
A join that fails leaves the phones without the network they were on: the
console makes another, with a new name and password, as at any start.

In a test build (`-DBRAINO_TEST_HOOKS=ON`) `BRAINO_HOTSPOT_SCRIPT`
names another script, which is how the PC build is shown the whole flow
(`tools/gen_tv_screens.py`'s `join-own`); no other build reads it, because
the script runs as root and is handed the password (issue 57).

**The page is the console's remote, and wears the console.** It has four
modes, and the console says which one its screen wants
(`HostPhonesType.cpp`, the `mode` in every state): the d-pad, a number
pad where the screen's keyboard has only digits (a PIN), the phone's own
keyboard where it has letters, and a touch pad in Trace, Cursive and Likho. Under a
group game there is a small remote too (`under()` in the page, issue 340):
arrows, OK and Back, no Home, on a paired phone with a seat. It is fixed to
the foot of the window and the page ends above it, so it never covers an
answer; it starts open where there is room, folds by itself for drawing, the
map, the letters and the keyboard, and otherwise keeps the player's last
choice. A new question lets go of a held key (`letGo()`). A
choice made by hand holds until the screen wants something else. Typing
is presses of the screen's own keys, found by what is written on them,
with the case and symbol keys pressed first where needed, so nothing in
`src/` knows a phone typed; a character the keyboard does not have is
dropped. The touch pad is the TV's screen corner for corner and held
while the finger is down; it draws nothing on the phone, and the TV shows
the crosshair where the finger is (`HostPhones::padFinger()`), because the
player is looking at the television. Every state also carries `look`: the theme's
colours and corner radius and the language, so the page takes the
console's theme (square in a square theme) and its own words in the
console's language -- they are a table in the page (`T`), and
`tools/check_phone_page.py` fails while one of them lacks a language. What
the console sends -- the group games' titles, how-tos, prompts, results,
choices and status lines -- is composed with `Lang::tr()` and turned into
UTF-8 on the way out (`HostParty::jsonText()` -> `HostLangUtf8::of()`),
because `Lang::tr()` returns text encoded for the panel's fonts, and Hindi
as pre-shaped glyphs a browser cannot read. `HostLangUtf8` reads the page's
codes back into letters and each run of Hindi shapes back into its word,
through a table `tools/gen_lang.py` appends to `HostLangGlyphs.cpp`;
`test/host/party_lang_test.cpp` reads every translation of every language
back and fails on one that does not come back as written. A change of
language in Settings repaints the stage, the card and the badge and sends
every phone a fresh state. The mark in the header is
`/mark.svg`, the console's own badge cut to its wordmark (the top-left of
the launcher; `PhoneMark.h`, held by `test/host/phone_mark_test.cpp`),
coloured by the theme. A page that loses the console says
it may be joining a Wi-Fi network, and to join the phone to that network and
scan the new code. (On the console's own network it answers RFC 8908 at
`/captive`, which its DHCP names, option 114, so a phone that joins is
taken to the page by itself.) The player
calls these **group games**; the code's names still say party.
It answers the room and requests nothing, so the four outbound flows are
unchanged (the maintainer's decision, 2026-12-15: not a fifth flow, and the
privacy text says so); names typed on a phone live in RAM while the group
plays. "The room" is enforced, not assumed: `HostPhoneServer` listens on
IPv4 and closes, as it accepts it, any connection from outside a private
network, link-local or this machine (`HostPhoneServer::inRoom()`, tested by
`test/host/phone_room_test.cpp`), so a console given a public address
answers nobody -- and its card says there is no network for phones, and the
log why, rather than give an address that would turn every phone away.
`check_privacy.py` holds that, holds
every file of the page, the group games and the hotspot to opening no
connection and resolving no name, holds the page to loading nothing
but the console's own address, and holds the console's own network to
WPA2, one script in every image, and a password read from standard input
and never printed or stored (`check_hotspot_keeps_its_password()`).

**The remote is taken only from a phone that typed the code** (issue 29;
`PhonePairing.h`, pure, tested by `test/host/phone_pairing_test.cpp`). Being
on the network lets a phone open the page and play group games; `key`,
`text`, `del`, `enter` and `t` are dropped from a phone until it sends
`pair <four digits>` matching the code the join card and About show
(`PhoneLink::pairingCode()`). A right code gives the phone 64 random bits,
which its page keeps and sends with `hello`, so a reload stays paired; a
new code (`PhoneLink::newPairingCode()`, the administrator's **New code** on
About's phones page, or a restart) forgets every key. Five rules: **the
code is never stored, never logged and never sent to a phone** -- the log
says a phone typed a right or wrong code, never which; **wrong codes are
counted for every phone together**, three and then 30 seconds; **a phone's
PIN counts with the serial console's** (`src/engine/PinTries.h`,
`PinTries::shared()`): the PIN pads report each judgement through
`PhoneLink::pinJudged()`, counted only when a phone pressed on that pad, and
while the wait runs no phone may enter or judge a PIN; **the glass is never
counted or stopped**, since a wrong PIN on the console's own pad is the
holder's; and `BRAINO_PHONE_CODE=<four digits>` fixes the code for a
scripted run (`tools/walk_test.py`, the game maker), the log saying only
that it was fixed -- **in a test build alone** (issue 57, below).

**A phone's press is judged as it lands, and what is up is the runtime's
to say** (issue 72; the rules are `src/PhoneGuard.h` and
`src/engine/ScreenKind.h`, both pure and tested by
`test/host/phone_guard_test.cpp`). The two limits above were asked when a
message arrived, and asked of the picture, and there were four ways round
them. Four equal buttons in two rows were a quiz wherever they stood, so
`answer 2` from a phone that never typed the code pressed Remove in a
player's menu. Six PINs in one `text` were counted as one and typed on
through the wait. `key ok 1x` was no press where the wait was looked at and
a press where the key was held. And OKs sent before the third wrong PIN was
judged were still waiting their turn for a frame after it. So:
- **A message is read once** (`PhoneGuard::read()`), and is exactly what the
  page sends or nothing at all. A new message of the remote is a `Kind`
  there, and what each message can reach is the table at its top.
- **The runtime says which screen it is** (`BrainoApp::screenUp()`, asked
  through `HostRuntime.h`). A buzzer round opens, and an answer presses,
  only over a game -- one of the catalogue's, or a card's that is running --
  with neither the join card nor a group game over it: never the launcher,
  a system app, the setup, a splash or Carry on?. The PIN is guarded on the
  two pads that ask for the administrator's, Profiles' and the setup's, and
  not on a game's number pad or the pads that choose a new one, which judge
  nothing. The page's mode (`remoteMode()`, read off the picture) is only
  which keyboard the phone offers.
- **Every press a phone makes asks `HostPhones::mayPress()` as it lands**:
  typing, the touch pad and a group's answer in `HostPhones::tap()`; OK, and
  the tap Back, Tab, a page key or an arrow becomes, in
  `HostInput::contact()`, where a tap still knows a phone's key asked for it
  (`HostFrameTaps::Taps::fromPhone()`). On a PIN pad a press is refused
  while the wait runs, and otherwise marks the entry as a phone's. The pad's
  own Back stays open, and so does Home. One that is refused is over: it does
  not land a moment later on whatever has come up by then. A new way for a
  phone to press asks there too.
- **What phones have sent and not pressed is dropped** (`endPresses()`) as a
  PIN pad opens and after every PIN judged.
- **None of it holds up the console's own controls.** A phone's OK is a
  button of its own (`phoneOk`), so one refused leaves the console's A as
  it was (`test/host/host_input_keys_test.cpp`).
- **Join tokens and pairing keys come straight from the system's random
  source**, each drawn for itself: enough outputs of a generator give away
  the next, which is another phone's.

`tools/phone_guard_test.py` tries all of it on the PC build, from a phone
that never types the code and from one that has, and fails on the program
as it was before (`walk.yml`, through `tools/pc_tests.py`). Two of its scenarios are the
join card's: `card`, how long the one at start stays, with the console kept
awake for it, and the console's own keys on one asked for, and `moved`, the
network phones use going while the console is on, over a radio that only
pretends. Two are the idle time's: `session`, a room playing for longer than
it over the administrator's Settings and then over a quiz, and `dark`, a
console kept awake by its own arrows alone, one that goes idle with a group
game up, and one woken by a finger on its glass. And `slow` is a console
whose frames are 300ms longer, sent a PIN and a name typed, a PIN tapped on
the touch pad and a group's answers, each all at once: all of it arrives.
`asked` is the network going with phones on it: the question, on the screen
and on the remote, and a group game kept out of its way.
`seat` is a phone that slept: it is back on a new connection before the
console finds the old one dead, and **a connection that closes empties a
seat only when no other has it** (`handle()` in `HostPhonesMessages.cpp`).
`gone` is one whose battery is empty: it closes nothing, so `HostPhoneServer`
asks every open page for a sign of life each six seconds (a WebSocket ping,
which a browser answers by itself) and closes one silent for 22; the next
player then leads (issue 355). Such a phone keeps its seat and points for ten
minutes (`Party::ASLEEP_GRACE_MS`), one that closed its page for one, and in a
full room somebody new gets the seat empty longest after that one minute, in
`Room::join()` and only once the name is known to be one. A page that comes
back into view with nothing heard for 15 s opens a new connection itself. A
scripted phone has to answer the ping (opcode 9 with 10), or it is gone.

**No environment can fix the code on a console** (issue 57). A variable
that fixes it in every build is one word away from every console having
the same known code, and there is a way in for that word with no tool at
all: the kernel hands init every word of its command line it does not
know as an environment variable, init hands them on, and the command line
is `cmdline.txt` or `extlinux.conf` on the card's FAT boot partition, which
any computer writes. So three things hold, and `check_privacy.py`
(`check_test_variables_need_a_test_build()`) holds all three:
`BRAINO_PHONE_CODE`, `BRAINO_SEED` -- which fixes `esp_random()`, so the
device id's random bits too -- and `BRAINO_HOTSPOT_SCRIPT`, which chooses
the program handed the hotspot's password, and `BRAINO_ANSWER_AS`, which
changes what About says, are read only inside
`#if GUME_HOST_TEST_HOOKS`, which only `-DBRAINO_TEST_HOOKS=ON` defines,
as is every other variable a test sets (issue 69, next paragraph);
`host/CMakeLists.txt` refuses that option in a cross-compiled build, which
every card image is, and nothing an image or a publishing workflow is
built from turns it on; and every image's `braino-run` unsets the
`BRAINO_` variables it was handed before it sets its own, as `S30slots` does
before it starts `braino-slots`, which takes four for its test on a PC. The walk, the
game maker's own build and `tools/gen_tv_screens.py` use a test build;
the walk stops at once on any other, because the code it types is
refused there.

**A variable a test sets is read through `HostTestEnv::get()`**
(`src/HostTestEnv.h`), which answers nothing in any build but a test one:
`BRAINO_HOST_COMMANDS`, `BRAINO_WALK_LOG`, `BRAINO_FIT_LOG`, `BRAINO_SHOTS`,
`BRAINO_TAPS`, `BRAINO_PHONES`, `BRAINO_BLE_LOOPBACK` and
`BRAINO_FAKE_SUSPEND`. Every build used to read them; the walk's and the fit
log write the words on the screen, players' names among them, and on muOS the
file that starts Braino is on a partition any computer can write (issue 69).
`check_privacy.py` keeps two lists, the variables a test sets and the ones a
product build may read, and fails on a `BRAINO_` variable in neither, so a new
one is a decision and not an oversight. `tools/test_switches_test.py` sets
them all on a built program: `ci.yml`'s `host` job runs it on a product build,
where none may do anything, and `walk.yml` on a test build, where all must.

**Playing from a phone is using the console, and is not the administrator
at it** (issues 50 and 83; `PhoneActivity.h` here and
`src/engine/IdleClock.h`, both pure, tested by
`test/host/phone_activity_test.cpp` and `idle_clock_test.cpp`). The idle
timer (`BrainoApp::loop()`) used to move only for a touch or a key, and a
group game is played on the phones, so a room playing for longer than the
idle time got the saver and then the lock screen over the game. Its moves
then counted as a touch, and a seat in a group game needs no code, so a
phone that had never typed one kept an administrator's session open for as
long as it sent moves. Now `HostPhones::handle()` asks
`PhoneActivity::useOf()` about every message, the runtime asks
`PhoneLink::takeActivity()` once a loop, and the answer
(`PhoneLink::Use`) keeps two kinds of use apart:
- **The room is playing** (`room`): **a move in a group game that is up,
  from a phone seated in it** (every `g` message, and the leader's `pick`,
  `choose`, `start`, `next` and `end`), and **a buzz or an answer while a
  quiz in groups is asking**. It keeps the picture up. The saver, sleep and
  the lock screen stay away; and a console that had gone idle before the
  room played on does not go from the saver to sleep, or from the lock
  screen to a dark panel, while it plays. The join card that waits for a
  first phone says `room` as well, for its half hour (above).
- **Somebody is at the controls** (`controls`): **a paired phone's remote**
  (`key`, `text`, `del`, `enter`, `t`), and **every press of the console's
  own, with a stick pushed well over** (`noteLocalInput()`,
  `noteLocalUse()`, `claims()`), because the firmware hears of a touch and
  of BOOT and of nothing else. An arrow only moves the host's selector and
  a stick its crosshair, and a group game or the join card takes a press
  before the firmware could see it: somebody looking through the launcher
  with the arrows for as long as the idle time used to get the saver over
  it. A stick counts once a push, past half its travel, because it drifts.
  Of all this it is the only thing that holds an administrator's session.

What is neither: `hello`, `show`, `party`, `pair` and `name` -- opening the
page, reloading it, asking for the card, typing a code and joining. Any
phone on the network can send those, and if they counted a phone left on
the page would keep the console awake for ever. Five things follow. **It
only holds a time off**: read where touches are, it wakes no saver, sleep
or lock screen. **An administrator's session ends on time under a game**
(`BrainoApp::endAdminSessionUnderPlay()`), counted from the controls alone,
with no saver or lock screen put in front of the room: under a group game
the administrator's own screens go Home, and a quiz the room is buzzing in
on goes on as Guest's. **A group's answer to a quiz is named**
(`Use::answer`, set in `tap()`), because it reaches the firmware as a touch
and would pass for the administrator's hand. **A press on a dark console
only wakes it** (`panelDark()`, asked by `claims()`): neither the stage nor
the card is drawn while the panel sleeps, so a finger where End was is not
End, and nor is the same press once the picture is back. **The serial
console is still not activity**; it never goes through `HostPhones`. A
board has no phones and `PhoneLink::takeActivity()` answers nothing there.

A platform says what it wants with `HostPhones::Setup`: where the
remote's keys go (none hides the page's Remote tab), whether it is always
on, whether the card shows at start, and **whether it listens on demand**.
A device with controls of its own (a PC, a tablet) sets `onDemand`: no
port is open until the phone button or the Group games tile is pressed, and it
closes again after `IDLE_MS` (ten minutes) with no phone and no card, whatever
is on the screen (`PhoneIdle.h`, tested by `test/host/phone_idle_test.cpp`):
the tile's join screen left open kept the page listening for ever. A
television device with nothing else to press with listens from start-up,
because the phone is its remote. `BRAINO_PHONES=listen` makes a PC test build listen
from start-up for scripted phones.

**Phones meet the console on the network it is on, or on its own.**
`HostHotspot::start()` returns a `Network`: the one the device is on, and
the card shows one code that opens the page; or the console's own (`own`),
and the code joins it. On Linux every address on it leads to the page
(`portal`); Android's local-only hotspot answers no DNS of Braino's, so
there the card shows two captioned codes side by side, the Wi-Fi and then
the page (`android/src/HostHotspotAndroid.cpp`).

**Group games are a layer of their own** (`src/HostParty.cpp`,
`HostPartyGame.h`, `HostStage.cpp`). **Every word on the stage, the card
and the badge is the console's language**: a game keeps English and
translates as it composes -- `title()` and `howTo()` return
`Lang::key("...")` and the controller translates them; `status()`,
`phone()`, `choosing()`, `choices()` and notes use `Lang::tr()` and
`HostParty::fmt()`, one whole sentence a literal. The stage and the card
draw that text as it is, Cyrillic and Hindi included (`HostTextRun.h`:
FreeSans, Hindi's shapes an em of 1.45 capitals on the same baseline).
`tools/check_lang.py` counts any English in these files not under
`Lang::tr()` or `Lang::key()` -- handed to a drawing call or `jsonText()`,
assigned, returned or in a list -- and allows none. A game whose words are played with
-- typed on a phone and checked against an English list -- says
`englishWords()`, and the lobby tells the room the words are English.
**Their tile is the launcher's first** (issue 326), for every player and for
Guest. It is not in `APP_REGISTRY`: `src/engine/GroupGames.h` is an interface a
board answers with no tile and `HostGroupGames.cpp` with one wherever phones
are offered, `appVisibleAt()` puts it before the rest, and `openApp()` hands it
to `HostPhones::openGroupGames()`, with the launcher still underneath. Nobody in
the room, and the stage is in `Mode::Join` (`HostPartyJoin.cpp`): the code, three
steps and the games. It goes on to the list `JOINED_MS` after the first seat is
taken; to a phone it is the list already. A new game says itself in a few
words for it (`inShort()`), and the search finds the tile by its title
(`HostParty::called()`).
**The clock is the controller's, not a game's** (issue 338). A game says
`lasts(ctx, ms)` where a part of it begins and never draws a second; the
controller draws the ring and the bar (`paintClock()`), sends the phones
`left` and `len` in milliseconds and `next`, the words with `%d` in them,
stands the game still for `READY_MS` before each question while the stage
says which it is, and once everybody has answered (`counts()`, `has()`) runs
the clock out in `RUN_OUT_MS` rather than jump. A game that waits for
somebody rather than for a time says `waits()`, and no clock is shown. Each second only
`paintClock()`'s own box and bar are painted again, never the stage: the Pi
Zero W has one core. A game's `status()` is the round, and after three spaces
whatever else there is; seconds in it would be drawn once and go stale.
**A paragraph is drawn whole.** `Canvas::paragraph()` is given the space
for so many lines and makes the letters smaller until the last word is in
it (`Canvas::fit()`); it used to stop at the last line, wherever the
sentence was, and the instructions of games were cut in every language
(issue 84). It closes the lines up a little before it shrinks them, never
so far that they touch, and keeps Hindi's lines further apart for its marks
(`closestLines()`). So is Name one's list of answers, all 24 of them at the most
(`AnswerGrid.h`). `test/host/party_stage_test.cpp` draws the real games'
list and lobbies in six languages on a television and on a 4:3 panel and
holds both, with a floor on how small the letters may get and a clear row
of pixels between any two lines; run with a
folder's name it writes every one of those screens there, and **they are
looked at after a change to a game's instructions**.
**Every player is on the screen**: the bottom band's chips are laid out by
`PartyBand.h`, smaller and then on two rows, never dropped
(`test/host/party_screen_test.cpp`). The phone button's card offers Group
games; then the stage owns the whole screen, drawn opaque at the real
resolution over the panel's frame (`HostStage::Canvas`, text in FreeSans
through the same `HostText`), with a band at the top for the title, a status
line and a small join code, and one at the bottom for players, points and
buttons. Its buttons are the selector's only stops while it is up, and every
press goes to it, so nothing of the firmware's screen underneath is reached.
The leader -- the first phone seated -- picks, starts, moves on and ends
from their phone; the screen's own buttons do the same. A game is a
`HostParty::Game`: it gets the room, the clock, a random number generator
and a way to tell one seat something, takes `g <verb> <arg>` messages from
phones, describes each seat's phone in JSON (`phone()`) and paints the
stage. The eight are Pin drop (`HostPartyMap.cpp`: a world map on the phone,
`/map.svg`, from `PartyWorldMap.cpp`, which `tools/gen_party_world.py`
generates from Natural Earth's public-domain 1:110m countries; on the
television each pin's name and distance are laid out by `PinLabels.h` so
that no two overlap, beside the pin where there is room and else moved
off with a line back to it, held by `test/host/pin_labels_test.cpp`), Draw and
guess (`HostPartyDraw.cpp`), Bluff quiz (`HostPartyBluff.cpp`), Spelling
bee (`HostPartySpell.cpp`), Number race (`HostPartyRace.cpp`: one try at a
sum, the fastest right answer scores most), Which is more?
(`HostPartyMore.cpp`: two real figures, compared only when one is half as
much again as the other) and Name one (`HostPartyNames.cpp`: answers
checked against the console's own lists, an entry's other names after a
`|`; the phone is told the list by its id, `list`, because the prompt is
translated and `tools/walk_test.py` answers from the list) and Quiz time (`HostPartyQuiz.cpp`, below). Their scoring is pure, in `PartyRules.h`, host-tested by
`test/host/party_rules_test.cpp`; their words, places, questions, facts and
lists are `PartyContent.cpp`. A new group game is one file, one entry in
`HostParty.cpp`'s list, its controls in the phone page's own block of
script, its phases in `tools/check_phone_page.py`'s `GAMES` (which draws
each in Node and fails CI on a throw), and a move in
`tools/walk_test.py`'s `party_move()`; the pick
screen lays out however many there are in two rows.

**Quiz time is the console's quizzes, not a copy of them.** `PartyQuiz.h`
states a question -- the text, a subject, up to four options with the
answer first, and a picture by name (a flag, a state's flag or map, a
clock, one pie or two) -- and a `Source` per quiz makes one at a level
from a seed. The adapters are thin calls into each game's own pure
`...Course.h`: `PartyQuizzes.cpp` for the text quizzes, host-tested at
every level by `test/host/party_quiz_test.cpp`, and `PartyQuizMaps.cpp`
for the three that need map-n-flag, which the scripted phones cover. **A
new quiz is one entry in a `SOURCES` table**, with the game's own id and
title. Three rules: a question whose picture the stage cannot draw
cleanly is refused by its adapter, not drawn badly (`make()` returns
false and another is drawn); the games' screens and solo play are not
touched; and the level comes from a band the leader chose
(`PartyRules::quizBand()`), never from a player's own course level,
which is a player's and not the room's. A game asks its own questions
before Start through `Game::choosing()` / `choices()` / `choose()`:
the stage and the leader's phone show them as buttons, and Back undoes
one.

**Keys without a window.** On a DRM image SDL sees no keyboard, so
`src/HostEvdevKeys.cpp` reads every `/dev/input/event*` device with arrows and
an OK key -- a USB keyboard, a TV remote through HDMI-CEC -- and hands their
keys to the same handler the window's keys go to.

**Back is not Home.** A remote has both, and so does the phone's page.
`HostInput::pressBack()` puts away the join card or goes one step out of the
group games -- out of a game being played that step is its scores, as End's
is; else presses the screen's own way back -- the button saying Back,
Cancel, Not now or No deal, found by its words as Prev and Next are -- and
only where there is none goes Home. On a gamepad B stays Home.

## The one rule: host/ adapts to src/, never the reverse

There is no `#ifdef` for the host anywhere under `src/`, and there must not
be. Everything the firmware does on a board it does here, through the same
code: storage goes through `Board` into Preferences, touch goes through
`BoardTouch.cpp`'s capacitive path and `mapTouch()`, sound goes through the
synthesiser and its `braino-audio` task. A host build that needed `src/` to
bend would be testing a different program from the one on the device.

What the host *replaces* is the list in `cmake/BrainoSources.cmake`'s exclusion
filters: the hardware watchdog, the codec/DAC backend, the boards' translation
tables (`LangStrings`, `LangGlyphs`), and the ESP32 implementation of every
per-platform interface -- `PowerProbe`, `SystemSuspend`, `PanelSize`,
`PanelArt`, `SleepPower` (which answers no to everything here: `HostSleep`
already slows the cores and takes the Wi-Fi interface down; and
`stationRestsForCardGames()` is false, because a card game here keeps its
Wi-Fi -- on the Pi Zero W and Zero 2 W it is up for phones once the console
is on a network, and is started for the clock before that -- so About does
not say otherwise), `RadioDuty`,
`DevicePose`, `LauncherText`, `PhoneLink`, `PlayAbilities`, `DataFiles`,
`SystemFacts`, `ScreenTurns`, `ScreenPin` (nothing to pin on Linux; Android
pins, `android/CLAUDE.md`), `HearNearby` (the radio is ours, so nothing is in
the way of listening; Android puts location there. In a test build
`BRAINO_HEAR=<file>` reads `permission`, `location` or `kind` from that file
and says what a tablet would, for `walk_consoles_test.py`), `PanelLamp`, `LevelReach` (both sliders reach the
whole device here, so Settings' captions are as on a board), `TypeZoom` (every size of text grows with a
stretched game canvas alike; `BRAINO_TYPE_ZOOM=tablet` shows the Android
tablets' sizes, from `TypeZoomTablet.h`), `SecretStore` (sealed, or in memory only where
`HostSecret` has no key), `WasmFiles` and `WasmStack`. Their host versions are in `src/Host*.cpp`, and
each says why. `tools/check_platforms.py` fails if an ESP32 implementation
of an interface has no host version, or if the filters leave out anything
else.

## The panel is the console's own size, found when Braino starts

Every pixel on the screen is drawn at the resolution of the display in front
of the player -- 640x480 on the RG40XX V -- and nothing is stretched after
the fact. Nothing about the size is compiled in; `HostPlatform::begin()`
finds it before `setup()` runs and it is fixed for the run:

1. `BRAINO_PANEL=WxH`, if set, on any build -- the way to see another
   console's screen on a PC (`BRAINO_PANEL=320x240`, `800x480`, `1280x720`).
2. Otherwise the display mode: the built-in panel's DRM mode on the
   whole-device image -- the panel's even when a television on HDMI is
   showing at start, so unplugging it never leaves a frame bigger than the
   panel (`HostDrm::panelWidth()`) -- or the desktop's with
   `BRAINO_FULLSCREEN=1`.
3. Otherwise 640x480, the RG40XX V's, so a PC window shows what the handheld
   will.

It is taken as landscape (a size reported the other way up is turned), and
clamped up to the 320x240 game canvas.

**The firmware lays out on the panel over a UI scale.** The scale is the
largest whole number that still leaves the 320x240 canvas -- 2 on 640x480, 3
on 1280x720, 1 on 320x240 -- so the firmware sees a 320x240 panel on the
RG40XX V and every logical pixel is a 2x2 block of real ones. That was not
the first answer. 5.14.0's first cut laid the screens out at the full
640x480, and the owner, on the device, found the top bar and the player
picker's buttons too small to read and the tiles too big: the screens size
their boxes in pixels for the 2.8-inch panel's text, so on a panel with
twice the pixels the text cannot grow without leaving its box. The scale is
what lets text be the right size for the panel. `BRAINO_UI_SCALE=n` asks for
less, down to 1 (the full-resolution layout, as the 4-inch board has).
`BRAINO_LAUNCHER_TEXT=orientation` sizes the launcher's titles and
subtitles for the way up the window is now rather than for both, which is
what the Android build always does (`LauncherText::perOrientation()`).
`[host] panel 640x480 (display mode), ui scale 2: laid out on 320x240` in
the log says what was found.

**Text is not the ESP32's bitmaps here.** `src/HostText.cpp` draws GNU
FreeSans (`fonts/`, compiled in by `cmake/EmbedFont.cmake`) with
stb_truetype (`third_party/stb/`), anti-aliased at the real resolution: a
capital as tall as the bitmap font's capital, times the text size, times the
UI scale. Three rules hold it to the firmware's layout:

- **The cell is the bitmap font's.** `fontHeight()`, the datums and the
  baseline are TFT_eSPI's, and the TrueType capital sits on the bitmap
  capital's baseline (`bitmapCapRows()` measures each font's 'H'), so text
  lands in the boxes the screens laid out.
- **Width is measured with the advances that draw.** `textWidth()` sums the
  same whole-pixel glyph advances `ttDraw()` moves its pen by, so
  `Ui::fitted()`, wrapping and centring measure exactly what appears.
- **No word is wider than the bitmap font draws it.** At font 2's capital
  height FreeSans matches it on average but runs a tenth wider on words with
  m and w, so System Info's "Network" tab read "Netwo" where a board reads
  "Networ". `ttWidthPermille()` narrows each face just enough that the widest
  of the screens' own words fits (font 2 is drawn at 88.4% of its width,
  fonts 1 and 4 unchanged; the log says so), keeping the capitals' height.
  So a cut on the PC is a cut on a board, and the other way round.
- **What TFT_eSPI would not draw, this does not draw.** Fonts 6, 7 and 8 are
  not loaded and draw nothing; font 1's bytes above 126 come from its bitmap
  where FreeSans has no glyph.
- **Translated text is drawn whole here, in the one typeface**, Cyrillic and
  Hindi included (`PanelArt::drawsEveryLetter()`; `HostLangGlyphs.h` says
  which shape each of Hindi's private codes is). An ESP32 draws those letters
  from its own bitmaps, through `src/ui/LangFont.cpp`, and they differ in
  width and height: `BRAINO_TEXT=board` runs that path here.

**Nor is the product mark.** `Ui::drawLogo()` offers the mark to the
renderer first (`Renderer::drawLogoArt()` -> `PanelArt`, `src/ui/PanelArt.h`)
and paints the one-bit `LogoMask` only when it declines. Here
`src/HostLogoArt.cpp` rasterises the same SVG the mask was made from
(`HostSplash::markPart()`, which is `gen_logo_mask.py`'s select, bounds and
fill) at the real resolution, into the mask's own box, and sets the trade
mark sign in FreeSans at the height of the mask's sign -- the small
wordmarks carry none, as on a board. At a UI scale of 1 it declines, so a
320x240 window shows exactly the board's mark. **That includes a mark on a
game's canvas**: a game's splash draws its footer through `ScaledRenderer`,
which hands the mark on moved and sized into the panel's pixels (`zoom`),
and the footer's trade mark and copyright signs go the same way as letters
(`Renderer::drawLettersArt()` -> `PanelArt::drawLetters()`), the copyright
sized as the text beside it. Before, the canvas drew all three as its own
blocks -- 1.6 or 3.2 real pixels square on a tablet, the coarsest thing on
the screen. Anything that draws the mark or a sign on a scaled canvas gets
this by going through those two calls.

**Nor are the shapes** (`src/HostTftShapes.cpp`). Every icon in the header
and on the launcher's tiles is drawn from primitives, and drawn as blocks of
the scale they were the last 2x2 staircases on the panel once text and the
mark were smooth. At a UI scale of 2 or more, a circle, a ring, a rounded
corner, a slanted line and a triangle are drawn at the real resolution from
their logical geometry times the scale, radius and thickness included, with
anti-aliased edges; rectangles, straight lines and single pixels stay whole
blocks, which is exactly their shape already. Three rules keep it the
firmware's picture:

- **A shape covers what TFT_eSPI's covers.** Logical pixels are filled to
  their edges: a circle of radius r reaches r + 0.5 to its rim, a ring is one
  logical pixel thick about r, a line one pixel thick with square ends, a
  triangle half a pixel past its vertices' centres. So a fill and the outline
  on it share a rim, and two wedges of one pie overlap rather than leave a
  hairline.
- **A redraw changes nothing** (`blendReal()` in `src/HostTft.cpp`). The
  screens redraw the same shape over itself all the time, and a blend drawn
  twice is darker. Each pixel left partly covered remembers what it was
  blended over, in what colour, how much and by which shape (a hash of what
  and where): the same shape again keeps the larger coverage, another shape
  of the same colour adds to it (a thick ring drawn as rings one pixel apart
  closes up), another colour covering as much is drawn over the same ground
  (no halo of a fill outside its outline), and a solid write forgets it all.
  Text and the mark go through the same door.
- **At a UI scale of 1 none of it runs**, so a 320x240 window draws its
  shapes exactly as a board does.

**Nor are the clocks' strokes.** ClockArt fills its figures and a dial's
hands as one shape a logical pixel at a time; it offers them to the renderer
first (`Renderer::drawCapsulesArt()` -> `PanelArt::drawCapsules()`), and here
`HostLogoArt.cpp` fills the same shape a real pixel at a time through
`blendArt()`. A board declines.

Two glyphs plot their arcs pixel by pixel rather than as shapes -- the
speaker's two waves and the Wi-Fi badge's fan -- and they are offered to
the platform first, as the mark is: `Renderer::drawArcArt()` ->
`PanelArt::drawArc()`. The ESP32 one declines and the same pixels are
plotted; here `drawArcReal()` draws the arc. The gear's hub is rings of
radius 4, 3 and 2 and a dot of 1, which are one solid disc; a board's
midpoint circles leave pinholes between them, so on the panel it reads as
texture and here as solid. That is the glyph's geometry, not a fault in the
drawing.

**Nor are the pictures.** A chess piece and every part of Human Body's
body, organs and skeleton are offered to the platform as vector outlines
(`Renderer::drawPictureArt()` -> `PanelArt::drawPicture()`, numbered in
`src/ui/PanelArt.h`), and `src/HostPictureArt.cpp` fills them at the real
resolution, supersampled; a board declines and draws its one-bit masks.
The outlines are generated with the masks, by `tools/gen_chess_sprites.py`
and `tools/gen_body_art.py`, so the two cannot disagree about the shape.

**Nor are the flags and the state maps.** `map-n-flag`'s are 80x60 and 96x96,
made for the 2.8-inch panel; Linux and Android carry the same ones made again
from the original drawings, 640x480 in up to 64 colours and as outlines, and a
board carries none of it. `Ui::drawCountryImage*()` offers each picture to
`PanelArt::drawImage()` with its box; `src/HostPictureArt.cpp` finds which
picture the pointer is in the library's tables, and `src/HostFlagArt.cpp`
draws it as large as fits the box, averaged down or blended up. The group
games' quiz asks `HostFlagArt` itself, by code. A screen draws its flag again
with every answer, so the last picture is kept at the size it was drawn (8 MB
at the most, `HostFlagArt::KEPT`), and its rows go to the panel through
`TFT_eSPI::solidRow()`, which works out the clip and the turn once a row: on
the Pi Zero W's one core a pixel at a time took longer than the drawing.
**The file is checked as it is read** (`HostFlagArt::find()`,
`HostInflate.h`): nothing in it is taken for a size or a place that is not
inside it. Hawaii's outline leaves out the reefs past Kauai (`WEST_END` in the
script), or its islands are a quarter of the box. The large drawings are the
newer ones, so about forty of the 195 country flags differ a little from a
board's, nearly all in a shade: Honduras, navy blue again since January 2026
and turquoise in `map-n-flag`, is the plainest. **Minnesota and Utah are the
new flags of 2024 at every size** (`HostFlagArt::newer()`, issue 434):
`map-n-flag` still has the old two, so they are drawn from the large ones even
at a UI scale of 1. No board carries State Flags. `tools/gen_sharp_art.py`
writes `art/flags.bin`, which the assembler copies into the program
(`src/HostFlagFile.cpp`), and `src/HostStateMapArt.cpp`; run it when
`map-n-flag` gains a flag, and `sharp_art_test` fails until it has one. The
originals are not in the repository: the script says which commits of which
projects they are, and stops at a file that is another one. It also writes
`test/host/small_flags.h`, the small flags in eight by six colours, by which
`sharp_art_test` notices two large ones under each other's names. At a UI scale of 1 the small ones are drawn, as every
other picture's are.

**What is still blocks.** Sign ABC's hands, which are `map-n-flag`'s own.

Everything else reads that one answer:

- **`src/` asks `PanelSize`** (`src/hal/PanelSize.h`), answered here by
  `src/HostPanelSize.cpp` with the logical size (320x240 on the RG40XX V).
  `boards/host.h` still states a 240x320 panel: that is the compile-time floor
  the static_asserts check, not the panel.
- **The panel shim's frame is the real size** (`TFT_eSPI::begin()`), and
  `tft.width()` / `tft.height()` are the logical one. Shapes are drawn as
  blocks of the UI scale, so a game at 2x looks as it does on the 2.8-inch
  board, its text in FreeSans at 2x rather than doubled pixels.
- **Touch, taps and the d-pad are in logical pixels.** The emulated FT6336U
  reports in the logical native portrait (`PanelSize::nativeWidth()`), a
  mouse click is divided by the scale, `BRAINO_TAPS` coordinates are logical
  (so a script written for 320x240 replays unchanged at 640x480), and the
  cursor and the selector's ring are drawn at the scale.
- **The window opens at the panel's size**, or twice it for a 320x240 panel,
  and letterboxes at whole multiples when resized. On the DRM image a
  television plugged in later shows the frame at a whole scale, centred; an
  output smaller than the panel stays dark rather than be written past.

## How it fits together

| File | Stands in for |
|---|---|
| `boards/host.h` | A board profile whose every pin is **virtual**. It is deliberately not in `include/boards/`, which would make it a claim of support that `check_boards.py` and the web installer would hold it to. |
| `shim/` | Arduino, TFT_eSPI, Preferences, NVS, FreeRTOS, Wire, I2S, Wi-Fi, SD and the ESP-IDF calls `src/` makes -- **only** what `src/` calls. A new platform call in `src/` breaks this build until a shim answers it, which is the intended way to find out. |
| `src/HostTft.cpp` | The panel: one RGB565 frame at the real resolution of the panel found at start-up, laid out in logical pixels over the UI scale, in rotation 1's orientation, the four rotation transforms `Board::pollTouch()` undoes, and TFT_eSPI's text rules (datums, cells, ASCII-only fonts 2 and 4, background cells, unloaded fonts drawing nothing). TFT_eSPI's own font tables, fetched at the pinned version and never copied into this tree, give the cells and font 1's fallback glyphs. |
| `src/HostTftShapes.cpp`, `HostTftText.cpp` | The panel's shapes, and its text in the bitmap fonts' cells; split from `HostTft.cpp`. |
| `src/HostLogoArt.cpp` | `PanelArt`: the product mark from its SVG, and the plotted arcs, at the real resolution. |
| `src/HostText.cpp` | The text itself: GNU FreeSans (`fonts/`, GPL-3.0-or-later with the font exception), rasterised by stb_truetype (`third_party/`, public domain or MIT) and cached per size. |
| `src/HostWire.cpp` | An emulated FT6336U answering BoardTouch's one transaction with the pointer, in the panel's native portrait frame. |
| `src/HostPanelSize.cpp` | `PanelSize`: the panel `HostPlatform` found, for `src/`. |
| `src/HostNvs.cpp` | One typed key-value store behind both `nvs_*` and Preferences, with IDF's type codes and its refusal of mismatched reads and 16-character keys. Saved whole to `nvs.txt` after every change, and the copy it replaces overwritten (`HostErase.cpp`). A change the card does not take is undone and answered as an error, as NVS answers one it has no room for (`test/host/nvs_writes_test.cpp`). A save over 50 ms logs `[nvs] slow save: N ms, M bytes`, and nothing else of it: what a tablet's hitch after a move or a press costs (issue 185). |
| `src/HostAudio.cpp`, `HostI2s.cpp` | The codec backend: an SDL queue kept about as deep as the codec board's DMA, so the audio task is paced the way it is on hardware. The volume goes to `HostI2s::setVolume(percent, ceiling)`, which here scales the samples; a platform with a system volume of its own takes it there instead and reports a level set outside Braino through `takeOutsideVolume()`, which `Board::volume()` adopts (Android: `android/CLAUDE.md`, "Volume"). |
| `src/HostWifiOs.cpp`, `HostNet.cpp` | Wi-Fi through the OS's network manager; UDP sockets and libcurl for the firmware's own requests. |
| `src/HostPlatform.cpp` | The SDL window, SDL's events turned into `HostInput` calls, drawing the cursor and selector, and the screenshots. |
| `src/HostInput.cpp` | What a press means, with no SDL in it: the d-pad's selector, the crosshair, each control's job, `BRAINO_TAPS`, and the one touch point all of it becomes. Every time is passed in. It was the middle of `HostPlatform.cpp`, split out unchanged (scripted d-pad walks photograph byte-identical before and after) so a platform without SDL can run the same selector rather than a copy. |
| `src/HostFrameTaps.h` | How long a press the host makes up lasts -- a tap on Back, Tab or a page key, a BOOT press, A, a key typed on a phone, a finger on its touch pad -- in the firmware's frames as well as milliseconds, whether a phone's key asked for it, and each arrow press one step; pure, header-only, host-tested. |
| `src/HostSwipe.h` | A swipe across a pager screen pressing its Prev or Next, for the mouse here and Android's touchscreen; pure, header-only, host-tested. |
| `src/HostConsole.cpp`, `HostConsoleDetect.cpp` | Which handheld this is: reading a profile from `consoles/`, and finding this console's from the device tree. Nothing under `include/boards/` has a counterpart chosen at run time; this is it. |
| `src/HostControls.h` | Which control does which job on that console: a forwarder to `src/hal/ControlJobs.h`, pure arithmetic, tested for every combination of controls. |

**The version names the build's device.** `FIRMWARE_VERSION` is the
release, a `+` and `GUME_VERSION_TAG` (`include/FirmwareVersion.h`), and here
the tag comes from CMake's `BRAINO_VERSION_TAG`: `host` on a desktop, and in
a card image the processor family, `linux-` and Buildroot's `BR2_ARCH`
(`buildroot/package/braino/braino.mk`): `linux-aarch64` on the RG40XX V and
the Raspberry Pi Zero 2 W alike, because it is the same program. It was
`h700` until the second aarch64 image.

## Wi-Fi is the computer's radio; the requests are still the firmware's

`src/HostWifiOs.cpp` drives the real radio through whichever manager owns it:
NetworkManager (`nmcli`) on desktop Linux, wpa_supplicant (`wpa_cli`) on muOS
and most handheld images. A scan lists what the OS sees, `begin()` asks the
OS to join, and `status()` reports what the OS has. Link state comes from the
kernel and a once-a-second poller, so the per-frame `status()` never waits
on a subprocess. With no wireless interface (WSL, a wired desktop) the radio
is absent and the firmware sees `WL_NO_SHIELD`.

Four things about it are load-bearing:

- **The shims answer; they never originate.** `WiFiUDP` is a real socket and
  `HTTPClient` is libcurl, but the only traffic is the firmware's own three
  requests, behind its own `WL_CONNECTED` checks: NTP, the timezone lookup and
  the update manifest. Nothing goes out until a network has been joined from
  the firmware's Wi-Fi screen, because time sync needs saved credentials and
  the update check needs time sync. **A shim must not add a request, a header
  or a field.** libcurl sends no User-Agent unless told to, and it is told
  nothing. That keeps `check_privacy.py`'s promise about the manifest request
  true here.
- **While the firmware has asked for a network, `status()` answers for that
  network.** WifiApp saves the typed password once `status()` says
  connected, so reporting whatever else the computer is on would save the
  wrong password against the right name.
- **Every subprocess gets an argument vector and no shell.** An SSID is text
  a stranger chose. With wpa_supplicant, the SSID goes in as hex so a quote
  cannot end it. With nmcli, the password is an argument, which another local
  user could read from the process table for the moment nmcli runs: nobody,
  on a handheld.
- **The requests are IPv4, and DHCP introduces nobody.** A board's clients
  open `AF_INET` sockets and nothing else (`WiFiClient.cpp`, `WiFiUdp.cpp` in
  the pinned core), and the firmware never calls `enableIpV6()`, so a board
  has no IPv6 address at all. A Linux kernel at its defaults gives the radio
  one built from its MAC (EUI-64: `addr_gen_mode` 0, `use_tempaddr` 0), and
  libcurl prefers IPv6 when it may choose, so the timezone lookup and the
  update check would have carried the one identifier the project forbids to
  the far end. `HTTPClient` therefore sets `CURLOPT_IPRESOLVE` to V4, NTP is
  an `AF_INET` socket, and no shim may open an IPv6 one. `udhcpc` is started
  with `-C` and `-V ""` and no `-F`: no client identifier (its default is the
  MAC), no vendor string, no hostname. `check_privacy.py` holds all of it.
  **Not covered:** under muOS the DHCP client is muOS's `dhcpcd` with muOS's
  configuration, which sends what muOS tells it to, and the OS's interface
  still has its IPv6 addresses even though Braino's requests do not use them.

`mode(WIFI_OFF)` does not turn the computer's radio off: the OS owns its
power. With NetworkManager, joining saves the network in the OS's own
configuration, as its Wi-Fi menu would. With wpa_supplicant -- the RG40XXV --
it does not: no `save_config`, and `scrubSavedNetworks()` zeroes and strips
any `network={}` block an older build left in `/etc/wpa_supplicant.conf`.
Braino joins from its own settings on every start instead.

**Forgotten means left.** `WiFi.disconnect(false, true)` is what
`Board::leaveWifi()` says for Forget, for Reset device and for a join the
Wi-Fi screen gave up on, and here it is `HostWifiOs::forget()`.
wpa_supplicant outlives this program and held the network and its password
until the console was switched off, so an erased console came back on the old
network without a word (issue 136). Where the radio is Braino's own
(`ownsRadio()`: a card image, with wpa_supplicant) every network it holds is
removed, and the link, its address and its name servers go, on a thread of
their own and never beside a join. The program's restart waits for that
(`waitForgotten()`, five seconds at the most), and a start with none saved
that finds a network held, or `/run/braino/forgetting`, the mark of a run that
ended before it was done, does the same. Under the console's own network only
the other one's name servers are left to drop. On a computer, under muOS and on
Android the network is the system's: Braino gives up its own join and no
more. So a card has the password nowhere but sealed in `nvs.txt`: `/etc` is
read-only or in memory on both images, and no log carries it. Keep it so.

**The Wi-Fi name and password and the admin PIN are sealed in `nvs.txt`**
(`HostSecret.h`, called from `HostNvs.cpp`'s `save()` and `load()`, so the
firmware reads and writes them exactly as on a board). On a handheld that file
is on a microSD card any laptop opens; a board's flash takes tools to read,
and this is what keeps the two comparable. The key is HMAC-SHA256 over the
processor serial (sunxi chip id, SID, device-tree serial or `/proc/cpuinfo`,
whichever answers first), read every start and never stored or logged -- the
log names only the source. Values are a random nonce, an HMAC keystream and an
encrypt-then-MAC tag bound to the value's name, so a value altered or copied
to another key fails to open and is forgotten. A file with readable values is
rewritten sealed on load. Handheld builds
(`BRAINO_HOST_STRICT_SECRETS`, on when cross-compiling) accept only a
processor-bound key; with none, the Wi-Fi network stays in memory for the run
and the PIN stays readable, because an unsaved PIN falls back to the public
default. A desktop build may fall back to `/etc/machine-id` and says so. The
limit, stated in the README: someone with the whole console and the source
can derive the key. **`nvs.txt` is written mode 0600**: `/etc/machine-id` is
readable by every account on a desktop, so there the file's mode, not the
seal, is what keeps the Wi-Fi password from another local account. A card's
exFAT has no modes, which is the case the processor-bound key is for.

**What holds anything of a player in the data folder is replaced and deleted
through `HostErase` alone.** A rename over a file, or an unlink, gives its
place back and no more: a console that was reset still had its old network,
sealed with a key that goes with the console when it is given away, in every
copy of `nvs.txt` written since it was joined (issue 136). So `HostNvs.cpp` and
`HostDataFiles.cpp` overwrite the old copy where it lies, at every change, and
in this order: the new file written and synced, the two names exchanged, the
folder synced, and only then zeros over the old one, synced, and its name gone.
A power cut at any step leaves the old file or the new one whole, and an old
copy not overwritten yet under a name (`.tmp`) that the next start clears; only
where names cannot be exchanged, exFAT and Android, has it none for those few
milliseconds. Overwriting it first, before the new one is there, would lose
every player to a power cut in between. A copy that somebody made with a hard
link, or a file behind a symbolic one, is not Braino's and is left alone.
`test/host/erased_on_card_test.cpp` looks at the card at every step of all
this; a new file that holds anything of a player gets a case there.

**A reply is bounded here as it is on a board.** `HTTPClient::GET()` stops a
transfer whose body passes 16 KB (`BODY_CAP` in `HostNet.cpp`): neither of the
firmware's two requests can trust its answer, and on the card image the whole
system is in RAM. `WiFiUDP` reports who sent a datagram (`remoteIP()`,
`remotePort()`), because the firmware takes a time only from the server it
asked.

`esp_read_mac()` returns random bytes, made once and kept as
`<data dir>/radio-id`, and never the computer's own MAC, and `WiFi.macAddress()`
answers `--`: the identifier rule applies to the computer as much as to a
board. Kept, so the beacon's device id is stable and peers' names for this
console survive a reboot.

## Bluetooth: the firmware's beacon and scanner, on a raw HCI socket

`src/hal/BleBeacon.cpp` and `BleScanner.cpp` compile unchanged.
`shim/NimBLEDevice.h` answers the dozen NimBLE calls they make, and
`src/HostNimBLE.cpp` puts them on the controller through Linux's own
Bluetooth socket API. There is no BlueZ library, and nothing asks bluetoothd
for anything. Each call maps to one legacy LE command: random address,
advertising parameters (`ADV_NONCONN_IND`), the firmware's 31-byte payload
verbatim, advertise enable, and a passive scan whose reports go to the
scanner's own callback. So Nearby, pokes, finds and two-console games
interoperate with Braino boards byte for byte.

**It advertises from a random static address** made from the kept radio id,
never the controller's factory address, which a board does broadcast. It
still needs root (true under muOS) and a controller the OS has powered.
Without one, the beacon logs why and Nearby sees an empty room.

**On the RG40XX V the controller can be missing at boot, and `S05hardware`
rebinds its driver.** The Bluetooth half of the Wi-Fi chip sits on a UART and
is powered through the Wi-Fi half, which the kernel switches on only once it
finds the Wi-Fi on SDIO. The built-in `hci_uart_h5` driver probes before
that, gets no answer, and no `hci0` appears, so Nearby stayed on "Radio
starting". `S05hardware` unbinds and rebinds every `hci_uart_h5` device and
waits up to three seconds for `hci0`, because Braino opens the radio once, at
start. On the serial console `hci0` and its firmware appeared within a second
of the rebind; card images with it have been built, but **it is not yet
confirmed on the device that Nearby now works.**

**The controller outlives the program.** It keeps advertising after a crash,
and it refuses new advertising parameters (`HCI 0x2006 refused (status 0x0c)`)
until told to stop, so `NimBLEDevice::init()` switches advertising and scanning
off before anything else. Without that, Nearby sits on "Radio starting" after
any restart that was not clean, with the old payload still on the air. Every
exit goes through `hostExit()` (`src/HostMain.h`), which calls
`NimBLEDevice::deinit()` to take the beacon off the air and join the reader
thread. Quitting while the firmware sat in `delay()` -- most of the time --
used to tear down on its own and skip that, and a `std::thread` still joinable
when statics are destroyed aborts the program: the handheld's log ended in
`terminate called without an active exception`. Do not add a second way out.

### The loopback radio: two consoles on one PC

In a test build (`-DBRAINO_TEST_HOOKS=ON`) `BRAINO_BLE_LOOPBACK=<folder>` opens no controller at all. Every `braino`
process on the machine that names the same folder hears every other one: each
writes the exact advertisement bytes `BleBeacon` built to
`<folder>/<radio id>.adv` while it advertises, rewriting it every 150ms, and
reads the others' files on the same tick into the same `onResult()` the HCI
reader calls. So `BleBeacon::decode()`, the scanner, `NearbyPlay` and every
nearby game run unchanged -- it is the firmware's radio code under test, not a
second copy of it. **Give each process its own `BRAINO_DATA_DIR`**: that is
where its device id and radio id come from, and two processes sharing one are
one console twice.

A file not rewritten for two seconds is not heard, so a process stopped with
`kill -KILL` (or `-STOP`) goes quiet the way a console carried out of range
does, and the other one's waiting card comes up on the same clocks a real pair
would show. What it cannot show is the air itself: there are no missed scan
windows, no collisions and no range, so a game that works through the loopback
has proved its sessions, turns and acks, not its tolerance of a lossy medium.
That still needs two real radios. It adds no outbound flow: the folder is
local and only processes on this machine can read it.

## The light ring

The host board profile declares three virtual RGB pins, so the firmware's
own LED code drives `src/HostLed.cpp` unchanged. On the RG40XXV that is the
ring around each stick, behind an MCU on `/dev/ttyS5`; the protocol comes
from muOS's `script/device/rgb.sh`. When the firmware has a colour lit, the
ring shows it: green for right, red for wrong, the saver's rally colours.
Otherwise it shows a rainbow, as the hardware does out of the box. It is
dark when the player switches the LED off in Settings, and while the screen
sleeps. `BRAINO_LED_RAINBOW="brightness,speed"` tunes the rainbow. The
launcher sets muOS's LED mode to "external", so muOS keeps its hands off,
low-battery red included. `BRAINO_WIFI_IFACE` names the interface
outright, for a device with two radios.

The ring is also a battery gauge (`src/HostRingGauge.h`), up for as long as
the charger is in and for ten seconds after it comes out or a stick is pushed,
screen off included. How far
round it is lit is the percentage, in three bands like a battery icon's bars:
two LEDs of red, three of orange, three of green, each at full strength. It was
a gradient first, and the orange-to-green blend left the LEDs between at half
of each, an olive that read as the ring having stopped; brightened, it gave
yellow and lime, which still looked wrong on the ring.
With the charger in, the ring breathes twice in the percentage's colour first.
Then the charged part holds still and one light steps across the part yet to
charge, an LED every 300ms in its own colour, from the charged edge to the end
and round again. It used to flash that part as one block, which read as an
alarm rather than as filling. Pulling the charger
opens with a mood instead: red pulses below 50%, deliberately under three a
second because it is saturated red, one slow orange breath from 50%, and a
green light running round the ring at 100%. Pushing a stick
needs more than half its travel, once per push, because a stick drifts. With
the screen on only the right stick asks, since the left is the cursor; on a
console with one stick, such as the RG40XX V, it asks only while the screen
sleeps. Without
the charger, a colour the firmware has lit comes before the gauge when the
screen is on. With it the gauge comes first, the saver's colours and the green
and red for answers included, because from here they all look the same. The LED
switch in Settings turns the gauge off too. Plugged in is read from the charger
supply's `online`, not the battery's `status`, which has said Full at 4067 mV.

## Sleep turns the lamp off

On a board, sleep drives the backlight PWM to zero. Here the PWM is only a
brightness multiplier on the window, so a sleeping Braino used to draw black
frames under a fully lit backlight, which is the largest drain on a handheld.
`src/HostScreenPower.cpp` now follows the panel shim's Sleep In and Sleep Out
and switches the real lamp: `/dev/disp`'s backlight ioctls on the H700, or
`/sys/class/backlight` elsewhere. The log names which one it found (`[display]
host: backlight through ...`). While asleep the window presents one black
frame and then nothing until it wakes.

Any button wakes it, and does nothing else: the press becomes a 200ms BOOT
press, which `View::Asleep` takes as it takes a touch, and nothing reaches the
screen underneath. The stick does not wake it, because a stick drifts. A run
that dies with the lamp off leaves `<data dir>/backlight-off` holding the level
to return to, and the next start restores it. Fatal signals restore it on the
way out, and SIGTERM and SIGINT go through SDL's quit, which restores it too.
The module is built only with `BRAINO_HOST_SCREEN_POWER` (cross-compiled builds
by default), so a desktop build never touches the computer's own backlight.

## The power button turns the console off

Braino does not read the power button: SDL's gamepad layer does not report it,
and muOS's `muhotkey` owns it. By default muOS answers with its own sleep
(`suspend.sh`), which stops the network underneath Braino without telling it.
So `muos/Braino.sh` sets `settings/power/shutdown` to 2, muOS's "shut down at
once", and stops its restart loop when it sees muOS shutting down. Maintenance
mode gets muOS's default of 600 back. `reviveRadio()` in `src/HostWifiOs.cpp`
restarts the radio if anything else stops it, so a scan cannot come back empty
without saying why (`[wifi] host: scan found N`).

## Where the battery went

`src/HostPowerProbe.cpp` is this platform's `PowerProbe` (`src/hal/CLAUDE.md`
has the design). It reads /proc and /sys, so it runs on any Linux and reports
less where a file is missing. Two things only a handheld can answer:

- **Current.** `current_now` on the battery supply says what a change costs in
  seconds. The unit and the sign vary by PMIC driver: anything at or above 20000
  is taken as microamps, the direction comes from the battery's `status`, and
  the first raw value is logged as `[power] host: current_now reads ...` so a
  wrong guess shows up. **The RG40XXV's axp2202 has no `current_now`**, and its
  `charge_counter` is only the percentage times the capacity, so it is no help
  either. What it does have is `time_to_empty_now`, which the gauge can only
  compute from a current it keeps to itself; the `[drain]` line turns that
  back into `gauge_ma` off the charger. Trust it as the gauge's opinion, not
  as a measurement.
- **What else is running.** The three busiest processes, because a handheld runs
  other people's software beside the firmware, and a daemon eating a core looks
  exactly like a battery defect.

**The firmware's brightness slider does not reach the real lamp here.** It only
multiplies the picture (`HostPlatform::setBacklight()`), so the probe reports the
lamp itself through `HostScreenPower::lampPercent()`, and the ledger bands on
that rather than on the setting. The ledger's row names therefore say what the
lamp is really doing.

The `[power]` lines go to `braino.log` on the card, synced every five minutes,
because a console is switched off by pulling power. That log is what survives a
flat battery. The card's log is replaced on the next start and kept once as
`braino.prev.log`, so read it before starting twice.

The `[drain]` lines are the finer half, for while the drain is still being
chased. Once at start, every power_supply value (serial numbers left out), the
sleep states the kernel offers, the cores' idle states, the GPU's clocks, the
thermal zones and what sits on each I2C bus. Then once a minute: interrupts and
context switches per second and the four busiest interrupts, Braino's own
wakeups by thread (so every thread is named: FreeRTOS tasks carry the
firmware's names, plus `led-ring` and `ble-hci`), each core idle state's share
of the minute, whether the audio device is running and how often it was
opened, frames sent to the screen, Wi-Fi packets and power saving, the speaker
amplifier's `spk_state`, and every temperature.

Two of those answer questions the first nights raised. **The GPU's clock is
not its power**: `gpu_mhz=360` asleep is the floor of `simple_ondemand`'s
range, not a load, so each devfreq device also reports its runtime power state
and the share of the minute it was active (`gpu_pm=suspended,0%`). **Wi-Fi
packets are split by what they are** (`src/HostNetTraffic.cpp`): broadcast or
addressed (`wifi_rx=bcast:..,ucast:..,arp_req:..`), and what the protocols
made of them (`net_in=` and `net_out=`, from `/proc/net/snmp` and `snmp6`,
which count loopback too, so `lo=` is given beside them). Every ten minutes a
`[drain] sockets:` line names each process holding a network socket, with its
protocol and local port (`lo` for loopback only, `L` for listening). Braino's
own requests are a few a day, so anything else on that line is the platform's.
Counts, ports and process names only: no address is read into any of it.

## What the handheld does not keep running

The first measured night lost 11-12% an hour asleep with the lamp off. The
processor was being woken over four thousand times a second, and these were
Braino's part of it. Each is a rule now:

- **A frame is sent only when it differs from the last.** `TFT_eSPI::plot()`,
  the one place a pixel is written, moves `frameGeneration()`, and `present()`
  compares that plus the lamp, the selector and the cursor against what was
  last shown. Anything new that writes `frame_` directly must move the
  generation too, or the window keeps the old picture. A window event or the
  splash forces the next frame.
- **`delay()` services the window once a frame, not every 4ms**, and with the
  panel asleep sleeps the whole wait. The loop reads input once a frame anyway,
  so nothing is slower; a long `delay()` with the screen on still services
  every 20ms.
- **The audio device is the amplifier.** `setAmp(false)`, which the firmware
  calls two seconds after the last sound, closes it (on a thread of its own,
  because SDL waits out the last buffer), and the next write reopens it. An
  open device kept the codec, its transfers and the speaker amplifier running
  from boot whether or not anything sounded. The cost is a few milliseconds on
  the first sound after a pause. **Only `HostI2s` closes it, the exit
  included**: `SDL_Quit()` closes any device still open without knowing about
  that thread, and two closes at once hung the program, so
  `HostPlatform::shutdown()` calls `HostI2s::shutdown()` first
  (`test/host/host_i2s_exit_test.cpp`).
- **Wi-Fi power saving goes back on once joined.** It stays off for the join,
  because on these SDIO Realtek parts it drops handshakes and DHCP replies.
  If the address is ever lost hours in, a DHCP renewal under power saving is
  the first suspect.
- **The light ring's thread wakes four times a second, not thirty, while the
  screen sleeps and nothing is on the ring.** A charger or a stick still
  lights it within a quarter of a second.
- **The power chip is read at most once a second** (`HostBattery`'s
  snapshot). Each read of an axp2202 file is a round of I2C on its bus,
  `twi5`, which the log showed at about 430 interrupts a second, and the
  firmware's battery task alone asked eight times in a row every two
  seconds. A gauge that moves a percent every few minutes gives the same
  answer a second later.
- **The firmware's audio task sleeps until a sound is armed** once the
  amplifier's tail has run out, instead of waking every 25ms
  (`src/hal/BoardAudio.cpp`). That was forty wakeups a second for a silent
  console; a board with no amplifier switch keeps the old timeout.

A 3.6-hour run after those still read about 290 mA asleep from the gauge, and
Braino's own part had become about 85 wakeups a second of 5,450. The rest was
the platform, so sleep now switches two more things off
(`src/HostSleep.cpp`), after the lamp and back before it:

- **Wi-Fi.** `HostWifiOs::sleepRadio()` disconnects and takes the interface
  down; waking brings it up, rejoins with power saving off as at start, asks
  for an address if DHCP does not, and puts power saving back. About twelve
  seconds. While it is down the link poller stops spawning `wpa_cli` and a
  join the firmware asks for is dropped, with a line in the log, because
  waking rejoins anyway. While the radio is the console's own network there
  is nothing to take down, and nothing is asleep (see "Phones" above).
- **Three of the four cores**, offline through sysfs.

Either can be switched off for a measurement (`BRAINO_SLEEP_WIFI=0`,
`BRAINO_SLEEP_CORES=0`), and the log's `[sleep]` line says which are on.

**The display output stays on, and must**, unless `BRAINO_SLEEP_LCD=1` asks
for the experiment. It was the third saver -- `lcd0 disable` through the
display driver's debug interface, as muOS's own `LCD_DISABLE` does, a second
after the lamp -- and the first night of it ended with the console waking
mirrored left to right and every colour inverted. Re-enabling powers the panel
up without the setup the bootloader gave it, and only a reboot restores that.
muOS ships the toggle off (`settings/advanced/disp_suspend` = 0) and its
brightness script says why: it "causes display panel issues". Nor did it buy
anything: that night the gauge read 263-277 mA asleep with all three savers on,
against 264-270 mA the afternoon before with none -- Wi-Fi's 440 packets a
minute gone, interrupts down a third, and the current where it was. What is
left asleep is an awake H700 itself, which only Deep sleep below takes away.

**A run that ends asleep must not leave them off**: the
restart would come up to a black screen on one core with no network. Each
writes a marker in `/run/braino` (emptied at boot) before switching off, and
the next start (`HostSleep::recover()`, and `HostWifiOs`'s start for the
radio) puts back whatever a marker names. `hostExit()` wakes them first anyway.

## Deep sleep: suspend to RAM

The firmware owns the setting and the timing (`SystemSuspend.h`,
`BrainoApp::tickDeepSleep()`): with Deep sleep on in Settings -> Power, 15
minutes asleep asks the platform to suspend. `src/HostSuspend.cpp` is the
platform: on a handheld build with `mem` in `/sys/power/state` it stops the
beacon and the scan, stamps `/run/braino/resumed`, syncs, writes `mem`, and
when that write returns -- the power button pressed -- stamps the file again,
restarts the radio as it was and hands back to the firmware, which wakes the
panel to the lock screen. It declines on the charger, and the runtime asks
again a minute later. A desktop build never suspends the computer;
`BRAINO_FAKE_SUSPEND=1` makes a test build pretend for three seconds, which is how
the flow is tested on a PC, and `BRAINO_SUSPEND=0` turns it off on a handheld.

**The press that wakes it must not also turn it off.** Braino writes
`/run/braino/resumed` on every wake for exactly this. Under muOS the image's
`/opt/braino/hotkeys.sh` turns the console off on the power key, muhotkey
hears the press that ended the suspend, and that script (not in this tree)
ignores the power key within five seconds of the stamp. The Braino-only
image in `rg40xxv/` has no such script: acpid maps the power key to
`board/overlay/etc/acpi/power`, which is `exec poweroff` and reads no stamp.
Whether the waking press reaches acpid there has not been measured; until it
has, that handler is where the same five-second guard belongs.

## Walking every screen with a remote

`tools/walk_test.py` is the regression test for a console with no touch panel.
It starts this program at 1280x720, joins its remote page as a phone does and
presses real keys through the first-time setup, every game, every system
screen, the PIN pads, the lock screen and the group games, as Guest, as a
player and as the administrator. In the first-time setup each step's buttons
are read as well: a step that can be passed by shows Skip beside its Next, the
PIN shows no Skip (`SETUP_ASKS`, `SETUP_MUST` and `SETUP_TELLS`, by the numbers
in `SetupFlow.h`: a new step goes in one of them or the walk fails), and Next
cannot be pressed on Wi-Fi with no network, nor on the naming with no console
named (`SETUP_WAITS`). A second `braino` runs beside it for that, on a 320x240
panel held upright. Its own setup's four buttons are each pressed just inside
their edges, a dimmed Next too, and it is left by Leave setup. Both ways of
playing Mix Bag are then played on it to their end. Then the first
one's setup hears it, over a `BRAINO_BLE_LOOPBACK` folder of the run's own,
names it on Nearby's screen and comes back with Home. Set up again
is walked too, and gives a player *Scores and other apps*, which must bring
no game from the card. On each screen every control must be
reachable from every other with the arrows, the header must offer what that
player has, and Back and Home must lead out. Three phones then play each
group game to its scores while the remote's arrows are pressed. **Run it before handing anybody
an image**, on a test build with the sanitizers on (the test hooks are how it
knows the pairing code it types):

```bash
cmake -S host -B build/walk -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBRAINO_TEST_HOOKS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"
cmake --build build/walk --target braino -j
python3 tools/walk_test.py build/walk/braino --shots out/
```

The walk is in sections (`--only guest`, and so on; `SECTIONS`), each from a
new console and each complete by itself, and `--games chess,ludo` opens those
games' tiles alone. `python3 tools/pc_tests.py build/walk/braino` runs every
section and every other test of the PC build side by side, as CI does.

`--pose landscape` gives the program a motion sensor (`BRAINO_POSE`), so every
header must also offer the rotation lock, and pressing it must turn Auto off
and on again (read back with the console's `get auto_rotate`).

`--apps <folder>` walks a build with card games on (`-DBRAINO_CARD_GAMES=ON`,
as every Linux card image is built) with those games in its apps folder --
one folder a game, `game.txt` and `game.wasm`, as on a card. The walk fails
unless the administrator's launcher offers and opens each, and unless
Guest's and the player's do not, since nobody gave it to them. CI's
`walk-cards` job does exactly this with `wasm/tapsquare/`:

```bash
cmake -S host -B build/cards -DCMAKE_BUILD_TYPE=Debug -DBRAINO_CARD_GAMES=ON -DBRAINO_TEST_HOOKS=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build/cards -j
sh wasm/tapsquare/build.sh            # clang and wasm-ld
mkdir -p out/apps/tapsquare
cp wasm/tapsquare/game.txt out/apps/tapsquare/
cp wasm/tapsquare/tapsquare.wasm out/apps/tapsquare/game.wasm
python3 tools/walk_test.py build/cards/braino --apps out/apps
```

**Opening a tile is not playing it.** `Walk.app()` opens every tile the
launcher offers and presses OK once; what each game or app does after that
is its own play, a function under `@plays("<id>", "keys")` or
`@plays("<id>", "touch")` near the top of the script, run once the app is
open. A play by keys presses through `Console.press()`; a play by touch puts
a finger on the phone's touch pad, `Console.touch(x, y)`, with x and y the
share of the television's width and height -- the page's `t d` and `t u`,
which reach the firmware as a touch at that point. Every game and app needs
both (root `CLAUDE.md`, "Adding a game or an app", step 16), and
`tools/check_game_tests.py` reads the `@plays` lines to say which do: the
ones from before the rule are `tools/game_tests_baseline.json`, which may
only shrink.

It reads the screen from `BRAINO_WALK_LOG=1`: one line of JSON whenever the
screen, its controls or the selected one changes.

**The tests know nothing of the remote page or of this program.** They ask a
`Driver` (`tools/driver.py`) to press, touch, read the screen, take a picture
and send the cable's console a line; `tools/driver_pc.py`'s `Console` is the
driver for this build, and another platform has its own
(`docs/TESTING-A-PLATFORM.md`). So a test never opens a socket, reads a
signal's file or asks for `proc`. Each test is a part, with
`@part(covers="app:settings", needs="keys controls")` above it, and runs
through the walk's runner, `do(walk.settings)`, never by being called: the
runner leaves out what the platform cannot do, says so with the reason, and
prints how long each part took. `python tools/check_walk_parts.py` holds all
of it and needs no build.

**The walk takes none of the shell's `BRAINO_` variables**, so what it can
vary is an option: `--panel`, `--pose`, `--language`, `--apps`, and `--fit`
for `BRAINO_TEXT=board` with `BRAINO_FIT_LOG=1`, whose lines `--program-log`
keeps. It walks with no console profile. **`tools/walk_consoles_test.py`
starts the consoles that lack something**, on the walk's own `Console` and
`Walk`: the Raspberry Pi Zero 2 W's profile, with Portrait and a half turn
already in its `nvs.txt`, the RG40XX V's on a 640x480 panel (no emulator has
that machine, so this is its test), and, with `--apps`, the Meta Portal+'s. It reads
what the setup, the tour, Settings, the launcher, a player's list and About
say, and fails on an orientation or a card's games where there are none --
and, on a start with no profile, on not finding them where there are. A
console that lacks something new is checked there. So is one in use that has
just been given this program: asked nothing, and as loud and as bright as it
was, where every other start begins at medium. And so is a computer that is
on Wi-Fi through its own system with no network chosen in Braino, over the
radio `phone_guard_test.py` pretends: the setup's Wi-Fi step says Connected
and Next goes on. The walk itself has no radio (`BRAINO_WIFI_IFACE=no-radio`),
so the Wi-Fi of the computer it runs on is nothing to it. It also holds the
walk's own start to its word with a stand-in program: one that dies is
reported at once, and a port that was taken is changed.

```bash
python3 tools/walk_consoles_test.py build/walk/braino
python3 tools/walk_consoles_test.py build/cards/braino --apps out/apps
```

**Several walks can run at once, and on a busy machine; the walk owns
everything it uses.** It used to serve the remote page on a fixed port,
18080, and that is how an unchanged commit failed: when the port is taken
the program falls back to 8080 (`HostPhones::listen()`), while the walk
went on joining 18080, so two walks -- or a walk and anybody's own
`braino` -- pressed each other's keys. Now each run asks the system for a
free port, waits for the program's own `[phones] serving ... on port N`
line and starts again on another if N is not the one it asked for; it
gives the program a data folder of its own, and passes on none of the
shell's `BRAINO_` variables (a shared `BRAINO_BLE_LOOPBACK` would put two
walks in one room). `--port` still names one, and then a taken port is an
error rather than a fallback.

**Nothing in it waits a fixed time for the program.** A key is read twice
over before the firmware acts on it: `HostPlatform::service()` takes every
phone message that has arrived and sets what is held, and
`BrainoApp::loop()` reads what is held once, at its top. `service()` also
runs inside the firmware's `delay()`, several times in a slow frame, so a
press and its release a fixed 70ms apart could both land inside one
firmware loop: the host saw the key, the firmware saw nothing, and on a
loaded machine OK on a tile opened no game. So the walk holds every key
until both have read it: `Remote.sync()` sends a hello, which `service()`
answers in order, and `Console.turn()` asks the serial console `get sound`
twice, which the firmware answers from its loop, one command a turn -- the
second answer comes from a loop that began with the key already down.
Then up, and the same again. An arrow is the host's alone (it moves the
selector in `HostInput::stepFocus()`, which takes each press once as it
went down, held or not by the time it looks), so once the host has read it
held it stays down 70ms and no longer: held for two firmware loops on a
busy machine, it could repeat and the selector jump two controls, and the
70ms can still be 350 when the walk itself is not run for a moment; so the
walk's `go()` works its way out again after every arrow
and presses until it arrives, takes a selector that stayed put or went on
past the next control the same way as the host's doing, and fails only on
one that went anywhere else. No other step walks a path by hand. A
pause for the screen to settle is counted in those turns as well as in
seconds (a walk line is printed before the loop that answers, so a screen
drawn in one turn has been read by the next), and every wait for a
screen is a wait on what the program says is on it, with a limit
that only a frame of a second or more would reach. Keep it that way when
the walk grows: a new step that sleeps instead of waiting passes on a
quiet machine and fails on the release runner.

**A press the host makes up is held in frames, not milliseconds**
(`src/HostFrameTaps.h`, pure, tested by
`test/host/host_frame_taps_test.cpp`; issues 51 and 85). Back, Tab, Prev and
Next become a tap on the screen's own control,
and Back where a screen has none, or Home, a BOOT press. Each used to last
100ms by the clock (`tapAt()`), however long the key was held, so a
firmware loop longer than that went past it whole and the key was lost --
under the sanitizers on a busy machine, a Settings slider (as it was then)
that did not move and a Back that did nothing. `HostMain.cpp` now calls
`HostInput::frameBegins()` before every `loop()`; a tap goes down as a
frame begins and comes up only once that whole frame has seen it and
100ms have passed, and the next waits for a whole frame up and 60ms, so
on a quick machine nothing changed and on a slow one it is a frame each.
Taps queue rather than cut each other short. A press of A or Home goes down
for at least that one frame and stays down while it is held. An arrow is
remembered as it goes down, so it is one step even when its release is
read in the same service; `stepCursor()` no longer skips a step that comes
in the same millisecond as the last or more than 250ms after it (it only
moves the crosshair less); and a held arrow repeats only once two frames
have begun since its last step, so a slow frame cannot turn one press
into two. **Only a press steps the selector**: with two arrows down at once,
as a thumb rolling from Up to Right has them, letting one go leaves the
other held and starts its repeat time, never a step -- its own press has
been stepped already. **OK and the arrows keep their order**: OK lands on
what the selector is on, so an arrow pressed after it waits until a whole
frame has seen it, a held arrow does not repeat while an OK waits to be
seen, and OK pressed after arrows waits for each to step. **Taps, Home and
OK go down one at a time, in the order they were pressed** (`pressOrder` in
`HostInput.cpp`): two down in one frame are one touch to the firmware, and
the second was lost. An OK still held does not hold up the others.
`test/host/host_input_keys_test.cpp` runs the real `HostInput.cpp` over a
stand-in panel with frames of 5, 20 and 400ms and holds all of this, so a
new key goes through a queue here and gets a case there. The press that wakes a sleeping panel is the one that still
merges with another inside it, on purpose: three buttons pressed in the
dark must wake it, not wake it and go Home.

**So is what a phone types, answers or touches** (`src/HostPhonesPress.cpp`,
tested by `test/host/phone_press_test.cpp` over the real files). A typed key
used to be down for 150ms and up for 120 by the clock, so on a console whose
frames were longer two letters were one press and a PIN or a name came out
short, and a quick tap on the touch pad or a group's answer could fall
between two frames and be nothing at all. Three rules hold it:
- **A typed key is looked for as the last one is over**, on the keyboard as it
  is drawn then: a page key, or Shift going back after a letter, has moved
  what the next one is pressed on.
- **A finger on the touch pad is seen where it landed and where it was last
  before it lifted**, a frame at least for each, however quickly the phone
  sent them, and taps queue (`HostFrameTaps::Finger`). In between it is
  wherever it is now. A finger called off -- a PIN pad opened under it, its
  press was refused, or a key of the console's was pressed -- is nothing
  until it lands again.
- **One press at a time, and the console's keys come first.** What phones
  sent waits while a key of the console's or the remote's is down or waiting;
  that key waits only for the one press of a phone's that is down already,
  and a finger resting on the pad is let go for it.

`BRAINO_SLOW_FRAME_MS=<ms>` makes every frame that much slower, between the
host's last look at the keys and the firmware's read of the touch -- the
worst place for a press -- in a build configured with
`-DBRAINO_TEST_HOOKS=ON` and in no other (`host/CMakeLists.txt`): no image
is built with it. It is how this was shown: with every frame 300ms slower
and the sanitizers on, a remote pressing Next and Prev four times each on
the launcher, then Tab eight times and (as Settings was then) a slider's
arrows eight times in Settings, lost every one of those presses before the change, and Back on
the administrator's PIN pad as well. After it, none was lost, and neither
was any of four presses of Back on Settings' new-PIN pad.

A phone's play keeps the console awake (issue 50; see "Playing from a
phone is using the console" above), so the eight group games no longer
bring the saver over themselves however long they take. Should the
console still go idle mid-walk, the walk says so once, as "the console
went idle on its own", and unlocks (`unlock()`, from `home()`), so the
screens after it are still walked rather than each failing behind the
lock screen.

## Seeing a screen without anyone at the window

Environment variables, all off by default. **Configure with
`-DBRAINO_TEST_HOOKS=ON`**: `BRAINO_SEED`, `BRAINO_SHOTS`, `BRAINO_TAPS`,
`BRAINO_FIT_LOG` and `BRAINO_HOST_COMMANDS` are read in a test build alone
(issues 57 and 69), and any other build ignores them without a word.

- `BRAINO_POSE=landscape|landscape-180|portrait|portrait-180` gives the
  desktop build a device pose (`src/hal/DevicePose.h`; `src/HostDevicePose.cpp`),
  as a device with a motion sensor would report: Settings then offers Auto,
  and with Auto chosen -- the default -- the layout follows the pose. Unset,
  there is no sensor, as on every board. A schedule turns the device mid-run,
  each pose from the millisecond after its `@`:
  `BRAINO_POSE=landscape,portrait@9000` -- how a game is checked to redraw the
  same round the other way up. The Portal's build reads a real
  accelerometer instead (`android/src/HostDevicePoseAndroid.cpp`). Wherever
  there is a pose, the header ends in the rotation lock, which is Auto
  turned off and on (see the root `CLAUDE.md`).
- `BRAINO_SEED=<n>` seeds the host's random numbers, so every run deals the
  same games and the group games ask the same questions: two builds'
  `BRAINO_SHOTS` of a game can then be compared pixel for pixel, and
  `tools/gen_tv_screens.py` retakes the same pictures. Unset, the OS seeds
  it. Every generator whose draws decide what a run shows starts from
  `HostSeed::of()` (`src/HostSeed.h`), each on a stream of its own -- the
  firmware's `random()` on 0, which is the seed itself as it always was, the
  group games' on 1 -- so one cannot move the other's draws. The group
  games' had its own OS seed until issue 55, and their questions changed
  with the seed set; `test/host/party_stage_test.cpp` asks every group game
  its first question on one seed twice and on another. The phones' pairing code, keys and join tokens never
  take the seed: they must not be guessable. Only a test build
  (`-DBRAINO_TEST_HOOKS=ON`) reads it: the same numbers make the device id.
- `BRAINO_SHOTS="2500,5000"` saves the panel frame, at its real resolution,
  as `<data dir>/shot-<ms>.bmp` (ms zero-padded to six digits, `shot-002500.bmp`) at those milliseconds after start. F12 saves one
  on demand.
- `BRAINO_TAPS="3000:237,223;4500:80,125,200"` presses the panel at frame
  coordinates `x,y` -- logical pixels, the panel over the UI scale, so a
  script written for 320x240 works at 640x480 too -- at that time, for 120 ms or the given hold. `4000:next`
  and `4000:prev` press the page keys instead, and `4000:down,3000`,
  `4000:up`, `4000:left` and `4000:right` hold the d-pad (for 1000 ms unless a
  hold is given), `4000:a` holds A, and `4000:menu`, `4000:mute` and
  `4000:lock` press M, L2 and R2, and `4000:back` and `4000:home` a remote's
  Back and Home. `4000:250,120>100,120,120` drags a finger from one point to
  the other over the hold and lifts it: a swipe.

- `BRAINO_TEXT=board` draws all text as an ESP32 board does: the panel's own
  bitmap fonts, and the bitmaps in `host/src/HostLangGlyphs.cpp` for the
  letters they lack (the same letters as the boards' `src/ui/LangGlyphs.cpp`,
  plus the few the games add). With `BRAINO_PANEL=320x240` a translation is
  seen exactly as it is on the 2.8-inch board.
- **This build carries every game's translations, the boards only the system
  screens'.** It compiles `host/src/HostLangStrings.cpp` and
  `HostLangGlyphs.cpp` in place of `src/ui/LangStrings.cpp` and
  `LangGlyphs.cpp`; `tools/gen_lang.py` writes both sets from `lang/*.po`.
  A game seen translated here is English on a board.
- `BRAINO_FIT_LOG=1` logs, as `[fit] ...`, every text that does not fit where
  it is drawn: cut short, past the panel's edge, wider than its button,
  over other words, under something drawn after it (a button, or the ground
  of the next line -- a Hindi line too close to the one above it), or across
  an outline drawn before it (`src/HostFit.h`). Use it with
  `BRAINO_TEXT=board`. `tools/about_fit_test.py` reads it to turn every
  About page in all six languages at 320x240 and 480x320, to the last one
  -- the log also says each page counter drawn, `[fit] counter 3/19` -- as
  three kinds of console, and fails on any of those but the first: About is the screen it was written for, after a
  Hindi page ran onto Prev and Next (issue 58). With the typeface a line is
  as tall as its ink, Hindi's marks counted: `tools/quiz_fit_test.py` plays
  every quiz that keeps a level so, with a tablet's text
  (`BRAINO_TYPE_ZOOM=tablet`), and fails when something is drawn over a line
  of words (issue 436). A cover is said when the frame is over, so words
  cleared and written again are none, and what was said is forgotten at
  `@open`, so one game's cover never hides the next one's
  (`test/host/fit_log_test.cpp`).
- `BRAINO_ANSWER_AS=board` makes About's words an ESP32 board's -- the Wi-Fi
  password readable in flash, a card game stopping the Wi-Fi -- and
  `=keyless` those of a device with no key to seal the password with
  (`src/HostAnswerAs.h`). They change what is said and nothing that is done,
  in a test build (`-DBRAINO_TEST_HOOKS=ON`) alone; `about_fit_test.py`
  uses both, because no other machine turns those pages for a test.

- `BRAINO_WORDS_LOG=1` logs every text drawn, as `[words] ...`
  (`src/HostFit.h`), so a script can check what a screen says;
  `tools/walk_consoles_test.py` reads it. Only a test build
  (`-DBRAINO_TEST_HOOKS=ON`) has it, because what somebody types is drawn too.
- `BRAINO_HOST_COMMANDS=1` takes the guesswork out of the times above, for
  a program driving the window (`tools/game_maker/` is the one that does,
  with card games on). A
  line on standard input that starts with `@` is the host's and never
  reaches the serial console; every other line still does, so the two
  interleave in order -- `unlock 0000`, `set theme Ocean`, `@shot ocean`
  photographs after the theme changed, whatever the machine's speed.
  `@open <game-id>` opens an app through the runtime's public `openApp()`,
  as its tile would (splash, then `begin()`), and only between two frames
  -- it answers a frame after it was asked, so nothing said to the console on
  the next line is taken before the game is open --
  (`HostMain.cpp`), never from inside `delay()`. In a build with card games
  the id may be a game from the apps folder, which is looked at there and
  then. It answers `ok`, `dimmed` when this console does not play the game
  (the tile then opens the Compatibility screen, as on a console), or
  `unknown`; `@shot <name>` saves
  `<data dir>/<name>.bmp`; `@tap <x> <y> [ms]` presses at frame (logical)
  pixels; `@key <name> [ms]` holds a key from now through `BRAINO_TAPS`'s
  own key table (`up`, `down`, `left`, `right`, `a` -- the d-pad and A as
  a pad's -- and the page, menu, mute, lock, back and home keys), which is
  how the game maker plays a game on a console with keys; `@stops` prints the controls the d-pad would stop on, in the same
  pixels; `@quit` leaves. Each answers one `[host] @<command>` line
  (`src/HostCommands.h`). Off, standard input is exactly the console it was.

Together they walk to a screen and photograph it. These are pictures of the
firmware's own drawing, so **unlike `tools/gen_screens.py` they do show
clipping, partial-repaint mistakes and overdraw**. They are not a substitute
for the panel: colours are exact RGB565 rather than what a given glass makes
of them, and nothing here models SPI time.

## The boot splash

`braino --splash <file.bmp> [width height [progress [glow]]]` writes the picture a
handheld shows from power-on until Braino's first screen, then exits without
opening a window. `src/HostSplash.cpp` draws it, and it is the one thing the
host draws itself rather than through the firmware's frame, which is the
panel's own resolution too. The mark is vector artwork and gets every pixel:
`tools/braino-badge.svg` is compiled into the binary (`cmake/EmbedMark.cmake`)
and rasterised with 4x4 supersampling by a port of
`tools/gen_logo_mask.py`'s rasteriser, the one that makes the device's
bitmaps, so the two cannot disagree about the shape. Under it goes a glow,
which is the mark's own coverage blurred and added in the theme's accent.
Below sit a thin loading bar with its percentage, and `BRAINO_COPYRIGHT`. The
colours are the Dark theme's and the text is TFT_eSPI's font 2 at native
size. It is always Dark, so a console set to another theme shows a dark
splash for the moment before its first screen.

On a handheld the launcher sets `BRAINO_BOOT_SPLASH=1`, and Braino shows the
same picture across the window before its first screen (`runBootPhase()`).
The glow breathes there, between 35% and 115% of the static logo's
strength, once every 1.6 s: slow enough to read as light rather than
flicker. It starts at exactly the static logo's strength, so taking over from
the logo the OS showed has no step in it. **What the bar measures, honestly:**
Braino starts near the end of the boot, so the bar opens at the share of a
boot already gone. That is `/proc/uptime` against how long the previous boot
took to reach this point, which is written to `<data dir>/boot-seconds` each
time, and only when uptime says this really was a boot. It then fills over
about two seconds and reads 100% only when the first screen is next. The
opening number is an estimate; the 100% is not.

## The Anbernic RG40XXV as nothing but Braino (`rg40xxv/`)

`rg40xxv/` builds a microSD image on which the console is Braino and nothing
else: mainline Linux 7.2 with ROCKNIX's H700 patches, U-Boot and TF-A from
source, a busybox system built into the kernel, and this program. Its
`README.md` covers the build, the card and the licences. What it asks of the
code in `host/`:

- **`BRAINO_HOST_DRM` is the screen.** The image has no GPU driver and no
  window system, so `src/HostDrm.cpp` opens the kernel's DRM card, makes two
  dumb XRGB8888 buffers at the panel's mode and flips them on vertical blank,
  with raw ioctls rather than libdrm. `HostPlatform` then initialises SDL
  without video (gamepad, events and sound only) and `present()` converts the
  RGB565 frame -- each of the two buffers only the rows that changed since
  it was last shown and the pixels the last ring left in it
  (`HostDirtyRows.h`), because converting the whole 1280x720 frame for a
  selector move was most of a frame on the Pi Zero W's one core; the
  splash, an output change and the join card still convert it all --
  dims it by the emulated backlight, scales it by a whole number
  -- 1 on the panel, whose mode is the frame's size -- and draws the cursor
  and selector over it in frame pixels, as the SDL renderer does at its
  logical size. It still presents only when something
  changed, and `presentImage()` (the splash) clears that so the next frame is
  drawn. **HDMI wins whenever a television is connected that can hold the
  panel's frame**: `outputChanged()` reads the kernel's hotplug uevents from
  a netlink socket (no udev), moves the picture to the TV on fresh buffers
  and turns the panel's CRTC off, and back again when it is unplugged;
  `present()` re-centres and redraws whole when it says so. Instead of the
  panel, not beside it: the room watches the TV, and the console is the
  controller. Four rules hold it:
  - **The layout never moves.** The firmware is laid out on the panel's mode
    for the run, and the TV shows that frame at a whole scale (2x at 1080p).
  - **The TV's mode is `HostTvMode::pick()`'s**: its preferred mode up to
    1920x1080, else the largest progressive one under that, and none smaller
    than the panel (`test/host/tv_mode_test.cpp`). Dumb buffers are
    contiguous memory; the image's boot line reserves 64 MB (`cma=64M`) for
    two at 1080p beside the kernel's own, and a 4K pair would not fit.
  - **The panel's lamp follows the picture.** `HostScreenPower::setPanelShown()`
    keeps it off while the TV has the picture, awake or asleep, and lights it
    when the picture comes back; otherwise waking from sleep relit a panel
    with no CRTC behind it.
  - **Sleep turns off whichever output is showing** (`setPower()`), and a TV
    unplugged meanwhile makes the wake-up's mode set fail, which marks a
    recheck so the next frame moves to the panel without waiting for an
    event.
  There is no HDMI sound: the H700's audio hub has no mainline driver
  (`rg40xxv/README.md`). The option is off by default: the PC build is
  untouched.
- **Headphones take the sound from the speaker, and `host/` never knows.**
  The kernel reads the jack (`hp-det-gpios`, a `Headphone Jack` control and
  an input switch); the image's `acpid` runs
  `board/overlay/usr/bin/braino-headphones`, which switches the codec's
  `Speaker` pin, and `S40keys` syncs it at boot. Braino's sound path is
  unchanged on every platform, and its volume and Mute act before the codec,
  so both outputs behave alike.
- **The light ring is found, not assumed.** Under Anbernic's kernel the MCU
  is `/dev/ttyS5` behind the PMIC's `mcu_pwr`; under mainline it is whichever
  `ttyS` is UART5 (`5001400.serial`, or `5001400.serial:0.0` now the serial
  core names a port device of its own -- `ttyS2` on the RG40XX V under 7.2),
  behind the GPIO the device tree calls `rgb:kbd_backlight`. `BRAINO_LED_TTY`
  overrides the search, and every way it can fail is logged.
- **The kernel has no IPv6.** `board/linux.fragment` compiles it out. That was
  chosen over the two runtime answers. A sysctl (`disable_ipv6`, or
  `addr_gen_mode=3` with `use_tempaddr=2`) has to land before the radio comes
  up, and the radio comes up in two places in `HostWifiOs.cpp` and once more
  in udhcpc's own script, none of them an init script; the image also removes
  `S02sysctl`. Stable-privacy addresses still leave a second address family to
  reason about (link-local, router solicitations, a per-boot secret on a
  system that runs from RAM) for requests a board makes over IPv4 anyway.
  Absent code needs no ordering. `board/post-build.sh` reads the `.config` of
  the kernel that was really built and fails the image if `CONFIG_IPV6` is in
  it, so a kernel configured before the fragment changed, or a refreshed
  ROCKNIX config, cannot ship; `S05hardware` writes `== ipv6` / `off` into
  `hardware.txt` every boot, which is the check on a console with no shell.
- **wpa_supplicant's config is the image's own**
  (`board/overlay/etc/wpa_supplicant.conf`). Buildroot's ends in a
  `network={ key_mgmt=NONE }` block with no name, which joins any open network
  in range; `scrubSavedNetworks()` happened to remove it before
  wpa_supplicant started, and the image no longer depends on that. No
  `update_config`, so the file cannot be written from the control socket.
- **`hardware.txt` and `dmesg.txt` are scrubbed of anything shaped like a
  hardware address** as they are written. They are the files that get attached
  to an issue, which is the banner's rule (`device=`, never `mac=`) applied to
  the card. mac80211 logs `authenticate with <BSSID> (local address=<MAC>)` on
  every join; both files are written before Braino starts the radio, so that
  line is not in them today, and the scrub is what keeps a later change from
  putting it there.
- **The CPU governor is `schedutil`**, set by the image's init. The kernel
  boots with `performance`, which held all four cores at 1.4 GHz at an idle
  launcher (396 mA awake, measured).
- **Sleep switches off more here than under muOS.** A 14.5-hour night on the
  image lost about 6.9% an hour asleep and 4.4% suspended, against muOS's 9%
  asleep. Its `[drain]` lines then showed what still woke a sleeping console
  about 880 times a second, and each is dealt with:
  - **The display output goes off with the lamp**, through
    `HostDrm::setPower()`: the CRTC is disabled, which stops the display
    engine and the DSI link and unprepares the panel. This is the mainline
    driver, not the `lcd0 disable` above that broke the panel under muOS, so
    it is on by default in a DRM build; `BRAINO_SLEEP_LCD=0` turns it off.
    Frames drawn meanwhile are kept, and a hotplug waits until it is back.
  - **The joypad is polled every 50 ms asleep, not every 10 ms.** It is a
    polled input device -- three ADC conversions a poll, 300 interrupts a
    second -- and `HostSleep` slows every polled input through the kernel
    poller's own `poll` attribute, saving each one's interval in
    `/run/braino/sleep-poll` so a restart can put it back. The driver sets no
    ceiling, which makes 10 ms the ceiling too, so `rocknix-joypad.mk` adds
    one (500 ms). A press still wakes the console. `BRAINO_SLEEP_INPUT=0`
    leaves the polling alone.
  - **The light ring's MCU loses its supply** while it is dark and the
    console asleep, and gets it back 100 ms before the next frame (a charger
    plugged in, or waking). The ring's thread reads the battery every 3 s
    asleep instead of every second: each read is a round of I2C on the power
    chip's bus.
  - **SDL's ALSA hotplug thread is not built** (`external.mk`). It woke ten
    times a second to notice a sound card being plugged into a console whose
    only card is soldered on.

  Bluetooth needed nothing: the kernel powers `hci0` down two seconds after
  setting it up when nothing claims it, and Braino claims it only while the
  beacon is on, when it has to stay up. The `[power]` line's `BT radio` is
  the rfkill switch, not that. **The battery's `current_now` cannot be
  trusted under this kernel**: it read 370-390 mA awake at full clock and
  asleep alike, so the ledger's per-state milliamps are flat; judge a change
  by the percentage per hour.
- **The build stamp takes its commit from the environment.** Buildroot builds
  a copy of the tree without `.git`, so `cmake/BuildStamp.cmake` reads
  `BRAINO_BUILD_COMMIT` and `BRAINO_BUILD_BRANCH`, which `rg40xxv/build.sh`
  works out (translating a Windows worktree's `gitdir` as this script does).
- **The libraries are Buildroot packages.** `FETCHCONTENT_SOURCE_DIR_*` points
  CMake at them, so the image build makes no network request of its own and
  every source is in `legal-info`.

## One program per processor family (`buildroot/`)

Every card image builds Braino from one Buildroot external tree,
`host/buildroot/` (`BRAINO_PROGRAM`): the `braino` package and the four
libraries it builds with. Each image is a second external tree beside it,
holding only its boot layer -- bootloader, kernel, device tree, card layout,
init scripts -- and its `build.sh` passes both (`BR2_EXTERNAL=../buildroot:.`).
The architecture, the toolchain and `BR2_PACKAGE_BRAINO=y` sit in a marked
block at the top of each image's defconfig, and `tools/check_linux_images.py`
fails unless that block is identical in every image of one architecture, so
the RG40XX V and the Pi Zero 2 W are given the same binary. The Pi Zero W
is 32-bit ARMv6, a family of its own, so its image has an `arm` block and a
program of its own (`+linux-arm`), built at `-O2`. The kernel headers
are the oldest kernel's (6.12): glibc will not run on a kernel older than its
headers. What differs between the devices is decided when the program starts,
from the device tree and `consoles/`, never by a second build.

## The Raspberry Pi Zero 2 W on a television (`rpizero2w/`)

A Zero W given this 64-bit card stops at the firmware's rainbow square: its
image is the 32-bit one. **Build the two Pi
images together**, with `tools/build_pi_images.sh`: one commit, both started
in QEMU, and it fails unless both hold that commit.
`rpizero2w/` builds a card on which the Pi is
Braino on whatever television its mini-HDMI is plugged into: the Raspberry Pi
firmware and 6.12 kernel, a read-only system, players' data on a third
partition. **An update keeps that third partition**: each release carries
the image's first two partitions per board (`tools/pack_pi_update.py`), and
`card-update/Update-Braino-Card.cmd`, for both boards, writes them and never
`BRAINODATA`. It refuses a card laid out differently, so the layout is
pinned -- `BRAINO` 64 MB at 4 MB, `BRAINOSYS` 320 MB -- by
`tools/check_release_gate.py`; moving either strands every card written
before. **That one file updates the RG40XX V's card too, and people
double-click it**: it is a batch file whose few lines at the top start
PowerShell on the rest of itself, plain text to the end, and `.gitattributes`
keeps its Windows line endings, without which cmd loses its place. It asks
for administrator rights by starting itself again. **It never lists or takes
a disk of the computer's own** (`Get-Plugged`), and every window it opens
stays until it is read. `tools/pi_update_test.py` starts it as a double-click
does, on made-up cards and made-up disks, never on a real one, and a new
check in it gets a case there. And since the Pi has no buttons, it is set up with a TV remote over
HDMI-CEC, a USB keyboard or a USB gamepad; a phone is a remote once the
console is on a network or has made one of its own. CI builds it (`pi-image.yml`) and boots it in QEMU's `raspi3b`
until Braino answers (`tools/pi_qemu_smoke.sh`, below). Its `README.md` has the
build, the card, the controls and the first-boot checklist. What it asks of
`host/` is a profile (`consoles/raspberrypi-zero-2-w.conf`), not code: HDMI
as the panel, attached controls, Wi-Fi on demand, the clock saved to the card
at shutdown and set by NTP at start because the board has no RTC. Bluetooth
gamepads are not supported: the radio's Bluetooth is the beacon's raw HCI
socket.

**Its game cards are in the USB port**, because its one slot holds the
system and a computer cannot write `BRAINODATA`'s ext4. `S03cards` mounts
each FAT32 or exFAT card in a USB reader or stick that has `apps/` at its
top, read and write, at `/media/usbN`, once at start (`cards = start`; the
program lists them again only when the administrator starts or stops playing,
because only the administrator's session reads a game nobody was given, or
when a given game's list changes), and
`braino-run` names each ahead of `/data/apps` in `BRAINO_APPS` -- the image
mounts, the program only lists folders, as on the RG40XX V. Never the boot
partition: a game writing there through a power cut could stop the Pi
starting. **A game's files stay in the folder its code was read from**
(`WasmFiles::opening()`, pinned in `HostWasmFiles.cpp`): with two folders
holding one id, pulling the card it came from ends the game, where it used
to carry on from the other copy and save into it.

## The Raspberry Pi Zero W and WH on a television (`rpizerow/`)

**Booted on a Zero WH, with its picture on a television (2026-12-15);**
Wi-Fi, phones, sound and controls there are not yet reported. The Zero 2 W's image for the older board: one
32-bit ARMv6 core at 1 GHz, so a 64-bit image does not start on it and it
has a Braino program of its own. Only the boot layer is its own -- 32-bit
`config.txt`, the `bcmrpi` kernel, the `bcm2708-rpi-zero-w` device tree, the
CYW43430 firmware, the card layout; the system files are the Zero 2 W's,
named by path from its defconfig. Its profile
(`consoles/raspberrypi-zero-w.conf`) is the Zero 2 W's but for
`display_max = 1280x720`: one core converting and presenting every frame
cannot afford 1080p. CI builds it beside the Zero 2 W's (one `pi-image.yml`
job per board). `tools/pi_qemu_smoke.sh` boots it in QEMU's `raspi0`,
which maps nothing at the ASB bridge the power driver reads, so the test's
copy of the device tree leaves that range out.
`rpizerow/README.md` has what differs and its first-boot checks.

**The Zero W's kernel carries one patch**, Raspberry Pi's own
(`rpizerow/board/patches/linux/`): its one timer matches only on equality,
and an alarm written after its moment left everything that sleeps asleep for
up to 71 minutes, which QEMU met on a busy computer and a board can. `post-build.sh` refuses a kernel without it. A start
in QEMU that goes quiet is therefore read before it is blamed on Braino:
the timer's registers are at `0x20003000` (counter at +4, alarm at +0x18),
through QEMU's `-gdb`. Never give `pi_qemu_smoke.sh` a second try instead.

**The QEMU boot ends when Braino answers, not when it is started.** QEMU
has no HDMI for `HostDrm` to wait on, so the check adds `braino.selftest=1`
to the kernel's command line; `braino-run` reads it from `/proc/cmdline`,
sets `BRAINO_DISPLAY=none` -- `HostDrm::begin()` then draws 640x480 into
memory with no output, and every flip is a no-op -- and sends Braino's
output to the serial console as well as `braino.log`.
`tools/pi_qemu_smoke.sh` types `identify` into that console until the
reply comes, and fails unless it carries a `+linux-` version and, given
`BRAINO_EXPECT_COMMIT`, that commit. **A crash there is a second start**:
init starts Braino again within seconds and the new one answers, so the
script, and `tools/driver_pi.py` while it plays the tests, fail on
`braino: starting Braino` said twice; `tools/pi_crash_test.py` kills a
program at each moment that could hide it. Nothing on a card sets either: the
command line on the boot partition does not carry it, and a real board
starts exactly as before. **Do not make `BRAINO_DISPLAY=none` reachable any
other way**; a console that silently draws nowhere is a dark television
with nothing in the log to say why. `release.yml` publishes no Pi card that
has not answered.

**Wi-Fi's handshake is wpa_supplicant's, not the chip's.** `S05hardware`
loads `brcmfmac` with `roamoff=1 feature_disable=0x82000` before the
modalias pass: with the firmware's own supplicant and SAE, a Google router
offering WPA2 and WPA3 stopped every join at "associated" (2026-12-16, both
bands). `hardware.txt` records both values. Before it makes the
console's own network, `HostHotspot::start()` asks again, with the radio's
lock held, whether a join is under way, because a hotspot started then
kills the join's wpa_supplicant.

**HDMI sound is on, and its codec is loaded by name.** vc4 makes the
`hdmi-audio-codec` device while it binds and then defers until a driver
takes it, so with `snd_soc_hdmi_codec` unloaded there is no picture at all:
Linux runs, the television stays dark, and `dmesg` shows `bound
20400000.hvs` again and again. `S05hardware` loads it after the modalias
pass, which cannot see a device that does not exist yet. It went unnoticed
because `dtparam=audio=off` sat after the `vc4-kms-v3d` line, where it is
that overlay's own switch for HDMI sound; moving it above (78538a95) turned
HDMI sound on, and the first card to carry it showed nothing (2026-12-16).
QEMU never reads `config.txt`, so the smoke test checks only that the codec
loads.

## The Anbernic RG40XXV under muOS

`cmake/aarch64-linux-gnu.cmake` cross-compiles against a Debian bullseye
arm64 sysroot (glibc 2.31) with clang. Do not use a distribution's
`aarch64-linux-gnu-gcc`: it carries its own newer glibc, searches it before
the sysroot, and links half the program against each. libstdc++ and libgcc
are linked statically. The binary needs glibc 2.30 or newer, plus SDL2 and
libcurl, which muOS ships. A sysroot unpacked by hand needs its absolute
symlinks made relative, or the linker resolves `libpthread.so` against the
build machine's own `/lib` and silently takes the static archive instead.

`muos/pack.sh` lays out what goes on the card's ROMS (exFAT) partition:
`ROMS/Ports/Braino.sh` (the launcher, from `muos/Braino.sh`, with its line
endings forced to Unix), `ports/braino/braino` and
`ports/braino/bootlogo.bmp`. Launch Braino once from muOS's Ports list.
Every run, the launcher then keeps three things true, even after someone
changes them in muOS's menus:

- **Startup is "Last Content",** so muOS relaunches Braino at every boot. Only
  content can be the startup target (a muOS *Application* cannot), which is
  why Braino ships as a port.
- **The boot logo is Braino's splash.** It is copied into `/mnt/boot/bootlogo.bmp`
  again whenever a theme change has replaced it; muOS regenerates that file
  from the active theme on the shutdown after a theme change.
- **muOS's safe-mode counter is cleared once Braino has run for ten
  seconds.** muOS counts every boot and clears the count only after its own
  menu has run for eight. A console that never shows that menu never clears
  it, and on every third boot muOS would skip the autostart and show the
  menu. Leave this out and the appliance works twice and fails once.

**To the player there is no other operating system.** If Braino exits for
any reason -- Select + Start, a crash, one of muOS's own kill hotkeys -- the
launcher starts it again, and muOS's menu is never drawn. The splash and its
loading bar run only on the first start of a boot, not on a restart. Two
deliberate exceptions:

- A file named `braino-maintenance` at the top of the card's games partition,
  created from a PC, lets Select + Start leave for muOS's menu, for updates
  and settings. Deleting it seals the console again.
- Five exits inside thirty seconds is a Braino that cannot start, not a
  player, so the loop gives up and muOS's menu appears. Otherwise a broken
  build would leave a black screen that looks like a dead device. The
  previous run's log is kept as `braino.prev.log` for exactly that case.

muOS keeps its own hotkeys running underneath: volume, brightness (Menu +
volume), suspend on the power key, and the L2 + R2 combos. Hiding muOS
completely is not finished: its first-boot setup, its shutdown splash and its
own network services are still to be dealt with, and a pre-built card image
is the plan for the first boot.

## The web build (`web/`): the same program as WebAssembly

`web/` compiles `src/` and `host/src/` with Emscripten, so the firmware runs
in a browser page and, headless, under Node -- on Windows, macOS and Linux
alike, with nothing but emsdk installed. `tools/game_maker/` was written
on it and no longer uses it: the maker makes games from a card, and **this
build has no card-game runtime** (`BRAINO_CARD_GAMES` is not an option of
`web/CMakeLists.txt`, and wasm3 has not been compiled with Emscripten). Giving
it one is what would let the maker open a game on Windows and macOS.
It is the Android build's pattern: `BrainoSources.cmake`
unchanged, and the few files that talk to a Linux system swapped for
`web/src/`.

```bash
emcmake cmake -S host/web -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/web
# a driver needs the first line with -DBRAINO_TEST_HOOKS=ON:
BRAINO_HOST_COMMANDS=1 BRAINO_PANEL=320x240 node build/web/braino-node.js
```

- **The firmware runs on a worker thread** (`PROXY_TO_PTHREAD`), because its
  loop paces itself with `delay()` and a page's main thread may not block.
  So the page must be served cross-origin isolated (COOP and COEP headers),
  which `SharedArrayBuffer` needs.
- **There is no window and no SDL.** `HostPlatformWeb.cpp` is the
  `HostPlatform` interface: the shim's frame buffer is turned into RGBA that
  the page copies to a canvas (`braino_web_frame()`), the page's pointer comes
  back through `braino_web_pointer()`, and `@shot` writes a BMP as the PC build
  does. Panel size, UI scale and `BRAINO_*` variables are read the same way
  (the ones a test sets, `BRAINO_HOST_COMMANDS` among them, in a build with
  `-DBRAINO_TEST_HOOKS=ON`, off by default here too),
  so a picture taken here is the PC build's picture.
- **Standard input is never read by the firmware here** (`BRAINO_STDIN=0`):
  a pthread blocking on stdin under Node stalls every call proxied to the
  main thread. `pre-node.js` reads it instead and feeds each line through
  `hostSerialFeed()`, so `@` commands and the serial console work as on the
  PC build.
- **No network, no radio, no sound.** curl is a header whose every request
  fails before anything is sent (`web/shim/curl/curl.h`), Wi-Fi finds no
  interface and Bluetooth no controller, so this build adds no outbound flow
  of any kind. `i2s_write()` sleeps as long as the samples would play, so the
  audio task is paced as on a board.
- **Two things Emscripten's C library differs in**: it defines `PAGE_SIZE`,
  which `src/ui/LangText.h` uses as a name (`web/shim/WebPrelude.h` is
  included first and takes the macro away), and it has no
  `pthread_setname_np` or `settimeofday` (`HostWebLibc.cpp` answers both
  with nothing).

## Hearing the sounds

`sound/` builds two more programs beside `braino`, from the firmware's own
`src/hal/AudioSynth.cpp`, `BoardAudio.cpp` and `BoardAudioCues.cpp` and
nothing else from `src/`. Every cue is asked for through
`Board::playSound()`, mute gate and all, and the samples are pulled with
`audio::generateBlock()`, as the `braino-audio` task does on a board.
`SoundStubs.cpp` answers the rest of the firmware with nothing; if it ever
computes a sample, it has stopped being a stand-in.

```bash
build/host/braino-sounds out/codec        # one WAV per cue, plus sequences
build/host/braino-sounds out/wooden 1     # the same of another set of sounds
build/host/braino-sounds-dac out/dac      # as the 8-bit built-in DAC plays them
build/host/braino-sounds --check          # the same renders, judged
build/host/braino-sounds --bench          # time per generated sample
```

`braino-sounds` is the codec path -- 16-bit at 16 kHz, what this program, the
Freenove and a bare I2S amplifier are given. `braino-sounds-dac` is the
E32R28T-1's: 24 kHz, of which the WAV keeps only the high byte the speaker
hears. The sequences (a held piano key, a key pressed twice, a Ludo walk,
the find alert) are played on the device's own timeline, the generator a
DMA ahead of the speaker, because that is where a held note is decided.
This is how the sound set chosen on 2026-11-15 was auditioned; a cue is
changed by ear here first, then on a board. The column `loud dB` is what a
sound level meter would say, and is what to compare two sounds by: a square
and a sine of one peak are far apart.

**The sets beside the default are in `src/soundsets/`, listed in
`src/HostSoundSets.cpp`**
(`src/hal/SoundSets.h` is the interface; `src/hal/CLAUDE.md`, "Sound", has the
rules). `braino-sounds` carries them all and `--check` judges every one, in `ci.yml` too;
`braino-sounds-dac` has the default alone, like the board it stands for. Their
names and the control's words are in `src/HostSoundSetWords.h`, which
`tools/lang_catalog.py` keeps out of the boards' language tables.
`sound/SoundMeasure.h` is what plays and measures a cue, for these programs and
for `test/host/sound_sets_test.cpp`.

## Known differences from a board

- Portrait layout is drawn turned on a landscape window, as it would be on a
  device that cannot be turned round.
- Heap figures in System Info are a fixed healthy picture, not the PC's.
- The watchdog never reboots. Its frame statistics are real.
- No SD card. A handheld build (`BRAINO_HOST_BATTERY`, on whenever
  cross-compiling) reads its battery through a virtual sense pin that
  `src/HostBattery.cpp` answers, so the firmware's own curve, deadband,
  badge and 15% / 5% warnings run unchanged. Where the battery has a fuel
  gauge (`/sys/class/power_supply/*/capacity`, the AXP2202 on the RG40XXV),
  the pin answers with the voltage that curve maps back to the gauge's
  percentage. The cell voltage is a poor guess beside it, since it moves with
  the load and with charging. The curve is
  copied into that file to be run backwards, so a change to `LIPO_CURVE` in
  `src/hal/BoardPower.cpp` belongs there too. Without a gauge it reads
  `voltage_now`. A desktop build has no battery and shows no badge. The RGB LED is a handheld's light ring
  where it has one (`src/HostLed.cpp`), and nothing on a PC.
- GCC 13 warns about some firmware code the ESP32 toolchain is quiet about.
  Read those warnings: one already found a real truncated string.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
