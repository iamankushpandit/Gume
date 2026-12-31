// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: animals botany humanbody bodysystems space roman math multiply counting fingers numberline shapearith time percent fractions sort calendar flags states stateflags statemaps

// Host-side test of src/ui/ButtonText.h against every answer a quiz can deal
// (issue 194): every option string of every level of every course, laid into
// that game's own answer button, in English and in each lang/*.po, must be
// kept whole by ButtonText::choose() -- the one rule Ui::drawButton() follows.
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src -I src/games test/host/answers_whole_test.cpp src/ui/LangText.cpp src/ui/LangGlyphs.cpp -o answers_whole_test && ./answers_whole_test
//
// Measured with the boards' own glyph advances: font 2 and font 4 are
// TFT_eSPI 2.5.43's tables (tools/lang_fit.py, FONT2 and FONT4), font 1 is
// 6px a character. A character outside 32..126 is given the widest advance
// of its font (font 1: 6, font 2: 10, font 4: 25), an upper bound: the games
// are translated only on Linux and Android, and the PC build narrows its
// FreeSans so that no word is wider than the bitmap font draws it
// (host/CLAUDE.md), so the board widths stand for it. A Devanagari sign
// that stands above or below its letter (the candrabindu, anusvara, nukta,
// the vowel signs u, uu, the vocalic r's, e, ai, and the virama) takes no
// width of its own; every other sign is counted at the widest advance.
//
// Line heights are Lang::lineHeight()'s: 8/16/26 for English, Spanish, French,
// Russian and Portuguese, and the host's taller Hindi line (HostLangGlyphs.cpp:
// LANG_TALL_ABOVE {4, 2, 3}, LANG_TALL_BELOW {5, 2, 4}) for Hindi.
//
// Translations are read from lang/*.po at run time (the runner starts every
// test at the repository's root); an entry with an empty msgstr is skipped.
// Country names, capitals and the US states are read from the source tables
// they are compiled from, for the same reason: those files include Arduino.
//
// Each answer button below is restated from its game's layout, with the file
// and line it comes from. Not covered, and why: Spanish and Money draw their
// own text over an empty drawButton(); GRE Words, Elements, Odd One Out,
// Shapes, Colour Mix, Memory and Cinnamon draw no answers with drawButton().
//
// Mix Bag asks these quizzes' questions in buttons of its own, so every answer
// is laid into those as well, in the part beside a tick or a cross
// (MixBagLayout.h: 149 x 38 and 216 x 28, each less MARK_ROOM). Its answers
// from the quizzes above that are not covered here are mix_bag_test.cpp's.
#include "ui/ButtonText.h"
#include "ui/LangText.h"

#include "AnimalsCourse.h"
#include "BotanyCourse.h"
#include "CalendarCourse.h"
#include "CountingCourse.h"
#include "FingersCourse.h"
#include "FractionsCourse.h"
#include "HumanBodyCourse.h"
#include "BodySystemsCourse.h"
#include "BodySystemsLayout.h"
#include "MathCourse.h"
#include "MultiplicationCourse.h"
#include "NumberLineCourse.h"
#include "PercentCourse.h"
#include "RomanCourse.h"
#include "ShapeArithCourse.h"
#include "SortCourse.h"
#include "SpaceCourse.h"
#include "TimeCourse.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                      \
    do {                                                                      \
        ++checks;                                                             \
        if (!(cond)) {                                                        \
            ++failures;                                                       \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                       \
            printf(__VA_ARGS__);                                              \
            printf("\n");                                                     \
        }                                                                     \
    } while (0)

/* ---- the boards' advances ---------------------------------------------- */

static const uint8_t FONT2[95] = {
    6, 3, 4, 9, 8, 9, 9, 3, 7, 7, 8, 6, 3, 6, 5, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 3, 3, 6, 6, 6, 8,
    9, 8, 8, 8, 8, 8, 8, 8, 8, 4, 8, 8, 7, 10, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 10, 8, 8, 8, 4, 7, 4, 7, 9,
    4, 7, 7, 7, 7, 7, 6, 7, 7, 4, 5, 6, 4, 8, 7, 8,
    7, 8, 6, 6, 5, 7, 8, 8, 6, 7, 7, 5, 3, 5, 8};
static const uint8_t FONT4[95] = {
    5, 8, 8, 19, 14, 21, 17, 6, 8, 8, 12, 10, 7, 8, 7, 8,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 7, 7, 14, 9, 14, 13,
    25, 16, 17, 18, 18, 16, 15, 19, 18, 6, 13, 17, 13, 21, 18, 19,
    16, 19, 17, 16, 14, 18, 15, 23, 15, 16, 16, 9, 13, 9, 12, 13,
    9, 14, 15, 13, 15, 14, 8, 15, 15, 6, 6, 12, 6, 22, 15, 15,
    15, 15, 8, 12, 7, 14, 12, 18, 13, 13, 12, 13, 13, 13, 15};
/* The widest advance of each font, for a character the table has not. */
constexpr int16_t WIDEST1 = 6, WIDEST2 = 10, WIDEST4 = 25;

static int16_t widthOf(const char* s, size_t n, uint8_t font) {
    const std::string t(s, n);
    const char* p = t.c_str();
    int w = 0;
    while (*p != '\0') {
        const uint16_t c = LangText::next(p);
        if (c == 0) continue;
        const bool overOrUnder = (c >= 0x0900 && c <= 0x0902) || c == 0x093C ||
                                 (c >= 0x0941 && c <= 0x0948) || c == 0x094D ||
                                 c == 0x0962 || c == 0x0963;
        if (overOrUnder) continue;
        if (c >= 32 && c < 127) {
            w += font == 1 ? 6 : (font == 2 ? FONT2[c - 32] : FONT4[c - 32]);
        } else {
            w += font == 1 ? WIDEST1 : (font == 2 ? WIDEST2 : WIDEST4);
        }
    }
    return static_cast<int16_t>(w);
}
static int16_t widthAll(const std::string& s, uint8_t font) { return widthOf(s.c_str(), s.size(), font); }

