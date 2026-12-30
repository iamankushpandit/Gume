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

/* What a game from a card has kept, while it is open: when a file of its may
 * be written over, and a best score that waits for room to be written.
 *
 * On a board the card is opened for each file, and only where that leaves the
 * radio its memory (WasmBudget::cardFits()). On the smallest boards a game of
 * a few KB leaves too little, so for as long as it is open nothing of it is
 * read or written. A best score is four bytes, so the console holds it: read
 * before the game takes its memory, compared here, and written as the game
 * closes and gives the memory back. Where there is room it is written at once,
 * as ever, and nothing waits.
 *
 * And a file that could not be read is never written over: the game was told
 * that nothing is there, and what it saves is built on that.
 *
 * Pure C++, no Arduino: tested by test/host/card_best_score_test.cpp. */
namespace CardSaves {

/* What WasmFiles::saveRead() answers besides a count of bytes. */
constexpr int32_t NOT_THERE = -1;     // nothing has been saved yet
constexpr int32_t NOT_READ = -2;      // it may be there: no room, or no card

constexpr uint8_t SCORE_BYTES = 4;

struct Best {
    uint32_t value = 0;
    bool known = false;    // the file was read, or there is none
    bool some = false;     // there is a score, on the card or held
    bool held = false;     // `value` is not on the card yet
    bool lower = false;    // the lower of two is the better

    /* The answer to a read of the score's file. */
    void read(int32_t got, const uint8_t (&raw)[SCORE_BYTES]) {
        if (got == NOT_READ) return;
        known = true;
        some = got == SCORE_BYTES;
        value = some ? static_cast<uint32_t>(raw[0]) | static_cast<uint32_t>(raw[1]) << 8 |
                           static_cast<uint32_t>(raw[2]) << 16 | static_cast<uint32_t>(raw[3]) << 24
                     : 0;
    }

    /* A game's score: whether it is the best, and so is to be written. */
    bool offer(uint32_t now, bool lowerIsBetter) {
        if (!known) return false;
        if (some && (lowerIsBetter ? now >= value : now <= value)) return false;
        value = now;
        some = held = true;
        lower = lowerIsBetter;
        return true;
    }

    /* Whether what is held is still to be written, by what the card says now:
     * not over a better one, and not where it cannot be read. */
    bool stillBest(int32_t got, const uint8_t (&raw)[SCORE_BYTES]) const {
        Best there;
        there.read(got, raw);
        return held && there.offer(value, lower);
    }

    void bytes(uint8_t (&raw)[SCORE_BYTES]) const {
        for (uint8_t i = 0; i < SCORE_BYTES; ++i) raw[i] = static_cast<uint8_t>(value >> (8 * i));
    }
};

/* The game's own slots: which could not be read when it asked. */
struct Slots {
    uint8_t unread = 0;

    void loaded(uint8_t slot, int32_t got) {
        const uint8_t bit = static_cast<uint8_t>(1u << slot);
        unread = static_cast<uint8_t>(got == NOT_READ ? unread | bit : unread & ~bit);
    }
    bool mayWrite(uint8_t slot) const { return (unread & (1u << slot)) == 0; }
};

}   // namespace CardSaves
