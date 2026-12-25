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
#include "games/MirabbleRules.h"
#include "games/NearbyWatch.h"
#include "ui/Lang.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* Mirabble: a crossword game with letter tiles, for two -- passing one
 * console, against the computer, or against another console in the room.
 *
 * The rules, the word list and the computer player are in MirabbleRules /
 * MirabbleWords and nothing here decides what is legal. This is the table:
 * the rack, tap-a-tile-then-a-square, the live score of what is laid down,
 * whose turn it is, and the nearby session.
 *
 * Fixed 320x240 landscape canvas, no followsLayout: the 11x11 board on the
 * left, a panel on the right with both scores, the rack of seven, one line
 * of news and the buttons. Split like Backgammon: MirabbleGame.cpp (flow and
 * input), MirabbleDraw.cpp, MirabbleNet.cpp (the lobby and the nearby game)
 * and MirabbleSave.cpp.
 *
 * A turn: tap a tile on the rack, tap a square; again for each tile. A tile
 * laid this turn goes back to the rack when it is tapped. Play says what it
 * will score before it is pressed. A play the word list does not know is not
 * refused -- the list is small and written for young players -- but Play then
 * reads "Sure?" and needs a second press. Swap picks tiles to change, or
 * passes with none picked.
 *
 * Remembered like Backgammon, and End game asks twice. No score is kept
 * between games: a win is not a number.
 */
class MirabbleGame : public AppGame {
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
    /* Saves. A nearby game stays on the air and in this instance; anything
     * else hands the radio back. Leaving never ends a nearby game. */
    void end(AppContext& host) override;
    Keep keepsGame() const override;
    void resume(AppContext& host, uint32_t awayMs) override;

private:
    /*   Lobby      choosing how to play
     *   Local      two people, one console
     *   Computer   a person and the computer
     *   Waiting    we invited a console and it has not answered yet
     *   Remote     a game against another console */
    enum class Mode : uint8_t { Lobby, Local, Computer, Waiting, Remote };

    /*   Play       a person here is laying tiles
     *   Handover   two on one console: the rack is hidden until the next
     *              player taps to see it
     *   Computer   the computer is looking for a word
     *   Remote     the other console's turn: its tiles arrive over the air
     *   Over       the bag is empty and a rack too, or nobody could play */
    enum class Phase : uint8_t { Play, Handover, Computer, Remote, Over };

    static constexpr uint8_t NO_SLOT = 0xFF;

    // ---- flow (MirabbleGame.cpp) ---------------------------------------------------
    void newGame(Mode mode);
    /** The turn has passed to st_.toMove: set up what it needs. */
    void startTurn(AppContext& host);
    /** The seat whose rack is shown on this console. */
    uint8_t rackSeat() const;
    bool humanTurn() const;
    const char* seatName(uint8_t seat) const;
    void setMessage(const char* text, uint8_t tone = 0);
    void setPhaseMessage();
    bool boardLive() const;
    bool undelivered() const;
    /** Is rack slot `i` laid on the board this turn? */
    bool slotPending(uint8_t i) const;
    void tapRack(AppContext& host, uint8_t slot);
    void tapBoard(AppContext& host, uint8_t cell);
    void recall(AppContext& host);
    void refreshPreview();
    void pressPlay(AppContext& host, uint32_t now);
    void pressSwap(AppContext& host);
    void pressAction(AppContext& host, uint32_t now);
    /** What the news line says about a turn: its main word and score, or a swap. */
    struct Turn {
        char word[Mb::SIZE + 1] = {0};
        uint16_t score = 0;
        uint8_t swapped = 0;
    };
    /** The main word and score of `m`, read before it is applied. */
    Turn describe(const Mb::Move& m) const;
    void finishTurn(AppContext& host, const Mb::Move& m, const Turn& turn, bool byUs);
    void finishGame(AppContext& host);
    void updateBoard(AppContext& host, const TouchPoint& touch, uint32_t now);
    void updateComputer(AppContext& host, uint32_t now);
    /** Note the cells of the turn just played, for the board to mark. */
    void markLast(const Mb::Move& m);

