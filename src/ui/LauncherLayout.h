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
Rect pickerPhoneRect(int16_t screenW);
Rect setupPhoneRect(int16_t screenW);
/* The rotation lock, the last of the controls: after the phone where phones
 * are offered, after the speaker where they are not. Only on a device whose
 * pose can turn the screen (hal/DevicePose.h); an empty rect everywhere else,
 * every ESP32 board among them, and nothing then moves to make room for it. */
Rect topBarRotateRect(int16_t screenW);
Rect rotateRect(Board::LayoutMode mode, int16_t screenW);
Rect pickerRotateRect(int16_t screenW);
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

/* THE LAUNCHER HEADER'S STATUS GROUP, the same shape in both orientations: a
 * top row of the clock, its sync check and the gear, and under it a badge row
 * of the padlock, the speaker, Wi-Fi and the battery. It
 * is packed from the right edge out of only what is there -- no gear for a
 * player who is not the admin (Ui::settingsShown()), no battery on a board
 * with no battery sense, no card mark on a console that takes no cards -- so
 * a missing thing leaves no hole. A hairline (headerDivider*) stands at the
 * group's left edge in both orientations. Left of it is who and which: the
 * player's name, which runs up to it, and under the name this console's tag.
 *
 * The padlock and the speaker are the only things in the group anyone taps
 * besides the gear. While the gear is drawn they keep clear of its corner, so
 * a tap on the gear's lower edge cannot mute the console; without it they
 * close up too. They move only when the gear comes or goes -- a change of
 * player, which repaints the header -- never under a finger. The drawing,
 * every hit test and the d-pad's selector read these same functions. */
Rect lockRect(Board::LayoutMode mode, int16_t screenW);
int16_t headerHeight(Board::LayoutMode mode);
Rect gearRect(Board::LayoutMode mode, int16_t screenW);

/* THE PLAYER'S NAME IS A BUTTON, because pressing it opens the player picker:
 * a small box as tall as the header's controls, with the name in it and an
 * arrow down where there is room, which says there is a choice behind it.
 *
 * profileRect() is the most room it may take: beside the mark in landscape,
 * from the panel's edge in portrait, up to the hairline. nameButton() is the
 * button for one name, from that name's width at Text and at Caption. It hugs
 * the name, so that is the box a press, the selector's ring and the tour's go
 * by (LauncherApp::nameButton() keeps the one last drawn).
 *
 * THE NAME IS NEVER CUT FOR ITS BOX. What there is no room for goes in this
 * order: the arrow, the air inside the box, and only then Text for Caption,
 * nine letters of which fit with the narrowest frame on every console. In
 * landscape the box takes the few columns that were left free after the mark,
 * so it costs no name its size either. */
constexpr int16_t NAME_ARROW_W = 7;
struct NameButton {
    Rect box;        // its outline included
    uint8_t font;    // Ui::Type::Text or Caption
    int16_t textX;   // where the name starts; its middle is the box's
    int16_t textW;   // the most it may take, so all of it but on a panel too narrow for any
    int16_t arrowX;  // the arrow's left edge, or -1 for none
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
int16_t statusTopCy(Board::LayoutMode mode);
int16_t statusBadgeCy(Board::LayoutMode mode);
/* The clock's right edge (it is drawn MR_DATUM, so a longer time grows
 * leftwards, away from its check) and the sync check's centre beside it. */
int16_t clockRight(Board::LayoutMode mode, int16_t screenW);
int16_t syncCx(Board::LayoutMode mode, int16_t screenW);
/* The badge row's passive glyphs: Wi-Fi's centre, and the battery badge's
 * left edge (it is drawn left-aligned there, so a narrower reading gives its
 * room back at the panel's edge rather than opening a gap). */
int16_t wifiCx(Board::LayoutMode mode, int16_t screenW);
int16_t batteryLeft(Board::LayoutMode mode, int16_t screenW);
#if GUME_CARD_GAMES
/* SPIKE: the SD card badge's left edge -- whether a card was in the slot
 * when the console last looked. In landscape it sits on the top row, left of
 * the clock, so the badge row is the controls, Wi-Fi and the battery alone;
 * in portrait, where the clock's row already holds the badges, left of the
 * padlock. statusSpikeCy() is the row it is centred on. */
int16_t sdLeft(Board::LayoutMode mode, int16_t screenW);
int16_t statusSpikeCy(Board::LayoutMode mode);
#endif
/* THIS CONSOLE'S TAG -- the Bluetooth sign and, in a badge beside it, the four
 * characters other consoles see it as (BleBeacon::configured().deviceId) --
 * while the beacon is on the air, so people in a room can tell each other
 * their numbers. Not a control: nothing presses it, and Ui::drawConsoleTag()
 * draws it so that the d-pad's selector does not stop on it.
 *
 * It stands under the player's name, from the button's left edge, centred on
 * the badge row (statusBadgeCy()): in landscape after the copyright, in
 * portrait at the panel's edge. That stretch is free on every panel, so every
 * player sees the tag, whatever they are called and whatever else the header
 * holds. It used to stand in the status group, left of the clock, where it had
 * to share the name's room: a 320px panel in landscape had no place for both
 * and never showed it. TAG_W is the most it takes: the sign's ten columns, a
 * gap of three, and four of the widest font-1 letters with the badge's four
 * columns either side of them. */
constexpr int16_t TAG_W = 10 + 3 + 4 + 4 * 7 + 4;
int16_t tagLeft(Board::LayoutMode mode);
/* The hairline between the mark, name and copyright and the status group --
 * its x, and the rows it spans -- in both orientations. */
int16_t headerDividerX(Board::LayoutMode mode, int16_t screenW);
int16_t headerDividerTop(Board::LayoutMode mode);
int16_t headerDividerBottom(Board::LayoutMode mode);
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

/* The player picker's padlock and speaker. It draws its own header and no top
 * bar, so like the launcher it carries the pair itself: at the right-hand end
 * of the "Choose your profile" row, in both orientations. Here rather than in
 * ProfileApp because the runtime and the handheld's d-pad read them too. */
Rect pickerLockRect(int16_t screenW);
Rect pickerSpeakerRect(int16_t screenW);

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