static int16_t lineEnglish(uint8_t font) { return font == 1 ? 8 : (font == 2 ? 16 : 26); }
static int16_t lineHindi(uint8_t font) { return font == 1 ? 8 + 4 + 5 : (font == 2 ? 16 + 2 + 2 : 26 + 3 + 4); }

/* ---- the translations --------------------------------------------------- */

static const char* const LANGS[] = {"en", "es", "fr", "hi", "ru", "pt"};
constexpr int LANG_COUNT = 6;
static std::map<std::string, std::string> s_po[LANG_COUNT];
static int s_lang = 0;
static bool s_hit = false;

static std::string unquote(const std::string& line) {
    const size_t a = line.find('"');
    const size_t b = line.rfind('"');
    if (a == std::string::npos || b <= a) return std::string();
    std::string out;
    for (size_t i = a + 1; i < b; ++i) {
        if (line[i] == '\\' && i + 1 < b) {
            const char e = line[++i];
            out += e == 'n' ? '\n' : (e == 't' ? '\t' : e);
        } else {
            out += line[i];
        }
    }
    return out;
}

static bool readPo(int lang) {
    std::ifstream in(std::string("lang/") + LANGS[lang] + ".po");
    if (!in) return false;
    std::string line, ctxt, id, str;
    std::string* into = nullptr;
    auto flush = [&]() {
        if (!id.empty() && !str.empty()) s_po[lang][ctxt.empty() ? id : ctxt + '\x04' + id] = str;
        ctxt.clear();
        id.clear();
        str.clear();
        into = nullptr;
    };
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("msgctxt ", 0) == 0) {
            flush();
            ctxt = unquote(line);
            into = &ctxt;
        } else if (line.rfind("msgid ", 0) == 0) {
            if (!id.empty() || !str.empty()) flush();
            id = unquote(line);
            into = &id;
        } else if (line.rfind("msgid_plural", 0) == 0) {
            into = nullptr;
        } else if (line.rfind("msgstr", 0) == 0) {
            str = unquote(line);
            into = &str;
        } else if (!line.empty() && line[0] == '"') {
            if (into != nullptr) *into += unquote(line);
        } else if (line.empty()) {
            flush();
        }
    }
    flush();
    return true;
}

/* Lang::tr's shape, over the .po of s_lang. */
static const char* trPo(const char* english) {
    if (s_lang == 0) return english;
    const auto it = s_po[s_lang].find(english);
    if (it == s_po[s_lang].end()) return english;
    s_hit = true;
    return it->second.c_str();
}
static const char* trcPo(const char* context, const char* english) {
    if (s_lang == 0) return english;
    const auto it = s_po[s_lang].find(std::string(context) + '\x04' + english);
    if (it == s_po[s_lang].end()) return english;
    s_hit = true;
    return it->second.c_str();
}

/* ---- the games ---------------------------------------------------------- */

struct Button {
    const char* where;      // "landscape", "portrait", or a button's name
    int16_t w, h;
    uint8_t font;           // what the game passes drawButton()
};

struct Quiz {
    const char* id;
    std::vector<Button> buttons;
    /* Every label, per language. English is LANGS[0]. */
    std::set<std::string> labels[LANG_COUNT];
};

/* A deque: a reference to a quiz stays good while more are added. */
static std::deque<Quiz> s_quizzes;

static Quiz& quiz(const char* id, std::vector<Button> buttons) {
    s_quizzes.push_back(Quiz{id, buttons, {}});
    return s_quizzes.back();
}

/* A label made in English and translated with tr(), as most quizzes draw. */
static void addWord(Quiz& q, const char* english, bool translated = true) {
    if (english == nullptr || english[0] == '\0') return;
    q.labels[0].insert(english);
    if (!translated) return;
    for (int l = 1; l < LANG_COUNT; ++l) {
        s_lang = l;
        s_hit = false;
        const char* t = trPo(english);
        if (s_hit) q.labels[l].insert(t);
    }
    s_lang = 0;
}

/* A label the game composes with tr() (Time's words, Calendar's names). */
template <class Make>
static void addComposed(Quiz& q, Make make) {
    for (int l = 0; l < LANG_COUNT; ++l) {
        s_lang = l;
        s_hit = false;
        char buf[160] = {};
        make(trPo, buf, sizeof(buf));
        if (buf[0] != '\0' && (l == 0 || s_hit)) q.labels[l].insert(buf);
    }
    s_lang = 0;
}

static void addNumber(Quiz& q, long v) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%ld", v);
    addWord(q, buf, false);
}

/* Seeds for a drawn question, or for the order of a numbered one's options. */
static uint32_t seedAt(uint32_t k) { return (k + 1) * 2654435761u ^ 0x9E3779B9u; }

/* Four answers as the screen shows them in the language of the moment, and no
 * two of them the same words: English keeps a flock and a pack apart, and a
 * translation that did not offered the right answer twice. */
template <class Options>
static void fourAnswers(Quiz& q, const char* text, const Options& options) {
    std::string said[4];
    for (int o = 0; o < 4; ++o) {
        said[o] = trPo(options[o]);
        if (!said[o].empty()) q.labels[s_lang].insert(said[o]);
    }
    for (int a = 0; a < 4; ++a) {
        for (int b = a + 1; b < 4; ++b) {
            CHECK(said[a].empty() || said[a] != said[b], "%s, %s: \"%s\" is two of the four answers (%s and %s) to: %s", q.id,
                  LANGS[s_lang], said[a].c_str(), options[a], options[b], text);
        }
    }
}

