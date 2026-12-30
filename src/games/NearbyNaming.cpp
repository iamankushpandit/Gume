// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.


#include "NearbyApp.h"

#include <string.h>

#include "engine/PeerNames.h"
#include "hal/Board.h"
#include "ui/Keypad.h"
#include "ui/Lang.h"
#include "ui/NoticePlace.h"
#include "ui/Stops.h"

/* Naming a console nearby, in two pages (issue 283): the ready-made names,
 * one press each, and a keyboard laid out for a d-pad. ui/NamePad.h says
 * where everything stands; engine/PeerNames.h holds the names. The name is
 * this console's own and never reaches the radio. */

using Lang::tr;
namespace Pad = Ui::NamePad;

/* The draft and the storage it lands in must agree, or a name typed to the
 * on-screen limit would be cut on save; and one bit a ready-made name. */
static_assert(NearbyApp::draftCapacity() == Board::PEER_NAME_MAX,
              "peer name draft buffer must match Board::PEER_NAME_MAX");
static_assert(PeerNames::COUNT == Pad::NAME_CELLS, "one cell for every ready-made name");
static_assert(PeerNames::COUNT <= 16, "taken_ has one bit for each ready-made name");
static_assert(Pad::SLOP == TOUCH_HIT_SLOP, "a press reaches as far as anywhere else");

namespace {

constexpr int16_t HEADING_H = 27;    // the heading's rows, or a notice's
constexpr int16_t FIELD_Y = 28;
constexpr int16_t FIELD_H = 30;

Rect rectOf(const Pad::Box& b) { return Rect{b.x, b.y, b.w, b.h}; }

void button(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t fill, uint8_t font) {
    Ui::drawButton(tft, r, label, fill, Ui::outline(), Ui::inkFor(fill), false, font);
}

/* Words in the middle of a box, closer to its edges than a button's: a key is
 * as narrow as 20 pixels, where drawButton() would shrink an "m" and cut
 * "DEL". Words too long even in Caption are an arrow to the left: that is a
 * language's word for Delete, the only one (tools/lang_fit.py holds the
 * names to their room). */
void drawWords(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t ink, uint16_t ground,
               uint8_t font) {
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    if (font == Ui::Type::Text && tft.textWidth(label, font) > r.w - 4) font = Ui::Type::Caption;
    if (tft.textWidth(label, font) > r.w - 2) {
        tft.fillRect(static_cast<int16_t>(cx - 2), static_cast<int16_t>(cy - 1), 8, 2, ink);
        tft.fillTriangle(static_cast<int16_t>(cx - 6), cy, static_cast<int16_t>(cx - 1),
                         static_cast<int16_t>(cy - 5), static_cast<int16_t>(cx - 1),
                         static_cast<int16_t>(cy + 5), ink);
        return;
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink, ground);
    tft.drawString(label, cx, cy, font);
    tft.setTextDatum(TL_DATUM);
}

void drawKey(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t fill, uint8_t font) {
    button(tft, r, "", fill, font);
    drawWords(tft, r, label, Ui::inkFor(fill), fill, font);
}

}   // namespace

void NearbyApp::clearDraft() {
    draft_[0] = '\0';
    draftLen_ = 0;
}

void NearbyApp::startNaming(Board& board, const char* deviceId) {
    snprintf(namingId_, sizeof(namingId_), "%s", deviceId);
    taken_ = 0;
    for (uint8_t i = 0; i < PeerNames::COUNT; ++i) {
        if (board.peerNameTaken(PeerNames::READY[i], namingId_)) {
            taken_ = static_cast<uint16_t>(taken_ | (1u << i));
        }
    }
    /* A name somebody typed is there to be mended. A ready-made one is not:
     * it is stored in English and drawn in the console's language. */
    const char* existing = board.peerName(namingId_);
    const bool typed = existing != nullptr && PeerNames::indexOf(existing) < 0;
    snprintf(draft_, sizeof(draft_), "%s", typed ? existing : "");
    draftLen_ = static_cast<uint8_t>(strlen(draft_));
    phase_ = Phase::Pick;
    placeStop_ = true;
    markFullDirty();
}

void NearbyApp::openType() {
    phase_ = Phase::Type;
    keypad_.begin();
    keys_ = Pad::Layer{draftLen_ > 0, false};
    keysStale_ = false;
    placeStop_ = true;
    markFullDirty();
}

void NearbyApp::endNaming() {
    phase_ = Phase::List;
    clearDraft();
    rowsStale_ = true;
    Ui::setNextStop(Rect{0, 0, 0, 0});
    Ui::setWrapStops(false);
    markFullDirty();
}

/* An empty name forgets the console's, which is how a name is taken away. */
bool NearbyApp::saveName(Board& board, const char* name) {
    if (!board.setPeerName(namingId_, name)) {
        board.beepError();
        return false;
    }
    board.beepOk();
    endNaming();
    return true;
}

