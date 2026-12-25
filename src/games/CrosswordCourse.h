// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Crossword: the levels, the words with their clues, and the generator that
 * crosses them. Pure C++ -- no Arduino, no drawing, no clock, no random() --
 * so that test/host/crossword_course_test.cpp can build thousands of puzzles
 * on a desk and prove each one is fair: every word placed once, every pair of
 * words that touch crossing at a shared letter, and no run of letters in the
 * grid that is not one of the puzzle's words.
 *
 * A puzzle is a function of (level, seed). The game passes esp_random(). */

#include <stdint.h>
#include <string.h>

#include "ui/Lang.h"

namespace Crossword {

constexpr uint8_t MAX_ROWS = 7;
constexpr uint8_t MAX_COLS = 9;
constexpr uint8_t MAX_WORDS = 7;
constexpr uint8_t MIN_LEN = 3;
constexpr uint8_t MAX_LEN = 6;
constexpr uint8_t MAX_EXTRA = 4;
constexpr uint8_t MAX_TILES = MAX_LEN + MAX_EXTRA;
/* A clue is read in the panel beside the grid, two or three lines of font 2. */
constexpr uint8_t CLUE_MAX = 26;

struct Level {
    const char* name;      // under the level number; 11 characters at most
    uint8_t words;
    uint8_t minLen;
    uint8_t maxLen;
    uint8_t extras;        // letters among the tiles that are not the word's
};

/* The early levels give exactly the letters the word needs, so a young
 * player who can read the clue only has to put them in order; extra letters
 * arrive once the crossing itself is familiar. */
constexpr Level LEVELS[] = {
    {Lang::key("Two words"),   2, 3, 4, 0},
    {Lang::key("Three words"), 3, 3, 4, 0},
    {Lang::key("Four words"),  4, 3, 4, 0},
    {Lang::key("Extra tiles"), 4, 3, 5, 2},
    {Lang::key("Five words"),  5, 3, 5, 2},
    {Lang::key("Longer"),      5, 4, 6, 3},
    {Lang::key("Six words"),   6, 3, 6, 3},
    {Lang::key("Big puzzle"),  7, 3, 6, 4},
};
constexpr uint8_t LEVEL_COUNT = sizeof(LEVELS) / sizeof(LEVELS[0]);

inline const Level& levelOf(uint8_t level) {
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    return LEVELS[level - 1];
}

struct Entry {
    const char* word;      // capitals, MIN_LEN..MAX_LEN letters
    const char* clue;      // a short sentence ending in a full stop
};

/* Every word a puzzle may use, with the clue it is asked by. Things a young
 * player can name, clued the way a parent would ask about them. Each word
 * appears once; the host test holds that, the lengths and the full stops. */
constexpr Entry ENTRIES[] = {
    {"CAT", "A pet that says meow."},
    {"DOG", "A pet that barks."},
    {"SUN", "It shines in the day."},
    {"HAT", "You wear it on your head."},
    {"CUP", "You drink from it."},
    {"BUS", "A big car for many people."},
    {"BEE", "It makes honey."},
    {"OWL", "A bird that says hoo."},
    {"FOX", "A clever red animal."},
    {"PIG", "A pink farm animal."},
    {"HEN", "A bird that lays eggs."},
    {"COW", "A farm animal. It moos."},
    {"ANT", "A tiny insect."},
    {"BAT", "It flies at night."},
    {"CAR", "You ride in it on roads."},
    {"BOX", "You pack things in it."},
    {"JAM", "Fruit you spread on toast."},
    {"PEN", "You write with it."},
    {"MAP", "It shows you the way."},
    {"EGG", "A hen lays it."},
    {"ICE", "Frozen water."},
    {"KEY", "It opens a lock."},
    {"LEG", "You walk on it."},
    {"EAR", "You hear with it."},
    {"EYE", "You see with it."},
    {"SEA", "Big salty water."},
    {"SKY", "It is up above you."},
    {"TOY", "You play with it."},
    {"BED", "You sleep in it."},
    {"BUG", "A tiny crawly thing."},
    {"NUT", "A squirrel eats it."},
    {"MUD", "Wet, soft dirt."},
    {"WEB", "A spider makes it."},
    {"NET", "You catch fish in it."},
    {"RUG", "A small carpet."},
    {"FAN", "It blows cool air."},
    {"TEA", "A hot drink in a cup."},
    {"PIE", "A baked dish with a crust."},
    {"BUN", "A small round bread."},
    {"JET", "A very fast plane."},
    {"TUB", "You take a bath in it."},
    {"LIP", "Part of your mouth."},
    {"TOE", "Part of your foot."},
    {"SIX", "One more than five."},
    {"TEN", "Five plus five."},
    {"ZOO", "You see lions there."},
    {"VAN", "A small truck."},
    {"YES", "The opposite of no."},
    {"HOT", "The opposite of cold."},
    {"BIG", "The opposite of small."},
    {"WET", "The opposite of dry."},
    {"RUN", "Go very fast on foot."},
    {"SIT", "Do this on a chair."},
    {"NAP", "A short sleep."},
    {"DIG", "Use a spade to do this."},
    {"FROG", "It hops and says ribbit."},
    {"FISH", "It swims and has fins."},
    {"BEAR", "A big furry animal."},
    {"LION", "A big cat with a mane."},
    {"DUCK", "A bird that says quack."},
    {"GOAT", "A farm animal with horns."},
    {"MOON", "It shines at night."},
    {"STAR", "It twinkles in the sky."},
    {"TREE", "It has a trunk and leaves."},
    {"RAIN", "Water falling from clouds."},
    {"SNOW", "Cold and white. It falls."},
    {"LEAF", "A tree has many of these."},
    {"BOAT", "It floats on water."},
    {"KITE", "It flies on a string."},
    {"BALL", "You kick or throw it."},
    {"DRUM", "You bang it to make music."},
    {"BELL", "It rings ding dong."},
    {"CAKE", "You eat it on a birthday."},
    {"MILK", "A white drink from cows."},
    {"CORN", "Yellow. It grows on a cob."},
    {"SOCK", "It goes under a shoe."},
    {"COAT", "You wear it when cold."},
    {"DOOR", "You open it to go in."},
    {"LAMP", "It gives light in a room."},
    {"BOOK", "You read it."},
    {"NEST", "A bird's home."},
    {"FARM", "Cows and pigs live here."},
    {"HAND", "It has five fingers."},
    {"NOSE", "You smell with it."},
    {"SOUP", "A hot meal in a bowl."},
    {"BIRD", "It has wings and feathers."},
    {"CRAB", "It walks sideways."},
    {"WOLF", "A wild animal that howls."},
    {"DEER", "It has antlers."},
    {"SEAL", "It swims and barks."},
    {"SWAN", "A white bird on a lake."},
    {"ROCK", "A hard stone."},
    {"SAND", "You find it at the beach."},
    {"WIND", "Moving air."},
    {"BEAN", "A small seed you eat."},
    {"PEAR", "A sweet green fruit."},
    {"PLUM", "A small purple fruit."},
    {"CLAP", "Hit your hands together."},
    {"JUMP", "Go up in the air."},
    {"SWIM", "Move through water."},
    {"SING", "Use your voice for music."},
    {"READ", "Look at words in a book."},
    {"TAIL", "A dog wags it."},
    {"BONE", "A dog likes to chew it."},
    {"KING", "He wears a crown."},
    {"SHIP", "A very big boat."},
    {"FIRE", "It is hot and it burns."},
    {"GIFT", "A present."},
    {"WAVE", "Move your hand to say hi."},
    {"NINE", "One more than eight."},
    {"FOUR", "Two plus two."},
    {"FIVE", "Fingers on one hand."},
    {"APPLE", "A red or green fruit."},
    {"GRAPE", "A small fruit on a vine."},
    {"LEMON", "A sour yellow fruit."},
    {"TIGER", "A big cat with stripes."},
    {"ZEBRA", "A horse with stripes."},
    {"HORSE", "You can ride it."},
    {"MOUSE", "A tiny animal. It squeaks."},
    {"SNAKE", "It slithers and hisses."},
    {"CLOUD", "It floats in the sky."},
    {"RIVER", "Water that flows."},
    {"TRAIN", "It runs on tracks."},
    {"TRUCK", "It carries big loads."},
    {"PIANO", "You play it with keys."},
    {"CHAIR", "You sit on it."},
    {"TABLE", "You eat at it."},
    {"CLOCK", "It tells the time."},
    {"BREAD", "You make toast with it."},
    {"HONEY", "Bees make it."},
    {"WATER", "Fish swim in it."},
    {"BEACH", "Sand by the sea."},
    {"EARTH", "The planet we live on."},
    {"SHEEP", "It gives us wool."},
    {"SMILE", "A happy face does this."},
    {"HOUSE", "A home to live in."},
    {"PIZZA", "Round, with cheese on top."},
    {"SHELL", "A snail lives in one."},
    {"PLANT", "It grows in soil."},
    {"SEVEN", "One more than six."},
    {"THREE", "One more than two."},
    {"WHALE", "The biggest sea animal."},
    {"CAMEL", "It has a hump."},
    {"PANDA", "A black and white bear."},
    {"ROBOT", "A machine that can move."},
    {"QUEEN", "She wears a crown."},
    {"CANDY", "A sweet treat."},
    {"MONEY", "You buy things with it."},
    {"SLEEP", "You do it at night."},
    {"PUPPY", "A baby dog."},
    {"RABBIT", "It hops and has long ears."},
    {"TURTLE", "Slow, with a shell."},
    {"MONKEY", "It swings in trees."},
    {"PARROT", "A bird that can talk."},
    {"PENCIL", "You draw with it."},
    {"GARDEN", "Flowers grow here."},
    {"ORANGE", "A round juicy fruit."},
    {"CARROT", "Rabbits love to eat it."},
    {"BANANA", "A long yellow fruit."},
    {"CASTLE", "A king lives here."},
    {"ROCKET", "It flies into space."},
    {"PLANET", "Earth is one."},
    {"WINTER", "The coldest season."},
    {"SUMMER", "The hottest season."},
    {"KITTEN", "A baby cat."},
    {"SPIDER", "It has eight legs."},
    {"FLOWER", "A rose is one."},
    {"DOCTOR", "Helps you get well."},
    {"SCHOOL", "Where you learn."},
    {"BUTTER", "Spread it on bread."},
    {"CHEESE", "Mice like to eat it."},
    {"BUTTON", "It holds a shirt shut."},
    {"BASKET", "You carry things in it."},
    {"CIRCLE", "A round shape."},
    {"SQUARE", "It has four equal sides."},
    {"FINGER", "You have ten of them."},
    {"FOREST", "A place with many trees."},
};
constexpr uint16_t ENTRY_COUNT = sizeof(ENTRIES) / sizeof(ENTRIES[0]);

enum Dir : uint8_t { Across, Down };

struct Placed {
    uint16_t entry;        // index into ENTRIES
    uint8_t row, col;      // the first letter
    uint8_t dir;           // Across or Down
    uint8_t len;
    uint8_t rowAt(uint8_t k) const { return static_cast<uint8_t>(dir == Down ? row + k : row); }
    uint8_t colAt(uint8_t k) const { return static_cast<uint8_t>(dir == Across ? col + k : col); }
    const char* word() const { return ENTRIES[entry].word; }
    const char* clue() const { return ENTRIES[entry].clue; }
};

struct Puzzle {
    uint8_t level = 1;
    uint8_t rows = 0;
    uint8_t cols = 0;
    uint8_t count = 0;
    char grid[MAX_ROWS][MAX_COLS] = {};   // '\0' where no word runs
    Placed words[MAX_WORDS] = {};
};

/* xorshift32: small, and the same on every platform. */
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed != 0 ? seed : 0x9E3779B9u) {}
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    uint32_t below(uint32_t n) { return n == 0 ? 0 : next() % n; }
};

