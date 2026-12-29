// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MancalaGame.h"
#include "engine/PeerNames.h"

#include <string.h>

#include "games/MancalaLayout.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

/* Every pixel of the Mancala screen. Geometry and colours are MancalaLayout.h. */

using namespace Mancala;
using namespace MancalaArt;

namespace {

constexpr uint8_t MAX_DOTS = 12;     // more in a pit is drawn as a number
constexpr uint8_t STORE_DOTS = 21;   // a store shows this many beads at most

/* Glass beads: a body and the spot of light on it. */
constexpr uint8_t BEADS[5][6] = {
    {222, 52, 72, 255, 176, 184},    // ruby
    {44, 124, 232, 176, 212, 255},   // sapphire
    {40, 180, 104, 176, 240, 196},   // jade
    {248, 182, 40, 255, 238, 168},   // amber
    {156, 96, 226, 220, 196, 255},   // amethyst
};

void drawBead(Ui::Renderer& tft, int16_t x, int16_t y, uint8_t i) {
    const uint8_t* b = BEADS[i % 5];
    tft.fillCircle(x, y, 4, Ui::rgb(b[0], b[1], b[2]));
    tft.fillCircle(x - 1, y - 1, 1, Ui::rgb(b[3], b[4], b[5]));
}

/* The recessed look: a darker band along the top of a hollow, inset far
 * enough that it stays inside the rounded corners. */
void shadeHollow(Ui::Renderer& tft, const Rect& r) {
    tft.fillCells(r.x + 6, r.y + 2, r.w - 12, 1, hollowShade());
    tft.fillCells(r.x + 5, r.y + 3, r.w - 10, 2, hollowShade());
}

/* A label that is news, not a control: flat, with no outline and no shadow,
 * so the d-pad's selector does not stop on it. */
void drawFlat(Ui::Renderer& tft, const Rect& r, const char* label, uint16_t ink) {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::surface());
    tft.setTextColor(ink, Ui::surface());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(Ui::fitted(tft, label, static_cast<int16_t>(r.w - 12), 2),
                   static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2), 2);
    tft.setTextDatum(TL_DATUM);
}

}  // namespace

uint8_t MancalaGame::lookOf(uint8_t slot) const {
    uint8_t look = LOOK_PLAIN;
    if (sowing_ && slot == sow_.at && sow_.at != sow_.from) {
        look = LOOK_LANDED;
    } else if (slot == lastFrom_ && !finished()) {
        look = LOOK_FROM;
    }
    if (slot == STORE0 || slot == STORE1) {
        if (!finished() && storeOf(board_.turn) == slot) {
            look = static_cast<uint8_t>(look | LOOK_TURN);
        } else if (board_.over && winner(board_) != DRAW && storeOf(winner(board_)) == slot) {
            /* The game is over: the winner's store wears the gold ring and
             * its name in gold, and the last pit played lets its ring go. */
            look = static_cast<uint8_t>(LOOK_FROM | LOOK_TURN);
        }
    }
    return look;
}

uint8_t MancalaGame::buttonsKey(uint32_t now) const {
    const bool confirming = confirmUntilMs_ != 0 && static_cast<int32_t>(now - confirmUntilMs_) < 0;
    return static_cast<uint8_t>(static_cast<uint8_t>(mode_) | (hard_ ? 0x08 : 0) |
                                (confirming ? 0x10 : 0) | (finished() ? 0x20 : 0));
}