/* Under the field with the keyboard doing the typing, beside its own row. */
Rect NearbyApp::typingCancelRect(int16_t screenW, int16_t screenH) const {
    return Rect{static_cast<int16_t>((screenW - 52) / 2),
                static_cast<int16_t>(screenH - 30), 52, 22};
}

void NearbyApp::updateNaming(GameHost& host, const TouchPoint& touch) {
    if (phase_ == Phase::Pick) {
        updatePick(host, touch);
    } else {
        updateType(host, touch);
    }
}

void NearbyApp::updatePick(GameHost& host, const TouchPoint& touch) {
    Board& board = host.board();
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());

    /* Somebody with a keyboard has started typing: that is the other page. */
    const char typed = Ui::Keypad::fromTyped(hostTypedChar(host));
    if (typed != 0 && typed != Ui::Keypad::ACCEPT) {
        openType();
        press(board, typed);
        return;
    }
    if (!touch.justPressed) return;

    for (uint8_t i = 0; i < PeerNames::COUNT; ++i) {
        if (!rectOf(Pad::nameCell(i, W, H)).contains(touch.x, touch.y)) continue;
        if ((taken_ >> i) & 1u) {
            board.beepError();
        } else {
            saveName(board, PeerNames::READY[i]);
        }
        return;
    }
    if (rectOf(Pad::typeButton(W, H)).contains(touch.x, touch.y)) {
        openType();
    } else if (rectOf(Pad::cancelButton(W, H)).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        endNaming();
    }
}

void NearbyApp::updateType(GameHost& host, const TouchPoint& touch) {
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());

    /* The keyboard came off with the keys left off: put them back. */
    if (keypad_.lost()) markFullDirty();

    /* A keyboard's character is the key it maps to, and skips the touch tests:
     * the touch's coordinates are stale on its frame. */
    char key = Ui::Keypad::fromTyped(hostTypedChar(host));
    if (key == 0) {
        if (!touch.justPressed) return;
        if (!keypad_.hidden()) {
            key = Pad::hit(touch.x, touch.y, W, H, keys_);
        } else if (typingCancelRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            key = Pad::CANCEL;
        } else if (Ui::Typing::toggleRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            keypad_.show();
            placeStop_ = true;
            markFullDirty();
            return;
        } else if (Ui::Typing::acceptRect(W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            key = Pad::ACCEPT;
        }
    }
    if (key != 0) press(host.board(), key);
}

/* One key of the page, from a finger, the d-pad or a keyboard. */
void NearbyApp::press(Board& board, char key) {
    static_assert(Pad::BACKSPACE == Ui::Keypad::BACKSPACE && Pad::ACCEPT == Ui::Keypad::ACCEPT,
                  "a keyboard's Delete and Enter are this pad's");
    const Pad::Layer was = keys_;
    switch (key) {
        case Pad::CANCEL:   // one step back, to the ready-made names
            phase_ = Phase::Pick;
            placeStop_ = true;
            Ui::setWrapStops(false);
            markFullDirty();
            return;
        case Pad::ACCEPT:
            saveName(board, draft_);
            return;
        case Pad::SHIFT:
            keys_.lower = !keys_.lower;
            break;
        case Pad::DIGITS:
            keys_.digits = !keys_.digits;
            break;
        case Pad::BACKSPACE:
            if (draftLen_ > 0) draft_[--draftLen_] = '\0';
            if (draftLen_ == 0) keys_.lower = false;   // a name starts with a capital
            break;
        default:
            if (draftLen_ < DRAFT_MAX) {
                draft_[draftLen_++] = key;
                draft_[draftLen_] = '\0';
                if ((key >= 'A' && key <= 'Z') || (key >= 'a' && key <= 'z')) keys_.lower = true;
            }
            break;
    }
    if (!keys_.same(was) && !keypad_.hidden()) keysStale_ = true;
    markDirty();
}

void NearbyApp::renderNaming(GameHost& host) {
    if (phase_ == Phase::Pick) {
        renderPick(host);
    } else {
        renderType(host);
    }
    placeStop_ = false;
}

/* playerName() ends above NAME_FIELD_Y on every panel: notice_place_test. */
static_assert(HEADING_H < NoticePlace::NAME_FIELD_Y && NoticePlace::NAME_FIELD_Y <= FIELD_Y &&
                  FIELD_Y <= Pad::NAMES_TOP,
              "the heading, and a notice in its place, end above the field and the names");

bool NearbyApp::noticeRect(GameHost& host, Rect& place) {
    if (phase_ == Phase::List) return false;
    place = NoticePlace::playerName(static_cast<int16_t>(host.display().width()));
    return true;
}

