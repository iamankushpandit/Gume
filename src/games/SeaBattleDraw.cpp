// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SeaBattleGame.h"

#include <string.h>

#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

/* Sea Battle geometry and drawing, against the fixed 320x240 canvas. */

namespace {

constexpr int16_t TOP_BAR_H = 30;
constexpr int16_t MARGIN = 3;
constexpr int16_t GAP = 3;
constexpr int16_t ACTION_H = 26;
constexpr int16_t STATUS_H = 24;
constexpr int16_t TALLY_H = 12;
constexpr int16_t LABEL_H = 11;

/* Sea, and the two things that can be on it. Fixed rather than themed, like
 * the chess board's squares: these are the colours of a thing being depicted,
 * not of the interface around it, and a hit has to read as red in all nine
 * themes. */
uint16_t seaColour() { return Ui::rgb(30, 62, 104); }
uint16_t seaGrid() { return Ui::rgb(58, 96, 142); }
uint16_t missColour() { return Ui::rgb(150, 168, 190); }
uint16_t hitColour() { return Ui::rgb(214, 66, 54); }
uint16_t shipColour() { return Ui::rgb(120, 128, 140); }

constexpr uint8_t GRID = SeaBattleGame::GRID;

/* Two layouts, one per canvas (Game::playsInPortrait()). Every rect is
 * derived from the board so the panel cannot overlap it.
 *
 * Landscape is the one this screen always had, number for number: the sea
 * takes the height and a column beside it holds your own sea, the status, the
 * tally and the buttons, top to bottom. Ready sits above Shuffle while
 * placing, and the tally (never drawn while placing) is where it goes.
 *
 * Portrait stacks the two: the sea across the top, a cell wider than in
 * landscape, and under it a strip with your own sea on the left and the
 * status, the tally and a row of buttons on the right. That row is Ready and
 * Shuffle side by side while placing, and End game or New game across the
 * whole of it otherwise -- `actionPlacing` is the half Shuffle takes. */
struct Layout {
    Rect board;           // the sea being fired on
    Rect mini;            // our own sea, small
    Rect status, tally;
    Rect action;          // Cancel, End game, New game
    Rect actionPlacing;   // Shuffle, while Ready is up beside or above it
    Rect ready;
};

constexpr int16_t P_MARGIN = 16;   // portrait's side margins, sea and strip alike
constexpr int16_t P_GAP = 4;       // between the sea and the strip under it
constexpr int16_t P_MINI_CELL = 7;
constexpr int16_t P_COLUMN_GAP = 10;
constexpr int16_t P_BUTTON_H = 28;
constexpr int16_t P_BUTTON_GAP = 6;

/* `statusH` is STATUS_H unless the language's lines are taller (issue 175,
 * see statusHeight()): then the status is as tall as its two lines, and our
 * own small sea gives up the rows so that Ready stays where it is. The sea
 * being fired on does not move. */
constexpr Layout landscapeLayout(int16_t w, int16_t h, int16_t statusH = STATUS_H) {
    const int16_t top = TOP_BAR_H + MARGIN;
    const int16_t side = static_cast<int16_t>(((h - top - MARGIN) / GRID) * GRID);
    const Rect board{MARGIN, top, side, side};
    const int16_t px = static_cast<int16_t>(board.x + board.w + GAP);
    const Rect panel{px, board.y, static_cast<int16_t>(w - px - MARGIN), board.h};
    const Rect action{panel.x, static_cast<int16_t>(panel.y + panel.h - ACTION_H), panel.w, ACTION_H};
    const Rect ready{action.x, static_cast<int16_t>(action.y - ACTION_H - GAP), action.w, ACTION_H};
    /* Square and centred: a grid that is not square reads as a different
     * game rather than as the same one seen from further away. As wide as
     * the panel, and no taller than leaves the status above Ready. */
    const int16_t wide = static_cast<int16_t>(panel.w / GRID);
    const int16_t room = static_cast<int16_t>((ready.y - statusH - GAP - 2 - (panel.y + LABEL_H)) / GRID);
    const int16_t s = static_cast<int16_t>((wide < room ? wide : room) * GRID);
    const Rect mini{static_cast<int16_t>(panel.x + (panel.w - s) / 2),
                    static_cast<int16_t>(panel.y + LABEL_H), s, s};
    const Rect status{panel.x, static_cast<int16_t>(mini.y + mini.h + GAP + 2), panel.w, statusH};
    const Rect tally{status.x, static_cast<int16_t>(status.y + status.h), status.w, TALLY_H};
    return Layout{board, mini, status, tally, action, action, ready};
}

constexpr Layout portraitLayout(int16_t w, int16_t h) {
    const int16_t side = static_cast<int16_t>(((w - 2 * P_MARGIN) / GRID) * GRID);
    const Rect board{static_cast<int16_t>((w - side) / 2), static_cast<int16_t>(TOP_BAR_H + 4),
                     side, side};
    const int16_t stripY = static_cast<int16_t>(board.y + board.h + P_GAP);
    const int16_t ms = static_cast<int16_t>(P_MINI_CELL * GRID);
    const Rect mini{board.x, static_cast<int16_t>(stripY + LABEL_H), ms, ms};
    const int16_t cx = static_cast<int16_t>(mini.x + mini.w + P_COLUMN_GAP);
    const int16_t cw = static_cast<int16_t>(board.x + board.w - cx);
    const Rect status{cx, stripY, cw, STATUS_H};
    const Rect tally{cx, static_cast<int16_t>(status.y + status.h), cw, TALLY_H};
    const int16_t by = static_cast<int16_t>(mini.y + mini.h - P_BUTTON_H);
    const int16_t half = static_cast<int16_t>((cw - P_BUTTON_GAP) / 2);
    const Rect action{cx, by, cw, P_BUTTON_H};
    const Rect ready{cx, by, half, P_BUTTON_H};
    const Rect actionPlacing{static_cast<int16_t>(cx + cw - half), by, half, P_BUTTON_H};
    (void)h;
    return Layout{board, mini, status, tally, action, actionPlacing, ready};
}

constexpr Layout layoutFor(int16_t w, int16_t h, int16_t statusH = STATUS_H) {
    return h > w ? portraitLayout(w, h) : landscapeLayout(w, h, statusH);
}

/* The status is a Text line and a Caption line under it. Their letters
 * fit 24 rows when the language's have nothing above or below them; when
 * they do (Hindi, issue 175), the second line was drawn 14 rows under the
 * first, over its lower marks, and both need their own room. Lying down the
 * status then takes the rows it needs (landscapeLayout()); held upright the
 * tally and the buttons are right under it, so the box keeps its height. */
bool tallLines() {
    return Lang::above(Ui::Type::Text) + Lang::below(Ui::Type::Text) +
           Lang::above(Ui::Type::Caption) + Lang::below(Ui::Type::Caption) > 0;
}
int16_t statusPitch() {
    return static_cast<int16_t>(16 + Lang::below(Ui::Type::Text) + Lang::above(Ui::Type::Caption));
}
int16_t statusHeight(int16_t w, int16_t h) {
    if (h > w || !tallLines()) return STATUS_H;
    const int16_t lines = static_cast<int16_t>(Lang::above(Ui::Type::Text) + statusPitch() + 8 +
                                               Lang::below(Ui::Type::Caption));
    return lines > STATUS_H ? lines : STATUS_H;
}
Layout liveLayout(int16_t w, int16_t h) { return layoutFor(w, h, statusHeight(w, h)); }

constexpr bool inside(const Rect& r, int16_t w, int16_t h) {
    return r.x >= 0 && r.y >= TOP_BAR_H && r.x + r.w <= w &&
           r.y + r.h + Ui::BUTTON_SHADOW_DY <= h;
}
constexpr bool apart(const Rect& a, const Rect& b) {
    return a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y;
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.board.w == 200 && LAND.board.x == 3 && LAND.board.y == 33 &&
                  LAND.mini.x == 209 && LAND.mini.w == 104 && LAND.status.y == 153 &&
                  LAND.action.y == 207 && LAND.ready.y == 178,
              "landscape moved: it is the layout this screen always had");
static_assert(inside(LAND.board, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT) &&
                  inside(LAND.action, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT) &&
                  inside(PORT.board, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH) &&
                  inside(PORT.mini, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH) &&
                  inside(PORT.action, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "a piece of the sea or a button would leave the canvas");
static_assert(apart(PORT.board, PORT.mini) && apart(PORT.board, PORT.status) &&
                  apart(PORT.mini, PORT.status) && apart(PORT.tally, PORT.action) &&
                  apart(PORT.ready, PORT.actionPlacing) && PORT.mini.y - LABEL_H >= PORT.board.y + PORT.board.h,
              "portrait's strip would overlap the sea, or its pieces each other");
static_assert(apart(LAND.board, LAND.mini) && apart(LAND.mini, LAND.status) &&
                  apart(LAND.ready, LAND.action),
              "landscape's column would overlap the sea, or its pieces each other");
/* The status line's longest words ("Asking" and a ten-letter name, at font
 * 2) were held to landscape's 111px column; portrait's is wider still. */
static_assert(PORT.status.w >= LAND.status.w, "portrait's status line is narrower than landscape's");
static_assert(PORT.board.w / GRID >= LAND.board.w / GRID, "portrait's cells are smaller than landscape's");
static_assert(PORT.ready.w >= 60, "Ready and Shuffle would not fit side by side");

}   // namespace

// --------------------------------------------------------------- layout

Rect SeaBattleGame::boardRect(int16_t w, int16_t h) { return liveLayout(w, h).board; }

Rect SeaBattleGame::cellRect(uint8_t cell, int16_t w, int16_t h) {
    const Rect b = boardRect(w, h);
    const int16_t s = static_cast<int16_t>(b.w / GRID);
    return Rect{static_cast<int16_t>(b.x + colOf(cell) * s),
                static_cast<int16_t>(b.y + rowOf(cell) * s), s, s};
}

Rect SeaBattleGame::miniRect(int16_t w, int16_t h) { return liveLayout(w, h).mini; }

Rect SeaBattleGame::miniCellRect(uint8_t cell, int16_t w, int16_t h) {
    const Rect m = miniRect(w, h);
    const int16_t s = static_cast<int16_t>(m.w / GRID);
    return Rect{static_cast<int16_t>(m.x + colOf(cell) * s),
                static_cast<int16_t>(m.y + rowOf(cell) * s), s, s};
}

Rect SeaBattleGame::statusRect(int16_t w, int16_t h) { return liveLayout(w, h).status; }

Rect SeaBattleGame::tallyRect(int16_t w, int16_t h) { return liveLayout(w, h).tally; }

Rect SeaBattleGame::actionRect(int16_t w, int16_t h) const {
    const Layout l = liveLayout(w, h);
    return readyShown() ? l.actionPlacing : l.action;
}

Rect SeaBattleGame::readyRect(int16_t w, int16_t h) { return liveLayout(w, h).ready; }

uint8_t SeaBattleGame::cellAt(int16_t x, int16_t y, int16_t w, int16_t h) {
    const Rect b = boardRect(w, h);
    if (!b.contains(x, y, 0)) return NO_CELL;
    const int16_t s = static_cast<int16_t>(b.w / GRID);
    const int16_t col = static_cast<int16_t>((x - b.x) / s);
    const int16_t row = static_cast<int16_t>((y - b.y) / s);
    if (col < 0 || col >= GRID || row < 0 || row >= GRID) return NO_CELL;
    return cellOf(static_cast<uint8_t>(col), static_cast<uint8_t>(row));
}


// -------------------------------------------------------------- the lobby

/* Five rows across the canvas. Portrait has the height to give each a
 * finger's more room; landscape keeps the rows it always had. */
Rect SeaBattleGame::lobbyRowRect(uint8_t row, int16_t w, int16_t h) const {
    const int16_t top = TOP_BAR_H + 8;
    const int16_t rowH = h > w ? 36 : 30;
    const int16_t step = static_cast<int16_t>(rowH + (h > w ? 8 : 6));
    return Rect{10, static_cast<int16_t>(top + row * step), static_cast<int16_t>(w - 20), rowH};
}

// ---------------------------------------------------------------- render

/* One cell of the enemy sea: what we have fired at and what we found.
 *
 * An unknown square is plain sea. That is the whole game -- the grid is a
 * record of guesses, not a map -- so there is deliberately nothing here that
 * reads the enemy fleet. Getting that wrong would not look like a bug, it
 * would look like a game that is no fun. */
void SeaBattleGame::drawCell(AppContext& host, uint8_t cell) const {
    Ui::Renderer& tft = host.display();
    const Rect r = cellRect(cell, tft.width(), tft.height());
    const Side& us = side_[viewer()];

    if (phase_ == Phase::Placing) {
        // Our own sea, full size, while the fleet is being laid out.
        const bool ship = us.shipAt[cell] != NO_SHIP;
        tft.fillRect(r.x, r.y, r.w, r.h, ship ? shipColour() : seaColour());
        tft.drawRect(r.x, r.y, r.w, r.h, seaGrid());
        return;
    }

    tft.fillRect(r.x, r.y, r.w, r.h, seaColour());
    tft.drawRect(r.x, r.y, r.w, r.h, seaGrid());
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    switch (us.shot[cell]) {
        case Mark::Miss:
            tft.fillCircle(cx, cy, static_cast<int16_t>(r.w / 6), missColour());
            break;
        case Mark::Hit:
            tft.fillCircle(cx, cy, static_cast<int16_t>(r.w / 3), hitColour());
            break;
        case Mark::Pending:
            // Fired, answer not back yet: a ring, so it reads as "waiting".
            tft.drawCircle(cx, cy, static_cast<int16_t>(r.w / 3), Ui::warning());
            break;
        case Mark::Unknown:
            break;
    }
}

void SeaBattleGame::drawBoard(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    for (uint8_t c = 0; c < CELLS; ++c) drawCell(host, c);
    const Rect b = boardRect(tft.width(), tft.height());
    tft.drawRect(b.x, b.y, b.w, b.h, Ui::outline());
}

/* Our own sea, small. Ships we still have, ships that have been hit, and the
 * water they have wasted a shot on. Always visible, because being shot at is
 * half of what is happening and a screen you have to switch to is a screen
 * nobody switches to. */
void SeaBattleGame::drawMini(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Rect m = miniRect(w, h);
    const Side& us = side_[viewer()];

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(tr("Your sea"), m.x, static_cast<int16_t>(m.y - LABEL_H), Ui::Type::Caption);

    for (uint8_t c = 0; c < CELLS; ++c) {
        const Rect r = miniCellRect(c, w, h);
        const bool ship = us.shipAt[c] != NO_SHIP;
        uint16_t fill = seaColour();
        if (ship && us.incoming[c]) {
            fill = hitColour();
        } else if (ship) {
            fill = shipColour();
        } else if (us.incoming[c]) {
            fill = missColour();
        }
        tft.fillRect(r.x, r.y, r.w, r.h, fill);
    }
    tft.drawRect(m.x, m.y, m.w, m.h, Ui::outline());
}

void SeaBattleGame::drawStatus(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const Rect r = statusRect(tft.width(), tft.height());
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());