void MancalaGame::drawButtons(Ui::Renderer& tft, uint32_t now) const {
    tft.fillRect(BUTTON_STRIP.x, BUTTON_STRIP.y, BUTTON_STRIP.w, BUTTON_STRIP.h, Ui::bg());
    const bool confirming = (buttonsKey(now) & 0x10) != 0;
    switch (mode_) {
        case Mode::Computer:
        case Mode::Local:
            Ui::drawButton(tft, NEW_RECT, tr("New"), Ui::accent(), Ui::outline(),
                           Ui::onFill(Ui::accent()));
            Ui::drawButton(tft, MODE_RECT,
                           mode_ == Mode::Computer ? tr("1 player") : tr("2 players"),
                           Ui::surface(), Ui::outline(), Ui::text());
            if (mode_ == Mode::Computer) {
                Ui::drawButton(tft, LEVEL_RECT, hard_ ? tr("Hard") : tr("Easy"), Ui::surface(),
                               Ui::outline(), Ui::text());
            }
            break;
        case Mode::Lobby:
        case Mode::Waiting:
            Ui::drawButton(tft, MODE_RECT, tr("Nearby"), Ui::surface(), Ui::outline(),
                           Ui::text());
            break;
        case Mode::Remote:
            if (finished()) {
                Ui::drawButton(tft, NEW_RECT, tr("New"), Ui::accent(), Ui::outline(),
                               Ui::onFill(Ui::accent()));
                Ui::drawButton(tft, MODE_RECT, tr("Nearby"), Ui::surface(), Ui::outline(),
                               Ui::text());
            } else {
                const uint16_t fill = confirming ? Ui::warning() : Ui::surface();
                Ui::drawButton(tft, NEW_RECT, confirming ? tr("Sure?") : tr("End"), fill,
                               Ui::outline(),
                               confirming ? Ui::onFill(fill) : Ui::text());
                /* Not a button while a game is on: End is the way out. */
                drawFlat(tft, MODE_RECT, tr("Nearby"), Ui::muted());
            }
            break;
    }
}

void MancalaGame::drawTally(Ui::Renderer& tft) const {
    tft.fillRect(TALLY_LEFT, NEW_RECT.y, TALLY_RIGHT - TALLY_LEFT, NEW_RECT.h, Ui::bg());
    char buf[96];
    if (mode_ == Mode::Computer) {
        snprintf(buf, sizeof(buf), tr("Won %u  Lost %u"), static_cast<unsigned>(won_),
                 static_cast<unsigned>(lost_));
    } else if (mode_ == Mode::Remote) {
        snprintf(buf, sizeof(buf), tr("vs %s"), sideName(1));
    } else {
        return;
    }
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MR_DATUM);
    tft.drawString(buf, TALLY_RIGHT, NEW_RECT.y + NEW_RECT.h / 2, mode_ == Mode::Remote ? 2 : 1);
    tft.setTextDatum(TL_DATUM);
}

/* The ground round a pit or store and the ring on it, if it has one. The
 * ground is a plain fill a pixel wider than the ring, so the two are never a
 * fill and an outline of one rectangle: only a hollow is a stop for the d-pad. */
void MancalaGame::drawHalo(Ui::Renderer& tft, const Rect& r, uint8_t look) const {
    tft.fillRect(r.x - HALO, r.y - HALO, r.w + 2 * HALO, r.h + 2 * HALO, wood());
    const uint8_t ring = look & (LOOK_FROM | LOOK_LANDED);
    if (ring != 0) {
        const uint16_t c = ring == LOOK_LANDED ? glow() : gold();
        tft.drawRoundRect(r.x - RING, r.y - RING, r.w + 2 * RING, r.h + 2 * RING, PIT_R + RING, c);
        tft.drawRoundRect(r.x - RING + 1, r.y - RING + 1, r.w + 2 * RING - 2,
                          r.h + 2 * RING - 2, PIT_R + RING - 1, c);
    }
}

/* One pit, its whole box: the halo, the hollow, its beads and the count
 * beside it. Idempotent, so a pit is repainted by running it again. */
