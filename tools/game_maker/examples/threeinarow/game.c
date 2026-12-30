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
 * frame(now) up to fifty times a second. The player is the cross and goes
 * first; the console is the ring.
 */
#include "../braino.h"

#define BG     0x18E5
#define SQUARE 0xEF7D
#define DARK   0x0000
#define INK    0xFFFF
#define CROSS  0xD9E7
#define RING   0x1B9A
#define WON    0xFEA0

#define THINK_MS 600

typedef struct { int32_t x, y, w, h; } rect;
enum { PLAYER, CONSOLE, OVER };
enum { EMPTY, X, O };

static int32_t W, H, state, was_down, repaint;
static int32_t wins, turn_at, winner, line_won;
static int8_t board[9];
static rect again;
static int32_t side, left, top;   /* a square's side, the board's corner */

/* The eight ways to have three in a row. */
static const int8_t LINES[8][3] = {{0, 1, 2}, {3, 4, 5}, {6, 7, 8}, {0, 3, 6},
                                   {1, 4, 7}, {2, 5, 8}, {0, 4, 8}, {2, 4, 6}};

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

/* ---- where things are: the board on the left, words on the right ---- */

static void layout(void) {
    side = (H - 16) / 3;
    left = 8;
    top = (H - 3 * side) / 2;
    again.x = left + 3 * side + 10;
    again.w = W - again.x - 8;
    again.h = H / 5;
    again.y = H - again.h - 8;
}

/* ---- the rules ---- */

static int32_t count(const int8_t* way, int32_t who) {
    int32_t n = 0;
    for (int32_t i = 0; i < 3; ++i) n += board[way[i]] == who;
    return n;
}

static int32_t line_of(int32_t who) {
    for (int32_t i = 0; i < 8; ++i)
        if (count(LINES[i], who) == 3) return i;
    return -1;
}

static int32_t full(void) {
    for (int32_t i = 0; i < 9; ++i)
        if (board[i] == EMPTY) return 0;
    return 1;
}

/* The square that finishes a line `who` has two of, or -1. */
static int32_t finishing(int32_t who) {
    for (int32_t i = 0; i < 8; ++i) {
        if (count(LINES[i], who) != 2 || count(LINES[i], EMPTY) != 1) continue;
        for (int32_t k = 0; k < 3; ++k)
            if (board[LINES[i][k]] == EMPTY) return LINES[i][k];
    }
    return -1;
}

static int32_t any_square(void) {
    int32_t at = braino_random(9);
    while (board[at] != EMPTY) at = (at + 1) % 9;
    return at;
}

/* It wins if it can, stops the player if it sees it, else anywhere. */
static int32_t choose(void) {
    int32_t at = finishing(O);
    if (at < 0) at = finishing(X);
    if (at < 0) at = any_square();
    return at;
}

/* ---- drawing ---- */

static void draw_cross(int32_t cx, int32_t cy, int32_t r) {
    for (int32_t i = -2; i <= 2; ++i) {
        braino_line(cx - r + i, cy - r, cx + r + i, cy + r, CROSS);
        braino_line(cx - r + i, cy + r, cx + r + i, cy - r, CROSS);
    }
}

static void draw_ring(int32_t cx, int32_t cy, int32_t r, int32_t under) {
    braino_fill_circle(cx, cy, r, RING);
    braino_fill_circle(cx, cy, r - 5, under);
}

static int32_t in_won_line(int32_t at) {
    if (line_won < 0) return 0;
    for (int32_t k = 0; k < 3; ++k)
        if (LINES[line_won][k] == at) return 1;
    return 0;
}

static void draw_square(int32_t at) {
    int32_t x = left + at % 3 * side, y = top + at / 3 * side;
    int32_t fill = in_won_line(at) ? WON : SQUARE;
    braino_button(x + 2, y + 2, side - 4, side - 4, fill, DARK);
    if (board[at] == X) draw_cross(x + side / 2, y + side / 2, side / 4);
    if (board[at] == O) draw_ring(x + side / 2, y + side / 2, side / 4 + 2, fill);
}

static const char* words(void) {
    if (state == PLAYER) return "Your turn";
    if (state == CONSOLE) return "Thinking";
    return winner == X ? "You won!" : winner == O ? "I won" : "A draw";
}

static void draw_side(void) {
    char line[24];
    int32_t cx = again.x + again.w / 2;
    braino_fill_rect(again.x, 0, W - again.x, H, BG);
    text_centred(cx, H / 6, words(), 2, INK, BG);
    text_centred(cx, H / 6 + 26, labelled(line, "Wins ", wins), 2, WON, BG);
    if (state != OVER) return;
    braino_button(again.x, again.y, again.w, again.h, WON, DARK);
    text_centred(cx, again.y + again.h / 2 - 8, "Again", 2, DARK, WON);
}

static void draw_all(void) {
    braino_fill_rect(0, 0, W, H, BG);
    for (int32_t i = 0; i < 9; ++i) draw_square(i);
    draw_side();
}

/* ---- playing ---- */

static void new_game(void) {
    for (int32_t i = 0; i < 9; ++i) board[i] = EMPTY;
    state = PLAYER;
    winner = EMPTY;
    line_won = -1;
    repaint = 1;
}

static void end_game(int32_t who) {
    state = OVER;
    winner = who;
    line_won = who == EMPTY ? -1 : line_of(who);
    if (who == X) braino_score_best(++wins, 0);
    braino_sound(who == X ? BRAINO_VICTORY : BRAINO_GAME_OVER);
    repaint = 1;
}

static void put(int32_t at, int32_t who, int32_t now) {
    board[at] = (int8_t)who;
    draw_square(at);
    braino_sound(who == X ? BRAINO_TAP : BRAINO_SELECT);
    if (line_of(who) >= 0) { end_game(who); return; }
    if (full()) { end_game(EMPTY); return; }
    state = who == X ? CONSOLE : PLAYER;
    turn_at = now;
    draw_side();
}

static void on_press(int32_t x, int32_t y, int32_t now) {
    if (state == OVER) {
        if (inside(&again, x, y)) new_game();
        return;
    }
    if (state != PLAYER || x < left || y < top) return;
    int32_t col = (x - left) / side, row = (y - top) / side;
    if (col > 2 || row > 2 || board[row * 3 + col] != EMPTY) return;
    put(row * 3 + col, X, now);
}

static void look_at_touch(int32_t now) {
    braino_touch t;
    int32_t down = braino_touch_read(&t);
    if (down && !was_down) on_press(t.x, t.y, now);
    was_down = down;
}

/* ---- what the console calls ---- */

BRAINO_EXPORT("init") void init(void) {
    W = braino_screen_w();
    H = braino_screen_h();
    layout();
    new_game();
}

BRAINO_EXPORT("redraw") void redraw(void) { repaint = 1; }

BRAINO_EXPORT("frame") void frame(int32_t now) {
    look_at_touch(now);
    if (state == CONSOLE && now - turn_at >= THINK_MS) put(choose(), O, now);
    if (repaint) {
        repaint = 0;
        draw_all();
    }
}
