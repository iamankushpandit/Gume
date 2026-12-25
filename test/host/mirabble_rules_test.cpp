// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: mirabble

// Host-side test of the Mirabble rules, word list and computer player,
// compiled against the real src/games/MirabbleRules.cpp and the generated
// word table. Both are pure C++ with no Arduino in them; this file is what
// proves it. Run by CI (tools/run_host_tests.py); build it by hand with:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src/games test/host/mirabble_rules_test.cpp src/games/MirabbleRules.cpp src/games/MirabbleWordTable.cpp src/games/MirabbleEasyWordTable.cpp -o mb_test && ./mb_test
//
// What it checks: the board is symmetric and the bag full; the packed word
// list against its source, tools/third_party/wordlist/words-2-8.txt (run from
// the repository root, as run_host_tests.py does) -- every word found and read
// back in order, and a one-letter neighbour of every word judged the same way
// the source judges it; the words once reported refused (CLUE, SUE, ...); the
// placement faults; the scoring of hand-worked boards -- crossing words, a
// bonus used once only, double and triple letters and words, a Mirabble; the
// wire encoding both ways, and that neither of the service's reserved words
// decodes; then forty computer-against-computer games, checking after every
// turn that no tile was made or lost, and replaying every turn through the
// wire encoding onto a second copy, which must stay identical -- that is two
// consoles playing. It prints how long a search takes on the host.
#include "MirabbleRules.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

using namespace Mb;

static int failures = 0;
static long checks = 0;
#define CHECK(cond, ...)                                                  \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: %s -- ", __FILE__, __LINE__, #cond); \
            std::printf(__VA_ARGS__);                                     \
            std::printf("\n");                                            \
        }                                                                 \
    } while (0)

static uint8_t L(char c) { return static_cast<uint8_t>(c - 'A' + 1); }

/* A state with a chosen rack for the player to move, everything else dealt. */
static State withRack(const char* letters) {
    State s;
    deal(s, 1);
    for (uint8_t i = 0; i < RACK; ++i) {
        s.rack[0][i] = letters[i] != 0 ? L(letters[i]) : EMPTY;
        if (letters[i] == 0) break;
    }
    return s;
}

static Move across(uint8_t r, uint8_t c, const char* word) {
    Move m{};
    for (uint8_t i = 0; word[i] != 0; ++i) {
        if (word[i] == '.') continue;   // a letter already on the board
        m.p[m.count++] = Place{cellAt(r, static_cast<uint8_t>(c + i)), L(word[i])};
    }
    return m;
}

static Move down(uint8_t r, uint8_t c, const char* word) {
    Move m{};
    for (uint8_t i = 0; word[i] != 0; ++i) {
        if (word[i] == '.') continue;
        m.p[m.count++] = Place{cellAt(static_cast<uint8_t>(r + i), c), L(word[i])};
    }
    return m;
}

static void boardAndBag() {
    uint8_t total = 0;
    for (uint8_t l = 1; l <= LETTERS; ++l) total = static_cast<uint8_t>(total + letterCount(l));
    CHECK(total == TILES, "bag holds %u", total);
    CHECK(bonus(CENTRE) == Bonus::Star, "centre");
    for (uint8_t c = 0; c < CELLS; ++c) {
        const uint8_t r = row(c), k = col(c);
        const Bonus b = bonus(c);
        CHECK(bonus(cellAt(k, r)) == b, "diagonal mirror at %u", c);
        CHECK(bonus(cellAt(static_cast<uint8_t>(SIZE - 1 - r), k)) == b, "vertical mirror at %u", c);
        CHECK(bonus(cellAt(r, static_cast<uint8_t>(SIZE - 1 - k))) == b, "horizontal mirror at %u", c);
    }
    State s;
    deal(s, 77);
    CHECK(rackCount(s, 0) == RACK && rackCount(s, 1) == RACK, "seven each");
    CHECK(s.bagCount == TILES - 2 * RACK, "bag after the deal %u", s.bagCount);
    State t;
    deal(t, 77);
    CHECK(memcmp(&s, &t, sizeof(s)) == 0, "a deal is a function of its seed");
}

/* The words the table was packed from, as the generator read them. */
static const char* const SOURCE = "tools/third_party/wordlist/words-2-8.txt";

