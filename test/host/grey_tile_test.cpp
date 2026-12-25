// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A dimmed tile has no colour in it, in any theme (issue 148).
 *
 * A game a console does not play keeps its tile, and the launcher draws that
 * tile through Ui::GreyRenderer. This draws every launcher icon through it,
 * and the words and the frame, on the ground the launcher would use in every
 * theme of src/ui/Ui.cpp, and looks at each colour that reaches the panel:
 *
 *   - it is one of the panel's greys, whatever was asked for;
 *   - the title and the subtitle can be read (4.5:1) and the icon's shape and
 *     its detail can be seen (3:1 against what they stand on);
 *   - the tile cannot pass for a live one: the live tile has a colour, or its
 *     title stands out at least half as much again as the dimmed one's.
 *
 * tools/walk_consoles_test.py looks at the pixels of a real one.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/grey_tile_test.cpp src/ui/LauncherIcons.cpp src/ui/LauncherIconArt.cpp -o /tmp/grey_tile_test && /tmp/grey_tile_test
 */

#include <algorithm>
#include <cstdio>
#include <set>

#include "ui/GreyRenderer.h"
#include "ui/LauncherIconArt.h"
#include "ui/LauncherIcons.h"
#include "ui/ScaledRenderer.h"

#include "Palettes.h"

namespace {

int checks = 0, failures = 0;

void check(bool ok, const std::string& where, const char* what) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAIL %s: %s\n", where.c_str(), what);
}

std::set<uint16_t> g_seen;

