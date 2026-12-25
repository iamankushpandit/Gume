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
#include "games/BackgammonRules.h"
#include "games/NearbyWatch.h"
#include "ui/Lang.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* Backgammon for two: passing one console, against the computer, or against
 * another console in the room.
 *
 * The rules and the computer player are in BackgammonRules / BackgammonAi and
 * nothing here decides what is legal. This file is the table: whose turn it
 * is, the dice, the tap-a-checker-then-a-point input, undo within a turn, and
 * the nearby session.
 *
 * Both ways up (playsInPortrait()). A backgammon board is wider than it is
 * tall, and so is either canvas once its top bar is off it. In landscape the
 * board is on the left and a narrow panel on the right holds the dice, the
 * pip counts, one line of news and the buttons; in portrait the board goes
 * across the top and the panel under it (BackgammonDraw.cpp).
 * The board never flips: White (bottom, home bottom right) is the person in
 * a game against the computer, and in a nearby game each console's owner is
 * whichever colour the invitation's coin toss gave them.
 *
 * A turn is: Roll, then tap a checker (or the bar) and tap one of the points
 * that light up, as many times as the dice allow, then Done. Done is not a
 * formality: it is what makes Undo usable for the last move, it is the moment
 * to pass the device, and in a nearby game it is when the turn goes on the air.
 *
 * Remembered like Chess, and End game asks twice.
 *
 * No score. A win -- even a Backgammon -- is not a number.
 */
class BackgammonGame : public AppGame {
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
    /* Saves. A nearby game stays on the air and in this instance, so it is
     * still here when the screen comes back; anything else hands the radio
     * back. Leaving the screen never ends a nearby game: only End game does. */
    void end(AppContext& host) override;
    /* A game on the board comes back as it was left, with no question asked:
     * End is this screen's own way out of one. In BackgammonSave.cpp. */
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void resume(AppContext& host, uint32_t awayMs) override;

private:
    /*   Lobby      choosing how to play
     *   Local      two people, one console
     *   Computer   the person is White, the computer Black
     *   Waiting    we invited a console and it has not answered yet
     *   Remote     a game against another console */
    enum class Mode : uint8_t { Lobby, Local, Computer, Waiting, Remote };

    /*   Opening    before the opening roll: "Tap Roll to start"
     *   Roll       a person here must roll
     *   Moving     a person here is moving checkers
     *   DoneReady  nothing left to play: Done hands the turn over
     *   Computer   the computer is thinking, then playing its moves one by one
     *   Remote     the other console's turn: its moves arrive over the air
     *   Over       somebody has borne off all fifteen */
    enum class Phase : uint8_t { Opening, Roll, Moving, DoneReady, Computer, Remote, Over };

    // ---- flow (BackgammonGame.cpp) -----------------------------------------
    void newGame(Mode mode);
    void doOpening(AppContext& host);
    /** Hand the turn to `side` and set up what its turn needs. */
    void startTurn(AppContext& host, uint8_t side);
    void doRoll(AppContext& host);
    /** Recompute the legal moves and what the screen says about them. */
    void refreshLegal();
    void playMove(AppContext& host, const Bg::Move& m, bool byHuman);
    void pressDone(AppContext& host);
    void pressUndo(AppContext& host);
    void pressAction(AppContext& host, uint32_t now);
    void finishGame(AppContext& host);
    void updateBoard(AppContext& host, const TouchPoint& touch, uint32_t now);
    void updateComputer(AppContext& host, uint32_t now);
    void tapBoard(AppContext& host, int16_t x, int16_t y);
    void select(uint8_t from);
    /** Is it a person on this console who moves now? */
    bool humanTurn() const;
    const char* sideName(uint8_t side) const;
    void setMessage(const char* text);
    /* The panel's line as the state of the game alone says it: after a
     * restore, and once a pause is over -- the turn may have moved on while
     * the other console was quiet. */
    void setPhaseMessage();
    /** Does a press on the board do something for the player right now? */
    bool boardLive() const;
    /* A nearby game this console won whose last moves the other console has
     * not acknowledged yet. Until it has, leaving would lose them the result. */
    bool undelivered() const;

