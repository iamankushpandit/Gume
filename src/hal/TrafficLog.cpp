// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "TrafficLog.h"

#include <string.h>

namespace Traffic {

namespace {
/* How far back a new request looks for the row it repeats. Four flows to five
 * servers make the rows of one day few; eight is all of them twice over. */
constexpr uint8_t MERGE_LOOKBACK = 8;
}

bool Entry::dated() const { return at >= Log::EARLIEST_DATE; }

int16_t Entry::offsetMinutes() const {
    return static_cast<int16_t>(static_cast<uint16_t>(value[0]) |
                                (static_cast<uint16_t>(value[1]) << 8));
}

void Entry::version(uint8_t& major, uint8_t& minor, uint8_t& patch) const {
    major = value[0];
    minor = value[1];
    patch = value[2];
}

Entry make(Flow flow, Host host, Result result, int16_t code, uint16_t bytes) {
    Entry e;
    e.kind = static_cast<uint8_t>((static_cast<uint8_t>(flow) & 0x03) << 6 |
                                  (static_cast<uint8_t>(host) & 0x07) << 3 |
                                  (static_cast<uint8_t>(result) & 0x07));
    e.code = code;
    e.bytes = bytes;
    return e;
}

Entry withOffset(Entry e, int16_t minutes) {
    const uint16_t u = static_cast<uint16_t>(minutes);
    e.value[0] = static_cast<uint8_t>(u & 0xFF);
    e.value[1] = static_cast<uint8_t>(u >> 8);
    return e;
}

Entry withVersion(Entry e, uint8_t major, uint8_t minor, uint8_t patch) {
    e.value[0] = major;
    e.value[1] = minor;
    e.value[2] = patch;
    return e;
}

void Log::clear() {
    stored_ = Stored{};
}

bool Log::load(const void* bytes, size_t len, uint32_t now) {
    if (bytes == nullptr || len != sizeof(Stored)) {
        clear();
        return false;
    }
    memcpy(&stored_, bytes, sizeof(Stored));
    return adopt(len, now);
}

bool Log::adopt(size_t len, uint32_t now) {
    if (len != sizeof(Stored) || stored_.format != FORMAT || stored_.capacity != CAPACITY ||
        stored_.used > CAPACITY) {
        clear();
        return false;
    }
    /* Whatever is past `used` is nobody's, whatever the bytes said. */
    for (uint8_t i = stored_.used; i < CAPACITY; ++i) stored_.entries[i] = Entry{};
    /* Undated rows are from an earlier start: they can never be dated now. */
    for (uint8_t i = stored_.used; i > 0; --i) {
        if (!stored_.entries[i - 1].dated()) dropAt(static_cast<uint8_t>(i - 1));
    }
    expire(now);
    return true;
}

void Log::dropAt(uint8_t index) {
    if (index >= stored_.used) return;
    memmove(&stored_.entries[index], &stored_.entries[index + 1],
            sizeof(Entry) * (stored_.used - index - 1));
    stored_.entries[stored_.used - 1] = Entry{};
    --stored_.used;
}

void Log::record(Entry e, uint32_t now, uint32_t uptimeSeconds) {
    const bool clockSet = now >= EARLIEST_DATE;
    if (clockSet) expire(now);

    if (clockSet) {
        const uint8_t look = stored_.used < MERGE_LOOKBACK ? stored_.used : MERGE_LOOKBACK;
        for (uint8_t k = 0; k < look; ++k) {
            Entry& old = stored_.entries[stored_.used - 1 - k];
            if (!old.dated() || old.kind != e.kind || old.code != e.code ||
                old.bytes != e.bytes || memcmp(old.value, e.value, sizeof(e.value)) != 0) {
                continue;
            }
            if (now < old.at || now - old.at >= MERGE_SECONDS) continue;
            if (old.count == 255) continue;
            ++old.count;
            const uint32_t minutes = (now - old.at) / 60UL;
            if (minutes > old.spanMinutes) old.spanMinutes = static_cast<uint16_t>(minutes);
            return;
        }
    }

    e.at = clockSet ? now : uptimeSeconds;
    e.spanMinutes = 0;
    e.count = 1;
    if (stored_.used == CAPACITY) dropAt(0);   // the oldest goes first
    stored_.entries[stored_.used++] = e;
}

bool Log::dateUndated(uint32_t now, uint32_t uptimeSeconds) {
    if (now < EARLIEST_DATE) return false;
    bool changed = false;
    for (uint8_t i = 0; i < stored_.used; ++i) {
        Entry& e = stored_.entries[i];
        if (e.dated()) continue;
        const uint32_t ago = uptimeSeconds >= e.at ? uptimeSeconds - e.at : 0;
        e.at = now - ago;
        changed = true;
    }
    return changed;
}

bool Log::expire(uint32_t now) {
    if (now < EARLIEST_DATE) return false;
    bool changed = false;
    for (uint8_t i = stored_.used; i > 0; --i) {
        const Entry& e = stored_.entries[i - 1];
        if (!e.dated()) continue;
        if (e.lastAt() + KEEP_SECONDS < now) {
            dropAt(static_cast<uint8_t>(i - 1));
            changed = true;
        }
    }
    return changed;
}

const Entry& Log::newest(uint8_t i) const {
    static const Entry none{};
    if (i >= stored_.used) return none;
    return stored_.entries[stored_.used - 1 - i];
}

}  // namespace Traffic
