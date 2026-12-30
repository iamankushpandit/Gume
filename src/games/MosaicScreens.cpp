// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MosaicGame.h"

#include <stdio.h>

#include "engine/Entropy.h"
#include "engine/PeerNames.h"
#include "games/MosaicArt.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

using namespace MosaicArt;

namespace {

constexpr int16_t HERO_X = 28;
constexpr int16_t HERO_Y = 44;
constexpr int16_t HERO_TILE = 20;
constexpr int16_t HERO_PITCH = 22;
constexpr int16_t HERO_W = 5 * HERO_PITCH - 2;

/* The lobby's hero: a wall nearly finished, with two places still to fill,
 * so it reads as a game and not a logo. */
void drawHero(Ui::Renderer& tft) {
    tft.fillRoundRect(HERO_X - 7, HERO_Y - 7, HERO_W + 14, HERO_W + 14, 8, Ui::panel());
    /* Inset, so the picture is not a stop: nothing here is pressed. */
    tft.drawRoundRect(HERO_X - 6, HERO_Y - 6, HERO_W + 12, HERO_W + 12, 7, Ui::outline());
    const uint16_t ground = Ui::panel();
    for (uint8_t r = 0; r < Mo::ROWS; ++r) {
        for (uint8_t col = 0; col < Mo::COLOURS; ++col) {
            const int16_t x = static_cast<int16_t>(HERO_X + col * HERO_PITCH);
            const int16_t y = static_cast<int16_t>(HERO_Y + r * HERO_PITCH);
            const uint8_t c = Mo::wallColour(r, col);
            if ((r == 1 && col == 3) || (r == 3 && col == 1)) {
                drawWallGhost(tft, x, y, HERO_TILE, c, ground);
            } else {
                drawTile(tft, x, y, HERO_TILE, c, false);
            }
        }
    }
}

/* A strip of tiles along the foot of a screen, every hue in turn. */
void drawBorder(Ui::Renderer& tft, int16_t y, uint8_t phase) {
    for (int16_t i = 0; i < 20; ++i) {
        drawTile(tft, static_cast<int16_t>(4 + i * 16), y, 12, static_cast<uint8_t>((i + phase) % Mo::COLOURS),
                 false);
    }
}

void centred(Ui::Renderer& tft, const char* text, int16_t cx, int16_t cy, uint16_t colour, uint8_t font) {
    tft.setTextColor(colour);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(text, cx, cy, font);
    tft.setTextDatum(TL_DATUM);
}

/* Wrapped text at font 2 when it fits in `maxLines`, else font 1. */
void paragraph(Ui::Renderer& tft, const char* text, const Rect& r, uint8_t maxLines) {
    char lines[4][Ui::WRAP_LINE_MAX];
    uint8_t font = 2;
    int16_t pitch = max<int16_t>(15, Lang::lineHeight(Ui::Type::Text));
    uint8_t n = Ui::wrapLines(tft, text, r.w, 2, lines, 4);
    if (n > maxLines) {
        font = 1;
        pitch = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
        n = Ui::wrapLines(tft, text, r.w, 1, lines, 4);
    }
    if (n > 4) n = 4;
    const int16_t top = static_cast<int16_t>(r.y + (r.h - n * pitch) / 2);
    tft.setTextColor(Ui::text());
    tft.setTextDatum(ML_DATUM);
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], r.x, top + i * pitch + pitch / 2, font);
    }
    tft.setTextDatum(TL_DATUM);
}

constexpr int16_t HELP_TOP = 52;
constexpr int16_t HELP_PITCH = 38;

}   // namespace

// ----------------------------------------------------------------------
// Lobby
// ----------------------------------------------------------------------

void MosaicGame::drawLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    drawHero(tft);
    const int16_t cx = static_cast<int16_t>(HERO_X + HERO_W / 2);
    centred(tft, tr(title()), cx, 174, Ui::text(), 4);
    centred(tft, tr("Pick tiles. Build a wall."), cx, 194, Ui::muted(), 1);
    char buf[84];
    if (best_ > 0) {
        snprintf(buf, sizeof(buf), tr("Your best: %u"), static_cast<unsigned>(best_));
    } else {
        snprintf(buf, sizeof(buf), "%s", tr("Can you beat it?"));
    }
    centred(tft, buf, cx, 210, Ui::readOn(Ui::warning(), Ui::bg()), 2);

    drawButton(tft, LOBBY_CPU, tr("Play the computer"), tileColour(0));
    Ui::setNextStop(tft, LOBBY_CPU);
    drawButton(tft, LOBBY_TWO, tr("Two players here"), tileColour(3));
    drawButton(tft, LOBBY_HELP, tr("How to play"), Ui::surface());
    drawBorder(tft, 226, 0);
    drawLobbyRows(tft);
    lobbyStale_ = false;
}

