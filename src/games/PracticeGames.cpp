// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See PracticeGames.h. */

#include "PracticeGames.h"

#include <string.h>

#include "engine/QuizQuestion.h"
#include "games/CountingCourse.h"
#include "games/FingersCourse.h"
#include "games/FractionsCourse.h"
#include "games/MathCourse.h"
#include "games/MoneyCourse.h"
#include "games/MultiplicationCourse.h"
#include "games/NumberLineCourse.h"
#include "games/PercentCourse.h"
#include "games/RomanCourse.h"
#include "games/ShapeArithCourse.h"
#include "games/TimeCourse.h"

namespace {

/* Math and Multiply keep a level's name in their level tables; the others
 * already answer levelName(). */
const char* mathName(uint8_t n) { return MathCourse::level(n).name; }
const char* multiplyName(uint8_t n) { return MultiplicationCourse::spec(n).name; }

/* Mix Bag's record is by subject where a course's is by level. */
const char* subjectOf(uint8_t n) { return Quiz::subjectName(static_cast<Quiz::Subject>(n - 1)); }

}  // namespace

const PracticeGame PRACTICE_GAMES[] = {
    {"math", MathCourse::LEVEL_COUNT, mathName},
    {"multiply", MultiplicationCourse::LEVEL_COUNT, multiplyName},
    {"fractions", FractionsCourse::LEVEL_COUNT, FractionsCourse::levelName},
    {"money", MoneyCourse::LEVEL_COUNT, MoneyCourse::stepName},
    {"percent", PercentCourse::LEVEL_COUNT, PercentCourse::levelName},
    {"numberline", NumberLineCourse::LEVEL_COUNT, NumberLineCourse::levelName},
    {"counting", CountingCourse::LEVEL_COUNT, CountingCourse::levelName},
    {"shapearith", ShapeArithCourse::LEVEL_COUNT, ShapeArithCourse::levelName},
    {"fingers", FingersCourse::LEVEL_COUNT, FingersCourse::levelName},
    {"time", TimeCourse::LEVEL_COUNT, TimeCourse::levelName},
    {"roman", RomanCourse::LEVEL_COUNT, RomanCourse::levelName},
    {"mixbag", Quiz::SUBJECT_COUNT, subjectOf, true},
};
const uint8_t PRACTICE_GAME_COUNT = sizeof(PRACTICE_GAMES) / sizeof(PRACTICE_GAMES[0]);

static_assert(MathCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  MultiplicationCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  FractionsCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  MoneyCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  PercentCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  NumberLineCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  CountingCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  ShapeArithCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  FingersCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  TimeCourse::LEVEL_COUNT <= Practice::MAX_LEVELS &&
                  Quiz::SUBJECT_COUNT <= Practice::MAX_LEVELS &&
                  RomanCourse::LEVEL_COUNT <= Practice::MAX_LEVELS,
              "a practised game has more levels than a practice record holds");

const PracticeGame* practiceGame(const char* id) {
    for (uint8_t i = 0; i < PRACTICE_GAME_COUNT; ++i) {
        if (strcmp(PRACTICE_GAMES[i].id, id) == 0) return &PRACTICE_GAMES[i];
    }
    return nullptr;
}
