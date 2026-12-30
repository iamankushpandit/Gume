// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: progress

// Host-side test of engine/PlayInsight: what the Progress app says of a
// player's record -- the word for each subject, and the one suggestion.
// PlayInsight is pure C++ with no Arduino in it, and this file is what proves
// that still holds.
//
// It is run by CI (tools/run_host_tests.py). Build and run it with any host
// C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src src/engine/PlayRecord.cpp src/engine/PlayInsight.cpp test/host/play_insight_test.cpp -o play_insight_test && ./play_insight_test
//
// (from the root of the repository: it reads src/engine/GameSubjects.cpp and
// each src/games/*Course.h).
//
// What it checks. The numbers on the screen are the last four weeks' sums.
// Every rule holds at its limit and not one answer or one day short of it;
// they are asked in the order written down; a player who does as well as
// before is told so and not that it got harder, over hundreds of made-up
// players whose chances never change; climbing a level is better though fewer
// answers are right, and a game begun this week is no step back. A game is
// named only where the console plays it, and said to be given where it has
// not been. The table of what each level teaches (engine/PlayTable.h) names
// real games, has every level of every course once, and never sends a player
// in a circle. Practice at another level decides nothing, a lost date moves
// nothing, and the number beside a level is that level's. `--table` prints it for people to read.

#include "engine/PlayInsight.h"
#include "engine/PlayTable.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <regex>
#include <set>
#include <string>

using namespace PlayInsight;
using PlayRecord::File;
using PlayRecord::Tally;

static int failures = 0;
static int checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static const char* const IDS[] = {"math", "fractions", "numberline", "percent", "multiply", "roman", "chess"};
constexpr uint8_t N = 7;
static File f;
static Line lines[N];
constexpr uint16_t TODAY = 1000;   // a Saturday

static std::set<std::string> notHere, notGiven;
static Offer offered(const char* id, void*) {
    return notHere.count(id) ? Offer::NotHere : notGiven.count(id) ? Offer::NotGiven : Offer::Given;
}

static void fresh() {
    PlayRecord::reset(f);
    notHere.clear();
    notGiven.clear();
}
static uint16_t keyOf(const char* id) {
    for (uint8_t i = 0; i < N; ++i) if (std::strcmp(IDS[i], id) == 0) return static_cast<uint16_t>(i + 1);
    return 0;
}
static void answers(const char* id, uint16_t day, uint8_t level, uint8_t levels, uint8_t tried, uint8_t right) {
    PlayRecord::add(f, Tally{keyOf(id), level, levels, true, tried, right, 0,
                             static_cast<uint16_t>(right * PlayRecord::pointsAt(level, levels))}, day);
}
static void games(const char* id, uint16_t day, uint8_t finished, uint8_t couldWin, uint8_t won) {
    PlayRecord::add(f, Tally{keyOf(id), 0, 0, false, finished, won, 0, static_cast<uint16_t>(couldWin * 10)}, day);
}
static View now(uint16_t today = TODAY) {
    PlayRecord::turnTo(f, today);
    for (uint8_t i = 0; i < N; ++i) lines[i] = Line{IDS[i], PlayRecord::find(f, static_cast<uint16_t>(i + 1))};
    return look(lines, N, today);
}
static Tip tip(uint16_t today = TODAY) {
    now(today);
    return suggest(lines, N, today, offered, nullptr);
}
static bool is(const char* a, const char* b) { return a != nullptr && std::strcmp(a, b) == 0; }

