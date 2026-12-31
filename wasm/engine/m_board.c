// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* A board of squares: the player goes one square at a press, towards the
 * square that was pressed. Points are picked up on the way; the round is over
 * at the goal, or, where there is none, when the last point has been taken. A
 * danger, or somebody who walks about, takes a heart and the player begins
 * again from the first square. */
#include "engine.h"

#define WALKERS 8
#define BRICK 0xA285
#define MORTAR 0x5943
#define SAFE_MS 1500           /* after a heart is lost, nothing takes another */

static const bge_board* board;
static uint8_t left_of[80];            /* what stands on each square now, as in the pack */
static int32_t home, here, points, goals, walk_ms, safe_until;
static int32_t walkers, walker[WALKERS], way[WALKERS];

static int32_t is(int32_t i) { return left_of[i] < 2 ? -1 : board->legend[left_of[i] - 2].is; }

static void cell(bge_box* b, int32_t i) {
    int32_t size = bge.field.w / board->cols, other = bge.field.h / board->rows;
    if (other < size) size = other;
    b->x = bge.field.x + (bge.field.w - size * board->cols) / 2 + i % board->cols * size;
    b->y = bge.field.y + (bge.field.h - size * board->rows) / 2 + i / board->cols * size;
    b->w = b->h = size - 1;
}

static int32_t pic_for(int32_t what) {
    int32_t i;
    for (i = 0; i < 6; ++i) {
        if (board->legend[i].pic != BGE_NO_PIC && board->legend[i].is == what) return board->legend[i].pic;
    }
    return BGE_NO_PIC;
}

static int32_t pic_on(int32_t i) {
    int32_t n;
    if (i == here) return pic_for(BGE_IS_PLAYER);
    for (n = 0; n < walkers; ++n) {
        if (walker[n] == i) return pic_for(BGE_IS_WALKER);
    }
    return left_of[i] < 2 ? BGE_NO_PIC : board->legend[left_of[i] - 2].pic;
}

/* Of bricks, and with no gap to the next, so that it is not taken for a square
 * to go to or a thing to pick up: courses with a line under each, and one
 * upright line in each, by turns at the quarter and at three. */
static void draw_wall(bge_box* b) {
    int32_t i, line = b->w / 40 + 1, top = b->y;
    ++b->w;
    ++b->h;
    bge_fill(b, BRICK);
    for (i = 0; i < 3; ++i) {
        int32_t foot = b->y + b->h * (i + 1) / 3;
        braino_fill_rect(b->x, foot - line, b->w, line, MORTAR);
        braino_fill_rect(b->x + b->w * (i & 1 ? 3 : 1) / 4, top, line, foot - top, MORTAR);
        top = foot;
    }
}

static void draw_square(int32_t i) {
    bge_box b;
    cell(&b, i);
    if (left_of[i] == 1) draw_wall(&b);
    else {
        braino_button(b.x, b.y, b.w, b.h, bge.soft, bge.ground);
        bge_pic_in(&b, pic_on(i), -1);
    }
}

static uint8_t stale[80];              /* the squares to draw again */

static void draw_stale(void) {
    int32_t i;
    for (i = 0; i < board->rows * board->cols; ++i) {
        if (stale[i]) draw_square(i);
        stale[i] = 0;
    }
}

static void draw(void) {
    int32_t i;
    for (i = 0; i < board->rows * board->cols; ++i) stale[i] = 1;
    bge_next(draw_stale);
}

static void enter(void) {
    int32_t i;
    board = bge_find(BGE_S_PART + BGE_P_BOARD);
    walkers = points = goals = 0;
    for (i = 0; i < board->rows * board->cols; ++i) {
        left_of[i] = board->cell[i];
        int32_t what = is(i);
        points += what == BGE_IS_POINT;
        goals += what == BGE_IS_GOAL;
        if (what == BGE_IS_PLAYER) home = i;
        if (what == BGE_IS_WALKER && walkers < WALKERS) {
            way[walkers] = 1;
            walker[walkers++] = i;
        }
        if (what == BGE_IS_PLAYER || what == BGE_IS_WALKER) left_of[i] = 0;
    }
    here = home;
    walk_ms = safe_until = 0;
}

/* The square one step from i, or i where there is a wall or the edge. */
static int32_t step_from(int32_t i, int32_t by) {
    int32_t to = i + by, across = by == 1 || by == -1;
    if (to < 0 || to >= board->rows * board->cols || left_of[to] == 1) return i;
    return across && to / board->cols != i / board->cols ? i : to;
}

static int32_t pressed_square(void) {
    int32_t i;
    bge_box b;
    for (i = 0; i < board->rows * board->cols; ++i) {
        cell(&b, i);
        if (bge_pressed(&b)) return i;
    }
    return -1;
}

/* Along the way that is further first, and the other when that is shut. */
static int32_t towards(int32_t to) {
    int32_t cols = board->cols, dx = to % cols - here % cols, dy = to / cols - here / cols;
    int32_t across = dx > 0 ? 1 : -1, down = dy > 0 ? cols : -cols;
    int32_t wide = (dx < 0 ? -dx : dx) >= (dy < 0 ? -dy : dy);
    int32_t next = here;
    if (wide || !dy) next = dx ? step_from(here, across) : here;
    if (next == here && dy) next = step_from(here, down);
    if (next == here && dx) next = step_from(here, across);
    return next;
}

static void hurt(void) {
    int32_t was = here;
    here = home;
    safe_until = bge.now + SAFE_MS;
    stale[was] = 1;
    stale[here] = 1;
    bge_bad(BGE_GO_ON);
}

static int32_t met(void) {
    int32_t n;
    if (bge.now < safe_until) return 0;
    for (n = 0; n < walkers; ++n) {
        if (walker[n] == here) return 1;
    }
    return is(here) == BGE_IS_DANGER;
}

static void arrive(void) {
    int32_t what = is(here);
    if (what == BGE_IS_POINT) {
        left_of[here] = 0;
        --points;
        bge_good(BGE_GO_ON);
    } else if (what == BGE_IS_GOAL) {
        bge_good(BGE_GO_ON);
        bge_done();
    } else if (!met()) {
        braino_sound(BRAINO_TAP);
    }
    if (!points && !goals) bge_done();
}

static void step_player(void) {
    int32_t to = pressed_square(), was = here;
    if (to < 0) return;
    here = towards(to);
    if (here == was) return;
    arrive();
    stale[was] = 1;
    stale[here] = 1;
}

/* Along its row, and where it cannot go on, back. Where it cannot do either,
 * up and down. */
static void step_walker(int32_t n) {
    int32_t was = walker[n], to = step_from(was, way[n]);
    if (to == was) {
        way[n] = -way[n];
        to = step_from(was, way[n]);
    }
    if (to == was) way[n] = way[n] == 1 || way[n] == -1 ? board->cols : 1;
    walker[n] = to;
    stale[was] = 1;
    stale[to] = 1;
}

static void frame(void) {
    int32_t n;
    if (bge.tap) step_player();
    walk_ms += bge.dt;
    if (walk_ms > 1300 - 100 * bge.speed) {
        walk_ms = 0;
        for (n = 0; n < walkers; ++n) step_walker(n);
    }
    if (met()) hurt();
    bge_next(draw_stale);
}

const bge_part bge_board_part = {enter, frame, draw, 0};
