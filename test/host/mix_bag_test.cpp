// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Mix Bag: the shared form every quiz gives its questions in, how they are
 * dealt, what ends a game, and the figures of its graph.
 *
 * Covers: mixbag
 *
 * Every provider in src/engine/QuizProviders.cpp is asked thousands of
 * questions at every level it has: four different answers, all with words in
 * them, that fit; the same question again from the same seed; and, where it
 * has a picture, a picture that stays in its box. Whole games are then played
 * by computer over those providers and one made up here, which Mix Bag's own
 * files know nothing of. Whether an answer is the RIGHT one is each course's
 * own test's to say: it is the course that made it.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O1 -Wall -Wextra -Wno-missing-field-initializers -Wno-format-truncation -ffunction-sections -fdata-sections -Wl,--gc-sections -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/mix_bag_test.cpp src/engine/QuizProviders.cpp src/games/ColorMixQuiz.cpp src/games/CountryDataTable.cpp src/games/FingersQuiz.cpp src/games/NumberLineQuiz.cpp src/games/CountingQuiz.cpp src/games/PieArt.cpp src/games/ShapeArithQuiz.cpp src/games/TimeQuiz.cpp src/games/ElementData.cpp src/games/ElementDataTable.cpp src/games/GreWordTable.cpp src/games/StateData.cpp src/ui/LangText.cpp src/ui/LangGlyphs.cpp -o /tmp/mix_bag_test && /tmp/mix_bag_test
 */
// Covers: mixbag

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "engine/Course.h"
#include "engine/QuizProviders.h"
#include "games/ColorMixCourse.h"
#include "games/StateImageQuiz.h"
#include "games/MixBagDeal.h"
#include "games/MixBagLayout.h"
#include "games/MixBagRun.h"
#include "ui/ButtonText.h"
#include "ui/Renderer.h"
#include "ui/Ui.h"

namespace {

int failures = 0;
void check(bool ok, const char* what, const std::string& where = "") {
    if (ok) return;
    ++failures;
    /* Each different failure once: one bad level fails for every seed. */
    static std::set<std::string> said;
    if (said.size() < 60 && said.insert(what + where).second) std::printf("FAIL: %s %s\n", what, where.c_str());
}

uint32_t rng = 0x1234567;
uint32_t rnd() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

/* ---- a renderer that keeps the box of what was drawn ---- */

struct Box {
    int32_t x0 = 1 << 20, y0 = 1 << 20, x1 = -(1 << 20), y1 = -(1 << 20);
    void add(int32_t ax0, int32_t ay0, int32_t ax1, int32_t ay1) {
        x0 = std::min({x0, ax0, ax1});
        y0 = std::min({y0, ay0, ay1});
        x1 = std::max({x1, ax0, ax1});
        y1 = std::max({y1, ay0, ay1});
    }
};
Box drawn;

class Recorder final : public Ui::Renderer {
public:
    int16_t width() override { return 320; }
    int16_t height() override { return 240; }
    void fillScreen(uint16_t) override { drawn.add(0, 0, 319, 239); }
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t) override {
        if (w > 0 && h > 0) drawn.add(x, y, x + w - 1, y + h - 1);
    }
    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) override { fillRect(x, y, w, h, c); }
    void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t, uint16_t c) override { fillRect(x, y, w, h, c); }
    void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t, uint16_t c) override { fillRect(x, y, w, h, c); }
    void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t c) override { fillRect(x, y, w, 1, c); }
    void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c) override { fillRect(x, y, 1, h, c); }
    void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t) override { drawn.add(x0, y0, x1, y1); }
    void drawPixel(int32_t x, int32_t y, uint16_t) override { drawn.add(x, y, x, y); }
    void drawCircle(int32_t x, int32_t y, int32_t r, uint16_t) override { drawn.add(x - r, y - r, x + r, y + r); }
    void fillCircle(int32_t x, int32_t y, int32_t r, uint16_t c) override { drawCircle(x, y, r, c); }
    void drawTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t) override {
        drawn.add(x0, y0, x1, y1);
        drawn.add(x2, y2, x2, y2);
    }
    void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t c) override {
        drawTriangle(x0, y0, x1, y1, x2, y2, c);
    }
    void setTextDatum(uint8_t d) override { datum_ = d; }
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    int16_t textWidth(const char* text, uint8_t font) override {
        return static_cast<int16_t>(std::strlen(text) * (font == 1 ? 6 : font == 2 ? 8 : 14));
    }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font) override {
        const int32_t w = textWidth(text, font), h = font == 1 ? 8 : font == 2 ? 16 : 26;
        if (datum_ == MC_DATUM || datum_ == TC_DATUM || datum_ == BC_DATUM) x -= w / 2;
        if (datum_ == MR_DATUM || datum_ == TR_DATUM || datum_ == BR_DATUM) x -= w;
        if (datum_ == MC_DATUM || datum_ == ML_DATUM || datum_ == MR_DATUM) y -= h / 2;
        if (datum_ == BC_DATUM || datum_ == BL_DATUM || datum_ == BR_DATUM) y -= h;
        if (w > 0) drawn.add(x, y, x + w - 1, y + h - 1);
        return static_cast<int16_t>(w);
    }
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t x, int32_t y, int32_t w, int32_t h) override { fillRect(x, y, w, h, 0); }
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}

