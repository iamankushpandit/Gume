// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicroPolyGame.h"

/* Remembering a game: after every choice and on the way out, so a console
 * put down comes back to the same board. Fixed layout: loadBlob() refuses a
 * blob whose length changed, and `version` covers one that kept its size.
 *
 * Two places, as for every nearby game. A game on this console, and the
 * lobby's seats and length, are the PLAYER's and go in their own storage. A
 * game across consoles is the CONSOLE's -- the other console is playing this
 * one, whoever holds it -- and goes in the console's slot, where it survives a
 * change of player, is kept for Guest, and never takes the place of anybody's
 * own game. */

void MicroPolyGame::fill(Saved& out) const {
    out = Saved{};
    out.magic = SAVE_MAGIC;
    out.version = SAVE_VERSION;
    out.mode = static_cast<uint8_t>(mode_);
    for (uint8_t i = 0; i < Mp::MAX_PLAYERS; ++i) {
        out.kind[i] = static_cast<uint8_t>(kind_[i]);
        out.colour[i] = colour_[i];
        out.seatKind[i] = seatKindOf_[i];
    }
    out.shortGame = shortGame_ ? 1 : 0;
    out.seed = seed_;
    out.state = state_;
    out.mySeat = mySeat_;
    memcpy(out.opponent, opponent_, sizeof(out.opponent));
    memcpy(out.opponentName, opponentName_, sizeof(out.opponentName));
    out.session = session_;
    out.applied = applied_;
    out.myPly = myPly_;
    out.myFrom = myFrom_;
    out.myTo = myTo_;
    out.outboxCount = outboxCount_;
    memcpy(out.outAct, outAct_, sizeof(out.outAct));
    memcpy(out.outSq, outSq_, sizeof(out.outSq));
    out.lastByUs = lastByUs_ ? 1 : 0;
}

void MicroPolyGame::saveGame(AppContext& host) const {
    if (mode_ == Mode::Waiting) return;   // an invitation is nothing to come back to
    if (mode_ == Mode::Remote) {
        Saved out;
        fill(out);
        host.saveConsoleBlob(SAVE_KEY, &out, sizeof(out));
        return;
    }
    if (mode_ == Mode::Lobby && savedBehind_) {
        return;   // the player's own game waits in that slot: never written over
    }
    Saved out;
    fill(out);
    host.saveBlob(SAVE_KEY, &out, sizeof(out));
}

void MicroPolyGame::forgetGame(AppContext& host) {
    if (mode_ == Mode::Remote) {
        host.clearConsoleBlob(SAVE_KEY);
        return;
    }
    if (mode_ == Mode::Local) {
        /* Keep the lobby's choices; drop the game. */
        mode_ = Mode::Lobby;
        Saved out;
        fill(out);
        host.saveBlob(SAVE_KEY, &out, sizeof(out));
        mode_ = Mode::Local;
    }
}

bool MicroPolyGame::valid(const Saved& in, bool nearby) {
    if (in.magic != SAVE_MAGIC || in.version != SAVE_VERSION) return false;
    const Mode mode = static_cast<Mode>(in.mode);
    if (nearby ? mode != Mode::Remote : mode != Mode::Local) return false;
    if (nearby && (in.opponent[0] == 0 || in.mySeat > 1)) return false;
    const Mp::State& s = in.state;
    if (s.players < 2 || s.players > Mp::MAX_PLAYERS || s.turn >= s.players ||
        s.phase > Mp::Phase::Over || in.outboxCount > OUTBOX) {
        return false;
    }
    for (uint8_t q = 0; q < Mp::SQUARES; ++q) {
        if (s.level[q] > Mp::MAX_LEVEL) return false;
        if (s.owner[q] != Mp::NOBODY && s.owner[q] >= s.players) return false;
    }
    for (uint8_t p = 0; p < s.players; ++p) {
        if (s.pos[p] >= Mp::SQUARES || in.colour[p] >= Mp::MAX_PLAYERS) return false;
    }
    /* A finished game is not worth reopening -- except a nearby one whose
     * finishing choice had not gone out: the other console is waiting. */
    if (s.phase == Mp::Phase::Over && !(nearby && in.outboxCount > 0)) return false;
    return true;
}

