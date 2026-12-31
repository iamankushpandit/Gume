// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The record of ordinary play (engine/PlayRecord.h): who played, which file,
 * and when it is written.
 *
 * Every course answers through Course::Ladder, Practice through
 * practiceAnswer(), and a game that ends says so in one line; each leaves a
 * note (engine/Heard.h), and noteProgress() takes it once a frame. Notes are
 * added up in memory a game at a time and written when the visit ends, when
 * the console goes idle, and in a pause once there are twenty answers or a
 * game has ended (PlayRecord::Pause), because a console is as often switched
 * off in the middle of a game as after one. Never on the frame of an answer:
 * a write to flash holds the frame, and the sound of the answer with it. (Only
 * a list with no place left is written there and then.) So the flash is
 * written a few times a visit and a power cut loses a few answers.
 * DataFiles replaces a file whole, so what is there is
 * always the old record or the new one.
 *
 * Guest keeps nothing. Nothing here is sent anywhere, and a line on the log
 * says neither whose record nor what is in it: tools/check_privacy.py holds
 * that. Removing a player removes the files, and so does Reset device, with
 * every other file (hal/DataFiles.h).
 *
 * THE FILE IS READ INTO THE PRACTICE RECORD'S BYTES. A board has no
 * kilobyte more for a buffer used a few times a visit, so while practice is
 * open its record is written out first and read back after. */

#include "AppRuntime.h"

#include <stdio.h>
#include <time.h>

#include "Heard.h"
#include "engine/GameSubjects.h"
#include "hal/Clock.h"
#include "hal/DataFiles.h"

namespace {
constexpr uint8_t TALLY_FULL = 200;             // storage that takes nothing: stop there

static_assert(sizeof(PlayRecord::File) <= sizeof(Practice::Log),
              "the record of play is read into the practice record's bytes");

void fileName(char (&out)[16], uint8_t player, uint8_t subject) {
    snprintf(out, sizeof(out), "p%u-prog%u", static_cast<unsigned>(player), static_cast<unsigned>(subject));
}

bool readRecord(uint8_t player, uint8_t subject, PlayRecord::File& out) {
    char name[16];
    fileName(name, player, subject);
    if (DataFiles::read(name, &out, sizeof(out)) && PlayRecord::valid(out)) return true;
    PlayRecord::reset(out);
    return false;
}
}  // namespace

uint16_t BrainoApp::today() {
    if (!Clock::synced()) return 0;
    const time_t now = time(nullptr);
    struct tm local;
    localtime_r(&now, &local);
    return Practice::dateKey(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

/* Once a frame, after the game's own update(). */
void BrainoApp::tickProgress(bool touched) {
    if (touched) progressPause_.touched(millis());
    noteProgress();
    if (progressPause_.due(millis())) writeProgress();
}

void BrainoApp::noteProgress() {
    const Heard::Note n = Heard::take();
    if (n.what == Heard::What::Nothing) return;
    /* A system screen plays nothing, and nor does a game from a card, whose
     * record is its own folder's. */
    if (activeApp_ == nullptr || !activeAppIsPlayable() || board_.isGuest()) return;

    if (progressCount_ != 0 && (progressPlayer_ != board_.activeProfile() ||
                                progressEpoch_ != board_.playersEpoch())) {
        progressCount_ = 0;   // somebody else's, and written before they left if it could be
        progressPause_.written();
    }
    progressPlayer_ = board_.activeProfile();
    progressEpoch_ = board_.playersEpoch();

    const char* id = n.id != nullptr ? n.id : activeApp_->id();
    const bool answer = n.what == Heard::What::Right || n.what == Heard::What::Wrong;
    const uint16_t key = GameVisibility::keyOf(id);
    PlayRecord::Tally* t = nullptr;
    for (uint8_t i = 0; i < progressCount_; ++i) {
        PlayRecord::Tally& p = progress_[i];
        if (p.key == key && p.level == n.level && p.levels == n.levels && p.course == n.course) {
            t = &p;
        }
    }
    if (t == nullptr) {
        if (progressCount_ == PROGRESS_GAMES) writeProgress();
        if (progressCount_ == PROGRESS_GAMES) return;   // the storage takes nothing
        t = &progress_[progressCount_++];
        *t = PlayRecord::Tally{key, n.level, n.levels, n.course, 0, 0,
                               static_cast<uint8_t>(GameSubjects::of(id)), 0};
    }
    if (t->tried >= TALLY_FULL) return;
    ++t->tried;
    if (n.what == Heard::What::Right || n.what == Heard::What::Won) ++t->right;
    if (n.what == Heard::What::Right) {
        t->points = static_cast<uint16_t>(t->points + PlayRecord::pointsAt(n.level, n.levels));
    } else if (n.what == Heard::What::Won || n.what == Heard::What::Lost) {
        t->points = static_cast<uint16_t>(t->points + 10);
    }
    /* A game won or lost is written in the next pause: there are few, and the
     * next thing after one is often the switch. A puzzle done or a letter
     * traced counts as four answers. */
    progressPause_.heard(answer ? 1 : n.what == Heard::What::Finished ? 4 : PlayRecord::Pause::ENOUGH, millis());
}

void BrainoApp::writeProgress() {
    progressPause_.written();
    if (progressCount_ == 0) return;
    if (progressEpoch_ != board_.playersEpoch()) {
        progressCount_ = 0;   // a player was removed, and the slots have moved
        return;
    }
    const uint8_t levels = practiceLog_.levels;
    /* Its record is in the bytes this needs: written out first, or not
     * touched. Guest's is nowhere else. */
    if (practiceOn_ && (practiceFile_[0] == 0 || !practiceWrite())) return;

    const uint16_t day = today();
    uint8_t left = 0;
    for (uint8_t s = 0; s < GameSubjects::COUNT; ++s) {
        bool any = false;
        for (uint8_t i = 0; i < progressCount_; ++i) {
            if (progress_[i].subject != s) continue;
            if (!any) readRecord(progressPlayer_, s, playFile_);
            any = true;
            PlayRecord::add(playFile_, progress_[i], day);
        }
        if (!any) continue;
        char name[16];
        fileName(name, progressPlayer_, s);
        if (DataFiles::write(name, &playFile_, sizeof(playFile_))) {
            for (uint8_t i = 0; i < progressCount_; ++i) {
                if (progress_[i].subject == s) progress_[i].tried = 0;
            }
        } else {
            Serial.println("[progress] a record could not be written");
        }
    }
    for (uint8_t i = 0; i < progressCount_; ++i) {
        if (progress_[i].tried != 0) progress_[left++] = progress_[i];
    }
    progressCount_ = left;

    /* A record that was written and does not read back is left alone from
     * here: this visit goes on in memory, and writes nothing over it. */
    if (practiceOn_ && !practiceRead(levels)) practiceFile_[0] = 0;
}

bool BrainoApp::playRecordOf(uint8_t player, uint8_t subject, PlayRecord::File& out) {
    PlayRecord::reset(out);
    if (!board_.isAdminProfile(board_.activeProfile()) || player >= board_.playerCount()) return false;
    const bool kept = readRecord(player, subject, out);
    const uint16_t day = today();
    if (kept && day != 0) PlayRecord::turnTo(out, day);
    return kept;
}
