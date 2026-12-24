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
 * a camera cutout, a window caught mid-change, a touch mapped back to the
 * panel, and which of Android's three answers is the window. Whatever the window, the panel is inside its buffer -- never at a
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

/* The layout's rule, and what it gives on the two devices: as the app is laid
 * out now (SHORT_SIDE_MIN, card 129), and with no step down -- the largest
 * whole scale, as it was from 21 December 2026 until the owner asked for the
 * earlier size back. The window's arithmetic has to be right for both. */
struct Rule {
    const char* name;
    int shortSideMin;
    int tabScale, tabFrameW, tabFrameH, tabPhysW, tabPhysH;
    int tabUpBufW, tabUpBufH, tabUpOffY;
    int portalScale, portalFrameW, portalFrameH;
};

const Rule RULES[] = {
    {"as now", SHORT_SIDE_MIN, 2, 512, 384, 1024, 768, 1024, 1366, 299, 3, 640, 360},
    {"no step down", 0, 3, 341, 256, 1023, 768, 1023, 1364, 298, 4, 480, 270},
};

void say(bool ok, const Rule& r, const char* what) {
    char line[200];
    std::snprintf(line, sizeof line, "%s (%s)", what, r.name);
    check(ok, line);
}

void tabATurned(const Rule& r) {
    /* The SM-T350 as it is meant to start: 1024x768, no on-screen buttons. */
    const Panel p = choosePanel(1024, 768, Insets(), CW, CH, r.shortSideMin);
    say(p.scale == r.tabScale && p.frameW == r.tabFrameW && p.frameH == r.tabFrameH, r,
        "Tab A: the scale and the layout");
    say(p.physW == r.tabPhysW && p.physH == r.tabPhysH, r, "Tab A: the panel's real pixels");
    const Fit f = fit(1024, 768, Insets(), p.physW, p.physH);
    say(f.bufW == 1024 && f.bufH == 768 && !f.shrunk, r, "Tab A turned: the buffer is the window");
    say(f.offX == 0 && f.offY == 0, r, "Tab A turned: the panel at 0,0");
}

void tabAStartedUpright(const Rule& r) {
    /* Issue 128: the window handed over before it had turned. The panel is
     * still laid out landscape, as it must be for the canvas. */
    const Panel p = choosePanel(768, 1024, Insets(), CW, CH, r.shortSideMin);
    say(p.physW == r.tabPhysW && p.physH == r.tabPhysH, r, "Tab A upright: the panel is still landscape");
    say(!p.insetsKept, r, "Tab A upright: laid out on the whole window");
    /* What the old code did: a left edge of (768 - panel) / 2. */
    say((768 - p.physW) / 2 < 0, r, "Tab A upright: the old offset was negative, which wrapped every row");

    const Fit f = fit(768, 1024, Insets(), p.physW, p.physH);
    say(f.shrunk, r, "Tab A upright: the buffer is shrunk by the compositor");
    say(inside(f, p), r, "Tab A upright: the panel is inside the buffer");
    say(sameShape(f, 768, 1024), r, "Tab A upright: the buffer has the window's shape, so nothing stretches");
    say(f.bufW == r.tabUpBufW && f.bufH == r.tabUpBufH, r, "Tab A upright: the buffer's size");
    say(f.offX == 0 && f.offY == r.tabUpOffY, r, "Tab A upright: the panel centred top to bottom");

    /* Measured again once it has turned: the panel keeps its size, the
     * buffer is the window again. */
    const Fit g = fit(1024, 768, Insets(), p.physW, p.physH);
    say(g.bufW == 1024 && g.bufH == 768 && !g.shrunk && g.offX == 0 && g.offY == 0, r,
        "Tab A, turned after an upright start: the buffer is the window again");
}

void portalPlus(const Rule& r) {
    const Panel p = choosePanel(1920, 1080, Insets(), CW, CH, r.shortSideMin);
    say(p.scale == r.portalScale && p.frameW == r.portalFrameW && p.frameH == r.portalFrameH, r,
        "Portal+: the scale and the layout");
    const Fit f = fit(1920, 1080, Insets(), p.physW, p.physH);
    say(f.bufW == 1920 && f.bufH == 1080 && f.offX == 0 && f.offY == 0 && !f.shrunk, r,
        "Portal+: the panel fills the window exactly");
    /* Started upright too, as a Portal+ on its stand can be. */
    const Fit u = fit(1080, 1920, Insets(), p.physW, p.physH);
    say(u.shrunk && inside(u, p) && sameShape(u, 1080, 1920), r, "Portal+ upright: shrunk, whole, not stretched");
}

/* The step down itself: only while the short side is under the floor and a
 * smaller scale is left, and never below 1. */
