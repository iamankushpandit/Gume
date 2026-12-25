// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MosaicGame.h"

#include <stdio.h>
#include <string.h>

#include "engine/NearbyPlay.h"
#include "games/MosaicArt.h"
#include "ui/Lang.h"

using Lang::tr;

using namespace MosaicArt;

/* Mosaic on two consoles, and the lobby rows that start it.
 *
 * Everything on the air is the nearby service's two-player turn -- the same
 * invitation, numbered move and ending Chess, Go and Backgammon send -- so
 * nothing new is transmitted. A move is a source, a colour and a row, coded
 * by Mo::Net into the turn's two six-bit fields (MosaicRules.h).
 *
 * ------------------------------------------------------------------------
 * The tiles never go on the air
 * ------------------------------------------------------------------------
 * Both consoles start from Mo::tableSeed(session, both tags) and so deal the
 * same plates every round; the end of a round, who starts the next and when
 * the game is over all follow from the moves. Each move received is played
 * only if Mo::legal() allows it in this console's own position, so a hostile
 * or confused advertiser can play nothing the rules would not have allowed.
 * The coin toss in the invitation decides which console is seat 0, the one
 * that starts the first round.
 *
 * ------------------------------------------------------------------------
 * Plies
 * ------------------------------------------------------------------------
 * One count over both consoles' moves, seven bits, wrapping. `ack` is the last
 * ply this console has played. A move of ours replaces the one before on the
 * air only once the other console has acknowledged it: at the end of a round
 * the same seat can move twice running (it took the last tiles and the start
 * token), and a move nobody carries any more can never be caught up. Until
 * then it waits in the outbox, already played here.
 *
 * ------------------------------------------------------------------------
 * What ends a game, and what does not
 * ------------------------------------------------------------------------
 * End game pressed here (twice), the other console's ending heard, or the
 * rules finishing it. Not leaving the screen, sleeping, a change of player or
 * another game opened: the game is the console's (MosaicSave.cpp), and its
 * last move stays on the air while this console is elsewhere.
 *
 * It is a BROADCAST: anyone in range hears the moves. The lobby says so. */

namespace {

constexpr uint32_t SEATS_REFRESH_MS = 1000;
/* The other console's move is shown ringed on its plate for this long before
 * it lands, at the pace the computer's is. */
constexpr uint32_t REMOTE_SHOW_MS = 900;
constexpr uint32_t CONFIRM_MS = 3000;
constexpr uint8_t PLY_MASK = 0x7F;

inline uint8_t nextPly(uint8_t p) { return static_cast<uint8_t>((p + 1) & PLY_MASK); }
inline bool atOrAfter(uint8_t a, uint8_t b) { return ((a - b) & PLY_MASK) < 64; }

bool rowDiffers(const NearbySeat& a, const NearbySeat& b) {
    return strcmp(a.deviceId, b.deviceId) != 0 || strcmp(a.name, b.name) != 0 ||
           (a.inviting && a.forThisGame) != (b.inviting && b.forThisGame) ||
           a.asking != b.asking || a.inGame != b.inGame ||
           strcmp(a.partner, b.partner) != 0 || strcmp(a.partnerName, b.partnerName) != 0;
}

}   // namespace

// ---- the lobby's rows ---------------------------------------------------------------

MosaicGame::RowKind MosaicGame::rowKind(const NearbySeat& seat) {
    if (seat.inviting && seat.forThisGame) return RowKind::Invites;
    if (seat.asking) return RowKind::Asking;
    if (seat.inGame && seat.partner[0] != 0) return RowKind::Playing;
    if (seat.inGame) return RowKind::PlayBusy;
    return RowKind::Play;
}

MosaicGame::RowKind MosaicGame::shownKind(const NearbySeat& seat) const {
    if (mode_ == Mode::Waiting && strcmp(seat.deviceId, opponent_) == 0) return RowKind::Cancel;
    return rowKind(seat);
}

bool MosaicGame::seatNow(AppContext& host, const char* id, NearbySeat& out) {
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (host.nearbySeatAt(i, out) && strcmp(out.deviceId, id) == 0) return true;
    }
    return false;
}

bool MosaicGame::invitationHere(AppContext& host, const char* from, NearbySeat& out) {
    if (!host.nearbyInviteForUs(out)) return false;
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (!host.nearbySeatAt(i, out) || !out.inviting || !out.forThisGame) continue;
        if (from == nullptr || strcmp(out.deviceId, from) == 0) return true;
    }
    return false;
}