private:
    uint8_t datum_ = TL_DATUM;
};

/* ---- the quiz nobody wrote: every question about the number of its seed ---- */

int madeUpAsked = 0;
bool madeUp(uint8_t, uint8_t level, uint32_t seed, Quiz::Question& q, const Quiz::Speech& say) {
    ++madeUpAsked;
    /* Its second level has nothing to ask in four answers. */
    if (level == 2) return false;
    Quiz::put(q.text, say.tr("Which one is made up?"));
    for (uint8_t i = 0; i < 4; ++i) Quiz::putf(q.options[i], "%u", static_cast<unsigned>(seed % 1000 + i));
    return true;
}
const Quiz::Provider MADE_UP = {"madeup", Quiz::Subject::Living, 1, Quiz::levels<3>, madeUp, nullptr};

const char* noCountry(const char*) { return nullptr; }
const char* englishColour(uint8_t c) { return ColorMixCourse::SWATCHES[c].name; }
const Quiz::Speech ENGLISH = {Lang::asIs, englishColour, noCountry};

std::vector<const Quiz::Provider*> providers() {
    std::vector<const Quiz::Provider*> all;
    for (uint8_t i = 0; Quiz::at(i) != nullptr; ++i) {
        if (Quiz::at(i)->id != nullptr) all.push_back(Quiz::at(i));
    }
    return all;
}

void oneQuestion(const Quiz::Provider& p, uint8_t track, uint8_t level, uint32_t seed, Recorder& tft) {
    static Quiz::Question q, twin;
    const std::string where = std::string(p.id) + " level " + std::to_string(level);
    if (!Quiz::ask(p, track, level, seed, q, ENGLISH)) {
        check(false, "no question at", where);
        return;
    }
    check(q.level >= 1 && q.level <= p.levels(track), "asked at a level it has not got,", where);
    check(q.text[0] != 0, "no words in", where);
    check(std::strlen(q.text) < Quiz::TEXT_SIZE - 1 && std::strlen(q.large) < Quiz::SUBJECT_SIZE - 1, "words cut in", where);
    std::set<std::string> four;
    for (const auto& o : q.options) {
        check(o[0] != 0, "an empty answer in", where + ": " + q.text);
        check(std::strlen(o) < Quiz::OPTION_SIZE - 1, "an answer cut in", where);
        four.insert(o);
    }
    check(four.size() == 4, "two answers alike in", where + ": " + q.text + " " + q.large + " " + q.options[0]);
    Quiz::ask(p, track, level, seed, twin, ENGLISH);
    check(std::memcmp(&q, &twin, sizeof(q)) == 0, "a seed made two different questions,", where);
    check(!q.pictured || p.draw != nullptr, "a picture nobody can draw,", where);
    if (q.pictured && p.draw != nullptr) {
        /* The two boxes Mix Bag has: beside the words, and above them. */
        for (const Rect& box : {q.wide ? Rect{16, 75, 288, 40} : Rect{15, 58, 90, 78}, Rect{16, 58, 208, 66}}) {
            drawn = Box{};
            p.draw(tft, q, box);
            /* Nothing at all is a picture only where the answer is none. */
            const bool none = drawn.x1 < drawn.x0;
            check(!none || std::strcmp(q.options[0], "0") == 0, "an empty picture,", where);
            if (none) continue;
            check(drawn.x0 >= box.x && drawn.y0 >= box.y && drawn.x1 < box.x + box.w && drawn.y1 < box.y + box.h,
                  "a picture outside its box,", where);
        }
    }
}

