// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Where the panel goes in an Android window (issue 128): the Galaxy Tab A
 * turned and started upright, the Portal+, phones with on-screen buttons and
 * a camera cutout, a window caught mid-change, and a touch mapped back to the
 * panel. Whatever the window, the panel is inside its buffer -- never at a
 * negative offset, never past the edge -- and never stretched.
 *
 * Built against host/android/src/AndroidWindowFit.h (pure, header-only):
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/android/src test/host/android_window_fit_test.cpp -o android_window_fit_test && ./android_window_fit_test
 */

#include "AndroidWindowFit.h"

#include <cstdio>
#include <cstdlib>

using namespace AndroidWindowFit;

namespace {

int failures = 0;
int checks = 0;

void check(bool ok, const char* what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what);
    }
}

constexpr int CW = 320, CH = 240;   // GAME_CANVAS_WIDTH x GAME_CANVAS_HEIGHT

Insets insets(int l, int t, int r, int b) {
    Insets in;
    in.left = l;
    in.top = t;
    in.right = r;
    in.bottom = b;
    return in;
}

/* The panel lies wholly inside the buffer. */
bool inside(const Fit& f, const Panel& p) {
    return f.offX >= 0 && f.offY >= 0 && f.offX + p.physW <= f.bufW && f.offY + p.physH <= f.bufH;
}

/* The buffer has the window's shape, to within the rounding of each side up
 * to a whole pixel: what the compositor stretches it by is the same both
 * ways, so nothing is stretched. */
bool sameShape(const Fit& f, int winW, int winH) {
    const long long a = static_cast<long long>(f.bufW) * winH;
    const long long b = static_cast<long long>(f.bufH) * winW;
    return std::llabs(a - b) <= winW + winH;
}

/* The panel's rectangle, shrunk back to window pixels, is clear of the
 * insets, to within a pixel: a shrunk buffer's insets are scaled and rounded. */
bool clearOf(const Fit& f, const Panel& p, int winW, int winH, Insets in) {
    const double kx = static_cast<double>(f.bufW) / winW, ky = static_cast<double>(f.bufH) / winH;
    const double l = f.offX / kx, t = f.offY / ky;
    const double r = (f.offX + p.physW) / kx, b = (f.offY + p.physH) / ky;
    return l >= in.left - 1.0 && t >= in.top - 1.0 && r <= winW - in.right + 1.0 &&
           b <= winH - in.bottom + 1.0;
}

void tabATurned() {
    /* The SM-T350 as it is meant to start: 1024x768, no on-screen buttons. */
    const Panel p = choosePanel(1024, 768, Insets(), CW, CH);
    check(p.scale == 3 && p.frameW == 341 && p.frameH == 256, "Tab A: scale 3, laid out on 341x256");
    check(p.physW == 1023 && p.physH == 768, "Tab A: the panel is 1023x768 real pixels");
    const Fit f = fit(1024, 768, Insets(), p.physW, p.physH);
    check(f.bufW == 1024 && f.bufH == 768 && !f.shrunk, "Tab A turned: the buffer is the window");
    check(f.offX == 0 && f.offY == 0, "Tab A turned: the panel at 0,0, the spare column to its right");
}

void tabAStartedUpright() {
    /* Issue 128: the window handed over before it had turned. The panel is
     * still laid out landscape, as it must be for the canvas. */
    const Panel p = choosePanel(768, 1024, Insets(), CW, CH);
    check(p.physW == 1023 && p.physH == 768, "Tab A upright: the panel is still 1023x768");
    check(!p.insetsKept, "Tab A upright: laid out on the whole window");
    /* What the old code did: a left edge of (768 - 1023) / 2. */
    check((768 - p.physW) / 2 < 0, "Tab A upright: the old offset was negative, which wrapped every row");

    const Fit f = fit(768, 1024, Insets(), p.physW, p.physH);
    check(f.shrunk, "Tab A upright: the buffer is shrunk by the compositor");
    check(inside(f, p), "Tab A upright: the panel is inside the buffer");
    check(sameShape(f, 768, 1024), "Tab A upright: the buffer has the window's shape, so nothing stretches");
    check(f.bufW == 1023 && f.bufH == 1364, "Tab A upright: a 1023x1364 buffer");
    check(f.offX == 0 && f.offY == 298, "Tab A upright: the panel centred top to bottom");

    /* Measured again once it has turned: the panel keeps its size, the
     * buffer is the window again. */
    const Fit g = fit(1024, 768, Insets(), p.physW, p.physH);
    check(g.bufW == 1024 && g.bufH == 768 && !g.shrunk && g.offX == 0 && g.offY == 0,
          "Tab A, turned after an upright start: the buffer is the window again");
}

