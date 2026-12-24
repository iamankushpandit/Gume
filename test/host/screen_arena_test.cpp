// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of engine/ScreenArena.h: the block of static RAM the system
// screens are built in while they are open, and only then. ScreenArena.h is
// pure C++ with no Arduino in it, and this file is what proves that still
// holds, since it will not compile otherwise.
//
// It is run by CI (tools/run_host_tests.py), not by pio test (the folder name does not
// start with test_). Build and run it with any host C++17 compiler:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -I src test/host/screen_arena_test.cpp -o screen_arena_test && ./screen_arena_test
//
// What it checks: a screen opened is constructed fresh, with none of the last
// visit's state; opening another destroys the one that was there, exactly
// once; close() destroys it and leaves the arena empty, and a second close()
// does nothing; holds() knows the screen that lives there and nothing else;
// every screen is built at an address aligned for it; the arena's own
// destructor closes what it holds. The six real system screens are held to
// the arena's size and alignment by open<T>()'s static_asserts, in the
// firmware's own build; walking every screen of the PC build
// (tools/walk_test.py) opens and leaves each of them through the runtime.
#include "engine/ScreenArena.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, ...)                                                  \
    do {                                                                  \
        ++checks;                                                         \
        if (!(cond)) {                                                    \
            ++failures;                                                   \
            std::printf("FAIL %s:%d: ", __FILE__, __LINE__);              \
            std::printf(__VA_ARGS__);                                     \
            std::printf("\n");                                            \
        }                                                                 \
    } while (0)

namespace {

int alive = 0;          // screens constructed and not yet destroyed
int built = 0;          // constructions, all told
int destroyed = 0;      // destructions, all told

struct Screen {
    Screen() { ++alive; ++built; }
    virtual ~Screen() { --alive; ++destroyed; }
    virtual int kind() const = 0;
};

struct Small : Screen {
    int visits = 0;     // a visit's state: must start at 0 every time
    int kind() const override { return 1; }
};

struct Big : Screen {
    char rows[200] = {};
    int tab = 0;
    int kind() const override { return 2; }
};

struct alignas(16) Aligned : Screen {
    double values[3] = {1.0, 2.0, 3.0};
    int kind() const override { return 3; }
};

constexpr size_t biggest() {
    return sizeof(Big) > sizeof(Aligned) ? sizeof(Big) : sizeof(Aligned);
}
using Arena = ScreenArena<Screen, biggest(), 16>;

void resetCounts() {
    alive = 0;
    built = 0;
    destroyed = 0;
}

void testFreshEveryVisit() {
    resetCounts();
    Arena arena;
    CHECK(arena.empty(), "a new arena holds nothing");
    Small& first = arena.open<Small>();
    first.visits = 7;
    CHECK(alive == 1 && built == 1, "one screen built, got alive=%d built=%d", alive, built);
    arena.close();
    CHECK(arena.empty() && alive == 0 && destroyed == 1, "close() destroys it once");
    Small& again = arena.open<Small>();
    CHECK(again.visits == 0, "the next visit starts at 0, got %d", again.visits);
    CHECK(alive == 1 && built == 2, "built again");
    arena.close();
}

void testOpenReplaces() {
    resetCounts();
    Arena arena;
    Big& big = arena.open<Big>();
    std::memset(big.rows, 'x', sizeof(big.rows));
    big.tab = 3;
    Small& small = arena.open<Small>();      // without a close in between
    CHECK(alive == 1, "the big screen went when the small one came, alive=%d", alive);
    CHECK(destroyed == 1 && built == 2, "one destroyed, two built");
    CHECK(small.kind() == 1 && arena.holds(&small), "the arena holds the small one");
    Big& back = arena.open<Big>();
    CHECK(back.tab == 0 && back.rows[0] == 0, "nothing of the last Big survives");
    arena.close();
    CHECK(alive == 0, "all gone, alive=%d", alive);
}

void testCloseTwice() {
    resetCounts();
    Arena arena;
    arena.open<Small>();
    arena.close();
    arena.close();
    CHECK(destroyed == 1, "a second close() destroys nothing, destroyed=%d", destroyed);
    CHECK(arena.empty(), "still empty");
}

void testHolds() {
    resetCounts();
    Arena arena;
    Small outside;
    CHECK(!arena.holds(nullptr), "nothing is not held");
    CHECK(!arena.holds(&outside), "an empty arena holds no screen");
    Screen& in = arena.open<Small>();
    CHECK(arena.holds(&in), "the open screen is held");
    CHECK(!arena.holds(&outside), "a screen elsewhere is not");
    arena.close();
    CHECK(!arena.holds(&in), "a closed screen is no longer held");
}

void testAlignment() {
    resetCounts();
    Arena arena;
    Aligned& a = arena.open<Aligned>();
    const uintptr_t at = reinterpret_cast<uintptr_t>(&a);
    CHECK(at % alignof(Aligned) == 0, "built at an address aligned to %zu", alignof(Aligned));
    CHECK(a.values[2] == 3.0, "its members are initialised");
    Big& b = arena.open<Big>();
    CHECK(reinterpret_cast<uintptr_t>(&b) % alignof(Big) == 0, "Big aligned too");
    CHECK(Arena::capacity() >= sizeof(Big) && Arena::capacity() >= sizeof(Aligned),
          "the arena fits both");
    arena.close();
}

void testArenaDestructorCloses() {
    resetCounts();
    {
        Arena arena;
        arena.open<Big>();
        CHECK(alive == 1, "open");
    }
    CHECK(alive == 0 && destroyed == 1, "the arena's destructor closed it");
}

void testManyVisits() {
    resetCounts();
    Arena arena;
    for (int i = 0; i < 1000; ++i) {
        switch (i % 3) {
            case 0: arena.open<Small>(); break;
            case 1: arena.open<Big>(); break;
            default: arena.open<Aligned>(); break;
        }
        if (i % 7 == 0) arena.close();
        CHECK(alive <= 1, "never more than one screen alive, %d at visit %d", alive, i);
    }
    arena.close();
    CHECK(alive == 0 && built == destroyed, "every screen built was destroyed (%d, %d)",
          built, destroyed);
}

}  // namespace