void MosaicGame::refreshSeats(AppContext& host) {
    seatsAtMs_ = millis();
    const bool on = host.nearbySelfId()[0] != 0;
    NearbySeat fresh[SEAT_ROWS];
    uint8_t count = 0;
    /* The console we are asking keeps its row, so Cancel is always there --
     * even once it has walked out of range. */
    if (mode_ == Mode::Waiting) {
        if (!seatNow(host, opponent_, fresh[0])) {
            fresh[0] = NearbySeat{};
            snprintf(fresh[0].deviceId, sizeof(fresh[0].deviceId), "%s", opponent_);
            snprintf(fresh[0].name, sizeof(fresh[0].name), "%s", opponentName_);
        }
        count = 1;
    }
    const uint8_t n = on ? host.nearbySeatCount() : 0;
    /* Consoles asking this one first: an invitation must not be the row that
     * did not fit. */
    for (uint8_t pass = 0; pass < 2; ++pass) {
        for (uint8_t i = 0; i < n && count < SEAT_ROWS; ++i) {
            NearbySeat seat;
            if (!host.nearbySeatAt(i, seat)) continue;
            if (mode_ == Mode::Waiting && strcmp(seat.deviceId, opponent_) == 0) continue;
            if ((rowKind(seat) == RowKind::Invites) != (pass == 0)) continue;
            fresh[count++] = seat;
        }
    }
    const bool low = on && host.batteryLow();
    bool changed = count != seatCount_ || on != nearbyOn_ || low != lowBattery_;
    for (uint8_t i = 0; !changed && i < count; ++i) changed = rowDiffers(fresh[i], seats_[i]);
    for (uint8_t i = 0; i < count; ++i) seats_[i] = fresh[i];
    seatCount_ = count;
    nearbyOn_ = on;
    lowBattery_ = low;
    if (changed) {
        lobbyStale_ = true;
        markDirty();
    }
}

void MosaicGame::pressSeat(AppContext& host, const NearbySeat& shown) {
    const RowKind shownAs = shownKind(shown);
    if (shownAs == RowKind::Cancel) {
        cancelAsk(host, nullptr);
        return;
    }
    if (shownAs == RowKind::Asking || shownAs == RowKind::Playing) return;   // not a button
    /* Judged on what that console is saying now, not a second ago. */
    NearbySeat seat;
    if (!seatNow(host, shown.deviceId, seat)) {
        host.beepError();
        refreshSeats(host);
        return;
    }
    const RowKind kind = rowKind(seat);
    if (kind == RowKind::Invites) {
        if (mode_ == Mode::Waiting) host.nearbyStop();   // our own invitation goes
        host.playSound(Sound::Select);
        startRemote(host, seat, seat.session, seat.weMoveFirst, false);
        return;
    }
    if (kind == RowKind::Play || kind == RowKind::PlayBusy) {
        if (mode_ == Mode::Waiting) host.nearbyStop();
        const uint8_t session = host.nearbyFreshSession();
        bool weMoveFirst = false;
        if (host.nearbyInvite(seat.deviceId, session, weMoveFirst)) {
            host.playSound(Sound::Select);
            startRemote(host, seat, session, weMoveFirst, true);
            return;
        }
    }
    host.beepError();
    refreshSeats(host);
}

// ---- starting, and stopping -----------------------------------------------------------

void MosaicGame::startRemote(AppContext& host, const NearbySeat& seat, uint8_t session,
                             bool weMoveFirst, bool waiting) {
    const char* self = host.nearbySelfId();
    if (self[0] == 0) {
        host.beepError();   // the radio went down between the lobby and here
        return;
    }
    snprintf(opponent_, sizeof(opponent_), "%s", seat.deviceId);
    snprintf(opponentName_, sizeof(opponentName_), "%s", seat.name);
    session_ = static_cast<uint8_t>(session & 0x3F);
    ourSeat_ = weMoveFirst ? 0 : 1;
    applied_ = myPly_ = myFrom_ = myTo_ = 0;
    outboxCount_ = 0;
    acked_ = true;
    ended_ = false;
    lastWordOnAir_ = false;
    showingRemote_ = false;
    confirmUntilMs_ = 0;
    watch_.reset();
    pausePainted_ = false;
    lobbyNote_[0] = 0;
    if (waiting) {
        /* Nothing is dealt for an invitation. It stays on the air until it is
         * answered or taken back -- Cancel, or leaving the screen. */
        mode_ = Mode::Waiting;
        refreshSeats(host);
        lobbyStale_ = true;
        markDirty();
        return;
    }
    host.nearbyPublish(session_, 0, 0, 0, 0);
    startGame(host, Mode::Remote, Mo::tableSeed(session_, self, opponent_));
}