static void sums() {
    fresh();
    CHECK(now().state == State::Never && tip().rule == Rule::Never);
    fresh();                                               // the look above made this the newest week
    answers("math", TODAY - 28, 1, 5, 50, 50);             // five weeks ago: not on the screen
    answers("math", TODAY - 21, 1, 5, 10, 6);
    answers("roman", TODAY - 7, 2, 5, 9, 5);
    answers("math", TODAY, 1, 5, 4, 3);
    const View v = now();
    CHECK(v.tried == 23 && v.right == 14 && v.games == 0);
    fresh();
    games("chess", TODAY - 3, 4, 3, 2);
    games("chess", TODAY, 1, 1, 0);
    const View b = now();
    CHECK(b.games == 5 && b.couldWin == 4 && b.won == 2 && b.tried == 0 && b.state == State::Played);
    CHECK(tip().rule == Rule::Fine);
    fresh();
    answers("math", TODAY, 1, 5, 19, 12);
    CHECK(now().state == State::Little && tip().rule == Rule::Little);
    answers("math", TODAY, 1, 5, 1, 1);
    CHECK(now().state == State::Played && tip().rule == Rule::Fine);
}

static void trend() {
    /* The same share right, two levels up: better. And down: harder. */
    fresh();
    for (int w = 5; w >= 2; --w) answers("fractions", static_cast<uint16_t>(TODAY - 7 * w), 2, 6, 40, 27);
    answers("fractions", TODAY - 7, 5, 6, 40, 27);
    answers("fractions", TODAY, 5, 6, 40, 27);
    CHECK(now().state == State::Better);
    fresh();
    for (int w = 5; w >= 2; --w) answers("fractions", static_cast<uint16_t>(TODAY - 7 * w), 5, 6, 40, 27);
    answers("fractions", TODAY - 7, 2, 6, 40, 27);
    answers("fractions", TODAY, 2, 6, 40, 27);
    CHECK(now().state == State::Harder);
    CHECK(tip().rule == Rule::Harder && is(tip().game, "fractions"));
    /* A few fewer right on a harder level is not a step back. */
    fresh();
    for (int w = 5; w >= 2; --w) answers("fractions", static_cast<uint16_t>(TODAY - 7 * w), 2, 6, 40, 29);
    answers("fractions", TODAY, 4, 6, 60, 36);
    CHECK(now().state != State::Harder);
    /* A game begun this week, at its first level, beside an old one. */
    fresh();
    for (int w = 5; w >= 0; --w) answers("fractions", static_cast<uint16_t>(TODAY - 7 * w), 6, 6, 30, 21);
    answers("roman", TODAY, 1, 8, 60, 20);
    CHECK(now().state == State::Same);
    /* 19 on one side is not enough; 20 is. */
    fresh();
    answers("math", TODAY - 21, 1, 5, 19, 10);
    answers("math", TODAY, 1, 5, 30, 16);
    CHECK(now().state == State::Played);
    fresh();
    answers("math", TODAY - 21, 1, 5, 20, 10);
    answers("math", TODAY, 1, 5, 30, 16);
    CHECK(now().state == State::Same);
    /* Wins. */
    fresh();
    games("chess", TODAY - 21, 10, 10, 1);
    games("chess", TODAY, 10, 10, 8);
    CHECK(now().state == State::Better);

    /* Players whose chances never change: told so nearly always. */
    std::mt19937 rng(17);
    int same = 0, told = 0;
    for (int p = 0; p < 600; ++p) {
        fresh();
        const uint8_t each = static_cast<uint8_t>(12 + rng() % 40);
        const unsigned chance = 55 + rng() % 25;
        for (int w = 7; w >= 0; --w) {
            uint8_t right = 0;
            for (uint8_t i = 0; i < each; ++i) right = static_cast<uint8_t>(right + (rng() % 100 < chance));
            answers("math", static_cast<uint16_t>(TODAY - 7 * w), 3, 12, each, right);
        }
        ++told;
        same += now().state == State::Same;
    }
    std::printf("unchanged players told 'the same': %d of %d\n", same, told);
    CHECK(same * 100 >= told * 93);
}

