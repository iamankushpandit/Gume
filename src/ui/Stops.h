// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "Ui.h"

/* What a screen tells the d-pad's selector about its board.
 *
 * The selector finds its stops in what is drawn: a fill and an outline of one
 * rectangle. That is right for a button, which is pressable for as long as it
 * is on the panel, and wrong for a board, whose squares stay drawn while the
 * other player thinks. A game says here whether its board takes a press just
 * now; nothing is drawn or repainted for it.
 *
 *   Live    every square in the rectangle is a stop, however few there are.
 *           (Beside buttons the selector otherwise takes one to three plain
 *           squares for something to look at, which left a Ludo endgame with
 *           two tokens and a die unplayable from the keys.)
 *   Waits   the other side is moving -- the computer thinking, the other
 *           console's turn, a move being shown -- and the board will take a
 *           press again when it is done. Its squares stay stops, as Live, so
 *           the ring stays where the player left it; a press on one is not
 *           acted on, because the game takes none while it is not Live
 *           (issue 180). Quiet there put the ring on the nearest button,
 *           and the next OK pressed New or "1 player".
 *   Quiet   nothing in the rectangle is a stop: a game that is over, a card
 *           over the board, an invitation not answered.
 *
 * A card put up over the board -- NearbyWatch's "Waiting for" -- is an
 * overlay: while one is up, only what is inside it is a stop. The header's
 * own controls are never affected. The runtime clears both on every screen
 * change, so a screen that says nothing gets the selector as it always was.
 *
 * And, for the page key, which button goes on where that is not a pager's
 * Next: see setPageOn(). */
namespace Ui {

class ScaledRenderer;

enum class StopRule : uint8_t { Unstated, Live, Quiet };

/* `also` is a second rectangle under the same rule, for a board whose other
 * on-turn control stands apart from it -- Ludo's die, beside the board and
 * above a button that always works. */
void setBoardStops(const Rect& board, bool live, const Rect& also = Rect{0, 0, 0, 0});
enum class BoardNow : uint8_t { Quiet, Waits, Live };
void setBoardStops(const Rect& board, BoardNow now, const Rect& also = Rect{0, 0, 0, 0});
/* Live if `live`, else Waits if `waits`, else Quiet: how a game says it. */
inline BoardNow boardNow(bool live, bool waits) {
    return live ? BoardNow::Live : waits ? BoardNow::Waits : BoardNow::Quiet;
}
void clearBoardStops();
void setOverlayStops(const Rect& overlay);
void clearOverlayStops();
/* The lock screen's: while it is up its button is the only stop, whatever the
 * clock above it draws, and the screen underneath keeps its own rules for
 * when it comes back. An empty rectangle ends it. */
void setLockStops(const Rect& button);

/* The one button that goes on, for the key that turns a page forward -- the
 * setup's Next, which reads Start on its first page, so the key goes by where
 * the button is and not by its word. It is not a pager: a
 * d-pad run past the end of a row, or a swipe, turns a page between a Prev and
 * a Next, and must not go through a screen's questions. An empty rectangle is
 * none; the runtime clears it on every screen change. */
void setPageOn(const Rect& button);
/** Where that button is, if the screen up has one. */
bool pageOn(Rect& button);

/* The control a person has to go to next to carry on with what they are
 * doing: the setup's Next, or what lights it while it is dimmed; Carry on;
 * the first setting of a tab. Issue 157: on a television the d-pad was
 * walked from the top left to Next on every step of the setup.
 *
 * When keys were the last thing used, the d-pad's selector is already on it
 * as the screen comes up, and moves to it whenever the screen names a
 * different one (a new step, a pad with four digits in); after a finger, no
 * ring comes up by itself. A screen that names none gets its first control,
 * as before. Never name something that cannot be undone -- Remove, Reset,
 * End game, Leave setup: there it is the safe answer.
 *
 * Screen coordinates, as the screen draws, and said as it draws, like
 * setPageOn(). An empty rectangle is none; the runtime clears it on every
 * screen change. */
void setNextStop(const Rect& control);
/** The same, for a control in the coordinates of the renderer it is drawn
 * with: a game on the stretched canvas names it as it draws it, and the
 * renderer says where that is on the panel. */
void setNextStop(Renderer& drawnWith, const Rect& control);
/** Where it is, if the screen up names one. */
bool nextStop(Rect& control);
/** Counts the runtime's changes of screen (BrainoApp::leaveActiveGame()).
 * A selector tells one screen from the next by this, never by its title: a
 * game's opening card has the game's title, and the Linux host took the two
 * for one screen, so the ring the card had on its icon was carried into the
 * game and went to the control nearest it -- in Number Line, whose frog hops
 * before any answer is drawn, the header's phone. */
void screenChanged();
uint32_t screenEpoch();
/** The same, and a new placement whatever was named last: for the one moment a
 * screen moves on to another tab, phase or page. Never from a repaint, which
 * would pull the selector back under the player's thumb. */
void placeNextStop(const Rect& control);
/** Whether the saver, a sleeping panel or the lock screen is over the screen,
 * which is the same screen when it comes back: the selector then goes back to
 * where it was (ui/StopPlacement.h). The runtime says it every frame. */
void setScreenAway(bool away);
bool screenAway();
/** Counts the times a screen has named a control other than the one it named
 * last -- a screen naming the same one every frame does not move it. The
 * selectors move to it when this changes. */
uint32_t nextStopEpoch();

/* The screen up is one block of keys, and an arrow past its edge comes in at
 * the other side (FocusMath::wrapRound()): the keyboard a console nearby is
 * named with. Never where a page turns at the end of a row. The runtime
 * clears it on every screen change. */
void setWrapStops(bool round);
bool wrapStops();

/* Which coordinates the board's and the overlay's rectangles are in: the
 * canvas of the game that gives them, or, with none, the panel's own. The
 * runtime says it before every update(); a game never does. Without it a
 * canvas stretched over a wider panel left its right-hand squares outside
 * their own rule. The lock screen's button is always the panel's. */
void setStopsCanvas(const ScaledRenderer* canvas);

/** The rule for a control whose middle is at (cx, cy), in screen coordinates. */
StopRule stopRuleAt(int16_t cx, int16_t cy);

}   // namespace Ui
