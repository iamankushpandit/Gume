// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Which part of each screen buffer is out of date, row by row, so a present
 * converts only what changed. Pure C++, so test/host/dirty_rows_test.cpp
 * compiles it as it is.
 *
 * The DRM screen (HostPlatform's drmPresent()) is two buffers flipped in
 * turn, and the frame is RGB565 that has to be converted to XRGB8888 on the
 * way in. Converting the whole frame on every present was the cost of moving
 * the d-pad's selector: the ring is drawn over the frame, not into it, so a
 * move changes no pixel of the frame and still paid for all 921,600 of them at
 * 1280x720 -- on a Raspberry Pi Zero W, one 1 GHz ARMv6 core, in the
 * firmware's own loop. Now a present converts, into the buffer it is drawing,
 * the rows that differ from what that buffer last showed: the frame's changes
 * since then, and where the ring or the crosshair was drawn into it last time.
 *
 * A buffer's rows are kept as one span each, from the leftmost changed pixel
 * to the rightmost: a ring's two sides make a span the ring's width, which is
 * still a fraction of the row. */

#include <stdint.h>
#include <string.h>

#include <vector>

namespace HostDirty {

constexpr int SLOTS = 2;   // the DRM screen's two buffers

class Tracker {
public:
    /* A frame of w x h, every row of every buffer out of date. */
    void reset(int w, int h) {
        w_ = w;
        h_ = h;
        prev_.assign(static_cast<size_t>(w) * h, 0);
        havePrev_ = false;
        for (int s = 0; s < SLOTS; ++s) {
            lo_[s].assign(h, 0);
            hi_[s].assign(h, -1);
            buf_[s] = nullptr;
        }
        markAll();
    }
    int width() const { return w_; }
    int height() const { return h_; }

    /* Which slot a screen buffer is. A buffer not seen before takes a slot,
     * all of it out of date. */
    int slotFor(const void* buffer) {
        for (int s = 0; s < SLOTS; ++s) {
            if (buf_[s] == buffer) return s;
        }
        next_ = (next_ + 1) % SLOTS;
        buf_[next_] = buffer;
        markAllIn(next_);
        return next_;
    }

    void markAll() {
        for (int s = 0; s < SLOTS; ++s) markAllIn(s);
    }
    void markAllIn(int s) {
        for (int y = 0; y < h_; ++y) {
            lo_[s][y] = 0;
            hi_[s][y] = w_ - 1;
        }
    }
    /* A rectangle out of date in one buffer, cut to the frame. */
    void markIn(int s, int x, int y, int w, int h) {
        int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
        int x1 = x + w - 1 >= w_ ? w_ - 1 : x + w - 1;
        int y1 = y + h - 1 >= h_ ? h_ - 1 : y + h - 1;
        for (int r = y0; r <= y1 && x0 <= x1; ++r) widen(s, r, x0, x1);
    }

    /* Compares the frame with the last one it was given and marks what
     * changed out of date in every buffer. Answers how many rows changed. */
    int diff(const uint16_t* frame) {
        if (!havePrev_) {
            memcpy(prev_.data(), frame, prev_.size() * sizeof(uint16_t));
            havePrev_ = true;
            markAll();
            return h_;
        }
        int rows = 0;
        for (int y = 0; y < h_; ++y) {
            const uint16_t* a = frame + static_cast<size_t>(y) * w_;
            uint16_t* b = prev_.data() + static_cast<size_t>(y) * w_;
            if (memcmp(a, b, static_cast<size_t>(w_) * sizeof(uint16_t)) == 0) continue;
            int x0 = 0, x1 = w_ - 1;
            while (a[x0] == b[x0]) ++x0;
            while (a[x1] == b[x1]) --x1;
            memcpy(b + x0, a + x0, static_cast<size_t>(x1 - x0 + 1) * sizeof(uint16_t));
            for (int s = 0; s < SLOTS; ++s) widen(s, y, x0, x1);
            ++rows;
        }
        return rows;
    }

    /* Row y of slot s: false when it is up to date, else its span. */
    bool row(int s, int y, int& x0, int& x1) const {
        x0 = lo_[s][y];
        x1 = hi_[s][y];
        return x0 <= x1;
    }
    void clean(int s) {
        for (int y = 0; y < h_; ++y) {
            lo_[s][y] = 0;
            hi_[s][y] = -1;
        }
    }

private:
    void widen(int s, int y, int x0, int x1) {
        if (lo_[s][y] > hi_[s][y]) {
            lo_[s][y] = x0;
            hi_[s][y] = x1;
            return;
        }
        if (x0 < lo_[s][y]) lo_[s][y] = x0;
        if (x1 > hi_[s][y]) hi_[s][y] = x1;
    }

    int w_ = 0, h_ = 0;
    std::vector<uint16_t> prev_;
    bool havePrev_ = false;
    std::vector<int> lo_[SLOTS], hi_[SLOTS];
    const void* buf_[SLOTS] = {nullptr, nullptr};
    int next_ = SLOTS - 1;
};

}   // namespace HostDirty
