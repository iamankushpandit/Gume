// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SettingsApp.h"

#include "engine/NearbyPlay.h"
#include "engine/Savers.h"
#include "hal/BleBeacon.h"
#include "hal/Board.h"
#include "hal/DevicePose.h"
#include "hal/HearNearby.h"
#include "hal/LevelReach.h"
#include "hal/ScreenTurns.h"
#include "hal/SoundSets.h"
#include "hal/SystemSuspend.h"
#include "ui/Lang.h"

using Lang::tr;

/* The tab bodies -- Device, Nearby, Power and Sound -- and the geometry of their rows.
 *
 * Every row here is a Rect accessor plus a renderer that draws into it, and
 * the touch handler in SettingsApp.cpp reads the same accessor. That is the
 * whole reason the geometry lives beside the drawing rather than in the
 * handler: a control the player can see and cannot press is the failure this
 * arrangement exists to make impossible.
 *
 * Admin lives in SettingsPin.cpp with the pad it opens. */

/* Device tab: four rows of 30px, then the brightness slider.
 *
 * The second row is three to a line -- Network, the language and Light --
 * and the third is the NTP resync beside the letter search, whose name needs
 * two thirds of it. Reset has the last row to itself rather than sitting
 * beside a harmless toggle -- it is the one destructive control here.
 *
 * Language shows each language's own name and steps both ways, like the
 * theme: whoever landed on one they cannot read knows their own when it
 * comes round.
 *
 * Everything about other consoles is on a tab of its own (issue 325). */
/* ---- the shared grid -------------------------------------------------
 *
 * Every control on every tab sits on one grid, so a taller or wider panel
 * moves them all together rather than one tab at a time. The arithmetic is
 * chosen to reproduce the original 320x240 numbers exactly: at that size the
 * pitch works out to 34 and the columns to 144 wide at x = 8 and x = 164,
 * which is where they have always been.
 *
 * On a bigger panel the rows spread and the buttons grow with them, capped so
 * a very tall screen does not turn four controls into four slabs. Larger
 * targets are the point on this board -- it is here for players who want a
 * plainer screen and an easier thing to hit. */
namespace {
constexpr int16_t SETTINGS_MARGIN = 8;
constexpr int16_t SETTINGS_GAP = 12;
constexpr int16_t SETTINGS_TOP = 58;
constexpr int16_t SETTINGS_BOTTOM_RESERVE = 36;   // the brightness bar
constexpr int16_t SETTINGS_MIN_PITCH = 34;
constexpr int16_t SETTINGS_MAX_ROW_H = 44;

/* The Sound tab's own stack -- see the comment above muteRect(). Gaps rather
 * than a pitch, because this tab's bands are not all the same height. */
constexpr int16_t SOUND_GAP = 4;
constexpr int16_t SOUND_CAPTION_H = 12;   // the "Volume" / "70%" line
constexpr int16_t SOUND_TRACK_H = 32;     // the slider itself
constexpr int16_t SOUND_FOOT_GAP = 8;
constexpr int16_t SOUND_STEP_W = 44;      // the set before, and the one after
}  // namespace

int16_t SettingsApp::gridRowPitch() const {
    const int16_t avail = static_cast<int16_t>(
        panelH_ - SETTINGS_BOTTOM_RESERVE - SETTINGS_MARGIN - SETTINGS_TOP);
    const int16_t pitch = static_cast<int16_t>(avail / 4);
    return pitch < SETTINGS_MIN_PITCH ? SETTINGS_MIN_PITCH : pitch;
}

int16_t SettingsApp::gridRowHeight() const {
    const int16_t h = static_cast<int16_t>(gridRowPitch() - 4);
    return h > SETTINGS_MAX_ROW_H ? SETTINGS_MAX_ROW_H : h;
}

Rect SettingsApp::gridCell(uint8_t row, uint8_t col) const {
    const int16_t colW = static_cast<int16_t>(
        (panelW_ - SETTINGS_MARGIN - SETTINGS_GAP - SETTINGS_GAP) / 2);
    const int16_t x = col == 0
        ? SETTINGS_MARGIN
        : static_cast<int16_t>(SETTINGS_MARGIN + colW + SETTINGS_GAP);
    return Rect{x, static_cast<int16_t>(SETTINGS_TOP + row * gridRowPitch()),
                colW, gridRowHeight()};
}

Rect SettingsApp::gridWide(uint8_t row) const {
    return Rect{SETTINGS_MARGIN,
                static_cast<int16_t>(SETTINGS_TOP + row * gridRowPitch()),
                static_cast<int16_t>(panelW_ - SETTINGS_MARGIN * 2),
                gridRowHeight()};
}