void questions() {
    Recorder tft;
    int quizzes = 0;
    for (const Quiz::Provider* p : providers()) {
        ++quizzes;
        check(p->subject < Quiz::Subject::Count, "no subject:", p->id);
        check(p->tracks >= 1, "no track:", p->id);
        check(Quiz::of(p->id) == p, "not found by its id:", p->id);
        for (uint8_t track = 0; track < p->tracks; ++track) {
            for (uint8_t level = 0; level <= p->levels(track); ++level) {
                for (int i = 0; i < 400; ++i) oneQuestion(*p, track, level, rnd(), tft);
            }
        }
    }
    check(quizzes > 0, "no providers at all");
    check(Quiz::of("mixbag") == nullptr, "Mix Bag asks itself");
    check(Quiz::of("chess") == nullptr, "a board game has a provider");
    /* A level it cannot ask from is asked from the next one down. */
    static Quiz::Question q;
    check(Quiz::ask(MADE_UP, 0, 2, 7, q, ENGLISH) && q.level == 1, "a level with nothing to ask is not passed over");
    check(Quiz::ask(MADE_UP, 0, 99, 7, q, ENGLISH) && q.level == 3, "a level past the last is not its last");
    std::printf("questions: %d quizzes asked at every level\n", quizzes);
}

/* ---- dealing ---- */

int bits(uint64_t v) {
    int n = 0;
    for (; v; v &= v - 1) ++n;
    return n;
}

void dealing() {
    using namespace MixBagDeal;
    for (int run = 0; run < 600; ++run) {
        uint8_t subjects[QUIZ_MAX];
        const int subjectCount = 1 + static_cast<int>(rnd() % 7);
        for (uint8_t& s : subjects) s = static_cast<uint8_t>(rnd() % subjectCount);
        uint64_t offered = (static_cast<uint64_t>(rnd()) << 32) | rnd();
        offered &= (static_cast<uint64_t>(rnd()) << 32) | rnd();
        if (run % 5 == 0) offered &= 0x1F;
        Bag bag;
        Ticket t;
        if (offered == 0) {
            check(!bag.next(0, subjects, rnd(), t), "an empty bag dealt a question");
            continue;
        }
        uint64_t on = 0;
        for (int q = 0; q < QUIZ_MAX; ++q) {
            if ((offered >> q) & 1) on |= 1ull << subjects[q];
        }
        int asked[SUBJECT_MAX] = {0};
        int each[QUIZ_MAX] = {0};
        int last = -1, lastSubject = -1;
        const bool misses = run % 2 == 1;
        for (int i = 0; i < 300; ++i) {
            check(bag.next(offered, subjects, rnd(), t), "a bag with quizzes dealt none");
            check((offered >> t.quiz) & 1, "a quiz that is hidden was asked");
            if (bits(offered) > 1) check(t.quiz != last, "the same quiz twice running");
            if (bits(on) > 1) check(subjects[t.quiz] != lastSubject, "the same subject twice running");
            last = t.quiz;
            lastSubject = subjects[t.quiz];
            ++asked[lastSubject];
            ++each[t.quiz];
            int least = 1 << 20, most = 0;
            for (int s = 0; s < subjectCount; ++s) {
                if (!((on >> s) & 1)) continue;
                least = std::min(least, asked[s]);
                most = std::max(most, asked[s]);
            }
            check(most - least <= 1, "one subject is two questions ahead of another");
            if (misses && !t.again && rnd() % 5 == 0) bag.missed(t);
        }
        if (!misses) {
            for (int s = 0; s < subjectCount; ++s) {
                int least = 1 << 20, most = 0;
                for (int q = 0; q < QUIZ_MAX; ++q) {
                    if (!((offered >> q) & 1) || subjects[q] != s) continue;
                    least = std::min(least, each[q]);
                    most = std::max(most, each[q]);
                }
                /* Two apart at the seam of a pass, where the last asked
                 * steps back so as not to come twice running. */
                if (most) check(most - least <= 2, "a quiz is ahead of the others in its subject");
            }
        }
    }
}

