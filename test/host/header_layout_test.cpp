/* SPDX-License-Identifier: GPL-3.0-or-later
 * SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
 *
 * Part of Braino! -- https://github.com/iamankushpandit/Gume
 * Free software under GPL-3.0-or-later. Reusing any part of this file, in
 * any work, must keep this notice, credit iamankushpandit as the
 * author, and stay under the same licence with corresponding source
 * offered. See LICENSE and NOTICE.md. */

/* The home screen's header, as src/ui/HeaderLayout.h lays it out (issue 207),
 * held to its shape and never to names: every subset of the narrow signs
 * (Bluetooth comes with the ID, as on the console), with and without the time
 * and the battery, both ways up, panels from 240 to 640 wide, times of the
 * three widths, names of one to nine letters, the ID on and off. For each:
 *
 *   - two rows at most, the upper holding as many signs as the lower or one
 *     more, every sign on one of the two rows' lines;
 *   - straight columns: every sign in the lower row stands under one in the
 *     upper, the columns end EDGE from the right, and one gap stands between
 *     every two of them -- the wide column's too -- from 9 down to 6;
 *   - the time over the battery in one column, either alone half way;
 *   - nothing overlaps anything: signs, the time, the battery, the name, the ID;
 *   - the line has 3 free on both sides and is no more than 12 from the signs;
 *   - every press area holds its sign, no two overlap, and the rows' meet;
 *   - the name is whole wherever there is any room (counted where there is not).
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/header_layout_test.cpp -o /tmp/header_layout_test && /tmp/header_layout_test
 */

#include <cstdio>

#include "ui/HeaderLayout.h"

using namespace HeaderLayout;

static long checks = 0, cut = 0, layouts = 0;
static int failures = 0;

#define CHECK(cond, ...)                                                        \
    do {                                                                        \
        ++checks;                                                               \
        if (!(cond)) {                                                          \
            if (++failures <= 30) {                                             \
                std::printf("FAIL w=%d %s signs=%03x time=%d batt=%d id=%d: ",   \
                            f.w, f.tall ? "upright" : "lying", f.signs, f.timeW, \
                            f.batteryW, f.idW);                                 \
                std::printf(__VA_ARGS__);                                       \
                std::printf("\n");                                              \
            }                                                                   \
        }                                                                       \
    } while (0)

static bool overlap(const Box& a, const Box& b) {
    return !a.empty() && !b.empty() && a.x < b.right() && b.x < a.right() && a.y < b.y + b.h && b.y < a.y + a.h;
}

