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
#include "games/MancalaRules.h"
#include "games/NearbyWatch.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* Mancala (Kalah): against the computer, two players passing one console, or
 * against another console in the room over the nearby service. The rules are
 * MancalaRules.h, pure and host-tested; this is the screen, in three files:
 *
 *   MancalaGame.cpp   the game's life: modes, a move, sowing, the computer
 *   MancalaDraw.cpp   every pixel, the lobby included
 *   MancalaNet.cpp    the lobby, invitations, the nearby game and its save
 *
 * A move is sown one seed at a time, a pit repainting as each seed lands,
 * because counting the seeds round the board is the thing a young player is
 * learning to do -- and it is how they see where a move will end before they
 * make the next one. Each pit is an idempotent paint of its own box; nothing
 * after entering, New, or a change of mode is a full repaint.
 *
 * Across consoles each console draws itself at the bottom: the board is
 * symmetric under a half turn, so the other console's pit p is our slot 7+p
 * and nothing else needs translating. */
class MancalaGame : public AppGame {
public:
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void renderStatic(AppContext& host) override;
    void renderDynamic(AppContext& host) override;
    /* Finishes a move half sown and saves a nearby game. A nearby game still
     * in play stays on the air; leaving the screen never ends one. */
    void end(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;
#if GUME_HAS_NAV_KEYS
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif

private:
    /*   Computer   the person is the bottom row, the computer the top
     *   Local      two people, one console
     *   Lobby      choosing a console in the room
     *   Waiting    we invited a console and it has not answered yet
     *   Remote     a game against another console */
    enum class Mode : uint8_t { Computer, Local, Lobby, Waiting, Remote };

    // ---- the game's life (MancalaGame.cpp) ---------------------------------
    void newGame(Mode mode);
    void tick(AppContext& host, uint32_t now);
    void tickComputer(uint32_t now);
    void startMove(uint8_t pit, uint32_t now);
    /* A pit pressed here: the move, and in a nearby game its word on the air. */
    void playOurs(AppContext& host, uint8_t pit, uint32_t now);
    /* Drops every seed still in hand at once: leaving mid-move must not
     * leave a board half sown. Quiet, and no ring follows. */
    void finishNow(AppContext& host);
    void afterMove(AppContext& host, const Mancala::Outcome& outcome, uint8_t mover,
                   uint32_t now);
    void pressNew(AppContext& host, uint32_t now);
    void pressMode(AppContext& host);
    void tapBoard(AppContext& host, int16_t x, int16_t y, uint32_t now);
    void sayTurn();
    void sayHand();
    void sayResult();
    bool humanToMove() const;
    bool pressable(uint8_t slot) const;
    bool boardLive() const;
    bool showsBoard() const { return mode_ != Mode::Lobby && mode_ != Mode::Waiting; }
    bool remote() const { return mode_ == Mode::Remote; }
    /* Over by the rules, or ended from either console. */
    bool finished() const { return board_.over || endedByUs_ || endedByThem_; }
    /* A side's name as it is drawn: in the current language, or the other
     * console's label, which is data. */
    const char* sideName(uint8_t player) const;
    static uint8_t slotAt(int16_t x, int16_t y);

    // ---- drawing (MancalaDraw.cpp) -----------------------------------------
    uint8_t lookOf(uint8_t slot) const;
    uint8_t buttonsKey(uint32_t now) const;
    void drawButtons(Ui::Renderer& tft, uint32_t now) const;
    void drawHalo(Ui::Renderer& tft, const Rect& r, uint8_t look) const;
    void drawPit(Ui::Renderer& tft, uint8_t slot) const;
    void drawStore(Ui::Renderer& tft, uint8_t player) const;
    void drawMessages(Ui::Renderer& tft) const;
    void drawTally(Ui::Renderer& tft) const;
    void drawTray(Ui::Renderer& tft);
    void renderLobby(AppContext& host);
    /** The card over the board while the other console is quiet. End of both renders. */
    void drawPause(Ui::Renderer& tft);

    // ---- nearby (MancalaNet.cpp) -------------------------------------------
    void updateLobby(AppContext& host, const TouchPoint& touch, uint32_t now);
    void refreshSeats(AppContext& host, uint32_t now);
    /* An invitation to Mancala aimed at this console and on the air now:
     * from `from`, or from anybody when that is nullptr. */
    static bool invitationHere(AppContext& host, const char* from, NearbySeat& out);
    void invite(AppContext& host, const NearbySeat& seat);
    void accept(AppContext& host, const NearbySeat& seat);
    void startRemote(const NearbySeat& seat, uint8_t session, bool weMoveFirst);
    /* Every frame of a nearby game: our word on the air, the acknowledgement
     * of our last move, the other console's next move, its ending. */
    void pollRemote(AppContext& host, uint32_t now);
    void republish(AppContext& host);
    void endByUs(AppContext& host);
    /* A finished nearby game is left for the lobby: its last word is given a
     * minute on the air and its save is cleared. */
    void leaveRemote(AppContext& host);
    void cancelInvite(AppContext& host);
    /* True when the press was on (or through) the pause card. */
    bool updatePause(AppContext& host, const TouchPoint& touch, uint32_t now);
    /* While a game on this console is up, tell the player a console is
     * asking for one -- the lobby is the only screen that can say yes. */
    void noticeInvitation(AppContext& host, uint32_t now);
    void saveRemote(AppContext& host) const;
    bool restoreRemote(AppContext& host);

    // ---- the game ----------------------------------------------------------
    Mode mode_ = Mode::Computer;
    bool hard_ = false;
    Mancala::Board board_{};
    Mancala::Sow sow_{};
    bool sowing_ = false;
    bool moved_ = false;
    uint8_t lastFrom_ = Mancala::SLOTS;
    uint32_t nextStepMs_ = 0;
    uint32_t thinkAtMs_ = 0;
    uint32_t confirmUntilMs_ = 0;   // End pressed once: "Sure?" until then

    uint32_t won_ = 0;
    uint32_t lost_ = 0;
    uint32_t drawn_ = 0;

    /* A line of the message strip, kept as the English it is made of and
     * composed in the current language only as it is drawn (compose()): a
     * sentence kept translated would draw as noise after a change of
     * language. `who` is the %s -- a side (0 or 1), NOBODY, or NAMED for
     * `name`, a console's label, which is data -- and `a`, `b` the numbers
     * after it, in the order the English names them. */
    struct Line {
        static constexpr uint8_t NOBODY = 0xFF;
        static constexpr uint8_t NAMED = 0xFE;
        const char* english = "";
        uint8_t who = NOBODY;
        uint16_t a = 0;
        uint16_t b = 0;
        char name[11] = {};   // as stored; compose() translates a ready-made one
        bool operator==(const Line& o) const;
        bool operator!=(const Line& o) const { return !(*this == o); }
    };
    static void setLine(Line& line, const char* english, uint8_t who = Line::NOBODY,
                        unsigned a = 0, unsigned b = 0);
    static void setNamed(Line& line, const char* english, const char* name);
    void compose(const Line& line, char* out, size_t size) const;

    Line turn_;
    Line event_;

    // ---- a nearby game -----------------------------------------------------
    /* Plies count every move of the game, by either console, so an extra
     * turn is simply two of ours in a row. A console moves again only once
     * the other has acknowledged its last move: the air holds one turn. */
    char opponent_[5] = {0};
    char opponentName_[11] = {0};
    uint8_t session_ = 0;
    uint8_t plies_ = 0;      // moves applied here, ours and theirs, mod 128
    uint8_t myPly_ = 0;      // the ply of our move on the air
    uint8_t myPit_ = 0;      // its pit, 0..5 from our side
    bool lastAcked_ = true;
    bool endedByUs_ = false;
    bool endedByThem_ = false;
    NearbyWatch watch_;
    bool pausePainted_ = false;
    uint16_t pauseSecondsDrawn_ = 0;

    static constexpr uint8_t SEAT_ROWS = 4;
    NearbySeat seats_[SEAT_ROWS] = {};
    uint8_t seatCount_ = 0;
    uint32_t seatsAtMs_ = 0;
    uint32_t inviteCheckMs_ = 0;
    /* A finished game's last word, given a minute on the air by
     * nearbyStopLater(): leaving the screen inside that minute must not
     * take it down early. */
    uint32_t lastWordUntilMs_ = 0;

    // ---- what is on the panel ----------------------------------------------
    uint8_t drawnSeeds_[Mancala::SLOTS] = {};
    uint8_t drawnLook_[Mancala::SLOTS] = {};
    Line drawnTurn_;
    Line drawnEvent_;
    bool drawnLines_ = false;
    uint32_t drawnWon_ = 0xFFFFFFFF;
    uint32_t drawnLost_ = 0xFFFFFFFF;
    uint8_t drawnButtons_ = 0xFF;

    static constexpr uint32_t CONFIRM_MS = 3000;
    /* Mancala's own key in the console's storage; the nearby games once
     * shared one and saved over each other. */
    static constexpr char SAVE_KEY[] = "mnc_game";
};
