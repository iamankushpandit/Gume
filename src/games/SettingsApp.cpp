// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SettingsApp.h"

#include "engine/AppRegistry.h"
#include "engine/NearbyPlay.h"
#include "hal/Board.h"
#include "hal/DevicePose.h"
#include "hal/ScreenPin.h"
#include "hal/SoundSets.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

/* The screen itself: lifecycle, the tab strip, and the one touch handler that
 * routes everything else.
 *
 * Settings is split across three files by concern, because it grew past the
 * ~600-line mark CLAUDE.md's modularity rule draws and the Sound tab would
 * have taken it well past 700:
 *
 *   SettingsApp.cpp    this file -- lifecycle, tabs, update(), render()
 *   SettingsPanels.cpp  the tab bodies and the geometry of their rows
 *   SettingsPin.cpp     the PIN pad and the Admin tab it belongs to
 *
 * The split is by concern rather than by size: the pad is a self-contained
 * modal that owns the whole screen while it runs, and the panels are rows of
 * controls that never touch it. Every member is still declared in one header,
 * so a rect and the hit test that reads it cannot drift apart. */

const char* SettingsApp::title() const { return "Settings"; }

namespace {
enum class Opened : uint8_t { Plain, FromSetup, FromWifi, FromNearby };
Opened opened = Opened::Plain;   // how, taken by the next begin()
}

void SettingsApp::openOnAdminTab() { opened = Opened::FromSetup; }

void SettingsApp::cameFrom(const char* appId) {
    opened = strcmp(appId, "wifi") == 0     ? Opened::FromWifi
             : strcmp(appId, "nearby") == 0 ? Opened::FromNearby
                                            : Opened::Plain;
}

/* The first setting of the tab, or the button of the screen just left. */
Rect SettingsApp::goOnRect() const {
    switch (goOn_) {
        case GoOn::Wifi: return wifiRect();
        case GoOn::WhoIsHere: return whoIsHereRect();
        case GoOn::SetupAgain: return setupAgainRect();
        case GoOn::Stay:
        case GoOn::First: break;
    }
    switch (tab_) {
        case Tab::Device: return themeRect();
        case Tab::Nearby: return bleRect();
        case Tab::Power: return idleActionRect();
        case Tab::Sound: return muteRect();
        case Tab::Admin: return changePinRect();
    }
    return Rect{0, 0, 0, 0};
}

void SettingsApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_DEVICE_SETTINGS, "open settings");
    confirmReset_ = false;
    tab_ = opened == Opened::FromSetup    ? Tab::Admin
           : opened == Opened::FromNearby ? Tab::Nearby
                                          : Tab::Device;
    goOn_ = opened == Opened::FromSetup    ? GoOn::SetupAgain
            : opened == Opened::FromWifi   ? GoOn::Wifi
            : opened == Opened::FromNearby ? GoOn::WhoIsHere
                                           : GoOn::First;
    opened = Opened::Plain;
    held_ = Held::None;
    repeat_.release();
    enteredPin_ = 0;
    enteredPinDigits_ = 0;
    pinTyped_ = false;
    pinTask_ = PinTask::None;
    pendingPin_ = 0;
    unplayable_ = anyUnplayable();
    Ui::setTheme(static_cast<Ui::Theme>(host.board().themeMode()));
    markFullDirty();
}

/* Tab strip sits directly under the top bar; the rows start below its
 * baseline. The width divides evenly between the tabs, and the last one takes
 * whatever the division left over so the strip always reaches the right edge
 * -- the fudge belongs in one place rather than in each tab's own accessor. */
Rect SettingsApp::tabRect(uint8_t index) const {
    const int16_t w = static_cast<int16_t>(panelW_ / TAB_COUNT);
    const int16_t x = static_cast<int16_t>(index * w);
    const int16_t last = index + 1 >= TAB_COUNT;
    return Rect{x, 30, last ? static_cast<int16_t>(panelW_ - x) : w, 22};
}

