// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The drawing, input, time and log half of what a card game may call, as
 * wasm/braino.h declares it. CardCalls.h says how a call is written. */

#if GUME_CARD_GAMES

#include <Arduino.h>
#include <string.h>

#include "ui/Lang.h"
#include "ui/Renderer.h"
#include "ui/Ui.h"
#include "vm/Picture.h"
#include "vm/Shapes.h"
#include "wasm/CardCalls.h"
#include "wasm/NoPicture.h"
#include "wasm/PieceGame.h"
#include "wasm/WasmClip.h"
#include "wasm/WasmRun.h"

namespace WasmRun {

using CardCalls::Guest;

namespace {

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

}  // namespace

CARD_CALL(screen_w) {
    return run.aw;
}

CARD_CALL(screen_h) {
    return run.ah;
}

CARD_CALL(millis) {
    return static_cast<int32_t>(millis());
}

CARD_CALL(fill_rect) {
    int32_t x = a[0];
    int32_t y = a[1];
    int32_t w = a[2];
    int32_t h = a[3];
    int32_t colour = a[4];
    if (!WasmClip::sane(x, y, w, h)) return 0;
    NativeTimer t;
    if (clipRect(x, y, w, h)) {
        run.gfx->fillRect(run.ox + x, run.oy + y, w, h, static_cast<uint16_t>(colour));
        drew(x, y, w, h, colour);
    }
    return 0;
}

/* SOMETHING TO PRESS: a filled rectangle and its outline, drawn the way
 * every button in the console is. That pair is what the d-pad's selector
 * finds as a stop (ui/FocusRecorder, and the Linux host's own), so a game
 * that draws what it wants pressed with this is played with keys, a remote
 * or a phone as well as a finger, and knows nothing of any of them: OK is a
 * press at the rectangle's middle. One wholly inside the area is drawn so;
 * one that crosses the edge is only a clipped fill, and no stop. */
CARD_CALL(button) {
    int32_t x = a[0];
    int32_t y = a[1];
    int32_t w = a[2];
    int32_t h = a[3];
    int32_t fill = a[4];
    int32_t edge = a[5];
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
    return 0;
}

namespace {

struct GuestRect {
    int16_t x, y, w, h;
    uint16_t colour, pad;
};
static_assert(sizeof(GuestRect) == 12, "braino_rect is 12 bytes in wasm/braino.h");

}  // namespace

CARD_CALL(fill_rects) {
    const uint32_t rects = static_cast<uint32_t>(a[0]);
    int32_t count = a[1];
    if (count < 0 || count > 4096) return g.outside();
    NativeTimer t;
    WasmClip::Batch batch(run.aw, run.ah);
    /* A few at a time, each lot read before the panel is written to: they may
     * come from the card, which on some boards is on the panel's own bus. */
    GuestRect some[16];
    for (int32_t at = 0; at < count; at += 16) {
        const int32_t n = count - at < 16 ? count - at : 16;
        if (!g.read(rects + static_cast<uint32_t>(at) * sizeof(GuestRect), some, static_cast<uint32_t>(n) * sizeof(GuestRect)))
            return g.outside();
        run.gfx->startWrite();
        bool more = true;
        for (int32_t i = 0; i < n && more; ++i) {
            /* int16_t fields: always sane(). */
            int32_t x = some[i].x, y = some[i].y, w = some[i].w, h = some[i].h;
            if (!clipRect(x, y, w, h)) continue;
            if (!(more = batch.take(w, h))) break;
            run.gfx->fillRect(run.ox + x, run.oy + y, w, h, some[i].colour);
            drew(x, y, w, h, some[i].colour);
        }
        run.gfx->endWrite();
        if (!more) break;
    }
    return 0;
}

CARD_CALL(line) {
    int32_t x0 = a[0];
    int32_t y0 = a[1];
    int32_t x1 = a[2];
    int32_t y1 = a[3];
    int32_t colour = a[4];
    if (!WasmClip::sane(x0, y0, x1, y1)) return 0;
    NativeTimer t;
    /* A line is clipped by the viewport; one far longer than the area is
     * first cut to it, or the driver would walk every pixel of it. */
    if (!WasmClip::line(x0, y0, x1, y1, run.aw, run.ah)) return 0;
    run.gfx->setViewport(run.ox, run.oy, run.aw, run.ah, false);
    run.gfx->drawLine(run.ox + x0, run.oy + y0, run.ox + x1, run.oy + y1, static_cast<uint16_t>(colour));
    run.gfx->resetViewport();
    /* Its two ends: a line's box would say it had painted everything in it. */
    drew(x0, y0, 1, 1, colour);
    drew(x1, y1, 1, 1, colour);
    return 0;
}

CARD_CALL(fill_circle) {
    int32_t x = a[0];
    int32_t y = a[1];
    int32_t r = a[2];
    int32_t colour = a[3];
    if (!WasmClip::sane(x, y, r)) return 0;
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
    return 0;
}

namespace {

/* `n` pixels of one row, the runs that are not the key. */
void pushRow(int32_t x, int32_t y, const uint16_t* row, int32_t n, int32_t key) {
    int32_t i = 0;
    while (i < n) {
        while (key >= 0 && i < n && row[i] == static_cast<uint16_t>(key)) ++i;
        const int32_t from = i;
        while (i < n && (key < 0 || row[i] != static_cast<uint16_t>(key))) ++i;
        if (i > from) {
            run.gfx->setAddrWindow(x + from, y, i - from, 1);
            run.gfx->pushPixels(const_cast<uint16_t*>(row + from), static_cast<uint32_t>(i - from));
        }
    }
}

/* Pixels go to the panel as they are, one address window for the lot when
 * nothing is clipped or keyed. The window is the panel driver's raw one,
 * which no viewport clips, so WasmClip::image() is the clip: it places the
 * window inside the area and says where in the image it starts.
 *
 * Those in the game's memory are read in place. Those among its fixed data
 * may be on the card, so they are fetched a piece of a row at a time, and
 * never while the panel is being written to. */
int32_t pushImage(Guest& g, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t px, int32_t key) {
    WasmClip::Window win;
    if (!WasmClip::image(x, y, w, h, run.aw, run.ah, win)) return 0;
    const uint8_t* const at = px & 1 ? nullptr : g.memory(px, static_cast<uint32_t>(w) * static_cast<uint32_t>(h) * 2);
    Ui::Renderer* phys = run.gfx;
    const int32_t baseX = run.ox + win.x, baseY = run.oy + win.y;
    const bool swap = phys->getSwapBytes();
    phys->setSwapBytes(true);
    bool all = true;
    if (at) {
        const uint16_t* row = reinterpret_cast<const uint16_t*>(at) + win.skip;
        phys->startWrite();
        if (key < 0 && win.w == w) {
            phys->setAddrWindow(baseX, baseY, win.w, win.h);
            phys->pushPixels(const_cast<uint16_t*>(row), static_cast<uint32_t>(win.w) * win.h);
        } else {
            for (int32_t r = 0; r < win.h; ++r, row += w) pushRow(baseX, baseY + r, row, win.w, key);
        }
        phys->endWrite();
    } else {
        uint16_t some[128];
        for (int32_t r = 0; r < win.h && all; ++r)
            for (int32_t c = 0; c < win.w && all; c += 128) {
                const int32_t n = win.w - c < 128 ? win.w - c : 128;
                const uint32_t from = win.skip + static_cast<uint32_t>(r) * static_cast<uint32_t>(w) + static_cast<uint32_t>(c);
                all = g.read(px + from * 2, some, static_cast<uint32_t>(n) * 2);
                if (!all) break;
                phys->startWrite();
                pushRow(baseX + c, baseY + r, some, n, key);
                phys->endWrite();
            }
    }
    phys->setSwapBytes(swap);
    if (!all) return g.outside();
    run.picture.drew(win.x, win.y, win.w, win.h);
    return 0;
}

}  // namespace

CARD_CALL(blit) {
    NativeTimer t;
    return pushImage(g, a[0], a[1], a[2], a[3], static_cast<uint32_t>(a[4]), -1);
}

CARD_CALL(sprite) {
    NativeTimer t;
    return pushImage(g, a[0], a[1], a[2], a[3], static_cast<uint32_t>(a[4]), a[5] & 0xFFFF);
}

namespace {

/* A picture's rows, cut to the game's area. The panel's window is opened for
 * each lot and closed behind it: between two of them the card is read, and
 * on some boards it is on the panel's own bus. */
class AreaSink : public Vm::PictureSink {
public:
    AreaSink(int32_t x, int32_t y, int32_t w, int32_t h) : x_(x), y_(y), w_(w), h_(h) {}
    void push(const uint16_t* p, uint32_t n) override {
        run.gfx->startWrite();
        while (n && row_ < h_) {
            const int32_t room = w_ - col_;
            int32_t across = n < static_cast<uint32_t>(room) ? static_cast<int32_t>(n) : room, down = 1;
            if (!col_ && across == w_) {
                down = static_cast<int32_t>(n / static_cast<uint32_t>(w_));
                if (down > h_ - row_) down = h_ - row_;
            }
            if (x_ + col_ >= 0 && x_ + col_ + across <= run.aw && y_ + row_ >= 0 && y_ + row_ + down <= run.ah) {
                run.gfx->setAddrWindow(run.ox + x_ + col_, run.oy + y_ + row_, across, down);
                run.gfx->pushPixels(const_cast<uint16_t*>(p), static_cast<uint32_t>(across) * static_cast<uint32_t>(down));
            } else {
                for (int32_t r = 0; r < down; ++r) part(p + r * across, x_ + col_, y_ + row_ + r, across);
            }
            const uint32_t did = static_cast<uint32_t>(across) * static_cast<uint32_t>(down);
            p += did;
            n -= did;
            col_ += across;
            if (col_ == w_) { col_ = 0; row_ += down; }
        }
        run.gfx->endWrite();
    }

private:
    static void part(const uint16_t* p, int32_t x, int32_t y, int32_t n) {
        const int32_t from = x < 0 ? -x : 0, to = x + n > run.aw ? run.aw - x : n;
        if (y < 0 || y >= run.ah || from >= to) return;
        run.gfx->setAddrWindow(run.ox + x + from, run.oy + y, to - from, 1);
        run.gfx->pushPixels(const_cast<uint16_t*>(p + from), static_cast<uint32_t>(to - from));
    }
    int32_t x_, y_, w_, h_, col_ = 0, row_ = 0;
};

}  // namespace

/* A picture of the game's own, from its file to the panel. Where it cannot be
 * shown whole the place is the console's (NoPicture.h), and the game is told
 * which it was. A wasm game has no pictures of this kind. */
CARD_CALL(picture) {
    const int32_t x = a[1], y = a[2], w = a[3], h = a[4];
    if (!WasmClip::sane(x, y, w, h) || w <= 0 || h <= 0) return 0;
    NativeTimer t;
    Vm::Shown shown = Vm::Shown::NoSuch;
    if (PieceGame::BUILT && run.album) {
        const bool swap = run.gfx->getSwapBytes();
        run.gfx->setSwapBytes(true);
        AreaSink to(x, y, w, h);
        Vm::PictureShow show;
        shown = show.show(*run.album, a[0], to, w, h, static_cast<uint16_t>(a[5]));
        run.gfx->setSwapBytes(swap);
    }
    if (shown != Vm::Shown::Whole) {
        run.gfx->setViewport(run.ox, run.oy, run.aw, run.ah, false);
        NoPicture::draw(*run.gfx, run.ox + x, run.oy + y, w, h, Lang::tr("Picture not found"), Lang::lineHeight(Ui::Type::Text),
                        Lang::above(Ui::Type::Text),
                        {Ui::panel(), Ui::muted(), Ui::muted(), Ui::text()});
        run.gfx->resetViewport();
    }
    drew(x, y, w, h, 1);
    return static_cast<int32_t>(shown);
}

CARD_CALL(fill_shapes) {
    const uint32_t shapes = static_cast<uint32_t>(a[0]);
    const int32_t count = a[1];
    if (count < 0 || count > 4096) return g.outside();
    NativeTimer t;
    struct Panel {
        void run(int x, int y, int w, int h, uint16_t colour) { WasmRun::run.gfx->fillRect(WasmRun::run.ox + x, WasmRun::run.oy + y, w, h, colour); }
    } panel;
    Vm::Shape some[16];
    int32_t at = 0;
    bool all = true;
    run.gfx->startWrite();
    Vm::drawShapes(run.aw, run.ah, panel,
        [&](Vm::Shape& s) {
            if (at == count) return false;
            if (at % 16 == 0) {
                run.gfx->endWrite();   // they may come from the card
                const int32_t n = count - at < 16 ? count - at : 16;
                all = g.read(shapes + static_cast<uint32_t>(at) * sizeof(Vm::Shape), some, static_cast<uint32_t>(n) * sizeof(Vm::Shape));
                run.gfx->startWrite();
                if (!all) return false;
            }
            s = some[at++ % 16];
            return true;
        },
        [](const Vm::Shape& s, const Vm::Shape* third) {
            /* As the calls for one shape note it: a line by its ends. */
            const int32_t half = s.colour ? s.w : s.w * 7 / 10;
            switch (s.kind) {
                case Vm::SHAPE_RECT: case Vm::SHAPE_FRAME: drew(s.x, s.y, s.w, s.h, s.colour); break;
                case Vm::SHAPE_DISC: case Vm::SHAPE_RING: drew(s.x - half, s.y - half, 2 * half + 1, 2 * half + 1, s.colour); break;
                default: drew(s.x, s.y, 1, 1, s.colour); drew(s.w, s.h, 1, 1, s.colour);
            }
            if (third) drew(third->x, third->y, 1, 1, s.colour);
        });
    run.gfx->endWrite();
    return all ? 0 : g.outside();
}

CARD_CALL(text) {
    int32_t x = a[0];
    int32_t y = a[1];
    const uint32_t s = static_cast<uint32_t>(a[2]);
    int32_t len = a[3];
    int32_t font = a[4];
    int32_t fg = a[5];
    int32_t bg = a[6];
    if (len <= 0 || !WasmClip::sane(x, y)) return 0;
    NativeTimer t;
    char buf[64];
    const int32_t n = len < static_cast<int32_t>(sizeof(buf)) - 1 ? len : sizeof(buf) - 1;
    if (!g.read(s, buf, static_cast<uint32_t>(n))) return g.outside();
    buf[n] = 0;
    run.gfx->setViewport(run.ox, run.oy, run.aw, run.ah, false);
    run.gfx->setTextDatum(TL_DATUM);
    if (bg < 0) run.gfx->setTextColor(static_cast<uint16_t>(fg));
    else run.gfx->setTextColor(static_cast<uint16_t>(fg), static_cast<uint16_t>(bg), true);
    run.gfx->drawString(buf, run.ox + x, run.oy + y, font == 1 ? 1 : 2);
    run.gfx->resetViewport();
    /* Near enough: a letter is about 6 by 8 in font 1 and 8 by 16 in font 2. */
    drew(x, y, n * (font == 1 ? 6 : 8), font == 1 ? 8 : 16, bg < 0 ? 1 : fg | bg);
    return 0;
}

CARD_CALL(touch) {
    const uint32_t out = static_cast<uint32_t>(a[0]);
    const bool down = run.touch.down;
    const int32_t said[3] = {down ? 1 : 0, static_cast<int32_t>(run.cx0 + run.touch.x * run.sx) - run.ox,
                             static_cast<int32_t>(run.cy0 + run.touch.y * run.sy) - run.oy};
    if (!g.write(out, said, sizeof(said))) return g.outside();
    return down ? 1 : 0;
}

CARD_CALL(keys) {
    return static_cast<int32_t>(run.keys);
}

/* A game's line is heard at most WasmLog::APP_LINES_PER_SECOND times a
 * second; the rest are counted, and the count is said when it closes. Its
 * words are copied printable, so a line stays one line. */
CARD_CALL(log) {
    const uint32_t s = static_cast<uint32_t>(a[0]);
    int32_t len = a[1];
    if (len < 0) return 0;
    char line[sizeof(run.appLog)];
    const int32_t n = len < static_cast<int32_t>(sizeof(line)) ? len : sizeof(line);
    if (!g.read(s, line, static_cast<uint32_t>(n))) return g.outside();
    if (!run.log.admitApp(millis())) return 0;
    WasmLog::copyPrintable(run.appLog, line, static_cast<size_t>(n));
    run.appLogLen = static_cast<int16_t>(n);
    return 0;
}

CARD_CALL(mark) {
    const uint32_t s = static_cast<uint32_t>(a[0]);
    int32_t len = a[1];
    if (len < 0) return 0;
    char name[sizeof(run.nextMark)];
    const int32_t n = len < static_cast<int32_t>(sizeof(name)) - 1 ? len : sizeof(name) - 1;
    if (!g.read(s, name, static_cast<uint32_t>(n))) return g.outside();
    WasmLog::copyPrintable(run.nextMark, name, static_cast<size_t>(n));
    run.nextMark[n] = 0;
    run.markPending = true;
    return 0;
}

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

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