void MicroPolyGame::take(const Saved& in) {
    mode_ = static_cast<Mode>(in.mode);
    for (uint8_t i = 0; i < Mp::MAX_PLAYERS; ++i) {
        colour_[i] = in.colour[i];
        seatKindOf_[i] = in.seatKind[i];
    }
    seed_ = in.seed;
    state_ = in.state;
    view_ = state_;
    mySeat_ = in.mySeat;
    memcpy(opponent_, in.opponent, sizeof(opponent_));
    opponent_[sizeof(opponent_) - 1] = 0;
    memcpy(opponentName_, in.opponentName, sizeof(opponentName_));
    opponentName_[sizeof(opponentName_) - 1] = 0;
    session_ = in.session;
    applied_ = in.applied;
    myPly_ = in.myPly;
    myFrom_ = in.myFrom;
    myTo_ = in.myTo;
    outboxCount_ = in.outboxCount;
    memcpy(outAct_, in.outAct, sizeof(outAct_));
    memcpy(outSq_, in.outSq, sizeof(outSq_));
    lastByUs_ = in.lastByUs != 0;
    ended_ = false;
    lastAcked_ = false;   // not known until the other console says
    hopping_ = false;
    focus_ = Mp::NO_SQUARE;
    card_ = -1;
    watch_.reset();
    pausePainted_ = false;
    timerMs_ = millis();
    setPhaseMessage();
}

bool MicroPolyGame::loadPlayerGame(AppContext& host, bool takeGame) {
    Saved in{};
    host.loadBlob(SAVE_KEY, &in, sizeof(in));
    if (in.magic != SAVE_MAGIC || in.version != SAVE_VERSION) return false;
    /* The lobby's choices come back whatever else does. */
    for (uint8_t i = 0; i < Mp::MAX_PLAYERS; ++i) {
        kind_[i] = in.kind[i] <= static_cast<uint8_t>(SeatKind::Computer) ? static_cast<SeatKind>(in.kind[i])
                                                                         : SeatKind::Empty;
    }
    shortGame_ = in.shortGame != 0;
    if (!valid(in, false)) return false;
    if (takeGame) take(in);
    return true;
}

void MicroPolyGame::enterLobby(AppContext& host) {
    mode_ = Mode::Lobby;
    hopping_ = false;
    /* A nearby game is never saved over the player's own, so that one may
     * still be there: the lobby offers to carry it on. */
    savedBehind_ = loadPlayerGame(host, false);
    refreshSeats(host);
    lobbyStale_ = true;
    markFullDirty();
}

void MicroPolyGame::openGame(AppContext& host) {
    savedBehind_ = false;
    if (mode_ == Mode::Remote) {
        /* A nearby game is still in this instance from before the screen was
         * left: carry on with it, whoever is holding the console now. */
        if (hopping_) finishHop(host);
        focus_ = Mp::NO_SQUARE;
        watch_.reset();
        pausePainted_ = false;
        setPhaseMessage();
        return;
    }
    /* A nearby game the console was switched off in the middle of. */
    Saved kept{};
    host.loadConsoleBlob(SAVE_KEY, &kept, sizeof(kept));
    if (valid(kept, true)) {
        take(kept);
        host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
        return;
    }
    host.clearConsoleBlob(SAVE_KEY);

    if (!loadPlayerGame(host, true)) mode_ = Mode::Lobby;
    if (!lastWordStanding()) host.nearbyStop();
    /* A console is asking this one to play: the lobby, in front of the
     * player's own game, which waits there untouched. */
    NearbySeat seat;
    if (mode_ != Mode::Lobby && invitationHere(host, nullptr, seat)) {
        savedBehind_ = true;
        mode_ = Mode::Lobby;
    }
    if (mode_ == Mode::Lobby) refreshSeats(host);
}

/* Kept quietly, because End game is right there on the panel. Not kept: the
 * lobby, an unanswered invitation, a finished game. */
Game::Keep MicroPolyGame::keepsGame() const {
    if (mode_ != Mode::Local && mode_ != Mode::Remote) return Keep::No;
    if (state_.phase == Mp::Phase::Over) return Keep::No;
    return Keep::Quietly;
}

/* The computer's pacing and the hop run off one clock each; they start again
 * where they were rather than having run out while nobody watched. A half
 * pressed End game is closed. */
void MicroPolyGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(timerMs_, awayMs);
    if (hopping_) movedOn(hopAtMs_, awayMs);
    confirmUntilMs_ = 0;
}
