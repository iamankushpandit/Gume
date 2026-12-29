// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ChessGame.h"

#include <string.h>

#include "ChessInternal.h"
#include "ChessSprites.h"
#include "ui/Lang.h"
#include "ui/PanelArt.h"
#include "ui/Stops.h"

using Lang::tr;

/* Chess geometry and drawing. Every rectangle is measured from the live
 * panel; every repaint is of a square that changed or a panel part that is
 * stale. See ChessGame.h. */

namespace {

constexpr int16_t TOP_BAR_H = 30;
constexpr int16_t MARGIN = 3;

/* The panel beside (or below) the board: captured pieces, the status lines and
 * the End/New game button.
 *
 * In landscape the board is square and the panel is everything the board does
 * not need, which on a 320x240 console is a column about 110px wide that this
 * screen used to leave as two empty gutters. That was the whole of the
 * complaint -- a 176px board floating in the middle of a 320px panel with
 * nothing either side of it. Sizing the board from the full height instead
 * takes it to 200px, and the captured pieces and the button move into the
 * space that buys.
 *
 * In portrait the board is already as wide as the screen, so the panel becomes
 * a band underneath and this is how tall it is. Every other measurement below
 * is derived from one of these two facts. */
constexpr int16_t PANEL_PORTRAIT_H = 72;
constexpr int16_t ACTION_H = 26;
constexpr int16_t GAP = 3;
/* Two lines of font 1 with a little air. The status has to fit a 110px column
 * in landscape, which is why it is two short lines rather than one sentence:
 * "Checkmate - Black wins" is 130px at font 2 and would be silently chopped
 * mid-word by the driver, with no ellipsis to show it had happened. */
/* The status's two lines: font 2 where the column is wide enough for it, font
 * 1 where it is not (the 2.8-inch's is 110px), and a box as tall as the two
 * lines it holds. One height for both cut the second line of font 2 in half. */
constexpr int16_t STATUS_WIDE = 150;
constexpr uint8_t statusFont(int16_t w) { return w >= STATUS_WIDE ? 2 : 1; }
/* Where the second line starts, below the first's top: the Latin pitch, or a
 * whole line of the language where its lines are taller (Hindi's marks stand
 * above and below the letters, Lang::above() / below()). */
int16_t statusPitch(uint8_t font) {
    return max<int16_t>(font == 2 ? 16 : 10, Lang::lineHeight(font));
}
/* The box is as tall as it always was (`least`), or, in a language whose
 * lines are taller, as its two lines: two lines of Hindi need more, and the
 * captured pieces' rows give it up, not the board (issue 169). Latin letters
 * keep the box they had, to the pixel. */
int16_t statusH(uint8_t font, int16_t least) {
    if (Lang::above(font) == 0 && Lang::below(font) == 0) return least;
    const int16_t lines = static_cast<int16_t>(Lang::above(font) + statusPitch(font) +
                                               Lang::lineHeight(font) - Lang::above(font));
    return max<int16_t>(least, lines);
}
int16_t statusH(int16_t w) { return statusH(statusFont(w), w >= STATUS_WIDE ? 34 : 24); }

}   // namespace

// ---------------------------------------------------------------- layout

bool ChessGame::sidePanel(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    return tft.width() > tft.height();
}

/* Square, and sized from whichever axis the panel is not eating.
 *
 * Landscape: the full height, with the panel taking the width left over.
 * Portrait: the full width, with the panel taking a band underneath.
 * Either way the board gets the larger of the two dimensions it could have
 * had, which is the point -- see PANEL_PORTRAIT_H. */
Rect ChessGame::boardRect(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t top = static_cast<int16_t>(TOP_BAR_H + MARGIN);

    int16_t side;
    if (sidePanel(host)) {
        side = static_cast<int16_t>(h - top - MARGIN);
    } else {
        const int16_t availH =
            static_cast<int16_t>(h - top - PANEL_PORTRAIT_H - MARGIN * 2);
        const int16_t availW = static_cast<int16_t>(w - MARGIN * 2);
        side = (availW < availH ? availW : availH);
    }
    /* A multiple of 8, so every square is the same size and the grid has no
     * one-pixel-wider column where the division left a remainder. */
    side = static_cast<int16_t>((side / 8) * 8);
    const int16_t x = sidePanel(host)
                          ? MARGIN
                          : static_cast<int16_t>((w - side) / 2);
    return Rect{x, top, side, side};
}