static void stuck() {
    fresh();
    answers("fractions", TODAY - 14, 4, 8, 20, 13);
    answers("fractions", TODAY, 4, 8, 20, 13);             // 40 answers, 26 right: under two in three
    Tip t = tip();
    CHECK(t.rule == Rule::Stuck && is(t.game, "fractions") && t.level == 4);
    CHECK(is(t.play, "percent") && t.why == Why::Picture && !t.give && t.practise == 0);
    notGiven.insert("percent");
    CHECK(tip().give && is(tip().play, "percent"));
    notHere.insert("percent");                             // then the smaller steps, given or not
    CHECK(is(tip().play, "multiply") && tip().why == Why::Steps && !tip().give);
    notHere.insert("multiply");                            // then itself, together
    CHECK(tip().rule == Rule::Stuck && is(tip().play, "fractions") && tip().why == Why::Itself && !tip().give);
    fresh();                                               // its own Practice, at an easier level
    notHere.insert("numberline");
    answers("math", TODAY - 14, 7, 12, 20, 10);
    answers("math", TODAY, 7, 12, 20, 10);
    CHECK(is(tip().play, "math") && tip().why == Why::Steps && tip().practise == 4);

    fresh();                                               // 13 days at the level
    answers("fractions", TODAY - 13, 4, 8, 20, 13);
    answers("fractions", TODAY, 4, 8, 20, 13);
    CHECK(tip().rule != Rule::Stuck);
    fresh();                                               // 39 answers
    answers("fractions", TODAY - 20, 4, 8, 20, 10);
    answers("fractions", TODAY, 4, 8, 19, 10);
    CHECK(tip().rule != Rule::Stuck);
    fresh();                                               // 27 of 40 is more than two in three
    answers("fractions", TODAY - 20, 4, 8, 20, 13);
    answers("fractions", TODAY, 4, 8, 20, 14);
    CHECK(tip().rule != Rule::Stuck);
    fresh();                                               // the top level: there is no next one
    answers("fractions", TODAY - 20, 8, 8, 20, 10);
    answers("fractions", TODAY, 8, 8, 20, 10);
    CHECK(tip().rule != Rule::Stuck);
    fresh();                                               // two of them: one is said
    answers("math", TODAY - 20, 2, 8, 30, 15);
    answers("fractions", TODAY - 20, 4, 8, 40, 20);
    answers("math", TODAY, 2, 8, 30, 15);
    answers("fractions", TODAY, 4, 8, 40, 20);
    CHECK(is(tip().game, "fractions"));
    fresh();                                               // no date: the answers are enough
    for (int i = 0; i < 5; ++i) answers("fractions", 0, 4, 8, 20, 10);
    CHECK(tip(0).rule == Rule::Stuck);
}

static void away() {
    fresh();
    answers("roman", TODAY - 30, 2, 8, 30, 20);
    answers("math", TODAY - 14, 2, 8, 30, 20);
    Tip t = tip();
    CHECK(now().state == State::Away && now().weeksAway == 2);
    CHECK(t.rule == Rule::Away && is(t.play, "math") && !t.give);
    CHECK(look(&lines[5], 1, TODAY).weeksAway == 4);
    notGiven.insert("math");
    CHECK(is(tip().play, "roman") && !tip().give);
    notGiven.insert("roman");
    CHECK(tip().rule == Rule::Away && is(tip().play, "math") && tip().give);
    fresh();
    answers("math", TODAY - 13, 2, 8, 30, 20);
    CHECK(now().state != State::Away);
    fresh();
    answers("math", 0, 2, 8, 30, 20);                      // no date, ever: nobody is said to be away
    CHECK(now(0).state == State::Played);
    fresh();
    answers("math", 100, 2, 8, 30, 20);                    // years ago
    CHECK(tip().rule == Rule::Away && now().weeksAway == 99);
}

