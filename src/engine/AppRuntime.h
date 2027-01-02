// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>
#include "GameBuild.h"
#include "engine/AppRegistry.h"
#include "engine/CarryOnScreen.h"
#include "engine/CompatibilityScreen.h"
#include "engine/ScreenKind.h"
#include "engine/SearchScreen.h"
#include "engine/SetupScreen.h"
#include "engine/SplashScreen.h"
#include "engine/TouchSwallow.h"
#include "engine/ContentLoader.h"
#include "engine/Game.h"
#include "engine/IdleClock.h"
#include "engine/KeptGames.h"
#include "engine/LauncherApp.h"
#include "engine/Savers.h"
#include "games/GameInstances.h"
#include "hal/Board.h"
#include "ui/Lang.h"
#include "ui/ScaledRenderer.h"
#include "ui/StopPlacement.h"
#include "ui/FocusRecorder.h"
#include "ui/TftRenderer.h"
#include "ui/Ui.h"
#if GUME_CARD_GAMES
#include "wasm/CardGrant.h"
#endif

class BrainoApp : public GameHost {
public:
    void begin();
    void loop();

private:
    /* Everything needed to tell one board on the bench from another, printed
     * at boot from the chip itself rather than from the compiled-in profile.
     * See the comment on the definition. */
    void logIdentity();
    /* The whole boot banner -- identity, board, build, time sync -- printed
     * once from begin(). Lives in AppRuntimeIdentity.cpp. */
    void logBootBanner();
    /* The serial console (AppRuntimeConsole.cpp): one line reader, one
     * command table, one reply grammar (`ok key="v" ...` / `err <code> ...`).
     * Reads are open; writes need the admin PIN. Never counted as activity. */
    struct ConsoleCommand {
        const char* name;
        const char* usage;
        const char* help;
        uint32_t capability;     // AppCapability flags; writes are PIN-gated
        uint8_t argsMin;
        uint8_t argsMax;
        void (BrainoApp::*run)(int argc, char** argv, Print& out);
        /* With no arguments the command only reads the device, and is open
         * whatever its capability: `wasm` lists what is in the apps folder
         * openly, while `wasm <name>` runs one and needs the PIN. The one place a row's gate depends on its
         * arguments, and it is said here, by the row, not by a string. */
        bool bareIsRead = false;
    };
    /* One row per device setting, behind `get` and `set`
     * (AppRuntimeConsoleSettings.cpp). `set` returns nullptr on success or
     * an error reply body, "<code> <message>". */
    struct ConsoleSetting {
        const char* key;
        const char* values;      // what `set` accepts, for help and errors
        void (*listValues)(Print& out);  // optional: choices from a table
        void (*get)(BrainoApp& app, char* out, size_t cap);
        const char* (*set)(BrainoApp& app, const char* value);
    };
    static const ConsoleCommand* consoleTable(size_t& count);
    static const ConsoleSetting* consoleSettings(size_t& count);
    void tickSerialQuery();
    void runConsoleLine(char* line, Print& out);
    // AppRuntimeConsole.cpp
    void cmdIdentify(int argc, char** argv, Print& out);
    void cmdPower(int argc, char** argv, Print& out);
    void cmdHelp(int argc, char** argv, Print& out);
    void cmdUnlock(int argc, char** argv, Print& out);
    void cmdLock(int argc, char** argv, Print& out);
    void cmdLights(int argc, char** argv, Print& out);
    void cmdWifi(int argc, char** argv, Print& out);
    // AppRuntimeConsoleSettings.cpp
    void cmdGet(int argc, char** argv, Print& out);
    void cmdSet(int argc, char** argv, Print& out);
    // AppRuntimeConsoleProfiles.cpp
    void cmdProfiles(int argc, char** argv, Print& out);
    void cmdProfileAdd(int argc, char** argv, Print& out);
    void cmdProfileRename(int argc, char** argv, Print& out);
    void cmdProfileRemove(int argc, char** argv, Print& out);
    void cmdGames(int argc, char** argv, Print& out);
    void cmdGame(int argc, char** argv, Print& out);
    void cmdLevel(int argc, char** argv, Print& out);
    void cmdLook(int argc, char** argv, Print& out);
    void cmdNotice(int argc, char** argv, Print& out);
#if GUME_CARD_GAMES
    // AppRuntimeWasm.cpp: the WebAssembly spike's apps on the card
    void cmdWasm(int argc, char** argv, Print& out);
    static bool cableUnlocked();   // the PIN was given and has not run out
    void cmdWasmPut(int argc, char** argv, Print& out);
    /* Discovery: a card's apps arriving on the launcher, with a notice. */
    void tickWasmShelf(uint32_t nowMs);
    void settleCardGames();
    /* The notice that says why a game from a card was not given. */
    void sayNoRoom(const AppDefinition& app, CardGrant::Room room);
    CardGrant::Told told_;   // the game the administrator is asked about: mayGive()
    /* `wasm stop` with the dark panel, the saver or the lock screen over the
     * screens: the card game under it ends, and what covers it stays. */
    void endCoveredCardGame();
    /* A card game left open on a console that has been asleep for
     * WasmApp::CLOSES_AFTER_ASLEEP_MS closes, with its goodbye. */
    void tickCardGameAsleep(uint32_t nowMs);
    uint32_t asleepSinceMs_ = 0;
    /* The daily update check, told whether a game from a card is open and
     * whether the card watcher runs; it may ask the watcher to stop. */
    void tickCardsUpdateCheck();
    bool updateWantsCardsQuiet_ = false;
    bool shelfFirst_ = true;
    uint8_t shelfOnCard_ = 0;
    uint32_t shelfReadingMs_ = 0;   // when "Reading the card" went up, 0 if not
    char shelfResult_[48] = {0};     // the words that follow it
#endif
    void replyIdentify(Print& out);
    void repaintAfterConsoleChange();
    void refreshAfterProfileChange();
    /* Puts on the theme of the screen that is up: the active player's (theirs
     * or the console's), and the console's while somebody is being asked who
     * is playing. True when it changed. See AppRuntimeContext.cpp. */
    bool applyPlayerLook();
    /* The player picker, any page of it, is up, or is what the saver, sleep
     * or the lock screen will hand back to. */
    bool pickerUp() const { return activeGame_ == &games_.profile; }

public:

