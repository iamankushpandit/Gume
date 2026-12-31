// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "hal/Clock.h"

#include <math.h>
#include "AppVersion.h"
#include "hal/RadioDuty.h"
#include "hal/SleepPower.h"
#include "hal/SystemSuspend.h"
#include "hal/Watchdog.h"
#include "ui/Stops.h"

/* See the comment on the declaration: idle ends an admin session, for the
 * same reason a reboot does. Both idle entries call it, so there is no way
 * into the saver, into panel sleep or through the Lock button that keeps
 * admin alive. A theme being tried on for a player goes with the session,
 * before the saver or the lock screen is drawn in it. */
void BrainoApp::endAdminSessionForIdle() {
    writeProgress();   // whoever played: a console put down is often switched off next
    if (!board_.isAdminProfile(board_.activeProfile())) return;
    board_.setActiveProfile(Board::GUEST_INDEX);
    adminEndedByIdle_ = true;
    applyPlayerLook();
}

/* A room is playing on its phones, so the console is awake, and nobody has
 * been at its controls for the idle time. The session ends as it would have
 * with nobody there, but with no saver, no dark panel and no lock screen put
 * in front of the room. A group game is drawn over all of this and goes on.
 *
 * What is under it, or on the screen by itself:
 *
 *   - A game goes on as it stands, as Guest's. There is nothing of the
 *     administrator's in one to guard, and it may be the quiz the room is
 *     buzzing in on. Its practice record is closed: what is answered from here
 *     is not the administrator's.
 *   - Anything else is what a wake from idle makes of it
 *     (resumeUnderlyingScreen()): one of the administrator's own screens, or a
 *     game from a card, goes Home; another screen is started over; a setup is
 *     put away, or asks for the PIN. */
void BrainoApp::endAdminSessionUnderPlay(uint32_t nowMs) {
    idle_.sessionEnded(nowMs);
    endAdminSessionForIdle();
    if (games_.playable.holds(activeGame_)) {
        adminEndedByIdle_ = false;   // answered here: nothing is started over later
        if (practiceOn_) practiceBegin(practiceLog_.levels);
        requestChromeRender();       // the gear goes with the session
        return;
    }
    ssavPrevView_ = view_;
    idleSinceMs_ = nowMs;
    resumeUnderlyingScreen();
}

void BrainoApp::enterScreenSaver() {
    /* First, before the panel is turned or drawn on: the Linux host's d-pad
     * selector also runs in the middle of a frame. Told only as the next loop
     * began, it took the saver's own shapes for the game's controls, went to
     * one, and kept that as the place to come back to -- so after the lock
     * screen the ring was on whichever answer lay nearest. */
    Ui::setScreenAway(true);
    board_.settleLevels();
    noticeOffPanel();
    endAdminSessionForIdle();
    board_.setRgbColor(0, 140, 255);
    /* Only a live screen is worth remembering. Coming back here from the lock
     * screen -- which happens when nobody unlocks in time -- must not
     * overwrite what we were doing with View::Locked. */
    if (view_ == View::Game) {
        ssavPrevView_ = view_;
        idleSinceMs_ = millis();
    }
    applyRotation(effectiveRotation(board_.layoutMode() != Board::LayoutMode::Vertical));
    Watchdog::setContext("ScreenSaver");
    view_ = View::ScreenSaver;
    screenSaverStartMs_ = millis();
    ssav_initialized_ = false;
}

void BrainoApp::enterSleep() {
    Ui::setScreenAway(true);   // first: see enterScreenSaver()
    board_.settleLevels();
    noticeOffPanel();
    endAdminSessionForIdle();
    if (view_ == View::Game) {
        ssavPrevView_ = view_;
        idleSinceMs_ = millis();
    }
    board_.setRgbColor(0, 0, 0);
    board_.displaySleep();
    /* After the panel, so the last thing drawn went over SPI at full speed.
     * Nothing is drawn at the lower clock: wakeFromSleep() puts it back
     * before the panel wakes. */
    SleepPower::lowerClock();
    Watchdog::setContext("Asleep");
    view_ = View::Asleep;
    deepSleepDueMs_ = millis() + SystemSuspend::AFTER_ASLEEP_MS;
    stationRestDueMs_ = millis() + SleepPower::STATION_REST_AFTER_MS;
}