void portalPlus() {
    const Panel p = choosePanel(1920, 1080, Insets(), CW, CH);
    check(p.scale == 4 && p.frameW == 480 && p.frameH == 270, "Portal+: scale 4, laid out on 480x270");
    const Fit f = fit(1920, 1080, Insets(), p.physW, p.physH);
    check(f.bufW == 1920 && f.bufH == 1080 && f.offX == 0 && f.offY == 0 && !f.shrunk,
          "Portal+: the panel fills the window exactly");
}

void phones() {
    /* Buttons on the right of a phone held sideways. */
    {
        const Insets in = insets(0, 0, 144, 0);
        const Panel p = choosePanel(3120, 1440, in, CW, CH);
        check(p.insetsKept && p.scale == 6 && p.frameW == 496 && p.frameH == 240,
              "phone, buttons on the right: scale 6, laid out on 496x240");
        const Fit f = fit(3120, 1440, in, p.physW, p.physH);
        check(f.bufW == 3120 && f.bufH == 1440 && !f.shrunk, "phone, buttons on the right: the buffer is the window");
        check(inside(f, p) && clearOf(f, p, 3120, 1440, in), "phone, buttons on the right: the panel is clear of them");
    }
    /* Buttons along the bottom. */
    {
        const Insets in = insets(0, 0, 0, 126);
        const Panel p = choosePanel(2340, 1080, in, CW, CH);
        const Fit f = fit(2340, 1080, in, p.physW, p.physH);
        check(p.insetsKept && inside(f, p) && clearOf(f, p, 2340, 1080, in),
              "phone, buttons along the bottom: the panel is above them");
    }
    /* A camera cutout on the left and buttons on the right. */
    {
        const Insets in = insets(100, 0, 132, 0);
        const Panel p = choosePanel(2400, 1080, in, CW, CH);
        const Fit f = fit(2400, 1080, in, p.physW, p.physH);
        check(p.insetsKept && f.offX >= 100, "phone with a cutout: the panel starts past it");
        check(inside(f, p) && clearOf(f, p, 2400, 1080, in), "phone with a cutout: clear of both sides");
    }
    /* Started upright, buttons along the bottom, before it turned. */
    {
        const Insets in = insets(0, 0, 0, 126);
        const Panel p = choosePanel(1080, 2340, in, CW, CH);
        check(p.physW > p.physH, "phone upright: the panel is still landscape");
        const Fit f = fit(1080, 2340, in, p.physW, p.physH);
        check(f.shrunk && inside(f, p), "phone upright: shrunk, and inside the buffer");
        check(sameShape(f, 1080, 2340), "phone upright: not stretched");
        check(clearOf(f, p, 1080, 2340, in), "phone upright: clear of the buttons");
        /* And then it turns, the buttons going to the right. */
        const Insets turned = insets(0, 0, 126, 0);
        const Fit g = fit(2340, 1080, turned, p.physW, p.physH);
        check(!g.shrunk && inside(g, p), "phone, turned after an upright start: whole again");
    }
}