    char top[96];
    char bot[96];
    top[0] = 0;
    bot[0] = 0;
    uint16_t colour = Ui::text();

    if (mode_ == Mode::Waiting) {
        snprintf(top, sizeof(top), tr("Asking %s"), opponentLabel());
        snprintf(bot, sizeof(bot), "%s", tr("waiting..."));
        colour = Ui::muted();
    } else if (mode_ == Mode::Remote && watch_.paused() && !gameOver()) {
        /* Still here after Keep waiting has taken the card away. */
        snprintf(top, sizeof(top), "%s", opponentLabel());
        /* Away is heard but saying nothing in this game: quiet would be the
         * wrong word for a console that is plainly still there. */
        snprintf(bot, sizeof(bot), "%s",
                 watch_.state() == NearbyWatch::State::Gone   ? tr("out of range")
                 : watch_.state() == NearbyWatch::State::Away ? tr("not in this game")
                                                              : tr("gone quiet"));
        colour = Ui::warning();
    } else if (won_) {
        snprintf(top, sizeof(top), "%s", tr("You win!"));
        snprintf(bot, sizeof(bot), "%s", tr("fleet sunk"));
        colour = Ui::success();
    } else if (lost_) {
        snprintf(top, sizeof(top), "%s", tr("Fleet lost"));
        snprintf(bot, sizeof(bot), tr("%s wins"), opponentLabel());
        colour = Ui::warning();
    } else if (ended_) {
        snprintf(top, sizeof(top), "%s", tr("Game ended"));
        snprintf(bot, sizeof(bot), "%s",
                 mode_ == Mode::Remote
                     ? (endedByUs_ ? tr("you stopped it") : tr("they stopped it"))
                     : tr("no winner"));
        colour = Ui::muted();
    } else if (phase_ == Phase::Placing) {
        snprintf(top, sizeof(top), "%s", tr("Your fleet"));
        snprintf(bot, sizeof(bot), "%s", tr("shuffle or ready"));
    } else if (mode_ == Mode::Remote && pendingCell_ != NO_CELL) {
        snprintf(top, sizeof(top), "%s", tr("Fired"));
        snprintf(bot, sizeof(bot), "%s", tr("waiting..."));
        colour = Ui::muted();
    } else if (mode_ == Mode::Remote && !ourTurn()) {
        snprintf(top, sizeof(top), "%s", opponentLabel());
        snprintf(bot, sizeof(bot), "%s", tr("is aiming"));
        colour = Ui::muted();
    } else {
        /* What just happened beats whose turn it is: a young player who has just
         * scored a hit wants to be told so, and the turn is obvious from the
         * board being tappable. */
        switch (lastShot_) {
            case Shot::Sunk:
                snprintf(top, sizeof(top), "%s", tr("Sunk!"));
                snprintf(bot, sizeof(bot), "%s", tr("fire again"));
                colour = Ui::success();
                break;
            case Shot::Hit:
                snprintf(top, sizeof(top), "%s", tr("Hit!"));
                snprintf(bot, sizeof(bot), "%s", tr("fire again"));
                colour = Ui::success();
                break;
            case Shot::Miss:
                snprintf(top, sizeof(top), "%s", tr("Miss"));
                snprintf(bot, sizeof(bot), "%s", tr("fire again"));
                break;
            default:
                /* One branch, one call. It used to pick the format string with
                 * a ternary and pass no argument at all, then overwrite the
                 * result on the next line for the local case -- so every local
                 * status draw ran an snprintf whose "%u" had nothing to read,
                 * which is undefined behaviour that happened to be harmless
                 * because the answer was thrown away. `-Wformat=` had been
                 * saying so on every board. */
                if (mode_ == Mode::Remote) {
                    snprintf(top, sizeof(top), "%s", tr("Your shot"));
                } else {
                    snprintf(top, sizeof(top), tr("Player %u"),
                             static_cast<unsigned>(turnPlayer_ + 1));
                }
                snprintf(bot, sizeof(bot), "%s", tr("tap the sea"));
                break;
        }
    }

