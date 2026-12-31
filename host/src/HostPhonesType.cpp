// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Typing from the phone's remote page; see HostPhones.h.
 *
 * When the screen shows a keyboard -- a player's name, the Wi-Fi
 * password, a PIN -- the page offers a text field, so the phone's own
 * keyboard types. Each character it sends is a press of that key on the
 * screen's keyboard, found by what is written on it, exactly as a finger
 * would press it: nothing of the firmware's changed, and a character the
 * screen's keyboard does not have is not typed. Where a letter is on the
 * other case's page or a symbol on the symbol page, the page key is pressed
 * first. One press at a time, each looked for on the screen as it is then,
 * because a page key changes every key's label. How long each is held, and
 * whose turn it is, is HostPhonesPress.cpp's. */
#include "HostPhonesState.h"

#include "HostParty.h"
#include "catalog/GameListings.h"
#include "engine/AppRegistry.h"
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
constexpr size_t TYPE_QUEUE_MAX = 64;
constexpr int PAGE_TRIES = 3;                 // page keys pressed looking for one character

std::string queue;
uint32_t keyboardReadMs = 0;
int pageTries = 0;
const char* modeNow = "pad";
int lookNow = -1;   // the theme and language the phones were last told

int16_t panelW = 320, panelH = 240;   // the panel's logical size, read each tick
TFT_eSPI::FocusBox boxes[TFT_eSPI::MAX_FOCUS];   // the controls readScreen() found

const TFT_eSPI::FocusBox* findLabel(const TFT_eSPI::FocusBox* boxes, int n, const char* label) {
    if (!label || !label[0]) return nullptr;
    for (int i = 0; i < n; ++i) {
        if (!boxes[i].header && boxes[i].label && std::strcmp(boxes[i].label, label) == 0) return &boxes[i];
    }
    return nullptr;
}

/* The key that types `c` on the screen as it is now, if there is one. */
const TFT_eSPI::FocusBox* keyFor(int n, char c) {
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
const TFT_eSPI::FocusBox* pageKey(int n, char c, int attempt) {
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

/* The three games whose letters are traced, by the title the runtime calls the
 * open screen by. */
bool tracingGame(const char* open) {
    for (const AppMetadata* game : {&traceAppMetadata(), &cursiveAppMetadata(), &likhoAppMetadata()}) {
        if (open && std::strcmp(open, game->title) == 0) return true;
    }
    return false;
}

/* The controls on the screen as it is now, into `boxes`, and what the phones
 * should offer for them: the screen's keyboard has DEL, and letters or only
 * digits; the tracing games are drawn with a finger; everything else is the
 * d-pad. Every phone is told when that changes, and when the console's look
 * does. */
int readScreen() {
    const int n = screen->focusTargets(boxes, TFT_eSPI::MAX_FOCUS);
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
        if (tracingGame(Watchdog::context())) mode = "touch";
    }
    const int look = static_cast<int>(Ui::currentTheme()) << 8 | static_cast<int>(Lang::current());
    if (std::strcmp(mode, modeNow) != 0 || look != lookNow) {
        /* The keyboard has gone, and what was typed for it with it. */
        if (std::strcmp(mode, modeNow) != 0 && std::strcmp(mode, "text") != 0 && std::strcmp(mode, "digits") != 0) clearTyping();
        modeNow = mode;
        lookNow = look;
        sendState();
    }
    return n;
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

void clearTyping() {
    queue.clear();
    pageTries = 0;
}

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
    static const char* const CODES[] = {"en", "es", "fr", "hi", "ru", "pt"};
    static_assert(sizeof(CODES) / sizeof(CODES[0]) == Lang::COUNT, "a code for every language");
    const uint8_t lang = static_cast<uint8_t>(Lang::current());
    std::string j = "{\"bg\":\"" + hex(Ui::bg()) + "\",\"surface\":\"" + hex(Ui::surface()) +
                    "\",\"panel\":\"" + hex(Ui::panel()) + "\",\"bar\":\"" + hex(Ui::bar()) +
                    "\",\"barText\":\"" + hex(Ui::barText()) + "\",\"text\":\"" + hex(Ui::text()) +
                    "\",\"muted\":\"" + hex(Ui::muted()) + "\",\"outline\":\"" + hex(Ui::outline()) +
                    "\",\"accent\":\"" + hex(Ui::accent()) + "\",\"onAccent\":\"" + hex(Ui::onFill(Ui::accent())) +
                    "\",\"success\":\"" + hex(Ui::success()) + "\",\"error\":\"" + hex(Ui::error()) +
                    "\",\"warning\":\"" + hex(Ui::warning()) + "\",\"onWarning\":\"" + hex(Ui::onFill(Ui::warning())) +
                    "\",\"radius\":" + std::to_string(Ui::cornerRadius()) +
                    ",\"lang\":\"" + (lang < Lang::COUNT ? CODES[lang] : "en") + "\"}";
    return j;
}

void panelSize(int& w, int& h) {
    w = panelW;
    h = panelH;
}

void tickTyping(uint32_t now) {
    if (!screen) return;
    panelW = static_cast<int16_t>(screen->width());
    panelH = static_cast<int16_t>(screen->height());
    if (now - keyboardReadMs < KEYBOARD_EVERY_MS) return;
    keyboardReadMs = now;
    readScreen();
}

void typeNext() {
    if (queue.empty() || !screen) return;
    if (HostParty::up()) {   // over the keyboard, and what was typed is not kept for when it goes
        clearTyping();
        return;
    }
    const int n = readScreen();
    if (!mayType()) clearTyping();   // a PIN pad, and three wrong PINs before it: nor is this
    while (!queue.empty()) {
        const char c = queue.front();
        const TFT_eSPI::FocusBox* key = keyFor(n, c);
        const bool found = key != nullptr;
        if (!found && pageTries < PAGE_TRIES) key = pageKey(n, c, pageTries);
        if (key) {
            /* The join card is over the keyboard, and the press would be the
             * card's: it put the card away and typed nothing, or opened the
             * group games from under a letter. What is typed is meant for the
             * keyboard, so the card goes first. */
            if (joinCard.drawn(lastNow)) {
                joinCard.hide();
                changed();
            }
            pressAt(static_cast<int16_t>((key->x0 + key->x1) / 2), static_cast<int16_t>((key->y0 + key->y1) / 2));
        }
        if (key && !found) {
            ++pageTries;   // and `c` is looked for again on that page
            return;
        }
        queue.erase(0, 1);
        pageTries = 0;
        if (found) return;
        /* Not on this keyboard: dropped rather than guessed at. */
        std::printf("[phones] a typed character this keyboard does not have was dropped\n");
        std::fflush(stdout);
    }
}

}   // namespace detail
}   // namespace HostPhones
