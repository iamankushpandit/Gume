// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* {{TITLE}} -- a Braino! game from a card.
 *
 * {{BLURB}}
 *
 * One C file against wasm/braino.h. The console calls init() once and
 * frame(now) up to fifty times a second. To make it a quiz about something
 * else, change the FACTS: each is one or two short lines and whether it is
 * true.
 */
#include "../braino.h"

#define BG     0x2A6D
#define CARD   0xFFDF
#define INK    0xFFFF
#define DARK   0x0000
#define YES    0x2E8B
#define NO     0xD9E7
#define QUIET  0xC638

#define ROUND 8                   /* questions in a round */
#define WAIT_MS 1400              /* how long the answer is shown */

typedef struct { int32_t x, y, w, h; } rect;
typedef struct { const char* one; const char* two; int32_t is_true; } fact;
enum { MENU, ASKING, SHOWING, OVER };

/* ---- the questions: change these ---- */
static const fact FACTS[] = {
    {"A spider has", "eight legs.", 1},
    {"The Sun is", "a planet.", 0},
    {"Penguins", "can fly.", 0},
    {"Honey is made", "by bees.", 1},
    {"A whale is", "a fish.", 0},
    {"The Moon goes", "round the Earth.", 1},
    {"Ice is", "frozen water.", 1},
    {"A tomato grows", "under the ground.", 0},
    {"Bats are", "birds.", 0},
    {"A triangle has", "three sides.", 1},
    {"Plants need", "light.", 1},
    {"A week has", "eight days.", 0},
};
#define FACT_COUNT ((int32_t)(sizeof(FACTS) / sizeof(FACTS[0])))

static int32_t W, H, state, was_down, repaint;
static int32_t score, asked, now_asking, pressed, shown_at;
static int32_t order[FACT_COUNT];
static rect card, answers[2], start;     /* answers: True, then False */

/* ---- helpers: there is no C library on the console ---- */

