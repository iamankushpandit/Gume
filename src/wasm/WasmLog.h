// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* How much a game from a card may make the console write about it. Pure and
 * header-only, so test/host/wasm_sandbox_test.cpp compiles it as it is;
 * WasmApp.cpp and WasmDraw.cpp keep the log with it.
 *
 * The log began as the experiment's measurements, and it was left on: every
 * load and every close appended about a kilobyte to <name>.log on the
 * console's data partition -- 448 KB on a board, shared with the practice
 * history -- with no limit on its size, and a game calling braino_log() every
 * frame filled the buffer every few frames, which wrote it to flash between
 * frames, for as long as the game ran. A game could fill the partition, and
 * wear it, by logging.
 *
 * So:
 *   - A product writes no log file at all (CardBench::keepsLog()). Its lines
 *     go to the serial port, like every other line the console prints.
 *   - A game's own lines are limited to APP_LINES_PER_SECOND, on every image,
 *     before anything is formatted or printed: a game that logs every frame
 *     is heard four times a second, and the rest are counted.
 *   - On a bench, the file is started afresh when a game loads and never
 *     grows past FILE_MAX in that run. While the game plays, the buffer is
 *     written only once it is half full and WRITE_GAP_MS since the last
 *     write -- never once a frame; at the end of loading and at close it is
 *     written whatever. A line that does not fit is counted rather than kept,
 *     and the count is the run's last line. The serial port has every line
 *     anyway: the file is the bench's copy of what the board saw.
 *
 * The buffer is a template argument, so a product image, which never keeps a
 * line, gives it one byte rather than the bench's few hundred. */
namespace WasmLog {

constexpr size_t FILE_MAX = 8 * 1024;
constexpr uint32_t WRITE_GAP_MS = 5000;
constexpr uint8_t APP_LINES_PER_SECOND = 4;
/* Kept back from FILE_MAX for the run's last line, the count of what was
 * not kept. */
constexpr size_t LAST_LINE_MAX = 64;

/* A game's own words, on their way to a line the console prints: `n` bytes
 * copied with everything but printable ASCII made a full stop. A line break
 * let a game start a line of its own on the serial port, and a line that
 * starts "ok " is how the console answers the tools on the cable: every
 * reply is one line, so a game's words never make a second one. */
inline void copyPrintable(char* dst, const char* src, size_t n) {
    for (size_t i = 0; i < n; ++i) dst[i] = src[i] >= 0x20 && src[i] <= 0x7E ? src[i] : '.';
}

template <size_t CAP>
class Book {
public:
    /* A run begins: the file is empty (the caller removed what an earlier
     * run left) and is kept only when `keep`. */
    void begin(bool keep, uint32_t nowMs) {
        keep_ = keep && CAP > 1;
        len_ = 0;
        fileBytes_ = 0;
        lastWriteMs_ = nowMs;
        windowMs_ = nowMs;
        inWindow_ = 0;
        notKept_ = 0;
        appUnheard_ = 0;
    }

    bool keeps() const { return keep_; }

    /* Whether a line the game asked for is heard at all. */
    bool admitApp(uint32_t nowMs) {
        if (nowMs - windowMs_ >= 1000) {
            windowMs_ = nowMs;
            inWindow_ = 0;
        }
        if (inWindow_ < APP_LINES_PER_SECOND) {
            ++inWindow_;
            return true;
        }
        ++appUnheard_;
        return false;
    }

    /* A line for the file. False when it is not kept: no file on this
     * image, no room in the buffer, or the file would pass FILE_MAX. The
     * run's last line may use the room kept back for it. */
    bool add(const char* text, size_t n, bool last = false) {
        if (!keep_) return false;
        const size_t room = last ? FILE_MAX : FILE_MAX - LAST_LINE_MAX;
        if (n > CAP - len_ || fileBytes_ + len_ + n > room) {
            ++notKept_;
            return false;
        }
        memcpy(buf_ + len_, text, n);
        len_ += n;
        return true;
    }

    /* Whether to write the buffer now. `playing`: between two frames of a
     * game, where a write is the exception; otherwise the end of loading or
     * the close, where anything waiting is written. */
    bool due(uint32_t nowMs, bool playing) const {
        if (!keep_ || len_ == 0) return false;
        if (!playing) return true;
        return len_ * 2 >= CAP && nowMs - lastWriteMs_ >= WRITE_GAP_MS;
    }

    const char* data() const { return buf_; }
    size_t size() const { return len_; }

    /* The buffer went to the file. */
    void written(uint32_t nowMs) {
        fileBytes_ += len_;
        len_ = 0;
        lastWriteMs_ = nowMs;
    }

    size_t fileBytes() const { return fileBytes_; }
    uint32_t notKept() const { return notKept_; }
    uint32_t appUnheard() const { return appUnheard_; }

private:
    char buf_[CAP];
    size_t len_ = 0;
    size_t fileBytes_ = 0;
    uint32_t lastWriteMs_ = 0;
    uint32_t windowMs_ = 0;
    uint8_t inWindow_ = 0;
    uint32_t notKept_ = 0;
    uint32_t appUnheard_ = 0;
    bool keep_ = false;
};

}  // namespace WasmLog
