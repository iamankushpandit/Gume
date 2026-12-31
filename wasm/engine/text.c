// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Words in the console's font 2, with accents it has not got.
 *
 * A string of the pack is first written out in `out`, its numbers put in; what
 * is measured, cut into lines and drawn is that. A line goes to the console in
 * one piece, or, where a letter of the string has a mark, in pieces that begin
 * with such a letter or a word: a mark has to know where its letter is, and a
 * computer's letters are not as wide as a board's. For that reason the pieces
 * have no ground of their own, which would cut into the one before: the line's
 * is painted first. A mark is five columns by three rows. Where the drawing has
 * come to is kept here and not handed from function to function: see engine.h
 * about stack. */
#include "engine.h"

/* How far one letter is from the next in font 2, two letters a byte, the first
 * in the low half: TFT_eSPI's widtbl_f16 from the space on.
 * tools/game_maker/engine/test_engine.py holds it to that table's figures. */
static const uint8_t widths[48] = {
    0x36, 0x94, 0x98, 0x39, 0x77, 0x68, 0x63, 0x75, 0x88, 0x88, 0x88, 0x88, 0x88, 0x33, 0x66, 0x86,
    0x89, 0x88, 0x88, 0x88, 0x48, 0x88, 0xA7, 0x88, 0x88, 0x88, 0x88, 0xA8, 0x88, 0x48, 0x47, 0x97,
    0x74, 0x77, 0x77, 0x76, 0x47, 0x65, 0x84, 0x87, 0x87, 0x66, 0x75, 0x88, 0x76, 0x57, 0x53, 0x68};

/* Fifteen dots, the top left one in the highest bit. */
static const uint16_t marks[7] = {
    0x0888,   /* acute       ...#. ..#.. .#... */
    0x2082,   /* grave       .#... ..#.. ...#. */
    0x1151,   /* circumflex  ..#.. .#.#. #...# */
    0x0140,   /* diaeresis   ..... .#.#. ..... */
    0x2AA0,   /* tilde       .#.#. #.#.. ..... */
    0x1046,   /* cedilla     ..#.. ...#. ..##. */
    0x1144,   /* ring        ..#.. .#.#. ..#.. */
};

/* The two that open a sentence in Spanish, nine rows of six from the fifth row
 * of the line on: font 2 has them only the other way up. */
static const uint8_t signs[2][9] = {{16, 0, 16, 16, 16, 16, 16, 16, 16}, {8, 0, 8, 8, 16, 32, 33, 33, 30}};

static char out[BGE_STRING_MOST + 25];
static int32_t len;
static int32_t singly;             /* there is a mark or a sign in it */

static void put_number(int32_t v) {
    int32_t unit = 1000;
    if (v > 9999) v = 9999;
    while (unit > 1 && unit > v) unit /= 10;
    do {
        out[len++] = (char)('0' + v / unit % 10);
        unit /= 10;
    } while (unit);
}

static void write_out(bge_ref s) {
    const uint8_t* p = (const uint8_t*)bge_find(BGE_S_STRINGS) + s;
    int32_t left = *p;
    len = singly = 0;
    while (left-- > 0 && len < BGE_STRING_MOST + 20) {
        int32_t c = *++p;
        if (c == BGE_SLOT_IT) {        /* the last thing in its line */
            p = (const uint8_t*)bge_find(BGE_S_STRINGS) + bge.it;
            left = *p;
        } else if (c < 0x20) put_number(bge.slot[c - 1]);
        else {
            singly |= c & 0x80;
            out[len++] = (char)c;
        }
    }
}

static int32_t wide(int32_t i) {
    int32_t c = (uint8_t)out[i] - 0x20;
    if (c >= 0x60) {
        c += 0x20;
        return c == BGE_MARK_JOIN ? -2 : c == BGE_SIGN_EXCLAIM ? 3 : c == BGE_SIGN_ASK ? 7 : 0;
    }
    return widths[c >> 1] >> ((c & 1) * 4) & 15;
}

static int32_t wide_between(int32_t from, int32_t to) {
    int32_t w = 0;
    while (from < to) w += wide(from++);
    return w;
}

static int32_t at, end;            /* what is left of this line in `out` */
static int32_t pen_x, pen_y, ink, under;
static int32_t mark, letters;      /* of the piece being drawn */