/* Animals, Botany, Space: AnimalsGame.cpp:73-78, BotanyGame.cpp:81-89 and
 * SpaceGame.cpp:76-84, layoutFor(): landscape answers 132 x 38 (Math's four
 * rects); portrait four full rows of w - 24 = 216, 34 tall (Space's 30,
 * and all three in Hindi: TallNote.h). Font
 * 2 (Ui::Type::Text), AnimalsGame.cpp:398, BotanyGame.cpp:476,
 * SpaceGame.cpp:412. */
template <class Question, class Make>
static void textCourse(Quiz& q, uint8_t levels, uint16_t (*pool)(uint8_t), Make make) {
    for (uint8_t level = 1; level <= levels; ++level) {
        const uint16_t n = pool(level);
        for (uint16_t item = 0; item < n; ++item) {
            for (uint32_t k = 0; k < 30; ++k) {
                for (int l = 0; l < LANG_COUNT; ++l) {
                    s_lang = l;
                    Question question;
                    make(level, item, seedAt(k), question);
                    fourAnswers(q, question.text, question.options);
                }
                s_lang = 0;
            }
        }
    }
}

static void collectTextQuizzes() {
    {
        Quiz& q = quiz("animals", {{"landscape", 132, 38, 2}, {"portrait", 216, 34, 2}, {"portrait, Hindi", 216, 30, 2}});
        textCourse<AnimalsCourse::Question>(q, AnimalsCourse::LEVEL_COUNT, AnimalsCourse::poolSize,
                                            [](uint8_t l, uint16_t i, uint32_t s, AnimalsCourse::Question& x) {
                                                AnimalsCourse::make(l, i, s, x, trPo);
                                            });
    }
    /* A baby is asked about only where the language has a name for it. */
    for (int l = 0; l < LANG_COUNT; ++l) {
        s_lang = l;
        int named = 0;
        for (uint8_t g = 0; g < AnimalsCourse::BABY_ANIMAL_COUNT; ++g) {
            const AnimalsCourse::BabyAnimal& a = AnimalsCourse::BABY_ANIMALS[AnimalsCourse::babyAsked(g, trPo)];
            CHECK(AnimalsCourse::babyHasName(a, trPo), "%s: \"%s\" says its own question", LANGS[l],
                  AnimalsCourse::babyName(a, trPo));
            if (AnimalsCourse::babyHasName(AnimalsCourse::BABY_ANIMALS[g], trPo)) ++named;
        }
        CHECK(named >= 8, "%s: only %d animals whose baby has a name", LANGS[l], named);
        CHECK(l != 0 || named == AnimalsCourse::BABY_ANIMAL_COUNT, "English asks about %d animals", named);
        printf("%s: %d animals whose baby has a name\n", LANGS[l], named);
    }
    s_lang = 0;
    {
        Quiz& q = quiz("botany", {{"landscape", 132, 38, 2}, {"portrait", 216, 34, 2}, {"portrait, Hindi", 216, 30, 2}});
        textCourse<BotanyCourse::Question>(q, BotanyCourse::LEVEL_COUNT, BotanyCourse::poolSize,
                                           [](uint8_t l, uint16_t i, uint32_t s, BotanyCourse::Question& x) {
                                               BotanyCourse::make(l, i, s, x);
                                           });
    }
    {
        Quiz& q = quiz("space", {{"landscape", 132, 38, 2}, {"portrait", 216, 30, 2}});
        textCourse<SpaceCourse::Question>(q, SpaceCourse::LEVEL_COUNT, SpaceCourse::poolSize,
                                          [](uint8_t l, uint16_t i, uint32_t s, SpaceCourse::Question& x) {
                                              SpaceCourse::make(l, i, s, x);
                                          });
    }
    {
        /* HumanBodyGame.cpp:31, BTN_W 106 and BTN_H 38, landscape only (no
         * playsInPortrait()); font 2 at HumanBodyGame.cpp:516. */
        Quiz& q = quiz("humanbody", {{"landscape", 106, 38, 2}});
        textCourse<HumanBodyCourse::Question>(q, HumanBodyCourse::LEVEL_COUNT, HumanBodyCourse::poolSize,
                                              [](uint8_t l, uint16_t i, uint32_t s, HumanBodyCourse::Question& x) {
                                                  HumanBodyCourse::make(l, i, s, x);
                                              });
    }
    {
        /* BodySystemsLayout.h, an answer's row less its MARK_ROOM: every
         * kind of question whose answers are words, those Mix Bag leaves out
         * included. */
        namespace BC = BodySystemsCourse;
        Quiz& q = quiz("bodysystems", {{"landscape", 176, 23, 2}, {"portrait", 96, 41, 2}});
        for (uint8_t level = 1; level <= BC::LEVEL_COUNT; ++level) {
            for (uint16_t item = 0; item < BC::poolSize(level); ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    BC::Question x;
                    BC::make(level, item, seedAt(s), x);
                    if (x.kind == BC::Kind::Next) continue;     // its answers are places
                    for (const char* o : x.option) addWord(q, o, true);
                }
            }
        }
        /* And the names of the way so far, beside the body. They are no
         * button's words, so the air a button keeps is given back. */
        auto step = [](const char* where, const BodySystemsLayout::Layout& L) {
            return Button{where, static_cast<int16_t>(L.wayWidth() + ButtonText::INSET), L.wayStep(), 2};
        };
        Quiz& way = quiz("bodysystems, the way", {step("a step, landscape", BodySystemsLayout::LANDSCAPE),
                                                  step("a step, portrait", BodySystemsLayout::PORTRAIT)});
        for (const BC::Journey& j : BC::JOURNEYS) {
            if (!BC::somewhere(j.steps[0].spot)) continue;
            for (uint8_t i = 0; i < j.count; ++i) addWord(way, j.steps[i].name, true);
        }
    }
}