    Ui::Renderer& display() override;

    /** Reset per-paint renderer state so no screen inherits another's. */
    void beginScreenPaint();
    Board& board() override;
    bool hasCapability(uint32_t capability) const override;
    bool requireCapability(uint32_t capability, const char* action) override;
    uint8_t launcherEntryCount() override;
    uint8_t launcherPageSize() override;
    const AppDefinition& launcherEntry(uint8_t filteredIndex) override;
    void openApp(const AppDefinition& app) override;
    ContentLoader& content() override;
    uint32_t getScore(const char* key, uint32_t fallback = 0) override;
    void setScore(const char* key, uint32_t value) override;
    bool saveBestScore(const char* key, uint32_t value, bool lowerIsBetter) override;
    void loadBlob(const char* key, void* dst, size_t len) override;
    void saveBlob(const char* key, const void* src, size_t len) override;
    void beepOk() override;
    void beepError() override;
    void playSound(Sound cue) override;
    bool batteryLow() override;
    void pulseRgb(uint8_t r, uint8_t g, uint8_t b, uint16_t ms) override;
    void drawTopBar(const char* title) override;
    bool drawTopBarClock() override;
    void goHome() override;
    void relaunchActiveGame() override;
    uint8_t courseLevel(uint8_t track = 0) override;
    bool quizAt(uint8_t index, Quiz::Source& out) override;
    void setCourseLevel(uint8_t level, uint8_t track = 0) override;
    uint8_t consolePlayerCount() override;
    uint8_t consolePlayerActive() override;
    void consolePlayerName(uint8_t slot, char* out, size_t cap) override;
    bool consolePlayerScore(uint8_t slot, const char* key, uint32_t& out) override;
    /* Practice: AppRuntimePractice.cpp. */
    void practiceBegin(uint8_t levelCount) override;
    void practiceAnswer(uint8_t level, bool right, uint32_t ms) override;
    void practiceEnd() override;
    Practice::Summary practiceSummary(uint8_t level) override;
    uint8_t practiceDays(uint8_t level, uint16_t keys[Practice::DAYS],
                         Practice::Summary sums[Practice::DAYS]) override;
    bool practiceLogOf(const char* gameId, uint8_t levelCount, Practice::Log& out) override;
    /* The record of ordinary play: AppRuntimeProgress.cpp. */
    bool playRecordOf(uint8_t player, uint8_t subject, PlayRecord::File& out) override;
    uint16_t today() override;

    /* Two-player games on nearby consoles. Thin: every one of these forwards
     * to NearbyPlay, which owns the policy, which in turn asks BleScan and
     * BleBeacon, which own the radio. The layering is the point -- an app
     * never touches a radio and the hal never learns what a chess move is. */
    uint8_t nearbySeatCount() override;
    bool nearbySeatAt(uint8_t index, NearbySeat& out) override;
    bool nearbyInvite(const char* deviceId, uint8_t session,
                      bool& weMoveFirst) override;
    bool nearbyInviteForUs(NearbySeat& out) override;
    bool nearbyTakeJoin(NearbySeat& out) override;
    bool nearbyPublish(uint8_t session, uint8_t ply, uint8_t from, uint8_t to,
                       uint8_t ack) override;
    bool nearbyEnd(uint8_t session, uint8_t ply, uint8_t ack) override;
    void nearbyStop() override;
    void nearbyStopLater() override;
    void loadConsoleBlob(const char* key, void* dst, size_t len) override;
    void saveConsoleBlob(const char* key, const void* src, size_t len) override;
    void clearConsoleBlob(const char* key) override;
    const char* nearbySelfId() override;
    uint8_t nearbyFreshSession(uint8_t lowBits = 0, uint8_t lowBitCount = 0) override;
    uint32_t nearbyPeerAwayMs(const char* deviceId) override;
    bool nearbyTurnFrom(const char* deviceId, uint8_t session,
                        NearbyTurn& out) override;
    uint32_t nearbyPeerSilentMs(const char* deviceId) override;
    void openSettings() override;
    void openSearch() override;
    void showCompatibilityFrom(const AppDefinition& app) override;
#if GUME_CARD_GAMES
    Giving mayGive(const AppDefinition& app) override;   // AppRuntimeWasm.cpp
    const AppDefinition* askedToGive() override;
    void answerGive(bool yes) override { told_.answer(yes); }
#endif
    const char* headerNotice() override { return headerNotice_; }
    void openWifi() override;
    void openNearby() override;
    void openProfiles() override;
    void openSetup(bool tourOnly) override;
    void applyOrientation() override;
#if GUME_HAS_KEYBOARD
    char typedChar() override { return frameTyped_; }
#endif

