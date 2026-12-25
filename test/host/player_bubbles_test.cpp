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
//   - on every panel, both ways up: one axis, the mark first -- 26 rows on
//     the 2.8-inch board, 32 up to the 4-inch, an eighth of the short side
//     beyond, clearly wider than two bubbles, the signs clear of it, the
//     heading under it;
//   - however many places are taken, one to six, for a player and for the
//     administrator: the rows the owner chose, centred across, in the middle
//     of what is left lying and two fifths down upright;
//   - in the administrator's look, a pencil plainly nearer its own bubble than
//     the next: half as much air again;
//   - the copyright at the foot, clear of the battery and Done;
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
                        {600, 960}, {960, 600}, {1280, 720}, {400, 640}, {426, 266}, {480, 270},
                        {384, 640}};

/* The heading's last row. */
int headingBottom(const Panel& s, int16_t signsW) {
    const Frame f = frame(s.w, s.h, signsW);
    return f.headY + f.headH;
}
constexpr int WIDEST_NAME = 9 * 10;   // nine of the widest letters of Ui::Type::Text
/* Two signs on a board, four on a tablet: the padlock, the speaker, the
 * phone and the rotation lock. Set for each run in main(). */
int16_t SIGNS_W = TWO_SIGNS;

/* The looks the picker has: a player's, with names of an everyday width or
 * the widest a name can be; the administrator's, with pencils and Done. */
Look lookFor(uint8_t count, bool admin, int widest = 60) {
    Look look;
    look.count = count;
    look.pencils = admin;
    look.done = admin;
    look.widest = static_cast<int16_t>(widest);
    look.copyW = 96;
    look.batteryW = 32;
    look.signsW = SIGNS_W;
    return look;
}

struct Shape { int x0, y0, x1, y1; const char* what; };

bool apart(const Shape& a, const Shape& b) {
    return a.x1 <= b.x0 || b.x1 <= a.x0 || a.y1 <= b.y0 || b.y1 <= a.y0;
}

int64_t gap2(int ax, int ay, int bx, int by) {
    const int64_t dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}

