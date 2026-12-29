// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of host/src/PartyRules.h: party mode's own games -- the
// pin drop's distances and points, guesses, the bluff quiz's answers and
// votes, the spelling bee's letters, the number race's sums and places,
// which is more, and name one's answers. Run by CI through
// tools/run_host_tests.py; by hand:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I host/src test/host/party_rules_test.cpp -o party_rules_test && ./party_rules_test
#include "PartyRules.h"

#include <cstdio>
#include <cstring>

static int failures = 0, checks = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++checks;                                                        \
        if (!(c)) {                                                      \
            ++failures;                                                  \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);             \
        }                                                                \
    } while (0)

using namespace PartyRules;

static void distances() {
    // London to Paris is about 344 km; the equator's quarter about 10,008.
    const double lp = distanceKm(51.5074, -0.1278, 48.8566, 2.3522);
    CHECK(lp > 330 && lp < 355);
    const double quarter = distanceKm(0, 0, 0, 90);
    CHECK(quarter > 10000 && quarter < 10020);
    CHECK(distanceKm(10, 20, 10, 20) < 0.001);
    // Across the date line is the short way round.
    CHECK(distanceKm(0, 179.5, 0, -179.5) < 120);
}

static void pins() {
    double km[MAX] = {100, 2000, 800, 5000, 9000, 0, 0, 0};
    bool placed[MAX] = {true, true, true, true, true, false, false, false};
    int p[MAX];
    pinPoints(km, placed, p);
    CHECK(p[0] == 5 + 2);   // closest, and close
    CHECK(p[2] == 3);       // second
    CHECK(p[1] == 2);       // third
    CHECK(p[3] == 1 && p[4] == 1);
    CHECK(p[5] == 0);       // no pin, no points
    double same[MAX] = {700, 700, 0, 0, 0, 0, 0, 0};
    bool two[MAX] = {true, true, false, false, false, false, false, false};
    pinPoints(same, two, p);
    CHECK(p[0] == 5 && p[1] == 5);   // a tie scores alike
}

static void words() {
    CHECK(reduce("  Ice-Cream! ") == "icecream");
    CHECK(sameWord("ICE CREAM", "ice-cream"));
    CHECK(!sameWord("", ""));
    CHECK(closeWord("elephnt", "elephant"));
    CHECK(closeWord("elephants", "elephant"));
    CHECK(closeWord("elephanr", "elephant"));
    CHECK(!closeWord("elephant", "elephant"));   // right, not close
    CHECK(!closeWord("elepant", "elephants"));   // two away
    CHECK(!closeWord("cot", "cat"));             // too short to hint
    CHECK(guessPoints(0) == 5 && guessPoints(3) == 2 && guessPoints(6) == 1);
    /* Turns go round the seats that are here, and never run out. */
    {
        const auto two = [](int s) { return s == 0 || s == 3; };
        CHECK(nextTurn(-1, two) == 0 && nextTurn(0, two) == 3 && nextTurn(3, two) == 0);
        CHECK(nextTurn(3, [](int s) { return s == 3; }) == 3);
        CHECK(nextTurn(MAX - 1, [](int) { return true; }) == 0);
        CHECK(nextTurn(2, [](int) { return false; }) == -1);
    }
    CHECK(drawerPoints(0) == 0 && drawerPoints(3) == 6 && drawerPoints(7) == 10);
}

static void bluff() {
    Bluff b;
    b.reset("flamboyance");
    CHECK(b.add(0, "Flam-boyance") == Bluff::Add::TooTrue);
    CHECK(b.add(0, "   ") == Bluff::Add::Empty);
    CHECK(b.add(0, "a pinkle") == Bluff::Add::Added);
    CHECK(b.add(0, "another") == Bluff::Add::Again);
    CHECK(b.add(1, "A Pinkle!") == Bluff::Add::Merged);   // one answer, two writers
    CHECK(b.add(2, "a blush") == Bluff::Add::Added);
    CHECK(b.count() == 3 && b.wrote(1) && !b.wrote(3));
    for (int i = 0; i < b.count(); ++i) CHECK(!b.shownBy(i, -1) && !b.shownBy(i, PartyRules::MAX));
    const int order[] = {2, 0, 1};   // shown: "a blush", the truth, "a pinkle"
    b.setOrder(order);
    CHECK(b.shownIsTruth(1) && std::strcmp(b.shown(0), "a blush") == 0);
    CHECK(!b.vote(2, 0));     // not your own
    CHECK(b.vote(2, 2));      // seat 2 fooled by the pinkle
    CHECK(!b.vote(2, 1));     // once only
    CHECK(b.vote(3, 1));      // seat 3 finds the truth
    CHECK(b.vote(0, 0));      // seat 0 fooled by the blush
    CHECK(b.votesFor(2) == 1 && b.votesFor(0) == 1);
    int p[MAX];
    b.score(p);
    CHECK(p[3] == BLUFF_TRUTH_POINTS);
    CHECK(p[0] == 1 && p[1] == 1);   // both pinkle writers fooled seat 2
    CHECK(p[2] == 1);                // the blush fooled seat 0
}

