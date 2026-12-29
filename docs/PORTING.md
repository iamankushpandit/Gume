# Porting Braino! to another board

This guide is for the ESP32 boards, product and experimental. The Linux
platform -- the PC build and the card images of the RG40XX V and the
Raspberry Pi Zeros -- and Android are not boards: it has its
own board header (`host/boards/host.h`), its console files and its own
rulebook, [host/CLAUDE.md](../host/CLAUDE.md); see
[A platform that is not an ESP32](#a-platform-that-is-not-an-esp32).

Braino! describes each ESP32 board it supports in **two files, and nowhere else**:

| Where | What it holds |
|---|---|
| `include/boards/<id>.h` | the whole board: pins, rotations, the battery divider, which peripherals exist at all |
| `platformio.ini` `[board_<id>]` | only the macros TFT_eSPI insists on being told at compile time, plus the board's name and the header naming it |

No file under `src/` names a GPIO number, a panel size or a divider ratio. If
you find yourself adding one, the board profile is missing a field — add it to
`include/BoardProfile.h` instead, and fill it in for every existing board in the
same commit.

## First: can this board be supported at all?

**Not every ESP32 display board can run Braino!, and one that cannot is out of
scope rather than a porting task.** Four things are hard requirements. A board
missing any of them fails to compile, with a message saying which — that is
deliberate, because the alternative is firmware that flashes and then cannot be
read or pressed.

| Requirement | Why | If it is missing |
|---|---|---|
| A panel at least 320×240 in landscape | The playable games are drawn on a fixed canvas and position controls by arithmetic on it. A smaller panel puts buttons off the edge, and a player cannot press what is not there | Not supportable |
| A touch controller | It is the only input this firmware requires. Keys, a keyboard and the BOOT key are optional extras, and nothing may be reachable only through them | Not supportable |
| The backlight on a GPIO | Brightness is a setting with a readability floor, and the idle path blanks the screen rather than only dimming it | Not supportable |
| 4 MB of flash | The app partition is 3.5 MB (`partitions.csv`) and the firmware is most of it. No partitioning makes a 2 MB part fit | Not supportable |

Everything else is optional, and a board without it gets a firmware that
quietly does without — no code change, just `PIN_NONE`:

| Optional | What the firmware does without it |
|---|---|
| SD card slot | `sdReady()` is false; optional SD content simply is not loaded. The board takes no games from a card, so the launcher's card mark, Expansions and the tour's page about them are not shown (`WasmFiles::takesCards()`); only a bench image takes one, over the cable. Everything has defaults |
| RGB LED | `beepOk()`/`beepError()` lose their green and red pulse. They still play their sound if the board has an audio path |
| Speaker | With none of `GUME_HAS_AUDIO_CODEC`, `GUME_HAS_AUDIO_DAC` or `GUME_HAS_AUDIO_I2S` (a bare I2S amplifier with no codec) set, every `playSound()` is a silent no-op and Settings → Sound says the board cannot make sound. Every board supported today has an audio path |
| Battery sense | The gauge blanks its digits, which is the honest reading for a board that cannot see a cell |

A larger panel clears the size requirement, but see
[What is *not* decoupled yet](#what-is-not-decoupled-yet) before assuming the
games look right on it.

A board that clears all four but should not be offered yet is built as
`custom_env_kind = experimental`: CI builds it and attaches the image to the
run, and nothing public carries it (see "An experimental board is built and
never published" in the root `CLAUDE.md`). The Attaky Core started that
way and is a product now. It is the worked example for keys, a clip-on
keyboard, an I2S amplifier and modules that come off -- its standing rules
are in
[src/hal/CLAUDE.md](../src/hal/CLAUDE.md#the-attaky-core-standing-rules).

## Second: a supported board is one people can flash

If a board can be supported, **the web installer has to offer it**. Someone who
owns the board should be able to put the firmware on it from
`https://iamankushpandit.github.io/Gume/` without installing a toolchain;
"supported" that only means "builds on the maintainer's machine" is not
support.

That is enforced rather than remembered. `tools/gen_site.py` derives the
picker's board list from the same `[board_*]` sections in `platformio.ini`, so
a new board appears on the page automatically — and refuses to generate the
site until it has a label, an environment offered in `VARIANTS`, and a CI build
producing the binaries its manifest points at. `tools/check_boards.py` reports
the same gaps without needing to build. Both are in the checklist below.

## The short version

0. Check the board clears the four hard requirements above.
1. Write `include/boards/<id>.h`.
2. Add `[board_<id>]` to `platformio.ini`.
3. Add `[env:<something>]` pointing at it.
4. `python tools/check_boards.py`
5. `pio run -e <something>`
6. Flash it and check everything in [Bring-up](#bring-up).
7. Put it on the web installer and in CI, and update the docs —
   [Landing a port](#landing-a-port).

## 1. The board profile

Copy `include/boards/e32r28t1.h` and work through it. Two rules:

**Label every value with its field name in a `/* comment */`.** `BOARD` is
aggregate-initialised, so the initialisers are positional and carry no names of
their own. `tools/check_boards.py` reads those labels to prove the board filled
in every field the contract declares — without them, a field added later would
compile on your board with a silent zero in it.

**An optional peripheral the board does not wire gets `PIN_NONE`.** The
firmware checks `BOARD.hasSdSlot()`, `hasRgbLed()`, `hasSpeaker()`,
`hasBootButton()` and `hasBatterySense()` and degrades quietly. A board with no battery connector
needs no code change; the gauge blanks its digits, which is the honest answer.
`PIN_NONE` is not a way past the four hard requirements above — those are
asserted, and a board that trips one is telling you it cannot run this
firmware.

Things worth getting right the first time:

- **`landscapeRotation`** is the quarter-turn that puts the USB socket at the
  bottom. `portraitRotation` is a quarter-turn from it, and `BoardConfig.h`
  static_asserts that the two are not the same axis. `Board::pollTouch()`
  compensates for every rotation, so nothing in game code needs adjusting.
  The owner can turn the display half a turn from either (*Settings →
  Device*), for a case that holds the board the other way up -- so a new
  board has to draw and track a finger in **all four** rotations, not only
  the two its profile names.
- **The panel size is native (portrait)**, matching `TFT_WIDTH`/`TFT_HEIGHT`.
  The landscape canvas the games draw on is *derived* — `SCREEN_WIDTH` and
  `SCREEN_HEIGHT` come out of `BoardProfile::screenWidth()`. Do not state it
  twice; the second statement would eventually be the wrong one.
- **`commonAnode`** on the LED means a channel lights when its line is driven
  LOW. Get it backwards and the LED is on and stays on.
- **`expander`** on the LED is 0 when `r`/`g`/`b` are GPIOs. A board whose
  LED hangs off an AW9523 I2C expander puts that expander's address here,
  and `r`/`g`/`b` become its ports (0..15); each channel is then on or off.
- **`pixel`** on the LED is `PIN_NONE` unless it is one addressable pixel, a
  WS2812: then it is that pixel's data line, `r`/`g`/`b` are `PIN_NONE`, and
  the board header defines `GUME_HAS_PIXEL_LED` as 1.
- **`parkedExpander`** is 0 unless the board carries an AW9523 I2C expander
  that the firmware drives no port of. That part still has to be named: an
  AW9523 does not power up as inputs (strapped to 0x58, all sixteen ports
  come up outputs driving low), so leaving it alone holds its lines low
  against whatever is wired to them. The firmware makes every port of the
  named part an input at boot and logs what they read. It must not be the
  expander the touch reset, the LED or the keys are on.
- **`bootPin`** is the BOOT key, which nearly every ESP32 board brings out on
  GPIO0 because the ROM needs it for serial download mode. The firmware reads
  it only at runtime, as a shortcut to Home; holding it while the board starts
  is a message to the ROM, not to us. Set `activeLow` to match the wiring —
  `true` for the usual pull-up-and-short-to-ground — because a board described
  the wrong way round reads as a key held down forever. `PIN_NONE` is fine and
  costs the owner nothing but the shortcut.
- **`dividerRatio`** is the multiplier from the voltage at the ADC to the
  voltage at the cell. Read it off the vendor's own documentation, then confirm
  it against a meter with `pio run -e batdiag` — that tool reads the same
  profile, so what it measures is what the product will report.
- **`fuelGaugeAddress`** is 0 unless the board reports its cell through a
  MAX17048 fuel gauge on the touch controller's I2C bus, in which case it is
  that chip's address and the ADC fields are `PIN_NONE` and zero -- one or
  the other, never both. Only a capacitive build can have one. `batdiag`
  does not read a gauge; check it against the serial log's `[battery] fuel
  gauge` line and System Info's Power rows instead.
- **Keys, a keyboard, a gamepad, a fuel gauge and plug-in modules each come
  with a board-header macro** -- `GUME_HAS_IO_EXPANDER`, `GUME_HAS_NAV_KEYS`,
  `GUME_HAS_KEYBOARD`, `GUME_HAS_ATTAKY_MODULES` -- and `BoardConfig.h`
  refuses a profile and macros that disagree. A board with none of that
  hardware defines none of them and fills the fields with 0 and `PIN_NONE`
  (`KeysProfile`, `KeyboardProfile`, `GamepadProfile`, `ExpandProbeProfile`,
  `ParkedExpanderProfile`, `fuelGaugeAddress`), and its image then carries
  none of the code. For a
  board that takes plug-in modules, **the profile says where a module could
  be; boot decides whether it is there**: state the addresses, never assume
  the module is attached, and see `src/hal/modules/` for the driver a new
  module needs.
- **Use the vendor's pin table, not a generic ESP32 pinout, and never another
  CYD variant's.** GPIO34 is battery sense on the E32R28T-1 and the light
  sensor on the classic ESP32-2432S028R. They look like the same board.
- **Name the device in its version.** Define `GUME_VERSION_TAG` in the
  header, lower case, from `[0-9a-z-]` -- the board's model, as an owner
  would recognise it (`e32r28t1`). The image reports `<version>+<tag>`;
  `include/FirmwareVersion.h` will not build without it.
- **A new board can start experimental.** `custom_env_kind = experimental`
  with `-D GUME_EXPERIMENTAL=1` gets it built by CI, with the image attached
  to the run for whoever is testing it, and keeps it out of releases and the
  web installer until it is changed to `product`.

## 2. The platformio.ini section

```ini
[board_<id>]
build_flags =
    -D BOARD_NAME=\"<what the owner should see>\"
    -D GUME_BOARD_HEADER=\"boards/<id>.h\"
    -D <DRIVER>_DRIVER=1
    -D TFT_WIDTH=...
    -D TFT_HEIGHT=...
    -D TFT_MISO=...  -D TFT_MOSI=...  -D TFT_SCLK=...
    -D TFT_CS=...    -D TFT_DC=...    -D TFT_RST=...
    -D TFT_BL=...
    -D TFT_BACKLIGHT_ON=HIGH
    -D SPI_FREQUENCY=...
    -D SPI_READ_FREQUENCY=...
```

Only what is *specific to this board* goes here. Everything shared —
`USER_SETUP_LOADED`, the fonts, the language standard — is already in
`[common]`, and `check_boards.py` fails if a board-specific macro drifts up
into it, because in `[common]` it would be a claim about every board.

The panel is now described twice: once for TFT_eSPI, once for us.
`include/BoardConfig.h` static_asserts `TFT_WIDTH`, `TFT_HEIGHT` and `TFT_BL`
against the profile, so the two cannot disagree past the compiler.

A change to the header builds every source file again. The build cannot see
that by itself, because the header is included through a macro, so
`tools/board_signature.py` puts a hash of it on their command line. In an
image built without that step, or before it existed, a changed pin could be
missing from files that were not compiled again.

**`TFT_BL` deserves its own paragraph.** With the wrong backlight pin the panel
is completely dark while Wi-Fi, BLE, NVS, the LED and the screen saver all run
perfectly — the serial log looks healthy and it reads as a dead screen or a
wrong driver. The static_assert exists because that afternoon has already been
spent once.

## 3. The environment

```ini
[env:<something>]
extends = esp32_common          ; esp32s3_common for an ESP32-S3 board
custom_env_kind = product       ; or experimental, with -D GUME_EXPERIMENTAL=1
custom_games_out = ${esp32_games_out.custom_games_out}
build_src_filter = +<*> -<wifi_diag.cpp> -<battery_diag.cpp> -<s3_diag.cpp> -<diag4.cpp> -<audiodiag.cpp>
lib_deps =
    ${common.lib_deps}
    ${card_games.lib_deps}
lib_ldf_mode = deep+
build_unflags = ${common.build_unflags}
build_flags =
    ${common.build_flags}
    ${board_<id>.build_flags}
    ${card_games.build_flags}
```

`[esp32_games_out]` leaves the same games' code out of every ESP32 image, and
`[card_games]` adds the runtime for games from a card; every product image
composes both.

One environment targets exactly one board; `check_boards.py` enforces that too.
`custom_env_kind` is what every workflow reads (through `tools/envs.py`) to
decide whether to build, release and offer it; an environment without one
fails the checks.

## Bring-up

Flash it, open `pio device monitor`, and check these in order. Each failure
mode below has actually happened.

1. **Serial says `[boot] board=<name> rot=…`.** If nothing appears, it is the
   partition or the upload, not the board profile.
2. **The backlight comes on.** If the log is healthy and the screen is black,
   it is `TFT_BL` — and the static_assert means the profile and the ini agree,
   so *both* are wrong. Try the alternates for your panel.
3. **The image is the right way round and not garbled.** ST7796S accepts most
   ILI9341 commands, so the wrong driver gives you a real but mirrored,
   partly-corrupt picture rather than nothing — easy to misread as "sort of
   working".
4. **Touch lands where you tap**, after the calibration wizard. If it is
   mirrored or transposed, that is `landscapeRotation`, not the touch pins.
   Then step *Settings → Device* through all four screen positions and tap
   in each: two of them are rotations the profile never mentions.
5. **The battery percentage matches a meter.** `pio run -e batdiag` is the tool
   for this; page CALIBRATE resolves the real divider ratio.
6. **The LED shows the colour asked for.** Wrong colour, not no colour, means
   the channels are crossed; LED permanently on means `commonAnode` is wrong.
   The serial console's `lights` command blinks every light the firmware
   drives, one at a time, and names each on the log.
7. **The beacon is seen.** Switch Beacon on (*Settings → Nearby*) and check
   with a phone's BLE scanner that the name and the manufacturer data match
   `docs/BLE_BEACON_SPEC.md`.
8. **Wi-Fi joins and the clock is right.** Join a network from the Wi-Fi
   screen and watch the time sync; the clock should then advance with the
   minute.
9. **The watchdog reboots a hung loop.** A loop held for more than
   `Watchdog::TIMEOUT_SECONDS` (12s) has to restart the board.
10. **A game is responsive.** Play one; System Info's Memory tab should show
    a worst frame under ~40ms.

Write what you checked, and how, on the board's page in `docs/boards/` (see
below) -- the next person to verify the board does it from there.

If the board has no battery, no SD slot or no LED, set those to `PIN_NONE` and
skip the corresponding step — that is a supported configuration, not a
limitation.

## Landing a port

A board that boots is not a board that ships. In the same commit:

- `python tools/check_boards.py` and `python tools/check_docs.py`, both clean.
  Between them they check the board is complete, that its two descriptions
  agree, and that the web installer can actually offer it.
- `README.md` — say which boards are supported, and record the flash/RAM
  figures from your own `pio run` for the environment you added.
- `CLAUDE.md` — the same figures, and the environment in the build section.
- `tools/gen_site.py` — a `BOARD_DETAILS` entry (label, chip family, where to
  buy one), and a `VARIANTS` entry for any new environment. The board list
  itself is derived from `platformio.ini`, so this is the part that cannot be.
  A picker entry whose firmware CI never built fails halfway through erasing
  somebody's board. The workflows take their environments from
  `tools/envs.py`, so `custom_env_kind = product` is what gets it built and
  offered; `check_boards.py` and `check_docs.py` cross-check the rest.
  Exactly one `BOARD_DETAILS` entry carries `recommend`.
- `docs/boards/<BOARD_NAME>.md` — how to recognise the board, what has been
  checked on hardware, and its sources with the date checked and an archived
  copy where one exists; leave an empty GENERATED block and run
  `python tools/gen_board_docs.py`, which fills in the pin table and draws the
  pin diagram from the profile. CI fails on a supported board with no page.
  Link the vendor's photos and drawings rather than copying them, and strip a
  photo of your own of its metadata -- the tool does, and CI refuses one that
  still carries any. Add a row to `docs/boards/README.md`.
- `CHANGELOG.md`.

## A platform that is not an ESP32

A new *board* needs nothing here. A new *platform* builds the same `src/`,
unchanged, and answers what differs through the platform interfaces, one
implementation each: `PanelSize` (`src/hal/PanelSize.h`), `PowerProbe`,
`SystemSuspend`, `SleepPower`, `PanelArt` (`src/ui/PanelArt.h`), `DevicePose`
(`src/hal/DevicePose.h`, which way up a device with a motion sensor is held),
`ScreenTurns` (`src/hal/ScreenTurns.h`, whether the screen can be turned at all:
a television cannot, and the first-time setup does not ask), `PanelLamp`
(`src/hal/PanelLamp.h`, whether the light behind the screen is the console's own
to set: under a television it is not, and a new console does not start at medium
brightness there), `SecretStore`
(`src/hal/SecretStore.h`, how the Wi-Fi password is kept, which About says in
that platform's own words, and what Forget and Reset device clear besides
Braino's own settings), and the rest
`tools/check_platforms.py` finds -- `RadioDuty`, `LauncherText`, `PhoneLink`,
`PlayAbilities`, `DataFiles`, `SystemFacts`, `WasmFiles` and `WasmStack` today. The Linux
platform in `host/` is the worked example, and [host/CLAUDE.md](../host/CLAUDE.md)
its rulebook. `tools/check_platforms.py` checks that every interface the ESP32
boards implement has a host implementation, and that nothing under `src/`
asks which platform it is on.

For the battery diagnostic, an empty `PowerProbe::read()` still works: it gets
the firmware's gauge and the per-state analysis, and only lacks the detail.
`host/src/HostPowerProbe.cpp` is a full one.

## What is *not* decoupled yet

The playable games are authored against a fixed 320×240 landscape canvas,
and `ScaledRenderer` fits that canvas to the panel `PanelSize` reports: the
largest whole scale, centred, from twice the canvas up, and a fractional fill
below that (the 4-inch board's 480×320). So a larger panel needs no change to
a game -- but the fractional fill is where a one-pixel seam or an edge that
rounds the other way shows, so look at every game on a new panel size. The
launcher and the system apps read `tft.width()`/`tft.height()` at render time
and lay out against the panel they are on; whether a screen also supports
portrait is decided per screen (see "Rendering model" in `CLAUDE.md`).

A port to a board with the same 320×240 landscape canvas needs nothing beyond
this document. A port to a different panel size needs the games looked at, one
at a time, and that is the work — not this layer.

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