static void collectNumberQuizzes() {
    {
        /* RomanGame.cpp:40-51: landscape 132 x 38, portrait 216 x 32; font 4
         * (Ui::Type::Display) at RomanGame.cpp:505. Numerals: untranslated. */
        Quiz& q = quiz("roman", {{"landscape", 132, 38, 4}, {"portrait", 216, 32, 4}});
        for (uint8_t level = 1; level <= RomanCourse::LEVEL_COUNT; ++level) {
            const uint16_t n = RomanCourse::poolSize(level);
            const uint32_t draws = n > 0 ? n : 6000;
            for (uint32_t k = 0; k < draws; ++k) {
                for (uint32_t s = 0; s < (n > 0 ? 8u : 1u); ++s) {
                    RomanCourse::Question x;
                    if (n > 0) RomanCourse::make(level, static_cast<uint16_t>(k), seedAt(s), x);
                    else RomanCourse::makeDrawn(level, seedAt(k), x);
                    for (int o = 0; o < 4; ++o) addWord(q, x.options[o], false);
                }
            }
        }
    }
    {
        /* MathGame.cpp:51-63: landscape 132 x 38, portrait (240 - 36) / 2 =
         * 102 x 60; font 4 at MathGame.cpp:497. */
        Quiz& q = quiz("math", {{"landscape", 132, 38, 4}, {"portrait", 102, 60, 4}});
        for (uint8_t level = 1; level <= MathCourse::LEVEL_COUNT; ++level) {
            const uint16_t n = MathCourse::poolSize(level);
            const uint32_t draws = n > 0 ? n : 6000;
            for (uint32_t k = 0; k < draws; ++k) {
                MathCourse::Question x;
                if (n > 0) MathCourse::makeNumbered(level, static_cast<uint16_t>(k), x);
                else MathCourse::makeDrawn(level, seedAt(k), x);
                MathCourse::makeOptions(level, x, seedAt(k + 7));
                for (int o = 0; o < 4; ++o) addNumber(q, x.options[o]);
            }
        }
    }
    {
        /* MultiplicationGame.cpp:56-68: landscape 132 x 38, portrait 102 x 60;
         * font 4 at MultiplicationGame.cpp:364. */
        Quiz& q = quiz("multiply", {{"landscape", 132, 38, 4}, {"portrait", 102, 60, 4}});
        for (uint8_t level = 1; level <= MultiplicationCourse::LEVEL_COUNT; ++level) {
            const uint16_t n = MultiplicationCourse::poolSize(level);
            for (uint16_t item = 0; item < n; ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    const MultiplicationCourse::Question x =
                        MultiplicationCourse::makeQuestion(level, item, seedAt(s));
                    for (int o = 0; o < 4; ++o) addNumber(q, x.options[o]);
                }
            }
        }
    }
    {
        /* CountingGame.cpp:81-109: landscape 62 x 40, portrait 102 x 44; font
         * 4 at CountingGame.cpp:615. */
        Quiz& q = quiz("counting", {{"landscape", 62, 40, 4}, {"portrait", 102, 44, 4}});
        for (uint8_t level = 1; level <= CountingCourse::LEVEL_COUNT; ++level) {
            for (uint16_t item = 0; item < CountingCourse::poolSize(level); ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    CountingCourse::Question x;
                    CountingCourse::make(level, item, seedAt(s), x);
                    for (int o = 0; o < 4; ++o) addNumber(q, x.options[o]);
                }
            }
        }
    }
    {
        /* FingerCountGame.cpp:78-92: answers landscape 68 x 34, portrait 48 x
         * 44; Done 144 x 34 and 160 x 44; font 4 at FingerCountGame.cpp:489
         * and 505. */
        Quiz& q = quiz("fingers", {{"landscape", 68, 34, 4}, {"portrait", 48, 44, 4}});
        for (uint8_t level = 1; level <= FingersCourse::LEVEL_COUNT; ++level) {
            for (uint16_t item = 0; item < FingersCourse::poolSize(level); ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    FingersCourse::Question x;
                    FingersCourse::make(level, item, seedAt(s), x);
                    for (int o = 0; o < 4; ++o) addNumber(q, x.options[o]);
                }
            }
        }
        Quiz& done = quiz("fingers", {{"Done, landscape", 144, 34, 4}, {"Done, portrait", 160, 44, 4}});
        addWord(done, "Done");
    }
    {
        /* NumberLineGame.cpp:68-77: landscape 64 x 38, portrait (240 - 36) / 2
         * = 102 x 44; font 4 at NumberLineGame.cpp:463. */
        Quiz& q = quiz("numberline", {{"landscape", 64, 38, 4}, {"portrait", 102, 44, 4}});
        for (uint8_t level = 1; level <= NumberLineCourse::LEVEL_COUNT; ++level) {
            for (uint16_t item = 0; item < NumberLineCourse::poolSize(level); ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    NumberLineCourse::Question x;
                    NumberLineCourse::make(level, item, seedAt(s), x);
                    for (int o = 0; o < 4; ++o) addNumber(q, x.options[o]);
                }
            }
        }
    }
    {
        /* ObjectAddGame.cpp, layoutFor(): landscape 62 x 42, portrait 48 x 38; font 4
         * at ObjectAddGame.cpp:633. */
        Quiz& q = quiz("shapearith", {{"landscape", 62, 42, 4}, {"portrait", 48, 38, 4}});
        for (uint8_t level = 1; level <= ShapeArithCourse::LEVEL_COUNT; ++level) {
            for (uint16_t item = 0; item < ShapeArithCourse::poolSize(level); ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    ShapeArithCourse::Question x;
                    ShapeArithCourse::make(level, item, seedAt(s), x);
                    for (int o = 0; o < 4; ++o) addNumber(q, x.options[o]);
                }
            }
        }
    }
    {
        /* PercentCircleGame.cpp:43-62: landscape 70 x 38, portrait 50 x 46;
         * font 2 at PercentCircleGame.cpp:239. */
        Quiz& q = quiz("percent", {{"landscape", 70, 38, 2}, {"portrait", 50, 46, 2}});
        for (uint8_t level = 1; level <= PercentCourse::LEVEL_COUNT; ++level) {
            for (uint16_t item = 0; item < PercentCourse::poolSize(level); ++item) {
                for (uint32_t s = 0; s < 8; ++s) {
                    PercentCourse::Question x;
                    PercentCourse::make(level, item, seedAt(s), x);
                    for (int o = 0; o < 4; ++o) {
                        char buf[16];
                        PercentCourse::optionText(x, x.options[o], buf, sizeof(buf));
                        addWord(q, buf, false);
                    }
                }
            }
        }
    }
    {
        /* FractionGame.cpp, layoutFor(): written answers landscape 132 x 30 at font 2,
         * portrait (240 - 36) / 2 = 102 x 44 at font 4 (Layout::buttonFont);
         * Left and Right landscape 104 x 34, portrait 100 x 52. Only Name the
         * pie and Written draw options as words (FractionGame.cpp:448-460). */
        Quiz& q = quiz("fractions", {{"landscape", 132, 30, 2}, {"portrait", 102, 44, 4}});
        for (uint8_t level = 1; level <= FractionsCourse::LEVEL_COUNT; ++level) {
            const uint16_t n = FractionsCourse::poolSize(level);
            const uint32_t draws = n > 0 ? n : 4000;
            for (uint32_t k = 0; k < draws; ++k) {
                for (uint32_t s = 0; s < (n > 0 ? 8u : 1u); ++s) {
                    FractionsCourse::Question x;
                    if (n > 0) FractionsCourse::make(level, static_cast<uint16_t>(k), seedAt(s), x);
                    else FractionsCourse::makeDrawn(level, seedAt(k), x);
                    if (x.mode != FractionsCourse::Mode::NameThePie && x.mode != FractionsCourse::Mode::Written)
                        continue;
                    for (int o = 0; o < 4; ++o) {
                        char buf[16];
                        FractionsCourse::text(x.options[o], buf, sizeof(buf));
                        addWord(q, buf, false);
                    }
                }
            }
        }
        Quiz& sides = quiz("fractions", {{"Left/Right, landscape", 104, 34, 2}, {"Left/Right, portrait", 100, 52, 4}});
        addComposed(sides, [](Lang::Words, char* out, size_t len) { snprintf(out, len, "%s", trcPo("a side", "Left")); });
        addComposed(sides, [](Lang::Words, char* out, size_t len) { snprintf(out, len, "%s", trcPo("a side", "Right")); });
    }
    {
        /* SortGame.cpp:44-53 and tileRect() at 101-118: landscape 76 x 44;
         * portrait 160 x 56 for three tiles or fewer, else (240 - 36) / 2 =
         * 102 x 56; font 4 at SortGame.cpp:276. Untranslated. */
        Quiz& few = quiz("sort", {{"landscape", 76, 44, 4}, {"portrait, three tiles", 160, 56, 4}});
        Quiz& many = quiz("sort", {{"landscape", 76, 44, 4}, {"portrait, more tiles", 102, 56, 4}});
        for (uint8_t level = 1; level <= SortCourse::LEVEL_COUNT; ++level) {
            for (uint32_t k = 0; k < 3000; ++k) {
                SortCourse::Round r;
                SortCourse::deal(level, seedAt(k), static_cast<uint8_t>(k & 7), r);
                for (uint8_t t = 0; t < r.count; ++t) {
                    char buf[16];
                    SortCourse::text(r.tiles[t], buf, sizeof(buf));
                    addWord(r.count <= 3 ? few : many, buf, false);
                }
            }
        }
    }
}

