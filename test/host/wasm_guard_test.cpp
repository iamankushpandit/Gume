// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the limit on one call into a game from a card
// (src/wasm/WasmGuard.h) and of what a drawing call may be asked to do
// (src/wasm/WasmClip.h): a call is stopped past three seconds whatever asks,
// stays stopped until the next one, and no line or circle a game asks for
// costs more than the area it is drawn in.
//
//   g++ -std=c++17 -Wall -Wextra -Isrc test/host/wasm_guard_test.cpp -o /tmp/wasm_guard && /tmp/wasm_guard

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include "wasm/WasmClip.h"
#include "wasm/WasmGuard.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static int checks = 0;
static int failures = 0;

using WasmGuard::Guard;
using WasmGuard::LIMIT_MS;
using WasmGuard::YIELDS_PER_LOOK;

static void testGuard() {
    Guard g;
    uint32_t now = 1000;
    auto clock = [&] { return now; };

    /* Outside a call nothing is ever stopped. */
    now = 1000000;
    CHECK(!g.yield(clock));
    CHECK(!g.hostCall(now));

    /* Within the limit, every question is answered "go on". */
    g.begin(1000);
    now = 1000 + LIMIT_MS;
    bool any = false;
    for (int i = 0; i < 10 * YIELDS_PER_LOOK; ++i) any = any || g.yield(clock);
    CHECK(!any);
    CHECK(!g.hostCall(now));
    CHECK(!g.stopped());

    /* A loop that calls nothing is stopped within one look of the limit. */
    now = 1000 + LIMIT_MS + 1;
    int asked = 0;
    while (!g.yield(clock) && asked < 10 * YIELDS_PER_LOOK) ++asked;
    CHECK(asked < YIELDS_PER_LOOK);
    CHECK(g.stopped());
    /* And keeps being told to stop, by both questions, while it unwinds. */
    CHECK(g.yield(clock));
    CHECK(g.hostCall(now));
    g.end();
    CHECK(g.stopped());
    CHECK(!g.yield(clock));   // outside a call again

    /* The next call starts afresh. */
    g.begin(now);
    CHECK(!g.stopped());
    CHECK(!g.hostCall(now + LIMIT_MS));
    CHECK(g.hostCall(now + LIMIT_MS + 1));
    g.end();

    /* A host call alone, with no loop, is stopped at once past the limit. */
    g.begin(5);
    CHECK(g.hostCall(5 + LIMIT_MS + 1));
    g.end();

    /* millis() wrapping during a call does not stop it, nor keep it alive. */
    g.begin(0xFFFFFF00u);
    CHECK(!g.hostCall(0x00000100u));                  // 512 ms later
    CHECK(g.hostCall(0xFFFFFF00u + LIMIT_MS + 1));    // wrapped, and past
    g.end();

    /* The clock is read only once in YIELDS_PER_LOOK questions. */
    g.begin(0);
    int reads = 0;
    auto counted = [&] { ++reads; return uint32_t{0}; };
    for (int i = 0; i < 4 * YIELDS_PER_LOOK; ++i) g.yield(counted);
    CHECK(reads == 4);
    g.end();
}

/* Waiting for a slow card is not charged to the game, up to a bound. */
static void testCardWait() {
    using WasmGuard::CARD_WAIT_MS;
    Guard g;
    /* One slow save, and the game still has its three seconds. */
    g.begin(1000);
    g.waitBegins(1500);
    g.waitEnds(1500 + 4000);
    CHECK(!g.hostCall(1500 + 4000));
    CHECK(!g.hostCall(1000 + 4000 + LIMIT_MS));
    CHECK(g.hostCall(1000 + 4000 + LIMIT_MS + 1));
    g.end();

    /* Nothing but saves: stopped once the bound and the limit are spent. */
    for (uint32_t each : {10u, 700u, 4000u}) {
        g.begin(0);
        uint32_t now = 0;
        while (!g.hostCall(now) && now < 60000) {
            g.waitBegins(now);
            now += each;
            g.waitEnds(now);
        }
        CHECK(now > LIMIT_MS + CARD_WAIT_MS && now <= LIMIT_MS + CARD_WAIT_MS + each);
        g.end();
    }

    /* A wait longer than the bound is charged for the rest of it. */
    g.begin(0);
    g.waitBegins(0);
    g.waitEnds(CARD_WAIT_MS + LIMIT_MS + 1);
    CHECK(g.hostCall(CARD_WAIT_MS + LIMIT_MS + 1));
    g.end();

    /* The next call has the whole bound again, and millis() may wrap. */
    g.begin(0xFFFFFF00u);
    g.waitBegins(0xFFFFFF80u);
    g.waitEnds(0xFFFFFF80u + CARD_WAIT_MS);
    CHECK(!g.hostCall(0xFFFFFF00u + CARD_WAIT_MS + LIMIT_MS));
    g.end();
}

