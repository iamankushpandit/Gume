// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SetupScreen.h"

#include <string.h>

#include "hal/PhoneLink.h"
#include "ui/Keypad.h"
#include "ui/Lang.h"

using Lang::tr;

/* What is typed: a name on the keyboard, and the administrator's PIN on a
 * number pad -- chosen, typed again, or asked for to carry on with a first
 * run that was interrupted. */

namespace {
constexpr uint8_t PIN_LENGTH = 4;
constexpr uint8_t PAD_COLS = 3;
constexpr uint8_t PAD_ROWS = 4;
constexpr uint8_t PAD_KEYS = PAD_COLS * PAD_ROWS;
constexpr uint8_t KEY_DELETE = 9;
constexpr uint8_t KEY_ZERO = 10;
constexpr uint8_t KEY_OK = 11;
constexpr int16_t DOT_R = 7;
constexpr int16_t DOT_PITCH = 28;
constexpr int16_t DOTS_H = 2 * DOT_R + 10;
constexpr int16_t KEY_GAP = 6;

/* A wide panel has the words on the left and the pad on the right; a tall one
 * has the pad under them. */
Rect padArea(const Rect& body) {
    if (body.w > body.h) {
        const int16_t w = static_cast<int16_t>(body.w / 2);
        return Rect{static_cast<int16_t>(body.x + body.w - w), body.y, w, body.h};
    }
    const int16_t top = static_cast<int16_t>(body.h / 3);
    return Rect{body.x, static_cast<int16_t>(body.y + top), body.w,
                static_cast<int16_t>(body.h - top)};
}

/* Where the four dots go: under the words, beside or above the pad. */
Rect dotsArea(const Rect& body) {
    const Rect pad = padArea(body);
    if (body.w > body.h) {
        return Rect{body.x, static_cast<int16_t>(body.y + body.h - 2 * DOTS_H),
                    static_cast<int16_t>(pad.x - body.x - 12), DOTS_H};
    }
    return Rect{body.x, static_cast<int16_t>(pad.y - DOTS_H), body.w, DOTS_H};
}
}   // namespace

void SetupScreen::openPin(Pane pane) {
    pin_ = 0;
    digits_ = 0;
    padTyped_ = false;
    show(pane);
}

/* A try that did not count: the strip says why, until the next key. */
void SetupScreen::fail(GameHost& host, const char* why) {
    host.beepError();
    note_ = why;
    headerChanged_ = true;
    markDirty();
}

void SetupScreen::entryWords(GameHost& host, Words& out) {
    (void)host;
    const char* headline = "";
    switch (pane_) {
        case Pane::Pin:      headline = tr("Choose four digits"); break;
        case Pane::PinAgain: headline = tr("The same four again"); break;
        case Pane::Gate:     headline = tr("The administrator's PIN"); break;
        case Pane::KeepPin:
            headline = tr("Keep 0000?");
            out.text[0] = tr("Every new console starts with 0000, so anyone can open the settings and the players' games with it.");
            break;
        default: break;
    }
    snprintf(out.headline, sizeof(out.headline), "%s", headline);
}

bool SetupScreen::entryCell(GameHost& host, uint8_t i, Cell& out) {
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());
    if (pane_ == Pane::KeepPin) {
        if (i > 1) return false;
        out.r = gridRect(w, h, 1, 0, 2, i);
        out.style = i == 0 ? Style::Plain : Style::Chosen;
        snprintf(out.text, sizeof(out.text), "%s", i == 0 ? tr("Keep 0000") : tr("Choose a PIN"));
        return true;
    }
    if (!onPad() || i >= PAD_KEYS) return false;
    const Rect pad = padArea(bodyRect(w, h));
    const int16_t kw = static_cast<int16_t>((pad.w - (PAD_COLS - 1) * KEY_GAP) / PAD_COLS);
    const int16_t kh = static_cast<int16_t>((pad.h - (PAD_ROWS - 1) * KEY_GAP) / PAD_ROWS);
    out.r = Rect{static_cast<int16_t>(pad.x + (i % PAD_COLS) * (kw + KEY_GAP)),
                 static_cast<int16_t>(pad.y + (i / PAD_COLS) * (kh + KEY_GAP)), kw, kh};
    if (i == KEY_DELETE) {
        out.style = Style::Stop;
        snprintf(out.text, sizeof(out.text), "%s", tr("DEL"));
    } else if (i == KEY_OK) {
        out.style = Style::Chosen;
        snprintf(out.text, sizeof(out.text), "%s", tr("OK"));
    } else {
        snprintf(out.text, sizeof(out.text), "%u", i == KEY_ZERO ? 0u : static_cast<unsigned>(i + 1));
    }
    return true;
}