static bool inSet(const std::set<std::string>& set, const char* w, uint8_t len) {
    return set.count(std::string(w, len)) != 0;
}

static void wordList() {
    /* The words that were reported refused, and others like them. */
    const char* const known[] = {"CLUE", "SUE",   "GLUE", "CUE",   "TRUE",  "CLUES", "SUES",
                                 "SUED", "SUING", "CLUED", "GLUED", "CUES", "JARS",  "JUGS",
                                 "RICE", "ICE",   "USE",  "BLUE",  "CAT",   "ZEBRAS", "BUNNIES",
                                 "QUA",  "QAT",   "XU",   "XI",    "JINX",  "QUIZ",  "OX", "AA"};
    for (const char* w : known) CHECK(isWord(w, static_cast<uint8_t>(strlen(w))), "%s is a word", w);
    /* Not in ENABLE: typos, and a few that other lists have and this one does not. */
    const char* const unknown[] = {"ZQX", "CLUEE", "SUEZ", "QQ",  "ABCDEFG", "XYZZY",
                                   "TEH", "ADN",   "ZA",   "QI",  "ZZZ"};
    for (const char* w : unknown) CHECK(!isWord(w, static_cast<uint8_t>(strlen(w))), "%s is not", w);
    CHECK(!isWord("A", 1), "one letter");
    CHECK(!isWord("CLUELESSNESS", 12), "longer than the table");
    CHECK(!isWord("clue", 4), "lower case is not a lookup");
    CHECK(!isWord("CL3E", 4), "not a letter");

    /* Every word of the source is found, in the cursor's order, and wordAt()
     * agrees with the cursor; one letter changed, a word that is not on the
     * source is not found either. */
    std::FILE* f = std::fopen(SOURCE, "r");
    CHECK(f != nullptr, "%s opens (run from the repository root)", SOURCE);
    if (f == nullptr) return;
    std::vector<std::string> source;
    char line[64];
    while (std::fgets(line, sizeof(line), f)) {
        std::string w(line);
        while (!w.empty() && (w.back() == '\n' || w.back() == '\r')) w.pop_back();
        for (char& c : w) c = static_cast<char>(c - 'a' + 'A');
        if (!w.empty()) source.push_back(w);
    }
    std::fclose(f);
    std::stable_sort(source.begin(), source.end(), [](const std::string& a, const std::string& b) {
        return a.size() != b.size() ? a.size() < b.size() : a < b;
    });
    const std::set<std::string> set(source.begin(), source.end());
    CHECK(source.size() == WORD_COUNT, "the table holds %u words, the source %u",
          static_cast<unsigned>(WORD_COUNT), static_cast<unsigned>(source.size()));

    WordCursor cur;
    cur.begin();
    uint32_t i = 0;
    long missed = 0, mutants = 0, wrong = 0;
    while (cur.next()) {
        if (i >= source.size()) {
            CHECK(false, "the cursor reads past the source");
            break;
        }
        const std::string& want = source[i];
        CHECK(cur.len == want.size() && memcmp(cur.word, want.data(), cur.len) == 0,
              "word %u reads as %.*s, the source has %s", static_cast<unsigned>(i), cur.len, cur.word,
              want.c_str());
        if (!isWord(want.data(), static_cast<uint8_t>(want.size()))) ++missed;
        if (i % 7 == 0) {
            char at[MAX_WORD_LEN];
            const uint8_t len = wordAt(i, at);
            CHECK(len == want.size() && memcmp(at, want.data(), len) == 0, "wordAt(%u)", static_cast<unsigned>(i));
        }
        /* A neighbour of each word: one letter moved on by one. */
        char m[MAX_WORD_LEN];
        memcpy(m, want.data(), want.size());
        const size_t k = i % want.size();
        m[k] = m[k] == 'Z' ? 'A' : static_cast<char>(m[k] + 1);
        const bool real = inSet(set, m, static_cast<uint8_t>(want.size()));
        if (isWord(m, static_cast<uint8_t>(want.size())) != real) ++wrong;
        ++mutants;
        ++i;
    }
    CHECK(i == WORD_COUNT, "the cursor reads %u words", static_cast<unsigned>(i));
    CHECK(missed == 0, "%ld words of the source not found", missed);
    CHECK(wrong == 0, "%ld of %ld one-letter neighbours judged wrongly", wrong, mutants);
    char past[MAX_WORD_LEN];
    CHECK(wordAt(WORD_COUNT, past) == 0, "past the end");
    checks += static_cast<long>(WORD_COUNT) * 2;   // every word and one neighbour each
}

