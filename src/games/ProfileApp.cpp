// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ProfileApp.h"
#include "ProfileRename.h"
#include "AppVersion.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/LauncherLayout.h"
#include "ui/NoticePlace.h"
#include "ui/Lang.h"

using Lang::tr;

uint8_t ProfileApp::listedApps(Board& board) const {
    return board.isAdminProfile(menuFor_) ? playableAppCount() : playerChoosableCount();
}

namespace {
constexpr uint8_t KEY_COLS = 6;
constexpr uint8_t KEY_ROWS = 5;
const char* const KEYS[KEY_ROWS] = {
    "ABCDEF", "GHIJKL", "MNOPQR", "STUVWX", "YZ -<>"
};
}

const char* ProfileApp::title() const { return "Profiles"; }

void ProfileApp::begin(GameHost& host) {
    (void)host.requireCapability(APP_CAP_PROFILES, "open profiles");
    phase_ = Phase::Pick;
    draft_ = "";
    menuFor_ = 0;
    gameScroll_ = 0;
    markFullDirty();
}

/* One header bar, both orientations.
 *
 * This briefly needed a taller portrait bar with the copyright stacked under
 * the title, because the old product mark at font 4 was most of a 240px screen and
 * the two collided. "Braino!" is half the width and the collision is gone: the
 * title runs to about x=80 in portrait and the copyright right-aligns from
 * x=124, so a single 30px bar carries both. Rename the product to something
 * long again and this is the first thing to re-measure -- portrait is the tight
 * one, and the row pitch below depends on the bar staying 30px. */
Rect ProfileApp::headerRect(int16_t screenW, int16_t screenH) const {
    (void)screenH;
    return Rect{0, 0, screenW, 30};
}

/* Rows are packed against both ends: the header plus its two lines of prompt
 * text above, and the Add / Done buttons at screenH - 30 below. Six rows (five
 * players and the guest) have to fit between them, so the pitch here and the
 * prompt baselines in render() are one budget -- move either and re-check the
 * last row against the buttons. */
namespace {
constexpr int16_t rowsTop(bool tall)   { return tall ? 62 : 60; }
constexpr int16_t rowsPitch(bool tall) { return tall ? 38 : 25; }
constexpr int16_t rowsHeight(bool tall){ return tall ? 33 : 23; }
constexpr int16_t rowsMenuW(bool tall) { return tall ? 54 : 62; }
}   // namespace

Rect ProfileApp::slotRect(uint8_t i, int16_t screenW, int16_t screenH) {
    const bool tall = screenH > screenW;
    return Rect{8, static_cast<int16_t>(rowsTop(tall) + i * rowsPitch(tall)),
                static_cast<int16_t>(screenW - 22 - rowsMenuW(tall)), rowsHeight(tall)};
}
Rect ProfileApp::menuRect(uint8_t i, int16_t screenW, int16_t screenH) {
    const bool tall = screenH > screenW;
    return Rect{static_cast<int16_t>(screenW - 8 - rowsMenuW(tall)),
                static_cast<int16_t>(rowsTop(tall) + i * rowsPitch(tall)),
                rowsMenuW(tall), rowsHeight(tall)};
}
int16_t ProfileApp::batterySlot(Ui::Renderer& tft) {
    /* The badge's width at 100 -- the width it always has -- so the slot
     * does not move as the charge falls. 0 where there is no badge. */
    const int16_t badge = Ui::batteryBadgeWidth(tft, 100);
    return badge > 0 ? static_cast<int16_t>(badge + 16) : 0;
}
Rect ProfileApp::addRect(int16_t screenW, int16_t screenH, int16_t slot) const {
    const int16_t gap = slot > 8 ? slot : 8;
    const int16_t w = static_cast<int16_t>((screenW - 16 - gap) / 2);
    return Rect{8, static_cast<int16_t>(screenH - 30), w, 26};
}
Rect ProfileApp::doneRect(int16_t screenW, int16_t screenH, int16_t slot) const {
    const int16_t gap = slot > 8 ? slot : 8;
    const int16_t w = static_cast<int16_t>((screenW - 16 - gap) / 2);
    return Rect{static_cast<int16_t>(screenW - 8 - w), static_cast<int16_t>(screenH - 30), w, 26};
}