    /* Lock now: blank the panel immediately, and make the next wake land on
     * the wake lock instead of on the screen underneath.
     *
     * Same guard, reached deliberately rather than by timing out. It is for a
     * console being carried, handed over or dropped in a bag with a game still
     * open -- so it sleeps through the ordinary enterSleep(), leaves
     * activeGame_ alone, and a completed hold resumes exactly what was up.
     * Called from the runtime's own touch routing, above the active screen, so
     * the tap that locks is never also delivered to what was under it. */
    void lockAndSleepNow();

    static constexpr uint32_t FRAME_BUDGET_MS = 20;
    static constexpr uint32_t SLEEP_POLL_MS = 100;

    /* Long enough that a press through a bag cannot complete it, short enough
     * that a young player holding a button does not give up. */
    static constexpr uint32_t LOCK_HOLD_MS = 900;
    /* None on a television: many pass on their remote's OK as one short press
     * however long it is held, so nobody with only that remote could get out
     * of the lock screen. And a console under a television is in no bag. The
     * press that woke it still does not count (enterLock()). */
    static uint32_t lockHoldMs();
    /* Resistive contact drops out mid-hold. Forgive gaps up to this long. */
    static constexpr uint32_t LOCK_CONTACT_GRACE_MS = 150;
    /* Nobody unlocked: go back where we came from rather than sitting lit. */
    static constexpr uint32_t LOCK_TIMEOUT_MS = 12000;

    /* Deep sleep: how soon to ask again when the platform declined to
     * suspend (the charger was in). How long it waits the first time is
     * SystemSuspend::AFTER_ASLEEP_MS, beside the setting that states it. */
    static constexpr uint32_t DEEP_SLEEP_RETRY_MS = 60UL * 1000UL;

private:
    enum class View {
        Game,
        ScreenSaver,
        Asleep,
        /* Between the saver/sleep and the screen underneath. The panel is lit
         * and showing an unlock target, but nothing beneath it can be
         * touched. See enterLock(). */
        Locked
    };

    uint8_t effectiveRotation(bool landscape);
    /** The rotation the screen that is up right now asks for. */
    uint8_t rotationForActiveScreen();
    void applyRotation(uint8_t rotation);
    void leaveActiveGame();
    /* A screen in the screen arena (engine/ScreenArena.h) that moves to
     * another screen from inside its own update() would be destroyed, and
     * the next one built in the same bytes, while its update() is still on
     * the stack. So while such a screen is updating, a move is held here and
     * made as soon as update() returns, in the same frame: deferMove() says
     * whether it held one, runDeferredMove() makes it. */
    enum class DeferredMove : uint8_t { None, Home, Launch, Setup };
    bool deferMove(DeferredMove move, const AppDefinition* app);
    void runDeferredMove();
    /* What the console keeps for a player between two visits to a game
     * (AppRuntimeKeep.cpp): the game itself until another is opened or the
     * console is switched off, and the level reached in it for good. */
    using KeptTable = KeptGames::Table<Game::Keep, PLAYABLE_APP_COUNT>;
    static_assert(Game::Keep{} == Game::Keep::No, "the table's empty entry is Keep::No");
    /* app's place in kept_, or 0xFF for anything that has none: a system
     * app, the hidden `wasm` entry, a game from a card. Only the registry's
     * own playable games are built in the games' arena. */
    static uint8_t keptIndex(const AppDefinition& app);
    void noteGameLeft();
    Game::Keep keptHow(const AppDefinition& app);
    void enterApp(const AppDefinition& app, bool carryOn, uint32_t awayMs);
    /* The screen for app -- for a game, from the games' arena, forgetting the
     * kept game it replaces. */
    Game& gameFor(const AppDefinition& app);
    /* Whether app's game is played upright, for a screen shown in front of
     * it, without ending a kept game to find out. */
    bool playsUpright(const AppDefinition& app);
    void askCarryOn(const AppDefinition& app);
    /* An invitation's notice was pressed: ask "Play <game>?" in front of it,
     * and on Join open the game with joinFrom_ set (nearbyTakeJoin()). */
    void askJoin(const AppDefinition& app, const char* deviceId);
    bool asking_join_ = false;
    char joinFrom_[5] = {};
    const AppDefinition* joinApp_ = nullptr;
    void resumeKept(const AppDefinition& app);
    void settleCarryOn();
    /* A tile press on a game shows its splash first (SplashScreen.h);
     * settleSplash() goes on into the game once it is done. */
    void showSplash(const AppDefinition& app);
    void settleSplash();
    /* A game this console does not play (GameNeeds.h) opens on the
     * Compatibility screen instead: what it needs, what this console gives,
     * where it does play. The game is never built. OK goes Home. */
    void showCompatibility(const AppDefinition& app);
    void settleCompatibility();
    /* The first-time setup and the administrator's tour (AppRuntimeSetup.cpp).
     * setupOpen_ from the first step to the last, the Wi-Fi and Nearby
     * screens it opens included: goHome() and openSettings() come back to it while it is set. */
    void firstScreen(bool hadPlayers);
    void startSetup(SetupFlow::Mode mode);
    void showSetup();
    void settleSetup();
    bool setupPutAway();
    void closeSetup();
    void resumeSetupAfterIdle(bool sessionEnded);
    bool setupTakesHome();
    void offerTour();
    bool setupOpen_ = false;
    bool tourOffered_ = false;
    /* What launch() does once the screen that was up has been left: Carry
     * on?, straight back into a kept game, or begin(). */
    void proceedInto(const AppDefinition& app);
    void syncCourse();
    /* The active player's level in the game called `id`. By id and not "the
     * game that is open", because the console reads and sets the level of a
     * game nobody has open; courseLevel() and setCourseLevel() are these two
     * with the open game's id. storeCourseLevel() returns false for a track
     * past COURSE_TRACKS or when every entry is taken, and then the level is
     * not held anywhere. */
    static uint16_t courseKey(const char* id, uint8_t track);
    uint8_t courseLevelOf(const char* id, uint8_t track) override;
    bool storeCourseLevel(const char* id, uint8_t track, uint8_t level);
    static constexpr uint8_t COURSE_SLOTS = 80;
    static constexpr uint8_t COURSE_ENTRY = 3;      // key low, key high, level
    /* The track rides in the top bits of an entry's key, so how many tracks
     * there are is how many bits it is given there. */
    static constexpr uint8_t COURSE_TRACK_BITS = 2;
    static constexpr uint8_t COURSE_TRACKS = 1U << COURSE_TRACK_BITS;
    /* The highest level the console will set. The entry holds a byte, but no
     * game's ladder comes near this, and Course::Ladder::start() brings a
     * stored level past a game's top down to it -- so the cap is only there
     * to refuse a number that can be nothing but a slip of the keyboard. */
    static constexpr uint8_t COURSE_LEVEL_MAX = 63;
    const char* activeAppTitle() const;

