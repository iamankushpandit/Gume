// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * Where the players' names go in the group games' bottom band.
 *
 * Each player is a chip: their name, and their points once a game is on.
 * There are up to eight (Party::MAX_PLAYERS) and the band shares its width
 * with two or three buttons, so the chips used to be laid left to right at
 * one size until the next did not fit -- and the seventh and eighth player
 * were simply not on the screen. Now every chip is always placed:
 *
 *  1. one row, at the band's own size, made smaller (to about two thirds)
 *     until the row fits;
 *  2. else two rows, the first holding the odd one, made smaller until
 *     both fit;
 *  3. else two rows of equal chips that share the width, each name drawn
 *     smaller to fit its chip (HostStage::Canvas::text's maxW).
 *
 * Measured, not guessed: `measure(i, cap)` is the width of chip i's label
 * with capitals `cap` tall, from the canvas that will draw it. Pure; tested
 * by test/host/party_screen_test.cpp.
 */

#include <algorithm>
#include <vector>

namespace PartyBand {

struct Chip {
    float x, y, w, h;   // the chip, logical pixels
    float cap;          // its label's capital height
};

/* A chip is its label plus this many capitals of padding, and this tall. */
constexpr float PAD = 2.4f;
constexpr float TALL = 2.2f;

template <typename Measure>
std::vector<Chip> layout(int n, float left, float right, float top, float height, Measure measure) {
    std::vector<Chip> out;
    if (n <= 0 || right <= left) return out;
    const float avail = right - left;
    auto rowWidth = [&](int from, int to, float cap) {
        float w = 0;
        for (int i = from; i < to; ++i) w += measure(i, cap) + cap * PAD;
        return w + (to - from - 1) * cap * 0.5f;
    };
    auto place = [&](int from, int to, float cap, float midY) {
        float x = left;
        for (int i = from; i < to; ++i) {
            const float w = measure(i, cap) + cap * PAD;
            out.push_back(Chip{x, midY - cap * TALL / 2, w, cap * TALL, cap});
            x += w + cap * 0.5f;
        }
    };
    /* 1. One row. */
    for (float cap = height * 0.2f; cap >= height * 0.13f; cap *= 0.94f) {
        if (rowWidth(0, n, cap) <= avail) {
            place(0, n, cap, top + height / 2);
            return out;
        }
    }
    /* 2. Two rows; a chip is at most a little under half the band tall. */
    const int first = (n + 1) / 2;
    const float row1 = top + height * 0.27f, row2 = top + height * 0.73f;
    float cap = height * 0.19f;
    for (; cap >= height * 0.1f; cap *= 0.94f) {
        if (rowWidth(0, first, cap) <= avail && rowWidth(first, n, cap) <= avail) {
            place(0, first, cap, row1);
            place(first, n, cap, row2);
            return out;
        }
    }
    /* 3. Equal shares of the width; the names are drawn to fit them. */
    cap = height * 0.1f;
    const float gap = cap * 0.5f;
    const float w = (avail - (first - 1) * gap) / first;
    for (int i = 0; i < n; ++i) {
        const int col = i < first ? i : i - first;
        out.push_back(Chip{left + col * (w + gap), (i < first ? row1 : row2) - cap * TALL / 2, w, cap * TALL, cap});
    }
    return out;
}

}   // namespace PartyBand