Rect ProfileApp::keyRect(uint8_t row, uint8_t col, int16_t screenW, int16_t screenH) const {
    const bool tall = screenH > screenW;
    const int16_t margin = 8;
    const int16_t gap = 4;
    const int16_t keyW = static_cast<int16_t>((screenW - 2 * margin - (KEY_COLS - 1) * gap) / KEY_COLS);
    const int16_t keyH = tall ? 36 : 26;
    const int16_t pitch = tall ? 40 : 29;
    const int16_t y0 = tall ? 92 : 86;
    return Rect{static_cast<int16_t>(margin + col * (keyW + gap)),
                static_cast<int16_t>(y0 + row * pitch), keyW, keyH};
}
/* 0 Rename, 1 Games, 2 Remove, 3 Cancel, 4 Theme and saver. Portrait is one
 * column, Theme and saver after Games; landscape is three rows, Rename and
 * Games, Theme and saver across, Remove and Cancel -- five rows do not fit
 * above the note on a 240px panel. */
Rect ProfileApp::menuActionRect(uint8_t i, int16_t screenW, int16_t screenH) const {
    if (screenH > screenW) {
        const int16_t actionW = static_cast<int16_t>(min<int16_t>(200, screenW - 40));
        const uint8_t row = i == 4 ? 2 : (i < 2 ? i : static_cast<uint8_t>(i + 1));
        return Rect{static_cast<int16_t>((screenW - actionW) / 2),
                    static_cast<int16_t>(NoticePlace::menuTop(true) + row * 42), actionW, 36};
    }
    const int16_t wide = static_cast<int16_t>(min<int16_t>(300, screenW - 40));
    const int16_t gap = 8;
    const int16_t half = static_cast<int16_t>((wide - gap) / 2);
    const int16_t x0 = static_cast<int16_t>((screenW - wide) / 2);
    const uint8_t row = i < 2 ? 0 : (i == 4 ? 1 : 2);
    const int16_t y = static_cast<int16_t>(NoticePlace::menuTop(false) + row * 42);
    if (i == 4) return Rect{x0, y, wide, 34};
    const bool right = (i == 1 || i == 3);
    return Rect{static_cast<int16_t>(right ? x0 + half + gap : x0), y, half, 34};
}

Rect ProfileApp::gameCheckRect(uint8_t row, int16_t screenW) {
    return Rect{8, static_cast<int16_t>(62 + row * 29),
                static_cast<int16_t>(screenW - 16), 27};
}
Rect ProfileApp::gamesBackRect(int16_t screenW) const {
    return NoticePlace::playerBack(screenW);
}
Rect ProfileApp::gamesPrevRect(int16_t screenH) const {
    return Rect{8, static_cast<int16_t>(screenH - 30), 92, 25};
}
Rect ProfileApp::gamesNextRect(int16_t screenW, int16_t screenH) const {
    return Rect{static_cast<int16_t>(screenW - 100), static_cast<int16_t>(screenH - 30), 92, 25};
}

void ProfileApp::drawAsPicture(GameHost& host, bool gamesList, uint8_t player) {
    phase_ = gamesList ? Phase::Games : Phase::Pick;
    menuFor_ = player;
    gameScroll_ = 0;
    requestRender();
    picture_ = true;
    render(host);
    picture_ = false;
    clearDirty();
    phase_ = Phase::Pick;
}

uint8_t ProfileApp::visibleGameRows(int16_t screenH) const {
    const int16_t usable = static_cast<int16_t>(screenH - 92);
    if (usable <= 0) return 3;
    return static_cast<uint8_t>(min<int16_t>(8, max<int16_t>(3, usable / 29)));
}

uint8_t ProfileApp::rowCount(Board& board) const {
    return static_cast<uint8_t>(board.playerCount() + 1);
}

uint8_t ProfileApp::profileForRow(Board& board, uint8_t row) const {
    return (row < board.playerCount()) ? row : Board::GUEST_INDEX;
}