Rect SettingsApp::tabRectFor(Tab tab) const {
    return tabRect(static_cast<uint8_t>(tab));
}

bool SettingsApp::isAdmin(Board& board) const {
    return board.isAdminProfile(board.activeProfile());
}

/* Read the panel once per entry point. Every rect helper on this screen is
 * shared between hit testing and drawing, so they have to agree; caching it
 * here is what lets them, and picks up a rotation without any of them
 * knowing about it. */
void SettingsApp::syncPanel(GameHost& host) {
    panelW_ = static_cast<int16_t>(host.display().width());
    panelH_ = static_cast<int16_t>(host.display().height());
}

void SettingsApp::update(GameHost& host, const TouchPoint& touch) {
    updateControls(host, touch);
    watchHearing(host.board());
    /* The saver's preview moves every frame. A frame in which nothing else
     * changed asks for a render that draws the preview alone; any other
     * repaint draws it too, after the controls. */
    if (previewShown(host.board()) && !needsRender()) {
        previewOnly_ = true;
        markDirty();
    }
}

/* Nearby switched on or off, or Android's location switch or permission
 * changed under it: the tab's last button and its sentences come or go. */
void SettingsApp::watchHearing(Board& board) {
    const HearNearby::Can now = board.bleBeaconEnabled() && NearbyPlay::enabled()
                                    ? HearNearby::now()
                                    : HearNearby::Can::Hear;
    if (now == shownHear_) return;
    shownHear_ = now;
    if (tab_ != Tab::Nearby) return;
    dirtyRect_ = Rect{0, 0, 0, 0};   // the whole body
    markDirty();
}

