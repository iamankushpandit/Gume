// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the player picker's bubbles (src/games/PlayerBubbles.h).
//
//   - on every panel, both ways up: six bubbles, their names, pencils and
//     administrator's signs on the panel, under the heading and over the Done row, none over
//     another, and none under the ring of the player in use;
//   - a pencil's middle outside its bubble's square and nothing over a
//     bubble's edge, which is what the d-pad's selector needs;
//   - a press in the middle of a bubble, a name or a pencil is that one's;
//   - in every theme: a bubble 3:1 on the ground, its letter 4.5:1 on it, and
//     the selector's ring seen on it by RingColour's floors.
//
// Covers: profiles
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/player_bubbles_test.cpp -o /tmp/player_bubbles_test && /tmp/player_bubbles_test

#include <cstdio>
#include <string>
#include <vector>

#include "games/PlayerBubbles.h"
#include "Palettes.h"

namespace {

long checks = 0;
int failures = 0;

#define CHECK(cond, ...)                                              \
    do {                                                              \
        ++checks;                                                     \
        if (!(cond)) {                                                \
            if (++failures <= 40) {                                   \
                std::printf("FAILED line %d: %s: ", __LINE__, #cond); \
                std::printf(__VA_ARGS__);                             \
                std::printf("\n");                                    \
            }                                                         \
        }                                                             \
    } while (0)

using namespace PlayerBubbles;

struct Panel { int16_t w, h; };
const Panel PANELS[] = {{320, 240}, {240, 320}, {427, 240}, {240, 427}, {480, 320}, {320, 480},
                        {512, 384}, {384, 512}, {640, 360}, {640, 400}, {640, 480}, {800, 600},
                        {600, 960}, {960, 600}, {1280, 720}};

constexpr int HEADING_BOTTOM = 52;    // the heading's last row
constexpr int WIDEST_NAME = 9 * 10;   // nine of the widest letters of Ui::Type::Text

struct Shape { int x0, y0, x1, y1; const char* what; };

bool apart(const Shape& a, const Shape& b) {
    return a.x1 <= b.x0 || b.x1 <= a.x0 || a.y1 <= b.y0 || b.y1 <= a.y0;
}

int64_t gap2(int ax, int ay, int bx, int by) {
    const int64_t dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}

void layout(const Panel& s, int inUse) {
    std::vector<Shape> all[PLACES];
    for (uint8_t i = 0; i < PLACES; ++i) {
        const Place p = place(i, s.w, s.h, i == inUse);
        const int ring = i == inUse ? RING + RING_W - 1 : 0;
        const int b = p.r + ring;
        all[i] = {{p.cx - b, p.cy - b, p.cx + b + 1, p.cy + b + 1, "bubble"},
                  {p.px - p.pr, p.py - p.pr, p.px + p.pr + 1, p.py + p.pr + 1, "pencil"},
                  {p.lx - p.lr, p.ly - p.lr, p.lx + p.lr + 1, p.ly + p.lr + 1, "administrator's sign"},
                  {p.cx - WIDEST_NAME / 2, p.nameY, p.cx + WIDEST_NAME / 2, p.nameY + NAME_H, "name"}};
        for (const Shape& a : all[i]) {
            CHECK(a.x0 >= 0 && a.x1 <= s.w && a.y0 >= HEADING_BOTTOM && a.y1 <= s.h - FOOT_H,
                  "%dx%d: the %s of place %u is at %d,%d..%d,%d", s.w, s.h, a.what, i, a.x0, a.y0, a.x1, a.y1);
        }
        CHECK(p.r >= 16, "%dx%d: a bubble of radius %d", s.w, s.h, p.r);
        CHECK(p.nameY > p.cy + b, "%dx%d: a name under a ring", s.w, s.h);
        /* What the selector needs: see PlayerBubbles.h. */
        CHECK(p.px > p.cx + p.r || p.py > p.cy + p.r, "%dx%d: the pencil's middle is in the bubble", s.w, s.h);
        CHECK(p.px - p.pr > p.cx + b, "%dx%d: a pencil's stop over the edge or the ring of bubble %u", s.w, s.h, i);
        /* The three rows the selector paints inside the stop miss the pencil. */
        CHECK(p.pr >= 11 && p.pr - p.lr > 3, "%dx%d: a stop of %d round a pencil of %d", s.w, s.h, p.pr, p.lr);
        CHECK(gap2(p.lx, p.ly, p.cx, p.cy) > int64_t(b + p.lr) * (b + p.lr),
              "%dx%d: an administrator's sign over the edge or the ring of bubble %u", s.w, s.h, i);
        CHECK(p.py + p.pr <= p.nameY || p.px - p.pr >= p.cx + WIDEST_NAME / 2,
              "%dx%d: a pencil over a name", s.w, s.h);

        CHECK(hit(p, true, p.cx, p.cy) == Hit::Bubble, "%dx%d: middle of %u", s.w, s.h, i);
        CHECK(hit(p, true, p.cx, p.nameY + 8) == Hit::Bubble, "%dx%d: name of %u", s.w, s.h, i);
        CHECK(hit(p, true, p.px, p.py) == Hit::Pencil, "%dx%d: pencil of %u", s.w, s.h, i);
        /* As much for a finger as there is: 28 wide on the pencil's own row and
         * 40 high on its own column, however little room its column has. */
        int wide = 0, high = 0;
        for (int16_t x = 0; x < s.w; ++x) wide += hit(p, true, x, p.py) == Hit::Pencil;
        for (int16_t y = 0; y < s.h; ++y) high += hit(p, true, p.px, y) == Hit::Pencil;
        CHECK(wide >= 28 && high >= 40, "%dx%d: a pencil %d by %d for a finger", s.w, s.h, wide, high);
        for (uint8_t j = 0; j < PLACES; ++j) {
            if (j == i) continue;
            const Place o = place(j, s.w, s.h, j == inUse);
            CHECK(hit(o, true, p.cx, p.cy) == Hit::None && hit(o, true, p.px, p.py) == Hit::None,
                  "%dx%d: a press on %u is %u's too", s.w, s.h, i, j);
        }
    }
    /* No press is two players', wherever it lands. */
    for (int16_t y = 0; y < s.h; y = static_cast<int16_t>(y + 2)) {
        for (int16_t x = 0; x < s.w; ++x) {
            int whose = 0;
            for (uint8_t i = 0; i < PLACES; ++i) {
                whose += hit(place(i, s.w, s.h, i == inUse), true, x, y) != Hit::None;
            }
            CHECK(whose <= 1, "%dx%d: a press at %d,%d is %d players'", s.w, s.h, x, y, whose);
        }
    }
    for (int i = 0; i < PLACES; ++i) {
        for (int j = i + 1; j < PLACES; ++j) {
            for (const Shape& a : all[i]) {
                for (const Shape& b : all[j]) {
                    CHECK(apart(a, b), "%dx%d: %s %d and %s %d overlap", s.w, s.h, a.what, i, b.what, j);
                }
            }
        }
    }
}

void colours(const Palette& p) {
    using RingColour::contrast;
    const RingColour::Theme theme{p.accent, p.warning, p.success, p.error, p.text, p.barText, p.bg};
    uint16_t hues[PLACES];
    for (int i = 0; i < PLACES - 1; ++i) hues[i] = HUES[i];
    hues[PLACES - 1] = p.muted;                       // Guest's
    for (const uint16_t hue : hues) {
        const Tones t = tones(hue, p.bg);
        CHECK(contrast(t.fill, p.bg) >= RingColour::FLOOR, "%s: %04X on the ground %.2f", p.name.c_str(),
              t.fill, contrast(t.fill, p.bg));
        CHECK(contrast(t.ink, t.fill) >= LETTER, "%s: the letter on %04X %.2f", p.name.c_str(), t.fill,
              contrast(t.ink, t.fill));
        const RingColour::Tones ring = RingColour::forControl(theme, t.fill, t.fill, p.bg, p.bg);
        CHECK(contrast(ring.ring, p.bg) >= RingColour::FLOOR, "%s: ring on the ground", p.name.c_str());
        CHECK(contrast(ring.ring, t.fill) >= RingColour::SOFT_FLOOR ||
                  contrast(ring.keyline, t.fill) >= RingColour::FLOOR,
              "%s: ring %04X on %04X", p.name.c_str(), ring.ring, t.fill);
    }
}

}  // namespace

int main() {
    for (const Panel& s : PANELS) {
        for (int inUse = -1; inUse < PLACES; ++inUse) layout(s, inUse);
    }
    const std::vector<Palette> palettes = readPalettes();
    CHECK(palettes.size() >= 25, "read only %zu palettes", palettes.size());
    for (const Palette& p : palettes) colours(p);
    std::printf("%ld checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
