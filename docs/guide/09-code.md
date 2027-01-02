# The code

*Chapter 9 of the Braino! guide.* [&larr; Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Help wanted &rarr;](10-help-wanted.md)

## Layout of the code

```
include/
  BoardProfile.h        the contract every supported board fills in
  BuildStamp.h          which build this is, and why the time is not a -D
  BoardConfig.h         selects one board profile; derives the screen constants
  boards/
    e32r28t1.h          the 2.8-inch board: pins, rotations, battery divider
src/
  main.cpp              bringup entrypoint + normal app setup/loop
  BuildStamp.cpp        branch/commit/build time; rebuilt every build
  wifi_diag.cpp         standalone radio test (env:wifidiag only)
  battery_diag.cpp      standalone battery/ADC calibration tool (env:batdiag only)
  s3_diag.cpp           standalone ESP32-S3 bring-up probe (env:s3diag only)
  diag4.cpp             standalone bring-up probe: 4-inch ST7796 and
                        3.2-inch ST7789P3 (env:diag4, env:diag32p)
  audiodiag.cpp         standalone DAC audio bring-up probe (env:audiodiag only)
  catalog/
    GameListings.cpp    every game's listing -- title, icon, blurb, score,
                        place -- apart from the game's code
    GameListings.h      one accessor a game
  engine/
    AppCapabilities.h   system-app capability flags
    AppRegistry.cpp     authoritative app registry + instance bindings
    AppRuntime.cpp      runtime loop, transitions, view state
    AppRuntimeContext.cpp  what screens call: storage, sound, capabilities
    AppRuntimeLauncher.cpp  LauncherApp paging, grid, header UI
    AppRuntimeLauncherTiles.cpp  one tile's icon and labels
    AppRuntimeLauncherRail.cpp  the A-Z rail, and the one text size
    AppRuntimeSelector.cpp  the d-pad's selector, on a board with keys
    AppRuntimeControlsLog.cpp  the screen in words, for a test in the
                        emulator alone; in no image for a board
    AppRuntimeScreenSaver.cpp  screen saver and panel sleep/wake
    AppRuntimeLock.cpp  hold-to-unlock guard on the way back
    AppRuntimePose.cpp  auto-rotate: the screen turns when the device does
    AppRuntimeKeep.cpp  the game a player left, kept until another opens
    AppRuntimeProgress.cpp  what was played, into a player's weekly record
    AppRuntimePractice.cpp  each player's practice record, kept per game
    CarryOnScreen.cpp  the Carry on? / New game question on the way back in
    SplashScreen.cpp  the card every game opens with: icon, title, subtitle
    SearchScreen.cpp  the launcher's search: a field, the matches, the keypad
    GameSearch.h      which titles a few typed letters find, and in what
                      order (pure, host-tested)
    SetupFlow.h         the first-time setup's order, resume and who is asked
    SetupScreen.cpp     the setup and the tour as one screen: steps and presses
    SetupDraw.cpp       its frame, progress bar and controls
    SetupFooter.h       the row of four buttons under a step, shared out by
                        the words of each language; pure, host-tested
    SetupSteps.cpp      its one-choice steps: screen, Wi-Fi, sound, nearby
    SetupEntry.cpp      its typed steps: a name, and the administrator's PIN
    SetupPlayers.cpp    its players, and the games each of them sees
    SetupTour.cpp       the administrator's tour, drawn over the real screens
    GameSubjects.cpp    the subject each game is in, for giving games by subject
    GameSets.h          what one press of the setup gives a player: a subject,
                        all the games, the apps, never a game from a card;
                        pure, host-tested
    TourCard.h          the card on a page of the tour: where it goes and how
                        many lines it has room for; pure, host-tested
    GroupGames.h        the group games' tile, first on the launcher where a
                        console has HDMI
    GroupGamesEsp32.cpp   a board's answer: there is none
    GameNeeds.cpp       what a game needs beyond pressing (drawing, dragging,
                        quick taps, typing, colour, a fast screen)
    UnplayableGames.h   which games this console cannot play, and whether the
                        launcher lists them; pure, host-tested
    Compatibility.h     the words for each need and the consoles that give
                        them; pure, host-tested
    CompatibilityScreen.cpp  what a dimmed tile opens: needs, this console's
                        answers, where the game does play
    AppRuntimeSetup.cpp  when the setup opens, and the one way it ends
    AppRuntimeNotify.cpp  notices: where one goes, and what a press on it does
    AppRuntimeIdentity.cpp  boot banner: which board, which build
    AppRuntimeOnScreen.cpp  what kind of screen is up, for code outside the
                        runtime that has to know
    ScreenKind.h        the rules it is asked by: a game, or a pad that asks
                        for the PIN (pure, host-tested)
    AppRuntimeLights.cpp  the console's light test: each light, by name
    AppRuntimeNearby.cpp  the nearby-play calls an app is given, forwarded
    AppRuntimeConsole.cpp  serial console: one command table, PIN-gated writes
    AppRuntimeConsoleSettings.cpp  console: get/set over one settings table
    AppRuntimeConsoleProfiles.cpp  console: players and their games (CRUD)
    AppRuntimeWasm.cpp  games from a card: finding them, the notices, `wasm` and `wasm-put`
    ConsoleText.h       console argument parsing, allocation-free
    Game.h              base class; lifecycle + full vs partial invalidation
    LauncherApp.h      home screen lifecycle object
    GameCatalog.cpp     derived playable-game catalog view
    ScoreCatalog.cpp    derived scored-app catalog view
    NearbyPlay.cpp      anonymous peer scores, notifications, sharing switch
    NearbySession.cpp   games on nearby consoles: seats, invites, turns
    PeerNames.h         the ready-made names for a console, and how one is drawn
    Progress.cpp        per-item mastery, spaced repetition
    Savers.cpp          the screen savers beside Pong: flip, analog, digital, bounce, stars
    ScreenArena.h       the static RAM the open system screen and game are built in
    TouchSwallow.h      keeps the press that opened a screen from pressing it
    Course.h            a quiz as a course: the kept level, and a deck that
                        deals all of a level before anything repeats
    QuizQuestion.h      one question of any quiz, in one form (pure, host-tested)
    QuizProviders.cpp   which games give Mix Bag questions, or why not
    Heard.h             the note a game leaves: an answer, or a game finished
    PlayInsight.cpp     what Progress says of a record, and its rules (pure)
    PlayTable.h         what each level teaches, and what goes with it (pure)
    PlayRecord.cpp      eight weeks of play per game: how many, how right (pure)
    PracticeLog.cpp     thirty days of practice per level: right, wrong, time
    ContentLoader.cpp   optional SD-card config (everything has defaults)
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
    PanelLampEsp32.cpp  a board's: yes, with a backlight pin in its profile
    LevelReach.h        whether Settings' brightness and volume reach the whole device
    SoundSets.h         the sets of sounds beside the console's own, on Linux and Android
    LevelReachEsp32.cpp a board's: they do
    StartLevels.h       the sound and brightness a new console starts with (pure)
    SecretStore.h       how the Wi-Fi password is kept, for About's page on it
    SecretStoreEsp32.cpp  a board's: readable, in plain flash
    ScreenPin.h         keeping the screen on Braino, where a platform can pin it
    ScreenPinEsp32.cpp  a board's: nothing to pin
    HearNearby.h        whether the platform lets this console hear the
                        others, and the words where Android does not
    HearNearbyEsp32.cpp  a board's: nothing is in the way
    BoardKiosk.cpp      the administrator's answer to keeping it on Braino
    ScreenOrientation.h which way up the screen is read and turned, from all of those (pure)
    DataFilesEsp32.cpp  a small file store on the spare flash partition
    DataRoom.h          is there room on it, and which record goes if not (pure)
    SystemFactsEsp32.cpp  what System Info says about the machine: a board's answer
    AppImage.h          how long the running app is, read from its headers (pure)
    SystemSuspendEsp32.cpp  Deep sleep: a board cannot be woken from it, so no
    SleepPowerEsp32.cpp what sleep switches off: a slower clock, the station
    RadioDutyEsp32.cpp  a board's: the station stays joined while awake
    LauncherText.h      whether launcher text is sized for this way up alone
    LauncherTextEsp32.cpp  a board's: no, one size for both ways up
    PhoneLink.h         whether phones can join as controllers, and the press that asks
    PhoneLinkEsp32.cpp  a board's: no, so no phone control in the header
    PlayAbilities.h     what this platform's controls do comfortably
    PlayAbilitiesEsp32.cpp  a board's: everything, it has a touchscreen
    BoardFeedback.cpp   RGB LED, BLE and Nearby toggles
    PixelLed.cpp        the status LED where it is one WS2812 pixel (the
                        FNK0104B); PixelCode.h is what it is sent
    AudioSynth.cpp      the synthesiser: script, oscillator, resonators (pure)
    BoardAudio.cpp      arming the synthesiser, and the task that runs it
    BoardAudioBackend.cpp  the hardware under it: codec, I2S, amp, DAC idle
    BoardAudioCues.cpp  the vocabulary: every cue, and the spoken phrase
    Sound.h             the console's sound vocabulary, as an enum
    BoardStorage.cpp    schema migration + app-scoped NVS keys
    BoardStorageMaintenance.cpp  profile moves + NVS telemetry
    TouchTypes.h        TouchPoint event type shared without display deps
    BleBeacon.cpp       the beacon radio: bring-up, advertise, poke, turns
    BleBeaconPayload.cpp  the one authoritative advertisement payload,
                        and decode(), its exact inverse
    BleScanner.cpp      passive observer for other Braino beacons
    Clock.cpp           time and date formatting
    Watchdog.cpp        loop supervisor, stall logging, crash breadcrumb
  ui/
    Renderer.h          app-facing drawing interface, no TFT driver include
    TftRenderer.h       TFT_eSPI adapter used by firmware runtime
    PaintClip.h         the arithmetic of that adapter's paint clip
    HeaderSigns.cpp     the header's signs, one family: padlock, Wi-Fi, battery
    LauncherIcons.cpp   launcher tile icon drawing
    LauncherIconArt.cpp the icons' shared palette and stroke helpers
    LogoMask.cpp        the product mark, generated -- see tools/gen_logo_mask.py
    PanelArt.h          the mark drawn by a platform that can do better than the mask
    PanelArtEsp32.cpp   a board's: it cannot, the mask is the art
    TypeZoom.h          how much each size of text grows on a stretched game canvas
    TypeZoomEsp32.cpp   a board's: every size alike, as the canvas
    LauncherLayout.cpp  launcher header, profile and tile geometry
    HeaderLayout.h      the home screen's header as one rule (pure, host-tested)
    GreyRenderer.h      a dimmed tile in black, white and grey (host-tested)
    ButtonText.h        the size and lines a button's label takes so it is whole
    WrapLines.cpp       words wrapped to a width, into the caller's own lines
    LetterRail.h        the A-Z rail's arithmetic (pure, host-tested)
    ListChips.h         where a list's chips take a press (pure, host-tested)
    FocusRecorder.cpp   the controls on the panel, as drawn, for the selector
    FocusMath.h         where the selector goes next (shared with host/)
    Ui.cpp              theme, widgets, badges, map-n-flag blitting
    ClockArt.cpp        drawn clocks: the stroked figures, flip, analog and digital
    Lang.cpp            the language the screens are in, and tr()
    LangText.cpp        how translated text is encoded, and where it may be cut
    LangFont.cpp        draws the letters the panel's own fonts lack
    LangStrings.cpp     the translations, generated from lang/*.po
    LangGlyphs.cpp      the letters themselves, generated by tools/gen_lang.py
    Keypad.cpp          the on-screen QWERTY keyboard, bottom-anchored
    NamePad.h           naming a console: ready names, a keyboard for a d-pad
    TypingPanel.cpp     a text field with a clip-on keyboard typing: no keypad
    RowList.cpp         scrolling label/value list; fixed buffers, no heap
    ModeCards.cpp       the ways to play a game, a card with a picture for each
    Stops.cpp           whether a board takes a press now, for the d-pad
host/
  CMakeLists.txt        builds src/ unchanged as a desktop program (SDL2)
  boards/host.h         the virtual board: every pin answered by host/src
  shim/                 Arduino, TFT_eSPI, Preferences, FreeRTOS, Wi-Fi...
                        -- only what src/ calls
  src/                  window, input, NVS file, audio, emulated touch,
                        Wi-Fi through the system's network manager, the
                        boot splash
  cmake/                the aarch64 cross toolchain, the build stamp,
                        the firmware source list every host build shares
  consoles/             one profile per handheld: the controls on its case,
                        found at boot from the kernel's device tree
  muos/                 the RG40XXV launcher and the card packer
  android/              the same build as one Android APK, for every
                        device from Android 7.0 on 64- or 32-bit ARM, that
                        is the device's home screen (tried on the Meta
                        Portal+ and a Galaxy Tab A 8.0; experimental),
                        packed without Gradle; five small Java classes, for
                        the Home key, Bluetooth's callbacks, the screen, a
                        hotspot for phones, and the volumes a card is on
  rg40xxv/              the RG40XX V's Braino-only card image (Buildroot):
                        mainline Linux with ROCKNIX's H700 support, U-Boot,
                        Braino drawing through DRM, nothing else
tools/
  gen_country_facts.py  regenerates the capital/continent table
  gen_elements.py       regenerates the 118-element table, checking it
  gen_screens.py        regenerates the images in this README
  screen_art.py         its fonts and artwork, and how it saves a picture
  check_screen_art.py   fails if a run would rewrite a picture over nothing
  gen_gameplay.py       plays them: a few seconds of every game, for the site
  gen_board_launch.py   animates the landing page's three boards launching games
  gen_card_games.py     the pictures on the site's page about games from a card
  site_card_games.py    what that page reads from the tree: the games that ship,
                        the consoles that take a card, and the example
  gen_site.py           builds the GitHub Pages site and its flash manifests
  console_games.py      which games each kind of console plays, from the code
  gen_site_anims.py     draws the site's Privacy and Get started animations
  doc_pages.py          renders PRIVACY.md and docs/RESEARCH.md as site pages,
                        and fails on a relative link that leads nowhere
  check_docs.py         fails if these docs have drifted from the code
  check_boards.py       fails if a board is described inconsistently
  check_catalog.py      fails if launcher metadata indices misalign
  check_frame_rules.py  ratchet on heap/String/delay in render paths; no
                        call that hashes the whole image
  check_type.py         ratchet on font numbers: a screen names a type role
  gen_lang.py           turns lang/*.po into the firmware's strings and letters
  check_lang.py         fails if a screen string is untranslated or will not fit
  game_maker/           make a game from a card with a free local coding model:
                        what it needs and who plays it first, one C file
                        against wasm/braino.h, compiled, checked, tried on
                        every shape of console in the PC build, packed as
                        apps/<id>/ for a card (see its README)
lang/
  es.po fr.po hi.po ru.po pt.po  the translations, one file a language; any .po
                        editor opens them
site/
  index.template.html   the landing page, with {{PLACEHOLDERS}} gen_site fills
  doc.template.html     the shell the privacy and learning-design pages share
  assets/               its photos, hero video, poster and the product
                        lineup -- the only part of the page not derived
                        from the firmware
  experimental.template.html, android.template.html
                        builds waiting for a tester, and Braino on the two
                        Android devices
  cardgames.template.html  games from a card: put one on, who takes one, write one
.github/
  workflows/ci.yml      runs checks and builds every firmware on a clean runner
  workflows/pages.yml   publishes the site with the same built firmware
  ISSUE_TEMPLATE/       bug report, board port, game or feature idea
  pull_request_template.md
docs/
  BLE_BEACON_SPEC.md    what the beacon broadcasts, and why that is checkable
  DATA-FLOWS.md         every flow of data off the device, with code references
  TESTS.md              every promise made to players, and what proves it
  REGRESSION-5.17.md    what 5.17's change of platform can break, and what would notice
  RESEARCH.md           the learning research behind the shared engine
  STANDARDS-ALIGNMENT.md  self-assessed, intended alignment to standards
  CERTIFICATION.md      what certification programs ask for, and what is missing
  PORTING.md            adding a board: the two files, and the bring-up order
  TESTING-A-PLATFORM.md giving a platform the tests there are: its driver
  LANGUAGES.md          the languages: correcting one, adding one, and putting
                        a game's words through them
  ANDROID-KIOSK.md      keeping an Android tablet on Braino: three levels, set up and undone
  SD_CONTENT_SPEC.md    optional SD content format
cases/
  <BOARD_NAME>/         printable enclosure for that board -- STL, 3MF, print notes
```

[How Braino works inside](../../docs/DESIGN.md) explains the design of all this, with
diagrams.

`AppRegistry` matters more than it looks: each playable game declares its own
metadata once, including launcher icon, order, default visibility and the game's
own version (`docs/GAME-VERSIONS.md` says what each version changed), and the
registry binds that metadata to its concrete game instance alongside the
launchable system apps. That replaced the old split between `CATALOG_KINDS[]`,
`launchKind()` and the icon switch in `main.cpp`, which could drift silently.

---

[&larr; Checks and releases](08-releases.md) &middot; [Contents](../../README.md#the-guide) &middot; [Help wanted &rarr;](10-help-wanted.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
