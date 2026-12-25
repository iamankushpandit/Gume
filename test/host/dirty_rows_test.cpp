// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of which rows a present converts (host/src/HostDirtyRows.h):
// the first frame is all of it, an unchanged frame is none of it, a change is
// its own span in both buffers, and a rectangle marked in one buffer is that
// buffer's alone.
//
// Run by CI (tools/run_host_tests.py), not by pio test. From the repository root:
//   g++ -std=c++17 -Wall -Wextra -Ihost/src test/host/dirty_rows_test.cpp -o /tmp/dirty_rows && /tmp/dirty_rows

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "HostDirtyRows.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

namespace {

int dirtyRows(const HostDirty::Tracker& t, int slot) {
    int rows = 0, x0 = 0, x1 = 0;
    for (int y = 0; y < t.height(); ++y) rows += t.row(slot, y, x0, x1) ? 1 : 0;
    return rows;
}

}   // namespace

int main() {
    constexpr int W = 64, H = 48;
    std::vector<uint16_t> frame(W * H, 0x1234);
    HostDirty::Tracker t;
    t.reset(W, H);
    int a = 0, b = 0;
    const int bufA = 0, bufB = 0;
    a = t.slotFor(&bufA);
    b = t.slotFor(&bufB);
    CHECK(a != b);
    CHECK(t.slotFor(&bufA) == a);

    /* Everything, the first time. */
    CHECK(t.diff(frame.data()) == H);
    CHECK(dirtyRows(t, a) == H && dirtyRows(t, b) == H);
    t.clean(a);
    t.clean(b);

    /* An unchanged frame: nothing. */
    CHECK(t.diff(frame.data()) == 0);
    CHECK(dirtyRows(t, a) == 0 && dirtyRows(t, b) == 0);

    /* Two pixels on one row: that row, from the first to the last, in both. */
    frame[10 * W + 5] = 1;
    frame[10 * W + 20] = 2;
    CHECK(t.diff(frame.data()) == 1);
    int x0 = 0, x1 = 0;
    CHECK(t.row(a, 10, x0, x1) && x0 == 5 && x1 == 20);
    CHECK(t.row(b, 10, x0, x1) && x0 == 5 && x1 == 20);
    CHECK(dirtyRows(t, a) == 1);
    t.clean(a);
    /* The other buffer still owes it, and a second diff of the same frame
     * finds nothing new. */
    CHECK(t.diff(frame.data()) == 0);
    CHECK(dirtyRows(t, a) == 0 && dirtyRows(t, b) == 1);

    /* A ring drawn into one buffer, then moved off it: that buffer only,
     * cut to the frame. */
    t.clean(b);
    t.markIn(a, -3, 40, 10, 20);
    CHECK(dirtyRows(t, a) == H - 40 && dirtyRows(t, b) == 0);
    CHECK(t.row(a, 40, x0, x1) && x0 == 0 && x1 == 6);

    /* A buffer not seen before is all to do. */
    const int bufC = 0;
    const int c = t.slotFor(&bufC);
    CHECK(dirtyRows(t, c) == H);

    std::printf("dirty_rows_test: all passed\n");
    return 0;
}
