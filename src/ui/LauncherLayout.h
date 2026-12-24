// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "hal/Board.h"
#include "ui/HeaderLayout.h"
#include "ui/Ui.h"

namespace LauncherLayout {

Rect topBarSettingsRect(int16_t screenW);
/* Mute/unmute, right of the padlock and the same size. See Ui::CONTROL_H. */
Rect topBarSpeakerRect(int16_t screenW);
/* The phone control, right of the speaker and the same size, where phones are
 * offered (hal/PhoneLink.h). An empty rect anywhere they are not, and nothing
 * then moves to make room for it. The launcher, the player picker and the
 * first-time setup have it in the same place: after the speaker. */
Rect topBarPhoneRect(int16_t screenW);
Rect phoneRect(Board::LayoutMode mode, int16_t screenW);
Rect pickerPhoneRect(int16_t screenW, int16_t screenH);
Rect setupPhoneRect(int16_t screenW);
/* The rotation lock, the last of the controls: after the phone where phones
 * are offered, after the speaker where they are not. Only on a device whose
 * pose can turn the screen (hal/DevicePose.h); an empty rect everywhere else,
 * every ESP32 board among them, and nothing then moves to make room for it. */
Rect topBarRotateRect(int16_t screenW);
Rect rotateRect(Board::LayoutMode mode, int16_t screenW);
Rect pickerRotateRect(int16_t screenW, int16_t screenH);
Rect setupRotateRect(int16_t screenW);

/* The shared top bar's two left-hand controls. Home has always been there;
 * Lock sits beside it, which is why the home slot narrowed from 42px to 32px
 * -- the title's right edge is pinned by the status cluster, so every pixel
 * the lock takes comes out of the title. Drawing and hit testing both read
 * these, so the glyph and its target cannot drift apart. */
Rect topBarHomeRect();
Rect topBarLockRect(int16_t screenW);
/** Where the top bar's title may start: clear of Home and the padlock. */
int16_t topBarTitleLeft(int16_t screenW);

/* THE LAUNCHER'S HEADER IS ONE RULE, HeaderLayout::layout() (issue 207): the
 * brand and who is playing at the left, then a thin line, then straight
 * columns of signs from the right edge, one gap between them. Which signs
 * there are is asked of the console here; how wide the time, the battery, the
 * name and the console's ID are is what the launcher last measured
 * (setHeaderMeasures(), before it draws). Drawing, every press, the d-pad's
 * selector, the host's icons, the tour and the notice read the one answer. */
struct HeaderMeasures {
    int16_t timeW = HeaderLayout::TIME_MOST;
    int16_t batteryW = 0;
    int16_t nameTextW = 0;
    int16_t nameCaptionW = 0;
    int16_t idW = 0;         // 0 while the beacon is off: no ID and no Bluetooth sign
    int16_t copyrightEnd = 118;   // lying down, the copyright's right edge, under the mark
};
void setHeaderMeasures(const HeaderMeasures& m);
HeaderLayout::Facts headerFacts(Board::LayoutMode mode, int16_t screenW);
const HeaderLayout::Layout& header(Board::LayoutMode mode, int16_t screenW);
/* A sign's own box, and the slot a ring goes round. Empty when not there. */
Rect signRect(Board::LayoutMode mode, int16_t screenW, HeaderLayout::Sign s);
Rect signSlot(Board::LayoutMode mode, int16_t screenW, HeaderLayout::Sign s);

Rect lockRect(Board::LayoutMode mode, int16_t screenW);
/* WHETHER THE A TO Z LETTERS ARE SHOWN (issue 207). The console's setting,
 * asked live like Ui::settingsShown(); unset, they are. Off, the rail has no
 * width, the tiles take its place and its search becomes one of the header's
 * signs: searchRect(), an empty rect while the letters are shown. */
using LettersShownQuery = bool (*)();
void setLettersShownQuery(LettersShownQuery query);
bool lettersShown();
int16_t headerHeight(Board::LayoutMode mode);
Rect gearRect(Board::LayoutMode mode, int16_t screenW);
Rect searchRect(Board::LayoutMode mode, int16_t screenW);

/* WHICH CONTROL A PRESS IN THE HEADER IS ON: the one whose area it is in. The
 * areas meet half way between neighbours and rows and reach the panel's edge
 * and the header's foot, so no press falls between two. `name` is the button
 * as it was drawn. */
enum class Press : uint8_t { None, Name, Lock, Speaker, Phone, Rotate, Gear, Search };
Press pressAt(Board::LayoutMode mode, int16_t screenW, const Rect& name, int16_t x, int16_t y);

/* THE PLAYER'S NAME IS A BUTTON, because pressing it opens the player picker.
 * profileRect() is the button as the layout last placed it; nameButton() is
 * the button for one name, from its width at Text and at Caption. The name is
 * never cut where there is any room: the gap between the columns gives way
 * first, then the air in the box, then Text for Caption. */
struct NameButton {
    Rect box;        // its outline included
    uint8_t font;    // Ui::Type::Text or Caption
    int16_t textX;   // where the name starts; its middle is the box's
    int16_t textW;   // the most it may take
};
Rect profileRect(Board::LayoutMode mode, int16_t screenW);
NameButton nameButton(Board::LayoutMode mode, int16_t screenW, int16_t textW, int16_t captionW);
/* Its corners are the theme's, held to a third of its height as the rail's
 * stops are, or a theme with large ones would make it a pill. Its outline is
 * the muted ink: the other buttons' is chosen for the page they stand on, and
 * on the header's ground it is under 3:1 in most themes, where this one has to
 * be found. Both ask the theme, so they are here and not among the layout's
 * sums, which a test links with no theme at all. */
inline int16_t nameRadius() {
    constexpr int16_t MOST = Ui::CONTROL_H / 3;
    return Ui::cornerRadius() < MOST ? Ui::cornerRadius() : MOST;
}
inline uint16_t nameOutline() { return Ui::muted(); }
/* The two rows' centre lines. */
int16_t tellCy(Board::LayoutMode mode);
int16_t pressCy(Board::LayoutMode mode);
/* Where a notice in the header may reach: the line. */
int16_t groupLeft(Board::LayoutMode mode, int16_t screenW);
/* The launcher's tile grid, measured against the live panel.
 *
 * screenW/screenH are required rather than defaulted. Everything else on this
 * screen -- gear, profile, lock, the top bar -- already takes a width and
 * adapts; the tiles alone were fixed at the 320x240 geometry, so on a 480x320
 * panel they stopped two-thirds of the way across and left a dead band while
 * the header and pager correctly reached the edges. A default of 320/240 here
 * would be that same literal, just hidden where nobody would look for it. */
Rect tileRect(uint8_t slot, Board::LayoutMode mode, int16_t screenW, int16_t screenH,
              int16_t railW = 0);

/* The A-Z rail down the right of the grid (ui/LetterRail.h has its
 * arithmetic). railCellW() is one column of it, from the panel's short side
 * so it is the same width in both orientations; railWidth() is the whole
 * rail for `letters` letters -- one column, or as many as it takes for none
 * to be too small for the d-pad -- and what tileRect() is told to leave;
 * railArea() is the box it is laid out in, beside the grid, from the
 * header's foot to the pager's top. */
int16_t railCellW(int16_t screenW, int16_t screenH);
int16_t railWidth(Board::LayoutMode mode, int16_t screenW, int16_t screenH, uint8_t letters);
Rect railArea(Board::LayoutMode mode, int16_t screenW, int16_t screenH, int16_t railW);
/* The pager row under the grid: Prev at its left end, Next at its right, the
 * page number between them. */
Rect pagerPrevRect(int16_t screenW, int16_t screenH);
Rect pagerNextRect(int16_t screenW, int16_t screenH);
/* The space between tiles, and between the outer tiles and the panel edge.
 * Named because the key-focus ring is drawn in it and has to be proved to
 * fit there; see LauncherApp's focus ring. */
constexpr int16_t TILE_GAP = 8;

/* How many columns and rows of tiles the launcher shows. One answer, read by
 * tileRect(), pageSize() and the tile colouring, so the grid that is drawn,
 * the grid that is hit-tested and the number of apps per page cannot disagree.
 * The rule is at its definition: landscape 2x3, portrait from the glass. It is
 * decided from the panel, not from which board this is, because nothing under
 * src/ may name a board. */
struct Grid {
    uint8_t cols;
    uint8_t rows;
};
/** The most tiles any grid puts on one page. */
constexpr uint8_t MAX_PAGE_SIZE = 9;
/* Mute/unmute on the launcher's own header, beside the padlock. */
Rect speakerRect(Board::LayoutMode mode, int16_t screenW);

/* The player picker's padlock and speaker. It draws no top bar, so like the
 * launcher it carries the pair itself: small in the top right corner, beside
 * the mark on a small board and above its line on a larger panel
 * (PlayerBubbles::frame(), issue 187), so they are told the panel's height
 * too. Here rather than in ProfileApp because the runtime and the handheld's
 * d-pad read them too. */
Rect pickerLockRect(int16_t screenW, int16_t screenH);
Rect pickerSpeakerRect(int16_t screenW, int16_t screenH);
/* How wide the picker's signs are together: the padlock and the speaker, and
 * the phone and the rotation lock where there are those. */
int16_t pickerSignsWidth(int16_t screenW);

/* The same pair in the strip across the top of the first-time setup. */
Rect setupLockRect(int16_t screenW);
Rect setupSpeakerRect(int16_t screenW);

Grid grid(Board::LayoutMode mode, int16_t screenW, int16_t screenH);
uint8_t pageSize(Board::LayoutMode mode, int16_t screenW, int16_t screenH);

/* Which of the palette's three tile fills a slot gets. slot % 3 on a
 * two-column grid, as it always was; on a three-column grid that would paint
 * every column one colour, so there it steps by row as well. */
uint8_t tileFillIndex(uint8_t slot, const Grid& g);

}  // namespace LauncherLayout
