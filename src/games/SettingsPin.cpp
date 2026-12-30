// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SettingsApp.h"
#include "hal/PhoneLink.h"

#include "hal/Board.h"
#include "hal/ScreenPin.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

/* The PIN pad, and the Admin tab that is the only way into it.
 *
 * The pad is a modal: while `pinTask_` is anything but None it owns the whole
 * screen, so there is never a half-changed PIN visible behind it. It has three
 * jobs -- enter a new PIN, confirm it, and cancel out -- and keeping the hit
 * testing in one place is what stops the renderer and the handler disagreeing
 * about which cell is which. */

namespace {
/* PIN pad geometry, matching ProfileApp's: three columns, four rows, the
 * last row being DEL / 0 / OK. */
constexpr uint8_t PIN_PAD_COLS = 3;
constexpr uint8_t PIN_PAD_ROWS = 4;
constexpr int16_t PIN_PAD_TOP  = 92;
constexpr int16_t PIN_DOT_Y    = 74;
constexpr int16_t PIN_DOT_R    = 7;
constexpr uint8_t PIN_LENGTH   = 4;
/* The dots with the keypad off: larger, and centred between the heading
 * and the bottom row, with the hint under them. As ProfilePin's. */
constexpr int16_t PIN_DOT_R_BIG     = 12;
constexpr int16_t PIN_DOT_PITCH_BIG = 40;
int16_t pinDotY(int16_t screenH) { return static_cast<int16_t>(screenH / 2 - 12); }
}

/* The Admin tab's rows, stated top down against 240px: tab baseline at 52,
 * the PIN row 58-88, two lines about the PIN at 93 and 105, the admin's name
 * at 120 (lower in Hindi, whose lines are taller), setting up again and the
 * tour side by side 140-170, the calibration row 176-206, and the footer at
 * 220. There is no room for a fifth thing here. */
Rect SettingsApp::changePinRect() const { return Rect{8, 58, 304, 30}; }
Rect SettingsApp::setupAgainRect() const { return Rect{8, 140, 148, 30}; }
Rect SettingsApp::tourRect() const { return Rect{164, 140, 148, 30}; }
Rect SettingsApp::recalibrateRect() const { return Rect{8, 176, 304, 30}; }

bool SettingsApp::kioskShown() const {
    return !BOARD.touch.needsCalibration() && ScreenPin::available();
}

/* Yes and No ask Android to pin and to stop, as the setup's step does, and
 * store the answer for every start after. As the device owner the first
 * press arms and the second gives the tablet back: Braino stops being its
 * owner, no reset needed, and the answer becomes No so that nothing pins
 * again at the next start. */
void SettingsApp::pressKiosk(GameHost& host) {
    Board& board = host.board();
    if (ScreenPin::owned()) {
        if (!confirmGiveBack_) {
            confirmGiveBack_ = true;
        } else {
            confirmGiveBack_ = false;
            /* No is stored first: Android may close Braino while it lets
             * go, and the next start must not pin again. Should it fail,
             * Braino is still the owner, which pins whatever is stored. */
            board.setScreenPinChoice(ScreenPin::Choice::No);
            if (ScreenPin::giveBack()) {
                board.beepOk();
            } else {
                board.beepError();
            }
        }
        markControl(recalibrateRect());
        return;
    }
    const bool on = board.screenPinChoice() != ScreenPin::Choice::Yes;
    board.setScreenPinChoice(on ? ScreenPin::Choice::Yes : ScreenPin::Choice::No);
    ScreenPin::pin(on);
    board.beepOk();
    markControl(recalibrateRect());
}

/* Abandons a half-finished PIN change. Without it a mis-tap on Change PIN
 * traps the admin on the pad with no way back. */
Rect SettingsApp::pinCancelRect() const { return Rect{6, 6, 52, 22}; }

/* Standard PIN pad, laid out against the live panel size so it works in both
 * orientations and, more importantly, so every row lands above the bottom
 * edge. The previous version hard-coded rows at y=220 and buttons at y=270 on
 * a 240px-tall panel: the bottom row and both actions were drawn off-screen,
 * leaving nothing to press. */
