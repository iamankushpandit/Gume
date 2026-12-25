// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of src/ui/LetterRail.h: the launcher's A-Z rail.
//
// Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/letter_rail_test.cpp -o letter_rail_test && ./letter_rail_test
//
// Titles sort by letter regardless of case with anything else last; the
// index holds each letter once, at its first title; a letter is lit on the
// pages its titles reach; every stop, for any number of them on any panel, is
// a box the d-pad's selector takes for a control (SMALLEST_CONTROL in both
// recorders), clear of its neighbours, and the rail takes another column only
// when one fewer would not do; the arrows go from the tiles to the rail, over
// all of it and back; and a finger anywhere on a letter, or past either end of
// a column, finds the right one.

#include "ui/FocusMath.h"
#include "ui/LetterRail.h"
#include "ui/RingColour.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace R = LetterRail;

static int failures = 0;
static int SELECTOR_SEES = 0;   // the smallest control the selector stops on
#define CHECK(cond, ...)                                         \
    do {                                                         \
        if (!(cond)) {                                           \
            ++failures;                                          \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);     \
            std::printf(__VA_ARGS__);                            \
            std::printf("\n");                                   \
        }                                                        \
    } while (0)

static void testSort() {
    std::vector<const char*> t = {"tic-Tac-Toe", "About", "2048", "GRE Words", "Go",
                                  "go fish", "Math", "Mancala", "Ludo"};
    std::sort(t.begin(), t.end(), [](const char* a, const char* b) { return R::compareTitles(a, b) < 0; });
    const char* want[] = {"About", "Go", "go fish", "GRE Words", "Ludo", "Mancala", "Math",
                          "tic-Tac-Toe", "2048"};
    for (size_t i = 0; i < t.size(); ++i) {
        CHECK(std::strcmp(t[i], want[i]) == 0, "position %zu: %s, wanted %s", i, t[i], want[i]);
    }
    CHECK(R::keyOf("2048") == '#', "digit files under #");
    CHECK(R::keyOf("about") == 'A', "lower case files under its capital");
    CHECK(R::compareTitles("Abc", "abc") == 0, "case does not matter");
}

static void testIndex() {
    const char* t[] = {"About", "Calendar", "Chess", "Circuits", "Dice", "Mancala", "Math", "Maze",
                       "Memory", "Mosaic"};
    R::Index idx;
    idx.build(10, [&](uint8_t i) { return R::keyOf(t[i]); });
    CHECK(idx.count == 4, "four letters, got %u", idx.count);
    CHECK(idx.letter[1] == 'C' && idx.first[1] == 1, "C starts at 1");
    CHECK(idx.letter[3] == 'M' && idx.first[3] == 5, "M starts at 5");
    // Six to a page: M's titles run 5..9, on pages 0 and 1.
    CHECK(idx.pageOf(3, 6) == 0, "M opens page 0");
    CHECK(idx.onPage(3, 0, 6, 10) && idx.onPage(3, 1, 6, 10), "M is lit on both pages");
    CHECK(!idx.onPage(0, 1, 6, 10), "A is not on page 1");
    CHECK(idx.pageOf(9, 6) == 0, "a slot past the end is page 0");

    // System apps after the games, behind one stop.
    const char keys[] = {'A', 'C', 'C', R::SYSTEM, R::SYSTEM};
    R::Index sys;
    sys.build(5, [&](uint8_t i) { return keys[i]; });
    CHECK(sys.count == 3 && sys.letter[2] == R::SYSTEM && sys.first[2] == 3, "one SYSTEM stop at 3");
}

static void testGeometry() {
    // 17 letters in 144px -- the 2.8-inch panel in landscape -- need two columns.
    CHECK(R::Geometry::colsFor(144, 17) == 2, "two columns at 144px");
    // 17 letters in 228px -- the 4-inch -- fit in one.
    CHECK(R::Geometry::colsFor(228, 17) == 1, "one column at 228px");
    for (int16_t h = 60; h <= 900; h += 7) {
        for (uint8_t n = 1; n <= R::MAX_LETTERS; ++n) {
            const R::Geometry g = R::Geometry::fit(300, 50, h, 14, n);
            CHECK(g.cols == R::Geometry::colsFor(h, n), "colsFor agrees with fit at %d/%u", h, n);
            CHECK(g.cols * g.rows >= n, "every letter has a cell at %d/%u", h, n);
            CHECK(g.height() <= h, "the rail fits its height at %d/%u", h, n);
            for (uint8_t s = 0; s < n; ++s) {
                int16_t x, y, w, hh;
                g.cell(s, x, y, w, hh);
                CHECK(g.letterAt(static_cast<int16_t>(x + w / 2), static_cast<int16_t>(y + hh / 2), 0) == s,
                      "centre of %u finds it at %d/%u", s, h, n);
            }
            CHECK(g.letterAt(305, static_cast<int16_t>(g.y - 3), 4) == 0, "above the rail is the first");
            CHECK(g.letterAt(250, static_cast<int16_t>(g.y + 2), 4) == -1, "off to the side is nothing");
        }
    }
}

/* The number after `name` in a source file: the layouts' own constants, so a
 * change to one changes the test. */
static int numberAfter(const char* path, const char* name) {
    std::ifstream in(path);
    std::stringstream all;
    all << in.rdbuf();
    const std::string source = all.str();
    const size_t at = source.find(name);
    CHECK(at != std::string::npos, "no %s in %s", name, path);
    return at == std::string::npos ? 0 : std::atoi(source.c_str() + at + std::strlen(name));
}

