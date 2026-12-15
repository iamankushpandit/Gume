// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>
#include <string.h>

#include "MirabbleWords.h"

/* Mirabble: the rules, the computer player and the wire encoding.
 *
 * Pure C++: no Arduino, no drawing, no millis(), no random(). Everything is a
 * function of a flat State and a seed, which is what lets two consoles play
 * the same game from the same inputs and test/host/mirabble_rules_test.cpp
 * play thousands of games off the device.
 *
 * ------------------------------------------------------------------------
 * The rules as played
 * ------------------------------------------------------------------------
 * - An 11x11 board of Braino's own design: the centre star, and four kinds
 *   of bonus square -- a letter counted twice or three times, a word counted
 *   twice or three times. A bonus counts only for the turn a tile lands on it.
 * - 82 letter tiles in the bag, no blanks; each player holds seven.
 * - A turn places one or more tiles in one row or one column, with no gap
 *   that is not already filled, joined to a tile already on the board -- or,
 *   on the first turn, covering the star. Every word of two or more letters
 *   the turn makes is scored: the line it was played along and each word
 *   crossing it through a new tile.
 * - All seven tiles in one turn is a Mirabble: 30 more points.
 * - Instead of playing, a player may swap tiles with the bag (only while the
 *   bag holds at least seven) or pass.
 * - The game ends when the bag is empty and somebody has played their last
 *   tile -- they gain the value of every tile left on the other rack, which
 *   loses it -- or after four turns in a row with no word played (passes and
 *   swaps, by either player), each then losing what is left on their own
 *   rack. Without that, two players who can find nothing would swap for ever.
 * - The word list (MirabbleWords.h, ENABLE: every word of two to eight
 *   letters) is a helper, not a referee: a play the list does not know is
 *   still legal here. The screen names the word and asks once first.
 */
