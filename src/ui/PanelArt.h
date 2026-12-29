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

class TFT_eSPI;
namespace Ui {
class Renderer;
}

/* The product mark, drawn by the platform when it can draw it better than
 * the one-bit mask.
 *
 * Ui::drawLogo() paints the mark from LogoMask, a one-bit silhouette made
 * for the 2.8-inch panel, and on a board that is the art: one mask pixel,
 * one panel pixel. A platform that draws the firmware's pixels larger -- the
 * Linux handhelds lay out at 320x240 and draw every pixel as a 2x2 block --
 * would show it as blocks, the one piece of lettering left so once its text
 * is drawn from a real typeface. So the mask is offered here first.
 *
 * One implementation per platform: ui/PanelArtEsp32.cpp declines, and the
 * mask is drawn as it always was; host/src/HostLogoArt.cpp rasterises the
 * same SVG the mask was made from, at the panel's real resolution, into the
 * same box. `which` is a Ui::Logo, and the mask is passed so the platform
 * can place what it draws exactly where the mask's ink is.
 *
 * `x0`, `y0` and `zoom` are in the panel's logical pixels and may be
 * fractional: a game's splash draws the mark on the 320x240 canvas, which
 * ScaledRenderer stretches by 1.6 or 3.2, and the mask's blocks at that size
 * were the one coarse thing on the screen. `zoom` is how many logical pixels
 * one mask pixel covers -- 1 everywhere but a scaled canvas. */
namespace PanelArt {

bool drawLogo(TFT_eSPI& panel, uint8_t which, float x0, float y0, float zoom,
              const uint8_t* bits, int16_t width, int16_t height, int16_t stride,
              uint16_t colour);

/* A few letters in the platform's own typeface (UTF-8, so the trade mark's
 * "TM" and the copyright sign), their capitals `capH` logical pixels tall
 * with the top of a capital at `capTop`, starting at `x`. For the signs a
 * screen draws as small one-bit masks because the panel's fonts have none:
 * false means "draw the mask", and on a board that is the art. */
bool drawLetters(TFT_eSPI& panel, const char* utf8, float x, float capTop, float capH,
                 uint16_t colour);

/* An arc one pixel thick, centred on pixel (cx, cy), from `fromDeg` to `toDeg`
 * (0 is to the right, angles grow clockwise, as y does). The few glyphs that
 * plot their arcs pixel by pixel -- the speaker's waves, the Wi-Fi badge's
 * fan -- offer them here first, for the same reason the mark does; false
 * means "plot the pixels", and on a board that is the art. */
bool drawArc(TFT_eSPI& panel, int16_t cx, int16_t cy, int16_t radius, int16_t fromDeg,
             int16_t toDeg, uint16_t colour);

/* Round-ended strokes, as ClockArt draws its figures and a dial's hands:
 * `count` pieces of five floats each -- a segment's two ends and its radius,
 * in logical pixels (a pixel's centre at +0.5) -- filled as one shape in
 * `colour`. A platform that can draw finer than a logical pixel does, and
 * says so; a board declines and ClockArt fills the same shape a logical
 * pixel at a time. */
bool drawCapsules(TFT_eSPI& panel, const float* pieces, uint16_t count, uint16_t colour);

/* How many of the panel's real pixels one logical pixel is each way, and a
 * row of them, `count` colours from real pixel (x, y): for a picture worked
 * out pixel by pixel, which can be worked out as finely as the panel shows.
 * One on a board, which declines the row and has it blitted. */
int16_t finePixels(TFT_eSPI& panel);
bool drawFineRow(TFT_eSPI& panel, int32_t x, int32_t y, const uint16_t* colours, uint16_t count);

/* The pictures a game draws from a one-bit mask that a generator made from
 * an SVG, and which a platform may draw from that SVG's outline instead. */
enum Picture : uint8_t {
    PICTURE_CHESS_PAWN = 0,   // ... to PICTURE_CHESS_PAWN + 5, the king, in
                              // ChessGame.h's PAWN..KING order
    PICTURE_BODY = 6,         // Human Body's figure (games/HumanBodyArt.h)
    PICTURE_ORGAN = 7,        // ... + HumanBodyArt::Organ, one organ's silhouette
    PICTURE_ORGAN_FOLDS = 23, // ... + HumanBodyArt::Organ, its folds, where the
                              // platform has them (a board has none)
    PICTURE_BONE = 39,        // ... + HumanBodyArt::Bone, one bone
    PICTURE_BONE_FOLDS = 55,  // ... + HumanBodyArt::Bone, its shading
};

/* One of those pictures, filling the box (`x`, `y`, `w`, `h`) in logical
 * pixels exactly as its mask would, grown by `grow` logical pixels all round
 * (an outline is the picture grown, in the outline's colour, under the
 * picture). For the same reason as the mark: a board's mask is drawn for its
 * pixels, and on a panel that draws each of them as a block it is a mosaic.
 * The host fills the outline its generator wrote beside the mask
 * (host/src/HostPictureArt.cpp); a board declines, and the caller draws its
 * mask as it always has. */
bool drawPicture(TFT_eSPI& panel, uint8_t picture, float x, float y, float w, float h,
                 float grow, uint16_t colour);

/* One of map-n-flag's pictures (an mnf_img_t: a flag, a state's outline),
 * drawn better than its own few pixels allow: as large as fits the box, its
 * shape kept, in the middle, on `ground`; an outline in `ink`. The box is in
 * `on`'s own coordinates, a stretched game's canvas included. The host draws
 * it from the drawing the small one was made from (host/src/HostFlagArt.h).
 * False, with nothing drawn, for a picture the platform has no better one of
 * -- Sign ABC's hands -- and always on a board, whose pictures these are. */
bool drawImage(Ui::Renderer& on, const void* image, int16_t x, int16_t y, int16_t w, int16_t h,
               uint16_t ground, uint16_t ink);

/* Whether the panel driver itself draws accents, Cyrillic and the Hindi
 * shapes of LangText.h. A board's driver has ASCII only, and
 * ui/LangFont.h draws the rest from its small pictures; the PC build draws
 * every letter from one typeface. */
bool drawsEveryLetter();

/* Whether the panel driver can draw text at a fraction of a size, and the
 * size to draw it at from now on, in thousandths of its whole size (1000 is
 * as it is). A board's fonts are bitmaps, drawn at whole sizes only, so it
 * says no and ignores the size; the PC build draws from a typeface at any
 * size. Ui::ScaledRenderer asks, to grow a stretched game's text with it. */
bool zoomsText();
void setTextZoom(TFT_eSPI& panel, uint16_t permille);

}  // namespace PanelArt