/* The next piece: to the end of the word, or to its next letter with a mark.
 * The first of two that are one is a piece, and the other goes close to it. */
static void find_piece(void) {
    int32_t n = 1;
    mark = 0;
    if ((uint8_t)out[at] >= 0x80) mark = (uint8_t)out[at];
    if (mark && mark < BGE_SIGN_EXCLAIM) ++at;
    while (mark < BGE_MARK_JOIN && n < 60 && at + n < end && (uint8_t)out[at + n] < 0x80 &&
           !(singly && out[at + n - 1] == ' ')) ++n;
    letters = n;
}

static void draw_letters(void) { braino_text(pen_x, pen_y, out + at, letters, 2, ink, singly ? -1 : under); }

static void draw_sign(void) {
    int32_t i = 54;
    while (i-- > 0) {
        if (signs[mark - BGE_SIGN_EXCLAIM][i / 6] >> (5 - i % 6) & 1)
            braino_fill_rect(pen_x + i % 6, pen_y + 5 + i / 6, 1, 1, ink);
    }
}

/* A mark is nearer the line over a small letter, and takes the place of that
 * letter's own dot. */
static int32_t mark_x, mark_y;

static void place_mark(void) {
    int32_t small = out[at] >= 'a';
    mark_x = pen_x + wide(at) / 2 - 3;
    mark_y = pen_y + (small ? 2 : -1);
    if (mark == BGE_MARK_CEDILLA) mark_y = pen_y + 13;
    else if (small) braino_fill_rect(mark_x, mark_y, 5, 3, under);
}

static void draw_mark(void) {
    int32_t i = 15, bits = marks[mark - BGE_MARK_ACUTE];
    while (i-- > 0) {
        if (bits & 1) braino_fill_rect(mark_x + i % 5, mark_y + i / 5, 1, 1, ink);
        bits >>= 1;
    }
}

static void go_on(void) {
    pen_x += wide_between(at, at + letters) - (mark == BGE_MARK_JOIN) * 2;
    at += letters;
}

static void draw_ground(void) { braino_fill_rect(pen_x, pen_y, wide_between(at, end), 16, under); }

static void draw_line(void) {
    if (singly) draw_ground();
    while (at < end) {
        find_piece();
        if (mark < BGE_SIGN_EXCLAIM) draw_letters();
        else draw_sign();
        if (mark && mark < BGE_MARK_JOIN) {
            place_mark();
            draw_mark();
        }
        go_on();
    }
}

/* Where the line that starts at `from` ends: at a space, if there is one. */
static int32_t line_end(int32_t from, int32_t width) {
    int32_t i = from, space = 0, w = 0;
    while (i < len) {
        if (out[i] == ' ') space = i;
        w += wide(i);
        if (w > width) return space ? space : i > from ? i : i + 1;
        ++i;
    }
    return i;
}

int32_t bge_width(bge_ref s) {
    write_out(s);
    return wide_between(0, len);
}

void bge_text(int32_t x, int32_t y, bge_ref s, int32_t fg, int32_t bg) {
    write_out(s);
    pen_x = x;
    pen_y = y;
    ink = fg;
    under = bg;
    at = 0;
    end = len;
    draw_line();
}

/* Of what is in `out`, at this width. */
static int32_t count_lines(int32_t width) {
    int32_t n = 0, from = 0;
    while (from < len) {
        from = line_end(from, width);
        if (out[from] == ' ') ++from;
        ++n;
    }
    return n;
}

int32_t bge_lines(bge_ref s, int32_t width) {
    write_out(s);
    return count_lines(width);
}

static void first_line(const bge_box* b) {
    int32_t spare = b->h - count_lines(b->w - 8) * BGE_LINE;
    pen_y = b->y + 1 + (spare > 0 ? spare / 2 : 0);
    at = 0;
}

static void start_line(const bge_box* b) {
    end = line_end(at, b->w - 8);
    pen_x = b->x + (b->w - wide_between(at, end)) / 2;
}

void bge_words(const bge_box* b, bge_ref s, int32_t fg, int32_t bg) {
    ink = fg;
    under = bg;
    write_out(s);
    first_line(b);
    while (at < len && pen_y + 15 <= b->y + b->h) {
        start_line(b);
        draw_line();
        if (out[at] == ' ') ++at;
        pen_y += BGE_LINE;
    }
}