void MosaicGame::cancelAsk(AppContext& host, const char* note) {
    if (note != nullptr) snprintf(lobbyNote_, sizeof(lobbyNote_), "%s", note);
    host.nearbyStop();
    mode_ = Mode::Computer;
    host.playSound(Sound::Select);
    refreshSeats(host);
    lobbyStale_ = true;
    markDirty();
}

void MosaicGame::holdLastWord(AppContext& host) {
    host.nearbyStopLater();
    lastWordOnAir_ = true;
    lastWordAtMs_ = millis();
}

bool MosaicGame::lastWordStanding() const {
    return lastWordOnAir_ && millis() - lastWordAtMs_ < NearbyPlay::LAST_WORD_MS;
}

bool MosaicGame::undelivered() const {
    return outboxCount_ > 0 || !acked_;
}

void MosaicGame::leaveRemote(AppContext& host, const char* note) {
    if (note != nullptr) snprintf(lobbyNote_, sizeof(lobbyNote_), "%s", note);
    host.nearbyStop();
    forgetGame(host);
    ended_ = true;
    lastWordOnAir_ = false;
    watch_.reset();
    pausePainted_ = false;
    mode_ = Mode::Computer;
    phase_ = Phase::Lobby;
    seatsAtMs_ = 0;
    host.playSound(Sound::GameOver);
    markFullDirty();
}

void MosaicGame::endRemoteByUs(AppContext& host) {
    /* The service's own ending. It stays on the air after we leave, so the
     * other console still hears it and goes back to its lobby too. */
    host.nearbyEnd(session_, nextPly(applied_), applied_);
    holdLastWord(host);
    forgetGame(host);
    ended_ = true;
    outboxCount_ = 0;
    watch_.reset();
    pausePainted_ = false;
    mode_ = Mode::Computer;
    phase_ = Phase::Lobby;
    seatsAtMs_ = 0;
    host.playSound(Sound::Select);
    markFullDirty();
}

void MosaicGame::closeRemote(AppContext& host) {
    /* Leaving a finished game. Moves that never went out cannot be caught up,
     * so the other console is told it is over instead of being left waiting
     * for them; otherwise our last move or acknowledgement stays for a
     * minute, so the other console can finish too. */
    if (outboxCount_ > 0) {
        host.nearbyEnd(session_, nextPly(applied_), applied_);
    }
    holdLastWord(host);
    forgetGame(host);
    ended_ = true;
    outboxCount_ = 0;
    watch_.reset();
    pausePainted_ = false;
    mode_ = Mode::Computer;
}

void MosaicGame::tapEnd(AppContext& host) {
    const uint32_t now = millis();
    if (confirmUntilMs_ != 0 && static_cast<int32_t>(now - confirmUntilMs_) < 0) {
        confirmUntilMs_ = 0;
        endRemoteByUs(host);
        return;
    }
    /* End game asks twice: a game across consoles is two people's. */
    confirmUntilMs_ = now + CONFIRM_MS;
    host.playSound(Sound::Tap);
    regions_ |= R_STATUS;
}

// ---- playing ------------------------------------------------------------------------

void MosaicGame::publishMove(AppContext& host, const Mo::Move& m) {
    (void)host;
    if (outboxCount_ < 2) outbox_[outboxCount_++] = m;
}

