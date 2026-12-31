// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ui/LauncherIcons.h"
#include "ui/LauncherIconArt.h"

#include <math.h>   // sinf(), for the Cursive icon

/* Launcher tile artwork.
 *
 * These sit on saturated blue, green and red tiles that rotate per slot, so an
 * icon has to hold up against all three. What follows is a small design system
 * rather than thirty-four independent drawings, because what made the earlier
 * set look homemade was not any single icon -- it was that they disagreed with
 * each other. Some were outlines and some solids; strokes ran from one to three
 * pixels; several sat timidly in the middle of a tile while others filled it;
 * and a few spent four colours where one would do.
 *
 * The rules, in the order they matter:
 *
 * 1. **Silhouette first, in SNOW.** Every icon's main mass is one solid light
 *    shape. Solid reads at arm's length where a one-pixel outline dissolves,
 *    and a single near-white against all three tile colours gives the set one
 *    voice. Outlines are for detail *inside* a silhouette, never for the shape.
 *
 * 2. **Detail in INK, accent in exactly one hue.** INK is the near-black for
 *    anything drawn on top of SNOW; each icon then gets at most one colour from
 *    the accent palette. Five games are exempt because colour *is* their
 *    subject -- Cinnamon, Color Mix, Shape & Color and the two flags -- and
 *    each says so at the case.
 *
 * 3. **Fill the box, and stay in it.** ICON_HALF is 18 and the main mass
 *    should approach it -- but nothing may pass it, outline or highlight
 *    included: paging repaints only a tile's interior, from two pixels inside
 *    its frame, so anything drawn over the frame stays behind on the next
 *    page. test/host/launcher_icons_test.cpp checks every icon.
 *    Landscape tiles are 145x46 with the icon centred at (r.x + 24, r.y + 22),
 *    so the vertical budget binds: past cy +/- 22 the art leaves the tile, and
 *    past +/- 18 it crowds the rounded border.
 *
 * 4. **Two pixels minimum for a stroke, radius 4 for a rounded corner.** A
 *    single-pixel line on this panel breaks up and reads as an artefact. Use
 *    the stroke helpers rather than drawLine or drawFastHLine directly.
 *
 * 5. **Distinct silhouettes.** A player navigates this grid by shape. Three
 *    pairs were once the same picture: Fractions and Percent were both a white
 *    circle with a yellow wedge, Flags and State Flags the same flag in two
 *    colours, Tic-Tac-Toe and Whack A Mole both a white grid.
 *
 * 6. **Leave the text datum where you found it.** Cases that set MC_DATUM and
 *    returned without restoring TL_DATUM used to re-align whatever the launcher
 *    drew next. */

using namespace LauncherIconArt;

