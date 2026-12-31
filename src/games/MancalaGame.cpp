// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MancalaGame.h"

#include "engine/Heard.h"
#include "engine/AppRegistry.h"
#include "engine/PeerNames.h"
#include "engine/Entropy.h"
#include "games/MancalaLayout.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

#include <string.h>

using Lang::tr;

using namespace Mancala;
using namespace MancalaArt;

namespace {

constexpr uint32_t STEP_MS = 240;        // one seed dropped
constexpr uint32_t FAST_STEP_MS = 120;   // ...while more than a dozen are in hand
constexpr uint32_t THINK_MS = 800;       // before the computer picks up its seeds
constexpr uint8_t HARD_DEPTH = 5;
constexpr uint8_t FAST_ABOVE = 12;

}  // namespace

const char* MancalaGame::title() const {
    return mancalaAppMetadata().title;
}

void MancalaGame::begin(AppContext& host) {
    won_ = host.getScore("mncWon", 0);
    lost_ = host.getScore("mncLost", 0);
    drawn_ = host.getScore("mncDraw", 0);
    /* A nearby game this instance still holds, finished or not, is kept as it
     * is; then one saved in the console's slot; then, if a console is asking
     * this one to play, the lobby, which is the only screen that can say yes. */
    if (mode_ == Mode::Remote) {
        watch_.reset();
        pausePainted_ = false;
        markFullDirty();
        return;
    }
    if (restoreRemote(host)) {
        return;
    }
    NearbySeat seat;
    if (invitationHere(host, nullptr, seat) || mode_ == Mode::Lobby || mode_ == Mode::Waiting) {
        newGame(Mode::Lobby);
        return;
    }
    newGame(mode_);
}

void MancalaGame::end(AppContext& host) {
    finishNow(host);
    if (mode_ == Mode::Remote) {
        saveRemote(host);
        if (endedByThem_) {
            host.nearbyStop();
        } else if (finished()) {
            host.nearbyStopLater();   // our last word, given a minute
        }
        return;                       // in play: our move stays on the air
    }
    /* Anything else hands the radio back -- an invitation is withdrawn, and
     * the lobby comes back without it -- unless a game just finished still
     * has its last word on the air. */
    if (lastWordUntilMs_ != 0 && static_cast<int32_t>(millis() - lastWordUntilMs_) < 0) {
        host.nearbyStopLater();
    } else {
        host.nearbyStop();
    }
    if (mode_ == Mode::Waiting) mode_ = Mode::Lobby;
}

/* A board game with its own way out, so a game under way comes straight back:
 * New on this console, End across consoles. A finished game, one nobody has
 * moved in, and the lobby start again. */
Game::Keep MancalaGame::keepsGame() const {
    if (mode_ == Mode::Remote) {
        return finished() ? Keep::No : Keep::Quietly;
    }
    if (!showsBoard() || board_.over || !moved_) {
        return Keep::No;
    }
    return Keep::Quietly;
}

void MancalaGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(nextStepMs_, awayMs);
    movedOn(thinkAtMs_, awayMs);
    if (mode_ == Mode::Remote) {
        watch_.reset();
        pausePainted_ = false;
    }
}

void MancalaGame::newGame(Mode mode) {
    mode_ = mode;
    setUp(board_);
    sowing_ = false;
    moved_ = false;
    lastFrom_ = SLOTS;
    nextStepMs_ = 0;
    thinkAtMs_ = 0;
    confirmUntilMs_ = 0;
    endedByUs_ = false;
    endedByThem_ = false;
    lastAcked_ = true;
    seatCount_ = 0;
    seatsAtMs_ = 0;
    sayTurn();
    setLine(event_, Lang::key("Tap a pit on your row to sow its seeds."));
    markFullDirty();
}

const char* MancalaGame::sideName(uint8_t player) const {
    if (mode_ == Mode::Local) {
        return player == 0 ? tr("Player 1") : tr("Player 2");
    }
    if (player == 0) {
        return tr("You");
    }
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) {
        return PeerNames::of(opponentName_, opponent_);
    }
    return tr("Computer");
}

bool MancalaGame::Line::operator==(const Line& o) const {
    return english == o.english && who == o.who && a == o.a && b == o.b &&
           strcmp(name, o.name) == 0;
}

void MancalaGame::setLine(Line& line, const char* english, uint8_t who, unsigned a, unsigned b) {
    line = Line{};
    line.english = english;
    line.who = who;
    line.a = static_cast<uint16_t>(a);
    line.b = static_cast<uint16_t>(b);
}

void MancalaGame::setNamed(Line& line, const char* english, const char* name) {
    line = Line{};
    line.english = english;
    line.who = Line::NAMED;
    strncpy(line.name, name, sizeof(line.name) - 1);
}