void MancalaGame::drawPit(Ui::Renderer& tft, uint8_t slot) const {
    const Rect p = pitRect(slot);
    const uint8_t n = board_.seeds[slot];

    drawHalo(tft, p, lookOf(slot));
    if (pressable(slot)) {
        /* A fill and an outline of one rectangle: the d-pad stops here. */
        tft.fillRoundRect(p.x, p.y, p.w, p.h, PIT_R, hollow());
        tft.drawRoundRect(p.x, p.y, p.w, p.h, PIT_R, rim());
    } else {
        /* The same picture with no outline call, so it is not a stop. */
        tft.fillRoundRect(p.x, p.y, p.w, p.h, PIT_R, rim());
        tft.fillRoundRect(p.x + 1, p.y + 1, p.w - 2, p.h - 2, PIT_R - 1, hollow());
    }
    shadeHollow(tft, p);

    if (n <= MAX_DOTS) {
        /* Rows of three, the cluster centred in the hollow and a short last
         * row centred under the others, so a pit of four reads as a heap
         * rather than a list. */
        const uint8_t rows = static_cast<uint8_t>((n + 2) / 3);
        const int16_t top = static_cast<int16_t>(p.y + 3 + (p.h - rows * 10) / 2 + 5);
        for (uint8_t i = 0; i < n; ++i) {
            const uint8_t row = static_cast<uint8_t>(i / 3);
            const uint8_t inRow = static_cast<uint8_t>(n - row * 3 < 3 ? n - row * 3 : 3);
            const int16_t left = static_cast<int16_t>(p.x + p.w / 2 - (inRow - 1) * 5);
            drawBead(tft, static_cast<int16_t>(left + (i % 3) * 10),
                     static_cast<int16_t>(top + row * 10), i);
        }
    } else {
        char big[4];
        snprintf(big, sizeof(big), "%u", static_cast<unsigned>(n));
        tft.setTextColor(cream(), hollow());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(big, p.x + p.w / 2, p.y + p.h / 2 + 2, 4);
        tft.setTextDatum(TL_DATUM);
    }

    const Rect l = labelRect(slot);
    tft.fillRect(l.x, l.y, l.w, l.h, wood());
    char count[4];
    snprintf(count, sizeof(count), "%u", static_cast<unsigned>(n));
    tft.setTextColor(cream(), wood());
    tft.setTextDatum(TC_DATUM);
    tft.drawString(count, l.x + l.w / 2, l.y + 2, 1);
    tft.setTextDatum(TL_DATUM);
}

void MancalaGame::drawStore(Ui::Renderer& tft, uint8_t player) const {
    const uint8_t slot = storeOf(player);
    const Rect s = storeRect(player);
    const uint8_t look = lookOf(slot);
    const uint8_t n = board_.seeds[slot];

    drawHalo(tft, s, look);
    /* Rim and hollow as two fills: a store is never pressed. */
    tft.fillRoundRect(s.x, s.y, s.w, s.h, PIT_R, rim());
    tft.fillRoundRect(s.x + 1, s.y + 1, s.w - 2, s.h - 2, PIT_R - 1, hollow());
    shadeHollow(tft, s);

    tft.setTextDatum(TC_DATUM);
    tft.setTextColor((look & LOOK_TURN) ? gold() : cream(), hollow());
    const char* who = tr("You");
    if (mode_ == Mode::Local) {
        who = player == 0 ? tr("P1") : tr("P2");
    } else if (player == 1) {
        /* The other console's four-character tag fits; a name might not. */
        who = mode_ == Mode::Remote ? opponent_ : tr("CPU");
    }
    tft.drawString(who, s.x + s.w / 2, s.y + 8, 1);

    const uint8_t shown = n < STORE_DOTS ? n : STORE_DOTS;
    for (uint8_t i = 0; i < shown; ++i) {
        drawBead(tft, static_cast<int16_t>(s.x + 8 + (i % 3) * 10),
                 static_cast<int16_t>(s.y + 26 + (i / 3) * 10), i);
    }

    char count[4];
    snprintf(count, sizeof(count), "%u", static_cast<unsigned>(n));
    tft.setTextColor(cream(), hollow());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(count, s.x + s.w / 2, s.y + s.h - 18, 4);
    tft.setTextDatum(TL_DATUM);
}

