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
 * frame(now) up to fifty times a second. Everything is drawn in the game's
 * own area, whose size screen_w() and screen_h() give.
 */
#include "../braino.h"

#define SKY    0x1B72
#define GRASS  0x2D09
#define LEAF   0x3CA8
#define LEAF2  0x4DAA
#define TRUNK  0x7A45
#define APPLE  0xE165
#define SHINE  0xFD75
#define INK    0xFFFF
#define DARK   0x0000
#define PAPER  0xFFDA
#define YES    0x2E8B
#define NO     0xD9E7

#define TREES 10                  /* trees in a round */
#define MOST_APPLES 10
#define WAIT_MS 900               /* how long an answer is shown */

typedef struct { int32_t x, y, w, h; } rect;
enum { MENU, ASKING, SHOWING, OVER };

static int32_t W, H, state, was_down, repaint;
static int32_t score, best, tree, apples, pressed, shown_at, changed;
static int32_t answer[3];         /* the numbers on the three buttons */
static int32_t place[MOST_APPLES];/* which of the tree's places hold an apple */
static rect button[3], start;

/* Where an apple can hang: across and down the tree, in percent. */
static const int8_t PLACE_X[MOST_APPLES] = {-60, -30, 0, 30, 60, -45, -15, 15, 45, 0};
static const int8_t PLACE_Y[MOST_APPLES] = {10, -30, -55, -30, 10, 45, 15, 15, 45, 55};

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

static void layout(void) {
    int32_t gap = W / 32, w = (W - 4 * gap) / 3, h = H / 5;
    for (int32_t i = 0; i < 3; ++i) {
        button[i].x = gap + i * (w + gap);
        button[i].y = H - h - gap;
        button[i].w = w;
        button[i].h = h;
    }
    start.w = W / 2;
    start.h = H / 5;
    start.x = W / 4;
    start.y = H - start.h - H / 8;
}

/* ---- a new tree ---- */

static void shuffle_places(void) {
    for (int32_t i = 0; i < MOST_APPLES; ++i) place[i] = i;
    for (int32_t i = MOST_APPLES - 1; i > 0; --i) {
        int32_t j = braino_random(i + 1), keep = place[i];
        place[i] = place[j];
        place[j] = keep;
    }
}

/* Three numbers in a row, the right one among them. */
static void choose_answers(void) {
    int32_t lowest = apples - braino_random(3);
    if (lowest < 1) lowest = 1;
    if (lowest > MOST_APPLES - 2) lowest = MOST_APPLES - 2;
    for (int32_t i = 0; i < 3; ++i) answer[i] = lowest + i;
}

static void new_tree(void) {
    apples = 1 + braino_random(MOST_APPLES);
    shuffle_places();
    choose_answers();
    state = ASKING;
    repaint = 1;
}

static void end_round(void) {
    state = OVER;
    repaint = 1;
    if (braino_score_best(score, 0)) {
        best = score;
        braino_sound(BRAINO_VICTORY);
    } else {
        braino_sound(BRAINO_GAME_OVER);
    }
}

/* ---- drawing ---- */

static void draw_apple(int32_t cx, int32_t cy, int32_t r) {
    braino_line(cx, cy - r, cx + 2, cy - r - 3, TRUNK);
    braino_fill_circle(cx, cy, r, APPLE);
    braino_fill_circle(cx - r / 3, cy - r / 3, r / 4, SHINE);
}

static void draw_leaves(int32_t cx, int32_t cy, int32_t r) {
    braino_fill_circle(cx - r * 3 / 5, cy + r / 5, r * 3 / 5, LEAF);
    braino_fill_circle(cx + r * 3 / 5, cy + r / 5, r * 3 / 5, LEAF);
    braino_fill_circle(cx, cy, r * 4 / 5, LEAF2);
}

static void draw_tree(int32_t count) {
    int32_t ground = button[0].y - H / 24, r = H * 3 / 10;
    int32_t cx = W / 2, cy = H / 8 + r * 4 / 5;
    braino_fill_rect(cx - W / 40, cy, W / 20, ground - cy, TRUNK);
    draw_leaves(cx, cy, r);
    for (int32_t i = 0; i < count; ++i) {
        int32_t p = place[i];
        draw_apple(cx + PLACE_X[p] * r / 60, cy + PLACE_Y[p] * r / 100, H / 26);
    }
}

