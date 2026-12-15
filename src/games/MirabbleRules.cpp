// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MirabbleRules.h"

/* The rules as played are stated in MirabbleRules.h. Pure: <stdint.h>,
 * <string.h> and the word table, nothing else -- the host test proves it. */

namespace Mb {

namespace {

/* Letter values and how many of each are in the bag, A..Z. Braino's own
 * set: common letters cheap and plentiful, rare ones dear and single. */
constexpr uint8_t VALUE[LETTERS + 1] = {
    0, 1, 3, 3, 2, 1, 4, 3, 4, 1, 8, 5, 2, 3, 1, 1, 3, 9, 1, 1, 1, 2, 5, 4, 8, 4, 9,
};
constexpr uint8_t COUNT[LETTERS + 1] = {
    0, 7, 2, 2, 3, 10, 2, 2, 2, 6, 1, 1, 4, 2, 5, 6, 2, 1, 5, 4, 5, 3, 1, 2, 1, 2, 1,
};

constexpr uint8_t sumCounts() {
    uint8_t n = 0;
    for (uint8_t i = 1; i <= LETTERS; ++i) n = static_cast<uint8_t>(n + COUNT[i]);
    return n;
}
static_assert(sumCounts() == TILES, "the bag must hold exactly TILES tiles");

uint32_t mix(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352DU;
    x ^= x >> 15;
    x *= 0x846CA68BU;
    x ^= x >> 16;
    return x;
}

uint8_t neighbour(uint8_t cell, int8_t dr, int8_t dc) {
    const int8_t r = static_cast<int8_t>(row(cell) + dr);
    const int8_t c = static_cast<int8_t>(col(cell) + dc);
    if (r < 0 || c < 0 || r >= SIZE || c >= SIZE) return NO_CELL;
    return cellAt(static_cast<uint8_t>(r), static_cast<uint8_t>(c));
}

bool placedAt(const Move& m, uint8_t cell) {
    for (uint8_t i = 0; i < m.count; ++i) {
        if (m.p[i].cell == cell) return true;
    }
    return false;
}

/* The word through `cell` in one direction: back to its first letter, then
 * forward to its last. */
Word extent(const State& s, const Move& m, uint8_t cell, bool across) {
    const int8_t dr = across ? 0 : 1;
    const int8_t dc = across ? 1 : 0;
    uint8_t start = cell;
    for (;;) {
        const uint8_t prev = neighbour(start, static_cast<int8_t>(-dr), static_cast<int8_t>(-dc));
        if (prev == NO_CELL || letterAt(s, m, prev) == EMPTY) break;
        start = prev;
    }
    Word w{start, 1, static_cast<uint8_t>(across ? 1 : 0), 0};
    uint8_t at = start;
    for (;;) {
        const uint8_t next = neighbour(at, dr, dc);
        if (next == NO_CELL || letterAt(s, m, next) == EMPTY) break;
        at = next;
        ++w.len;
    }
    return w;
}

uint16_t scoreWord(const State& s, const Move& m, const Word& w) {
    uint16_t sum = 0;
    uint8_t times = 1;
    uint8_t cell = w.start;
    for (uint8_t i = 0; i < w.len; ++i) {
        uint16_t v = letterValue(letterAt(s, m, cell));
        if (placedAt(m, cell)) {
            switch (bonus(cell)) {
                case Bonus::Letter2: v = static_cast<uint16_t>(v * 2); break;
                case Bonus::Letter3: v = static_cast<uint16_t>(v * 3); break;
                case Bonus::Word2:
                case Bonus::Star: times = static_cast<uint8_t>(times * 2); break;
                case Bonus::Word3: times = static_cast<uint8_t>(times * 3); break;
                default: break;
            }
        }
        sum = static_cast<uint16_t>(sum + v);
        cell = w.across ? static_cast<uint8_t>(cell + 1) : static_cast<uint8_t>(cell + SIZE);
    }
    return static_cast<uint16_t>(sum * times);
}

void draw(State& s, uint8_t player) {
    for (uint8_t i = 0; i < RACK && s.bagCount > 0; ++i) {
        if (s.rack[player][i] != EMPTY) continue;
        s.rack[player][i] = s.bag[s.bagHead];
        s.bagHead = static_cast<uint8_t>((s.bagHead + 1) % TILES);
        --s.bagCount;
    }
}

void finish(State& s) {
    s.over = 1;
    if (s.score[0] == s.score[1]) {
        s.winner = DRAW;
    } else {
        s.winner = s.score[0] > s.score[1] ? 0 : 1;
    }
}

void lose(State& s, uint8_t player, uint16_t points) {
    s.score[player] = s.score[player] > points ? static_cast<uint16_t>(s.score[player] - points) : 0;
}

bool boardEmpty(const State& s) {
    for (uint8_t i = 0; i < CELLS; ++i) {
        if (s.board[i] != EMPTY) return false;
    }
    return true;
}

}   // namespace

// ---- the word list ---------------------------------------------------------------

/* The table is front-coded bits (tools/gen_mirabble_words.py has the layout):
 * a bucket's first word is its letters, 5 bits each; every other word is 3
 * bits of letters shared with the word before, then the rest. */
namespace {

constexpr uint8_t PREFIX_BITS = 3;
constexpr uint8_t LETTER_BITS = 5;

uint8_t readBits(uint32_t& bit, uint8_t n) {
    uint8_t v = 0;
    for (uint8_t i = 0; i < n; ++i, ++bit) {
        v = static_cast<uint8_t>((v << 1) | ((WORD_BITS[bit >> 3] >> (7 - (bit & 7))) & 1));
    }
    return v;
}

/* Read one word of `len` letters at `bit` over `word`, which holds the word
 * before it unless `first`. */
void readWord(uint32_t& bit, uint8_t len, bool first, char* word) {
    const uint8_t shared = first ? 0 : readBits(bit, PREFIX_BITS);
    for (uint8_t i = shared; i < len; ++i) {
        word[i] = static_cast<char>('A' + readBits(bit, LETTER_BITS));
    }
}

}   // namespace

bool isWord(const char* text, uint8_t len) {
    if (len < MIN_WORD_LEN || len > MAX_WORD_LEN) return false;
    for (uint8_t i = 0; i < len; ++i) {
        if (text[i] < 'A' || text[i] > 'Z') return false;
    }
    /* The last bucket whose first word is not after `text`... */
    int32_t lo = FIRST_BUCKET_BY_LEN[len];
    int32_t hi = static_cast<int32_t>(FIRST_BUCKET_BY_LEN[len + 1]) - 1;
    int32_t found = -1;
    char word[MAX_WORD_LEN];
    while (lo <= hi) {
        const int32_t mid = (lo + hi) / 2;
        uint32_t bit = BUCKET_START[mid];
        readWord(bit, len, true, word);
        const int c = memcmp(text, word, len);
        if (c == 0) return true;
        if (c < 0) {
            hi = mid - 1;
        } else {
            found = mid;
            lo = mid + 1;
        }
    }
    if (found < 0) return false;
    /* ...then the rest of that bucket, in order. */
    const uint16_t inLen = static_cast<uint16_t>((found - FIRST_BUCKET_BY_LEN[len]) * WORD_BUCKET);
    uint16_t left = static_cast<uint16_t>(WORD_COUNT_BY_LEN[len] - inLen);
    if (left > WORD_BUCKET) left = WORD_BUCKET;
    uint32_t bit = BUCKET_START[found];
    for (uint16_t i = 0; i < left; ++i) {
        readWord(bit, len, i == 0, word);
        const int c = memcmp(text, word, len);
        if (c == 0) return true;
        if (c < 0) return false;
    }
    return false;
}

uint8_t wordAt(uint32_t index, char* out) {
    for (uint8_t len = MIN_WORD_LEN; len <= MAX_WORD_LEN; ++len) {
        if (index < WORD_COUNT_BY_LEN[len]) {
            uint32_t bit = BUCKET_START[FIRST_BUCKET_BY_LEN[len] + index / WORD_BUCKET];
            for (uint32_t i = 0; i <= index % WORD_BUCKET; ++i) readWord(bit, len, i == 0, out);
            return len;
        }
        index -= WORD_COUNT_BY_LEN[len];
    }
    return 0;
}

bool isEasyWord(const char* text, uint8_t len) {
    if (len < MIN_WORD_LEN || len > EASY_MAX_WORD_LEN) return false;
    const char* block = EASY_WORDS_BY_LEN[len];
    int32_t lo = 0;
    int32_t hi = static_cast<int32_t>(EASY_COUNT_BY_LEN[len]) - 1;
    while (lo <= hi) {
        const int32_t mid = (lo + hi) / 2;
        const int c = memcmp(text, block + mid * len, len);
        if (c == 0) return true;
        if (c < 0) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    return false;
}

const char* easyWordAt(uint16_t index, uint8_t& len) {
    for (len = MIN_WORD_LEN; len <= EASY_MAX_WORD_LEN; ++len) {
        if (index < EASY_COUNT_BY_LEN[len]) return EASY_WORDS_BY_LEN[len] + index * len;
        index = static_cast<uint16_t>(index - EASY_COUNT_BY_LEN[len]);
    }
    len = 0;
    return nullptr;
}

void WordCursor::begin() {
    bit = 0;
    inLen = 0;
    len = MIN_WORD_LEN;
}

bool WordCursor::next() {
    while (len != 0 && inLen >= WORD_COUNT_BY_LEN[len]) {
        inLen = 0;
        len = len < MAX_WORD_LEN ? static_cast<uint8_t>(len + 1) : 0;
    }
    if (len == 0) return false;
    /* Buckets follow one another in the table, so reading on is reading the
     * next word; only a bucket's first word is written whole. */
    readWord(bit, len, inLen % WORD_BUCKET == 0, word);
    ++inLen;
    return true;
}

// ---- the board and the bag ---------------------------------------------------------

Bonus bonus(uint8_t cell) {
    if (cell >= CELLS) return Bonus::None;
    /* One eighth of the board, folded: every square is the same as its
     * mirror image across both middles and both diagonals. */
    uint8_t r = row(cell);
    uint8_t c = col(cell);
    if (r > SIZE / 2) r = static_cast<uint8_t>(SIZE - 1 - r);
    if (c > SIZE / 2) c = static_cast<uint8_t>(SIZE - 1 - c);
    const uint8_t a = r < c ? r : c;
    const uint8_t b = r < c ? c : r;
    if (a == 5 && b == 5) return Bonus::Star;
    if (a == 0 && (b == 0 || b == 5)) return Bonus::Word3;
    if (a == b && (a == 1 || a == 2)) return Bonus::Word2;
    if ((a == 3 && b == 3) || (a == 1 && b == 5)) return Bonus::Letter3;
    if ((a == 0 && b == 3) || (a == 4 && b == 4) || (a == 2 && b == 4)) return Bonus::Letter2;
    return Bonus::None;
}

uint8_t letterValue(uint8_t letter) { return letter <= LETTERS ? VALUE[letter] : 0; }
uint8_t letterCount(uint8_t letter) { return letter <= LETTERS ? COUNT[letter] : 0; }

void deal(State& s, uint32_t seed) {
    memset(&s, 0, sizeof(s));
    uint8_t n = 0;
    for (uint8_t l = 1; l <= LETTERS; ++l) {
        for (uint8_t k = 0; k < COUNT[l]; ++k) s.bag[n++] = l;
    }
    uint32_t h = mix(seed ^ 0x6D697261U);
    for (uint8_t i = TILES - 1; i > 0; --i) {
        h = mix(h + i);
        const uint8_t j = static_cast<uint8_t>(h % (i + 1));
        const uint8_t t = s.bag[i];
        s.bag[i] = s.bag[j];
        s.bag[j] = t;
    }
    s.bagHead = 0;
    s.bagCount = TILES;
    draw(s, 0);
    draw(s, 1);
}

uint8_t rackCount(const State& s, uint8_t player) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < RACK; ++i) n = static_cast<uint8_t>(n + (s.rack[player][i] != EMPTY));
    return n;
}