/* Three to a row, on the same margins: a third of what two gaps leave. */
Rect SettingsApp::gridThird(uint8_t row, uint8_t col) const {
    constexpr int16_t gap = 8;
    const int16_t colW = static_cast<int16_t>((panelW_ - SETTINGS_MARGIN * 2 - gap * 2) / 3);
    return Rect{static_cast<int16_t>(SETTINGS_MARGIN + col * (colW + gap)),
                static_cast<int16_t>(SETTINGS_TOP + row * gridRowPitch()),
                colW, gridRowHeight()};
}

/* The second and the third of them as one. */
Rect SettingsApp::gridTwoThirds(uint8_t row) const {
    const Rect from = gridThird(row, 1);
    const Rect to = gridThird(row, 2);
    return Rect{from.x, from.y, static_cast<int16_t>(to.x + to.w - from.x), from.h};
}

/* Where the screen cannot turn -- the console under a television
 * (hal/ScreenTurns.h) -- there is no orientation to offer: the theme takes
 * the whole top row and the layout control is an empty rect, which nothing
 * draws and nothing presses, as Deep sleep is on the Power tab. */
Rect SettingsApp::themeRect() const {
    return ScreenTurns::possible() ? gridCell(0, 0) : gridWide(0);
}
Rect SettingsApp::layoutRect() const {
    return ScreenTurns::possible() ? gridCell(0, 1) : Rect{0, 0, 0, 0};
}
Rect SettingsApp::wifiRect()    const { return gridThird(1, 0); }
Rect SettingsApp::languageRect() const { return gridThird(1, 1); }
Rect SettingsApp::lightRect()   const { return gridThird(1, 2); }
Rect SettingsApp::ntpSyncRect() const { return gridThird(2, 0); }
Rect SettingsApp::lettersRect()  const { return gridTwoThirds(2); }
/* Shares Reset's row, and only where there is a game to show or hide. */
Rect SettingsApp::unplayableRect() const {
    return unplayable_ ? gridTwoThirds(3) : Rect{0, 0, 0, 0};
}
Rect SettingsApp::resetRect()   const { return unplayable_ ? gridThird(3, 0) : gridWide(3); }

/* Nearby tab: the beacon and what rides on it, then what to do about the
 * consoles that are here, and the sentences under them. */
Rect SettingsApp::bleRect()       const { return gridCell(0, 0); }
Rect SettingsApp::nearbyRect()    const { return gridCell(0, 1); }
Rect SettingsApp::newsRect()      const { return gridWide(1); }
Rect SettingsApp::findAlertRect() const { return gridCell(2, 0); }
Rect SettingsApp::whoIsHereRect() const { return gridCell(2, 1); }
Rect SettingsApp::hearRect() const {
    return shownHear_ == HearNearby::Can::Hear ? Rect{0, 0, 0, 0} : gridWide(3);
}
Rect SettingsApp::nearbyNotesRect() const {
    const Rect above = shownHear_ == HearNearby::Can::Hear ? whoIsHereRect() : hearRect();
    const int16_t y = static_cast<int16_t>(above.y + above.h + 8);
    return Rect{SETTINGS_MARGIN, y, static_cast<int16_t>(panelW_ - SETTINGS_MARGIN * 2),
                static_cast<int16_t>(panelH_ - y)};
}

/* The brightness bar is pinned to the bottom rather than following the grid:
 * it is the only continuous control here and it reads as a footer. */
Rect SettingsApp::brightRect() const {
    return Rect{SETTINGS_MARGIN,
                static_cast<int16_t>(panelH_ - SETTINGS_BOTTOM_RESERVE),
                static_cast<int16_t>(panelW_ - SETTINGS_MARGIN * 2), 32};
}

/* Sound tab: NOT the shared four-row grid, and it cannot be.
 *
 * Every other tab stacks plain buttons, which is exactly what
 * gridRowPitch() is sized for -- 34px on a 240 panel. This tab has buttons
 * PLUS a caption line above the slider and two lines of
 * footnote, and a 44px slider band does not fit in a 34px row.
 *
 * It did not fit before either, and the panel showed it: the caption is drawn
 * 12px above the slider, the slider sat at the grid's row 1 (y=92), so the
 * caption landed at 80 -- eight pixels INSIDE the mute button above it, which
 * ran from 58 to 88. Every owner saw "Volume" printed across the bottom of the
 * mute switch. What hid it from review was the mock-up: gen_screens.py had
 * copied a comment here that still described a pitch of ~45 (rows at 58 / 104
 * / 148), so the picture drew a layout the firmware had not produced for some
 * time, and the two were never compared to anything but themselves.
 *
 * So this tab measures its own bands, in the order they are drawn, each from
 * the one above it. The row height is still borrowed from the grid so the
 * buttons match the other tabs, and everything scales with the panel: on 240
 * that is mute 58-88, caption 92-104, track 104-136, tests 140-170, footnotes
 * at 178 and 194.
 *
 * Do not restate those numbers anywhere else. Derive them, as gen_screens.py
 * now does, or the next reader inherits the same lie. */