void layout(const Panel& s, int inUse, const Look& look) {
    const uint8_t count = look.count;
    const Group g = group(s.w, s.h, look);
    std::vector<Shape> all[PLACES];
    /* Worked out once, as a press on the picker does. */
    Place places[PLACES];
    bool pencil[PLACES] = {};
    for (uint8_t i = 0; i < count; ++i) {
        places[i] = place(i, s.w, s.h, look, i == inUse);
        pencil[i] = look.pencils;
    }
    const auto picks = [&](int16_t x, int16_t y, uint8_t i, Hit want) {
        const Picked k = pick(places, pencil, count, x, y);
        return k.place == static_cast<int8_t>(i) && k.hit == want;
    };
    for (uint8_t i = 0; i < count; ++i) {
        const Place& p = places[i];
        const int ring = i == inUse ? RING + RING_W - 1 : 0;
        const int b = p.r + ring;
        const int name = (look.widest < p.cell.w ? look.widest : p.cell.w) / 2;
        all[i] = {{p.cx - b, p.cy - b, p.cx + b + 1, p.cy + b + 1, "bubble"},
                  {p.lx - p.lr, p.ly - p.lr, p.lx + p.lr + 1, p.ly + p.lr + 1, "administrator's sign"},
                  {p.cx - name, p.nameY, p.cx + name, p.nameY + NAME_H, "name"}};
        if (look.pencils) {
            all[i].push_back({p.px - p.pr, p.py - p.pr, p.px + p.pr + 1, p.py + p.pr + 1, "pencil"});
        }
        for (const Shape& a : all[i]) {
            CHECK(a.x0 >= 0 && a.x1 <= s.w && a.y0 >= headingBottom(s, look.signsW) && a.y1 <= g.freeBottom,
                  "%dx%d: the %s of place %u of %u is at %d,%d..%d,%d", s.w, s.h, a.what, i, count, a.x0,
                  a.y0, a.x1, a.y1);
        }
        CHECK(p.r >= LEAST_D / 2, "%dx%d: a bubble of radius %d", s.w, s.h, p.r);
        CHECK(p.nameY > p.cy + b, "%dx%d: a name under a ring", s.w, s.h);
        /* What the selector needs: see PlayerBubbles.h. */
        CHECK(p.px > p.cx + p.r || p.py > p.cy + p.r, "%dx%d: the pencil's middle is in the bubble", s.w, s.h);
        CHECK(p.px - p.pr > p.cx + b, "%dx%d: a pencil's stop over the edge or the ring of bubble %u", s.w, s.h, i);
        /* The three rows the selector paints inside the stop miss the pencil. */
        CHECK(p.pr >= 11 && p.pr - p.lr > 3, "%dx%d: a stop of %d round a pencil of %d", s.w, s.h, p.pr, p.lr);
        CHECK(gap2(p.lx, p.ly, p.cx, p.cy) > int64_t(b + p.lr) * (b + p.lr),
              "%dx%d: an administrator's sign over the edge or the ring of bubble %u", s.w, s.h, i);
        CHECK(p.py + p.pr <= p.nameY || p.px - p.pr >= p.cx + name, "%dx%d: a pencil over a name", s.w, s.h);
        /* The shield and the pencil stand at one place whoever is in use. */
        const Place plain = place(i, s.w, s.h, look, false);
        CHECK(plain.px == p.px && plain.py == p.py && plain.lx == p.lx && plain.ly == p.ly,
              "%dx%d: the signs of %u move with the ring", s.w, s.h, i);

        CHECK(picks(p.cx, p.cy, i, Hit::Bubble), "%dx%d: middle of %u", s.w, s.h, i);
        CHECK(picks(p.cx, i16(p.nameY + 8), i, Hit::Bubble), "%dx%d: name of %u", s.w, s.h, i);
        /* Every pixel of a bubble is its own player's. */
        int lost = 0;
        for (int dy = -p.r; dy <= p.r; dy += 2) {
            for (int dx = -p.r; dx <= p.r; dx += 2) {
                if (dx * dx + dy * dy > p.r * p.r) continue;
                lost += !picks(i16(p.cx + dx), i16(p.cy + dy), i, Hit::Bubble);
            }
        }
        CHECK(lost == 0, "%dx%d: %d points of bubble %u are not its own", s.w, s.h, lost, i);
        if (!look.pencils) continue;
        CHECK(picks(p.px, p.py, i, Hit::Pencil), "%dx%d: pencil of %u", s.w, s.h, i);
        /* Every pixel of a drawn pencil, and of its stop, is that player's pencil
         * (Fable, 2026-12-24: its right part picked the next player). */
        lost = 0;
        for (int y = p.py - p.pr; y <= p.py + p.pr; ++y) {
            for (int x = p.px - p.pr; x <= p.px + p.pr; ++x) lost += !picks(i16(x), i16(y), i, Hit::Pencil);
        }
        CHECK(lost == 0, "%dx%d: %d pixels of %u's pencil pick something else", s.w, s.h, lost, i);
        /* As much for a finger as there is: 28 wide on the pencil's own row and
         * 40 high on its own column, however little room its column has. */
        int wide = 0, high = 0;
        for (int16_t x = 0; x < s.w; ++x) wide += picks(x, p.py, i, Hit::Pencil);
        for (int16_t y = 0; y < s.h; ++y) high += picks(p.px, y, i, Hit::Pencil);
        CHECK(wide >= 28 && high >= 40, "%dx%d: a pencil %d by %d for a finger", s.w, s.h, wide, high);
        for (uint8_t j = 0; j < count; ++j) {
            if (j == i) continue;
            const Place& o = places[j];
            /* Whose pencil (the owner, 2026-12-24): plainly nearer its own
             * bubble than the next one in the row -- half as much air again. */
            if (o.cy == p.cy && o.cx > p.cx) {
                const int own = (p.px - p.lr) - (p.cx + p.r);
                const int next = (o.cx - o.r) - (p.px + p.lr);
                CHECK(2 * next >= 3 * own, "%dx%d: %u's pencil %d from it and %d from %u", s.w, s.h, i, own,
                      next, j);
            }
        }
    }
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            for (const Shape& a : all[i]) {
                for (const Shape& b : all[j]) {
                    CHECK(apart(a, b), "%dx%d: %s %d and %s %d overlap", s.w, s.h, a.what, i, b.what, j);
                }
            }
        }
    }
}