static void sure() {
    fresh();
    answers("multiply", TODAY, 9, 12, 20, 17);
    Tip t = tip();
    CHECK(t.rule == Rule::Sure && is(t.game, "multiply") && is(t.play, "percent") && !t.give);
    notGiven.insert("percent");
    CHECK(tip().give);
    notHere.insert("percent");
    CHECK(tip().rule == Rule::Fine);
    fresh();                                               // another level leads somewhere else
    answers("multiply", TODAY, 2, 12, 20, 20);
    CHECK(is(tip().play, "fractions"));
    fresh();
    answers("multiply", TODAY, 9, 12, 20, 16);
    CHECK(tip().rule == Rule::Fine);
    fresh();                                               // the next one is sure as well
    answers("multiply", TODAY, 9, 12, 20, 20);
    answers("percent", TODAY, 7, 10, 20, 20);
    notHere.insert("money");
    CHECK(tip().rule == Rule::Fine);
    fresh();                                               // or only played as much
    answers("multiply", TODAY, 9, 12, 20, 20);
    answers("percent", TODAY, 7, 10, 19, 12);
    notHere.insert("money");
    CHECK(tip().rule == Rule::Sure);
    answers("percent", TODAY, 7, 10, 1, 0);
    CHECK(tip().rule == Rule::Fine);
    fresh();                                               // half right is well enough, less is not said to be
    answers("roman", TODAY, 1, 8, 20, 10);
    CHECK(tip().rule == Rule::Fine);
    fresh();
    answers("roman", TODAY, 1, 8, 20, 9);
    CHECK(tip().rule == Rule::Little);
}

static void goesWell() {
    fresh();
    now();
    CHECK(best(lines, N) == nullptr);
    fresh();
    games("chess", TODAY, 3, 3, 2);
    now();
    CHECK(is(best(lines, N)->id, "chess"));
    answers("math", TODAY, 1, 12, 9, 9);                   // one answer short
    now();
    CHECK(is(best(lines, N)->id, "chess"));
    answers("roman", TODAY, 1, 8, 12, 9);                  // three in four, and before any win
    now();
    CHECK(is(best(lines, N)->id, "roman"));
    answers("multiply", TODAY, 1, 12, 10, 7);
    now();
    CHECK(is(best(lines, N)->id, "roman"));
    CHECK(is(best(lines, N, best(lines, N)->id)->id, "chess"));   // never the game that is hard just now
}

/* Whatever the rule, a game the player has not been given is said to be given. */
static void hidden() {
    fresh();
    for (int w = 5; w >= 2; --w) answers("fractions", static_cast<uint16_t>(TODAY - 7 * w), 5, 6, 40, 27);
    answers("fractions", TODAY, 2, 6, 40, 27);
    CHECK(tip().rule == Rule::Harder && !tip().give);
    notGiven.insert("fractions");
    CHECK(tip().rule == Rule::Harder && is(tip().play, "fractions") && tip().give);
    fresh();
    answers("fractions", TODAY - 14, 4, 8, 20, 10);
    answers("fractions", TODAY, 4, 8, 20, 10);
    notHere = {"percent", "multiply"};
    notGiven.insert("fractions");
    CHECK(tip().rule == Rule::Stuck && is(tip().play, "fractions") && tip().give);
}

/* Practice at another level: in the numbers, and in no rule. */
static void practised() {
    const auto practice = [](const char* id, uint16_t day, uint8_t level, uint8_t levels, uint8_t tried, uint8_t right) {
        PlayRecord::add(f, Tally{keyOf(id), level, levels, false, tried, right, 0,
                                 static_cast<uint16_t>(right * PlayRecord::pointsAt(level, levels))}, day);
    };
    fresh();                                               // as good as ever, and sixty easy ones
    for (int w = 5; w >= 0; --w) answers("math", static_cast<uint16_t>(TODAY - 7 * w), 8, 12, 30, 24);
    practice("math", TODAY, 1, 12, 60, 60);
    CHECK(now().state == State::Same && tip().rule == Rule::Fine);
    CHECK(now().tried == 120 && now().besideTried == 60 && now().besideRight == 60);
    fresh();                                               // six in ten is not being sure
    answers("math", TODAY, 8, 12, 10, 6);
    practice("math", TODAY, 1, 12, 40, 40);
    CHECK(tip().rule == Rule::Little && best(lines, N) == nullptr);
    fresh();                                               // and nothing but practice
    practice("math", TODAY, 1, 12, 60, 60);
    CHECK(now().state == State::Little && tip().rule == Rule::Little);
    fresh();                                               // but it is playing
    answers("math", TODAY - 30, 8, 12, 30, 20);
    CHECK(now().state == State::Away);
    practice("math", TODAY, 1, 12, 5, 5);
    CHECK(now().state != State::Away);
}