    // ---- nearby (BackgammonNet.cpp) ------------------------------------------
    /* What the lobby's row for another console says, and so whether it can be
     * pressed: the first that fits, in this order.
     *   Invites    it is asking THIS console to play Backgammon: press to accept
     *   Asking     it is asking somebody else: busy, not pressable
     *   Playing    it is in a game with a console we can also hear: the same
     *   PlayBusy   it is in a game, with whom we cannot tell: press to ask it
     *   Play       press to ask it */
    enum class RowKind : uint8_t { Invites, Asking, Playing, PlayBusy, Play };
    static RowKind rowKind(const NearbySeat& seat);
    static bool rowPressable(RowKind kind) {
        return kind != RowKind::Asking && kind != RowKind::Playing;
    }
    void updateLobby(AppContext& host, const TouchPoint& touch);
    /** Read the room again; the lobby repaints when a row would read differently. */
    void refreshSeats(AppContext& host);
    void pressSeat(AppContext& host, const NearbySeat& shown);
    /** The named console as the service sees it this moment. */
    static bool seatNow(AppContext& host, const char* id, NearbySeat& out);
    /* An invitation to Backgammon, aimed at this console and on the air now:
     * from `from`, or from anybody when that is nullptr. */
    static bool invitationHere(AppContext& host, const char* from, NearbySeat& out);
    /** Take our invitation back and return to the lobby, with a note if one is due. */
    void cancelAsk(AppContext& host, const char* note);
    void startRemote(AppContext& host, const NearbySeat& seat, uint8_t session, bool weAreWhite,
                     bool waiting);
    /* Every frame of a nearby game: our word on the air, the other console's
     * moves off it in order, its ending, and our outbox drained one move per
     * ply as fast as it acknowledges them. */
    void pollRemote(AppContext& host, uint32_t now);
    /** Leave a nearby game for the lobby, saying why when it was the other side. */
    void leaveRemote(AppContext& host, const char* note);
    /** End a nearby game from this side: the service's ending, then the lobby. */
    void endRemoteByUs(AppContext& host);
    /* New game pressed on a nearby game that is over. False when the press
     * only said that the winning moves are still on their way. */
    bool closeRemote(AppContext& host, uint32_t now);
    /* Our last word in a game this console has left -- its ending, or the
     * acknowledgement of the move that won it -- stays on the air for the
     * other console to hear, and the service takes it down after a minute. */
    void holdLastWord(AppContext& host);
    /** Is that minute still running? Nothing here takes the word down first. */
    bool lastWordStanding() const;
    /* The other console going quiet: pause, the card, its two buttons. True
     * when the press was on (or through) the card and must not reach the
     * board. */
    bool updatePause(AppContext& host, const TouchPoint& touch, uint32_t now);
    /** The card over the board while paused, or nothing. End of both renders. */
    void drawPause(Ui::Renderer& tft);

    // ---- save (BackgammonSave.cpp) --------------------------------------------
    struct Saved;
    /* A game across consoles is the console's: it is kept apart from the
     * players' own saves, so it carries on whoever picks the console up and
     * never takes the place of somebody's game against the computer. A game
     * on one console is the player's. The lobby and an invitation save
     * nothing. */
    void saveGame(AppContext& host) const;
    /** The game on the board is finished with: it must not come back. */
    void forgetGame(AppContext& host) const;
    /* What begin() opens: the nearby game this console is in, else the
     * player's own game, else the lobby. */
    void openGame(AppContext& host);
    /** The player's own saved game, onto the board. False when there is none. */
    bool loadPlayerGame(AppContext& host);
    /** The mode of the player's own saved game, or Lobby when there is none. */
    Mode savedMode(AppContext& host) const;
    /** To the lobby, which offers the player's own saved game if one is kept. */
    void enterLobby(AppContext& host);
    static void readPlayerSlot(AppContext& host, Saved& in);
    static bool valid(const Saved& in, bool nearby);
    void take(const Saved& in);

