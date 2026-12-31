// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A beat: a row of steps with a light going along it, and a pad to press when
 * the light is on a full one. The first time round is only to be listened to,
 * and no beat counts as missed before the first press.
 * A press is judged against the nearest step, half a step either way. */
#include "engine.h"

static const bge_beat* beat;
static bge_box row, pad;
static int32_t step, into, long_ms;    /* the light, how far into its step, and how long one is */
static int32_t listening, answered;    /* answered: this step has had its press */
static int32_t rounds, begun;
static int32_t early;                  /* the press for the next step came before it */

static int32_t full(int32_t i) { return beat->hit[i >> 3] >> (i & 7) & 1; }

static void draw_step(int32_t i, int32_t lit) {
    bge_box b;
    bge_cell(&b, &row, i, beat->steps, beat->steps > 16 ? 16 : beat->steps, 2);
    if (b.h > b.w * 2) b.h = b.w * 2;
    bge_fill(&b, lit ? bge.ink : full(i) ? bge.accent : bge.soft);
}

/* The pad is pressed anywhere, and drawn smaller than a quarter of the screen:
 * the console takes anything larger for a ground, and no arrow stops on it. */
static void draw_pad(void) {
    int32_t w = bge.w * bge.h / 5 / pad.h;
    if (w > pad.w) w = pad.w;
    braino_button(pad.x + (pad.w - w) / 2, pad.y, w, pad.h, listening ? bge.soft : bge.accent, bge.ink);
    if (!listening) braino_fill_circle(pad.x + pad.w / 2, pad.y + pad.h / 2, pad.h / 5, bge_on(bge.accent));
}

static void draw(void) {
    int32_t i;
    for (i = 0; i < beat->steps; ++i) draw_step(i, i == step);
    draw_pad();
}

/* Speed 2 is the tempo as it is written. Each time round is a little quicker,
 * if it is to be, until it is half as quick again. */
static void set_pace(void) {
    long_ms = 300000 / (beat->tempo * (8 + bge.speed));
    long_ms = long_ms * 20 / (20 + (beat->quicken ? rounds : 0));
}

static void enter(void) {
    beat = bge_find(BGE_S_PART + BGE_P_BEAT);
    row = pad = bge.field;
    row.x = pad.x = 8;
    row.w = pad.w = bge.w - 16;
    row.y += 10;
    row.h = bge.field.h / 3 - 10;
    pad.y += bge.field.h / 3 + 6;
    pad.h = bge.field.h * 2 / 3 - 14;
    step = into = early = rounds = begun = 0;
    answered = 1;
    listening = !bge.preview;
    set_pace();
}

/* The step is over: a full one with no press was missed. */
static void next_step(void) {
    if (begun && full(step) && !answered) bge_bad(BGE_GO_ON);
    draw_step(step, 0);
    into -= long_ms;
    answered = early;
    early = 0;
    if (++step == beat->steps) {
        step = 0;
        if (rounds < 10 && !listening) ++rounds;
        set_pace();
        if (listening) {
            listening = 0;
            draw_pad();
        }
    }
    draw_step(step, 1);
    if (full(step)) braino_sound(BRAINO_TAP);
}

static void judge(void) {
    int32_t late = into * 2 < long_ms, at = late ? step : (step + 1) % beat->steps;
    if (late ? answered : early) return;       /* one press a step */
    if (late) answered = 1;
    else early = 1;
    begun = 1;
    if (full(at)) bge_good(BGE_GO_ON);
    else bge_bad(BGE_GO_ON);
}

static void frame(void) {
    into += bge.dt;
    if (into >= long_ms) next_step();
    if (!listening && bge_pressed(&pad)) judge();
}

const bge_part bge_beat_part = {enter, frame, draw, 0};
