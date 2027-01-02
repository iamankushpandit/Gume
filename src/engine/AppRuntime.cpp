// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include <WiFi.h>
#include <esp_mac.h>
#include <esp_system.h>
#include <math.h>
#include "engine/NearbyPlay.h"
#include "hal/BleBeacon.h"
#include "hal/LevelSlide.h"
#include "hal/Clock.h"
#include "hal/PhoneLink.h"
#include "hal/PowerMonitor.h"
#include "hal/PanelSize.h"
#include "hal/ScreenOrientation.h"
#include "hal/ScreenPin.h"
#include "hal/ScreenTurns.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"
#include "ui/LauncherLayout.h"
#include "ui/Stops.h"

// Home, Lock and the gear all come from LauncherLayout, so a hit target and
// the glyph Ui paints into it cannot drift apart.

namespace {

/* The question Ui asks before it draws the gear (Ui::setSettingsShownQuery()):
 * may the player holding the device open Settings? The registry answers it,
 * so the gear and launch() follow the one rule. The settings entry is found
 * once; the answer is asked live, so a profile switch is never a frame late. */
Board* s_settingsBoard = nullptr;
const AppDefinition* s_settingsApp = nullptr;
BrainoApp* s_runtime = nullptr;   // for Ui's top-bar notice query

bool settingsOpenToPlayer() {
    return s_settingsBoard == nullptr || s_settingsApp == nullptr ||
           s_settingsApp->availableTo(*s_settingsBoard);
}

}   // namespace

/* Hand every screen the same starting state for text.
 *
 * TftRenderer remembers the glyph size it was last given, which is what lets
 * the launcher ask for larger labels. The cost is that the size outlives the
 * screen that set it: a playable game drawing through ScaledRenderer sets a
 * size on every string, and a system app -- which draws through the same
 * renderer and never asks for a size at all -- would then inherit whatever the
 * last game left behind. That is not hypothetical; it is why text came out
 * enlarged in screens that do no scaling of their own.
 *
 * Resetting here rather than trusting each screen to tidy up after itself
 * makes the whole class of fault impossible: any screen wanting something
 * other than 1x sets it, and no screen can be affected by one that did. */
void BrainoApp::beginScreenPaint() {
    renderer_.setTextSize(1);
}

/* Which renderer a screen draws through, and it is the same question as which
 * orientation it runs in.
 *
 * A playable game that does NOT follow layout is the original contract: it is
 * authored against a fixed 320x240 landscape canvas, forced to landscape by
 * rotationForActiveScreen(), and scaled up on a bigger panel. Every game in
 * the catalog work that way and are unaffected by this.
 *
 * A playable game that DOES follow layout has opted out of both halves at
 * once, and it has to be both or neither. ScaledRenderer::width()/height()
 * report the fixed canvas whatever the panel is doing, so a game that honoured
 * the user's portrait setting while still measuring 320 wide would lay out a
 * third of itself off the right-hand edge of a 240px panel -- and the serial
 * log would look perfectly healthy, which is the same shape as the Settings
 * and Wi-Fi portrait bug CLAUDE.md complains about.
 *
 * So: follows layout => raw renderer, real dimensions, read tft.width() and
 * tft.height() at render time and lay out against them. Never SCREEN_WIDTH,
 * SCREEN_HEIGHT or GAME_CANVAS_*. The cost is that such a game gives up free
 * upscaling on the 4-inch and has to be responsive itself, which is the point
 * rather than a regression. */
Ui::Renderer& BrainoApp::display() {
    if (activeAppIsPlayable() && !activeApp_->followsLayout) {
        return scaledRenderer_;
    }
    return renderer_;
}