static int32_t inside(const rect* r, int32_t x, int32_t y) {
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

static int32_t text_width(const char* s, int32_t font) {
    return braino_strlen(s) * (font == 1 ? 6 : 8);
}

static void text_centred(int32_t cx, int32_t y, const char* s, int32_t font, int32_t fg, int32_t bg) {
    braino_text(cx - text_width(s, font) / 2, y, s, braino_strlen(s), font, fg, bg);
}

/* Writes "<label><number>" into out (room for 24) and returns it. */
static const char* labelled(char* out, const char* label, int32_t v) {
    int32_t n = 0, d = 0;
    char digits[11];
    while (*label && n < 12) out[n++] = *label++;
    if (v < 0) v = 0;
    do { digits[d++] = (char)('0' + v % 10); v /= 10; } while (v > 0);
    while (d > 0) out[n++] = digits[--d];
    out[n] = 0;
    return out;
}

/* ---- where things are, worked out from the size of the area ---- */

static void place(rect* r, int32_t x, int32_t y, int32_t w, int32_t h) {
    r->x = x;
    r->y = y;
    r->w = w;
    r->h = h;
}

static void layout(void) {
    int32_t gap = W / 24, h = H / 4;
    place(&card, gap, 28, W - 2 * gap, H - h - 28 - 2 * gap);
    place(&answers[0], gap, H - h - gap, (W - 3 * gap) / 2, h);
    place(&answers[1], 2 * gap + answers[0].w, H - h - gap, answers[0].w, h);
    place(&start, W / 4, H - h - gap, W / 2, h);
}

/* ---- the round ---- */

static void shuffle(void) {
    for (int32_t i = 0; i < FACT_COUNT; ++i) order[i] = i;
    for (int32_t i = FACT_COUNT - 1; i > 0; --i) {
        int32_t j = braino_random(i + 1), keep = order[i];
        order[i] = order[j];
        order[j] = keep;
    }
}

static void ask(void) {
    now_asking = order[asked];
    ++asked;
    state = ASKING;
    repaint = 1;
}

static void start_round(void) {
    score = 0;
    asked = 0;
    shuffle();
    braino_sound(BRAINO_SELECT);
    ask();
}

static void end_round(void) {
    state = OVER;
    repaint = 1;
    braino_sound(braino_score_best(score, 0) ? BRAINO_VICTORY : BRAINO_GAME_OVER);
}

/* ---- drawing ---- */

static void draw_answer(int32_t i) {
    const char* word = i == 0 ? "True" : "False";
    int32_t right = (i == 0) == FACTS[now_asking].is_true, fill = CARD;
    if (state == SHOWING) fill = right ? YES : i == pressed ? NO : QUIET;
    braino_button(answers[i].x, answers[i].y, answers[i].w, answers[i].h, fill, DARK);
    text_centred(answers[i].x + answers[i].w / 2, answers[i].y + answers[i].h / 2 - 8,
                 word, 2, DARK, fill);
}

static void draw_numbers(void) {
    char line[24];
    labelled(line, "Score ", score);
    braino_text(6, 6, line, braino_strlen(line), 2, INK, BG);
    labelled(line, "Question ", asked);
    braino_text(W - 6 - text_width(line, 2), 6, line, braino_strlen(line), 2, INK, BG);
}

/* Said in words too, not only in a colour. */
static void draw_verdict(void) {
    int32_t right = (pressed == 0) == FACTS[now_asking].is_true;
    text_centred(card.x + card.w / 2, card.y + card.h - 24, right ? "Right!" : "Not this time",
                 2, DARK, CARD);
}

static void draw_question(void) {
    int32_t middle = card.y + card.h / 2 - 22;
    braino_fill_rect(0, 0, W, H, BG);
    braino_fill_rect(card.x, card.y, card.w, card.h, CARD);
    text_centred(W / 2, middle, FACTS[now_asking].one, 2, DARK, CARD);
    text_centred(W / 2, middle + 20, FACTS[now_asking].two, 2, DARK, CARD);
    draw_numbers();
    draw_answer(0);
    draw_answer(1);
}

static void draw_card(const char* heading, const char* words, const char* press) {
    braino_fill_rect(0, 0, W, H, BG);
    braino_fill_rect(card.x, card.y, card.w, card.h, CARD);
    text_centred(W / 2, card.y + card.h / 2 - 20, heading, 2, DARK, CARD);
    text_centred(W / 2, card.y + card.h / 2 + 6, words, 1, DARK, CARD);
    braino_button(start.x, start.y, start.w, start.h, YES, DARK);
    text_centred(W / 2, start.y + start.h / 2 - 8, press, 2, DARK, YES);
}

static void draw_all(void) {
    char line[24];
    if (state == MENU) draw_card("True or false?", "Read it, then press what you think.", "Start");
    else if (state == OVER) draw_card(labelled(line, "You got ", score), "out of 8", "Again");
    else draw_question();
}

/* ---- pressing ---- */

static void give_answer(int32_t i, int32_t now) {
    pressed = i;
    shown_at = now;
    state = SHOWING;
    if ((i == 0) == FACTS[now_asking].is_true) {
        ++score;
        braino_sound(BRAINO_CORRECT);
    } else {
        braino_sound(BRAINO_WRONG);
    }
    draw_numbers();
    draw_verdict();
    draw_answer(0);
    draw_answer(1);
}

static void on_press(int32_t x, int32_t y, int32_t now) {
    if (state == MENU || state == OVER) {
        if (inside(&start, x, y)) start_round();
        return;
    }
    for (int32_t i = 0; i < 2 && state == ASKING; ++i)
        if (inside(&answers[i], x, y)) give_answer(i, now);
}

static void look_at_touch(int32_t now) {
    braino_touch t;
    int32_t down = braino_touch_read(&t);
    if (down && !was_down) on_press(t.x, t.y, now);
    was_down = down;
}

static void go_on(int32_t now) {
    if (state != SHOWING || now - shown_at < WAIT_MS) return;
    if (asked >= ROUND) end_round();
    else ask();
}

/* ---- what the console calls ---- */

BRAINO_EXPORT("init") void init(void) {
    W = braino_screen_w();
    H = braino_screen_h();
    layout();
    state = MENU;
    repaint = 1;
}

BRAINO_EXPORT("redraw") void redraw(void) { repaint = 1; }

BRAINO_EXPORT("frame") void frame(int32_t now) {
    look_at_touch(now);
    go_on(now);
    if (repaint) {
        repaint = 0;
        draw_all();
    }
}