void MancalaGame::drawMessages(Ui::Renderer& tft) const {
    const Rect m = MESSAGE_RECT;
    tft.fillRect(m.x, m.y, m.w, m.h, wood());
    tft.setTextDatum(TC_DATUM);
    /* Composed in the current language now, and cut to the strip, which a
     * translation may be longer than. */
    char line[160];
    char fit[160];
    compose(turn_, line, sizeof(line));
    Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(m.w - 4), Ui::Type::Text);
    tft.setTextColor(cream(), wood());
    tft.drawString(fit, m.x + m.w / 2, m.y + 3, Ui::Type::Text);
    compose(event_, line, sizeof(line));
    Ui::fitInto(tft, line, fit, sizeof(fit), static_cast<int16_t>(m.w - 4), Ui::Type::Caption);
    tft.setTextColor(gold(), wood());
    tft.drawString(fit, m.x + m.w / 2, m.y + m.h - 11, Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}

/* The tray: a darker frame, the wood inside it, and a line of sheen along its
 * top edge where the light catches it. */
void MancalaGame::drawTray(Ui::Renderer& tft) {
    tft.fillRoundRect(BOARD_RECT.x, BOARD_RECT.y, BOARD_RECT.w, BOARD_RECT.h, 14, woodFrame());
    tft.fillRoundRect(TRAY_RECT.x, TRAY_RECT.y, TRAY_RECT.w, TRAY_RECT.h, 12, wood());
    tft.drawFastHLine(TRAY_RECT.x + 12, TRAY_RECT.y, TRAY_RECT.w - 24, woodSheen());
}

/* The lobby: one row a console in the room, saying what it is doing. Drawn
 * whole; it changes about once a second at most, when a row would read
 * differently. */
void MancalaGame::renderLobby(AppContext& host) {
    Ui::Renderer& tft = host.display();
    char label[128];
    if (mode_ == Mode::Waiting) {
        snprintf(label, sizeof(label), tr("Asking %s to play..."), sideName(1));
        drawFlat(tft, lobbyRowRect(0), label, Ui::text());
        Ui::drawButton(tft, lobbyRowRect(1), tr("Cancel"), Ui::panel(), Ui::outline(),
                       Ui::text(), false, Ui::Type::Text);
    } else if (seatCount_ == 0) {
        drawFlat(tft, lobbyRowRect(0), tr("No console nearby yet"), Ui::muted());
    }
    for (uint8_t i = 0; mode_ == Mode::Lobby && i < seatCount_ && i < LOBBY_ROWS; ++i) {
        const NearbySeat& seat = seats_[i];
        const char* who = PeerNames::of(seat.name, seat.deviceId);
        const char* partner = PeerNames::of(seat.partnerName, seat.partner);
        const Rect r = lobbyRowRect(i);
        if (seat.inviting && seat.forThisGame) {
            snprintf(label, sizeof(label), tr("%s invites you"), who);
            Ui::drawButton(tft, r, label, Ui::success(), Ui::outline(),
                           Ui::onFill(Ui::success()), false, 2);
        } else if (seat.asking) {
            snprintf(label, sizeof(label), tr("%s is asking %s"), who, partner);
            drawFlat(tft, r, label, Ui::muted());
        } else if (seat.inGame && seat.partner[0] != 0) {
            snprintf(label, sizeof(label), tr("%s is playing %s"), who, partner);
            drawFlat(tft, r, label, Ui::muted());
        } else {
            snprintf(label, sizeof(label), seat.inGame ? tr("Play %s (in a game)") : tr("Play %s"),
                     who);
            Ui::drawButton(tft, r, label, Ui::panel(), Ui::outline(), Ui::text(), false, 2);
        }
    }

    /* The empty case names who can fix it: switching the radio on is an
     * administrator's job. A low battery outranks both -- a console that
     * dies mid-game cannot tell anyone, so this is the moment to say it. */
    const bool low = seatCount_ > 0 && host.batteryLow();
    tft.setTextDatum(BC_DATUM);
    tft.setTextColor(Ui::readOn(low ? Ui::warning() : Ui::muted(), Ui::bg()), Ui::bg());
    const char* note = low              ? tr("Battery low: a nearby game may not finish.")
                       : seatCount_ > 0 ? tr("Moves travel by Bluetooth. Anyone near hears them.")
                                        : tr("An administrator can switch Beacon and Nearby on.");
    tft.drawString(note, GAME_CANVAS_WIDTH / 2, GAME_CANVAS_HEIGHT - 6, 1);
    tft.setTextDatum(TL_DATUM);
}