/* Derived from the board rather than stated, so the two cannot overlap however
 * the panel is sized. CLAUDE.md's rule about clear rectangles applies with
 * particular force here: this panel is repainted whole, next to a board that
 * is repainted a square at a time, and a panel rect a few pixels too wide
 * would eat a file of the board on every capture. */
Rect ChessGame::panelRect(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Rect b = boardRect(host);
    if (sidePanel(host)) {
        const int16_t x = static_cast<int16_t>(b.x + b.w + GAP);
        return Rect{x, b.y, static_cast<int16_t>(w - x - MARGIN), b.h};
    }
    const int16_t y = static_cast<int16_t>(b.y + b.h + GAP);
    return Rect{MARGIN, y, static_cast<int16_t>(w - MARGIN * 2),
                static_cast<int16_t>(h - y - MARGIN)};
}

/* The panel, top to bottom: White's losses, Black's losses, then the controls.
 * In landscape the controls are two stacked rows; in portrait there is only
 * room for one, so the status and the button sit side by side on it. */
Rect ChessGame::takenRect(AppContext& host, uint8_t side) const {
    const Rect p = panelRect(host);
    const int16_t controls = sidePanel(host)
        ? static_cast<int16_t>(statusH(p.w) + GAP + ACTION_H)
        : statusRect(host).h;
    const int16_t body = static_cast<int16_t>(p.h - controls - GAP);
    const int16_t each = static_cast<int16_t>((body - GAP) / 2);
    return Rect{p.x, static_cast<int16_t>(p.y + side * (each + GAP)), p.w, each};
}

Rect ChessGame::statusRect(AppContext& host) const {
    const Rect p = panelRect(host);
    if (sidePanel(host)) {
        return Rect{p.x,
                    static_cast<int16_t>(p.y + p.h - ACTION_H - GAP - statusH(p.w)),
                    p.w, statusH(p.w)};
    }
    /* Portrait: the button is pinned right and the status takes the rest, so
     * the two are derived from one edge and cannot overlap. The status ends
     * at the button's foot and is as tall as the button, or as its two
     * lines where those are taller. */
    const Rect a = actionRect(host);
    const int16_t w = static_cast<int16_t>(a.x - GAP - p.x);
    const int16_t h = statusH(statusFont(w), ACTION_H);
    return Rect{p.x, static_cast<int16_t>(p.y + p.h - h), w, h};
}

Rect ChessGame::actionRect(AppContext& host) const {
    const Rect p = panelRect(host);
    const int16_t y = static_cast<int16_t>(p.y + p.h - ACTION_H);
    if (sidePanel(host)) return Rect{p.x, y, p.w, ACTION_H};
    const int16_t bw = 84;
    return Rect{static_cast<int16_t>(p.x + p.w - bw), y, bw, ACTION_H};
}

Rect ChessGame::squareRect(AppContext& host, uint8_t square) const {
    const Rect b = boardRect(host);
    const int16_t cell = static_cast<int16_t>(b.w / 8);
    /* Rank 0 is white's home and is drawn at the BOTTOM, the way a board is
     * set up in front of you. The board does not flip between turns: two
     * players sharing one device is confusing enough without the pieces
     * changing ends. */
    const int16_t col = fileOf(square);
    const int16_t row = static_cast<int16_t>(7 - rankOf(square));
    return Rect{static_cast<int16_t>(b.x + col * cell),
                static_cast<int16_t>(b.y + row * cell), cell, cell};
}