/* The number beside "Level 4" is level 4's. */
static void hardNumbers() {
    fresh();
    answers("fractions", TODAY - 16, 3, 8, 60, 55);
    answers("fractions", TODAY - 15, 4, 8, 20, 9);
    answers("fractions", TODAY, 4, 8, 25, 12);
    Tip t = tip();
    CHECK(t.rule == Rule::Stuck && t.level == 4);
    const View v = hardOf(t, lines[1].game);
    CHECK(v.tried == 45 && v.right == 21);
    CHECK(countOf(lines[1].game).tried == 105);
    t.rule = Rule::Harder;                                 // no level is named: the four weeks
    CHECK(hardOf(t, lines[1].game).tried == 105 && hardOf(t, nullptr).tried == 0);
}

/* A start without the date, on a console that has had one. */
static void dateLost() {
    fresh();
    answers("fractions", TODAY - 22, 2, 8, 30, 20);
    answers("math", 0, 2, 8, 30, 20);                      // some time since, nobody knows when
    CHECK(now().state != State::Away);
    fresh();
    answers("math", 0, 2, 8, 30, 20);                      // before any date: a date is later
    answers("fractions", TODAY - 22, 2, 8, 30, 20);
    CHECK(now().state == State::Away && is(tip().play, "fractions"));
    fresh();                                               // a level reached since last week at the earliest
    answers("fractions", TODAY - 6, 3, 8, 10, 9);
    answers("fractions", 0, 4, 8, 50, 20);
    CHECK(tip().rule != Rule::Stuck);
}

/* Each game of the list is asked about once, not the list once for each. */
static void oneWalk() {
    std::ifstream in("src/games/ProgressApp.cpp");
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(!text.empty());
    CHECK(text.find("playableHereCount()") == std::string::npos);
    CHECK(text.find("= playableHereAt(") == std::string::npos);
}

static void order() {
    CHECK(Rule::Stuck < Rule::Harder && Rule::Harder < Rule::Away && Rule::Away < Rule::Sure &&
          Rule::Sure < Rule::Fine && Rule::Fine < Rule::Little && Rule::Little < Rule::Never);
    fresh();                                               // sure of one, stuck on another
    answers("fractions", TODAY - 20, 4, 8, 20, 10);
    answers("fractions", TODAY, 4, 8, 20, 10);
    answers("multiply", TODAY, 9, 12, 40, 40);
    CHECK(tip().rule == Rule::Stuck);
}

