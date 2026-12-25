// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* env:qemu's panel: the ILI9341 the 2.8-inch board has, as a model that
 * draws into Espressif QEMU's virtual RGB panel.
 *
 * QEMU models no SPI display. What it has is `esp_rgb`
 * (hw/display/esp_rgb.c in the pinned release, tools/esp32_qemu.py): seven
 * 32-bit registers at 0x21000000 and 1.92 MB of RAM at 0x20000000 that the
 * firmware may write. When its update bit is set, QEMU copies a rectangle
 * of pixels from a guest address into the window it shows and screendump
 * writes -- on its own refresh, which the firmware never waits for.
 *
 * TFT_eSPI does all the drawing, exactly as on the board: its fonts, its
 * shapes, its rotations. Only its last step is different. On a board its
 * write macros put bytes in the SPI controller's registers; here
 * tft_setup.h (this folder) points them at this model instead, and the
 * model does what the panel's controller would do with those bytes:
 * CASET and PASET set the window, RAMWR writes pixels into it, MADCTL turns
 * it. Every other command -- the init sequence, sleep, inversion -- is
 * taken and changes nothing, because an ideal panel shows what it is sent.
 *
 * Two pictures are kept. `glass` is the panel's own memory, 240 columns by
 * 320 rows, as an ILI9341 holds it. `view` is the same picture turned the
 * way the last rotation (0..3) set it, so the window and every screendump
 * are upright whichever way the console is turned, as a person holding it
 * would see it. Rotations 4..7, TFT_eSPI's mirrored ones for bottom-up
 * bitmaps, write through `glass` and land in `view` where the panel would
 * show them.
 *
 * Nothing here is compiled into any image but env:qemu's: only that
 * environment puts this folder on the include path, and
 * tools/check_platforms.py --elf fails on a product image that carries a
 * GumeQemu symbol. */

#include <stdint.h>