static void spelling() {
    Spelling s;
    s.reset("Cat");
    CHECK(s.length() == 3);
    CHECK(s.letter('c') == Spelling::Letter::Right);
    CHECK(s.letter('A') == Spelling::Letter::Right);
    CHECK(s.letter('t') == Spelling::Letter::Done);
    CHECK(s.spelt() && s.over());
    CHECK(s.letter('s') == Spelling::Letter::Ignored);
    s.reset("dog");
    CHECK(s.letter('d') == Spelling::Letter::Right);
    CHECK(s.letter('a') == Spelling::Letter::Wrong);
    CHECK(s.over() && !s.spelt() && s.typed() == 1);
    CHECK(spellPoints(5) == 5);
}

static void race() {
    std::mt19937 rng(7);
    for (int level = 0; level < RACE_LEVELS; ++level) {
        for (int i = 0; i < 500; ++i) {
            const Sum s = makeSum(level, rng);
            const int want = s.op == '+' ? s.a + s.b : s.op == '-' ? s.a - s.b : s.a * s.b;
            CHECK(s.answer == want);
            CHECK(s.answer >= 0);
            CHECK(s.right >= 0 && s.right < 4 && s.options[s.right] == s.answer);
            int seen = 0;
            for (int k = 0; k < 4; ++k) {
                CHECK(s.options[k] >= 0);
                seen += s.options[k] == s.answer ? 1 : 0;
                for (int j = 0; j < k; ++j) CHECK(s.options[j] != s.options[k]);
            }
            CHECK(seen == 1);
            if (level < 2) CHECK(s.answer <= 20 && s.a <= 20);
            if (level == 2) CHECK(s.op == 'x' && s.a <= 10 && s.b <= 10);
            if (level == 3) CHECK(s.answer < 100 && s.op != 'x');
        }
    }
    Race r;
    r.reset(2);
    CHECK(r.answer(0, 1) == Race::Try::Wrong);
    CHECK(r.answer(0, 2) == Race::Try::Again);    // one try
    CHECK(r.answer(1, 2) == Race::Try::Right);
    CHECK(r.answer(2, 2) == Race::Try::Right);
    CHECK(r.answer(9, 2) == Race::Try::Again);
    CHECK(r.answer(3, 4) == Race::Try::Again && !r.tried(3));
    CHECK(r.pointsOf(0) == 0 && r.pointsOf(1) == 5 && r.pointsOf(2) == 4 && r.pointsOf(3) == 0);
    for (int s = 3; s < MAX; ++s) r.answer(s, 2);
    CHECK(r.pointsOf(3) == 3 && r.pointsOf(4) == 2 && r.pointsOf(5) == 1 && r.pointsOf(7) == 1);
    CHECK(r.choiceOf(0) == 1 && r.placeOf(0) == -1);
}

static void more() {
    CHECK(fairPair(330, 93));
    CHECK(fairPair(93, 330));
    CHECK(!fairPair(100, 140));   // too close to promise
    CHECK(fairPair(100, 150));
    CHECK(!fairPair(0, 5) && !fairPair(5, -1));
    CHECK(morePoints(0) == 2 && morePoints(1) == 3 && morePoints(3) == 5 && morePoints(9) == 5);
}

static void names() {
    static const char* const LIST[] = {"Bear", "Bee", "Bison", "Cat", "Box jellyfish", "Fox", "Hippo|Hippopotamus"};
    const int n = 7;
    CHECK(findName("bear", 'b', LIST, n) == 0);
    CHECK(findName("BEARS", 'b', LIST, n) == 0);
    CHECK(findName("bees", 'b', LIST, n) == 1);
    CHECK(findName("foxes", 'f', LIST, n) == 5);
    CHECK(findName("box-jellyfish", 'b', LIST, n) == 4);
    CHECK(findName("cat", 'b', LIST, n) == -1);   // the wrong letter
    CHECK(findName("bat", 'b', LIST, n) == -1);   // not on the list
    CHECK(findName("", 'b', LIST, n) == -1);
    CHECK(findName("hippopotamus", 'h', LIST, n) == 6 && findName("Hippos", 'h', LIST, n) == 6);
    CHECK(firstName(LIST[6]) == "Hippo" && firstName(LIST[0]) == "Bear");
    CHECK(namesWith('h', LIST, n) == 1);
    CHECK(namesWith('b', LIST, n) == 4 && namesWith('z', LIST, n) == 0);
    Names g;
    CHECK(g.add(0, 0) == Names::Add::Added);
    CHECK(g.add(0, 0) == Names::Add::Again);
    CHECK(g.add(0, 1) == Names::Add::Added);
    CHECK(g.add(0, 2) == Names::Add::Added);
    CHECK(g.add(0, 4) == Names::Add::Full);
    CHECK(g.add(1, 0) == Names::Add::Added);   // a bear twice
    CHECK(g.add(-1, 0) == Names::Add::Full && g.add(MAX, 0) == Names::Add::Full);
    CHECK(g.count(0) == 3 && g.givenBy(0) == 2);
    int p[MAX];
    g.score(p);
    CHECK(p[0] == NAMES_SHARED_POINTS + 2 * NAMES_UNIQUE_POINTS);
    CHECK(p[1] == NAMES_SHARED_POINTS && p[2] == 0);
}

int main() {
    distances();
    pins();
    words();
    bluff();
    spelling();
    race();
    more();
    names();
    std::printf("party_rules_test: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
