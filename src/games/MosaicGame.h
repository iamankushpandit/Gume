// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"
#include "engine/PeerNames.h"
#include "ui/Lang.h"
#include "games/MosaicRules.h"
#include "games/NearbyWatch.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* Mosaic: draft coloured tiles from five plates, fill five rows, build a wall.
 *
 * Six files over one header, like the other board games:
 *   MosaicGame.cpp     flow, timers and touch
 *   MosaicDraw.cpp     the table: plates, the middle, both boards, the status
 *   MosaicScreens.cpp  the lobby, How to play and the result card
 *   MosaicNet.cpp      the lobby's consoles and a game against one of them
 *   MosaicSave.cpp     a nearby game kept in the console's own storage
 *   MosaicRules.cpp    the rules and the computer, pure and host-tested
 * and MosaicArt.h, the geometry and the tile colours every one of them reads.
 *
 * Repaint is per region. The table is twelve regions -- five plates, the
 * middle, the large board's header, rows, wall and floor, the small board and
 * the status box -- each drawn whole by an idempotent function that clears
 * its own box first. A move repaints three or four of them; markFullDirty()
 * is for entering a screen (lobby, help, a new game, the result card). */
class MosaicGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    void end(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif

    enum class Phase : uint8_t { Lobby, Help, Play, CpuThink, CpuShow, Tiling, Result, Their };
    /* Who the other seat is. Waiting is an invitation not yet answered; the
     * lobby stays up while it stands. */
    enum class Mode : uint8_t { Computer, Local, Remote, Waiting };
    /* Lobby rows for consoles in the room, and what each would do. */
    enum class RowKind : uint8_t { Invites, Asking, Playing, PlayBusy, Play, Cancel };
    static constexpr uint8_t SEAT_ROWS = 2;

    /* One bit a region; see the class comment. */
    enum Region : uint16_t {
        R_PLATE0 = 1U << 0,   // ..R_PLATE0 << 4 for the five plates
        R_MIDDLE = 1U << 5,
        R_HEAD   = 1U << 6,
        R_ROWS   = 1U << 7,
        R_WALL   = 1U << 8,
        R_FLOOR  = 1U << 9,
        R_SMALL  = 1U << 10,
        R_STATUS = 1U << 11,
        R_TABLE  = 0x0FFF,
    };

private:
    // ---- flow (MosaicGame.cpp) ----
    void startGame(AppContext& host, Mode mode, uint32_t seed);
    void enterTurn(AppContext& host);
    /* The status lines for the turn the phase is in, in the current
     * language: what enterTurn() says, and what is said again after a change
     * of language (restate()). */
    void sayTurn();
    void restate();
    void startTiling(AppContext& host);
    void tilingStep(AppContext& host);
    void finish(AppContext& host);
    void tapTable(AppContext& host, int16_t x, int16_t y);
    void select(AppContext& host, uint8_t source, uint8_t colour);
    void place(AppContext& host, uint8_t row);
    void applyMove(AppContext& host, const Mo::Move& m);
    void updateCpu(AppContext& host, uint32_t now);
    void dirtySource(uint8_t source);
    void setStatus(const char* line1, const char* line2);
    bool isComputer(uint8_t seat) const { return mode_ == Mode::Computer && seat == 1; }
    bool isRemote(uint8_t seat) const { return mode_ == Mode::Remote && seat != ourSeat_; }
    bool tableUp() const {
        return phase_ != Phase::Lobby && phase_ != Phase::Help && phase_ != Phase::Result;
    }
    const char* seatName(uint8_t seat) const;
    void setBoardStops() const;

    // ---- drawing (MosaicDraw.cpp) ----
    void drawRegions(Ui::Renderer& tft, uint16_t regions);
    void drawPlate(Ui::Renderer& tft, uint8_t i);
    void drawMiddle(Ui::Renderer& tft);
    void drawHead(Ui::Renderer& tft);
    void drawRows(Ui::Renderer& tft);
    void drawWall(Ui::Renderer& tft);
    void drawFloor(Ui::Renderer& tft);
    void drawSmall(Ui::Renderer& tft);
    void drawStatus(Ui::Renderer& tft);
    void drawTableFrame(Ui::Renderer& tft);
    void drawEndButton(Ui::Renderer& tft);
    uint16_t regionsAt(const Rect& box) const;

    // ---- screens (MosaicScreens.cpp) ----
    void drawLobby(AppContext& host);
    void drawHelp(AppContext& host);
    void drawResult(AppContext& host);
    void tapLobby(AppContext& host, int16_t x, int16_t y);
    void tapHelp(AppContext& host, int16_t x, int16_t y);
    void tapResult(AppContext& host, int16_t x, int16_t y);
    void drawLobbyRows(Ui::Renderer& tft);

    // ---- nearby (MosaicNet.cpp) ----
    static RowKind rowKind(const NearbySeat& seat);
    RowKind shownKind(const NearbySeat& seat) const;
    bool seatNow(AppContext& host, const char* id, NearbySeat& out);
    bool invitationHere(AppContext& host, const char* from, NearbySeat& out);
    void refreshSeats(AppContext& host);
    void pressSeat(AppContext& host, const NearbySeat& shown);
    void startRemote(AppContext& host, const NearbySeat& seat, uint8_t session, bool weMoveFirst,
                     bool waiting);
    void cancelAsk(AppContext& host, const char* note);
    void pollRemote(AppContext& host, uint32_t now);
    void publishMove(AppContext& host, const Mo::Move& m);
    void endRemoteByUs(AppContext& host);
    void leaveRemote(AppContext& host, const char* note);
    void closeRemote(AppContext& host);
    void holdLastWord(AppContext& host);
    bool lastWordStanding() const;
    bool undelivered() const;
    bool updatePause(AppContext& host, const TouchPoint& touch, uint32_t now);
    void drawPause(Ui::Renderer& tft);
    void tapEnd(AppContext& host);
    const char* opponentLabel() const { return PeerNames::of(opponentName_, opponent_); }

    // ---- keeping a nearby game (MosaicSave.cpp) ----
    void saveGame(AppContext& host) const;
    void forgetGame(AppContext& host) const;
    bool loadGame(AppContext& host);

    Mo::State state_{};
    Phase phase_ = Phase::Lobby;
    Mode mode_ = Mode::Computer;
    /* Which seat is this console's: 0 or 1, from the invitation's coin toss
     * in a nearby game, else 0. */
    uint8_t ourSeat_ = 0;
    /* Whose board is drawn large. This console's own against the computer or
     * another console; in a two-player game, whoever's turn it is. */
    uint8_t view_ = 0;

    /* The take being considered: a source and a colour, or NONE. The
     * computer's choice shows here too, for CPU_SHOW_MS, before it lands. */
    uint8_t selSource_ = Mo::NONE;
    uint8_t selColour_ = Mo::NONE;
    Mo::Move cpuMove_{};

    uint32_t timerMs_ = 0;
    /* Tiling: 0..ROWS-1 the rows, ROWS the floors, ROWS + 1 the next deal. */
    uint8_t tileStep_ = 0;
    /* The wall cell each player just filled, as r * 5 + col, or NONE: drawn
     * with a bright ring until the next step. */
    uint8_t glow_[Mo::PLAYERS] = {Mo::NONE, Mo::NONE};

    uint16_t regions_ = 0;
    /* Either an English literal, translated as it is drawn, or a line
     * composed in the language of saidIn_ -- room for a translation, three
     * times the English. A game kept across a change of language says its
     * turn again (restate()). */
    char status1_[84] = {0};
    char status2_[192] = {0};
    Lang::Id saidIn_ = Lang::Id::English;

    Mo::Bonus bonus_[Mo::PLAYERS] = {};
    int16_t beforeBonus_[Mo::PLAYERS] = {0, 0};
    uint32_t best_ = 0;
    bool newBest_ = false;

    // ---- nearby ----
    char opponent_[5] = {0};
    char opponentName_[11] = {0};
    uint8_t session_ = 0;
    /* Plies: one move each, counted over both consoles, seven bits. `applied_`
     * is the last ply played here; `myPly_` the last of ours on the air. */
    uint8_t applied_ = 0;
    uint8_t myPly_ = 0;
    uint8_t myFrom_ = 0;
    uint8_t myTo_ = 0;
    /* Our moves played here but not yet on the air, because the one before is
     * not acknowledged yet: at a round's end the same seat can move twice. */
    Mo::Move outbox_[2] = {};
    uint8_t outboxCount_ = 0;
    /* CpuShow is showing the other console's move, not the computer's. */
    bool showingRemote_ = false;
    bool ended_ = false;
    bool lastWordOnAir_ = false;
    uint32_t lastWordAtMs_ = 0;
    uint32_t confirmUntilMs_ = 0;
    /* The other console has played our last move on the air. */
    bool acked_ = true;

    NearbySeat seats_[SEAT_ROWS];
    uint8_t seatCount_ = 0;
    uint32_t seatsAtMs_ = 0;
    bool lobbyStale_ = false;
    bool nearbyOn_ = false;
    bool lowBattery_ = false;
    char lobbyNote_[96] = {0};

    NearbyWatch watch_;
    bool pausePainted_ = false;
    uint16_t pauseSecondsDrawn_ = 0;
};
