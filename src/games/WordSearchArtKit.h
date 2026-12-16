// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What every Word Search scene shares: the art's fixed colours, the frame a
 * scene is drawing (F), and the small shapes they are made of. Private to
 * WordSearchArt.cpp and WordSearchArtLife.cpp, which are one drawing split
 * in two by the modularity rule: the travellers -- what swims, flies, walks,
 * hops, slithers, drives or launches -- in the second, the rest in the first. */

#include <stdint.h>

#include "WordSearchArt.h"

namespace WordSearchArt {
namespace kit {
namespace WS = WordSearch;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

/* The art's own colours. A subject keeps its colour in every theme, as the
 * launcher icons do; the ground of a scene with no sky or water of its own is
 * the theme's found colour, so the word still reads as found while it plays. */
constexpr uint16_t TINTS[WS::TINT_COUNT] = {
    rgb(150, 150, 155), rgb(140, 90, 50),  rgb(240, 140, 40), rgb(240, 150, 180),
    rgb(245, 245, 245), rgb(30, 30, 30),   rgb(250, 215, 40), rgb(220, 50, 50),
    rgb(40, 150, 60),   rgb(140, 70, 180), rgb(50, 110, 220), rgb(210, 180, 130),
    rgb(230, 180, 30),  rgb(150, 210, 60),
};
constexpr uint16_t WATER = rgb(40, 120, 210);
constexpr uint16_t SKY = rgb(130, 190, 240);
constexpr uint16_t NIGHT = rgb(20, 30, 70);
constexpr uint16_t RAIN_SKY = rgb(110, 130, 160);
constexpr uint16_t STORM_SKY = rgb(60, 70, 95);
constexpr uint16_t SNOW_SKY = rgb(70, 95, 140);
constexpr uint16_t WEB_SKY = rgb(40, 90, 110);
constexpr uint16_t CLOUD = rgb(220, 225, 235);
constexpr uint16_t WHITE = rgb(250, 250, 250);
constexpr uint16_t BLACK = rgb(20, 20, 20);
constexpr uint16_t DROP = rgb(180, 220, 255);
constexpr uint16_t ROAD = rgb(70, 70, 75);
constexpr uint16_t SOIL = rgb(120, 80, 50);
constexpr uint16_t STEM = rgb(50, 160, 60);
constexpr uint16_t FLAME = rgb(250, 140, 30);
constexpr uint16_t GLOW = rgb(255, 230, 90);
constexpr uint16_t MOONLIGHT = rgb(250, 240, 170);

/* Half the brightness: a shade of the same colour, for a wing or a fold. */
constexpr uint16_t dim(uint16_t c) { return static_cast<uint16_t>((c >> 1) & 0x7BEF); }

/* sin over a 32-step turn, scaled to 64. */
constexpr int8_t SIN16[16] = {0, 12, 24, 36, 45, 53, 59, 63, 64, 63, 59, 53, 45, 36, 24, 12};
inline int16_t isin(int a) { a &= 31; return a & 16 ? -SIN16[a & 15] : SIN16[a & 15]; }
inline int16_t icos(int a) { return isin(a + 8); }

inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Everything a scene needs about the frame it is drawing. */
struct F {
    Ui::Renderer& t;
    int16_t x, y, w, h;     // the cell
    int16_t cx, cy, c;      // its middle and its size
    uint8_t k, n, step;
    int16_t q;              // the whole play, 0..1000
    int16_t lk;             // this letter's own part of it, 0..1000, later letters later
    int8_t f;               // +1 if the word reads rightwards (or straight up or down), -1 leftwards
    uint16_t tint;
    uint8_t v;
    int16_t X, Y;           // where a traveller is, crossing the word from end to end
    bool near;              // whether it is anywhere near this cell
    int32_t P;              // the traveller, in thousandths of a letter from the first
    const Path& path;
};

/* A traveller -- a fish, a bird, an animal -- is drawn larger than the
 * cell's own unit, so that it fills a letter as it passes through. */
inline int16_t big(const F& s) { return static_cast<int16_t>(s.c * 7 / 5); }

inline void ground(F& s, uint16_t c) { s.t.fillRect(s.x, s.y, s.w, s.h, c); }
inline void band(F& s, int16_t y, int16_t h, uint16_t c) { s.t.fillRect(s.x, y, s.w, h, c); }

/* A horizontal capsule: an oval good enough for a body. */
inline void capsule(F& s, int16_t x, int16_t y, int16_t half, int16_t r, uint16_t c) {
    s.t.fillCircle(x - half, y, r, c);
    s.t.fillCircle(x + half, y, r, c);
    s.t.fillRect(x - half, y - r, 2 * half + 1, 2 * r + 1, c);
}

inline void sparkle(F& s, int16_t x, int16_t y, int16_t len, uint16_t c) {
    if (len < 1) return;
    s.t.drawFastHLine(x - len, y, 2 * len + 1, c);
    s.t.drawFastVLine(x, y - len, 2 * len + 1, c);
    const int16_t d = static_cast<int16_t>(len / 2);
    s.t.drawLine(x - d, y - d, x + d, y + d, c);
    s.t.drawLine(x - d, y + d, x + d, y - d, c);
}

/* A light passing along the word: how bright it is over this letter. */
inline int16_t shineOver(F& s) {
    const int32_t b = -600 + static_cast<int32_t>(s.q) * (1000 * s.n + 200) / 1000;
    const int32_t off = b - 1000 * s.k;
    return static_cast<int16_t>(clamp(1000 - (off < 0 ? -off : off) * 2, 0, 1000));
}

inline void shine(F& s) {
    sparkle(s, s.cx, s.cy, static_cast<int16_t>(s.c * 4 / 10 * shineOver(s) / 1000), Ui::onFill(Ui::success()));
}

inline void puff(F& s, int16_t x, int16_t y, uint16_t c) {
    const int16_t r = static_cast<int16_t>(s.c / 6);
    s.t.fillCircle(x - s.c / 5, y + 2, r, c);
    s.t.fillCircle(x + s.c / 5, y + 2, r, c);
    s.t.fillCircle(x, y - 2, static_cast<int16_t>(s.c / 4), c);
    s.t.fillRect(x - s.c / 5, y + 2, 2 * s.c / 5, r + 1, c);
}

inline void star(F& s, int16_t x, int16_t y, int16_t r, uint16_t c) {
    if (r < 1) return;
    const int16_t a = static_cast<int16_t>(r * 87 / 100);
    s.t.fillTriangle(x, y - r, x - a, y + r / 2, x + a, y + r / 2, c);
    s.t.fillTriangle(x, y + r, x - a, y - r / 2, x + a, y - r / 2, c);
}

inline void nightDots(F& s) {
    if (((s.step >> 1) + s.k) & 1) s.t.drawPixel(s.x + s.w / 5, s.y + s.h / 4, WHITE);
    else s.t.drawPixel(s.x + s.w * 3 / 4, s.y + s.h * 2 / 3, WHITE);
}

inline int16_t meadow(F& s) {
    ground(s, Ui::success());
    const int16_t g = static_cast<int16_t>(s.y + s.h * 3 / 4);
    band(s, g, static_cast<int16_t>(s.y + s.h - g), dim(Ui::success()));
    return g;
}

/* The travellers, in WordSearchArtLife.cpp. */
void swim(F& s);
void fly(F& s);
void trot(F& s);
void hop(F& s);
void slither(F& s);
void drive(F& s);
void launch(F& s);

}  // namespace kit
}  // namespace WordSearchArt
