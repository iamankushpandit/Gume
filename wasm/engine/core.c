// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The game round the parts: its pages, points, lives, clock and stages.
 *
 * A game is a start page, rounds, and an end page. Each stage plays each part
 * once, in their order; a round is one part in one stage. A round ends when
 * its goal is reached or its part has no more to give, and the game when the
 * last round is over, the lives are gone, or the clock runs out before the
 * goal. */
#include "engine.h"

#define TOP BGE_TOP
#define FOOT 40             /* a row of buttons */
#define PAUSE 700           /* how long an answer stands before what follows */
#define PAGE_STANDS 1600    /* a page with no button goes on by itself */
#define PRESS_AFTER 500     /* and one that came up in play takes no press before this */

/* What follows the pause. */
enum { NOTHING, GO_ON, SHOW_RIGHT, SHOW_WRONG, ROUND_OVER, LOST };

extern uint8_t __heap_base[];
#define PACK ((const bge_pack*)__heap_base)

bge_state bge;

static const bge_meta* meta;
static const bge_numbers* numbers;
static const bge_page* pages;
static const bge_page* page;    /* on the screen; 0 while a round is played */
static const bge_page* play;    /* the play page of this round */
static int32_t page_count, round_no, total, seed;
static int32_t drawn, line_shown, next, wait, clock_ms, last_ms;

/* What a frame does is a list of these, one after another from the same place
 * on the stack (engine.h). A list is a string of their numbers; a job may put
 * another list in its place. PART_ENTER to PART_DRAW are the part's of this
 * round. */
typedef void (*job)(void);
#define CLEAR "\1"
#define PAGE_PICTURE "\2"
#define PAGE_WORDS "\3"
#define BUTTONS "\4"
#define LINE "\5"
#define HINT "\6"
#define PAGE_FRAME "\7"
#define ROUND_FRAME "\10"
#define START_ROUND "\11"
#define PART_ENTER "\12"
#define PART_FRAME "\13"
#define PART_DRAW "\14"
#define STILL "\15"
static const char* todo;
#define LATER 6
static job later[LATER];
static int32_t laters, latest;

void bge_next(job what) { later[laters++] = what; }

/* ---- small things everybody uses --------------------------------------- */

const void* bge_find(int32_t kind) {
    const bge_section* s = PACK->section;
    int32_t n = PACK->sections;
    while (n-- > 0) {
        if (s->kind == kind) return (const uint8_t*)PACK + s->offset;
        ++s;
    }
    return 0;
}

int32_t bge_random(int32_t below) {
    if (below < 2) return 0;
    if (!bge.preview) return braino_random(below);
    seed = (seed * 1103 + 12345) & 0xFFFFF;
    return (seed >> 4) % below;
}

void bge_shuffle(uint8_t* list, int32_t count) {
    while (count > 1) {
        uint8_t* other = list + bge_random(count);
        uint8_t kept = list[--count];
        list[count] = *other;
        *other = kept;
    }
}

void bge_cue(int32_t sound) {
    if (sound != BGE_QUIET) braino_sound(sound);
}

void bge_fill(const bge_box* b, int32_t colour) { braino_fill_rect(b->x, b->y, b->w, b->h, colour); }

int32_t bge_on(int32_t colour) { return (colour >> 5 & 63) + (colour >> 11) > 48 ? 0x0000 : 0xFFFF; }

int32_t bge_pressed(const bge_box* b) {
    return bge.tap && bge.x >= b->x && bge.y >= b->y && bge.x < b->x + b->w && bge.y < b->y + b->h;
}

void bge_cell(bge_box* out, const bge_box* in, int32_t i, int32_t n, int32_t cols, int32_t gap) {
    int32_t rows = (n + cols - 1) / cols;
    out->w = (in->w - gap * (cols - 1)) / cols;
    out->h = (in->h - gap * (rows - 1)) / rows;
    out->x = in->x + i % cols * (out->w + gap);
    out->y = in->y + i / cols * (out->h + gap);
}

void bge_button(const bge_box* b, bge_ref words, int32_t pic, int32_t fill) {
    braino_button(b->x, b->y, b->w, b->h, fill, bge.ink);
    if (words) bge_words(b, words, bge_on(fill), fill);
    else bge_pic_in(b, pic, fill);
}

static const bge_page* find_page(int32_t kind, int32_t nth) {
    const bge_page *found = 0, *p = pages;
    int32_t n = page_count;
    while (n-- > 0) {
        if (p->kind == kind && nth-- >= 0) found = p;
        ++p;
    }
    return found;                     /* the last there is, if there are not so many */
}

