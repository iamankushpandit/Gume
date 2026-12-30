// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// A picture's row reaches the panel where every other pixel does.
//
// Flags, atoms and Word Search's pictures are handed to the PC build's panel a
// row of real pixels at a time (TFT_eSPI::solidRow(), host/src/HostTft.cpp),
// which works out once what the other drawing asks of every pixel: which way
// up the screen is, the viewport and the notice's paint clip. So each row here
// is drawn both ways, in all four rotations, and a real pixel must be there
// exactly where drawPixel() draws the logical one it falls in.
//
//   g++ -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -D_GLIBCXX_ASSERTIONS -ffunction-sections -fdata-sections -Wl,--gc-sections -DGUME_BOARD_HEADER='"boards/host.h"' -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/fine_row_test.cpp host/src/HostTft.cpp host/src/HostTftFocus.cpp host/src/HostTftShapes.cpp -o fine_row_test && ./fine_row_test

#include <TFT_eSPI.h>

#include <cstdio>
#include <vector>

#include "HostPlatform.h"

namespace {
constexpr int W = 24, H = 16, SCALE = 3;
int failures = 0;
}   // namespace

int HostPlatform::panelWidth() { return W; }
int HostPlatform::panelHeight() { return H; }
int HostPlatform::panelScale() { return SCALE; }
void HostPlatform::attachPanel(TFT_eSPI*) {}

/* Where real pixel (px, py) of the turned screen is in the frame. */
static int place(int rotation, int px, int py) {
    constexpr int PW = W * SCALE, PH = H * SCALE;
    switch (rotation) {
        case 1: return py * PW + px;
        case 3: return (PH - 1 - py) * PW + PW - 1 - px;
        case 2: return px * PW + PW - 1 - py;
        default: return (PH - 1 - px) * PW + py;
    }
}

int main() {
    const struct { int x, y, w, h; bool datum; } VIEWS[] = {
        {0, 0, 99, 99, false}, {3, 2, 9, 7, false}, {3, 2, 9, 7, true}, {-4, 5, 40, 3, false}};
    const struct { bool on; int x, y, w, h; } CLIPS[] = {{false, 0, 0, 0, 0}, {true, 0, 0, 24, 11}, {true, 5, 4, 6, 30}};
    int drawn = 0;
    for (int rotation = 0; rotation < 4; ++rotation) {
        for (const auto& v : VIEWS) {
            for (const auto& c : CLIPS) {
                TFT_eSPI one, row;
                for (TFT_eSPI* t : {&one, &row}) {
                    t->begin();
                    t->setRotation(static_cast<uint8_t>(rotation));
                    t->setViewport(v.x, v.y, v.w, v.h, v.datum);
                    if (c.on) t->setPaintClip(c.x, c.y, c.w, c.h);
                }
                for (int y = -2; y < W + 2; ++y) {
                    for (int x = -2; x < W + 2; ++x) one.drawPixel(x, y, 0xFFFF);
                }
                /* A row that starts before the screen and ends past it. */
                const int from = -SCALE - 1, count = (W + 3) * SCALE;
                std::vector<uint16_t> colours(static_cast<size_t>(count));
                for (int i = 0; i < count; ++i) colours[static_cast<size_t>(i)] = static_cast<uint16_t>(i + 1);
                for (int py = -4; py < W * SCALE + 4; ++py) row.solidRow(from, py, colours.data(), count);
                const int dx = v.datum ? v.x * SCALE : 0;
                std::vector<uint16_t> want(static_cast<size_t>(W * SCALE * H * SCALE), 0);
                const int across = (rotation & 1 ? W : H) * SCALE, down = (rotation & 1 ? H : W) * SCALE;
                for (int py = 0; py < down; ++py) {
                    for (int px = 0; px < across; ++px) {
                        const size_t at = static_cast<size_t>(place(rotation, px, py));
                        if (one.frame()[at] == 0) continue;
                        const int i = px - dx - from;
                        if (i >= 0 && i < count) want[at] = colours[static_cast<size_t>(i)];
                        ++drawn;
                    }
                }
                for (size_t i = 0; i < want.size(); ++i) {
                    if (row.frame()[i] == want[i]) continue;
                    ++failures;
                    std::printf("FAIL rotation %d, viewport %d,%d %dx%d datum %d, clip %d: pixel %zu is %u, not %u\n",
                                rotation, v.x, v.y, v.w, v.h, v.datum, c.on, i, row.frame()[i], want[i]);
                    break;
                }
            }
        }
    }
    if (drawn == 0) {
        ++failures;
        std::printf("FAIL nothing was drawn\n");
    }
    if (failures == 0) std::printf("fine_row: %d pixels, four ways up, all where drawPixel() puts them\n", drawn);
    return failures == 0 ? 0 : 1;
}
