# The code, page 1 of 4

[&larr; Back](09-code.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-02-games-from-a-card-and-the-hardware-layer.md)

<!-- page -->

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
```

<!-- /page, the listing goes on -->

---

[&larr; Back](09-code.md) &middot; [The code](09-code.md) &middot; [Contents](../../README.md#the-guide) &middot; [Next &rarr;](09-02-games-from-a-card-and-the-hardware-layer.md)

<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit -->

---

*Part of [Braino!](https://github.com/iamankushpandit/Gume) by [iamankushpandit](https://github.com/iamankushpandit). Copyright © 2026 iamankushpandit, licensed [GPL-3.0-or-later](https://github.com/iamankushpandit/Gume/blob/main/LICENSE) alongside the code — reuse of this document, in whole or in part, must keep this attribution and stay under the same licence. See [NOTICE.md](https://github.com/iamankushpandit/Gume/blob/main/NOTICE.md).*
