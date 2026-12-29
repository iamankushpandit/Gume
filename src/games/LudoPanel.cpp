// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "LudoGame.h"
#include "ui/Lang.h"

#include "ui/Stops.h"

using Lang::tr;

/* The panel beside the board: whose turn it is, the die, one line of news,
 * the seats and their places, and the one button. Split from LudoBoard.cpp for
 * size. Each part is repainted on its own when what it shows changes -- see
 * LudoGame::renderDynamic().
 *
 * The lobby before a game on this console -- who sits in each seat, and how
 * hard the computer plays -- is the second half of this file, drawn and
 * answered here. (The table lobby is LudoLobby.cpp.) */

namespace {

uint16_t dieFace() { return Ui::rgb(252, 252, 250); }

/* The panel: beside the board in landscape, under it in portrait. Two
 * layouts, one per canvas (Game::playsInPortrait()); every draw and hit test
 * asks panelFor() with the canvas it has now.
 *
 * Landscape is the column this screen always had, number for number: whose
 * turn, the die, the news, the seats, the button, top to bottom.
 *
 * Portrait has 86px under the board and the whole width, so it is two
 * columns: the seats and the news on the left, the die and the button on the
 * right. It has no turn line: the die's frame is already the colour of whose
 * turn it is and the seat list's dot blinks beside them, which is what the
 * line said in words, and it is the one piece that does not fit. */
struct PanelLayout {
    Rect turn;      // w == 0: not drawn
    Rect die;
    Rect message;
    Rect seats;
    int16_t seatRowH;
    Rect action;
};

constexpr PanelLayout panelFor(bool tall) {
    return tall ? PanelLayout{Rect{0, 0, 0, 0},
                              Rect{160, 234, 44, 44},
                              Rect{10, 298, 118, 18},
                              Rect{10, 232, 118, 4 * 16}, 16,
                              Rect{136, 286, 92, 28}}
                : PanelLayout{Rect{209, 38, 105, 18},
                              Rect{209 + (105 - 44) / 2, 62, 44, 44},
                              Rect{209, 112, 105, 18},
                              Rect{209, 132, 105, 4 * 17}, 17,
                              Rect{209 + 6, 204, 105 - 14, 28}};
}

constexpr PanelLayout LAND_PANEL = panelFor(false);
constexpr PanelLayout PORT_PANEL = panelFor(true);
constexpr int16_t LAND_W = GAME_CANVAS_WIDTH, LAND_H = GAME_CANVAS_HEIGHT;
constexpr int16_t PORT_W = GAME_CANVAS_HEIGHT, PORT_H = GAME_CANVAS_WIDTH;
static_assert(LAND_PANEL.turn.x + LAND_PANEL.turn.w == LAND_W - 6, "landscape's panel moved");
static_assert(LAND_PANEL.seats.w >= 100 && PORT_PANEL.seats.w >= 100 &&
                  PORT_PANEL.message.w >= LAND_PANEL.message.w,
              "the panel must hold 'Yellow (CPU)' at font 2, and the news as landscape does");
static_assert(LAND_PANEL.seats.y + LAND_PANEL.seats.h <= LAND_PANEL.action.y &&
                  PORT_PANEL.seats.y + PORT_PANEL.seats.h <= PORT_PANEL.message.y &&
                  PORT_PANEL.die.y + PORT_PANEL.die.h <= PORT_PANEL.action.y &&
                  PORT_PANEL.seats.x + PORT_PANEL.seats.w <= PORT_PANEL.action.x,
              "seat rows run into the button or the news, or the die into the button");
static_assert(LAND_PANEL.action.y + LAND_PANEL.action.h + Ui::BUTTON_SHADOW_DY <= LAND_H &&
                  PORT_PANEL.action.y + PORT_PANEL.action.h + Ui::BUTTON_SHADOW_DY <= PORT_H &&
                  PORT_PANEL.message.y + PORT_PANEL.message.h <= PORT_H &&
                  PORT_PANEL.action.x + PORT_PANEL.action.w + Ui::BUTTON_SHADOW_DX <= PORT_W,
              "the button's shadow or the news falls off the canvas");

const char* placeName(uint8_t place) {
    static const char* const NAMES[5] = {"", Lang::key("1st"), Lang::key("2nd"),
                                         Lang::key("3rd"), Lang::key("4th")};
    return place >= 1 && place <= 4 ? Lang::tr(NAMES[place]) : "";
}

}   // namespace