static void placementAndScoring() {
    {   // the first turn must cover the star, and be a word
        State s = withRack("CATSDOG");
        CHECK(evaluate(s, across(0, 0, "CAT")).fault == Fault::Star, "off the star");
        Move one{};
        one.count = 1;
        one.p[0] = Place{CENTRE, L('C')};
        CHECK(evaluate(s, one).fault == Fault::OneLetter, "one tile alone");
        Move diag{};
        diag.count = 2;
        diag.p[0] = Place{CENTRE, L('C')};
        diag.p[1] = Place{static_cast<uint8_t>(CENTRE + SIZE + 1), L('A')};
        CHECK(evaluate(s, diag).fault == Fault::NotInLine, "a diagonal");
        CHECK(evaluate(s, across(5, 4, "C.T")).fault == Fault::Gap, "a gap");
        CHECK(evaluate(s, across(5, 4, "ZOO")).fault == Fault::NotInRack, "letters not held");
        /* CAT across the star: C3 A1 T1 = 5, doubled by the star. */
        const Result r = evaluate(s, across(5, 4, "CAT"));
        CHECK(r.ok() && r.score == 10 && r.wordCount == 1 && r.unknown == MAX_WORDS,
              "CAT on the star scores %u", r.score);
        CHECK(apply(s, across(5, 4, "CAT")), "CAT plays");
        CHECK(s.score[0] == 10 && s.toMove == 1 && rackCount(s, 0) == RACK, "after CAT");
        CHECK(s.board[cellAt(5, 5)] == L('A'), "A on the star");
        /* The next turn must touch it. */
        for (uint8_t i = 0; i < RACK; ++i) s.rack[1][i] = L("DOGSXYZ"[i]);
        CHECK(evaluate(s, across(0, 0, "DOG")).fault == Fault::Alone, "not joined");
        CHECK(evaluate(s, across(5, 4, "DOG")).fault == Fault::Taken, "on a tile");
        /* CATS, adding an S: hooks onto the end. C3 A1 T1 S1 = 6. */
        Move s1{};
        s1.count = 1;
        s1.p[0] = Place{cellAt(5, 7), L('S')};
        const Result rs = evaluate(s, s1);
        CHECK(rs.ok() && rs.score == 6 && rs.wordCount == 1, "CATS scores %u", rs.score);
        /* DOG down through nothing but beside T: D at (4,6)? that makes "DT"
         * down; refuse nothing here, the list simply does not know it. */
        Move dog = down(2, 7, "DOGS");
        const Result rd = evaluate(s, dog);
        CHECK(rd.ok() && rd.wordCount == 2, "DOGS down onto CATS makes two words");
        CHECK(rd.unknown == MAX_WORDS, "both are words");
    }
    {   // a Mirabble: all seven, plus BINGO_BONUS
        State s = withRack("RAINBOW");
        const Result r = evaluate(s, across(5, 2, "RAINBOW"));
        CHECK(r.ok(), "RAINBOW fits");
        /* R1 A1 I1 N1 B3 O1 W4 = 12; the star doubles; L2 at (5,?) none. */
        CHECK(r.score == 12 * 2 + BINGO_BONUS, "RAINBOW scores %u", r.score);
    }
    {   // a word the list does not know is still legal, and says which
        State s = withRack("ZQXJKVW");
        Move m = across(5, 4, "ZQX");
        const Result r = evaluate(s, m);
        CHECK(r.ok() && r.unknown == 0, "ZQX legal but unknown");
    }
    {   // four turns without a word end the game; each loses their own rack
        State s;
        deal(s, 5);
        const uint16_t v0 = rackValue(s, 0);
        for (uint8_t i = 1; i < SCORELESS_LIMIT; ++i) CHECK(pass(s) && !s.over, "pass %u", i);
        CHECK(pass(s) && s.over, "the last pass ends it");
        CHECK(s.score[0] == 0 && v0 > 0, "nothing to lose from zero");
        CHECK(s.winner == DRAW, "a draw at nil all");
    }
    {   // a swap gives back nothing it took
        State s;
        deal(s, 9);
        uint8_t give[3] = {s.rack[0][0], s.rack[0][1], s.rack[0][2]};
        const uint8_t before = s.bagCount;
        CHECK(swap(s, give, 3), "swap three");
        CHECK(s.bagCount == before && rackCount(s, 0) == RACK && s.toMove == 1, "after the swap");
        CHECK(s.bag[(s.bagHead + s.bagCount - 1) % TILES] == give[2], "old tiles at the back");
    }
}

