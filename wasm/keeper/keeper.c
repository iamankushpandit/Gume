// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Braino card games: an app that keeps things, for testing where they go.
 *
 * Not a game. Every visit it reads a count from its first slot, adds one,
 * writes it back, offers the count as its best score, and says on the
 * console's log what it found -- so a test can open it twice and see that
 * the second visit read what the first wrote, and where the files are.
 *
 *   keeper: visit 2, best was 1
 *
 * Build: wasm/keeper/build.sh (clang, wasm32, no libc).
 */
#include "../braino.h"

static void put(char* out, int* at, const char* s) {
    while (*s) out[(*at)++] = *s++;
}

static void putNumber(char* out, int* at, int32_t v) {
    char digits[12];
    int n = 0;
    if (v <= 0) digits[n++] = '0';
    while (v > 0) {
        digits[n++] = (char)('0' + v % 10);
        v /= 10;
    }
    while (n > 0) out[(*at)++] = digits[--n];
}

BRAINO_EXPORT("init") void init(void) {
    int32_t visits = 0;
    braino_store_load(0, &visits, sizeof(visits));
    const int32_t was = braino_score_get();
    ++visits;
    braino_store_save(0, &visits, sizeof(visits));
    braino_score_best(visits, 0);

    char line[64];
    int at = 0;
    put(line, &at, "keeper: visit ");
    putNumber(line, &at, visits);
    put(line, &at, ", best was ");
    putNumber(line, &at, was);
    braino_log(line, at);
}

BRAINO_EXPORT("frame") void frame(int32_t now) {
    (void)now;
}
