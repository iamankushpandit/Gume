// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MirabbleGame.h"

/* Remembering a game, like Backgammon: after every turn and on the way out,
 * so a console put down comes back to the same board, bag and racks -- and a
 * nearby game's place in the conversation. Tiles laid but not played are not
 * saved: they never left the rack in the rules' state, so they are simply
 * back on it.
 *
 * A game on one console is the player's and is saved with that player's own
 * things; a game across consoles is the CONSOLE's, kept in its own storage,
 * so it carries on whoever picks the console up and never takes the place of
 * somebody's game against the computer. Fixed layout: loadBlob() refuses a
 * blob whose length changed, and `version` covers one that kept its size. */

void MirabbleGame::saveGame(AppContext& host) const {
    const bool nearby = mode_ == Mode::Remote;
    if (!nearby && mode_ != Mode::Local && mode_ != Mode::Computer) return;
    Saved out{};
    out.magic = SAVE_MAGIC;
    out.version = SAVE_VERSION;
    out.mode = static_cast<uint8_t>(mode_);
    /* Handover is saved as it is: whoever opens the game next is asked to
     * show their tiles rather than finding the other rack face up. */
    out.phase = static_cast<uint8_t>(phase_);
    out.humanSeat = humanSeat_;
    out.ourSeat = ourSeat_;
    out.lastCount = lastCount_;
    out.st = st_;
    out.seed = seed_;
    memcpy(out.lastCells, lastCells_, sizeof(out.lastCells));
    memcpy(out.opponent, opponent_, sizeof(out.opponent));
    memcpy(out.opponentName, opponentName_, sizeof(out.opponentName));
    out.session = session_;
    out.applied = applied_;
    out.myPly = myPly_;
    out.myFrom = myFrom_;
    out.myTo = myTo_;
    out.outboxCount = outboxCount_;
    memcpy(out.outbox, outbox_, sizeof(out.outbox));
    out.rx = rx_;
    memcpy(out.rxSwap, rxSwap_, sizeof(out.rxSwap));
    out.rxSwapCount = rxSwapCount_;
    if (nearby) {
        host.saveConsoleBlob(SAVE_KEY, &out, sizeof(out));
    } else {
        host.saveBlob(SAVE_KEY, &out, sizeof(out));
    }
}

void MirabbleGame::forgetGame(AppContext& host) const {
    if (mode_ == Mode::Remote) {
        host.clearConsoleBlob(SAVE_KEY);
    } else if (mode_ == Mode::Local || mode_ == Mode::Computer) {
        Saved out{};
        out.magic = SAVE_MAGIC;
        out.version = SAVE_VERSION;
        out.mode = static_cast<uint8_t>(Mode::Lobby);
        host.saveBlob(SAVE_KEY, &out, sizeof(out));
    }
}

bool MirabbleGame::valid(const Saved& in, bool nearby) {
    if (in.magic != SAVE_MAGIC || in.version != SAVE_VERSION) return false;
    const Mode mode = static_cast<Mode>(in.mode);
    if (nearby ? mode != Mode::Remote : (mode != Mode::Local && mode != Mode::Computer)) return false;
    if (nearby && in.opponent[0] == 0) return false;
    if (in.phase > static_cast<uint8_t>(Phase::Over) || in.humanSeat > 1 || in.ourSeat > 1 ||
        in.lastCount > Mb::RACK || in.outboxCount > OUTBOX || in.rx.count > Mb::RACK ||
        in.rxSwapCount > Mb::RACK || in.st.toMove > 1 || in.st.bagCount > Mb::TILES ||
        in.st.bagHead >= Mb::TILES) {
        return false;
    }
    /* Every tile accounted for, or the board is not drawn at all. */
    uint8_t n[Mb::LETTERS + 1] = {0};
    for (uint8_t c = 0; c < Mb::CELLS; ++c) {
        const uint8_t l = in.st.board[c];
        if (l > Mb::LETTERS) return false;
        if (l) ++n[l];
    }
    for (uint8_t p = 0; p < Mb::PLAYERS; ++p) {
        for (uint8_t i = 0; i < Mb::RACK; ++i) {
            const uint8_t l = in.st.rack[p][i];
            if (l > Mb::LETTERS) return false;
            if (l) ++n[l];
        }
    }
    for (uint8_t i = 0; i < in.st.bagCount; ++i) {
        const uint8_t l = in.st.bag[(in.st.bagHead + i) % Mb::TILES];
        if (l == 0 || l > Mb::LETTERS) return false;
        ++n[l];
    }
    for (uint8_t l = 1; l <= Mb::LETTERS; ++l) {
        if (n[l] != Mb::letterCount(l)) return false;
    }
    /* A finished game is not worth reopening -- except a nearby one whose
     * last turn had not all gone out: the other console is still waiting. */
    if (in.st.over && !(nearby && in.outboxCount > 0)) return false;
    return true;
}