Rect LudoGame::dieRect() const {
    static_assert(LAND_PANEL.turn.x == LAND_BOARD_X + BOARD_PX + 8, "the panel must start beside the board");
    static_assert(LAND_BOARD_Y + BOARD_PX <= LAND_H, "the board falls off the canvas");
    static_assert(PORT_BOARD_Y - 1 >= TOP_BAR_HEIGHT && PORT_W - BOARD_PX - 2 * PORT_BOARD_X <= 1 &&
                      PORT_BOARD_Y + BOARD_PX + 1 < PORT_PANEL.seats.y,
                  "portrait's board must be centred under the top bar and above the panel");
    return panelFor(tall_).die;
}

Rect LudoGame::actionRect() const { return panelFor(tall_).action; }

void LudoGame::tellStops() const {
    if (mode_ != Mode::Play) {
        Ui::clearBoardStops();   // the lobbies are buttons, always pressable
        return;
    }
    /* A press on the board or the die does something only when a person at
     * this console has to roll or to pick a token -- not on another console's
     * turn or a computer's, during a hop or a notice, once the game is over,
     * or while the table is paused for a quiet console. */
    const bool live = !state_.over && !ended_ &&
                      (phase_ == Phase::Roll || phase_ == Phase::Choose) &&
                      ownsSeat(state_.turn) && !isComputer(state_.turn) &&
                      !(net_ && watch_.paused());
    /* The board whole, bottom row included, and the die as a rectangle of its
     * own beside it: End game sits under the die and is in neither, so it
     * goes on taking a press whatever the board is doing. */
    /* Another console's turn, a computer's or a hop: the board's stops stay
     * and take no press, so the ring stays where the player left it
     * (issue 180). */
    const bool waits = !state_.over && !ended_ && !(net_ && watch_.paused()) &&
                       (phase_ == Phase::Roll || phase_ == Phase::Choose || phase_ == Phase::Moving);
    Ui::setBoardStops(boardRect(), Ui::boardNow(live, waits), dieRect());
}

// ---- the panel ---------------------------------------------------------------

void LudoGame::drawTurn(Ui::Renderer& tft) const {
    const Rect TURN_RECT = panelFor(tall_).turn;
    if (TURN_RECT.w == 0) return;
    tft.fillRect(TURN_RECT.x, TURN_RECT.y, TURN_RECT.w, TURN_RECT.h, Ui::bg());
    if (phase_ == Phase::Over) {
        Ui::drawLabel(tft, TURN_RECT, tr("Game over"), Ui::text(), Ui::Type::Text, Align::Center);
        return;
    }
    const uint8_t seat = state_.turn;
    drawToken(tft, TURN_RECT.x + 7, TURN_RECT.y + TURN_RECT.h / 2, seat, 6, 1);
    char line[48];
    /* At a table the colour is already the token beside it; what a player
     * needs is WHO -- "You", a console's name, or the computer. */
    const char* label = seatLabel(seat);
    if (label != nullptr) {
        snprintf(line, sizeof(line), "%s", label);
    } else {
        snprintf(line, sizeof(line), isComputer(seat) ? tr("%s (CPU)") : "%s", tr(seatName(seat)));
    }
    tft.setTextColor(Ui::text(), Ui::bg());
    char fit[48];
    Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(TURN_RECT.w - 17), Ui::Type::Text);
    tft.drawString(fit, TURN_RECT.x + 17, TURN_RECT.y + 1, Ui::Type::Text);
}

