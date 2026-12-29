// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The rules of party mode's own games, and nothing else: how far a pin is
 * from a place, who scores what, whether a guess or a letter is right, and a
 * bluff round's answers and votes. No sockets, no screen and no clock, so
 * test/host/party_rules_test.cpp proves all of it on a PC. The games that
 * use these are HostPartyMap.cpp, HostPartyDraw.cpp, HostPartyBluff.cpp,
 * HostPartySpell.cpp, HostPartyRace.cpp, HostPartyMore.cpp,
 * HostPartyNames.cpp and HostPartyQuiz.cpp; the room they are played in is engine/PartyRoom.h.
 *
 * Three rules are load-bearing:
 *  - **Scores are by order, not by margin.** The closest pin, the first
 *    right guess, wins the most, so a round cannot be won by one player
 *    being a long way ahead of everybody else.
 *  - **A fake answer may not be the real one.** A bluff that matches the
 *    truth once both are reduced to letters and digits is refused, or one
 *    player would be handing the others the answer.
 *  - **Nobody votes for their own fake.** A player who did would score for
 *    being fooled by themself.
 *  - **One try at a sum.** A second press would make guessing all four the
 *    fastest way to score. The quiz keeps the same rule and the same points
 *    (Race), whatever course its questions come from.
 */

#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>

namespace PartyRules {

constexpr int MAX = 8;   // players; engine/PartyRoom.h's MAX_PLAYERS

/* ---- The pin drop ---- */

/* Kilometres between two points on the Earth, by the haversine. */
inline double distanceKm(double lat1, double lon1, double lat2, double lon2) {
    constexpr double R = 6371.0, RAD = 3.14159265358979323846 / 180.0;
    const double dLat = (lat2 - lat1) * RAD, dLon = (lon2 - lon1) * RAD;
    const double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                     std::cos(lat1 * RAD) * std::cos(lat2 * RAD) * std::sin(dLon / 2) * std::sin(dLon / 2);
    return 2 * R * std::atan2(std::sqrt(a), std::sqrt(1 - a));
}

constexpr double CLOSE_KM = 500;   // a pin this close earns a bonus

/* Points for one round of pins: the closest 5, then 3, 2, and 1 for anyone
 * else who placed one, with 2 more for a pin within CLOSE_KM. Equal
 * distances score alike. A seat with no pin scores nothing. */
inline void pinPoints(const double km[MAX], const bool placed[MAX], int points[MAX]) {
    constexpr int BY_PLACE[] = {5, 3, 2};
    for (int i = 0; i < MAX; ++i) {
        points[i] = 0;
        if (!placed[i]) continue;
        int closer = 0;
        for (int j = 0; j < MAX; ++j) {
            if (j != i && placed[j] && km[j] < km[i]) ++closer;
        }
        points[i] = closer < 3 ? BY_PLACE[closer] : 1;
        if (km[i] <= CLOSE_KM) points[i] += 2;
    }
}

/* ---- Words: guesses, fakes, letters ---- */

/* Letters and digits only, lower case: what two answers are compared by. */
inline std::string reduce(const char* s) {
    std::string out;
    for (; s && *s; ++s) {
        const unsigned char c = static_cast<unsigned char>(*s);
        if (c >= 'A' && c <= 'Z') out += static_cast<char>(c - 'A' + 'a');
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) out += static_cast<char>(c);
    }
    return out;
}

inline bool sameWord(const char* a, const char* b) {
    const std::string ra = reduce(a), rb = reduce(b);
    return !ra.empty() && ra == rb;
}

/* One letter added, dropped or changed, in a word of four letters or more:
 * worth a "close!" to the one who typed it, and nothing to anybody else. */
inline bool closeWord(const char* guess, const char* word) {
    const std::string g = reduce(guess), w = reduce(word);
    if (w.size() < 4 || g.empty() || g == w) return false;
    const size_t n = g.size(), m = w.size();
    if ((n > m ? n - m : m - n) > 1) return false;
    size_t i = 0, j = 0;
    int edits = 0;
    while (i < n && j < m) {
        if (g[i] == w[j]) {
            ++i;
            ++j;
            continue;
        }
        if (++edits > 1) return false;
        if (n > m) ++i;
        else if (m > n) ++j;
        else {
            ++i;
            ++j;
        }
    }
    return edits + static_cast<int>((n - i) + (m - j)) <= 1;
}