    // ---- geometry and drawing (BackgammonDraw.cpp) -----------------------------
    Rect pointRect(uint8_t index) const;
    Rect barRect() const;
    Rect trayRect() const;
    /** The whole board, for the pause card to centre on. */
    Rect boardArea() const;
    /** The board and the tray: everything that is pressed only while moving. */
    Rect stopsRect() const;
    Rect lobbyRowRect(uint8_t row) const;
    static void drawSeatRow(Ui::Renderer& tft, const Rect& r, const NearbySeat& seat);
    Rect rollRect() const;
    Rect undoRect() const;
    Rect actionRect() const;
    /** The point, BAR or OFF a tap means, or NO_POINT. */
    uint8_t placeAt(int16_t x, int16_t y) const;
    void drawPoint(Ui::Renderer& tft, uint8_t index) const;
    void drawBar(Ui::Renderer& tft) const;
    void drawTray(Ui::Renderer& tft) const;
    /* The panel in four parts -- whose turn, the dice, the pip counts and
     * message, the buttons -- each repainted only when what it shows changed.
     * A move changes the dice and the pips; it must not blink the buttons. */
    void drawPanel(Ui::Renderer& tft);
    void drawTurnLine(Ui::Renderer& tft) const;
    void drawDice(Ui::Renderer& tft) const;
    void drawNews(Ui::Renderer& tft) const;
    void drawButtons(Ui::Renderer& tft, bool sure) const;
    uint8_t rollButtonState() const;
    bool undoEnabled() const;
    void renderLobby(AppContext& host);
    static void drawChecker(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t side);
    /* Which way up the canvas is, read off the display at the top of every
     * entry point -- update(), both renders and repaintUnderRing() -- so a
     * console pivoted mid-game hit-tests and redraws against the canvas it
     * has now. Nothing about the game is decided by it. */
    bool tall_ = false;
    void takeCanvas(Ui::Renderer& tft) { tall_ = tft.height() > tft.width(); }
    /* Mark a board place for repaint: a point 0..23, BAR or OFF. Moves repaint
     * the two or three places they touch; nothing else on the board redraws. */
    void markPlace(uint8_t place);
    bool isTarget(uint8_t place) const;

    // ---- the game ----------------------------------------------------------------
    Mode mode_ = Mode::Lobby;
    Phase phase_ = Phase::Opening;
    Bg::Position pos_{};
    uint8_t toMove_ = Bg::WHITE;
    Bg::Dice dice_{};            // still to play
    Bg::Dice rolled_{};          // as rolled, for the dice drawn in the panel
    uint16_t rolls_ = 0;
    uint32_t seed_ = 0;
    Bg::Result result_ = Bg::Result::None;
    uint8_t winner_ = Bg::WHITE;

    Bg::Move legal_[Bg::MAX_MOVES] = {};
    uint8_t legalCount_ = 0;
    uint8_t selected_ = Bg::NO_POINT;

    /* This turn's moves, to take back one at a time and, in a nearby game, to
     * put on the air when Done is pressed. Four is a doubles turn. */
    Bg::Position undoPos_[Bg::MAX_DICE] = {};
    Bg::Dice undoDice_[Bg::MAX_DICE] = {};
    Bg::Move turnMoves_[Bg::MAX_DICE] = {};
    uint8_t turnCount_ = 0;

    Bg::Plan plan_{};
    uint8_t planIndex_ = 0;
    bool planned_ = false;
    uint32_t timerMs_ = 0;

