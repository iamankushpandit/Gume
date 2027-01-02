// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#if GUME_CARD_GAMES

#include <stddef.h>
#include <stdint.h>

#include <type_traits>

#include "wasm/CardBench.h"
#include "wasm/WasmLog.h"

/* What is measured and noted while a card game plays: how long its frames
 * took, the lines it logs, the parts it names with mark(), the log file. All
 * of it is a bench's (CardBench.h). A product has the same calls and they do
 * nothing, so nothing a game says reaches a log people paste into issues,
 * and the room and the time go to the game. */
namespace WasmRun {

class BenchNotes {
public:
    void begin(uint32_t nowMs);
    void sayMark(uint32_t nowMs, uint32_t stackUsed);   // the part's figures
    void close();                       // what was not heard or kept; and the file
    /* A line of the console's own about the run, for the file too. */
    void keep(const char* line, size_t n, bool last);
    bool write(bool playing);           // the file, when it is due: true if it was written

    void skipFrame() { skip_ = true; }  // the next one is not the game's to answer for
    void frameBegins(uint32_t nowUs);
    void frameEnds(uint32_t tookUs);
    void drew(uint32_t tookUs) { drewUs_ += tookUs; ++calls_; }

    /* log() and mark(): noted in the call, and said once it has returned.
     * Formatting a line takes KBs of stack, and inside a call it lands on top
     * of every frame of the interpreter; a mark's line said inside the first
     * frame overflowed a 10 KB stack that init() had run on comfortably. */
    static constexpr int32_t LINE = 64, NAME = 20;
    void log(const char* s, size_t n, uint32_t nowMs);
    void mark(const char* s, size_t n);
    void settle(uint32_t nowMs, uint32_t stackUsed);

private:
    struct Mark {
        char name[NAME];
        uint32_t startMs, frames;
        uint64_t sumFrameUs;      // the frame() call: the game and the drawing it asked for
        uint32_t maxFrameUs;
        uint64_t sumDrewUs;       // of which inside the console's drawing calls
        uint64_t sumIntervalUs;   // frame start to frame start: what the player sees
        uint32_t maxIntervalUs, intervals;
        uint64_t calls;
    };
    Mark mark_{};
    bool haveMark_ = false, markPending_ = false, skip_ = true;
    uint32_t drewUs_ = 0, calls_ = 0, lastStartUs_ = 0;
    char line_[LINE];
    int16_t lineLen_ = -1;
    char next_[NAME];
    /* The DRAM segment had about 1.5 KB to spare when this was sized: the
     * link failed by 80 bytes until it gave back 128, and by 150 later. */
    WasmLog::Book<576> book_;
};

class NoNotes {
public:
    static constexpr int32_t LINE = BenchNotes::LINE, NAME = BenchNotes::NAME;
    void begin(uint32_t) {}
    void sayMark(uint32_t, uint32_t) {}
    void close() {}
    void keep(const char*, size_t, bool) {}
    bool write(bool) { return false; }
    void skipFrame() {}
    void frameBegins(uint32_t) {}
    void frameEnds(uint32_t) {}
    void drew(uint32_t) {}
    void log(const char*, size_t, uint32_t) {}
    void mark(const char*, size_t) {}
    void settle(uint32_t, uint32_t) {}
};

using Notes = std::conditional_t<CardBench::ON, BenchNotes, NoNotes>;

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
