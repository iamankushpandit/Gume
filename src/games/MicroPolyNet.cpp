// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicroPolyGame.h"

#include "engine/NearbyPlay.h"
#include "engine/PeerNames.h"
#include "ui/Lang.h"

using Lang::tr;

/* The lobby, and MicroPoly on two consoles.
 *
 * Everything on the air is the nearby service's two-player turn -- the same
 * invitation, numbered turn and ending Chess, Backgammon and Sea Battle send
 * -- so nothing new is transmitted. A turn carries one CHOICE: `from` is the
 * choice's number (Roll, Pay the fine, Buy, Pass, Build, End: 1..6) and `to`
 * the street for a Build. None of that can be 63-and-63, the service's
 * reserved "I am stopping".
 *
 * ------------------------------------------------------------------------
 * The dice and the cards never go on the air
 * ------------------------------------------------------------------------
 * The seed is Mp::Net::tableSeed(session, both tags), so both consoles know
 * every roll and every Lucky card. A choice received is made only if
 * Mp::apply() finds it legal in this console's own game, so a hostile or
 * confused advertiser can do nothing the rules would not allow the player
 * whose turn it is -- and nothing at all on this console's turn.
 *
 * The session number's low bit says how long the game is (Short or Long),
 * the way Go's says its rules: the console that invites chooses, and the one
 * that accepts reads it back out of NearbySeat::session.
 *
 * ------------------------------------------------------------------------
 * Plies
 * ------------------------------------------------------------------------
 * One count over both players' choices, seven bits, wrapping. `ack` is the
 * last ply this console has applied. Our choices queue in an outbox and go
 * out one per ply, each only once the other console has acknowledged the
 * one before: a choice nobody is carrying any more can never be caught up.
 * Theirs are applied strictly in order and only on their turn.
 *
 * Only End game, the other console's ending heard, or the rules finishing
 * the game end it. Leaving the screen, sleeping or a change of player do
 * not. It is a BROADCAST: anyone in range hears the choices. The lobby says
 * so. */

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

MicroPolyGame::RowKind MicroPolyGame::rowKind(const NearbySeat& seat) {
    if (seat.inviting && seat.forThisGame) return RowKind::Invites;
    if (seat.asking) return RowKind::Asking;
    if (seat.inGame && seat.partner[0] != 0) return RowKind::Playing;
    if (seat.inGame) return RowKind::PlayBusy;
    return RowKind::Play;
}

bool MicroPolyGame::seatNow(AppContext& host, const char* id, NearbySeat& out) {
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (host.nearbySeatAt(i, out) && strcmp(out.deviceId, id) == 0) return true;
    }
    return false;
}

bool MicroPolyGame::invitationHere(AppContext& host, const char* from, NearbySeat& out) {
    if (!host.nearbyInviteForUs(out)) return false;
    const uint8_t n = host.nearbySeatCount();
    for (uint8_t i = 0; i < n; ++i) {
        if (!host.nearbySeatAt(i, out) || !out.inviting || !out.forThisGame) continue;
        if (from == nullptr || strcmp(out.deviceId, from) == 0) return true;
    }
    return false;
}