    // ---- nearby (MirabbleNet.cpp) ---------------------------------------------------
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
    /** Our turn's plies into the outbox, to go one per ply as they are acked. */
    void queueTurn(const uint16_t* plies, uint8_t count);
    void pollRemote(AppContext& host, uint32_t now);
    /** A ply of theirs, in order. True when it completed their turn. */
    bool takeRemotePly(AppContext& host, uint8_t from, uint8_t to);
    void leaveRemote(AppContext& host, const char* note);
    void endRemoteByUs(AppContext& host);
    bool closeRemote(AppContext& host, uint32_t now);
    void holdLastWord(AppContext& host);
    bool lastWordStanding() const;
    bool updatePause(AppContext& host, const TouchPoint& touch, uint32_t now);
    void drawPause(Ui::Renderer& tft);

    // ---- save (MirabbleSave.cpp) -------------------------------------------------------
    struct Saved;
    void saveGame(AppContext& host) const;
    void forgetGame(AppContext& host) const;
    void openGame(AppContext& host);
    bool loadPlayerGame(AppContext& host);
    Mode savedMode(AppContext& host) const;
    void enterLobby(AppContext& host);
    static bool valid(const Saved& in, bool nearby);
    void take(const Saved& in);

    // ---- geometry and drawing (MirabbleDraw.cpp) ----------------------------------------
    static Rect cellRect(uint8_t cell);
    static Rect slotRect(uint8_t slot);
    static Rect rackArea();
    static Rect boardArea();
    static Rect playRect();
    static Rect recallRect();
    static Rect swapRect();
    static Rect actionRect();
    static Rect lobbyRowRect(uint8_t row);
    /* The computer's row is the button and, beside it, the level chip. */
    static Rect computerRect();
    static Rect levelChipRect();
    /** The cell under a press on the board, or NO_CELL. */
    static uint8_t cellAt(int16_t x, int16_t y);
    static void drawSeatRow(Ui::Renderer& tft, const Rect& r, const NearbySeat& seat);
    /* A letter tile, face and shadow, letter and value. `tone` 0 played,
     * 1 laid this turn, 2 the other side's last turn, 3 a rack tile, 4 a
     * rack tile picked up, 5 marked to swap. */
    static void drawTile(Ui::Renderer& tft, const Rect& r, uint8_t letter, uint8_t tone);
    static void drawValue(Ui::Renderer& tft, int16_t right, int16_t bottom, uint8_t value, uint16_t ink);
    void drawCell(Ui::Renderer& tft, uint8_t cell) const;
    void drawPanel(Ui::Renderer& tft);
    void drawScores(Ui::Renderer& tft) const;
    void drawRack(Ui::Renderer& tft) const;
    void drawNews(Ui::Renderer& tft) const;
    void drawButtons(Ui::Renderer& tft, bool sure) const;
    void drawResult(Ui::Renderer& tft) const;
    static Rect resultRect();
    void renderLobby(AppContext& host);
    void markCell(uint8_t cell) { dirty_[cell >> 5] |= 1UL << (cell & 31); }
    void markAllCells() { for (uint32_t& d : dirty_) d = 0xFFFFFFFFU; }
    uint8_t playState() const;