/* ---- the buttons at the foot of a page, and of a round ------------------ */

static void foot(bge_box* row) {
    row->x = 8;
    row->w = bge.w - 16;
    row->h = FOOT - 4;
    row->y = bge.h - FOOT - (page ? 6 : 0);
}

static void button_at(bge_box* b, const bge_page* p, int32_t i) {
    bge_box row;
    foot(&row);
    bge_cell(b, &row, i, 2, 2, 8);
    if (!p->button[1].label) b->x = (bge.w - b->w) / 2;
}

static void draw_buttons(void) {
    const bge_page* p = page ? page : play;
    int32_t i;
    bge_box b;
    for (i = 0; i < 2 && p->button[i].label; ++i) {
        button_at(&b, p, i);
        bge_button(&b, p->button[i].label, BGE_NO_PIC, bge.accent);
    }
}

/* Where the pressed button goes, or -1. */
static int32_t button_pressed(const bge_page* p) {
    int32_t i;
    bge_box b;
    for (i = 0; i < 2 && p->button[i].label; ++i) {
        button_at(&b, p, i);
        if (bge_pressed(&b)) return p->button[i].goes;
    }
    return -1;
}

/* ---- rounds ------------------------------------------------------------- */

static void show(const bge_page* p) {
    page = p;
    drawn = 0;
    wait = PAGE_STANDS;
}

static void place_field(void) {
    bge.field.w = bge.w;
    bge.field.y = TOP + (play->words[1] ? BGE_LINE : 0);
    bge.field.h = bge.h - bge.field.y - (play->button[0].label ? FOOT : 0);
}

static void find_part(int32_t turn);

/* Both faster and more: with every stage both, and inside one stage, where the
 * steps come every few points, the one and then the other. */
static void harder(int32_t by) {
    int32_t faster = by, more = by;
    if (numbers->stages == 1 && numbers->harder == (BGE_FASTER | BGE_MORE)) {
        faster = (by + 1) / 2;
        more = by / 2;
    }
    bge.stage = by + 1;
    bge.speed = numbers->speed + (numbers->harder & BGE_FASTER ? faster : 0);
    if (bge.speed > 9) bge.speed = 9;
    bge.more = numbers->harder & BGE_MORE ? more : 0;
}

static void start_round(void) {
    int32_t turn = round_no % meta->parts, later = round_no / meta->parts;
    page = 0;
    drawn = next = bge.score = 0;
    play = find_page(BGE_PLAY, turn);
    harder(later);
    bge.left = numbers->seconds;
    clock_ms = bge.left * 1000;
    find_part(turn);
    place_field();
}

static void start_game(void) {
    round_no = total = 0;
    bge.goal = numbers->goal;
    bge.lives = numbers->lives;
    todo = START_ROUND PART_ENTER;
}

static void end_game(int32_t kind) {
    const bge_sounds* sounds = bge_find(BGE_S_SOUNDS);
    const bge_page* p = find_page(kind, 0);
    bge.score = total;
    if (braino_score_best(total, 0)) bge.best = total;
    bge_cue(p && kind == BGE_LOST ? sounds->lose : sounds->win);
    show(p ? p : find_page(BGE_END, 0));
}

static void round_over(void) {
    const bge_page* between = find_page(BGE_BETWEEN, 0);
    if (++round_no >= numbers->stages * meta->parts) {
        end_game(BGE_END);
    } else if (between) {
        braino_sound(BRAINO_LEVEL_UP);
        ++bge.stage;
        show(between);
    } else {
        todo = START_ROUND PART_ENTER;
    }
}

static int32_t settle(int32_t what, bge_ref words, int32_t ends) {
    if (words == BGE_GO_ON && !ends) return 0;
    bge.it = words == BGE_GO_ON ? 0 : words;
    next = what;
    wait = what == SHOW_WRONG ? PAUSE * 2 : PAUSE;
    return ends;
}

int32_t bge_good(bge_ref words) {
    if (next) return 1;
    const bge_sounds* sounds = bge_find(BGE_S_SOUNDS);
    int32_t ends = ++bge.score == bge.goal;
    ++total;
    bge_cue(sounds->good);
    if (numbers->stages == 1 && numbers->harder && bge.score % 5 == 0 && bge.score <= 40) {
        harder(bge.score / 5);
        braino_sound(BRAINO_LEVEL_UP);
    }
    return settle(ends ? ROUND_OVER : SHOW_RIGHT, words, ends);
}

