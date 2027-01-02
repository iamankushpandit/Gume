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
#include "PlayerBubbles.h"
#include "AppVersion.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/LauncherLayout.h"
#include "ui/NoticePlace.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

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
    stopFor_ = Phase::Pick;
    backToPencil_ = false;
    draft_ = "";
    menuFor_ = 0;
    gameScroll_ = 0;
    edit_.forget();
    look_ = lookOf(host, editShown(host.board()));
    markFullDirty();
}

void ProfileApp::resume(GameHost& host, uint32_t awayMs) {
    (void)host;
    (void)awayMs;
    edit_.forget();
    if (editPhase()) phase_ = Phase::Pick;
    markFullDirty();
}

void ProfileApp::end(GameHost& host) {
    (void)host;
    edit_.forget();
}

bool ProfileApp::editShown(Board& board) const {
    return PickerEdit::shown(board.isAdminProfile(board.activeProfile()));
}

bool ProfileApp::editAllowed(Board& board) const {
    return PickerEdit::allowed(edit_, board.isAdminProfile(board.activeProfile()));
}

bool ProfileApp::editPhase() const {
    return phase_ == Phase::Menu || phase_ == Phase::Rename || phase_ == Phase::Games ||
           phase_ == Phase::Look || phase_ == Phase::Give;
}

/* The menu, or a new player's name, for the administrator who has given the
 * PIN on this visit; the PIN pad for one who has not. Nobody else gets here:
 * there is no pencil and no Add Player to press. */
void ProfileApp::openEdit(Board& board, uint8_t profile) {
    const bool admin = board.isAdminProfile(board.activeProfile());
    if (PickerEdit::needsPin(edit_, admin)) {
        beginPinEntry(profile, profile == 0xFF ? PinPurpose::AddPlayer : PinPurpose::OpenMenu);
        return;
    }
    if (!editAllowed(board)) {
        board.beepError();
        return;
    }
    if (profile == 0xFF) {
        startAddPlayer();
        return;
    }
    menuFor_ = profile;
    phase_ = Phase::Menu;
    markFullDirty();
}

void ProfileApp::startAddPlayer() {
    editing_ = 0xFF;
    draft_ = "";
    keyLower_ = false;
    phase_ = Phase::Rename;
    keypad_.begin();
    markFullDirty();
}

/* The administrator cannot be removed by anybody; anyone else only by the
 * administrator who gave the PIN on this visit, because it destroys that
 * player's scores and mastery data for good. */
bool ProfileApp::mayRemove(Board& board) const {
    return !board.isAdminProfile(menuFor_) && editAllowed(board);
}

/* Where everything stands is PlayerBubbles.h's; this is the same circles as
 * the squares they are drawn in. */
namespace {
Rect round(int16_t cx, int16_t cy, int16_t r) {
    return Rect{static_cast<int16_t>(cx - r), static_cast<int16_t>(cy - r),
                static_cast<int16_t>(2 * r + 1), static_cast<int16_t>(2 * r + 1)};
}
}   // namespace

Rect ProfileApp::playerRect(uint8_t i, int16_t screenW, int16_t screenH, bool inUse,
                            const PlayerBubbles::Look& look) {
    const PlayerBubbles::Box c = PlayerBubbles::ringed(
        PlayerBubbles::place(i, screenW, screenH, look, inUse));
    return Rect{c.x, c.y, c.w, c.h};
}
Rect ProfileApp::pencilRect(uint8_t i, int16_t screenW, int16_t screenH, bool inUse,
                            const PlayerBubbles::Look& look) {
    const PlayerBubbles::Place p = PlayerBubbles::place(i, screenW, screenH, look, inUse);
    return round(p.px, p.py, p.pr);
}
PlayerBubbles::Look ProfileApp::lookOf(GameHost& host, bool withAdd) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    PlayerBubbles::Look look;
    look.count = placeCount(board, withAdd);
    look.pencils = withAdd;
    look.done = doneShown(board);
    int16_t widest = 0;
    const auto measure = [&](const char* name) {
        const int16_t w = static_cast<int16_t>(tft.textWidth(name, Ui::Type::Text) + 1);   // + bold
        if (w > widest) widest = w;
    };
    for (uint8_t i = 0; i < board.playerCount(); ++i) measure(board.shownProfileName(i));
    measure(board.shownProfileName(Board::GUEST_INDEX));
    if (withAdd && board.playerCount() + 1 < PlayerBubbles::PLACES) measure(tr("Add Player"));
    look.widest = widest;
    look.copyW = Ui::copyrightWidth(tft);
    look.batteryW = Ui::batteryBadgeWidth(tft, 100);
    look.signsW = LauncherLayout::pickerSignsWidth(static_cast<int16_t>(tft.width()));
    return look;
}
uint8_t ProfileApp::placeCount(Board& board, bool withAdd) {
    const uint8_t taken = static_cast<uint8_t>(board.playerCount() + 1);
    return withAdd && taken < PlayerBubbles::PLACES ? static_cast<uint8_t>(taken + 1) : taken;
}
bool ProfileApp::doneShown(Board& board) { return board.isAdminProfile(board.activeProfile()); }

