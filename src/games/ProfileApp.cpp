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

/* Small padlock, centred on (cx, cy): a 9x7 body with a shackle arc above it.
 * Drawn from primitives rather than added to LauncherIcons because it is a
 * row badge, not a launcher tile. */
void drawLockBadge(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t colour) {
    const int16_t bodyW = 9, bodyH = 7;
    const int16_t bx = static_cast<int16_t>(cx - bodyW / 2);
    const int16_t by = static_cast<int16_t>(cy - 1);
    tft.fillRoundRect(bx, by, bodyW, bodyH, 2, colour);
    // Shackle: two uprights and a cap, one pixel in from each body edge.
    tft.drawFastVLine(static_cast<int16_t>(bx + 2), static_cast<int16_t>(by - 4), 4, colour);
    tft.drawFastVLine(static_cast<int16_t>(bx + bodyW - 3), static_cast<int16_t>(by - 4), 4, colour);
    tft.drawFastHLine(static_cast<int16_t>(bx + 2), static_cast<int16_t>(by - 5),
                      static_cast<int16_t>(bodyW - 4), colour);
}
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
                    static_cast<int16_t>(76 + row * 42), actionW, 36};
    }
    const int16_t wide = static_cast<int16_t>(min<int16_t>(300, screenW - 40));
    const int16_t gap = 8;
    const int16_t half = static_cast<int16_t>((wide - gap) / 2);
    const int16_t x0 = static_cast<int16_t>((screenW - wide) / 2);
    const uint8_t row = i < 2 ? 0 : (i == 4 ? 1 : 2);
    const int16_t y = static_cast<int16_t>(64 + row * 42);
    if (i == 4) return Rect{x0, y, wide, 34};
    const bool right = (i == 1 || i == 3);
    return Rect{static_cast<int16_t>(right ? x0 + half + gap : x0), y, half, 34};
}

