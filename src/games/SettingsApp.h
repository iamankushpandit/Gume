// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "BoardConfig.h"
#include "engine/Game.h"
#include "engine/Savers.h"
#include "hal/HearNearby.h"
#include "hal/LevelSlide.h"
#include "ui/TypingPanel.h"
#include "ui/Ui.h"

/*
 * Device preferences, in five tabs.
 *
 * Device holds what the console looks like; Nearby holds what it has to do
 * with other consoles -- the beacon and everything that rides on it (issue
 * 325, off Device, which had nine buttons); Power holds what it does when
 * nobody is touching it; Sound holds how loud it is, or whether it speaks at
 * all; Admin holds the PIN and the touch calibration. They were one screen
 * until the idle policy arrived -- the grid was already seven buttons and a
 * slider, with nowhere to put three more controls.
 *
 * The implementation is split across three .cpp files by concern -- see the
 * header comment in SettingsApp.cpp. Every rect accessor is declared here,
 * in one place, so a control's geometry and the hit test that reads it cannot
 * drift apart however the files are arranged.
 */
class SettingsApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    /* The next visit opens on the Admin tab, once: the way back from Set up
     * again closed at its PIN. Static, because this screen is built afresh
     * in the arena on every visit. */
    static void openOnAdminTab();
    /* The app Settings is opened from: Wi-Fi and Nearby are opened from here,
     * so the way back is to the tab and the button that open them. */
    static void cameFrom(const char* appId);
    void update(GameHost& host, const TouchPoint& touch) override;
    /* While a new PIN is typed the pad has the whole panel, its Back where
     * Home would be: no header, and nothing for the runtime to take there. */
    bool headerControls(int16_t, int16_t, Rect& lock, Rect& speaker) const override {
        lock = speaker = Rect{0, 0, 0, 0};
        return pinTask_ != PinTask::None;
    }
    bool renderChrome(GameHost& host) override {
        return pinTask_ != PinTask::None || Game::renderChrome(host);
    }
    bool renderClock(GameHost& host) override {
        return pinTask_ != PinTask::None || Game::renderClock(host);
    }
    /* Two-phase. The tab bodies draw over each other's ground rather than
     * erasing themselves, so renderDynamic() clears the body REGION -- not the
     * screen. What that saves is the top bar and the tab strip, and the top bar
     * is not cheap: it reads the battery and draws five glyphs.
     * See docs/RENDER_AUDIT.md. */
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;

