// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ProfileRename.h"
#include "ProfileApp.h"
#include "hal/Board.h"
#include "ui/Keypad.h"
#include "ui/Lang.h"
#include "ui/NoticePlace.h"

using Lang::tr;

/* The keyboard itself lives in ui/Keypad -- grid maths, hit testing and
 * drawing, computed once so they cannot disagree. What stays here is the only
 * part that is about profiles: what a keystroke MEANS. OK commits a new player
 * or a rename, DEL trims the draft, everything else is a character. */

/* Centred horizontally at the bottom of the screen (same row as Add / Done
 * on the picker), both orientations. */
Rect ProfileApp::renameCancelRect(int16_t screenW, int16_t screenH) const {
    return Rect{static_cast<int16_t>((screenW - 52) / 2), static_cast<int16_t>(screenH - 30), 52, 22};
}

void ProfileApp::updateRename(GameHost& host, const TouchPoint& touch) {
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());

    if (renameCancelRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        phase_ = Phase::Pick;
        draft_ = "";
        markFullDirty();
        return;
    }
    if (keypad_.hidden()) {
        /* A keyboard is typing the name: Cancel, the keyboard button and OK
         * are all there is to press. */
        if (Ui::Typing::toggleRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            keypad_.show();
            markFullDirty();
        } else if (Ui::Typing::acceptRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            applyRenameKey(host, Ui::Keypad::ACCEPT);
        }
        return;
    }
    /* Shift keyboard up so Cancel (at bottom) sits above it, both visible.
     * Portrait: keyboard bottom (default) = 92 + 160 + 36 = 288.
     * Cancel top = 290.  Gap = 2px.  For 4px gap: keyboard bottom = 286.
     * yOffset = 286 - 288 = -2.
     * Landscape: keyboard bottom (default) = 86 + 116 + 26 = 228.
     * Cancel top = 210.  Overlap = 18px.  For 4px gap: keyboard bottom = 206.
     * yOffset = 206 - 228 = -22. */
    const char ch = Ui::Keypad::hit(touch.x, touch.y, W, H,
                                    Ui::Keypad::FOOTER_BUTTON, keyLower_);
    if (ch == 0) {
        return;
    }
    applyRenameKey(host, ch);
}

/* One key of the name field, from the keypad or a keyboard. */
void ProfileApp::applyRenameKey(GameHost& host, char ch) {
    Board& board = host.board();
    if (ch == Ui::Keypad::SHIFT) {
        keyLower_ = !keyLower_;
    } else if (ch == Ui::Keypad::BACKSPACE) {
        if (draft_.length() > 0) draft_.remove(draft_.length() - 1);
        if (draft_.length() == 0) keyLower_ = false;   // a new name starts with a capital
    } else if (ch == Ui::Keypad::ACCEPT) {
        if (!editAllowed(board)) {       // a name is this visit's PIN's to store
            board.beepError();
            phase_ = Phase::Pick;
            draft_ = "";
            markFullDirty();
            return;
        }
        if (editing_ == 0xFF) {
            if (draft_.length() > 0) {
                if (board.addPlayer(draft_) == 0xFF) board.beepError();   // not on the list
            } else {
                board.beepError();
                return;
            }
        } else if (draft_.length() > 0 && !board.setProfileName(editing_, draft_)) {
            board.beepError();   // the list still has the old name
        }
        phase_ = Phase::Pick;
        markFullDirty();
        return;
    } else if (draft_.length() < Board::PROFILE_NAME_MAX) {
        draft_ += ch;
        /* Like a phone: after a letter, small letters, until Shift. */
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z')) keyLower_ = true;
    }
    markDirty();
}

/* A keyboard's character, as the keypad key it presses -- so the field
 * takes letters, digits and spaces from either, and nothing else. */
void ProfileApp::typeRenameChar(GameHost& host, char typed) {
    const char ch = Ui::Keypad::fromTyped(typed);
    if (ch != 0) {
        applyRenameKey(host, ch);
    }
}

void ProfileApp::renderRename(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());

    drawTitle(host);
    const int16_t fieldW = static_cast<int16_t>(min<int16_t>(240, W - 40));
    /* With the keypad off the field takes its space: wider, taller, and in
     * the middle of the panel with the hint under it. */
    const Rect field = keypad_.hidden()
        ? Ui::Typing::fieldRect(W, H, NoticePlace::NAME_FIELD_Y)
        : Rect{static_cast<int16_t>((W - fieldW) / 2), NoticePlace::NAME_FIELD_Y, fieldW, 30};
    tft.fillRoundRect(field.x, field.y, field.w, field.h, 4, Ui::surface());
    tft.drawRoundRect(field.x, field.y, field.w, field.h, 4, Ui::outline());
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(draft_.length() ? draft_.c_str() : "...",
                   W / 2, static_cast<int16_t>(field.y + field.h / 2), Ui::Type::Display);

    /* Cancel button, centred horizontally at the bottom of the screen. */
    Ui::drawButton(tft, renameCancelRect(W, H), tr("Cancel"), Ui::panel(), Ui::outline(),
                   Ui::text(), false, Ui::Type::Caption);

    if (keypad_.hidden()) {
        Ui::Typing::drawHint(tft, W, static_cast<int16_t>(field.y + field.h + 10));
        Ui::Typing::drawToggle(tft, Ui::Typing::toggleRect(W, H));
        Ui::Typing::drawAccept(tft, Ui::Typing::acceptRect(W, H), tr("OK"));
    } else {
        Ui::Keypad::draw(tft, W, H, Ui::Keypad::FOOTER_BUTTON, keyLower_);
    }
    tft.setTextDatum(TL_DATUM);
}