static void one(const Facts& f) {
    const Layout L = layout(f);
    ++layouts;
    const int upperY = L.upperCy - CELL / 2, lowerY = L.lowerCy - CELL / 2;

    /* Rows. */
    int up = 0, down = 0;
    for (int s = 0; s < KINDS; ++s) {
        const bool there = (f.signs >> s) & 1;
        CHECK(there == !L.sign[s].empty(), "sign %d there=%d drawn=%d", s, there, !L.sign[s].empty());
        if (!there) continue;
        CHECK(L.sign[s].y == upperY || L.sign[s].y == lowerY, "sign %d off both rows (y %d)", s, L.sign[s].y);
        CHECK(L.sign[s].w == CELL && L.sign[s].h == CELL, "sign %d is not a cell", s);
        (L.sign[s].y == upperY ? up : down)++;
    }
    const bool spreadRows = f.timeW > 0 && f.batteryW == 0;
    if (!spreadRows) {
    /* The places in each row: the time over the battery is one column, a
     * battery alone stands half way and is in neither row. */
    CHECK(up - down == 0 || up - down == 1, "rows of %d and %d", up, down);
    const Box& wide = !L.time.empty() ? L.time : L.battery;
    int wideX = -1, wideW = 0;
    if (!wide.empty()) {
        wideW = f.timeW > f.batteryW ? f.timeW : f.batteryW;
        wideX = wide.x - (wideW - wide.w) / 2;
        if (!L.time.empty()) {
            CHECK(L.time.cy() == L.upperCy, "the time is not in the upper row");
            CHECK(L.time.cx() == L.battery.cx() || L.time.cx() - L.battery.cx() == 1 ||
                      L.battery.cx() - L.time.cx() == 1,
                  "the time and the battery are not one column");
            CHECK(L.battery.cy() == L.lowerCy, "the battery is not under the time");
        } else {
            const int mid = (L.upperCy + L.lowerCy) / 2;
            CHECK(wide.cy() - mid <= 1 && mid - wide.cy() <= 1, "a battery alone is not half way");
        }
    }

    /* Columns: every sign's x and the wide column, one gap between every
     * two, every lower sign under an upper one. */
    int xs[KINDS + 1], ws[KINDS + 1], n = 0;
    for (int s = 0; s < KINDS; ++s) {
        if (L.sign[s].empty() || L.sign[s].y != upperY) continue;
        xs[n] = L.sign[s].x;
        ws[n++] = CELL;
    }
    for (int s = 0; s < KINDS; ++s) {
        if (L.sign[s].empty() || L.sign[s].y != lowerY) continue;
        bool under = false;
        for (int i = 0; i < n; ++i) under = under || xs[i] == L.sign[s].x;
        CHECK(under, "sign %d in the lower row stands under nothing", s);
    }
    if (wideX >= 0) { xs[n] = wideX; ws[n++] = wideW; }
    for (int i = 0; i < n; ++i) {   // sort by x
        for (int j = i + 1; j < n; ++j) {
            if (xs[j] < xs[i]) { int t = xs[i]; xs[i] = xs[j]; xs[j] = t; t = ws[i]; ws[i] = ws[j]; ws[j] = t; }
        }
    }
    CHECK(L.gap >= LEAST_GAP && L.gap <= GAP, "gap %d", L.gap);
    for (int i = 0; i + 1 < n; ++i) {
        CHECK(xs[i + 1] - (xs[i] + ws[i]) == L.gap, "columns %d apart, the gap is %d", xs[i + 1] - (xs[i] + ws[i]),
              L.gap);
    }
    if (n > 0) {
        CHECK(xs[n - 1] + ws[n - 1] == f.w - EDGE, "the last column ends at %d", xs[n - 1] + ws[n - 1]);
        CHECK(xs[0] == L.left, "the first column is at %d, said %d", xs[0], L.left);
    }

    } else {
    /* No battery: the time and the check end the upper row, the split is
     * the one whose rows are nearest in width (a tie gives the lower row the
     * extra sign), the wider row is packed at the gap, and the narrower is
     * spread to the same two ends, its gaps a pixel apart at most -- or,
     * with fewer than three things, packed to the right. */
    struct Thing { int x, w; };
    Thing rowUp[KINDS + 1], rowDown[KINDS];
    int nu = 0, nd = 0;
    for (int s = 0; s < KINDS; ++s) {
        if (L.sign[s].empty()) continue;
        if (L.sign[s].y == upperY) rowUp[nu++] = {L.sign[s].x, CELL};
        else rowDown[nd++] = {L.sign[s].x, CELL};
    }
    rowUp[nu++] = {L.time.x, L.time.w};
    CHECK(L.time.cy() == L.upperCy, "the time is not in the upper row");
    auto sortRow = [](Thing* r, int m) {
        for (int i = 0; i < m; ++i)
            for (int j = i + 1; j < m; ++j)
                if (r[j].x < r[i].x) { Thing t = r[i]; r[i] = r[j]; r[j] = t; }
    };
    sortRow(rowUp, nu);
    sortRow(rowDown, nd);
    if (!L.sign[Check].empty()) {
        CHECK(rowUp[nu - 1].x == L.sign[Check].x && rowUp[nu - 2].x == L.time.x, "the time is not beside the check");
    } else {
        CHECK(rowUp[nu - 1].x == L.time.x, "the time does not end the upper row");
    }
    auto widthOf = [&](const Thing* r, int m) { return m == 0 ? 0 : r[m - 1].x + r[m - 1].w - r[0].x; };
    auto gapsOf = [&](const Thing* r, int m, int& lo, int& hi) {
        lo = 1 << 20; hi = -1;
        for (int i = 0; i + 1 < m; ++i) {
            const int g = r[i + 1].x - (r[i].x + r[i].w);
            if (g < lo) lo = g;
            if (g > hi) hi = g;
        }
    };
    int loU, hiU, loD, hiD;
    gapsOf(rowUp, nu, loU, hiU);
    gapsOf(rowDown, nd, loD, hiD);
    CHECK(nu < 2 || hiU - loU <= 1, "the upper row's gaps run %d to %d", loU, hiU);
    CHECK(nd < 2 || hiD - loD <= 1, "the lower row's gaps run %d to %d", loD, hiD);
    CHECK(L.gap >= LEAST_GAP && L.gap <= GAP, "gap %d", L.gap);
    CHECK(rowUp[nu - 1].x + rowUp[nu - 1].w == f.w - EDGE, "the upper row ends at %d", rowUp[nu - 1].x + rowUp[nu - 1].w);
    if (nd > 0) CHECK(rowDown[nd - 1].x + rowDown[nd - 1].w == f.w - EDGE, "the lower row ends at %d",
                      rowDown[nd - 1].x + rowDown[nd - 1].w);
    /* One row packed at the gap -- the wider -- and the other spread to the
     * same two ends, or packed to the right where it has under three. */
    const bool packedU = nu < 2 || (loU == L.gap && hiU == L.gap);
    const bool packedD = nd < 2 || (loD == L.gap && hiD == L.gap);
    CHECK(packedU || packedD, "neither row is packed at the gap");
    if (nu < 3) CHECK(packedU, "the upper row of %d is spread", nu);
    if (nd > 0 && nd < 3) CHECK(packedD, "the lower row of %d is spread", nd);
    if (nu >= 3 && nd >= 3) CHECK(rowUp[0].x == rowDown[0].x, "the rows start at %d and %d", rowUp[0].x, rowDown[0].x);
    (void)widthOf;
    const int first = nd > 0 && rowDown[0].x < rowUp[0].x ? rowDown[0].x : rowUp[0].x;
    CHECK(L.left == first, "the signs start at %d, said %d", first, L.left);
    /* The split: no other in the list's order comes nearer at this gap. */
    {
        const int listN = nd + (nu - 1 - (L.sign[Check].empty() ? 0 : 1));
        const int fixedUp = f.timeW + (L.sign[Check].empty() ? 0 : CELL);
        const int fixedThings = 1 + (L.sign[Check].empty() ? 0 : 1);
        auto row = [&](int cells, int extra, int things) { return things == 0 ? 0 : cells * CELL + extra + L.gap * (things - 1); };
        const int kNow = listN - nd;
        auto diffAt = [&](int k) {
            const int d = row(k, fixedUp, k + fixedThings) - row(listN - k, 0, listN - k);
            return d < 0 ? -d : d;
        };
        for (int k = 0; k <= listN; ++k) {
            CHECK(diffAt(k) > diffAt(kNow) || (diffAt(k) == diffAt(kNow) && k >= kNow),
                  "the split at %d is nearer than at %d", k, kNow);
        }
    }
    }

    /* Nothing overlaps. */
    Box all[KINDS + 4];
    int m = 0;
    for (int s = 0; s < KINDS; ++s) if (!L.sign[s].empty()) all[m++] = L.sign[s];
    if (!L.time.empty()) all[m++] = L.time;
    if (!L.battery.empty()) all[m++] = L.battery;
    all[m++] = L.name;
    if (!L.id.empty()) all[m++] = L.id;
    for (int i = 0; i < m; ++i) {
        for (int j = i + 1; j < m; ++j) CHECK(!overlap(all[i], all[j]), "boxes %d and %d overlap", i, j);
        CHECK(all[i].x >= 0 && all[i].right() <= f.w && all[i].y >= L.top && all[i].y + all[i].h <= L.bottom,
              "box %d is outside the header", i);
    }

    /* The left part, the line and the signs. */
    int leftEnd = L.name.right();
    if (!L.id.empty() && L.id.right() > leftEnd) leftEnd = L.id.right();
    if (f.leftEnd > leftEnd) leftEnd = f.leftEnd;
    CHECK(L.lineX - leftEnd >= LINE_FREE, "the line is %d from the left part", L.lineX - leftEnd);
    CHECK(L.left - (L.lineX + 1) >= LINE_FREE, "the line is %d from the signs", L.left - (L.lineX + 1));
    CHECK(L.left - L.lineX <= LINE_MOST, "the line is %d from the signs", L.left - L.lineX);
    CHECK(L.lineY0 == L.top + LINE_END && L.lineY1 == L.bottom - LINE_END, "the line's ends");
    if (!L.id.empty()) {
        CHECK(L.id.x == L.name.x || L.id.x == L.name.right() + ID_AIR, "the ID is neither above nor beside the name");
        if (L.id.x == L.name.x) CHECK(L.id.cy() == L.upperCy, "the ID above the name is not on the upper row");
    }

    /* The name. */
    const int whole = L.caption ? f.nameCaptionW : f.nameTextW;
    if (L.textW < whole) ++cut;
    CHECK((L.textX >= L.name.x + 1 && L.textX + whole <= L.name.right()) || L.textW < whole,
          "the name stands out of its box");
    CHECK(L.fits == (L.textW >= whole), "fits says %d", L.fits);
    /* Only five columns of signs beside the mark on a 320 lying down leave
     * no room, and no console has them: only a tablet has both the phone
     * and the rotation lock. */
    if (!L.fits) CHECK(!f.tall && f.w < 341 && up >= 5, "the name cut with %d columns", up);

    /* Presses. */
    for (int s = 0; s < KINDS; ++s) {
        if (L.sign[s].empty()) { CHECK(L.press[s].empty(), "a press for sign %d that is not there", s); continue; }
        const Box& p = L.press[s];
        const Box& c = L.sign[s];
        CHECK(p.x <= c.x && p.right() >= c.right() && p.y <= c.y && p.y + p.h >= c.y + c.h, "press %d misses its sign", s);
        CHECK(p.x > L.lineX, "press %d reaches over the line", s);
        CHECK(p.y == L.top || p.y + p.h == L.bottom, "press %d reaches neither edge", s);
        for (int t = s + 1; t < KINDS; ++t) CHECK(!overlap(p, L.press[t]), "presses %d and %d overlap", s, t);
    }
}