/* The bytes to a question that tools/wasm3_patch.py puts into wasm3, read
 * from it, and 0 if a copy or a fill is no longer among its edits. That
 * wasm3 then asks is wasm/stuck/check.py's to show. */
static uint32_t bytesPerQuestion() {
    std::ifstream in("tools/wasm3_patch.py");
    std::stringstream all;
    all << in.rdbuf();
    const std::string text = all.str();
    if (text.find("COPY_MOVE_OLD, COPY_MOVE_NEW)") == std::string::npos) return 0;
    if (text.find("FILL_OLD, FILL_NEW)") == std::string::npos) return 0;
    const std::string name = "\nBYTES_PER_QUESTION = ";
    const size_t at = text.find(name);
    return at == std::string::npos ? 0 : static_cast<uint32_t>(std::atoi(text.c_str() + at + name.size()));
}

/* As many as the patch has a copy or a fill of `bytes` ask. */
static void testBigCopies() {
    const uint32_t per = bytesPerQuestion();
    CHECK(per != 0);
    if (!per) return;
    auto questions = [per](uint32_t bytes) { return 1 + bytes / per; };
    /* 48 KB a copy, two milliseconds each on a board: a loop with a hundred
     * of them in its body is stopped a moment past the limit, not after 256
     * turns, which would be 51 seconds. */
    Guard g;
    g.begin(0);
    uint32_t now = 0;
    auto clock = [&] { return now; };
    bool stopped = false;
    for (int turn = 0; turn < 256 && !stopped; ++turn) {
        for (int c = 0; c < 100 && !stopped; ++c) {
            for (uint32_t q = questions(48 * 1024); q && !stopped; --q) stopped = g.yield(clock);
            if (!stopped) now += 2;
        }
    }
    CHECK(stopped);
    CHECK(now > LIMIT_MS && now < LIMIT_MS + 50);
}

/* One call of 4096 rectangles the size of the area paints a few of them. */
static void testBatch() {
    WasmClip::Batch whole(320, 210);
    int painted = 0;
    while (painted < 4096 && whole.take(320, 210)) ++painted;
    CHECK(painted == WasmClip::BATCH_AREAS);
    CHECK(!whole.take(1, 1));   // over is over

    /* A background, 300 sprites' worth and a border: nothing is lost. */
    WasmClip::Batch usual(320, 210);
    bool all = usual.take(320, 210);
    for (int i = 0; i < 300; ++i) all = all && usual.take(20, 20);
    CHECK(all);

    /* The largest area a console has, in 64 bits. */
    WasmClip::Batch tv(3840, 2000);
    painted = 0;
    while (painted < 4096 && tv.take(3840, 2000)) ++painted;
    CHECK(painted == WasmClip::BATCH_AREAS);
}

static void testRect() {
    int32_t x = -10, y = 5, w = 50, h = 2147483647;
    CHECK(WasmClip::rect(x, y, w, h, 320, 200));
    CHECK(x == 0 && y == 5 && w == 40 && h == 195);

    /* A width near 2^31 from a positive x must not wrap past the clip. */
    x = 100; y = 0; w = 2147483600; h = 10;
    CHECK(WasmClip::rect(x, y, w, h, 320, 200));
    CHECK(x == 100 && w == 220);

    x = 400; y = 0; w = 10; h = 10;
    CHECK(!WasmClip::rect(x, y, w, h, 320, 200));
    x = 0; y = 0; w = 0; h = 10;
    CHECK(!WasmClip::rect(x, y, w, h, 320, 200));
    x = -2147483647 - 1; y = 0; w = 2147483647; h = 10;
    CHECK(!WasmClip::rect(x, y, w, h, 320, 200));
}

