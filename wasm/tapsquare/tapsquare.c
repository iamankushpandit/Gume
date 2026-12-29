// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* TAP SQUARE -- a Braino! game from a card.
 *
 * Tap the square before time runs out. This file is the whole game.
 *
 * HOW IT WORKS
 * The console calls three functions of ours, at the bottom of this file:
 *
 *   init()      once, when the game opens
 *   frame(now)  up to fifty times a second: this is where the game happens
 *   redraw()    when the screen is empty again, after the console slept
 *
 * WHAT WE CALL ON THE CONSOLE
 * A game reaches the console through the functions in braino.h and nothing
 * else. This one uses ten of them:
 *
 *   braino_screen_w    how wide the game's area is
 *   braino_screen_h    how tall it is, without the console's top bar
 *   braino_touch_read  where a finger is, and whether one is down
 *   braino_fill_rect   draws a filled box, and clears a place the same way
 *   braino_button      draws a box with an outline; a d-pad can reach it
 *   braino_text        draws words
 *   braino_sound       plays one of the console's own sounds
 *   braino_random      a number from 0 up to the one we give
 *   braino_score_get   the best score so far
 *   braino_score_best  hands in a score, and says whether it is a new best
 *
 * MAKE IT YOURS
 * Change ROUND_MS for a shorter round, place_target() for a smaller square,
 * and the colours just below. Then build.sh compiles it.
 *
 * (The website shows this file as it is: keep a comment true when the code
 * under it changes.)
 */
#include "../braino.h"

/* ======== COLOURS AND TIMES ========
 * Colours are RGB565: one number holds red, green and blue. */
#define BG     0x1082
#define PANEL  0x2965
#define INK    0xFFFF
#define MUTED  0x9CF3
#define ACCENT 0xFD20
#define GOOD   0x2E8B

#define ROUND_MS 20000            /* a round is twenty seconds */
#define HEADER_H 24               /* the strip with the score and the time */

/* A box: its top left corner, and its size. */
typedef struct { int32_t x, y, w, h; } rect;

/* The game is always in one of these three: waiting to start, being played,
 * or showing how it went. */
enum { MENU, PLAYING, OVER };

/* What the game remembers from one frame to the next. */
static int32_t W, H;              /* the game's area, asked once */
static int32_t state;
static int32_t score, best;
static int32_t ends_at;           /* millis when the round is over */
static rect target;
static rect button;               /* Start, and Again */
static int32_t was_down;          /* the touch last frame, to find a new press */
static int32_t repaint;           /* the whole area must be drawn again */
static int32_t drawn_score, drawn_seconds;   /* what the header shows now */

/* ======== SMALL HELPERS ========
 * There is no C library on the console, so centring a word and turning a
 * number into letters are done by hand. */

