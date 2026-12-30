// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Room for the players' records on a board's data partition, and which record
 * goes when there is none (issue 442).
 *
 * Built against src/hal/DataRoom.h, which is pure, and the two records' own
 * headers for their sizes:
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -I src -I include test/host/data_room_test.cpp -o data_room_test && ./data_room_test
 *
 * The core's file system restarts the console when it finds out for itself
 * that it is full, so what is held here is that it never does: whatever is on
 * the partition, a write Braino lets through has the blocks it needs and some
 * to spare. That the restart itself is mended, and that the real file system
 * agrees, is `tools/esp32_qemu.py storage`, on the ESP32's own code. */

#include "engine/PlayRecord.h"
#include "engine/PracticeLog.h"
#include "hal/DataRoom.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int checks = 0;
int failures = 0;

void check(bool ok, const char* what, long a = 0, long b = 0) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAILED: %s (%ld, %ld)\n", what, a, b);
}

constexpr uint32_t TOTAL = 448 * 1024 / DataRoom::BLOCK;
constexpr uint32_t LISTS = 8;      // what the file system keeps for itself, at the most

struct Entry {
    std::string name;
    uint32_t at;
    size_t len;
};

/* A partition as DataRoom::make() sees one. */
struct Fake {
    std::vector<Entry> files;
    std::vector<std::string> given;
    bool stuck = false;            // a file that will not go

    uint32_t used() const {
        uint32_t n = LISTS;
        for (const Entry& f : files) n += DataRoom::blocksFor(f.len);
        return n;
    }
    uint32_t total() const { return TOTAL; }
    DataRoom::Oldest oldest(const char* except) const {
        DataRoom::Oldest o;
        for (const Entry& f : files) o.see(f.name.c_str(), f.at, f.len, except);
        return o;
    }
    bool giveUp(const char* name) {
        if (stuck) return false;
        for (size_t i = 0; i < files.size(); ++i) {
            if (files[i].name != name) continue;
            given.push_back(name);
            files.erase(files.begin() + static_cast<long>(i));
            return true;
        }
        return false;
    }
    bool has(const std::string& name) const {
        return std::any_of(files.begin(), files.end(), [&](const Entry& f) { return f.name == name; });
    }
    void fillTo(uint32_t freeBlocks) {
        for (uint32_t i = 0; total() - used() > freeBlocks; ++i) {
            files.push_back({"other" + std::to_string(i), 1, 100});
        }
    }
    /* As DataFiles::write() does it, the new file beside the old one. False
     * when it was refused; `least` is the fewest blocks ever free. */
    bool write(const std::string& name, uint32_t at, size_t len, uint32_t& least) {
        const bool again = has(name);
        if (!DataRoom::make(*this, name.c_str(), len, again)) return false;
        least = std::min(least, total() - used() - DataRoom::blocksFor(len));
        files.erase(std::remove_if(files.begin(), files.end(),
                                   [&](const Entry& f) { return f.name == name; }), files.end());
        files.push_back({name, at, len});
        return true;
    }
};

void sizes() {
    check(DataRoom::blocksFor(0) == 1, "an empty file is counted as a block");
    check(DataRoom::blocksFor(1) == 1, "one byte takes a block");
    check(DataRoom::blocksFor(4096) == 2, "a full block takes a second");
    check(DataRoom::blocksFor(100 * 4096) >= 101, "a long file's own links are counted");
    check(DataRoom::blocksFor(sizeof(Practice::Log)) == 1, "a practice record is one block");
    check(DataRoom::blocksFor(sizeof(PlayRecord::File)) == 1, "a progress record is one block");

    using DataRoom::shortBy;
    check(shortBy(TOTAL - DataRoom::RESERVE - 1, TOTAL, 100, false) == 0, "a new record, the reserve left");
    check(shortBy(TOTAL - DataRoom::RESERVE, TOTAL, 100, false) == 1, "a new record, one block too few");
    check(shortBy(TOTAL - DataRoom::AGAIN - 1, TOTAL, 100, true) == 0, "a kept one, down to its own limit");
    check(shortBy(TOTAL - DataRoom::AGAIN, TOTAL, 100, true) == 1, "a kept one, one block too few");
    check(shortBy(TOTAL, TOTAL, 100, false) == DataRoom::RESERVE + 1, "nothing free");
    check(shortBy(TOTAL + 5, TOTAL, 100, false) == DataRoom::RESERVE + 1, "more used than there is");
    check(shortBy(0, 0, 100, false) != 0, "no partition has no room");

    check(!DataRoom::full((TOTAL - DataRoom::RESERVE - 1) * DataRoom::BLOCK, TOTAL * DataRoom::BLOCK, 100),
          "System Info: room");
    check(DataRoom::full((TOTAL - DataRoom::RESERVE) * DataRoom::BLOCK, TOTAL * DataRoom::BLOCK, 100),
          "System Info: none");
}

void names() {
    check(DataRoom::isRecord("p0-math"), "a player's");
    check(DataRoom::isRecord("p4-play-2.tmp"), "half of a player's");
    check(!DataRoom::isRecord("p"), "one letter");
    check(!DataRoom::isRecord(""), "no name");
    check(!DataRoom::isRecord("player-list"), "a word that begins alike");
    check(!DataRoom::isRecord("apps"), "a bench's games");
    check(DataRoom::isHalf("p0-math.tmp") && !DataRoom::isHalf("p0-math") && !DataRoom::isHalf(".tmp"), "a half");
}

