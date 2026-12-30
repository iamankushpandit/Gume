// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MirabbleGame.h"

#include "engine/NearbyPlay.h"
#include "engine/PeerNames.h"
#include "ui/Lang.h"

using Lang::tr;

/* Mirabble on two consoles, and the lobby that starts it.
 *
 * Everything on the air is the nearby service's two-player turn -- the same
 * invitation, numbered move and ending Chess and Backgammon send -- so
 * nothing new is transmitted. A turn is several plies: one per tile, a tile
 * being its letter and its square, then one that says "played"; or one per
 * tile swapped, then "swapped" (none swapped is a pass). Mb::Net packs each
 * into the turn's two six-bit fields, and nothing packed there can be the
 * service's presence word or its reserved ending.
 *
 * ------------------------------------------------------------------------
 * The racks never go on the air
 * ------------------------------------------------------------------------
 * Both consoles deal the bag from Mb::Net::tableSeed(session, both tags), so
 * each knows every tile the other holds and every tile it will draw. A turn
 * received is played only if Mb::apply() or Mb::swap() accepts it against
 * this console's own copy of the game -- the other player's rack, the board
 * and the rules -- so a hostile or confused advertiser can play nothing the
 * real tiles would not have allowed. The word list is not checked: a word it
 * does not know is legal (MirabbleRules.h).
 *
 * The other side's rack is known here and never shown. That is a promise of
 * the screen, not of the radio, which is the same promise a board game's
 * tile bag makes.
 *
 * ------------------------------------------------------------------------
 * Plies
 * ------------------------------------------------------------------------
 * One global count over both players' plies, seven bits, wrapping, exactly
 * as Backgammon's. `ack` is the last ply this console has applied. A turn
 * goes on the air when Play is pressed, one ply at a time, each replacing
 * the one before only once the other console has acknowledged it. Their
 * tiles appear on this board as they arrive, marked as theirs, and the turn
 * is played when its last ply lands.
 *
 * It is a BROADCAST: anyone in range hears the moves. The lobby says so. */

namespace {

constexpr uint32_t SEATS_REFRESH_MS = 1000;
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

// ---- the lobby ------------------------------------------------------------------

MirabbleGame::RowKind MirabbleGame::rowKind(const NearbySeat& seat) {
    if (seat.inviting && seat.forThisGame) return RowKind::Invites;
    if (seat.asking) return RowKind::Asking;
    if (seat.inGame && seat.partner[0] != 0) return RowKind::Playing;
    if (seat.inGame) return RowKind::PlayBusy;
    return RowKind::Play;
}

bool MirabbleGame::seatNow(AppContext& host, const char* id, NearbySeat& out) {
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (host.nearbySeatAt(i, out) && strcmp(out.deviceId, id) == 0) return true;
    }
    return false;
}

bool MirabbleGame::invitationHere(AppContext& host, const char* from, NearbySeat& out) {
    if (!host.nearbyInviteForUs(out)) return false;
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (!host.nearbySeatAt(i, out) || !out.inviting || !out.forThisGame) continue;
        if (from == nullptr || strcmp(out.deviceId, from) == 0) return true;
    }
    return false;
}

void MirabbleGame::refreshSeats(AppContext& host) {
    seatsAtMs_ = millis();
    NearbySeat fresh[SEAT_ROWS];
    uint8_t count = 0;
    const uint8_t n = host.nearbySeatCount();
    /* Consoles asking this one first, so an invitation is never the row that
     * did not fit. */
    for (uint8_t pass = 0; pass < 2; ++pass) {
        for (uint8_t i = 0; i < n && count < SEAT_ROWS; ++i) {
            NearbySeat seat;
            if (!host.nearbySeatAt(i, seat)) continue;
            if ((rowKind(seat) == RowKind::Invites) != (pass == 0)) continue;
            fresh[count++] = seat;
        }
    }
    bool changed = count != seatCount_;
    for (uint8_t i = 0; !changed && i < count; ++i) changed = rowDiffers(fresh[i], seats_[i]);
    for (uint8_t i = 0; i < count; ++i) seats_[i] = fresh[i];
    seatCount_ = count;
    if (changed) {
        lobbyStale_ = true;
        markDirty();
    }
}