/* Whose turn comes after `last` (-1: nobody has had one): the next seat round
 * the room that is here, `last` again if it is the only one, -1 if none is. */
template <typename Here>
int nextTurn(int last, Here here) {
    for (int k = 1; k <= MAX; ++k) {
        const int s = (last + k) % MAX;
        if (here(s)) return s;
    }
    return -1;
}

/* Draw and guess: the nth right guess (from 0) scores 5, 4, 3, 2, then 1;
 * the one drawing scores 2 for each, up to 10. */
inline int guessPoints(int order) { return order < 4 ? 5 - order : 1; }
inline int drawerPoints(int rightGuesses) {
    const int p = 2 * rightGuesses;
    return p > 10 ? 10 : p;
}

/* ---- The bluff quiz ---- */

constexpr int BLUFF_TRUTH_POINTS = 3;   // for picking the real answer
constexpr int BLUFF_FOOLED_POINTS = 1;  // to a fake's writer, for each vote it took

/* One round's answers: the truth and each player's fake, merged where two
 * players wrote the same thing, in the order they are shown. */
class Bluff {
public:
    enum class Add : uint8_t { Added, Merged, TooTrue, Empty, Again };

    static constexpr int SLOTS = MAX + 1;

    void reset(const char* truth) {
        *this = Bluff();
        std::strncpy(text_[0], truth, sizeof text_[0] - 1);
        count_ = 1;
    }

    Add add(int seat, const char* fake) {
        if (seat < 0 || seat >= MAX) return Add::Empty;
        if (reduce(fake).empty()) return Add::Empty;
        if (sameWord(fake, text_[0])) return Add::TooTrue;
        if (wrote_[seat] >= 0) return Add::Again;
        for (int i = 1; i < count_; ++i) {
            if (sameWord(fake, text_[i])) {
                authors_[i] |= static_cast<uint16_t>(1u << seat);
                wrote_[seat] = static_cast<int8_t>(i);
                return Add::Merged;
            }
        }
        if (count_ >= SLOTS) return Add::Empty;
        std::strncpy(text_[count_], fake, sizeof text_[count_] - 1);
        authors_[count_] = static_cast<uint16_t>(1u << seat);
        wrote_[seat] = static_cast<int8_t>(count_);
        ++count_;
        return Add::Added;
    }

    bool wrote(int seat) const { return seat >= 0 && seat < MAX && wrote_[seat] >= 0; }

    /* The order the answers are shown in: `order` is a permutation of
     * 0..count()-1, the caller's shuffle. */
    void setOrder(const int* order) {
        for (int i = 0; i < count_; ++i) order_[i] = static_cast<int8_t>(order[i]);
    }
    int count() const { return count_; }
    const char* shown(int i) const { return text_[order_[i]]; }
    bool shownIsTruth(int i) const { return order_[i] == 0; }
    /* Nobody's, for a phone that is watching and has no seat (-1). */
    bool shownBy(int i, int seat) const {
        return seat >= 0 && seat < MAX && ((authors_[order_[i]] >> seat) & 1u);
    }

    /* A vote for answer i as shown. Refused for one's own fake, or twice. */
    bool vote(int seat, int i) {
        if (seat < 0 || seat >= MAX || i < 0 || i >= count_ || voted_[seat] >= 0) return false;
        if (shownBy(i, seat)) return false;
        voted_[seat] = static_cast<int8_t>(i);
        return true;
    }
    bool voted(int seat) const { return seat >= 0 && seat < MAX && voted_[seat] >= 0; }
    int votesFor(int i) const {
        int n = 0;
        for (int s = 0; s < MAX; ++s) n += voted_[s] == i ? 1 : 0;
        return n;
    }
    int voteOf(int seat) const { return seat >= 0 && seat < MAX ? voted_[seat] : -1; }