namespace GumeQemu {

// esp_rgb, as the pinned QEMU maps it on the esp32 machine.
constexpr uintptr_t RGB_REGS = 0x21000000u;
constexpr uintptr_t RGB_VRAM = 0x20000000u;
constexpr uint32_t RGB_WIN_SIZE = 0x04;
constexpr uint32_t RGB_UPDATE_FROM = 0x08;
constexpr uint32_t RGB_UPDATE_TO = 0x0c;
constexpr uint32_t RGB_UPDATE_CONTENT = 0x10;
constexpr uint32_t RGB_UPDATE_STATUS = 0x14;
constexpr uint32_t RGB_BPP_VALUE = 0x18;

// The glass, as the board's TFT_eSPI flags describe it (240x320, portrait).
constexpr uint16_t GLASS_W = TFT_WIDTH;
constexpr uint16_t GLASS_H = TFT_HEIGHT;
constexpr uint32_t GLASS_BYTES = uint32_t(GLASS_W) * GLASS_H * 2u;
// The view sits after the glass, on a 256 KB boundary.
constexpr uintptr_t VIEW_ADDR = RGB_VRAM + 0x40000u;
static_assert(GLASS_BYTES <= 0x40000u, "the glass overlaps the view");
static_assert(0x40000u + GLASS_BYTES <= 800u * 600u * 4u, "the view is past esp_rgb's memory");

// The ILI9341 commands this model acts on.
constexpr uint8_t CMD_CASET = 0x2A;
constexpr uint8_t CMD_PASET = 0x2B;
constexpr uint8_t CMD_RAMWR = 0x2C;
constexpr uint8_t CMD_MADCTL = 0x36;
constexpr uint8_t CMD_RAMWRC = 0x3C;
constexpr uint8_t MAD_MY = 0x80;
constexpr uint8_t MAD_MX = 0x40;
constexpr uint8_t MAD_MV = 0x20;
constexpr uint8_t MAD_TURN = MAD_MY | MAD_MX | MAD_MV;

struct Panel {
    bool command = false;    // the D/C line: true while a command byte goes
    uint8_t cmd = 0;
    uint8_t params[4] = {};
    uint8_t nparams = 0;
    uint16_t xs = 0, xe = 0, ys = 0, ye = 0;  // the window
    uint16_t x = 0, y = 0;                    // where the next pixel goes
    bool hiPending = false;
    uint8_t hi = 0;
    uint8_t last = 0;        // the last byte, for the WR strobe's repeats
    uint8_t mad = 0;         // MADCTL as last written
    uint8_t viewMad = 0xFF;  // MADCTL of the last rotation 0..3: the view's
    bool dirty = false;
};

inline Panel panel;

inline volatile uint32_t& reg(uint32_t offset) {
    return *reinterpret_cast<volatile uint32_t*>(RGB_REGS + offset);
}
inline uint16_t* glass() { return reinterpret_cast<uint16_t*>(RGB_VRAM); }
inline uint16_t* view() { return reinterpret_cast<uint16_t*>(VIEW_ADDR); }

inline bool viewTurned() { return (panel.viewMad & MAD_MV) != 0; }
inline uint16_t viewW() { return viewTurned() ? GLASS_H : GLASS_W; }
inline uint16_t viewH() { return viewTurned() ? GLASS_W : GLASS_H; }

/* Which of TFT_eSPI's rotations 0..3 the view is in, or -1 before the first.
 * ILI9341_Rotation.h: 0 = MX, 1 = MV, 2 = MY, 3 = MX|MY|MV. */
inline int viewRotation() {
    switch (panel.viewMad & MAD_TURN) {
        case MAD_MX: return 0;
        case MAD_MV: return 1;
        case MAD_MY: return 2;
        case MAD_TURN: return 3;
        default: return -1;
    }
}

/* A logical address under MADCTL `mad` to the glass: exchange first, then
 * mirror the glass's own axes. Self-consistent for all eight rotations:
 * 1 is 0 turned a quarter, and 2 and 3 are 0 and 1 turned a half. */
inline void toGlass(uint8_t mad, uint16_t c, uint16_t p, uint16_t& gc, uint16_t& gr) {
    gc = (mad & MAD_MV) ? p : c;
    gr = (mad & MAD_MV) ? c : p;
    if (mad & MAD_MX) gc = static_cast<uint16_t>(GLASS_W - 1 - gc);
    if (mad & MAD_MY) gr = static_cast<uint16_t>(GLASS_H - 1 - gr);
}

// The inverse: a glass address to the view's logical one.
inline void fromGlass(uint8_t mad, uint16_t gc, uint16_t gr, uint16_t& c, uint16_t& p) {
    if (mad & MAD_MX) gc = static_cast<uint16_t>(GLASS_W - 1 - gc);
    if (mad & MAD_MY) gr = static_cast<uint16_t>(GLASS_H - 1 - gr);
    c = (mad & MAD_MV) ? gr : gc;
    p = (mad & MAD_MV) ? gc : gr;
}

/* Tell esp_rgb where the view is and how big. Each write to the size or
 * the depth makes QEMU build its window again, so both go only when the
 * view turns. */
inline void sizeView() {
    reg(RGB_BPP_VALUE) = 16;
    reg(RGB_WIN_SIZE) = (uint32_t(viewW()) << 16) | viewH();
}

// Redraw the view from the glass: a turn shows what the glass already holds.
inline void rebuildView() {
    uint16_t* g = glass();
    uint16_t* v = view();
    const uint16_t w = viewW();
    for (uint16_t gr = 0; gr < GLASS_H; ++gr) {
        for (uint16_t gc = 0; gc < GLASS_W; ++gc) {
            uint16_t c, p;
            fromGlass(panel.viewMad, gc, gr, c, p);
            v[uint32_t(p) * w + c] = g[uint32_t(gr) * GLASS_W + gc];
        }
    }
}

inline void madctl(uint8_t value) {
    panel.mad = value;
    const uint8_t turn = value & MAD_TURN;
    /* 0..3 set the view; 4..7 (MX|MY, MV|MX, none, MY|MV) are only ever
     * a moment's drawing in another frame, and leave it. */
    const bool upright = turn == MAD_MX || turn == MAD_MV || turn == MAD_MY ||
                         turn == MAD_TURN;
    if (!upright || turn == (panel.viewMad & MAD_TURN)) return;
    const bool resized = panel.viewMad == 0xFF ||
                         ((panel.viewMad ^ value) & MAD_MV) != 0;
    panel.viewMad = turn;
    if (resized) sizeView();
    rebuildView();
    panel.dirty = true;
}

inline void put(uint16_t colour) {
    if (panel.x <= panel.xe && panel.y <= panel.ye) {
        uint16_t gc, gr;
        toGlass(panel.mad, panel.x, panel.y, gc, gr);
        if (gc < GLASS_W && gr < GLASS_H) {
            glass()[uint32_t(gr) * GLASS_W + gc] = colour;
            uint16_t c, p;
            if ((panel.mad & MAD_TURN) == panel.viewMad) {
                c = panel.x;
                p = panel.y;
            } else {
                fromGlass(panel.viewMad, gc, gr, c, p);
            }
            view()[uint32_t(p) * viewW() + c] = colour;
            panel.dirty = true;
        }
    }
    if (++panel.x > panel.xe) {
        panel.x = panel.xs;
        ++panel.y;  // past ye it stays out of the window, as the panel's does
    }
}

inline void byte(uint8_t b) {
    panel.last = b;
    if (panel.command) {
        panel.cmd = b;
        panel.nparams = 0;
        panel.hiPending = false;
        if (b == CMD_RAMWR) {
            panel.x = panel.xs;
            panel.y = panel.ys;
        }
        return;
    }
    switch (panel.cmd) {
        case CMD_CASET:
        case CMD_PASET:
            if (panel.nparams < 4) panel.params[panel.nparams++] = b;
            if (panel.nparams == 4) {
                const uint16_t s = uint16_t(panel.params[0] << 8 | panel.params[1]);
                const uint16_t e = uint16_t(panel.params[2] << 8 | panel.params[3]);
                if (panel.cmd == CMD_CASET) { panel.xs = s; panel.xe = e; }
                else { panel.ys = s; panel.ye = e; }
            }
            break;
        case CMD_MADCTL:
            if (panel.nparams++ == 0) madctl(b);
            break;
        case CMD_RAMWR:
        case CMD_RAMWRC:
            if (!panel.hiPending) {
                panel.hi = b;
                panel.hiPending = true;
            } else {
                panel.hiPending = false;
                put(uint16_t(panel.hi << 8 | b));
            }
            break;
        default:
            break;  // the init sequence, sleep, inversion: nothing to show
    }
}

// Sent most significant byte first, as the controller takes a pixel.
inline void word16(uint16_t v) {
    byte(uint8_t(v >> 8));
    byte(uint8_t(v));
}

/* The chip select going high ends a run of writes: ask QEMU to copy the
 * view at its next refresh. It clears the bit when it has, and the firmware
 * never waits for it -- with no window open QEMU may not refresh until a
 * screendump asks. */
inline void flush() {
    if (!panel.dirty || panel.viewMad == 0xFF) return;
    panel.dirty = false;
    reg(RGB_UPDATE_FROM) = 0;
    reg(RGB_UPDATE_TO) = (uint32_t(viewW()) << 16) | viewH();
    reg(RGB_UPDATE_CONTENT) = uint32_t(VIEW_ADDR);
    reg(RGB_UPDATE_STATUS) = 1;
}

}  // namespace GumeQemu