    const AppDefinition& appById(const char* id) const;
    void launch(const AppDefinition& app);
    /* True for a game from a card the active player was not given
     * (WasmShelf::mayRun()): the administrator's until given, and never
     * Guest's. openApp() and launch() refuse it; false for every other app,
     * and in a build without card games. */
    bool cardGameRefused(const AppDefinition& app);
    /* The same about the card game that is up -- open, on its splash, or on
     * the page that says why it is not played here -- asked by its file's
     * name (WasmShelf::mayRunFile()), because its entry on the shelf may be
     * another game's since it was opened. The way back from an idle, the
     * look every ten seconds and the end of a splash ask it. */
    bool openCardGameRefused();

    void enterScreenSaver();
    void enterSleep();
    void wakeFromSleep();
    void exitScreenSaver();
    /* For a command on the serial console that opens a screen: wakes the
     * console first, as a touch does. True when a screen may be opened now;
     * false when the lock screen is up, which only the hold on the glass
     * takes down. */
    bool wakeForCommand();
    /* Called on every asleep poll that brought no press: suspends the device
     * once it has slept SystemSuspend::AFTER_ASLEEP_MS with the owner's Deep
     * sleep setting on, and wakes the panel when it comes back. */
    void tickDeepSleep(uint32_t nowMs);
    uint32_t deepSleepDueMs_ = 0;
    /* The panel has been asleep SleepPower::STATION_REST_AFTER_MS: stop the
     * Wi-Fi station until the next wake (Board::restWifi()). */
    void tickStationRest(uint32_t nowMs);
    uint32_t stationRestDueMs_ = 0;

    /* Going idle ends an admin session, exactly as a reboot does.
     *
     * BrainoApp::begin() already refuses to boot into admin, for the reason
     * stated there: the picker's Done button goes home with whatever profile
     * is active, so a remembered admin selection hands out admin without a
     * PIN. An idle timeout is the same fact arriving a different way -- the
     * console was put down, and who picked it up is not something the device
     * knows. Leaving admin active across the saver meant an administrator could open
     * Settings, walk away, and the next person to touch the panel had every
     * switch on it, the per-player game lists and the profile controls, with
     * no PIN asked. The lock screen does not close this: it is an
     * accidental-touch guard and its hold is deliberately not a secret.
     *
     * Dropping on the way IN rather than on the way out is what makes it
     * hold for every exit -- the saver, panel sleep, the Lock button and the
     * lock screen's own timeout all pass through here, and
     * resumeUnderlyingScreen() is left with the one job it has. Guest writes
     * nothing, which is the right thing to be holding until somebody
     * chooses again. */
    void endAdminSessionForIdle();
    /* The same end for a console nobody has been at the controls of while a
     * room played on its phones (idle_): it has not gone idle, so there is no
     * way in or out to do it on, and it is done where the console stands. */
    void endAdminSessionUnderPlay(uint32_t nowMs);
    /* Settings' "Idle after", in the unit idle_ counts in. */
    uint32_t idleAfterMs() { return static_cast<uint32_t>(board_.screenSaverSeconds()) * 1000UL; }

    /* The lock screen -- an accidental-touch guard, nothing to do with the
     * admin PIN. Coming out of the saver or out of panel sleep, a single
     * stray press used to land on whatever screen was underneath, live. Now
     * it lands here instead, and only a deliberate press-and-hold on the
     * unlock target hands the device back.
     *
     * enterLock() is reached from both View::ScreenSaver (panel already lit)
     * and View::Asleep (panel woken by the caller, inside its Watchdog::Pause
     * guard). resumeUnderlyingScreen() is the shared tail that both the old
     * direct-exit paths and the unlock use, so there is one place that decides
     * what you come back to and in which orientation. */
    void enterLock();
    /** Where the Lock button is on whatever screen is up right now. */
    Rect activeLockRect();
    /** Where the mute control is on whatever screen is up right now. */
    Rect activeSpeakerRect();
    /** Where the phone control is, or empty where phones are not offered. */
    Rect activePhoneRect();
    /** Where the rotation lock is, or empty where no pose turns the screen. */
    Rect activeRotateRect();
    /* Lock or free the screen's turning from the header: Auto off, holding the
     * way the device is held now, or Auto on again. */
    void toggleRotationLock();
    /* Mute or unmute from the header, without Settings and without the admin
     * PIN. See the comment on the definition for why that gate is absent. */
    void toggleMute();
    void updateLock(const TouchPoint& touch, uint32_t nowMs);
    void renderLock();
    void resumeUnderlyingScreen();
    /** Unlock target, laid out against the live panel so portrait works. */
    Rect lockButtonRect();
    /** Progress bar under it, same width. */
    Rect lockProgressRect();
    /** 0-100, how far through the hold we are. */
    uint8_t lockProgressPercent(uint32_t nowMs) const;
    void onScreenSaverHit();
    void resetScreenSaverRally(int16_t effW, int16_t effH);
    void renderScreenSaver();
    /* The notice due now, or nullptr. The battery warning wins over a Nearby
     * event: one of them is a nicety, the other is the reason the console is
     * about to switch off. */
    const char* noticeText() const;
    /* Put the notice on the panel, change its words, or take it away. Called
     * once a frame, after the screen has drawn. True when the strip changed
     * hands either way: a notice painted over part of the screen, or that
     * part of the screen painted again. */
    bool settleNotice();
    /* The notice is not on the panel any more, whatever was: another view is
     * taking the whole panel, or the panel is turning. */
    void noticeOffPanel();
    /* A press on the notice puts it away. */
    void dismissNotice(uint32_t nowMs);

