// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Every card that asks how to play is a stop for the d-pad, whichever way was
// played last, and is put back as it was when the ring leaves it.
//
// The last way's card has a frame. Drawn between the card's shadow and the
// card, it hid the shadow from the recorder that finds the controls
// (ui/FocusRecorder.cpp): the card was taken for something to look at beside
// two buttons, and by keys that way could not be chosen again. The same on a
// stretched canvas, where a shadow lies further from its button on some rows
// than on others. The walk holds the PC build's recorder; this holds the
// boards' with keys.
//
// And in a language whose lines are taller than a Caption's cell no line of a
// card stands on another: Word Search's was, in Hindi, two lines and the level
// drawn 10 rows apart where each is 17 tall (issue 454).
//
//   g++ -std=c++17 -O2 -Wall -Wextra "-DGUME_BOARD_HEADER=\"boards/attaky-core.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/mode_cards_test.cpp src/ui/ModeCards.cpp src/ui/FocusRecorder.cpp src/ui/Stops.cpp -o mode_cards_test && ./mode_cards_test

#include <cstdio>
#include <cstring>

#include "hal/PanelSize.h"
#include "ui/FocusRecorder.h"
#include "ui/Lang.h"
#include "ui/ModeCards.h"
#include "ui/ScaledRenderer.h"
#include "ui/Ui.h"

static int16_t g_long = 320, g_short = 240;
int16_t PanelSize::nativeWidth() { return g_short; }
int16_t PanelSize::nativeHeight() { return g_long; }
const char* Lang::tr(const char* english) { return english; }

/* Hindi's letters, as LANG_TALL_ABOVE and LANG_TALL_BELOW have them on the PC
 * build, the taller of the two sets. */
static bool g_tall = false;
bool Lang::tall() { return g_tall; }
int16_t Lang::lineHeight(uint8_t font) {
    return font == 1 ? (g_tall ? 17 : 8) : font == 2 ? (g_tall ? 20 : 16) : (g_tall ? 33 : 26);
}
static int g_lines = 1;                     // how many a card's short line takes

/* The palette and the text helpers a card asks for; no colour matters here
 * but the bevel's two, which shade() keeps apart from the fill. */
namespace Ui {
uint16_t bg() { return 1; }
uint16_t panel() { return 2; }
uint16_t outline() { return 3; }
uint16_t accent() { return 4; }
uint16_t text() { return 5; }
uint16_t onFillSoft(uint16_t) { return 5; }
uint16_t seenOn(uint16_t colour, uint16_t) { return colour; }
uint16_t shade(uint16_t colour, uint8_t percent) { return static_cast<uint16_t>(colour * 1000 + percent); }
void fitInto(Renderer&, const char* text, char* out, size_t size, int16_t, uint8_t) { snprintf(out, size, "%s", text); }
uint8_t wrapLines(Renderer&, const char* text, int16_t, uint8_t, char (*lines)[WRAP_LINE_MAX], uint8_t) {
    for (int i = 0; i < g_lines; ++i) snprintf(lines[i], WRAP_LINE_MAX, "%s", text);
    return static_cast<uint8_t>(g_lines);
}
}  // namespace Ui

namespace {
int failures = 0;

/* Tells the recorder of every fill and outline, as Ui::TftRenderer does. */
class Panel final : public Ui::Renderer {
public:
    int bevels = 0;
    Rect lines[8] = {};                     // where each line of words stands
    int drawn = 0;
    int16_t width() override { return 320; }
    int16_t height() override { return 240; }
    void fillScreen(uint16_t) override { Focus::noteScreenClear(); }
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override { Focus::noteFill(x, y, w, h, 0, c); }
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override { Focus::noteOutline(x, y, w, h, 0, c); }
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c) override {
        Focus::noteFill(x, y, w, h, r, c);
    }
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c) override {
        Focus::noteOutline(x, y, w, h, r, c);
    }
    void drawFastHLine(int32_t, int32_t, int32_t, uint16_t c) override {
        if (c == Ui::shade(Ui::panel(), 138) || c == Ui::shade(Ui::panel(), 68)) ++bevels;
    }
    void drawFastVLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawPixel(int32_t, int32_t, uint16_t) override {}
    void drawCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void fillCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void setTextDatum(uint8_t) override {}
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    int16_t drawString(const char*, int32_t, int32_t y, uint8_t font) override {
        const int16_t h = Lang::lineHeight(font);
        if (drawn < 8) lines[drawn++] = Rect{0, static_cast<int16_t>(y - h / 2), 1, h};
        return 0;
    }
    int16_t textWidth(const char* text, uint8_t) override { return static_cast<int16_t>(strlen(text) * 6); }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}
};