static void collectComposedQuizzes() {
    {
        /* TimeGame.cpp:56-70: landscape 132 x 30 at font 2, portrait
         * (240 - 18) / 2 = 111 x 36 at font 4; words always font 2
         * (TimeGame.cpp:454). The game drops a question's four to font 2 when
         * one is wider than font 4 allows; from font 4 ButtonText takes font 2
         * first anyway, so that changes no answer's whole-ness. */
        Quiz& figures = quiz("time", {{"landscape", 132, 30, 2}, {"portrait", 111, 36, 4}});
        Quiz& words = quiz("time", {{"landscape, words", 132, 30, 2}, {"portrait, words", 111, 36, 2}});
        for (uint8_t level = 1; level <= TimeCourse::LEVEL_COUNT; ++level) {
            const uint16_t n = TimeCourse::poolSize(level);
            const uint32_t draws = n > 0 ? n : 6000;
            for (uint32_t k = 0; k < draws; ++k) {
                for (uint32_t s = 0; s < (n > 0 ? 4u : 1u); ++s) {
                    TimeCourse::Question x;
                    if (n > 0) TimeCourse::makeNumbered(level, static_cast<uint16_t>(k), seedAt(s), x);
                    else TimeCourse::makeDrawn(level, seedAt(k), x);
                    Quiz& q = x.label == TimeCourse::Label::Words ? words : figures;
                    for (int o = 0; o < 4; ++o) {
                        const TimeCourse::Label label = x.label;
                        const uint16_t v = x.options[o];
                        addComposed(q, [label, v](Lang::Words tr, char* out, size_t len) {
                            TimeCourse::format(label, v, out, len, tr);
                        });
                    }
                }
            }
        }
    }
    {
        /* SequenceGame.cpp:41-57: landscape 152 x 40, portrait (240 - 24) / 2
         * = 108 x 52; font 2 at SequenceGame.cpp:299. */
        Quiz& q = quiz("calendar", {{"landscape", 152, 40, 2}, {"portrait", 108, 52, 2}});
        for (uint8_t track = 0; track < CalendarCourse::TRACKS; ++track) {
            for (uint8_t level = 1; level <= CalendarCourse::levelCount(track); ++level) {
                for (uint16_t item = 0; item < CalendarCourse::poolSize(track, level); ++item) {
                    for (uint32_t s = 0; s < 8; ++s) {
                        CalendarCourse::Question x;
                        CalendarCourse::make(track, level, item, seedAt(s), x);
                        for (int o = 0; o < 4; ++o) {
                            const CalendarCourse::Label label = x.label;
                            const int16_t v = x.options[o];
                            addComposed(q, [label, v](Lang::Words tr, char* out, size_t len) {
                                CalendarCourse::format(label, v, out, len, tr);
                            });
                        }
                    }
                }
            }
        }
    }
}