Rect ProfileApp::doneRect(int16_t screenW, int16_t screenH) const {
    return Rect{static_cast<int16_t>(screenW - 94), static_cast<int16_t>(screenH - 30), 86, 25};
}
Rect ProfileApp::noteOkRect(int16_t screenW, int16_t screenH) const {
    const PlayerBubbles::Box ok = PlayerBubbles::noteOk(screenW, screenH, LauncherLayout::pickerSignsWidth(screenW),
                                                        noteLines_);
    return Rect{ok.x, ok.y, ok.w, ok.h};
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
    Ui::clearBoardStops();      // the tour's own card says what can be pressed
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

void ProfileApp::updatePick(GameHost& host, const TouchPoint& touch) {
    Board& board = host.board();
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());
    if (doneShown(board) && doneRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        host.goHome();
        return;
    }
    const uint8_t rows = rowCount(board);
    /* The pencils and Add Player are the administrator's (issue 188): for
     * anybody else they are not drawn, and a press where they would be
     * presses nothing -- not the bubble beside it either, so no place on the
     * screen answers that cannot be seen. */
    const bool editing = editShown(board);
    /* Worked out once a press: Add Player has the place after Guest's, while
     * there is one, and every pencil is judged before any bubble. */
    PlayerBubbles::Place places[PlayerBubbles::PLACES];
    bool pencil[PlayerBubbles::PLACES] = {};
    uint8_t profs[PlayerBubbles::PLACES] = {};
    uint8_t n = 0;
    for (; n < rows && n < PlayerBubbles::PLACES; ++n) {
        profs[n] = profileForRow(board, n);
        pencil[n] = profs[n] != Board::GUEST_INDEX;
        places[n] = PlayerBubbles::place(n, W, H, look_, profs[n] == board.activeProfile());
    }
    const bool add = editing && rows < PlayerBubbles::PLACES;
    if (add) places[n++] = PlayerBubbles::place(rows, W, H, look_, false);
    const PlayerBubbles::Picked picked = PlayerBubbles::pick(places, pencil, n, touch.x, touch.y);
    if (picked.hit == PlayerBubbles::Hit::None) return;
    if (add && picked.place == rows) {
        openEdit(board, 0xFF);
        return;
    }
    {
        const uint8_t prof = profs[picked.place];
        const bool guest = prof == Board::GUEST_INDEX;
        if (picked.hit == PlayerBubbles::Hit::Pencil) {
            if (editing) openEdit(board, prof);
            return;
        }
        /* The PIN every time, not just from a non-admin profile: "already
         * admin" is not evidence that the person holding the device is the
         * one who typed it. */
        if (board.isAdminProfile(prof)) {
            beginPinEntry(prof, PinPurpose::Switch);
            return;
        }
        edit_.forget();
        board.setActiveProfile(prof);
        board.beepOk();
        if (guest && !guestTold_) {
            guestTold_ = true;
            phase_ = Phase::GuestNote;
            markFullDirty();
            return;
        }
        host.goHome();
    }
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
    /* Every frame, because the card it is about may be taken out. */
    if (phase_ == Phase::Give && host.askedToGive() == nullptr) {
        (void)updateGive(host, touch);
        return;
    }
    if (!touch.justPressed && typed == 0) return;
    if (!host.requireCapability(APP_CAP_PROFILES, "manage profiles")) {
        return;
    }
    /* The second lock behind the pencil's: the menu, a name, the games and
     * the look are this visit's PIN's, whatever press or key got here. */
    if (editPhase() && !editAllowed(host.board())) {
        phase_ = Phase::Pick;
        draft_ = "";
        Ui::setTheme(static_cast<Ui::Theme>(theme(host.board())));
        markFullDirty();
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
        updatePick(host, touch);
        return;
    }
    if (phase_ == Phase::GuestNote) {
        if (noteOkRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) host.goHome();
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
            /* Any player could once delete a sibling in two taps with no
             * confirmation (mayRemove()). */
            if (!mayRemove(board)) {
                board.beepError();
                return;
            }
            if (!board.removePlayer(menuFor_)) board.beepError();   // still on the list
            menuFor_ = 0xFF;                // nobody's pencil to go back to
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
                 * including themselves, and only once the PIN is given on this
                 * visit. Without it the feature enforced nothing: a player
                 * opened their own row and turned back on everything that had
                 * been hidden from them, and later anybody holding a console
                 * the administrator had left on the picker did. */
                if (!editAllowed(board)) {
                    board.beepError();
                    return;
                }
                tickedRow_ = row;
                const AppDefinition& app = playerChoosableAt(gi);
                tickGame(host, app, !board.gameVisibleFor(app.visibilityKey(), menuFor_, app.defaultVisible()));
                return;
            }
        }
        return;
    }

    if (phase_ == Phase::Give) {
        (void)updateGive(host, touch);
        return;
    }

    if (phase_ == Phase::PinEntry) {
        updatePinEntry(host, touch);
        return;
    }

    // ---- rename / create ----
    updateRename(host, touch);
}