/* The words that were reported refused, played, and the scoring rules each
 * pinned to a hand-worked board. Values: A1 B3 C3 D2 E1 L2 M3 N1 O1 S1 U2 X8;
 * the star doubles the word, (4,4) and (4,6) double a letter, (5,0) triples
 * the word and (5,1) triples a letter. */
static void reportedWordsAndScoring() {
    CHECK(letterValue(L('E')) == 1 && letterValue(L('Q')) == 9 && letterValue(L('Z')) == 9 &&
              letterValue(L('X')) == 8 && letterValue(L('J')) == 8 && letterValue(L('K')) == 5,
          "letter values");
    CHECK(bonus(cellAt(4, 4)) == Bonus::Letter2 && bonus(cellAt(4, 6)) == Bonus::Letter2 &&
              bonus(cellAt(5, 0)) == Bonus::Word3 && bonus(cellAt(5, 1)) == Bonus::Letter3 &&
              bonus(cellAt(5, 8)) == Bonus::None,
          "the squares these tests rely on");
    {   // SUE on the first turn: (S1 U2 E1) x2 for the star
        State s = withRack("SUEXXXX");
        const Result r = evaluate(s, across(5, 5, "SUE"));
        CHECK(r.ok() && r.unknown == MAX_WORDS && r.score == 8, "SUE: ok, known, scores %u", r.score);
    }
    State s = withRack("CLUESMO");
    {   // CLUE across the star: (C3 L2 U2 E1) x2 = 16, and the list knows it
        const Result r = evaluate(s, across(5, 4, "CLUE"));
        CHECK(r.ok() && r.unknown == MAX_WORDS && r.score == 16, "CLUE: ok, known, scores %u", r.score);
        CHECK(apply(s, across(5, 4, "CLUE")), "CLUE plays");
        CHECK(s.score[0] == 16, "CLUE scored");
    }
    for (uint8_t i = 0; i < RACK; ++i) s.rack[1][i] = L("SMOXABE"[i]);
    {   // CLUES: the star was used by CLUE and does not double again -- 3+2+2+1+1
        const Result r = evaluate(s, across(5, 4, "....S"));
        CHECK(r.ok() && r.unknown == MAX_WORDS && r.wordCount == 1 && r.score == 9,
              "CLUES: a used bonus is not counted again, scores %u", r.score);
    }
    {   // MU down onto the U: M on a double letter, 3x2 + 2 = 8
        const Result r = evaluate(s, down(4, 6, "M."));
        CHECK(r.ok() && r.unknown == MAX_WORDS && r.wordCount == 1 && r.score == 8, "MU scores %u", r.score);
    }
    {   // OX under C and L: the line it is played along and both words crossing it.
        // OX = O(1x2 on (6,4)) + X8 = 10; C+O = 3 + 2 = 5; L+X = 2 + 8 = 10; total 25.
        const Result r = evaluate(s, across(6, 4, "OX"));
        CHECK(r.ok() && r.wordCount == 3, "OX makes three words, made %u", r.wordCount);
        CHECK(r.score == 25, "OX and its crossings score %u", r.score);
        CHECK(r.unknown == 1, "the first word it does not know is CO, the first crossing (got %u)", r.unknown);
        char text[SIZE + 1];
        wordText(s, across(6, 4, "OX"), r.words[r.unknown], text);
        CHECK(strcmp(text, "CO") == 0, "and it names it: %s", text);
    }
    {   // a play that touches nothing, and one laid across a gap, are refused with their reason
        CHECK(evaluate(s, across(0, 0, "BE")).fault == Fault::Alone, "away from the board");
        CHECK(evaluate(s, across(6, 3, "A.B")).fault == Fault::Gap, "across a gap");
        CHECK(evaluate(s, across(4, 4, "XX")).fault == Fault::NotInRack, "two X from a rack of one");
    }
    {   // a triple word, a triple letter, the star and all seven tiles at once:
        // A1 + B3x3 + D2 + O1 + M3 + E1 + N1 = 18, x3 x2 = 108, + 30 = 138
        State t = withRack("ABDOMEN");
        const Result r = evaluate(t, across(5, 0, "ABDOMEN"));
        CHECK(r.ok() && r.unknown == MAX_WORDS && r.score == 138, "ABDOMEN scores %u", r.score);
    }
}