Rect SettingsApp::muteRect() const {
    /* Half of its row where there is a choice of sets: that takes the test
     * buttons' row, and "Say hello" comes up beside this one. */
    const int16_t w = SoundSets::offered()
        ? static_cast<int16_t>((panelW_ - SETTINGS_MARGIN - SETTINGS_GAP - SETTINGS_GAP) / 2)
        : static_cast<int16_t>(panelW_ - SETTINGS_MARGIN * 2);
    return Rect{SETTINGS_MARGIN, SETTINGS_TOP, w, gridRowHeight()};
}

#if GUME_SOUND_SETS
/* Which set of sounds plays: the row under the volume, in a build that
 * carries more than one. The name in the middle is the test button. */
Rect SettingsApp::soundSetRow() const {
    const Rect v = volumeRect();
    return Rect{SETTINGS_MARGIN, static_cast<int16_t>(v.y + v.h + SOUND_GAP),
                static_cast<int16_t>(panelW_ - SETTINGS_MARGIN * 2), gridRowHeight()};
}
Rect SettingsApp::soundSetBackRect() const {
    const Rect r = soundSetRow();
    return Rect{r.x, r.y, SOUND_STEP_W, r.h};
}
Rect SettingsApp::soundSetOnRect() const {
    const Rect r = soundSetRow();
    return Rect{static_cast<int16_t>(r.x + r.w - SOUND_STEP_W), r.y, SOUND_STEP_W, r.h};
}
Rect SettingsApp::soundSetRect() const {
    const Rect r = soundSetRow();
    return Rect{static_cast<int16_t>(r.x + SOUND_STEP_W + SETTINGS_GAP), r.y,
                static_cast<int16_t>(r.w - 2 * (SOUND_STEP_W + SETTINGS_GAP)), r.h};
}
#endif

/* The slider TRACK, with its caption in the SOUND_CAPTION_H above it.
 *
 * A fixed height rather than the row height: a button gets easier to hit as it
 * grows, a slider does not -- what matters is the length of its travel, which
 * is already the full width. Letting it take a 46px row made drawSlider centre
 * the track low while the caption stayed pinned to the rect's top edge, and
 * left the two floating apart. */
Rect SettingsApp::volumeRect() const {
    const Rect m = muteRect();
    return Rect{SETTINGS_MARGIN,
                static_cast<int16_t>(m.y + m.h + SOUND_GAP + SOUND_CAPTION_H),
                static_cast<int16_t>(panelW_ - SETTINGS_MARGIN * 2),
                SOUND_TRACK_H};
}

Rect SettingsApp::testCueRect() const {
#if GUME_SOUND_SETS
    return soundSetRect();
#else
    const Rect v = volumeRect();
    const int16_t colW = static_cast<int16_t>(
        (panelW_ - SETTINGS_MARGIN - SETTINGS_GAP - SETTINGS_GAP) / 2);
    return Rect{SETTINGS_MARGIN,
                static_cast<int16_t>(v.y + v.h + SOUND_GAP), colW,
                gridRowHeight()};
#endif
}

Rect SettingsApp::testVoiceRect() const {
    const Rect a = SoundSets::offered() ? muteRect() : testCueRect();
    return Rect{static_cast<int16_t>(SETTINGS_MARGIN + a.w + SETTINGS_GAP),
                a.y, a.w, a.h};
}

/* Power tab: four full-width rows, so the labels have room to say what the
 * setting actually does rather than abbreviating to fit half a screen.
 *
 * Wake lock sits with them because it is the last thing in the idle sequence:
 * saver, sleep, then what it takes to get back.
 *
 * Deep sleep shares its row where the device can suspend at all, which is the
 * one step further down that sequence. Where it cannot -- every ESP32 board --
 * the control is not drawn rather than greyed: nothing about the board will
 * ever make it work, so there is nothing for it to tell an owner. */
/* The left column is the three delays and the lock, one above the other; the
 * right column, from row 1 down, is the saver itself -- a live picture of the
 * one chosen, with its name along the foot. A tap on its left half steps back
 * through the savers, on its right half on. Deep sleep, where a platform has
 * it, takes the right half of the top row. */