/* Asleep for a while: the Wi-Fi station goes off until the next wake. Not at
 * once, so a console put down for a moment comes back still on the network;
 * a wake before the deadline never stopped anything. Asked again every poll
 * rather than once, and Board answers nothing when it is already resting or
 * there is no station to stop -- no Wi-Fi configured, or the platform
 * (the Linux host) handles its own radio. */
void BrainoApp::tickStationRest(uint32_t nowMs) {
    if (board_.wifiResting()) return;
    if (static_cast<int32_t>(nowMs - stationRestDueMs_) < 0) return;
    board_.restWifi(WifiAway::Sleep);
    /* A station that would not stop is not retried every 100 ms. */
    stationRestDueMs_ = nowMs + SleepPower::STATION_REST_AFTER_MS;
}

/* The panel has been dark for a while and nobody has touched it: stop the
 * whole device rather than keep a processor polling for a touch that is not
 * coming. Only the platform knows how, and whether it can at all
 * (SystemSuspend.h); the ESP32 boards say no, so this never fires there.
 *
 * A wake from suspend is a wake: the panel comes back through the ordinary
 * wakeFromSleep(), so the lock screen and everything resumeUnderlyingScreen()
 * decides apply exactly as after a touch. The admin session already ended on
 * the way into sleep. */
void BrainoApp::tickDeepSleep(uint32_t nowMs) {
    if (!SystemSuspend::supported() || !board_.deepSleepEnabled()) return;
    if (static_cast<int32_t>(nowMs - deepSleepDueMs_) < 0) return;
    bool suspended = false;
    {
        Watchdog::Pause guard;   // it sleeps for as long as nobody presses power
        suspended = SystemSuspend::enter();
    }
    if (!suspended) {
        deepSleepDueMs_ = millis() + DEEP_SLEEP_RETRY_MS;
        return;
    }
    wakeFromSleep();
}

/* Both wake paths keep the panel wake inside the Watchdog::Pause guard:
 * Board::displayWake() blocks ~120ms for the ILI9341 guard time, which is
 * otherwise indistinguishable from a stalled loop. */
void BrainoApp::wakeFromSleep() {
    /* lockOnWake_ is the Lock button asking for this one: an owner who has
     * switched the wake lock off still gets the lock screen when they press
     * Lock themselves, because that press is the request. */
    const bool lock = board_.wakeLockEnabled() || lockOnWake_;
    {
        Watchdog::Pause guard;
        /* Full clock before anything is drawn, and the station started
         * before the screen comes back, so the join is under way while the
         * owner unlocks. The join itself is the state machine's and does not
         * block. */
        SleepPower::restoreClock();
        /* Where the station is on demand, waking the panel is not work for
         * it: Board::tickRadioDuty() starts it when something is due. */
        if (!RadioDuty::stationOnDemand()) board_.wakeWifi(WifiAway::Sleep);
        board_.displayWake();
        /* The lock screen's first paint goes inside the guard as well. The
         * panel has to be painted in the same frame it lights -- otherwise it
         * shows the live screen underneath for a frame, which is the exact
         * leak this feature exists to close -- and a full repaint on top of
         * the 120ms panel wake is a known-slow section, not a hang.
         *
         * The press that woke the panel is the one we do not trust, so it
         * buys a lit lock screen and nothing else. */
        if (lock) {
            enterLock();
        }
    }
    if (lock) {
        return;
    }

    idle_.start(millis());
    resumeUnderlyingScreen();
}

void BrainoApp::exitScreenSaver() {
    board_.setRgbColor(0, 0, 0);

    /* Same gate as the wake path. It matters under SaverOnly: a deliberate
     * lock that nobody unlocks hands over to the saver rather than blanking,
     * and coming back out of that must still ask for the hold. */
    if (board_.wakeLockEnabled() || lockOnWake_) {
        enterLock();
        return;
    }

    idle_.start(millis());
    resumeUnderlyingScreen();
}

/* A COMMAND THAT OPENS A SCREEN WAKES THE CONSOLE FIRST, AS A TOUCH DOES.
 *
 * `wasm <name>` is the one command on the serial console that puts a screen
 * up. It used to open its game under whatever was covering the screens. On a
 * console asleep the game ran behind a dark panel, at the lowered clock, and
 * where the sleep had already stopped the Wi-Fi station nothing started it
 * again: a card game puts back only a station it stopped itself, and the wake
 * that would have started this one never came. Over the saver and the lock
 * screen it was a way round the hold.
 *
 * So the way out of each is the one a touch takes, with all that goes with
 * it: the clock, the station, the panel, and the lock screen where one is
 * asked for. A cable gets no further than that screen. False says it is up,
 * and that nothing may be opened until somebody has held its button.
 *
 * Opening a screen counts as the press on a tile would, on a console that was
 * awake too: a game opened a second before the saver was due would otherwise
 * be covered a second later. */