void drawLauncherIcon(Ui::Renderer& tft, LauncherIcon icon, const Rect& r,
                      uint16_t fill, int16_t cx, int16_t cy) {
    (void)r;
    switch (icon) {
        case LauncherIcon::TicTacToe:
            // A grid that has been played in. An empty lattice was Whack.
            plate(tft, cx, cy, 34, 34, snow());
            strokeV(tft, static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy - 15), 30, ink());
            strokeV(tft, static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 15), 30, ink());
            strokeH(tft, static_cast<int16_t>(cx - 15), static_cast<int16_t>(cy - 6), 30, ink());
            strokeH(tft, static_cast<int16_t>(cx - 15), static_cast<int16_t>(cy + 5), 30, ink());
            strokeDiag(tft, cx - 13, cy - 13, cx - 9, cy - 9, coral());
            strokeDiag(tft, cx - 9, cy - 13, cx - 13, cy - 9, coral());
            ring(tft, cx, cy, 4, ink());
            break;
        case LauncherIcon::Memory:
            // One card face-down, one turned over.
            tft.fillRoundRect(cx - 17, cy - 13, 16, 26, RADIUS, steel());
            strokeDiag(tft, cx - 14, cy - 7, cx - 5, cy + 6, snow());
            tft.fillRoundRect(cx + 1, cy - 15, 16, 26, RADIUS, snow());
            tft.fillCircle(cx + 9, cy - 2, 5, coral());
            break;
        case LauncherIcon::Math:
            // Plus over minus, the two operations the game asks for.
            plate(tft, cx, cy, 34, 32, snow());
            strokeH(tft, static_cast<int16_t>(cx - 12), static_cast<int16_t>(cy - 9), 12, ink());
            strokeV(tft, static_cast<int16_t>(cx - 7), static_cast<int16_t>(cy - 14), 12, ink());
            strokeH(tft, static_cast<int16_t>(cx), static_cast<int16_t>(cy + 7), 12, ink());
            break;
        case LauncherIcon::Multiplication:
            // A drawn cross, not the letter x, which blurred into Math's plus.
            plate(tft, cx, cy, 34, 32, snow());
            strokeDiag(tft, cx - 9, cy - 9, cx + 9, cy + 9, ink());
            strokeDiag(tft, cx + 9, cy - 9, cx - 9, cy + 9, ink());
            break;
        case LauncherIcon::Time:
            tft.fillCircle(cx, cy, 17, snow());
            for (uint8_t q = 0; q < 4; ++q) {
                const int16_t dx = (q == 1) ? 13 : (q == 3 ? -13 : 0);
                const int16_t dy = (q == 2) ? 13 : (q == 0 ? -13 : 0);
                tft.fillCircle(cx + dx, cy + dy, 2, ink());
            }
            strokeV(tft, cx, static_cast<int16_t>(cy - 10), 11, ink());
            strokeDiag(tft, cx, cy, cx + 8, cy + 5, coral());
            tft.fillCircle(cx, cy, 2, ink());
            break;
        case LauncherIcon::WhackAMole:
            // A mole in its hole. This and Tic-Tac-Toe were the same lattice.
            tft.fillCircle(cx - 2, cy - 2, 12, snow());
            tft.fillCircle(cx - 6, cy - 5, 2, ink());
            tft.fillCircle(cx + 3, cy - 5, 2, ink());
            tft.fillCircle(cx - 2, cy + 1, 3, coral());
            tft.fillRoundRect(cx - 18, cy + 5, 36, 12, RADIUS, ink());
            tft.fillRoundRect(cx + 6, cy - 18, 12, 7, 3, steel());
            strokeV(tft, static_cast<int16_t>(cx + 10), static_cast<int16_t>(cy - 12), 8, steel());
            break;
        case LauncherIcon::Cinnamon:
            /* Colour exemption (rule 2): four lit pads *are* the game. Three
             * sit back in a muted tint so the fourth reads as the flashing one. */
            /* Inside the icon box (rule 3), ring and all. The ring was radius
             * 10 round a pad at +10, which reached cy + 20 -- over the tile's
             * bevel and outline, which paging does not repaint -- so the
             * bottom of its rim stayed on the next page's tile. */
            tft.fillCircle(cx - 9, cy - 9, 7, Ui::shade(coral(), 55));
            tft.fillCircle(cx + 9, cy - 9, 7, Ui::shade(sky(), 55));
            tft.fillCircle(cx - 9, cy + 9, 7, Ui::shade(mint(), 55));
            tft.fillCircle(cx + 9, cy + 9, 7, amber());
            ring(tft, cx + 9, cy + 9, 9, snow());
            break;
        case LauncherIcon::Microku: {
            // One empty square left to solve. Its digits used to be font 1.
            plate(tft, cx, cy, 34, 34, snow());
            const int16_t cell[4][2] = {{-8, -8}, {8, -8}, {-8, 8}, {8, 8}};
            for (uint8_t i = 0; i < 4; ++i) {
                if (i == 2) continue;
                tft.fillRoundRect(static_cast<int16_t>(cx + cell[i][0] - 6),
                                  static_cast<int16_t>(cy + cell[i][1] - 6), 13, 13, 2,
                                  i == 1 ? amber() : ink());
            }
            strokeV(tft, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 15), 30, steel());
            strokeH(tft, static_cast<int16_t>(cx - 15), static_cast<int16_t>(cy - 1), 30, steel());
            break;
        }
        case LauncherIcon::ShapeColor:
            /* Colour exemption (rule 2): the game asks for "red circle", so the
             * tile has to carry shape and colour at once. */
            tft.fillCircle(cx - 9, cy - 7, 9, snow());
            tft.fillRoundRect(cx + 2, cy - 16, 16, 16, RADIUS, amber());
            // Its foot at cy + 18, the box's edge (rule 3); it was at + 19.
            Ui::drawTriangleShape(tft, cx, cy + 9, 9, coral(), true);
            break;
        case LauncherIcon::Counting:
            // A countable group, three over two, rather than a scatter.
            for (uint8_t i = 0; i < 3; ++i) {
                tft.fillCircle(static_cast<int16_t>(cx - 12 + i * 12), cy - 8, 5, snow());
            }
            for (uint8_t i = 0; i < 2; ++i) {
                tft.fillCircle(static_cast<int16_t>(cx - 6 + i * 12), cy + 6, 5,
                               i == 1 ? amber() : snow());
            }
            break;
        case LauncherIcon::Money:
            // Gold behind silver, milled rims, no font 1 denominations.
            tft.fillCircle(cx - 7, cy - 6, 11, amber());
            ring(tft, cx - 7, cy - 6, 7, Ui::shade(amber(), 65));
            tft.fillCircle(cx + 6, cy + 6, 11, snow());
            ring(tft, cx + 6, cy + 6, 7, steel());
            break;
        case LauncherIcon::Fractions:
            // A cut pie. Percent is the ring; the two used to be one picture.
            tft.fillCircle(cx, cy, 17, snow());
            tft.fillTriangle(cx, cy, cx, cy - 17, cx + 17, cy - 17, amber());
            tft.fillTriangle(cx, cy, cx + 17, cy - 17, cx + 17, cy, amber());
            strokeV(tft, cx, static_cast<int16_t>(cy - 17), 34, ink());
            strokeH(tft, static_cast<int16_t>(cx - 17), cy, 34, ink());
            break;
        case LauncherIcon::Maze:
            plate(tft, cx, cy, 36, 32, snow());
            strokeV(tft, static_cast<int16_t>(cx - 7), static_cast<int16_t>(cy - 16), 22, ink());
            strokeV(tft, static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 6), 22, ink());
            strokeH(tft, static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 6), 13, ink());
            strokeH(tft, static_cast<int16_t>(cx - 18), static_cast<int16_t>(cy + 5), 11, ink());
            tft.fillCircle(cx - 13, cy - 10, 3, coral());
            break;
        case LauncherIcon::Sort:
            /* Bars sorted short to long, horizontal. Scores is bars too, so the
             * axis is what separates them: a list against a chart. */
            for (uint8_t b = 0; b < 3; ++b) {
                tft.fillRoundRect(cx - 16, static_cast<int16_t>(cy - 14 + b * 11),
                                  static_cast<int16_t>(13 + b * 9), 8, 3,
                                  b == 2 ? amber() : snow());
            }
            break;
        case LauncherIcon::ColorMix:
            // Colour exemption (rule 2): the primaries are the subject.
            tft.fillCircle(cx - 8, cy - 6, 10, coral());
            tft.fillCircle(cx + 8, cy - 6, 10, sky());
            tft.fillCircle(cx, cy + 7, 10, amber());
            break;
        case LauncherIcon::SlidingPuzzle:
            // Three tiles and the gap that makes it slide.
            for (uint8_t i = 0; i < 3; ++i) {
                tft.fillRoundRect(static_cast<int16_t>(cx - 17 + (i % 2) * 18),
                                  static_cast<int16_t>(cy - 17 + (i / 2) * 18),
                                  16, 16, RADIUS, i == 0 ? amber() : snow());
            }
            tft.drawRoundRect(cx + 1, cy + 1, 16, 16, RADIUS, Ui::shade(snow(), 45));
            break;
        case LauncherIcon::OddOneOut:
            /* The odd one differs in shape as well as colour -- that is the
             * game, and shape survives on a red tile where colour does not. */
            for (uint8_t i = 0; i < 4; ++i) {
                const int16_t x = static_cast<int16_t>(cx - 12 + i * 8);
                if (i == 2) {
                    tft.fillRoundRect(x - 6, cy - 6, 13, 13, 3, amber());
                } else {
                    tft.fillCircle(x, cy, 5, snow());
                }
            }
            break;
        case LauncherIcon::Settings:
            Ui::drawGearIcon(tft, Rect{static_cast<int16_t>(cx - 17),
                                       static_cast<int16_t>(cy - 17), 34, 34}, snow(), fill);
            break;
        case LauncherIcon::WiFi:
            // Real arcs, not circles with their bottoms painted out.
            arcTop(tft, cx, cy + 9, 16, snow());
            arcTop(tft, cx, cy + 9, 10, snow());
            tft.fillCircle(cx, cy + 9, 4, snow());
            break;
        case LauncherIcon::ObjectAdd:
            tft.fillCircle(cx - 11, cy - 7, 7, snow());
            tft.fillCircle(cx - 11, cy + 8, 7, snow());
            tft.fillCircle(cx + 3, cy + 8, 7, amber());
            strokeH(tft, static_cast<int16_t>(cx + 5), static_cast<int16_t>(cy - 8), 13, snow());
            strokeV(tft, static_cast<int16_t>(cx + 10), static_cast<int16_t>(cy - 13), 13, snow());
            break;
        case LauncherIcon::FingerCount:
            // A hand with three up and a thumb across, not a bar chart.
            for (uint8_t f = 0; f < 4; ++f) {
                const bool up = f < 3;
                tft.fillRoundRect(static_cast<int16_t>(cx - 13 + f * 7),
                                  static_cast<int16_t>(up ? cy - 16 : cy - 5),
                                  6, static_cast<int16_t>(up ? 18 : 7), 3,
                                  up ? snow() : steel());
            }
            tft.fillRoundRect(cx - 14, cy + 1, 28, 13, RADIUS, snow());
            tft.fillRoundRect(cx + 10, cy - 2, 8, 8, RADIUS, snow());
            break;
        case LauncherIcon::Sequence:
            // A calendar page. It used to stack three font 1 day names.
            plate(tft, cx, cy + 1, 34, 30, snow());
            tft.fillRect(cx - 17, cy - 14, 34, 8, coral());
            strokeV(tft, static_cast<int16_t>(cx - 10), static_cast<int16_t>(cy - 18), 7, steel());
            strokeV(tft, static_cast<int16_t>(cx + 8), static_cast<int16_t>(cy - 18), 7, steel());
            for (uint8_t row = 0; row < 2; ++row) {
                for (uint8_t col = 0; col < 4; ++col) {
                    const bool today = (row == 1 && col == 2);
                    tft.fillRect(static_cast<int16_t>(cx - 13 + col * 7),
                                 static_cast<int16_t>(cy - 2 + row * 7), 5, 5,
                                 today ? amber() : ink());
                }
            }
            break;
        case LauncherIcon::NumberLine:
            strokeH(tft, static_cast<int16_t>(cx - 17), static_cast<int16_t>(cy + 6), 34, snow());
            for (uint8_t t = 0; t < 5; ++t) {
                strokeV(tft, static_cast<int16_t>(cx - 16 + t * 8),
                        static_cast<int16_t>(cy + 1), 6, snow());
            }
            tft.fillTriangle(cx + 8, cy + 2, cx + 2, cy - 8, cx + 14, cy - 8, amber());
            break;
        case LauncherIcon::Flag:
            /* Colour exemption (rule 2). A tricolour, so it cannot be taken for
             * the star field State Flags uses. */
            flagPole(tft, cx, cy);
            tft.fillRect(cx - 13, cy - 15, 9, 19, sky());
            tft.fillRect(cx - 4, cy - 15, 9, 19, snow());
            tft.fillRect(cx + 5, cy - 15, 9, 19, coral());
            break;
        case LauncherIcon::States:
            // Name the capital: a capital star on its map pin.
            tft.fillCircle(cx, cy - 3, 14, snow());
            tft.fillTriangle(cx - 7, cy + 7, cx + 7, cy + 7, cx, cy + 17, snow());
            fillStar(tft, cx, cy - 3, 11, amber());
            break;
        case LauncherIcon::Trace:
            // The letter, plus the guide dots the game makes a player follow.
            tft.setTextColor(snow(), fill);
            tft.setTextDatum(MC_DATUM);
            tft.drawString("A", cx - 6, cy - 1, Ui::Type::Display);
            tft.setTextDatum(TL_DATUM);
            for (int16_t d = 0; d < 16; d += 5) {
                tft.fillCircle(cx + 12, static_cast<int16_t>(cy - 13 + d), 2, amber());
            }
            break;
        case LauncherIcon::StateFlag:
            // Colour exemption (rule 2): a canton of stars, not the tricolour.
            flagPole(tft, cx, cy);
            tft.fillRect(cx - 13, cy - 15, 27, 19, sky());
            fillStar(tft, cx - 5, cy - 9, 6, snow());
            fillStar(tft, cx + 7, cy - 2, 5, snow());
            break;
        case LauncherIcon::StateMap:
            // An outline to identify: no flag, no pin, no star.
            tft.fillTriangle(cx - 17, cy - 12, cx + 6, cy - 15, cx + 2, cy + 2, snow());
            tft.fillTriangle(cx - 17, cy - 12, cx + 2, cy + 2, cx - 10, cy + 11, snow());
            tft.fillTriangle(cx + 2, cy + 2, cx + 17, cy - 5, cx + 8, cy + 16, snow());
            tft.fillTriangle(cx - 10, cy + 11, cx + 2, cy + 2, cx + 8, cy + 16, snow());
            break;
        case LauncherIcon::Percent:
            /* A progress ring, about three quarters round. Fractions is the cut
             * pie; these two used to be the same picture. */
            tft.fillCircle(cx, cy, 17, snow());
            tft.fillTriangle(cx, cy, cx, cy - 18, cx + 18, cy - 18, amber());
            tft.fillTriangle(cx, cy, cx + 18, cy - 18, cx + 18, cy + 18, amber());
            tft.fillTriangle(cx, cy, cx + 18, cy + 18, cx - 18, cy + 18, amber());
            tft.fillCircle(cx, cy, 9, fill);
            break;
        case LauncherIcon::GreWords:
            tft.fillRoundRect(cx - 10, cy - 9, 26, 24, RADIUS, steel());
            tft.fillRoundRect(cx - 16, cy - 15, 26, 24, RADIUS, snow());
            tft.setTextColor(ink(), snow());
            tft.setTextDatum(MC_DATUM);
            tft.drawString("Aa", cx - 3, cy - 3, Ui::Type::Text);
            tft.setTextDatum(TL_DATUM);
            break;
        case LauncherIcon::Dice:
            /* Two dice, the far one tucked behind. Both faces are real: a blank
             * square is the one thing a die never shows. */
            dieFace(tft, cx - 2, cy - 17, 19, 0b100000001, steel());
            dieFace(tft, cx - 17, cy - 3, 21, 0b101010101, snow());
            break;
        case LauncherIcon::CoinFlip:
            /* One coin face-on and one caught edge-on, which is what the game
             * draws mid-spin. The sliver used to reach cy + 24 and run over the
             * bottom of a landscape tile. */
            tft.fillCircle(cx + 4, cy - 1, 14, amber());
            ring(tft, cx + 4, cy - 1, 10, Ui::shade(amber(), 65));
            tft.fillRoundRect(cx - 16, cy - 9, 8, 18, RADIUS, Ui::shade(amber(), 130));
            break;
        case LauncherIcon::Elements:
            /* One cell out of the wall chart, drawn the way the chart draws it:
             * atomic number in the corner, symbol below, a family stripe along
             * the foot. Not a grid -- Tic-Tac-Toe, Memory and Sliding Puzzle
             * are already grids, and rule 5 is what keeps them apart. */
            tft.fillRoundRect(cx - 16, cy - 16, 32, 32, RADIUS, snow());
            tft.fillRect(cx - 14, cy + 8, 28, 6, mint());
            tft.setTextColor(ink(), snow());
            tft.setTextDatum(TL_DATUM);
            tft.drawString("8", cx - 12, cy - 13, Ui::Type::Caption);
            tft.setTextDatum(MC_DATUM);
            tft.drawString("O", cx + 1, cy - 1, Ui::Type::Display);
            tft.setTextDatum(TL_DATUM);
            break;
        case LauncherIcon::Piano:
            /* Three white keys with two black ones between them -- the
             * smallest shape that still reads as a keyboard rather than as a
             * bar chart or a grid. Rule 5: no other icon in this set is a row
             * of tall rectangles with short ones overlapping the tops. */
            tft.fillRect(cx - 18, cy - 12, 11, 24, snow());
            tft.fillRect(cx - 6, cy - 12, 11, 24, snow());
            tft.fillRect(cx + 6, cy - 12, 11, 24, snow());
            tft.drawRect(cx - 18, cy - 12, 11, 24, ink());
            tft.drawRect(cx - 6, cy - 12, 11, 24, ink());
            tft.drawRect(cx + 6, cy - 12, 11, 24, ink());
            tft.fillRect(cx - 10, cy - 12, 7, 15, ink());
            tft.fillRect(cx + 2, cy - 12, 7, 15, ink());
            break;
        case LauncherIcon::Chess:
            /* A checkerboard corner with one piece standing on it. Rule 5: the
             * existing grid icons (Tic-Tac-Toe, Memory, Sliding Puzzle) are
             * all uniform cells, and none of them has a disc sitting on top. */
            for (int8_t row = 0; row < 4; ++row) {
                for (int8_t col = 0; col < 4; ++col) {
                    if (((row + col) & 1) == 0) continue;
                    tft.fillRect(cx - 16 + col * 8, cy - 16 + row * 8, 8, 8, snow());
                }
            }
            tft.drawRect(cx - 16, cy - 16, 32, 32, ink());
            tft.fillCircle(cx + 4, cy + 4, 7, amber());
            tft.drawCircle(cx + 4, cy + 4, 7, ink());
            break;
        case LauncherIcon::SeaBattle:
            /* A grid of open sea with one shot landed in it. Rule 5: the other
             * grid icons (Tic-Tac-Toe, Memory, Sliding Puzzle, Chess) are all
             * uniform light cells; this one is a dark field with a rule over
             * it, so it reads as water rather than as a board. */
            tft.fillRect(cx - 16, cy - 16, 32, 32, ink());
            for (int8_t i = 1; i < 4; ++i) {
                tft.drawFastHLine(cx - 16, cy - 16 + i * 8, 32, snow());
                tft.drawFastVLine(cx - 16 + i * 8, cy - 16, 32, snow());
            }
            tft.drawRect(cx - 16, cy - 16, 32, 32, snow());
            tft.fillCircle(cx + 4, cy - 4, 3, amber());
            tft.fillCircle(cx - 8, cy + 8, 3, snow());
            break;
        case LauncherIcon::Cursive: {
            /* A cursive lowercase i, on its writing line.
             *
             * The shape is the REAL letterform, not an impression of one: the
             * points are the cursive 'i' out of CursiveGlyphData.cpp, scaled
             * into the tile. The game teaches that letter and the tile is a
             * picture of it, which is the same reason About derives its game
             * list rather than restating it. If the letterforms are ever
             * regenerated and the 'i' changes, these want recomputing --
             * tools/gen_cursive_glyphs.py prints the table.
             *
             * The DOT is placed rather than derived, and that is deliberate.
             * At true typographic distance the body of an 'i' fills the lower
             * fifth of the tile and the dot floats alone at the top; an icon
             * is a mark, not a type specimen, so the body is scaled to fill
             * the tile and the dot sits just above it.
             *
             * Rule 5: Trace's icon is an upright printed A beside a column of
             * guide dots. This is one slanted joined stroke with a dot, so the
             * two read as print and handwriting rather than as the same game
             * twice. */
            static constexpr int8_t I_PATH[][2] = {
                {-16, 15}, {-11, 12}, {-7, 9}, {-2, 6}, {2, 2},
                {6, -2}, {7, -1}, {4, 4}, {1, 9}, {1, 14},
                {6, 15}, {11, 13}, {16, 10},
            };
            constexpr uint8_t I_POINTS = sizeof(I_PATH) / sizeof(I_PATH[0]);
            tft.drawFastHLine(cx - 18, cy + 18, 36, ink());
            for (uint8_t i = 0; i + 1 < I_POINTS; ++i) {
                const int16_t x0 = static_cast<int16_t>(cx + I_PATH[i][0]);
                const int16_t y0 = static_cast<int16_t>(cy + I_PATH[i][1]);
                const int16_t x1 = static_cast<int16_t>(cx + I_PATH[i + 1][0]);
                const int16_t y1 = static_cast<int16_t>(cy + I_PATH[i + 1][1]);
                /* Two passes a pixel apart: a one-pixel script stroke
                 * disappears against a saturated tile. */
                tft.drawLine(x0, y0, x1, y1, snow());
                tft.drawLine(x0 + 1, y0, x1 + 1, y1, snow());
            }
            tft.fillCircle(static_cast<int16_t>(cx + 12),
                           static_cast<int16_t>(cy - 13), 3, amber());
            break;
        }
        case LauncherIcon::Likho: {
            /* Hindi's first letter, ka: the game's own strokes for it
             * (tools/gen_likho_glyphs.py --icon), with the line on top, which
             * is written last, in the accent. Trace is an A beside dots and
             * Cursive a slanted line; this is a letter hung from a line. */
            static constexpr int8_t KA[][2] = {
                {-4, -4}, {-7, -5}, {-11, -3}, {-13, 1}, {-12, 4}, {-10, 5}, {-6, 6}, {-3, 5}, {0, 2},
                {0, 0}, {3, -3}, {6, -5}, {8, -5}, {11, -3}, {12, -1}, {12, 2}, {7, 8},
            };
            constexpr uint8_t POINTS = sizeof(KA) / sizeof(KA[0]);
            for (uint8_t i = 0; i + 1 < POINTS; ++i) {
                const float piece[5] = {cx + KA[i][0] + 1.5f, cy + KA[i][1] + 2.5f,
                                        cx + KA[i + 1][0] + 1.5f, cy + KA[i + 1][1] + 2.5f, 1.4f};
                if (tft.drawCapsulesArt(piece, 1, snow())) continue;
                tft.drawWideLine(cx + KA[i][0] + 1, cy + KA[i][1] + 2, cx + KA[i + 1][0] + 1,
                                 cy + KA[i + 1][1] + 2, true, snow());
            }
            tft.fillRect(cx, cy - 10, 3, 26, snow());
            tft.fillRect(cx - 16, cy - 13, 34, 3, amber());
            break;
        }
        case LauncherIcon::Ludo:
            /* The board's cross, home in the middle in the one accent, and
             * two tokens on their way round. Rule 5: Math's plus is ink drawn
             * ON a plate; this cross IS the silhouette, arms to the edge of
             * the box, so the two do not read as the same sign. */
            tft.fillRect(cx - 7, cy - 18, 14, 36, snow());
            tft.fillRect(cx - 18, cy - 7, 36, 14, snow());
            tft.fillRect(cx - 5, cy - 5, 10, 10, amber());
            tft.fillCircle(cx - 12, cy, 3, ink());
            tft.fillCircle(cx, cy + 12, 3, ink());
            break;
        case LauncherIcon::Backgammon:
            /* Two points, one hanging from the top edge and one standing on
             * the bottom, and a checker in the one accent. Rule 5: Chess is a
             * checkerboard corner and Ludo a cross; nothing else on the grid
             * is two long opposing triangles. */
            tft.fillTriangle(cx - 16, cy - 18, cx - 2, cy - 18, cx - 9, cy + 10, snow());
            tft.fillTriangle(cx + 2, cy + 18, cx + 16, cy + 18, cx + 9, cy - 10, snow());
            tft.fillCircle(cx + 9, cy + 11, 5, amber());
            tft.drawCircle(cx + 9, cy + 11, 5, ink());
            break;
        case LauncherIcon::Go:
            /* A corner of a go board: a three-by-three of grid with one black
             * stone and one white, the white in the accent. Rule 5: Chess is
             * a checkerboard, Ludo a cross, Backgammon two triangles; nothing
             * else on the grid is lines with round stones on them. */
            for (int8_t i = -1; i <= 1; ++i) {
                strokeH(tft, static_cast<int16_t>(cx - 17), static_cast<int16_t>(cy + i * 12 - 1),
                        34, snow());
                tft.fillRect(static_cast<int16_t>(cx + i * 12 - 1), static_cast<int16_t>(cy - 17),
                             2, 34, snow());
            }
            tft.fillCircle(cx - 12, cy - 12, 6, ink());
            tft.drawCircle(cx - 12, cy - 12, 6, snow());
            tft.fillCircle(cx + 12, cy + 12, 6, amber());
            tft.drawCircle(cx + 12, cy + 12, 6, ink());
            tft.fillCircle(cx, cy, 6, snow());
            tft.drawCircle(cx, cy, 6, ink());
            break;
        case LauncherIcon::Space:
            /* A ringed planet, with one star to say which sky. Rule 5: the
             * other discs in this set are a coin (solid amber, with an
             * edge-on sliver beside it) and two pie charts with wedges taken
             * out; nothing else has a band running THROUGH it, which is what
             * makes this one readable at a glance. Rule 2: snow body, one
             * accent, and the ring in the quiet second solid. */
            tft.fillCircle(cx, cy, 12, snow());
            ellipseRing(tft, cx, cy, 18, 6, -20, steel());
            fillStar(tft, static_cast<int16_t>(cx - 13), static_cast<int16_t>(cy - 13),
                     4, amber());
            break;
        case LauncherIcon::Roman:
            /* IV carved on a tablet -- the strokes, not the letters, so it is
             * geometry like the rest of the set rather than a font. Rule 5:
             * Math's plate carries a plus over a minus and Multiplication's a
             * single cross; a serifed upright beside a V is neither. */
            plate(tft, cx, cy, 34, 32, snow());
            strokeV(tft, static_cast<int16_t>(cx - 11), static_cast<int16_t>(cy - 10), 20, ink());
            strokeH(tft, static_cast<int16_t>(cx - 14), static_cast<int16_t>(cy - 10), 8, ink());
            strokeH(tft, static_cast<int16_t>(cx - 14), static_cast<int16_t>(cy + 8), 8, ink());
            strokeDiag(tft, cx - 1, cy - 10, cx + 5, cy + 9, ink());
            strokeDiag(tft, cx + 12, cy - 10, cx + 6, cy + 9, ink());
            break;
        case LauncherIcon::PencilMath:
            /* Pencil Math: a sum written on a sheet -- a plus, two digits over
             * a rule, two under it -- and an amber pencil across the sheet's
             * corner, point down, with an ink point and an ink ferrule. Rule
             * 5: Math's plate is a bare plus over a minus; the pencil is what
             * this game is about, and nothing else in the set has one. The
             * sheet sits up and left so the pencil's point does not land on
             * the digits. */
            plate(tft, static_cast<int16_t>(cx - 5), static_cast<int16_t>(cy - 4), 26, 26, snow());
            strokeH(tft, static_cast<int16_t>(cx - 16), static_cast<int16_t>(cy - 9), 7, ink());
            strokeV(tft, static_cast<int16_t>(cx - 13), static_cast<int16_t>(cy - 12), 7, ink());
            strokeV(tft, static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy - 13), 8, ink());
            strokeV(tft, static_cast<int16_t>(cx + 0), static_cast<int16_t>(cy - 13), 8, ink());
            strokeH(tft, static_cast<int16_t>(cx - 16), static_cast<int16_t>(cy - 2), 19, ink());
            strokeV(tft, static_cast<int16_t>(cx - 6), static_cast<int16_t>(cy + 1), 6, ink());
            strokeV(tft, static_cast<int16_t>(cx + 0), static_cast<int16_t>(cy + 1), 6, ink());
            // The body: a parallelogram from the top end (17,-6)/(12,-10)
            // down to (10,7)/(5,3), as two triangles.
            tft.fillTriangle(cx + 17, cy - 6, cx + 12, cy - 10, cx + 5, cy + 3, amber());
            tft.fillTriangle(cx + 17, cy - 6, cx + 5, cy + 3, cx + 10, cy + 7, amber());
            // The ferrule, a band across the top end.
            tft.fillTriangle(cx + 17, cy - 6, cx + 12, cy - 10, cx + 11, cy - 7, ink());
            tft.fillTriangle(cx + 17, cy - 6, cx + 11, cy - 7, cx + 16, cy - 3, ink());
            // The point.
            tft.fillTriangle(cx + 10, cy + 7, cx + 5, cy + 3, cx + 4, cy + 13, ink());
            break;
        case LauncherIcon::Signs:
            /* The ASL "L": index finger up, thumb out, the rest folded. Rule 5:
             * Finger Counting is three fingers up with the thumb ACROSS the
             * palm; one finger and a thumb at a right angle is a different
             * silhouette, and it is a real letter of the alphabet the game
             * teaches. The folded knuckles are the INK detail, the cuff the
             * one accent. */
            tft.fillRoundRect(cx - 10, cy - 18, 7, 22, 3, snow());
            tft.fillRoundRect(cx - 12, cy - 4, 20, 18, RADIUS, snow());
            tft.fillRoundRect(cx + 2, cy - 2, 16, 7, 3, snow());
            strokeH(tft, static_cast<int16_t>(cx - 3), static_cast<int16_t>(cy + 3), 9, ink());
            strokeH(tft, static_cast<int16_t>(cx - 3), static_cast<int16_t>(cy + 8), 9, ink());
            tft.fillRoundRect(cx - 12, cy + 14, 20, 4, 2, amber());
            break;
        case LauncherIcon::Circuits:
            /* One loop of wire with a lit bulb at the top and a cell at the
             * bottom. Colour exemption (rule 2): the bulb is lit, and that
             * it is lit is the subject. */
            for (uint8_t k = 0; k < 3; ++k) {
                tft.drawRoundRect(static_cast<int16_t>(cx - 17 + k), static_cast<int16_t>(cy - 9 + k),
                                  static_cast<int16_t>(34 - 2 * k), static_cast<int16_t>(24 - 2 * k),
                                  static_cast<int16_t>(RADIUS - k > 1 ? RADIUS - k : 1), snow());
            }
            tft.fillRect(cx - 2, cy + 11, 4, 5, fill);
            tft.fillRect(cx - 4, cy + 8, 2, 11, snow());
            tft.fillRect(cx + 2, cy + 10, 3, 7, snow());
            tft.fillCircle(cx, cy - 8, 9, fill);
            tft.fillCircle(cx, cy - 8, 7, amber());
            break;
        case LauncherIcon::WordSearch:
            /* A square of letters with one word ringed across its middle row:
             * the letters are ink dots at this size, the ring the one accent. */
            tft.fillRoundRect(cx - 17, cy - 17, 34, 34, RADIUS, snow());
            tft.fillRoundRect(cx - 15, cy - 5, 30, 10, 5, amber());
            for (int8_t r = -1; r <= 1; ++r) {
                for (int8_t c = -1; c <= 1; ++c) {
                    tft.fillRect(static_cast<int16_t>(cx + c * 10 - 2), static_cast<int16_t>(cy + r * 10 - 2),
                                 4, 4, ink());
                }
            }
            break;
        case LauncherIcon::Mancala:
            /* The board seen from above: a long tray, a store at each end,
             * two rows of three pits, and seeds in two of them in the one
             * accent. Rule 5: Go is lines with stones on them and Microku a
             * grid of squares; nothing else is round hollows in a tray. */
            plate(tft, cx, cy, 36, 26, snow());
            tft.fillRoundRect(static_cast<int16_t>(cx - 15), static_cast<int16_t>(cy - 9),
                              5, 18, 2, ink());
            tft.fillRoundRect(static_cast<int16_t>(cx + 10), static_cast<int16_t>(cy - 9),
                              5, 18, 2, ink());
            for (int8_t col = -1; col <= 1; ++col) {
                const int16_t x = static_cast<int16_t>(cx + col * 6);
                const bool seeded = col == 0;
                tft.fillCircle(x, static_cast<int16_t>(cy - 5), 2, seeded ? amber() : ink());
                tft.fillCircle(x, static_cast<int16_t>(cy + 5), 2, col == 1 ? amber() : ink());
            }
            break;
        case LauncherIcon::Mosaic: {
            /* Colour exemption (rule 2): four tiles in four hues are the game,
             * like Cinnamon's pads. Rule 5: Cinnamon is four loose discs and
             * Microku a square plate; four square tiles on a round snow plate
             * is neither. The tile block's corner is 11 out on each axis, 15.6
             * on the diagonal, inside the plate's 17. */
            tft.fillCircle(cx, cy, 17, snow());
            const uint16_t hue[4] = {sky(), amber(), coral(), mint()};
            for (uint8_t k = 0; k < 4; ++k) {
                const int16_t x = static_cast<int16_t>(k % 2 ? cx + 1 : cx - 11);
                const int16_t y = static_cast<int16_t>(k / 2 ? cy + 1 : cy - 11);
                tft.fillRoundRect(x, y, 10, 10, 2, hue[k]);
            }
            break;
        }
        case LauncherIcon::Mirabble: {
            /* A rack of letter tiles with the middle one lifted off it, in
             * the accent, on its way to the board. Rule 5: Sliding Puzzle is
             * three tiles in a square with a gap; nothing else stands blocks
             * on a shelf. The letters are strokes, as Roman's are. */
            tft.fillRoundRect(cx - 18, cy + 10, 36, 7, RADIUS, snow());
            const int16_t tx[2] = {static_cast<int16_t>(cx - 17), static_cast<int16_t>(cx + 6)};
            for (uint8_t i = 0; i < 2; ++i) {
                tft.fillRoundRect(tx[i], cy - 4, 11, 13, 2, snow());
            }
            // L on the left tile, T on the right.
            strokeV(tft, static_cast<int16_t>(tx[0] + 3), static_cast<int16_t>(cy - 2), 8, ink());
            strokeH(tft, static_cast<int16_t>(tx[0] + 3), static_cast<int16_t>(cy + 5), 6, ink());
            strokeH(tft, static_cast<int16_t>(tx[1] + 2), static_cast<int16_t>(cy - 2), 7, ink());
            strokeV(tft, static_cast<int16_t>(tx[1] + 4), static_cast<int16_t>(cy - 2), 9, ink());
            // The lifted tile: an I.
            tft.fillRoundRect(cx - 6, cy - 18, 12, 14, 2, amber());
            strokeH(tft, static_cast<int16_t>(cx - 3), static_cast<int16_t>(cy - 15), 6, ink());
            strokeV(tft, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 15), 8, ink());
            strokeH(tft, static_cast<int16_t>(cx - 3), static_cast<int16_t>(cy - 8), 6, ink());
            break;
        }
        case LauncherIcon::MicroPoly:
            /* A little house on its lot and a gold coin beside it: buying and
             * building. Rule 5: nothing else on the grid is a roof; the
             * people of Profiles are circles, the board games are boards. */
            tft.fillTriangle(cx - 18, cy - 1, cx + 6, cy - 1, cx - 6, cy - 16, snow());
            tft.fillRect(cx - 15, cy - 1, 18, 17, snow());
            tft.fillRect(cx - 9, cy + 6, 6, 10, ink());
            tft.fillCircle(cx + 11, cy + 10, 7, amber());
            tft.drawCircle(cx + 11, cy + 10, 7, ink());
            strokeV(tft, static_cast<int16_t>(cx + 10), static_cast<int16_t>(cy + 6), 9, ink());
            break;
        case LauncherIcon::Spanish:
            /* A speech bubble holding an n with its tilde -- the one letter
             * that says Spanish on sight. Rule 5: no other icon in the set is
             * a bubble with a tail; GRE Words, the other vocabulary game, is
             * two stacked cards. Rule 2: snow bubble, ink letter, the tilde
             * the one accent. */
            tft.fillRoundRect(cx - 17, cy - 16, 34, 26, RADIUS + 2, snow());
            tft.fillTriangle(cx - 10, cy + 8, cx - 1, cy + 8, cx - 13, cy + 17, snow());
            tft.setTextColor(ink(), snow());
            tft.setTextDatum(MC_DATUM);
            tft.drawString("n", cx, cy + 1, Ui::Type::Display);
            tft.setTextDatum(TL_DATUM);
            for (int8_t k = 0; k < 2; ++k) {
                tft.drawLine(cx - 7, cy - 7 + k, cx - 4, cy - 11 + k, amber());
                tft.drawLine(cx - 4, cy - 11 + k, cx + 3, cy - 7 + k, amber());
                tft.drawLine(cx + 3, cy - 7 + k, cx + 6, cy - 11 + k, amber());
            }
            break;
        case LauncherIcon::Crossword: {
            /* Three words of loose squares: one across, two down through it,
             * the crossing they share in the one accent. Rule 5: Microku and
             * Word Search are squares and letters on a plate; this is the
             * only icon with no plate, its silhouette the words themselves. */
            constexpr int16_t PITCH = 9, CELL = 7;
            const uint8_t squares[][2] = {
                {1, 0}, {1, 1}, {1, 2}, {1, 3},      // across, on the second row
                {0, 2}, {2, 2}, {3, 2},              // down the third column
                {2, 0}, {3, 0},                      // down the first
            };
            for (const auto& s : squares) {
                const bool cross = s[0] == 1 && s[1] == 2;
                tft.fillRoundRect(static_cast<int16_t>(cx - 17 + s[1] * PITCH),
                                  static_cast<int16_t>(cy - 17 + s[0] * PITCH), CELL, CELL, 2,
                                  cross ? amber() : snow());
            }
            break;
        }
        case LauncherIcon::Botany:
            /* A seedling with its first flower, standing in a mound of soil.
             * Rule 5: nothing else in the set grows -- the only other green
             * thing is a leaf-free tile colour, and no icon has a stem with
             * leaves off it. Rule 2: snow stem and leaves, the soil in the
             * quiet second solid, and the flower the one accent. */
            tft.fillRoundRect(cx - 15, cy + 9, 30, 9, RADIUS, steel());
            strokeV(tft, static_cast<int16_t>(cx - 1), static_cast<int16_t>(cy - 9), 18, snow());
            tft.fillTriangle(cx, cy + 4, cx - 16, cy - 6, cx - 6, cy - 6, snow());
            tft.fillTriangle(cx, cy + 4, cx - 16, cy - 6, cx - 12, cy + 3, snow());
            tft.fillTriangle(cx, cy + 8, cx + 16, cy - 1, cx + 6, cy - 1, snow());
            tft.fillTriangle(cx, cy + 8, cx + 16, cy - 1, cx + 12, cy + 7, snow());
            tft.fillCircle(cx, cy - 12, 6, amber());
            tft.fillCircle(cx, cy - 12, 2, ink());
            break;
        case LauncherIcon::HumanBody:
            /* A whole figure -- head, body, arms apart, two legs -- with a
             * heart on its chest. Rule 5: Profiles is two head-and-shoulders
             * busts, round all over; this is the only icon in the set with
             * limbs. Rule 2: a snow figure, the heart the one accent. */
            tft.fillCircle(cx, cy - 13, 5, snow());
            tft.fillRoundRect(cx - 7, cy - 7, 14, 16, RADIUS, snow());
            tft.fillRoundRect(cx - 14, cy - 6, 5, 14, 2, snow());
            tft.fillRoundRect(cx + 9, cy - 6, 5, 14, 2, snow());
            tft.fillRoundRect(cx - 6, cy + 7, 5, 11, 2, snow());
            tft.fillRoundRect(cx + 1, cy + 7, 5, 11, 2, snow());
            tft.fillCircle(cx, cy - 2, 2, coral());
            tft.fillCircle(cx + 4, cy - 2, 2, coral());
            tft.fillTriangle(cx - 2, cy - 1, cx + 6, cy - 1, cx + 2, cy + 4, coral());
            break;
        case LauncherIcon::Animals:
            /* A paw print: four toes over a pad. Rule 5: nothing else in the
             * set is a cluster of loose blobs round a bigger one -- Cinnamon
             * is four equal pads in a square, Mosaic four tiles on a plate.
             * Rule 2: snow alone; the shape is the whole message. Toes reach
             * 18 out and 17 up, the pad 15 down, all inside ICON_HALF, with
             * three pixels or more between any two blobs so the toes read as
             * toes rather than one cloud. */
            tft.fillCircle(cx - 14, cy - 2, 4, snow());
            tft.fillCircle(cx - 6, cy - 12, 5, snow());
            tft.fillCircle(cx + 6, cy - 12, 5, snow());
            tft.fillCircle(cx + 14, cy - 2, 4, snow());
            tft.fillCircle(cx, cy + 7, 8, snow());
            tft.fillCircle(cx - 6, cy + 9, 6, snow());
            tft.fillCircle(cx + 6, cy + 9, 6, snow());
            break;
        case LauncherIcon::MixBag:
            /* An open bag with a different shape coming out of each part of
             * its mouth, and a question on its front. Rule 5: no other icon
             * is a sack. The shapes and the bag's mouth stay inside
             * ICON_HALF. */
            tft.fillTriangle(cx - 11, cy - 2, cx + 11, cy - 2, cx - 16, cy + 12, snow());
            tft.fillTriangle(cx + 11, cy - 2, cx - 16, cy + 12, cx + 16, cy + 12, snow());
            tft.fillRoundRect(cx - 16, cy + 4, 33, 14, 6, snow());
            tft.fillRoundRect(cx - 12, cy - 4, 25, 5, 2, steel());
            tft.fillCircle(cx - 9, cy - 12, 5, coral());
            tft.fillRoundRect(cx - 1, cy - 18, 9, 11, 2, amber());
            tft.fillTriangle(cx + 9, cy - 7, cx + 17, cy - 7, cx + 13, cy - 15, sky());
            {
                static constexpr int8_t MARK[][2] = {{-5, 6}, {-4, 5}, {-3, 4}, {-2, 4}, {-1, 4}, {0, 4}, {1, 4}, {2, 5},
                                                     {3, 6}, {3, 7}, {2, 8}, {1, 9}, {0, 10}, {0, 11}, {0, 14}};
                for (const auto& m : MARK) tft.fillRect(cx + m[0], cy + m[1], 2, 2, ink());
            }
            break;
        case LauncherIcon::BodySystems: {
            /* A heart with its beat drawn across it. Rule 5: Human Body's
             * heart is a speck on a figure; here it is the whole icon, and
             * the line runs out of it on both sides, which no other has.
             * Rule 2: coral, and snow for the beat. */
            tft.fillCircle(cx - 7, cy - 5, 8, coral());
            tft.fillCircle(cx + 7, cy - 5, 8, coral());
            tft.fillTriangle(cx - 14, cy, cx + 14, cy, cx, cy + 15, coral());
            static constexpr int8_t BEAT[] = {-18, 1, -8, 1, -4, -7, 2, 8, 6, 1, 18, 1};
            for (uint8_t i = 0; i + 3 < sizeof(BEAT); i += 2) {
                for (int8_t k = 0; k < 3; ++k) {
                    tft.drawLine(cx + BEAT[i], cy + BEAT[i + 1] + k, cx + BEAT[i + 2], cy + BEAT[i + 3] + k, snow());
                }
            }
            break;
        }
        case LauncherIcon::Profiles:
            tft.fillCircle(cx - 7, cy - 6, 6, snow());
            tft.fillCircle(cx - 7, cy + 8, 10, snow());
            tft.fillRect(cx - 18, cy + 9, 23, 9, fill);
            tft.fillCircle(cx + 8, cy - 4, 5, amber());
            tft.fillCircle(cx + 8, cy + 8, 9, amber());
            tft.fillRect(cx, cy + 9, 18, 9, fill);
            break;
        case LauncherIcon::Scores:
            // A vertical chart with a gold leader. Sort is the horizontal list.
            for (uint8_t b = 0; b < 3; ++b) {
                const int16_t h = static_cast<int16_t>(10 + b * 8);
                tft.fillRoundRect(static_cast<int16_t>(cx - 16 + b * 11),
                                  static_cast<int16_t>(cy + 14 - h), 10, h, 3,
                                  b == 2 ? amber() : snow());
            }
            break;
        case LauncherIcon::About:
            tft.fillCircle(cx, cy, 17, snow());
            tft.setTextColor(ink(), snow());
            tft.setTextDatum(MC_DATUM);
            tft.drawString("i", cx, cy + 1, Ui::Type::Display);
            tft.setTextDatum(TL_DATUM);
            break;
        case LauncherIcon::SystemInfo:
            // A screen with a heartbeat on it: diagnostics, not a slideshow.
            plate(tft, cx, cy - 2, 36, 26, snow());
            tft.fillRect(cx - 4, cy + 11, 8, 4, steel());
            tft.fillRoundRect(cx - 11, cy + 14, 22, 4, 2, steel());
            strokeH(tft, static_cast<int16_t>(cx - 14), static_cast<int16_t>(cy - 2), 6, coral());
            strokeDiag(tft, cx - 8, cy - 2, cx - 5, cy - 9, coral());
            strokeDiag(tft, cx - 5, cy - 9, cx - 1, cy + 5, coral());
            strokeDiag(tft, cx - 1, cy + 5, cx + 3, cy - 2, coral());
            strokeH(tft, static_cast<int16_t>(cx + 3), static_cast<int16_t>(cy - 2), 11, coral());
            break;

        /* Two devices facing each other with a signal arc between them: the
         * tile is about other consoles in the room, not about this one, so it
         * is deliberately not another Bluetooth rune -- that glyph already
         * means "my beacon is on" in the header. */
        case LauncherIcon::Nearby:
            tft.drawRoundRect(cx - 17, cy - 8, 10, 17, 2, TFT_WHITE);
            tft.drawRoundRect(cx + 8, cy - 8, 10, 17, 2, TFT_WHITE);
            tft.fillRect(cx - 15, cy - 6, 6, 9, Ui::rgb(120, 200, 255));
            tft.fillRect(cx + 10, cy - 6, 6, 9, Ui::rgb(120, 200, 255));
            for (int8_t i = 0; i < 3; ++i) {
                const int16_t r = static_cast<int16_t>(2 + i * 2);
                tft.drawCircle(cx, cy + 2, r, Ui::rgb(255, 226, 90));
            }
            break;

        case LauncherIcon::Progress:
            /* A hill, the way up it, and a flag at the top. Rule 5: Scores is
             * a chart, and this is about how far somebody has come. */
            tft.fillTriangle(cx - 17, cy + 14, cx + 17, cy + 14, cx, cy - 5, snow());
            tft.fillRect(cx - 1, cy - 16, 3, 13, steel());
            tft.fillTriangle(cx + 2, cy - 16, cx + 2, cy - 6, cx + 14, cy - 11, amber());
            for (uint8_t i = 0; i < 4; ++i) {
                tft.fillRect(static_cast<int16_t>(cx - 10 + i * 4 - (i & 1) * 2),
                             static_cast<int16_t>(cy + 10 - i * 4), 3, 3, ink());
            }
            break;
        case LauncherIcon::GroupGames:
            /* A television, and three heads in front of it. Rule 5: System
             * Info's screen is on a stand with nobody there. */
            plate(tft, cx, static_cast<int16_t>(cy - 7), 36, 22, snow());
            tft.fillRect(cx - 15, cy - 15, 30, 14, ink());
            fillStar(tft, cx, static_cast<int16_t>(cy - 8), 6, amber());
            for (int8_t i = -1; i <= 1; ++i) {
                const int16_t hx = static_cast<int16_t>(cx + i * 12);
                tft.fillCircle(hx, cy + 10, 4, fill);
                tft.fillCircle(hx, cy + 10, 3, snow());
                tft.fillRoundRect(hx - 5, cy + 14, 11, 4, 2, snow());
            }
            break;
        case LauncherIcon::Expansions:
            /* A memory card, its corner cut and its contacts along the top,
             * and a game coming off it: a small tile with a face. Rule 5:
             * Memory's two cards are playing cards, whole and side by side,
             * System Info is a screen on a stand, and a die's dots on the
             * tile would be Dice. No play arrow: this tile lists what a card
             * brought and starts nothing. The gap round the small tile is
             * this tile's own colour. */
            tft.fillRoundRect(cx - 17, cy - 17, 26, 32, RADIUS, snow());
            tft.fillTriangle(cx, cy - 17, cx + 8, cy - 17, cx + 8, cy - 9, fill);
            for (uint8_t i = 0; i < 3; ++i) {
                tft.fillRect(static_cast<int16_t>(cx - 13 + i * 5), cy - 13, 3, 6, ink());
            }
            tft.fillRoundRect(cx - 4, cy - 4, 22, 22, RADIUS, fill);
            tft.fillRoundRect(cx - 2, cy - 2, 20, 20, RADIUS, amber());
            tft.fillRect(cx + 2, cy + 3, 3, 4, ink());
            tft.fillRect(cx + 11, cy + 3, 3, 4, ink());
            tft.fillRect(cx + 2, cy + 9, 2, 2, ink());   // the smile, end to end
            tft.fillRect(cx + 3, cy + 10, 2, 3, ink());
            tft.fillRect(cx + 4, cy + 11, 8, 3, ink());
            tft.fillRect(cx + 11, cy + 10, 2, 3, ink());
            tft.fillRect(cx + 12, cy + 9, 2, 2, ink());
            break;
    }
}