uint8_t ChessGame::squareAt(AppContext& host, int16_t x, int16_t y) const {
    const Rect b = boardRect(host);
    if (!b.contains(x, y, 0)) return NO_SQ;
    const int16_t cell = static_cast<int16_t>(b.w / 8);
    const int16_t col = static_cast<int16_t>((x - b.x) / cell);
    const int16_t row = static_cast<int16_t>((y - b.y) / cell);
    if (col < 0 || col > 7 || row < 0 || row > 7) return NO_SQ;
    return idx(static_cast<int8_t>(col), static_cast<int8_t>(7 - row));
}


/* The lobby. Two ways to play and a list of consoles in the room.
 *
 * Laid out against the live panel like everything else here, and the rows are
 * generous -- this is a menu a young player taps once, not a board they play on, so
 * there is no reason to make the targets small. */
/* The lobby: two setting chips, then a column of buttons.
 *
 * The chips are Go's idiom rather than Ludo's pair of buttons, because there
 * are two settings here and a row of buttons per setting would push the peers
 * off the panel. They sit ABOVE the buttons, since they qualify the computer
 * row rather than following from it.
 *
 * How many buttons fit is measured, not assumed. In landscape the panel holds
 * four -- pass and play, the computer, and two peers -- and in portrait it
 * holds more. It used to be a hard-coded five with no note of what happened to
 * a sixth console; now the peers that do not fit simply are not offered, which
 * is the same answer honestly arrived at, and the Nearby app remains the place
 * that lists everything in range. */
Rect ChessGame::lobbyChipRect(AppContext& host, uint8_t index) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>((tft.width() - 20 - 6) / 2);
    return Rect{static_cast<int16_t>(10 + index * (w + 6)),
                static_cast<int16_t>(TOP_BAR_H + 4), w, Ui::CHIP_H};
}

Rect ChessGame::lobbyRowRect(AppContext& host, uint8_t row) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const Rect chip = lobbyChipRect(host, 0);
    const int16_t top = static_cast<int16_t>(chip.y + chip.h + 8);
    const int16_t h = 30;
    return Rect{10, static_cast<int16_t>(top + row * (h + 6)),
                static_cast<int16_t>(w - 20), h};
}

uint8_t ChessGame::lobbyRowCount(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    /* The footnote owns the bottom of the panel and says something a player
     * needs -- that moves are broadcast, or that the battery will not last the
     * game -- so rows stop above it rather than under it. */
    const int16_t floorY = static_cast<int16_t>(tft.height() - 22);
    uint8_t n = 0;
    while (n < MAX_LOBBY_ROWS) {
        const Rect r = lobbyRowRect(host, n);
        if (r.y + r.h > floorY) break;
        ++n;
    }
    return n;
}


/* Blit a piece silhouette, scaled to the square.
 *
 * Shapes, not letters. A letter is a literacy test: the youngest players this
 * console is for cannot read one, and at 26px on a resistive panel neither can
 * anyone whose sight is not sharp. The silhouettes come from
 * tools/gen_chess_sprites.py, which rasterises the traced sheet and writes a
 * preview so the shapes can be looked at rather than reasoned about.
 *
 * Nearest-neighbour, iterating over DESTINATION pixels rather than source
 * ones. The board is usually smaller than the 32px mask -- 26px squares in
 * landscape on the 2.8-inch -- so walking the source would skip destination
 * pixels and leave the shape full of holes. Walking the destination cannot.
 *
 * Runs, not pixels: a row is emitted as horizontal spans, so a piece costs
 * about `cell` line calls instead of `cell * cell` pixel calls. On a full
 * board repaint that is the difference between comfortable and a visible
 * stutter.
 *
 * Drawn three times: the rim colour offset one pixel each diagonal, then the
 * fill on top. That rim is what keeps a white piece legible on a light square
 * and a black one on a dark square, in every theme, without needing a
 * per-theme piece colour. */
