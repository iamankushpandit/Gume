// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Practice records (engine/PracticeLog.h) for the games: which file, which
 * day, and when to write.
 *
 * One file a player a game, "p<slot>-<game id>", in DataFiles -- the data
 * partition on a board, a file beside nvs.txt on a host. Board moves and
 * clears it with the player (DataFiles.h). Guest keeps nothing: the record is
 * kept in memory for the visit, so the level picker can still say how this
 * visit has gone, and never written.
 *
 * The day is the device's local date while its clock is set. A device that
 * has never had a date counts each practice visit as a session instead,
 * numbered in the file.
 *
 * Written every WRITE_EVERY answers and when the visit ends -- the runtime
 * ends one the game left open (leaveActiveGame()) -- so a power cut loses a
 * few answers at most, and the flash is written a few times a visit, not on
 * every tap. */

#include "AppRuntime.h"

#include <stdio.h>
#include <time.h>

#include "Heard.h"
#include "hal/Clock.h"
#include "hal/DataFiles.h"

namespace {
constexpr uint8_t WRITE_EVERY = 10;
}

void BrainoApp::practiceBegin(uint8_t levelCount) {
    if (practiceOn_) practiceEnd();
    const uint8_t levels = levelCount > Practice::MAX_LEVELS ? Practice::MAX_LEVELS : levelCount;
    practiceFile_[0] = 0;
    if (!board_.isGuest() && activeApp_ != nullptr) {
        snprintf(practiceFile_, sizeof(practiceFile_), "p%u-%s",
                 static_cast<unsigned>(board_.activeProfile()), activeApp_->id());
    }
    practiceRead(levels);

    if (Clock::synced()) {
        const time_t now = time(nullptr);
        struct tm local;
        localtime_r(&now, &local);
        practiceKey_ = Practice::dateKey(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
    } else {
        if (practiceLog_.sessions < 0x7FFF) ++practiceLog_.sessions;
        practiceKey_ = static_cast<uint16_t>(Practice::SESSION_BIT | practiceLog_.sessions);
    }
    practiceUnwritten_ = 0;
    practiceOn_ = true;
    Serial.printf("[practice] %s, %s %u\n", practiceFile_[0] ? practiceFile_ : "guest (not kept)",
                  Practice::isSession(practiceKey_) ? "session" : "day",
                  static_cast<unsigned>(practiceKey_ & ~Practice::SESSION_BIT));
}

/* practiceFile_ into memory, or an empty record where there is none. */
bool BrainoApp::practiceRead(uint8_t levels) {
    if (practiceFile_[0] != 0 && DataFiles::read(practiceFile_, &practiceLog_, sizeof(practiceLog_)) &&
        Practice::valid(practiceLog_, levels)) {
        return true;
    }
    Practice::reset(practiceLog_, levels);
    return false;
}

void BrainoApp::practiceAnswer(uint8_t level, bool right, uint32_t ms) {
    if (!practiceOn_) return;
    /* It is in the record of ordinary play too, at the level practised, which
     * is not the player's own. A ladder's answer in the same frame, or a
     * question said to be another game's, takes this note's place, so
     * nothing is counted twice. */
    Heard::Note& heard = Heard::note();
    if (heard.what == Heard::What::Nothing && heard.id == nullptr) {
        heard.what = right ? Heard::What::Right : Heard::What::Wrong;
        heard.level = level;
        heard.levels = practiceLog_.levels;
        heard.course = false;
    }
    const uint32_t tenths = (ms + 50) / 100;
    Practice::add(practiceLog_, level, practiceKey_, right,
                  static_cast<uint16_t>(tenths > 65535u ? 65535u : tenths));
    if (++practiceUnwritten_ >= WRITE_EVERY) practiceWrite();
}

void BrainoApp::practiceEnd() {
    if (!practiceOn_) return;
    practiceWrite();
    practiceOn_ = false;
}

bool BrainoApp::practiceWrite() {
    /* A session number taken by a visit that answered nothing is written too,
     * so the next visit does not reuse it. */
    bool written = true;
    if (practiceFile_[0] != 0) {
        written = DataFiles::write(practiceFile_, &practiceLog_, sizeof(practiceLog_));
        if (!written) Serial.printf("[practice] could not write %s\n", practiceFile_);
    }
    practiceUnwritten_ = 0;
    return written;
}

Practice::Summary BrainoApp::practiceSummary(uint8_t level) {
    if (!practiceOn_ || level == 0 || level > practiceLog_.levels) return Practice::Summary{};
    return Practice::total(practiceLog_.level[level - 1]);
}

bool BrainoApp::practiceLogOf(const char* gameId, uint8_t levelCount, Practice::Log& out) {
    const uint8_t levels = levelCount > Practice::MAX_LEVELS ? Practice::MAX_LEVELS : levelCount;
    Practice::reset(out, levels);
    if (board_.isGuest()) return false;
    char name[32];
    snprintf(name, sizeof(name), "p%u-%s", static_cast<unsigned>(board_.activeProfile()), gameId);
    if (!DataFiles::read(name, &out, sizeof(out)) || !Practice::valid(out, levels)) {
        Practice::reset(out, levels);
        return false;
    }
    return true;
}

uint8_t BrainoApp::practiceDays(uint8_t level, uint16_t keys[Practice::DAYS],
                                Practice::Summary sums[Practice::DAYS]) {
    if (!practiceOn_ || level > practiceLog_.levels) return 0;
    if (level == 0) return Practice::overall(practiceLog_, keys, sums);
    const Practice::LevelLog& days = practiceLog_.level[level - 1];
    for (uint8_t i = 0; i < days.count; ++i) {
        const Practice::Day& d = Practice::at(days, i);
        keys[i] = d.key;
        sums[i].right = d.right;
        sums[i].tried = d.tried;
        sums[i].tenths = d.tenths;
    }
    return days.count;
}