Rect SettingsApp::idleActionRect() const {
    return SystemSuspend::supported() ? gridCell(0, 0) : gridWide(0);
}
Rect SettingsApp::idleAfterRect()  const { return gridCell(1, 0); }
Rect SettingsApp::sleepAfterRect() const { return gridCell(2, 0); }
Rect SettingsApp::wakeLockRect()   const { return gridCell(3, 0); }
Rect SettingsApp::deepSleepRect() const {
    return SystemSuspend::supported() ? gridCell(0, 1) : Rect{0, 0, 0, 0};
}
Rect SettingsApp::saverStyleRect() const {
    const Rect top = gridCell(1, 1);
    const Rect bottom = gridCell(3, 1);
    return Rect{top.x, top.y, top.w, static_cast<int16_t>(bottom.y + bottom.h - top.y)};
}
namespace {
constexpr int16_t SAVER_NAME_H = 18;   // the strip the name sits in
constexpr int16_t SAVER_INSET = 3;     // inside the outline, clear of the d-pad's ring
}
Rect SettingsApp::saverNameRect() const {
    const Rect r = saverStyleRect();
    return Rect{static_cast<int16_t>(r.x + SAVER_INSET),
                static_cast<int16_t>(r.y + r.h - SAVER_INSET - SAVER_NAME_H),
                static_cast<int16_t>(r.w - 2 * SAVER_INSET), SAVER_NAME_H};
}
Rect SettingsApp::saverPreviewArea() const {
    const Rect r = saverStyleRect();
    const Rect name = saverNameRect();
    return Rect{static_cast<int16_t>(r.x + SAVER_INSET), static_cast<int16_t>(r.y + SAVER_INSET),
                static_cast<int16_t>(r.w - 2 * SAVER_INSET),
                static_cast<int16_t>(name.y - 1 - (r.y + SAVER_INSET))};
}

bool SettingsApp::previewShown(Board& board) const {
    return tab_ == Tab::Power && pinTask_ == PinTask::None &&
           board.idleAction() != Board::IdleAction::SleepOnly;
}

bool SettingsApp::sleepRowActive(Board& board) const {
    return board.idleAction() == Board::IdleAction::SaverThenSleep;
}

void SettingsApp::cycleScreenSaver(Board& board) {
    const uint16_t current = board.screenSaverSeconds();
    const uint16_t next = current < 60 ? 60 : (current < 120 ? 120 : (current < 300 ? 300 : 30));
    board.setScreenSaverSeconds(next);
}

void SettingsApp::cycleSleepSeconds(Board& board) {
    const uint16_t current = board.sleepSeconds();
    const uint16_t next = current < 30 ? 30 : (current < 60 ? 60 : (current < 120 ? 120 :
                          (current < 300 ? 300 : 15)));
    board.setSleepSeconds(next);
}

void SettingsApp::cycleSaverStyle(Board& board, bool back) {
    const uint8_t count = static_cast<uint8_t>(Savers::Style::Count);
    const uint8_t current = static_cast<uint8_t>(Savers::fromStored(board.saverStyle()));
    board.setSaverStyle(static_cast<uint8_t>((current + (back ? count - 1 : 1)) % count));
}

void SettingsApp::cycleIdleAction(Board& board) {
    switch (board.idleAction()) {
        case Board::IdleAction::SaverThenSleep:
            board.setIdleAction(Board::IdleAction::SleepOnly); break;
        case Board::IdleAction::SleepOnly:
            board.setIdleAction(Board::IdleAction::SaverOnly); break;
        default:
            board.setIdleAction(Board::IdleAction::SaverThenSleep); break;
    }
}

void SettingsApp::cycleNtpResyncHours(Board& board) {
    const uint8_t current = board.ntpResyncHours();
    const uint8_t next = current >= Board::NTP_RESYNC_MAX_HOURS
        ? Board::NTP_RESYNC_MIN_HOURS
        : static_cast<uint8_t>(current + 1);
    board.setNtpResyncHours(next);
}