/* OK once four digits are in, the first key while none has been pressed,
 * and otherwise none: the ring stays where the last press left it, so a
 * DEL does not send it back to the first key. */
uint8_t SetupScreen::padNextKey() const {
    if (digits_ >= PIN_LENGTH) return KEY_OK;
    return padTyped_ ? NO_KEY : 0;
}

void SetupScreen::entryPress(GameHost& host, uint8_t i) {
    if (pane_ == Pane::KeepPin) {
        if (i == 0) {
            go(host, SetupFlow::next(step_, facts(host.board())));
        } else {
            openPin(Pane::Pin);
        }
        return;
    }
    if (i == KEY_OK) {
        enterPin(host);
    } else {
        typeDigit(host, i == KEY_DELETE ? -1 : i == KEY_ZERO ? 0 : static_cast<int8_t>(i + 1));
    }
}

/* A digit, or -1 to take the last one back. */
void SetupScreen::typeDigit(GameHost& host, int8_t digit) {
    padTyped_ = true;
    if (digit < 0) {
        if (digits_ == 0) return;
        pin_ = static_cast<uint16_t>(pin_ / 10);
        --digits_;
    } else {
        if (digits_ >= PIN_LENGTH) return;
        pin_ = static_cast<uint16_t>(pin_ * 10 + digit);
        ++digits_;
    }
    if (note_ != nullptr) {
        note_ = nullptr;
        headerChanged_ = true;
    }
    host.playSound(Sound::Tap);
    markDirty();
}

void SetupScreen::enterPin(GameHost& host) {
    Board& board = host.board();
    /* Four digits or nothing: how many were typed is counted, because the
     * number 0 and an empty pad are the same number. */
    if (digits_ != PIN_LENGTH) {
        fail(host, Lang::key("Four digits"));
        return;
    }
    const uint16_t typed = pin_;
    switch (pane_) {
        case Pane::Pin:
            if (typed == 0) {
                show(Pane::KeepPin);
                return;
            }
            pinFirst_ = typed;
            openPin(Pane::PinAgain);
            return;
        case Pane::PinAgain:
            if (typed != pinFirst_) {
                openPin(Pane::Pin);
                fail(host, Lang::key("Those did not match"));
                return;
            }
            board.setAdminPin(typed);
            pinFirst_ = 0;
            pin_ = 0;
            board.beepOk();
            go(host, SetupFlow::next(step_, facts(board)));
            return;
        case Pane::Gate:
            pin_ = 0;
            digits_ = 0;
            PhoneLink::pinJudged(typed == board.adminPin());   // counted when a phone typed it
            if (typed != board.adminPin()) {
                fail(host, Lang::key("That is not the PIN"));
                return;
            }
            board.setActiveProfile(board.adminProfileIndex());
            board.beepOk();
            show(Pane::Step);
            return;
        default:
            return;
    }
}

void SetupScreen::drawPinDots(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Rect area = dotsArea(bodyRect(static_cast<int16_t>(tft.width()),
                                        static_cast<int16_t>(tft.height())));
    const int16_t x0 = static_cast<int16_t>(area.x + area.w / 2 -
                                            (PIN_LENGTH - 1) * DOT_PITCH / 2);
    const int16_t cy = static_cast<int16_t>(area.y + area.h / 2);
    for (uint8_t i = 0; i < PIN_LENGTH; ++i) {
        const int16_t cx = static_cast<int16_t>(x0 + i * DOT_PITCH);
        tft.fillCircle(cx, cy, DOT_R, i < digits_ ? Ui::accent() : Ui::bg());
        tft.drawCircle(cx, cy, DOT_R, Ui::outline());
    }
}

/* ---- a name ------------------------------------------------------------- */

