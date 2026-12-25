// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Where the panel goes in an Android window: pure arithmetic, no Android,
 * tested by test/host/android_window_fit_test.cpp.
 *
 * Three steps, each its own function:
 *
 *   choosePanel()  the panel the firmware lays out on, once, at start: the
 *                  largest whole UI scale that leaves the 320x240 canvas
 *                  (host/src/HostPlatform.cpp's findPanel()), then a step
 *                  down while the short side is under SHORT_SIDE_MIN and
 *                  there is a smaller scale (card 129, below), laid out in
 *                  what the system leaves of the window, or in the whole
 *                  window when that is too small. Always landscape, since
 *                  the activity is.
 *   fit()          the buffer the window is given and where the panel sits
 *                  in it, whenever the window is measured. The panel keeps
 *                  its size for the run; the window may not.
 *   toPanel()      a touch, in the window's pixels, to the panel's.
 *   windowSize()   which of Android's answers is the window: the decor
 *                  view's size, never the native content view's alone.
 *
 * Why fit() exists (issue 128): a Galaxy Tab A started while upright handed
 * over its window as 768x1024 before it had turned. The panel was laid out
 * as 1023x768, the panel's left edge came out at -127, and every row was
 * written that far before its start -- the picture wrapped round, and the
 * first row landed before the buffer. So:
 *
 *   - a panel that fits in what the system leaves goes there, centred;
 *   - one that fits only in the whole window goes in the whole window;
 *   - one that fits in neither is not cut: the buffer is made larger than
 *     the window, in the window's own shape, and the compositor -- which
 *     stretches a buffer over its window -- shrinks it, so the panel shows
 *     whole and smaller, never stretched, until the window is measured again;
 *   - and an offset is never negative, nor large enough to put the panel
 *     past the buffer's edge. */

#pragma once

#include <algorithm>
#include <cstdint>

namespace AndroidWindowFit {

/* The short side an Android layout comes down to: the panel's UI scale is
 * stepped down while the layout's short side is under this and a smaller
 * scale is left. 320 is what a portrait launcher needs for three columns of
 * tiles beside the A-Z rail (LauncherLayout::grid() decides that by itself),
 * and it is how the app was laid out until 21 December 2026: 640x360 on the
 * Portal+ and 512x384 on the Galaxy Tab A, rather than 480x270 and 341x256.
 * The owner had chosen the larger writing then, and on seeing it on the
 * tablet asked for the earlier size back, on both devices (card 129). A
 * game's canvas fills the panel's height at either scale. */
constexpr int SHORT_SIDE_MIN = 320;

/* What the system keeps of each edge, in window pixels. */
struct Insets {
    int left = 0, top = 0, right = 0, bottom = 0;
    bool operator==(const Insets& o) const {
        return left == o.left && top == o.top && right == o.right && bottom == o.bottom;
    }
    bool operator!=(const Insets& o) const { return !(*this == o); }
};

/* The panel the firmware lays out on (frameW x frameH, logical pixels) and
 * its real pixels (physW x physH = frame times the UI scale). */
struct Panel {
    int scale = 1;
    int frameW = 0, frameH = 0;
    int physW = 0, physH = 0;
    bool insetsKept = true;   // laid out in what the system leaves
};

/* The window's buffer and where the panel sits in it. */
struct Fit {
    int bufW = 1, bufH = 1;
    int offX = 0, offY = 0;
    bool insetsKept = true;   // the panel is clear of what the system keeps
    bool shrunk = false;      // the buffer is larger than the window
};

/* The activity is landscape, so a window higher than wide has not turned yet. */
inline bool landscape(int w, int h) { return w > 0 && h > 0 && w > h; }

/* What Android says about the window's size, three ways. The glue's
 * content rect is NativeActivity's onGlobalLayout(): the native content
 * VIEW's place and size in the window. Under the full-screen theme the
 * status bar is hidden but a phone's navigation bar is not, and the content
 * view is laid out short of it, while the surface, and every touch's
 * coordinates, cover the whole window. The system's insets (the bars, the
 * cutout) are measured from the whole window too, so a window taken from
 * the content rect would lose the bars twice. */
struct WindowReport {
    int decorW = 0, decorH = 0;      // the decor view: the whole window
    int contentLeft = 0, contentTop = 0, contentRight = 0, contentBottom = 0;
    int surfaceW = 0, surfaceH = 0;  // ANativeWindow_getWidth/Height()
    bool geometrySet = false;        // after which the surface answers the buffer
};

/* The window, in a touch's pixels: the decor view's size where Android has
 * laid it out; else the surface's own size while no buffer geometry is set;
 * else the content rect taken out to the window's top-left corner, its
 * right and bottom edges, which is short of the window only by a bar on
 * the right or along the bottom. False when none is known yet. */
inline bool windowSize(const WindowReport& r, int& w, int& h) {
    if (r.decorW > 0 && r.decorH > 0) {
        w = r.decorW;
        h = r.decorH;
        return true;
    }
    if (!r.geometrySet && r.surfaceW > 0 && r.surfaceH > 0) {
        w = r.surfaceW;
        h = r.surfaceH;
        return true;
    }
    if (r.contentRight > r.contentLeft && r.contentBottom > r.contentTop && r.contentRight > 0 &&
        r.contentBottom > 0) {
        w = r.contentRight;
        h = r.contentBottom;
        return true;
    }
    return false;
}

namespace detail {

inline Insets clean(Insets in) {
    in.left = std::max(0, in.left);
    in.top = std::max(0, in.top);
    in.right = std::max(0, in.right);
    in.bottom = std::max(0, in.bottom);
    return in;
}

/* findPanel(): turned to landscape, raised to the canvas, the largest whole
 * scale; then down a step at a time while the short side is under
 * shortSideMin and there is a smaller scale to come down to. */
inline Panel layOut(int w, int h, int canvasW, int canvasH, int shortSideMin) {
    if (h > w) std::swap(w, h);
    w = std::max(w, canvasW);
    h = std::max(h, canvasH);
    Panel p;
    p.scale = std::max(1, std::min(w / canvasW, h / canvasH));
    while (p.scale > 1 && h / p.scale < shortSideMin) --p.scale;
    p.frameW = w / p.scale;
    p.frameH = h / p.scale;
    p.physW = p.frameW * p.scale;
    p.physH = p.frameH * p.scale;
    return p;
}

inline int ceilDiv(int64_t a, int64_t b) { return static_cast<int>((a + b - 1) / b); }

}   // namespace detail

inline Panel choosePanel(int winW, int winH, Insets in, int canvasW, int canvasH,
                         int shortSideMin = SHORT_SIDE_MIN) {
    winW = std::max(1, winW);
    winH = std::max(1, winH);
    in = detail::clean(in);
    const int cw = std::max(1, winW - in.left - in.right);
    const int ch = std::max(1, winH - in.top - in.bottom);
    Panel p = detail::layOut(cw, ch, canvasW, canvasH, shortSideMin);
    if (p.physW > cw || p.physH > ch) {
        /* The canvas floor is larger than what is left: lay out on the whole
         * window rather than draw off its edge. */
        p = detail::layOut(winW, winH, canvasW, canvasH, shortSideMin);
        p.insetsKept = false;
    }
    return p;
}

/* Never more than this many times the panel's longer side, either way: a
 * window caught mid-change can be a sliver, and its shape is not worth a
 * buffer of megapixels. Past it the buffer is the panel's own size. */
constexpr int MAX_SHRINK = 4;

inline Fit fit(int winW, int winH, Insets in, int physW, int physH) {
    winW = std::max(1, winW);
    winH = std::max(1, winH);
    physW = std::max(1, physW);
    physH = std::max(1, physH);
    in = detail::clean(in);
    Fit f;
    const int cw = winW - in.left - in.right;
    const int ch = winH - in.top - in.bottom;
    if (cw >= physW && ch >= physH) {
        f.bufW = winW;
        f.bufH = winH;
        f.offX = in.left + (cw - physW) / 2;
        f.offY = in.top + (ch - physH) / 2;
    } else if (winW >= physW && winH >= physH) {
        f.bufW = winW;
        f.bufH = winH;
        f.offX = (winW - physW) / 2;
        f.offY = (winH - physH) / 2;
        f.insetsKept = false;
    } else {
        /* Shrunk by the compositor: the buffer is the window times k, the
         * least k that puts the panel inside what the system leaves, scaled
         * by k too. With nothing left inside the insets, the whole window. */
        Insets s = in;
        int ew = cw, eh = ch;
        if (ew < 1 || eh < 1) {
            s = Insets();
            ew = winW;
            eh = winH;
            f.insetsKept = false;
        }
        /* k = num / den, the larger of physW / ew and physH / eh. */
        int64_t num = physW, den = ew;
        if (static_cast<int64_t>(physH) * ew > static_cast<int64_t>(physW) * eh) {
            num = physH;
            den = eh;
        }
        const int bw = detail::ceilDiv(static_cast<int64_t>(winW) * num, den);
        const int bh = detail::ceilDiv(static_cast<int64_t>(winH) * num, den);
        const int limit = MAX_SHRINK * std::max(physW, physH);
        f.shrunk = true;
        if (bw > limit || bh > limit) {
            f.bufW = physW;
            f.bufH = physH;
            f.offX = f.offY = 0;
            f.insetsKept = false;
            return f;
        }
        f.bufW = bw;
        f.bufH = bh;
        const int l = static_cast<int>(s.left * num / den);
        const int t = static_cast<int>(s.top * num / den);
        const int r = static_cast<int>(s.right * num / den);
        const int b = static_cast<int>(s.bottom * num / den);
        f.offX = l + (bw - l - r - physW) / 2;
        f.offY = t + (bh - t - b - physH) / 2;
    }
    /* Whatever the arithmetic above says, the panel is inside the buffer. */
    f.bufW = std::max(f.bufW, physW);
    f.bufH = std::max(f.bufH, physH);
    f.offX = std::max(0, std::min(f.offX, f.bufW - physW));
    f.offY = std::max(0, std::min(f.offY, f.bufH - physH));
    return f;
}

/* A touch at (wx, wy) in the window's pixels, to the panel's frame: the
 * compositor stretches the buffer over the whole window, so first the ratio
 * of the two, then the panel's offset, then the UI scale. Clamped to the
 * panel, as a finger on the black round it lands on the nearest edge. */
inline void toPanel(float wx, float wy, int winW, int winH, const Fit& f, const Panel& p,
                    int16_t& fx, int16_t& fy) {
    const int scale = std::max(1, p.scale);
    int x = winW > 0 ? (static_cast<int>(wx * f.bufW / winW) - f.offX) / scale : 0;
    int y = winH > 0 ? (static_cast<int>(wy * f.bufH / winH) - f.offY) / scale : 0;
    x = std::max(0, std::min(p.frameW - 1, x));
    y = std::max(0, std::min(p.frameH - 1, y));
    fx = static_cast<int16_t>(x);
    fy = static_cast<int16_t>(y);
}

}   // namespace AndroidWindowFit
