// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the Mirabble rules, word list and computer player,
// compiled against the real src/games/MirabbleRules.cpp and the generated
// word table. Both are pure C++ with no Arduino in them; this file is what
// proves it. Run by CI (tools/run_host_tests.py); build it by hand with:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src/games test/host/mirabble_rules_test.cpp src/games/MirabbleRules.cpp src/games/MirabbleWordTable.cpp -o mb_test && ./mb_test
//
// What it checks: the board is symmetric and the bag full; the word list is
// sorted and every word on it is found; the placement faults; the scoring of
// a known play, a bonus square and a Mirabble; the wire encoding both ways,
// and that neither of the service's reserved words decodes; then hundreds of
// computer-against-computer games, checking after every turn that no tile
// was made or lost, and replaying every turn through the wire encoding onto
// a second copy, which must stay identical -- that is two consoles playing.
#include "MirabbleRules.h"

#include <cstdio>
#include <cstring>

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

static void wordList() {
    CHECK(isWord("CAT", 3), "CAT");
    CHECK(isWord("ZEBRAS", 6), "ZEBRAS (a derived plural)");
    CHECK(isWord("BUNNIES", 7), "BUNNIES (y to ies)");
    CHECK(!isWord("ZQX", 3), "ZQX");
    CHECK(!isWord("A", 1), "one letter");
    char prev[MAX_WORD_LEN + 1] = {0};
    uint8_t prevLen = 0;
    for (uint16_t i = 0; i < WORD_COUNT; ++i) {
        char w[MAX_WORD_LEN + 1] = {0};
        const uint8_t len = wordAt(i, w);
        CHECK(len >= MIN_WORD_LEN && len <= MAX_WORD_LEN, "word %u has length %u", i, len);
        CHECK(isWord(w, len), "word %u (%s) is found", i, w);
        for (uint8_t k = 0; k < len; ++k) CHECK(w[k] >= 'A' && w[k] <= 'Z', "%s", w);
        if (len == prevLen) CHECK(memcmp(prev, w, len) < 0, "%s before %s", prev, w);
        memcpy(prev, w, sizeof(prev));
        prevLen = len;
    }
    char past[MAX_WORD_LEN];
    CHECK(wordAt(WORD_COUNT, past) == 0, "past the end");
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
    long turns = 0, games = 0, words = 0, bingos = 0;
    uint32_t longest = 0;
    for (uint32_t g = 0; g < 120; ++g) {
        State s;
        deal(s, g * 7919U + 3);
        State twin = s;
        uint16_t guard = 0;
        while (!s.over && guard++ < 200) {
            Search sr;
            beginSearch(sr, s, g * 31U + s.turn);
            stepSearch(sr, s, [] { return false; });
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
    CHECK(words > games * 5, "the computer finds words");
}

int main() {
    boardAndBag();
    wordList();
    placementAndScoring();
    wire();
    selfPlay();
    std::printf("mirabble_rules_test: %ld checks, %d failures (%u words on the list)\n", checks,
                failures, static_cast<unsigned>(WORD_COUNT));
    return failures == 0 ? 0 : 1;
}
