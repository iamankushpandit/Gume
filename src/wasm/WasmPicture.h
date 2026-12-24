// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* Has a game from a card drawn its picture again after the console took it
 * off the panel? Pure and header-only, with the time handed in, so
 * test/host/wasm_picture_test.cpp compiles it as it is.
 *
 * The saver, sleep and the lock screen draw over a game, and on a board
 * there is no memory to keep a copy of what was there. A game that exports
 * redraw() is told (WasmApp::renderDynamic()). One that does not -- any game
 * made before redraw() -- may draw everything every frame, and then nothing
 * is lost, or draw its menu once and then only what moves, and then most of
 * the area would stay black. This tells the two apart from what the game
 * draws, and the second kind is started from the beginning, because a game
 * begun again can be played and a black screen cannot.
 *
 * The area is kept as eight cells by eight, one bit each: every cell the
 * game has ever drawn in, and those one frame drew in. One frame is the
 * whole picture when it reaches every cell drawn in before and paints
 * enough: half the area of those cells, or half of the most any frame has
 * painted if that is less -- so a few small things moving all over the
 * screen are not taken for their background, and a game that writes only
 * words, but all of them every frame, is left alone.
 *
 * BLACK IS NOT A PICTURE, because black is what the console clears to: a
 * game loses nothing it had filled with it. So a black fill never makes a
 * cell one that has to come back, and one that covers a cell takes away what
 * was drawn there -- without that a game that blacked its whole area once
 * and then repainted only its playfield, every frame, was started again on
 * every wake for a margin nobody could miss. A black fill still counts as
 * the frame reaching the cells it touches, and as painting them. */
namespace WasmPicture {

/* How long a game has to draw its picture again. */
constexpr uint32_t GIVEN_MS = 1000;

class Watch {
public:
    /* A game loaded, its init() run. What init() drew is not counted: the
     * console clears the area before the first frame. */
    void begin(int32_t w, int32_t h) {
        w_ = w;
        h_ = h;
        ever_ = lost_ = drawn_ = reached_ = 0;
        most_ = area_ = black_ = 0;
        watching_ = false;
    }

    /* The game painted this rectangle, already cut to its area. */
    void drew(int32_t x, int32_t y, int32_t w, int32_t h) {
        if (w <= 0 || h <= 0 || w_ <= 0 || h_ <= 0) return;
        add(area_, w, h);
        const uint64_t cells = touched(x, y, w, h);
        drawn_ |= cells;
        reached_ |= cells;
    }

    /* The same, in black. */
    void blacked(int32_t x, int32_t y, int32_t w, int32_t h) {
        if (w <= 0 || h <= 0 || w_ <= 0 || h_ <= 0) return;
        add(black_, w, h);
        reached_ |= touched(x, y, w, h);
        /* The cells wholly inside it. */
        const int32_t c0 = x > 0 ? (x - 1) * 8 / w_ + 1 : 0;
        const int32_t r0 = y > 0 ? (y - 1) * 8 / h_ + 1 : 0;
        const uint64_t gone = ~cells(c0, r0, (x + w) * 8 / w_ - 1, (y + h) * 8 / h_ - 1);
        ever_ &= gone;
        lost_ &= gone;
        drawn_ &= gone;
    }

    /* The area has been cleared under a game that was being played. */
    void lost(uint32_t nowMs) {
        watching_ = true;
        sinceMs_ = nowMs;
        lost_ = ever_;
        drawn_ = reached_ = 0;
        area_ = black_ = 0;
    }

    /* A frame() has returned. True once, when the game has had its time and
     * its picture is not back: start it from the beginning. */
    bool frameDone(uint32_t nowMs) {
        bool over = false;
        if (!watching_) {
            if (area_ > most_) most_ = area_;
        } else if (whole()) {
            watching_ = false;
        } else if (nowMs - sinceMs_ >= GIVEN_MS) {   // wraps safely
            watching_ = false;
            over = true;
        }
        ever_ |= drawn_;
        drawn_ = reached_ = 0;
        area_ = black_ = 0;
        return over;
    }

private:
    static void add(uint32_t& sum, int32_t w, int32_t h) {
        const uint32_t painted = static_cast<uint32_t>(w) * static_cast<uint32_t>(h);
        sum = sum + painted < sum ? UINT32_MAX : sum + painted;
    }

    /* The cells of columns c0..c1 and rows r0..r1; none if either is empty. */
    static uint64_t cells(int32_t c0, int32_t r0, int32_t c1, int32_t r1) {
        if (c1 < c0) return 0;
        const uint64_t row = (0xFFu >> (7 - (c1 - c0))) << c0;
        uint64_t all = 0;
        for (int32_t r = r0; r <= r1; ++r) all |= row << (8 * r);
        return all;
    }

    uint64_t touched(int32_t x, int32_t y, int32_t w, int32_t h) const {
        return cells(x * 8 / w_, y * 8 / h_, (x + w - 1) * 8 / w_, (y + h - 1) * 8 / h_);
    }

    bool whole() const {
        if ((lost_ & ~reached_) != 0) return false;
        uint32_t count = 0;
        for (uint64_t left = lost_; left; left &= left - 1) ++count;
        const uint32_t cellsArea =
            static_cast<uint32_t>(static_cast<uint64_t>(w_) * static_cast<uint64_t>(h_) * count / 64);
        const uint32_t enough = (most_ < cellsArea ? most_ : cellsArea) / 2;
        return area_ >= enough || black_ >= enough - area_;
    }

    int32_t w_ = 0, h_ = 0;
    uint64_t ever_ = 0;    // every cell with something drawn in it
    uint64_t lost_ = 0;    // those the console cleared, and not blacked by the game since
    uint64_t drawn_ = 0;   // those this frame drew in
    uint64_t reached_ = 0; // and those it painted at all, black included
    uint32_t most_ = 0;    // the most pixels one frame has painted, but in black
    uint32_t area_ = 0;    // and this one
    uint32_t black_ = 0;   // and this one in black
    uint32_t sinceMs_ = 0;
    bool watching_ = false;
};

}  // namespace WasmPicture