/* A screen with a user-written constructor and a member it does not set:
 * as a static it started at 0, and in the arena it must too, whatever the
 * screen before it left in those bytes. */
struct Bare : Screen {
    Bare() {}
    int left;           // deliberately no initialiser
    int kind() const override { return 4; }
};

void testZeroedLikeAStatic() {
    resetCounts();
    Arena arena;
    Big& big = arena.open<Big>();
    std::memset(big.rows, 0x5A, sizeof(big.rows));
    big.tab = -1;
    Bare& bare = arena.open<Bare>();
    int left = -1;      // read as bytes: the member was never written
    std::memcpy(&left, &bare.left, sizeof(left));
    CHECK(left == 0, "a member with no initialiser starts at 0, got %d", left);
    arena.close();
}

void testUseKeepsTheSameScreen() {
    resetCounts();
    Arena arena;
    Small& first = arena.use<Small>();
    first.visits = 4;
    Small& again = arena.use<Small>();
    CHECK(&again == &first && again.visits == 4, "use<T>() returns the T it holds, as left");
    CHECK(built == 1, "and builds nothing, got built=%d", built);
    Big& other = arena.use<Big>();
    CHECK(arena.holds(&other) && other.tab == 0, "use<U>() builds U in its place");
    CHECK(destroyed == 1 && alive == 1, "destroying the T it replaced");
    Small& back = arena.use<Small>();
    CHECK(back.visits == 0, "a T built again starts afresh, got %d", back.visits);
    arena.close();
    CHECK(alive == 0, "nothing left alive");
}

int main() {
    testZeroedLikeAStatic();
    testUseKeepsTheSameScreen();
    testFreshEveryVisit();
    testOpenReplaces();
    testCloseTwice();
    testHolds();
    testAlignment();
    testArenaDestructorCloses();
    testManyVisits();
    if (failures) {
        std::printf("%d of %d checks FAILED\n", failures, checks);
        return 1;
    }
    std::printf("screen_arena_test: %d checks passed\n", checks);
    return 0;
}