void MicroPolyGame::refreshSeats(AppContext& host) {
    seatsAtMs_ = millis();
    NearbySeat fresh[SEAT_ROWS];
    uint8_t count = 0;
    const uint8_t n = host.nearbySeatCount();
    /* Consoles asking this one first: an invitation must not be the row that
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

void MicroPolyGame::pressSeat(AppContext& host, const NearbySeat& shown) {
    if (!rowPressable(rowKind(shown))) return;
    /* Judged on what that console is saying now, not a second ago. */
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
        /* The low bit carries the game's length to the other console. */
        const uint8_t session = host.nearbyFreshSession(shortGame_ ? 1 : 0, 1);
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

void MicroPolyGame::updateLobby(AppContext& host, const TouchPoint& touch) {
    if (millis() - seatsAtMs_ >= SEATS_REFRESH_MS) refreshSeats(host);
    if (!touch.justPressed) return;
    if (lobbyNote_ != nullptr) {
        lobbyNote_ = nullptr;   // "A4F2 ended the game" has been read
        lobbyStale_ = true;
        markDirty();
    }
    for (uint8_t c = 0; c < Mp::MAX_PLAYERS; ++c) {
        if (!seatChipRect(c).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        /* Player, Computer, Off, and round again. */
        kind_[c] = kind_[c] == SeatKind::Player     ? SeatKind::Computer
                   : kind_[c] == SeatKind::Computer ? SeatKind::Empty
                                                    : SeatKind::Player;
        host.playSound(Sound::Tap);
        lobbyParts_ |= static_cast<uint8_t>(1U << c);
        saveGame(host);
        markDirty();
        return;
    }
    for (uint8_t w = 0; w < 2; ++w) {
        if (!lengthRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        shortGame_ = w == 0;
        host.playSound(Sound::Tap);
        lobbyParts_ |= 0x10;
        saveGame(host);
        markDirty();
        return;
    }
    if (temperRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        /* Easy, Fair, Tough, and round again. Kept on its own. */
        temper_ = static_cast<Mp::Deal::Temper>((static_cast<uint8_t>(temper_) + 1) % Mp::Deal::TEMPERS);
        const uint8_t blob[2] = {0xD7, static_cast<uint8_t>(temper_)};
        host.saveBlob(TEMPER_KEY, blob, sizeof(blob));
        host.playSound(Sound::Tap);
        lobbyParts_ |= 0x10;
        markDirty();
        return;
    }
    const Rect fresh{163, startRect().y, 147, startRect().h};
    if (savedBehind_ && carryOnRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        host.playSound(Sound::Select);
        savedBehind_ = false;
        if (loadPlayerGame(host, true)) {
            markFullDirty();
            return;
        }
        lobbyStale_ = true;
        markDirty();
        return;
    }
    if (savedBehind_ ? fresh.contains(touch.x, touch.y, TOUCH_HIT_SLOP)
                     : startRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        uint8_t seated = 0, people = 0;
        for (uint8_t c = 0; c < Mp::MAX_PLAYERS; ++c) {
            if (kind_[c] != SeatKind::Empty) ++seated;
            if (kind_[c] == SeatKind::Player) ++people;
        }
        if (seated < 2 || people < 1) {
            /* Two seats at least, and somebody to play them. */
            lobbyNote_ = seated < 2 ? Lang::key("Seat two players or more.")
                                    : Lang::key("Seat at least one Player.");
            lobbyNoteWho_[0] = 0;
            host.beepError();
            lobbyStale_ = true;
            markDirty();
            return;
        }
        savedBehind_ = false;
        startLocal(host);
        return;
    }
    for (uint8_t i = 0; i < seatCount_ && i < SEAT_ROWS; ++i) {
        if (lobbyRowRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            pressSeat(host, seats_[i]);
            return;
        }
    }
}

// ---- a game across consoles ----------------------------------------------------------

void MicroPolyGame::startRemote(AppContext& host, const NearbySeat& seat, uint8_t session, bool weFirst,
                                bool waiting) {
    const char* self = host.nearbySelfId();
    if (self[0] == 0) {
        host.beepError();   // the radio went down between the lobby and here
        return;
    }
    snprintf(opponent_, sizeof(opponent_), "%s", seat.deviceId);
    snprintf(opponentName_, sizeof(opponentName_), "%s", seat.name);
    session_ = static_cast<uint8_t>(session & 0x3F);
    /* The coin toss decides who goes first, and so who sits in seat 0. */
    mySeat_ = weFirst ? 0 : 1;
    colour_[0] = 0;
    colour_[1] = 1;
    seatKindOf_[0] = seatKindOf_[1] = static_cast<uint8_t>(SeatKind::Player);
    seed_ = Mp::Net::tableSeed(session_, self, opponent_);
    Mp::reset(state_, 2, 0, (session_ & 1) ? Mp::SHORT_ROUNDS : 0);
    view_ = state_;
    hopping_ = false;
    focus_ = Mp::NO_SQUARE;
    card_ = -1;
    applied_ = 0;
    myPly_ = 0;
    myFrom_ = 0;
    myTo_ = 0;
    outboxCount_ = 0;
    ended_ = false;
    lastAcked_ = true;
    lastByUs_ = false;
    lastWordOnAir_ = false;
    watch_.reset();
    pausePainted_ = false;
    confirmUntilMs_ = 0;
    if (waiting) {
        mode_ = Mode::Waiting;
        setMessage(Lang::key("Asking... they need to tap your name."));
    } else {
        beginRemoteGame(host);
    }
    markFullDirty();
}

void MicroPolyGame::beginRemoteGame(AppContext& host) {
    mode_ = Mode::Remote;
    host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
    timerMs_ = millis();
    setPhaseMessage();
    if (state_.turn == mySeat_) host.playSound(Sound::YourTurn);
    saveGame(host);   // the game is the console's from here
}

void MicroPolyGame::cancelAsk(AppContext& host, const char* note) {
    if (note != nullptr) {
        lobbyNote_ = note;
        lobbyNoteWho_[0] = 0;
    }
    host.nearbyStop();
    host.playSound(Sound::Select);
    enterLobby(host);
}

void MicroPolyGame::holdLastWord(AppContext& host) {
    host.nearbyStopLater();
    lastWordOnAir_ = true;
    lastWordAtMs_ = millis();
}

bool MicroPolyGame::lastWordStanding() const {
    return lastWordOnAir_ && millis() - lastWordAtMs_ < NearbyPlay::LAST_WORD_MS;
}

bool MicroPolyGame::undelivered() const {
    return mode_ == Mode::Remote && state_.phase == Mp::Phase::Over && lastByUs_ &&
           (outboxCount_ > 0 || !lastAcked_);
}

void MicroPolyGame::leaveRemote(AppContext& host, const char* note, const char* who) {
    if (note != nullptr) {
        lobbyNote_ = note;
        snprintf(lobbyNoteWho_, sizeof(lobbyNoteWho_), "%s", who != nullptr ? who : "");
    }
    host.nearbyStop();
    forgetGame(host);
    ended_ = true;
    lastWordOnAir_ = false;
    watch_.reset();
    pausePainted_ = false;
    host.playSound(Sound::GameOver);
    enterLobby(host);
}

void MicroPolyGame::pollRemote(AppContext& host, uint32_t now) {
    NearbyTurn t;
    const bool heard = host.nearbyTurnFrom(opponent_, session_, t);
    const char* who = PeerNames::of(opponentName_, opponent_);

    /* They stopped -- an ending numbered past everything applied here. */
    if (heard && t.ended && t.ply != applied_ && atOrAfter(t.ply, applied_)) {
        leaveRemote(host, Lang::key("%s ended the game"), who);
        return;
    }

    if (mode_ == Mode::Waiting) {
        /* Their first word in our session is the acceptance. */
        if (heard) {
            beginRemoteGame(host);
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

    /* Ours, one choice per ply, each once they have the one before. */
    if (outboxCount_ > 0 && heard && atOrAfter(t.ack, myPly_)) {
        uint8_t from, to;
        Mp::Net::encode(static_cast<Mp::Act>(outAct_[0]), outSq_[0], from, to);
        for (uint8_t i = 0; i + 1 < outboxCount_; ++i) {
            outAct_[i] = outAct_[i + 1];
            outSq_[i] = outSq_[i + 1];
        }
        --outboxCount_;
        myPly_ = nextPly(applied_);
        myFrom_ = from;
        myTo_ = to;
        applied_ = myPly_;
        lastAcked_ = false;
        host.nearbyPublish(session_, myPly_, myFrom_, myTo_, applied_);
        saveGame(host);
    }

    /* Theirs. Nothing of theirs can come before our outbox is empty: they
     * cannot have chosen without all of ours. */
    if (outboxCount_ > 0 || hopping_ || state_.phase == Mp::Phase::Over || state_.turn == mySeat_ ||
        now < timerMs_ || !heard || t.ply != nextPly(applied_)) {
        return;
    }
    Mp::Act act;
    uint8_t sq;
    if (!Mp::Net::decode(t.from, t.to, act, sq) || !Mp::legal(state_, act, sq)) {
        return;   // not a choice their player could make here: never applied
    }
    applied_ = t.ply;
    choose(host, act, sq, false);
}

void MicroPolyGame::endRemoteByUs(AppContext& host) {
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

bool MicroPolyGame::closeRemote(AppContext& host, uint32_t now) {
    const bool owed = undelivered();
    /* Our finishing choice is still on its way: the first press says so,
     * a second leaves anyway. */
    if (owed && !watch_.paused() && now >= confirmUntilMs_) {
        confirmUntilMs_ = now + CONFIRM_MS;
        setMessage(Lang::key("The last move is still on its way. Again to leave."));
        host.beepError();
        markDirty();
        return false;
    }
    confirmUntilMs_ = 0;
    if (lastByUs_ && !owed) {
        host.nearbyStop();   // everything arrived
    } else {
        if (outboxCount_ > 0) host.nearbyEnd(session_, nextPly(applied_), applied_);
        holdLastWord(host);
    }
    outboxCount_ = 0;
    watch_.reset();
    pausePainted_ = false;
    return true;
}

/* ---- the other console going quiet -------------------------------------------
 *
 * NearbyWatch decides what quiet means; this is what MicroPoly does about it.
 * Only a live game is watched, and a finished one whose last choice of ours
 * has not arrived. Our own turn can still be played after Keep waiting --
 * the choices queue until the other console is back. */
bool MicroPolyGame::updatePause(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (mode_ != Mode::Remote || (state_.phase == Mp::Phase::Over && !undelivered())) {
        if (watch_.paused()) {
            watch_.reset();
            pausePainted_ = false;
            markFullDirty();
        }
        return false;
    }
    const NearbyWatch::State before = watch_.state();
    if (watch_.tick(host, opponent_, now)) {
        if (watch_.state() != before) {
            const NearbyWatch::State st = watch_.state();
            withSeat(sayNews(st == NearbyWatch::State::Gone   ? Lang::key("%s is out of range.")
                             : st == NearbyWatch::State::Away ? Lang::key("%s is not in the game.")
                                                              : Lang::key("%s has gone quiet.")),
                     static_cast<uint8_t>(1 - mySeat_));
        }
        markDirty();
    }
    if (watch_.resumed()) {
        host.playSound(Sound::Pop);
        setPhaseMessage();
        pausePainted_ = false;
        markFullDirty();
        return false;
    }
    if (!watch_.cardShown()) return false;
    switch (watch_.press(boardRect(), touch, false)) {
        case NearbyWatch::Press::Wait:
            watch_.dismiss();
            pausePainted_ = false;
            host.playSound(Sound::Tap);
            markFullDirty();
            break;
        case NearbyWatch::Press::End: endRemoteByUs(host); break;
        default: break;
    }
    return touch.justPressed;
}

void MicroPolyGame::drawPause(Ui::Renderer& tft) {
    if (mode_ != Mode::Remote || (state_.phase == Mp::Phase::Over && !undelivered()) ||
        !watch_.cardShown()) {
        pausePainted_ = false;
        return;
    }
    const Rect area = boardRect();
    if (!pausePainted_) {
        watch_.draw(tft, area, seatLabel(static_cast<uint8_t>(1 - mySeat_)), nullptr);
        pausePainted_ = true;
        pauseSecondsDrawn_ = watch_.silentSeconds();
    } else if (pauseSecondsDrawn_ != watch_.silentSeconds()) {
        watch_.drawSeconds(tft, area, false);
        pauseSecondsDrawn_ = watch_.silentSeconds();
    }
}
