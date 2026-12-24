// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* How much each size of text grows on a game canvas stretched by a fraction.
 *
 * Where the platform draws its letters from a typeface, ScaledRenderer grows
 * a stretched game's text with the canvas (src/ui/CLAUDE.md, "Type"): by
 * the smaller of the two scales, the same for all three sizes. On the
 * Android tablets that put the three sizes 1 : 2 : 3.25 apart in a box half
 * as big again -- small help lines, a middling question and very large
 * answers on one screen, which the owner saw on the Galaxy Tab A and asked
 * to be one family of sizes (card 131).
 *
 * So the platform says, for each type role, how much of that growth the role
 * takes, in thousandths: 1000 is all of it, as before, and no answer may be
 * more. A game measures its words in canvas units, and
 * ScaledRenderer::textWidth() gives them by dividing out the role's zoom,
 * which is the canvas's stretch only up to 1000: above it a line fitted to
 * its room is drawn wider than its room. The answer is used
 * only where the canvas is stretched by a fraction and the text is drawn from
 * a typeface; at a whole scale, and on a board, nothing reads it. It is
 * constant for the run. Text never comes out smaller than its whole size.
 *
 * One implementation per platform: ui/TypeZoomEsp32.cpp (all of it; the
 * fonts are bitmaps and are not zoomed anyway), host/src/HostTypeZoom.cpp
 * (all of it, on the PC build, the Raspberry Pi and the RG40XX V; the desktop
 * can be told otherwise to preview a tablet, BRAINO_TYPE_ZOOM=tablet), and
 * host/android/src/HostTypeZoomAndroid.cpp (less for the larger sizes). */
namespace TypeZoom {

/* Thousandths of the canvas's text growth that text in this type role (a
 * Ui::Type font number) takes. */
uint16_t onStretch(uint8_t role);

/* Whether text that has grown is placed by its datum as the cell it is drawn
 * in, grown with it, and a middle datum by the middle of its capitals. A
 * middle datum moved text up by half the cell's 1x height while the cell was
 * drawn taller, so grown words sat low in their buttons by half the growth --
 * 7 of the Tab A's pixels in a 110-pixel answer -- and the cell's middle is
 * not the letters' middle either: font 4 keeps more room under its capitals
 * than font 2, so numerals sat high where words sat low. True on Android;
 * false elsewhere for now, where the Raspberry Pi's pictures are being tested
 * and must not move (card 131). */
bool placesGrownCell();

}  // namespace TypeZoom