void MirabbleGame::pressSeat(AppContext& host, const NearbySeat& shown) {
    if (!rowPressable(rowKind(shown))) return;
    /* Judged on what that console says now, not on the row up to a second old. */
    NearbySeat seat;
    if (!seatNow(host, shown.deviceId, seat)) {
        host.beepError();
        refreshSeats(host);
        return;
    }
    const RowKind kind = rowKind(seat);
    if (kind == RowKind::Invites) {
        host.playSound(Sound::Select);
        startRemote(host, seat, seat.session, seat.weMoveFirst, false);
        return;
    }
    if (rowPressable(kind)) {
        const uint8_t session = host.nearbyFreshSession();
        bool weFirst = false;
        if (host.nearbyInvite(seat.deviceId, session, weFirst)) {
            host.playSound(Sound::Select);
            startRemote(host, seat, session, weFirst, true);
            return;
        }
    }
    host.beepError();
    refreshSeats(host);
}

void MirabbleGame::updateLobby(AppContext& host, const TouchPoint& touch) {
    if (millis() - seatsAtMs_ >= SEATS_REFRESH_MS) refreshSeats(host);
    if (!touch.justPressed) return;
    if (lobbyNote_[0] != 0) {
        lobbyNote_[0] = 0;
        lobbyStale_ = true;
        markDirty();
    }
    /* The level chip cycles Easy, Medium, Hard and is remembered at once. It
     * also sets the level of a kept game against the computer. */
    if (levelChipRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        level_ = static_cast<Mb::Level>((static_cast<uint8_t>(level_) + 1) % Mb::LEVELS);
        const uint8_t stored = static_cast<uint8_t>(level_);
        host.saveBlob(LEVEL_KEY, &stored, sizeof(stored));
        host.playSound(Sound::Tap);
        levelStale_ = true;
        markDirty();
        return;
    }
    for (uint8_t row = 0; row < 2; ++row) {
        const Rect r = row == 0 ? lobbyRowRect(0) : computerRect();
        if (!r.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        const Mode mode = row == 0 ? Mode::Local : Mode::Computer;
        host.playSound(Sound::Select);
        const bool carryOn = savedBehind_ == mode;
        savedBehind_ = Mode::Lobby;
        if (carryOn && loadPlayerGame(host)) {
            markAllCells();
            markFullDirty();
            return;
        }
        newGame(mode);
        startTurn(host);
        setPhaseMessage();
        return;
    }
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        if (lobbyRowRect(static_cast<uint8_t>(i + 2)).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            pressSeat(host, seats_[i]);
            return;
        }
    }
}

void MirabbleGame::startRemote(AppContext& host, const NearbySeat& seat, uint8_t session,
                               bool weFirst, bool waiting) {
    const char* self = host.nearbySelfId();
    if (self[0] == 0) {
        host.beepError();
        return;
    }
    snprintf(opponent_, sizeof(opponent_), "%s", seat.deviceId);
    snprintf(opponentName_, sizeof(opponentName_), "%s", seat.name);
    session_ = static_cast<uint8_t>(session & 0x3F);
    /* The coin toss in the invitation decides who plays first: that seat is
     * 0, and both consoles deal the same bag from the table's seed. */
    ourSeat_ = weFirst ? 0 : 1;
    newGame(waiting ? Mode::Waiting : Mode::Remote);
    seed_ = Mb::Net::tableSeed(session_, self, opponent_);
    Mb::deal(st_, seed_);
    applied_ = 0;
    myPly_ = 0;
    myFrom_ = 0;
    myTo_ = 0;
    lastAcked_ = true;
    lastWordOnAir_ = false;
    if (waiting) {
        setMessage(Lang::key("Asking..."));
    } else {
        host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
        startTurn(host);
        setPhaseMessage();
    }
}

void MirabbleGame::cancelAsk(AppContext& host, const char* note) {
    if (note != nullptr) snprintf(lobbyNote_, sizeof(lobbyNote_), "%s", note);
    host.nearbyStop();
    host.playSound(Sound::Select);
    enterLobby(host);
}

void MirabbleGame::holdLastWord(AppContext& host) {
    host.nearbyStopLater();
    lastWordOnAir_ = true;
    lastWordAtMs_ = millis();
}

