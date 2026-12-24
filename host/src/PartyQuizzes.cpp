// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The quizzes group play asks in words, sums, clocks and pies: one adapter a
 * course, and one line in SOURCES. See PartyQuiz.h for the rules an adapter
 * keeps. The flags and states are in PartyQuizMaps.cpp, because they need
 * map-n-flag's pictures and this file is built by a host test without it. */
#include "PartyQuiz.h"

#include "games/AnimalsCourse.h"
#include "games/BotanyCourse.h"
#include "games/ElementsCourse.h"
#include "games/FractionsCourse.h"
#include "games/GreCourse.h"
#include "games/HumanBodyCourse.h"
#include "games/MathCourse.h"
#include "games/MultiplicationCourse.h"
#include "games/PercentCourse.h"
#include "games/RomanCourse.h"
#include "games/SpaceCourse.h"
#include "games/SpanishCourse.h"
#include "games/TimeCourse.h"
#include "ui/LangText.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace PartyQuiz {
namespace {

/* Another number from the same seed: which item, then the course's own
 * random number. */
uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* Room to compose in before a line is copied into a Question, so that a
 * translation longer than the field is cut between characters by
 * LangText::copy() rather than mid-letter by snprintf(). */
constexpr size_t ROOM = 1024;

template <size_t N>
void put(char (&out)[N], const char* text) {
    LangText::copy(out, N, text ? text : "");
}

/* printf into `out`: the format is often a translation. */
template <size_t N>
void putf(char (&out)[N], const char* format, ...) {
    char tmp[ROOM];
    va_list args;
    va_start(args, format);
    std::vsnprintf(tmp, sizeof tmp, format, args);
    va_end(args);
    LangText::copy(out, N, tmp);
}

/* A course function that writes into a buffer of a given size, given the
 * room and then copied into `out`. */
template <size_t N, typename Write>
void into(char (&out)[N], Write write) {
    char tmp[ROOM];
    tmp[0] = '\0';
    write(tmp, sizeof tmp);
    LangText::copy(out, N, tmp);
}

/* A course question that is text, a list of options and options[0] the
 * answer (Space, Animals, Botany, Human Body). The course wrote the text
 * through `tr`; its options are English, translated as the game draws them,
 * so here as they are copied. */
template <typename Q>
void copyText(const Q& c, Question& q, uint8_t count, Lang::Words tr) {
    put(q.text, c.text);
    for (int i = 0; i < count; ++i) put(q.options[i], c.options[i][0] ? tr(c.options[i]) : "");
    q.count = count;
}

/* An answer at `correct` among four strings, moved to options[0]. */
void answerFirst(Question& q, uint8_t correct) {
    if (correct == 0 || correct >= q.count) return;
    char tmp[OPTION_MAX];
    std::memcpy(tmp, q.options[0], OPTION_MAX);
    std::memcpy(q.options[0], q.options[correct], OPTION_MAX);
    std::memcpy(q.options[correct], tmp, OPTION_MAX);
}

/* ---- Words ---- */

bool space(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    uint32_t s = seed | 1u;
    const uint16_t pool = SpaceCourse::poolSize(level);
    SpaceCourse::Question c;
    SpaceCourse::make(level, static_cast<uint16_t>(stir(s) % (pool ? pool : 1)), stir(s), c, tr);
    copyText(c, q, 4, tr);
    return true;
}

bool animals(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    uint32_t s = seed | 1u;
    const uint16_t pool = AnimalsCourse::poolSize(level);
    AnimalsCourse::Question c;
    AnimalsCourse::make(level, static_cast<uint16_t>(stir(s) % (pool ? pool : 1)), stir(s), c, tr);
    copyText(c, q, 4, tr);
    return true;
}

/* A plant with an arrow on it is BotanyGame's own drawing: not asked. */
bool botany(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    uint32_t s = seed | 1u;
    const uint16_t pool = BotanyCourse::poolSize(level);
    BotanyCourse::Question c;
    BotanyCourse::make(level, static_cast<uint16_t>(stir(s) % (pool ? pool : 1)), stir(s), c, tr);
    if (c.picture >= 0) return false;
    copyText(c, q, 4, tr);
    return true;
}

/* "Which organ is lit up?" needs the body with a part lit: not asked. A
 * question asked first and lit afterwards is asked in words alone. */
bool humanBody(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    uint32_t s = seed | 1u;
    const uint16_t pool = HumanBodyCourse::poolSize(level);
    HumanBodyCourse::Question c;
    HumanBodyCourse::make(level, static_cast<uint16_t>(stir(s) % (pool ? pool : 1)), stir(s), c, tr);
    if (c.showFirst) return false;
    copyText(c, q, c.count == 2 ? 2 : 4, tr);
    return true;
}

/* "Find it in the table" is a press on the table: not asked. */
bool elements(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace EC = ElementsCourse;
    uint32_t s = seed | 1u;
    const uint8_t tier = EC::tierFor(level);
    const uint16_t pool = elementPoolSize(tier);
    if (pool == 0) return false;
    const uint8_t e = elementFromPool(static_cast<uint16_t>(stir(s) % pool), tier);
    if (e == 0xFF) return false;
    EC::Question c;
    EC::make(level, e, static_cast<uint8_t>(stir(s) % 8), stir(s), c);
    if (c.count < 2) return false;
    into(q.text, [&](char* out, size_t len) { EC::prompt(c, out, len, tr); });
    for (uint8_t i = 0; i < c.count && i < 4; ++i) {
        into(q.options[i], [&](char* out, size_t len) { EC::label(c, c.values[i], out, len, tr); });
    }
    q.count = c.count;
    return true;
}

/* The Spanish words are what is taught, and the game shows each word and
 * its English meaning as they are: only the question is translated. */
bool spanish(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace SC = SpanishCourse;
    uint32_t s = seed | 1u;
    const uint16_t pool = SC::poolSize(level);
    if (pool == 0) return false;
    SC::Question c;
    SC::make(level, static_cast<uint16_t>(stir(s) % pool), stir(s), c);
    put(q.text, SC::prompt(c.ask, tr));
    put(q.subject, SC::subject(c));
    for (uint8_t i = 0; i < 4; ++i) put(q.options[i], SC::optionText(c, i));
    q.count = 4;
    answerFirst(q, c.correct);
    return true;
}

/* GRE Words teaches English words: the word, its meaning and its example
 * stay English, and only the question around them is translated. */
bool gre(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace GC = GreCourse;
    uint32_t s = seed | 1u;
    const uint16_t word = static_cast<uint16_t>(stir(s) % GRE_WORD_COUNT);
    const GC::Kind kind = GC::kindFor(level, word, stir(s));
    uint16_t opts[4];
    uint8_t correct = 0;
    GC::options(level, word, stir(s), opts, correct);
    const GreWord& w = GRE_WORDS[word];
    if (kind == GC::Kind::Meaning) {
        put(q.text, tr("What does this word mean?"));
        put(q.subject, w.word);
    } else if (kind == GC::Kind::Recall) {
        putf(q.text, tr("Which word means: %s?"), w.meaning);
    } else {
        char gap[TEXT_MAX];
        if (!GC::blank(w.example, w.word, gap, sizeof gap)) return false;
        putf(q.text, tr("Fill the gap: %s"), gap);
    }
    for (uint8_t i = 0; i < 4; ++i) put(q.options[i], kind == GC::Kind::Meaning ? GRE_WORDS[opts[i]].meaning : GRE_WORDS[opts[i]].word);
    q.count = 4;
    answerFirst(q, correct);
    return true;
}

/* ---- Numbers ---- */

bool math(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace MC = MathCourse;
    uint32_t s = seed | 1u;
    MC::Question c;
    if (MC::numbered(level)) {
        if (!MC::makeNumbered(level, static_cast<uint16_t>(stir(s) % MC::poolSize(level)), c)) return false;
    } else {
        MC::makeDrawn(level, stir(s), c);
    }
    MC::makeOptions(level, c, stir(s));
    put(q.text, tr("Work it out"));
    into(q.subject, [&](char* out, size_t len) { MC::equation(c, out, len); });
    for (uint8_t i = 0; i < 4; ++i) putf(q.options[i], "%d", c.options[i]);
    q.count = 4;
    answerFirst(q, c.correct);
    return true;
}

bool times(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace XC = MultiplicationCourse;
    uint32_t s = seed | 1u;
    const uint16_t pool = XC::poolSize(level);
    const XC::Question c = XC::makeQuestion(level, static_cast<uint16_t>(stir(s) % (pool ? pool : 1)), stir(s));
    char left[8], right[16];
    c.sides(left, sizeof left, right, sizeof right);
    put(q.text, tr(c.prompt()));
    /* The times and division signs, in UTF-8. */
    putf(q.subject, "%s %s %s", left, c.op == XC::Op::Times ? "\xC3\x97" : "\xC3\xB7", right);
    for (uint8_t i = 0; i < 4; ++i) putf(q.options[i], "%u", static_cast<unsigned>(c.options[i]));
    q.count = 4;
    answerFirst(q, c.correct);
    return true;
}

bool roman(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace RC = RomanCourse;
    uint32_t s = seed | 1u;
    RC::Question c;
    if (RC::numbered(level)) {
        if (!RC::make(level, static_cast<uint16_t>(stir(s) % RC::poolSize(level)), stir(s), c)) return false;
    } else {
        RC::makeDrawn(level, stir(s), c);
    }
    put(q.text, c.askNumber ? tr("What number is this?") : tr("Write this in Roman numerals"));
    put(q.subject, c.subject);
    for (uint8_t i = 0; i < 4; ++i) put(q.options[i], c.options[i]);
    q.count = 4;
    answerFirst(q, c.correct);
    return true;
}

/* The clock is drawn on the television (HostPartyQuiz.cpp). */
bool time(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace TC = TimeCourse;
    uint32_t s = seed | 1u;
    TC::Question c;
    if (TC::numbered(level)) {
        if (!TC::makeNumbered(level, static_cast<uint16_t>(stir(s) % TC::poolSize(level)), stir(s), c)) return false;
    } else {
        TC::makeDrawn(level, stir(s), c);
    }
    into(q.text, [&](char* out, size_t len) { TC::prompt(c, out, len, tr); });
    for (uint8_t i = 0; i < 4; ++i) {
        into(q.options[i], [&](char* out, size_t len) { TC::format(c.label, c.options[i], out, len, tr); });
    }
    q.count = 4;
    answerFirst(q, c.correct);
    q.picture = Picture::Clock;
    q.a = c.shown;
    q.b = c.minuteMarks ? 1 : 0;
    return true;
}

/* Pick-a-pie has pies for answers, which a phone's button cannot be: not
 * asked. A pie to name, or two to compare, is drawn on the television. */
bool fractions(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace FC = FractionsCourse;
    uint32_t s = seed | 1u;
    FC::Question c;
    if (FC::numbered(level)) {
        if (!FC::make(level, static_cast<uint16_t>(stir(s) % FC::poolSize(level)), stir(s), c)) return false;
    } else {
        FC::makeDrawn(level, stir(s), c);
    }
    if (c.mode == FC::Mode::FindThePie) return false;
    put(q.text, FC::prompt(c, tr));
    if (c.mode == FC::Mode::Compare) {
        char a[16], b[16];
        FC::text(c.a, a, sizeof a);
        FC::text(c.b, b, sizeof b);
        put(q.options[0], a);
        put(q.options[1], b);
        q.count = 2;
        if (c.hidePies) {
            putf(q.subject, tr("%s  or  %s"), a, b);
        } else {
            q.picture = Picture::TwoPies;
            q.a = c.a.n;
            q.b = c.a.d;
            q.c = c.b.n;
            q.d = c.b.d;
        }
        answerFirst(q, c.correct);
        return true;
    }
    for (uint8_t i = 0; i < 4; ++i) into(q.options[i], [&](char* out, size_t len) { FC::text(c.options[i], out, len); });
    q.count = 4;
    if (c.mode == FC::Mode::NameThePie) {
        if (c.a.whole > 0) return false;
        q.picture = Picture::Pie;
        q.a = c.a.n;
        q.b = c.a.d;
    } else {
        into(q.subject, [&](char* out, size_t len) { FC::questionText(c, out, len, tr); });
    }
    answerFirst(q, c.correct);
    return true;
}

/* Shading a circle is a slider on the solo screen: not asked. */
bool percent(uint8_t level, uint32_t seed, Question& q, Lang::Words tr) {
    namespace PC = PercentCourse;
    uint32_t s = seed | 1u;
    const uint16_t pool = PC::poolSize(level);
    if (pool == 0) return false;
    PC::Question c;
    if (!PC::make(level, static_cast<uint16_t>(stir(s) % pool), stir(s), c)) return false;
    if (c.mode == PC::Mode::Shade) return false;
    if (c.mode == PC::Mode::Read) {
        put(q.text, tr("What percent is shaded?"));
        q.picture = Picture::Pie;
        q.a = c.percent;
        q.b = 100;
    } else {
        put(q.text, tr("Work it out"));
        into(q.subject, [&](char* out, size_t len) { PC::prompt(c, out, len, tr); });
    }
    for (uint8_t i = 0; i < 4; ++i) {
        into(q.options[i], [&](char* out, size_t len) { PC::optionText(c, c.options[i], out, len); });
    }
    q.count = 4;
    answerFirst(q, c.correct);
    return true;
}

/* The level names, as each course words them: English, translated where
 * HostPartyQuiz.cpp shows them. */
const char* spaceLevel(uint8_t l) { return SpaceCourse::levelName(l); }
const char* animalsLevel(uint8_t l) { return AnimalsCourse::levelName(l); }
const char* botanyLevel(uint8_t l) { return BotanyCourse::levelName(l); }
const char* bodyLevel(uint8_t l) { return HumanBodyCourse::levelName(l); }
const char* elementsLevel(uint8_t l) { return ElementsCourse::levelName(l); }
const char* spanishLevel(uint8_t l) { return SpanishCourse::levelName(l); }
const char* greLevel(uint8_t l) { return GreCourse::levelName(l); }
const char* mathLevel(uint8_t l) { return MathCourse::level(l).name; }
const char* timesLevel(uint8_t l) { return MultiplicationCourse::spec(l).name; }
const char* romanLevel(uint8_t l) { return RomanCourse::levelName(l); }
const char* timeLevel(uint8_t l) { return TimeCourse::levelName(l); }
const char* fractionsLevel(uint8_t l) { return FractionsCourse::levelName(l); }
const char* percentLevel(uint8_t l) { return PercentCourse::levelName(l); }

/* One line a quiz. The id is the game's own, the title the launcher's. */
const Source SOURCES[] = {
    {"animals", Lang::key("Animals"), AnimalsCourse::LEVEL_COUNT, animalsLevel, animals},
    {"botany", Lang::key("Botany"), BotanyCourse::LEVEL_COUNT, botanyLevel, botany},
    {"elements", Lang::key("Elements"), ElementsCourse::LEVEL_COUNT, elementsLevel, elements},
    {"fractions", Lang::key("Fractions"), FractionsCourse::LEVEL_COUNT, fractionsLevel, fractions},
    {"grewords", Lang::key("GRE Words"), GreCourse::LEVEL_COUNT, greLevel, gre},
    {"humanbody", Lang::key("Human Body"), HumanBodyCourse::LEVEL_COUNT, bodyLevel, humanBody},
    {"math", Lang::key("Math"), MathCourse::LEVEL_COUNT, mathLevel, math},
    {"multiply", Lang::key("Multiply"), MultiplicationCourse::LEVEL_COUNT, timesLevel, times},
    {"percent", Lang::key("Percent"), PercentCourse::LEVEL_COUNT, percentLevel, percent},
    {"roman", Lang::key("Roman"), RomanCourse::LEVEL_COUNT, romanLevel, roman},
    {"space", Lang::key("Space"), SpaceCourse::LEVEL_COUNT, spaceLevel, space},
    {"spanish", Lang::key("Spanish"), SpanishCourse::LEVEL_COUNT, spanishLevel, spanish},
    {"time", Lang::key("Time"), TimeCourse::LEVEL_COUNT, timeLevel, time},
};

}   // namespace

const Source* textSources(int& count) {
    count = static_cast<int>(sizeof SOURCES / sizeof SOURCES[0]);
    return SOURCES;
}

}   // namespace PartyQuiz