/* The consoles in the room and the note under them: the part of the lobby
 * that changes on its own, repainted inside its own box. */
void MosaicGame::drawLobbyRows(Ui::Renderer& tft) {
    const int16_t top = static_cast<int16_t>(lobbyRow(0).y - 4);
    const int16_t bottom = static_cast<int16_t>(LOBBY_NOTE.y + LOBBY_NOTE.h + 2);
    tft.fillRect(LOBBY_NOTE.x, top, LOBBY_NOTE.w, bottom - top, Ui::bg());
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        const Rect r = lobbyRow(i);
        const NearbySeat& s = seats_[i];
        const char* who = PeerNames::of(s.name, s.deviceId);
        const char* partner = PeerNames::of(s.partnerName, s.partner);
        char text[128];
        uint16_t face = Ui::surface();
        bool button = true;
        switch (shownKind(s)) {
            case RowKind::Invites:
                snprintf(text, sizeof(text), tr("%s invites you"), who);
                face = Ui::success();
                break;
            case RowKind::Asking:
                snprintf(text, sizeof(text), tr("%s is asking %s"), who, partner);
                button = false;
                break;
            case RowKind::Playing:
                snprintf(text, sizeof(text), tr("%s is playing %s"), who, partner);
                button = false;
                break;
            case RowKind::PlayBusy:
                snprintf(text, sizeof(text), tr("Play %s (busy)"), who);
                break;
            case RowKind::Cancel:
                snprintf(text, sizeof(text), tr("Asking %s: cancel"), who);
                face = Ui::warning();
                break;
            default:
                snprintf(text, sizeof(text), tr("Play %s nearby"), who);
                face = tileColour(4);
                break;
        }
        const uint8_t font = tft.textWidth(text, 2) <= r.w - 10 ? 2 : 1;
        if (button) {
            drawButton(tft, r, text, face, font);
        } else {
            /* Not a button: a fill with no outline, and muted words -- a row
             * that takes no press must not be a stop. */
            tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::surface());
            centred(tft, text, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2 + 1),
                    Ui::muted(), font);
        }
    }
    /* An English literal, translated here, or a line already composed. */
    const char* note = tr(lobbyNote_);
    uint16_t colour = Ui::readOn(Ui::warning(), Ui::bg());
    if (note[0] == 0) {
        if (!nearbyOn_) {
            note = tr("Turn on Nearby in Settings to play another console");
            colour = Ui::muted();
        } else if (lowBattery_) {
            note = tr("Battery low: a nearby game may not finish");
        } else if (seatCount_ == 0) {
            note = tr("Looking for consoles nearby. Anyone near hears the moves.");
            colour = Ui::muted();
        } else {
            note = tr("Moves go by Bluetooth. Anyone near hears them.");
            colour = Ui::muted();
        }
    }
    char lines[2][Ui::WRAP_LINE_MAX];
    uint8_t n = Ui::wrapLines(tft, note, LOBBY_NOTE.w, 1, lines, 2);
    if (n > 2) n = 2;
    const int16_t step = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
    for (uint8_t i = 0; i < n; ++i) {
        centred(tft, lines[i], static_cast<int16_t>(LOBBY_NOTE.x + LOBBY_NOTE.w / 2),
                static_cast<int16_t>(LOBBY_NOTE.y + 5 + i * step), colour, 1);
    }
}

void MosaicGame::tapLobby(AppContext& host, int16_t x, int16_t y) {
    if (lobbyNote_[0] != 0) {
        lobbyNote_[0] = 0;   // "A4F2 ended the game" has been read
        lobbyStale_ = true;
    }
    const bool cpu = LOBBY_CPU.contains(x, y, 2);
    const bool two = LOBBY_TWO.contains(x, y, 2);
    if (cpu || two) {
        if (mode_ == Mode::Waiting) host.nearbyStop();   // the invitation goes
        startGame(host, cpu ? Mode::Computer : Mode::Local, Entropy::below(0xFFFFFFFFU));
        return;
    }
    if (LOBBY_HELP.contains(x, y, 2)) {
        phase_ = Phase::Help;
        host.playSound(Sound::Select);
        markFullDirty();
        return;
    }
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        if (lobbyRow(i).contains(x, y, 2)) {
            pressSeat(host, seats_[i]);
            return;
        }
    }
}

// ----------------------------------------------------------------------
// How to play
// ----------------------------------------------------------------------