void LudoGame::drawDie(Ui::Renderer& tft, bool frameOn) const {
    const Rect r = dieRect();
    /* The frame is the colour of whoever the die belongs to right now, so a
     * glance at it answers "whose go is it?" without reading anything. */
    const uint16_t frame = phase_ == Phase::Over ? Ui::outline()
                           : frameOn            ? seatColour(state_.turn)
                                                : Ui::bg();
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, frame);
    /* An outline in the frame's own colour, so nothing changes on the panel:
     * a fill and an outline of one rectangle is what the d-pad's selector
     * stops at, and A on the die rolls it. */
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, frame);
    tft.fillRoundRect(r.x + 4, r.y + 4, r.w - 8, r.h - 8, 6, dieFace());
    if (face_ < 1 || face_ > 6) {
        return;   // blank until rolled
    }
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    constexpr int16_t D = 10;
    constexpr int16_t PIP = 4;
    const bool centre = face_ & 1;
    const bool corners = face_ >= 2;
    const bool others = face_ >= 4;
    const bool sides = face_ == 6;
    if (centre) tft.fillCircle(cx, cy, PIP, inkColour());
    if (corners) {
        tft.fillCircle(cx - D, cy - D, PIP, inkColour());
        tft.fillCircle(cx + D, cy + D, PIP, inkColour());
    }
    if (others) {
        tft.fillCircle(cx + D, cy - D, PIP, inkColour());
        tft.fillCircle(cx - D, cy + D, PIP, inkColour());
    }
    if (sides) {
        tft.fillCircle(cx - D, cy, PIP, inkColour());
        tft.fillCircle(cx + D, cy, PIP, inkColour());
    }
}

void LudoGame::drawMessage(Ui::Renderer& tft) const {
    const Rect MESSAGE_RECT = panelFor(tall_).message;
    tft.fillRect(MESSAGE_RECT.x, MESSAGE_RECT.y, MESSAGE_RECT.w, MESSAGE_RECT.h, Ui::bg());
    if (message_[0] == 0) {
        return;
    }
    /* Composed now, in the language of the moment, from the English. */
    char words[72];
    if (messageWho_[0] != 0) {
        snprintf(words, sizeof(words), tr(message_), messageWho_);
    } else {
        snprintf(words, sizeof(words), "%s", tr(message_));
    }
    if (messageSeat_ >= Ludo::SEATS) {
        char fit[72];
        Ui::fitInto(tft, words, fit, sizeof(fit), MESSAGE_RECT.w, Ui::Type::Text);
        Ui::drawLabel(tft, MESSAGE_RECT, fit, Ui::text(), Ui::Type::Text, Align::Center);
        return;
    }
    /* The words, a gap, then the seat's token -- centred as one line. */
    constexpr int16_t GAP = 4;
    const int16_t tokenW = 2 * TOKEN_R + 1;
    char fit[72];
    Ui::fitInto(tft, words, fit, sizeof(fit),
                static_cast<int16_t>(MESSAGE_RECT.w - GAP - tokenW), Ui::Type::Text);
    const int16_t textW = tft.textWidth(fit, Ui::Type::Text);
    const int16_t x0 = static_cast<int16_t>(MESSAGE_RECT.x + (MESSAGE_RECT.w - textW - GAP - tokenW) / 2);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(fit, x0, MESSAGE_RECT.y + 1, Ui::Type::Text);
    drawToken(tft, static_cast<int16_t>(x0 + textW + GAP + TOKEN_R),
              static_cast<int16_t>(MESSAGE_RECT.y + MESSAGE_RECT.h / 2), messageSeat_, TOKEN_R, 1);
}

/* Each seat's row: the turn dot, the token, the name, and a place or "CPU" on
 * the right. The dot sits in its own column so it can be cleared without
 * touching anything else in the row. */
namespace {
constexpr int16_t DOT_DX = 4;
constexpr int16_t DOT_R = 3;
constexpr int16_t ROW_TOKEN_DX = 14;
constexpr int16_t ROW_NAME_DX = 23;
}   // namespace