namespace Mb {

constexpr uint8_t SIZE = 11;
constexpr uint8_t CELLS = SIZE * SIZE;
constexpr uint8_t CENTRE = (SIZE / 2) * SIZE + SIZE / 2;
constexpr uint8_t RACK = 7;
constexpr uint8_t TILES = 82;
constexpr uint8_t LETTERS = 26;
constexpr uint8_t EMPTY = 0;          // a board cell or rack slot; letters are 1..26
constexpr uint8_t NO_CELL = 0xFF;
constexpr uint8_t PLAYERS = 2;
constexpr uint8_t BINGO_BONUS = 30;
constexpr uint8_t MAX_WORDS = RACK + 1;
constexpr uint8_t DRAW = 2;           // State::winner when the scores tie
/** Turns in a row with no word that end the game. */
constexpr uint8_t SCORELESS_LIMIT = 4;

inline uint8_t row(uint8_t cell) { return static_cast<uint8_t>(cell / SIZE); }
inline uint8_t col(uint8_t cell) { return static_cast<uint8_t>(cell % SIZE); }
inline uint8_t cellAt(uint8_t r, uint8_t c) { return static_cast<uint8_t>(r * SIZE + c); }
inline char glyph(uint8_t letter) { return static_cast<char>('A' + letter - 1); }

enum class Bonus : uint8_t { None, Letter2, Letter3, Word2, Word3, Star };
Bonus bonus(uint8_t cell);
uint8_t letterValue(uint8_t letter);
/** How many of `letter` the bag starts with. */
uint8_t letterCount(uint8_t letter);

struct State {
    uint8_t board[CELLS];
    /* The bag is a ring: `bagHead` is the next tile drawn, swapped tiles go
     * in after the last. Tiles on racks and the board plus `bagCount` are
     * always TILES, so it never overflows. */
    uint8_t bag[TILES];
    uint8_t bagHead;
    uint8_t bagCount;
    uint8_t rack[PLAYERS][RACK];
    uint16_t score[PLAYERS];
    uint8_t toMove;
    uint8_t passes;      // turns in a row with no word, by either player
    uint8_t over;        // 0 or 1
    uint8_t winner;      // 0, 1 or DRAW, once over
    uint16_t turn;       // turns taken, both players
};

struct Place {
    uint8_t cell;
    uint8_t letter;
};

struct Move {
    uint8_t count;
    Place p[RACK];
};

enum class Fault : uint8_t {
    None,
    Empty,        // nothing placed
    Taken,        // a square already has a tile, or two tiles on one square
    NotInRack,    // a letter the player does not hold
    NotInLine,    // not one row or one column
    Gap,          // an empty square between the new tiles
    Star,         // the first turn does not cover the star
    Alone,        // not joined to anything on the board
    OneLetter,    // the first turn is a single tile: no word of two letters
};

/** One word a turn makes: where it starts, which way, how long. */
struct Word {
    uint8_t start;
    uint8_t len;
    uint8_t across;   // 1 along a row, 0 down a column
    uint16_t score;
};

struct Result {
    Fault fault = Fault::Empty;
    uint16_t score = 0;
    uint8_t wordCount = 0;
    Word words[MAX_WORDS];
    /** The first word the list does not know, or MAX_WORDS when it knows all. */
    uint8_t unknown = MAX_WORDS;
    /** The word the turn was played along (words[0]) is always the main one. */
    bool ok() const { return fault == Fault::None; }
};

/** A shuffled bag and seven tiles each; player 0 moves first. */
void deal(State& s, uint32_t seed);
uint8_t rackCount(const State& s, uint8_t player);
uint16_t rackValue(const State& s, uint8_t player);

/* Is `m` a legal turn for s.toMove, and what does it score? Checks the rack,
 * the geometry and the words; the dictionary only fills in `unknown`. */
Result evaluate(const State& s, const Move& m);
/** Play a legal turn: score it, refill the rack, hand over. False, changing nothing, if not legal. */
bool apply(State& s, const Move& m);
/* Put `n` tiles back in the bag and draw as many -- new tiles first, then the
 * old ones go in at the back, so a swap never hands back what it gave. `n`
 * of 0 is a pass. False, changing nothing, if the rack does not hold them or
 * the bag holds fewer than RACK. */
bool swap(State& s, const uint8_t* letters, uint8_t n);
inline bool pass(State& s) { return swap(s, nullptr, 0); }
/** Copy a word's letters, upper case, into `out` (SIZE + 1 bytes). */
void wordText(const State& s, const Move& m, const Word& w, char* out);
/** The board with `m` laid on it, without changing `s`. */
uint8_t letterAt(const State& s, const Move& m, uint8_t cell);

/* ---- the computer ----------------------------------------------------------
 *
 * Tries every word on the list in every row and column it could fit, keeps
 * the best-scoring legal play; a word the rack and the board cannot spell is
 * dropped before any square is tried. Across frames: stepSearch() looks at words
 * until stop() says the frame's slice is spent, so no position can hold the
 * loop. It skips a share of the list fixed by the seed, which is what keeps
 * it beatable -- a console that always finds the best word on the board is a
 * worse opponent for a young player than one that sometimes does not -- and
 * deterministic in (position, seed). Only list words, so its plays are
 * always real words.
 *
 * Three levels, chosen in the lobby. They differ in how much of the list the
 * computer reads, how long a word it will try and what score it aims at:
 *
 *   Easy     only Easy's own words -- about a thousand everyday words of
 *            up to five letters (MirabbleWords.h) -- and only a play whose
 *            every word, cross-words too, is one of them. It reads half of
 *            them each turn and plays the best scoring at most EASY_AIM.
 *            Its plays are the words a young player knows and might make.
 *   Medium   two thirds of the whole list, up to seven letters, aiming at
 *            most MEDIUM_AIM
 *   Hard     every word, every length, the best play it can find
 *
 * An aim is a ceiling it prefers, not a wall: with nothing under it, it plays
 * the lowest play over it rather than swapping a rack that has a word. */
enum class Level : uint8_t { Easy, Medium, Hard };
constexpr uint8_t LEVELS = 3;
constexpr uint16_t EASY_AIM = 8;
constexpr uint16_t MEDIUM_AIM = 26;

struct Search {
    uint32_t next;      // the word looked at next
    WordCursor cursor;  // reading the list in order, at word `next`
    uint32_t seed;
    Level level;
    uint8_t have[LETTERS + 1];   // rack letters by count
    uint8_t onBoard[LETTERS + 1];
    Move best;
    uint16_t bestScore;
    uint8_t found;
    uint8_t done;
};

void beginSearch(Search& sr, const State& s, uint32_t seed, Level level = Level::Hard);
/** True once every word has been looked at; `sr.found` says whether one fits. */
template <typename Stop>
bool stepSearch(Search& sr, const State& s, Stop stop);
/** One word, every place it fits; `index` is its place in the list. Used by stepSearch(). */
void tryWord(Search& sr, const State& s, uint32_t index, const char* text, uint8_t len);

/* ---- on the air (Mb::Net) ----------------------------------------------------
 *
 * The nearby service carries a turn as two six-bit values, `from` and `to`. A
 * Mirabble turn is several of them, one per ply: each tile placed, then a
 * word that says the turn is complete. Each is a twelve-bit word:
 *
 *   word = kind<<7 | value    kind 1..26 a tile of that letter, value its cell
 *                             kind 27 play: value the number of tiles placed
 *                             kind 28 a tile swapped: value its letter
 *                             kind 29 swap done: value how many (0 is a pass)
 *   from = word >> 6, to = word & 63
 *
 * The service's presence word is 0,0 and its reserved ending 63,63; kind 0
 * and kind 31 decode as neither, so neither can be read as a turn. Nothing
 * about the racks goes on the air: both consoles deal the same bag from the
 * table's seed, so each knows what the other may play and refuses anything
 * else. */
namespace Net {

enum class Kind : uint8_t { Tile, Play, SwapTile, SwapDone };
constexpr uint8_t KIND_PLAY = 27;
constexpr uint8_t KIND_SWAP_TILE = 28;
constexpr uint8_t KIND_SWAP_DONE = 29;

uint16_t encode(Kind kind, uint8_t letter, uint8_t value);
inline uint8_t fromOf(uint16_t word) { return static_cast<uint8_t>(word >> 6); }
inline uint8_t toOf(uint16_t word) { return static_cast<uint8_t>(word & 63); }
/** False for anything that is not a Mirabble ply. */
bool decode(uint8_t from, uint8_t to, Kind& kind, uint8_t& letter, uint8_t& value);
/** Both consoles' seed for the bag, the same whichever of them computes it. */
uint32_t tableSeed(uint8_t session, const char* a, const char* b);

}   // namespace Net

// ---- template body -------------------------------------------------------------

template <typename Stop>
bool stepSearch(Search& sr, const State& s, Stop stop) {
    if (sr.level == Level::Easy) {
        while (sr.next < EASY_WORD_COUNT) {
            if (stop()) return false;
            uint8_t len = 0;
            const char* word = easyWordAt(static_cast<uint16_t>(sr.next), len);
            tryWord(sr, s, sr.next, word, len);
            ++sr.next;
        }
        sr.done = 1;
        return true;
    }
    while (sr.next < WORD_COUNT) {
        if (stop()) return false;
        if (!sr.cursor.next()) break;
        tryWord(sr, s, sr.next, sr.cursor.word, sr.cursor.len);
        ++sr.next;
    }
    sr.done = 1;
    return true;
}

}   // namespace Mb