void SetupScreen::openName(GameHost& host, uint8_t player) {
    nameFor_ = player;
    draft_[0] = '\0';
    if (player != NO_PLAYER) host.board().copyProfileName(player, draft_, sizeof(draft_));
    /* The name a new console gives its administrator is there to be typed
     * over, not added to. */
    if (step_ == Step::AdminName && strcmp(draft_, "Admin") == 0) draft_[0] = '\0';
    lower_ = draft_[0] != '\0';
    show(Pane::Name);
}

/* A key on the screen or on a keyboard. The letters behave as they do on a
 * phone: a capital to begin with, small ones after it, Shift for the next. */
void SetupScreen::typeName(GameHost& host, char key) {
    const size_t length = strlen(draft_);
    const bool lower = lower_;
    if (note_ != nullptr) {
        note_ = nullptr;
        headerChanged_ = true;
    }
    if (key == Ui::Keypad::ACCEPT) {
        commitName(host);
        return;
    }
    if (key == Ui::Keypad::SHIFT) {
        lower_ = !lower_;
    } else if (key == Ui::Keypad::BACKSPACE) {
        if (length > 0) draft_[length - 1] = '\0';
        if (length <= 1) lower_ = false;
    } else if (length < Board::PROFILE_NAME_MAX && !(key == ' ' && length == 0)) {
        draft_[length] = key;
        draft_[length + 1] = '\0';
        lower_ = key != ' ';
    } else {
        host.beepError();
        return;
    }
    keysChanged_ = keysChanged_ || lower != lower_;
    host.playSound(Sound::Tap);
    markDirty();
}

void SetupScreen::commitName(GameHost& host) {
    Board& board = host.board();
    for (size_t n = strlen(draft_); n > 0 && draft_[n - 1] == ' '; --n) draft_[n - 1] = '\0';
    if (draft_[0] == '\0') {
        fail(host, Lang::key("Type a name"));
        return;
    }
    /* Two players with one name cannot be told apart on the picker. */
    char other[Board::PROFILE_NAME_MAX + 1];
    for (uint8_t i = 0; i < board.playerCount(); ++i) {
        board.copyProfileName(i, other, sizeof(other));
        if (i != nameFor_ && strcasecmp(other, draft_) == 0) {
            fail(host, Lang::key("There is one already"));
            return;
        }
    }
    if (nameFor_ == NO_PLAYER) {
        board.addPlayer(draft_);
    } else {
        board.setProfileName(nameFor_, draft_);
    }
    board.beepOk();
    show(step_ == Step::Players && nameFor_ != NO_PLAYER ? Pane::Player : Pane::Step);
}

/* The field, and the keyboard under it when it is new or Shift turned it. */
void SetupScreen::drawName(GameHost& host, bool keys) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t top = 33;                 // under the strip
    const int16_t room = static_cast<int16_t>(
        Ui::Keypad::topY(w, h, Ui::Keypad::FOOTER_BUTTON) - top - 4);
    const int16_t fieldH = room < 30 ? room : 30;
    const int16_t fieldW = w < 256 ? static_cast<int16_t>(w - 16) : 240;
    const Rect field{static_cast<int16_t>((w - fieldW) / 2),
                     static_cast<int16_t>(top + (room - fieldH) / 2), fieldW, fieldH};
    tft.fillRoundRect(field.x, field.y, field.w, field.h, 4, Ui::surface());
    tft.drawRoundRect(field.x, field.y, field.w, field.h, 4, Ui::accent());
    char shown[Board::PROFILE_NAME_MAX + 2];
    snprintf(shown, sizeof(shown), "%s_", draft_);
    tft.setTextColor(Ui::text(), Ui::surface());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(shown, static_cast<int16_t>(w / 2), static_cast<int16_t>(field.y + field.h / 2),
                   Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    if (keys) Ui::Keypad::draw(tft, w, h, Ui::Keypad::FOOTER_BUTTON, lower_);
}

/* A keyboard that is clipped on types into whichever of them is up. */
void SetupScreen::readKeyboard(GameHost& host) {
    const char typed = hostTypedChar(host);
    if (typed == 0) return;
    if (pane_ == Pane::Name) {
        const char key = Ui::Keypad::fromTyped(typed);
        if (key != 0) typeName(host, key);
    } else if (onPad()) {
        if (typed >= '0' && typed <= '9') {
            typeDigit(host, static_cast<int8_t>(typed - '0'));
        } else if (typed == '\b') {
            typeDigit(host, -1);
        } else if (typed == '\n') {
            enterPin(host);
        }
    }
}
