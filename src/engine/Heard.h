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

/* What a game says happened, for the record of ordinary play
 * (engine/PlayRecord.h): one answer, or one game finished.
 *
 * Every course answers through Course::Ladder::answer(), so that call notes
 * the answer here and thirty-five games say nothing themselves. A game with
 * no ladder -- a board game, a maze -- says finished() at its end, one line.
 * Mix Bag, which asks other games' questions, says whose first (answerOf()).
 *
 * A note and nothing more: nothing is kept, sent or drawn here. The runtime
 * takes it after the game's update() (AppRuntimeProgress.cpp), which is what
 * knows who is playing. One note a frame is all there is room for, and all a
 * press can make.
 *
 * Pure C++, no Arduino, so Course.h stays host-tested as it is. */
namespace Heard {

enum class What : uint8_t {
    Nothing,
    Right,
    Wrong,
    Won,        // a game against somebody, won by the player here
    Lost,
    Finished,   // nobody to beat, or both players at this console
};

struct Note {
    const char* id;    // whose question it was; null is the game that is open
    What what;
    uint8_t level;     // 1-based; 0 for a finished game
    uint8_t levels;
    bool course;       // the player's own level, not one picked to practise
};

inline Note& note() {
    static Note n = {nullptr, What::Nothing, 0, 0, false};
    return n;
}

/** The next answer noted is another game's question, at that game's level. */
inline void answerOf(const char* id, uint8_t level, uint8_t levels) {
    note() = Note{id, What::Nothing, level, levels, false};
}

/** An answer at a player's level: Course::Ladder's. */
inline void answered(bool right, uint8_t level, uint8_t levels) {
    Note& n = note();
    if (n.id == nullptr) {
        n.level = level;
        n.levels = levels;
        n.course = true;
    }
    n.what = right ? What::Right : What::Wrong;
}

/* Out of line: a dozen games call it, and one copy is enough. */
__attribute__((noinline)) inline void finished(What how = What::Finished) { note() = Note{nullptr, how, 0, 0, false}; }

/** The note, and an empty one in its place. */
inline Note take() {
    const Note n = note();
    note() = Note{nullptr, What::Nothing, 0, 0, false};
    return n;
}

}  // namespace Heard
