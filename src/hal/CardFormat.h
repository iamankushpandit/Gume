// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* CAN THIS CARD BE READ, FROM ITS FIRST SECTORS. A card with no file system
 * Braino knows (exFAT, NTFS, a Raspberry Pi's, none at all) is told apart from
 * an empty slot before anything mounts it: mounting it cannot succeed, and the
 * Arduino core's way out of a mount that failed reads memory it has freed
 * (CardProbe.h).
 *
 * It looks where FatFs looks: the first sector is the file system's own, or a
 * table whose four entries say where one begins. More lenient than FatFs, not
 * less: what this lets through FatFs may still refuse, and a card FatFs would
 * read is never kept from it.
 *
 * Pure: test/host/card_format_test.cpp. */

#include <stdint.h>
#include <string.h>

namespace CardFormat {

constexpr uint32_t SECTOR = 512;

/* NotRead: a card answers and a sector could not be had. NotFat: read, and no
 * file system Braino knows is on it. */
enum class Slot : uint8_t { Empty, NotRead, NotFat, Readable };
/* What a player is told of it. */
enum class Fault : uint8_t { None, NotFat, NotRead };

inline bool marked(const uint8_t* s) { return s[510] == 0x55 && s[511] == 0xAA; }

/* The first sector of a FAT12, FAT16 or FAT32 file system. */
inline bool fat(const uint8_t* s) {
    return marked(s) && (memcmp(s + 54, "FAT", 3) == 0 || memcmp(s + 82, "FAT32", 5) == 0);
}

/* `read(sector, buffer)` fills SECTOR bytes and says whether it could. */
template <typename Read>
Slot look(uint8_t* buffer, Read read) {
    if (!read(0, buffer)) return Slot::NotRead;
    if (fat(buffer)) return Slot::Readable;
    if (!marked(buffer)) return Slot::NotFat;
    uint32_t begins[4];
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t* at = buffer + 446 + 16 * i + 8;
        begins[i] = at[0] | at[1] << 8 | at[2] << 16 | static_cast<uint32_t>(at[3]) << 24;
    }
    for (uint32_t sector : begins) {
        if (sector == 0) continue;
        if (!read(sector, buffer)) return Slot::NotRead;
        if (fat(buffer)) return Slot::Readable;
    }
    return Slot::NotFat;
}

/* What the looks at the slot have found so far, and so whether a card may be
 * mounted and what is said of it.
 *
 * NOTHING IS SAID AFTER ONE LOOK. A card is looked at while it is still being
 * pushed in, and a mount can fail for want of memory at that moment. So it
 * takes more than one, SPACED_MS apart, and everything is forgotten when the
 * slot is empty or the card mounts. A mount that fails is not made again at
 * once, and not more than TRIES times for one card (CardProbe.h says why). */
class History {
  public:
    static constexpr uint32_t SPACED_MS = 2000;
    static constexpr uint8_t LOOKS = 2;
    static constexpr uint8_t TRIES = 3;

    /* The last mount worked, so the next one needs no look first. */
    bool good() const { return good_; }

    /* A look found this; true when the card may be mounted now. */
    bool mayMount(Slot slot, uint32_t now) {
        if (slot == Slot::Empty) {
            *this = History();
            return false;
        }
        if (slot != Slot::NotFat) notFat_ = Count();
        if (slot != Slot::NotRead) notRead_ = Count();
        if (slot == Slot::NotFat) notFat_.add(now);
        if (slot == Slot::NotRead) notRead_.add(now);
        return slot == Slot::Readable && failed_.n < TRIES && failed_.due(now);
    }
    void mounted(bool ok, uint32_t now) {
        const bool wasGood = good_;
        if (ok || wasGood) *this = History();   // a good card that fails has been taken out
        good_ = ok;
        if (!ok && !wasGood) failed_.add(now);
    }
    Fault fault() const {
        if (notFat_.n >= LOOKS) return Fault::NotFat;
        return notRead_.n >= TRIES || failed_.n >= TRIES ? Fault::NotRead : Fault::None;
    }

  private:
    struct Count {
        uint8_t n = 0;
        uint32_t at = 0;
        bool due(uint32_t now) const { return n == 0 || now - at >= SPACED_MS; }
        void add(uint32_t now) {
            if (!due(now)) return;
            if (n < 255) ++n;
            at = now;
        }
    };
    bool good_ = false;
    Count notFat_, notRead_, failed_;
};

}  // namespace CardFormat