namespace detail {

/* A scratch board big enough that the first word, laid across its middle,
 * leaves room for anything to cross it in any direction. The finished
 * puzzle is cut out of it. */
constexpr uint8_t S = 17;

struct Board {
    char cell[S][S] = {};
    uint8_t dirs[S][S] = {};    // bit 0: a word runs across here; bit 1: down
    uint8_t minR = S, maxR = 0, minC = S, maxC = 0;
};

inline bool empty(const Board& b, int r, int c) {
    return r < 0 || c < 0 || r >= S || c >= S || b.cell[r][c] == '\0';
}

/* Can `w` go here? Every square it covers is free or already holds its
 * letter in a word running the other way; it crosses at least one word;
 * nothing touches its two ends; and no new letter sits beside another,
 * which would make a run of letters that is not a word. */
inline bool fits(const Board& b, const char* w, uint8_t len, int r0, int c0, uint8_t dir,
                 uint8_t& crossings) {
    const int dr = dir == Down ? 1 : 0;
    const int dc = dir == Across ? 1 : 0;
    if (r0 < 0 || c0 < 0 || r0 + dr * (len - 1) >= S || c0 + dc * (len - 1) >= S) return false;
    if (!empty(b, r0 - dr, c0 - dc) || !empty(b, r0 + dr * len, c0 + dc * len)) return false;
    crossings = 0;
    for (uint8_t k = 0; k < len; ++k) {
        const int r = r0 + dr * k, c = c0 + dc * k;
        const char there = b.cell[r][c];
        if (there != '\0') {
            if (there != w[k] || (b.dirs[r][c] & (1u << dir)) != 0) return false;
            ++crossings;
        } else if (!empty(b, r + dc, c + dr) || !empty(b, r - dc, c - dr)) {
            return false;
        }
    }
    return crossings > 0;
}

inline void put(Board& b, const char* w, uint8_t len, int r0, int c0, uint8_t dir) {
    const int dr = dir == Down ? 1 : 0;
    const int dc = dir == Across ? 1 : 0;
    for (uint8_t k = 0; k < len; ++k) {
        const int r = r0 + dr * k, c = c0 + dc * k;
        b.cell[r][c] = w[k];
        b.dirs[r][c] = static_cast<uint8_t>(b.dirs[r][c] | (1u << dir));
        if (r < b.minR) b.minR = static_cast<uint8_t>(r);
        if (r > b.maxR) b.maxR = static_cast<uint8_t>(r);
        if (c < b.minC) b.minC = static_cast<uint8_t>(c);
        if (c > b.maxC) b.maxC = static_cast<uint8_t>(c);
    }
}

/* Would the puzzle still fit the screen's grid with this word added? */
inline bool withinBounds(const Board& b, uint8_t len, int r0, int c0, uint8_t dir) {
    const int r1 = r0 + (dir == Down ? len - 1 : 0);
    const int c1 = c0 + (dir == Across ? len - 1 : 0);
    const int minR = r0 < b.minR ? r0 : b.minR, maxR = r1 > b.maxR ? r1 : b.maxR;
    const int minC = c0 < b.minC ? c0 : b.minC, maxC = c1 > b.maxC ? c1 : b.maxC;
    return maxR - minR < MAX_ROWS && maxC - minC < MAX_COLS;
}

struct Spot {
    int8_t r, c;
    uint8_t dir;
};
constexpr uint8_t MAX_SPOTS = 96;

/* Every place `w` could go crossing a letter already down and still fit the
 * screen. A spot crossing two words is found once from each of them, so a
 * random pick favours them and the puzzles knit together rather than trail
 * off. */
inline uint8_t findSpots(const Board& b, const char* w, uint8_t len, Spot* spots) {
    uint8_t count = 0;
    for (int r = b.minR; r <= b.maxR; ++r) {
        for (int c = b.minC; c <= b.maxC; ++c) {
            if (b.cell[r][c] == '\0') continue;
            for (uint8_t k = 0; k < len; ++k) {
                if (w[k] != b.cell[r][c]) continue;
                for (uint8_t dir = Across; dir <= Down; ++dir) {
                    const int sr = dir == Down ? r - k : r;
                    const int sc = dir == Across ? c - k : c;
                    uint8_t crossings = 0;
                    if (!fits(b, w, len, sr, sc, dir, crossings)) continue;
                    if (!withinBounds(b, len, sr, sc, dir)) continue;
                    if (count < MAX_SPOTS) {
                        spots[count++] = Spot{static_cast<int8_t>(sr), static_cast<int8_t>(sc), dir};
                    }
                }
            }
        }
    }
    return count;
}

}  // namespace detail