static void wire() {
    for (uint8_t l = 1; l <= LETTERS; ++l) {
        for (uint8_t c = 0; c < CELLS; ++c) {
            const uint16_t w = Net::encode(Net::Kind::Tile, l, c);
            Net::Kind k;
            uint8_t letter, value;
            CHECK(Net::decode(Net::fromOf(w), Net::toOf(w), k, letter, value) &&
                      k == Net::Kind::Tile && letter == l && value == c,
                  "tile %u at %u", l, c);
            CHECK(!(Net::fromOf(w) == 0 && Net::toOf(w) == 0), "presence");
        }
    }
    Net::Kind k;
    uint8_t letter, value;
    CHECK(!Net::decode(0, 0, k, letter, value), "the presence word is not a ply");
    CHECK(!Net::decode(63, 63, k, letter, value), "the ending is not a ply");
    for (uint8_t n = 1; n <= RACK; ++n) {
        const uint16_t w = Net::encode(Net::Kind::Play, 0, n);
        CHECK(Net::decode(Net::fromOf(w), Net::toOf(w), k, letter, value) &&
                  k == Net::Kind::Play && value == n, "play %u", n);
    }
    const uint16_t pass = Net::encode(Net::Kind::SwapDone, 0, 0);
    CHECK(Net::decode(Net::fromOf(pass), Net::toOf(pass), k, letter, value) &&
              k == Net::Kind::SwapDone && value == 0, "pass");
    CHECK(Net::tableSeed(5, "A4F2", "B3C1") == Net::tableSeed(5, "B3C1", "A4F2"), "either way round");
    CHECK(Net::tableSeed(5, "A4F2", "B3C1") != Net::tableSeed(6, "A4F2", "B3C1"), "per session");
}

/* Tiles of each letter, everywhere: board, both racks and the bag. */
static bool conserved(const State& s) {
    uint8_t n[LETTERS + 1] = {0};
    for (uint8_t c = 0; c < CELLS; ++c) if (s.board[c]) ++n[s.board[c]];
    for (uint8_t p = 0; p < PLAYERS; ++p)
        for (uint8_t i = 0; i < RACK; ++i) if (s.rack[p][i]) ++n[s.rack[p][i]];
    for (uint8_t i = 0; i < s.bagCount; ++i) ++n[s.bag[(s.bagHead + i) % TILES]];
    for (uint8_t l = 1; l <= LETTERS; ++l) if (n[l] != letterCount(l)) return false;
    return true;
}

/* A turn sent over the air and rebuilt on the other console, as
 * MirabbleNet.cpp does it: tiles then Play, or swapped letters then SwapDone. */
static bool replay(State& other, const uint16_t* plies, uint8_t count) {
    Move m{};
    uint8_t swapped[RACK];
    uint8_t ns = 0;
    for (uint8_t i = 0; i < count; ++i) {
        Net::Kind k;
        uint8_t letter, value;
        if (!Net::decode(Net::fromOf(plies[i]), Net::toOf(plies[i]), k, letter, value)) return false;
        switch (k) {
            case Net::Kind::Tile:
                if (m.count >= RACK) return false;
                m.p[m.count++] = Place{value, letter};
                break;
            case Net::Kind::Play: return value == m.count && apply(other, m);
            case Net::Kind::SwapTile:
                if (ns >= RACK) return false;
                swapped[ns++] = letter;
                break;
            case Net::Kind::SwapDone: return value == ns && swap(other, swapped, ns);
        }
    }
    return false;
}