/* One axis, the mark first (issue 187, the owner's choice of 2026-12-24). */
void proportions(const Panel& s) {
    const Frame f = frame(s.w, s.h, SIGNS_W);
    const int shortSide = s.w < s.h ? s.w : s.h;
    const bool lying = s.w > s.h;
    if (shortSide <= SMALL_SHORT) {
        CHECK(f.small && f.mark == Mark::Word && f.markH == 26 && f.zoom == 1.0f,
              "%dx%d: a small board's mark %d tall", s.w, s.h, f.markH);
    } else if (shortSide <= BOARD_SHORT) {
        CHECK(f.mark == Mark::WordBig && f.markH == 32 && f.zoom == 1.0f,
              "%dx%d: a board's mark %d tall, not 32", s.w, s.h, f.markH);
    } else {
        CHECK(f.markH >= 26 && f.markH <= (shortSide + 4) / 8 && f.markW * 10 <= s.w * 6 + 10,
              "%dx%d: a mark %dx%d", s.w, s.h, f.markW, f.markH);
    }
    /* The signs in the corner: above the mark's line on a larger panel,
     * beside it on a small board, never over it. */
    const int markRight = f.markX + f.markW;
    const int signsLeft = s.w - 8 - SIGNS_W;
    CHECK(f.compact ? signsLeft >= markRight + 4 : f.signsY + SIGN <= f.markTop,
          "%dx%d: the signs over the mark", s.w, s.h);
    CHECK(f.markX >= 8, "%dx%d: the mark off the panel's left", s.w, s.h);
    CHECK(f.small <= f.compact, "%dx%d: a small board not compact", s.w, s.h);
    CHECK(f.headY >= f.markTop + f.markH, "%dx%d: the heading over the mark", s.w, s.h);

    for (const bool admin : {false, true}) {
        for (uint8_t count = 1; count <= PLACES; ++count) {
            const Look look = lookFor(count, admin);
            const Group g = group(s.w, s.h, look);
            CHECK(f.markW > 2 * g.d, "%dx%d: a mark %d wide beside bubbles %d across", s.w, s.h, f.markW, g.d);
            CHECK(g.fitted, "%dx%d: %u places do not fit", s.w, s.h, count);
            CHECK(f.small ? g.d <= SMALL_D : g.d * 5 <= f.markH * 8 && g.d * 4 <= s.h,
                  "%dx%d: bubbles %d across beside a mark %d tall", s.w, s.h, g.d, f.markH);
            int sum = 0;
            for (int r = 0; r < g.rows; ++r) sum += g.inRow[r];
            CHECK(sum == count, "%dx%d: %u places in rows of %d", s.w, s.h, count, sum);
            /* The rows the owner chose: lying up to four in one row, five as
             * three and two, six as three and three; upright up to three in
             * a row and two rows from four, rows of two only where too narrow. */
            if (lying && shortSide >= 240 && !admin) {
                CHECK(count <= 4 ? g.rows == 1 : g.rows == 2 && g.inRow[0] == 3,
                      "%dx%d: %u places lying in %u rows", s.w, s.h, count, g.rows);
            }
            if (!lying && s.w >= 320) {
                CHECK(count <= 3 ? g.rows == 1 : g.rows == 2, "%dx%d: %u places upright in %u rows", s.w,
                      s.h, count, g.rows);
            }
            int x0 = s.w, x1 = 0, y0 = s.h, y1 = 0;
            for (uint8_t i = 0; i < count; ++i) {
                const Place p = place(i, s.w, s.h, look, false);
                CHECK(p.r == g.r, "%dx%d: %u places of different sizes", s.w, s.h, count);
                x0 = p.cx - p.r < x0 ? p.cx - p.r : x0;
                x1 = p.cx + p.r > x1 ? p.cx + p.r : x1;
                y0 = p.cy - p.r - ABOVE < y0 ? p.cy - p.r - ABOVE : y0;
                y1 = p.nameY + NAME_H > y1 ? p.nameY + NAME_H : y1;
            }
            /* Across: the bubbles' middle on the panel's, to a pixel or two. */
            const int across = (x0 + x1) - s.w;
            CHECK(across >= -4 && across <= 4, "%dx%d: %u places off centre by %d", s.w, s.h, count,
                  across / 2);
            /* Down: lying, in the middle of what is left; upright, two fifths
             * of the spare rows above and three below. */
            const int above = y0 - g.freeTop, below = g.freeBottom - y1;
            const int want = lying ? (above + below) / 2 : (above + below) * 2 / 5;
            CHECK(above - want >= -3 && above - want <= 3, "%dx%d: %u places with %d rows above and %d below",
                  s.w, s.h, count, above, below);
        }
        /* The widest names still fit, cut or not, with nothing over another. */
        layout(s, 0, lookFor(PLACES, admin, WIDEST_NAME));
    }
    /* The foot: the copyright on the panel, clear of the battery and Done. */
    for (const bool admin : {false, true}) {
        const Look look = lookFor(PLACES, admin);
        const Foot ft = foot(s.w, s.h, look);
        const int x = (s.w - look.copyW) / 2;
        CHECK(x >= 0 && ft.copyY + 8 <= s.h, "%dx%d: the copyright off the panel", s.w, s.h);
        const bool onDone = ft.copyY >= s.h - FOOT_H;
        CHECK(!onDone || (x >= 10 + look.batteryW + 8 && (!admin || x + look.copyW <= s.w - 94 - 8)),
              "%dx%d: the copyright over the battery or Done", s.w, s.h);
        CHECK(ft.above <= ft.copyY - 4 || onDone, "%dx%d: the group over the copyright", s.w, s.h);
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
    for (const int16_t signs : {TWO_SIGNS, int16_t{4 * SIGN + 3 * 4}})
    for (const Panel& s : PANELS) {
        SIGNS_W = signs;
        for (const bool admin : {false, true}) {
            for (int inUse = -1; inUse < PLACES; ++inUse) layout(s, inUse, lookFor(PLACES, admin));
            for (uint8_t count = 1; count < PLACES; ++count) {
                layout(s, -1, lookFor(count, admin));
                layout(s, 0, lookFor(count, admin));
            }
        }
        proportions(s);
    }
    const std::vector<Palette> palettes = readPalettes();
    CHECK(palettes.size() >= 25, "read only %zu palettes", palettes.size());
    for (const Palette& p : palettes) colours(p);
    std::printf("%ld checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