/* The panel: remembers every colour it is given, by any road. */
class Panel final : public Ui::Renderer {
public:
    int16_t width() override { return 320; }
    int16_t height() override { return 240; }
    void fillScreen(uint16_t c) override { see(c); }
    void fillRect(int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void fillRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawFastHLine(int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawFastVLine(int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawPixel(int32_t, int32_t, uint16_t c) override { see(c); }
    void drawCircle(int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void fillCircle(int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void fillTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t c) override { see(c); }
    void setTextDatum(uint8_t) override {}
    void setTextColor(uint16_t fg) override { see(ink = fg); }
    void setTextColor(uint16_t fg, uint16_t bg, bool) override {
        see(ink = fg);
        see(bg);
    }
    void setTextSize(uint8_t) override {}
    int16_t textWidth(const char*, uint8_t) override { return 10; }
    int16_t drawString(const char*, int32_t, int32_t, uint8_t) override { return 10; }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return swap; }
    void setSwapBytes(bool s) override { swap = s; }
    void pushPixels(uint16_t* d, uint32_t n) override {
        for (uint32_t i = 0; i < n; ++i) {
            see(swap ? d[i] : static_cast<uint16_t>((d[i] << 8) | (d[i] >> 8)));
        }
    }
    /* What a platform with better art than the boards' is handed. */
    bool drawCapsulesArt(const float*, uint16_t, uint16_t c) override { return see(c); }
    bool drawPictureArt(uint8_t, float, float, float, float, float, uint16_t c) override { return see(c); }
    bool drawArcArt(int16_t, int16_t, int16_t, int16_t, int16_t, uint16_t c) override { return see(c); }
    bool drawLogoArt(uint8_t, float, float, float, const uint8_t*, int16_t, int16_t, int16_t,
                     uint16_t c) override { return see(c); }
    bool drawLettersArt(const char*, float, float, float, uint16_t c, bool) override { return see(c); }

    uint16_t ink = 0;
    bool swap = true;

private:
    static bool see(uint16_t c) {
        g_seen.insert(c);
        return true;
    }
};

bool allGrey() {
    return std::all_of(g_seen.begin(), g_seen.end(), [](uint16_t c) { return Grey::isGrey(c); });
}

int spread(uint16_t c) {    // how far from grey, of 255
    const int r = ((c >> 11) & 31) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
    return std::max({r, g, b}) - std::min({r, g, b});
}

}   // namespace

/* What the icon file calls of Ui.cpp, which would bring the firmware with it. */
namespace Ui {
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
uint16_t shade(uint16_t color, uint8_t) { return color; }
void drawGearIcon(Ui::Renderer& tft, const Rect& r, uint16_t a, uint16_t b) {
    tft.fillRect(r.x, r.y, r.w, r.h, a);
    tft.fillRect(r.x, r.y, r.w, r.h, b);
}
void drawTriangleShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t, uint16_t c, bool) {
    tft.fillRect(cx, cy, 1, 1, c);
}
}   // namespace Ui

int main() {
    using RingColour::contrast;
    /* Every colour there is has a grey, and a grey is its own. */
    for (uint32_t c = 0; c <= 0xFFFF; ++c) {
        const uint16_t g = Grey::of(static_cast<uint16_t>(c));
        if (!Grey::isGrey(g) || Grey::of(g) != g) check(false, "every colour", "has a grey of its own");
    }
    check(Grey::of(0x0000) == 0x0000 && Grey::of(0xFFFF) == 0xFFFF, "black and white", "stay");

    const std::vector<Palette> themes = readPalettes();
    check(themes.size() > 20, "Ui.cpp", "has its themes");
    const Rect tile{60, 79, 147, 42};
    for (const Palette& p : themes) {
        const uint16_t ground = Grey::of(p.panel);
        Panel panel;
        g_seen.clear();

        Ui::GreyRenderer frame{panel};
        for (const uint16_t c : {p.bg, p.panel, p.outline, p.accent, uint16_t(TFT_DARKGREY)}) {
            frame.fillRoundRect(0, 0, 9, 9, 2, c);
        }
        check(allGrey(), p.name, "the frame and its shadow are grey");
        check(panel.ink == 0, p.name, "the frame has no words");

        Ui::GreyRenderer greys{panel, ground};
        for (const uint8_t scale : {1, 2}) {
            Ui::ScaledRenderer icon{greys};
            icon.setScale(scale, scale);
            for (int i = 0; i <= static_cast<int>(LauncherIcon::Nearby); ++i) {
                drawLauncherIcon(icon, static_cast<LauncherIcon>(i), tile, ground, 100, 100);
            }
        }
        check(g_seen.size() > 6, p.name, "the icons were drawn");
        check(allGrey(), p.name, "every icon is grey");

        /* A picture's pixels, in either byte order, longer than nothing and
         * left as they were for the next tile to use. */
        uint16_t art[4] = {p.accent, p.error, p.success, p.tile[0]};
        const uint16_t was = art[1];
        for (const bool swap : {true, false}) {
            greys.setSwapBytes(swap);
            greys.pushPixels(art, 4);
        }
        greys.drawCapsulesArt(nullptr, 0, p.accent);
        greys.drawPictureArt(0, 0, 0, 1, 1, 0, p.accent);
        greys.drawArcArt(0, 0, 1, 0, 1, p.accent);
        greys.drawLogoArt(0, 0, 0, 1, nullptr, 1, 1, 1, p.accent);
        greys.drawLettersArt("A", 0, 0, 1, p.accent);
        check(allGrey() && art[1] == was, p.name, "a platform's own art is grey");

        /* The words, whatever ink they are asked for in. */
        for (const uint16_t c : {p.text, p.muted, uint16_t(0x0000), uint16_t(0xFFFF)}) {
            greys.setTextColor(c, ground);
            check(contrast(panel.ink, ground) >= 4.5f, p.name, "the words can be read");
        }
        const float words = contrast(panel.ink, ground);

        const bool light = Grey::isLight(ground);
        const uint16_t shape = Grey::artOn(LauncherIconArt::snow(), ground, light);
        const uint16_t detail = Grey::artOn(LauncherIconArt::ink(), ground, light);
        check(contrast(shape, ground) >= 3.0f, p.name, "the icon's shape can be seen");
        check(contrast(detail, shape) >= 3.0f, p.name, "the icon's detail can be seen");
        std::printf("%-14s ground %2d  words %.1f  shape %.1f  detail %.1f\n", p.name.c_str(),
                    Grey::level(ground), words, contrast(shape, ground), contrast(detail, shape));

        for (const uint16_t live : p.tile) {
            const float title = std::max(contrast(0x0000, live), contrast(0xFFFF, live));
            check(spread(live) >= 40 || title >= words * 1.5f, p.name, "a live tile looks live beside it");
        }
        check(allGrey(), p.name, "nothing on the tile has a colour");
    }
    std::printf("grey_tile_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