/* The English says which arguments it takes -- a %s first if any, then
 * numbers -- and a translation takes the same ones in the same order
 * (tools/check_lang.py), so the English is read for the shape and the
 * translation printed with it. */
void MancalaGame::compose(const Line& line, char* out, size_t size) const {
    char shape[4] = {};
    uint8_t n = 0;
    for (const char* p = line.english; *p != 0; ++p) {
        if (*p != '%') continue;
        ++p;
        if (*p == '%') continue;
        if (*p == 0) break;
        if (n < 3) shape[n++] = *p == 's' ? 's' : 'u';
    }
    const char* s = line.who == Line::NAMED ? PeerNames::shown(line.name)
                    : line.who < 2         ? sideName(line.who)
                                           : "";
    const char* f = tr(line.english);
    const unsigned a = line.a;
    const unsigned b = line.b;
    if (strcmp(shape, "s") == 0) {
        snprintf(out, size, f, s);
    } else if (strcmp(shape, "su") == 0) {
        snprintf(out, size, f, s, a);
    } else if (strcmp(shape, "suu") == 0) {
        snprintf(out, size, f, s, a, b);
    } else if (strcmp(shape, "u") == 0) {
        snprintf(out, size, f, a);
    } else if (strcmp(shape, "uu") == 0) {
        snprintf(out, size, f, a, b);
    } else {
        snprintf(out, size, "%s", f);
    }
}

bool MancalaGame::humanToMove() const {
    return showsBoard() && !finished() && (mode_ == Mode::Local || board_.turn == 0);
}

/* Which pits are ever pressed in this mode: the bottom row always, the top row
 * only when a second person is playing it on this console. */
bool MancalaGame::pressable(uint8_t slot) const {
    return ownsPit(0, slot) || (mode_ == Mode::Local && ownsPit(1, slot));
}

bool MancalaGame::boardLive() const {
    if (!humanToMove() || sowing_) return false;
    return !remote() || (lastAcked_ && !watch_.paused());
}

void MancalaGame::sayTurn() {
    if (mode_ == Mode::Local) {
        setLine(turn_, Lang::key("%s's turn"), board_.turn);
    } else if (board_.turn == 0) {
        setLine(turn_, Lang::key("Your turn"));
    } else {
        setLine(turn_, Lang::key("%s's turn"), 1);
    }
}

/* While a move is sown, the top line counts the seeds still in hand. */
void MancalaGame::sayHand() {
    const unsigned left = sow_.left;
    const uint8_t who = sow_.player;
    if (left == 0) {
        setLine(turn_, Lang::key("%s: all sown"), who);
    } else if (left == 1) {
        setLine(turn_, Lang::key("%s: 1 seed in hand"), who);
    } else {
        setLine(turn_, Lang::key("%s: %u seeds in hand"), who, left);
    }
}

void MancalaGame::sayResult() {
    const unsigned a = board_.seeds[STORE0];
    const unsigned b = board_.seeds[STORE1];
    const uint8_t w = winner(board_);
    if (w == DRAW) {
        setLine(turn_, Lang::key("A draw, %u-%u"), Line::NOBODY, a, b);
    } else if (mode_ != Mode::Local && w == 0) {
        setLine(turn_, Lang::key("You win %u-%u!"), Line::NOBODY, a, b);
    } else {
        setLine(turn_, Lang::key("%s wins %u-%u"), w, w == 0 ? a : b, w == 0 ? b : a);
    }
}

uint8_t MancalaGame::slotAt(int16_t x, int16_t y) {
    for (uint8_t slot = 0; slot < SLOTS; ++slot) {
        if (slot == STORE0 || slot == STORE1) continue;
        if (pitRect(slot).contains(x, y, TOUCH_HIT_SLOP)) {
            return slot;
        }
    }
    return SLOTS;
}

void MancalaGame::startMove(uint8_t pit, uint32_t now) {
    sow_ = startSow(board_, pit);
    sowing_ = true;
    moved_ = true;
    lastFrom_ = pit;
    nextStepMs_ = now + STEP_MS;
    sayHand();
    markDirty();
}

void MancalaGame::playOurs(AppContext& host, uint8_t pit, uint32_t now) {
    if (remote()) {
        /* Numbered before it is sown, and on the air at once: the other
         * console sows it while this one does. */
        plies_ = static_cast<uint8_t>((plies_ + 1) & 0x7F);
        myPly_ = plies_;
        myPit_ = pit;
        lastAcked_ = false;
        republish(host);
    }
    event_ = Line{};
    startMove(pit, now);
}