static std::string readFile(const char* path) {
    std::ifstream in(path);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static void collectPlaces() {
    {
        /* FlagGame.cpp, layoutFor(): landscape 150 x 23, portrait 216 x 28; font 2
         * at FlagGame.cpp:543, translated with tr(). The names are
         * CountryNameKeys.cpp's (mnf_name()'s English), the capitals
         * CountryDataTable.cpp's, for the countries in COUNTRY_FACTS. */
        Quiz& q = quiz("flags", {{"landscape", 150, 23, 2}, {"portrait", 216, 28, 2}});
        const std::string facts = readFile("src/games/CountryDataTable.cpp");
        const std::string names = readFile("src/games/CountryNameKeys.cpp");
        CHECK(!facts.empty() && !names.empty(), "the country tables could not be read");
        std::set<std::string> isos;
        const std::regex fact("\\{ \"([A-Z]{2})\", (?:Lang::key\\()?\"([^\"]*)\"");
        for (auto it = std::sregex_iterator(facts.begin(), facts.end(), fact); it != std::sregex_iterator(); ++it) {
            isos.insert((*it)[1]);
            addWord(q, (*it)[2].str().c_str());
        }
        const std::regex name("Lang::key\\(\"([^\"]*)\"\\),\\s*// ([A-Z]{2})");
        int named = 0;
        for (auto it = std::sregex_iterator(names.begin(), names.end(), name); it != std::sregex_iterator(); ++it) {
            if (isos.count((*it)[2]) == 0) continue;
            addWord(q, (*it)[1].str().c_str());
            ++named;
        }
        CHECK(isos.size() > 150 && named > 150, "only %zu countries and %d names read", isos.size(), named);
    }
    {
        /* The US states: StateData.cpp. Drawn untranslated. StatesGame.cpp:49-53:
         * landscape 150 x 36, portrait 216 x 34 (font 2, StatesGame.cpp:298;
         * name, capital or postal code); StateFlagGame.cpp and
         * StateMapGame.cpp, layoutFor(): landscape 150 x 23 and 150 x 25, portrait 216 x 28 (font
         * 2; name or capital). */
        Quiz& states = quiz("states", {{"landscape", 150, 36, 2}, {"portrait", 216, 34, 2}});
        Quiz& flags = quiz("stateflags", {{"landscape", 150, 23, 2}, {"portrait", 216, 28, 2}});
        Quiz& maps = quiz("statemaps", {{"landscape", 150, 25, 2}, {"portrait", 216, 28, 2}});
        const std::string data = readFile("src/games/StateData.cpp");
        const std::regex row("\\{ \"([A-Z]{2})\", \"([^\"]*)\", \"([^\"]*)\", [0-9]+ \\}");
        int count = 0;
        for (auto it = std::sregex_iterator(data.begin(), data.end(), row); it != std::sregex_iterator(); ++it) {
            for (int f = 1; f <= 3; ++f) addWord(states, (*it)[f].str().c_str(), false);
            for (int f = 2; f <= 3; ++f) {
                addWord(flags, (*it)[f].str().c_str(), false);
                addWord(maps, (*it)[f].str().c_str(), false);
            }
            ++count;
        }
        CHECK(count == 50, "%d states read from StateData.cpp", count);
    }
}

/* ---- ButtonText on its own ---------------------------------------------- */

static ButtonText::Fit chooseEn(const char* label, int16_t w, int16_t h, uint8_t font) {
    return ButtonText::choose(label, w, h, font, widthOf, lineEnglish);
}

static bool atCharacter(const char* label, size_t at) {
    return at == 0 || label[at] == '\0' || (static_cast<uint8_t>(label[at]) & 0xC0) != 0x80;
}

static void testChoose() {
    /* "Part with a job" is 95px of font 2 and Human Body's button leaves 94:
     * two lines of Text, 16 rows each, in its 38. */
    CHECK(ButtonText::lineStep(2, lineEnglish) == 16, "a line of Text steps %d", ButtonText::lineStep(2, lineEnglish));
    const char* job = "Part with a job";
    CHECK(widthAll(job, 2) == 95, "\"%s\" is %d px", job, widthAll(job, 2));
    const ButtonText::Fit f = chooseEn(job, 106, 38, 2);
    CHECK(f.whole && f.font == 2 && f.lines == 2, "\"%s\" in 106 x 38: font %u, %u lines, whole %d", job, f.font,
          f.lines, f.whole);
    CHECK(f.breakAt > 0 && job[f.breakAt - 1] == ' ' && f.firstEnd == f.breakAt - 1,
          "\"%s\" breaks at byte %zu", job, f.breakAt);
    CHECK(widthOf(job, f.firstEnd, 2) <= 94 && widthAll(job + f.breakAt, 2) <= 94, "a line of \"%s\" is too wide", job);

    /* One line when it fits, at the size asked. */
    const ButtonText::Fit one = chooseEn("Heart", 106, 38, 2);
    CHECK(one.whole && one.font == 2 && one.lines == 1 && one.breakAt == 0, "\"Heart\" is not one line of Text");
    const ButtonText::Fit big = chooseEn("XLII", 132, 38, 4);
    CHECK(big.whole && big.font == 4 && big.lines == 1, "\"XLII\" is not one line of Display");
    /* From Display: Text on one line before anything else. */
    const ButtonText::Fit down = chooseEn("MMMDCCCLXXXVIII", 132, 38, 4);
    CHECK(down.whole && down.font == 2 && down.lines == 1, "MMMDCCCLXXXVIII: font %u, %u lines", down.font,
          down.lines);

    /* A label that fits only on two lines splits at the space that leaves the
     * longer line shortest. */
    const char* two = "Saint Vincent and the Grenadines";
    const ButtonText::Fit t = chooseEn(two, 150, 38, 2);
    CHECK(t.whole && t.font == 2 && t.lines == 2 && two[t.breakAt - 1] == ' ',
          "\"%s\" in 150 x 38: font %u, %u lines at %zu", two, t.font, t.lines, t.breakAt);
    CHECK(strncmp(two + t.breakAt, "and the Grenadines", 18) == 0 || strncmp(two + t.breakAt, "the Grenadines", 14) == 0,
          "\"%s\" breaks before \"%s\"", two, two + t.breakAt);
    /* Too short for two lines of Text: Caption, one line. */
    const ButtonText::Fit c = chooseEn(two, 216, 28, 2);
    CHECK(c.whole && c.font == 1 && c.lines == 1, "\"%s\" in 216 x 28: font %u, %u lines", two, c.font, c.lines);
    /* A name joined by hyphens breaks after one, which stays on the first
     * line: Flags' 150 x 23, two lines of Caption. */
    const char* hy = "Saint-Vincent-et-les-Grenadines";
    const ButtonText::Fit hf = chooseEn(hy, 150, 23, 2);
    CHECK(hf.whole && hf.font == 1 && hf.lines == 2 && hy[hf.breakAt - 1] == '-' && hf.firstEnd == hf.breakAt,
          "\"%s\" in 150 x 23: font %u, %u lines at %zu, first %zu", hy, hf.font, hf.lines, hf.breakAt,
          hf.firstEnd);
    /* A word with no space and no room is cut, and says so. */
    const ButtonText::Fit cut = chooseEn("Pneumonoultramicroscopic", 60, 38, 2);
    CHECK(!cut.whole && cut.font == 1 && cut.lines == 1, "an unbreakable word was not reported cut");

    /* Multi-byte: Hindi breaks only at a space, never inside a character. */
    const char* hindi = "\xE0\xA4\x95\xE0\xA4\xBE\xE0\xA4\xAE \xE0\xA4\xB5\xE0\xA4\xBE\xE0\xA4\xB2\xE0\xA4\xBE "
                        "\xE0\xA4\xB9\xE0\xA4\xBF\xE0\xA4\xB8\xE0\xA5\x8D\xE0\xA4\xB8\xE0\xA4\xBE";  // काम वाला हिस्सा
    for (int16_t w = 30; w <= 200; w += 2) {
        for (int16_t h = 20; h <= 60; h += 4) {
            const ButtonText::Fit m = ButtonText::choose(hindi, w, h, 2, widthOf, lineHindi);
            if (m.lines == 2) {
                CHECK(m.breakAt > 0 && hindi[m.breakAt - 1] == ' ' && atCharacter(hindi, m.breakAt),
                      "Hindi broken at byte %zu in %d x %d", m.breakAt, w, h);
            }
            CHECK(m.lines == 1 || m.lines == 2, "%u lines", m.lines);
        }
    }
    /* A multi-byte word with no space is never split. */
    const char* noSpace = "\xD0\x96\xD0\x96\xD0\x96\xD0\x96\xD0\x96\xD0\x96\xD0\x96\xD0\x96\xD0\x96\xD0\x96";
    const ButtonText::Fit ns = ButtonText::choose(noSpace, 60, 60, 2, widthOf, lineEnglish);
    CHECK(ns.lines == 1 && ns.breakAt == 0, "a word with no space was split at %zu", ns.breakAt);
    /* A label with none of Hindi's letters does without its taller lines, but
     * only where it would be cut. */
    const char* english = "accept reluctantly, without protest";
    const ButtonText::Fit low = ButtonText::choose(english, 205, 28, 2, widthOf, lineHindi);
    CHECK(low.whole && low.plain && low.lines == 2 && low.font == 1, "\"%s\" is cut on a Hindi screen", english);
    const ButtonText::Fit roomy = ButtonText::choose(english, 205, 50, 2, widthOf, lineHindi);
    CHECK(roomy.whole && !roomy.plain, "\"%s\" lost Hindi's lines where there was room", english);
    /* Hindi's taller line: two lines of Text need 2 * 20 + 4 rows. */
    CHECK(ButtonText::lineStep(2, lineHindi) == 20, "Hindi's line of Text steps %d", ButtonText::lineStep(2, lineHindi));
}

/* ---- laying every answer into its button -------------------------------- */

struct Miss {
    std::string game, where, lang, label;
    int16_t w, h, room, captionW;
    uint8_t font;
};

struct Tally {
    long asked = 0, textOne = 0, textTwo = 0, captionOne = 0, captionTwo = 0, cut = 0;
};

int main() {
    for (int l = 1; l < LANG_COUNT; ++l) {
        CHECK(readPo(l), "lang/%s.po could not be read (run from the repository's root)", LANGS[l]);
        CHECK(s_po[l].size() > 1000, "lang/%s.po gave %zu entries", LANGS[l], s_po[l].size());
    }
    testChoose();

    collectTextQuizzes();
    collectNumberQuizzes();
    collectComposedQuizzes();
    collectPlaces();

    for (Quiz& q : s_quizzes) {
        if (strcmp(q.id, "sort") == 0 || strcmp(q.buttons[0].where, "landscape") != 0) continue;
        q.buttons.push_back(Button{"in Mix Bag, landscape", 138, 38, 2});
        q.buttons.push_back(Button{"in Mix Bag, upright", 205, 28, 2});
    }

    std::vector<Miss> misses;
    std::map<std::string, Tally> tallies[2];   // [0] English, [1] translations
    std::vector<std::string> order;
    for (const Quiz& q : s_quizzes) {
        if (std::find(order.begin(), order.end(), q.id) == order.end()) order.push_back(q.id);
        for (const Button& b : q.buttons) {
            for (int l = 0; l < LANG_COUNT; ++l) {
                const bool hindi = strcmp(LANGS[l], "hi") == 0;
                for (const std::string& label : q.labels[l]) {
                    const ButtonText::Fit f = hindi
                        ? ButtonText::choose(label.c_str(), b.w, b.h, b.font, widthOf, lineHindi)
                        : ButtonText::choose(label.c_str(), b.w, b.h, b.font, widthOf, lineEnglish);
                    ++checks;
                    Tally& t = tallies[l == 0 ? 0 : 1][q.id];
                    if (!f.whole) {
                        ++t.cut;
                        misses.push_back(Miss{q.id, b.where, LANGS[l], label, b.w, b.h,
                                              static_cast<int16_t>(b.w - ButtonText::INSET), widthAll(label, 1),
                                              b.font});
                    } else if (f.font == b.font && f.lines == 1) {
                        ++t.asked;
                    } else if (f.font == 2 && f.lines == 1) {
                        ++t.textOne;
                    } else if (f.font == 2) {
                        ++t.textTwo;
                    } else if (f.lines == 1) {
                        ++t.captionOne;
                    } else {
                        ++t.captionTwo;
                    }
                    /* Whole, but in Caption: worth seeing, in English at least. */
                    if (f.whole && f.font == 1 && l == 0) {
                        printf("note: %s, %s %dx%d: \"%s\" takes Caption on %u line%s\n", q.id, b.where, b.w, b.h,
                               label.c_str(), f.lines, f.lines == 1 ? "" : "s");
                    }
                    if (f.whole && f.lines == 2) {
                        const char* s = label.c_str();
                        const bool atSpace = f.breakAt > 0 && s[f.breakAt - 1] == ' ' && f.firstEnd == f.breakAt - 1;
                        const bool atHyphen = f.breakAt > 0 && s[f.breakAt - 1] == '-' && f.firstEnd == f.breakAt;
                        if (!((atSpace || atHyphen) && atCharacter(s, f.breakAt))) {
                            ++failures;
                            printf("FAIL %s %s %s: \"%s\" broken at byte %zu\n", q.id, b.where, LANGS[l], s,
                                   f.breakAt);
                        }
                    }
                }
            }
        }
    }

    printf("Answers laid into their buttons (label x button; 'asked' = the font the game passes, one line):\n");
    printf("  %-11s %-5s %7s %7s %7s %7s %7s %5s\n", "game", "", "asked", "Text1", "Text2", "Capt1", "Capt2", "cut");
    for (const std::string& id : order) {
        for (int k = 0; k < 2; ++k) {
            const Tally& t = tallies[k][id];
            printf("  %-11s %-5s %7ld %7ld %7ld %7ld %7ld %5ld\n", id.c_str(), k == 0 ? "en" : "trans", t.asked,
                   t.textOne, t.textTwo, t.captionOne, t.captionTwo, t.cut);
        }
    }

    std::sort(misses.begin(), misses.end(), [](const Miss& a, const Miss& b) {
        if (a.lang != b.lang) return a.lang < b.lang;
        if (a.captionW != b.captionW) return a.captionW > b.captionW;
        return a.label < b.label;
    });
    std::map<std::string, int> perLang;
    for (const Miss& m : misses) ++perLang[m.lang];
    for (const auto& p : perLang) printf("Cut in %s: %d\n", p.first.c_str(), p.second);
    int shown = 0;
    for (const Miss& m : misses) {
        if (++shown > 400) {
            printf("... and %zu more\n", misses.size() - 400);
            break;
        }
        printf("FAIL cut: %s, %s %dx%d (font %u asked), %s: \"%s\" is %dpx in Caption, room %d\n", m.game.c_str(),
               m.where.c_str(), m.w, m.h, m.font, m.lang.c_str(), m.label.c_str(), m.captionW, m.room);
    }
    failures += static_cast<int>(misses.size());

    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