private:
    enum class Tab : uint8_t { Device, Nearby, Power, Sound, Admin };
    static constexpr uint8_t TAB_COUNT = 5;

    /* Only the admin reaches Settings at all (APP_CAP_ADMIN_ONLY), and the PIN
     * is asked on the way into the admin profile, so there is no lock screen
     * here -- the PIN pad exists purely to set a new PIN, which is entered
     * twice. */
    /* Current: the PIN there is now, before a new one; Erase: the PIN before
     * Tap to ERASE erases (issue 188's other doors). */
    enum class PinTask : uint8_t { None, Current, SetNew, ConfirmNew, Erase };

    /* One accessor for every tab: the strip is an even division of the width, so
     * stating it once is what keeps them the same size. Adding a tab is
     * a change to TAB_COUNT and nothing else -- the previous version wrote
     * SCREEN_WIDTH / 3 out three times with the last one fudged to absorb the
     * rounding, which is a thing to get wrong once per tab. */
    /* The live panel, refreshed at the top of update() and render().
     *
     * The rect helpers below are shared by hit testing and drawing -- which is
     * what keeps a control's target under its glyph -- so they must all agree
     * about the panel. Passing two arguments through forty call sites would
     * have said the same thing forty times and given forty chances to say it
     * differently; caching it once per frame says it in one place. Seeded with
     * the board's landscape size so the helpers are sane before the first
     * paint, and refreshed on entry so a rotation is picked up. */
    int16_t panelW_ = SCREEN_WIDTH;
    int16_t panelH_ = SCREEN_HEIGHT;
    void syncPanel(GameHost& host);

    /* Shared grid, measured against the cached panel. Two columns for the
     * paired controls, one full-width row for the rest. */
    int16_t gridRowPitch() const;
    int16_t gridRowHeight() const;
    Rect gridCell(uint8_t row, uint8_t col) const;   // col 0/1
    Rect gridWide(uint8_t row) const;                // spans both columns
    Rect gridThird(uint8_t row, uint8_t col) const;  // col 0..2, for short labels
    Rect gridTwoThirds(uint8_t row) const;           // its second and third

    Rect tabRect(uint8_t index) const;
    Rect tabRectFor(Tab tab) const;
    Rect changePinRect() const;
    /* The first-time setup once more, and the administrator's tour by itself
     * (engine/SetupScreen.h). */
    Rect setupAgainRect() const;
    Rect tourRect() const;
    /* Re-runs the three-point touch wizard. It lives on Admin rather than
     * Device because Device has no room left and because this is maintenance,
     * not preference -- and it is the only way back from a calibration that
     * is present but wrong, which `hasTouchCalibration()` reports as fine and
     * so never re-runs on its own. */
    Rect recalibrateRect() const;
    /* The tablet kept on Braino (hal/ScreenPin.h), in the calibration row's
     * place: only where nothing needs calibrating and the platform can pin,
     * so on Android alone. */
    bool kioskShown() const;
    void pressKiosk(GameHost& host);
    Rect pinCancelRect() const;
    Rect pinKeyRect(uint8_t row, uint8_t col, int16_t screenW, int16_t screenH) const;
    Rect pinDeleteRect(int16_t screenW, int16_t screenH) const;
    Rect pinConfirmRect(int16_t screenW, int16_t screenH) const;

    Rect themeRect() const;
    Rect layoutRect() const;
    Rect lightRect() const;
    Rect wifiRect() const;
    Rect languageRect() const;
    Rect lettersRect() const;
    Rect unplayableRect() const;   // empty where every game is played
    Rect ntpSyncRect() const;
    Rect resetRect() const;
    Rect brightRect() const;

    /* Nearby tab. The beacon first, because nothing else on the tab does
     * anything without it; the find alert is about being looked for by
     * another console, so it is here rather than with the volume. */
    Rect bleRect() const;
    Rect nearbyRect() const;
    Rect newsRect() const;          // Who is playing what
    Rect findAlertRect() const;
    Rect whoIsHereRect() const;     // opens Nearby
    Rect nearbyNotesRect() const;   // what the beacon does, and this console's tag
    /* The button to Android's page or question while it will not let this
     * console hear the others (hal/HearNearby.h); empty when nothing is in
     * the way, which on a board is always. */
    Rect hearRect() const;
    void watchHearing(Board& board);

    /* Sound tab. Mute is a switch of its own rather than volume zero, so the
     * level survives being silenced and comes back where it was. The two test
     * buttons exist because a volume control you cannot hear while you set it
     * is guesswork -- one plays a cue, the other says the boot phrase. */
    Rect muteRect() const;
#if GUME_SOUND_SETS
    /* The set of sounds: back, its name, which plays a sample, and on. */
    Rect soundSetRow() const;
    Rect soundSetBackRect() const;
    Rect soundSetRect() const;
    Rect soundSetOnRect() const;
    void stepSoundSet(Board& board, bool back);