bool MirabbleGame::lastWordStanding() const {
    return lastWordOnAir_ && millis() - lastWordAtMs_ < NearbyPlay::LAST_WORD_MS;
}

void MirabbleGame::leaveRemote(AppContext& host, const char* note) {
    if (note != nullptr) snprintf(lobbyNote_, sizeof(lobbyNote_), "%s", note);
    host.nearbyStop();
    forgetGame(host);
    ended_ = true;
    lastWordOnAir_ = false;
    watch_.reset();
    pausePainted_ = false;
    host.playSound(Sound::GameOver);
    enterLobby(host);
}

void MirabbleGame::queueTurn(const uint16_t* plies, uint8_t count) {
    for (uint8_t i = 0; i < count && outboxCount_ < OUTBOX; ++i) outbox_[outboxCount_++] = plies[i];
}

bool MirabbleGame::takeRemotePly(AppContext& host, uint8_t from, uint8_t to) {
    Mb::Net::Kind kind;
    uint8_t letter = 0;
    uint8_t value = 0;
    if (!Mb::Net::decode(from, to, kind, letter, value)) return false;
    switch (kind) {
        case Mb::Net::Kind::Tile:
            if (rx_.count >= Mb::RACK || rxSwapCount_ > 0) return false;
            rx_.p[rx_.count++] = Mb::Place{value, letter};
            markCell(value);   // their tile appears as it arrives
            host.playSound(Sound::Step);
            markDirty();
            return true;
        case Mb::Net::Kind::Play: {
            if (value != rx_.count) return false;
            const Mb::Move m = rx_;
            const Turn turn = describe(m);
            if (!Mb::apply(st_, m)) return false;   // not playable with their real tiles
            rx_ = Mb::Move{};
            finishTurn(host, m, turn, false);
            return true;
        }
        case Mb::Net::Kind::SwapTile:
            if (rxSwapCount_ >= Mb::RACK || rx_.count > 0) return false;
            rxSwap_[rxSwapCount_++] = letter;
            return true;
        case Mb::Net::Kind::SwapDone: {
            if (value != rxSwapCount_ || !Mb::swap(st_, rxSwap_, rxSwapCount_)) return false;
            Turn t;
            t.swapped = rxSwapCount_;
            rxSwapCount_ = 0;
            finishTurn(host, Mb::Move{}, t, false);
            return true;
        }
    }
    return false;
}

void MirabbleGame::pollRemote(AppContext& host, uint32_t now) {
    (void)now;
    NearbyTurn t;
    const bool heard = host.nearbyTurnFrom(opponent_, session_, t);
    const char* who = PeerNames::of(opponentName_, opponent_);

    if (heard && t.ended && t.ply != applied_ && atOrAfter(t.ply, applied_)) {
        char note[96];
        snprintf(note, sizeof(note), tr("%s ended the game"), who);
        leaveRemote(host, note);
        return;
    }

    if (mode_ == Mode::Waiting) {
        if (heard) {
            /* Their first word in our session is the acceptance. */
            mode_ = Mode::Remote;
            host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
            startTurn(host);
            setPhaseMessage();
            markAllCells();
            markFullDirty();
            return;
        }
        const char* self = host.nearbySelfId();
        if (self[0] == 0) {
            cancelAsk(host, Lang::key("Nearby was switched off"));
            return;
        }
        /* Both asked each other at once: the greater tag gives way. */
        NearbySeat seat;
        if (strcmp(self, opponent_) > 0 && invitationHere(host, opponent_, seat)) {
            host.nearbyStop();
            host.playSound(Sound::Select);
            startRemote(host, seat, seat.session, seat.weMoveFirst, false);
        }
        return;
    }

    if (!ended_) host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
    if (heard) lastAcked_ = atOrAfter(t.ack, myPly_);

    /* Our turn, one ply at a time, each once they have the one before. */
    if (outboxCount_ > 0 && heard && atOrAfter(t.ack, myPly_)) {
        const uint16_t w = outbox_[0];
        for (uint8_t i = 0; i + 1 < outboxCount_; ++i) outbox_[i] = outbox_[i + 1];
        --outboxCount_;
        myPly_ = nextPly(applied_);
        myFrom_ = Mb::Net::fromOf(w);
        myTo_ = Mb::Net::toOf(w);
        applied_ = myPly_;
        lastAcked_ = false;
        host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
        saveGame(host);
    }

    /* Their turn. Nothing of theirs can come before our outbox is empty. */
    if (phase_ != Phase::Remote || outboxCount_ > 0 || !heard || t.ended) return;
    if (t.ply != nextPly(applied_)) return;
    if (takeRemotePly(host, t.from, t.to)) {
        applied_ = t.ply;
        saveGame(host);
    }
}

