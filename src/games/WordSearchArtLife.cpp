// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WordSearchArtKit.h"

/* The scenes that travel along the word: a creature or a vehicle crossing
 * from its first letter to its last, whichever of the eight ways it runs. */
namespace WordSearchArt {
namespace kit {

void swim(F& s) {
    const bool surface = s.v == WS::SWIM_SURFACE || s.v == WS::SWIM_BOAT;
    const int16_t sea = static_cast<int16_t>(s.cy + s.c / 8);
    if (surface) {
        band(s, s.y, static_cast<int16_t>(sea - s.y), SKY);
        band(s, sea, static_cast<int16_t>(s.y + s.h - sea), WATER);
    } else {
        ground(s, WATER);
        for (uint8_t i = 0; i < 2; ++i) {
            const int16_t y = static_cast<int16_t>(s.y + s.h - ((s.step * 2 + s.k * 5 + i * 11) % 24) * s.h / 24);
            s.t.drawCircle(s.x + s.w * (1 + 2 * i) / 4, y, 1, DROP);
        }
    }
    if (!s.near) return;
    const int16_t bob = static_cast<int16_t>(isin(s.step * 4) * s.c / (64 * 12));
    const int16_t X = s.X, f = s.f, c = big(s);
    if (s.v == WS::SWIM_BOAT) {
        const int16_t y = static_cast<int16_t>(sea + bob);
        const uint16_t sail = s.tint == TINTS[WS::White] ? TINTS[WS::Red] : WHITE;
        s.t.drawFastVLine(X, y - c / 2, c / 2, TINTS[WS::Brown]);
        s.t.fillTriangle(X + f, y - c / 2, X + f, y - c / 6, X + f * c / 4, y - c / 6, sail);
        s.t.fillTriangle(X - c / 3, y - c / 8, X + c / 3, y - c / 8, X + c / 4, y + c / 8, s.tint);
        s.t.fillTriangle(X - c / 3, y - c / 8, X - c / 4, y + c / 8, X + c / 4, y + c / 8, s.tint);
        return;
    }
    if (s.v == WS::SWIM_SURFACE) {
        const int16_t y = static_cast<int16_t>(sea - c / 10 + bob);
        capsule(s, X, y, static_cast<int16_t>(c / 8), static_cast<int16_t>(c / 8), s.tint);
        s.t.fillRect(X + f * c / 6 - 1, y - c / 3, 3, c / 3, s.tint);
        s.t.fillCircle(X + f * c / 6, y - c / 3, c / 9, s.tint);
        s.t.fillTriangle(X + f * (c / 6 + c / 9), y - c / 3 - 1, X + f * (c / 6 + c / 9), y - c / 3 + 2,
                         X + f * (c / 6 + c / 4), y - c / 3 + 1, FLAME);
        return;
    }
    const int16_t y = static_cast<int16_t>(s.Y + bob);
    if (s.v == WS::SWIM_SHELL) {
        s.t.fillCircle(X + f * c / 4, y, c / 12 + 1, TINTS[WS::Lime]);
        capsule(s, X, y + c / 8, static_cast<int16_t>(c / 6), 1, TINTS[WS::Lime]);
        s.t.fillCircle(X, y, c / 5, s.tint);
        s.t.drawCircle(X, y, c / 10, dim(s.tint));
        return;
    }
    capsule(s, X, y, static_cast<int16_t>(c / 8), static_cast<int16_t>(c / 7), s.tint);
    s.t.fillTriangle(X - f * c / 4, y, X - f * c / 2, y - c / 6, X - f * c / 2, y + c / 6, s.tint);
    s.t.fillCircle(X + f * c / 6, y - c / 20, 1, BLACK);
}

void fly(F& s) {
    ground(s, SKY);
    if (!s.near) return;
    const int16_t X = s.X, f = s.f, c = big(s);
    const int16_t y = static_cast<int16_t>(s.Y + isin(s.step * 3) * s.c / (64 * 8));
    if (s.v == WS::FLY_KITE) {
        s.t.drawLine(X, y + c / 4, X - f * c / 3, y + c / 3 + isin(s.step * 4) * c / (64 * 8), BLACK);
        s.t.fillTriangle(X - c / 6, y, X + c / 6, y, X, y - c / 4, s.tint);
        s.t.fillTriangle(X - c / 6, y, X + c / 6, y, X, y + c / 4, dim(s.tint));
        return;
    }
    const bool up = (s.step & 2) != 0;
    const uint16_t wing = s.v == WS::FLY_STRIPED ? CLOUD : dim(s.tint);
    const int16_t tip = static_cast<int16_t>(up ? -c / 3 : c / 4);
    s.t.fillTriangle(X - c / 8, y, X + c / 10, y, X - f * c / 20, y + tip, wing);
    capsule(s, X, y, static_cast<int16_t>(c / 8), static_cast<int16_t>(c / 8), s.tint);
    if (s.v == WS::FLY_STRIPED) {
        s.t.drawFastVLine(X - c / 10, y - c / 8, c / 4, BLACK);
        s.t.drawFastVLine(X + c / 20, y - c / 8, c / 4, BLACK);
        s.t.fillCircle(X + f * c / 4, y, c / 12 + 1, BLACK);
        return;
    }
    const int16_t hy = static_cast<int16_t>(y - c / 12);
    s.t.fillCircle(X + f * c / 6, hy, c / 10, s.tint);
    s.t.fillTriangle(X + f * c / 4, hy - 1, X + f * c / 4, hy + 2, X + f * (c / 4 + c / 8), hy + 1, FLAME);
    s.t.drawPixel(X + f * c / 5, hy - 1, s.tint == TINTS[WS::Black] ? WHITE : BLACK);
}


void trot(F& s) {
    const int16_t g = meadow(s);
    if (!s.near) return;
    const int16_t X = s.X, f = s.f, c = big(s);
    const int16_t y = static_cast<int16_t>(g - c / 4 - ((s.step & 2) ? 1 : 0));
    const int16_t lean = static_cast<int16_t>((s.step & 2) ? c / 16 : -c / 16);
    const uint16_t leg = dim(s.tint);
    for (int8_t side = -1; side <= 1; side += 2) {
        const int16_t lx = static_cast<int16_t>(X + side * c / 8);
        s.t.drawLine(lx, y, lx + lean, g, leg);
        s.t.drawLine(lx + 1, y, lx + 1 - lean, g, leg);
    }
    s.t.drawLine(X - f * c / 4, y - 1, X - f * (c / 4 + c / 8), y - c / 6, leg);
    capsule(s, X, y, static_cast<int16_t>(c / 7), static_cast<int16_t>(c / 8), s.tint);
    const int16_t hx = static_cast<int16_t>(X + f * c / 4), hy = static_cast<int16_t>(y - c / 8);
    s.t.fillTriangle(hx - c / 12, hy - c / 12, hx, hy - c / 5, hx + c / 12, hy - c / 12, s.tint);
    s.t.fillCircle(hx, hy, c / 9, s.tint);
    s.t.drawPixel(hx + f * c / 20, hy - 1, s.tint == TINTS[WS::Black] ? WHITE : BLACK);
    if (s.v == WS::TROT_STRIPES) {
        for (int8_t i = -1; i <= 1; ++i) s.t.drawFastVLine(X + i * c / 10, y - c / 8, c / 6, BLACK);
    } else if (s.v == WS::TROT_SPOTS) {
        s.t.fillCircle(X - c / 12, y - 1, c / 20 + 1, BLACK);
        s.t.fillCircle(X + c / 10, y + 1, c / 24 + 1, BLACK);
    }
}

void hop(F& s) {
    const int16_t g = meadow(s);
    if (!s.near) return;
    const int16_t phase = static_cast<int16_t>(((s.P % 500) + 500) % 500);
    const int16_t lift = static_cast<int16_t>(isin(phase * 16 / 500) * s.c / (64 * 3));
    const int16_t r = static_cast<int16_t>(s.c / 5 + 1);
    const int16_t y = static_cast<int16_t>(g - r - lift);
    if (s.v == WS::HOP_EARS) {
        s.t.fillRoundRect(s.X - r / 2 - 1, y - r - s.c / 4, 3, s.c / 3, 1, s.tint);
        s.t.fillRoundRect(s.X + r / 2 - 1, y - r - s.c / 4, 3, s.c / 3, 1, s.tint);
    }
    s.t.fillCircle(s.X, y, r, s.tint);
    if (s.v == WS::HOP_ROUND) {
        for (int8_t side = -1; side <= 1; side += 2) {
            s.t.fillCircle(s.X + side * r / 2, y - r, 2, WHITE);
            s.t.drawPixel(s.X + side * r / 2, y - r, BLACK);
        }
    } else {
        s.t.drawPixel(s.X + s.f * r / 2, y - 1, BLACK);
    }
}

void slither(F& s) {
    meadow(s);
    const int16_t pitch = s.path.sx != 0 ? (s.path.sx < 0 ? -s.path.sx : s.path.sx)
                                         : (s.path.sy < 0 ? -s.path.sy : s.path.sy);
    if (pitch == 0) return;
    for (int8_t seg = 5; seg >= 0; --seg) {
        const int32_t p = s.P - seg * 180;
        if (p - 1000 * s.k > 1300 || 1000 * s.k - p > 1300) continue;
        const int16_t wig = static_cast<int16_t>(isin(static_cast<int>(p / 60 + s.step * 2)) * (s.c / 7) / 64);
        const int16_t x = static_cast<int16_t>(s.path.x0 + s.path.sx * p / 1000 - s.path.sy * wig / pitch);
        const int16_t y = static_cast<int16_t>(s.path.y0 + s.path.sy * p / 1000 + s.path.sx * wig / pitch);
        s.t.fillCircle(x, y, seg == 0 ? s.c / 6 + 1 : s.c / 8 + 1, seg & 1 ? dim(s.tint) : s.tint);
        if (seg == 0) s.t.drawPixel(x, y - 1, BLACK);
    }
}


void drive(F& s) {
    const int16_t road = static_cast<int16_t>(s.y + s.h * 3 / 5);
    band(s, s.y, static_cast<int16_t>(road - s.y), SKY);
    band(s, road, static_cast<int16_t>(s.y + s.h - road), ROAD);
    const int16_t gap = static_cast<int16_t>(s.c / 2);
    const int16_t off = static_cast<int16_t>(((-s.step * 3 * s.f) % gap + gap) % gap);
    const int16_t mid = static_cast<int16_t>(road + (s.y + s.h - road) / 2);
    for (int16_t x = static_cast<int16_t>(s.x - gap + off); x < s.x + s.w; x += gap) {
        s.t.drawFastHLine(x, mid, s.c / 5, WHITE);
    }
    if (!s.near) return;
    const int16_t X = s.X, c = static_cast<int16_t>(s.c * 6 / 5), f = s.f;
    const int16_t base = static_cast<int16_t>(road + c / 8);
    s.t.fillRoundRect(X - c / 3, base - c / 4, 2 * c / 3, c / 6 + 2, 2, s.tint);
    const int16_t cab = static_cast<int16_t>(f > 0 ? X : X - c / 5);
    s.t.fillRect(cab, base - c / 4 - c / 8, c / 5, c / 8 + 1, s.tint);
    s.t.fillRect(cab + 2, base - c / 4 - c / 8 + 2, c / 5 - 4, c / 8 - 3, SKY);
    s.t.fillCircle(X - c / 5, base - c / 12, c / 12 + 1, BLACK);
    s.t.fillCircle(X + c / 5, base - c / 12, c / 12 + 1, BLACK);
}

void launch(F& s) {
    ground(s, NIGHT);
    nightDots(s);
    const int16_t c = s.c, x = s.cx;
    const int16_t from = static_cast<int16_t>(s.y + s.h + c / 3), to = static_cast<int16_t>(s.y - c / 2);
    const int16_t y = static_cast<int16_t>(from - (from - to) * s.lk / 1000 * s.lk / 1000);
    s.t.fillTriangle(x - c / 12, y + c / 5, x + c / 12, y + c / 5, x, y + c / 5 + ((s.step & 1) ? c / 4 : c / 6), FLAME);
    s.t.fillTriangle(x - c / 10, y + c / 5, x - c / 5, y + c / 5, x - c / 10, y, TINTS[WS::Red]);
    s.t.fillTriangle(x + c / 10, y + c / 5, x + c / 5, y + c / 5, x + c / 10, y, TINTS[WS::Red]);
    s.t.fillRoundRect(x - c / 10, y - c / 5, c / 5 + 1, 2 * c / 5, 2, s.tint);
    s.t.fillTriangle(x - c / 10, y - c / 5, x + c / 10, y - c / 5, x, y - c / 5 - c / 6, TINTS[WS::Red]);
    s.t.fillCircle(x, y - c / 12, c / 20 + 1, SKY);
}

}  // namespace kit
}  // namespace WordSearchArt