void ChessGame::drawPiece(AppContext& host, const Rect& r, int8_t piece) const {
    if (piece == EMPTY) return;
    Ui::Renderer& tft = host.display();
    const bool white = isWhite(piece);
    const uint32_t* mask = ChessSprites::MASK[kind(piece) - 1];

    const uint16_t fill = white ? Ui::rgb(250, 250, 246) : Ui::rgb(20, 20, 26);
    const uint16_t rim  = white ? Ui::rgb(20, 20, 26) : Ui::rgb(250, 250, 246);

    const int16_t cell = r.w < r.h ? r.w : r.h;
    if (cell <= 0) return;
    const int16_t x0 = static_cast<int16_t>(r.x + (r.w - cell) / 2);
    const int16_t y0 = static_cast<int16_t>(r.y + (r.h - cell) / 2);

    /* A platform that draws finer than the canvas -- a television, where a
     * canvas pixel is a 3x3 block -- fills the piece from the outline the
     * mask was traced from (PanelArt::drawPicture), its rim the piece grown
     * by one canvas pixel all round. A board declines and draws the mask. */
    const uint8_t picture = static_cast<uint8_t>(PanelArt::PICTURE_CHESS_PAWN + kind(piece) - 1);
    if (tft.drawPictureArt(picture, x0, y0, cell, cell, 1.0f, rim)) {
        tft.drawPictureArt(picture, x0, y0, cell, cell, 0.0f, fill);
        return;
    }

    auto blit = [&](int16_t dx, int16_t dy, uint16_t colour) {
        for (int16_t py = 0; py < cell; ++py) {
            const uint8_t sy = static_cast<uint8_t>(
                (static_cast<int32_t>(py) * ChessSprites::SIZE) / cell);
            const uint32_t row = mask[sy];
            if (row == 0) continue;
            int16_t runStart = -1;
            for (int16_t px = 0; px <= cell; ++px) {
                bool on = false;
                if (px < cell) {
                    const uint8_t sx = static_cast<uint8_t>(
                        (static_cast<int32_t>(px) * ChessSprites::SIZE) / cell);
                    on = (row >> (31 - sx)) & 1u;
                }
                if (on && runStart < 0) {
                    runStart = px;
                } else if (!on && runStart >= 0) {
                    tft.drawFastHLine(x0 + dx + runStart, y0 + dy + py,
                                      px - runStart, colour);
                    runStart = -1;
                }
            }
        }
    };

    blit(1, 1, rim);
    blit(-1, -1, rim);
    blit(0, 0, fill);
}

void ChessGame::drawSquare(AppContext& host, uint8_t square) const {
    Ui::Renderer& tft = host.display();
    const Rect r = squareRect(host, square);
    const bool light = ((fileOf(square) + rankOf(square)) % 2) != 0;

    bool isTarget = false;
    for (uint8_t i = 0; i < targetCount_; ++i) {
        if (targets_[i] == square) { isTarget = true; break; }
    }

    uint16_t fill = light ? Ui::rgb(222, 210, 180) : Ui::rgb(120, 96, 72);
    if (square == selected_) fill = Ui::success();
    /* A fill and an outline of one rectangle, the outline in the fill's own
     * colour so nothing on the panel changes: that pair is what the d-pad's
     * selector stops at (ui/FocusRecorder.cpp, and the Linux host's
     * HostTftFocus.cpp, which notes only the rounded primitives -- hence
     * radius 0 rather than fillRect). Without it the board was one picture
     * the d-pad could not move across. */
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 0, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 0, fill);
    drawPiece(host, r, pos_.sq[square]);

    /* A legal destination is marked with a ring rather than a fill, so the
     * piece standing on a capturable square is still visible underneath. A
     * young player needs to see what they are taking. */
    if (isTarget) {
        const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        /* The squares are the board's own wood in every theme, so the theme's
         * green is measured against the one it is drawn on: a light theme's
         * dark green on the dark wood was 1.3:1, and could not be seen. */
        const uint16_t ring = Ui::seenOn(Ui::success(), fill);
        tft.drawCircle(cx, cy, static_cast<int16_t>(r.w / 2 - 2), ring);
        tft.drawCircle(cx, cy, static_cast<int16_t>(r.w / 2 - 3), ring);
    }
}

#if GUME_HAS_NAV_KEYS
/* The selector's ring is drawn across a square's edge, where a piece's rim can
 * reach, so painting the square's colour back would leave a notch in the
 * piece. Redrawing the square puts back exactly what was there. */