/* A missed question is asked again, itself, after others. */
void comingBack() {
    using namespace MixBagDeal;
    uint8_t subjects[QUIZ_MAX];
    for (int i = 0; i < QUIZ_MAX; ++i) subjects[i] = static_cast<uint8_t>(i % 6);
    for (int run = 0; run < 500; ++run) {
        Bag bag;
        Ticket t;
        const uint64_t offered = 0xFFFFF;
        for (uint32_t i = rnd() % 20; i > 0; --i) bag.next(offered, subjects, rnd(), t);
        bag.next(offered, subjects, rnd(), t);
        t.track = 1;
        t.level = 5;
        t.seed = rnd();
        const Ticket was = t;
        bag.missed(t);
        int between = 0;
        while (bag.next(offered, subjects, rnd(), t) && !t.again && between < 60) ++between;
        check(t.again && t.quiz == was.quiz && t.track == 1 && t.level == 5 && t.seed == was.seed,
              "a missed question did not come back as itself");
        check(between >= RETRY_AFTER, "a missed question came back too soon");
        check(between <= 14, "a missed question took too long");
        check(bag.waiting() == 0, "a missed question is still waiting after it was asked");
        /* Hidden before its turn, it is not asked. */
        bag.missed(was);
        for (int i = 0; i < 40; ++i) {
            bag.next(offered & ~(1ull << was.quiz), subjects, rnd(), t);
            check(t.quiz != was.quiz, "a missed question of a hidden quiz came back");
        }
        /* The list cannot grow past its room. */
        for (int i = 0; i < 20; ++i) bag.missed(was);
        check(bag.waiting() == MISSED_MAX, "the missed list lost count");
    }
}

/* ---- a game: what ends it, the score, the clock, the graph ---- */

void ending() {
    using namespace MixBag;
    constexpr auto S = Quiz::Subject::Science;
    for (const Mode mode : {Mode::Practice, Mode::Timed}) {
        Run run;
        run.start(mode);
        check(run.ending() == Ending::None && run.score() == 0 && !run.begun(), "a new game is not new");
        uint32_t now = 5000;
        int misses = 0;
        for (int i = 0; run.ending() == Ending::None && i < 100; ++i) {
            run.asked(now);
            const bool right = i % 3 != 0;
            run.answer(S, right, now += 100);
            if (!right) ++misses;
            check((run.ending() == Ending::Misses) == (misses == 5), "it does not end at the fifth wrong answer");
        }
        check(misses == 5 && run.misses() == 5 && run.score() == 8, "the score is not the number right");
        check(run.tally(static_cast<uint8_t>(S)).right == 8 && run.tally(static_cast<uint8_t>(S)).asked == 12 + 1,
              "the graph's figures are wrong");
        check(run.tally(0).asked == 0 && run.mostAsked() == 12 + 1, "a subject not asked has figures");
    }
}