    /* Ask for a header-only repaint. Cheap enough to call on every tick that
     * changes a badge; the flag collapses several in one frame into one
     * strip repaint, and a screen already due a full render absorbs it. */
    void requestChromeRender();

    /* Raise, escalate and retire the "charge me" notice. Cheap enough to call
     * every frame -- it reads the cached battery sample and returns early
     * until BATTERY_CHECK_MS has passed. */
    void tickBatteryWarning(uint32_t nowMs);
    /* Raises the "newer firmware exists" notice. Every player sees it, not just
     * the admin: a parent who is not holding the device has no other way to
     * learn, and the wording tells a young player what to do about it. */
    void tickUpdateNotice(uint32_t nowMs);
    /* Words as a notice for `ms`, ahead of whatever else is due: the serial
     * console's `notice`, and anything else at the bench with a line for the
     * person holding the console to read. Empty words take it down. */
    void showBenchNotice(const char* words, uint32_t ms);
    /* Retires it. */
    void tickBenchNotice(uint32_t nowMs);
    void tickPowerMonitor(uint32_t nowMs);

    /* The serial console's `lights` (AppRuntimeLights.cpp): every light the
     * firmware drives, one at a time, each blinking under its own name. */
    struct LightTest {
        bool running = false;
        bool lit = false;
        uint8_t step = 0;        // the one in hand; == steps is the last, everything at rest
        uint8_t steps = 0;       // not counting that last one
        uint8_t stopAfter = 0;
        uint32_t stepMs = 0;     // how long each step is held
        uint32_t stepAtMs = 0;
        uint32_t blinkAtMs = 0;
    };
    LightTest lightTest_;
    void tickLightTest(uint32_t nowMs);
    uint8_t lightTestSteps() const;
    void lightTestDrive(uint8_t step, bool on, char* name, size_t cap);
    void lightTestBegin(uint32_t nowMs);
    void lightTestEnd();

    /* Mark the notice as needing to be looked at again: one has appeared,
     * changed its words or gone. */
    void requestBannerRepaint();
    void composeUpdateNotice();
    /* Looks for a language chosen since the last frame. AppRuntimeNotify.cpp. */
    void tickLanguage();
    Lang::Id languageDrawn_ = Lang::Id::English;

    /* Long enough to read at a glance, and repeated rarely enough that it
     * stays a warning rather than becoming furniture a player learns to ignore.
     * A low battery is not an emergency: it has tens of minutes left at the
     * point the notice first appears. */
    static constexpr uint32_t BATTERY_CHECK_MS = 2000;
    static constexpr uint32_t BATTERY_BANNER_MS = 6000;
    /* Long enough to read a version number and an instruction, and no longer:
     * it repeats daily, so it does not need to be insistent once. */
    static constexpr uint32_t UPDATE_BANNER_MS = 6000;
    static constexpr uint32_t BENCH_NOTICE_MS = 6000;
    static constexpr uint32_t BATTERY_REPEAT_MS = 120000;