struct Entry { std::string game; int from, to; std::string teaches, before; int level; std::string otherwise; bool picture; std::string next; };
static const Entry ENTRIES[] = {
#define R(game, from, to, teaches, before, level, otherwise, why, next) \
    {#game, from, to, teaches, #before, level, #otherwise, #why[0] == 'P', #next},
    PLAY_TABLE(R)
#undef R
};

static std::string slurp(const std::string& path) {
    std::ifstream in(path);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

/* The most levels a course has, out of its header. */
static int levelsOf(const std::string& file) {
    const std::string text = slurp("src/games/" + file + "Course.h");
    std::smatch m;
    int most = 0;
    const std::regex plain("(?:LEVEL_COUNT|MAX_LEVELS|_LEVELS) = (\\d+);");
    for (auto i = std::sregex_iterator(text.begin(), text.end(), plain); i != std::sregex_iterator(); ++i) most = std::max(most, std::stoi((*i)[1]));
    if (most != 0) return most;
    /* Counted from the table of levels itself. */
    if (!std::regex_search(text, m, std::regex("LEVELS\\[\\] = \\{([\\s\\S]*?)\\n\\};"))) return 0;
    const std::string body = m[1];
    const std::regex row("\\n    \\{");
    return static_cast<int>(std::distance(std::sregex_iterator(body.begin(), body.end(), row), std::sregex_iterator()));
}

static void table() {
    const std::string subjects = slurp("src/engine/GameSubjects.cpp");
    CHECK(!subjects.empty());
    const auto real = [&](const std::string& id) {
        const bool found = subjects.find("{\"" + id + "\",") != std::string::npos;
        if (!found) std::printf("not a game: %s\n", id.c_str());
        return found;
    };
    const std::map<std::string, std::string> files = {
        {"counting", "Counting"}, {"fingers", "Fingers"}, {"math", "Math"}, {"shapearith", "ShapeArith"},
        {"numberline", "NumberLine"}, {"multiply", "Multiplication"}, {"pencilmath", "PencilMath"},
        {"fractions", "Fractions"}, {"percent", "Percent"}, {"money", "Money"}, {"sort", "Sort"}, {"roman", "Roman"},
        {"time", "Time"}, {"calendar", "Calendar"}, {"shapecolor", "Shapes"}, {"spanish", "Spanish"},
        {"grewords", "Gre"}, {"wordsearch", "WordSearch"}, {"crossword", "Crossword"}, {"flags", "Flag"},
        {"states", "States"}, {"stateflags", "StateImage"}, {"statemaps", "StateImage"}, {"space", "Space"},
        {"botany", "Botany"}, {"humanbody", "HumanBody"}, {"bodysystems", "BodySystems"}, {"animals", "Animals"}, {"elements", "Elements"},
        {"circuits", "Circuits"}, {"colormix", "ColorMix"}, {"memory", "Memory"}, {"cinnamon", "Cinnamon"},
        {"oddone", "OddOne"}};
    std::map<std::string, int> upTo;
    for (const Entry& e : ENTRIES) {
        CHECK(files.count(e.game) == 1);
        CHECK(e.from == upTo[e.game] + 1 && e.to >= e.from);   // no gap, nothing twice, in order
        upTo[e.game] = e.to;
        CHECK(!e.teaches.empty() && real(e.game));
        CHECK(e.next != e.game && real(e.next));
        CHECK(e.otherwise == "None" || (e.otherwise != e.game && real(e.otherwise)));
        CHECK((e.before == "None") == (e.level == 0));
        if (e.before == "None") continue;
        CHECK(real(e.before));
        /* The same game only where it can be practised at a level, and easier. */
        const bool practice = e.before == "counting" || e.before == "fingers" || e.before == "math";
        CHECK(e.before != e.game || (practice && e.level < e.from));
        if (files.count(e.before)) CHECK(e.level <= levelsOf(files.at(e.before)));
    }
    for (const auto& f : files) {
        if (upTo[f.first] != levelsOf(f.second)) {
            std::printf("%s: %d levels in the table, %d in %sCourse.h\n", f.first.c_str(), upTo[f.first],
                        levelsOf(f.second), f.second.c_str());
        }
        CHECK(upTo[f.first] == levelsOf(f.second));
    }
    /* The three the rules take for having a Practice are the three that do. */
    for (const char* source : {"CountingGame", "FingerCountGame", "MathGame"}) {
        CHECK(slurp("src/games/" + std::string(source) + ".cpp").find("ractice") != std::string::npos);
    }
}

static void print() {
    std::printf("| Game, levels | What they teach | Shown differently by | Smaller steps | Next |\n|---|---|---|---|---|\n");
    for (const Entry& e : ENTRIES) {
        std::printf("| %s %d-%d | %s | %s | %s | %s |\n", e.game.c_str(), e.from, e.to, e.teaches.c_str(),
                    e.otherwise == "None" ? "" : (e.otherwise + (e.picture ? ", as a picture" : "")).c_str(),
                    e.before == "None" ? "" : (e.before + ", level " + std::to_string(e.level)).c_str(), e.next.c_str());
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && is(argv[1], "--table")) {
        print();
        return 0;
    }
    sums();
    trend();
    stuck();
    away();
    sure();
    hidden();
    practised();
    hardNumbers();
    dateLost();
    oneWalk();
    order();
    goesWell();
    table();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