void oddWindows() {
    /* Insets that leave nothing: the whole window. */
    {
        const Fit f = fit(1024, 768, insets(600, 0, 600, 0), 1023, 768);
        check(!f.shrunk && !f.insetsKept && f.offX == 0 && f.offY == 0,
              "insets wider than the window: the panel uses the whole window");
    }
    /* A sliver of a window, caught mid-change: no buffer of megapixels. */
    {
        const Fit f = fit(2000, 1, Insets(), 1023, 768);
        check(f.bufW == 1023 && f.bufH == 768 && f.offX == 0 && f.offY == 0,
              "a sliver of a window: the buffer is the panel's own size");
    }
    /* Nothing at all. */
    {
        const Fit f = fit(0, 0, insets(-5, -5, -5, -5), 0, 0);
        check(f.bufW >= 1 && f.bufH >= 1 && f.offX == 0 && f.offY == 0, "an empty window: nothing negative");
        const Panel p = choosePanel(0, 0, Insets(), CW, CH);
        check(p.frameW == CW && p.frameH == CH && p.scale == 1, "an empty window: the canvas floor");
    }
    /* Every window from a phone's to a television's, against two panels:
     * the panel is always inside, and the buffer is the window or has its
     * shape. */
    const int panels[][2] = {{1023, 768}, {2976, 1440}};
    int bad = 0;
    for (const auto& pp : panels) {
        for (int w = 16; w <= 4000; w += 37) {
            for (int h = 16; h <= 4000; h += 41) {
                for (int i = 0; i < 3; ++i) {
                    const Insets in = i == 0 ? Insets() : i == 1 ? insets(0, 0, w / 10, 0) : insets(w / 20, 0, 0, h / 9);
                    Panel p;
                    p.physW = pp[0];
                    p.physH = pp[1];
                    const Fit f = fit(w, h, in, p.physW, p.physH);
                    const bool limited = f.bufW == p.physW && f.bufH == p.physH && f.shrunk;
                    bool ok = inside(f, p);
                    if (!f.shrunk) ok = ok && f.bufW == w && f.bufH == h;
                    else if (!limited) ok = ok && sameShape(f, w, h);
                    if (f.insetsKept && !limited) ok = ok && clearOf(f, p, w, h, in);
                    if (!ok && ++bad <= 3) {
                        std::printf("  window %dx%d insets l%d t%d r%d b%d, panel %dx%d: buffer %dx%d, "
                                    "panel at %d,%d%s\n", w, h, in.left, in.top, in.right, in.bottom,
                                    p.physW, p.physH, f.bufW, f.bufH, f.offX, f.offY,
                                    f.shrunk ? ", shrunk" : "");
                    }
                }
            }
        }
    }
    check(bad == 0, "every window size: the panel inside, never stretched, clear of the insets it kept");
}

void touches() {
    int16_t x = 0, y = 0;
    /* Turned: the window's middle is the panel's. */
    {
        const Panel p = choosePanel(1024, 768, Insets(), CW, CH);
        const Fit f = fit(1024, 768, Insets(), p.physW, p.physH);
        toPanel(512.0f, 384.0f, 1024, 768, f, p, x, y);
        check(x == 170 && y == 128, "Tab A turned: the middle of the glass is the middle of the panel");
    }
    /* Upright and shrunk: the same point of the panel under the finger. */
    {
        const Panel p = choosePanel(768, 1024, Insets(), CW, CH);
        const Fit f = fit(768, 1024, Insets(), p.physW, p.physH);
        toPanel(384.0f, 512.0f, 768, 1024, f, p, x, y);
        check(x == 170 && y == 128, "Tab A upright: the middle of the glass is still the middle of the panel");
        toPanel(384.0f, 0.0f, 768, 1024, f, p, x, y);
        check(y == 0, "Tab A upright: a touch on the black above lands on the panel's top edge");
        toPanel(767.0f, 1023.0f, 768, 1024, f, p, x, y);
        check(x == p.frameW - 1 && y == p.frameH - 1, "Tab A upright: the far corner is the panel's far corner");
    }
    /* With a cutout on the left, a touch on it lands on the panel's left edge. */
    {
        const Insets in = insets(100, 0, 132, 0);
        const Panel p = choosePanel(2400, 1080, in, CW, CH);
        const Fit f = fit(2400, 1080, in, p.physW, p.physH);
        toPanel(50.0f, 540.0f, 2400, 1080, f, p, x, y);
        check(x == 0, "phone with a cutout: a touch on the cutout lands on the panel's left edge");
        toPanel(static_cast<float>(f.offX + p.scale * 10), 540.0f, 2400, 1080, f, p, x, y);
        check(x == 10, "phone with a cutout: the panel's tenth column is where it is drawn");
    }
}

}   // namespace

int main() {
    tabATurned();
    tabAStartedUpright();
    portalPlus();
    phones();
    oddWindows();
    touches();
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