void LudoGame::drawTurnDot(Ui::Renderer& tft, uint8_t seat, bool on) const {
    /* Clearing the dot must never nick the token beside it. */
    static_assert(DOT_DX + DOT_R < ROW_TOKEN_DX - TOKEN_R, "the turn dot overlaps the token");
    static_assert(ROW_TOKEN_DX + TOKEN_R < ROW_NAME_DX, "the token overlaps the name");
    const Rect SEATS_RECT = panelFor(tall_).seats;
    const int16_t SEAT_ROW_H = panelFor(tall_).seatRowH;
    int16_t y = SEATS_RECT.y;
    for (uint8_t s = 0; s < Ludo::SEATS; ++s) {
        if (!Ludo::playing(state_, s)) {
            continue;
        }
        if (s == seat) {
            tft.fillCircle(SEATS_RECT.x + DOT_DX, y + SEAT_ROW_H / 2, DOT_R,
                           on ? Ui::text() : Ui::bg());
            return;
        }
        y = static_cast<int16_t>(y + SEAT_ROW_H);
    }
}

void LudoGame::drawSeats(Ui::Renderer& tft) const {
    const Rect SEATS_RECT = panelFor(tall_).seats;
    const int16_t SEAT_ROW_H = panelFor(tall_).seatRowH;
    tft.fillRect(SEATS_RECT.x, SEATS_RECT.y, SEATS_RECT.w, SEATS_RECT.h, Ui::bg());
    int16_t y = SEATS_RECT.y;
    for (uint8_t s = 0; s < Ludo::SEATS; ++s) {
        if (!Ludo::playing(state_, s)) {
            continue;
        }
        drawToken(tft, SEATS_RECT.x + ROW_TOKEN_DX, y + SEAT_ROW_H / 2, s, TOKEN_R, 1);
        tft.setTextColor(Ui::text(), Ui::bg());
        const char* label = seatLabel(s);
        tft.drawString(label != nullptr ? label : tr(seatName(s)), SEATS_RECT.x + ROW_NAME_DX, y + 1, Ui::Type::Text);
        const char* right = state_.place[s] != 0 ? placeName(state_.place[s])
                            : (label == nullptr && isComputer(s)) ? tr("CPU") : "";
        if (right[0] != 0) {
            tft.setTextDatum(TR_DATUM);
            tft.setTextColor(state_.place[s] != 0 ? Ui::text() : Ui::muted(), Ui::bg());
            tft.drawString(right, SEATS_RECT.x + SEATS_RECT.w - 2, y + 1, 2);
            tft.setTextDatum(TL_DATUM);
        }
        y = static_cast<int16_t>(y + SEAT_ROW_H);
    }
}

void LudoGame::drawAction(Ui::Renderer& tft, bool sure) const {
    const Rect r = actionRect();
    tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    if (phase_ == Phase::Over) {
        Ui::drawButton(tft, r, tr("New game"), Ui::success(), Ui::outline(),
                       Ui::inkFor(Ui::success()));
    } else if (sure) {
        Ui::drawButton(tft, r, tr("Sure?"), Ui::warning(), Ui::outline(), Ui::inkFor(Ui::warning()));
    } else {
        Ui::drawButton(tft, r, tr("End game"), Ui::panel(), Ui::outline(), Ui::text());
    }
    Ui::setNextStop(tft, phase_ == Phase::Over ? r : Rect{0, 0, 0, 0});   // never End game
}

// ---- the lobby ---------------------------------------------------------------
//
// Four chips, one per colour, each cycling Empty -> Player -> Computer on a
// tap; the level toggle; a hint that says why Start is greyed when it is; and
// Start. Everything here is redrawn whole on any change -- the lobby is a
// handful of fixed rectangles, each painted by an idempotent function, so
// there is nothing to be gained by tracking which one changed.