void SettingsApp::updateControls(GameHost& host, const TouchPoint& touch) {
    syncPanel(host);
    /* The keyboard came off with the PIN pad up and its keys left off: put
     * them back, or the PIN could not be finished. */
    if (pinTask_ != PinTask::None && keypad_.lost()) {
        markFullDirty();
    }
    /* A keyboard types into the PIN pad and nowhere else on this screen, and
     * never runs the touch tests below. The pad is only up for an admin, as
     * it is for a touch. */
    const char typed = hostTypedChar(host);
    if (typed != 0) {
        if (pinTask_ != PinTask::None) {
            typePinChar(host, typed);
        }
        return;
    }
    /* A minus or a plus held down steps again on its own, at a calm pace,
     * until the finger lifts or leaves it (LevelSlide::Repeat). */
    if (held_ != Held::None) {
        if (!touch.down || !heldRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            held_ = Held::None;
            repeat_.release();
        } else if (!touch.justPressed) {
            if (repeat_.due(millis())) stepLevel(host, held_, true);
            return;
        }
    }
    if (!touch.justPressed) return;
    held_ = Held::None;
    repeat_.release();

    Board& board = host.board();

    /* Mid-change: the pad takes the screen until both entries are in. */
    if (pinTask_ != PinTask::None) {
        if (pinCancelRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            pinTask_ = PinTask::None;
            enteredPin_ = 0;
            enteredPinDigits_ = 0;
            pinTyped_ = false;
            pendingPin_ = 0;
            markFullDirty();
            return;
        }
        handlePinPadTouch(host, touch);
        return;
    }

    for (uint8_t i = 0; i < TAB_COUNT; ++i) {
        if (!tabRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        const Tab picked = static_cast<Tab>(i);
        if (tab_ != picked) {
            tab_ = picked;
            goOn_ = GoOn::First;
            /* A half-armed factory reset must not survive leaving the tab it
             * lives on: coming back to a Device tab already saying "Tap to
             * ERASE" is one stray press from wiping the console. */
            confirmReset_ = false;
            confirmGiveBack_ = false;
            markFullDirty();
        }
        return;
    }

    if (!host.requireCapability(APP_CAP_DEVICE_SETTINGS, "change settings")) {
        return;
    }

    /* Anyone may look; only the admin may change anything. Tab switching is
     * above this line so a player can still read every page.
     *
     * This gate is what actually enforces it. The two render paths grey the
     * controls out for a non-admin, but greying is a drawing decision -- until
     * this early return existed every one of those greyed rows was still live
     * and a player could toggle the lot. */
    if (!isAdmin(board)) {
        host.beepError();
        return;
    }

    if (tab_ == Tab::Admin) {
        if (setupAgainRect().contains(touch.x, touch.y, 2)) {
            host.openSetup(false);
            return;
        }
        if (tourRect().contains(touch.x, touch.y, 2)) {
            host.openSetup(true);
            return;
        }
        if (changePinRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* The present PIN first, 0000 too: being the administrator is no
             * evidence of who is holding the console now. */
            pinTask_ = PinTask::Current;
            keypad_.begin();
            enteredPin_ = 0;
            enteredPinDigits_ = 0;
            pinTyped_ = false;
            pendingPin_ = 0;
            markFullDirty();
            return;
        }
        /* Blocking on purpose: the wizard owns the panel until it has three
         * points or times out. It is safe to call from here -- it pauses the
         * watchdog itself, saves and restores the rotation, reads the panel
         * raw so the stored calibration cannot affect it, and replaces that
         * calibration only if the new fit succeeds. A mis-tap therefore costs
         * the owner some seconds, never the calibration they already had,
         * which is why this needs no confirm step where factory reset does. */
        if (BOARD.touch.needsCalibration() &&
            recalibrateRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            board.runTouchCalibration();
            markFullDirty();
        }
        if (kioskShown() && recalibrateRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            pressKiosk(host);
        } else if (confirmGiveBack_) {
            confirmGiveBack_ = false;      // a press anywhere else disarms it
            markControl(recalibrateRect());
        }
        return;
    }

    if (tab_ == Tab::Sound) {
        /* Nothing on this tab does anything on a board with no codec, and the
         * renderer says so rather than offering the controls. */
        if (!Board::hasSound()) return;

        if (muteRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            const bool on = !board.soundEnabled();
            board.setSoundEnabled(on);
            /* Unmuting plays something immediately. A silence switch whose
             * only feedback is the word on the button leaves you pressing it
             * twice to find out which way round it is. Muting stays silent,
             * obviously. */
            if (on) board.playSound(Sound::Select);
            /* Muting greys the slider, both test buttons and the footnote,
             * so this genuinely is the whole body -- but the top bar and the
             * tab strip above it did not change, and markFullDirty() was
             * repainting those too, battery read included. */
            markDirty();
            return;
        }
#if GUME_SOUND_SETS
        /* The volume's minus and plus are right above these two, nearer than
         * the slop of either: between the rows a press is the nearer one's. */
        const bool back = soundSetBackRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP);
        if (2 * touch.y >= volumeRect().y + volumeRect().h + soundSetRow().y &&
            (back || soundSetOnRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP))) {
            stepSoundSet(board, back);
            return;
        }
#endif
        /* The minus and the plus at the ends of the volume's bar; the bar
         * itself takes no touch (issue 185). */
        const bool less = Ui::levelLess(volumeRect()).contains(touch.x, touch.y, TOUCH_HIT_SLOP);
        if (less || Ui::levelMore(volumeRect()).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (!board.soundEnabled()) {
                /* A step you cannot hear is not setting a volume, it is
                 * guessing at one. Refuse out loud and leave the level. */
                board.beepError();
                return;
            }
            held_ = less ? Held::VolumeLess : Held::VolumeMore;
            repeat_.press(millis());
            stepLevel(host, held_, false);
            return;
        }
        if (volumeRect().contains(touch.x, touch.y, 0)) return;   // the bar: nothing, and nothing near it
        if (testCueRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {   // or the set's name
            board.playSound(board.soundEnabled() ? Sound::Victory : Sound::Correct);
            if (!board.soundEnabled()) board.beepError();
            return;
        }
        if (testVoiceRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (!board.soundEnabled()) { board.beepError(); return; }
            board.playSound(Sound::Boot);
            return;
        }
        return;
    }

    if (tab_ == Tab::Nearby) {
        updateNearbyTab(host, touch);
        return;
    }

    if (tab_ == Tab::Power) {
        if (idleActionRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* This one really does change the tab: it decides whether the
              * sleep row is live, and the footnote restates both numbers. */
             cycleIdleAction(board); markDirty(); return;
        }
        if (idleAfterRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            cycleScreenSaver(board); markDirty(); return;   // footnote restates it
        }
        if (saverStyleRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* Split like the theme button: the left half steps back. */
            if (board.idleAction() != Board::IdleAction::SleepOnly) {
                const Rect r = saverStyleRect();
                cycleSaverStyle(board, touch.x < r.x + r.w / 2);
                markControl(r);
            }
            return;
        }
        if (sleepAfterRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            // Inert unless the saver actually hands over to sleep.
            if (sleepRowActive(board)) { cycleSleepSeconds(board); markDirty(); }
            return;
        }
        if (wakeLockRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            board.setWakeLockEnabled(!board.wakeLockEnabled());
            markControl(wakeLockRect()); return;
        }
        /* The footnote restates it, so the whole body repaints. Empty rect
         * where the device cannot suspend, which contains nothing. */
        if (deepSleepRect().w > 0 && deepSleepRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            board.setDeepSleepEnabled(!board.deepSleepEnabled());
            markDirty(); return;
        }
        return;
    }

    /* A press anywhere but on Reset device lets go of it, and that CHANGES
     * its button: it goes from "Tap to ERASE" back to "Reset device". Done
     * before any control is looked for, because each of them returns. The
     * whole-body repaint used to cover the button by accident; a clipped one
     * does not. */
    const bool armed = confirmReset_;
    if (armed) { confirmReset_ = false; markControl(resetRect()); }

    if (themeRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        /* One button, two directions: the left half steps back, the right
         * half steps forward.
         *
         * Two themes were a toggle and one button was plenty. Nine are a list,
         * and a forward-only cycle means nine taps to undo one -- on the
         * setting most likely to be tried out of curiosity and then put back.
         * The Device tab has no room for a second control: the grid is exactly
         * four rows by construction and the brightness bar owns everything
         * below it. Splitting the target costs no pixels, and the label says
         * so with chevrons on both sides. */
        const uint8_t count = static_cast<uint8_t>(Ui::Theme::Count);
        const Rect box = themeRect();
        const bool back = touch.x < box.x + box.w / 2;
        const uint8_t current = static_cast<uint8_t>(board.themeMode());
        const uint8_t next = static_cast<uint8_t>(
            back ? (current + count - 1) % count : (current + 1) % count);
        board.setThemeMode(static_cast<Board::ThemeMode>(next));
        Ui::setTheme(static_cast<Ui::Theme>(next));
        /* markFullDirty(), NOT markDirty().
         *
         * A theme changes the ground and the chrome, not the content on top of
         * it. markDirty() means "repaint what moved", so the tab strip and the
         * panel background -- which are painted only under needsFullRender()
         * -- kept the palette they were drawn with, and switching from Light
         * to Dark left light-coloured tabs sitting above a dark screen. That
         * was the behaviour before this change, with only two themes to notice
         * it in. */
        markFullDirty(); return;
    }
    /* Empty where the screen cannot turn, and an empty rect at 0,0 would
     * still take a press near the corner within the slop. */
    if (layoutRect().w > 0 && layoutRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        /* Four positions on one button, split like the theme button beside
         * it: the right half turns the screen a quarter on, the left half a
         * quarter back.
         *
         * It was a two-way toggle, Landscape and Portrait, which is the two
         * positions with the USB socket where the board profile puts it. The
         * other two are for an enclosure that holds the board the other way
         * up. They are one control rather than a second switch because that
         * is how the owner thinks about it -- "which way round is this
         * thing" is one question -- and because this grid has no ninth cell
         * to put a switch in.
         *
         * Stored as the layout and a flip, not as a number 0..3: the layout
         * is what the launcher and every followsLayout screen already read,
         * and the flip is the half that also turns the games. */
        const Rect box = layoutRect();
        const bool back = touch.x < box.x + box.w / 2;
        /* A device with a motion sensor has a fifth position, Auto, where the
         * device's pose decides (Board::autoRotate()); it sits after Portrait
         * 180, so one step back from Landscape reaches it. Without a sensor
         * there are four, exactly as before, and the Auto setting is never
         * written. While Auto is on, layoutMode() and screenFlipped() answer
         * from the pose, so Auto is position 4 rather than whatever they say. */
        const bool sensed = DevicePose::available();
        const uint8_t positions = sensed ? 5 : 4;
        const uint8_t current = (sensed && board.autoRotate())
            ? 4
            : static_cast<uint8_t>((board.screenFlipped() ? 2 : 0) +
                                   (board.layoutMode() == Board::LayoutMode::Vertical ? 1 : 0));
        const uint8_t next = static_cast<uint8_t>((current + (back ? positions - 1 : 1)) % positions);
        if (next == 4) {
            board.setAutoRotate(true);
        } else {
            if (sensed) board.setAutoRotate(false);
            board.setLayoutMode((next & 1) ? Board::LayoutMode::Vertical
                                           : Board::LayoutMode::Horizontal);
            board.setScreenFlipped((next & 2) != 0);
        }
        markControl(box);
        /* This screen is always landscape, so of the four steps only the two
         * that cross the flip turn what is in front of the owner. The runtime
         * decides which; when it does turn, it repaints the whole screen and
         * the control's own repaint above is simply covered by it. */
        host.applyOrientation();
        return;
    }
    if (lightRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        board.setRgbEnabled(!board.rgbEnabled()); markControl(lightRect()); return;
    }
    if (lettersRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        board.setLettersShown(!board.lettersShown()); markControl(lettersRect()); return;
    }
    if (unplayableRect().w > 0 && unplayableRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        board.setUnplayableShown(!board.unplayableShown()); markControl(unplayableRect()); return;
    }
    if (resetRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (armed) {
            /* The PIN before anything is erased, 0000 too: being the
             * administrator is no evidence of who is holding the console now,
             * and this is the one change nothing can take back. */
            pinTask_ = PinTask::Erase;
            keypad_.begin();
            enteredPin_ = 0;
            enteredPinDigits_ = 0;
            pinTyped_ = false;
            pendingPin_ = 0;
            markFullDirty();
            return;
        }
        confirmReset_ = true;
        markControl(resetRect()); return;
    }
    if (wifiRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        host.openWifi(); return;
    }
    if (ntpSyncRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        cycleNtpResyncHours(board); markControl(ntpSyncRect()); return;
    }
    if (languageRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        /* Split like the theme button, and through both setters like it: the
         * board keeps the choice and Lang draws by it. The runtime sees the
         * change and repaints the whole screen (BrainoApp::tickLanguage()). */
        const Rect box = languageRect();
        const bool back = touch.x < box.x + box.w / 2;
        uint8_t next = board.language();
        do {
            next = static_cast<uint8_t>((next + (back ? Lang::COUNT - 1 : 1)) % Lang::COUNT);
        } while (!Lang::available(static_cast<Lang::Id>(next)));
        board.setLanguage(next);
        Lang::setCurrent(static_cast<Lang::Id>(next));
        return;
    }
    const bool less = Ui::levelLess(brightRect()).contains(touch.x, touch.y, TOUCH_HIT_SLOP);
    if (less || Ui::levelMore(brightRect()).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        held_ = less ? Held::BrightLess : Held::BrightMore;
        repeat_.press(millis());
        stepLevel(host, held_, false);
        return;
    }
}