    /* What each seat scored this round. */
    void score(int points[MAX]) const {
        for (int s = 0; s < MAX; ++s) points[s] = 0;
        for (int s = 0; s < MAX; ++s) {
            const int v = voted_[s];
            if (v < 0) continue;
            if (shownIsTruth(v)) {
                points[s] += BLUFF_TRUTH_POINTS;
                continue;
            }
            for (int a = 0; a < MAX; ++a) {
                if (shownBy(v, a)) points[a] += BLUFF_FOOLED_POINTS;
            }
        }
    }

private:
    char text_[SLOTS][48] = {};
    uint16_t authors_[SLOTS] = {};
    int8_t order_[SLOTS] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    int8_t wrote_[MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int8_t voted_[MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int count_ = 0;
};

/* ---- The spelling bee ---- */

/* A word spelt a letter at a time, by a team taking turns: one wrong letter
 * ends it. */
class Spelling {
public:
    enum class Letter : uint8_t { Right, Done, Wrong, Ignored };

    void reset(const char* word) {
        word_ = reduce(word);
        typed_ = 0;
        wrong_ = false;
    }
    Letter letter(char c) {
        if (wrong_ || typed_ >= word_.size()) return Letter::Ignored;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c != word_[typed_]) {
            wrong_ = true;
            return Letter::Wrong;
        }
        return ++typed_ == word_.size() ? Letter::Done : Letter::Right;
    }
    size_t typed() const { return typed_; }
    size_t length() const { return word_.size(); }
    bool over() const { return wrong_ || typed_ == word_.size(); }
    bool spelt() const { return !wrong_ && typed_ == word_.size() && typed_ > 0; }
    const std::string& word() const { return word_; }

private:
    std::string word_;
    size_t typed_ = 0;
    bool wrong_ = false;
};

/* A word spelt scores one point a letter. */
inline int spellPoints(size_t letters) { return static_cast<int>(letters); }

/* ---- The number race ---- */

/* A sum on the television and four answers on every phone. Each player has
 * one try; the first right answer scores most. */
struct Sum {
    int a = 0, b = 0;
    char op = '+';          // '+', '-' or 'x'
    int answer = 0;
    int options[4] = {};    // exactly one of them is `answer`, all different, none below 0
    int right = 0;          // which
};

constexpr int RACE_LEVELS = 4;

/* Level 0 adds within 20, 1 takes away within 20, 2 is the times tables to
 * ten, 3 adds or takes away within 100. The wrong answers are the near
 * misses a player makes: one off, ten off, a times table one row out. */
inline Sum makeSum(int level, std::mt19937& rng) {
    auto pick = [&](int lo, int hi) { return lo + static_cast<int>(rng() % static_cast<unsigned>(hi - lo + 1)); };
    Sum s;
    level = level < 0 ? 0 : level >= RACE_LEVELS ? RACE_LEVELS - 1 : level;
    if (level == 0) {
        s.a = pick(2, 12);
        s.b = pick(2, 20 - s.a);
        s.op = '+';
    } else if (level == 1) {
        s.a = pick(6, 20);
        s.b = pick(1, s.a - 1);
        s.op = '-';
    } else if (level == 2) {
        s.a = pick(2, 10);
        s.b = pick(2, 10);
        s.op = 'x';
    } else if (pick(0, 1) == 0) {
        s.a = pick(11, 70);
        s.b = pick(11, 99 - s.a);
        s.op = '+';
    } else {
        s.a = pick(30, 99);
        s.b = pick(11, s.a - 5);
        s.op = '-';
    }
    s.answer = s.op == '+' ? s.a + s.b : s.op == '-' ? s.a - s.b : s.a * s.b;
    const int near[] = {1, -1, 2, -2, 10, -10, s.op == 'x' ? s.a : 3, s.op == 'x' ? -s.a : -3,
                        s.op == 'x' ? s.b : 11, s.op == 'x' ? -s.b : -11};
    int wrong[3], n = 0;
    for (int tries = 0; n < 3 && tries < 64; ++tries) {
        const int v = s.answer + near[rng() % (sizeof near / sizeof near[0])];
        bool dup = v < 0 || v == s.answer;
        for (int k = 0; k < n && !dup; ++k) dup = wrong[k] == v;
        if (!dup) wrong[n++] = v;
    }
    for (int d = 1; n < 3; ++d) {   // never reached in practice: a fallback that cannot fail
        bool dup = false;
        for (int k = 0; k < n; ++k) dup = dup || wrong[k] == s.answer + d;
        if (!dup) wrong[n++] = s.answer + d;
    }
    s.right = static_cast<int>(rng() % 4);
    for (int i = 0, w = 0; i < 4; ++i) s.options[i] = i == s.right ? s.answer : wrong[w++];
    return s;
}

/* One question's answers: who has tried, and in what order the right ones came. */
class Race {
public:
    enum class Try : uint8_t { Right, Wrong, Again };

