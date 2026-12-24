// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// How much a stretched game canvas grows its text, size by size: the
// platform's share for each type role (ui/TypeZoom.h), as ScaledRenderer
// applies it. Where every share is 1000 -- the boards, the PC build, the
// Raspberry Pi and the RG40XX V -- the zoom and the widths are exactly what
// they were; on the tablets' answer the larger sizes grow less, never under
// their whole size, and a width measured is still the canvas units it was
// drawn in.
//
//   g++ -std=c++17 -O2 -Wall -Wextra "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/type_zoom_test.cpp host/src/HostTypeZoom.cpp -o type_zoom_test && ./type_zoom_test

#include <cstdio>
#include <cstring>

#include "TypeZoomTablet.h"
#include "ui/ScaledRenderer.h"
#include "ui/Type.h"
#include "ui/TypeZoom.h"

namespace {

int failures = 0;
int checks = 0;

#define CHECK(what)                                              \
    do {                                                         \
        ++checks;                                                \
        if (!(what)) {                                           \
            std::printf("FAIL line %d: %s\n", __LINE__, #what);  \
            ++failures;                                          \
        }                                                        \
    } while (0)

/* A panel that draws from a typeface (or not), answers the given shares, and
 * remembers the zoom each string was drawn and measured at. Its letters are
 * 6 panel pixels a character at 1x, grown by the zoom. */
class Typeface final : public Ui::Renderer {
public:
    using Renderer::drawString;
    using Renderer::textWidth;
    bool typeface = true;
    uint16_t caption = 1000, text = 1000, display = 1000;
    uint16_t zoom = 1000;      // as set now
    uint16_t drawnAt = 0;      // the zoom the last string was drawn at
    uint16_t measuredAt = 0;   // and measured at

    bool zoomsText() override { return typeface; }
    void setTextZoom(uint16_t permille) override { zoom = permille; }
    uint16_t typeZoom(uint8_t role) override {
        return role == Ui::Type::Caption ? caption : role == Ui::Type::Text ? text
             : role == Ui::Type::Display ? display : 1000;
    }
    int16_t drawString(const char*, int32_t, int32_t, uint8_t) override {
        drawnAt = zoom;
        return 0;
    }
    int16_t textWidth(const char* s, uint8_t) override {
        measuredAt = zoom;
        return static_cast<int16_t>(std::strlen(s) * 6 * zoom / 1000);
    }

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
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}
};

/* The zoom text of this role is drawn at, and whether it was measured at the
 * same and put back to 1000 after. */
uint16_t drawnZoom(Ui::ScaledRenderer& canvas, Typeface& panel, uint8_t role) {
    panel.drawnAt = panel.measuredAt = 0;
    canvas.drawString("Which part?", 10, 10, role);
    CHECK(panel.zoom == 1000);
    canvas.textWidth("Which part?", role);
    CHECK(panel.zoom == 1000);
    CHECK(panel.measuredAt == panel.drawnAt);
    return panel.drawnAt;
}

/* Every share 1000: what ScaledRenderer always did -- every role at the
 * smaller scale of a fractional fill, and nothing zoomed at a whole one. */
void allOfItIsAsBefore() {
    Typeface panel;
    Ui::ScaledRenderer canvas{panel};
    canvas.configure(512, 384);   // the Tab A: 1.6 both ways
    for (uint8_t role : {Ui::Type::Caption, Ui::Type::Text, Ui::Type::Display}) {
        CHECK(drawnZoom(canvas, panel, role) == 1600);
    }
    canvas.configure(640, 360);   // the Portal+ and a Pi on a TV: 1.5 the least
    CHECK(drawnZoom(canvas, panel, Ui::Type::Display) == 1500);
    canvas.configure(640, 480);   // the RG40XX V: a whole 2x
    CHECK(drawnZoom(canvas, panel, Ui::Type::Display) == 1000);   // never zoomed
    CHECK(panel.drawnAt == 1000);
}

/* The tablets' shares on the Tab A: 1.6, 1.44 and 1.12 of the 1x size. */
void tabletShares() {
    Typeface panel;
    panel.caption = TypeZoomTablet::share(Ui::Type::Caption);
    panel.text = TypeZoomTablet::share(Ui::Type::Text);
    panel.display = TypeZoomTablet::share(Ui::Type::Display);
    Ui::ScaledRenderer canvas{panel};
    canvas.configure(512, 384);
    CHECK(drawnZoom(canvas, panel, Ui::Type::Caption) == 1600);
    CHECK(drawnZoom(canvas, panel, Ui::Type::Text) == 1440);
    CHECK(drawnZoom(canvas, panel, Ui::Type::Display) == 1120);
    /* In the tablet's own pixels (1 canvas pixel = 3.2): 25.6, 46 and 58 --
     * 8, 16 and 26 at 1x, times 2 for the UI scale of 2, times the zoom. */
    CHECK(8 * 2 * 1600 / 1000 == 25);
    CHECK(16 * 2 * 1440 / 1000 == 46);
    CHECK(26 * 2 * 1120 / 1000 == 58);
    /* A width is in canvas units: 11 letters, 6 each, at 1x (a pixel lost to
     * rounding on the way there and back at most). */
    CHECK(canvas.textWidth("Which part?", Ui::Type::Display) >= 65 &&
          canvas.textWidth("Which part?", Ui::Type::Display) <= 66);
    /* A role the scale does not know takes all of it. */
    CHECK(drawnZoom(canvas, panel, 7) == 1600);
}

/* No share is above 1000. textWidth() is the canvas width only up to the
 * canvas's own stretch: a role grown more is drawn wider than a game measured
 * it, and a line fitted to its room runs out of it. Caption at 1100 did, by a
 * tenth. Every role, and a role the scale does not know. */
void noShareAboveAll() {
    for (uint8_t role : {Ui::Type::Caption, Ui::Type::Text, Ui::Type::Display, uint8_t(6),
                         uint8_t(7)}) {
        CHECK(TypeZoomTablet::share(role) <= 1000);
    }
    /* And what a share of 1000 means on the Tab A: drawn at the canvas's
     * own 1.6, so a line measured to fit its room is drawn the room's width
     * in the tablet's pixels. */
    Typeface panel;
    panel.caption = TypeZoomTablet::share(Ui::Type::Caption);
    Ui::ScaledRenderer canvas{panel};
    canvas.configure(512, 384);
    CHECK(drawnZoom(canvas, panel, Ui::Type::Caption) == 1600);
}

/* Never smaller than the whole size: a fill only a little over 1x, where
 * 700 of the growth would draw Display under its 1x height. */
void neverUnderWhole() {
    Typeface panel;
    panel.display = 700;
    Ui::ScaledRenderer canvas{panel};
    canvas.configure(352, 264);   // 1.1 both ways
    CHECK(drawnZoom(canvas, panel, Ui::Type::Display) == 1000);   // 770, kept at 1000
    canvas.configure(512, 384);
    CHECK(drawnZoom(canvas, panel, Ui::Type::Display) == 1120);
}

/* A panel of bitmap fonts zooms nothing, whatever shares it states. */
void bitmapsAreNotAsked() {
    Typeface panel;
    panel.typeface = false;
    panel.display = 700;
    Ui::ScaledRenderer canvas{panel};
    canvas.configure(512, 384);
    CHECK(drawnZoom(canvas, panel, Ui::Type::Display) == 1000);
}

/* The PC build's own answer, with BRAINO_TYPE_ZOOM unset: all of it, and
 * grown text placed as before. */
void hostAnswersAllOfIt() {
    for (uint8_t role : {Ui::Type::Caption, Ui::Type::Text, Ui::Type::Display, uint8_t(6)}) {
        CHECK(TypeZoom::onStretch(role) == 1000);
    }
    /* and places grown text as it always did: only the tablets place it by
     * the grown cell. */
    CHECK(!TypeZoom::placesGrownCell());
    CHECK(TypeZoomTablet::PLACES_GROWN_CELL);
}

}  // namespace

int main() {
    allOfItIsAsBefore();
    tabletShares();
    noShareAboveAll();
    neverUnderWhole();
    bitmapsAreNotAsked();
    hostAnswersAllOfIt();
    std::printf("type_zoom_test: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