static void selfPlay() {
    long turns = 0, games = 0, words = 0, bingos = 0, searches = 0;
    double searchMs = 0, worstSearchMs = 0;
    uint32_t longest = 0;
    for (uint32_t g = 0; g < 40; ++g) {
        State s;
        deal(s, g * 7919U + 3);
        State twin = s;
        uint16_t guard = 0;
        while (!s.over && guard++ < 200) {
            Search sr;
            beginSearch(sr, s, g * 31U + s.turn);
            const auto t0 = std::chrono::steady_clock::now();
            stepSearch(sr, s, [] { return false; });
            const double ms =
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            searchMs += ms;
            if (ms > worstSearchMs) worstSearchMs = ms;
            ++searches;
            uint16_t plies[RACK + 1];
            uint8_t n = 0;
            if (sr.found) {
                const Result r = evaluate(s, sr.best);
                CHECK(r.ok() && r.unknown == MAX_WORDS, "the computer plays real words");
                for (uint8_t i = 0; i < sr.best.count; ++i) {
                    plies[n++] = Net::encode(Net::Kind::Tile, sr.best.p[i].letter, sr.best.p[i].cell);
                }
                plies[n++] = Net::encode(Net::Kind::Play, 0, sr.best.count);
                if (sr.best.count == RACK) ++bingos;
                ++words;
                CHECK(apply(s, sr.best), "its play applies");
            } else {
                uint8_t give[RACK];
                uint8_t k = 0;
                if (s.bagCount >= RACK) {
                    for (uint8_t i = 0; i < RACK; ++i) {
                        if (s.rack[s.toMove][i]) give[k++] = s.rack[s.toMove][i];
                    }
                }
                for (uint8_t i = 0; i < k; ++i) plies[n++] = Net::encode(Net::Kind::SwapTile, 0, give[i]);
                plies[n++] = Net::encode(Net::Kind::SwapDone, 0, k);
                CHECK(swap(s, give, k), "a swap or a pass");
            }
            CHECK(replay(twin, plies, n), "the other console accepts game %u turn %u", g, s.turn);
            CHECK(memcmp(&s, &twin, sizeof(s)) == 0, "two consoles agree, game %u turn %u", g, s.turn);
            CHECK(conserved(s), "no tile made or lost, game %u turn %u", g, s.turn);
            ++turns;
        }
        CHECK(s.over, "game %u finished", g);
        if (s.turn > longest) longest = s.turn;
        ++games;
    }
    std::printf("self-play: %ld games, %ld turns, %ld words, %ld Mirabbles, longest %u turns\n",
                games, turns, words, bingos, static_cast<unsigned>(longest));
    std::printf("search on this host: %.1f ms a turn on average, %.1f ms at worst\n",
                searches ? searchMs / searches : 0.0, worstSearchMs);
    CHECK(words > games * 5, "the computer finds words");
}

/* The three levels, on the same positions: Easy plays short words and never
 * a seven-tile bonus, and each level scores less on average than the next.
 * Then Easy against Hard, whole games, to see the gap is one a player feels. */