void whichGoes() {
    DataRoom::Oldest o;
    o.see("p1-math", 500, 2000, "p0-time");
    o.see("p2-math", 300, 2000, "p0-time");
    o.see("p0-time", 1, 2000, "p0-time");
    o.see("wasm.log", 2, 2000, "p0-time");
    check(std::string(o.name) == "p2-math", "the one written longest ago, whoever's");
    check(o.blocks == 2, "only what may go is counted", o.blocks);
    o.see("p3-time.tmp", 9000, 2000, "p0-time");
    check(std::string(o.name) == "p3-time.tmp", "half a record goes before a whole one");

    Fake f;
    f.files = {{"p0-math", 900, 2000}, {"p1-math", 100, 2000}, {"p2-math", 200, 2000}};
    f.fillTo(DataRoom::RESERVE);
    uint32_t least = TOTAL;
    check(f.write("p0-time", 1000, 2000, least), "a new record on a full partition is kept");
    check(f.given == std::vector<std::string>{"p1-math"}, "one record went for it, the oldest");
    check(f.has("p0-math") && f.has("p2-math"), "the newer ones stay");

    f.given.clear();
    check(f.write("p2-math", 1001, 2000, least), "a kept one is written again");
    check(f.given.empty(), "and nothing goes for it");
}

void refused() {
    /* Full of what is nobody's record: nothing would help, nothing goes. */
    Fake f;
    f.files = {{"p1-math", 100, 2000}};
    f.fillTo(0);
    const size_t before = f.files.size();
    uint32_t least = TOTAL;
    check(!f.write("p0-time", 1000, 2000, least), "no room even without every record: refused");
    check(f.files.size() == before && f.given.empty(), "and nothing kept is lost");
    check(!f.write("p1-math", 1000, 2000, least), "the kept one is refused too");
    check(f.has("p1-math"), "and is as it was");

    Fake g;
    g.files = {{"p1-math", 100, 2000}};
    g.fillTo(DataRoom::RESERVE);
    g.stuck = true;
    check(!g.write("p0-time", 1000, 2000, least), "a record that will not go: refused, not tried for ever");
}

void noDate() {
    check(DataRoom::stamp(100, 50) == 100, "a clock that is ahead is believed");
    check(DataRoom::stamp(5, 50) == 51, "a clock begun again is not");
    check(DataRoom::stamp(50, 50) == 51, "nor one that stood still");
    /* Started again before each write, the clock near nothing every time. */
    Fake f;
    f.fillTo(DataRoom::RESERVE + 3);
    uint32_t newest = 0, least = TOTAL;
    for (int i = 0; i < 9; ++i) {
        newest = DataRoom::stamp(static_cast<uint32_t>(20 - i), newest);
        check(f.write("p" + std::to_string(i % 5) + "-g" + std::to_string(i), newest, 2000, least), "kept", i);
    }
    check(f.has("p3-g8") && f.has("p2-g7") && f.has("p1-g6") && !f.has("p0-g5"), "the last three written are the ones kept");
}

/* Five players, each with every record a board can keep of them, written over
 * and over: it never fills. */
void aYear() {
    constexpr int PLAYERS = 5, PRACTICE = 11, SUBJECTS = 5;
    Fake f;
    uint32_t least = TOTAL, at = 1;
    for (int day = 0; day < 365; ++day) {
        for (int p = 0; p < PLAYERS; ++p) {
            const std::string who = "p" + std::to_string(p) + "-";
            check(f.write(who + std::to_string(day % PRACTICE), at++, sizeof(Practice::Log), least), "practice", day);
            check(f.write(who + "s" + std::to_string(day % SUBJECTS), at++, sizeof(PlayRecord::File), least), "play", day);
        }
    }
    check(f.files.size() == PLAYERS * (PRACTICE + SUBJECTS), "every record is there", static_cast<long>(f.files.size()));
    check(f.given.empty(), "and none was given up");
    std::printf("five players, a year: %u of %u blocks, at least %u free\n", f.used(), TOTAL, least);
    check(least >= DataRoom::RESERVE, "with the reserve to spare", least);
}

/* Any partition at all: a write that goes ahead leaves blocks free. */
void anything() {
    uint32_t seed = 442;
    auto next = [&](uint32_t n) {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) % n;
    };
    for (int round = 0; round < 400; ++round) {
        Fake f;
        const uint32_t records = next(60);
        for (uint32_t i = 0; i < records; ++i) {
            f.files.push_back({"p" + std::to_string(next(5)) + "-r" + std::to_string(i), next(1000), 2000});
        }
        f.fillTo(next(20));
        uint32_t least = TOTAL;
        for (int i = 0; i < 40; ++i) {
            const std::string name = "p" + std::to_string(next(5)) + "-r" + std::to_string(next(70));
            const std::vector<Entry> before = f.files;
            const size_t gone = f.given.size();
            if (!f.write(name, 1000 + static_cast<uint32_t>(i), next(9000), least)) {
                check(f.files.size() == before.size() && f.given.size() == gone, "a refusal loses nothing", round, i);
            }
        }
        check(least >= DataRoom::AGAIN, "the file system never sees its last blocks", round, least);
    }
}

}  // namespace

int main() {
    sizes();
    names();
    whichGoes();
    refused();
    noDate();
    aYear();
    anything();
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
