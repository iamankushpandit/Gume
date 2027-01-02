// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstring>

#include "vm/Vm.h"

/* The window: the pieces of a game's program that are in memory just now.
 * They are read only, so one that has to go is simply forgotten, and the one
 * not used for longest goes first. Program and fixed data share it.
 *
 * Every piece is held against its sum before the game sees it, and read once
 * more if it came wrong. Pure; test/host/vm_rv32_test.cpp. */

namespace Vm {

struct PieceSource {
    virtual ~PieceSource() = default;
    /* True only with every byte of `bytes` in `dst`. `at` counts from the
     * file's first byte and is a multiple of PIECE. */
    virtual bool read(uint32_t at, uint8_t* dst, uint32_t bytes) = 0;
};

class Pages {
public:
    static constexpr uint32_t MOST = 254;      // pieces in memory at once, 127 KB
    static constexpr uint32_t AT_ONCE_MOST = 8;

    struct Counters {
        uint32_t misses = 0;    // times the card was asked
        uint32_t pieces = 0;    // and the pieces that came
        uint32_t again = 0;     // came wrong, and right the second time
        uint32_t failed = 0;
    };

    ~Pages() { end(); }

    /* `program`: how much of the file is program, a multiple of PIECE.
     * `sums`: one for each piece of it, kept by whoever calls. `window`: bytes
     * of pieces to hold. `atOnce`: how many are asked for in one request, the
     * missing one and those after it. False, with nothing taken, when it
     * cannot be. */
    bool begin(uint32_t program, const uint32_t* sums, uint32_t window, uint32_t atOnce, PieceSource& source, Env& env) {
        end();
        pieces_ = program / PIECE;
        frames_ = window / PIECE;
        if (frames_ > MOST) frames_ = MOST;
        if (frames_ > pieces_) frames_ = pieces_ < LEAST ? LEAST : pieces_;
        if (!program || program % PIECE || program > PROGRAM_MAX || !sums || frames_ < LEAST || !atOnce || atOnce > AT_ONCE_MOST) {
            pieces_ = frames_ = 0;
            return false;
        }
        /* Two stay where they are, whatever is read. */
        atOnce_ = atOnce > frames_ - 2 ? frames_ - 2 : atOnce;
        source_ = &source;
        env_ = &env;
        sums_ = sums;
        counters_ = {};
        stamp_ = 0;
        last_[0] = last_[1] = FREE;
        table_ = static_cast<uint8_t*>(env.take(pieces_));
        slots_ = static_cast<Slot*>(env.take(sizeof(Slot) * frames_));
        if (table_) memset(table_, NONE, pieces_);
        for (uint32_t i = 0; slots_ && i < frames_; ++i) slots_[i] = {nullptr, FREE, 0};
        if (atOnce_ > 1) bounce_ = static_cast<uint8_t*>(env.take(PIECE * atOnce_));
        bool all = table_ && slots_ && (atOnce_ == 1 || bounce_);
        for (uint32_t i = 0; all && i < frames_; ++i) all = (slots_[i].bytes = static_cast<uint8_t*>(env.take(PIECE))) != nullptr;
        if (!all) end();
        return all;
    }

    void end() {
        if (!env_) return;
        for (uint32_t i = 0; slots_ && i < frames_; ++i)
            if (slots_[i].bytes) env_->give(slots_[i].bytes);
        if (slots_) env_->give(slots_);
        if (table_) env_->give(table_);
        if (bounce_) env_->give(bounce_);
        slots_ = nullptr;
        table_ = bounce_ = nullptr;
        env_ = nullptr;
        pieces_ = frames_ = 0;
        last_[0] = last_[1] = FREE;
    }

    /* The piece `at` is in, or null when it is outside the program or could
     * not be had. `data`: for a read, not to run it.
     *
     * The pointer is good until the next call of the SAME kind: the piece the
     * program runs in stays while its data is read, and the other way about. */
    const uint8_t* piece(uint32_t at, bool data) {
        const uint32_t p = at / PIECE;
        if (p == last_[data]) return bytes_[data];
        if (p >= pieces_ || !env_) return nullptr;
        if (stamp_ > 0xFFFFFF00u) {   // count from the start again; who goes first is lost once
            for (uint32_t k = 0; k < frames_; ++k) slots_[k].stamp = 0;
            stamp_ = 0;
        }
        /* The one left just now was used until now, not when it was come to. */
        if (last_[data] != FREE) slots_[table_[last_[data]]].stamp = ++stamp_;
        uint8_t i = table_[p];
        if (i == NONE && (i = fetch(p, data)) == NONE) return nullptr;
        slots_[i].stamp = ++stamp_;
        last_[data] = p;
        return bytes_[data] = slots_[i].bytes;
    }

