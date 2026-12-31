// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A console for the engine's tests: braino.h's calls over an array of pixels.
 * It is compiled with wasm/engine/ into one library for the computer the test
 * runs on, and rig.py turns its handle. It checks what the console would let
 * pass: a drawing call outside the area is counted, not hidden. */
#include "../../../wasm/engine/engine.h"

#include <string.h>

#define MOST_W 1280
#define MOST_H 800

_Alignas(16) uint8_t __heap_base[65536];
uint16_t rig_pixels[MOST_W * MOST_H];
int32_t rig_w = 320, rig_h = 208;
int32_t rig_outside, rig_home, rig_best, rig_calls;
uint32_t rig_seed = 1;

typedef struct { int32_t x, y, w, h, fill; } rig_button;
typedef struct { int32_t x, y, len; char s[64]; int32_t bg; } rig_text;
rig_button rig_buttons[256];
rig_text rig_texts[512];
int32_t rig_button_count, rig_text_count;
int32_t rig_sounds[256], rig_sound_count;

static braino_touch finger;

void rig_finger(int32_t down, int32_t x, int32_t y) {
    finger.down = down;
    finger.x = x;
    finger.y = y;
}

int32_t braino_screen_w(void) { return rig_w; }
int32_t braino_screen_h(void) { return rig_h; }
int32_t braino_millis(void) { return 0; }

void braino_fill_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t colour) {
    int32_t i, j;
    ++rig_calls;
    if (w <= 0 || h <= 0) return;
    if (w == rig_w && h == rig_h) rig_button_count = rig_text_count = 0;
    /* What comes in from a side hangs over it, and the console cuts it there. Over
     * the top and the foot are other things of the game's, so there it is its own
     * to cut. */
    if (x < -rig_w || y < 0 || x + w > 2 * rig_w || y + h > rig_h) ++rig_outside;
    for (j = y < 0 ? 0 : y; j < y + h && j < rig_h; ++j)
        for (i = x < 0 ? 0 : x; i < x + w && i < rig_w; ++i) rig_pixels[j * rig_w + i] = (uint16_t)colour;
}

void braino_fill_rects(const braino_rect* r, int32_t count) {
    for (; count > 0; --count, ++r) braino_fill_rect(r->x, r->y, r->w, r->h, r->colour);
}

void braino_button(int32_t x, int32_t y, int32_t w, int32_t h, int32_t fill, int32_t edge) {
    rig_button b = {x, y, w, h, fill};
    braino_fill_rect(x, y, w, h, edge);
    braino_fill_rect(x + 1, y + 1, w - 2, h - 2, fill);
    int32_t i = 0;
    while (i < rig_button_count && (rig_buttons[i].x != x || rig_buttons[i].y != y)) ++i;
    if (i < 256) rig_buttons[i] = b;
    if (i == rig_button_count && i < 256) ++rig_button_count;
}

void braino_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t colour) {
    int32_t n = 0, most = 256;
    for (; n <= most; ++n) {
        braino_fill_rect(x0 + (x1 - x0) * n / most, y0 + (y1 - y0) * n / most, 1, 1, colour);
    }
}

void braino_fill_circle(int32_t x, int32_t y, int32_t r, int32_t colour) {
    int32_t i, j;
    ++rig_calls;
    if (x - r < 0 || y - r < 0 || x + r >= rig_w || y + r >= rig_h) ++rig_outside;
    for (j = -r; j <= r; ++j)
        for (i = -r; i <= r; ++i)
            if (i * i + j * j <= r * r + r / 2 && x + i >= 0 && y + j >= 0 && x + i < rig_w && y + j < rig_h)
                rig_pixels[(y + j) * rig_w + x + i] = (uint16_t)colour;
}

/* Words are kept and not drawn: what is tested is what they say, and where. The
 * two lists are what is on the screen now: a full clear empties them. */
void braino_text(int32_t x, int32_t y, const char* s, int32_t len, int32_t font, int32_t fg, int32_t bg) {
    (void)font;
    (void)fg;
    if (s[0] < 0x20 || s[0] > 0x7E) ++rig_outside;
    ++rig_calls;
    if (x < 0 || y < 0 || y + 16 > rig_h) ++rig_outside;
    int32_t i = 0;
    while (i < rig_text_count && (rig_texts[i].x != x || rig_texts[i].y != y)) ++i;
    if (len > 63 || i >= 512) {
        ++rig_outside;
        return;
    }
    if (i == rig_text_count) ++rig_text_count;
    rig_text* t = &rig_texts[i];
    t->x = x;
    t->y = y;
    t->len = len;
    t->bg = bg;
    memcpy(t->s, s, (size_t)len);
    t->s[len] = 0;
}

int32_t braino_touch_read(braino_touch* out) {
    *out = finger;
    return finger.down;
}

int32_t braino_random(int32_t below) {
    rig_seed = rig_seed * 1664525u + 1013904223u;
    return below < 2 ? 0 : (int32_t)((rig_seed >> 8) % (uint32_t)below);
}

void braino_sound(int32_t cue) {
    if (rig_sound_count < 256) rig_sounds[rig_sound_count++] = cue;
}
void braino_go_home(void) { rig_home = 1; }
int32_t braino_score_get(void) { return rig_best; }
int32_t braino_score_best(int32_t v, int32_t lower) {
    (void)lower;
    if (v <= rig_best) return 0;
    rig_best = v;
    return 1;
}

/* How many pixels of a colour there are in a box; `out` gets the box round
 * them and the last one, which is the lowest. */
int32_t rig_find(int32_t colour, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t* out) {
    int32_t x, y, n = 0;
    out[0] = x1;
    out[1] = y1;
    out[2] = out[3] = -1;
    for (y = y0; y < y1; ++y) {
        for (x = x0; x < x1; ++x) {
            if (rig_pixels[y * rig_w + x] != colour) continue;
            ++n;
            if (x < out[0]) out[0] = x;
            if (y < out[1]) out[1] = y;
            if (x > out[2]) out[2] = x;
            out[3] = y;
            out[4] = x;
            out[5] = y;
        }
    }
    return n;
}