void MosaicGame::pollRemote(AppContext& host, uint32_t now) {
    NearbyTurn t;
    const bool heard = host.nearbyTurnFrom(opponent_, session_, t);

    /* They stopped: only an ending numbered past everything played here, so
     * an old game's ending under this session number is not this game's. */
    if (heard && t.ended && t.ply != applied_ && atOrAfter(t.ply, applied_)) {
        char note[96];
        snprintf(note, sizeof(note), tr("%s ended the game"), opponentLabel());
        leaveRemote(host, note);
        return;
    }

    if (mode_ == Mode::Waiting) {
        /* Their first word in our session is the acceptance. */
        if (heard) {
            const char* self = host.nearbySelfId();
            host.nearbyPublish(session_, 0, 0, 0, 0);
            startGame(host, Mode::Remote, Mo::tableSeed(session_, self, opponent_));
            return;
        }
        const char* self = host.nearbySelfId();
        if (self[0] == 0) {
            cancelAsk(host, Lang::key("Nearby was switched off"));
            return;
        }
        /* Both asked each other at once: the greater tag gives way and
         * accepts, the other waits to be answered. No clock decides it. */
        NearbySeat seat;
        if (strcmp(self, opponent_) > 0 && invitationHere(host, opponent_, seat)) {
            host.nearbyStop();
            host.playSound(Sound::Select);
            startRemote(host, seat, seat.session, seat.weMoveFirst, false);
        }
        return;
    }

    if (!ended_) host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
    if (heard) acked_ = atOrAfter(t.ack, myPly_);

    /* Ours, one ply at a time, each once they have the one before. */
    if (outboxCount_ > 0 && heard && atOrAfter(t.ack, myPly_)) {
        const Mo::Move m = outbox_[0];
        outbox_[0] = outbox_[1];
        --outboxCount_;
        myPly_ = nextPly(applied_);
        myFrom_ = Mo::Net::encodeFrom(m);
        myTo_ = Mo::Net::encodeTo(m);
        applied_ = myPly_;
        acked_ = false;
        host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
        saveGame(host);
    }

    /* Theirs. Nothing of theirs can come before our outbox is empty: they
     * cannot have moved without our moves. */
    if (phase_ != Phase::Their || outboxCount_ > 0 || !heard || t.ply != nextPly(applied_)) {
        return;
    }
    Mo::Move m{};
    if (!Mo::Net::decode(t.from, t.to, m) || !Mo::legal(state_, m)) {
        return;   // not a move this position allows: never played
    }
    /* Shown ringed on its plate first, the way the computer's is; it lands
     * in updateCpu(), which is also where applied_ moves on. */
    cpuMove_ = m;
    showingRemote_ = true;
    selSource_ = m.source;
    selColour_ = m.colour;
    dirtySource(m.source);
    char line2[192];
    snprintf(line2, sizeof(line2), tr("%s takes %u %s"), opponentLabel(),
             static_cast<unsigned>(Mo::available(state_, m.source, m.colour)), colourName(m.colour));
    setStatus(status1_, line2);
    phase_ = Phase::CpuShow;
    timerMs_ = now + REMOTE_SHOW_MS;
}

// ---- the other console going quiet ----------------------------------------------------
//
// NearbyWatch decides what quiet means and draws the card; this is what Mosaic
// does about it. Only a live game is watched -- not an unanswered invitation,
// which has its own Cancel, and not a game that is over unless our last move
// has not arrived. Nothing here ends the game but End game on the card. Our
// own move may still be made while the card is away: it waits on the air.

namespace {
constexpr Rect PAUSE_AREA{0, TOP_BAR_HEIGHT, 320, static_cast<int16_t>(240 - TOP_BAR_HEIGHT)};
}

bool MosaicGame::updatePause(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (mode_ != Mode::Remote || (state_.over && !undelivered()) || !tableUp()) {
        if (watch_.paused()) {
            watch_.reset();
            if (pausePainted_) {
                pausePainted_ = false;
                markFullDirty();
            }
        }
        return false;
    }
    if (watch_.tick(host, opponent_, now)) markDirty();
    if (watch_.resumed()) {
        host.playSound(Sound::Pop);
        pausePainted_ = false;
        markFullDirty();
        return false;
    }
    if (!watch_.cardShown()) return false;
    switch (watch_.press(PAUSE_AREA, touch, false)) {
        case NearbyWatch::Press::Wait:
            watch_.dismiss();
            pausePainted_ = false;
            host.playSound(Sound::Tap);
            markFullDirty();
            break;
        case NearbyWatch::Press::End:
            endRemoteByUs(host);
            break;
        default:
            break;
    }
    return touch.justPressed;
}

void MosaicGame::drawPause(Ui::Renderer& tft) {
    if (mode_ != Mode::Remote || !tableUp() || !watch_.cardShown()) {
        pausePainted_ = false;
        return;
    }
    if (!pausePainted_) {
        watch_.draw(tft, PAUSE_AREA, opponentLabel(), nullptr);
        pausePainted_ = true;
        pauseSecondsDrawn_ = watch_.silentSeconds();
    } else if (pauseSecondsDrawn_ != watch_.silentSeconds()) {
        watch_.drawSeconds(tft, PAUSE_AREA, false);
        pauseSecondsDrawn_ = watch_.silentSeconds();
    }
}