void MirabbleGame::endRemoteByUs(AppContext& host) {
    host.nearbyEnd(session_, nextPly(applied_), applied_);
    holdLastWord(host);
    forgetGame(host);
    ended_ = true;
    outboxCount_ = 0;
    watch_.reset();
    pausePainted_ = false;
    host.playSound(Sound::Select);
    enterLobby(host);
}

bool MirabbleGame::closeRemote(AppContext& host, uint32_t now) {
    const bool owed = undelivered();
    /* The turn that ended the game is still on its way: the first press only
     * says so, a second leaves -- as Backgammon's. */
    if (owed && !watch_.paused() && now >= confirmUntilMs_) {
        confirmUntilMs_ = now + CONFIRM_MS;
        setMessage(Lang::key("Again to leave"), 2);
        host.beepError();
        markDirty();
        return false;
    }
    confirmUntilMs_ = 0;
    if (!owed && static_cast<uint8_t>(1 - st_.toMove) == ourSeat_) {
        host.nearbyStop();   // every ply arrived
    } else {
        if (outboxCount_ > 0) host.nearbyEnd(session_, nextPly(applied_), applied_);
        holdLastWord(host);
    }
    outboxCount_ = 0;
    watch_.reset();
    pausePainted_ = false;
    return true;
}

/* ---- the other console going quiet ------------------------------------------
 *
 * NearbyWatch decides what quiet means; this is what Mirabble does about it,
 * at the same places as every other nearby game. Our own turn can still be
 * laid out and played after Keep waiting: its plies wait in the outbox until
 * the other console is back to acknowledge them. */
bool MirabbleGame::updatePause(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (mode_ != Mode::Remote || (phase_ == Phase::Over && !undelivered())) {
        if (watch_.paused()) {
            watch_.reset();
            pausePainted_ = false;
            markAllCells();
            markFullDirty();
        }
        return false;
    }
    const NearbyWatch::State before = watch_.state();
    if (watch_.tick(host, opponent_, now)) {
        if (watch_.state() != before) {
            const NearbyWatch::State state = watch_.state();
            char line[96];
            snprintf(line, sizeof(line),
                     state == NearbyWatch::State::Gone   ? tr("%s out of range")
                     : state == NearbyWatch::State::Away ? tr("%s not in game")
                                                         : tr("%s gone quiet"),
                     seatName(static_cast<uint8_t>(1 - ourSeat_)));
            setMessage(line, 2);
        }
        markDirty();
    }
    if (watch_.resumed()) {
        host.playSound(Sound::Pop);
        setPhaseMessage();
        pausePainted_ = false;
        markAllCells();
        markFullDirty();
        return false;
    }
    if (!watch_.cardShown()) return false;
    switch (watch_.press(boardArea(), touch, false)) {
        case NearbyWatch::Press::Wait:
            watch_.dismiss();
            pausePainted_ = false;
            host.playSound(Sound::Tap);
            markAllCells();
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

void MirabbleGame::drawPause(Ui::Renderer& tft) {
    if (mode_ != Mode::Remote || (phase_ == Phase::Over && !undelivered()) || !watch_.cardShown()) {
        pausePainted_ = false;
        return;
    }
    const Rect area = boardArea();
    if (!pausePainted_) {
        watch_.draw(tft, area, seatName(static_cast<uint8_t>(1 - ourSeat_)), nullptr);
        pausePainted_ = true;
        pauseSecondsDrawn_ = watch_.silentSeconds();
    } else if (pauseSecondsDrawn_ != watch_.silentSeconds()) {
        watch_.drawSeconds(tft, area, false);
        pauseSecondsDrawn_ = watch_.silentSeconds();
    }
}