bool BrainoApp::wakeForCommand() {
    if (view_ == View::Asleep) {
        wakeFromSleep();
    } else if (view_ == View::ScreenSaver) {
        exitScreenSaver();
    }
    if (view_ != View::Game) return false;
    idle_.start(millis());
    return true;
}

/* One place that decides what you come back to. It was two, and they agreed
 * only by accident; the lock screen would have made it three. */
void BrainoApp::resumeUnderlyingScreen() {
    /* One place decides what you come back to, so it is also the one place
     * that can say the deliberate lock is over. */
    lockOnWake_ = false;
    /* And that the d-pad's selector may stop at more than the lock screen's
     * button. Not left to the screens: goHome() takes it off with the screen
     * it leaves, and there may be none to leave (endCoveredCardGame()). */
    Ui::setLockStops(Rect{0, 0, 0, 0});
    /* A screen that was up for an admin is started over rather than resumed;
     * see adminEndedByIdle_. relaunchActiveGame() calls begin() again, which
     * is where each screen clears whatever it was part way through. */
    const bool restart = adminEndedByIdle_;
    adminEndedByIdle_ = false;
    if (setupOpen_) {
        resumeSetupAfterIdle(restart);
        return;
    }
    /* An admin-only screen (Settings, Wi-Fi, System Info) left up when the
     * idle ended the admin session is not the player's to come back to:
     * idle has made them Guest, and Guest does not see these apps at all.
     * Nor is a game from a card the administrator was playing: Guest is
     * given none, and starting it over would hand it to whoever picked the
     * console up. */
    const bool screenStillTheirs =
        activeApp_ == nullptr || (activeApp_->availableTo(board_) && !openCardGameRefused());
    if (ssavPrevView_ == View::Game && activeGame_ != nullptr && screenStillTheirs) {
        applyRotation(rotationForActiveScreen());
        Watchdog::setContext(activeAppTitle());
        view_ = View::Game;
        if (restart) {
            relaunchActiveGame();   // requests its own full repaint
        } else {
            /* The screen stayed up but nothing updated it: tell it for how
             * long, so a countdown does not run out behind a dark panel. */
            activeGame_->resume(*this, millis() - idleSinceMs_);
            activeGame_->requestRender();
        }
    } else {
        goHome();   // applies its own rotation
    }
}

void BrainoApp::onScreenSaverHit() {
    static const uint16_t RALLY_COLORS[6] = {
        Ui::rgb(80, 180, 255),
        Ui::rgb(80, 240, 160),
        Ui::rgb(255, 226, 90),
        Ui::rgb(255, 160, 60),
        Ui::rgb(255, 96, 96),
        Ui::rgb(220, 120, 255),
    };
    if (ssav_hits_ < 255) ++ssav_hits_;
    ssav_color_ = RALLY_COLORS[ssav_hits_ % 6];

    static const uint8_t RALLY_RGB[6][3] = {
        {0, 140, 255}, {0, 255, 140}, {255, 210, 0},
        {255, 110, 0}, {255, 0, 40}, {200, 0, 255},
    };
    const uint8_t* c = RALLY_RGB[ssav_hits_ % 6];
    board_.setRgbColor(c[0], c[1], c[2]);
}

void BrainoApp::resetScreenSaverRally(int16_t effW, int16_t effH) {
    ssav_bx_ = effW / 2.0f;
    ssav_by_ = effH / 2.0f;
    ssav_bvx_ = (random(2) ? 2.8f : -2.8f);
    ssav_bvy_ = 1.6f;
    ssav_hits_ = 0;
    ssav_color_ = Ui::rgb(80, 180, 255);
}