    Board board_;
    /* Playable games are drawn through scaledRenderer_; system screens draw
     * through renderer_ directly. See display().
     *
     * The split exists because the two kinds of screen solve the size problem
     * differently. System apps already lay themselves out against the live
     * tft.width()/height(), so a bigger panel simply gives them more room.
     * Playable games are authored against the fixed GAME_CANVAS and position
     * everything by arithmetic on it -- there is no responsive layout to fall
     * back on, so the canvas is stretched to fill the panel instead.
     *
     * textScale is 1, and the reasoning that said 2 was wrong on hardware.
     *
     * The argument for 2 was that this board exists for players who need
     * bigger, plainer text, so text should gain on its boxes rather than
     * merely keep pace. The flaw is that glyph scale is whole-number only:
     * the layout grows ~1.4x here, so 2x is not "a bit bigger", it is 43%
     * bigger than its box, and text overflowed or was truncated across the
     * games. A label that does not fit is not more legible.
     *
     * The value went untested for a while because TftRenderer::drawString
     * forced setTextSize(1), so this 2 never reached the panel -- the games
     * had always drawn at 1x. Fixing that so the launcher could scale its own
     * text let the 2 through for the first time, and it broke every screen at
     * once. Two lessons, both worth keeping: a setting that cannot take effect
     * is not a tested setting, and legibility on this board has to come from
     * layouts that can carry a larger font, not from multiplying the font
     * under a layout that cannot. The launcher does it properly -- it grows
     * its tiles first and only then asks for larger text, and falls back when
     * the label would not fit. */
    Ui::TftRenderer renderer_{board_.display()};
    Ui::ScaledRenderer scaledRenderer_{renderer_, /*textScale=*/1};
    ContentLoader content_;
    GameInstances games_;
    LauncherApp launcher_;
    CarryOnScreen carryOn_;
    SplashScreen splash_;
    CompatibilityScreen compat_;
    /* The app whose screen asked for the Compatibility screen, which its OK
     * goes back to; nullptr when a tile did, and OK goes home. */
    const AppDefinition* compatBack_ = nullptr;
    SearchScreen search_;
    SetupScreen setup_;
    /* The games left, and which one the games' arena holds: the one entry
     * that can still be carried on (engine/KeptGames.h). */
    KeptTable kept_;
    /* A press has reached the game since it was begun. A game opened and
     * left untouched has nothing in it to keep. */
    bool pressedInGame_ = false;
    /* When the screen saver or sleep took the screen away, so the game under
     * it can be told how long it was not running. */
    uint32_t idleSinceMs_ = 0;
    uint8_t course_[COURSE_SLOTS * COURSE_ENTRY] = {};
    uint8_t courseProfile_ = 0;
    uint8_t courseEpoch_ = 0;
    bool courseLoaded_ = false;
    bool courseKept_ = false;       // course_ is what is stored: never Guest's
    Game* activeGame_ = nullptr;
    const AppDefinition* activeApp_ = nullptr;
    /* True only while a playable game is the thing on screen.
     *
     * view_ == View::Game is load-bearing, not redundant. activeApp_ keeps
     * pointing at the last-launched game while the saver, sleep or the lock
     * screen is up -- none of those goes through launch(), so nothing clears
     * it -- and all three lay themselves out against the real panel like any
     * other system view. Without the view check they would inherit the scale
     * of whichever game happened to be open beforehand. */
    bool activeAppIsPlayable() const {
        return view_ == View::Game && activeApp_ != nullptr && activeApp_->isCatalogApp();
    }

    View view_ = View::Game;
    uint32_t heapAtLaunch_ = 0;
    Game* updating_ = nullptr;                 // the screen whose update() is running
    DeferredMove deferredMove_ = DeferredMove::None;
    const AppDefinition* deferredApp_ = nullptr;

    float ssav_bx_ = 160.0f;
    float ssav_by_ = 120.0f;
    float ssav_bvx_ = 2.8f;
    float ssav_bvy_ = 1.6f;
    float ssav_ly_ = 120.0f;
    float ssav_ry_ = 120.0f;
    bool ssav_initialized_ = false;
    View ssavPrevView_ = View::Game;
    /* The press that brought this screen up is not the screen's. */
    TouchSwallow touchSwallow_{TOUCH_DROPOUT_MS};
    /* This frame's keys, polled once at the top of loop(): the navigation key
     * and the typed character, on the boards that have them. On every other
     * board the struct is empty and each question below is a constant false,
     * so loop() reads the same everywhere and the routing folds away where
     * there is nothing to route -- no #if in loop() itself. */
    struct FrameKeys {
#if GUME_HAS_NAV_KEYS
        /* What the keys hold this frame, and whether any of them -- the power
         * key included -- went down since the last. The selector works out
         * the rest from `held` (AppRuntimeSelector.cpp). */
        HeldControls held;
        bool pressedAny = false;
        bool powerPressed = false;
#endif
#if GUME_HAS_KEYBOARD
        char typed = 0;
#endif
        /* Any key at all: for the idle, saver, sleep and alert paths a key is
         * a key, and does exactly what BOOT does there. */
        bool any() const {
            bool pressed = false;
#if GUME_HAS_NAV_KEYS
            pressed = pressed || pressedAny;
#endif
#if GUME_HAS_KEYBOARD
            pressed = pressed || typed != 0;
#endif
            return pressed;
        }
        /* A power key's short press is the Lock button. */
        bool power() const {
#if GUME_HAS_NAV_KEYS
            return powerPressed;
#else
            return false;
#endif
        }
    };
    FrameKeys pollKeys() {
        FrameKeys keys;
#if GUME_HAS_NAV_KEYS
        keys.held = board_.pollControls();
        keys.pressedAny = (keys.held.buttons & ~sel_.prev.buttons) != 0 ||
                          (keys.held.dirs & ~sel_.prev.dirs) != 0 ||
                          (keys.held.power && !sel_.prev.power);
        keys.powerPressed = keys.held.power && !sel_.prev.power;
#endif
#if GUME_HAS_KEYBOARD
        keys.typed = board_.pollTypedChar();
#endif
        return keys;
    }
    /* Hand the typed character to the active screen for its update(), unless
     * the runtime consumed the frame itself; and take it back after, so
     * typedChar() answers 0 at every other moment. */
    void offerKeys(const FrameKeys& keys, bool consumed) {
#if GUME_HAS_KEYBOARD
        frameTyped_ = consumed ? 0 : keys.typed;
#endif
        (void)keys;
        (void)consumed;
    }
    void withdrawKeys() {
#if GUME_HAS_KEYBOARD
        frameTyped_ = 0;
#endif
    }
#if GUME_SAYS_CONTROLS
    /* The screen in words, for a test in an emulator: AppRuntimeControlsLog.cpp. */
    void sayControls();
#endif
    /* What the d-pad's selector asks the routing to do this frame; on a
     * board without keys it asks nothing. */
    static constexpr uint8_t SELECTOR_HOME = 1;
    static constexpr uint8_t SELECTOR_LOCK = 2;
    static constexpr uint8_t SELECTOR_MUTE = 4;
#if GUME_HAS_NAV_KEYS
    /* The d-pad's selector (AppRuntimeSelector.cpp). Everything it does goes
     * through the runtime's own doors -- a touch, BOOT's Home, the padlock's
     * Lock, the speaker's Mute -- which is what its result bits are. */
    struct SelectorState {
        ControlJobs::Assignment jobs{};
        bool jobsReady = false;
        HeldControls prev;               // last frame's keys, in every view
        bool on = false;                 // a control is selected
        bool drawn = false;              // and its ring is on the panel
        bool dirty = false;              // the ring has to be drawn again
        Ui::StopPlacement placement;     // when it is placed (ui/StopPlacement.h)
        bool lockPressed = false;        // the padlock put the panel out: place it afresh
        Focus::Target sel;
        uint8_t moveDir = 0;             // the direction being repeated
        uint32_t repeatAtMs = 0;
        uint32_t restartSinceMs = 0;
        /* A touch the selector is making, one frame at a time: a press held
         * with the button, a tap (a page, a tab), or a drag down a list. */
        enum class Script : uint8_t { None, Hold, Tap, Drag };
        Script script = Script::None;
        uint8_t step = 0;
        int16_t tx = 0, ty = 0, dragDy = 0;
        bool shapesDue = false;          // a new screen: paint the key symbols
        /* Keys were the last thing used, not a finger: a new screen, or a
         * screen naming another control to go on with (Ui::setNextStop()),
         * has the selector on it already (issue 157). */
        bool keys = false;
        bool placeDue = false;
        uint32_t placeDueAtMs = 0;
    };
    SelectorState sel_;
    uint8_t selectorFrame(TouchPoint& touch, const FrameKeys& keys);
    void paintSelector(bool repainted);
    void paintFaceShapes();
    int selectorTargets(Focus::Target* out, int max);
    bool selectorSettingsRect(Rect& out);
    void selectorMove(int dx, int dy);
    void selectorTap(int16_t x, int16_t y);
    void selectorDrag(const Focus::ScrollArea& area, int dy);
    void selectorErase();
    void selectorPaintRing(const Focus::Target& t, bool on);
    void selectorFollowScreen();
    void selectorPlace();
    /* Whatever the selector was pressing is let go, as when a finger takes
     * over: the rest of a press it was making is not delivered. */
    void selectorLetGo() { sel_.script = SelectorState::Script::None; }
    /* A key is pressing something on the screen for the selector, as a
     * finger would: held down, or a tap or drag not finished yet. */
    bool selectorPressing() const { return sel_.script != SelectorState::Script::None; }
#else
    void selectorLetGo() {}
    bool selectorPressing() const { return false; }
#endif
#if GUME_HAS_KEYBOARD
    char frameTyped_ = 0;     /* the same, for a typed character */
#endif