/* The heading, or the notice that has its place. */
void NearbyApp::drawNotice(GameHost& host) {
    if (phase_ == Phase::List) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    tft.fillRect(0, 0, w, HEADING_H, Ui::bg());
    if (host.headerNotice() != nullptr) {
        Ui::drawNoticeBox(tft, NoticePlace::playerName(w), host.headerNotice());
        return;
    }
    char heading[96];
    snprintf(heading, sizeof(heading), tr("Name for %s"), namingId_);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(heading, static_cast<int16_t>(w / 2), 14, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

void NearbyApp::renderPick(GameHost& host) {
    if (!needsFullRender()) return;
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    Ui::clear(tft);
    drawNotice(host);

    /* The first press goes to the name it has, or the first one free. */
    const int8_t has = PeerNames::indexOf(host.board().peerName(namingId_));
    Rect first = rectOf(Pad::typeButton(W, H));
    bool found = false;
    for (uint8_t i = 0; i < PeerNames::COUNT; ++i) {
        const Rect r = rectOf(Pad::nameCell(i, W, H));
        if ((taken_ >> i) & 1u) {
            /* Another console's: an outline and no fill, so no stop for the
             * d-pad's selector, which goes past it. */
            tft.drawRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::outline());
            drawWords(tft, r, tr(PeerNames::READY[i]), Ui::muted(), Ui::bg(), Ui::Type::Text);
            continue;
        }
        drawKey(tft, r, tr(PeerNames::READY[i]), has == i ? Ui::success() : Ui::panel(), Ui::Type::Text);
        if (!found || has == i) first = r;
        found = true;
    }
    button(tft, rectOf(Pad::typeButton(W, H)), tr("Type a name"), Ui::accent(), Ui::Type::Text);
    button(tft, rectOf(Pad::cancelButton(W, H)), tr("Cancel"), Ui::panel(), Ui::Type::Text);
    if (placeStop_) Ui::placeNextStop(first);
}

/* Every key, each a whole paint of its own box: a change of layer draws them
 * again over themselves, with nothing cleared and no flash. */
void NearbyApp::drawKeys(Ui::Renderer& tft, int16_t w, int16_t h) {
    for (uint8_t r = 0; r < Pad::ROWS; ++r) {
        for (uint8_t c = 0; c < Pad::columns(r); ++c) {
            const char ch = Pad::keyAt(r, c, keys_);
            char own[2] = {ch, '\0'};
            const char* label = own;
            uint16_t fill = Ui::panel();
            uint8_t font = Ui::Type::Text;
            switch (ch) {
                case Pad::BACKSPACE: label = tr("DEL"); fill = Ui::stopFill(); font = Ui::Type::Caption; break;
                case Pad::ACCEPT:    label = tr("OK"); fill = Ui::goFill(); break;
                case Pad::SHIFT:     label = keys_.lower ? "ABC" : "abc"; font = Ui::Type::Caption; break;
                /* The top row it brings back, so it is never read as Shift. */
                case Pad::DIGITS:    label = !keys_.digits ? "123" : keys_.lower ? "qwe" : "QWE"; break;
                case Pad::CANCEL:    label = tr("Cancel"); break;
                case ' ':            label = tr("SPACE"); break;
                default: break;
            }
            drawKey(tft, rectOf(Pad::keyBox(r, c, w, h)), label, fill, font);
        }
    }
    keysStale_ = false;
}

void NearbyApp::renderType(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    const bool typing = keypad_.hidden();

    if (needsFullRender()) {
        Ui::clear(tft);
        drawNotice(host);
        if (typing) {
            const Rect f = Ui::Typing::fieldRect(W, H, FIELD_Y);
            Ui::Typing::drawHint(tft, W, static_cast<int16_t>(f.y + f.h + 10));
            Ui::Typing::drawToggle(tft, Ui::Typing::toggleRect(W, H));
            Ui::Typing::drawAccept(tft, Ui::Typing::acceptRect(W, H), tr("OK"));
            button(tft, typingCancelRect(W, H), tr("Cancel"), Ui::panel(), Ui::Type::Caption);
        }
    }
    if (!typing && (needsFullRender() || keysStale_)) {
        drawKeys(tft, W, H);
    }

    const int16_t fieldW = static_cast<int16_t>(min<int16_t>(240, W - 40));
    /* With the keys off the field takes their space: larger, mid-panel. */
    const Rect field = typing ? Ui::Typing::fieldRect(W, H, FIELD_Y)
                              : Rect{static_cast<int16_t>((W - fieldW) / 2), FIELD_Y, fieldW, FIELD_H};
    tft.fillRoundRect(field.x, field.y, field.w, field.h, 4, Ui::surface());
    tft.drawRoundRect(field.x, field.y, field.w, field.h, 4, Ui::outline());
    tft.setTextColor(draftLen_ > 0 ? Ui::text() : Ui::muted(), Ui::surface());
    tft.setTextDatum(MC_DATUM);
    /* Empty says what OK will do, rather than leaving it to be found out. */
    tft.drawString(draftLen_ > 0 ? draft_ : tr("(no name)"), static_cast<int16_t>(W / 2),
                   static_cast<int16_t>(field.y + field.h / 2),
                   draftLen_ > 0 ? Ui::Type::Display : Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);

    if (placeStop_) {
        Ui::placeNextStop(typing ? Ui::Typing::acceptRect(W, H) : rectOf(Pad::keyBox(0, 0, W, H)));
    }
}