void clocks() {
    using namespace MixBag;
    Run run;
    run.start(Mode::Practice);
    check(!run.clocked(), "Practice has a clock");
    run.start(Mode::Timed);
    const uint32_t all = run.rules().clockMs;
    /* Started near the end of millis(), which wraps. */
    uint32_t now = 0xFFFFFFF0u;
    run.asked(now);
    check(run.leftMs(now) == all, "the clock does not start full");
    run.answer(Quiz::Subject::Time, true, now += 3000);
    check(run.leftMs(now + 50000) == all - 3000, "the clock runs while an answer is shown");
    run.asked(now += 900);
    check(run.leftMs(now + 1000) == all - 4000, "the clock does not carry on");
    /* The saver, sleep, the lock screen, or left and carried on. */
    run.away(600000);
    now += 600000;
    check(run.leftMs(now + 1000) == all - 4000 && run.waitedMs(now + 1000) == 1000, "time away was counted");
    check(run.leftMs(now + all) == 0, "the clock runs past nothing");
    run.timeUp(now + all);
    check(run.ending() == Ending::Time && run.score() == 1 && run.mostAsked() == 1,
          "the question the clock ended on was counted");
    run.away(5);
    check(run.leftMs(now + all + 99) == 0, "a finished clock moved");
    check(seconds(1) == 1 && seconds(0) == 0 && seconds(120000) == 120 && seconds(119999) == 120, "the seconds are wrong");
}

void graph() {
    using MixBag::cellWidth;
    for (int asked = 1; asked < 400; ++asked) {
        const int w = cellWidth(static_cast<uint16_t>(asked), 142, 28);
        check(w <= 28 && w * asked <= 142, "the longest row does not fit");
        if (asked <= 5) check(w == 28, "one question does not look like one question");
    }
    check(cellWidth(0, 142, 28) == 28, "an empty graph divides by nothing");
    std::set<std::string> names;
    for (uint8_t s = 0; s < Quiz::SUBJECT_COUNT; ++s) names.insert(Quiz::subjectName(static_cast<Quiz::Subject>(s)));
    check(names.size() == Quiz::SUBJECT_COUNT && names.count("") == 0, "a subject has no name of its own");
}

/* Whole games over the real quizzes and the made-up one, exactly as
 * MixBagGame puts the pieces together. */
/* Mix Bag's own level: at the first a question is asked at the player's level
 * in its quiz, and each one up asks it one harder, never past that quiz's
 * last. The dots on the screen are this ladder's meter. */
void levels() {
    using namespace MixBag;
    check(questionLevel(4, 1) == 4, "level 1 does not ask at the player's own level");
    check(questionLevel(0, 1) == 1, "a quiz never opened is not asked from its first level");
    for (uint8_t l = 2; l <= LEVEL_COUNT; ++l) {
        check(questionLevel(4, l) == questionLevel(4, static_cast<uint8_t>(l - 1)) + 1, "a level up is not one harder");
    }
    static Quiz::Question q;
    for (const Quiz::Provider* p : providers()) {
        for (uint8_t t = 0; t < p->tracks; ++t) {
            check(Quiz::ask(*p, t, questionLevel(p->levels(t), LEVEL_COUNT), 11, q, ENGLISH) && q.level <= p->levels(t),
                  "past a quiz's last level nothing is asked:", p->id);
        }
    }
    Course::Ladder ladder;
    ladder.start(LEVEL_COUNT, 0);
    int right = 0;
    while (ladder.answer(true) == Course::Ladder::Step::Stay) ++right;
    check(ladder.level() == 2 && right + 1 == Course::Ladder::UP_AT, "six right in a row are not a level");
}

/* The answers answers_whole_test.cpp cannot make, whole beside their mark in
 * Mix Bag's buttons, in every language. Every character is counted at its
 * font's widest, so this asks more than the panel does; a Devanagari sign over
 * or under its letter takes no width, as in answers_whole_test.cpp. */