    /* Lock-screen state.
     *
     * lockContactMs_ is what makes the hold usable on a resistive panel: a
     * held press drops below TOUCH_PRESSURE_THRESHOLD intermittently, which is
     * normal rather than a fault, so the timer survives up to
     * LOCK_CONTACT_GRACE_MS of no contact instead of resetting on the first
     * gap. lockPaintedPct_ keeps the frame cheap -- the progress fill is
     * repainted when its width actually changes, not every frame. */
    uint32_t lockHoldStartMs_ = 0;
    uint32_t lockContactMs_ = 0;
    uint32_t lockActivityMs_ = 0;
    /* Set by the Lock button, cleared by resumeUnderlyingScreen(). It is what
     * makes an explicit lock land on the lock screen even for an owner who has
     * switched the wake lock off: they asked for this one. */
    bool lockOnWake_ = false;
    /* Set by endAdminSessionForIdle() when it actually demoted somebody,
     * cleared by resumeUnderlyingScreen(), or by endAdminSessionUnderPlay()
     * for a game that goes on. The screen that was up was drawn
     * for an admin and may be holding admin-only state mid-flight -- the
     * change-PIN pad on Settings is the sharp one: it sits ABOVE that
     * screen's own admin gate, because it is only reachable by an admin, so
     * handing it to whoever comes back would let them set the PIN. Starting
     * the screen over is the same answer the console already gives when a
     * profile changes underneath a screen (refreshAfterProfileChange), and
     * it is honest for the rest too: the scope every screen reads its data
     * from has changed. */
    bool adminEndedByIdle_ = false;
    /* The practice record open for the active game (AppRuntimePractice.cpp):
     * one at a time, static like every screen, written now and then and when
     * the visit ends. */
    union {
        Practice::Log practiceLog_{};
        PlayRecord::File playFile_;   // while one is read and written: AppRuntimeProgress.cpp
    };
    char practiceFile_[16] = {0};   // "" while Guest: nothing is written
    uint16_t practiceKey_ = 0;      // today's key, or this session's
    uint8_t practiceUnwritten_ = 0; // answers since the last write
    bool practiceOn_ = false;
    bool practiceWrite();
    bool practiceRead(uint8_t levels);
    /* The record of ordinary play (AppRuntimeProgress.cpp): what the open
     * game has answered and is not written yet. A few games at once only
     * where Mix Bag is, which asks every quiz's questions; an image with
     * games left out for want of room has four: a level that moves, and
     * Practice beside it. */
    static constexpr uint8_t PROGRESS_GAMES =
        GameBuild::has("mixbag") && GameBuild::has("stateflags") ? 20 : 4;
    PlayRecord::Tally progress_[PROGRESS_GAMES] = {};
    uint8_t progressCount_ = 0;
    PlayRecord::Pause progressPause_; // when it is written
    uint8_t progressPlayer_ = 0;
    uint8_t progressEpoch_ = 0;
    void tickProgress(bool touched);
    void noteProgress();
    void writeProgress();
    /* Auto-rotate (AppRuntimePose.cpp): the layout and half-turn the device's
     * pose last gave, so a change of pose turns the screen once. 0xFF until a
     * pose has been seen. */
    uint8_t poseTurn_ = 0xFF;
    void followPose();
    bool lockHolding_ = false;
    bool lockFullPaint_ = true;
    int16_t lockPaintedPct_ = -1;
    int8_t lockBattDrawn_ = -2;   // the badge on the lock screen: percent, top bit for the charger
    uint8_t ssav_hits_ = 0;
    uint16_t ssav_color_ = 0;
    uint32_t ssav_lastFrameMs_ = 0;
    /* What the saver last painted, so the wordmark and the battery repaint
     * only when they change: the wordmark's colour, and the battery's
     * percentage and box width (-2 is "not painted", -1 being a real value). */
    bool ssav_textDrawn_ = false;
    uint16_t ssav_textColorDrawn_ = 0;
    int8_t ssav_batPctDrawn_ = -2;
    int8_t ssav_batChgDrawn_ = -2;
    int16_t ssav_batBoxW_ = 0;
    /* Where each paddle was last painted, and in what colour; -1 means not
     * painted yet. The paddles repaint only when these change. */
    int16_t ssav_lyDrawn_ = -1;
    int16_t ssav_ryDrawn_ = -1;
    uint16_t ssav_padColorDrawn_ = 0;
    /* The savers that are not Pong, and the clock Pong + clock carries
     * (engine/Savers.h). */
    Savers::State saver_;
    /* The lock screen's flip clock: laid out on the full paint, ticked every
     * frame after it. */
    ClockArt::FlipClock lockClock_;