void MancalaGame::finishNow(AppContext& host) {
    if (!sowing_) return;
    while (!stepSow(board_, sow_)) {
    }
    sowing_ = false;
    const uint8_t mover = sow_.player;
    const Outcome outcome = finishSow(board_, sow_);
    afterMove(host, outcome, mover, millis());
}

void MancalaGame::afterMove(AppContext& host, const Outcome& outcome, uint8_t mover,
                            uint32_t now) {
    if (outcome.captured > 0) {
        /* Whole sentences where the subject is the computer or the person
         * holding the console: a verb agrees with its subject. */
        const unsigned seeds = outcome.captured;
        if (mover == 1 && mode_ == Mode::Computer) {
            setLine(event_, Lang::key("The computer captured %u seeds!"), Line::NOBODY, seeds);
        } else if (mover == 0 && mode_ != Mode::Local) {
            setLine(event_, Lang::key("You captured %u seeds!"), Line::NOBODY, seeds);
        } else {
            setLine(event_, Lang::key("%s captured %u seeds!"), mover, seeds);
        }
        host.playSound(Sound::Coin);
    } else if (outcome.extraTurn) {
        setLine(event_, Lang::key("Last seed in the store: go again!"));
    } else {
        event_ = Line{};
    }

    if (outcome.ended) {
        sayResult();
        setLine(event_, Lang::key("A row is empty: game over. Tap New."));
        const uint8_t w = winner(board_);
        if (mode_ == Mode::Computer) {
            if (w == 0) {
                host.setScore("mncWon", ++won_);
            } else if (w == 1) {
                host.setScore("mncLost", ++lost_);
            } else {
                host.setScore("mncDraw", ++drawn_);
            }
        }
        Heard::finished(mode_ != Mode::Computer || w > 1 ? Heard::What::Finished
                        : w == 0                         ? Heard::What::Won
                                                         : Heard::What::Lost);
        if (w == 0 || (mode_ == Mode::Local && w == 1)) {
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::Victory);
        } else {
            host.playSound(Sound::GameOver);
        }
        if (remote()) saveRemote(host);
        markDirty();
        return;
    }

    sayTurn();
    if (mode_ == Mode::Computer && board_.turn == 1) {
        thinkAtMs_ = now + THINK_MS;   // the computer moves again, or next
    } else if (outcome.captured == 0 && humanToMove()) {
        /* Play has come round to a person -- unless a capture just said
         * something louder, which would be two cues on one seed. */
        host.playSound(Sound::YourTurn);
    }
    if (remote()) saveRemote(host);
    markDirty();
}

void MancalaGame::tickComputer(uint32_t now) {
    if (sowing_ || mode_ != Mode::Computer || board_.over || board_.turn != 1 ||
        thinkAtMs_ == 0 || static_cast<int32_t>(now - thinkAtMs_) < 0) {
        return;
    }
    thinkAtMs_ = 0;
    uint8_t pit = SLOTS;
    if (!hard_ && Entropy::below(3) == 0) {
        /* Easy plays a pit at random one move in three, and otherwise looks
         * only at its own move: a computer a young player can beat by
         * planning, not one they can never beat. */
        const uint16_t mask = legalMask(board_);
        uint8_t count = 0;
        for (uint8_t i = 0; i < SLOTS; ++i) count += (mask >> i) & 1u;
        uint8_t pick = static_cast<uint8_t>(Entropy::below(count));
        for (uint8_t i = 0; i < SLOTS && pit == SLOTS; ++i) {
            if ((mask >> i) & 1u) {
                if (pick == 0) pit = i;
                else --pick;
            }
        }
    } else {
        /* At most a few thousand positions (the host test bounds it), so one
         * call is a few milliseconds and never crosses a frame. */
        pit = chooseMove(board_, hard_ ? HARD_DEPTH : 1, Entropy::below(0xFFFFFFFFU));
    }
    if (legal(board_, pit)) {
        startMove(pit, now);
    }
}

void MancalaGame::tick(AppContext& host, uint32_t now) {
    if (sowing_ && static_cast<int32_t>(now - nextStepMs_) >= 0) {
        const bool done = stepSow(board_, sow_);
        host.playSound(Sound::Step);
        nextStepMs_ = now + (sow_.left > FAST_ABOVE ? FAST_STEP_MS : STEP_MS);
        sayHand();
        markDirty();
        if (done) {
            sowing_ = false;
            const uint8_t mover = sow_.player;
            const Outcome outcome = finishSow(board_, sow_);
            afterMove(host, outcome, mover, now);
        }
        return;
    }
    tickComputer(now);
}

