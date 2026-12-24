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
#include "games/LudoRules.h"
#include "games/NearbyWatch.h"
#include "ui/Ui.h"
#include "catalog/GameListings.h"

/* Ludo for two to four, any mix of players and computers, on one console.
 *
 * The rules live in LudoRules and nothing here decides what is legal: this
 * file is the table the game is played on -- who sits where, the die, the
 * hopping token, and whose turn it is. See LudoRules.h for the rules as played.
 *
 * Seats are Player, Computer or Empty, chosen in a lobby before the game.
 * "At least two" means two seats in play, and at least one of them has to be a
 * person: four computers playing each other is a screensaver, not a game. The
 * default is one player against one computer at Easy, because the owner who
 * opens this for the first time is most often a young player on their own, and Nearby
 * play -- which is where the other players would come from -- ships switched
 * off.
 *
 * Two players sit in opposite corners, Red against Yellow, as on a real board:
 * adjacent corners would put one player's start square six moves behind the
 * other's for the whole game.
 *
 * Both ways up (playsInPortrait()). In landscape the board is the whole
 * height and the panel beside it carries the die, whose turn it is and the
 * seats; in portrait the board is across the top and the panel under it
 * (LudoPanel.cpp). The runtime upscales either on a bigger panel. A cell is
 * 13px, which is too small to aim a finger at on a resistive panel -- so a tap picks the
 * nearest token that can move rather than the one under the finger, and when
 * only one move is possible it plays itself.
 *
 * Each colour also has its own token shape (circle, square, diamond,
 * triangle). A game built from four colours is otherwise unplayable for the
 * roughly one boy in twelve who cannot tell red from green.
 *
 * Remembered, like Chess: saved after every roll and every move, so a game put
 * down comes back where it was, and End game is the way to abandon one.
 *
 * No score. A win is not a number.
 */
class LudoGame : public AppGame {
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
    /** Saves the game on the way out, so nothing depends on the last move. */
    void end(AppContext& host) override;
    /* A game on the board comes back as it was left, with no question asked:
     * End game is this screen's own way out of one. In LudoSave.cpp. */
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }
    void resume(AppContext& host, uint32_t awayMs) override;

    enum class SeatKind : uint8_t { Empty = 0, Player = 1, Computer = 2 };

