// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the selector ring's spans (host/src/HostRingSpans.h):
// a square outline is exactly its band, a rounded one keeps its thickness
// round the corners, no pixel is painted twice, and the clip holds.
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Ihost/src test/host/ring_spans_test.cpp -o /tmp/ring_spans && /tmp/ring_spans

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "HostRingSpans.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

namespace {

constexpr int W = 80, H = 60;
int grid[H][W];

void paint(const HostRing::Span* s, int n) {
    std::memset(grid, 0, sizeof(grid));
    for (int i = 0; i < n; ++i) {
        for (int y = s[i].y; y < s[i].y + s[i].h; ++y) {
            for (int x = s[i].x; x < s[i].x + s[i].w; ++x) {
                CHECK(x >= 0 && x < W && y >= 0 && y < H);
                ++grid[y][x];
            }
        }
    }
}

}   // namespace

int main() {
    HostRing::Span spans[512];

    /* Square: exactly the band, once. */
    int n = HostRing::outline(10, 10, 30, 20, 0, 3, 1, 0, 0, W - 1, H - 1, spans, 0, 512);
    paint(spans, n);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            const bool inBox = x >= 10 && x < 40 && y >= 10 && y < 30;
            const bool inHole = x >= 13 && x < 37 && y >= 13 && y < 27;
            CHECK(grid[y][x] == (inBox && !inHole ? 1 : 0));
        }
    }
    /* Straight edges are one rectangle each, not a span a row. */
    CHECK(n <= 8);

    /* Rounded: corners cut, sides whole, nothing twice, the middle empty. */
    n = HostRing::outline(10, 10, 40, 30, 9, 3, 1, 0, 0, W - 1, H - 1, spans, 0, 512);
    paint(spans, n);
    CHECK(grid[10][10] == 0);                     // the corner is off
    CHECK(grid[10][49] == 0 && grid[39][10] == 0 && grid[39][49] == 0);
    CHECK(grid[25][10] == 1 && grid[25][12] == 1 && grid[25][13] == 0);   // left side, 3 thick
    CHECK(grid[10][30] == 1 && grid[12][30] == 1 && grid[13][30] == 0);   // top, 3 thick
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) CHECK(grid[y][x] <= 1);
    }
    for (int y = 16; y < 34; ++y) {
        for (int x = 16; x < 44; ++x) CHECK(grid[y][x] == 0);
    }
    /* Round the corner the band is never thinner than the straight sides
     * would have it less a pixel of rounding, nor open: along the diagonal
     * from the corner, the ring is crossed. */
    int crossed = 0;
    for (int k = 0; k < 15; ++k) crossed += grid[10 + k][10 + k];
    CHECK(crossed >= 2);

    /* Clipped: nothing outside the clip. */
    n = HostRing::outline(-5, -5, 30, 20, 6, 2, 1, 0, 0, 19, 9, spans, 0, 512);
    paint(spans, n);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            if (x > 19 || y > 9) CHECK(grid[y][x] == 0);
        }
    }

    /* A radius past half the box is held to it, and a band past half the
     * box fills it without painting anything twice. */
    n = HostRing::outline(0, 0, 10, 10, 40, 8, 1, 0, 0, W - 1, H - 1, spans, 0, 512);
    paint(spans, n);
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) CHECK(grid[y][x] <= 1);
    }

    /* The count is bounded by max. */
    n = HostRing::outline(0, 0, 70, 50, 20, 2, 1, 0, 0, W - 1, H - 1, spans, 0, 5);
    CHECK(n == 5);

    std::printf("ring_spans_test: all passed\n");
    return 0;
}
