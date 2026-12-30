// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: likho

// Host-side test of the barakhadi's rules and places: src/games/LikhoRows.h
// and src/games/LikhoRowLayout.h.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -Wno-overloaded-virtual "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/likho_rows_test.cpp -o likho_rows_test
//
// A row is written once every sign of it is, in any order, and only once; one
// left in the middle opens again at its sign; another row does not take over
// what was written of it; the next letter is the first not written yet, round
// to the beginning; and what was stored by nobody, by another version or for
// a longer row is never trusted. On every hand, both ways up, no box lies on
// another, on a tab or off the panel, and each is large enough to press.

#include "games/LikhoRowLayout.h"
#include "games/LikhoRows.h"

#include <cstdio>
#include <vector>

using namespace LikhoRows;

static int failures = 0, checks = 0;
#define CHECK(cond, ...)                        \
    do {                                        \
        ++checks;                               \
        if (!(cond)) {                          \
            ++failures;                         \
            printf("FAIL line %d: ", __LINE__); \
            printf(__VA_ARGS__);                \
            printf("\n");                       \
        }                                       \
    } while (0)

constexpr uint8_t ROWS = 37;
static uint8_t signsIn(uint8_t row) { return row % 2 ? 12 : 13; }

static void rules() {
    Place p = fresh();
    CHECK(offered(p, ROWS, signsIn(0)) == 0, "a new player is not offered the first row");
    openRow(p, 0, 13);
    for (int s = 12; s >= 0; --s) {   // backwards: the order does not matter
        CHECK(!isDone(p, 0) && missed(p, 13) == 0, "done before its last sign");
        CHECK(wrote(p, static_cast<uint8_t>(s), 13) == (s == 0), "sign %d", s);
    }
    CHECK(isDone(p, 0) && doneCount(p, ROWS) == 1 && missed(p, 13) == NO_SIGN, "the row is not done");
    CHECK(!wrote(p, 4, 13), "a sign written once more finishes the row again");
    CHECK(offered(p, ROWS, 13) == 1 && after(p, 0, ROWS) == 1, "the second row is not next");

    /* Written again, a row begins at the beginning and stays done. */
    openRow(p, 0, 13);
    CHECK(p.sign == 0 && p.written[0] == 0 && isDone(p, 0), "a row to write again");

    /* Left in the middle and come back to. */
    openRow(p, 5, 12);
    wrote(p, 0, 12);
    wrote(p, 1, 12);
    p.sign = 2;
    CHECK(offered(p, ROWS, 12) == 5, "the row under way is not offered");
    openRow(p, 5, 12);
    CHECK(p.sign == 2 && p.written[5] == 3, "the row under way began again");
    openRow(p, 6, 13);
    CHECK(p.row == 6 && p.sign == 0 && p.written[6] == 0, "a row began with another's signs");
    wrote(p, 1, 13);
    openRow(p, 5, 12);
    CHECK(p.row == 5 && p.sign == 2 && p.written[5] == 3, "a look at another letter lost the row");
    openRow(p, 6, 13);
    CHECK(p.sign == 0 && p.written[6] == 2, "a sign passed by is not where the row goes on");

    /* Every row written in turn, from the middle: each comes up once. */
    Place q = fresh();
    uint8_t row = 20;
    for (int i = 0; i < ROWS; ++i) {
        CHECK(!isDone(q, row), "row %d twice", row);
        openRow(q, row, signsIn(row));
        for (uint8_t s = 0; s < signsIn(row); ++s) wrote(q, s, signsIn(row));
        row = after(q, row, ROWS);
    }
    CHECK(doneCount(q, ROWS) == ROWS && after(q, 36, ROWS) == 0, "after the last row");
}

static void stored() {
    Place p = fresh();
    p.row = 3, p.sign = 7, p.open = 1, p.written[3] = 0x7F, p.done[0] = 5;
    const Place same = restored(p, ROWS, signsIn);
    CHECK(same.row == 3 && same.sign == 7 && same.open == 1 && same.written[3] == 0x7F && same.done[0] == 5, "a good place was changed");
    CHECK(restored(Place{}, ROWS, signsIn).version == VERSION, "nothing stored");
    Place old = p;
    old.version = 9;
    CHECK(doneCount(restored(old, ROWS, signsIn), ROWS) == 0, "another version was believed");
    for (int bad = 0; bad < 3; ++bad) {
        Place b = p;
        if (bad == 0) b.row = ROWS;
        if (bad == 1) b.sign = 12;
        if (bad == 2) b.written[3] = 0x1000;
        const Place r = restored(b, ROWS, signsIn);
        CHECK(r.done[0] == 5 && r.written[3] == (bad == 2 ? 0 : 0x7F), "bad place %d", bad);
        if (bad < 2) CHECK(r.row == 0 && r.sign == 0 && r.open == 0, "bad place %d", bad);
    }
}

static bool apart(const Rect& a, const Rect& b) {
    return a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y;
}

static void places() {
    using namespace LikhoRowLayout;
    constexpr int16_t BAR = 28;   // the top bar
    for (int up = 0; up < 2; ++up) for (int hand = 0; hand <= 3; ++hand) {
        const int16_t w = up ? 240 : 320, h = up ? 320 : 240;
        const auto who = static_cast<TracingHand::Hand>(hand);
        const Screen s = screenFor(w, h, who);
        const auto l = LetterTracerLayout::layoutFor(w, h, who);
        for (int done = 0; done < 2; ++done) {
            std::vector<Rect> all{s.heading};
            for (uint8_t t = 0; t < 4; ++t) all.push_back(LetterTracerLayout::setTabRect(l, t));
            if (done) {
                for (uint8_t i = 0; i < 13; ++i) all.push_back(signBox(s, i));
                all.insert(all.end(), {s.next, s.letters, s.again});
            } else {
                for (uint8_t i = 0; i < ROWS; ++i) all.push_back(letterBox(s, i));
            }
            for (size_t a = 0; a < all.size(); ++a) {
                const Rect& r = all[a];
                CHECK(r.x >= 0 && r.y >= BAR && r.x + r.w <= w && r.y + r.h <= h, "%s, hand %d, %s: box %zu leaves the panel",
                      up ? "upright" : "lying", hand, done ? "row" : "letters", a);
                CHECK(r.w >= 18 && r.h >= 18, "box %zu is %d x %d", a, r.w, r.h);
                for (size_t b = 0; b < a; ++b) CHECK(apart(r, all[b]), "%s, hand %d, %s: boxes %zu and %zu", up ? "upright" : "lying", hand, done ? "row" : "letters", b, a);
            }
        }
    }
}

int main() {
    rules();
    stored();
    places();
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