    uint32_t lastBannerGeneration_ = 0;
    bool bannerNeedsPaint_ = false;
    /* A notice is painted on the panel, and the renderer's paint clip is
     * keeping everything else out of its strip. The two are set and cleared
     * together, in settleNotice() and noticeOffPanel() and nowhere else. */
    bool noticeOnPanel_ = false;
    /* The notice the launcher's header is showing, or nullptr: on the
     * launcher, where its header has room, a notice is drawn there instead
     * of along the bottom (settleNotice()). */
    const char* headerNotice_ = nullptr;
    /* The notice the top bar is showing in its title's place, or nullptr:
     * on any screen that draws a top bar (settleNotice()). */
    const char* topBarNotice_ = nullptr;
    /* The screen that last drew a top bar, and the count it was seen at. */
    const Game* barScreen_ = nullptr;
    uint32_t barDrawsSeen_ = 0;
public:
    const char* topBarNotice() const { return topBarNotice_; }
    /* What kind of screen is up: a game, a pad that asks for the PIN, or
     * neither. The host asks before a phone may press it (ScreenKind.h). */
    ScreenKind::Facts screenUp() const;
private:
    /* Take the bottom strip off the panel, giving the screen the rows it
     * covered back. True if there was one. */
    bool liftStrip();
    void pressNotice(uint32_t nowMs);

    /* Something in the header changed -- the clock or the battery badge --
     * but nothing the screen itself draws. Answered by Game::renderChrome(),
     * which repaints the 30px strip instead of the 240px panel. See
     * requestChromeRender(). */
    bool chromeNeedsPaint_ = false;

    /* The battery warning currently on screen, or nullptr. Points at a string
     * literal, so there is no buffer here to keep in step. */
    const char* batteryBanner_ = nullptr;
    /* Composed rather than pointed at, because it carries a version number.
     * Fixed and on the instance: a String rebuilt here would be a long-lived
     * allocation in the one place CLAUDE.md says not to put one. */
    char updateBanner_[80] = {0};
    bool updateBannerActive_ = false;
    uint32_t updateBannerShownMs_ = 0;
    /* The words showBenchNotice() was given, and for how long. */
    char benchNotice_[64] = {0};
    bool benchNoticeActive_ = false;
    uint32_t benchNoticeShownMs_ = 0;
    uint32_t benchNoticeMs_ = BENCH_NOTICE_MS;
    uint32_t batteryCheckMs_ = 0;
    uint32_t batteryShownMs_ = 0;
    uint32_t batteryHiddenMs_ = 0;
    bool batteryEverHidden_ = false;
    uint8_t batteryWarnLevel_ = 0;   // 0 none, 1 low, 2 critical
    uint32_t lastClockMinute_ = 0;
    uint32_t lastPowerPublishMs_ = 0;
    /* When the console was last used, and by whom: what the saver, sleep and
     * the end of an administrator's session are counted from. */
    IdleClock idle_;
    /* The touch that is down, or has just come up, is a group's answer to a
     * quiz (PhoneLink::Use::answer). */
    bool roomsTouch_ = false;
    uint32_t screenSaverStartMs_ = 0;

    /* The percentage last drawn, so the battery badge updates in real time
     * without waiting for a screen switch. */
    int8_t lastBatteryPercent_ = -1;
    int8_t lastBatteryCharger_ = -1;
    bool lastClockChecked_ = false;
    /* Whether the beacon was on the air when the header was last asked for:
     * the launcher's rune and this console's tag beside it come and go with
     * it. */
    bool lastBeaconActive_ = false;
};