bool ChessGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (mode_ == Mode::Lobby) return false;
    const Rect b = boardRect(host);
    if (box.x < b.x || box.y < b.y || box.x + box.w > b.x + b.w || box.y + box.h > b.y + b.h) {
        return false;
    }
    const uint8_t square = squareAt(host, static_cast<int16_t>(box.x + box.w / 2),
                                    static_cast<int16_t>(box.y + box.h / 2));
    if (square == NO_SQ) return false;
    drawSquare(host, square);
    return true;
}
#endif

/* Two short lines rather than one sentence, and that is a measurement, not a
 * preference. In landscape the status now lives in a column about 110px wide;
 * "Checkmate - Black wins" is well past that at font 2, and TFT_eSPI does not
 * ellipsize -- drawChar simply stops once x reaches the viewport edge, so the
 * line would be cut mid-word with nothing to show it had been. Splitting the
 * headline from the detail fits both orientations and reads better anyway. */
void ChessGame::drawStatus(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const Rect r = statusRect(host);
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());

    /* Three times the English, for a translation. */
    char top[72];
    char bot[72];
    top[0] = 0;
    bot[0] = 0;
    uint16_t colour = Ui::text();

    if (mode_ == Mode::Waiting) {
        snprintf(top, sizeof(top), tr("Asking %s"), opponentLabel());
        snprintf(bot, sizeof(bot), "%s", tr("waiting..."));
        colour = Ui::muted();
    } else if (mode_ == Mode::Remote && watch_.paused() && !gameOver()) {
        /* Still here after Keep waiting has taken the card away, so a young player
         * looking at a board that will not respond is told why. */
        snprintf(top, sizeof(top), "%s", opponentLabel());
        /* Heard, but saying nothing in this game: it lost the game, started
         * another or switched Nearby off. Not the same news as silence. */
        snprintf(bot, sizeof(bot), "%s",
                 watch_.state() == NearbyWatch::State::Gone   ? tr("out of range")
                 : watch_.state() == NearbyWatch::State::Away ? tr("not in the game")
                                                              : tr("gone quiet"));
        colour = Ui::warning();
    } else {
        switch (status_) {
            case Status::Checkmate:
                /* The side to move is the one that is mated, so the winner is
                 * the other one -- stating the loser here would be a small
                 * cruelty and a large confusion. */
                snprintf(top, sizeof(top), "%s", tr("Checkmate"));
                snprintf(bot, sizeof(bot), "%s",
                         pos_.whiteToMove ? tr("Black wins") : tr("White wins"));
                colour = Ui::warning();
                break;
            /* Every draw says WHY, in words a young player can act on. "Draw" on
             * its own teaches nothing; "too few pieces" is the whole lesson of
             * the endgame they have just reached, and it is the difference
             * between the console looking broken and the console teaching. */
            case Status::Stalemate:
                snprintf(top, sizeof(top), "%s", tr("Draw"));
                snprintf(bot, sizeof(bot), "%s", tr("stalemate"));
                break;
            case Status::DrawMaterial:
                snprintf(top, sizeof(top), "%s", tr("Draw"));
                snprintf(bot, sizeof(bot), "%s", tr("too few pieces"));
                break;
            case Status::DrawFifty:
                snprintf(top, sizeof(top), "%s", tr("Draw"));
                snprintf(bot, sizeof(bot), "%s", tr("50 moves, no take"));
                break;
            case Status::Ended:
                /* NOT called a draw. A game somebody walked away from and a
                 * game the rules drew are different things, and a console that
                 * blurred them would be teaching the wrong lesson in the other
                 * direction from the one this release fixed. */
                snprintf(top, sizeof(top), "%s", tr("Game ended"));
                snprintf(bot, sizeof(bot), "%s",
                         mode_ == Mode::Remote
                             ? (endedByUs_ ? tr("you stopped it") : tr("they stopped it"))
                             : tr("no winner"));
                colour = Ui::muted();
                break;
            case Status::Check:
                snprintf(top, sizeof(top), "%s", tr("Check!"));
                snprintf(bot, sizeof(bot), "%s",
                         pos_.whiteToMove ? tr("White to move") : tr("Black to move"));
                colour = Ui::warning();
                break;
            default:
                if (mode_ == Mode::Remote && !ourTurn()) {
                    /* Second person, because in a remote game "White to move"
                     * does not tell a young player whether to pick a piece up. */
                    snprintf(top, sizeof(top), "%s", opponentLabel());
                    snprintf(bot, sizeof(bot), "%s", tr("is thinking"));
                    colour = Ui::muted();
                } else if (mode_ == Mode::Remote) {
                    snprintf(top, sizeof(top), "%s", tr("Your move"));
                    snprintf(bot, sizeof(bot), "%s",
                             remoteIsWhite_ ? tr("(White)") : tr("(Black)"));
                } else {
                    snprintf(top, sizeof(top), "%s",
                             pos_.whiteToMove ? tr("White") : tr("Black"));
                    snprintf(bot, sizeof(bot), "%s", tr("to move"));
                }
                break;
        }
    }

    const uint8_t font = statusFont(r.w);
    /* The first line's marks stand inside the box, and so do the second's. */
    const int16_t y = static_cast<int16_t>(r.y + Lang::above(font));
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    /* A translation may be wider than the panel; cut it between letters. */
    char line[72];
    Ui::fitInto(tft, top, line, sizeof(line), r.w, font);
    tft.drawString(line, r.x, y, font);
    tft.setTextColor(Ui::muted(), Ui::bg());
    Ui::fitInto(tft, bot, line, sizeof(line), r.w, font);
    tft.drawString(line, r.x, static_cast<int16_t>(y + statusPitch(font)), font);
}