    /* Cut to the column, which a translation may be longer than. */
    char fit[96];
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    Ui::fitInto(tft, top, fit, sizeof(fit), r.w, Ui::Type::Text);
    /* Where the box is as tall as its lines, each line has its own room
     * above and below, inside the box that is filled; otherwise as it was. */
    const bool own = r.h > STATUS_H;
    const int16_t y = static_cast<int16_t>(r.y + (own ? Lang::above(Ui::Type::Text) : 0));
    tft.drawString(fit, r.x, y, Ui::Type::Text);
    tft.setTextColor(Ui::muted(), Ui::bg());
    Ui::fitInto(tft, bot, fit, sizeof(fit), r.w, Ui::Type::Caption);
    tft.drawString(fit, r.x, static_cast<int16_t>(y + (own ? statusPitch() : 14)), Ui::Type::Caption);
}

void SeaBattleGame::drawTally(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const Rect r = tallyRect(tft.width(), tft.height());
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    if (phase_ == Phase::Placing) return;

    char line[72];
    snprintf(line, sizeof(line), tr("Hits %u/%u  lost %u"),
             static_cast<unsigned>(side_[viewer()].hitsScored),
             static_cast<unsigned>(FLEET_CELLS),
             static_cast<unsigned>(side_[viewer()].hitsTaken));
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(line, r.x, r.y, 1);
}

