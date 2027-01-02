# The code, page 2 of 4

[&larr; Back](09-01-include-and-the-engine-and-games-in-src.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-03-the-hardware-layer-the-screens-and-the-pc-build.md)

<!-- page, the listing goes on -->

```
  wasm/                 games from a card: WebAssembly games run by wasm3
                        (GUME_CARD_GAMES) -- see docs/WASM_SPIKE.md
    CardGame.h          a card game's folder and its listing (pure, host-tested)
    CardLook.h          when an ESP32 board lists its card again (pure, host-tested)
    WasmShelf.cpp       the card's games as launcher tiles
    ExpansionsApp.cpp   Expansions: what the card brought, and whether it plays here
    CardScores.cpp      a card game's best scores, read for the Scores app
    CardBench.h         what only a bench image does: bare files, wasm-put, the log
    WasmApp.cpp         loads, links and runs one app; the log, on a bench
    WasmLog.h           how much an app may make the console log (pure, host-tested)
    WasmClip.h          where an app's drawing may land (pure, host-tested)
    WifiRest.h          a board's Wi-Fi while an app is open (pure, host-tested)
    WasmDraw.cpp        the host API's drawing, input and time
    WasmPlay.cpp        the host API's storage, sound and nearby play
    WasmFiles*.cpp      where the games are: the card's /apps, else the data partition's
    WasmStack*.cpp      the interpreter's own native stack
  games/                one .cpp/.h pair per game and per system app
    SettingsApp.cpp    Settings: lifecycle, the four tabs, touch routing
    SettingsPanels.cpp  the Device, Power and Sound tab bodies
    SettingsPin.cpp     the admin PIN pad and the Admin tab
    CountryData.cpp     capitals, continents, difficulty tiers
    CountryDataTable.cpp  generated -- see tools/gen_country_facts.py
    ElementData.cpp     lookups over the 118-element table
    ElementDataTable.cpp  generated -- see tools/gen_elements.py
    ElementAtomTable.cpp  generated -- each element's shells and neutrons
    MazeData.cpp        maze layouts kept out of the redraw logic
    StateData.cpp       50 US states: code, name, capital, tier
    TraceGlyphData.cpp  letter/number stroke guides
    LetterTracer.cpp    finger-tracing engine shared by Trace and Cursive
    LetterTracerArrows.cpp  where the numbered direction arrows go
    LetterTracerWords.cpp   printed words spelled out of the alphabet
    CircuitSim.h        Circuits' arithmetic: nodal analysis of a small lattice
    CircuitsCourse.h    its twelve levels, every puzzle, and the verdicts
    MathCourse.h, MultiplicationCourse.h, CountingCourse.h
                        each course's levels, questions and wrong answers;
                        no Arduino, tested on a PC in test/host/
  hal/
    Board.cpp           board bring-up, profiles, layout/idle settings
    BoardAccess.h       narrow display/touch/storage/power/network/feedback facades
    BoardDisplay.cpp    TFT access, rotation, BMP blitting
    BoardTouch.cpp      touch ADC, calibration, coordinate mapping
    BoardButton.cpp     the BOOT key, debounced by the frame rate
    BoardExpander.cpp   AW9523 I2C expanders: the Attaky Core's touch reset, LED, parked ports
    BoardKeys.cpp       navigation keys (D-pad, Enter, Back): the board's and a gamepad's
    BoardModules.cpp    Board's side of the module table: battery, typed keys
    modules/            what is clipped on, found at boot -- one file a module
      Modules.cpp         the module table: probes, slots, what each provides
      KeyboardModule.cpp  a clip-on typing keyboard, scanned as two matrices
      GamepadModule.cpp   a clip-on gamepad: every key, held, as controls
      FuelGaugeModule.cpp the power module's gauge: MAX17048, INA226 or INA219
      ExpandFmAm.cpp      Expand: FM/AM, found by its tuner on its own bus
      ExpandLoraGps.cpp   Expand: LoRa/GPS, found by its GPS's sentences
      ExpandMediaIo.cpp   Expand: Media I/O (SD, sound), found by elimination
    HeldControls.h      the keys held this frame, directions in screen terms
    ControlJobs.h       which button does which job (shared with host/)
    BoardPower.cpp      battery telemetry, backlight, panel sleep/wake
    BoardNetwork.cpp    Wi-Fi credentials, timezone, NTP sync
    BoardRadioDuty.cpp  Wi-Fi on demand: up for the time and the update check only
    BoardUpdate.cpp     is a newer firmware available (a notice, not an OTA)
    TrafficLog.cpp      every request to the internet, kept 31 days (pure)
    PlayerLook.h        a player's own theme and saver, or the console's (pure)
    BoardTraffic.cpp    where the traffic log is kept, and lwIP's SNTP answers
    PowerMonitor.cpp    where the battery went: the recorder
    PowerLedger.cpp     where the battery went: the analysis
    PowerProbeEsp32.cpp what an ESP32 board can measure of it
    PanelSize.h         how big the panel is: every platform's own answer
    PanelSizeEsp32.cpp  a board's: the profile's panel
    DevicePose.h        which way up the device is held, where a sensor knows
    DevicePoseEsp32.cpp a board's: no sensor, so no Auto
    ScreenTurns.h       whether the screen can be turned at all (a television cannot)
    ScreenTurnsEsp32.cpp  a board's: yes
    PanelLamp.h         whether the light behind the screen is ours to set (a television's is not)
```

<!-- /page, the listing goes on -->

---

[&larr; Back](09-01-include-and-the-engine-and-games-in-src.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-03-the-hardware-layer-the-screens-and-the-pc-build.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