void BrainoApp::begin() {
    board_.begin();
    s_settingsBoard = &board_;
    s_settingsApp = &appById("settings");
    Ui::setSettingsShownQuery(settingsOpenToPlayer);
    LauncherLayout::setLettersShownQuery([]() { return s_settingsBoard == nullptr || s_settingsBoard->lettersShown(); });
    s_runtime = this;
    Ui::setTopBarNoticeQuery([]() -> const char* {
        return s_runtime != nullptr ? s_runtime->topBarNotice() : nullptr;
    });
    /* Before anything asks which games a player sees: the old per-index
     * visibility keys are read against the game at each index today. Board
     * cannot know the catalogue, so the runtime hands it over. */
    {
        uint16_t keyAtIndex[PLAYABLE_APP_COUNT];
        for (uint8_t i = 0; i < PLAYABLE_APP_COUNT; ++i) {
            keyAtIndex[i] = playableAppAt(i).visibilityKey().value;   // index i is tile i (check_catalog.py)
        }
        board_.migrateGameVisibility(keyAtIndex, PLAYABLE_APP_COUNT);
    }
    /* Games always render landscape, so the panel's landscape extent is the
     * physical size their fixed canvas has to fill. PanelSize answers it on
     * every platform -- from the profile on a board, from the display found
     * at start-up on the host -- so on a panel that is already canvas-sized
     * this configures a scale of 1.0 and the wrapper becomes a passthrough. */
    scaledRenderer_.configure(PanelSize::landscapeWidth(), PanelSize::landscapeHeight());
    Watchdog::begin();
    PowerMonitor::begin(board_);
    if (!board_.hasTouchCalibration()) {
        board_.runTouchCalibration();
    }
    /* Deliberately not seeded. randomSeed() reads like it improves things and
     * does the reverse on this core: arduino-esp32 defaults random() to the
     * hardware RNG, and randomSeed() switches it to newlib rand() for the rest
     * of the boot. Seeding it from esp_random() -- which is what used to happen
     * here -- bought one good number and then spent the next thirty games on a
     * software PRNG. Leaving it alone keeps every draw hardware-backed. See
     * engine/Entropy.h. */
    content_.begin(board_);
    Clock::begin();
    logBootBanner();
    /* After Board::begin(), which is what brings the beacon up: Nearby play
     * rides on that radio and must not try to arm itself before it exists. */
    NearbyPlay::begin(board_);
    lastBannerGeneration_ = NearbyPlay::bannerGeneration();
    lastClockMinute_ = Clock::minuteKey();
    idle_.start(millis());
    lastBatteryPercent_ = board_.getBatteryPercent();
    lastBatteryCharger_ = board_.batteryCharger();
    /* The two enums are kept numerically identical (see the static_asserts in
     * Ui.cpp), so this is a cast rather than a mapping. It used to be
     * `== Light ? Light : Dark`, written out in three places -- a form that
     * silently collapses every theme that is not Light into Dark the moment a
     * third one exists. */
    Ui::setTheme(static_cast<Ui::Theme>(board_.themeMode()));
    Lang::setCurrent(static_cast<Lang::Id>(board_.language()));
    languageDrawn_ = Lang::current();

    const bool hadPlayers = board_.playerCount() > 0;
    /* First-boot: automatically create default Admin profile with PIN 0000. */
    if (board_.playerCount() == 0 && board_.adminProfileIndex() == Board::GUEST_INDEX) {
        uint8_t adminIdx = board_.addPlayer("Admin");
        board_.setAdminProfileIndex(adminIdx);
        board_.setAdminPin(0);
        Serial.println(adminIdx == 0xFF ? "[boot] No Admin profile: the storage did not take it"
                                        : "[boot] Created default Admin profile with PIN 0000");
    }

    /* Never boot straight into the admin profile. The picker's Done button
     * goes home with whatever profile is already active, so leaving admin
     * selected across a reboot would hand out admin without a PIN -- the one
     * path the PIN is there to close. Guest writes nothing, which is the right
     * thing to be holding until somebody chooses. */
    if (board_.isAdminProfile(board_.activeProfile())) {
        board_.setActiveProfile(Board::GUEST_INDEX);
    }
    /* A finger already on the panel is not a press on the first screen; one
     * that lands while it draws is (TouchSwallow.h). */
    touchSwallow_.read(board_.pollTouch().down, millis());
    firstScreen(hadPlayers);
    /* Keep the tablet on Braino if the administrator said so, or always as
     * its device owner (src/hal/ScreenPin.h). Android takes the pin once
     * Braino is in front, and asks its own question unless Braino is the
     * owner. Nothing on a board or a Linux console. */
    if (ScreenPin::available() &&
        (ScreenPin::owned() || board_.screenPinChoice() == ScreenPin::Choice::Yes)) {
        ScreenPin::pin(true);
    }

    /* After everything that takes memory and keeps it: what is taken once the
     * Wi-Fi driver is in lies behind it, and stays there in the middle of the
     * memory a card game gets when the driver is put away
     * (Board::takeWifiRoomEarly()). */
    board_.beginTimeSync();

    /* The console introduces itself. Synthesised from a phoneme table in
     * BoardAudio.cpp rather than played from a clip -- there is no audio file
     * anywhere in this firmware and there is not going to be one.
     *
     * It goes here, after openProfiles(), for two reasons. It must be the
     * last thing begin() does, because everything above it can block: touch
     * calibration is a wizard, and a phrase armed before it would be a second
     * and a half of speech that finished while the panel was still showing
     * crosshairs. And playSound() only arms a script -- the samples are
     * generated by tickAudio() from the loop -- so the profile picker paints
     * and takes touches all the way through it. */
    board_.playSound(Sound::Boot);
}

