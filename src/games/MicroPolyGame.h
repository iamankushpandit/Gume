// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdio.h>
#include <string.h>

#include "engine/Game.h"
#include "games/MicroPolyDeal.h"
#include "games/MicroPolyRules.h"
#include "games/NearbyWatch.h"
#include "ui/Ui.h"

struct AppMetadata;

const AppMetadata& microPolyAppMetadata();

/* MicroPoly: buy streets, collect rent, build houses -- for two to four on one
 * console (any mix of players and computers), or two consoles in the room.
 *
 * The rules are in MicroPolyRules and nothing here decides what is legal.
 * This file is the table: who sits where, the buttons, the hopping token, the
 * card in the middle of the board and the nearby session.
 *
 * Fixed 320x240 landscape canvas, no followsLayout. The board is a 7x7 ring
 * of 29px squares on the left; its middle holds the MicroPoly banner, a card
 * (the street just landed on or tapped, or the Lucky card just turned over)
 * and the dice. The panel on the right is the players and their money, one
 * line of news and three buttons.
 *
 * The screen draws `view_`, not the rules state: a choice is applied to the
 * rules at once and saved at once, and the hopping token is `view_` catching
 * up a square at a time, as in Ludo. Repaint is per square plus the parts of
 * the panel and the middle, each only when what it shows changed.
 *
 * Remembered like Ludo: saved after every choice, and End game asks twice.
 * No score: a win is not a number. */