void SettingsApp::renderDeviceTab(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const bool admin = isAdmin(board);

    char label[80];
    /* Chevrons because the button is split: left half back, right half
     * forward. One way round, undoing a tap would mean going through every
     * other theme. */
    snprintf(label, sizeof(label), "< %s >",
             Ui::themeWord(static_cast<Ui::Theme>(board.themeMode())));
    Ui::drawButton(tft, themeRect(), label,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    /* LANDSCAPE and PORTRAIT on screen, Horizontal and Vertical in the code.
     * The enum keeps its names -- they are what Board, the console command and
     * every layout test say -- but the two words an owner knows for a screen
     * turned on its side are the photographer's, not the geometry teacher's.
     *
     * Chevrons, like the theme button and for its reason: this is four
     * positions now, and the button is split so a step too far is one tap to
     * undo rather than three. It lost its "Menu:" prefix when it stopped
     * being only about the menu -- the 180 positions turn everything. */
    /* "Auto" where the device's pose decides (a motion sensor, and Auto
     * chosen): the four names say what the owner fixed, and with Auto they
     * have fixed nothing. None at all where the screen cannot turn. */
    if (layoutRect().w > 0) {
        snprintf(label, sizeof(label), "< %s >",
                 (DevicePose::available() && board.autoRotate())
                     ? tr("Auto")
                     : tr(Ui::orientationName(board.layoutMode() == Board::LayoutMode::Vertical,
                                              board.screenFlipped())));
        Ui::drawButton(tft, layoutRect(), label,
                       admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    }
    snprintf(label, sizeof(label), tr("Light: %s"), board.rgbEnabled() ? tr("On") : tr("Off"));
    Ui::drawButton(tft, lightRect(), label,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    /* The ink of the fill, not white. A light accent -- High Contrast's cyan,
     * Pocket's lime -- wants black text, and white on it is barely there. */
    const uint16_t wifiFill = admin ? Ui::accent() : Ui::shade(Ui::panel(), 80);
    Ui::drawButton(tft, wifiRect(), tr("Network"), wifiFill,
                   Ui::outline(), admin ? Ui::onFill(wifiFill) : Ui::muted(), false, Ui::Type::Text);
    snprintf(label, sizeof(label), tr("Sync: %uh"), static_cast<unsigned>(board.ntpResyncHours()));
    Ui::drawButton(tft, ntpSyncRect(), label,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    snprintf(label, sizeof(label), "< %s >", Lang::ownName(Lang::current()));
    Ui::drawButton(tft, languageRect(), label,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    snprintf(label, sizeof(label), tr("Letter search: %s"), board.lettersShown() ? tr("On") : tr("Off"));
    Ui::drawButton(tft, lettersRect(), label,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    if (unplayableRect().w > 0) {
        snprintf(label, sizeof(label), tr("Unplayable games: %s"),
                 board.unplayableShown() ? tr("Dimmed") : tr("Hidden"));
        Ui::drawButton(tft, unplayableRect(), label,
                       admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    }
    const uint16_t resetFill = admin
        ? (confirmReset_ ? Ui::error() : Ui::shade(Ui::error(), 70))
        : Ui::shade(Ui::panel(), 80);
    Ui::drawButton(tft, resetRect(),
                   confirmReset_ ? tr("Tap to ERASE") : tr("Reset device"), resetFill,
                   Ui::outline(), admin ? Ui::onFill(resetFill) : Ui::muted(), false, Ui::Type::Text);

    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    if (!admin) {
        tft.drawString(tr("Settings locked. Only Admin can change."), 8,
                       static_cast<int16_t>(brightRect().y - 10), Ui::Type::Caption);
    } else {
        const char* reach = LevelReach::brightnessNote();
        tft.drawString(confirmReset_ ? tr("Erases scores, names, Wi-Fi and settings")
                                 : (reach ? tr(reach) : tr("Brightness")), 8,
                       static_cast<int16_t>(brightRect().y - 10), Ui::Type::Caption);
        tft.setTextDatum(TR_DATUM);
        snprintf(label, sizeof(label), "%u%%", board.brightness());
        tft.drawString(label, panelW_ - 8, static_cast<int16_t>(brightRect().y - 10), Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
        Ui::drawLevel(tft, brightRect(), board.brightness(), Board::BRIGHTNESS_MIN, 100, admin);
    }
}

/* Everything about other consoles. With the beacon off the rest is greyed,
 * not hidden, and says Off, because that is what it is: the controls are what
 * tell an owner the feature exists, and the second sentence says why they do
 * nothing. Who is here stays live -- Nearby itself says what is switched off. */
void SettingsApp::renderNearbyTab(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const bool admin = isAdmin(board);
    const bool beaconOn = board.bleBeaconEnabled();
    const uint16_t fill = admin ? Ui::panel() : Ui::surface();
    const uint16_t ink = admin ? Ui::text() : Ui::muted();
    const uint16_t riding = admin && beaconOn ? Ui::text() : Ui::muted();

    char label[80];
    snprintf(label, sizeof(label), tr("Beacon: %s"), beaconOn ? tr("On") : tr("Off"));
    Ui::drawButton(tft, bleRect(), label, fill, Ui::outline(), ink, false, Ui::Type::Text);
    snprintf(label, sizeof(label), tr("Nearby play: %s"),
             beaconOn && NearbyPlay::enabled() ? tr("On") : tr("Off"));
    Ui::drawButton(tft, nearbyRect(), label, fill, Ui::outline(), riding, false, Ui::Type::Text);

    /* What the others play and score, told or not. Who is nearby, invitations,
     * pokes and finds are told whatever it says. */
    snprintf(label, sizeof(label), tr("Who is playing what: %s"),
             beaconOn && board.nearbyNewsShown() ? tr("On") : tr("Off"));
    Ui::drawButton(tft, newsRect(), label, fill, Ui::outline(), riding, false, Ui::Type::Text);

    /* Whether a find from another console rings this one. Live while the
     * sound is muted, deliberately: that is exactly the state in which it
     * decides something -- an alert unmutes the console to ring and mutes it
     * again afterwards, and this says whether it may. */
    snprintf(label, sizeof(label), tr("Find alert: %s"),
             board.findAlertEnabled() ? tr("Ring") : tr("Quiet"));
    Ui::drawButton(tft, findAlertRect(), label, fill, Ui::outline(),
                   Board::hasSound() ? riding : Ui::muted(), false, Ui::Type::Text);
    const uint16_t openFill = admin ? Ui::accent() : Ui::shade(Ui::panel(), 80);
    Ui::drawButton(tft, whoIsHereRect(), tr("Who is here"), openFill, Ui::outline(),
                   admin ? Ui::onFill(openFill) : Ui::muted(), false, Ui::Type::Text);

    const Rect notes = nearbyNotesRect();
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    if (!admin) {
        tft.drawString(tr("Settings locked. Only Admin can change."), notes.x, notes.y, Ui::Type::Caption);
        return;
    }
    if (shownHear_ != HearNearby::Can::Hear) {
        /* On, and deaf: what is in the way says more than what the beacon
         * does, and takes its place (issue 437). */
        Ui::drawButton(tft, hearRect(), tr(HearNearby::words(HearNearby::Words::Button)), Ui::warning(),
                       Ui::outline(), Ui::onFill(Ui::warning()), false, Ui::Type::Text);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        const int16_t y = Ui::drawLines(tft, tr(HearNearby::words(HearNearby::Words::Why)), notes.x, notes.y,
                                        notes.w, 12, Ui::Type::Caption);
        Ui::drawLines(tft, tr(HearNearby::words(HearNearby::Words::Never)), notes.x, y, notes.w, 12,
                      Ui::Type::Caption);
        return;
    }
    tft.drawString(tr("Beacon lets consoles in the room see this one."), notes.x, notes.y,
                   Ui::Type::Caption);
    tft.drawString(tr("Turn it off and everything on this page is off."), notes.x,
                   static_cast<int16_t>(notes.y + 16), Ui::Type::Caption);
    snprintf(label, sizeof(label), tr("This console is %s."), BleBeacon::configured().deviceId);
    tft.drawString(label, notes.x, static_cast<int16_t>(notes.y + 32), Ui::Type::Caption);
}

void SettingsApp::renderPowerTab(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const bool admin = isAdmin(board);

    const Board::IdleAction action = board.idleAction();
    const uint16_t idleSecs  = board.screenSaverSeconds();
    const uint16_t sleepSecs = board.sleepSeconds();

    const char* actionName =
        action == Board::IdleAction::SaverThenSleep ? tr("Saver then sleep") :
        action == Board::IdleAction::SleepOnly      ? tr("Sleep only")       : tr("Saver only");

    char buf[96];
    /* Half a row where Deep sleep shares it: the action alone, which the
     * footnote below spells out. */
    if (SystemSuspend::supported()) {
        snprintf(buf, sizeof(buf), "%s", actionName);
    } else {
        snprintf(buf, sizeof(buf), tr("When idle: %s"), actionName);
    }
    Ui::drawButton(tft, idleActionRect(), buf,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    if (idleSecs >= 60 && idleSecs % 60 == 0) {
        snprintf(buf, sizeof(buf), tr("Idle after: %um"), idleSecs / 60);
    } else {
        snprintf(buf, sizeof(buf), tr("Idle after: %us"), idleSecs);
    }
    Ui::drawButton(tft, idleAfterRect(), buf,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(), admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    /* Which saver, shown playing. Black whatever the theme, because that is
     * what the saver draws on; a fill and an outline of one box, so the
     * d-pad's selector stops on it. The picture itself is started by
     * renderDynamic() once this has been drawn (Savers::previewBegin). */
    {
        const Rect r = saverStyleRect();
        const int16_t radius = Ui::cornerRadius();
        tft.fillRoundRect(r.x, r.y, r.w, r.h, radius, TFT_BLACK);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, radius, Ui::outline());
        const bool saverLive = action != Board::IdleAction::SleepOnly;
        const Rect name = saverNameRect();
        const uint16_t strip = Ui::rgb(28, 30, 38);
        tft.fillRect(name.x, name.y, name.w, name.h, strip);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(saverLive && admin ? Ui::rgb(236, 236, 242) : Ui::rgb(140, 144, 156), strip);
        if (saverLive) {
            snprintf(buf, sizeof(buf), "< %s >", tr(Savers::name(Savers::fromStored(board.saverStyle()))));
        } else {
            snprintf(buf, sizeof(buf), "%s", tr("No saver"));
        }
        const uint8_t font = tft.textWidth(buf, Ui::Type::Text) <= name.w - 4 ? 2 : 1;
        tft.drawString(buf, static_cast<int16_t>(name.x + name.w / 2),
                       static_cast<int16_t>(name.y + name.h / 2), font);
        if (!saverLive) {
            const Rect a = saverPreviewArea();
            tft.setTextColor(Ui::rgb(110, 116, 130), TFT_BLACK);
            tft.drawString(tr("Sleep only"), static_cast<int16_t>(a.x + a.w / 2),
                           static_cast<int16_t>(a.y + a.h / 2), Ui::Type::Caption);
        }
        tft.setTextDatum(TL_DATUM);
    }

    /* The sleep delay only means anything when the saver hands over to sleep.
     * The other two policies say so on the button rather than leaving a live
     * control that quietly does nothing. */
    const bool sleepLive = sleepRowActive(board) && admin;
    if (!sleepLive) {
        snprintf(buf, sizeof(buf), tr("Sleep: %s"),
                 action == Board::IdleAction::SleepOnly ? tr("at idle") : tr("never"));
    } else if (sleepSecs >= 60 && sleepSecs % 60 == 0) {
        snprintf(buf, sizeof(buf), tr("Sleep after: %um"), sleepSecs / 60);
    } else {
        snprintf(buf, sizeof(buf), tr("Sleep after: %us"), sleepSecs);
    }
    Ui::drawButton(tft, sleepAfterRect(), buf,
                   sleepLive ? Ui::panel() : Ui::surface(), Ui::outline(),
                   sleepLive ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    /* Always live: it guards the saver as well as sleep, so it means
     * something under all three idle policies. */
    snprintf(buf, sizeof(buf), tr("Hold unlock: %s"),
             board.wakeLockEnabled() ? tr("On") : tr("Off"));
    Ui::drawButton(tft, wakeLockRect(), buf,
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                   admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    const bool canSuspend = SystemSuspend::supported();
    if (canSuspend) {
        snprintf(buf, sizeof(buf), tr("Deep sleep: %s"), board.deepSleepEnabled() ? tr("On") : tr("Off"));
        Ui::drawButton(tft, deepSleepRect(), buf,
                       admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                       admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    }

    /* Say the resulting behaviour in plain words, composed from the live
     * values -- three settings that interact are hard to hold in your head. */
    char explain[160];
    if (!admin) {
        snprintf(explain, sizeof(explain), "%s", tr("Settings locked. Only Admin can change."));
    } else {
        switch (action) {
            case Board::IdleAction::SleepOnly:
                snprintf(explain, sizeof(explain), tr("Screen off at %us. No screen saver."), idleSecs);
                break;
            case Board::IdleAction::SaverOnly:
                snprintf(explain, sizeof(explain), tr("Saver at %us. Screen never turns off."), idleSecs);
                break;
            default:
                snprintf(explain, sizeof(explain), tr("Saver at %us, screen off at %us."),
                         idleSecs, static_cast<uint16_t>(idleSecs + sleepSecs));
                break;
        }
    }
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    const int16_t powerFootY =
        static_cast<int16_t>(wakeLockRect().y + wakeLockRect().h + 6);
    tft.drawString(explain, 8, powerFootY, Ui::Type::Caption);
    if (admin) {
        /* Say what a touch actually does, because the row above changes it.
         * A stray press in a bag is the case this exists for. */
        tft.drawString(board.wakeLockEnabled()
                           ? tr("A touch lights the screen; hold to go back.")
                           : tr("Any touch goes straight back to what you were doing."),
                       8, static_cast<int16_t>(powerFootY + 16), Ui::Type::Caption);
        /* What Deep sleep buys and what it costs, in the one line there is:
         * the battery, and that a touch no longer wakes it. */
        if (canSuspend) {
            const unsigned minutes =
                static_cast<unsigned>(SystemSuspend::AFTER_ASLEEP_MS / 60000UL);
            if (board.deepSleepEnabled()) {
                snprintf(explain, sizeof(explain), tr("Saves battery. After %um asleep, %s wakes it."),
                         minutes, tr(SystemSuspend::wakeHint()));
            } else {
                snprintf(explain, sizeof(explain), tr("Deep sleep saves battery when left asleep %um."),
                         minutes);
            }
            tft.drawString(explain, 8, static_cast<int16_t>(powerFootY + 32), Ui::Type::Caption);
        }
    }
}

/* Sound.
 *
 * Three states, not two, and the difference matters to whoever is holding it:
 * this board cannot make a sound at all; it can and is muted; it can and is
 * not. Collapsing the first into the second would tell an owner their console
 * is muted and leave them looking for the switch that would fix it.
 *
 * The level is shown as the number the codec is actually set to, and the
 * slider's travel ends at AUDIO_VOLUME_MAX. Relabelling that ceiling as 100%
 * would make the control read better and lie -- see the note on drawSlider's
 * maxPct in Ui.h. */
void SettingsApp::renderSoundTab(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const bool admin = isAdmin(board);
    const bool present = Board::hasSound();
    const bool on = present && board.soundEnabled();
    /* Live means "this control will do something if you press it": the board
     * has a speaker, the sound is not muted, and you are the admin. */
    const bool live = on && admin;

    char label[80];
    if (!present) {
        snprintf(label, sizeof(label), "%s", tr("Sound: not on this board"));
    } else {
        snprintf(label, sizeof(label), tr("Sound: %s"), on ? tr("On") : tr("Muted"));
    }
    Ui::drawButton(tft, muteRect(), label,
                   (admin && present) ? Ui::panel() : Ui::surface(), Ui::outline(),
                   (admin && present) ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    /* The footnotes sit under the test buttons, so they move with them. They
     * were at a fixed 190/206, which was under the buttons at 240 tall and
     * straight through them on a taller panel. */
    const int16_t soundFootY = static_cast<int16_t>(
        testCueRect().y + testCueRect().h + SOUND_FOOT_GAP);

    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    const char* reach = present ? LevelReach::volumeNote() : nullptr;
    tft.drawString(reach ? tr(reach) : tr("Volume"), 8,
                   static_cast<int16_t>(volumeRect().y - SOUND_CAPTION_H), Ui::Type::Caption);
    tft.setTextDatum(TR_DATUM);
    if (!present) {
        snprintf(label, sizeof(label), "--");
    } else if (!on) {
        /* The stored level is still shown while muted, greyed. It is what
         * unmuting will come back to, and hiding it makes the switch look
         * like it also reset the volume. */
        snprintf(label, sizeof(label), tr("%u%% (muted)"), board.volume());
    } else {
        snprintf(label, sizeof(label), "%u%%", board.volume());
    }
    tft.drawString(label, panelW_ - 8, static_cast<int16_t>(volumeRect().y - SOUND_CAPTION_H), Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);

    Ui::drawLevel(tft, volumeRect(), present ? board.volume() : 0, 0,
                  Board::AUDIO_VOLUME_MAX, live);

    const uint16_t testFill = live ? Ui::accent() : Ui::shade(Ui::panel(), 80);
    const uint16_t testInk = live ? Ui::onFill(testFill) : Ui::muted();
#if GUME_SOUND_SETS
    /* Live while muted, but for the sample: a set can be chosen in silence. */
    const uint16_t stepFill = (admin && present) ? Ui::panel() : Ui::surface();
    const uint16_t stepInk = (admin && present) ? Ui::text() : Ui::muted();
    Ui::drawButton(tft, soundSetBackRect(), "<", stepFill, Ui::outline(), stepInk, false, Ui::Type::Text);
    Ui::drawButton(tft, soundSetOnRect(), ">", stepFill, Ui::outline(), stepInk, false, Ui::Type::Text);
    snprintf(label, sizeof(label), tr(SoundSets::controlText()), tr(SoundSets::name(board.soundSet())));
    Ui::drawButton(tft, soundSetRect(), label, testFill, Ui::outline(), testInk, false, Ui::Type::Text);
#else
    Ui::drawButton(tft, testCueRect(), tr("Test sound"), testFill,
                   Ui::outline(), testInk, false, Ui::Type::Text);
#endif
    Ui::drawButton(tft, testVoiceRect(), tr("Say hello"), testFill,
                   Ui::outline(), testInk, false, Ui::Type::Text);

    /* Two lines, and both are measured to fit 320px at font 1 -- the longest
     * of them is the not-admin one. Keep any replacement under about 52
     * characters: TFT_eSPI drops characters off the right edge silently. */
    tft.setTextColor(Ui::muted(), Ui::bg());
    if (!admin) {
        tft.drawString(tr("Settings locked. Only Admin can change."), 8, soundFootY, Ui::Type::Caption);
    } else if (!present) {
        tft.drawString(tr("This board has no speaker or audio codec."), 8, soundFootY, Ui::Type::Caption);
        tft.drawString(tr("The case LED still flashes for right and wrong."), 8,
                       static_cast<int16_t>(soundFootY + 16), Ui::Type::Caption);
    } else if (!on) {
        tft.drawString(tr("Muted: no beeps, no cues, no startup voice."), 8, soundFootY, Ui::Type::Caption);
        tft.drawString(tr("The case LED still flashes for right and wrong."), 8,
                       static_cast<int16_t>(soundFootY + 16), Ui::Type::Caption);
    } else {
        tft.drawString(tr("Volume is capped for young ears."), 8, soundFootY, Ui::Type::Caption);
        tft.drawString(tr("Every sound is made by the device, not a file."), 8,
                       static_cast<int16_t>(soundFootY + 16), Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}