void BrainoApp::renderScreenSaver() {
    Ui::Renderer& tft = display();
    const int16_t effW = static_cast<int16_t>(tft.width());
    const int16_t effH = static_cast<int16_t>(tft.height());

    /* Which saver is a setting (Settings -> Power, `saver_style`). Every one
     * but Pong lives in engine/Savers.cpp; Pong, with or without its clock,
     * is the rest of this function. Over the player picker it is the
     * console's, as the picker's theme is. */
    if (!ssav_initialized_) {
        saver_.style = Savers::fromStored(pickerUp() ? board_.saverStyle()
                                                     : board_.activeSaverStyle());
    }
    if (!Savers::isPong(saver_.style)) {
        if (!ssav_initialized_) {
            tft.fillScreen(TFT_BLACK);
            Savers::begin(saver_, tft, board_, millis());
            ssav_initialized_ = true;
        }
        Savers::frame(saver_, tft, board_, millis());
        return;
    }
    const bool withClock = saver_.style == Savers::Style::PongClock;

    if (!ssav_initialized_) {
        tft.fillScreen(TFT_BLACK);
        ssav_bx_ = effW / 2.0f;
        ssav_by_ = effH / 2.0f;
        ssav_bvx_ = (random(2) ? 2.8f : -2.8f);
        ssav_bvy_ = 1.6f + random(100) * 0.02f;
        ssav_ly_ = effH / 2.0f;
        ssav_ry_ = effH / 2.0f;
        ssav_hits_ = 0;
        ssav_color_ = Ui::rgb(80, 180, 255);
        ssav_textDrawn_ = false;
        ssav_batPctDrawn_ = -2;
        ssav_batChgDrawn_ = -2;
        ssav_batBoxW_ = 0;
        ssav_lyDrawn_ = -1;
        ssav_ryDrawn_ = -1;
        ssav_initialized_ = true;
        if (withClock) {
            /* Along the bottom, the mark's gap below it as the mark has above:
             * the brand on top, the time at the foot, the rally between. */
            const int16_t battW = Ui::batteryBadgeWidth(tft, board_.getBatteryPercent());
            const int16_t clockW = min<int16_t>(
                260, static_cast<int16_t>(effW - 2 * (max<int16_t>(battW, 0) + 22)));
            const int16_t edge = max<int16_t>(6, static_cast<int16_t>(effH / 30));
            saver_.flip.layout(static_cast<int16_t>(effW / 2), 0, clockW, 36);
            const int16_t clockH = saver_.flip.bounds().h;
            saver_.flip.layout(static_cast<int16_t>(effW / 2),
                               static_cast<int16_t>(effH - edge - clockH), clockW, 36);
        }
    }

    constexpr int16_t PAD_H = 40;
    constexpr int16_t PAD_W = 6;
    constexpr int16_t PAD_R = 3;
    constexpr int16_t BALL = 6;
    constexpr int16_t LX = 10;
    const int16_t RX = static_cast<int16_t>(effW - 10);

    /* Kept, because everything below has to know where the hole is. The ball is
     * the only thing that moves across the whole panel, so it is the only
     * thing that can punch through the text, the net or the badge -- and those
     * three are now repainted only when it has. */
    const int16_t ballEraseX = static_cast<int16_t>(ssav_bx_ - BALL);
    const int16_t ballEraseY = static_cast<int16_t>(ssav_by_ - BALL);
    tft.fillRect(ballEraseX, ballEraseY, BALL * 2, BALL * 2, TFT_BLACK);
    /* The erase may have cut into a card: that card is painted whole again. */
    if (withClock) saver_.flip.repairUnder(Rect{ballEraseX, ballEraseY, BALL * 2, BALL * 2});

    ssav_bx_ += ssav_bvx_;
    ssav_by_ += ssav_bvy_;

    if (ssav_by_ < BALL) { ssav_by_ = BALL; ssav_bvy_ = fabsf(ssav_bvy_); }
    if (ssav_by_ > effH - BALL) { ssav_by_ = effH - BALL; ssav_bvy_ = -fabsf(ssav_bvy_); }

    constexpr uint8_t MAX_HITS = 30;
    constexpr float BASE_SPEED = 3.0f;
    constexpr float FAST_SPEED = 22.0f;
    constexpr float BASE_PAD_SPEED = 3.2f;
    constexpr float FAST_PAD_SPEED = 7.5f;
    constexpr float MAX_KICK_BVY = 3.0f;
    const float easedT = sqrtf(static_cast<float>(min<uint8_t>(ssav_hits_, MAX_HITS)) / MAX_HITS);

    const float padSpeed = BASE_PAD_SPEED + (FAST_PAD_SPEED - BASE_PAD_SPEED) * easedT;
    const bool ballGoingLeft = ssav_bvx_ < 0.0f;
    if (ballGoingLeft) {
        if (ssav_ly_ < ssav_by_ - padSpeed) ssav_ly_ += padSpeed;
        else if (ssav_ly_ > ssav_by_ + padSpeed) ssav_ly_ -= padSpeed;
    } else {
        if (ssav_ry_ < ssav_by_ - padSpeed) ssav_ry_ += padSpeed;
        else if (ssav_ry_ > ssav_by_ + padSpeed) ssav_ry_ -= padSpeed;
    }
    if (ssav_ly_ < PAD_H / 2) ssav_ly_ = PAD_H / 2;
    if (ssav_ly_ > effH - PAD_H / 2) ssav_ly_ = effH - PAD_H / 2;
    if (ssav_ry_ < PAD_H / 2) ssav_ry_ = PAD_H / 2;
    if (ssav_ry_ > effH - PAD_H / 2) ssav_ry_ = effH - PAD_H / 2;

    if (ssav_bvx_ < 0 && ssav_bx_ <= LX + PAD_W / 2 + BALL) {
        if (ssav_by_ >= ssav_ly_ - PAD_H / 2 && ssav_by_ <= ssav_ly_ + PAD_H / 2) {
            onScreenSaverHit();
            const float t = sqrtf(static_cast<float>(min<uint8_t>(ssav_hits_, MAX_HITS)) / MAX_HITS);
            ssav_bvx_ = BASE_SPEED + (FAST_SPEED - BASE_SPEED) * t;
            ssav_bvy_ = constrain(ssav_bvy_ + (ssav_by_ - ssav_ly_) * 0.05f, -MAX_KICK_BVY, MAX_KICK_BVY);
            ssav_bx_ = LX + PAD_W / 2 + BALL + 1;
            if (ssav_hits_ >= MAX_HITS) resetScreenSaverRally(effW, effH);
        }
    }
    if (ssav_bvx_ > 0 && ssav_bx_ >= RX - PAD_W / 2 - BALL) {
        if (ssav_by_ >= ssav_ry_ - PAD_H / 2 && ssav_by_ <= ssav_ry_ + PAD_H / 2) {
            onScreenSaverHit();
            const float t = sqrtf(static_cast<float>(min<uint8_t>(ssav_hits_, MAX_HITS)) / MAX_HITS);
            ssav_bvx_ = -(BASE_SPEED + (FAST_SPEED - BASE_SPEED) * t);
            ssav_bvy_ = constrain(ssav_bvy_ + (ssav_by_ - ssav_ry_) * 0.05f, -MAX_KICK_BVY, MAX_KICK_BVY);
            ssav_bx_ = RX - PAD_W / 2 - BALL - 1;
            if (ssav_hits_ >= MAX_HITS) resetScreenSaverRally(effW, effH);
        }
    }
    if (ssav_bx_ < 0 || ssav_bx_ > effW) {
        resetScreenSaverRally(effW, effH);
    }

    auto hitsBall = [&](int16_t x, int16_t y, int16_t w, int16_t h) {
        return ballEraseX < x + w && ballEraseX + BALL * 2 > x &&
               ballEraseY < y + h && ballEraseY + BALL * 2 > y;
    };

    /* THE MARK STANDS STILL, CENTRED ON WHICHEVER WAY THE PANEL IS HELD.
     *
     * It used to bob up and down on an eighteen-second sine, which meant
     * erasing and redrawing a band of the screen whenever the integer position
     * changed -- a visible shimmer for no information. effW and effH are the
     * live panel, so the centre is right in landscape and portrait alike.
     *
     * It is the BADGE now rather than the product name in font 4: the brain
     * with the wordmark under it, from the same artwork the case badge is cut
     * from, blitted from a one-bit mask (`Ui::drawLogo`). The name is inside
     * the artwork, so nothing draws it as text here any more.
     *
     * What changes instead is colour: the mark takes a dim shade of the rally
     * colour, so it shifts with every paddle hit. A colour change is an
     * overdraw -- the same silhouette, in the same place -- so nothing is
     * erased and nothing flashes. The only other thing that repaints it is the
     * ball passing through, which has already punched its own square out of
     * it; the erase inside that square is why the mark is redrawn whole rather
     * than only when its colour moves.
     *
     * The block is the mark with the copyright line under it, and its box is
     * derived from the mask's own size -- the net skips that box, and the ball
     * test uses it, so a typed-in rectangle here would show up as a net drawn
     * through the logo. */
    const int16_t midX = static_cast<int16_t>(effW / 2);
    /* With the clock along the bottom, the mark stands at the top, as far in
     * from the top edge as the clock is from the bottom one, and carries no
     * copyright line under it; on its own it is centred with the line. */
    const Rect clockBox = withClock ? saver_.flip.bounds() : Rect{0, 0, 0, 0};
    const Ui::Logo mark = withClock && effH < 300 ? Ui::Logo::BadgeMid : Ui::Logo::Badge;
    const int16_t edge = max<int16_t>(6, static_cast<int16_t>(effH / 30));
    constexpr int16_t COPY_GAP = 8;
    const int16_t logoW = Ui::logoWidth(mark);
    const int16_t logoH = Ui::logoHeight(mark);
    const int16_t blockH = withClock ? logoH : static_cast<int16_t>(logoH + COPY_GAP + 8);
    const int16_t textY = withClock ? edge : static_cast<int16_t>(effH / 2 - blockH / 2);
    const int16_t logoCy = static_cast<int16_t>(textY + logoH / 2);
    const int16_t copyY = static_cast<int16_t>(textY + logoH + COPY_GAP);
    const int16_t textW = static_cast<int16_t>(
        max<int16_t>(logoW, static_cast<int16_t>(tft.textWidth(BRAINO_COPYRIGHT, 1))) + 8);
    const int16_t textX = static_cast<int16_t>(midX - textW / 2);
    const int16_t TEXT_H = blockH;
    const uint16_t nameColour = Ui::shade(ssav_color_, 60);
    if (!ssav_textDrawn_ || nameColour != ssav_textColorDrawn_ ||
        hitsBall(textX, textY, textW, TEXT_H)) {
        /* No erase, deliberately: the silhouette never changes shape, so the
         * new colour lands on exactly the pixels the old one occupied, and the
         * ball has already blacked out whatever it flew through. Clearing the
         * block first would be a 72x104 flash on every paddle hit. */
        Ui::drawLogo(tft, midX, logoCy, nameColour, mark);
        if (!withClock) {
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(Ui::rgb(70, 76, 92), TFT_BLACK);
            tft.drawString(BRAINO_COPYRIGHT, midX, copyY, 1);
            tft.setTextDatum(TL_DATUM);
        }
        ssav_textDrawn_ = true;
        ssav_textColorDrawn_ = nameColour;
    }

    /* THE BATTERY IS REPAINTED WHEN ITS NUMBER CHANGES, NOT EVERY FRAME.
     *
     * It was erased and redrawn on every frame, which is a badge visibly
     * flickering at 25Hz. Its percentage is a RAM read and moves rarely, so
     * it now repaints on a change -- erasing the old box first, because the
     * badge's width follows its digits -- or when the ball has cut into it,
     * in which case an overdraw is enough. */
    /* Top centre on its own; in the top right corner beside the mark, and
     * clear of the right paddle's column. The paddle repaints only itself,
     * so a badge it passed over lost the rows it erased: the terminal nub,
     * which sat exactly where the paddle runs. The badge's right edge is
     * derived from the paddle's left one, with a few pixels of daylight. */
    const int16_t batRight = static_cast<int16_t>(RX - PAD_W / 2 - 4);
    const int16_t batCx = withClock
        ? static_cast<int16_t>(batRight - Ui::batteryBadgeWidth(tft, board_.getBatteryPercent()) / 2)
        : midX;
    const int16_t batCy = 14;
    const int8_t batPct = board_.getBatteryPercent();
    /* Zero on a board with no battery hardware: no badge, so no box, and the
     * net below runs straight through where it would have been. */
    const int16_t badgeW = Ui::batteryBadgeWidth(tft, batPct);
    const int16_t batW = badgeW > 0 ? static_cast<int16_t>(badgeW + 6) : 0;
    const int16_t batY = static_cast<int16_t>(batCy - 8);
    constexpr int16_t BAT_H = 16;
    const int8_t batChg = board_.batteryCharger();
    const bool batChanged = batPct != ssav_batPctDrawn_ || batChg != ssav_batChgDrawn_;
    const bool batHit = ssav_batBoxW_ > 0 &&
                        hitsBall(static_cast<int16_t>(batCx - ssav_batBoxW_ / 2), batY,
                                 ssav_batBoxW_, BAT_H);
    if (batChanged || batHit) {
        if (batChanged && ssav_batBoxW_ > 0) {
            tft.fillRect(static_cast<int16_t>(batCx - ssav_batBoxW_ / 2), batY,
                         ssav_batBoxW_, BAT_H, TFT_BLACK);
        }
        Ui::drawBatteryBadge(tft, batCx, batCy, batPct, TFT_BLACK, batChg == 1);
        ssav_batPctDrawn_ = batPct;
        ssav_batChgDrawn_ = batChg;
        ssav_batBoxW_ = batW;
    }

    /* The net is redrawn every frame -- it is twenty-odd 2x8 fills in a colour
     * that never changes, so overdrawing it costs nothing visible and repairs
     * wherever the ball went through. It skips the stretches behind the
     * wordmark and the battery, so it no longer cuts through either. */
    for (int16_t y = 0; y < effH; y += 14) {
        const bool behindText = y + 8 > textY && y < textY + TEXT_H;
        const bool behindBattery = y + 8 > batY && y < batY + BAT_H;
        const bool behindClock = withClock && y + 8 > clockBox.y && y < clockBox.y + clockBox.h;
        if (!behindText && !behindBattery && !behindClock) {
            tft.fillRect(static_cast<int16_t>(midX - 1), y, 2, 8, Ui::rgb(40, 40, 40));
        }
    }

    /* THE PADDLES ARE REPAINTED WHEN THEY MOVE, NOT WHEN A FRAME HAPPENS.
     *
     * Only one paddle tracks the ball at a time, so the other stands still for
     * half of every rally -- and both used to be erased to black and redrawn
     * every frame regardless, which on the panel is a paddle flickering while
     * it does nothing. Now a paddle is touched only when its integer position
     * or its colour changes, or the ball's erase has cut into it.
     *
     * A moving paddle erases just the rows it has left: the old rect minus the
     * new one's straight-sided middle. The overlap is repainted in the colour
     * it already had, so it does not blink on its way past. */
    const bool recolour = (ssav_color_ != ssav_padColorDrawn_);
    auto paintPaddle = [&](int16_t cx, float yCentre, int16_t& drawnTop) {
        const int16_t left = static_cast<int16_t>(cx - PAD_W / 2);
        const int16_t top = static_cast<int16_t>(yCentre - PAD_H / 2);
        const bool painted = drawnTop >= 0;
        const bool damaged = painted && hitsBall(left, drawnTop, PAD_W, PAD_H);
        if (painted && top == drawnTop && !recolour && !damaged) {
            return;
        }
        if (painted && top != drawnTop) {
            const int16_t oldBottom = static_cast<int16_t>(drawnTop + PAD_H);
            const int16_t keepTop = static_cast<int16_t>(top + PAD_R);
            const int16_t keepBottom = static_cast<int16_t>(top + PAD_H - PAD_R);
            const int16_t upperEnd = min(oldBottom, keepTop);
            if (upperEnd > drawnTop) {
                tft.fillRect(left, drawnTop, PAD_W, static_cast<int16_t>(upperEnd - drawnTop),
                             TFT_BLACK);
            }
            const int16_t lowerStart = max(drawnTop, keepBottom);
            if (oldBottom > lowerStart) {
                tft.fillRect(left, lowerStart, PAD_W, static_cast<int16_t>(oldBottom - lowerStart),
                             TFT_BLACK);
            }
        }
        tft.fillRoundRect(left, top, PAD_W, PAD_H, PAD_R, ssav_color_);
        drawnTop = top;
    };
    if (withClock) {
        uint8_t hour = 0, minute = 0, second = 0;
        Clock::now(hour, minute, second);
        saver_.flip.tick(tft, hour, minute, second, millis(), Savers::saverClockColours());
    }

    paintPaddle(LX, ssav_ly_, ssav_lyDrawn_);
    paintPaddle(RX, ssav_ry_, ssav_ryDrawn_);
    ssav_padColorDrawn_ = ssav_color_;

    tft.fillRoundRect(static_cast<int16_t>(ssav_bx_ - BALL), static_cast<int16_t>(ssav_by_ - BALL), BALL * 2, BALL * 2, 2, ssav_color_);
    tft.fillRoundRect(static_cast<int16_t>(ssav_bx_ - BALL / 2), static_cast<int16_t>(ssav_by_ - BALL / 2), BALL, BALL, 1, TFT_WHITE);
}