void SettingsApp::updateNearbyTab(GameHost& host, const TouchPoint& touch) {
    Board& board = host.board();
    if (bleRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        board.setBleBeaconEnabled(!board.bleBeaconEnabled());
        /* Nearby play rides on this radio. Turning the beacon off stands it
         * down (NearbyPlay::tick watches for exactly that); turning the beacon
         * back on re-arms whatever the owner had chosen here. So the switches
         * that ride on it change with it. */
        markControl(bleRect());
        markControl(nearbyRect());
        markControl(newsRect());
        markControl(findAlertRect());
        if (board.bleBeaconEnabled() && board.nearbyEnabled()) HearNearby::switchedOn();
        return;
    }
    if (hearRect().w > 0 && hearRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        board.playSound(Sound::Tap);
        HearNearby::fix();
        return;
    }
    if (whoIsHereRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        host.openNearby();
        return;
    }
    const bool play = nearbyRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP);
    const bool news = !play && newsRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP);
    const bool find = !play && !news && findAlertRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP);
    if (!play && !news && !find) return;
    if (!board.bleBeaconEnabled() || (find && !Board::hasSound())) {
        /* Refusing out loud beats a switch that flips and does nothing. */
        board.beepError();
        return;
    }
    if (play) {
        NearbyPlay::setEnabled(board, !NearbyPlay::enabled());
        if (NearbyPlay::enabled()) HearNearby::switchedOn();
        markControl(nearbyRect());
        return;
    }
    if (news) {
        board.setNearbyNewsShown(!board.nearbyNewsShown());
        markControl(newsRect());
        return;
    }
    /* No soundEnabled() guard: muted is precisely when this matters, because
     * it decides whether a find may unmute the console to answer. */
    const bool ring = !board.findAlertEnabled();
    board.setFindAlertEnabled(ring);
    if (ring && board.soundEnabled()) board.playSound(Sound::Bell);
    markControl(findAlertRect());
}

