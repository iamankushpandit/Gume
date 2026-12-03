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
// pages its titles reach; the rail takes a second column only when one would
// make its letters too small for the selector; and a finger anywhere on a
// letter, or past either end of a column, finds the right one.

#include "ui/LetterRail.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace R = LetterRail;

static int failures = 0;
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
            if (h / ((n + 1) / 2) >= R::MIN_PITCH) {
                CHECK(g.cellH >= R::MIN_PITCH, "pitch %d at %d/%u", g.cellH, h, n);
            }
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

int main() {
    testSort();
    testIndex();
    testGeometry();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("letter_rail_test: all passed\n");
    return 0;
}
