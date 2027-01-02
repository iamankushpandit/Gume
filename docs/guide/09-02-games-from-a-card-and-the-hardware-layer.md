# The code, page 2 of 4

[&larr; Back](09-01-include-and-the-engine-and-games-in-src.md) &middot; [The code](09-code.md) &middot; [Index](../../README.md#index) &middot; [Next &rarr;](09-03-the-hardware-layer-the-screens-and-the-pc-build.md)

<!-- page, the listing goes on -->

```
  vm/                   the runner for card games that are read from the card in
                        pieces; no image uses it yet (pure, host-tested)
    Rv32.cpp            the machine: RISC-V, and every read and write kept inside
                        the game's own memory and program
    Pages.h             the pieces of a program in memory, each held to its sum
    Window.h            how many pieces a console has room for
    Vm.h                what the console lends the runner: memory, a clock
    Picture.h           a picture from a game's own file, row by row
    Shapes.h            a list of lines, discs, rings and triangles, filled
  wasm/                 games from a card: WebAssembly games run by wasm3
                        (GUME_CARD_GAMES) -- see docs/WASM_SPIKE.md
    CardGame.h          a card game's folder and its listing (pure, host-tested)
    CardSign.h          who signed a card game, and what the administrator is
                        told of one Braino has not signed (pure, host-tested)
    CardKeys.h          the public keys a signed card game is checked with
    SignCheck.cpp       does a signature hold: Mbed TLS, on every platform
    CardLook.h          when an ESP32 board lists its card again (pure, host-tested)
    WasmShelf.cpp       the card's games as launcher tiles
    ExpansionsApp.cpp   Expansions: what the card brought, and whether it plays here
    CardScores.cpp      a card game's best scores, read for the Scores app
    CardBench.h         what only a bench image does: bare files, wasm-put, the log
    WasmApp.cpp         loads, links and runs one app; the log, on a bench
    WasmLog.h           how much an app may make the console log (pure, host-tested)
    WasmClip.h          where an app's drawing may land (pure, host-tested)
    WasmMemory.h        free memory, the chip's own and a board's extra
    CardCalls.cpp       every call a card game can make, in one table, by number
    NoPicture.h         "Picture not found", where a card game's picture is missing
    WasmDraw.cpp        the host API's drawing, input and time
    WasmPlay.cpp        the host API's storage, sound and nearby play
    WasmFiles*.cpp      where the games are: the card's /apps, else the data partition's
    WasmStack*.cpp      the interpreter's own native stack
    WasmDepth.h         how deep an app may go before it is ended (pure, host-tested)
    CardSaves.h         the best score, held until there is room to write it (pure, host-tested)
    CardFiles.h         a game's data files, named in its game.wasm (pure, host-tested)
    WasmBudget.h        how much memory an app takes, and must leave (pure, host-tested)
  games/                one .cpp/.h pair per game and per system app; a quiz's
                        ...Quiz.h is how it is asked outside its own screen
    MixBagDeal.h        whose question comes next (pure, host-tested)
    MixBagRun.h         the misses, the clock, the score (pure, host-tested)
    SettingsApp.cpp    Settings: lifecycle, the five tabs, touch routing
    SettingsPanels.cpp  the Device, Nearby, Power and Sound tab bodies
    SettingsPin.cpp     the admin PIN pad and the Admin tab
    CountryData.cpp     capitals, continents, difficulty tiers
    CountryDataTable.cpp  generated -- see tools/gen_country_facts.py
    ElementData.cpp     lookups over the 118-element table
    ElementDataTable.cpp  generated -- see tools/gen_elements.py
    ElementAtomTable.cpp  generated -- each element's shells and neutrons
    MazeData.cpp        maze layouts kept out of the redraw logic
    StateData.cpp       50 US states: code, name, capital, tier
    TraceGlyphData.cpp  letter/number stroke guides
    LetterTracer.cpp    finger-tracing engine shared by Trace, Cursive and Likho
    LikhoGlyphData.cpp  generated -- see tools/gen_likho_glyphs.py
    LikhoRowScreens.cpp the barakhadi: the letters to pick from, a row written
    LikhoRows.h         which rows are written and the sign left at (pure)
    LetterTracerArrows.cpp  where the numbered direction arrows go
    LetterTracerWords.cpp   printed words spelled out of the alphabet
    LetterTracerCopy.cpp    the copy beside the letter, the ball, which hand
    TracingHand.h           which hand, and when the buttons sleep (pure)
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
    RadioRest.h         a radio given back a step at a time (pure, host-tested)
    CardFormat.h        can a card be read, from its first sectors (pure, host-tested)
    CardProbe.h         what is in the slot, asked before a card is mounted
    CardProbeEsp32.cpp  the boards' answer
    WifiAway.h          who wants Wi-Fi away: sleep, a card game (pure, host-tested)
    WifiHeld.h          how much memory Wi-Fi holds just now (pure, host-tested)
    JoinAgain.h         a refused join asked for again (pure, host-tested)
    BoardRadioDuty.cpp  Wi-Fi on demand: up for the time and the update check only
    BoardUpdate.cpp     is a newer firmware available (a notice, not an OTA)
```

<!-- /page, the listing goes on -->

---

[&larr; Back](09-01-include-and-the-engine-and-games-in-src.md) &middot; [The code](09-code.md) &middot; [Index](../../README.md#index) &middot; [Next &rarr;](09-03-the-hardware-layer-the-screens-and-the-pc-build.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