void MosaicGame::drawHelp(AppContext& host) {
    Ui::Renderer& tft = host.display();
    centred(tft, tr("How to play"), 160, 41, Ui::text(), 2);
    static const char* const STEPS[4] = {
        Lang::key("Tap a colour on a plate. You take every tile of that colour, and the rest slide to the middle."),
        Lang::key("Tap one of your rows to put them there. A row saves one colour until it is full."),
        Lang::key("Tiles that do not fit fall to the floor, and the floor costs points."),
        Lang::key("Full rows put a tile on your wall; touching tiles score more. A full wall row ends it."),
    };
    for (uint8_t i = 0; i < 4; ++i) {
        const int16_t y = static_cast<int16_t>(HELP_TOP + i * HELP_PITCH);
        /* The picture for this step, in the 52px column on the left. */
        tft.fillRoundRect(8, y, 52, HELP_PITCH - 4, 6, Ui::panel());
        switch (i) {
            case 0: {
                tft.fillCircle(34, y + 17, 15, Ui::outline());
                tft.fillCircle(34, y + 17, 13, Ui::surface());
                const uint8_t tiles[4] = {2, 0, 2, 1};
                for (uint8_t k = 0; k < 4; ++k) {
                    const int16_t tx = static_cast<int16_t>(25 + (k % 2) * 10);
                    const int16_t ty = static_cast<int16_t>(y + 8 + (k / 2) * 10);
                    tft.fillRoundRect(tx, ty, 9, 9, 2, tileColour(tiles[k]));
                    if (tiles[k] == 2) tft.drawRoundRect(tx - 1, ty - 1, 11, 11, 3, Ui::text());
                }
                break;
            }
            case 1:
                for (uint8_t k = 0; k < 3; ++k) {
                    const int16_t tx = static_cast<int16_t>(14 + k * 14);
                    if (k == 0) {
                        tft.fillRoundRect(tx, y + 11, 12, 12, 3, mix(Ui::panel(), Ui::text(), 10));
                    } else {
                        drawTile(tft, tx, y + 11, 12, 2, false);
                    }
                }
                break;
            case 2:
                for (uint8_t k = 0; k < 3; ++k) {
                    const int16_t tx = static_cast<int16_t>(14 + k * 14);
                    if (k < 2) {
                        drawTile(tft, tx, y + 6, 12, k == 0 ? 3 : 1, false);
                    } else {
                        tft.fillRoundRect(tx, y + 6, 12, 12, 3, mix(Ui::panel(), Ui::error(), 20));
                    }
                }
                centred(tft, "-1 -1 -2", 34, y + 26, Ui::readOn(Ui::error(), Ui::panel()), 1);
                break;
            default:
                for (uint8_t r = 0; r < 3; ++r) {
                    for (uint8_t col = 0; col < 3; ++col) {
                        const int16_t tx = static_cast<int16_t>(19 + col * 10);
                        const int16_t ty = static_cast<int16_t>(y + 3 + r * 10);
                        const uint8_t c = Mo::wallColour(r, col);
                        const bool on = (r == 1) || (col == 1 && r == 0);
                        tft.fillRect(tx, ty, 9, 9, on ? tileColour(c) : mix(tileColour(c), Ui::panel(), 72));
                    }
                }
                tft.drawRect(28, y + 12, 11, 11, Ui::text());
                break;
        }
        paragraph(tft, tr(STEPS[i]), Rect{68, y, 246, static_cast<int16_t>(HELP_PITCH - 4)}, 2);
    }
    drawButton(tft, HELP_BACK, tr("Got it"), Ui::accent());
    Ui::setNextStop(tft, HELP_BACK);
}

void MosaicGame::tapHelp(AppContext& host, int16_t x, int16_t y) {
    if (HELP_BACK.contains(x, y, TOUCH_HIT_SLOP)) {
        phase_ = Phase::Lobby;
        host.playSound(Sound::Select);
        markFullDirty();
    }
}

// ----------------------------------------------------------------------
// The result card
// ----------------------------------------------------------------------