/* Builds a puzzle for `level` from `seed`. False only if every attempt
 * failed, which the host test shows does not happen; the game deals another
 * seed if it ever did. */
inline bool make(uint8_t level, uint32_t seed, Puzzle& out) {
    using namespace detail;
    const Level& L = levelOf(level);
    Rng rng(seed);
    /* A word of the level's lengths that is not yet in the puzzle. */
    const auto draw = [&](const uint16_t* used, uint8_t n) -> int32_t {
        for (uint16_t tries = 0; tries < 2000; ++tries) {
            const uint16_t e = static_cast<uint16_t>(rng.below(ENTRY_COUNT));
            const size_t len = strlen(ENTRIES[e].word);
            if (len < L.minLen || len > L.maxLen) continue;
            bool fresh = true;
            for (uint8_t i = 0; i < n && fresh; ++i) fresh = used[i] != e;
            if (fresh) return e;
        }
        return -1;
    };
    for (uint8_t attempt = 0; attempt < 40; ++attempt) {
        /* The first word is laid down across or down the middle; each word
         * after it must cross something already there, and a word that
         * cannot is put back for another -- up to WORD_TRIES of them -- so a
         * puzzle is built a word at a time rather than all or nothing. */
        constexpr uint8_t WORD_TRIES = 40;
        uint16_t chosen[MAX_WORDS];
        const int32_t e0 = draw(chosen, 0);
        if (e0 < 0) continue;
        chosen[0] = static_cast<uint16_t>(e0);
        const uint8_t n = L.words;

        Board b;
        Placed placed[MAX_WORDS];
        const char* first = ENTRIES[chosen[0]].word;
        const uint8_t firstLen = static_cast<uint8_t>(strlen(first));
        const uint8_t firstDir = rng.below(2) == 0 ? Across : Down;
        const int mid = S / 2, start = (S - firstLen) / 2;
        const int r0 = firstDir == Across ? mid : start;
        const int c0 = firstDir == Across ? start : mid;
        put(b, first, firstLen, r0, c0, firstDir);
        placed[0] = Placed{chosen[0], static_cast<uint8_t>(r0), static_cast<uint8_t>(c0), firstDir,
                           firstLen};

        bool ok = true;
        for (uint8_t i = 1; i < n && ok; ++i) {
            Spot spots[MAX_SPOTS];
            uint8_t count = 0;
            const char* w = nullptr;
            uint8_t len = 0;
            for (uint8_t t = 0; t < WORD_TRIES && count == 0; ++t) {
                const int32_t e = draw(chosen, i);
                if (e < 0) break;
                chosen[i] = static_cast<uint16_t>(e);
                w = ENTRIES[e].word;
                len = static_cast<uint8_t>(strlen(w));
                count = findSpots(b, w, len, spots);
            }
            if (count == 0) {
                ok = false;
                break;
            }
            const Spot s = spots[rng.below(count)];
            put(b, w, len, s.r, s.c, s.dir);
            placed[i] = Placed{chosen[i], static_cast<uint8_t>(s.r), static_cast<uint8_t>(s.c), s.dir, len};
        }
        if (!ok) continue;

        /* Cut the puzzle out of the scratch board. */
        Puzzle p;
        p.level = level < 1 ? 1 : level > LEVEL_COUNT ? LEVEL_COUNT : level;
        p.rows = static_cast<uint8_t>(b.maxR - b.minR + 1);
        p.cols = static_cast<uint8_t>(b.maxC - b.minC + 1);
        p.count = n;
        for (uint8_t r = 0; r < p.rows; ++r) {
            for (uint8_t c = 0; c < p.cols; ++c) p.grid[r][c] = b.cell[b.minR + r][b.minC + c];
        }
        for (uint8_t i = 0; i < n; ++i) {
            p.words[i] = placed[i];
            p.words[i].row = static_cast<uint8_t>(placed[i].row - b.minR);
            p.words[i].col = static_cast<uint8_t>(placed[i].col - b.minC);
        }
        /* Clues are read top to bottom, left to right, Across before Down,
         * the way a printed crossword numbers them. */
        for (uint8_t i = 1; i < n; ++i) {
            const Placed w = p.words[i];
            uint8_t j = i;
            while (j > 0) {
                const Placed& q = p.words[j - 1];
                const bool after = q.dir > w.dir ||
                                   (q.dir == w.dir && (q.row > w.row || (q.row == w.row && q.col > w.col)));
                if (!after) break;
                p.words[j] = p.words[j - 1];
                --j;
            }
            p.words[j] = w;
        }
        out = p;
        return true;
    }
    return false;
}