void SeaBattleGame::drawButtons(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const bool playing = mode_ != Mode::Waiting;
    Ui::setNextStop(tft, playing && phase_ == Phase::Placing ? readyRect(w, h)
                         : playing && gameOver()             ? actionRect(w, h)
                                                             : Rect{0, 0, 0, 0});   // never End game
    if (mode_ == Mode::Waiting) {
        /* No Ready and no Shuffle until they answer: there is no game yet,
         * and a button drawn is a button a finger or the d-pad lands on. */
        Ui::drawButton(tft, actionRect(w, h), tr("Cancel"), Ui::panel(), Ui::outline(),
                       Ui::text(), false, Ui::Type::Text);
        return;
    }
    if (phase_ == Phase::Placing) {
        Ui::drawButton(tft, readyRect(w, h), tr("Ready"), Ui::success(), Ui::outline(),
                       Ui::inkFor(Ui::success()), false, Ui::Type::Text);
        Ui::drawButton(tft, actionRect(w, h), tr("Shuffle"), Ui::panel(), Ui::outline(),
                       Ui::text(), false, Ui::Type::Text);
        return;
    }
    const bool over = gameOver();
    const bool confirming = !over && confirmUntilMs_ != 0;
    Ui::drawButton(tft, actionRect(w, h),
                   over ? tr("New game") : (confirming ? tr("Sure?") : tr("End game")),
                   confirming ? Ui::warning() : Ui::panel(), Ui::outline(),
                   confirming ? Ui::inkFor(Ui::warning()) : Ui::text(), false, 2);
}