void stepDown() {
    check(SHORT_SIDE_MIN == 320, "the floor is 320, what three columns of portrait tiles need");
    const Panel tv = choosePanel(3840, 2160, Insets(), CW, CH);
    check(tv.scale == 6 && tv.frameH == 360, "a 4K window: from scale 9 down to 6, a short side of 360");
    const Panel hd = choosePanel(1280, 720, Insets(), CW, CH);
    check(hd.scale == 2 && hd.frameW == 640 && hd.frameH == 360, "a 1280x720 window: scale 2, 640x360");
    const Panel small = choosePanel(800, 480, Insets(), CW, CH);
    check(small.scale == 1 && small.frameW == 800 && small.frameH == 480, "an 800x480 window: scale 1");
    const Panel tiny = choosePanel(480, 300, Insets(), CW, CH);
    check(tiny.scale == 1 && tiny.frameH == 300,
          "a window shorter than the floor at any scale keeps scale 1 and its own size");
}
void phones() {
    /* Buttons on the right of a phone held sideways. */
    {
        const Insets in = insets(0, 0, 144, 0);
        const Panel p = choosePanel(3120, 1440, in, CW, CH);
        check(p.insetsKept && p.scale == 4 && p.frameW == 744 && p.frameH == 360,
              "phone, buttons on the right: scale 4, laid out on 744x360");
        const Panel q = choosePanel(3120, 1440, in, CW, CH, 0);
        check(q.insetsKept && q.scale == 6 && q.frameW == 496 && q.frameH == 240,
              "phone, buttons on the right, no step down: scale 6, laid out on 496x240");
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

void touches(const Rule& r) {
    int16_t x = 0, y = 0;
    /* Turned: the window's middle is the panel's. */
    {
        const Panel p = choosePanel(1024, 768, Insets(), CW, CH, r.shortSideMin);
        const Fit f = fit(1024, 768, Insets(), p.physW, p.physH);
        toPanel(512.0f, 384.0f, 1024, 768, f, p, x, y);
        say(x == r.tabFrameW / 2 && y == r.tabFrameH / 2, r,
            "Tab A turned: the middle of the glass is the middle of the panel");
    }
    /* Upright and shrunk: the same point of the panel under the finger. */
    {
        const Panel p = choosePanel(768, 1024, Insets(), CW, CH, r.shortSideMin);
        const Fit f = fit(768, 1024, Insets(), p.physW, p.physH);
        toPanel(384.0f, 512.0f, 768, 1024, f, p, x, y);
        say(x == r.tabFrameW / 2 && y == r.tabFrameH / 2, r,
            "Tab A upright: the middle of the glass is still the middle of the panel");
        toPanel(384.0f, 0.0f, 768, 1024, f, p, x, y);
        say(y == 0, r, "Tab A upright: a touch on the black above lands on the panel's top edge");
        toPanel(767.0f, 1023.0f, 768, 1024, f, p, x, y);
        say(x == p.frameW - 1 && y == p.frameH - 1, r, "Tab A upright: the far corner is the panel's far corner");
    }
}

void cutoutTouches() {
    int16_t x = 0, y = 0;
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

WindowReport report(int decorW, int decorH, int cl, int ct, int cr, int cb, int sw, int sh, bool geometry) {
    WindowReport r;
    r.decorW = decorW;
    r.decorH = decorH;
    r.contentLeft = cl;
    r.contentTop = ct;
    r.contentRight = cr;
    r.contentBottom = cb;
    r.surfaceW = sw;
    r.surfaceH = sh;
    r.geometrySet = geometry;
    return r;
}

/* Which of Android's answers is the window. NativeActivity reports its
 * content VIEW, which a navigation bar lays out short of the window, while
 * the system's insets are measured from the whole window. */
void windowMeasured() {
    int w = 0, h = 0;
    /* A phone sideways, its buttons on the right: the content view stops
     * at them, the decor view and the surface do not. */
    const Insets in = insets(0, 0, 144, 0);
    check(windowSize(report(3120, 1440, 0, 0, 2976, 1440, 3120, 1440, false), w, h) && w == 3120 && h == 1440,
          "phone, buttons on the right: the window is the decor view, 3120x1440");
    const Panel p = choosePanel(w, h, in, CW, CH);
    const Panel old = choosePanel(2976, 1440, in, CW, CH);
    check(p.frameW == 744 && old.frameW == 708,
          "phone, buttons on the right: the content view alone, less the buttons again, laid out 708 wide, not 744");
    const Fit f = fit(w, h, in, p.physW, p.physH);
    check(f.bufW == 3120 && inside(f, p) && clearOf(f, p, 3120, 1440, in),
          "phone, buttons on the right: measured from the decor view, the panel is clear of them");
    int16_t x = 0, y = 0;
    toPanel(static_cast<float>(f.offX + p.physW - 1), static_cast<float>(f.offY + p.physH - 1), w, h, f, p, x, y);
    check(x == p.frameW - 1 && y == p.frameH - 1, "phone, buttons on the right: the panel's far corner is its far corner");

    /* The Tab A and the Portal+: no bars, every answer the same. */
    check(windowSize(report(1024, 768, 0, 0, 1024, 768, 1024, 768, false), w, h) && w == 1024 && h == 768,
          "Tab A: the window reads 1024x768");
    check(windowSize(report(1920, 1080, 0, 0, 1920, 1080, 1920, 1080, false), w, h) && w == 1920 && h == 1080,
          "Portal+: the window reads 1920x1080");

    /* Before the decor view is laid out: the surface, while it is still the window's. */
    check(windowSize(report(0, 0, 0, 0, 0, 0, 1024, 768, false), w, h) && w == 1024 && h == 768,
          "no decor view yet: the surface's own size");
    /* Once a buffer is set the surface answers the buffer, never the window. */
    check(windowSize(report(0, 0, 0, 0, 1024, 768, 1366, 1024, true), w, h) && w == 1024 && h == 768,
          "a buffer set and no decor view: the content rect, not the buffer");
    /* A content view pushed down and in by bars: out to the window's top-left. */
    check(windowSize(report(0, 0, 40, 24, 1024, 768, 1366, 1024, true), w, h) && w == 1024 && h == 768,
          "a content view inset at the top-left: its right and bottom edges are the window's");
    check(!windowSize(report(0, 0, 0, 0, 0, 0, 0, 0, false), w, h), "nothing known yet: no window");
}

}   // namespace

int main() {
    for (const Rule& r : RULES) {
        tabATurned(r);
        tabAStartedUpright(r);
        portalPlus(r);
        touches(r);
    }
    stepDown();
    phones();
    oddWindows();
    cutoutTouches();
    windowMeasured();
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