void ProfileApp::update(GameHost& host, const TouchPoint& touch) {
    /* The keyboard came off with its field open and the keypad left off:
     * put the keypad back, so the field can still be finished. */
    if ((phase_ == Phase::Rename || phase_ == Phase::PinEntry) && keypad_.lost()) {
        markFullDirty();
    }
    if (phase_ == Phase::Look && !hostTypedChar(host)) {   // its preview runs every frame
        updateLook(host, touch);
        return;
    }
    const char typed = hostTypedChar(host);
    if (!touch.justPressed && typed == 0) return;
    if (!host.requireCapability(APP_CAP_PROFILES, "manage profiles")) {
        return;
    }
    /* A typed character goes to the two phases with a field, and never
     * through the touch tests below: on its frame the touch coordinates are
     * the last touch's, and would press that again. */
    if (typed != 0) {
        if (phase_ == Phase::PinEntry) {
            typePinChar(host, typed);
        } else if (phase_ == Phase::Rename) {
            typeRenameChar(host, typed);
        }
        return;
    }
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());

    if (phase_ == Phase::Pick) {
        const uint8_t rows = rowCount(board);
        for (uint8_t r = 0; r < rows; ++r) {
            const uint8_t prof = profileForRow(board, r);
            if (menuRect(r, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                if (prof == Board::GUEST_INDEX) return;
                /* Edit leads to rename and to the admin's own game list, so it
                 * is as privileged as switching into the profile and is gated
                 * the same way. */
                if (board.isAdminProfile(prof)) {
                    beginPinEntry(prof, PinPurpose::OpenMenu);
                    return;
                }
                menuFor_ = prof;
                phase_ = Phase::Menu;
                markFullDirty();
                return;
            }
            if (slotRect(r, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                /* Every time, not just from a non-admin profile: "already
                 * admin" is not evidence that the person holding the device is
                 * the one who typed the PIN. */
                if (board.isAdminProfile(prof)) {
                    beginPinEntry(prof, PinPurpose::Switch);
                    return;
                }
                board.setActiveProfile(prof);
                board.beepOk();
                host.goHome();
                return;
            }
        }
        const int16_t slot = batterySlot(host.display());
        if (addRect(W, H, slot).contains(touch.x, touch.y, TOUCH_HIT_SLOP) &&
            board.playerCount() < Board::MAX_PLAYERS) {
            editing_ = 0xFF;
            draft_ = "";
            keyLower_ = false;
            phase_ = Phase::Rename;
            keypad_.begin();
            markFullDirty();
            return;
        }
        if (doneRect(W, H, slot).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.goHome();
        }
        return;
    }

    if (phase_ == Phase::Menu) {
        if (menuActionRect(0, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            editing_ = menuFor_;
            draft_ = board.profileName(menuFor_);
            keyLower_ = draft_.length() > 0;
            phase_ = Phase::Rename;
            keypad_.begin();
            markFullDirty();
            return;
        }
        if (menuActionRect(1, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            gameScroll_ = 0;
            phase_ = Phase::Games;
            markFullDirty();
            return;
        }
        if (menuActionRect(2, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* Two separate conditions, and both matter. The admin profile
             * cannot be removed by anybody; and removing anyone else is the
             * admin's call, because it destroys that player's scores and
             * mastery data for good. Any player could previously delete a
             * sibling in two taps with no confirmation. */
            if (board.isAdminProfile(menuFor_) ||
                !board.isAdminProfile(board.activeProfile())) {
                board.beepError();
                return;
            }
            board.removePlayer(menuFor_);
            phase_ = Phase::Pick;
            markFullDirty();
            return;
        }
        if (menuActionRect(3, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::Pick;
            markFullDirty();
            return;
        }
        if (menuActionRect(4, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (!lookOffered(board)) {
                board.beepError();
                return;
            }
            openLook(host);
        }
        return;
    }

    if (phase_ == Phase::Games) {
        const uint8_t visible = visibleGameRows(H);
        if (gamesBackRect(W).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::Menu;   // where it was opened from, as the theme page does
            markFullDirty();
            return;
        }
        if (gamesPrevRect(H).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && gameScroll_ > 0) {
            gameScroll_ = static_cast<uint8_t>(gameScroll_ >= visible ? gameScroll_ - visible : 0);
            markFullDirty(); return;
        }
        if (gamesNextRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP) &&
            gameScroll_ + visible < listedApps(board)) {
            gameScroll_ = static_cast<uint8_t>(gameScroll_ + visible);
            markFullDirty(); return;
        }
        for (uint8_t row = 0; row < visible; ++row) {
            const uint8_t gi = gameScroll_ + row;
            if (gi >= listedApps(board)) break;
            if (gameCheckRect(row, W).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                /* Who may play what is the admin's decision, for every player
                 * including themselves. Anyone may read the list -- a player
                 * seeing which games are switched off is fine, and better than
                 * a launcher that is short for reasons nobody will explain --
                 * but only the admin may change it. Without this the feature
                 * enforced nothing: a player opened their own row and turned
                 * back on everything that had been hidden from them. */
                if (!board.isAdminProfile(board.activeProfile())) {
                    board.beepError();
                    return;
                }
                const AppDefinition& app = playerChoosableAt(gi);
                board.setGameVisibleFor(app.visibilityKey(), menuFor_,
                    !board.gameVisibleFor(app.visibilityKey(), menuFor_, app.defaultVisible()));
                markFullDirty(); return;
            }
        }
        return;
    }

    if (phase_ == Phase::PinEntry) {
        updatePinEntry(host, touch);
        return;
    }

    // ---- rename / create ----
    updateRename(host, touch);
}