static void draw_ground(void) {
    int32_t ground = button[0].y - H / 24;
    braino_fill_rect(0, 0, W, ground, SKY);
    braino_fill_rect(0, ground, W, H - ground, GRASS);
}

static int32_t answer_colour(int32_t i) {
    if (state != SHOWING) return PAPER;
    if (answer[i] == apples) return YES;
    return i == pressed ? NO : PAPER;
}

static void draw_answer_number(int32_t i, int32_t fill) {
    char line[24];
    text_centred(button[i].x + button[i].w / 2, button[i].y + (button[i].h - 16) / 2,
                 labelled(line, "", answer[i]), 2, DARK, fill);
}

static void draw_answer(int32_t i) {
    int32_t fill = answer_colour(i);
    braino_button(button[i].x, button[i].y, button[i].w, button[i].h, fill, DARK);
    draw_answer_number(i, fill);
}

static void draw_answers(void) {
    for (int32_t i = 0; i < 3; ++i) draw_answer(i);
}

static void draw_score(void) {
    char line[24];
    labelled(line, "Score ", score);
    braino_text(6, 4, line, braino_strlen(line), 2, INK, SKY);
}

static void draw_tree_number(void) {
    char line[24];
    labelled(line, "Tree ", tree);
    braino_text(W - 6 - text_width(line, 2), 4, line, braino_strlen(line), 2, INK, SKY);
}

static void draw_numbers(void) {
    draw_score();
    draw_tree_number();
}

static void draw_question(void) {
    draw_ground();
    draw_tree(apples);
}

static void draw_card(const char* heading, const char* words, const char* press) {
    draw_ground();
    text_centred(W / 2, H / 8, heading, 2, INK, SKY);
    text_centred(W / 2, H / 8 + 22, words, 1, INK, SKY);
    draw_apple(W / 2, H / 2, H / 10);
    braino_button(start.x, start.y, start.w, start.h, PAPER, DARK);
    text_centred(W / 2, start.y + (start.h - 16) / 2, press, 2, DARK, PAPER);
}

static void draw_all(void) {
    char line[24];
    if (state == MENU) draw_card("How many apples?", "Count them, then press the number.", "Start");
    else if (state == OVER) draw_card(labelled(line, "You got ", score), "out of 10 trees", "Again");
    else draw_question();
}

/* What changes when an answer is given; the tree behind it stays. Called from
 * frame(), not from the press: each call inside another holds more stack. */
static void draw_play(void) {
    if (state == MENU || state == OVER) return;
    draw_numbers();
    draw_answers();
}

/* ---- pressing ---- */

static void give_answer(int32_t i, int32_t now) {
    pressed = i;
    shown_at = now;
    state = SHOWING;
    if (answer[i] == apples) {
        ++score;
        braino_sound(BRAINO_CORRECT);
    } else {
        braino_sound(BRAINO_WRONG);
    }
    changed = 1;
}

static void start_round(void) {
    score = 0;
    tree = 1;
    braino_sound(BRAINO_SELECT);
    new_tree();
}

static void on_press(int32_t x, int32_t y, int32_t now) {
    if (state == MENU || state == OVER) {
        if (inside(&start, x, y)) start_round();
        return;
    }
    for (int32_t i = 0; i < 3 && state == ASKING; ++i)
        if (inside(&button[i], x, y)) give_answer(i, now);
}

static void look_at_touch(int32_t now) {
    braino_touch t;
    int32_t down = braino_touch_read(&t);
    if (down && !was_down) on_press(t.x, t.y, now);
    was_down = down;
}

static void next_tree(int32_t now) {
    if (state != SHOWING || now - shown_at < WAIT_MS) return;
    if (tree >= TREES) { end_round(); return; }
    ++tree;
    new_tree();
}

/* ---- what the console calls ---- */

BRAINO_EXPORT("init") void init(void) {
    W = braino_screen_w();
    H = braino_screen_h();
    best = braino_score_get();
    layout();
    state = MENU;
    repaint = 1;
}

BRAINO_EXPORT("redraw") void redraw(void) { repaint = 1; }

BRAINO_EXPORT("frame") void frame(int32_t now) {
    look_at_touch(now);
    next_tree(now);
    if (repaint) draw_all();
    if (repaint | changed) draw_play();
    repaint = changed = 0;
}