Rect SettingsApp::pinKeyRect(uint8_t row, uint8_t col, int16_t screenW, int16_t screenH) const {
    const int16_t top    = PIN_PAD_TOP;
    const int16_t bottom = static_cast<int16_t>(screenH - 6);
    const int16_t pitchY = static_cast<int16_t>((bottom - top) / PIN_PAD_ROWS);
    const int16_t keyH   = static_cast<int16_t>(pitchY - 5);

    const int16_t keyW   = static_cast<int16_t>(min<int16_t>(70, (screenW - 40) / PIN_PAD_COLS - 8));
    const int16_t pitchX = static_cast<int16_t>(keyW + 8);
    const int16_t left   = static_cast<int16_t>((screenW - (pitchX * (PIN_PAD_COLS - 1) + keyW)) / 2);

    return Rect{static_cast<int16_t>(left + col * pitchX),
                static_cast<int16_t>(top + row * pitchY), keyW, keyH};
}

/* Bottom row, outer cells -- accessors so the renderer and the touch handler
 * cannot disagree about where they are. */
Rect SettingsApp::pinDeleteRect(int16_t screenW, int16_t screenH) const {
    return pinKeyRect(3, 0, screenW, screenH);
}
Rect SettingsApp::pinConfirmRect(int16_t screenW, int16_t screenH) const {
    return pinKeyRect(3, 2, screenW, screenH);
}

void SettingsApp::appendPinDigit(uint8_t digit) {
    if (enteredPinDigits_ < PIN_LENGTH) {
        enteredPin_ = static_cast<uint16_t>(enteredPin_ * 10 + digit);
        enteredPinDigits_++;
        pinTyped_ = true;
        markDirty();
    }
}

void SettingsApp::deletePinDigit() {
    if (enteredPinDigits_ > 0) {
        enteredPin_ /= 10;
        enteredPinDigits_--;
        markDirty();
    }
}

/* One pad, three jobs: unlock, enter a new PIN, confirm it. Keeping the hit
 * testing in a single place is what stops the renderer and the handler
 * disagreeing about which cell is which. */
/* OK, from the pad or from a keyboard's Enter. */
void SettingsApp::confirmPin(GameHost& host) {
    Board& board = host.board();
    if (enteredPinDigits_ != PIN_LENGTH) {
        host.beepError();          // partial entry: nothing to judge yet
        return;
    }
    const uint16_t value = enteredPin_;
    enteredPin_ = 0;
    enteredPinDigits_ = 0;
    pinTyped_ = false;

    switch (pinTask_) {
        case PinTask::None:
            break;      // pad is not in use
        case PinTask::Current: {
            const bool ok = value == board.adminPin();
            PhoneLink::pinJudged(ok);   // counted when a phone typed it
            if (!ok) {
                host.beepError();
                markDirty();            // the dots go back to empty; the pad stays
                return;
            }
            pinTask_ = PinTask::SetNew;
            host.beepOk();
            break;
        }
        case PinTask::Erase: {
            const bool ok = value == board.adminPin();
            PhoneLink::pinJudged(ok);   // counted when a phone typed it
            if (!ok) {
                host.beepError();
                markDirty();            // the dots go back to empty; the pad stays
                return;
            }
            pinTask_ = PinTask::None;
            if (host.requireCapability(APP_CAP_FACTORY_RESET, "factory reset")) {
                board.factoryReset();   // starts the console again
            }
            break;
        }
        case PinTask::SetNew:
            pendingPin_ = value;
            pinTask_ = PinTask::ConfirmNew;
            host.beepOk();
            break;
        case PinTask::ConfirmNew:
            /* Only commit when both entries agree -- a mistyped new PIN
             * that is stored anyway locks the owner out of their own
             * device, and there is no recovery path short of a factory
             * reset. */
            if (value == pendingPin_) {
                board.setAdminPin(value);
                host.beepOk();
            } else {
                host.beepError();
            }
            pendingPin_ = 0;
            pinTask_ = PinTask::None;
            break;
    }
    markFullDirty();
    return;
}

/* A digit types a digit, Delete and Enter are DEL and OK; any other key
 * is not on this pad and does nothing. */
void SettingsApp::typePinChar(GameHost& host, char typed) {
    if (typed >= '0' && typed <= '9') {
        appendPinDigit(static_cast<uint8_t>(typed - '0'));
    } else if (typed == '\b') {
        deletePinDigit();
    } else if (typed == '\n') {
        confirmPin(host);
    }
}

