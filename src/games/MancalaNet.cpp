// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MancalaGame.h"

#include <string.h>

#include "games/MancalaLayout.h"

/* Mancala on two consoles: the lobby that starts it, the poll that plays it,
 * and the save that keeps it. Everything on the air is the nearby service's
 * two-player turn -- see src/games/CLAUDE.md. Nothing here adds a byte to
 * what is transmitted.
 *
 * THE TURN. A move is one pit, from the mover's own side: `from` is 0..5 and
 * `to` is the same number with bit 5 set. `to` carries nothing new; it is
 * there because the service reserves from == to for "I am stopping", and a
 * pit alone would say that. Each console draws itself at the bottom, so the
 * other console's pit p is our slot 7 + p.
 *
 * Plies number every move of the game, by either console: an extra turn is
 * two of ours in a row, which a count of only our own moves could not tell
 * from a move we never heard. `ack` is the last ply applied here. A console
 * makes its next move only once the other has acknowledged its last -- the
 * air holds one turn -- and a move off the air is played only if it is the
 * very next ply, it is the other side's turn here, and the pit is legal in
 * OUR position, so no advertiser can put this board somewhere play cannot. */

using namespace Mancala;
using namespace MancalaArt;

namespace {

/* How often the lobby looks at the room. A second is as fresh as a list of
 * consoles needs to be. */
constexpr uint32_t ROOM_REFRESH_MS = 1000;
/* What nearbyStopLater() gives a finished game's last word. */
constexpr uint32_t LAST_WORD_MS = 60000;
constexpr uint8_t TO_MARK = 0x20;

enum class RowKind : uint8_t { Invites, Asking, Playing, Play };

RowKind rowKind(const NearbySeat& seat) {
    if (seat.inviting && seat.forThisGame) return RowKind::Invites;
    if (seat.asking) return RowKind::Asking;
    if (seat.inGame && seat.partner[0] != 0) return RowKind::Playing;
    return RowKind::Play;
}

/* Would the two be drawn as the same row? Everything a row shows is here. */
bool sameRow(const NearbySeat& a, const NearbySeat& b) {
    return rowKind(a) == rowKind(b) && a.inGame == b.inGame &&
           strcmp(a.deviceId, b.deviceId) == 0 && strcmp(a.name, b.name) == 0 &&
           strcmp(a.partner, b.partner) == 0 && strcmp(a.partnerName, b.partnerName) == 0;
}

struct Saved {
    uint16_t magic;
    uint8_t version;
    uint8_t seeds[SLOTS];
    uint8_t turn;
    uint8_t lastFrom;
    char opponent[5];
    char opponentName[11];
    uint8_t session;
    uint8_t plies;
    uint8_t myPly;
    uint8_t myPit;
    uint8_t lastAcked;
    uint8_t over;
};
constexpr uint16_t SAVE_MAGIC = 0x3A7C;
constexpr uint8_t SAVE_VERSION = 1;

}  // namespace


bool MancalaGame::invitationHere(AppContext& host, const char* from, NearbySeat& out) {
    /* Every seat is looked at, rather than the service's one invitation for
     * us: with two consoles asking at once that one could be the other's, or
     * an invitation to a different game. */
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (!host.nearbySeatAt(i, out)) continue;
        if (!out.inviting || !out.forThisGame) continue;
        if (from == nullptr || strcmp(out.deviceId, from) == 0) return true;
    }
    return false;
}

