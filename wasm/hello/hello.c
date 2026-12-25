// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A game from a card, as short as one gets: a square that changes colour
 * each time it is pressed. The website's page about card games shows this
 * file, from the #include down. It has no game.txt, so CI compiles it and no
 * release ships it; wasm/tapsquare/ is a whole game. */

#include "../braino.h"

static const uint16_t COLOURS[] = {0xFD20, 0x2E8B, 0x3D9F, 0xF9A6};
static int32_t x, y, side;        /* the square */
static int32_t colour, was_down, drawn;

/* Once, before the screen is ready: work things out, draw nothing. */
BRAINO_EXPORT("init") void init(void) {
    int32_t w = braino_screen_w(), h = braino_screen_h();
    side = h / 2;
    x = (w - side) / 2;
    y = (h - side) / 2;
}

/* Every frame. `now` is the time in milliseconds. */
BRAINO_EXPORT("frame") void frame(int32_t now) {
    braino_touch t;
    int32_t down = braino_touch_read(&t);
    (void)now;
    if (down && !was_down && t.x >= x && t.x < x + side && t.y >= y && t.y < y + side) {
        colour = (colour + 1) % 4;
        drawn = 0;
        braino_sound(BRAINO_COIN);
    }
    was_down = down;
    if (!drawn) {                 /* the first frame, and after a press */
        braino_button(x, y, side, side, COLOURS[colour], 0xFFFF);
        drawn = 1;
    }
}
