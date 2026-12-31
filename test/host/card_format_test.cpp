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
    bool readable() {
        uint8_t buffer[CardFormat::SECTOR];
        return CardFormat::readable(buffer, [this](uint32_t at, uint8_t* out) {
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
    std::printf("card_format_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