static void testLine() {
    /* A line near the area is left as it is. */
    int32_t x0 = -50, y0 = 10, x1 = 400, y1 = 150;
    CHECK(WasmClip::line(x0, y0, x1, y1, 320, 200));
    CHECK(x0 == -50 && y0 == 10 && x1 == 400 && y1 == 150);

    /* The review's line: two billion pixels along the top row. */
    x0 = 0; y0 = 0; x1 = 2147483647; y1 = 0;
    CHECK(WasmClip::line(x0, y0, x1, y1, 320, 200));
    CHECK(x0 == 0 && y0 == 0 && x1 == 319 && y1 == 0);

    /* Both ends far out, crossing the area corner to corner. */
    x0 = -1000000000; y0 = -1000000000; x1 = 1000000000; y1 = 1000000000;
    CHECK(WasmClip::line(x0, y0, x1, y1, 200, 200));
    CHECK(x0 == 0 && y0 == 0 && x1 == 199 && y1 == 199);

    /* Far out and missing the area altogether. */
    x0 = -2000000000; y0 = 500; x1 = 2000000000; y1 = 500;
    CHECK(!WasmClip::line(x0, y0, x1, y1, 320, 200));

    /* Whatever comes back is a short line inside the area. */
    const int32_t big[] = {-2147483647 - 1, -1000000, -1, 0, 7, 319, 5000000, 2147483647};
    for (int32_t a : big)
        for (int32_t b : big)
            for (int32_t c : big)
                for (int32_t d : big) {
                    int32_t p = a, q = b, r = c, s = d;
                    if (!WasmClip::line(p, q, r, s, 320, 200)) continue;
                    const bool inside = p >= -320 && p <= 640 && r >= -320 && r <= 640 && q >= -200 &&
                                        q <= 400 && s >= -200 && s <= 400;
                    CHECK(inside);
                }
}

static void testDisc() {
    using WasmClip::Disc;
    CHECK(WasmClip::disc(10, 10, -1, 320, 200) == Disc::Nothing);
    CHECK(WasmClip::disc(10, 10, 5, 320, 200) == Disc::Driver);
    CHECK(WasmClip::disc(-100, 10, 5, 320, 200) == Disc::Nothing);
    CHECK(WasmClip::disc(2147483647, 2147483647, 2147483647, 320, 200) != Disc::Driver);
    /* The review's circle: radius 2^30 is drawn a row at a time. */
    CHECK(WasmClip::disc(10, 10, 1 << 30, 320, 200) == Disc::Rows);

    /* A huge circle round the area covers every row whole. */
    int32_t from = -1, to = -1;
    for (int32_t y = 0; y < 200; ++y) {
        CHECK(WasmClip::row(10, 10, 1 << 30, y, 320, from, to));
        CHECK(from == 0 && to == 319);
    }
    /* A huge circle whose edge crosses the area: a straight-ish edge, and
     * every span inside the area. */
    const int32_t r = 1 << 30;
    const int32_t cx = -r + 100;   // its right edge is near x = 100
    for (int32_t y = 0; y < 200; ++y) {
        if (!WasmClip::row(cx, 100, r, y, 320, from, to)) continue;
        CHECK(from == 0);
        CHECK(to >= 95 && to <= 100);
    }
    /* A row above a small circle has none of it. */
    CHECK(!WasmClip::row(50, 50, 10, 30, 320, from, to));
    CHECK(WasmClip::row(50, 50, 10, 50, 320, from, to));
    CHECK(from == 40 && to == 60);
}

/* A game in pieces: its clock never runs backwards, whatever a wait is said
 * to have been and wherever the console's own clock stands, and no more than
 * five seconds of waiting are taken out. */
static void testWaitedClock() {
    for (uint32_t start : {0u, 5u, 0xFFFFFF00u, 0xFFFFFFFFu, 0x80000000u}) {
        WasmGuard::WaitedClock c;
        c.begin();
        const uint32_t began = c.at(start);
        c.waited(400);
        CHECK(c.at(start + 400) - began == 0);
        CHECK(c.at(start + 900) - began == 500);
        c.waited(7000000);
        CHECK(c.at(start + 7000900) - began == 2000900);
        c.waited(0xFFFFFFFFu);
        CHECK(c.at(start + 9000900) - began == 4000900);
        c.begin();
        CHECK(c.at(start) == start);
    }
}

int main() {
    testWaitedClock();
    testGuard();
    testCardWait();
    testBigCopies();
    testBatch();
    testRect();
    testLine();
    testDisc();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
