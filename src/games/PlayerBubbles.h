// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include <initializer_list>

#include "ui/RingColour.h"

/* The player picker's bubbles: where each one stands and what colour it is.
 * Pure C++; test/host/player_bubbles_test.cpp runs exactly this in every theme
 * and on every panel. ProfileApp presses it and ProfileDraw.cpp draws it.
 *
 * THERE ARE SIX PLACES, always: five players at most and Guest, and while
 * there are fewer than five, Add Player in the next one.
 *
 * NOTHING TOUCHES A BUBBLE. The d-pad's selector stops on a fill and an
 * outline of one rectangle, and a rounded rectangle whose radius is half its
 * side is a circle, so a bubble is a stop like any button and its ring is
 * round. Two things follow. The selector takes a control that holds the middle
 * of another for the panel under it, so a pencil's middle is outside the
 * square its bubble stands in, or the bubble could not be reached with keys.
 * And taking the ring off paints the bubble's edge back plain, so a pencil or
 * an administrator's sign over that edge would be left with a bite in it. */
namespace PlayerBubbles {

constexpr uint8_t PLACES = 6;
/* The grid is between the heading and the row Done is on. */
constexpr int16_t GRID_TOP = 57;
constexpr int16_t FOOT_H = 34;
constexpr int16_t SIDE = 6;
constexpr int16_t NAME_H = 16;      // Ui::Type::Text
constexpr int16_t ABOVE = 6;        // room over a bubble for the ring of the one in use
constexpr int16_t NAME_GAP = 7;     // and under it
constexpr int16_t RING = 3;         // from the edge of the bubble in use to its ring
constexpr int16_t RING_W = 2;
constexpr int16_t MOST_R = 52;
constexpr int16_t FINGER = 28;      // how far round its middle a pencil is pressed from
constexpr int16_t STOP_AIR = 4;     // from a pencil to the edge of its stop: the ring's rows and one
constexpr int16_t STOP_CORNER = 6;

struct Box {
    int16_t x, y, w, h;
};

struct Place {
    int16_t cx, cy, r;      // the bubble
    int16_t px, py, pr;     // its pencil, and how far the d-pad's stop reaches round it
    int16_t lx, ly, lr;     // the administrator's sign; both signs reach lr from their middle
    int16_t nameY;          // the top of the name
    Box cell;               // the bubble and its name: what a press may land on
};

constexpr int16_t i16(int v) { return static_cast<int16_t>(v); }

/* `inUse` is the player the console is with: a little bigger, with a ring two
 * rows wide at r + RING, and a pencil and the administrator's sign stand clear of that. */
inline Place place(uint8_t i, int16_t w, int16_t h, bool inUse = false) {
    const int cols = h > w ? 2 : 3;
    const int rows = PLACES / cols;
    const int cellW = (w - 2 * SIDE) / cols;
    const int cellH = (h - FOOT_H - GRID_TOP) / rows;
    int r = (cellH - ABOVE - NAME_GAP - NAME_H - 3) / 2;
    const int byWidth = cellW / 4;    // a bubble and its pencil, in a narrow column
    if (r > byWidth) r = byWidth;
    if (r > MOST_R) r = MOST_R;
    Place p;
    p.cx = i16(SIDE + cellW * (i % cols) + cellW / 2);
    p.cy = i16(GRID_TOP + cellH * (i / cols) + ABOVE + r);
    p.nameY = i16(p.cy + r + NAME_GAP);
    p.cell = Box{i16(p.cx - cellW / 2 + 1), i16(p.cy - r - ABOVE + 1), i16(cellW - 2),
                 i16(ABOVE + 2 * r + NAME_GAP + NAME_H)};
    p.r = i16(inUse ? r + 1 + r / 30 : r);
    p.lr = i16(r / 3 < 7 ? 7 : r / 3 > 12 ? 12 : r / 3);
    p.pr = i16(p.lr + STOP_AIR);
    const int clear = p.r + (inUse ? RING + RING_W : 0) + 2;
    /* The stop is square, so all of it stands beside the bubble. */
    p.px = i16(p.cx + clear + p.pr);
    p.py = i16(p.cy + (clear + p.pr) * 39 / 100);
    const int ld = clear + p.lr;
    p.lx = i16(p.cx - ld * 90 / 100);
    p.ly = i16(p.cy - ld * 43 / 100);
    return p;
}

/* What the tour puts its ring round: a bubble, the ring of the one in use, the
 * administrator's sign and the pencil. Not the name: its card needs those rows. */
inline Box ringed(const Place& p) {
    const int reach = p.r + RING + RING_W;
    return Box{p.cell.x, i16(p.cy - reach), p.cell.w, i16(2 * reach - 1)};
}

/* The OK of the note about Guest's scores. */
inline Box noteOk(int16_t w, int16_t h) { return Box{i16(w / 2 - 50), i16(h - 44), 100, 32}; }

enum class Hit : uint8_t { None, Bubble, Pencil };

/* A pencil is smaller than a finger, so it is pressed from FINGER round it --
 * but never from inside the bubble, which is the bigger thing and the one a
 * player means, nor from the lower half of the name, nor past the bubble's own
 * column, where the next bubble is. */
inline Hit hit(const Place& p, bool pencil, int16_t x, int16_t y) {
    const auto within = [&](int cx, int cy, int r) {
        const int32_t dx = x - cx, dy = y - cy;
        return dx * dx + dy * dy <= static_cast<int32_t>(r) * r;
    };
    const Box& c = p.cell;
    const bool column = x >= c.x && x < c.x + c.w;
    if (pencil && column && y < p.nameY + NAME_H / 2 && within(p.px, p.py, FINGER) &&
        !within(p.cx, p.cy, p.r)) {
        return Hit::Pencil;
    }
    return column && y >= c.y && y < c.y + c.h ? Hit::Bubble : Hit::None;
}

/* ---- colour -------------------------------------------------------------- */

/* A player's colour goes with their place, so nothing is stored for it. It is
 * never the only thing that tells two players apart: the letter and the name
 * are there as well. Blue, orange, green, purple, pink. */
constexpr uint16_t HUES[PLACES - 1] = {0x43DD, 0xE343, 0x1CAB, 0x9ABA, 0xD1AD};

constexpr float LETTER = 4.5f;

struct Tones {
    uint16_t fill, ink;
};

/* `hue` a sixteenth at a time towards `to`. */
inline uint16_t towards(uint16_t hue, uint16_t to, int k) {
    const auto ch = [&](int shift, int mask) {
        const int a = (hue >> shift) & mask, b = (to >> shift) & mask;
        return static_cast<uint16_t>(a + (b - a) * k / 16) << shift;
    };
    return static_cast<uint16_t>(ch(11, 0x1F) | ch(5, 0x3F) | ch(0, 0x1F));
}

/* The shade of `hue` nearest it that is seen on `ground` (3:1) and carries a
 * white letter (4.5:1). On a ground of middling lightness there may be none:
 * then the nearest that is seen, under black or white, whichever reads better
 * -- and one of the two always reaches 4.5:1. */
inline Tones tones(uint16_t hue, uint16_t ground) {
    using RingColour::contrast;
    Tones seen{hue, 0xFFFF};
    bool any = false;
    for (int k = 0; k <= 16; ++k) {
        for (const uint16_t to : {uint16_t{0xFFFF}, uint16_t{0x0000}}) {
            const uint16_t c = towards(hue, to, k);
            if (contrast(c, ground) < RingColour::FLOOR) continue;
            if (contrast(c, 0xFFFF) >= LETTER) return Tones{c, 0xFFFF};
            if (!any) seen.fill = c;
            any = true;
        }
    }
    if (contrast(seen.fill, 0x0000) > contrast(seen.fill, 0xFFFF)) seen.ink = 0x0000;
    return seen;
}

}  // namespace PlayerBubbles