int main() {
    static const int16_t WIDTHS[] = {240, 256, 288, 320, 341, 360, 384, 400, 427, 480, 512, 560, 600, 640};
    static const int16_t TIMES[] = {0, 28, 39};      // none, "1:11A", "12:48P" (2:36P is between)
    static const int16_t NAMES[][2] = {{11, 6}, {55, 30}, {99, 54}};   // 1, 5 and 9 letters, Text and Caption
    const uint16_t narrow = static_cast<uint16_t>((1u << Check) - 1u) & static_cast<uint16_t>(~signBit(Bluetooth));
    for (int tall = 0; tall < 2; ++tall) {
        for (int16_t w : WIDTHS) {
            if (!tall && w < 320) continue;   // nothing lies down narrower
            for (uint16_t sub = 0; sub <= narrow; ++sub) {
                if (sub & ~narrow) continue;
                for (int check = 0; check < 2; ++check) {
                    for (int id = 0; id < 2; ++id) {
                        for (int16_t t : TIMES) {
                            for (int batt = 0; batt < 2; ++batt) {
                                for (const auto& nm : NAMES) {
                                    Facts f;
                                    f.w = w;
                                    f.tall = tall != 0;
                                    f.signs = static_cast<uint16_t>(sub | (check ? signBit(Check) : 0) |
                                                                    (id ? signBit(Bluetooth) : 0));
                                    f.timeW = t;
                                    f.batteryW = batt ? BATTERY_MOST : 0;
                                    f.leftEnd = tall ? 0 : 117;
                                    f.nameX = tall ? 8 : 123;
                                    f.nameTextW = nm[0];
                                    f.nameCaptionW = nm[1];
                                    f.idW = id ? 31 : 0;
                                    one(f);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    std::printf("%ld layouts, %ld checks, %d failures; the name cut in %ld (no room at all)\n", layouts, checks,
                failures, cut);
    return failures == 0 ? 0 : 1;
}