void MancalaGame::refreshSeats(AppContext& host, uint32_t now) {
    if (seatsAtMs_ != 0 && now - seatsAtMs_ <= ROOM_REFRESH_MS) return;
    seatsAtMs_ = now == 0 ? 1 : now;
    /* Consoles asking us first: an invitation stands until it is answered,
     * so it must never be the row that did not fit. */
    NearbySeat fresh[SEAT_ROWS];
    uint8_t count = 0;
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t pass = 0; pass < 2; ++pass) {
        for (uint8_t i = 0; i < n && count < SEAT_ROWS; ++i) {
            NearbySeat seat;
            if (!host.nearbySeatAt(i, seat)) continue;
            if ((rowKind(seat) == RowKind::Invites) != (pass == 0)) continue;
            fresh[count++] = seat;
        }
    }
    bool changed = count != seatCount_;
    for (uint8_t i = 0; !changed && i < count; ++i) changed = !sameRow(fresh[i], seats_[i]);
    for (uint8_t i = 0; i < count; ++i) seats_[i] = fresh[i];
    seatCount_ = count;
    if (changed) markFullDirty();
}

void MancalaGame::updateLobby(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (mode_ == Mode::Waiting) {
        /* They answered: their first word in our session is the acceptance,
         * so there is no separate message to go missing. */
        NearbyTurn turn;
        if (host.nearbyTurnFrom(opponent_, session_, turn) && !turn.ended) {
            mode_ = Mode::Remote;
            sayTurn();
            snprintf(eventText_, sizeof(eventText_), "Your row is the bottom one.");
            saveRemote(host);
            host.playSound(board_.turn == 0 ? Sound::YourTurn : Sound::Select);
            markFullDirty();
            return;
        }
        /* Two consoles asking each other at once: the greater tag gives way
         * and accepts, the smaller waits. No clock decides it. */
        if (now - seatsAtMs_ > ROOM_REFRESH_MS) {
            seatsAtMs_ = now == 0 ? 1 : now;
            NearbySeat seat;
            if (invitationHere(host, opponent_, seat) &&
                strcmp(host.nearbySelfId(), opponent_) > 0) {
                host.nearbyStop();
                accept(host, seat);
                return;
            }
        }
        if (touch.justPressed && lobbyRowRect(1).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            cancelInvite(host);
            host.playSound(Sound::Select);
            newGame(Mode::Lobby);
        }
        return;
    }

    refreshSeats(host, now);
    if (!touch.justPressed) return;
    for (uint8_t i = 0; i < seatCount_ && i < LOBBY_ROWS; ++i) {
        if (!lobbyRowRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        const RowKind kind = rowKind(seats_[i]);
        if (kind == RowKind::Asking || kind == RowKind::Playing) return;   // news, not a button
        if (kind == RowKind::Invites) {
            /* The list is up to a second old; an invitation taken back in
             * that second must not seat this console in a game alone. */
            NearbySeat seat;
            if (invitationHere(host, seats_[i].deviceId, seat)) {
                accept(host, seat);
            } else {
                host.beepError();
                seatsAtMs_ = 0;
            }
        } else {
            invite(host, seats_[i]);
        }
        return;
    }
}

/* Inviting: the session comes from the service, and which of us moves first
 * is not ours to decide -- nearbyInvite() tosses for it. The invitation then
 * stands until it is answered, the player cancels, or the screen is left. */
void MancalaGame::invite(AppContext& host, const NearbySeat& seat) {
    const uint8_t session = host.nearbyFreshSession();
    bool weMoveFirst = false;
    if (!host.nearbyInvite(seat.deviceId, session, weMoveFirst)) {
        host.beepError();
        return;
    }
    host.playSound(Sound::Select);
    startRemote(seat, session, weMoveFirst);
    mode_ = Mode::Waiting;   // no move is taken until somebody has said yes
    markFullDirty();
}

/* Accepting: their session, and the side the toss gave us. Our ply 0 on the
 * air is the whole answer. From now the game is the console's, saved as one. */
void MancalaGame::accept(AppContext& host, const NearbySeat& seat) {
    host.playSound(Sound::Select);
    startRemote(seat, seat.session, seat.weMoveFirst);
    republish(host);
    saveRemote(host);
}

void MancalaGame::startRemote(const NearbySeat& seat, uint8_t session, bool weMoveFirst) {
    newGame(Mode::Remote);
    memcpy(opponent_, seat.deviceId, sizeof(opponent_));
    opponent_[sizeof(opponent_) - 1] = 0;
    memcpy(opponentName_, seat.name, sizeof(opponentName_));
    opponentName_[sizeof(opponentName_) - 1] = 0;
    session_ = session;
    plies_ = 0;
    myPly_ = 0;
    myPit_ = 0;
    lastAcked_ = true;
    board_.turn = weMoveFirst ? 0 : 1;
    watch_.reset();
    pausePainted_ = false;
    sayTurn();
    snprintf(eventText_, sizeof(eventText_), "Your row is the bottom one.");
    markFullDirty();
}

void MancalaGame::republish(AppContext& host) {
    if (!remote() || endedByThem_) return;
    if (endedByUs_) {
        host.nearbyEnd(session_, myPly_, plies_);
    } else if (myPly_ == 0) {
        /* Before our first move: the presence every game answers an
         * invitation with, `from` and `to` both zero (BLE_BEACON_SPEC.md). */
        host.nearbyPublish(session_, 0, 0, 0, plies_);
    } else {
        host.nearbyPublish(session_, myPly_, myPit_, static_cast<uint8_t>(myPit_ | TO_MARK),
                           plies_);
    }
}

void MancalaGame::pollRemote(AppContext& host, uint32_t now) {
    if (finished()) return;
    NearbyTurn turn;
    if (!host.nearbyTurnFrom(opponent_, session_, turn)) return;

    /* Tested before anything about whose turn it is: a player gives up while
     * waiting as often as while moving. */
    if (turn.ended) {
        endedByThem_ = true;
        snprintf(turnText_, sizeof(turnText_), "%s ended the game", sideName(1));
        snprintf(eventText_, sizeof(eventText_), "Tap New for the lobby.");
        host.playSound(Sound::GameOver);
        saveRemote(host);
        markDirty();
        return;
    }
    if (!lastAcked_ && static_cast<uint8_t>((turn.ack - myPly_) & 0x7F) < 64) {
        lastAcked_ = true;
        markDirty();
    }
    const uint8_t expected = static_cast<uint8_t>((plies_ + 1) & 0x7F);
    if (turn.ply != expected || board_.turn != 1) return;
    if (turn.from >= PITS || turn.to != (turn.from | TO_MARK)) return;
    const uint8_t slot = static_cast<uint8_t>(STORE0 + 1 + turn.from);
    if (!legal(board_, slot)) return;

    /* Recorded before the move is sown, so the ack republished with it is
     * the one just accepted. Their move means they had ours. */
    plies_ = turn.ply;
    lastAcked_ = true;
    eventText_[0] = '\0';
    startMove(slot, now);
    republish(host);
}

void MancalaGame::endByUs(AppContext& host) {
    finishNow(host);
    if (board_.over) return;   // the last seeds finished it first
    endedByUs_ = true;
    republish(host);
    snprintf(turnText_, sizeof(turnText_), "You ended the game");
    snprintf(eventText_, sizeof(eventText_), "Tap New for the lobby.");
    host.playSound(Sound::GameOver);
    saveRemote(host);
    markDirty();
}

void MancalaGame::leaveRemote(AppContext& host) {
    if (endedByThem_) {
        host.nearbyStop();
    } else {
        /* Our ending, or the move that finished the game, may not have been
         * heard yet: it is given a minute on the air. */
        host.nearbyStopLater();
        lastWordUntilMs_ = millis() + LAST_WORD_MS;
        if (lastWordUntilMs_ == 0) lastWordUntilMs_ = 1;
    }
    host.clearConsoleBlob(SAVE_KEY);
    watch_.reset();
    newGame(Mode::Lobby);
}

void MancalaGame::cancelInvite(AppContext& host) {
    host.nearbyStop();
}

bool MancalaGame::updatePause(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (finished()) {
        if (watch_.paused()) {
            watch_.reset();
            pausePainted_ = false;
            markFullDirty();
        }
        return false;
    }
    if (watch_.tick(host, opponent_, now)) {
        markDirty();
    }
    if (watch_.resumed()) {
        host.playSound(Sound::Pop);
        pausePainted_ = false;
        markFullDirty();
        return false;
    }
    if (!watch_.cardShown()) return false;
    switch (watch_.press(BOARD_RECT, touch, false)) {
        case NearbyWatch::Press::Wait:
            watch_.dismiss();
            pausePainted_ = false;
            snprintf(eventText_, sizeof(eventText_), "Waiting for %s to come back.", sideName(1));
            host.playSound(Sound::Tap);
            markFullDirty();
            break;
        case NearbyWatch::Press::End:
            endByUs(host);
            pausePainted_ = false;
            markFullDirty();
            break;
        default:
            break;
    }
    return touch.justPressed;
}

void MancalaGame::noticeInvitation(AppContext& host, uint32_t now) {
    if (now - inviteCheckMs_ <= ROOM_REFRESH_MS) return;
    inviteCheckMs_ = now == 0 ? 1 : now;
    NearbySeat seat;
    if (!invitationHere(host, nullptr, seat)) return;
    char note[sizeof(eventText_)];
    snprintf(note, sizeof(note), "%s invites you: switch to Nearby.",
             seat.name[0] != 0 ? seat.name : seat.deviceId);
    if (strcmp(note, eventText_) != 0) {
        memcpy(eventText_, note, sizeof(eventText_));
        markDirty();
    }
}

/* A game across consoles is the console's: kept in its own slot, so it
 * carries on whoever picks the console up and never takes the place of a
 * player's own game. */
void MancalaGame::saveRemote(AppContext& host) const {
    if (!remote()) return;
    Saved s{};
    s.magic = SAVE_MAGIC;
    s.version = SAVE_VERSION;
    memcpy(s.seeds, board_.seeds, sizeof(s.seeds));
    s.turn = board_.turn;
    s.lastFrom = lastFrom_;
    memcpy(s.opponent, opponent_, sizeof(s.opponent));
    memcpy(s.opponentName, opponentName_, sizeof(s.opponentName));
    s.session = session_;
    s.plies = plies_;
    s.myPly = myPly_;
    s.myPit = myPit_;
    s.lastAcked = lastAcked_ ? 1 : 0;
    s.over = finished() ? 1 : 0;
    host.saveConsoleBlob(SAVE_KEY, &s, sizeof(s));
}

/* A nearby game still in play comes back, and says its turn again at once.
 * A finished one has nothing left to say and is cleared. */
bool MancalaGame::restoreRemote(AppContext& host) {
    Saved s{};
    host.loadConsoleBlob(SAVE_KEY, &s, sizeof(s));
    if (s.magic != SAVE_MAGIC || s.version != SAVE_VERSION) return false;
    unsigned total = 0;
    for (uint8_t i = 0; i < SLOTS; ++i) total += s.seeds[i];
    if (s.over != 0 || total != TOTAL_SEEDS || s.turn > 1 || s.myPit >= PITS ||
        s.opponent[0] == 0) {
        host.clearConsoleBlob(SAVE_KEY);
        return false;
    }
    NearbySeat seat;
    memcpy(seat.deviceId, s.opponent, sizeof(seat.deviceId));
    seat.deviceId[sizeof(seat.deviceId) - 1] = 0;
    memcpy(seat.name, s.opponentName, sizeof(seat.name));
    seat.name[sizeof(seat.name) - 1] = 0;
    startRemote(seat, s.session, s.turn == 0);
    memcpy(board_.seeds, s.seeds, sizeof(board_.seeds));
    board_.turn = s.turn;
    lastFrom_ = s.lastFrom < SLOTS ? s.lastFrom : SLOTS;
    plies_ = s.plies & 0x7F;
    myPly_ = s.myPly & 0x7F;
    myPit_ = s.myPit;
    lastAcked_ = s.lastAcked != 0;
    moved_ = true;
    sayTurn();
    eventText_[0] = '\0';
    republish(host);
    markFullDirty();
    return true;
}