    /* `n` bytes from `at`, over as many pieces as they lie on. False, with
     * nothing promised about `dst`, when any of it is outside. */
    bool copy(uint32_t at, void* dst, uint32_t n) {
        const uint32_t all = pieces_ * PIECE;
        uint8_t* to = static_cast<uint8_t*>(dst);
        if (n > all || at > all - n) return false;
        while (n) {
            const uint8_t* p = piece(at, true);
            if (!p) return false;
            const uint32_t in = at % PIECE, here = PIECE - in < n ? PIECE - in : n;
            memcpy(to, p + in, here);
            to += here;
            at += here;
            n -= here;
        }
        return true;
    }

    uint32_t bytes() const { return pieces_ * PIECE; }
    uint32_t frames() const { return frames_; }
    const Counters& counters() const { return counters_; }
    bool holds(uint32_t at) const { return at / PIECE < pieces_ && table_[at / PIECE] != NONE; }

private:
    static constexpr uint8_t NONE = 255;
    static constexpr uint32_t FREE = 0xFFFFFFFFu, LEAST = 3;
    struct Slot {
        uint8_t* bytes;
        uint32_t piece;
        uint32_t stamp;
    };

    /* A free one, or the one not used for longest: never what the program or
     * its data stands on, nor one this same request has just brought. */
    uint32_t victim(uint32_t since) const {
        uint32_t best = frames_;
        for (uint32_t i = 0; i < frames_; ++i) {
            const Slot& s = slots_[i];
            if (s.piece == FREE) return i;
            if (s.piece == last_[0] || s.piece == last_[1] || s.stamp > since) continue;
            if (best == frames_ || s.stamp < slots_[best].stamp) best = i;
        }
        return best;
    }

    void put(uint32_t i, uint32_t p) {
        slots_[i].piece = p;
        slots_[i].stamp = ++stamp_;
        table_[p] = static_cast<uint8_t>(i);
    }

    uint8_t fetch(uint32_t p, bool data) {
        last_[data] = FREE;           // this kind moves on, so its old piece may go
        uint32_t run = 1;
        while (run < atOnce_ && p + run < pieces_ && table_[p + run] == NONE) ++run;
        const uint32_t since = stamp_, first = victim(since);
        if (first == frames_) return NONE;
        if (slots_[first].piece != FREE) {
            table_[slots_[first].piece] = NONE;
            slots_[first].piece = FREE;
        }
        uint8_t* to = run == 1 ? slots_[first].bytes : bounce_;
        bool right = false;
        for (int tries = 0; tries < 2 && !right; ++tries) {
            ++counters_.misses;
            bool came = source_->read(p * PIECE, to, run * PIECE);
            if (!came && run > 1) {   // it may be one ahead that cannot be read
                run = 1;
                to = slots_[first].bytes;
                ++counters_.misses;
                came = source_->read(p * PIECE, to, PIECE);
            }
            if (!came) break;
            /* Only the one that is wanted decides; one ahead that is wrong is
             * left out, and asked for by itself when its turn comes. */
            right = sumOf(to, PIECE) == sums_[p];
            counters_.again += right && tries;
        }
        if (!right) {
            ++counters_.failed;
            return NONE;
        }
        if (run > 1) memcpy(slots_[first].bytes, bounce_, PIECE);
        put(first, p);
        ++counters_.pieces;
        for (uint32_t k = 1; k < run; ++k) {
            if (sumOf(bounce_ + k * PIECE, PIECE) != sums_[p + k]) continue;
            const uint32_t i = victim(since);
            if (i == frames_) break;
            if (slots_[i].piece != FREE) table_[slots_[i].piece] = NONE;
            memcpy(slots_[i].bytes, bounce_ + k * PIECE, PIECE);
            put(i, p + k);
            ++counters_.pieces;
        }
        return static_cast<uint8_t>(first);
    }

    PieceSource* source_ = nullptr;
    Env* env_ = nullptr;
    const uint32_t* sums_ = nullptr;
    uint8_t* table_ = nullptr;    // for each piece of the file, its slot
    Slot* slots_ = nullptr;
    uint8_t* bounce_ = nullptr;
    uint32_t pieces_ = 0, frames_ = 0, atOnce_ = 1;
    uint32_t last_[2] = {FREE, FREE};
    const uint8_t* bytes_[2] = {nullptr, nullptr};
    uint32_t stamp_ = 0;
    Counters counters_;
};

}  // namespace Vm