void MancalaGame::drawPause(Ui::Renderer& tft) {
    if (!remote() || !watch_.cardShown()) return;
    if (!pausePainted_) {
        watch_.draw(tft, BOARD_RECT, sideName(1), nullptr);
        pausePainted_ = true;
        pauseSecondsDrawn_ = watch_.silentSeconds();
    } else if (pauseSecondsDrawn_ != watch_.silentSeconds()) {
        watch_.drawSeconds(tft, BOARD_RECT, false);
        pauseSecondsDrawn_ = watch_.silentSeconds();
    }
}

void MancalaGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    if (showsBoard()) {
        drawTray(tft);
    } else {
        renderLobby(host);
    }
    for (uint8_t& n : drawnSeeds_) n = 0xFF;
    for (uint8_t& l : drawnLook_) l = 0xFF;
    drawnLines_ = false;
    drawnWon_ = 0xFFFFFFFF;
    drawnLost_ = 0xFFFFFFFF;
    drawnButtons_ = 0xFF;
    pausePainted_ = false;
}

void MancalaGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const uint32_t now = millis();

    const uint8_t key = buttonsKey(now);
    if (key != drawnButtons_) {
        drawButtons(tft, now);
        drawTally(tft);
        drawnButtons_ = key;
        drawnWon_ = won_;
        drawnLost_ = lost_;
    }
    if (!showsBoard()) {
        Ui::setNextStop(Rect{0, 0, 0, 0});
        return;
    }
    /* The d-pad starts on this console's first pit, which is always a stop,
     * not on New, which starts the game over with no question (issue 176) --
     * until the game is over. The pause card names its own. */
    if (!(remote() && watch_.cardShown())) Ui::setNextStop(tft, finished() ? NEW_RECT : pitRect(0));
    /* Under the pause card nothing moves; repainting a pit would cut it. */
    if (!(remote() && watch_.cardShown() && pausePainted_)) {
        /* A seed landing changes one slot and moves the cyan ring off
         * another, so a step repaints two; a capture or the end a few. */
        for (uint8_t slot = 0; slot < SLOTS; ++slot) {
            const uint8_t look = lookOf(slot);
            if (board_.seeds[slot] == drawnSeeds_[slot] && look == drawnLook_[slot]) {
                continue;
            }
            if (slot == STORE0) {
                drawStore(tft, 0);
            } else if (slot == STORE1) {
                drawStore(tft, 1);
            } else {
                drawPit(tft, slot);
            }
            drawnSeeds_[slot] = board_.seeds[slot];
            drawnLook_[slot] = look;
        }
        if (!drawnLines_ || turn_ != drawnTurn_ || event_ != drawnEvent_) {
            drawMessages(tft);
            drawnTurn_ = turn_;
            drawnEvent_ = event_;
            drawnLines_ = true;
        }
    }
    if (won_ != drawnWon_ || lost_ != drawnLost_) {
        drawTally(tft);
        drawnWon_ = won_;
        drawnLost_ = lost_;
    }
    drawPause(tft);
}

#if GUME_HAS_NAV_KEYS
/* The beads are drawn over the hollow, so the selector's ring leaving a pit
 * would notch them: repaint the pit whole instead. */
bool MancalaGame::repaintUnderRing(AppContext& host, const Rect& box) {
    if (!showsBoard()) return false;
    for (uint8_t slot = 0; slot < SLOTS; ++slot) {
        if (slot == STORE0 || slot == STORE1) continue;
        const Rect p = pitRect(slot);
        if (p.x != box.x || p.y != box.y) continue;
        drawPit(host.display(), slot);
        return true;
    }
    return false;
}
#endif