#endif
    Rect volumeRect() const;
    Rect testCueRect() const;
    Rect testVoiceRect() const;

    Rect idleActionRect() const;
    Rect idleAfterRect() const;
    Rect saverStyleRect() const;   // the preview: right column, rows 1-3
    Rect saverPreviewArea() const; // where the saver plays, inside it
    Rect saverNameRect() const;    // the name strip along its foot
    Rect sleepAfterRect() const;
    Rect wakeLockRect() const;
    /* Only where SystemSuspend::supported(); elsewhere Hold to unlock keeps
     * the whole last row and this is an empty rect. */
    Rect deepSleepRect() const;

    void cycleScreenSaver(Board& board);
    void cycleSleepSeconds(Board& board);
    void cycleIdleAction(Board& board);
    void cycleSaverStyle(Board& board, bool back);
    void cycleNtpResyncHours(Board& board);
    void updateNearbyTab(GameHost& host, const TouchPoint& touch);
    void renderDeviceTab(GameHost& host);
    void renderNearbyTab(GameHost& host);
    void renderPowerTab(GameHost& host);
    void renderSoundTab(GameHost& host);
    void renderAdminTab(GameHost& host);
    /* Split by "does a digit change it?": the keys, heading and Back are
     * chrome and painted once; the four dots are the only thing a keypress
     * touches. See the note in SettingsPin.cpp. */
    void renderPinPadChrome(GameHost& host, const char* heading);
    void renderPinDots(GameHost& host);

    /* Shared by the unlock screen and the change-PIN flow. Returns true if the
     * touch landed on the pad, so callers can stop looking. */
    bool handlePinPadTouch(GameHost& host, const TouchPoint& touch);
    void typePinChar(GameHost& host, char typed);   /* a keyboard's key */
    void confirmPin(GameHost& host);

    /* True when the Sleep-after row is inert: SaverOnly never blanks, and
     * SleepOnly blanks at the idle delay instead. A live-looking control that
     * does nothing is worse than one that says so. */
    bool sleepRowActive(Board& board) const;
    bool isAdmin(Board& board) const;

    void appendPinDigit(uint8_t digit);
    void deletePinDigit();

    Tab tab_ = Tab::Device;
    /* Where a key's selector stands when the tab is next painted whole
     * (issue 302): Stay on every repaint but the one that brings it up. Never
     * on Reset device. */
    enum class GoOn : uint8_t { Stay, First, Wifi, WhoIsHere, SetupAgain };
    GoOn goOn_ = GoOn::First;
    Rect goOnRect() const;
    /* The minus or the plus held down, which steps again on its own until
     * the finger lifts or leaves it (issue 185, LevelSlide::Repeat). */
    enum class Held : uint8_t { None, BrightLess, BrightMore, VolumeLess, VolumeMore };
    Held held_ = Held::None;
    LevelSlide::Repeat repeat_;
    Rect heldRect() const;
    void stepLevel(GameHost& host, Held which, bool held);
    void markLevel(const Rect& row);
    bool confirmReset_ = false;
    /* Giving the tablet back to Android asks for a second press, like the
     * reset: it ends the full kiosk, which only a cable and a reset made. */
    bool confirmGiveBack_ = false;
    uint16_t enteredPin_ = 0;
    /* Tracked separately from the value: "0000" and an empty field are the
     * same number, so the value alone cannot say how many digits are in. */
    uint8_t enteredPinDigits_ = 0;
    bool pinTyped_ = false;   // a digit since the pad came up, Deleted or not

    PinTask pinTask_ = PinTask::None;
    /* Whether this visit's text field leaves its on-screen keypad off,
     * because a keyboard is typing. See ui/TypingPanel.h. */
    Ui::KeypadChoice keypad_;
    uint16_t pendingPin_ = 0;   // first entry of a new PIN, awaiting confirmation

    /* WHICH CONTROL CHANGED, so the repaint can be that control rather than
     * the whole app.
     *
     * Every tap here used to clear everything below the tab strip and repaint
     * the tab whole -- about 187 rows over SPI -- so dragging the volume
     * slider blanked and redrew the mute row, both test buttons and two lines
     * of prose, forty times a second. It was reported off the device as the
     * Settings app flashing, and it was every tab, not just Sound.
     *
     * `w == 0` means the whole body, which is what a tab change, a rotation
     * and the first paint all want. Anything else is clipped to this rect:
     * renderDynamic() sets a viewport, clears inside it and re-runs the tab
     * renderer WHOLE. The renderers are idempotent -- they paint the same
     * pixels in the same colours given the same state -- so everything
     * outside the rect is drawn and discarded by the clip, and only the box
     * that actually changed reaches the panel. That is why a control can be
     * repainted without any renderer knowing it is being repainted alone. */
    Rect dirtyRect_{0, 0, 0, 0};
    /* HearNearby::now() while Nearby play is on, as the tab last showed it. */
    HearNearby::Can shownHear_ = HearNearby::Can::Hear;
    bool unplayable_ = false;   // there are games this console cannot play
    /* The live picture of the chosen saver on the Power tab. It moves every
     * frame, so a frame that changes nothing else asks for a render that
     * draws the preview and nothing more (previewOnly_). */
    Savers::Preview preview_;
    bool previewOnly_ = false;
    bool previewRunning_ = false;
    void updateControls(GameHost& host, const TouchPoint& touch);
    bool previewShown(Board& board) const;

    /* Repaint just this control's box. Pass the same Rect the control was
     * drawn from -- never a typed-in rectangle -- so the two cannot drift.
     * A second change before the first has been painted widens the box to
     * cover both rather than losing one. */
    void markControl(const Rect& r);
};