static void levels() {
    /* Easy's list: sorted within each length, read back by index in order,
     * and every word on the whole list, so the game accepts what it plays. */
    uint16_t idx = 0;
    for (uint8_t n = MIN_WORD_LEN; n <= EASY_MAX_WORD_LEN; ++n) {
        for (uint16_t i = 0; i < EASY_COUNT_BY_LEN[n]; ++i, ++idx) {
            const char* w = EASY_WORDS_BY_LEN[n] + i * n;
            uint8_t len = 0;
            CHECK(easyWordAt(idx, len) == w && len == n, "easyWordAt(%u)", idx);
            CHECK(isEasyWord(w, n), "Easy's word %.*s is found", n, w);
            CHECK(isWord(w, n), "Easy's word %.*s is on the whole list", n, w);
            if (i) CHECK(std::memcmp(w - n, w, n) < 0, "Easy's words are sorted");
        }
    }
    CHECK(idx == EASY_WORD_COUNT, "Easy's list holds %u words", idx);
    CHECK(!isEasyWord("QI", 2) && !isEasyWord("ZA", 2) && !isEasyWord("XU", 2),
          "QI, ZA and XU are not Easy's");

    const Level LV[3] = {Level::Easy, Level::Medium, Level::Hard};
    long total[3] = {0, 0, 0}, found[3] = {0, 0, 0};
    long positions = 0;
    for (uint32_t g = 0; g < 20; ++g) {
        State s;
        deal(s, g * 104729U + 11);
        uint16_t guard = 0;
        while (!s.over && guard++ < 200) {
            Search sr[3];
            for (uint8_t l = 0; l < 3; ++l) {
                beginSearch(sr[l], s, g * 31U + s.turn, LV[l]);
                stepSearch(sr[l], s, [] { return false; });
                if (!sr[l].found) continue;
                const Result r = evaluate(s, sr[l].best);
                CHECK(r.ok() && r.unknown == MAX_WORDS, "level %u plays real words", l);
                ++found[l];
                total[l] += r.score;
            }
            if (sr[0].found) {
                /* Its word is at most five letters, so at most five tiles. */
                CHECK(sr[0].best.count <= 5, "Easy plays short words, never a Mirabble");
                /* Every word it makes, cross-words too, is one of Easy's. */
                const Result r = evaluate(s, sr[0].best);
                char text[SIZE + 1];
                for (uint8_t i = 0; i < r.wordCount; ++i) {
                    wordText(s, sr[0].best, r.words[i], text);
                    CHECK(isEasyWord(text, r.words[i].len), "Easy made %s, not one of its words", text);
                    if (positions % 40 == 0 && i == 0) std::printf("  Easy plays %s for %u\n", text, r.score);
                }
            }
            ++positions;
            if (sr[2].found) {
                CHECK(apply(s, sr[2].best), "Hard's play applies");
            } else {
                swap(s, nullptr, 0);
            }
        }
    }
    double avg[3];
    for (uint8_t l = 0; l < 3; ++l) avg[l] = found[l] ? double(total[l]) / found[l] : 0.0;
    std::printf("levels on %ld positions: Easy %.1f, Medium %.1f, Hard %.1f points a word\n",
                positions, avg[0], avg[1], avg[2]);
    std::printf("Easy found a play at %ld of %ld positions\n", found[0], positions);
    CHECK(found[0] * 2 > positions, "Easy usually has a play");
    CHECK(avg[0] < avg[1] && avg[1] < avg[2], "each level scores less than the next");

    /* Easy against Hard, and Medium against Hard, whole games, seats alternating. */
    for (uint8_t weak = 0; weak < 2; ++weak) {
        int hardWins = 0;
        long margin = 0;
        const int GAMES = 16;
        for (int g = 0; g < GAMES; ++g) {
            State s;
            deal(s, static_cast<uint32_t>(g) * 7919U + 101 + weak);
            const uint8_t hardSeat = static_cast<uint8_t>(g & 1);
            uint16_t guard = 0;
            while (!s.over && guard++ < 200) {
                Search sr;
                beginSearch(sr, s, static_cast<uint32_t>(g) * 31U + s.turn,
                            s.toMove == hardSeat ? Level::Hard : LV[weak]);
                stepSearch(sr, s, [] { return false; });
                if (sr.found) {
                    CHECK(apply(s, sr.best), "a level's play applies");
                } else {
                    uint8_t give[RACK];
                    uint8_t k = 0;
                    if (s.bagCount >= RACK) {
                        for (uint8_t i = 0; i < RACK; ++i) {
                            if (s.rack[s.toMove][i]) give[k++] = s.rack[s.toMove][i];
                        }
                    }
                    swap(s, give, k);
                }
            }
            const int diff = int(s.score[hardSeat]) - int(s.score[1 - hardSeat]);
            if (diff > 0) ++hardWins;
            margin += diff;
        }
        std::printf("Hard against %s: Hard won %d of %d, by %.0f points on average\n",
                    weak == 0 ? "Easy" : "Medium", hardWins, GAMES, double(margin) / GAMES);
        CHECK(hardWins > GAMES / 2, "Hard beats %s more often than not", weak == 0 ? "Easy" : "Medium");
    }
}

int main() {
    boardAndBag();
    wordList();
    placementAndScoring();
    reportedWordsAndScoring();
    wire();
    selfPlay();
    levels();
    std::printf("mirabble_rules_test: %ld checks, %d failures (%u words on the list)\n", checks,
                failures, static_cast<unsigned>(WORD_COUNT));
    return failures == 0 ? 0 : 1;
}