/* Three cards, side by side or one under another, `last` with the frame, all
 * of it `down` rows lower. */
void check(bool upright, int last, int16_t down) {
    Panel panel;
    Ui::ScaledRenderer tft{panel};
    if (upright) tft.configure(g_short, g_long, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
    else tft.configure(g_long, g_short);
    panel.fillScreen(0);
    Rect cards[3];
    for (int16_t i = 0; i < 3; ++i) {
        cards[i] = upright ? Rect{8, static_cast<int16_t>(down + 63 + 85 * i), 224, 77}
                           : Rect{static_cast<int16_t>(5 + 106 * i), static_cast<int16_t>(down + 61), 98, 149};
        const Ui::ModeCard mode{"Name", "A line", 5, i == last};
        Ui::drawModeCard(tft, cards[i], mode, Ui::modeCardPicture(cards[i], 80, 59), false);
    }
    static Focus::Target found[Focus::MAX_TARGETS];
    const int n = Focus::targets(found, Focus::MAX_TARGETS);
    for (int i = 0; i < 3; ++i) {
        bool stop = false;
        for (int k = 0; k < n; ++k) {
            Rect at = cards[i];
            tft.toPanel(at.x, at.y, at.w, at.h);
            const Rect& b = found[k].box;
            stop |= b.x == at.x && b.y == at.y && b.w == at.w && b.h == at.h && found[k].bevel;
        }
        if (stop) continue;
        ++failures;
        printf("FAIL %dx%d %s, %d down, card %d played last: card %d is no stop\n", g_long, g_short,
               upright ? "upright" : "lying", down, last, i);
    }
    /* The ring's leaving draws a button's two bevel lines: a card has them. */
    if (n != 3 || panel.bevels != 6) {
        ++failures;
        printf("FAIL %dx%d %s, %d down, card %d played last: %d stops, %d bevel lines\n", g_long, g_short,
               upright ? "upright" : "lying", down, last, n, panel.bevels);
    }
}

/* Word Search's cards, whose room is the least: every line under the one
 * before it, and the last inside the card. */
void checkLines(const Rect& card, int lines) {
    Panel panel;
    g_lines = lines;
    const Ui::ModeCard mode{"Name", "A line", 5, false};
    Ui::drawModeCard(panel, card, mode, Ui::modeCardPicture(card, 80, 59), false);
    bool good = panel.drawn == lines + 2;
    for (int i = 1; i < panel.drawn; ++i) good &= panel.lines[i].y >= panel.lines[i - 1].y + panel.lines[i - 1].h;
    const Rect& last = panel.lines[panel.drawn - 1];
    good &= last.y + last.h < card.y + card.h - 2;
    g_lines = 1;
    if (good) return;
    ++failures;
    printf("FAIL %s, a card %d x %d with %d lines: the words stand on each other\n", g_tall ? "tall" : "plain", card.w,
           card.h, lines);
}
}  // namespace

int main() {
    for (const bool tall : {false, true}) {
        g_tall = tall;
        checkLines(Rect{5, 61, 98, 149}, 1);
        checkLines(Rect{5, 61, 98, 149}, 2);
        checkLines(Rect{8, 63, 224, 77}, 1);
    }
    g_tall = false;
    constexpr int16_t SIZES[][2] = {{320, 240}, {426, 240}, {480, 320}, {512, 384}, {600, 400}, {639, 479}};
    for (const auto& size : SIZES) {
        g_long = size[0];
        g_short = size[1];
        for (int last = -1; last < 3; ++last) {
            for (int16_t down = 0; down < 8; ++down) {
                check(false, last, down);
                check(true, last, down);
            }
        }
    }
    printf(failures ? "mode_cards_test: %d failed\n" : "mode_cards_test: all passed\n", failures);
    return failures ? 1 : 0;
}
