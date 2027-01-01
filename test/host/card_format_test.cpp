// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Which cards Braino can read, from their first sectors (src/hal/CardFormat.h).
 *
 *   g++ -std=c++17 -Wall -Wextra -Werror -Isrc test/host/card_format_test.cpp -o card_format_test && ./card_format_test
 */

#include "hal/CardFormat.h"

#include <cstdio>
#include <map>
#include <vector>

namespace {
int failures = 0, checks = 0;
void check(bool ok, const char* what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", what);
    }
}

using Sector = std::vector<uint8_t>;
struct Card {
    std::map<uint32_t, Sector> sectors;
    bool broken = false;
    int reads = 0;
    bool readable() { return look() == CardFormat::Slot::Readable; }
    CardFormat::Slot look() {
        uint8_t buffer[CardFormat::SECTOR];
        return CardFormat::look(buffer, [this](uint32_t at, uint8_t* out) {
            ++reads;
            if (broken) return false;
            const auto found = sectors.find(at);
            if (found == sectors.end()) memset(out, 0, CardFormat::SECTOR);
            else memcpy(out, found->second.data(), CardFormat::SECTOR);
            return true;
        });
    }
};

Sector sector(bool mark, int at = 0, const char* name = "") {
    Sector s(CardFormat::SECTOR, 0);
    memcpy(s.data() + at, name, strlen(name));
    if (mark) s[510] = 0x55, s[511] = 0xAA;
    return s;
}
Sector table(std::initializer_list<uint32_t> begins) {
    Sector s = sector(true);
    int i = 0;
    for (uint32_t b : begins) {
        for (int k = 0; k < 4; ++k) s[446 + 16 * i + 8 + k] = static_cast<uint8_t>(b >> (8 * k));
        ++i;
    }
    return s;
}
}  // namespace

int main() {
    const Sector fat32 = sector(true, 82, "FAT32   "), fat16 = sector(true, 54, "FAT16   "),
                 exfat = sector(true, 3, "EXFAT   "), ntfs = sector(true, 3, "NTFS    ");
    check(Card{{{0, fat32}}}.readable(), "FAT32 with no table");
    check(Card{{{0, fat16}}}.readable(), "FAT16 with no table");
    check(Card{{{0, table({8192})}, {8192, fat32}}}.readable(), "FAT32 behind a table");
    check(Card{{{0, table({0x01020304})}, {0x01020304, fat32}}}.readable(), "a start of four bytes is read right");
    check(Card{{{0, table({2048, 0, 0, 90000})}, {2048, exfat}, {90000, fat32}}}.readable(), "FAT32 in the last of four");
    check(!Card{}.readable(), "nothing written: not readable");
    check(!Card{{{0, exfat}}}.readable(), "exFAT with no table");
    check(!Card{{{0, table({2048})}, {2048, exfat}}}.readable(), "exFAT behind a table, as a large new card comes");
    check(!Card{{{0, table({2048})}, {2048, ntfs}}}.readable(), "NTFS");
    check(!Card{{{0, sector(false, 82, "FAT32   ")}}}.readable(), "a first sector with its mark gone");
    check(!Card{{{0, table({8192})}, {8192, sector(false, 82, "FAT32   ")}}}.readable(), "a file system with its mark gone");
    check(!Card{{{0, fat32}}, true}.readable(), "a card that cannot be read at all");
    Card empty{{{0, table({0, 0, 0, 0})}}};
    check(!empty.readable() && empty.reads == 1, "an empty table is read once and no further");
    check(Card{{{0, exfat}}}.look() == CardFormat::Slot::NotFat, "exFAT was read, and is no FAT");
    check(Card{{{0, fat32}}, true}.look() == CardFormat::Slot::NotRead, "a card that gives no sector says nothing of its format");

    using CardFormat::Fault;
    using CardFormat::History;
    using CardFormat::Slot;
    /* A good card put in slowly: half a contact, then a mount that fails once. */
    {
        History h;
        check(!h.mayMount(Slot::NotRead, 1000) && !h.mayMount(Slot::NotFat, 1100), "half a contact is not mounted");
        check(h.fault() == Fault::None, "and nothing is said of it");
        check(h.mayMount(Slot::Readable, 1200), "then it reads");
        h.mounted(false, 1300);
        check(h.fault() == Fault::None && !h.good(), "one mount that failed says nothing");
        check(!h.mayMount(Slot::Readable, 1400), "and is not made again at once");
        check(h.mayMount(Slot::Readable, 3300), "but two seconds later");
        h.mounted(true, 3400);
        check(h.good() && h.fault() == Fault::None, "and the card is in");
        h.mounted(false, 9000);
        check(!h.good() && h.fault() == Fault::None, "a good card taken out is no fault");
        check(h.mayMount(Slot::Readable, 9100), "and the next one is mounted without a wait");
    }
    /* A card that is not FAT32. */
    {
        History h;
        for (uint32_t at : {0u, 300u, 600u, 1900u}) h.mayMount(Slot::NotFat, at);
        check(h.fault() == Fault::None, "many looks within two seconds are one");
        h.mayMount(Slot::NotFat, 2000);
        check(h.fault() == Fault::NotFat, "said at the second");
        h.mayMount(Slot::Empty, 12000);
        check(h.fault() == Fault::None, "forgotten once it is out");
    }
    /* One that reads and never mounts is left alone after three. */
    {
        History h;
        int mounts = 0;
        for (uint32_t at = 0; at < 600000; at += 500) {
            if (!h.mayMount(Slot::Readable, at)) continue;
            ++mounts;
            h.mounted(false, at);
        }
        check(mounts == History::TRIES, "three mounts for one card, not one every look");
        check(h.fault() == Fault::NotRead, "said to be not readable, not to be no FAT32");
        h.mayMount(Slot::Empty, 700000);
        check(h.mayMount(Slot::Readable, 700100), "taken out and put in, it is tried again");
    }
    {
        History h;
        for (uint32_t at : {0u, 10000u}) h.mayMount(Slot::NotRead, at);
        check(h.fault() == Fault::None, "two looks without a sector are not enough");
        h.mayMount(Slot::NotRead, 20000);
        check(h.fault() == Fault::NotRead, "three are");
        check(h.mayMount(Slot::Readable, 30000) && h.fault() == Fault::None, "and one that reads takes it back");
    }
    std::printf("card_format_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