void MosaicGame::drawResult(AppContext& host) {
    Ui::Renderer& tft = host.display();
    /* Confetti: tiles scattered in the margins round the card. Fixed places,
     * so a repaint after the saver draws the same picture. */
    static constexpr int16_t CONFETTI[][3] = {
        {4, 36, 0},   {6, 70, 1},   {3, 108, 2},  {7, 146, 3},  {4, 186, 4},  {5, 218, 0},
        {302, 34, 2}, {300, 72, 3}, {304, 110, 4}, {301, 150, 0}, {303, 188, 1}, {300, 222, 2},
    };
    for (const auto& c : CONFETTI) {
        drawTile(tft, c[0], c[1], 13, static_cast<uint8_t>(c[2]), false);
    }
    const Rect& k = RESULT_CARD;
    tft.fillRoundRect(k.x + 2, k.y + 3, k.w, k.h, 10, mix(Ui::bg(), TFT_BLACK, 40));
    tft.fillRoundRect(k.x, k.y, k.w, k.h, 10, Ui::panel());
    tft.drawRoundRect(k.x + 1, k.y + 1, k.w - 2, k.h - 2, 9, Ui::accent());
    /* The five hues across the top of the card. */
    const int16_t seg = static_cast<int16_t>((k.w - 40) / Mo::COLOURS);
    for (uint8_t c = 0; c < Mo::COLOURS; ++c) {
        tft.fillRect(k.x + 20 + c * seg, k.y + 6, seg - 2, 4, tileColour(c));
    }

    const uint8_t w = Mo::winner(state_);
    char title[84];
    const uint16_t good = Ui::readOn(Ui::success(), Ui::panel());   // on the card
    uint16_t titleColour = Ui::text();
    if (w == Mo::NONE) {
        snprintf(title, sizeof(title), "%s", tr("A shared win!"));
    } else if (mode_ != Mode::Local) {
        if (w == ourSeat_) {
            snprintf(title, sizeof(title), "%s", tr("You win!"));
            titleColour = good;
        } else if (mode_ == Mode::Computer) {
            snprintf(title, sizeof(title), "%s", tr("The computer wins"));
        } else {
            snprintf(title, sizeof(title), tr("%s wins"), opponentLabel());
        }
    } else {
        snprintf(title, sizeof(title), tr("%s wins!"), seatName(w));
        titleColour = good;
    }
    centred(tft, title, static_cast<int16_t>(k.x + k.w / 2), k.y + 28, titleColour, 4);

    const int16_t labelX = static_cast<int16_t>(k.x + 14);
    const int16_t colX[2] = {static_cast<int16_t>(k.x + 178), static_cast<int16_t>(k.x + 238)};
    int16_t y = static_cast<int16_t>(k.y + 48);
    for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
        centred(tft, seatName(p), colX[p], y, w == p ? good : Ui::muted(), 2);
    }
    static const char* const LABELS[4] = {Lang::key("Wall"), Lang::key("Full rows  x2"),
                                          Lang::key("Full columns  x7"), Lang::key("Every colour  x10")};
    for (uint8_t row = 0; row < 4; ++row) {
        y = static_cast<int16_t>(y + 15);
        tft.setTextColor(Ui::muted());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(tr(LABELS[row]), labelX, y, Ui::Type::Text);
        for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
            char v[10];
            const Mo::Bonus& b = bonus_[p];
            const int values[4] = {beforeBonus_[p], b.rows * Mo::BONUS_ROW, b.columns * Mo::BONUS_COLUMN,
                                   b.colours * Mo::BONUS_COLOUR};
            if (row == 0) {
                snprintf(v, sizeof(v), "%d", values[0]);
            } else {
                snprintf(v, sizeof(v), "+%d", values[row]);
            }
            centred(tft, v, colX[p], y, Ui::text(), 2);
        }
    }
    y = static_cast<int16_t>(y + 10);
    tft.drawFastHLine(labelX, y, k.w - 28, Ui::outline());
    y = static_cast<int16_t>(y + 10);
    tft.setTextColor(Ui::text());
    tft.setTextDatum(ML_DATUM);
    tft.drawString(tr("Total"), labelX, y, Ui::Type::Text);
    for (uint8_t p = 0; p < Mo::PLAYERS; ++p) {
        char v[10];
        snprintf(v, sizeof(v), "%d", static_cast<int>(state_.p[p].score));
        centred(tft, v, colX[p], y, w == p ? good : Ui::text(), 2);
    }
    if (mode_ != Mode::Local) {
        char buf[84];
        if (newBest_) {
            snprintf(buf, sizeof(buf), "%s", tr("New best score!"));
        } else {
            snprintf(buf, sizeof(buf), tr("Your best: %u"), static_cast<unsigned>(best_));
        }
        centred(tft, buf, static_cast<int16_t>(k.x + k.w / 2), static_cast<int16_t>(y + 17), newBest_ ? Ui::readOn(Ui::warning(), Ui::panel()) : Ui::muted(), 1);
    }
    /* Across consoles there is no "again" without asking again: the lobby. */
    if (mode_ != Mode::Remote) drawButton(tft, RESULT_AGAIN, tr("Play again"), Ui::success());
    drawButton(tft, RESULT_MENU, tr("Menu"), Ui::surface());
    Ui::setNextStop(tft, mode_ != Mode::Remote ? RESULT_AGAIN : RESULT_MENU);
}

void MosaicGame::tapResult(AppContext& host, int16_t x, int16_t y) {
    if (mode_ != Mode::Remote && RESULT_AGAIN.contains(x, y, TOUCH_HIT_SLOP)) {
        startGame(host, mode_, Entropy::below(0xFFFFFFFFU));
    } else if (RESULT_MENU.contains(x, y, TOUCH_HIT_SLOP)) {
        if (mode_ == Mode::Remote) closeRemote(host);
        phase_ = Phase::Lobby;
        seatsAtMs_ = 0;
        host.playSound(Sound::Select);
        markFullDirty();
    }
}