/* The pieces one colour has lost, oldest first.
 *
 * Shapes at whatever size fits, for the same reason the board uses shapes: a
 * letter is a literacy test. The cell is chosen so that all fifteen a side can
 * lose fit in the strip -- shrinking until they do rather than picking a
 * number, because the strip is 110x60 in landscape on the 2.8-inch and 234x20
 * in portrait, and no single constant is right for both. */
void ChessGame::drawTaken(AppContext& host, uint8_t side) const {
    Ui::Renderer& tft = host.display();
    const Rect r = takenRect(host, side);
    if (r.w <= 0 || r.h <= 0) return;
    /* Each strip is backed by the shade its pieces are NOT, so White's losses
     * sit on the board's dark square colour and Black's on the light one.
     *
     * Both strips used the theme panel colour, and on a photographed 4-inch
     * panel the two were very hard to tell apart -- which defeats the point of
     * showing them separately at all. Borrowing the board's own two square
     * colours also says, without a label, that these pieces came off that
     * board. The pieces carry a contrasting rim of their own, so they stay
     * legible on either. */
    const uint16_t back = side == 0 ? Ui::rgb(120, 96, 72)
                                    : Ui::rgb(222, 210, 180);
    tft.fillRect(r.x, r.y, r.w, r.h, back);

    int16_t cell = 20;
    while (cell > 10 && (r.w / cell) * (r.h / cell) < MAX_TAKEN) {
        cell = static_cast<int16_t>(cell - 2);
    }
    const int16_t cols = static_cast<int16_t>(r.w / cell);
    const int16_t rows = static_cast<int16_t>(r.h / cell);
    if (cols <= 0 || rows <= 0) return;

    const uint8_t capacity = static_cast<uint8_t>(cols * rows);
    const uint8_t n = takenCount_[side];
    uint8_t shown = n < capacity ? n : capacity;
    /* If even the shrunk cell cannot hold them all, give the last slot to a
     * count rather than silently dropping pieces off the end. */
    const bool overflow = n > capacity;
    if (overflow) shown = static_cast<uint8_t>(capacity - 1);

    for (uint8_t i = 0; i < shown; ++i) {
        const Rect c{static_cast<int16_t>(r.x + (i % cols) * cell),
                     static_cast<int16_t>(r.y + (i / cols) * cell), cell, cell};
        drawPiece(host, c, taken_[side][i]);
    }
    if (overflow) {
        char more[8];
        snprintf(more, sizeof(more), "+%u", static_cast<unsigned>(n - shown));
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(side == 0 ? Ui::rgb(240, 236, 228) : Ui::rgb(60, 50, 40),
                         back);
        tft.drawString(more,
                       static_cast<int16_t>(r.x + (shown % cols) * cell + cell / 2),
                       static_cast<int16_t>(r.y + (shown / cols) * cell + cell / 2),
                       1);
        tft.setTextDatum(TL_DATUM);
    }
}

