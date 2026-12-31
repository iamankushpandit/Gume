// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "QuizProviders.h"

#include "GameBuild.h"
#include "games/ColourNames.h"
#include "games/AnimalsQuiz.h"
#include "games/BodySystemsQuiz.h"
#include "games/BotanyQuiz.h"
#include "games/CalendarQuiz.h"
#include "games/ColorMixQuiz.h"
#include "games/CountingQuiz.h"
#include "games/ElementsQuestions.h"
#include "games/FingersQuiz.h"
#include "games/FlagQuiz.h"
#include "games/FractionsQuiz.h"
#include "games/GreWordsQuiz.h"
#include "games/HumanBodyQuiz.h"
#include "games/MathQuiz.h"
#include "games/MultiplicationQuiz.h"
#include "games/NumberLineQuiz.h"
#include "games/PercentQuiz.h"
#include "games/RomanQuiz.h"
#include "games/ShapeArithQuiz.h"
#include "games/SpaceQuiz.h"
#include "games/SpanishQuiz.h"
#include "games/StateImageQuiz.h"
#include "games/StatesQuiz.h"
#include "games/TimeQuiz.h"

namespace Quiz {
namespace {

/* In an image without Mix Bag nobody asks for a provider
 * (BrainoApp::quizAt()), so none of this table is linked. */

/* A quiz this image was built without has no provider either: the second
 * form names none of its functions, so nothing of the quiz is linked (as
 * Seat<> in AppRegistry.cpp). */
constexpr Provider quiz(bool built, const Provider& p) { return built ? p : Provider{}; }

#define GUME_QUIZ(id, subject, tracks, levelsOf, make, draw) \
    quiz(GameBuild::has(id), Provider{id, subject, tracks, levelsOf, make, draw})
/* A game that asks nothing in this form, and why. It leaves nothing in the
 * firmware; tools/check_catalog.py reads it. */
#define GUME_NO_QUIZ(id, why)

constexpr Provider PROVIDERS[] = {
    GUME_QUIZ("fingers", Subject::Numbers, 1, levels<FingersCourse::LEVEL_COUNT>, FingersQuiz::make,
              FingersQuiz::draw),
    GUME_QUIZ("counting", Subject::Numbers, 1, levels<CountingCourse::LEVEL_COUNT>, CountingQuiz::make,
              CountingQuiz::draw),
    GUME_QUIZ("numberline", Subject::Numbers, 1, levels<NumberLineCourse::LEVEL_COUNT>, NumberLineQuiz::make,
              NumberLineQuiz::draw),
    GUME_QUIZ("math", Subject::Numbers, 1, levels<MathCourse::LEVEL_COUNT>, MathQuiz::make,
              nullptr),
    GUME_QUIZ("multiply", Subject::Numbers, 1, levels<MultiplicationCourse::LEVEL_COUNT>, MultiplicationQuiz::make,
              nullptr),
    GUME_QUIZ("roman", Subject::Numbers, 1, levels<RomanCourse::LEVEL_COUNT>, RomanQuiz::make,
              nullptr),
    GUME_QUIZ("shapearith", Subject::Numbers, 1, levels<ShapeArithCourse::LEVEL_COUNT>, ShapeArithQuiz::make,
              ShapeArithQuiz::draw),
    GUME_QUIZ("fractions", Subject::Fractions, 1, levels<FractionsCourse::LEVEL_COUNT>, FractionsQuiz::make,
              FractionsQuiz::draw),
    GUME_QUIZ("percent", Subject::Fractions, 1, levels<PercentCourse::LEVEL_COUNT>, PercentQuiz::make,
              PercentQuiz::draw),
    GUME_QUIZ("time", Subject::Time, 1, levels<TimeCourse::LEVEL_COUNT>, TimeQuiz::make,
              TimeQuiz::draw),
    GUME_QUIZ("calendar", Subject::Time, CalendarCourse::TRACKS, CalendarCourse::levelCount, CalendarQuiz::make,
              nullptr),
    GUME_QUIZ("grewords", Subject::Words, 1, levels<GreCourse::LEVEL_COUNT>, GreWordsQuiz::make,
              nullptr),
    GUME_QUIZ("spanish", Subject::Words, 1, levels<SpanishCourse::LEVEL_COUNT>, SpanishQuiz::make,
              nullptr),
    GUME_QUIZ("flags", Subject::Places, 1, levels<FlagCourse::LEVEL_COUNT>, FlagQuiz::make,
              FlagQuiz::draw),
    GUME_QUIZ("states", Subject::Places, 1, levels<StatesCourse::LEVEL_COUNT>, StatesQuiz::make,
              nullptr),
    GUME_QUIZ("stateflags", Subject::Places, 1, levels<StateImageCourse::LEVEL_COUNT>, StateImageQuiz::makeFlag,
              StateImageQuiz::drawFlag),
    GUME_QUIZ("statemaps", Subject::Places, 1, levels<StateImageCourse::LEVEL_COUNT>, StateImageQuiz::makeMap,
              StateImageQuiz::drawMap),
    GUME_QUIZ("animals", Subject::Living, 1, levels<AnimalsCourse::LEVEL_COUNT>, AnimalsQuiz::make,
              nullptr),
    GUME_QUIZ("botany", Subject::Living, 1, levels<BotanyCourse::LEVEL_COUNT>, BotanyQuiz::make,
              nullptr),
    GUME_QUIZ("humanbody", Subject::Living, 1, levels<HumanBodyCourse::LEVEL_COUNT>, HumanBodyQuiz::make,
              nullptr),
    GUME_QUIZ("bodysystems", Subject::Living, 1, levels<BodySystemsCourse::LEVEL_COUNT>, BodySystemsQuiz::make,
              nullptr),
    GUME_QUIZ("colormix", Subject::Science, 1, levels<ColorMixCourse::LEVEL_COUNT>, ColorMixQuiz::make,
              ColorMixQuiz::draw),
    GUME_QUIZ("elements", Subject::Science, 1, levels<ElementsCourse::LEVEL_COUNT>, ElementsQuestions::make,
              nullptr),
    GUME_QUIZ("space", Subject::Science, 1, levels<SpaceCourse::LEVEL_COUNT>, SpaceQuiz::make,
              nullptr),
};

GUME_NO_QUIZ("mixbag", "it is the game that asks the others")
GUME_NO_QUIZ("money", "its questions are read off drawn coins and notes, which need its whole screen")
GUME_NO_QUIZ("signs", "its hands and which sign comes next are its screen's own, weighted by what is mastered")
GUME_NO_QUIZ("shapecolor", "a round is matching shapes, not one question with four answers")
GUME_NO_QUIZ("sort", "the answer is an order")
GUME_NO_QUIZ("oddone", "the answer is a card in a grid, against the clock")
GUME_NO_QUIZ("pencilmath", "a sum is worked box by box")
GUME_NO_QUIZ("memory", "pairs are found, nothing is asked")
GUME_NO_QUIZ("cinnamon", "a pattern is played back")
GUME_NO_QUIZ("circuits", "the answer is a circuit the player builds")
GUME_NO_QUIZ("wordsearch", "words are found in a grid")
GUME_NO_QUIZ("crossword", "words are spelled into a grid")
GUME_NO_QUIZ("trace", "letters are drawn")
GUME_NO_QUIZ("cursive", "letters are drawn")
GUME_NO_QUIZ("likho", "letters are drawn")
GUME_NO_QUIZ("piano", "it is an instrument")
GUME_NO_QUIZ("microku", "a puzzle")
GUME_NO_QUIZ("slide", "a puzzle")
GUME_NO_QUIZ("maze", "a puzzle")
GUME_NO_QUIZ("whack", "quick taps, nothing is asked")
GUME_NO_QUIZ("dice", "a tool")
GUME_NO_QUIZ("coinflip", "a tool")
GUME_NO_QUIZ("chess", "a board game")
GUME_NO_QUIZ("tictactoe", "a board game")
GUME_NO_QUIZ("ludo", "a board game")
GUME_NO_QUIZ("seabattle", "a board game")
GUME_NO_QUIZ("backgammon", "a board game")
GUME_NO_QUIZ("go", "a board game")
GUME_NO_QUIZ("mancala", "a board game")
GUME_NO_QUIZ("mosaic", "a board game")
GUME_NO_QUIZ("mirabble", "a board game")
GUME_NO_QUIZ("micropoly", "a board game")

const char* const SUBJECT_NAMES[] = {
    Lang::key("Numbers"), Lang::key("Fractions"), Lang::key("Time"), Lang::key("Words"),
    Lang::key("Places"), Lang::key("Living things"), Lang::key("Science"),
};
static_assert(sizeof(SUBJECT_NAMES) / sizeof(SUBJECT_NAMES[0]) == SUBJECT_COUNT, "a name for every subject");

}   // namespace

const char* subjectName(Subject subject) {
    const uint8_t i = static_cast<uint8_t>(subject);
    return i < SUBJECT_COUNT ? SUBJECT_NAMES[i] : "";
}

const char* everySubject() { return Lang::key("every subject together"); }

const Provider* of(const char* gameId) {
    for (const Provider& p : PROVIDERS) {
        if (p.id != nullptr && strcmp(p.id, gameId) == 0) return &p;
    }
    return nullptr;
}

const Provider* at(uint8_t index) {
    return index < sizeof(PROVIDERS) / sizeof(PROVIDERS[0]) ? &PROVIDERS[index] : nullptr;
}

const Speech& speech() {
    static const Speech SAY = {Lang::tr, colourName, FlagQuiz::countryName};
    return SAY;
}

}   // namespace Quiz