Rect SettingsApp::heldRect() const {
    switch (held_) {
        case Held::BrightLess: return Ui::levelLess(brightRect());
        case Held::BrightMore: return Ui::levelMore(brightRect());
        case Held::VolumeLess: return Ui::levelLess(volumeRect());
        case Held::VolumeMore: return Ui::levelMore(volumeRect());
        default: return Rect{0, 0, 0, 0};
    }
}

/* One step, from a press (`held` false) or a held button: applied now,
 * stored once the presses stop (Board::stepVolume(), issue 185), heard at the
 * new level as LevelSlide::heard() says, and the bar with its readout
 * repainted. */
void SettingsApp::stepLevel(GameHost& host, Held which, bool held) {
    Board& board = host.board();
    const bool up = which == Held::BrightMore || which == Held::VolumeMore;
    if (which == Held::VolumeLess || which == Held::VolumeMore) {
        const bool moved = board.stepVolume(up, held);
        if (LevelSlide::heard(moved, held)) board.playSound(Sound::Coin);
        if (moved || !held) markLevel(volumeRect());
    } else if (board.stepBrightness(up, held) || !held) {
        markLevel(brightRect());
    }
}

#if GUME_SOUND_SETS
/* The set before or the one after, round and round, heard as it is chosen: a
 * few notes, long enough to know it by and short enough to press through them
 * all. Muted, the choice is kept and playSound() stays silent. */
