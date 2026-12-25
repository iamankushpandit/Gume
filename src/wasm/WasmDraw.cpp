// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The drawing, input, time and log half of the spike's host API (module
 * "braino"), as wasm/braino.h declares it. Split from WasmApp.cpp, unchanged. */

#if GUME_CARD_GAMES

#include <Arduino.h>
#include <string.h>

#include "wasm3.h"

#include "ui/Renderer.h"
#include "ui/Ui.h"
#include "wasm/WasmClip.h"
#include "wasm/WasmRun.h"

namespace WasmRun {

namespace {

/* ---- the host API (module "braino") ---------------------------------- */

/* Everything an app draws is clipped to its area, natively, and no call may
 * take long whatever numbers it is given (WasmClip.h says why). Every call
 * first refuses a number outside 16 bits (WasmClip::sane()), before
 * anything is added to it: nothing an app passes can wrap a sum and land
 * outside its area -- over the top bar, say. */
bool clipRect(int32_t& x, int32_t& y, int32_t& w, int32_t& h) {
    return WasmClip::rect(x, y, w, h, run.aw, run.ah);
}

/* What the game painted, for run.picture: a box round it, in the game's own
 * coordinates, cut to its area. In black it is what the console clears to
 * (WasmPicture.h). */
void drew(int32_t x, int32_t y, int32_t w, int32_t h, int32_t colour) {
    if (!clipRect(x, y, w, h)) return;
    if (static_cast<uint16_t>(colour) == 0) run.picture.blacked(x, y, w, h);
    else run.picture.drew(x, y, w, h);
}

struct NativeTimer {
    uint32_t t0 = micros();
    ~NativeTimer() {
        run.nativeUs += micros() - t0;
        ++run.calls;
    }
};

m3ApiRawFunction(h_screen_w) {
    m3ApiReturnType(int32_t);
    m3ApiReturn(run.aw);
}

m3ApiRawFunction(h_screen_h) {
    m3ApiReturnType(int32_t);
    m3ApiReturn(run.ah);
}

m3ApiRawFunction(h_millis) {
    m3ApiReturnType(int32_t);
    m3ApiReturn(static_cast<int32_t>(millis()));
}

m3ApiRawFunction(h_fill_rect) {
    m3ApiGetArg(int32_t, x);
    m3ApiGetArg(int32_t, y);
    m3ApiGetArg(int32_t, w);
    m3ApiGetArg(int32_t, h);
    m3ApiGetArg(int32_t, colour);
    if (!WasmClip::sane(x, y, w, h)) m3ApiSuccess();
    NativeTimer t;
    if (clipRect(x, y, w, h)) {
        run.gfx->fillRect(run.ox + x, run.oy + y, w, h, static_cast<uint16_t>(colour));
        drew(x, y, w, h, colour);
    }
    m3ApiSuccess();
}

/* SOMETHING TO PRESS: a filled rectangle and its outline, drawn the way
 * every button in the console is. That pair is what the d-pad's selector
 * finds as a stop (ui/FocusRecorder, and the Linux host's own), so a game
 * that draws what it wants pressed with this is played with keys, a remote
 * or a phone as well as a finger, and knows nothing of any of them: OK is a
 * press at the rectangle's middle. One wholly inside the area is drawn so;
 * one that crosses the edge is only a clipped fill, and no stop. */
m3ApiRawFunction(h_button) {
    m3ApiGetArg(int32_t, x);
    m3ApiGetArg(int32_t, y);
    m3ApiGetArg(int32_t, w);
    m3ApiGetArg(int32_t, h);
    m3ApiGetArg(int32_t, fill);
    m3ApiGetArg(int32_t, edge);
    NativeTimer t;
    switch (WasmClip::button(x, y, w, h, run.aw, run.ah)) {
        case WasmClip::Button::Nothing:
            break;
        case WasmClip::Button::Framed:
            run.gfx->fillRect(run.ox + x, run.oy + y, w, h, static_cast<uint16_t>(fill));
            run.gfx->drawRect(run.ox + x, run.oy + y, w, h, static_cast<uint16_t>(edge));
            drew(x, y, w, h, fill | edge);
            break;
        case WasmClip::Button::Clipped:
            run.gfx->fillRect(run.ox + x, run.oy + y, w, h, static_cast<uint16_t>(fill));
            drew(x, y, w, h, fill);
            break;
    }
    m3ApiSuccess();
}

struct GuestRect {
    int16_t x, y, w, h;
    uint16_t colour, pad;
};
static_assert(sizeof(GuestRect) == 12, "braino_rect is 12 bytes in wasm/braino.h");

m3ApiRawFunction(h_fill_rects) {
    m3ApiGetArgMem(const GuestRect*, rects);
    m3ApiGetArg(int32_t, count);
    if (count < 0 || count > 4096) m3ApiTrap(m3Err_trapOutOfBoundsMemoryAccess);
    m3ApiCheckMem(rects, static_cast<uint32_t>(count) * sizeof(GuestRect));
    NativeTimer t;
    WasmClip::Batch batch(run.aw, run.ah);
    run.gfx->startWrite();
    for (int32_t i = 0; i < count; ++i) {
        /* int16_t fields: always sane(). */
        int32_t x = rects[i].x, y = rects[i].y, w = rects[i].w, h = rects[i].h;
        if (!clipRect(x, y, w, h)) continue;
        if (!batch.take(w, h)) break;
        run.gfx->fillRect(run.ox + x, run.oy + y, w, h, rects[i].colour);
        drew(x, y, w, h, rects[i].colour);
    }
    run.gfx->endWrite();
    m3ApiSuccess();
}

m3ApiRawFunction(h_line) {
    m3ApiGetArg(int32_t, x0);
    m3ApiGetArg(int32_t, y0);
    m3ApiGetArg(int32_t, x1);
    m3ApiGetArg(int32_t, y1);
    m3ApiGetArg(int32_t, colour);
    if (!WasmClip::sane(x0, y0, x1, y1)) m3ApiSuccess();
    NativeTimer t;
    /* A line is clipped by the viewport; one far longer than the area is
     * first cut to it, or the driver would walk every pixel of it. */
    if (!WasmClip::line(x0, y0, x1, y1, run.aw, run.ah)) m3ApiSuccess();
    run.gfx->setViewport(run.ox, run.oy, run.aw, run.ah, false);
    run.gfx->drawLine(run.ox + x0, run.oy + y0, run.ox + x1, run.oy + y1, static_cast<uint16_t>(colour));
    run.gfx->resetViewport();
    /* Its two ends: a line's box would say it had painted everything in it. */
    drew(x0, y0, 1, 1, colour);
    drew(x1, y1, 1, 1, colour);
    m3ApiSuccess();
}

m3ApiRawFunction(h_fill_circle) {
    m3ApiGetArg(int32_t, x);
    m3ApiGetArg(int32_t, y);
    m3ApiGetArg(int32_t, r);
    m3ApiGetArg(int32_t, colour);
    if (!WasmClip::sane(x, y, r)) m3ApiSuccess();
    NativeTimer t;
    /* A black disc blacks no corner of its box: the square inside it. */
    const int32_t half = static_cast<uint16_t>(colour) == 0 ? r * 7 / 10 : r;
    drew(x - half, y - half, 2 * half + 1, 2 * half + 1, colour);
    switch (WasmClip::disc(x, y, r, run.aw, run.ah)) {
        case WasmClip::Disc::Nothing:
            break;
        case WasmClip::Disc::Driver:
            run.gfx->setViewport(run.ox, run.oy, run.aw, run.ah, false);
            run.gfx->fillCircle(run.ox + x, run.oy + y, r, static_cast<uint16_t>(colour));
            run.gfx->resetViewport();
            break;
        case WasmClip::Disc::Rows:
            /* Too big for the driver to walk: the area's rows of it. */
            for (int32_t row = 0; row < run.ah; ++row) {
                int32_t from = 0, to = 0;
                if (WasmClip::row(x, y, r, row, run.aw, from, to)) {
                    run.gfx->fillRect(run.ox + from, run.oy + row, to - from + 1, 1, static_cast<uint16_t>(colour));
                }
            }
            break;
    }
    m3ApiSuccess();
}

/* Pixels go to the panel as they are, one address window for the lot when
 * nothing is clipped or keyed. The window is the panel driver's raw one,
 * which no viewport clips, so WasmClip::image() is the clip: it places the
 * window inside the area and says where in the image it starts. */
void pushImage(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t* px, int32_t key) {
    WasmClip::Window win;
    if (!WasmClip::image(x, y, w, h, run.aw, run.ah, win)) return;
    const int32_t cw = win.w, ch = win.h;
    run.picture.drew(win.x, win.y, cw, ch);
    Ui::Renderer* phys = run.gfx;
    const int32_t baseX = run.ox + win.x;
    const int32_t baseY = run.oy + win.y;
    const bool swap = phys->getSwapBytes();
    phys->setSwapBytes(true);
    phys->startWrite();
    const uint16_t* row = px + win.skip;
    if (key < 0 && cw == w) {
        phys->setAddrWindow(baseX, baseY, cw, ch);
        phys->pushPixels(const_cast<uint16_t*>(row), static_cast<uint32_t>(cw) * ch);
    } else {
        for (int32_t r = 0; r < ch; ++r, row += w) {
            if (key < 0) {
                phys->setAddrWindow(baseX, baseY + r, cw, 1);
                phys->pushPixels(const_cast<uint16_t*>(row), cw);
                continue;
            }
            /* Runs of drawn pixels, the key skipped. */
            int32_t i = 0;
            while (i < cw) {
                while (i < cw && row[i] == static_cast<uint16_t>(key)) ++i;
                const int32_t from = i;
                while (i < cw && row[i] != static_cast<uint16_t>(key)) ++i;
                if (i > from) {
                    phys->setAddrWindow(baseX + from, baseY + r, i - from, 1);
                    phys->pushPixels(const_cast<uint16_t*>(row + from), i - from);
                }
            }
        }
    }
    phys->endWrite();
    phys->setSwapBytes(swap);
}

m3ApiRawFunction(h_blit) {
    m3ApiGetArg(int32_t, x);
    m3ApiGetArg(int32_t, y);
    m3ApiGetArg(int32_t, w);
    m3ApiGetArg(int32_t, h);
    m3ApiGetArgMem(const uint16_t*, px);
    if (!WasmClip::sane(x, y) || w <= 0 || h <= 0 || w > WasmClip::IMAGE_SIDE_MAX || h > WasmClip::IMAGE_SIDE_MAX)
        m3ApiSuccess();
    m3ApiCheckMem(px, static_cast<uint32_t>(w) * h * 2);
    NativeTimer t;
    pushImage(x, y, w, h, px, -1);
    m3ApiSuccess();
}

m3ApiRawFunction(h_sprite) {
    m3ApiGetArg(int32_t, x);
    m3ApiGetArg(int32_t, y);
    m3ApiGetArg(int32_t, w);
    m3ApiGetArg(int32_t, h);
    m3ApiGetArgMem(const uint16_t*, px);
    m3ApiGetArg(int32_t, key);
    if (!WasmClip::sane(x, y) || w <= 0 || h <= 0 || w > WasmClip::IMAGE_SIDE_MAX || h > WasmClip::IMAGE_SIDE_MAX)
        m3ApiSuccess();
    m3ApiCheckMem(px, static_cast<uint32_t>(w) * h * 2);
    NativeTimer t;
    pushImage(x, y, w, h, px, key & 0xFFFF);
    m3ApiSuccess();
}

m3ApiRawFunction(h_text) {
    m3ApiGetArg(int32_t, x);
    m3ApiGetArg(int32_t, y);
    m3ApiGetArgMem(const char*, s);
    m3ApiGetArg(int32_t, len);
    m3ApiGetArg(int32_t, font);
    m3ApiGetArg(int32_t, fg);
    m3ApiGetArg(int32_t, bg);
    if (len < 0 || !WasmClip::sane(x, y)) m3ApiSuccess();
    m3ApiCheckMem(s, static_cast<uint32_t>(len));
    NativeTimer t;
    char buf[64];
    const int32_t n = len < static_cast<int32_t>(sizeof(buf)) - 1 ? len : sizeof(buf) - 1;
    memcpy(buf, s, n);
    buf[n] = 0;
    run.gfx->setViewport(run.ox, run.oy, run.aw, run.ah, false);
    run.gfx->setTextDatum(TL_DATUM);
    if (bg < 0) run.gfx->setTextColor(static_cast<uint16_t>(fg));
    else run.gfx->setTextColor(static_cast<uint16_t>(fg), static_cast<uint16_t>(bg), true);
    run.gfx->drawString(buf, run.ox + x, run.oy + y, font == 1 ? 1 : 2);
    run.gfx->resetViewport();
    /* Near enough: a letter is about 6 by 8 in font 1 and 8 by 16 in font 2. */
    drew(x, y, n * (font == 1 ? 6 : 8), font == 1 ? 8 : 16, bg < 0 ? 1 : fg | bg);
    m3ApiSuccess();
}

m3ApiRawFunction(h_touch) {
    m3ApiReturnType(int32_t);
    m3ApiGetArgMem(int32_t*, out);
    m3ApiCheckMem(out, 12);
    const bool down = run.touch.down;
    out[0] = down ? 1 : 0;
    out[1] = static_cast<int32_t>(run.cx0 + run.touch.x * run.sx) - run.ox;
    out[2] = static_cast<int32_t>(run.cy0 + run.touch.y * run.sy) - run.oy;
    m3ApiReturn(down ? 1 : 0);
}

m3ApiRawFunction(h_keys) {
    m3ApiReturnType(int32_t);
    m3ApiReturn(static_cast<int32_t>(run.keys));
}

/* A game's line is heard at most WasmLog::APP_LINES_PER_SECOND times a
 * second; the rest are counted, and the count is said when it closes. Its
 * words are copied printable, so a line stays one line. */
m3ApiRawFunction(h_log) {
    m3ApiGetArgMem(const char*, s);
    m3ApiGetArg(int32_t, len);
    if (len < 0) m3ApiSuccess();
    m3ApiCheckMem(s, static_cast<uint32_t>(len));
    if (!run.log.admitApp(millis())) m3ApiSuccess();
    const int32_t n = len < static_cast<int32_t>(sizeof(run.appLog)) ? len : sizeof(run.appLog);
    WasmLog::copyPrintable(run.appLog, s, static_cast<size_t>(n));
    run.appLogLen = static_cast<int16_t>(n);
    m3ApiSuccess();
}

m3ApiRawFunction(h_mark) {
    m3ApiGetArgMem(const char*, s);
    m3ApiGetArg(int32_t, len);
    if (len < 0) m3ApiSuccess();
    m3ApiCheckMem(s, static_cast<uint32_t>(len));
    const int32_t n = len < static_cast<int32_t>(sizeof(run.nextMark)) - 1 ? len : sizeof(run.nextMark) - 1;
    WasmLog::copyPrintable(run.nextMark, s, static_cast<size_t>(n));
    run.nextMark[n] = 0;
    run.markPending = true;
    m3ApiSuccess();
}

}  // namespace

/* Carry out what the last call asked for (see Run::appLog), on the
 * console's own stack. A new mark starts with the frame that asked for it,
 * whose interval is not counted: entering a workload clears the area. */
void settleRequests() {
    if (run.appLogLen >= 0) {
        logLine("app: %.*s", static_cast<int>(run.appLogLen), run.appLog);
        run.appLogLen = -1;
    }
    if (run.markPending) {
        run.markPending = false;
        closeMark();
        run.mark = Mark{};
        memcpy(run.mark.name, run.nextMark, sizeof(run.mark.name));
        run.mark.startMs = millis();
        run.haveMark = true;
        run.skipInterval = true;
    }
}

const Link DRAW_LINKS[] = {
    {"screen_w", "i()", &h_screen_w},
    {"screen_h", "i()", &h_screen_h},
    {"millis", "i()", &h_millis},
    {"fill_rect", "v(iiiii)", &h_fill_rect},
    {"fill_rects", "v(ii)", &h_fill_rects},
    {"button", "v(iiiiii)", &h_button},
    {"line", "v(iiiii)", &h_line},
    {"fill_circle", "v(iiii)", &h_fill_circle},
    {"blit", "v(iiiii)", &h_blit},
    {"sprite", "v(iiiiii)", &h_sprite},
    {"text", "v(iiiiiii)", &h_text},
    {"touch", "i(i)", &h_touch},
    {"keys", "i()", &h_keys},
    {"log", "v(ii)", &h_log},
    {"mark", "v(ii)", &h_mark},
};
const size_t DRAW_LINK_COUNT = sizeof(DRAW_LINKS) / sizeof(DRAW_LINKS[0]);

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