Rect ProfileApp::gameCheckRect(uint8_t row, int16_t screenW) {
    return Rect{8, static_cast<int16_t>(62 + row * 29),
                static_cast<int16_t>(screenW - 16), 27};
}
Rect ProfileApp::gamesBackRect(int16_t screenW) const {
    return Rect{static_cast<int16_t>(screenW - 72), 4, 64, 24};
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
    render(host);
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
            phase_ = Phase::Pick;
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

bool ProfileApp::renderChrome(GameHost& host) {
    if (phase_ != Phase::Pick) {
        return false;   // no badge, no speaker: the old full repaint
    }
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    bool painted = false;
    const int8_t pct = board.getBatteryPercent();
    const int8_t charger = board.batteryCharger();
    if (pct != shownPct_ || charger != shownCharger_) {
        drawBatterySlot(tft, W, H, pct, charger);
        painted = true;
    }
    const bool muted = !board.soundEnabled();
    if (Board::hasSound() && muted != shownMuted_) {
        const Rect s = LauncherLayout::pickerSpeakerRect(W);
        tft.fillRect(s.x, s.y, s.w, s.h, Ui::bg());
        Ui::drawSpeakerIcon(tft, s, muted, Ui::text());
        shownMuted_ = muted;
        painted = true;
    }
    /* Neither changed, so it was a notification coming or going over the
     * header strip: put the strip back. */
    if (!painted) {
        drawHeaderStrip(tft, W, H);
    }
    return true;
}

void ProfileApp::drawHeaderStrip(Ui::Renderer& tft, int16_t W, int16_t H) {
    const Rect header = headerRect(W, H);
    tft.fillRect(header.x, header.y, header.w, header.h, Ui::surface());
    /* The mark rather than the name in font 4 -- the wordmark variant is
     * cut to that height, so the header's geometry does not move. */
    Ui::drawLogo(tft,
                 static_cast<int16_t>(10 + Ui::logoCentre(Ui::Logo::Word)),
                 15, Ui::text(), Ui::Logo::Word);
    // The mark is the brand's, the copyright is the author's -- two
    // different facts, and AppVersion.h is where both are spelled.
    Ui::drawCopyright(tft, static_cast<int16_t>(W - 8 - Ui::copyrightWidth(tft)), 11, Ui::muted(),
                      Ui::surface());
}

/* The badge in the gap between Add Player and Done, centred on that row.
 * Its own small rect is cleared first, so a reading that becomes unusable
 * leaves nothing behind; nothing else on the screen is touched. */
void ProfileApp::drawBatterySlot(Ui::Renderer& tft, int16_t W, int16_t H, int8_t percent,
                                 int8_t charger) {
    shownPct_ = percent;
    shownCharger_ = charger;
    const int16_t slot = batterySlot(tft);
    if (slot <= 0) return;
    const Rect add = addRect(W, H, slot);
    const int16_t cy = static_cast<int16_t>(add.y + add.h / 2);
    const int16_t badge = static_cast<int16_t>(slot - 16);
    tft.fillRect(static_cast<int16_t>(W / 2 - badge / 2 - 1), static_cast<int16_t>(cy - 9),
                 static_cast<int16_t>(badge + 2), 18, Ui::bg());
    Ui::drawBatteryBadge(tft, static_cast<int16_t>(W / 2), cy, percent, Ui::bg(), charger == 1);
}

bool ProfileApp::headerControls(int16_t screenW, int16_t screenH, Rect& lock,
                                Rect& speaker) const {
    (void)screenH;
    if (phase_ != Phase::Pick) {
        lock = Rect{};
        speaker = Rect{};
        return true;
    }
    lock = LauncherLayout::pickerLockRect(screenW);
    speaker = LauncherLayout::pickerSpeakerRect(screenW);
    return true;
}

/* PROFILES IS A FULL-REPAINT SCREEN, ON PURPOSE.
 *
 * It has five phases with different layouts, it carries the admin PIN pad, and
 * it is the first screen the device shows at boot -- so a stale row here is
 * worse than anywhere else in the firmware, and there is nothing to be gained
 * for it: nothing on this screen is driven by a timer and nobody is waiting on
 * a tap. Its three partial repaints were a page of the games list scrolling
 * (every row changes), a visibility toggle, and a PIN digit; all three now ask
 * for a full repaint, which is exactly what render() already did for them by
 * opening with Ui::clear().
 *
 * So the split here is a migration onto the base class's methods and not an
 * optimisation -- with ONE exception, the PIN dots, which the audit recorded
 * as a candidate and which has now been done. It is the exception because the
 * cost was paid four times in a row while somebody watched: see the note above
 * renderPinPadChrome(). The other candidate, a single visibility row, is still
 * only recorded. */
void ProfileApp::renderStatic(GameHost& host) {
    Ui::clear(host.display());
    /* The pad's keys, heading and Back do not change while a PIN is typed, so
     * they are painted here, once. Every route into and out of PinEntry asks
     * for a full repaint, which is what makes that safe. */
    if (phase_ == Phase::PinEntry) {
        renderPinPadChrome(host);
    }
}

void ProfileApp::renderDynamic(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    const bool tall = H > W;

    if (phase_ == Phase::PinEntry) {
        renderPinDots(host);
        return;
    }
    if (phase_ == Phase::Look) {
        renderLook(host);
        return;
    }

    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TC_DATUM);

    if (phase_ == Phase::Pick) {
        drawHeaderStrip(tft, W, H);

        /* Both lines below sit on the background between the header and the
         * first row. They used to overlap each other by a pixel, and in
         * portrait the guest hint ran straight through the top row -- font 2 is
         * 16px tall and font 1 is 8, so the baselines have to be spaced for the
         * font, not eyeballed. Keep the last line clear of rowsTop(). */
        const int16_t promptY = 32;
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        tft.drawString(tr("Who is playing?"), W / 2, promptY, 2);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(tr("Guest plays without saving scores"),
                       W / 2, static_cast<int16_t>(promptY + 18), 1);

        /* Lock and Mute, which every other screen has in its top bar. The taps
         * are the runtime's (headerControls()), so nothing here tests them. */
        Ui::drawLockIcon(tft, LauncherLayout::pickerLockRect(W), Ui::text(), Ui::bg());
        if (Board::hasSound()) {
            Ui::drawSpeakerIcon(tft, LauncherLayout::pickerSpeakerRect(W), !board.soundEnabled(),
                                Ui::text());
            shownMuted_ = !board.soundEnabled();
        }

        const uint8_t active = board.activeProfile();
        const uint8_t rows = rowCount(board);
        for (uint8_t r = 0; r < rows; ++r) {
            const uint8_t prof = profileForRow(board, r);
            const bool sel = (prof == active);
            const bool guest = (prof == Board::GUEST_INDEX);
            const Rect slot = slotRect(r, W, H);
            Ui::drawButton(tft, slot, board.shownProfileName(prof),
                           sel ? Ui::accent() : (guest ? Ui::surface() : Ui::panel()),
                           Ui::outline(), sel ? Ui::onFill(Ui::accent()) : Ui::text(), false, 2);

            /* A padlock on the admin's row. This is the only cue in the picker
             * that the row will ask for a PIN, so it has to be visible before
             * the tap, not after. Drawn at the right edge of the slot, clear of
             * the centred name. */
            if (board.isAdminProfile(prof)) {
                drawLockBadge(tft, static_cast<int16_t>(slot.x + slot.w - 14),
                              static_cast<int16_t>(slot.y + slot.h / 2),
                              sel ? Ui::onFill(Ui::accent()) : Ui::muted());
            }

            if (!guest) {
                Ui::drawButton(tft, menuRect(r, W, H), tr("Edit"), Ui::surface(),
                               Ui::outline(), Ui::muted(), false, 2);
            }
        }

        const bool canAdd = board.playerCount() < Board::MAX_PLAYERS;
        char label[64];
        snprintf(label, sizeof(label), canAdd ? tr("Add Player") : tr("Max %u"),
                 static_cast<unsigned>(Board::MAX_PLAYERS));
        const int16_t slot = batterySlot(tft);
        Ui::drawButton(tft, addRect(W, H, slot), label,
                       canAdd ? Ui::goFill() : Ui::surface(),
                       Ui::outline(), canAdd ? Ui::inkFor(Ui::goFill()) : Ui::muted(), false, 2);
        Ui::drawButton(tft, doneRect(W, H, slot), tr("Done"), Ui::panel(), Ui::outline(), Ui::text(), false, 2);
        drawBatterySlot(tft, W, H, board.getBatteryPercent(), board.batteryCharger());

        tft.setTextDatum(TL_DATUM);
        return;
    }

    if (phase_ == Phase::Menu) {
        /* Two different questions, and conflating them is how Remove ended up
         * available to everyone: whether the profile being edited is the
         * admin, and whether the person doing the editing is. */
        const bool targetIsAdmin = board.isAdminProfile(menuFor_);
        const bool actorIsAdmin  = board.isAdminProfile(board.activeProfile());
        const bool canRemove     = actorIsAdmin && !targetIsAdmin;

        char who[96];
        snprintf(who, sizeof(who), targetIsAdmin ? tr("%s (Admin)") : "%s",
                 board.shownProfileName(menuFor_));
        tft.drawString(who, W / 2, tall ? 28 : 24, 4);
        Ui::drawButton(tft, menuActionRect(0, W, H), tr("Rename"), Ui::panel(), Ui::outline(), Ui::text(), false, 2);
        Ui::drawButton(tft, menuActionRect(1, W, H), tr("Games"), Ui::accent(),
                       Ui::outline(), Ui::onFill(Ui::accent()), false, 2);
        Ui::drawButton(tft, menuActionRect(2, W, H), tr("Remove"),
                       canRemove ? Ui::stopFill() : Ui::surface(),
                       Ui::outline(), canRemove ? Ui::inkFor(Ui::stopFill()) : Ui::muted(),
                       false, 2);
        Ui::drawButton(tft, menuActionRect(3, W, H), tr("Cancel"), Ui::panel(), Ui::outline(), Ui::text(), false, 2);
        const bool lookOn = lookOffered(board);
        Ui::drawButton(tft, menuActionRect(4, W, H), tr("Theme and saver"),
                       lookOn ? Ui::panel() : Ui::surface(), Ui::outline(),
                       lookOn ? Ui::text() : Ui::muted(), false, 2);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        const char* note = targetIsAdmin ? tr("Admin profile cannot be removed")
                         : !actorIsAdmin ? tr("Only the admin can remove a player")
                                         : tr("Removing also clears their scores");
        tft.drawString(note, W / 2, static_cast<int16_t>(H - 20), 1);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    if (phase_ == Phase::Games) {
        /* Read-only unless the admin is the one looking. The hint line has to
         * say which it is: a checkbox that looks live and does nothing is
         * worse than one that admits it is locked. */
        const bool canEdit = board.isAdminProfile(board.activeProfile());

        tft.drawString(board.shownProfileName(menuFor_), W / 2, 8, 4);
        Ui::drawButton(tft, gamesBackRect(W), tr("Back"), Ui::panel(), Ui::outline(), Ui::text(), false, 2);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        tft.drawString(canEdit ? tr("Tap to show or hide from launcher")
                               : tr("Only the admin can change these"),
                       W / 2, 30, 1);

        const uint8_t visible = visibleGameRows(H);
        for (uint8_t row = 0; row < visible; ++row) {
            const uint8_t gi = gameScroll_ + row;
            if (gi >= listedApps(board)) break;
            const AppDefinition& app = playerChoosableAt(gi);
            const Rect r = gameCheckRect(row, W);
            const bool on = board.gameVisibleFor(app.visibilityKey(), menuFor_,
                                                 app.defaultVisible());
            /* The theme's green, or that green most of the way back to the
             * surface where the list is only being read. */
            const uint16_t tick = canEdit ? Ui::success()
                                          : Ui::mix(Ui::surface(), Ui::success(), 45);
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, Ui::surface());
            tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
            tft.fillRoundRect(r.x + 4, r.y + 6, 16, 16, 3, on ? tick : Ui::panel());
            tft.drawRoundRect(r.x + 4, r.y + 6, 16, 16, 3, Ui::outline());
            if (on) {
                Ui::drawTick(tft, static_cast<int16_t>(r.x + 12), static_cast<int16_t>(r.y + 13),
                             Ui::onFill(tick));
            }
            tft.setTextColor(canEdit ? Ui::text() : Ui::muted(), Ui::surface());
            tft.setTextDatum(ML_DATUM);
            tft.drawString(tr(app.label()), r.x + 28, r.y + r.h / 2, 2);
        }

        const bool canPrev = gameScroll_ > 0;
        const bool canNext = gameScroll_ + visible < listedApps(board);
        Ui::drawPagerButton(tft, gamesPrevRect(H), tr("Prev"), canPrev);
        Ui::drawPagerButton(tft, gamesNextRect(W, H), tr("Next"), canNext);

        const uint8_t page  = static_cast<uint8_t>(gameScroll_ / visible + 1);
        const uint8_t pages = static_cast<uint8_t>((listedApps(board) + visible - 1) / visible);
        char pager[8];
        snprintf(pager, sizeof(pager), "%u/%u", page, pages);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(pager, W / 2, static_cast<int16_t>(H - 18), 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    // ---- rename / create ----
    renderRename(host);
}