    // ---- the game ----------------------------------------------------------------------
    Mode mode_ = Mode::Lobby;
    Phase phase_ = Phase::Play;
    Mb::State st_{};
    uint32_t seed_ = 0;
    uint8_t humanSeat_ = 0;      // against the computer
    /* This turn's tiles, not yet played: they stay on the rack in st_ and
     * the slot each came from is shown empty. */
    Mb::Move pending_{};
    uint8_t pendingSlot_[Mb::RACK] = {};
    uint8_t selected_ = NO_SLOT;
    bool swapMode_ = false;
    uint8_t swapMarks_ = 0;
    Mb::Result preview_{};
    uint8_t lastCells_[Mb::RACK] = {};
    uint8_t lastCount_ = 0;
    /* An English literal, translated as it is drawn, or a line composed in
     * the language of messageIn_ -- room for a translation. A game kept
     * across a change of language says its phase again (resume()). */
    char message_[96] = {0};
    Lang::Id messageIn_ = Lang::Id::English;
    uint8_t tone_ = 0;            // 0 plain, 1 good, 2 warning, 3 a Mirabble
    uint32_t confirmUntilMs_ = 0;
    uint32_t sureUntilMs_ = 0;    // Play pressed on a word the list does not know
    char lobbyNote_[96] = {0};
    Mode savedBehind_ = Mode::Lobby;

    Mb::Search search_{};
    bool searching_ = false;
    /* The computer's level: the player's last choice, kept on its own under
     * LEVEL_KEY so it holds across games and the saved game's layout did not
     * have to change. */
    Mb::Level level_ = Mb::Level::Medium;
    static constexpr char LEVEL_KEY[] = "mb_level";
    void loadLevel(AppContext& host);
    static const char* levelName(Mb::Level level);
    uint32_t timerMs_ = 0;

    // ---- a nearby game --------------------------------------------------------------------
    uint8_t ourSeat_ = 0;
    char opponent_[5] = {0};
    char opponentName_[11] = {0};
    uint8_t session_ = 0;
    uint8_t applied_ = 0;
    uint8_t myPly_ = 0;
    uint8_t myFrom_ = 0;
    uint8_t myTo_ = 0;
    static constexpr uint8_t OUTBOX = Mb::RACK + 1;
    uint16_t outbox_[OUTBOX] = {};
    uint8_t outboxCount_ = 0;
    /* Their turn as it arrives: tiles or swapped letters, until the ply that
     * says it is complete. */
    Mb::Move rx_{};
    uint8_t rxSwap_[Mb::RACK] = {};
    uint8_t rxSwapCount_ = 0;
    bool ended_ = false;
    static constexpr uint8_t SEAT_ROWS = 2;
    NearbySeat seats_[SEAT_ROWS] = {};
    uint8_t seatCount_ = 0;
    uint32_t seatsAtMs_ = 0;
    NearbyWatch watch_;
    bool pausePainted_ = false;
    uint16_t pauseSecondsDrawn_ = 0;
    bool lastAcked_ = true;
    bool lastWordOnAir_ = false;
    uint32_t lastWordAtMs_ = 0;

    // ---- what is on the panel ---------------------------------------------------------------
    uint32_t dirty_[4] = {};      // a bit per cell
    uint32_t drawnScores_ = 0xFFFFFFFFU;
    uint32_t drawnRack_ = 0xFFFFFFFFU;
    uint32_t drawnNews_ = 0xFFFFFFFFU;
    uint32_t drawnButtons_ = 0xFFFFFFFFU;
    bool confirmShown_ = false;
    bool resultShown_ = false;
    bool lobbyStale_ = true;
    bool levelStale_ = false;

    struct Saved {
        uint16_t magic;
        uint8_t version;
        uint8_t mode;
        uint8_t phase;
        uint8_t humanSeat;
        uint8_t ourSeat;
        uint8_t lastCount;
        Mb::State st;
        uint32_t seed;
        uint8_t lastCells[Mb::RACK];
        char opponent[5];
        char opponentName[11];
        uint8_t session;
        uint8_t applied;
        uint8_t myPly;
        uint8_t myFrom;
        uint8_t myTo;
        uint8_t outboxCount;
        uint16_t outbox[OUTBOX];
        Mb::Move rx;
        uint8_t rxSwap[Mb::RACK];
        uint8_t rxSwapCount;
    };
    static constexpr uint16_t SAVE_MAGIC = 0x3B1E;
    static constexpr uint8_t SAVE_VERSION = 1;
    static constexpr char SAVE_KEY[] = "mb_game";
    static constexpr uint32_t CONFIRM_MS = 3000;
};