void MirabbleGame::take(const Saved& in) {
    mode_ = static_cast<Mode>(in.mode);
    phase_ = static_cast<Phase>(in.phase);
    humanSeat_ = in.humanSeat;
    ourSeat_ = in.ourSeat;
    lastCount_ = in.lastCount;
    st_ = in.st;
    seed_ = in.seed;
    memcpy(lastCells_, in.lastCells, sizeof(lastCells_));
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
    memcpy(outbox_, in.outbox, sizeof(outbox_));
    rx_ = in.rx;
    memcpy(rxSwap_, in.rxSwap, sizeof(rxSwap_));
    rxSwapCount_ = in.rxSwapCount;
    ended_ = false;
    lastAcked_ = false;
    watch_.reset();
    pausePainted_ = false;
    pending_ = Mb::Move{};
    selected_ = NO_SLOT;
    swapMode_ = false;
    swapMarks_ = 0;
    preview_ = Mb::Result{};
    searching_ = false;   // the computer looks again from the board it finds
    timerMs_ = millis();
    resultShown_ = false;
    if (st_.over) phase_ = Phase::Over;
    setPhaseMessage();
    markAllCells();
}

bool MirabbleGame::loadPlayerGame(AppContext& host) {
    Saved in{};
    host.loadBlob(SAVE_KEY, &in, sizeof(in));
    if (!valid(in, false)) return false;
    take(in);
    return true;
}

/* Kept quietly, because End is right there on the panel. Not kept: the
 * lobby, an invitation waiting for an answer, a game that is over, and a
 * game on one console where nobody has played a turn yet. A nearby game is
 * kept from the start: the other console is already in it. */
Game::Keep MirabbleGame::keepsGame() const {
    if (mode_ != Mode::Local && mode_ != Mode::Computer && mode_ != Mode::Remote) return Keep::No;
    if (phase_ == Phase::Over) return Keep::No;
    if (mode_ != Mode::Remote && st_.turn == 0) return Keep::No;
    return Keep::Quietly;
}

/* One clock: the computer's pause before it plays. It starts again where it
 * was rather than having run out while nobody was looking, and a half
 * pressed End or Sure? is closed -- a confirmation waiting for the first tap
 * after a break is a game ended by accident. */
void MirabbleGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (phase_ == Phase::Computer) movedOn(timerMs_, awayMs);
    confirmUntilMs_ = 0;
    sureUntilMs_ = 0;
    /* A line composed in another language would draw as noise. */
    if (messageIn_ != Lang::current()) setPhaseMessage();
}

MirabbleGame::Mode MirabbleGame::savedMode(AppContext& host) const {
    Saved in{};
    host.loadBlob(SAVE_KEY, &in, sizeof(in));
    return valid(in, false) ? static_cast<Mode>(in.mode) : Mode::Lobby;
}

void MirabbleGame::enterLobby(AppContext& host) {
    mode_ = Mode::Lobby;
    savedBehind_ = savedMode(host);
    refreshSeats(host);
    lobbyStale_ = true;
    markFullDirty();
}

void MirabbleGame::openGame(AppContext& host) {
    savedBehind_ = Mode::Lobby;
    if (mode_ == Mode::Remote) {
        /* Still in this instance from before the screen was left. */
        selected_ = NO_SLOT;
        watch_.reset();
        pausePainted_ = false;
        markAllCells();
        return;
    }
    Saved kept{};
    host.loadConsoleBlob(SAVE_KEY, &kept, sizeof(kept));
    if (valid(kept, true)) {
        take(kept);
        host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
        return;
    }
    host.clearConsoleBlob(SAVE_KEY);

    if (!loadPlayerGame(host)) mode_ = Mode::Lobby;
    if (!lastWordStanding()) host.nearbyStop();
    /* A console is asking this one to play: the lobby, in front of the
     * player's own game, which is left exactly as saved. */
    NearbySeat seat;
    if (mode_ != Mode::Lobby && invitationHere(host, nullptr, seat)) {
        savedBehind_ = mode_;
        mode_ = Mode::Lobby;
    }
    if (mode_ == Mode::Lobby) refreshSeats(host);
}
