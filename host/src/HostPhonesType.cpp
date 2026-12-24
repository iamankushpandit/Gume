// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Typing and touching from the phone's remote page; see HostPhones.h.
 *
 * TYPING. When the screen shows a keyboard -- a player's name, the Wi-Fi
 * password, a PIN -- the page offers a text field, so the phone's own
 * keyboard types. Each character it sends is a press of that key on the
 * screen's keyboard, found by what is written on it, exactly as a finger
 * would press it: nothing of the firmware's changed, and a character the
 * screen's keyboard does not have is not typed. Where a letter is on the
 * other case's page or a symbol on the symbol page, the page key is pressed
 * first. One press at a time, each after the screen has redrawn, because a
 * page key changes every key's label.
 *
 * TOUCHING. The page's touch pad is the television's screen, corner for
 * corner: a finger on it is a finger on the screen, held while it is held,
 * so the tracing games can be drawn from the sofa. */
#include "HostPhonesState.h"

#include "hal/Watchdog.h"
#include "ui/Lang.h"
#include "ui/Ui.h"

#include <TFT_eSPI.h>

#include <cstdio>
#include <cstring>

namespace HostPhones {
namespace detail {

namespace {

constexpr uint32_t KEYBOARD_EVERY_MS = 300;   // how often the screen is read for a keyboard
constexpr uint32_t TYPE_GAP_MS = 120;         // after a press, before the next: a frame or two to redraw
constexpr size_t TYPE_QUEUE_MAX = 64;
constexpr int PAGE_TRIES = 3;                 // page keys pressed looking for one character

std::string queue;
uint32_t nextTypeMs = 0;
uint32_t keyboardReadMs = 0;
int pageTries = 0;
const char* modeNow = "pad";
int lookNow = -1;   // the theme and language the phones were last told

bool touchDown = false;
int16_t panelW = 320, panelH = 240;   // the panel's logical size, read each tick
int16_t touchX = 0, touchY = 0;

const TFT_eSPI::FocusBox* findLabel(const TFT_eSPI::FocusBox* boxes, int n, const char* label) {
    if (!label || !label[0]) return nullptr;
    for (int i = 0; i < n; ++i) {
        if (!boxes[i].header && boxes[i].label && std::strcmp(boxes[i].label, label) == 0) return &boxes[i];
    }
    return nullptr;
}

void press(const TFT_eSPI::FocusBox& b, uint32_t now) {
    tapX = static_cast<int16_t>((b.x0 + b.x1) / 2);
    tapY = static_cast<int16_t>((b.y0 + b.y1) / 2);
    tapAnswer = -1;
    tapUntilMs = now + TAP_MS;
    nextTypeMs = now + TAP_MS + TYPE_GAP_MS;
}

/* The key that types `c` on the screen as it is now, if there is one. */
const TFT_eSPI::FocusBox* keyFor(const TFT_eSPI::FocusBox* boxes, int n, char c) {
    switch (c) {
        case '\b': return findLabel(boxes, n, Lang::tr("DEL"));
        case ' ': return findLabel(boxes, n, Lang::tr("SPACE"));
        case '\n': {
            const TFT_eSPI::FocusBox* b = findLabel(boxes, n, Lang::tr("JOIN"));
            return b ? b : findLabel(boxes, n, Lang::tr("OK"));
        }
        default: {
            const char one[2] = {c, 0};
            return findLabel(boxes, n, one);
        }
    }
}

/* A key that turns the keyboard's page: the other case, or the symbols. */
const TFT_eSPI::FocusBox* pageKey(const TFT_eSPI::FocusBox* boxes, int n, char c, int attempt) {
    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    const char* caseKeys[] = {"ABC", "abc", Lang::tr("CAPS")};
    const char* symbolKeys[] = {"!#$", "abc"};
    if (letter) {
        for (const char* k : caseKeys) {
            if (const TFT_eSPI::FocusBox* b = findLabel(boxes, n, k)) return b;
        }
        return nullptr;
    }
    /* A digit or a symbol: the symbol page first, and the way back from it
     * on the next try, since some are on the letters' page after all. */
    const char* k = symbolKeys[attempt % 2];
    if (const TFT_eSPI::FocusBox* b = findLabel(boxes, n, k)) return b;
    return findLabel(boxes, n, symbolKeys[(attempt + 1) % 2]);
}

}   // namespace

void typeText(const std::string& text) {
    for (char c : text) {
        if (queue.size() >= TYPE_QUEUE_MAX) break;
        if (c == '\r') c = '\n';
        if (static_cast<unsigned char>(c) < 0x20 && c != '\b' && c != '\n') continue;
        if (static_cast<unsigned char>(c) >= 0x7f) continue;   // the screens' keyboards are ASCII
        queue.push_back(c);
    }
}

void clearTyping() { queue.clear(); }

const char* remoteMode() { return modeNow; }

/* The console's look, for the page: the theme's own colours and corners, and
 * the language the screens are in. A phone is the console's remote, so it
 * wears what the console wears, and changes when the console does. */
std::string lookJson() {
    auto hex = [](uint16_t c) {
        char b[8];
        const unsigned r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, bl = c & 0x1f;
        std::snprintf(b, sizeof b, "#%02x%02x%02x", r * 255 / 31, g * 255 / 63, bl * 255 / 31);
        return std::string(b);
    };
    static const char* const CODES[] = {"en", "es", "fr", "hi", "ru"};
    const uint8_t lang = static_cast<uint8_t>(Lang::current());
    std::string j = "{\"bg\":\"" + hex(Ui::bg()) + "\",\"surface\":\"" + hex(Ui::surface()) +
                    "\",\"panel\":\"" + hex(Ui::panel()) + "\",\"bar\":\"" + hex(Ui::bar()) +
                    "\",\"barText\":\"" + hex(Ui::barText()) + "\",\"text\":\"" + hex(Ui::text()) +
                    "\",\"muted\":\"" + hex(Ui::muted()) + "\",\"outline\":\"" + hex(Ui::outline()) +
                    "\",\"accent\":\"" + hex(Ui::accent()) + "\",\"onAccent\":\"" + hex(Ui::onFill(Ui::accent())) +
                    "\",\"success\":\"" + hex(Ui::success()) + "\",\"error\":\"" + hex(Ui::error()) +
                    "\",\"warning\":\"" + hex(Ui::warning()) + "\",\"onWarning\":\"" + hex(Ui::onFill(Ui::warning())) +
                    "\",\"radius\":" + std::to_string(Ui::cornerRadius()) +
                    ",\"lang\":\"" + (lang < 5 ? CODES[lang] : "en") + "\"}";
    return j;
}

void panelSize(int& w, int& h) {
    w = panelW;
    h = panelH;
}

void tickTyping(TFT_eSPI* panel, uint32_t now) {
    if (!panel) return;
    panelW = static_cast<int16_t>(panel->width());
    panelH = static_cast<int16_t>(panel->height());
    static TFT_eSPI::FocusBox boxes[TFT_eSPI::MAX_FOCUS];
    if (now - keyboardReadMs >= KEYBOARD_EVERY_MS || !queue.empty()) {
        keyboardReadMs = now;
        const int n = panel->focusTargets(boxes, TFT_eSPI::MAX_FOCUS);
        /* What the phone should offer for the screen up now: the screen's
         * keyboard has DEL, and letters or only digits; the tracing games
         * are drawn with a finger; everything else is the d-pad. */
        const char* mode = "pad";
        if (findLabel(boxes, n, Lang::tr("DEL"))) {
            mode = "digits";
            for (int i = 0; i < n; ++i) {
                const char* l = boxes[i].label;
                if (!boxes[i].header && l && l[0] && !l[1] && ((l[0] >= 'a' && l[0] <= 'z') || (l[0] >= 'A' && l[0] <= 'Z'))) {
                    mode = "text";
                    break;
                }
            }
        } else {
            const char* screen = Watchdog::context();
            if (screen && (std::strcmp(screen, "Trace") == 0 || std::strcmp(screen, "Cursive") == 0)) mode = "touch";
        }
        const int look = static_cast<int>(Ui::currentTheme()) << 8 | static_cast<int>(Lang::current());
        if (std::strcmp(mode, modeNow) != 0 || look != lookNow) {
            if (std::strcmp(mode, modeNow) != 0 && std::strcmp(mode, "text") != 0 && std::strcmp(mode, "digits") != 0) queue.clear();
            modeNow = mode;
            lookNow = look;
            sendState();
        }
        if (queue.empty() || now < nextTypeMs || now < tapUntilMs || touchDown) return;
        if (!mayType()) {   // a PIN pad, and three wrong PINs before it: nothing typed now is kept for later
            queue.clear();
            return;
        }
        const char c = queue.front();
        if (const TFT_eSPI::FocusBox* k = keyFor(boxes, n, c)) {
            press(*k, now);
            queue.erase(0, 1);
            pageTries = 0;
            return;
        }
        if (pageTries < PAGE_TRIES) {
            if (const TFT_eSPI::FocusBox* p = pageKey(boxes, n, c, pageTries)) {
                ++pageTries;
                press(*p, now);
                return;
            }
        }
        /* Not on this keyboard: dropped rather than guessed at. */
        std::printf("[phones] a typed character this keyboard does not have was dropped\n");
        std::fflush(stdout);
        queue.erase(0, 1);
        pageTries = 0;
    }
}

void touch(bool down, int x1000, int y1000) {
    if (!down) {
        touchDown = false;
        return;
    }
    const int w = panelW;
    const int h = panelH;
    if (x1000 < 0) x1000 = 0;
    if (x1000 > 1000) x1000 = 1000;
    if (y1000 < 0) y1000 = 0;
    if (y1000 > 1000) y1000 = 1000;
    touchX = static_cast<int16_t>(x1000 * (w - 1) / 1000);
    touchY = static_cast<int16_t>(y1000 * (h - 1) / 1000);
    touchDown = true;
}

bool touching(int16_t& x, int16_t& y) {
    if (!touchDown) return false;
    x = touchX;
    y = touchY;
    return true;
}

}   // namespace detail
}   // namespace HostPhones