int32_t bge_bad(bge_ref words) {
    if (next) return 1;
    const bge_sounds* sounds = bge_find(BGE_S_SOUNDS);
    int32_t ends = numbers->lives && --bge.lives <= 0;
    bge_cue(sounds->bad);
    return settle(ends ? LOST : SHOW_WRONG, words, ends);
}

void bge_done(void) {
    if (next != LOST) next = ROUND_OVER;
    wait = 0;
}

/* ---- drawing ------------------------------------------------------------ */

/* A picture beside the words, or over them where the screen is upright: the
 * page's own, or what the part has to show of what was just done. */
static bge_box words_box;
static job answer;              /* the part's, of this round, or 0 */

static int32_t shows_answer(void) { return page->kind == BGE_RIGHT && page->pic == BGE_NO_PIC && answer; }

static void draw_page_picture(void) {
    bge_box b = {4, 10, bge.w - 8, bge.h - FOOT - 24}, *w = &words_box;
    *w = b;
    braino_fill_rect(0, 0, bge.w, 5, bge.accent);
    if (page->pic == BGE_NO_PIC && !shows_answer()) return;
    if (bge.w > bge.h) {
        b.w = b.w * 2 / 5;
        w->x += b.w;
        w->w -= b.w;
    } else {
        b.h /= 2;
        w->y += b.h;
        w->h -= b.h;
    }
    bge.beside = b;
    if (shows_answer()) bge_next(answer);
    else bge_pic_in(&b, page->pic, -1);
}

/* A letter by itself is not said again in small beside the large one. */
static int32_t is_that_letter(bge_ref words) {
    const uint8_t* s = (const uint8_t*)bge_find(BGE_S_STRINGS);
    return shows_answer() && s[words] == 1 && s[words + 1] == BGE_SLOT_IT && s[bge.it] < 3;
}

static void draw_page_words(void) {
    int32_t i = 0, n = 0, first = is_that_letter(page->words[0]);
    bge_box b;
    while (n < 3 && page->words[n]) ++n;
    for (i = first; i < n; ++i) {
        bge_cell(&b, &words_box, i - first, n - first, 1, 0);
        bge_words(&b, page->words[i], bge.ink, bge.ground);
    }
}

static void draw_heart(int32_t x) {
    int32_t i;
    for (i = 0; i < 6; ++i) braino_fill_rect(x + i, 8 + i, 11 - 2 * i, 1, 0xE1C7);
    braino_fill_rect(x + 1, 6, 4, 2, 0xE1C7);
    braino_fill_rect(x + 6, 6, 4, 2, 0xE1C7);
}

/* The line over a round: drawn again when a number in it has changed. Its last
 * three rows are the part's, for a bar that runs down (m_move.c). */
static void draw_line(void) {
    int32_t i, w = bge_width(play->words[0]);
    int32_t shows = ((bge.score * 64 + bge.n) * 16 + bge.lives) * 512 + bge.left + 1;
    if (shows == line_shown) return;
    line_shown = shows;
    bge_text(6, 3, play->words[0], bge_on(bge.soft), bge.soft);
    braino_fill_rect(6 + w, 0, bge.w - 6 - w, TOP - 3, bge.soft);
    for (i = 0; i < bge.lives; ++i) draw_heart(bge.w - 15 - 14 * i);
}

static void draw_hint(void) {
    bge_box b = {0, TOP, bge.w, BGE_LINE};
    if (play->words[1]) bge_words(&b, play->words[1], bge.ink, bge.ground);
}

static void clear(void) {
    drawn = 1;
    line_shown = 0;
    bge_clip_top = 0;
    bge_clip_end = bge.h;
    braino_fill_rect(0, 0, bge.w, bge.h, bge.ground);
    if (!page) braino_fill_rect(0, 0, bge.w, TOP, bge.soft);
}

/* ---- every frame -------------------------------------------------------- */

static void go(int32_t where) {
    if (where == BGE_GO_HOME) {
        braino_go_home();
    } else if (where == BGE_GO_START) {
        show(find_page(BGE_START, 0));
    } else if (where == BGE_GO_AGAIN || !page || page->kind == BGE_START || page->kind >= BGE_END) {
        start_game();
    } else if (page->kind == BGE_BETWEEN) {
        todo = START_ROUND PART_ENTER;
    } else {
        page = 0;                     /* an answer has been seen: the round goes on */
        drawn = 0;
    }
}

/* A page that came up in the middle of play takes no press at first: one meant
 * for the game would be Again, and the page never seen. */