/* Does word `w` cover this square? Its letter index there, or -1. */
inline int8_t letterAt(const Placed& w, uint8_t r, uint8_t c) {
    for (uint8_t k = 0; k < w.len; ++k) {
        if (w.rowAt(k) == r && w.colAt(k) == c) return static_cast<int8_t>(k);
    }
    return -1;
}

/* The tiles for one word: the letters of the squares still to fill, in
 * order, then `extras` more from letters common in these words, all
 * shuffled. Returns how many; `out` has room for MAX_TILES. */
inline uint8_t makeTiles(const char* needed, uint8_t neededCount, uint8_t extras, uint32_t seed,
                         char* out) {
    constexpr const char* COMMON = "AEIOUSTRNLDMPBCGHK";
    Rng rng(seed);
    uint8_t n = 0;
    for (uint8_t i = 0; i < neededCount && n < MAX_TILES; ++i) out[n++] = needed[i];
    for (uint8_t i = 0; i < extras && n < MAX_TILES; ++i) {
        out[n++] = COMMON[rng.below(static_cast<uint32_t>(strlen(COMMON)))];
    }
    for (uint8_t i = n; i > 1; --i) {
        const uint8_t j = static_cast<uint8_t>(rng.below(i));
        const char t = out[i - 1];
        out[i - 1] = out[j];
        out[j] = t;
    }
    return n;
}

}  // namespace Crossword