private:
    /*   Lobby   who sits in each seat on this console
     *   Table   inviting consoles in the room, or waiting to be started by one
     *   Play    a game, local or across consoles */
    enum class Mode : uint8_t { Lobby, Table, Play };

    /* Our part in a game across consoles. The host invited the others, deals
     * nothing -- the seed does that -- and plays any computer seats; a guest
     * accepted an invitation. Once play starts the two are equal except for
     * the computer seats. */
    enum class Role : uint8_t { None, Host, Guest };

    /* Where a turn is.
     *
     *   Roll     the seat to move has to roll: a player taps, a computer waits
     *            a moment first so a young player can see whose turn it became
     *   Choose   a roll is held and at least one token can use it
     *   Moving   a token is hopping square by square
     *   Notice   the roll could not be used -- no move, or a third six -- and
     *            the screen is saying so before the turn moves on
     *   Over     every place is decided */
    enum class Phase : uint8_t { Roll, Choose, Moving, Notice, Over };

    // ---- game flow (LudoGame.cpp) ----------------------------------------
    void startGame(AppContext& host);
    /* Pick up wherever the rules state says the game is. Used after every
     * move and skip, and on restore -- the phase is derived, never saved, so
     * a restored game cannot disagree with its own position. `bonus` only
     * changes what the message says: the rules already decided whose turn. */
    void enterTurn(uint32_t now, bool bonus);
    void doRoll(AppContext& host, uint32_t now);
    void startMove(AppContext& host, uint8_t token, uint32_t now);
    void stepMove(AppContext& host, uint32_t now);
    void finishMove(AppContext& host, uint32_t now);
    void updatePlay(AppContext& host, const TouchPoint& touch, uint32_t now);
    void updateLobby(AppContext& host, const TouchPoint& touch);
    void pressAction(AppContext& host, uint32_t now);
    /* The token a player's tap means: the nearest one that can move, within
     * reach of the finger. NO_TOKEN when the tap was nowhere near one. */
    uint8_t tokenAt(int16_t x, int16_t y) const;
    /* The single move a player would make anyway -- one movable token, or
     * several standing on one square, which are the same move. */
    uint8_t onlyChoice() const;
    /* A computer plays this seat. At a table of consoles that comes from the
     * deal, not from the lobby's seat kinds, which stay as the owner left them
     * for the next local game. */
    bool isComputer(uint8_t seat) const {
        if (net_) {
            const uint8_t p = owner_[seat];
            /* A dropped chair's seat is a computer seat from the moment the
             * host announced it (droppedChairs_), played by the host. */
            return p != Ludo::NO_SEAT && (p >= chairCount_ || chairDropped(p));
        }
        return kind_[seat] == SeatKind::Computer;
    }
    bool canStart() const;
    /* A delay, or a quarter of it once every person at the table has
     * finished. The rules still play the computers out for the remaining
     * places, but a young player who came first should not have to sit through two
     * computers doing it at a pace chosen for somebody watching to learn. */
    uint32_t pace(uint32_t ms) const;
    /** An English literal, marked Lang::key() where it is written and
     *  translated only when drawn. */
    void setMessage(const char* english);
    /* "Waiting for" and the waiting seat's own token, drawn after the words:
     * the colour answers "for whom?" faster than a name would, and at a table
     * the name could be ten characters the panel has no room for. */
    void setWaiting(uint8_t seat);
    /* One clock for everything that blinks, so the dot and the die flash
     * together rather than drifting apart. */
    static bool blinkPhase();
    /* The die's frame flashes on the console whose person has to roll -- the
     * one screen where "it is your go" is the whole message. */
    bool dieFlashing() const;
    /* Tell the d-pad's selector whether the board and the die take a press
     * just now. Every frame; it draws nothing. See ui/Stops.h. */
    void tellStops() const;

    // ---- remembering a game (LudoSave.cpp) ---------------------------------
    /* Two places, because there are two kinds of game. A table of consoles
     * belongs to the CONSOLE -- the others are playing this console, whoever
     * is holding it -- so it is kept in the console's slot. A game on this
     * console alone, and the lobby's seats and level, belong to the PLAYER
     * and are kept in theirs. Neither is ever written over the other. */
    struct Saved;
    static constexpr const char* SAVE_KEY = "ludo_game";
    void saveGame(AppContext& host) const;
    /** A blob this game wrote, with seats a lobby could show. */
    static bool readable(const Saved& in);
    /** It holds a game still in play, and one a game could have reached. */
    static bool playable(const Saved& in);
    /** Take a saved game over whole and carry on from where it says. */
    void adopt(const Saved& in);
    /** The console's table, if one was still in play when it was last saved. */
    bool restoreTable(AppContext& host);
    /* The active player's own save: the lobby's seats and level, and a game
     * on this console if one was in play. With `resume` that game is carried
     * on with, and true comes back. Without, only the lobby is read, and a
     * game found there is left where it is (setAside_). */
    bool restorePlayer(AppContext& host, bool resume);
    /* A table is finished with -- ended, or over and New game pressed. Its
     * save goes, and the lobby comes back as the active player left it. */
    void closeTable(AppContext& host);

    // ---- our last word (LudoSave.cpp) --------------------------------------
    /* An ending, or the last move of a finished game, is the one word nobody
     * can ask us to repeat, and a console between two scan windows has not
     * heard it yet. So it is not taken off the air the moment this console
     * moves on: it is held for LAST_WORD_HOLD_MS first, and whatever would
     * replace it -- an invitation, a presence, the plain stop -- waits. The
     * service is asked to take it down in a minute at the same moment, so it
     * has an end even if this screen is never opened again. */
    void holdWord(AppContext& host, uint32_t now);
    /** A held word that has not had its time yet. */
    bool wordHolding(uint32_t now) const;
    /* Once a held word has had its time, let the next thing replace it; a
     * local game, where nothing would, takes it down. Every frame. */
    void tickWord(AppContext& host, uint32_t now);

    // ---- a table of consoles (LudoTable.cpp; its lobby in LudoLobby.cpp, and
    // the pause for a quiet console in LudoSave.cpp) --------------------------
    /* The nearby service carries it; LudoRules' Net namespace spells it. What
     * is here is the part only a screen can do: who was invited, who has
     * answered, when to start, and taking each console's turn off the air in
     * order. See LudoRules.h for the encoding. */
    void openTable(AppContext& host);
    void leaveTable(AppContext& host);
    /* Leave a table that is still being gathered, for the lobby. A guest who
     * had answered says that it left, and that word is held like any last. */
    void quitTable(AppContext& host, uint32_t now);
    void updateTable(AppContext& host, const TouchPoint& touch);
    void refreshPeers(AppContext& host);
    /* What a console's row in the table lobby says, first match first. The
     * drawing, the press and the repaint test all ask this, so a row cannot
     * read one thing and do another. */
    enum class TableRow : uint8_t {
        InvitesUs,    // it is asking this console: a press sits at its table
        Joined,       // at our table: a press sends it away
        Asked,        // asked to ours, no answer yet: a press takes that back
        TheirTable,   // gathering a table of its own: a press sits at it
        Busy,         // playing somebody we can name: not a button
        AskBusy,      // in a game of some kind: a press still asks it
        Ask,
    };
    TableRow tableRow(AppContext& host, const NearbySeat& p);
    /* Become a guest at the table that console is gathering: answering its
     * invitation, or sitting down at a table seen from across the room. */
    void sitAt(AppContext& host, const NearbySeat& seat);
    /** Where a console is in invited_, or -1. */
    int8_t invitedIndex(const char* id) const;
    void unseat(uint8_t index);
    bool turnedAway(const char* id) const;
    /* The host seats anybody who sits down at its table, while there is a
     * chair, and forgets a console that sat down and got up again. */
    void seatWalkIns(AppContext& host);
    /** The host's invitation: whom it names now, and when it moves on. */
    void askNext(AppContext& host, uint32_t now);
    /* A guest waiting for Start. True when this console has left the table
     * lobby: the game began, or there is no table to wait at any more. */
    bool guestWait(AppContext& host, uint32_t now);
    /* The table a guest was waiting at is not there for it any more: back to
     * the lobby, which says why. `sayLeft` when a console may be counting us. */
    /** `note` is an English literal whose %s, if it has one, is `who`. */
    void tableGone(AppContext& host, uint32_t now, bool sayLeft, const char* note,
                   const char* who = nullptr);
    /** A peer that answered our invitation with its presence. */
    bool joined(AppContext& host, const char* id);
    uint8_t joinedCount(AppContext& host);
    bool hostCanStart(AppContext& host);
    void hostStart(AppContext& host);
    /** A guest seeing the host's start word, with everyone it names present. */
    bool guestTryStart(AppContext& host);
    void startNetGame(AppContext& host, const Ludo::Net::Start& st);
    /** Every frame of a game across consoles: our word, endings, others' turns. */
    void pollTable(AppContext& host, uint32_t now);
    static bool sameId(const char* a, const char* b) { return strncmp(a, b, 4) == 0; }
    static void copyId(char* dst, const char* src) { snprintf(dst, 5, "%s", src); }
    /* A console at the table going quiet: the whole table pauses, the card
     * names the seat, and on the host it offers to play on without it. True
     * when the press was on (or through) the card. */
    bool updatePause(AppContext& host, const TouchPoint& touch, uint32_t now);
    /** The message line while paused: who is quiet, away, or has left. */
    void sayWhoIsQuiet();
    /** The host's third button on the card: the chair is not coming back. */
    bool offerPlayWithout() const;
    /** The card over the board while paused, or nothing. End of both renders. */
    void drawPause(Ui::Renderer& tft);
    /* The host playing on without chair `chair`: its seat becomes a computer
     * seat the host plays, announced to the table as a takeover ply once the
     * remaining consoles have acked the last one (pollTable). */
    void dropChair(AppContext& host, uint8_t chair);
    bool chairDropped(uint8_t chair) const {
        return (droppedChairs_ & (1U << chair)) != 0;
    }
    /** Chairs not to wait for: dropped, and one whose takeover is pending. */
    uint8_t chairsNotWaitedFor() const {
        return static_cast<uint8_t>(droppedChairs_ |
                                    (pendingDrop_ < Ludo::Net::MAX_HUMANS ? (1U << pendingDrop_) : 0));
    }
    /** End a table from this side: the service's ending, then the lobby. */
    void endTableByUs(AppContext& host);
    /* May we replace the ply we are advertising? Only once every other
     * console has applied it -- otherwise a console that missed it could never
     * catch up, because nothing would be carrying it any more. In plain turn
     * order this is already true by the time our turn comes round; it is what
     * makes a bonus roll, or the host playing a computer seat straight after
     * its own, safe. */
    bool canPublish(AppContext& host);
    /** Put the roll just resolved for `seat` on the air as the next ply. */
    void publishPly(AppContext& host, uint8_t seat, uint8_t code);
    /** This console decides for `seat`: a person here, or a computer we host. */
    bool ownsSeat(uint8_t seat) const;
    /** A seat decided by the air, not by this console. */
    bool remoteSeat(uint8_t seat) const { return net_ && !ownsSeat(seat); }
    /** The console whose word carries `seat`'s turns. */
    const char* ownerId(uint8_t seat) const;
    /** "You", a console's label or tag, or "CPU", as drawn: translated
     *  unless it is a console's name. nullptr in a local game. */
    const char* seatLabel(uint8_t seat) const;
    void renderTable(AppContext& host);
    Rect tableRowRect(uint8_t row) const;
    Rect tableComputersRect() const;
    Rect tableLevelRect() const;
    Rect tableBackRect() const;
    Rect tableStartRect() const;
    Rect nearbyRect() const;

    // ---- geometry and drawing (LudoBoard.cpp; the lobby in LudoPanel.cpp) --
    /* The board is the classic 15x15 cross: four 6x6 yards in the corners,
     * three-wide arms carrying the 52-square track and the four home columns,
     * and a 3x3 centre. At 13px a cell it is 195px square, which is the
     * 210px under the top bar less a margin -- and leaves 105px beside it for
     * the panel. */
    static constexpr int16_t GRID = 15;
    static constexpr int16_t CELL = 13;
    static constexpr int16_t BOARD_PX = GRID * CELL;
    /* Where the board sits: on the left in landscape, as it always has, and
     * centred across the top of portrait's canvas with the panel under it.
     * The board itself is the same 195px either way up. */
    static constexpr int16_t LAND_BOARD_X = 6;
    static constexpr int16_t LAND_BOARD_Y = 37;
    static constexpr int16_t PORT_BOARD_X = 22;
    static constexpr int16_t PORT_BOARD_Y = 32;
    /* Which way up the canvas is, read off the display at the top of every
     * entry point -- update(), both renders and repaintUnderRing() -- so a
     * console pivoted mid-game hit-tests and redraws against the canvas it
     * has now. Nothing about the game is decided by it. */
    bool tall_ = false;
    void takeCanvas(Ui::Renderer& tft) { tall_ = tft.height() > tft.width(); }
    int16_t boardX() const { return tall_ ? PORT_BOARD_X : LAND_BOARD_X; }
    int16_t boardY() const { return tall_ ? PORT_BOARD_Y : LAND_BOARD_Y; }
    Rect boardRect() const { return Rect{boardX(), boardY(), BOARD_PX, BOARD_PX}; }
    /** The seat's colour in English: draw tr() of it. */
    static const char* seatName(uint8_t seat);
    static uint16_t seatColour(uint8_t seat);
    /** Text drawn on a seat's colour: white, except ink on yellow. */
    static uint16_t seatText(uint8_t seat);
    /** The board's paper, behind the track squares and a chip's token. */
    static uint16_t paperColour();
    /** The near-black every outline, pip and digit is drawn in. */
    static uint16_t inkColour();
    /** A token on a square, and in the panel's seat list. */
    static constexpr int16_t TOKEN_R = 5;

    struct Cell { int8_t col; int8_t row; };
    static Cell trackCell(uint8_t abs);
    static Cell homeCell(uint8_t seat, uint8_t step);
    Rect cellRect(Cell c) const;
    Rect yardRect(uint8_t seat) const;
    void yardSpot(uint8_t seat, uint8_t token, int16_t& x, int16_t& y) const;
    /** Where a seat's home count sits, inside its triangle in the centre. */
    void homeSpot(uint8_t seat, int16_t& x, int16_t& y) const;
    /* Every token is somewhere that can be repainted on its own: a grid cell,
     * one of sixteen yard spots, or the centre. Numbering them lets the
     * renderer keep one dirty bit per place and repaint only those. */
    static uint8_t placeOf(uint8_t seat, uint8_t token, uint8_t rel);
    void tokenCentre(uint8_t seat, uint8_t token, int16_t& x, int16_t& y) const;

    void drawBoard(Ui::Renderer& tft) const;
    void drawPlace(Ui::Renderer& tft, uint8_t place) const;
    void drawCellAt(Ui::Renderer& tft, Cell c) const;
    void drawCentre(Ui::Renderer& tft) const;
    void drawYardSpot(Ui::Renderer& tft, uint8_t seat, uint8_t token) const;
    static void drawToken(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t seat,
                          int16_t radius, uint8_t count);
    /* `frameOn` false paints the frame in the ground colour: the flash. The
     * die is 44px, so it is repainted whole -- same pixels in the same colours
     * everywhere but the frame, which is what makes that invisible. */
    void drawDie(Ui::Renderer& tft, bool frameOn) const;
    /* The dot beside `seat`'s row in the seat list, lit or cleared. Its own
     * few pixels and nothing else: it blinks, so it must be cheap. */
    void drawTurnDot(Ui::Renderer& tft, uint8_t seat, bool on) const;
    void drawTurn(Ui::Renderer& tft) const;
    void drawMessage(Ui::Renderer& tft) const;
    void drawSeats(Ui::Renderer& tft) const;
    /* `sure` is End game's second-press state, decided by the caller from the
     * clock so that this stays a pure drawing of what it is told. */
    void drawAction(Ui::Renderer& tft, bool sure) const;
    void renderLobby(AppContext& host);
    void drawSeatChip(Ui::Renderer& tft, uint8_t seat) const;
    void drawLevel(Ui::Renderer& tft) const;
    void drawLobbyHint(Ui::Renderer& tft) const;

    Rect dieRect() const;
    Rect actionRect() const;
    Rect seatChipRect(uint8_t seat) const;
    Rect levelRect(uint8_t level) const;
    Rect startRect() const;

    /** Set the dirty bit for one place. */
    void markPlace(uint8_t place);
    /** Compare what is shown with what was drawn and mark what changed. */
    void diffPlaces();
    /* Tokens a player may tap right now, as bit (seat * 4 + token). Only a
     * player's own choice is lit: lighting a computer's options would show a
     * young player a decision that is not theirs to make. */
    uint16_t highlights() const;

    // ---- state ------------------------------------------------------------
    Ludo::State state_{};
    uint32_t seed_ = 0;
    SeatKind kind_[Ludo::SEATS] = {SeatKind::Player, SeatKind::Empty,
                                   SeatKind::Computer, SeatKind::Empty};
    Ludo::Level level_ = Ludo::Level::Easy;
    Mode mode_ = Mode::Lobby;
    Phase phase_ = Phase::Roll;
    uint32_t timerMs_ = 0;

    /* Where each token is DRAWN, which differs from the rules state only
     * while a token is hopping: the rules apply a move at once, the screen
     * catches up a square at a time. */
    uint8_t shown_[Ludo::SEATS][Ludo::TOKENS] = {};
    Ludo::MoveInfo anim_{};
    uint8_t animAt_ = Ludo::YARD;
    /* The token to move when the choice makes itself, or NO_TOKEN. */
    uint8_t autoToken_ = Ludo::NO_TOKEN;
    /* The face on the die: the roll just made, 0 for a blank die. */
    uint8_t face_ = 0;
    /* English, never translated text: a game kept across a change of language
     * would draw the old language's bytes. With messageWho_ set, message_ is
     * a format whose %s is that console's own name (never translated). */
    const char* message_ = "";
    char messageWho_[12] = {0};
    /* A seat whose token follows the message, or NO_SEAT. See setWaiting(). */
    uint8_t messageSeat_ = Ludo::NO_SEAT;
    uint32_t confirmUntilMs_ = 0;
    /* When a person here gets the die, YourTurn plays at this time -- held
     * back until the last move's own cue, which ends at cueEndsMs_, is over.
     * 0 when none is due; a roll cancels it. */
    uint32_t turnCueAtMs_ = 0;
    uint32_t cueEndsMs_ = 0;
    /* Said in the lobby after a table ended -- "A4F2 ended the game" -- until
     * the next tap, so a young player whose game vanished is told why. */
    const char* lobbyNote_ = nullptr;   // English; its %s is lobbyNoteWho_
    char lobbyNoteWho_[12] = {0};
    bool lastBlink_ = false;
    /* A press to roll that had to be refused because another console had not
     * caught up: "One moment..." is up, and the prompt it replaced comes back
     * when the roll is possible. rollBonus_ is which prompt that was. */
    bool rollHeld_ = false;
    bool rollBonus_ = false;

    // ---- a table of consoles ------------------------------------------------
    /* One console at the table. The label is the owner's own name for that
     * console, read from local NVS when the table formed; it is shown and
     * never sent. */
    struct Chair {
        char id[5];
        char name[11];
    };
    bool net_ = false;
    Role role_ = Role::None;
    uint8_t session_ = 0;
    char hostId_[5] = {0};
    Chair chairs_[Ludo::Net::MAX_HUMANS] = {};   // sorted by tag
    uint8_t chairCount_ = 0;
    uint8_t selfChair_ = 0;
    /* Colour -> participant: a chair index, chairCount_ onwards for the
     * computers, NO_SEAT for an empty colour. From Ludo::Net::deal(). */
    uint8_t owner_[Ludo::SEATS] = {Ludo::NO_SEAT, Ludo::NO_SEAT, Ludo::NO_SEAT,
                                   Ludo::NO_SEAT};
    /* The last ply this console has applied, and the word it is advertising.
     * Both survive a save, so a console that was put down comes back saying
     * exactly what it said before. */
    uint8_t applied_ = Ludo::Net::NOT_STARTED;
    uint8_t myPly_ = 0;
    uint8_t myFrom_ = 0;
    uint8_t myTo_ = 0;
    /* The move another console made with the roll in hand, accepted and
     * waiting for the screen to animate it. */
    uint8_t netCode_ = 0;
    /* Somebody ended the game. Our own word stays on the air saying so, and
     * nothing may overwrite it with a move. */
    bool ended_ = false;
    /* Chairs the host has played on without, bit per chair index: their
     * seats are computer seats now. Saved with the game. pendingDrop_ is a
     * chair the host has chosen to drop but not yet announced -- the
     * takeover ply waits for the others to ack the last one -- or
     * MAX_HUMANS for none. */
    uint8_t droppedChairs_ = 0;
    uint8_t pendingDrop_ = Ludo::Net::MAX_HUMANS;
    /* Everyone else at the table, watched for silence. See NearbyWatch.h. */
    NearbyWatch watch_;
    bool pausePainted_ = false;
    bool pauseExtraDrawn_ = false;   // the card on the panel has "Play without"
    uint16_t pauseSecondsDrawn_ = 0;
    /* A last word of ours that is on the air and may not be replaced yet,
     * and when it went up. See holdWord(). Not saved: after a restart nothing
     * is on the air. */
    bool wordHeld_ = false;
    uint32_t wordAtMs_ = 0;
    /* The active player's save holds a game on this console that this screen
     * is not showing: a table took its place, or the lobby came up over it so
     * an invitation could be answered. While it is set nothing is written to
     * that save, so the game is there the next time the screen opens; Start,
     * which is the player choosing another game, clears it. */
    bool setAside_ = false;
    /* The table lobby came up by itself over such a game (begin()), so Back
     * from it goes back to the game and not to the seat picker. */
    bool backResumes_ = false;

    // The table lobby.
    static constexpr uint8_t MAX_PEERS = 6;
    NearbySeat peers_[MAX_PEERS] = {};
    uint8_t peerCount_ = 0;
    uint32_t peersAtMs_ = 0;
    /* The consoles at the table the host is gathering: the ones it picked,
     * and the ones that sat down by themselves (invitedWalkIn_). */
    char invited_[Ludo::Net::MAX_HUMANS - 1][5] = {};
    bool invitedWalkIn_[Ludo::Net::MAX_HUMANS - 1] = {};
    uint8_t invitedCount_ = 0;
    uint8_t inviteCursor_ = 0;
    uint32_t nextInviteMs_ = 0;
    /* The console our invitation on the air names, or "" with none up. */
    char askedId_[5] = {0};
    /* Consoles the host sent away from this table by tapping their row. They
     * may still be saying they are at it; they are not seated again for that.
     * Forgotten when the table lobby opens or closes. */
    static constexpr uint8_t MAX_TURNED_AWAY = 4;
    char turnedAway_[MAX_TURNED_AWAY][5] = {};
    uint8_t turnedAwayCount_ = 0;
    /* A guest's view of its host. closedCount_ is how many looks in a row
     * found the host offering no table; startHeard_ that its start word has
     * been heard with no table for us in it yet, and since when; leftOut_
     * that "Started without you" is up, and since when. */
    uint8_t closedCount_ = 0;
    bool startHeard_ = false;
    uint32_t startHeardMs_ = 0;
    bool leftOut_ = false;
    uint32_t leftOutAtMs_ = 0;
    uint8_t computers_ = 0;
    bool tableStale_ = true;
    uint32_t tableSig_ = 0;
    /* The local lobby says so when an invitation to Ludo is waiting, and when
     * somebody in the room is gathering a table that can be sat at. */
    bool inviteWaiting_ = false;
    bool tableOpen_ = false;

    // ---- what is on the panel, so only changes are repainted ---------------
    static constexpr uint8_t PLACE_CENTRE = 241;
    static constexpr uint8_t PLACE_COUNT = 242;
    uint8_t drawnPlace_[Ludo::SEATS][Ludo::TOKENS] = {};
    /* The highlight set that the places being drawn should show. Worked out
     * once per render rather than once per cell: it costs a legality check
     * per token, and a full board is 72 cells. */
    uint16_t hi_ = 0;
    uint16_t drawnHi_ = 0;
    uint8_t dirty_[(PLACE_COUNT + 7) / 8] = {};
    bool anyDirty_ = false;
    uint8_t drawnFace_ = 0xFF;
    uint8_t drawnTurn_ = 0xFF;
    const char* drawnMessage_ = nullptr;   // nullptr matches no message
    char drawnMessageWho_[12] = {0};
    uint8_t drawnMessageSeat_ = 0xFE;
    uint8_t drawnDotSeat_ = Ludo::NO_SEAT;
    bool drawnDotOn_ = false;
    bool drawnFrameOn_ = true;
    bool seatsStale_ = true;
    bool actionStale_ = true;
    bool confirmShown_ = false;
    bool lobbyStale_ = true;

    /* The whole game, flat, for NVS. Fixed layout: loadBlob() refuses a blob
     * whose length changed, and `version` covers one that kept its size.
     * Seat kinds and level are kept with no game in progress too, so the
     * lobby comes back as it was left. The same layout serves both slots: the
     * player's never has `net` set, the console's always has. */
    struct Saved {
        uint16_t magic;
        uint8_t version;
        uint8_t inGame;
        uint8_t kind[Ludo::SEATS];
        uint8_t level;
        uint32_t seed;
        Ludo::State state;
        // A game across consoles, when net is set.
        uint8_t net;
        uint8_t role;
        uint8_t session;
        uint8_t chairCount;
        uint8_t selfChair;
        uint8_t applied;
        uint8_t myPly;
        uint8_t myFrom;
        uint8_t myTo;
        uint8_t netCode;
        uint8_t ended;
        uint8_t owner[Ludo::SEATS];
        char hostId[5];
        Chair chairs[Ludo::Net::MAX_HUMANS];
        uint8_t dropped;   // droppedChairs_
    };
    static constexpr uint16_t SAVE_MAGIC = 0x1D05;
    /* 2 added the table fields; 3 the dropped chairs. An older blob is a
     * different length, so loadBlob() refuses it and the lobby comes back
     * with its defaults. Moving to a key of this game's own did not change
     * the layout, which is what lets a game on this console that was saved
     * under the old shared key still be read (restorePlayer()). */
    static constexpr uint8_t SAVE_VERSION = 3;
};