void SettingsApp::stepSoundSet(Board& board, bool back) {
    const uint8_t last = SoundSets::asTheTheme();
    const uint8_t now = board.soundSet();
    board.setSoundSet(back ? (now == 0 ? last : static_cast<uint8_t>(now - 1))
                           : (now == last ? 0 : static_cast<uint8_t>(now + 1)));
    board.playSound(Sound::LevelUp);
    markControl(soundSetRow());
}
#endif

/* The readout sits 10 to 12px above the row (renderDeviceTab,
 * renderSoundTab), so the repaint takes in 14 rows above it. */
void SettingsApp::markLevel(const Rect& row) {
    markControl(Rect{row.x, static_cast<int16_t>(row.y - 14), row.w,
                     static_cast<int16_t>(row.h + 14)});
}

void SettingsApp::renderStatic(GameHost& host) {
    syncPanel(host);
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    if (pinTask_ == PinTask::None) Ui::drawTopBar(host.board(), title());

    /* The change-PIN flow owns the whole screen while it runs, so it gets no
     * tab strip. Entering and leaving it are both full repaints, so the strip
     * cannot be left behind.
     *
     * The pad's chrome belongs here rather than in renderDynamic(): the keys,
     * the heading and Back do not change while a PIN is being typed, and
     * repainting them on every digit is what made this screen flash. */
    if (pinTask_ != PinTask::None) {
        renderPinPadChrome(host, pinTask_ == PinTask::Current ||
                                         pinTask_ == PinTask::Erase ? tr("Enter Admin PIN")
                                 : pinTask_ == PinTask::SetNew ? tr("Enter new PIN")
                                                               : tr("Re-enter new PIN"));
        Ui::setNextStop(Rect{0, 0, 0, 0});   // renderPinDots() names it, afresh for each PIN
        goOn_ = GoOn::First;                 // and the tab is gone back to after it
        return;
    }

    /* Five tabs across 320px is 64px each, 54 of it for the label, and every
     * one of these is whole there in every language: tools/lang_fit.py holds
     * them to it. */
    static const char* const TAB_LABELS[TAB_COUNT] = {Lang::key("Device"), Lang::key("Nearby"), Lang::key("Power"), Lang::key("Sound"), Lang::key("Admin")};
    for (uint8_t i = 0; i < TAB_COUNT; ++i) {
        Ui::drawTab(tft, tabRect(i), tr(TAB_LABELS[i]), static_cast<Tab>(i) == tab_);
    }
    Ui::drawTabBaseline(tft, 52, 0, panelW_, tabRectFor(tab_));
    if (goOn_ != GoOn::Stay) Ui::placeNextStop(goOnRect());
    goOn_ = GoOn::Stay;
}