/* Is this point in that box? */
static int32_t inside(const rect* r, int32_t x, int32_t y) {
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

/* A character is 6 wide and 8 tall in font 1, about 8 wide and 16 tall in font 2. */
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

static void draw_button(const rect* r, const char* label) {
    braino_button(r->x, r->y, r->w, r->h, ACCENT, INK);
    text_centred(r->x + r->w / 2, r->y + (r->h - 16) / 2, label, 2, 0x0000, ACCENT);
}

/* ======== THE LOGIC ========
 * What the game does: where the square goes, what a tap means, when a round
 * begins and ends. This is the part to change first. */

/* A new place for the square: anywhere it fits whole, below the header. Its
 * size comes from the screen, so it is right on every console. */
static void place_target(void) {
    int32_t size = (W < H ? W : H) / 4;
    target.w = size;
    target.h = size;
    target.x = braino_random(W - size);
    target.y = HEADER_H + braino_random(H - HEADER_H - size);
}

static void draw_target(void) {
    braino_button(target.x, target.y, target.w, target.h, GOOD, INK);
}

/* Start and Again both come here. The end is worked out once, from the clock
 * the console hands to every frame. */
static void start_round(int32_t now) {
    state = PLAYING;
    score = 0;
    ends_at = now + ROUND_MS;
    place_target();
    repaint = 1;
    braino_sound(BRAINO_SELECT);
}

/* Time is up. The console keeps the best score, for each player, and says
 * whether this one beat it. */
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

/* The square was tapped: one point, and it jumps. */
static void hit_target(void) {
    /* Something moved: clear its own box, then draw it in its new place. */
    braino_fill_rect(target.x, target.y, target.w, target.h, BG);
    ++score;
    place_target();
    draw_target();
    braino_sound(BRAINO_COIN);
}

/* What a press means depends on where the game is: a try at the square while
 * a round is on, and the button before and after it. */
static void on_press(int32_t x, int32_t y, int32_t now) {
    if (state == PLAYING) {
        if (inside(&target, x, y)) hit_target();
    } else if (inside(&button, x, y)) {
        start_round(now);
    }
}

/* ======== THE DRAWING ========
 * A new screen is drawn once, whole. While a round is on, only the numbers
 * that changed are cleared and drawn again, so nothing flickers. */

/* The two halves of the header: the score left, the time right. */
static void draw_score(void) {
    char line[24];
    labelled(line, "Score ", score);
    braino_fill_rect(0, 0, W / 2, HEADER_H, PANEL);
    braino_text(6, 4, line, braino_strlen(line), 2, INK, PANEL);
    drawn_score = score;
}

static void draw_seconds(int32_t seconds) {
    char line[24];
    labelled(line, "Time ", seconds);
    braino_fill_rect(W / 2, 0, W - W / 2, HEADER_H, PANEL);
    braino_text(W - 6 - text_width(line, 2), 4, line, braino_strlen(line), 2, INK, PANEL);
    drawn_seconds = seconds;
}

/* Only what changed: a number is cleared in its own half and drawn again. */
static void draw_header(int32_t now) {
    int32_t seconds = (ends_at - now + 999) / 1000;
    if (seconds < 0) seconds = 0;
    if (score != drawn_score) draw_score();
    if (seconds != drawn_seconds) draw_seconds(seconds);
}

/* The whole screen of a round. Only when it is new: see frame(). */
static void draw_playing(int32_t now) {
    braino_fill_rect(0, 0, W, H, BG);
    drawn_score = -1;
    drawn_seconds = -1;
    draw_header(now);
    draw_target();
}

/* The screen before and after a round: a heading, a line, the best score and
 * one button. Each part is a function of its own, and every function in this
 * file is short, on purpose: on a small console a function holds on to a
 * little memory for each step it takes, until it is done. */
static void draw_words(const char* heading, const char* words) {
    braino_fill_rect(0, 0, W, H, BG);
    text_centred(W / 2, H / 6, heading, 2, INK, BG);
    text_centred(W / 2, H / 6 + 24, words, 1, MUTED, BG);
}

static void draw_best(void) {
    char line[24];
    text_centred(W / 2, H / 6 + 44, labelled(line, "Best ", best), 2, ACCENT, BG);
}

static void place_button(void) {
    button.w = W / 2;
    button.h = 36;
    button.x = (W - button.w) / 2;
    button.y = H - button.h - H / 8;
}

static void draw_card(const char* heading, const char* words, const char* press) {
    draw_words(heading, words);
    draw_best();
    place_button();
    draw_button(&button, press);
}

/* Which screen is up depends on the state. */
static void draw_all(int32_t now) {
    char line[24];
    if (state == PLAYING) {
        draw_playing(now);
    } else if (state == MENU) {
        draw_card("Tap Square", "Tap the square as often as you can.", "Start");
    } else {
        draw_card("Time!", labelled(line, "You scored ", score), "Again");
    }
}

/* ======== WHAT THE CONSOLE CALLS ========
 * The three functions from the top of the file. BRAINO_EXPORT is what lets
 * the console find them. */

/* Once, when the game opens: ask how big the screen is and what the best
 * score was. Nothing can be drawn yet. */
BRAINO_EXPORT("init") void init(void) {
    W = braino_screen_w();
    H = braino_screen_h();
    best = braino_score_get();
    state = MENU;
    repaint = 1;
}

/* The console has been asleep, or its saver was up: the area is empty. */
BRAINO_EXPORT("redraw") void redraw(void) {
    repaint = 1;
}

/* Down now and not in the last frame: a new press, not a held finger. */
static void look_at_touch(int32_t now) {
    braino_touch touch;
    int32_t down = braino_touch_read(&touch);
    if (down && !was_down) on_press(touch.x, touch.y, now);
    was_down = down;
}

/* A new screen is drawn whole. After that the header alone, or it flickers. */
static void draw(int32_t now) {
    if (repaint) {
        draw_all(now);
        repaint = 0;
    } else if (state == PLAYING) {
        draw_header(now);
    }
}

/* The heart of it, up to fifty times a second: look at the touch, look at
 * the clock, then draw only what changed. */
BRAINO_EXPORT("frame") void frame(int32_t now) {
    look_at_touch(now);
    /* The clock decides when the round is over. */
    if (state == PLAYING && now - ends_at >= 0) end_round();
    draw(now);
}
