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

#include "engine/QuizQuestion.h"

/* ONE GAME OF MIX BAG: its two modes, what ends it, its score, its clock and
 * the figures of its graph. Pure C++: test/host/mix_bag_test.cpp.
 *
 * The rules of the two modes are the table below and nothing else. */
namespace MixBag {

enum class Mode : uint8_t { Practice, Timed, Count };

struct Rules {
    uint8_t misses;         // wrong answers, over the whole game, that end it; 0 never
    uint32_t clockMs;       // 0 for no clock
    bool eachQuestion;      // the clock is each question's, and running out is a wrong answer
};
constexpr Rules RULES[static_cast<uint8_t>(Mode::Count)] = {
    {5, 0, false},          // Practice
    {5, 120000, false},     // Timed: two minutes for the whole game
};

/* Mix Bag's own levels: how far above a player's level in each quiz its
 * questions are asked. Quiz::ask() stops at a quiz's highest. */
constexpr uint8_t LEVEL_COUNT = 10;
constexpr uint8_t questionLevel(uint8_t inQuiz, uint8_t mixLevel) {
    return static_cast<uint8_t>((inQuiz == 0 ? 1 : inQuiz) + (mixLevel == 0 ? 0 : mixLevel - 1));
}

enum class Ending : uint8_t { None, Misses, Time };

struct Tally {
    uint16_t right = 0;
    uint16_t asked = 0;
};

/* Times are millis(). The clock runs only while a question waits for its
 * answer: not while one is being shown right or wrong, and not while the
 * game is not on screen (away()). */
class Run {
public:
    void start(Mode mode) {
        *this = Run();
        mode_ = mode;
        leftMs_ = rules().clockMs;
    }
    const Rules& rules() const { return RULES[static_cast<uint8_t>(mode_)]; }
    Mode mode() const { return mode_; }
    bool clocked() const { return rules().clockMs != 0; }

    /* A question is on the panel, waiting. */
    void asked(uint32_t now) {
        if (rules().eachQuestion) leftMs_ = rules().clockMs;
        since_ = now;
        waiting_ = true;
    }
    /* Its answer. */
    void answer(Quiz::Subject subject, bool right, uint32_t now) {
        stop(now);
        Tally& t = tally_[static_cast<uint8_t>(subject)];
        ++t.asked;
        if (right) {
            ++t.right;
            ++score_;
        } else {
            ++misses_;
            if (rules().misses != 0 && misses_ >= rules().misses) ending_ = Ending::Misses;
        }
    }
    /* The game's clock ran out with a question unanswered: it is not counted
     * as asked. */
    void timeUp(uint32_t now) {
        stop(now);
        leftMs_ = 0;
        ending_ = Ending::Time;
    }
    /* Time the game was not on screen: it does not count. */
    void away(uint32_t ms) {
        if (waiting_) since_ += ms;
    }

    uint32_t leftMs(uint32_t now) const {
        const uint32_t used = waiting_ ? now - since_ : 0;
        return used >= leftMs_ ? 0 : leftMs_ - used;
    }
    /* How long this question has waited, for the practice record. */
    uint32_t waitedMs(uint32_t now) const { return waiting_ ? now - since_ : 0; }

    Ending ending() const { return ending_; }
    uint16_t score() const { return score_; }
    uint16_t misses() const { return misses_; }
    const Tally& tally(uint8_t subject) const { return tally_[subject]; }
    bool begun() const { return score_ + misses_ > 0; }
    uint16_t mostAsked() const {
        uint16_t most = 0;
        for (const Tally& t : tally_) most = t.asked > most ? t.asked : most;
        return most;
    }

private:
    void stop(uint32_t now) {
        leftMs_ = leftMs(now);
        waiting_ = false;
    }

    Mode mode_ = Mode::Practice;
    Ending ending_ = Ending::None;
    bool waiting_ = false;
    uint32_t leftMs_ = 0;
    uint32_t since_ = 0;
    uint16_t score_ = 0;
    uint16_t misses_ = 0;
    Tally tally_[Quiz::SUBJECT_COUNT];
};

/* How wide one question's cell is on the graph: every row uses the same, so
 * the length of a row is how many were asked. The widest that lets the
 * longest row fit `room`, up to `most`; 0 when not even a pixel each fits,
 * and the row is then drawn as one bar in proportion. */
constexpr int16_t cellWidth(uint16_t longest, int16_t room, int16_t most) {
    return longest == 0 ? most
                        : (room / static_cast<int16_t>(longest) > most ? most : static_cast<int16_t>(room / longest));
}

/* The clock as it is drawn: whole seconds, rounded up, so 0:00 is the end. */
constexpr uint16_t seconds(uint32_t ms) { return static_cast<uint16_t>((ms + 999) / 1000); }

}   // namespace MixBag
