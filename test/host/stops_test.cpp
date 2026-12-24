// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The d-pad's stops on a panel wider than the game's canvas: a square's own
// rule is asked for in panel coordinates and a game gives its board in its
// canvas's, so the two have to be put in the same ones.
//
//   g++ -std=c++17 -O2 -Wall -Wextra "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/stops_test.cpp src/ui/Stops.cpp -o stops_test && ./stops_test

#include <cstdio>

#include "games/MancalaLayout.h"
#include "ui/ScaledRenderer.h"
#include "ui/Stops.h"

using namespace MancalaArt;

namespace {

int failures = 0;

#define CHECK(what)                                              \
    do {                                                         \
        if (!(what)) {                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #what);  \
            ++failures;                                          \
        }                                                        \
    } while (0)

/* A renderer that draws nothing: only the fit of the canvas matters here. */
class Nothing final : public Ui::Renderer {
public:
    using Renderer::drawString;
    using Renderer::textWidth;
    int16_t width() override { return 0; }
    int16_t height() override { return 0; }
    void fillScreen(uint16_t) override {}
    void fillRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastHLine(int32_t, int32_t, int32_t, uint16_t) override {}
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
    int16_t drawString(const char*, int32_t, int32_t, uint8_t) override { return 0; }
    int16_t textWidth(const char*, uint8_t) override { return 0; }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}
};

/* Where the middle of a canvas point lands on a panel this size. */
int16_t across(int x, int panelW) { return static_cast<int16_t>(x * panelW / GAME_CANVAS_WIDTH); }
int16_t down(int y, int panelH) { return static_cast<int16_t>(y * panelH / GAME_CANVAS_HEIGHT); }

/* Mancala's pits, whose board runs nearly the width of the canvas. */
void pits(int panelW, int panelH, bool live) {
    const Ui::StopRule want = live ? Ui::StopRule::Live : Ui::StopRule::Quiet;
    for (int pit = 0; pit < 6; ++pit) {
        const int x = PIT_X0 + pit * (PIT_W + PIT_GAP) + PIT_W / 2;
        CHECK(Ui::stopRuleAt(across(x, panelW), down(TOP_Y + PIT_H / 2, panelH)) == want);
        CHECK(Ui::stopRuleAt(across(x, panelW), down(BOTTOM_Y + PIT_H / 2, panelH)) == want);
    }
}

}   // namespace

int main() {
    Nothing nothing;
    Ui::ScaledRenderer canvas{nothing};
    const int sizes[][2] = {{320, 240}, {426, 240}, {480, 320}};
    for (const auto& size : sizes) {
        canvas.configure(static_cast<int16_t>(size[0]), static_cast<int16_t>(size[1]));
        Ui::setStopsCanvas(&canvas);
        for (const bool live : {false, true}) {
            Ui::setBoardStops(BOARD_RECT, live);
            pits(size[0], size[1], live);
        }
        /* Above the board is nobody's rule: the header, and New. */
        CHECK(Ui::stopRuleAt(across(20, size[0]), down(12, size[1])) == Ui::StopRule::Unstated);
        CHECK(Ui::stopRuleAt(across(20, size[0]), down(45, size[1])) == Ui::StopRule::Unstated);

        /* A card over the board is in the game's canvas too. */
        Ui::setOverlayStops(Rect{200, 80, 100, 100});
        CHECK(Ui::stopRuleAt(across(290, size[0]), down(130, size[1])) == Ui::StopRule::Unstated);
        CHECK(Ui::stopRuleAt(across(190, size[0]), down(130, size[1])) == Ui::StopRule::Quiet);
        Ui::clearOverlayStops();
    }

    /* The lock screen's button is the panel's own whatever the game under it. */
    canvas.configure(426, 240);
    Ui::setLockStops(Rect{340, 100, 60, 40});
    CHECK(Ui::stopRuleAt(370, 120) == Ui::StopRule::Unstated);
    CHECK(Ui::stopRuleAt(278, 120) == Ui::StopRule::Quiet);
    Ui::setLockStops(Rect{0, 0, 0, 0});

    /* A screen that draws at the panel's own size is not mapped. */
    Ui::setStopsCanvas(nullptr);
    Ui::setBoardStops(Rect{330, 60, 90, 100}, false);
    CHECK(Ui::stopRuleAt(400, 100) == Ui::StopRule::Quiet);
    CHECK(Ui::stopRuleAt(300, 100) == Ui::StopRule::Unstated);

    if (failures == 0) std::printf("stops_test: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
