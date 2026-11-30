// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MosaicGame.h"

#include <string.h>

/* Keeping a game across consoles. It is the CONSOLE's, not the player's: the
 * other console is playing this one, whoever is holding it. So it lives in the
 * console's own storage (saveConsoleBlob), survives a change of player and a
 * power cut, is kept for Guest, and never touches anybody's own saves. It is
 * saved after every move and every deal, and on the way out.
 *
 * A game on one console -- against the computer, or two people passing it --
 * is not saved at all: the runtime keeps it in memory if Home is pressed by
 * mistake, and Carry on? brings it back.
 *
 * Nothing about what the game shows is saved: the phase is worked out again
 * from the rules state (enterTurn), so a restored game cannot disagree with
 * its own position. A game saved after a round's last move restarts the end
 * of the round, which is safe to do again: a row already moved to the wall
 * is empty, and a floor already charged is empty. */

namespace {

constexpr char SAVE_KEY[] = "mosaic_game";
constexpr uint32_t SAVE_MAGIC = 0x4D4F5341U;   // "MOSA"
constexpr uint8_t SAVE_VERSION = 1;

struct Saved {
    uint32_t magic;
    uint8_t version;
    uint8_t ourSeat;
    uint8_t session;
    uint8_t applied;
    uint8_t myPly;
    uint8_t myFrom;
    uint8_t myTo;
    uint8_t outboxCount;
    Mo::Move outbox[2];
    char opponent[5];
    char opponentName[11];
    Mo::State state;
};

}   // namespace

void MosaicGame::saveGame(AppContext& host) const {
    if (mode_ != Mode::Remote || ended_) return;
    Saved out;
    memset(&out, 0, sizeof(out));
    out.magic = SAVE_MAGIC;
    out.version = SAVE_VERSION;
    out.ourSeat = ourSeat_;
    out.session = session_;
    out.applied = applied_;
    out.myPly = myPly_;
    out.myFrom = myFrom_;
    out.myTo = myTo_;
    out.outboxCount = outboxCount_;
    out.outbox[0] = outbox_[0];
    out.outbox[1] = outbox_[1];
    memcpy(out.opponent, opponent_, sizeof(out.opponent));
    memcpy(out.opponentName, opponentName_, sizeof(out.opponentName));
    out.state = state_;
    host.saveConsoleBlob(SAVE_KEY, &out, sizeof(out));
}

void MosaicGame::forgetGame(AppContext& host) const {
    host.clearConsoleBlob(SAVE_KEY);
}

bool MosaicGame::loadGame(AppContext& host) {
    Saved in;
    memset(&in, 0, sizeof(in));
    host.loadConsoleBlob(SAVE_KEY, &in, sizeof(in));
    if (in.magic != SAVE_MAGIC || in.version != SAVE_VERSION || in.opponent[0] == 0 ||
        in.ourSeat > 1 || in.outboxCount > 2 || in.state.turn > 1 || in.state.starter > 1 ||
        in.state.over) {
        return false;
    }
    /* Refuse a position no game could reach rather than drawing it. */
    uint8_t n[Mo::COLOURS];
    Mo::census(in.state, n);
    for (uint8_t c = 0; c < Mo::COLOURS; ++c) {
        if (n[c] != Mo::PER_COLOUR) return false;
    }
    in.opponent[sizeof(in.opponent) - 1] = 0;
    in.opponentName[sizeof(in.opponentName) - 1] = 0;

    state_ = in.state;
    ourSeat_ = in.ourSeat;
    session_ = in.session;
    applied_ = in.applied;
    myPly_ = in.myPly;
    myFrom_ = in.myFrom;
    myTo_ = in.myTo;
    outboxCount_ = in.outboxCount;
    outbox_[0] = in.outbox[0];
    outbox_[1] = in.outbox[1];
    memcpy(opponent_, in.opponent, sizeof(opponent_));
    memcpy(opponentName_, in.opponentName, sizeof(opponentName_));
    mode_ = Mode::Remote;
    view_ = ourSeat_;
    ended_ = false;
    acked_ = false;            // learned again from the first word heard
    showingRemote_ = false;
    lastWordOnAir_ = false;
    selSource_ = selColour_ = Mo::NONE;
    glow_[0] = glow_[1] = Mo::NONE;
    watch_.reset();
    pausePainted_ = false;
    phase_ = Phase::Play;
    host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
    enterTurn(host);
    regions_ = R_TABLE;
    return true;
}