void BrainoApp::loop() {
    Watchdog::feed();
#if GUME_SAYS_CONTROLS
    sayControls();   // what the last frame left, before anything asked of this one is answered
#endif
    followPose();   // auto-rotate: AppRuntimePose.cpp
    Ui::setScreenAway(view_ != View::Game);   // before the touch: the host's selector runs in it
    const TouchPoint rawTouch = board_.pollTouch();
    const Board::ButtonEvent boot = board_.pollBootButton();
    const FrameKeys keys = pollKeys();
    /* For the idle, saver and sleep paths below a key is a key: any of them
     * does exactly what BOOT does there. Which key it was matters only to the
     * active screen. */
    const bool keyPress = boot.justPressed || keys.any();
    const uint32_t nowMs = millis();

    TouchPoint touch = rawTouch;
    if (touchSwallow_.read(rawTouch.down, nowMs)) {
        touch = TouchPoint{};
    }

    board_.tickTimeSync();
#if GUME_CARD_GAMES
    tickCardsUpdateCheck();   // AppRuntimeWasm.cpp
#else
    board_.tickUpdateCheck(false, false);
#endif
    board_.tickRadioDuty();   // a no-op unless the station is on demand
    board_.tickRgb();
    /* A level stepped by its minus or plus is stored a second after the
     * last step, or as a finger that held a button lifts (issue 185): the
     * raw finger, since a swallowed one is still on the glass, or a key
     * the selector is pressing with. Its press is put into `touch` only
     * below, so it is asked here as last frame left it; the release it
     * makes is seen a frame late, which is one frame of a second. */
    board_.tickLevels(nowMs, LevelSlide::pressing(rawTouch.down, selectorPressing()));
    /* Gives the BLE controller back a rest after the beacon was switched off
     * (RadioRest.h). */
    BleBeacon::tickRadio();
    board_.tickAudio();
    NearbyPlay::tick(board_);
    tickBatteryWarning(nowMs);
    tickUpdateNotice(nowMs);
    tickBenchNotice(nowMs);
#if GUME_CARD_GAMES
    tickWasmShelf(nowMs);
#endif
    tickLightTest(nowMs);
    tickPowerMonitor(nowMs);
    tickSerialQuery();

    /* A Nearby notice appearing, changing its words or expiring. The place it
     * is in is all that changes, and settleNotice(), below, is all that
     * answers it: nothing else of the screen's has to repaint for one to
     * arrive. This used to ask for the whole panel. */
    if (NearbyPlay::bannerGeneration() != lastBannerGeneration_) {
        lastBannerGeneration_ = NearbyPlay::bannerGeneration();
        bannerNeedsPaint_ = true;
    }

    /* A console being looked for lights its panel, and any press stops it.
     *
     * The wake goes through the ordinary path, so an owner who keeps the
     * hold-to-unlock guard on still gets it -- and that is the right screen to
     * arrive at: the lock screen carries the wordmark and the battery badge,
     * which is exactly what somebody who has just found a device wants, and it
     * returns itself to sleep afterwards.
     *
     * The press is NOT consumed. It stops the noise and then does whatever it
     * was going to do; the lock screen already swallows the press that woke
     * it. Dismissing here rather than inside any one view means every way of
     * ending an alert -- a touch, the BOOT key, or in NearbyPlay its own
     * timeout and Nearby going off -- runs the same restore of the mute
     * switch. */
    if (NearbyPlay::alertActive() &&
        (rawTouch.justPressed || rawTouch.down || keyPress)) {
        NearbyPlay::dismissAlert(board_);
    }
    if (NearbyPlay::alertActive() && view_ == View::Asleep) {
        wakeFromSleep();
    }

    /* The time again, for everything below that asks how long ago something
     * was. A wake above -- this one, or a command's (wakeForCommand()) --
     * takes 120ms and more and notes when it ended, which is later than this
     * frame's own time. Counted from that, the lock screen had been up for 49
     * days: it timed out in the frame that showed it, the panel went dark, and
     * while a console rang the next frame woke it again, three times a
     * second. */
    const uint32_t idleNowMs = millis();
    /* The lock screen's own twelve seconds count from the end of the ringing,
     * or it would go dark in the middle of it and be woken once more. The idle
     * time is left alone: ringing is not use, and must not keep an
     * administrator's session open. */
    if (NearbyPlay::alertActive()) lockActivityMs_ = idleNowMs;

    /* Who has used the console since the last loop (engine/IdleClock.h):
     * somebody at its controls, or, where there are phones, a room playing on
     * them.
     *
     * The BOOT key is a control exactly as a touch is. Leaving it out would
     * mean pressing Home and watching the saver arrive a moment later, because
     * as far as the idle timer was concerned nobody had touched the device
     * since before the press.
     *
     * A group game is played on the phones, and a room playing one for longer
     * than the idle time got the saver and then the lock screen over it. The
     * platform decides what is play (hal/PhoneLink.h) and it is never a phone
     * that has only opened the page or joined. A group's answer to a quiz
     * comes to this loop as a touch, and is play all the same: the phone it
     * came from typed no code, so it is nobody at the controls. All of it is
     * read here, so play wakes no saver, sleep or lock screen. */
    const PhoneLink::Use phones = PhoneLink::takeActivity();
    if (rawTouch.down) roomsTouch_ = phones.answer;   // its release, a loop later, is the same touch
    const bool touched = (rawTouch.down || rawTouch.justPressed || rawTouch.justReleased) && !roomsTouch_;
    idle_.note(touched || boot.down || boot.justPressed || boot.justReleased || keyPress, phones, idleNowMs);

    const Board::IdleAction idlePolicy = board_.idleAction();
    /* View::Locked is excluded along with the two idle views. It runs its own
     * timeout in updateLock(); leaving it in here would re-arm the saver timer
     * against a time that is already past, and the two would fight over the
     * same frame. */
    if (view_ != View::ScreenSaver && view_ != View::Asleep &&
        view_ != View::Locked) {
        if (idle_.idle(idleNowMs, idleAfterMs())) {
            if (idlePolicy == Board::IdleAction::SleepOnly) {
                enterSleep();
            } else {
                enterScreenSaver();
            }
        } else if (idle_.sessionOver(idleNowMs, idleAfterMs()) &&
                   board_.isAdminProfile(board_.activeProfile())) {
            endAdminSessionUnderPlay(idleNowMs);
            /* A game goes on as it stands. Any other screen has gone or starts
             * over, and what touched it is not a touch on what is up now. */
            if (!games_.playable.holds(activeGame_)) touch = TouchPoint{};
        }
    } else if (view_ == View::ScreenSaver &&
               idlePolicy == Board::IdleAction::SaverThenSleep) {
        /* Not while a room plays on: a group game is drawn over the saver, and
         * would go dark in front of them. */
        const uint32_t sleepAfterMs = static_cast<uint32_t>(board_.sleepSeconds()) * 1000UL;
        if (idleNowMs - screenSaverStartMs_ > sleepAfterMs &&
            !idle_.playing(idleNowMs, idleAfterMs() + sleepAfterMs)) {
            enterSleep();
        }
    }

    const uint32_t minuteNow = Clock::minuteKey();
    if (minuteNow != lastClockMinute_) {
        lastClockMinute_ = minuteNow;
        /* The digits alone, where the screen can: a few characters drawn over
         * the old ones, not the header wiped and redrawn once a minute. Not
         * outside a live screen -- requestChromeRender() is what knows that,
         * and it is the fallback. While a notice is in the bar the clock has
         * given way to it, and there is nothing to redraw. */
        const bool inPlace = view_ == View::Game && activeGame_ != nullptr &&
                             !chromeNeedsPaint_ &&
                             (beginScreenPaint(), activeGame_->renderClock(*this));
        if (!inPlace) {
            requestChromeRender();
        }
    }

    /* Keep the battery badge live rather than only correct at a screen change.
     *
     * Header-only, like the clock above it. This was the worst of the three
     * full repaints: the percentage crosses a boundary far more often than the
     * cell actually discharges -- see Board::getBatteryPercent() -- so the
     * panel was being wiped every couple of seconds, on every screen, for a
     * badge 22 pixels wide. */
    const int8_t percentNow = board_.getBatteryPercent();
    const int8_t chargerNow = board_.batteryCharger();
    if (percentNow != lastBatteryPercent_ || chargerNow != lastBatteryCharger_) {
        lastBatteryPercent_ = percentNow;
        lastBatteryCharger_ = chargerNow;
        requestChromeRender();
    }

    /* The check mark beside the clock: the time was checked, or has not been
     * since this start. A console whose clock was right already sees no new
     * minute when the answer comes. */
    if (Clock::checked() != lastClockChecked_) {
        lastClockChecked_ = Clock::checked();
        requestChromeRender();
    }

    /* The beacon comes on the air a moment after it is switched on, and goes
     * when it is switched off, whatever screen did it: the launcher header's
     * rune and this console's tag beside it follow, header-only. */
    const bool beaconNow = BleBeacon::active();
    if (beaconNow != lastBeaconActive_) {
        lastBeaconActive_ = beaconNow;
        requestChromeRender();
    }

    if (view_ == View::Asleep) {
        /* The swallowed touch: the press on the padlock that put the panel to
         * sleep is still down a poll later, and read raw it woke it again. */
        if (touch.justPressed || touch.down || keyPress) {
            wakeFromSleep();
        } else {
#if GUME_CARD_GAMES
            tickCardGameAsleep(nowMs);   // before the device is stopped with it open
#endif
            tickStationRest(nowMs);
            tickDeepSleep(nowMs);
        }
    } else if (view_ == View::Locked) {
        /* The swallowed touch, not the raw one: the press that lit the panel
         * has to be released before a hold can start.
         *
         * The BOOT key is deliberately not offered here. This screen is the
         * accidental-touch guard, and a button pressed through the side of a
         * bag is exactly the accident it exists to catch -- a key that
         * dismissed it would be a hole in the one thing it does. Unlocking
         * stays the deliberate hold on the panel. */
        updateLock(touch, idleNowMs);
    } else if (view_ == View::ScreenSaver) {
        if (touch.justPressed || keyPress) {
            exitScreenSaver();
        } else if (nowMs - ssav_lastFrameMs_ >= 40) {
            ssav_lastFrameMs_ = nowMs;
            beginScreenPaint();
            renderScreenSaver();
        }
    } else if (activeGame_ != nullptr) {
        /* The top bar -- home, gear, lock, clock, badges -- is drawn through
         * the raw renderer, because it is shared chrome sized against the real
         * panel rather than part of any game's canvas. Its hit rects and the
         * touch coordinates tested against them must therefore stay in that
         * same physical space, not display()'s, which is scaled while a
         * playable game is active. */
        /* A screen with its own header has no Home and no gear: its PIN pad's
         * Back sits in that corner, and a press on it used to go Home. */
        Rect ownLock{}, ownSpeaker{};
        const bool topBar = activeGame_ != &launcher_ &&
                            !activeGame_->headerControls(static_cast<int16_t>(renderer_.width()),
                                                         static_cast<int16_t>(renderer_.height()),
                                                         ownLock, ownSpeaker);
        const Rect settingsButton = LauncherLayout::topBarSettingsRect(renderer_.width());
        const Rect homeButton = LauncherLayout::topBarHomeRect();
        const Rect lockButton = activeLockRect();
        const Rect speakerButton = activeSpeakerRect();
        const Rect phoneButton = activePhoneRect();
        const Rect rotateButton = activeRotateRect();
        /* BOOT is Home. It is consumed here, above the active screen's
         * update(), for the same reason the Home glyph is: a screen that also
         * saw the press would act on it, and the player would find it done on
         * their way back.
         *
         * On the launcher it is not consumed at all -- you are already home,
         * and taking the frame would drop a simultaneous touch for no gain.
         *
         * This fires on the press rather than the release because a Home key
         * that waits to see how long you held it feels broken. The cost is
         * that a future hold gesture cannot be layered on top without moving
         * this to the release edge first; hal/BoardButton.cpp says the same
         * thing from the other end. */
        /* On a board with keys, the d-pad's selector runs here, above the
         * routing, and does everything through it: a press is a touch at the
         * selected control (it replaces the frame's `touch`), and Home, Lock
         * and Mute come back as bits for the same branches BOOT, the power
         * key and the speaker's tap already take (AppRuntimeSelector.cpp).
         *
         * A power key's short press is the Lock button, consumed up here for
         * the reason Lock's tap is, and on the launcher too, which has a Lock
         * badge of its own. Like BOOT it is a shortcut and nothing more: it
         * wakes a sleeping panel and dismisses the saver exactly as any key
         * does (above), and it does nothing on the lock screen, which takes no
         * key at all. */
#if GUME_HAS_NAV_KEYS
        const uint8_t selectorJobs = selectorFrame(touch, keys);
#else
        const uint8_t selectorJobs = 0;
#endif
        /* Which control a press is on, asked after the selector has put its
         * own touch in the frame's place and never before: worked out above
         * it, the d-pad's press on the padlock and the speaker was lost
         * (launcher_header_test.cpp holds the order). On the launcher's header
         * the controls stand close together, and a press is the nearest one's
         * (LauncherLayout::pressAt()). */
        const bool onLauncher = activeGame_ == &launcher_;
        const LauncherLayout::Press headerPress =
            onLauncher && touch.justPressed
                ? LauncherLayout::pressAt(board_.layoutMode(), static_cast<int16_t>(renderer_.width()),
                                          launcher_.nameButton(), touch.x, touch.y)
                : LauncherLayout::Press::None;
        const auto pressed = [&](LauncherLayout::Press what, const Rect& r, int16_t slop) {
            return onLauncher ? headerPress == what : r.w > 0 && r.contains(touch.x, touch.y, slop);
        };
        const bool powerLock = keys.power() || (selectorJobs & SELECTOR_LOCK) != 0;
        const bool homeKey = !powerLock &&
                             (boot.justPressed || (selectorJobs & SELECTOR_HOME) != 0);
        /* While a notice is the strip along the bottom, Home's key puts it
         * away and does not go Home: a console with no touch panel has
         * nothing to press the strip with, and what it covers is out of reach
         * until it goes. A notice in the top bar or in a screen's own place
         * for one -- every notice today -- covers nothing, and there the key
         * is Home. */
        const bool noticeAway = homeKey && noticeOnPanel_;
        Rect noticeAt{};
        const bool bootHome = homeKey && !noticeAway && activeGame_ != &launcher_;
        const bool keyMute = !powerLock && !homeKey && (selectorJobs & SELECTOR_MUTE) != 0;
        offerKeys(keys, bootHome || powerLock || keyMute || noticeAway);
        if (powerLock) {
            lockAndSleepNow();
        } else if (noticeAway) {
            dismissNotice(nowMs);
        } else if (bootHome) {
            goHome();
        } else if (keyMute) {
            toggleMute();
        } else if (touch.justPressed && topBarNotice_ != nullptr && activeGame_ != &launcher_ &&
                   Ui::topBarNoticeRect().contains(touch.x, touch.y)) {
            /* The notice in the top bar's title slot: taken above the screen,
             * like Home beside it. */
            pressNotice(nowMs);
            touchSwallow_.change();
            selectorLetGo();
        } else if (touch.justPressed && headerNotice_ != nullptr && activeGame_ != nullptr &&
                   activeGame_->noticeRect(*this, noticeAt) &&
                   noticeAt.contains(touch.x, touch.y)) {
            /* The notice in the screen's own place for one: the screen never
             * sees the press. */
            pressNotice(nowMs);
            touchSwallow_.change();
            selectorLetGo();
        } else if (touch.justPressed && noticeOnPanel_ &&
                   Ui::notificationRect(renderer_.width(), renderer_.height())
                       .contains(touch.x, touch.y)) {
            /* A press on a notice puts it away, and does nothing else. It is
             * taken up here, above the screen, for the reason Home and Lock
             * are: the notice lies over the bottom of the screen, and a press
             * that also reached the screen would press whatever is under it,
             * which the player cannot see. The rest of the press is swallowed
             * as well, so the button under the strip is not handed the
             * release of a press it never saw begin -- and that goes for a
             * press the d-pad's selector was making, which is let go here.
             *
             * No slop. A strip that took presses from just above itself would
             * be taking them from the controls it lies beside. */
            pressNotice(nowMs);
            touchSwallow_.change();
            selectorLetGo();
        } else if (topBar && Ui::settingsShown() &&
            touch.justPressed && settingsButton.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* Only where the gear is drawn: for anyone but the admin the slot
             * is empty, and a press there belongs to the screen. */
            openSettings();
        } else if (topBar && touch.justPressed && homeButton.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            goHome();
        /* Above the screen's own update(), so the tap that locks is consumed
         * here and cannot also press whatever it landed on -- the user would
         * find it done when they unlocked. Home is tested first: their touch
         * slop overlaps even though the glyphs do not, and the older target
         * keeps the ambiguous pixels. */
        /* The phone control, taken before its neighbour: the speaker's slop
         * reaches over the phone's near edge, and what is drawn under a
         * finger wins. Past its own edge the slop is shared as ever. */
        } else if (touch.justPressed && pressed(LauncherLayout::Press::Phone, phoneButton, 0)) {
            PhoneLink::open();
        /* The rotation lock likewise: the last control, its neighbour's slop
         * reaching over its near edge. */
        } else if (touch.justPressed && pressed(LauncherLayout::Press::Rotate, rotateButton, 0)) {
            toggleRotationLock();
        /* An empty rect is a screen showing no padlock (Game::headerControls),
         * and with the slop it would still catch the corner. */
        } else if (touch.justPressed &&
                   pressed(LauncherLayout::Press::Lock, lockButton, TOUCH_HIT_SLOP)) {
            lockAndSleepNow();
        /* Mute is consumed up here for the same reason Home, the gear and
         * Lock are: a tap that also reached the screen would press whatever
         * sat under the speaker, and the player would find it done. */
        } else if (touch.justPressed && Board::hasSound() &&
                   pressed(LauncherLayout::Press::Speaker, speakerButton, TOUCH_HIT_SLOP)) {
            toggleMute();
        } else if (touch.justPressed &&
                   pressed(LauncherLayout::Press::Phone, phoneButton, TOUCH_HIT_SLOP)) {
            PhoneLink::open();
        } else if (touch.justPressed &&
                   pressed(LauncherLayout::Press::Rotate, rotateButton, TOUCH_HIT_SLOP)) {
            toggleRotationLock();
        } else if (activeAppIsPlayable() && !activeApp_->followsLayout) {
            /* Below the chrome, a fixed-canvas game hit-tests against its own
             * 320x240 space, so the physical press has to be mapped back into
             * that space or every target lands where the content used to be
             * rather than where it is drawn. The inverse of ScaledRenderer's
             * transform, and a no-op when the panel is canvas-sized.
             *
             * A game that follows layout draws through the raw renderer at the
             * panel's real size, so it must NOT be mapped -- the transform
             * that keeps a fixed-canvas game honest is exactly what would
             * break an adaptive one. The two have to be decided by the same
             * flag as display(), or a game gets real pixels to draw on and
             * canvas coordinates to hit-test with, which is the bug this
             * comment describes, arrived at from the opposite direction. */
            Ui::setStopsCanvas(&scaledRenderer_);
            TouchPoint gameTouch = touch;
            gameTouch.x = scaledRenderer_.toCanvasX(touch.x);
            gameTouch.y = scaledRenderer_.toCanvasY(touch.y);
            if (gameTouch.justPressed) {
                pressedInGame_ = true;      // there is now something to keep
            }
            updating_ = activeGame_;
            activeGame_->update(*this, gameTouch);
            updating_ = nullptr;
        } else {
            Ui::setStopsCanvas(nullptr);
            if (touch.justPressed) {
                pressedInGame_ = true;
            }
            updating_ = activeGame_;
            activeGame_->update(*this, touch);
            updating_ = nullptr;
        }
        tickProgress(touch.down);   // what the game says was answered or finished
        runDeferredMove();
        withdrawKeys();
        /* The runtime asks Carry on / New game on its own screen, drawn as
         * the game it stands in front of; this is where it reads the answer.
         * A no-op on every other screen, and after a press the chrome took. */
        settleCarryOn();
        settleSplash();
        settleCompatibility();
        settleSetup();
        tickLanguage();
        /* Whether the screen, or its chrome, painted this frame: the
         * selector's ring was painted over if so, and goes back on after. */
        bool repainted = false;
        if (activeGame_ != nullptr && activeGame_->needsRender()) {
            beginScreenPaint();
            activeGame_->render(*this);
            activeGame_->clearDirty();
            repainted = true;
            /* A full render redraws the header on its way past, so a chrome
             * request raised earlier in this same frame is already served. */
            chromeNeedsPaint_ = false;
        } else if (chromeNeedsPaint_ && activeGame_ != nullptr) {
            beginScreenPaint();
            if (activeGame_->renderChrome(*this)) {
                chromeNeedsPaint_ = false;
                repainted = true;
            } else {
                /* The screen cannot do it in isolation. Fall back rather than
                 * leave a stale badge: the full repaint lands next frame and
                 * clears the flag on its way through the branch above. */
                activeGame_->requestRender();
            }
        }
        /* After the screen, never before: the notice is painted over what the
         * screen has just drawn. Neither branch above has to tell it anything
         * -- a repaint of the screen or of its chrome draws the notice too, or
         * cannot land on its strip. It says when its place was painted or
         * changed hands, which the selector has to hear: the
         * control it was on may be under a notice now, or have come back. */
        if (settleNotice()) {
            repainted = true;
        }
#if GUME_HAS_NAV_KEYS
        paintSelector(repainted);
#endif
    }

#if GUME_HAS_NAV_KEYS
    /* In every view, so a key that woke the panel or dismissed the saver is
     * not taken as a fresh press on the frame after. */
    sel_.prev = keys.held;
#endif
    const uint32_t workMs = millis() - nowMs;
    Watchdog::recordFrameWork(workMs);
    const uint32_t budgetMs = (view_ == View::Asleep) ? SLEEP_POLL_MS
                                                      : FRAME_BUDGET_MS;
    if (workMs < budgetMs) {
        delay(budgetMs - workMs);
    } else {
        delay(1);
    }
}

