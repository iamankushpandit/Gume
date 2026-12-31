// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The games wasm/rv/check.py plays: one source, each game a TEST_ of its own.
 * A game says how it went in one line of the log. */
#include "braino.h"

#define MAGENTA 0xF81F
#define GREEN 0x07E0

static int32_t frames;
static void say(const char* s) { int32_t n = 0; while (s[n]) ++n; braino_log(s, n); }
static void paint(uint16_t c) { braino_fill_rect(0, 0, braino_screen_w(), braino_screen_h(), c); }

#if defined(TEST_SUMS)
/* What a compiler makes of ordinary C: numbers of every size, memory that
 * starts with a value and memory that starts at zero, tables, fixed data
 * given to the console, and what is linked in with every game. */
static int32_t begins = 41, zero[300];
static int64_t large = -1234567890123456789ll;
static const char* const WORDS[] = {"rows", "sums", "all well"};
static const uint8_t WIDE[3000] = {[0] = 1, [2999] = 77};
static const uint16_t DOTS[64] = {[0 ... 63] = GREEN};
static volatile float half = 0.5f;
static volatile int32_t seven = 7;
struct pair { int32_t a[20]; };
static struct pair copy(struct pair p) { p.a[19] += seven; return p; }
static const char* wrong(void) {
    if (++begins != 42) return "first values";
    for (int i = 0; i < 300; ++i) if (zero[i]) return "zeros";
    if (large / (seven * 1000000007ll) != -176366840 || large % seven != -5) return "64-bit division";
    if ((uint64_t)large / 1000u != 17212176183586094ull) return "64-bit division, unsigned";
    if ((int32_t)(half * 9.0f) != 4 || half * 2.0f != 1.0f || (int32_t)(-half * 5.0f) != -2) return "floats";
    if (WIDE[0] != 1 || WIDE[1] || WIDE[2999] != 77) return "fixed data";
    struct pair p = {{0}};
    p.a[19] = 5;
    p = copy(p);
    if (p.a[19] != 12 || p.a[0]) return "copies";
    if (-7 / 2 != -3 || seven / -2 != -3 || seven % -4 != 3) return "division";
    return WORDS[2];
}
BRAINO_EXPORT("init") void init(void) { say(wrong()); }
BRAINO_EXPORT("frame") void frame(int32_t now) {
    (void)now;
    if (frames++) return;
    paint(MAGENTA);
    braino_blit(0, 0, 8, 8, DOTS);
}

#elif defined(TEST_KEEPS)
/* Its picture once, again when it is told, in another colour; and what it saves. */
static uint16_t colour = MAGENTA;
BRAINO_EXPORT("init") void init(void) {
    int32_t kept = 0;
    braino_store_load(0, &kept, 4);
    say(kept == 0x1234 ? "found what it kept" : "nothing kept");
    kept = 0x1234;
    braino_store_save(0, &kept, 4);
}
BRAINO_EXPORT("frame") void frame(int32_t now) { (void)now; if (!frames++) paint(colour); }
BRAINO_EXPORT("redraw") void redraw(void) { colour = GREEN; frames = 0; }

#elif defined(TEST_SHOWS)
/* Picture 1 is there, 2 is not, 3 is damaged; then shapes. */
static char line[] = "answers 0 0 0";
static char digit(int32_t v) { return (char)(v < 0 ? 'a' - 1 - v : '0' + v); }
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) {
    static const braino_shape TWO[] = {{10, 110, 40, 40, GREEN, 0}, {90, 130, 20, 0, GREEN, BRAINO_SHAPE_DISC}};
    (void)now;
    if (frames++) return;
    paint(MAGENTA);
    line[8] = digit(braino_picture(1, 10, 10, 32, 24, 0));
    line[10] = digit(braino_picture(2, 60, 10, 100, 80, 0));
    line[12] = digit(braino_picture(3, 200, 10, 100, 80, 0));
    braino_fill_shapes(TWO, 2);
    say(line);
}

#elif defined(TEST_LARGE)
/* Larger than what is kept of it in memory, and reads all of it every frame. */
static const volatile uint8_t ALL[200000] = {[0] = 1, [199999] = 1};
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) {
    int32_t sum = 0;
    (void)now;
    for (int32_t i = 0; i < 200000; i += 256) sum += ALL[i];
    sum += ALL[199999];
    if (!frames++) say(sum == 2 ? "read it all" : "read it wrong");
}

#elif defined(TEST_TWICE)
/* wasm/sandbox/two_folders.py's: something to save in every frame. */
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) {
    (void)now;
    braino_score_best(7, 0);
    braino_store_save(0, "sixteen bytes ..", 16);
}

#elif defined(TEST_NEVER)
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) { (void)now; for (volatile int32_t i = 0;; ++i) {} }

#elif defined(TEST_DEEP)
/* Calls itself for ever: its stack runs out of its memory. */
static int32_t deeper(volatile int32_t* p) { volatile int32_t here[8]; here[0] = *p + 1; return deeper(here) + here[0]; }
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) { say(deeper(&now) ? "a" : "b"); }

#elif defined(TEST_OUTSIDE)
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) { *(volatile int32_t*)0x3FFB0000 = now; }

#elif defined(TEST_POINTER)
/* Asks the console to write where the game itself may not: its own program. */
static const int32_t FIXED[4] = {1, 2, 3, 4};
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) { (void)now; braino_store_load(0, (void*)FIXED, 16); }

#elif defined(TEST_CALLS)
BRAINO_EXPORT("init") void init(void) {}
BRAINO_EXPORT("frame") void frame(int32_t now) {
    (void)now;
    __asm__ volatile("li a7, 4000\n ecall" ::: "a0", "a7");
}
#endif