namespace {

/* Chips sit in the same corners as the yards they stand for. Two layouts:
 * landscape's is the one this lobby always had, and portrait's stacks the
 * same pieces down its taller canvas -- the chips a little taller, the level
 * under its label, the hint with room for two lines, Start and Nearby bigger. */
struct LobbyLayout {
    int16_t chipX, chipY, chipW, chipH, chipGapX, chipGapY;
    Rect levelLabel;   // drawLabel() puts left-aligned text at the rect's top
    int16_t levelX, levelY, levelW, levelH, levelStep;
    Rect hint;
    Rect start, nearby;
};

constexpr LobbyLayout lobbyFor(bool tall) {
    return tall ? LobbyLayout{10, 38, 106, 52, 8, 8,
                              Rect{10, 158, 220, 16},
                              10, 178, 106, 32, 114,
                              Rect{10, 220, 220, 36},
                              Rect{10, 266, 106, 40}, Rect{124, 266, 106, 40}}
                /* 145 is the 16px line centred on the level buttons' 30px row
                 * rather than the row itself. */
                : LobbyLayout{8, 38, 148, 44, 8, 6,
                              Rect{8, 145, 100, 16},
                              112, 138, 94, 30, 100,
                              Rect{8, 176, 304, 18},
                              Rect{60, 198, 120, 34}, Rect{192, 198, 120, 34}};
}

constexpr LobbyLayout LAND_LOBBY = lobbyFor(false);
constexpr LobbyLayout PORT_LOBBY = lobbyFor(true);
static_assert(LAND_LOBBY.start.y + LAND_LOBBY.start.h + Ui::BUTTON_SHADOW_DY <= LAND_H &&
                  PORT_LOBBY.start.y + PORT_LOBBY.start.h + Ui::BUTTON_SHADOW_DY <= PORT_H,
              "Start's shadow falls off the canvas");
static_assert(LAND_LOBBY.start.x + LAND_LOBBY.start.w + Ui::BUTTON_SHADOW_DX < LAND_LOBBY.nearby.x &&
                  PORT_LOBBY.start.x + PORT_LOBBY.start.w + Ui::BUTTON_SHADOW_DX < PORT_LOBBY.nearby.x &&
                  PORT_LOBBY.nearby.x + PORT_LOBBY.nearby.w + Ui::BUTTON_SHADOW_DX <= PORT_W,
              "Start and Nearby overlap, or leave the canvas");
static_assert(PORT_LOBBY.chipX * 2 + PORT_LOBBY.chipW * 2 + PORT_LOBBY.chipGapX == PORT_W &&
                  PORT_LOBBY.chipY + 2 * PORT_LOBBY.chipH + PORT_LOBBY.chipGapY < PORT_LOBBY.levelLabel.y &&
                  PORT_LOBBY.levelY + PORT_LOBBY.levelH + Ui::BUTTON_SHADOW_DY < PORT_LOBBY.hint.y &&
                  PORT_LOBBY.hint.y + PORT_LOBBY.hint.h < PORT_LOBBY.start.y,
              "portrait's lobby pieces run into each other");
/* "Computer" at font 2 beside the token, in the narrower portrait chip. */
static_assert(PORT_LOBBY.chipW - 40 >= 64, "a portrait seat chip cannot hold 'Computer'");

/* How often the lobby looks at the room for an invitation or a table. */
constexpr uint32_t ROOM_REFRESH_MS = 1000;

}   // namespace

Rect LudoGame::seatChipRect(uint8_t seat) const {
    /* Laid out like the yards: Red top left, Green top right, Yellow bottom
     * right, Blue bottom left -- so a young player finds a colour where the board
     * keeps it. */
    const LobbyLayout l = lobbyFor(tall_);
    const int16_t col = (seat == 1 || seat == 2) ? 1 : 0;
    const int16_t row = seat >= 2 ? 1 : 0;
    return Rect{static_cast<int16_t>(l.chipX + col * (l.chipW + l.chipGapX)),
                static_cast<int16_t>(l.chipY + row * (l.chipH + l.chipGapY)), l.chipW, l.chipH};
}

Rect LudoGame::levelRect(uint8_t level) const {
    const LobbyLayout l = lobbyFor(tall_);
    return Rect{static_cast<int16_t>(l.levelX + level * l.levelStep), l.levelY, l.levelW, l.levelH};
}

Rect LudoGame::startRect() const { return lobbyFor(tall_).start; }
Rect LudoGame::nearbyRect() const { return lobbyFor(tall_).nearby; }