/* What the battery diagnostic cannot find out for itself. Once a second, from
 * RAM: the task that books the time reads the last one published, so nothing
 * here is on its schedule and nothing there touches the runtime. */
void BrainoApp::tickPowerMonitor(uint32_t nowMs) {
    if (nowMs - lastPowerPublishMs_ < 1000) return;
    lastPowerPublishMs_ = nowMs;
    PowerMonitor::Activity a;
    a.activity = view_ == View::Asleep        ? PowerLedger::Activity::Asleep
                 : view_ == View::ScreenSaver ? PowerLedger::Activity::Saver
                 : view_ == View::Locked      ? PowerLedger::Activity::Locked
                                              : PowerLedger::Activity::Awake;
    a.lampPercent = board_.lampPercent();
    a.wifi = WiFi.status() == WL_CONNECTED;
    a.bluetooth = BleBeacon::active() || NearbyPlay::active();
    PowerMonitor::publish(a);
}

void BrainoApp::requestChromeRender() {
    /* Only a live screen has chrome to repaint. The saver, sleep and the lock
     * screen each own the whole panel and paint their own status on their own
     * cadence -- the lock screen tracks its battery badge in lockPaintedPct_ --
     * so a badge change must not reach in and draw a top bar over them. */
    if (view_ != View::Game || activeGame_ == nullptr) {
        return;
    }
    chromeNeedsPaint_ = true;
}

