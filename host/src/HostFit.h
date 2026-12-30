// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>

/* BRAINO_FIT_LOG=1, in a test build (HostTestEnv.h): says on the log every text that does not fit where it is
 * drawn. A translation is usually longer than its English, and looking at a
 * thousand photographs does not find the one label whose last letter is off
 * the panel; this does. Seven kinds, each logged once until an app is opened with @open,
 * and again when more of the same words is covered:
 *
 *   cut      Ui::fitted() shortened it: what was measured, and what was drawn
 *   short    Ui::shortenInto() did, with no mark
 *   edge     some of it is outside the panel or the viewport, sideways
 *   box      it is wider than the button or the card it is centred in
 *   over     it is drawn on top of other words nothing has painted out
 *   under    something drawn after it -- a button, or the ground of the next
 *            line -- covers part of it: a line run onto a control, or a
 *            Hindi line too close to the one above takes its feet off. Said at
 *            the end of the frame, and not of words that by then are drawn
 *            again, painted out whole or replaced by others in their place
 *   outline  it crosses an outline drawn before it: a panel's or a card's
 *            edge, with the text's ground painted over it
 *
 * It looks at what is drawn and changes nothing. Off, each call is a test of
 * one bool. Run it with BRAINO_TEXT=board, or the widths are the PC
 * typeface's rather than a board's. */
namespace HostFit {

extern const bool on;

/* BRAINO_WORDS_LOG=1, in a test build only (-DBRAINO_TEST_HOOKS=ON): every
 * text drawn, as `[words] <text>`, so a script can tell what a screen says
 * and not only what can be pressed on it (tools/walk_consoles_test.py). It
 * would log what somebody types on a keyboard too, which is why no other
 * build reads it. */
extern const bool words;
void wordsNow(const char* text);

/** The firmware's frame is over: what is still covered now is what is seen. */
void frameOver();
/** An app was opened: what is logged from here is its own. */
void opened();

void filledNow(int32_t x, int32_t y, int32_t w, int32_t h);
void outlinedNow(int32_t x, int32_t y, int32_t w, int32_t h);
void groundNow(int32_t x, int32_t y, int32_t w, int32_t h);
void measuredNow(const char* text);
/** `x`, `y`, `w`, `h` is the text's cell; the clip is the panel and the
 *  viewport together, all absolute. */
void drawnNow(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
              int32_t clipX, int32_t clipY, int32_t clipW, int32_t clipH);

inline void filled(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (on) filledNow(x, y, w, h);
}
/** An outline, drawRect() or drawRoundRect(), absolute. */
inline void outlined(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (on) outlinedNow(x, y, w, h);
}
/** The ground LangFont paints under the line it is drawing, as tall as its
 *  ink: the line's real box, which may be taller than its cell. */
inline void ground(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (on) groundNow(x, y, w, h);
}
inline void measured(const char* text) {
    if (on) measuredNow(text);
}
inline void drawn(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
                  int32_t clipX, int32_t clipY, int32_t clipW, int32_t clipH) {
    if (on) drawnNow(text, font, x, y, w, h, clipX, clipY, clipW, clipH);
    if (words) wordsNow(text);
}

}  // namespace HostFit