std::map<std::string, std::string> po;
const char* fromPo(const char* english) {
    const auto it = po.find(english);
    return it == po.end() ? english : it->second.c_str();
}
std::string quoted(const std::string& line) {
    const size_t a = line.find('"'), b = line.rfind('"');
    return a == std::string::npos || b <= a ? "" : line.substr(a + 1, b - a - 1);
}
int16_t wide(const char* s, size_t n, uint8_t font) {
    int letters = 0;
    for (const char *p = s, *end = s + n; p < end;) {
        const uint16_t c = LangText::next(p);
        const bool sign = c == 0x0901 || c == 0x0902 || c == 0x093C || (c >= 0x0941 && c <= 0x0948) || c == 0x094D;
        letters += !sign;
    }
    return static_cast<int16_t>(letters * (font == 1 ? 6 : 10));
}
/* An explanation taller than its box takes the icon's place and no picture's. */
void noteAndIcon() {
    namespace ML = MixBagLayout;
    check(!ML::noteTakesIcon(ML::LAND, ML::Look::Plain, 2, 10), "two lines of English took the icon");
    check(!ML::noteTakesIcon(ML::LAND, ML::Look::Plain, 1, 17), "one line of Hindi took the icon");
    check(ML::noteTakesIcon(ML::LAND, ML::Look::Plain, 2, 17), "two lines of Hindi over the icon");
    check(!ML::noteTakesIcon(ML::LAND, ML::Look::Square, 2, 17), "a note took a picture");
    check(!ML::noteTakesIcon(ML::PORT, ML::Look::Plain, 2, 17), "there is no icon upright");
}
void answersWhole() {
    static Quiz::Question q;
    int laid = 0;
    for (const char* lang : {"en", "es", "fr", "hi", "ru"}) {
        po.clear();
        std::ifstream in(std::string("lang/") + lang + ".po");
        check(in.good() || std::strcmp(lang, "en") == 0, "no translations:", lang);
        std::string line, id, str;
        std::string* into = nullptr;
        while (std::getline(in, line)) {
            if (line.rfind("msgid ", 0) == 0) { id = quoted(line); into = &id; }
            else if (line.rfind("msgstr ", 0) == 0) { str = quoted(line); into = &str; }
            else if (line[0] == '"' && into != nullptr) *into += quoted(line);
            else if (line[0] == 'm') into = nullptr;
            else if (into == &str) { if (!str.empty()) po[id] = str; into = nullptr; }
        }
        const Quiz::Speech say = {fromPo, englishColour, noCountry};
        const bool hindi = std::strcmp(lang, "hi") == 0;
        const auto tall = [hindi](uint8_t font) -> int16_t { return font == 1 ? (hindi ? 17 : 8) : (hindi ? 20 : 16); };
        for (const Quiz::Provider* p : providers()) {
            const std::string name = p->id;
            if (name != "spanish" && name != "grewords" && name != "elements" && name != "colormix") continue;
            for (uint8_t level = 1; level <= p->levels(0); ++level) {
                for (int i = 0; i < 300; ++i) {
                    if (!Quiz::ask(*p, 0, level, rnd(), q, say)) continue;
                    for (const auto& o : q.options) {
                        ++laid;
                        check(ButtonText::choose(o, 138, 38, 2, wide, tall).whole &&
                                  ButtonText::choose(o, 205, 28, 2, wide, tall).whole,
                              "an answer cut in its button:", name + " " + lang + ": " + o);
                    }
                }
            }
        }
    }
    std::printf("answers: %d laid into Mix Bag's buttons\n", laid);
}