/* Every stop of one rail as the selector sees it, beside a grid of tiles. */
static void checkRail(int16_t areaH, int16_t cellW, uint8_t n, bool arrows) {
    const R::Geometry g = R::Geometry::fit(300, 56, areaH, cellW, n);
    CHECK(g.cols == 1 || areaH / ((n + g.cols - 2) / (g.cols - 1)) < R::MIN_PITCH,
          "%u columns where %u would do at %d/%u", g.cols, g.cols - 1, areaH, n);
    /* Two columns of three tiles left of it, and the stops after them. */
    FocusMath::Box all[6 + R::MAX_LETTERS];
    const int tileH = (areaH - 16) / 3;
    for (int t = 0; t < 6; ++t) {
        all[t].x0 = static_cast<int16_t>(t % 2 ? 154 : 8);
        all[t].x1 = static_cast<int16_t>(all[t].x0 + 137);
        all[t].y0 = static_cast<int16_t>(56 + t / 2 * (tileH + 8));
        all[t].y1 = static_cast<int16_t>(all[t].y0 + tileH - 1);
    }
    for (int kind = 0; kind < 3; ++kind) {   // a glyph; a letter on a board; a letter elsewhere
        for (uint8_t s = 0; s < n; ++s) {
            const R::Geometry::Box b = g.box(s, kind > 0, kind == 1);
            CHECK(b.w >= SELECTOR_SEES && b.h >= SELECTOR_SEES, "stop %u is %dx%d at %d/%u", s, b.w, b.h,
                  areaH, n);
            int16_t x, y, w, h;
            g.cell(s, x, y, w, h);
            CHECK(b.x > x && b.y > y && b.x + b.w <= x + w && b.y + b.h <= y + h,
                  "stop %u touches the next at %d/%u", s, areaH, n);
            /* Font 1's capitals are 7 rows, drawn where drawRail() puts them:
             * the selector's ring and its keyline stay off them. */
            const int ring = RingColour::rows(b.w, b.h) + 1;
            const int ink = (b.h + 1) / 2 - 4;
            CHECK(kind == 0 || b.font != 1 || (ink >= ring && ink + 7 <= b.h - ring),
                  "the ring is on the letter in a %dx%d box", b.w, b.h);
            FocusMath::Box& f = all[6 + s];
            f.x0 = b.x;
            f.y0 = b.y;
            f.x1 = static_cast<int16_t>(b.x + b.w - 1);
            f.y1 = static_cast<int16_t>(b.y + b.h - 1);
        }
        if (!arrows) continue;
        const int count = 6 + n;
        /* A rail of a few stops is a short one in the middle, level with the
         * middle row alone. */
        for (int row = 0; row < 3; ++row) {
            const FocusMath::Box& tile = all[row * 2 + 1];
            if (all[6].y0 > tile.y1 || all[6 + (n < g.rows ? n : g.rows) - 1].y1 < tile.y0) continue;
            const int to = FocusMath::step(all, count, tile, 1, 0);
            CHECK(to >= 6, "right from tile row %d is not the rail at %d/%u", row, areaH, n);
            const int back = to >= 6 ? FocusMath::step(all, count, all[to], -1, 0) : -1;
            CHECK(back >= 0 && back < 6, "left from the rail is not a tile at %d/%u", areaH, n);
        }
        /* From the first stop, the arrows reach every other. */
        std::vector<bool> seen(count, false);
        std::vector<int> todo{6};
        seen[6] = true;
        while (!todo.empty()) {
            const int at = todo.back();
            todo.pop_back();
            for (const auto& d : {std::pair<int, int>{0, -1}, {0, 1}, {-1, 0}, {1, 0}}) {
                const int to = FocusMath::step(all, count, all[at], d.first, d.second);
                if (to >= 0 && !seen[to]) {
                    seen[to] = true;
                    todo.push_back(to);
                }
            }
        }
        for (int i = 0; i < count; ++i) CHECK(seen[i], "%d cannot be reached at %d/%u", i, areaH, n);
    }
}

static void testStops() {
    SELECTOR_SEES = numberAfter("src/ui/FocusRecorder.cpp", "SMALLEST_CONTROL = ");
    CHECK(SELECTOR_SEES == numberAfter("host/src/HostTftFocus.cpp", "SMALLEST_CONTROL = "),
          "the two recorders differ");
    CHECK(SELECTOR_SEES > 0 && SELECTOR_SEES <= R::SMALLEST_STOP, "the selector wants %d", SELECTOR_SEES);
    const char* const LAYOUT = "src/ui/LauncherLayout.cpp";
    const int around = numberAfter(LAYOUT, "FOOTER_H = ") + 2 * numberAfter("src/ui/LauncherLayout.h", "TILE_GAP = ");
    const int wide = numberAfter(LAYOUT, "LAUNCHER_HEADER_H_WIDE = ") + around;
    const int tall = numberAfter(LAYOUT, "LAUNCHER_HEADER_H_TALL = ") + around;
    /* From the smallest panel there is, 320x240, both ways up. The arrows are
     * walked on every eighth, which has each real one in it. */
    for (int side = 240; side <= 800; ++side) {
        const int16_t cellW = R::columnWidth(static_cast<int16_t>(side));
        for (uint8_t n = 1; n <= R::MAX_LETTERS; ++n) {
            checkRail(static_cast<int16_t>(side - wide), cellW, n, side % 8 == 0);
            checkRail(static_cast<int16_t>(side * 4 / 3 - tall), cellW, n, side % 8 == 0);
        }
    }
}

int main() {
    testSort();
    testIndex();
    testGeometry();
    testStops();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("letter_rail_test: all passed\n");
    return 0;
}