bool SettingsApp::handlePinPadTouch(GameHost& host, const TouchPoint& touch) {
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());

    if (keypad_.hidden()) {
        /* A keyboard is typing the digits: Back above, and the keyboard
         * button and OK below, are all there is to press. */
        if (Ui::Typing::toggleRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            keypad_.show();
            markFullDirty();
            return true;
        }
        if (Ui::Typing::acceptRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            confirmPin(host);
            return true;
        }
        return false;
    }

    if (pinConfirmRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        confirmPin(host);
        return true;
    }

    if (pinDeleteRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        deletePinDigit();
        return true;
    }
    /* Rows 0-2 carry 1-9; row 3 middle cell is 0. DEL and OK are the outer
     * cells of row 3 and were handled above. */
    for (uint8_t row = 0; row < 3; ++row) {
        for (uint8_t col = 0; col < PIN_PAD_COLS; ++col) {
            if (pinKeyRect(row, col, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                appendPinDigit(static_cast<uint8_t>(row * PIN_PAD_COLS + col + 1));
                return true;
            }
        }
    }
    if (pinKeyRect(3, 1, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        appendPinDigit(0);
        return true;
    }
    return false;
}

/* THE PAD IS DRAWN IN TWO HALVES, AND THE DIVIDING LINE IS "DOES A DIGIT
 * CHANGE IT?".
 *
 * Typing a digit changes four small circles and nothing else. The heading, the
 * Back button and all twelve keys are identical before and after. Repainting
 * them anyway cost a fill of the whole body plus twelve drawButton calls per
 * keypress, which on this panel is visible as a flash on every tap -- on a
 * screen where the player is deliberately tapping four times in a row, so it
 * is the most-noticed flicker in the firmware.
 *
 * The heading is chrome rather than content because it only changes between
 * PIN tasks (Enter new -> Re-enter new), and that transition already asks for
 * a full repaint. If a third task is ever added, check that it does too. */
void SettingsApp::renderPinPadChrome(GameHost& host, const char* heading) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());

    Ui::drawButton(tft, pinCancelRect(), tr("Back"), Ui::panel(), Ui::outline(),
                   Ui::text(), false, Ui::Type::Caption);

    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TC_DATUM);
    tft.drawString(heading, W / 2, 38, Ui::Type::Text);

    if (keypad_.hidden()) {
        /* The twelve keys are the keyboard's now: the dots move to the
         * middle and grow (renderPinDots()), with the hint under them. */
        Ui::Typing::drawHint(tft, W, static_cast<int16_t>(pinDotY(H) + PIN_DOT_R_BIG + 14));
        Ui::Typing::drawToggle(tft, Ui::Typing::toggleRect(W, H));
        Ui::Typing::drawAccept(tft, Ui::Typing::acceptRect(W, H), tr("OK"));
        tft.setTextDatum(TL_DATUM);
        return;
    }

    /* Rows 0-2 are 1-9; row 3 is DEL / 0 / OK. */
    for (uint8_t row = 0; row < PIN_PAD_ROWS; ++row) {
        for (uint8_t col = 0; col < PIN_PAD_COLS; ++col) {
            const Rect r = pinKeyRect(row, col, W, H);

            const char* label;
            char digitLabel[2] = {0, 0};
            uint16_t fill = Ui::panel();

            if (row < 3) {
                digitLabel[0] = static_cast<char>('1' + row * PIN_PAD_COLS + col);
                label = digitLabel;
            } else if (col == 0) {
                label = tr("DEL");
                fill  = Ui::stopFill();
            } else if (col == 1) {
                label = "0";
            } else {
                label = tr("OK");
                fill  = Ui::goFill();
            }

            Ui::drawButton(tft, r, label, fill, Ui::outline(), Ui::inkFor(fill), false, Ui::Type::Text);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

/* The only thing a keypress changes.
 *
 * Dots, not the digits: the PIN is masked. The previous version printed it in
 * plain text in a box, which defeats the point of having one.
 *
 * These need no erase and must not be given one. Each is a filled circle drawn
 * at a fixed centre and radius, so the fill covers its own predecessor exactly
 * -- including the backwards case, a dot going from filled to empty on DEL.
 * Clearing a rect around them first would only add a flash of background. */
void SettingsApp::renderPinDots(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());

    /* Larger, and mid-panel, while the keypad is off. */
    const bool big = keypad_.hidden();
    const int16_t dotPitch = big ? PIN_DOT_PITCH_BIG : 26;
    const int16_t dotR     = big ? PIN_DOT_R_BIG : PIN_DOT_R;
    const int16_t dotY     = big ? pinDotY(static_cast<int16_t>(tft.height())) : PIN_DOT_Y;
    const int16_t dotsX0   = static_cast<int16_t>(W / 2 - (dotPitch * (PIN_LENGTH - 1)) / 2);
    for (uint8_t i = 0; i < PIN_LENGTH; ++i) {
        const int16_t x = static_cast<int16_t>(dotsX0 + i * dotPitch);
        const uint16_t fill = i < enteredPinDigits_ ? Ui::success() : Ui::panel();
        tft.fillCircle(x, dotY, dotR, fill);
        tft.drawCircle(x, dotY, dotR, Ui::outline());
    }
    /* A key's selector starts on the first key and is on OK once the PIN is
     * whole -- but not where OK erases the console. Between the two it stays
     * where it is, or the Delete after a Delete would type a 1. */
    const int16_t H = static_cast<int16_t>(tft.height());
    const bool whole = enteredPinDigits_ == PIN_LENGTH;
    if ((whole || big) && pinTask_ == PinTask::Erase) return;
    Ui::setNextStop(big     ? Ui::Typing::acceptRect(W, H)
                    : whole ? pinConfirmRect(W, H)
                    : pinTyped_ ? Rect{0, 0, 0, 0}
                                : pinKeyRect(0, 0, W, H));
}

void SettingsApp::renderAdminTab(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const bool admin = isAdmin(board);

    Ui::drawButton(tft, changePinRect(), tr("Change admin PIN"),
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                   admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    const int16_t guardEnd = Ui::drawLines(
        tft,
        board.adminPin() == 0 ? tr("The PIN guards the admin profile. It\nis still 0000 -- change it.")
                              : tr("The PIN guards the admin profile."),
        8, 93, static_cast<int16_t>(W - 16), 12);

    /* Name the admin rather than restating that one exists: if the profile is
     * renamed this follows it. */
    char who[96];
    const uint8_t adminIdx = board.adminProfileIndex();
    if (adminIdx == Board::GUEST_INDEX) {
        snprintf(who, sizeof(who), "%s", tr("No admin profile is set"));
    } else {
        snprintf(who, sizeof(who), tr("Admin profile: %s"), board.shownProfileName(adminIdx));
    }
    tft.drawString(who, 8, max<int16_t>(120, guardEnd), Ui::Type::Caption);

    Ui::drawButton(tft, setupAgainRect(), tr("Set up again"),
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                   admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    Ui::drawButton(tft, tourRect(), tr("Take the tour"),
                   admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                   admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);

    /* Offered only where there is something to calibrate. A capacitive
     * controller reports pixels, so the wizard returns immediately and the
     * button would be a control that visibly does nothing -- the same reason
     * the Sound tab refuses to draw its rows on a board with no codec. Say
     * why rather than leaving a gap. */
    if (BOARD.touch.needsCalibration()) {
        Ui::drawButton(tft, recalibrateRect(), tr("Recalibrate touch"),
                       admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                       admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    } else if (kioskShown()) {
        /* A tablet: nothing to calibrate, and the row keeps it on Braino.
         * As its device owner Braino is kept whatever is chosen, so the row
         * is the way to give the tablet back, armed by a first press. The
         * words say only what Android does: pinned, Android's own way out
         * still leaves. */
        const char* label;
        if (ScreenPin::owned()) {
            label = tr(ScreenPin::words(confirmGiveBack_ ? ScreenPin::Words::GiveBackAgain
                                                         : ScreenPin::Words::GiveBack));
        } else {
            label = tr(ScreenPin::words(board.screenPinChoice() == ScreenPin::Choice::Yes
                                            ? ScreenPin::Words::KeptYes
                                            : ScreenPin::Words::KeptNo));
        }
        Ui::drawButton(tft, recalibrateRect(), label,
                       admin ? Ui::panel() : Ui::surface(), Ui::outline(),
                       admin ? Ui::text() : Ui::muted(), false, Ui::Type::Text);
    } else {
        tft.setTextColor(Ui::muted(), Ui::bg());    // a button leaves its own
        tft.setTextDatum(TL_DATUM);
        tft.drawString(tr("This panel needs no calibration."), 8, 186, Ui::Type::Caption);
    }

    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TC_DATUM);
    /* Names the PIN now that it is not the only control on the tab. It used to
     * read "Entered twice..." and sat directly under a Recalibrate button,
     * where it looked like a caption for whichever row you had just read. At
     * font 1 this is 44 characters against a 320px panel, which measures
     * whole -- TFT_eSPI drops characters off the right edge without a mark,
     * so check any rewording rather than assuming it fits. */
    tft.drawString(admin ? tr("The PIN is entered twice, and must match.")
                         : tr("Only the admin can change settings."),
                   W / 2, static_cast<int16_t>(tft.height() - 20), Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}