void LudoGame::drawSeatChip(Ui::Renderer& tft, uint8_t seat) const {
    const Rect r = seatChipRect(seat);
    const bool empty = kind_[seat] == SeatKind::Empty;
    const uint16_t fill = empty ? Ui::surface() : seatColour(seat);
    const uint16_t text = empty ? Ui::muted() : seatText(seat);
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
    const int16_t tx = static_cast<int16_t>(r.x + 20);
    const int16_t ty = static_cast<int16_t>(r.y + r.h / 2);
    tft.fillCircle(tx, ty, 12, paperColour());
    drawToken(tft, tx, ty, seat, 8, 1);
    static const char* const KINDS[3] = {Lang::key("Empty"), Lang::key("Player"),
                                         Lang::key("Computer")};
    tft.setTextColor(text);
    /* The two lines centred on the chip: 5 and 23 on landscape's 44px. */
    const int16_t top = static_cast<int16_t>(r.y + (r.h - 44) / 2);
    char fit[48];
    const int16_t textW = static_cast<int16_t>(r.w - 44);
    Ui::fitInto(tft, tr(seatName(seat)), fit, sizeof(fit), textW, Ui::Type::Text);
    tft.drawString(fit, r.x + 40, top + 5, Ui::Type::Text);
    Ui::fitInto(tft, tr(KINDS[static_cast<uint8_t>(kind_[seat])]), fit, sizeof(fit), textW, Ui::Type::Text);
    tft.drawString(fit, r.x + 40, top + 23, Ui::Type::Text);
}

void LudoGame::drawLevel(Ui::Renderer& tft) const {
    static const char* const LEVELS[2] = {Lang::key("Easy"), Lang::key("Normal")};
    Ui::drawLabel(tft, lobbyFor(tall_).levelLabel, tr("Computer"), Ui::text(), Ui::Type::Text, Align::Left);
    for (uint8_t lv = 0; lv < 2; ++lv) {
        const Rect r = levelRect(lv);
        const bool on = static_cast<uint8_t>(level_) == lv;
        tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
        /* The chosen one inverted, which has contrast in every theme without
         * borrowing a colour that means something else. */
        Ui::drawButton(tft, r, tr(LEVELS[lv]), on ? Ui::text() : Ui::surface(), Ui::outline(),
                       on ? Ui::bg() : Ui::text());
    }
}

namespace {
/* One centred line where it fits, which every hint does in landscape; two
 * where it does not, on portrait's narrower canvas. Font 2 lines are 18px. */
void drawHint(Ui::Renderer& tft, const Rect& r, const char* text, uint16_t colour) {
    if (tft.textWidth(text, 2) <= r.w) {
        Ui::drawLabel(tft, r, text, colour, 2, Align::Center);
        return;
    }
    char lines[2][Ui::WRAP_LINE_MAX];
    const uint8_t n = Ui::wrapLines(tft, text, r.w, 2, lines, 2);
    const uint8_t shown = n < 2 ? n : 2;
    const int16_t step = max<int16_t>(18, Lang::lineHeight(Ui::Type::Text));
    int16_t y = static_cast<int16_t>(r.y + r.h / 2 - (shown - 1) * step / 2);
    for (uint8_t i = 0; i < shown; ++i) {
        Ui::drawLabel(tft, Rect{r.x, static_cast<int16_t>(y - step / 2), r.w, step}, lines[i],
                      colour, Ui::Type::Text, Align::Center);
        y = static_cast<int16_t>(y + step);
    }
}
}   // namespace