/* A fill and an outline of one rectangle in the background's own colour,
 * under the words, so nothing changes on the panel: it gives the d-pad's
 * selector something on the curtain to stop on besides Home, and A on it is
 * the tap the curtain is waiting for. */
/* The curtain's three lines sit a little above the middle of the canvas:
 * landscape's are where they always were (108, 140, 168), and portrait's are
 * the same three a little further down its taller canvas. */
static int16_t curtainY(Ui::Renderer& tft) {
    return static_cast<int16_t>(tft.height() > tft.width() ? 140 : 108);
}

static Rect readyLineRect(Ui::Renderer& tft) {
    return Rect{static_cast<int16_t>(tft.width() / 2 - 80),
                static_cast<int16_t>(curtainY(tft) + 60), 160, 24};
}

static void drawReadyLine(Ui::Renderer& tft) {
    const Rect r = readyLineRect(tft);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    tft.drawRect(r.x, r.y, r.w, r.h, Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(tr("Tap when ready"), tft.width() / 2, r.y + r.h / 2, Ui::Type::Text);
}

/* The curtain. Nothing of either sea on it, which is the entire point: this
 * screen exists so that one player can hand the console to the other without
 * handing over the answers. */
void SeaBattleGame::renderPass(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    char line[96];
    snprintf(line, sizeof(line), tr("Pass to Player %u"),
             static_cast<unsigned>(turnPlayer_ + 1));

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    const int16_t cy = curtainY(tft);
    tft.drawString(line, static_cast<int16_t>(tft.width() / 2), cy, 4);

    const char* sub = !placed_[turnPlayer_] ? tr("then place your fleet")
                      : lastShot_ == Shot::Sunk ? tr("a ship went down!")
                      : lastShot_ == Shot::Hit  ? tr("that was a hit")
                      : lastShot_ == Shot::Miss ? tr("that was a miss")
                                                : tr("then take your shot");
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(sub, static_cast<int16_t>(tft.width() / 2), static_cast<int16_t>(cy + 32), 2);
    drawReadyLine(tft);
    tft.setTextDatum(TL_DATUM);
}

void SeaBattleGame::renderStatic(AppContext& host) {
    if (mode_ == Mode::Lobby) {
        renderLobby(host);
        return;
    }
    if (phase_ == Phase::Passing) {
        renderPass(host);
        dirtyCount_ = 0;
        return;
    }
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawBoard(host);
    drawMini(host);
    drawStatus(host);
    drawTally(host);
    drawButtons(host);
    dirtyCount_ = 0;
    fullPaint_ = false;
    panelStale_ = false;
    pausePainted_ = false;   // the sea was just repainted under it
    drawPause(host);
}

void SeaBattleGame::renderDynamic(AppContext& host) {
    if (mode_ == Mode::Lobby) {
        /* On a whole repaint renderStatic() has just drawn the lobby, and its
         * rows change more often now that they say what each console is
         * doing. Twice over was two clears to the eye. */
        if (!needsFullRender()) renderLobby(host);
        return;
    }
    if (phase_ == Phase::Passing || fullPaint_) {
        renderStatic(host);
        return;
    }
    if (dirtyCount_ != 0) pausePainted_ = false;   // a cell under the card
    for (uint8_t i = 0; i < dirtyCount_; ++i) drawCell(host, dirty_[i]);
    dirtyCount_ = 0;
    if (panelStale_) {
        drawMini(host);
        drawStatus(host);
        drawTally(host);
        drawButtons(host);
        panelStale_ = false;
    }
    drawPause(host);
}

#if GUME_HAS_NAV_KEYS
/* The ring's inner line crosses the words on the curtain. */
bool SeaBattleGame::repaintUnderRing(AppContext& host, const Rect& box) {
    const Rect ready = readyLineRect(host.display());
    if (phase_ != Phase::Passing || box.x != ready.x || box.y != ready.y) return false;
    drawReadyLine(host.display());
    host.display().setTextDatum(TL_DATUM);
    return true;
}
#endif