void BrainoApp::applyRotation(uint8_t rotation) {
    if (board_.displayRotation() != rotation) {
        /* The bottom of the panel is about to be somewhere else, and the
         * driver drops its viewport when it turns. A notice that is up is
         * painted again where the bottom now is, after the screen. */
        noticeOffPanel();
        board_.setDisplayRotation(rotation);
    }
    /* The game canvas follows the panel: the landscape canvas on a landscape
     * panel, its turned twin on a portrait one. Only a game that plays in
     * portrait is ever drawn on the second (rotationForActiveScreen() keeps
     * every other one landscape), and fitting it again costs a few divides. */
    const bool portrait = (rotation & 1) != (BOARD.panel.landscapeRotation & 1);
    if (portrait) {
        scaledRenderer_.configure(PanelSize::landscapeHeight(), PanelSize::landscapeWidth(),
                                  GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
    } else {
        scaledRenderer_.configure(PanelSize::landscapeWidth(), PanelSize::landscapeHeight());
    }
    touchSwallow_.change();
}

uint8_t BrainoApp::effectiveRotation(bool landscape) {
    /* Which quarter-turn is "landscape" depends on where the board puts its
     * USB socket, so both come from the board profile.
     *
     * Which way up the board sits depends on the case it was put in, so that
     * half comes from the owner. Half a turn keeps landscape landscape and
     * portrait portrait, which is why it can be added here, underneath every
     * caller, without any of them learning a third answer.
     *
     * And a screen that cannot turn -- a television, the Raspberry Pi's only
     * screen -- is landscape and unflipped whatever was stored: a Pi that
     * kept Portrait or a flip from before its Settings lost the control would
     * otherwise have no way back but a factory reset. Board::layoutMode() and
     * screenFlipped() already answer that way there, so every caller passes
     * landscape and no flip; the rule is stated here too because this is the
     * one function that turns the panel. Nothing stored is rewritten. */
    return ScreenOrientation::rotation(ScreenTurns::possible(), landscape, board_.screenFlipped(),
                                       BOARD.panel.landscapeRotation,
                                       BOARD.panel.portraitRotation);
}

/* The orientation settings changed while a screen is up. Settings and the
 * serial console both land here, so a flip is seen the moment it is chosen
 * rather than on the way out of the screen it was chosen on.
 *
 * Nothing happens when the screen that is up does not turn: Settings is
 * always landscape, so choosing Portrait from it changes the launcher it
 * returns to and nothing in front of the owner. Repainting -- and swallowing
 * a touch -- for that would be a flash that answers no question. The saver,
 * sleep and the lock screen are left alone too; resumeUnderlyingScreen()
 * applies the rotation when they hand back. */
void BrainoApp::applyOrientation() {
    if (view_ != View::Game || activeGame_ == nullptr) {
        return;
    }
    const uint8_t rotation = rotationForActiveScreen();
    if (board_.displayRotation() == rotation) {
        return;
    }
    applyRotation(rotation);
    activeGame_->requestRender();
}

/* One place that decides orientation, because it used to be three and one of
 * them was wrong.
 *
 * Playable games are authored against a fixed 320x240 landscape canvas and are
 * always landscape. The launcher (activeApp_ == nullptr) and the system apps
 * that opted into followsLayout honour the user's layout setting.
 *
 * launch() had this right. wakeFromSleep() and exitScreenSaver() both tested
 * `activeApp_ != nullptr` instead -- true for *every* launched app, including
 * Profiles and System Info, which both follow layout -- so returning from the
 * screen saver or from sleep forced those two screens to landscape and left
 * them there. Boot into Profiles in Vertical layout was correct; idle until the
 * saver came on, then touch, and it came back landscape. */
uint8_t BrainoApp::rotationForActiveScreen() {
    /* A playable game with a portrait layout (Game::playsInPortrait()) follows
     * the layout too, on its portrait canvas: applyRotation() fits the canvas
     * to whichever way the panel is turned. */
    const bool followsLayout = (activeApp_ == nullptr) || activeApp_->followsLayout ||
                               (activeGame_ != nullptr && activeGame_->playsInPortrait());
    return effectiveRotation(!followsLayout ||
                             board_.layoutMode() != Board::LayoutMode::Vertical);
}

void BrainoApp::leaveActiveGame() {
    if (activeGame_ == nullptr) {
        applyPlayerLook();
        return;
    }
    const char* leaving = Watchdog::context();
    board_.settleLevels();   // a level stepped and not stored yet is stored now
    /* A join request belongs to the visit it was made for: taken, or not,
     * it goes when that screen does (settleCarryOn() sets it afresh). */
    asking_join_ = false;
    joinFrom_[0] = '\0';
    joinApp_ = nullptr;
    noteGameLeft();     // before end(): the question is about the game as it stood
    activeGame_->end(*this);
    if (practiceOn_) practiceEnd();   // a visit the game did not close is closed for it
    noteProgress();     // a game may answer and leave in one frame
    writeProgress();
    /* A system screen lives in the arena only while it is open: destroyed
     * here, after end(), and before the heap is compared below. See
     * engine/ScreenArena.h. */
    if (games_.systemScreens.holds(activeGame_)) {
        games_.systemScreens.close();
    }
    activeGame_ = nullptr;
    activeApp_ = nullptr;
    /* What the screen said about its board goes with the screen. */
    Ui::clearBoardStops();
    Ui::clearOverlayStops();
    Ui::setLockStops(Rect{0, 0, 0, 0});
    Ui::setPageOn(Rect{0, 0, 0, 0});
    Ui::setWrapStops(false);
    Ui::setNextStop(Rect{0, 0, 0, 0});
    Ui::screenChanged();   // for a selector, which must not go by the title
    Watchdog::noteScreenLeft(leaving, heapAtLaunch_);
    applyPlayerLook();   // the player may have changed: theme before the next paint
}

void BrainoApp::goHome() {
    if (setupTakesHome()) return;   // during the setup, Home is one step back
    if (deferMove(DeferredMove::Home, nullptr)) return;
    launcher_.cameFrom(activeApp_ != nullptr ? activeApp_->id() : nullptr);
    leaveActiveGame();
    NearbyPlay::setActiveApp(board_, nullptr);
    Watchdog::setContext("Launcher");
    activeGame_ = &launcher_;
    activeApp_ = nullptr;
    view_ = View::Game;
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    activeGame_->begin(*this);
    /* A SCREEN TRANSITION IS ALWAYS A WHOLE-SCREEN REPAINT.
     *
     * Every screen is a static instance reused for the life of the device, so
     * it arrives here carrying the dirty flags the LAST visit left behind --
     * and the last thing that visit did was clearDirty(). Without this, a
     * screen whose begin() happens to call only markDirty() renders without
     * its renderStatic(), which is where both Ui::clear() and the top bar
     * live: no chrome, and the previous screen still showing underneath it.
     *
     * It belongs here rather than in each begin(). Fourteen screens would each
     * have to remember, and the one that forgot would be found by eye on a
     * panel rather than by any build. Partial repaint is an optimisation
     * WITHIN a screen's lifetime; entering one is not the place to be greedy. */
    activeGame_->requestRender();
    beginScreenPaint();
    activeGame_->render(*this);
    activeGame_->clearDirty();
    offerTour();
}

void BrainoApp::relaunchActiveGame() {
    if (activeGame_ != nullptr) {
        /* Begun again is another screen to the selector, too. */
        Ui::setNextStop(Rect{0, 0, 0, 0});
        Ui::screenChanged();
        activeGame_->begin(*this);
        pressedInGame_ = false;     // begun again: nothing in it yet
        applyPlayerLook();          // the picker may have been showing a player's
        /* Same reasoning as launch() and goHome(): starting a screen over is a
         * whole-screen repaint, and this one does not even render here -- it
         * leaves that to the next loop iteration, which would otherwise use
         * whatever flags the previous frame left. */
        activeGame_->requestRender();
    }
}

bool BrainoApp::deferMove(DeferredMove move, const AppDefinition* app) {
    if (updating_ == nullptr || !games_.systemScreens.holds(updating_)) return false;
    deferredMove_ = move;     // the last one asked for wins, as it would have
    deferredApp_ = app;
    return true;
}

void BrainoApp::runDeferredMove() {
    const DeferredMove move = deferredMove_;
    const AppDefinition* app = deferredApp_;
    deferredMove_ = DeferredMove::None;
    deferredApp_ = nullptr;
    switch (move) {
        case DeferredMove::None:
            return;
        case DeferredMove::Home:
            goHome();
            return;
        case DeferredMove::Launch:
            if (app != nullptr) launch(*app);
            return;
        case DeferredMove::Setup:
            showSetup();
            return;
    }
}

void BrainoApp::openSettings() {
    if (setupTakesHome()) return;   // Wi-Fi's own way back, when the setup opened it
    /* From a screen Settings opens, back on the button that opens it. */
    SettingsApp::cameFrom(activeApp_ != nullptr ? activeApp_->id() : "");
    launch(appById("settings"));
}

void BrainoApp::openWifi() {
    launch(appById("wifi"));
}

void BrainoApp::openNearby() {
    launch(appById("nearby"));
}

void BrainoApp::openProfiles() {
    launch(appById("profiles"));
}

const char* BrainoApp::activeAppTitle() const {
    if (activeGame_ == &launcher_) {
        return "Launcher";
    }
    return activeApp_ != nullptr ? activeApp_->title() : "Game";
}

const AppDefinition& BrainoApp::appById(const char* id) const {
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        if (strcmp(APP_REGISTRY[i].id(), id) == 0) {
            return APP_REGISTRY[i];
        }
    }
    return APP_REGISTRY[APP_REGISTRY_COUNT - 1];
}