    void reset(int right) {
        *this = Race();
        right_ = right;
    }
    Try answer(int seat, int choice) {
        if (seat < 0 || seat >= MAX || chose_[seat] >= 0 || choice < 0 || choice > 3) return Try::Again;
        chose_[seat] = static_cast<int8_t>(choice);
        if (choice != right_) return Try::Wrong;
        place_[seat] = static_cast<int8_t>(rightSoFar_++);
        return Try::Right;
    }
    bool tried(int seat) const { return seat >= 0 && seat < MAX && chose_[seat] >= 0; }
    int choiceOf(int seat) const { return seat >= 0 && seat < MAX ? chose_[seat] : -1; }
    /* 0 for the first right answer, 1 for the second; -1 for none. */
    int placeOf(int seat) const { return seat >= 0 && seat < MAX ? place_[seat] : -1; }
    /* The first right answer scores 5, then 4, 3, 2, and 1 for any later. */
    int pointsOf(int seat) const {
        const int p = placeOf(seat);
        return p < 0 ? 0 : p < 4 ? 5 - p : 1;
    }

private:
    int right_ = 0;
    int rightSoFar_ = 0;
    int8_t chose_[MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int8_t place_[MAX] = {-1, -1, -1, -1, -1, -1, -1, -1};
};

/* ---- Which is more? ---- */

/* Two real things measured the same way; the room says which is more. A
 * pair is asked only when one is at least half as much again as the other,
 * so a figure being a little out (a population grows, an animal varies)
 * can never change the answer. */
constexpr double MORE_FAIR_RATIO = 1.5;

inline bool fairPair(double a, double b) {
    if (a <= 0 || b <= 0) return false;
    return (a > b ? a / b : b / a) >= MORE_FAIR_RATIO;
}

/* A right answer scores 2, and 1 more for each right answer in a row before
 * it, up to 3 more. A wrong one, or none, scores nothing and ends the run. */
inline int morePoints(int runBefore) { return 2 + (runBefore < 0 ? 0 : runBefore > 3 ? 3 : runBefore); }

/* ---- Name one ---- */

/* "An animal beginning with B": each player gives up to NAMES_EACH answers
 * from the console's list. One that nobody else gave scores 3; one two or
 * more gave scores 1 each. */
constexpr int NAMES_EACH = 3;
constexpr int NAMES_UNIQUE_POINTS = 3;
constexpr int NAMES_SHARED_POINTS = 1;

/* An entry may hold other names for the same thing after a '|'
 * ("Hippo|Hippopotamus"): they are one answer, shown by the first, and all
 * begin with the same letter. */
inline std::string firstName(const char* entry) {
    const char* bar = std::strchr(entry, '|');
    return bar ? std::string(entry, static_cast<size_t>(bar - entry)) : std::string(entry);
}

/* The list entry a typed answer is, or -1: compared by letters and digits,
 * with a plural ending of s or es let through. It must also begin with
 * `letter` (a..z). */
inline int findName(const char* typed, char letter, const char* const* list, int count) {
    const std::string t = reduce(typed);
    if (t.empty() || t[0] != letter) return -1;
    for (int i = 0; i < count; ++i) {
        const char* part = list[i];
        while (part && *part) {
            const char* bar = std::strchr(part, '|');
            const std::string e = reduce(std::string(part, bar ? static_cast<size_t>(bar - part) : std::strlen(part)).c_str());
            if (!e.empty() && e[0] == letter && (t == e || t == e + "s" || t == e + "es")) return i;
            part = bar ? bar + 1 : nullptr;
        }
    }
    return -1;
}

/* How many entries of a list begin with `letter`: a round is asked only for
 * a letter with enough answers for the room. */
inline int namesWith(char letter, const char* const* list, int count) {
    int n = 0;
    for (int i = 0; i < count; ++i) {
        const std::string e = reduce(list[i]);
        n += !e.empty() && e[0] == letter ? 1 : 0;
    }
    return n;
}

class Names {
public:
    enum class Add : uint8_t { Added, Again, Full };