static void page_frame(void) {
    int32_t where;
    if (wait > 0) wait -= bge.dt;
    if (wait > PAGE_STANDS - PRESS_AFTER && page->kind != BGE_START) return;
    where = button_pressed(page);
    if (where < 0 && !page->button[0].label) {
        if (bge.tap || (wait <= 0 && page->kind != BGE_START && page->kind < BGE_END)) where = BGE_GO_PLAY;
    }
    if (where < 0) return;
    braino_sound(BRAINO_SELECT);
    go(where);
}

/* The answer has stood long enough: a page for it, or straight on. */
static void what_next(void) {
    int32_t what = next;
    next = NOTHING;
    if (what == LOST) end_game(BGE_LOST);
    else if (what == ROUND_OVER) round_over();
    else show(find_page(what == SHOW_RIGHT ? BGE_RIGHT : BGE_WRONG, 0));
}

static void tick_clock(void) {
    if (!numbers->seconds) return;
    clock_ms -= bge.dt;
    bge.left = (clock_ms + 999) / 1000;
    if (clock_ms > 0) return;
    bge.left = 0;
    settle(bge.goal ? LOST : ROUND_OVER, BGE_GO_ON, 1);
}

/* Before the part's own frame, which it takes off the list when there is
 * nothing for the part to do. */
static void round_frame(void) {
    if (next) {
        todo = LINE;
        wait -= bge.dt;
        if (wait <= 0) what_next();
        return;
    }
    int32_t where = button_pressed(play);
    bge.left_out = where == BGE_GO_PLAY;
    if (where > 0) {
        todo = "";
        go(where);
        return;
    }
    bge.now += bge.dt;
    tick_clock();
    if (next) todo = LINE;
}

static const bge_page* still;       /* what a preview shows */

static void show_still(void) {
    if (still->kind != BGE_PLAY) show(still);
}

static job jobs[] = {0,          clear,      draw_page_picture, draw_page_words, draw_buttons, draw_line, draw_hint,
                     page_frame, round_frame, start_round,      0,               0,            0,         show_still};

static void find_part(int32_t turn) {
    const bge_part* part = bge_parts[meta->part[turn]];
    jobs[10] = part->enter;
    jobs[11] = part->frame;
    jobs[12] = part->redraw;
    answer = part->answer;
}

static void read_touch(void) {
    braino_touch t;
    int32_t down = braino_touch_read(&t);
    bge.tap = down && !bge.down;
    bge.down = down;
    if (down) {
        bge.x = t.x;
        bge.y = t.y;
    }
}

static void tell_time(int32_t now) {
    bge.dt = now - last_ms;
    if (bge.dt > 60 || bge.dt < 0) bge.dt = 60;
    last_ms = now;
}

static void look_what_to_do(void) {
    if (todo) return;
    if (!drawn) todo = page ? CLEAR PAGE_PICTURE PAGE_WORDS BUTTONS : CLEAR LINE HINT BUTTONS PART_DRAW;
    else if (bge.preview) todo = "";
    else todo = page ? PAGE_FRAME : ROUND_FRAME LINE PART_FRAME;
}

static job next_job(void) {
    if (latest < laters) return later[latest++];
    latest = laters = 0;
    return *todo ? jobs[(int32_t)*todo++] : 0;
}

BRAINO_EXPORT("frame") void frame(int32_t now) {
    job what;
    tell_time(now);
    read_touch();
    look_what_to_do();
    while ((what = next_job()) != 0) what();
    todo = 0;
}

BRAINO_EXPORT("redraw") void redraw(void) { drawn = 0; }

static int32_t mixed(int32_t a, int32_t b) { return ((a & 0xF7DE) >> 1) + ((b & 0xF7DE) >> 1); }

/* A play page is a round of its part. */
static void open_preview(void) {
    const bge_page* p = pages;
    still = pages + PACK->page;
    bge.preview = 1;
    bge.item = PACK->item;
    start_game();
    while (p < still) round_no += p++->kind == BGE_PLAY && still->kind == BGE_PLAY;
    todo = START_ROUND PART_ENTER STILL;
}

BRAINO_EXPORT("init") void init(void) {
    const uint16_t* list = bge_find(BGE_S_PAGES);
    meta = bge_find(BGE_S_META);
    numbers = bge_find(BGE_S_NUMBERS);
    page_count = *list;
    pages = (const bge_page*)(list + 1);
    bge.w = braino_screen_w();
    bge.h = braino_screen_h();
    bge.ground = bge_colour(meta->ground);
    bge.ink = bge_colour(meta->ink);
    bge.accent = bge_colour(meta->accent);
    bge.soft = mixed(bge.ground, mixed(bge.ground, bge.ink));
    bge.best = braino_score_get();
    if (PACK->flags & BGE_F_PREVIEW) open_preview();
    else show(find_page(BGE_START, 0));
}