void LudoGame::drawLobbyHint(Ui::Renderer& tft) const {
    const Rect HINT_RECT = lobbyFor(tall_).hint;
    tft.fillRect(HINT_RECT.x, HINT_RECT.y, HINT_RECT.w, HINT_RECT.h, Ui::bg());
    if (lobbyNote_ != nullptr) {
        /* Why the game just vanished. Outranks everything until tapped. */
        char note[120];
        snprintf(note, sizeof(note), tr(lobbyNote_), lobbyNoteWho_);
        drawHint(tft, HINT_RECT, note, Ui::warning());
        return;
    }
    if (inviteWaiting_) {
        /* The notice announced it and has gone; this is where it is still
         * answerable from. */
        drawHint(tft, HINT_RECT, tr("Invitation waiting: tap Nearby"), Ui::success());
        return;
    }
    if (tableOpen_) {
        /* Nobody asked this console, but a table being gathered can be sat
         * at all the same, and nothing else on this screen would say so. */
        drawHint(tft, HINT_RECT, tr("A table is open: tap Nearby"), Ui::success());
        return;
    }
    uint8_t seats = 0;
    bool player = false;
    for (uint8_t s = 0; s < Ludo::SEATS; ++s) {
        seats = static_cast<uint8_t>(seats + (kind_[s] != SeatKind::Empty ? 1 : 0));
        player = player || kind_[s] == SeatKind::Player;
    }
    const char* hint = seats < 2 ? tr("Two seats are needed to play")
                       : !player ? tr("Someone has to be a Player")
                                 : tr("Tap a seat to change who sits there");
    drawHint(tft, HINT_RECT, hint, canStart() ? Ui::muted() : Ui::warning());
}

void LudoGame::renderLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    for (uint8_t s = 0; s < Ludo::SEATS; ++s) {
        drawSeatChip(tft, s);
    }
    drawLevel(tft);
    drawLobbyHint(tft);
    const Rect START_RECT = startRect();
    const Rect NEARBY_RECT = nearbyRect();
    for (const Rect& r : {START_RECT, NEARBY_RECT}) {
        tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
    }
    Ui::drawPagerButton(tft, START_RECT, tr("Start"), canStart());
    /* Named whether it can start or not, so a seat changed does not pull a
     * key's selector off the chip; greyed, it is no stop. */
    Ui::setNextStop(tft, START_RECT);
    Ui::drawButton(tft, NEARBY_RECT, tr("Nearby"), inviteWaiting_ ? Ui::success() : Ui::panel(),
                   Ui::outline(), inviteWaiting_ ? Ui::inkFor(Ui::success()) : Ui::text());
}

void LudoGame::updateLobby(AppContext& host, const TouchPoint& touch) {
    /* An invitation to Ludo is announced in a notice by the service; the
     * lobby says where to answer it, and says so too when somebody in the
     * room is gathering a table. Re-read on the peer cadence, not every
     * frame. */
    const uint32_t now = millis();
    if (now - peersAtMs_ >= ROOM_REFRESH_MS) {
        peersAtMs_ = now;
        NearbySeat seat;
        const bool waiting = host.nearbyInviteForUs(seat) && seat.forThisGame;
        bool open = false;
        const uint8_t n = host.nearbySeatCount();
        for (uint8_t i = 0; i < n && !open; ++i) {
            open = host.nearbySeatAt(i, seat) && seat.asking;
        }
        if (waiting != inviteWaiting_ || open != tableOpen_) {
            inviteWaiting_ = waiting;
            tableOpen_ = open;
            lobbyStale_ = true;
            markDirty();
        }
    }
    if (!touch.justPressed) {
        return;
    }
    if (lobbyNote_ != nullptr) {
        /* "A4F2 ended the game" has been seen; any tap retires it. */
        lobbyNote_ = nullptr;
        lobbyStale_ = true;
        markDirty();
    }
    for (uint8_t s = 0; s < Ludo::SEATS; ++s) {
        if (seatChipRect(s).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            /* Empty -> Player -> Computer -> Empty: one tap per step, and the
             * chip says what it is now rather than what a tap will do. */
            kind_[s] = static_cast<SeatKind>((static_cast<uint8_t>(kind_[s]) + 1) % 3);
            lobbyStale_ = true;
            host.playSound(Sound::Tap);
            saveGame(host);
            markDirty();
            return;
        }
    }
    for (uint8_t lv = 0; lv < 2; ++lv) {
        if (levelRect(lv).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            level_ = static_cast<Ludo::Level>(lv);
            lobbyStale_ = true;
            host.playSound(Sound::Tap);
            saveGame(host);
            markDirty();
            return;
        }
    }
    if (nearbyRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        host.playSound(Sound::Select);
        openTable(host);
        return;
    }
    if (startRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (canStart()) {
            startGame(host);
        } else {
            host.beepError();
        }
    }
}