uint16_t rackValue(const State& s, uint8_t player) {
    uint16_t v = 0;
    for (uint8_t i = 0; i < RACK; ++i) v = static_cast<uint16_t>(v + letterValue(s.rack[player][i]));
    return v;
}

uint8_t letterAt(const State& s, const Move& m, uint8_t cell) {
    if (cell >= CELLS) return EMPTY;
    if (s.board[cell] != EMPTY) return s.board[cell];
    for (uint8_t i = 0; i < m.count; ++i) {
        if (m.p[i].cell == cell) return m.p[i].letter;
    }
    return EMPTY;
}

void wordText(const State& s, const Move& m, const Word& w, char* out) {
    uint8_t cell = w.start;
    for (uint8_t i = 0; i < w.len && i < SIZE; ++i) {
        out[i] = glyph(letterAt(s, m, cell));
        cell = w.across ? static_cast<uint8_t>(cell + 1) : static_cast<uint8_t>(cell + SIZE);
    }
    out[w.len < SIZE ? w.len : SIZE] = 0;
}

// ---- a turn ------------------------------------------------------------------------

Result evaluate(const State& s, const Move& m) {
    Result r;
    if (s.over || m.count == 0 || m.count > RACK) {
        r.fault = Fault::Empty;
        return r;
    }
    uint8_t have[LETTERS + 1] = {0};
    for (uint8_t i = 0; i < RACK; ++i) {
        const uint8_t l = s.rack[s.toMove][i];
        if (l != EMPTY && l <= LETTERS) ++have[l];
    }
    for (uint8_t i = 0; i < m.count; ++i) {
        const Place& p = m.p[i];
        if (p.cell >= CELLS || s.board[p.cell] != EMPTY) {
            r.fault = Fault::Taken;
            return r;
        }
        for (uint8_t j = 0; j < i; ++j) {
            if (m.p[j].cell == p.cell) {
                r.fault = Fault::Taken;
                return r;
            }
        }
        if (p.letter == EMPTY || p.letter > LETTERS || have[p.letter] == 0) {
            r.fault = Fault::NotInRack;
            return r;
        }
        --have[p.letter];
    }

    bool sameRow = true;
    bool sameCol = true;
    uint8_t lo = m.p[0].cell;
    uint8_t hi = m.p[0].cell;
    for (uint8_t i = 1; i < m.count; ++i) {
        sameRow = sameRow && row(m.p[i].cell) == row(m.p[0].cell);
        sameCol = sameCol && col(m.p[i].cell) == col(m.p[0].cell);
        if (m.p[i].cell < lo) lo = m.p[i].cell;
        if (m.p[i].cell > hi) hi = m.p[i].cell;
    }
    if (!sameRow && !sameCol) {
        r.fault = Fault::NotInLine;
        return r;
    }
    bool across;
    if (m.count > 1) {
        across = sameRow;
        const uint8_t step = across ? 1 : SIZE;
        for (uint8_t c = lo; c <= hi; c = static_cast<uint8_t>(c + step)) {
            if (letterAt(s, m, c) == EMPTY) {
                r.fault = Fault::Gap;
                return r;
            }
        }
    } else {
        /* One tile: along whichever line it makes a word in, across first. */
        across = extent(s, m, m.p[0].cell, true).len >= 2;
    }

    if (boardEmpty(s)) {
        if (!placedAt(m, CENTRE)) {
            r.fault = Fault::Star;
            return r;
        }
    } else {
        bool joined = false;
        for (uint8_t i = 0; i < m.count && !joined; ++i) {
            static const int8_t D[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
            for (uint8_t d = 0; d < 4 && !joined; ++d) {
                const uint8_t n = neighbour(m.p[i].cell, D[d][0], D[d][1]);
                joined = n != NO_CELL && s.board[n] != EMPTY;
            }
        }
        if (!joined) {
            r.fault = Fault::Alone;
            return r;
        }
    }

    const Word main = extent(s, m, m.p[0].cell, across);
    if (main.len >= 2) r.words[r.wordCount++] = main;
    for (uint8_t i = 0; i < m.count; ++i) {
        const Word cross = extent(s, m, m.p[i].cell, !across);
        if (cross.len >= 2 && r.wordCount < MAX_WORDS) r.words[r.wordCount++] = cross;
    }
    if (r.wordCount == 0) {
        r.fault = Fault::OneLetter;
        return r;
    }
    for (uint8_t i = 0; i < r.wordCount; ++i) {
        r.words[i].score = scoreWord(s, m, r.words[i]);
        r.score = static_cast<uint16_t>(r.score + r.words[i].score);
        if (r.unknown == MAX_WORDS) {
            char text[SIZE + 1];
            wordText(s, m, r.words[i], text);
            if (!isWord(text, r.words[i].len)) r.unknown = i;
        }
    }
    if (m.count == RACK) r.score = static_cast<uint16_t>(r.score + BINGO_BONUS);
    r.fault = Fault::None;
    return r;
}

bool apply(State& s, const Move& m) {
    const Result r = evaluate(s, m);
    if (!r.ok()) return false;
    const uint8_t me = s.toMove;
    for (uint8_t i = 0; i < m.count; ++i) {
        s.board[m.p[i].cell] = m.p[i].letter;
        for (uint8_t k = 0; k < RACK; ++k) {
            if (s.rack[me][k] == m.p[i].letter) {
                s.rack[me][k] = EMPTY;
                break;
            }
        }
    }
    s.score[me] = static_cast<uint16_t>(s.score[me] + r.score);
    draw(s, me);
    s.passes = 0;
    ++s.turn;
    const uint8_t other = static_cast<uint8_t>(1 - me);
    if (s.bagCount == 0 && rackCount(s, me) == 0) {
        const uint16_t left = rackValue(s, other);
        s.score[me] = static_cast<uint16_t>(s.score[me] + left);
        lose(s, other, left);
        finish(s);
    }
    s.toMove = other;
    return true;
}

bool swap(State& s, const uint8_t* letters, uint8_t n) {
    if (s.over || n > RACK) return false;
    const uint8_t me = s.toMove;
    if (n > 0 && s.bagCount < RACK) return false;
    uint8_t slots[RACK];
    bool used[RACK] = {false};
    for (uint8_t i = 0; i < n; ++i) {
        bool hit = false;
        for (uint8_t k = 0; k < RACK && !hit; ++k) {
            if (!used[k] && s.rack[me][k] != EMPTY && s.rack[me][k] == letters[i]) {
                used[k] = true;
                slots[i] = k;
                hit = true;
            }
        }
        if (!hit) return false;
    }
    if (n > 0) {
        for (uint8_t i = 0; i < n; ++i) s.rack[me][slots[i]] = EMPTY;
        draw(s, me);
        for (uint8_t i = 0; i < n; ++i) {
            s.bag[(s.bagHead + s.bagCount) % TILES] = letters[i];
            ++s.bagCount;
        }
    }
    ++s.passes;
    ++s.turn;
    s.toMove = static_cast<uint8_t>(1 - me);
    if (s.passes >= SCORELESS_LIMIT) {
        for (uint8_t p = 0; p < PLAYERS; ++p) lose(s, p, rackValue(s, p));
        finish(s);
    }
    return true;
}

// ---- the computer --------------------------------------------------------------------

void beginSearch(Search& sr, const State& s, uint32_t seed, Level level) {
    memset(&sr, 0, sizeof(sr));
    sr.cursor.begin();
    sr.seed = seed;
    sr.level = level;
    for (uint8_t i = 0; i < RACK; ++i) {
        const uint8_t l = s.rack[s.toMove][i];
        if (l != EMPTY && l <= LETTERS) ++sr.have[l];
    }
    for (uint8_t c = 0; c < CELLS; ++c) {
        const uint8_t l = s.board[c];
        if (l != EMPTY && l <= LETTERS) {
            ++sr.onBoard[l];
            ++sr.onBoard[0];   // how many tiles there are at all
        }
    }
}

namespace {

/* Is a play scoring `score` nearer the level's aim than the best so far?
 * Under the aim, higher is better; over it, lower is better, and anything
 * under beats anything over. Hard has no aim. */
bool better(const Search& sr, uint16_t score) {
    if (!sr.found) return true;
    const uint16_t aim = sr.level == Level::Easy     ? EASY_AIM
                         : sr.level == Level::Medium ? MEDIUM_AIM
                                                     : 0xFFFF;
    const bool under = score <= aim;
    const bool bestUnder = sr.bestScore <= aim;
    if (under != bestUnder) return under;
    return under ? score > sr.bestScore : score < sr.bestScore;
}

/* Is every word the play makes, the cross-words too, one of Easy's? A word
 * of Easy's laid beside a tile can make a second word nobody young knows. */
bool allEasy(const State& s, const Move& m, const Result& r) {
    char text[SIZE + 1];
    for (uint8_t i = 0; i < r.wordCount; ++i) {
        if (r.words[i].len > EASY_MAX_WORD_LEN) return false;
        wordText(s, m, r.words[i], text);
        if (!isEasyWord(text, r.words[i].len)) return false;
    }
    return true;
}

}   // namespace

void tryWord(Search& sr, const State& s, uint32_t index, const char* text, uint8_t len) {
    /* A share of the list is not looked at in any one search, chosen by the
     * seed: the computer misses plays, as a person does. Easy reads half of
     * its own list, Medium two thirds of the whole one, Hard all of it. */
    const uint32_t mixed = mix(sr.seed ^ (index * 2654435761U));
    if (sr.level == Level::Easy && (mixed & 1) != 0) return;
    if (sr.level == Level::Medium && mixed % 3 == 0) return;
    const uint8_t longest = sr.level == Level::Easy     ? EASY_MAX_WORD_LEN
                            : sr.level == Level::Medium ? 7
                                                        : MAX_WORD_LEN;
    if (len < MIN_WORD_LEN || len > longest) return;
    uint8_t w[MAX_WORD_LEN];
    uint8_t need[LETTERS + 1] = {0};
    for (uint8_t i = 0; i < len; ++i) {
        w[i] = static_cast<uint8_t>(text[i] - 'A' + 1);
        ++need[w[i]];
    }
    /* What the rack cannot supply has to be on the board already, as many of
     * each letter as are short, and at least one tile has to come from the
     * rack. With eighty thousand words this is what keeps the search short:
     * most words fail here, before a single square is tried. */
    uint8_t short_ = 0;
    for (uint8_t l = 1; l <= LETTERS; ++l) {
        if (need[l] > sr.have[l]) {
            const uint8_t missing = static_cast<uint8_t>(need[l] - sr.have[l]);
            if (missing > sr.onBoard[l]) return;
            short_ = static_cast<uint8_t>(short_ + missing);
        }
    }
    if (short_ >= len) return;
    const bool empty = sr.onBoard[0] == 0;
    if (empty && (len > RACK || short_ > 0)) return;

    for (uint8_t across = 0; across < 2; ++across) {
        for (uint8_t line = 0; line < SIZE; ++line) {
            for (uint8_t start = 0; start + len <= SIZE; ++start) {
                auto at = [&](uint8_t i) {
                    return across ? cellAt(line, i) : cellAt(i, line);
                };
                if (start > 0 && s.board[at(static_cast<uint8_t>(start - 1))] != EMPTY) continue;
                if (start + len < SIZE && s.board[at(static_cast<uint8_t>(start + len))] != EMPTY) {
                    continue;
                }
                uint8_t hv[LETTERS + 1];
                memcpy(hv, sr.have, sizeof(hv));
                Move m{};
                bool fits = true;
                bool touched = false;
                bool centre = false;
                for (uint8_t i = 0; i < len && fits; ++i) {
                    const uint8_t c = at(static_cast<uint8_t>(start + i));
                    const uint8_t b = s.board[c];
                    if (b != EMPTY) {
                        fits = b == w[i];
                        touched = true;
                    } else if (hv[w[i]] == 0) {
                        fits = false;
                    } else {
                        --hv[w[i]];
                        m.p[m.count++] = Place{c, w[i]};
                        centre = centre || c == CENTRE;
                    }
                }
                if (!fits || m.count == 0) continue;
                /* Not through a tile already down, a word can still join the
                 * board alongside one: evaluate() decides that. */
                (void)touched;
                if (empty && !centre) continue;
                const Result r = evaluate(s, m);
                if (!r.ok() || r.unknown != MAX_WORDS) continue;
                if (sr.level == Level::Easy && !allEasy(s, m, r)) continue;
                if (better(sr, r.score)) {
                    sr.best = m;
                    sr.bestScore = r.score;
                    sr.found = 1;
                }
            }
        }
    }
}

// ---- on the air ------------------------------------------------------------------------

namespace Net {

static_assert((KIND_SWAP_DONE << 7 | 127) >> 6 <= 63, "a ply must fit two six-bit fields");
static_assert(((63u << 6 | 63u) >> 7) > KIND_SWAP_DONE, "the service's ending would decode");

uint16_t encode(Kind kind, uint8_t letter, uint8_t value) {
    uint8_t k = letter;
    switch (kind) {
        case Kind::Tile: k = letter; break;
        case Kind::Play: k = KIND_PLAY; break;
        case Kind::SwapTile: k = KIND_SWAP_TILE; break;
        case Kind::SwapDone: k = KIND_SWAP_DONE; break;
    }
    return static_cast<uint16_t>((k << 7) | (value & 127));
}

bool decode(uint8_t from, uint8_t to, Kind& kind, uint8_t& letter, uint8_t& value) {
    if (from > 63 || to > 63) return false;
    const uint16_t word = static_cast<uint16_t>((from << 6) | to);
    const uint8_t k = static_cast<uint8_t>(word >> 7);
    value = static_cast<uint8_t>(word & 127);
    letter = 0;
    if (k >= 1 && k <= LETTERS) {
        if (value >= CELLS) return false;
        kind = Kind::Tile;
        letter = k;
        return true;
    }
    if (k == KIND_PLAY) {
        kind = Kind::Play;
        return value >= 1 && value <= RACK;
    }
    if (k == KIND_SWAP_TILE) {
        kind = Kind::SwapTile;
        letter = value;
        return value >= 1 && value <= LETTERS;
    }
    if (k == KIND_SWAP_DONE) {
        kind = Kind::SwapDone;
        return value <= RACK;
    }
    return false;
}

uint32_t tableSeed(uint8_t session, const char* a, const char* b) {
    const char* lo = strcmp(a, b) <= 0 ? a : b;
    const char* hi = lo == a ? b : a;
    uint32_t h = 2166136261U ^ session;
    for (const char* p = lo; *p != 0; ++p) h = (h ^ static_cast<uint8_t>(*p)) * 16777619U;
    h = (h ^ '/') * 16777619U;
    for (const char* p = hi; *p != 0; ++p) h = (h ^ static_cast<uint8_t>(*p)) * 16777619U;
    return mix(h);
}

}   // namespace Net

}   // namespace Mb
