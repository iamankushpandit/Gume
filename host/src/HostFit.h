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

/* BRAINO_FIT_LOG=1: says on the log every text that does not fit where it is
 * drawn. A translation is usually longer than its English, and looking at a
 * thousand photographs does not find the one label whose last letter is off
 * the panel; this does. Five kinds, each logged once a run:
 *
 *   cut      Ui::fitted() shortened it: what was measured, and what was drawn
 *   short    Ui::shortened() did, with no mark
 *   edge     some of it is outside the panel or the viewport, sideways
 *   box      it is wider than the button or the card it is centred in
 *   over     it is drawn on top of other words nothing has painted out
 *
 * It looks at what is drawn and changes nothing. Off, each call is a test of
 * one bool. Run it with BRAINO_TEXT=board, or the widths are the PC
 * typeface's rather than a board's. */
namespace HostFit {

extern const bool on;

void filledNow(int32_t x, int32_t y, int32_t w, int32_t h);
/** The next fill is the ground LangFont paints under its own line, and not a
 *  box the line has to fit in. */
void groundNext();
void measuredNow(const char* text);
/** `x`, `y`, `w`, `h` is the text's cell; the clip is the panel and the
 *  viewport together, all absolute. */
void drawnNow(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
              int32_t clipX, int32_t clipY, int32_t clipW, int32_t clipH);

inline void filled(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (on) filledNow(x, y, w, h);
}
inline void measured(const char* text) {
    if (on) measuredNow(text);
}
inline void drawn(const char* text, uint8_t font, int32_t x, int32_t y, int32_t w, int32_t h,
                  int32_t clipX, int32_t clipY, int32_t clipW, int32_t clipH) {
    if (on) drawnNow(text, font, x, y, w, h, clipX, clipY, clipW, clipH);
}

}  // namespace HostFit