class MicroPolyGame : public AppGame {
public:
#if GUME_HAS_NAV_KEYS
    /* Puts back what the d-pad selector's ring covered (Game.h). */
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    void end(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;

    enum class SeatKind : uint8_t { Empty = 0, Player = 1, Computer = 2 };

private:
    /*   Lobby     who plays, and how long
     *   Local     a game on this console
     *   Waiting   we invited a console and it has not answered yet
     *   Remote    a game against another console */
    enum class Mode : uint8_t { Lobby, Local, Waiting, Remote };

    // ---- flow (MicroPolyGame.cpp) ------------------------------------------
    void startLocal(AppContext& host);
    /* Make a choice for the player to move. `here` is true when it was made
     * on this console (a person here or our computer), so in a nearby game it
     * goes on the air. False, with a buzz for a person, when not legal. */
    bool choose(AppContext& host, Mp::Act act, uint8_t square, bool here);
    /* What a choice did, on screen: sounds, the news line, the card in the
     * middle and the token's hop. */
    void show(AppContext& host, const Mp::Event& ev, const Mp::State& before);
    void stepHop(AppContext& host, uint32_t now);
    void finishHop(AppContext& host);
    void updatePlay(AppContext& host, const TouchPoint& touch, uint32_t now);
    void updateComputer(AppContext& host, uint32_t now);
    void pressPrimary(AppContext& host);
    void pressSecondary(AppContext& host);
    void pressAction(AppContext& host, uint32_t now);
    void tapSquare(AppContext& host, uint8_t square);
    /** Does a person on this console decide for `seat`? */
    bool humanHere(uint8_t seat) const;
    bool isComputer(uint8_t seat) const;
    /** Is it a person here who chooses now, with nothing animating? */
    bool ourMove() const;
    const char* seatName(uint8_t seat) const;
    void setMessage(const char* text);
    /** The news line as the state alone says it: on restore and after a pause. */
    void setPhaseMessage();
    /** Point the middle at a square, or at nothing (NO_SQUARE). */
    void focus(uint8_t square);
    /** Mark everything that differs between what was drawn and `next`. */
    void markChanges(const Mp::State& was, const Mp::State& next);
    void markSquare(uint8_t square) { dirty_ |= (1UL << square); }

    // ---- nearby (MicroPolyNet.cpp) -------------------------------------------
    enum class RowKind : uint8_t { Invites, Asking, Playing, PlayBusy, Play };
    static RowKind rowKind(const NearbySeat& seat);
    static bool rowPressable(RowKind kind) {
        return kind != RowKind::Asking && kind != RowKind::Playing;
    }
    void updateLobby(AppContext& host, const TouchPoint& touch);
    void refreshSeats(AppContext& host);
    void pressSeat(AppContext& host, const NearbySeat& shown);
    static bool seatNow(AppContext& host, const char* id, NearbySeat& out);
    static bool invitationHere(AppContext& host, const char* from, NearbySeat& out);
    void cancelAsk(AppContext& host, const char* note);
    void startRemote(AppContext& host, const NearbySeat& seat, uint8_t session, bool weFirst,
                     bool waiting);
    void beginRemoteGame(AppContext& host);
    void pollRemote(AppContext& host, uint32_t now);
    void leaveRemote(AppContext& host, const char* note);
    void endRemoteByUs(AppContext& host);
    bool closeRemote(AppContext& host, uint32_t now);
    void holdLastWord(AppContext& host);
    bool lastWordStanding() const;
    /** A nearby game that is over whose last choice of ours has not arrived. */
    bool undelivered() const;
    bool updatePause(AppContext& host, const TouchPoint& touch, uint32_t now);
    void drawPause(Ui::Renderer& tft);

    // ---- save (MicroPolySave.cpp) ------------------------------------------------
    struct Saved;
    void saveGame(AppContext& host) const;
    void forgetGame(AppContext& host);
    void openGame(AppContext& host);
    bool loadPlayerGame(AppContext& host, bool takeGame);
    void enterLobby(AppContext& host);
    static bool valid(const Saved& in, bool nearby);
    void take(const Saved& in);
    void fill(Saved& out) const;

    // ---- deals with a computer (MicroPolyTrade.cpp) --------------------------------
    /** Can a deal be opened over this street now? */
    bool canDeal(uint8_t square) const;
    void openDeal(AppContext& host, uint8_t square);
    void closeDeal();
    void updateDeal(AppContext& host, const TouchPoint& touch);
    void sendOffer(AppContext& host);
    void settleDeal(AppContext& host, int32_t money);
    /** The streets or the partner changed: a new haggle, from round 0. */
    void newHaggle();
    void cyclePartner();
    void cycleGive();
    void cycleGet();
    void stepMoney(AppContext& host, int32_t by);
    bool partnerRefuses(uint8_t partner) const;
    void renderDeal(Ui::Renderer& tft, uint8_t parts);
    void drawDealStreet(Ui::Renderer& tft, const Rect& r, const char* label, uint8_t street) const;
    static Rect temperRect();
    void loadTemper(AppContext& host);

    // ---- geometry and drawing (MicroPolyDraw.cpp) ----------------------------------
    static Rect squareRect(uint8_t square);
    /** The square a tap means, or NO_SQUARE. */
    static uint8_t squareAt(int16_t x, int16_t y);
    static Rect boardRect();
    static Rect middleRect();
    static Rect cardRect();
    static Rect diceRect();
    static Rect playerRect(uint8_t seat);
    static Rect newsRect();
    static Rect primaryRect();
    static Rect secondaryRect();
    /* The secondary row split in two, for a street of the player's own:
     * Build or Deal on the left, Borrow or Repay on the right. */
    static Rect secondaryLeftRect();
    static Rect bankRect();
    void pressBank(AppContext& host);
    static Rect actionRect();
    static Rect seatChipRect(uint8_t seat);
    static Rect lengthRect(uint8_t which);
    static Rect startRect();
    static Rect carryOnRect();
    static Rect lobbyRowRect(uint8_t row);

    static uint16_t seatColour(uint8_t seat);
    static uint16_t groupColour(uint8_t group);
    static void drawToken(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r, uint8_t seat);
    static void drawDie(Ui::Renderer& tft, int16_t x, int16_t y, int16_t size, uint8_t face);
    void drawSquare(Ui::Renderer& tft, uint8_t square) const;
    void drawBanner(Ui::Renderer& tft) const;
    void drawCard(Ui::Renderer& tft) const;
    void drawStandings(Ui::Renderer& tft, const Rect& r) const;
    void drawOutCard(Ui::Renderer& tft, const Rect& r, uint8_t player) const;
    void drawStreetCard(Ui::Renderer& tft, const Rect& r, uint8_t square) const;
    void drawDice(Ui::Renderer& tft) const;
    void drawPlayers(Ui::Renderer& tft) const;
    void drawNews(Ui::Renderer& tft) const;
    void drawButtons(Ui::Renderer& tft, bool sure) const;
    void renderLobby(AppContext& host);
    void drawSeatChip(Ui::Renderer& tft, uint8_t seat) const;
    static void drawSeatRow(Ui::Renderer& tft, const Rect& r, const NearbySeat& seat);
    /* What the two context buttons say and whether they are live, worked out
     * once so that drawing them and pressing them cannot disagree. */
    struct Buttons {
        char primary[16];
        char secondary[16];
        char bank[8];      // Borrow or Repay, when the row is split
        bool primaryOn;
        bool secondaryOn;
        bool primaryGo;    // drawn as the thing to do next
        bool split;        // the secondary row is two buttons
        bool bankOn;
    };
    Buttons buttons() const;
    uint32_t buttonsSignature(const Buttons& b, bool sure) const;

    // ---- state ------------------------------------------------------------------------
    Mp::State state_{};
    Mp::State view_{};           // what is drawn: state_, a hop behind
    uint32_t seed_ = 0;
    SeatKind kind_[Mp::MAX_PLAYERS] = {SeatKind::Player, SeatKind::Computer, SeatKind::Empty,
                                       SeatKind::Empty};
    /* Seat -> colour. A local game seats only the chosen chips, so a game of
     * Red and Gold has players 0 and 1 drawn red and gold. */
    uint8_t colour_[Mp::MAX_PLAYERS] = {0, 1, 2, 3};
    uint8_t seatKindOf_[Mp::MAX_PLAYERS] = {1, 2, 0, 0};   // SeatKind per player
    bool shortGame_ = true;
    /* How hard the computers bargain. The lobby's choice, kept in its own
     * blob so the saved game's layout did not change for it. */
    Mp::Deal::Temper temper_ = Mp::Deal::Temper::Fair;
    static constexpr char TEMPER_KEY[] = "mpoly_deals";

    // A deal being haggled over. Never saved: leaving the screen closes it.
    bool dealOpen_ = false;
    Mp::Deal::Offer offer_{};
    uint8_t haggleRound_ = 0;
    uint32_t haggleSeed_ = 0;
    int32_t counter_ = 0;
    bool hasCounter_ = false;
    char reply_[48] = {0};
    uint8_t replyTone_ = 0;      // 0 plain, 1 a counter, 2 no, 3 yes
    uint8_t refused_ = 0;        // partners who stopped haggling this turn
    uint32_t refusedKey_ = 0;    // ...which turn: the rolls and the seat
    uint8_t dealParts_ = 0;      // parts of the sheet to repaint
    /* A deal between two people on this console: the terms on the table,
     * and whose answer they wait for -- the partner after an offer, the
     * player whose turn it is after a counter. NOBODY before the first. */
    bool tableUp_ = false;
    int32_t tableMoney_ = 0;
    uint8_t answering_ = Mp::NOBODY;
    bool partnerIsPerson() const { return offer_.partner < Mp::MAX_PLAYERS && !isComputer(offer_.partner); }
    Mode mode_ = Mode::Lobby;
    uint32_t timerMs_ = 0;

    // The hop.
    uint8_t hopPlayer_ = Mp::NOBODY;
    uint8_t hopLeft_ = 0;
    uint32_t hopAtMs_ = 0;
    Mp::Event pending_{};        // what the hop is carrying, announced on arrival
    bool hopping_ = false;

    uint8_t focus_ = Mp::NO_SQUARE;
    int8_t card_ = -1;           // a Lucky card in the middle, OUT_CARD + a seat, or -1
    /* The middle's card for a player who has just gone out: card_ is
     * OUT_CARD plus the seat. Lucky cards are numbered well below it. */
    static constexpr int8_t OUT_CARD = 100;
    int32_t outOwed_ = 0;        // that player's debt, for the card
    uint8_t outOwedTo_ = Mp::NOBODY;
    int32_t outShort_ = 0;
    char message_[64] = {0};
    uint32_t confirmUntilMs_ = 0;
    char lobbyNote_[32] = {0};
    bool savedBehind_ = false;   // the player's own game waits behind the lobby

    // ---- a nearby game ------------------------------------------------------------
    uint8_t mySeat_ = 0;
    char opponent_[5] = {0};
    char opponentName_[11] = {0};
    uint8_t session_ = 0;
    uint8_t applied_ = 0;
    uint8_t myPly_ = 0;
    uint8_t myFrom_ = 0;
    uint8_t myTo_ = 0;
    static constexpr uint8_t OUTBOX = 12;
    uint8_t outAct_[OUTBOX] = {};
    uint8_t outSq_[OUTBOX] = {};
    uint8_t outboxCount_ = 0;
    bool ended_ = false;
    bool lastAcked_ = true;
    bool lastByUs_ = false;      // the choice that finished the game was ours
    bool lastWordOnAir_ = false;
    uint32_t lastWordAtMs_ = 0;
    static constexpr uint8_t SEAT_ROWS = 2;
    NearbySeat seats_[SEAT_ROWS] = {};
    uint8_t seatCount_ = 0;
    uint32_t seatsAtMs_ = 0;
    NearbyWatch watch_;
    bool pausePainted_ = false;
    uint16_t pauseSecondsDrawn_ = 0;

    // ---- what is on the panel -------------------------------------------------------
    uint32_t dirty_ = 0;         // bit per square
    bool playersStale_ = true;
    bool middleStale_ = true;
    bool diceStale_ = true;
    bool newsStale_ = true;
    uint32_t drawnButtons_ = 0xFFFFFFFFU;
    bool confirmShown_ = false;
    bool lobbyStale_ = true;
    /* Lobby controls to repaint alone: bit c for seat chip c, bit 4 for the
     * two length chips. A tap on a chip must not repaint the whole lobby. */
    uint8_t lobbyParts_ = 0;

    struct Saved {
        uint16_t magic;
        uint8_t version;
        uint8_t mode;          // Lobby: only the lobby's choices are kept
        uint8_t kind[Mp::MAX_PLAYERS];
        uint8_t colour[Mp::MAX_PLAYERS];
        uint8_t seatKind[Mp::MAX_PLAYERS];
        uint8_t shortGame;
        uint32_t seed;
        Mp::State state;
        uint8_t mySeat;
        char opponent[5];
        char opponentName[11];
        uint8_t session;
        uint8_t applied;
        uint8_t myPly;
        uint8_t myFrom;
        uint8_t myTo;
        uint8_t outboxCount;
        uint8_t outAct[OUTBOX];
        uint8_t outSq[OUTBOX];
        uint8_t lastByUs;
    };
    static constexpr uint16_t SAVE_MAGIC = 0x3D01;
    static constexpr uint8_t SAVE_VERSION = 3;   // 2: mortgages; 3: what an out player had
    static constexpr char SAVE_KEY[] = "mpoly_game";
    static constexpr uint32_t CONFIRM_MS = 3000;
};
