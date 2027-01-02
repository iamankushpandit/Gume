// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/WasmNotes.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <stdio.h>
#include <string.h>

#include "wasm/WasmFiles.h"
#include "wasm/WasmRun.h"

namespace WasmRun {

void BenchNotes::begin(uint32_t nowMs) {
    *this = BenchNotes();
    /* The file starts afresh with every load, so it holds this run's lines
     * and never more than WasmLog::FILE_MAX. */
    WasmFiles::removeLog(appName);
    book_.begin(true, nowMs);
}

void BenchNotes::keep(const char* line, size_t n, bool last) {
    if (!book_.keeps()) return;
    char stamped[212];
    const int stamp = snprintf(stamped, 12, "%8lu ", static_cast<unsigned long>(millis()));
    if (n > sizeof(stamped) - static_cast<size_t>(stamp)) n = sizeof(stamped) - static_cast<size_t>(stamp);
    memcpy(stamped + stamp, line, n);
    book_.add(stamped, static_cast<size_t>(stamp) + n, last);
}

/* Between frames (`playing`) only now and then, and at the end of loading
 * and at the close whatever is waiting (WasmLog::Book). */
bool BenchNotes::write(bool playing) {
    const uint32_t now = millis();
    if (!book_.due(now, playing)) return false;
    WasmFiles::appendLog(appName, book_.data(), book_.size());
    book_.written(now);   // written or not: a failed write is not tried again every frame
    return true;
}

void BenchNotes::frameBegins(uint32_t nowUs) {
    if (!skip_) {
        const uint32_t interval = nowUs - lastStartUs_;
        mark_.sumIntervalUs += interval;
        if (interval > mark_.maxIntervalUs) mark_.maxIntervalUs = interval;
        ++mark_.intervals;
    }
    skip_ = false;
    lastStartUs_ = nowUs;
    drewUs_ = calls_ = 0;
}

void BenchNotes::frameEnds(uint32_t tookUs) {
    ++mark_.frames;
    mark_.sumFrameUs += tookUs;
    if (tookUs > mark_.maxFrameUs) mark_.maxFrameUs = tookUs;
    mark_.sumDrewUs += drewUs_;
    mark_.calls += calls_;
}

/* A game's line is heard at most WasmLog::APP_LINES_PER_SECOND times a
 * second; the rest are counted, and the count is said when it closes. Its
 * words are copied printable, so a line stays one line. */
void BenchNotes::log(const char* s, size_t n, uint32_t nowMs) {
    if (!book_.admitApp(nowMs)) return;
    WasmLog::copyPrintable(line_, s, n);
    lineLen_ = static_cast<int16_t>(n);
}

void BenchNotes::mark(const char* s, size_t n) {
    WasmLog::copyPrintable(next_, s, n);
    next_[n] = 0;
    markPending_ = true;
}

/* A new part starts with the frame that asked for it, whose interval is not
 * counted: entering a workload clears the area. */
void BenchNotes::settle(uint32_t nowMs, uint32_t stackUsed) {
    if (lineLen_ >= 0) {
        logLine("app: %.*s", static_cast<int>(lineLen_), line_);
        lineLen_ = -1;
    }
    if (markPending_) {
        markPending_ = false;
        sayMark(nowMs, stackUsed);
        mark_ = Mark{};
        memcpy(mark_.name, next_, sizeof(mark_.name));
        mark_.startMs = nowMs;
        haveMark_ = true;
        skip_ = true;
    }
}

void BenchNotes::sayMark(uint32_t nowMs, uint32_t stackUsed) {
    if (!haveMark_ || !mark_.frames) return;
    const Mark& m = mark_;
    const float frames = static_cast<float>(m.frames);
    logLine("mark %-11s %5lums frames=%lu fps_avg=%.1f fps_min=%.1f frame_ms_avg=%.2f "
            "frame_ms_max=%.2f native=%.0f%% calls/frame=%lu free=%u largest=%u stack_deepest=%u",
            m.name, static_cast<unsigned long>(nowMs - m.startMs), static_cast<unsigned long>(m.frames),
            m.intervals ? 1e6f * m.intervals / static_cast<float>(m.sumIntervalUs) : 0.0f,
            m.maxIntervalUs ? 1e6f / m.maxIntervalUs : 0.0f, m.sumFrameUs / 1000.0f / frames,
            m.maxFrameUs / 1000.0f, m.sumFrameUs ? 100.0f * m.sumDrewUs / static_cast<float>(m.sumFrameUs) : 0.0f,
            static_cast<unsigned long>(m.calls / m.frames), static_cast<unsigned>(ESP.getFreeHeap()),
            static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)),
            static_cast<unsigned>(stackUsed));
}

void BenchNotes::close() {
    if (book_.appUnheard()) {
        logLine("app: %lu more lines not heard (%u a second at most)", static_cast<unsigned long>(book_.appUnheard()),
                static_cast<unsigned>(WasmLog::APP_LINES_PER_SECOND));
    }
    if (book_.notKept()) {
        lastLine("log: %lu lines not kept (%u B at most)", static_cast<unsigned long>(book_.notKept()),
                 static_cast<unsigned>(WasmLog::FILE_MAX));
    }
    write(false);
}

}  // namespace WasmRun

#endif  // GUME_CARD_GAMES