    /* An English literal, translated as it is drawn, or a line composed in
     * the language of messageIn_ -- room for a translation. A game kept
     * across a change of language says its phase again (resume()). The
     * lobby's note likewise. */
    char message_[96] = {0};
    Lang::Id messageIn_ = Lang::Id::English;
    uint32_t confirmUntilMs_ = 0;
    char lobbyNote_[96] = {0};
    /* The lobby is up in front of a game the player has saved -- a console is
     * asking this one to play, or a nearby game has just finished -- and this
     * is that game's mode; Lobby when there is none. Its row carries the game
     * on instead of starting another, and nothing is saved over it until the
     * player chooses. */
    Mode savedBehind_ = Mode::Lobby;

    // ---- a nearby game ------------------------------------------------------------
    bool ourWhite_ = true;
    char opponent_[5] = {0};
    char opponentName_[11] = {0};
    uint8_t session_ = 0;
    /* The last ply this console has applied (its own and the other's), and the
     * turn it is advertising. See the protocol note in BackgammonNet.cpp. */
    uint8_t applied_ = 0;
    uint8_t myPly_ = 0;
    uint8_t myFrom_ = 0;
    uint8_t myTo_ = 0;
    Bg::Move outbox_[Bg::MAX_DICE] = {};
    uint8_t outboxCount_ = 0;
    bool ended_ = false;
    /** How many other consoles the lobby has rows for. */
    static constexpr uint8_t SEAT_ROWS = 3;
    NearbySeat seats_[SEAT_ROWS] = {};
    uint8_t seatCount_ = 0;
    uint32_t seatsAtMs_ = 0;
    /* The other console going quiet. NearbyWatch says when; what Backgammon
     * does about it is in BackgammonNet.cpp. */
    NearbyWatch watch_;
    bool pausePainted_ = false;
    uint16_t pauseSecondsDrawn_ = 0;
    /** Has the other console acknowledged the last ply we put on the air? */
    bool lastAcked_ = true;
    /* See holdLastWord(): that a last word was left on the air, and when. */
    bool lastWordOnAir_ = false;
    uint32_t lastWordAtMs_ = 0;

    // ---- what is on the panel -------------------------------------------------------
    uint32_t dirtyPlaces_ = 0;   // bit per point, then BAR, then OFF
    bool panelStale_ = true;
    uint16_t drawnTurn_ = 0xFFFF;
    uint32_t drawnDice_ = 0xFFFFFFFFU;
    uint32_t drawnNews_ = 0xFFFFFFFFU;
    uint16_t drawnButtons_ = 0xFFFF;
    bool confirmShown_ = false;
    bool lobbyStale_ = true;

    struct Saved {
        uint16_t magic;
        uint8_t version;
        uint8_t mode;
        uint8_t phase;
        uint8_t toMove;
        uint8_t winner;
        uint8_t result;
        Bg::Position pos;
        Bg::Dice dice;
        Bg::Dice rolled;
        uint16_t rolls;
        uint32_t seed;
        uint8_t turnCount;
        Bg::Position undoPos[Bg::MAX_DICE];
        Bg::Dice undoDice[Bg::MAX_DICE];
        Bg::Move turnMoves[Bg::MAX_DICE];
        uint8_t ourWhite;
        char opponent[5];
        char opponentName[11];
        uint8_t session;
        uint8_t applied;
        uint8_t myPly;
        uint8_t myFrom;
        uint8_t myTo;
        uint8_t outboxCount;
        Bg::Move outbox[Bg::MAX_DICE];
    };
    static constexpr uint16_t SAVE_MAGIC = 0xBA6A;
    static constexpr uint8_t SAVE_VERSION = 1;
    /* Backgammon's own key, in the console's storage and in each player's.
     * The nearby games once shared one, and each saved over the others. */
    static constexpr char SAVE_KEY[] = "bg_game";
    /** How long "Sure?" and "Again to leave" wait for the second press. */
    static constexpr uint32_t CONFIRM_MS = 3000;
};