void MancalaGame::pressNew(AppContext& host, uint32_t now) {
    if (!remote()) {
        host.playSound(Sound::Select);
        newGame(mode_);
        return;
    }
    if (finished()) {
        host.playSound(Sound::Select);
        leaveRemote(host);
        return;
    }
    /* Ending a game across consoles ends it for both, so it asks twice. */
    if (confirmUntilMs_ == 0 || static_cast<int32_t>(now - confirmUntilMs_) >= 0) {
        confirmUntilMs_ = now + CONFIRM_MS;
        if (confirmUntilMs_ == 0) confirmUntilMs_ = 1;
        host.playSound(Sound::Tap);
        markDirty();
        return;
    }
    confirmUntilMs_ = 0;
    endByUs(host);
}

void MancalaGame::pressMode(AppContext& host) {
    switch (mode_) {
        case Mode::Computer:
            host.playSound(Sound::Select);
            newGame(Mode::Local);
            break;
        case Mode::Local:
            host.playSound(Sound::Select);
            newGame(Mode::Lobby);
            break;
        case Mode::Lobby:
            host.playSound(Sound::Select);
            newGame(Mode::Computer);
            break;
        case Mode::Waiting:
            cancelInvite(host);
            host.playSound(Sound::Select);
            newGame(Mode::Computer);
            break;
        case Mode::Remote:
            if (finished()) {
                leaveRemote(host);
                host.playSound(Sound::Select);
                newGame(Mode::Computer);
            } else {
                setLine(event_, Lang::key("Press End to stop a nearby game."));
                host.playSound(Sound::Wrong);
                markDirty();
            }
            break;
    }
}

void MancalaGame::tapBoard(AppContext& host, int16_t x, int16_t y, uint32_t now) {
    const uint8_t slot = slotAt(x, y);
    if (slot == SLOTS) {
        return;
    }
    if (remote() && humanToMove() && !sowing_ && !lastAcked_) {
        setLine(event_, Lang::key("Wait: %s has not seen your move yet."), 1);
        markDirty();
        return;
    }
    if (!boardLive()) {
        return;
    }
    if (legal(board_, slot)) {
        playOurs(host, slot, now);
    } else if (ownsPit(board_.turn, slot)) {
        setLine(event_, Lang::key("That pit is empty: pick another."));
        host.playSound(Sound::Wrong);
        markDirty();
    } else {
        if (mode_ != Mode::Local) {
            setLine(event_, board_.turn == 0 ? Lang::key("You sow from the bottom row.")
                                             : Lang::key("You sow from the top row."));
        } else {
            setLine(event_,
                    board_.turn == 0 ? Lang::key("%s sow from the bottom row.")
                                     : Lang::key("%s sow from the top row."),
                    board_.turn);
        }
        host.playSound(Sound::Wrong);
        markDirty();
    }
}

void MancalaGame::update(AppContext& host, const TouchPoint& touch) {
    /* The player pressed this console's invitation on the launcher and said
     * Join: take it as a press on this lobby's Accept, wherever the game
     * opened (AppContext::nearbyTakeJoin()). */
    {
        NearbySeat join;
        if (host.nearbyTakeJoin(join)) {
            accept(host, join);
            markFullDirty();
            return;
        }
    }
    const uint32_t now = millis();

    if (!showsBoard()) {
        Ui::clearBoardStops();
        if (touch.justPressed && MODE_RECT.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            pressMode(host);
            return;
        }
        updateLobby(host, touch, now);
        return;
    }

    if (remote()) {
        republish(host);
        if (!sowing_) pollRemote(host, now);
        if (updatePause(host, touch, now)) {
            Ui::setBoardStops(BOARD_RECT, false);
            return;
        }
    }
    if (!remote() || !watch_.paused()) {
        tick(host, now);
    }
    if (!remote()) {
        noticeInvitation(host, now);
    }
    if (confirmUntilMs_ != 0 && static_cast<int32_t>(now - confirmUntilMs_) >= 0) {
        confirmUntilMs_ = 0;
        markDirty();   // "Sure?" goes back to "End"
    }
    /* While the computer or the other console moves, or the seeds are being
     * sown, the pits stay stops and take no press (issue 180). */
    Ui::setBoardStops(BOARD_RECT, Ui::boardNow(boardLive(), showsBoard() && !finished()));

    if (!touch.justPressed) {
        return;
    }
    if (NEW_RECT.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressNew(host, now);
        return;
    }
    if (MODE_RECT.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressMode(host);
        return;
    }
    if (mode_ == Mode::Computer && LEVEL_RECT.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        hard_ = !hard_;
        host.playSound(Sound::Select);
        newGame(Mode::Computer);
        return;
    }
    tapBoard(host, touch.x, touch.y, now);
}