void SettingsApp::markControl(const Rect& r) {
    if (r.w <= 0 || r.h <= 0) { markDirty(); return; }
    if (dirtyRect_.w <= 0) {
        dirtyRect_ = r;
    } else {
        /* Two controls changed before either was painted -- a cycle that
         * turns another row inert, say. Cover both rather than dropping one;
         * the union of two rows is still a fraction of the body. */
        const int16_t x1 = static_cast<int16_t>(max(dirtyRect_.x + dirtyRect_.w, r.x + r.w));
        const int16_t y1 = static_cast<int16_t>(max(dirtyRect_.y + dirtyRect_.h, r.y + r.h));
        dirtyRect_.x = static_cast<int16_t>(min(dirtyRect_.x, r.x));
        dirtyRect_.y = static_cast<int16_t>(min(dirtyRect_.y, r.y));
        dirtyRect_.w = static_cast<int16_t>(x1 - dirtyRect_.x);
        dirtyRect_.h = static_cast<int16_t>(y1 - dirtyRect_.y);
    }
    markDirty();
}

void SettingsApp::renderDynamic(GameHost& host) {
    syncPanel(host);
    Ui::Renderer& tft = host.display();
    const bool previewFrame = previewOnly_;
    previewOnly_ = false;
    const bool showPreview = previewShown(host.board());
    if (!showPreview) previewRunning_ = false;

    /* Nothing changed but the preview: move it on and touch nothing else. */
    if (previewFrame && showPreview && previewRunning_ && !needsFullRender() &&
        dirtyRect_.w <= 0) {
        Savers::previewFrame(preview_, tft, millis());
        return;
    }

    /* A keypress changes four dots. It does not need the body cleared, and
     * clearing it is precisely what the flicker was -- so this returns before
     * the fill below rather than after it. */
    if (pinTask_ != PinTask::None) {
        renderPinDots(host);
        dirtyRect_ = Rect{0, 0, 0, 0};
        return;
    }

    /* The body is everything below the tab strip. A full repaint of it is
     * ~187 rows over SPI; one control is a tenth of that. */
    const int16_t bodyY = 53;
    const int16_t bodyH = static_cast<int16_t>(panelH_ - bodyY);
    Rect box{0, bodyY, panelW_, bodyH};

    /* A full render is entering the screen, changing tab or rotating, and all
     * three genuinely change the whole picture -- the rect is ignored there. */
    const bool whole = needsFullRender() || dirtyRect_.w <= 0;
    if (!whole) {
        box = dirtyRect_;
        /* Clamp into the body. A control's own Rect cannot escape it, but a
         * union of two can round outward, and a viewport wider than the panel
         * is how the tab strip got painted over once already. */
        if (box.y < bodyY) {
            box.h = static_cast<int16_t>(box.h - (bodyY - box.y));
            box.y = bodyY;
        }
        if (box.x < 0) { box.w = static_cast<int16_t>(box.w + box.x); box.x = 0; }
        if (box.x + box.w > panelW_) box.w = static_cast<int16_t>(panelW_ - box.x);
        if (box.y + box.h > panelH_) box.h = static_cast<int16_t>(panelH_ - box.y);
        if (box.w <= 0 || box.h <= 0) { dirtyRect_ = Rect{0, 0, 0, 0}; return; }
        /* A couple of pixels of daylight: a button paints a shadow and a bevel
         * outside the rect it was measured from, and clipping those off leaves
         * a hairline of the old fill along the edge. */
        box.x = static_cast<int16_t>(box.x > 2 ? box.x - 2 : 0);
        box.y = static_cast<int16_t>(box.y > bodyY + 2 ? box.y - 2 : bodyY);
        box.w = static_cast<int16_t>(box.x + box.w + 4 <= panelW_ ? box.w + 4 : panelW_ - box.x);
        box.h = static_cast<int16_t>(box.y + box.h + 4 <= panelH_ ? box.h + 4 : panelH_ - box.y);
        /* vpDatum=false keeps drawing coordinates absolute, so the renderers
         * below need to know nothing about any of this. */
        tft.setViewport(box.x, box.y, box.w, box.h, false);
    }

    /* Clear the ground first: the tab renderers paint controls onto whatever
     * is already there rather than erasing behind themselves -- a value going
     * from "100%" to "25%" would otherwise leave its tail. Inside a viewport
     * this clears only the box. */
    tft.fillRect(box.x, box.y, box.w, box.h, Ui::bg());

    switch (tab_) {
        case Tab::Device: renderDeviceTab(host); break;
        case Tab::Nearby: renderNearbyTab(host); break;
        case Tab::Power:  renderPowerTab(host);  break;
        case Tab::Sound:  renderSoundTab(host);  break;
        case Tab::Admin:  renderAdminTab(host);  break;
    }
    tft.setTextDatum(TL_DATUM);
    if (!whole) tft.resetViewport();
    dirtyRect_ = Rect{0, 0, 0, 0};

    /* Start the preview over wherever the repaint reached its box: the tab
     * renderer has just painted the box black under it. A repaint clipped
     * to another control leaves it running. */
    if (showPreview) {
        const Rect saver = saverStyleRect();
        const bool reached = whole || !(box.x + box.w <= saver.x || saver.x + saver.w <= box.x ||
                                        box.y + box.h <= saver.y || saver.y + saver.h <= box.y);
        if (reached || !previewRunning_) {
            Savers::previewBegin(preview_, tft, saverPreviewArea(),
                                 Savers::fromStored(host.board().saverStyle()), millis());
            previewRunning_ = true;
        }
    }
}
