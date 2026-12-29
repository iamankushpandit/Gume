// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* HOW MIX BAG DEALS ITS QUESTIONS.
 *
 * By subject first: every subject on offer comes up once before any comes up
 * again, in a new order each time, and never the same one twice running. A
 * game ends at the fifth miss, which may be soon, and its graph says right
 * out of asked for each subject -- so no subject may get ahead of another by
 * more than one question. Inside a subject its quizzes take turns the same
 * way: each once before any again.
 *
 * A missed question comes back once RETRY_AFTER others have been asked, in
 * its own subject's next turn: the same question, made again from its seed.
 *
 * What is on offer is handed in for each question, a bit a quiz, so one
 * hidden or switched on while the game is open counts from the next. Pure
 * C++: test/host/mix_bag_test.cpp. */
namespace MixBagDeal {

constexpr uint8_t RETRY_AFTER = 4;
constexpr uint8_t MISSED_MAX = 6;
constexpr uint8_t QUIZ_MAX = 64;
constexpr uint8_t SUBJECT_MAX = 32;

struct Ticket {
    uint8_t quiz = 0;
    uint8_t track = 0;
    uint8_t level = 1;
    uint32_t seed = 0;
    bool again = false;     // a missed question, come back
};

class Bag {
public:
    void reset() { *this = Bag(); }

    /* The next question's quiz from those in `offered`, whose subjects are
     * `subjects[quiz]`; false when nothing is offered. A question come back
     * carries its track, level and seed; a new one only `quiz`. */
    bool next(uint64_t offered, const uint8_t* subjects, uint32_t rnd, Ticket& out) {
        if (offered == 0) return false;
        for (uint8_t i = 0; i < missedCount_; ++i) {
            if (missed_[i].wait > 0) --missed_[i].wait;
        }
        uint32_t on = 0;
        for (uint8_t q = 0; q < QUIZ_MAX; ++q) {
            if (has(offered, q)) on |= 1u << subjects[q];
        }
        const bool only = (on & (on - 1)) == 0;
        if ((subjectsLeft_ & on) == 0) subjectsLeft_ = on;
        uint32_t turn = subjectsLeft_ & on;
        if (!only && lastSubject_ != NONE) {
            turn &= ~(1u << lastSubject_);
            /* The last one's own turn is all that is left of this pass, which
             * happens when the choice changed: any other subject, then. */
            if (turn == 0) turn = on & ~(1u << lastSubject_);
        }
        const bool alone = (offered & (offered - 1)) == 0;
        for (uint8_t i = 0; i < missedCount_; ++i) {
            const Missed& m = missed_[i];
            if (m.wait > 0 || !has(offered, m.ticket.quiz) || !((turn >> subjects[m.ticket.quiz]) & 1u) ||
                (m.ticket.quiz == lastQuiz_ && !alone)) {
                continue;
            }
            out = m.ticket;
            out.again = true;
            forget(i);
            take(out.quiz, subjects);
            return true;
        }
        const uint8_t subject = nth(turn, static_cast<uint8_t>(rnd % count(turn)));
        uint64_t all = 0;
        for (uint8_t q = 0; q < QUIZ_MAX; ++q) {
            if (has(offered, q) && subjects[q] == subject) all |= flag(q);
        }
        if ((quizzesLeft_ & all) == 0) quizzesLeft_ |= all;
        uint64_t pool = quizzesLeft_ & all;
        if (lastQuiz_ != NONE && (all & ~flag(lastQuiz_)) != 0) {
            pool &= ~flag(lastQuiz_);
            if (pool == 0) pool = all & ~flag(lastQuiz_);
        }
        out = Ticket{};
        out.quiz = nth(pool, static_cast<uint8_t>((rnd >> 8) % count(pool)));
        take(out.quiz, subjects);
        return true;
    }

    /* The question just asked was missed. With the list full the oldest is
     * let go. */
    void missed(const Ticket& t) {
        if (missedCount_ == MISSED_MAX) forget(0);
        missed_[missedCount_].ticket = t;
        /* next() counts down before it looks, and the question after this
         * one is the first of the others. */
        missed_[missedCount_].wait = RETRY_AFTER + 1;
        ++missedCount_;
    }

    uint8_t waiting() const { return missedCount_; }

private:
    static constexpr uint8_t NONE = 0xFF;
    struct Missed {
        Ticket ticket;
        uint8_t wait = 0;
    };

    static uint64_t flag(uint8_t q) { return static_cast<uint64_t>(1) << q; }
    static bool has(uint64_t set, uint8_t q) { return q < QUIZ_MAX && ((set >> q) & 1u) != 0; }
    static uint8_t count(uint64_t set) {
        uint8_t n = 0;
        for (; set != 0; set &= set - 1) ++n;
        return n;
    }
    /* The k-th member of a set that has more than k. */
    static uint8_t nth(uint64_t set, uint8_t k) {
        for (uint8_t q = 0; q < QUIZ_MAX; ++q) {
            if (has(set, q) && k-- == 0) return q;
        }
        return 0;
    }
    void take(uint8_t q, const uint8_t* subjects) {
        quizzesLeft_ &= ~flag(q);
        lastQuiz_ = q;
        lastSubject_ = subjects[q];
        subjectsLeft_ &= ~(1u << lastSubject_);
    }
    void forget(uint8_t i) {
        for (uint8_t k = i; k + 1 < missedCount_; ++k) missed_[k] = missed_[k + 1];
        --missedCount_;
    }

    uint64_t quizzesLeft_ = 0;
    uint32_t subjectsLeft_ = 0;
    uint8_t lastQuiz_ = NONE;
    uint8_t lastSubject_ = NONE;
    Missed missed_[MISSED_MAX];
    uint8_t missedCount_ = 0;
};

}   // namespace MixBagDeal
