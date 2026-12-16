// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WordSearchArtKit.h"

namespace WordSearchArt {
namespace kit {

void waves(F& s) {
    const int16_t level = static_cast<int16_t>(s.y + s.h * 45 / 100 + isin(s.step * 2 + s.k * 8) * s.h / (64 * 10));
    band(s, s.y, static_cast<int16_t>(level - s.y), SKY);
    band(s, level, static_cast<int16_t>(s.y + s.h - level), WATER);
    if (s.tint != TINTS[WS::Blue]) band(s, static_cast<int16_t>(s.y + s.h * 4 / 5), s.h, s.tint);
    const int16_t gap = static_cast<int16_t>(s.c / 2);
    const int16_t r = static_cast<int16_t>(s.c / 10 + 1);
    const int16_t off = static_cast<int16_t>(((s.step * 3 * s.f) % gap + gap) % gap);
    for (int16_t x = static_cast<int16_t>(s.x - gap + off); x < s.x + s.w + gap; x += gap) {
        s.t.fillCircle(x, level, r, WHITE);
    }
    s.t.fillRect(s.x, level + 1, s.w, r + 1, WATER);
}

void rain(F& s) {
    ground(s, s.v ? STORM_SKY : RAIN_SKY);
    for (uint8_t i = 0; i < 3; ++i) {
        const int16_t x = static_cast<int16_t>(s.x + s.w * (1 + 2 * i) / 6);
        const int16_t y = static_cast<int16_t>(s.y + s.c / 3 + ((s.step * 3 + i * 7 + s.k * 5) % 12) * (s.h - s.c / 3) / 12);
        s.t.drawFastVLine(x, y, s.c / 6 + 1, DROP);
    }
    if (s.v && ((s.step / 4 + s.k) % s.n) == 0 && (s.step & 2)) {
        const int16_t a = static_cast<int16_t>(s.c / 8);
        s.t.drawLine(s.cx + a, s.y + s.c / 3, s.cx - a, s.cy, GLOW);
        s.t.drawLine(s.cx - a, s.cy, s.cx + a, s.cy, GLOW);
        s.t.drawLine(s.cx + a, s.cy, s.cx - a, s.y + s.h - 1, GLOW);
    }
    puff(s, s.cx, static_cast<int16_t>(s.y + s.c / 6), s.v ? rgb(150, 155, 170) : CLOUD);
}

void snow(F& s) {
    ground(s, SNOW_SKY);
    const int16_t drift = static_cast<int16_t>(s.h * s.q / 4000);
    band(s, static_cast<int16_t>(s.y + s.h - drift), drift, WHITE);
    for (uint8_t i = 0; i < 4; ++i) {
        const int16_t x = static_cast<int16_t>(s.x + s.w * (1 + 2 * i) / 8 + isin(s.step * 2 + i * 8) * s.c / (64 * 8));
        const int16_t y = static_cast<int16_t>(s.y + ((s.step * 2 + i * 9 + s.k * 4) % 24) * s.h / 24);
        s.t.drawFastHLine(x - 1, y, 3, WHITE);
        s.t.drawFastVLine(x, y - 1, 3, WHITE);
    }
}

void sun(F& s) {
    ground(s, SKY);
    if (!s.near) return;
    const int16_t r = static_cast<int16_t>(s.c * 3 / 10);
    const int16_t y = static_cast<int16_t>(s.Y - isin(s.q * 16 / 1000) * s.c / (64 * 6));
    for (uint8_t j = 0; j < 8; ++j) {
        const int a = s.step + j * 4;
        s.t.drawLine(s.X + icos(a) * (r + 2) / 64, y + isin(a) * (r + 2) / 64,
                     s.X + icos(a) * (r + s.c / 6) / 64, y + isin(a) * (r + s.c / 6) / 64, s.tint);
    }
    s.t.fillCircle(s.X, y, r, s.tint);
}

void twinkle(F& s) {
    ground(s, NIGHT);
    nightDots(s);
    const int16_t big = static_cast<int16_t>(s.c * 4 / 10);
    const int16_t r = s.lk < 500 ? static_cast<int16_t>(big * s.lk / 500)
                                 : static_cast<int16_t>(big * (850 + 150 * isin(s.step * 4) / 64) / 1000);
    star(s, s.cx, s.cy, r, s.tint);
}

void moon(F& s) {
    ground(s, NIGHT);
    nightDots(s);
    if (!s.near) return;
    const int16_t r = static_cast<int16_t>(s.c * 3 / 10);
    s.t.fillCircle(s.X, s.Y, r, MOONLIGHT);
    s.t.fillCircle(s.X + s.f * r / 2, s.Y - r / 4, r * 8 / 10, NIGHT);
}

void drift(F& s) {
    ground(s, SKY);
    if (s.v == 0) {
        if (s.near) puff(s, s.X, s.Y, s.tint);
        return;
    }
    const int16_t len = static_cast<int16_t>(s.c / 2);
    const int16_t span = static_cast<int16_t>(s.w + len);
    for (uint8_t i = 0; i < 3; ++i) {
        const int16_t at = static_cast<int16_t>(((s.step * 4 * s.f + i * s.c / 3 + s.k * 7) % span + span) % span);
        s.t.drawFastHLine(s.x + at - len, s.y + s.h * (1 + i) / 4, len, s.tint);
    }
}

/* Something falls into the cell, bounces once and settles. */
void drop(F& s) {
    ground(s, Ui::success());
    const int16_t r = static_cast<int16_t>(s.c * 3 / 10);
    const int16_t rest = static_cast<int16_t>(s.cy + s.c / 10);
    const int16_t top = static_cast<int16_t>(s.y - s.c / 2);
    int16_t y;
    if (s.lk < 600) {
        y = static_cast<int16_t>(top + (rest - top) * s.lk / 600 * s.lk / 600);
    } else {
        const int32_t e = (s.lk - 600) * 1000 / 400;
        y = static_cast<int16_t>(rest - isin(static_cast<int>(e * 16 / 1000)) * (s.c / 6) * (1000 - e) / (64 * 1000));
    }
    const int16_t x = s.cx;
    switch (s.v) {
        case WS::DROP_BLOCK:
            s.t.fillRoundRect(x - r, y - r * 3 / 4, 2 * r, r * 3 / 2, 2, s.tint);
            s.t.drawFastHLine(x - r + 2, y - r / 4, 2 * r - 4, s.tint == TINTS[WS::White] ? BLACK : WHITE);
            break;
        case WS::DROP_ROCK:
            s.t.fillRoundRect(x - r, y - r / 3, 2 * r, r + r / 3, r / 2, s.tint);
            s.t.fillCircle(x - r / 4, y - r / 4, r * 2 / 3, s.tint);
            s.t.drawPixel(x + r / 3, y, dim(s.tint));
            s.t.drawPixel(x - r / 2, y + r / 3, dim(s.tint));
            if (s.lk > 600 && s.lk < 900) {
                const int16_t out = static_cast<int16_t>(r + 2 + (s.lk - 600) / 60);
                s.t.fillCircle(x - out, rest + r / 2, 1, Ui::onFill(Ui::success()));
                s.t.fillCircle(x + out, rest + r / 2, 1, Ui::onFill(Ui::success()));
            }
            break;
        default:
            s.t.fillCircle(x, y, r, s.tint);
            s.t.drawPixel(x - r / 3, y - r / 3, WHITE);
            if (s.v == WS::DROP_FRUIT) {
                s.t.drawFastVLine(x, y - r - 2, 3, TINTS[WS::Brown]);
                s.t.fillTriangle(x + 1, y - r - 1, x + r / 2 + 1, y - r - 3, x + r / 2 + 1, y - r + 1, STEM);
            }
            break;
    }
}

void grow(F& s) {
    ground(s, Ui::success());
    const int16_t soil = static_cast<int16_t>(s.y + s.h * 4 / 5);
    band(s, soil, static_cast<int16_t>(s.y + s.h - soil), SOIL);
    const int16_t tall = static_cast<int16_t>(s.v == WS::GROW_ROOT ? s.h / 4 : s.h * 3 / 5);
    const int16_t stem = static_cast<int16_t>(tall * (s.lk < 600 ? s.lk : 600) / 600);
    s.t.fillRect(s.cx - 1, soil - stem, 2, stem, STEM);
    if (s.lk > 300 && s.v != WS::GROW_ROOT) {
        const int16_t ly = static_cast<int16_t>(soil - stem / 2);
        s.t.fillTriangle(s.cx, ly, s.cx - s.c / 6, ly - s.c / 10, s.cx - s.c / 8, ly + 1, STEM);
        s.t.fillTriangle(s.cx, ly - 2, s.cx + s.c / 6, ly - s.c / 8, s.cx + s.c / 8, ly - 1, STEM);
    }
    if (s.lk <= 600) return;
    const int16_t r = static_cast<int16_t>(s.c / 4 * (s.lk - 600) / 400);
    const int16_t top = static_cast<int16_t>(soil - stem);
    if (s.v == WS::GROW_TREE) {
        s.t.fillCircle(s.cx, top, r, s.tint);
    } else if (s.v == WS::GROW_FLOWER) {
        const int16_t p = static_cast<int16_t>(r / 2);
        s.t.fillCircle(s.cx - p, top, p + 1, s.tint);
        s.t.fillCircle(s.cx + p, top, p + 1, s.tint);
        s.t.fillCircle(s.cx, top - p, p + 1, s.tint);
        s.t.fillCircle(s.cx, top + p, p + 1, s.tint);
        s.t.fillCircle(s.cx, top, p > 1 ? p - 1 : 1, TINTS[WS::Yellow]);
    } else {
        s.t.fillTriangle(s.cx - s.c / 8, soil, s.cx + s.c / 8, soil, s.cx, soil + r, s.tint);
        star(s, s.cx, top, static_cast<int16_t>(r * 2 / 3), STEM);
    }
}

void chime(F& s) {
    ground(s, Ui::success());
    const uint16_t ring = s.v == WS::CHIME_GLOW ? GLOW : Ui::onFill(Ui::success());
    for (uint8_t i = 0; i < 2; ++i) {
        const int16_t rr = static_cast<int16_t>((s.step * 2 + i * 12 + s.k * 3) % 24);
        s.t.drawCircle(s.cx, s.cy, s.c / 5 + rr * s.c / 48, ring);
    }
    const int16_t c = s.c, x = static_cast<int16_t>(s.cx + isin(s.step * 4) * 2 / 64), y = s.cy;
    switch (s.v) {
        case WS::CHIME_BELL:
            s.t.fillCircle(x, y - c / 12, c / 6, s.tint);
            s.t.fillRect(x - c / 6, y - c / 12, c / 3 + 1, c / 6, s.tint);
            s.t.fillRect(x - c / 5, y + c / 12, 2 * c / 5 + 1, 2, s.tint);
            s.t.fillCircle(x + ((s.step & 2) ? 2 : -2), y + c / 8 + 1, 2, dim(s.tint));
            break;
        case WS::CHIME_DRUM:
            s.t.fillRect(s.cx - c / 5, y - c / 8, 2 * c / 5 + 1, c / 4, s.tint);
            capsule(s, s.cx, static_cast<int16_t>(y - c / 8), static_cast<int16_t>(c / 6), 2, WHITE);
            s.t.drawLine(s.cx - c / 4, y - c / 3 + ((s.step & 2) ? 2 : 0), s.cx - c / 12, y - c / 6, TINTS[WS::Tan]);
            break;
        case WS::CHIME_GLOW:
            s.t.fillCircle(s.cx, y + c / 12, c / 8, GLOW);
            s.t.fillTriangle(s.cx - c / 5, y, s.cx + c / 5, y, s.cx, y - c / 4, s.tint == GLOW ? FLAME : s.tint);
            break;
        default: {
            s.t.fillRect(s.cx - c / 4, y - c / 6, c / 2 + 1, c / 3, WHITE);
            const uint8_t down = static_cast<uint8_t>((s.step / 4 + s.k) % 3);
            for (uint8_t i = 0; i < 3; ++i) {
                s.t.fillRect(s.cx - c / 4 + (i + 1) * c / 8 - 1, y - c / 6, 3, c / 6, i == down ? TINTS[WS::Grey] : BLACK);
            }
            break;
        }
    }
}

void glint(F& s) {
    ground(s, Ui::success());
    const int16_t r = static_cast<int16_t>(s.c * 3 / 10), x = s.cx, y = s.cy;
    switch (s.v) {
        case WS::GLINT_GEM:
            s.t.fillTriangle(x - r, y - r / 3, x + r, y - r / 3, x, y + r, dim(s.tint));
            s.t.fillTriangle(x - r, y - r / 3, x - r / 2, y - r, x + r / 2, y - r, s.tint);
            s.t.fillTriangle(x - r, y - r / 3, x + r / 2, y - r, x + r, y - r / 3, s.tint);
            break;
        case WS::GLINT_RING:
            for (int16_t i = 0; i < 3; ++i) s.t.drawCircle(x, y + 2, r - i, s.tint);
            s.t.fillCircle(x, y - r + 1, 2, TINTS[WS::Purple]);
            break;
        case WS::GLINT_KEY:
            s.t.fillCircle(x - r / 2, y, r / 2 + 1, s.tint);
            s.t.fillCircle(x - r / 2, y, r / 5, Ui::success());
            s.t.fillRect(x - r / 2, y - 1, r + r / 2, 3, s.tint);
            s.t.fillRect(x + r / 2, y + 1, 2, r / 3 + 1, s.tint);
            s.t.fillRect(x + r - 2, y + 1, 2, r / 3 + 1, s.tint);
            break;
        default:
            s.t.fillCircle(x, y, r, s.tint);
            s.t.drawCircle(x, y, r - 2, dim(s.tint));
            break;
    }
    sparkle(s, static_cast<int16_t>(x + r / 2), static_cast<int16_t>(y - r / 2),
            static_cast<int16_t>(s.c / 4 * shineOver(s) / 1000), WHITE);
}

void spin(F& s) {
    const int16_t r = static_cast<int16_t>(s.c * 3 / 10), x = s.cx, y = s.cy;
    const int a = s.step * 2 + s.k * 3;
    if (s.v == WS::SPIN_CLOCK) {
        ground(s, Ui::success());
        s.t.fillCircle(x, y, r, s.tint);
        s.t.drawCircle(x, y, r, BLACK);
        const int m = s.step * 4 + s.k * 5 - 8, hr = m / 8 - 8;
        s.t.drawLine(x, y, x + icos(m) * r * 8 / 640, y + isin(m) * r * 8 / 640, BLACK);
        s.t.drawLine(x, y, x + icos(hr) * r / 128, y + isin(hr) * r / 128, TINTS[WS::Red]);
        return;
    }
    ground(s, NIGHT);
    nightDots(s);
    if (s.v == WS::SPIN_RINGED) {
        const int16_t tilt = static_cast<int16_t>(isin(a) * r / (64 * 2));
        s.t.fillCircle(x, y, r * 3 / 4, s.tint);
        s.t.drawLine(x - r * 3 / 2, y - tilt, x + r * 3 / 2, y + tilt, TINTS[WS::Tan]);
        s.t.drawLine(x - r * 3 / 2, y - tilt + 1, x + r * 3 / 2, y + tilt + 1, TINTS[WS::Tan]);
        return;
    }
    s.t.fillCircle(x, y, r, s.tint);
    for (uint8_t i = 0; i < 2; ++i) {
        const int b = a + i * 16;
        if (icos(b) < -20) continue;     // round the back
        const int16_t br = static_cast<int16_t>(r / 3 * (icos(b) + 64) / 128 + 1);
        s.t.fillCircle(x + isin(b) * (r / 2) / 64, y + (i ? r / 4 : -r / 4), br, STEM);
    }
}

void web(F& s) {
    ground(s, WEB_SKY);
    const int16_t r = static_cast<int16_t>(s.c * 4 / 10);
    const int16_t len = static_cast<int16_t>(r * (s.lk < 500 ? s.lk * 2 : 1000) / 1000);
    for (uint8_t j = 0; j < 8; ++j) {
        s.t.drawLine(s.cx, s.cy, s.cx + icos(j * 4) * len / 64, s.cy + isin(j * 4) * len / 64, WHITE);
    }
    for (int16_t i = 1; i <= 3 && s.lk > 500 + (i - 1) * 160; ++i) s.t.drawCircle(s.cx, s.cy, r * i / 3, WHITE);
    if (s.tint != TINTS[WS::Black]) return;
    const int16_t y = static_cast<int16_t>(s.y + s.h * 6 * s.lk / 10000);
    s.t.drawFastVLine(s.cx, s.y, y - s.y, WHITE);
    for (int8_t side = -1; side <= 1; side += 2) {
        s.t.drawLine(s.cx, y, s.cx + side * s.c / 5, y - s.c / 8, BLACK);
        s.t.drawLine(s.cx, y, s.cx + side * s.c / 5, y + s.c / 8, BLACK);
    }
    s.t.fillCircle(s.cx, y, s.c / 10 + 1, BLACK);
}

/* A stroke painted along the word, the brush at its head. */
void paint(F& s) {
    ground(s, Ui::success());
    const int16_t done = static_cast<int16_t>(clamp(s.P - (1000 * s.k - 500), 0, 1000));
    const int16_t thick = static_cast<int16_t>(s.c / 3);
    if (s.path.sx != 0) {
        const int16_t w = static_cast<int16_t>(s.w * done / 1000);
        s.t.fillRect(s.f > 0 ? s.x : s.x + s.w - w, s.cy - thick / 2, w, thick, s.tint);
    } else {
        const int16_t h = static_cast<int16_t>(s.h * done / 1000);
        s.t.fillRect(s.cx - thick / 2, s.path.sy > 0 ? s.y : s.y + s.h - h, thick, h, s.tint);
    }
    if (s.near && s.P < 1000 * (s.n - 1) + 500) {
        s.t.fillCircle(s.X, s.Y, s.c / 7 + 1, dim(s.tint));
        s.t.drawPixel(s.X - 1, s.Y - 1, WHITE);
    }
}

void steam(F& s) {
    ground(s, Ui::success());
    const int16_t c = s.c, rim = static_cast<int16_t>(s.y + s.h * 3 / 5);
    s.t.fillCircle(s.cx, rim, c / 4, s.tint);
    band(s, static_cast<int16_t>(rim - c / 4 - 1), static_cast<int16_t>(c / 4 + 1), Ui::success());
    s.t.drawFastHLine(s.cx - c / 4, rim, c / 2 + 1, dim(s.tint));
    for (uint8_t i = 0; i < 2; ++i) {
        const int16_t base = static_cast<int16_t>(s.cx - c / 8 + i * c / 4);
        int16_t px = 0, py = 0;
        for (uint8_t j = 0; j < 4; ++j) {
            const int16_t x = static_cast<int16_t>(base + isin(j * 8 + s.step * 4 + i * 16) * c / (64 * 10));
            const int16_t y = static_cast<int16_t>(rim - 3 - j * c / 8 - (s.step % 4) * c / 32);
            if (j > 0) s.t.drawLine(px, py, x, y, CLOUD);
            px = x;
            py = y;
        }
    }
}

using Draw = void (*)(F&);
constexpr Draw SCENES[WS::SCENE_COUNT] = {
    shine, waves, rain, snow, sun, twinkle, moon, drift, drop, swim, fly, trot,
    hop, slither, grow, drive, launch, chime, glint, spin, web, paint, steam,
};

}  // namespace kit

using namespace kit;

void drawCell(Ui::Renderer& tft, const Rect& box, const WordSearch::WordArt& art,
              const Path& path, uint8_t k, uint8_t step) {
    const uint8_t n = path.n > 0 ? path.n : 1;
    const int16_t q = static_cast<int16_t>(step >= STEPS - 1 ? 1000 : step * 1000 / (STEPS - 1));
    const int32_t start = n > 1 ? static_cast<int32_t>(k) * 400 / (n - 1) : 0;
    const int16_t lk = static_cast<int16_t>(clamp((q - start) * 1000 / 600, 0, 1000));
    const int32_t P = -700 + static_cast<int32_t>(q) * (1000 * (n - 1) + 1400) / 1000;
    const int32_t from = P - 1000 * static_cast<int32_t>(k);
    F s{tft, box.x, box.y, box.w, box.h,
        static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2), box.w,
        k, n, step, q, lk,
        static_cast<int8_t>(path.sx < 0 ? -1 : 1),
        TINTS[art.tint < WS::TINT_COUNT ? art.tint : WS::White], art.variant,
        static_cast<int16_t>(path.x0 + path.sx * P / 1000), static_cast<int16_t>(path.y0 + path.sy * P / 1000),
        from > -1400 && from < 1400, P, path};

    /* The box whole, unclipped: a fill and an outline of it, which keeps the
     * cell a stop for the d-pad while it plays. Then the scene, through a
     * viewport a pixel inside it, so no rounding of a scaled panel can let a
     * pixel out into the gap between cells. */
    const uint16_t ground = Ui::success();
    tft.fillRect(box.x, box.y, box.w, box.h, ground);
    tft.drawRect(box.x, box.y, box.w, box.h, ground);
    tft.setViewport(box.x + 1, box.y + 1, box.w - 2, box.h - 2, false);
    SCENES[art.scene < WS::SCENE_COUNT ? art.scene : WS::Shine](s);
    tft.resetViewport();
}

}  // namespace WordSearchArt
