// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Braino card games: an app that never gives the console its turn back, for
 * testing the app's watchdog.
 *
 * Not a game. Its third frame draws in a loop that does not end. The
 * console should stop it within a moment of three seconds and say so, and
 * stay up.
 *
 * Build: wasm/runaway/build.sh (clang, wasm32, no libc).
 */
#include "../braino.h"

static int32_t frames;

BRAINO_EXPORT("init") void init(void) {}

BRAINO_EXPORT("frame") void frame(int32_t now) {
    (void)now;
    if (++frames < 3) return;
    for (;;) {
        braino_fill_rect(0, 0, 8, 8, frames & 0xFFFF);
        ++frames;
    }
}
