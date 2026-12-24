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

/* THE LAUNCHER'S HEADER IS THREE GROUPS WITH AIR BETWEEN THEM, the same in
 * both orientations: the brand (the mark and the copyright), who is playing
 * (the button with their name), and what the console says and does.
 *
 * That last is two rows ending at one right edge. THE TOP ROW TELLS: this
 * console's tag, the card, Wi-Fi, the battery, and the clock with its sync
 * check. THE LOWER ROW IS PRESSED: the padlock, the speaker, the phone, the
 * rotation lock and the gear. Both are packed from the right edge out of only
 * what is there -- no gear for a player who is not the administrator
 * (Ui::settingsShown()), no battery on a board that senses none, no card on a
 * console that takes none -- so a missing thing leaves no hole. Nothing that
 * changes by itself, the time or the battery's reading or the beacon, moves
 * any of it; the controls move only when the gear comes or goes, which is a
 * change of player and repaints the header.
 *
 * The name stands by itself, half way between the two rows, where the panel
 * has the room for it. On a narrow one it is the first thing in the row that
 * is pressed. Lying down it starts one fixed gap after the mark on every
 * panel. Drawing, every press and the d-pad's selector read these same
 * functions. */
Rect lockRect(Board::LayoutMode mode, int16_t screenW);
int16_t headerHeight(Board::LayoutMode mode);
Rect gearRect(Board::LayoutMode mode, int16_t screenW);

/* WHICH CONTROL A PRESS IN THE HEADER IS ON. Each takes a press a little
 * outside itself (TOUCH_HIT_SLOP), and those margins meet between neighbours:
 * the nearest one has it, so a press on the gear's edge never mutes and one on
 * the speaker's never opens Settings. `name` is the button as it was drawn. */
enum class Press : uint8_t { None, Name, Lock, Speaker, Phone, Rotate, Gear };
Press pressAt(Board::LayoutMode mode, int16_t screenW, const Rect& name, int16_t x, int16_t y);

/* THE PLAYER'S NAME IS A BUTTON, because pressing it opens the player picker:
 * a small box as tall as the header's controls, with an outline round it and
 * the name, alone, in its middle.
 *
 * profileRect() is the most room it may take: from the brand in landscape and
 * the panel's edge in portrait, to a gap before the console's group. nameButton() is the
 * button for one name, from that name's width at Text and at Caption. It hugs
 * the name, so that is the box a press, the selector's ring and the tour's go
 * by (LauncherApp::nameButton() keeps the one last drawn).
 *
 * THE NAME IS NEVER CUT FOR ITS BOX. What there is no room for goes in this
 * order: the air inside the box, and only then Text for Caption, nine letters
 * of which fit with the narrowest frame on every console. */
struct NameButton {
    Rect box;        // its outline included
    uint8_t font;    // Ui::Type::Text or Caption
    int16_t textX;   // where the name starts; its middle is the box's
    int16_t textW;   // the most it may take, so all of it but on a panel too narrow for any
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
/* The two rows' centre lines: what tells, and what is pressed. */
int16_t tellCy(Board::LayoutMode mode);
int16_t pressCy(Board::LayoutMode mode);
/* The clock's right edge (it is drawn MR_DATUM, so a longer time grows
 * leftwards, away from its check) and the sync check's centre beside it. */
int16_t clockRight(Board::LayoutMode mode, int16_t screenW);
int16_t syncCx(Board::LayoutMode mode, int16_t screenW);
/* Wi-Fi's centre, and the left edge of the battery's slot, BATTERY_SLOT wide.
 * The badge is one width at every reading and stands in the slot's middle. */
constexpr int16_t BATTERY_SLOT = 32;
int16_t wifiCx(Board::LayoutMode mode, int16_t screenW);
int16_t batteryLeft(Board::LayoutMode mode, int16_t screenW);
#if GUME_CARD_GAMES
/* The SD card's sign: its left edge and its centre line. It tells, so it is on
 * the top row, left of Wi-Fi -- but for a small panel lying down, where that
 * row has no room for it beside the mark and the tag: there it stands left of
 * the padlock. */
int16_t sdLeft(Board::LayoutMode mode, int16_t screenW);
int16_t sdCy(Board::LayoutMode mode, int16_t screenW);
#endif
/* THIS CONSOLE'S TAG -- the Bluetooth sign and the four characters other
 * consoles see it as (BleBeacon::configured().deviceId) -- while the beacon is
 * on the air, so people in a room can tell each other their numbers. It tells
 * and is not pressed, so it is the first thing in the top row, in small letters
 * beside its sign, and nothing for the d-pad's selector to stop on.
 *
 * Its place is kept whether or not the beacon is on, so the beacon moves
 * nothing, and every player on every panel has it. TAG_W is the most it takes:
 * the sign's ten columns, a gap of three and four of the widest small letters.
 * It is drawn up to the place's right edge. */
constexpr int16_t TAG_W = 10 + 3 + 4 * 7;
int16_t tagLeft(Board::LayoutMode mode, int16_t screenW);
/* The left edge of the console's group, whichever row reaches further. */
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
