// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Two ways of never giving the console its turn back without calling it.
 * Until its fifth frame the app behaves. Then it loops calling a function
 * of its own, which the console stops (m3_Yield); built with
 * -DSPINNER_CALLS_NOTHING it loops calling nothing at all, which only the
 * platform can end. build.sh beside it builds the first. */

#include "../braino.h"

static int32_t frames;
static volatile int32_t sink;

__attribute__((noinline)) static void own(int32_t v) { sink += v; }

BRAINO_EXPORT("init") void init(void) {}

BRAINO_EXPORT("frame") void frame(int32_t now) {
    (void)now;
    if (++frames < 5) return;
#ifdef SPINNER_CALLS_NOTHING
    for (;;) { sink++; }
#endif
    for (;;) { own(frames); }
}