    void reset() { *this = Names(); }
    Add add(int seat, int entry) {
        if (seat < 0 || seat >= MAX || entry < 0) return Add::Full;
        for (int k = 0; k < count_[seat]; ++k) {
            if (given_[seat][k] == entry) return Add::Again;
        }
        if (count_[seat] >= NAMES_EACH) return Add::Full;
        given_[seat][count_[seat]++] = entry;
        return Add::Added;
    }
    int count(int seat) const { return seat >= 0 && seat < MAX ? count_[seat] : 0; }
    int given(int seat, int k) const { return given_[seat][k]; }
    /* How many players gave this entry. */
    int givenBy(int entry) const {
        int n = 0;
        for (int s = 0; s < MAX; ++s) {
            for (int k = 0; k < count_[s]; ++k) n += given_[s][k] == entry ? 1 : 0;
        }
        return n;
    }
    int pointsFor(int seat, int k) const {
        return givenBy(given_[seat][k]) == 1 ? NAMES_UNIQUE_POINTS : NAMES_SHARED_POINTS;
    }
    void score(int points[MAX]) const {
        for (int s = 0; s < MAX; ++s) {
            points[s] = 0;
            for (int k = 0; k < count_[s]; ++k) points[s] += pointsFor(s, k);
        }
    }

private:
    int given_[MAX][NAMES_EACH] = {};
    int count_[MAX] = {};
};

/* ---- The quiz: the console's own quizzes, asked of the room ---- */

/* A quiz is QUIZ_QUESTIONS questions from one course, scored as the number
 * race is (Race). Before it starts the leader picks a band of the course's
 * levels; the questions climb through the band, the first at its lowest
 * level and the last at its highest. */
constexpr int QUIZ_QUESTIONS = 8;
constexpr int QUIZ_BANDS = 4;

inline const char* quizBandName(int band) {
    static const char* const NAMES[QUIZ_BANDS] = {"First steps", "Further on", "The hardest", "All the way up"};
    return band >= 0 && band < QUIZ_BANDS ? NAMES[band] : NAMES[0];
}

/* The levels of band `band` in a course of `levels`: the first three split
 * the course in thirds, the lower ones taking a level over; the fourth is
 * all of it. A course of fewer than three levels has the same in each. */
inline void quizBand(int levels, int band, int& lo, int& hi) {
    if (levels < 1) levels = 1;
    const int cut1 = (levels + 2) / 3, cut2 = (2 * levels + 2) / 3;
    lo = 1;
    hi = levels;
    if (levels < 3 || band < 0 || band >= QUIZ_BANDS - 1) return;
    if (band == 0) hi = cut1;
    else if (band == 1) {
        lo = cut1 + 1;
        hi = cut2;
    } else lo = cut2 + 1;
}

/* The level of question `n` (from 0). */
inline int quizLevel(int levels, int band, int n) {
    int lo, hi;
    quizBand(levels, band, lo, hi);
    if (n < 0) n = 0;
    if (n >= QUIZ_QUESTIONS) n = QUIZ_QUESTIONS - 1;
    return lo + n * (hi - lo + 1) / QUIZ_QUESTIONS;
}

/* Where each of `count` options is shown: a shuffle by the caller's random
 * number, and the place the answer (option 0) lands. */
inline int quizShuffle(int count, std::mt19937& rng, int order[4]) {
    for (int i = 0; i < 4; ++i) order[i] = i;
    if (count < 1) count = 1;
    if (count > 4) count = 4;
    for (int i = count - 1; i > 0; --i) {
        const int j = static_cast<int>(rng() % static_cast<unsigned>(i + 1));
        const int t = order[i];
        order[i] = order[j];
        order[j] = t;
    }
    for (int i = 0; i < count; ++i) {
        if (order[i] == 0) return i;
    }
    return 0;
}

}   // namespace PartyRules