void ChessGame::drawAction(AppContext& host) const {
    Ui::Renderer& tft = host.display();
    const Rect r = actionRect(host);
    const bool over = gameOver();
    const bool confirming = !over && confirmUntilMs_ != 0;
    /* Warning colour only while it is asking. A destructive control that looks
     * alarming all the time stops meaning anything by the second game. */
    Ui::drawButton(tft, r, over ? tr("New game") : (confirming ? tr("Sure?") : tr("End game")),
                   confirming ? Ui::warning() : Ui::panel(), Ui::outline(),
                   confirming ? Ui::inkFor(Ui::warning()) : Ui::text(), false, 2);
    Ui::setNextStop(tft, over ? r : Rect{0, 0, 0, 0});   // never End game
}

/* The "Waiting for" card over the board while the other console is quiet.
 * The watch decides when; see updatePause() in ChessNet.cpp. */
void ChessGame::drawPause(AppContext& host) {
    if (mode_ != Mode::Remote || gameOver() || !watch_.cardShown()) {
        pausePainted_ = false;
        return;
    }
    Ui::Renderer& tft = host.display();
    const Rect area = boardRect(host);
    if (!pausePainted_) {
        watch_.draw(tft, area, opponentLabel(), nullptr);
        pausePainted_ = true;
        pauseSecondsDrawn_ = watch_.silentSeconds();
    } else if (pauseSecondsDrawn_ != watch_.silentSeconds()) {
        watch_.drawSeconds(tft, area, false);
        pauseSecondsDrawn_ = watch_.silentSeconds();
    }
}

void ChessGame::renderStatic(AppContext& host) {
    if (mode_ == Mode::Lobby) {
        renderLobby(host);
        return;
    }
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    for (uint8_t s = 0; s < 64; ++s) drawSquare(host, s);
    const Rect b = boardRect(host);
    tft.drawRect(b.x, b.y, b.w, b.h, Ui::outline());
    drawTaken(host, 0);
    drawTaken(host, 1);
    drawStatus(host);
    drawAction(host);
    dirtyCount_ = 0;
    statusStale_ = false;
    panelStale_ = false;
    pausePainted_ = false;   // the board was just repainted under it
    drawPause(host);
}

void ChessGame::renderDynamic(AppContext& host) {
    if (mode_ == Mode::Lobby) {
        /* The lobby is all chrome, and renderStatic() has just painted it
         * when the repaint is a whole one -- which every lobby repaint is.
         * Painting it again here cleared the screen twice for each change,
         * and the list of consoles now changes whenever one of them starts
         * or finishes something. */
        if (!needsFullRender()) renderLobby(host);
        return;
    }
    /* Only the squares that changed. A whole board is 64 fills and up to 32
     * pieces; a move touches a handful, and at 26px a square the difference is
     * the whole frame budget. */
    if (dirtyCount_ != 0) pausePainted_ = false;   // a square under the card
    for (uint8_t i = 0; i < dirtyCount_; ++i) drawSquare(host, dirtySq_[i]);
    dirtyCount_ = 0;
    /* The panel is repainted whole, unlike the board. It is a fraction of the
     * area and it changes rarely -- a capture, or the button relabelling
     * itself -- so working out which strip moved would cost more to maintain
     * than it saves, and every clear rectangle here is one more chance to take
     * a bite out of the board next to it. */
    if (panelStale_) {
        drawTaken(host, 0);
        drawTaken(host, 1);
        drawAction(host);
        panelStale_ = false;
    }
    if (statusStale_) {
        drawStatus(host);
        statusStale_ = false;
    }
    drawPause(host);
}