void wholeGames() {
    std::vector<const Quiz::Provider*> all = providers();
    all.push_back(&MADE_UP);
    uint8_t subjects[MixBagDeal::QUIZ_MAX] = {0};
    uint64_t offered = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        subjects[i] = static_cast<uint8_t>(all[i]->subject);
        offered |= 1ull << i;
    }
    int made = 0, longest = 0;
    static Quiz::Question q;
    for (int game = 0; game < 200; ++game) {
        MixBagDeal::Bag bag;
        MixBag::Run run;
        run.start(MixBag::Mode::Practice);
        uint32_t now = rnd();
        int asked = 0;
        const uint32_t good = 50 + rnd() % 45;
        while (run.ending() == MixBag::Ending::None && asked < 2000) {
            MixBagDeal::Ticket t;
            check(bag.next(offered, subjects, rnd(), t), "a game ran out of quizzes");
            if (!t.again) {
                t.level = static_cast<uint8_t>(rnd() % 8);
                t.seed = rnd();
            }
            check(Quiz::ask(*all[t.quiz], t.track, t.level, t.seed, q, ENGLISH), "a dealt question could not be asked");
            if (all[t.quiz] == &MADE_UP) ++made;
            run.asked(now);
            const bool right = rnd() % 100 < good;
            run.answer(all[t.quiz]->subject, right, now += 500);
            if (!right) bag.missed(t);
            ++asked;
        }
        int right = 0, sum = 0;
        for (uint8_t s = 0; s < Quiz::SUBJECT_COUNT; ++s) {
            right += run.tally(s).right;
            sum += run.tally(s).asked;
        }
        check(right == run.score() && sum == asked && sum - right == run.misses(), "the graph does not add up to the score");
        longest = std::max(longest, asked);
    }
    check(made > 0 && madeUpAsked > 0, "a quiz with a provider was never asked");
    std::printf("whole games: 200, the longest %d questions, the made-up quiz asked %d times\n", longest, made);
}

}   // namespace

/* What the pictures and the providers call, standing in for the firmware. */
namespace Ui {
uint16_t surface() { return 1; }
uint16_t outline() { return 2; }
uint16_t text() { return 3; }
uint16_t panel() { return 4; }
uint16_t muted() { return 5; }
void drawTriangleShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint16_t c, bool) { tft.drawCircle(cx, cy, r, c); }
void drawStarShape(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint16_t c, bool) { tft.drawCircle(cx, cy, r, c); }
/* One line, whole: the names here are English. */
uint8_t wrapLines(Ui::Renderer&, const char* text, int16_t, uint8_t, char (*lines)[52], uint8_t) {
    std::snprintf(lines[0], 52, "%s", text);
    return 1;
}
uint16_t success() { return 6; }
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)); }
void drawHopArc(Ui::Renderer& tft, int16_t x1, int16_t x2, int16_t baseY, int16_t height, uint16_t color, bool) {
    tft.drawLine(x1, baseY - height - 1, x2, baseY, color);
}
}   // namespace Ui
/* The artwork is a library's and is not here; the flag is 80 by 60. */
namespace StateImageQuiz {
void drawFlag(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) {
    check(q.code[0] != 0 && q.code[2] == 0, "a state's picture with no state");
    tft.drawRect(box.x + (box.w - 80) / 2 - 1, box.y + (box.h - 60) / 2 - 1, 82, 62, 0);
}
void drawMap(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) { drawFlag(tft, q, box); }
}   // namespace StateImageQuiz
namespace FlagQuiz {
void draw(Ui::Renderer& tft, const Quiz::Question& q, const Rect& box) { StateImageQuiz::drawFlag(tft, q, box); }
const char* countryName(const char*) { return nullptr; }
}   // namespace FlagQuiz
namespace Lang {
const char* tr(const char* english) { return english; }
const char* trc(const char*, const char* english) { return english; }
Id current() { return Id::English; }
}   // namespace Lang

int main() {
    questions();
    dealing();
    comingBack();
    ending();
    clocks();
    graph();
    levels();
    noteAndIcon();
    answersWhole();
    wholeGames();
    if (failures) {
        std::printf("mix bag: %d FAILED\n", failures);
        return 1;
    }
    std::printf("mix bag: passed\n");
    return 0;
}
