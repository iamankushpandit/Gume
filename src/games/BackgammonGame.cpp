// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BackgammonGame.h"
#include "engine/Heard.h"
#include "engine/AppRegistry.h"
#include "engine/PeerNames.h"
#include "engine/Entropy.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

/* Turn flow, input and the computer's pacing. Drawing is in BackgammonDraw,
 * the nearby session in BackgammonNet, saving in BackgammonSave; the rules
 * and the computer's choice of moves in BackgammonRules / BackgammonAi. */

namespace {

/* The computer waits before it plays, then shows its checkers moving one at
 * a time, so a young player can follow what it did rather than find the board
 * changed. */
constexpr uint32_t CPU_THINK_MS = 700;
constexpr uint32_t CPU_MOVE_MS = 450;
/* How long "No moves" stays up before the turn passes on its own. */
constexpr uint32_t NOTICE_MS = 1400;

}   // namespace

const char* BackgammonGame::title() const {
    return backgammonAppMetadata().title;
}

void BackgammonGame::begin(AppContext& host) {
    confirmUntilMs_ = 0;
    confirmShown_ = false;
    /* The nearby game this console is in, else the player's own, else the
     * lobby: BackgammonSave.cpp. */
    openGame(host);
    if (messageIn_ != Lang::current()) setPhaseMessage();
    lobbyStale_ = true;
    panelStale_ = true;
    markFullDirty();
}

void BackgammonGame::end(AppContext& host) {
    if (mode_ == Mode::Waiting) {
        /* An invitation stands for as long as somebody is here to see it
         * answered, and no longer: it is taken back with the screen. */
        host.nearbyStop();
        mode_ = Mode::Lobby;
        return;
    }
    saveGame(host);
    /* Leaving the screen does not end a game played across consoles: only End
     * game does. So a nearby game's last move stays on the air while this
     * console is elsewhere -- the other console may not have heard it yet,
     * and taking it off would strand them waiting for a move that had already
     * been made -- and the game itself stays in this instance, finished or
     * not, for begin() to find. A game that is over has only its last word to
     * say, so that is given a minute and then taken down, or this console
     * would look busy for as long as it stayed away. */
    if (mode_ == Mode::Remote) {
        if (phase_ == Phase::Over) {
            host.nearbyStopLater();
        }
        return;
    }
    /* Everything else hands the radio back -- unless our last word in a game
     * already left is still serving its minute (holdLastWord). */
    if (!lastWordStanding()) {
        host.nearbyStop();
    }
}

void BackgammonGame::setMessage(const char* text) {
    snprintf(message_, sizeof(message_), "%s", text);
    messageIn_ = Lang::current();
    panelStale_ = true;
}

bool BackgammonGame::humanTurn() const {
    switch (mode_) {
        case Mode::Local: return true;
        case Mode::Computer: return toMove_ == Bg::WHITE;
        case Mode::Remote: return toMove_ == (ourWhite_ ? Bg::WHITE : Bg::BLACK);
        default: return false;
    }
}

bool BackgammonGame::boardLive() const {
    /* Live exactly when a press on the board would be acted on. After Keep
     * waiting the card is gone and our own turn can still be played -- the
     * moves queue until the other console is back -- so only the card itself
     * stops the board. An invitation not yet answered is never Moving. */
    return phase_ == Phase::Moving && humanTurn() && !watch_.cardShown();
}

bool BackgammonGame::undelivered() const {
    return mode_ == Mode::Remote && phase_ == Phase::Over &&
           winner_ == (ourWhite_ ? Bg::WHITE : Bg::BLACK) && (outboxCount_ > 0 || !lastAcked_);
}

void BackgammonGame::setPhaseMessage() {
    switch (phase_) {
        case Phase::Opening: setMessage(Lang::key("Tap Roll to start")); break;
        case Phase::Roll: setMessage(Lang::key("Tap Roll")); break;
        case Phase::Moving:
            setMessage(selected_ != Bg::NO_POINT ? Lang::key("Pick a point")
                                                 : Lang::key("Pick a checker"));
            break;
        case Phase::DoneReady:
            setMessage(legalCount_ == 0 && turnCount_ == 0 ? Lang::key("No moves: Done")
                                                           : Lang::key("Tap Done"));
            break;
        case Phase::Computer: setMessage(Lang::key("Thinking...")); break;
        case Phase::Remote:
            setMessage(legalCount_ == 0 ? Lang::key("They can't move") : Lang::key("Their turn"));
            break;
        case Phase::Over: {
            /* Whole sentences, one per kind of win, and the person holding
             * the console said as "You": a verb agrees with its subject. */
            static const char* const HOW[4] = {"", Lang::key("%s wins"), Lang::key("%s wins a gammon"),
                                               Lang::key("%s wins a backgammon")};
            static const char* const YOU[4] = {"", Lang::key("You win"), Lang::key("You win a gammon"),
                                               Lang::key("You win a backgammon")};
            const uint8_t how = static_cast<uint8_t>(result_);
            const bool you = mode_ != Mode::Local && winner_ == (mode_ == Mode::Computer || ourWhite_
                                                                     ? Bg::WHITE
                                                                     : Bg::BLACK);
            char line[96];
            if (you) {
                snprintf(line, sizeof(line), "%s", tr(YOU[how]));
            } else {
                snprintf(line, sizeof(line), tr(HOW[how]), sideName(winner_));
            }
            setMessage(line);
            break;
        }
    }
}

const char* BackgammonGame::sideName(uint8_t side) const {
    if (mode_ == Mode::Computer) {
        return side == Bg::WHITE ? tr("You") : tr("CPU");
    }
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) {
        if (side == (ourWhite_ ? Bg::WHITE : Bg::BLACK)) return tr("You");
        return PeerNames::of(opponentName_, opponent_);
    }
    return side == Bg::WHITE ? tr("White") : tr("Black");
}

void BackgammonGame::newGame(Mode mode) {
    mode_ = mode;
    watch_.reset();
    pausePainted_ = false;
    Bg::setup(pos_);
    rolls_ = 0;
    if (mode != Mode::Remote && mode != Mode::Waiting) {
        /* Hardware entropy, as Dice uses. A nearby game sets its own seed from
         * the session so both consoles roll the same dice. */
        seed_ = Entropy::below(0xFFFFFFFFU);
    }
    dice_ = Bg::Dice{};
    rolled_ = Bg::Dice{};
    result_ = Bg::Result::None;
    turnCount_ = 0;
    selected_ = Bg::NO_POINT;
    legalCount_ = 0;
    planned_ = false;
    outboxCount_ = 0;
    ended_ = false;
    toMove_ = Bg::WHITE;
    phase_ = Phase::Opening;
    confirmUntilMs_ = 0;
    setMessage(Lang::key("Tap Roll to start"));
    markFullDirty();
}

void BackgammonGame::refreshLegal() {
    legalCount_ = Bg::legalMoves(pos_, toMove_, dice_, legal_, Bg::MAX_MOVES);
}

void BackgammonGame::doOpening(AppContext& host) {
    uint8_t first = Bg::WHITE;
    Bg::openingRoll(seed_, rolls_, first, dice_);
    rolled_ = dice_;
    toMove_ = first;
    turnCount_ = 0;
    refreshLegal();
    host.playSound(Sound::Select);
    if (humanTurn()) {
        phase_ = Phase::Moving;
        char line[96];
        snprintf(line, sizeof(line), tr("%s first"), sideName(first));
        setMessage(line);
    } else if (mode_ == Mode::Computer) {
        phase_ = Phase::Computer;
        planned_ = false;
        timerMs_ = millis() + CPU_THINK_MS;
        setMessage(Lang::key("CPU first"));
    } else {
        phase_ = Phase::Remote;
        setMessage(Lang::key("They go first"));
    }
    panelStale_ = true;
    markDirty();
    saveGame(host);
}

void BackgammonGame::startTurn(AppContext& host, uint8_t side) {
    toMove_ = side;
    dice_ = Bg::Dice{};
    rolled_ = Bg::Dice{};
    turnCount_ = 0;
    select(Bg::NO_POINT);
    legalCount_ = 0;
    planned_ = false;
    panelStale_ = true;
    if (humanTurn()) {
        phase_ = Phase::Roll;
        setMessage(Lang::key("Tap Roll"));
    } else {
        /* The dice are a function of the seed, so the computer's -- and the
         * other console's -- are known the moment the turn begins. Showing
         * them now is what lets a young player follow the moves that come. */
        Bg::rollDice(seed_, rolls_, dice_);
        rolled_ = dice_;
        refreshLegal();
        timerMs_ = millis() + (legalCount_ == 0 ? NOTICE_MS : CPU_THINK_MS);
        if (mode_ == Mode::Computer) {
            phase_ = Phase::Computer;
            setMessage(legalCount_ == 0 ? Lang::key("CPU: no moves") : Lang::key("Thinking..."));
        } else {
            phase_ = Phase::Remote;
            setMessage(legalCount_ == 0 ? Lang::key("They can't move") : Lang::key("Their turn"));
        }
    }
    markDirty();
    saveGame(host);
}

void BackgammonGame::doRoll(AppContext& host) {
    Bg::rollDice(seed_, rolls_, dice_);
    rolled_ = dice_;
    host.playSound(Sound::Tap);
    refreshLegal();
    if (legalCount_ == 0) {
        phase_ = Phase::DoneReady;
        setMessage(Lang::key("No moves: Done"));
    } else {
        phase_ = Phase::Moving;
        setMessage(Lang::key("Pick a checker"));
    }
    markDirty();
    saveGame(host);
}

void BackgammonGame::select(uint8_t from) {
    if (from == selected_) {
        return;
    }
    /* The old source and its targets lose their marks, the new ones gain
     * them: exactly those places repaint. */
    for (uint8_t pass = 0; pass < 2; ++pass) {
        const uint8_t src = pass == 0 ? selected_ : from;
        if (src == Bg::NO_POINT) continue;
        markPlace(src);
        for (uint8_t i = 0; i < legalCount_; ++i) {
            if (legal_[i].from == src) markPlace(legal_[i].to);
        }
    }
    selected_ = from;
    markDirty();
}

bool BackgammonGame::isTarget(uint8_t place) const {
    if (selected_ == Bg::NO_POINT) return false;
    for (uint8_t i = 0; i < legalCount_; ++i) {
        if (legal_[i].from == selected_ && legal_[i].to == place) return true;
    }
    return false;
}

void BackgammonGame::playMove(AppContext& host, const Bg::Move& m, bool byHuman) {
    select(Bg::NO_POINT);
    if (byHuman && turnCount_ < Bg::MAX_DICE) {
        undoPos_[turnCount_] = pos_;
        undoDice_[turnCount_] = dice_;
        turnMoves_[turnCount_] = m;
        ++turnCount_;
    }
    const bool hit = Bg::apply(pos_, toMove_, m);
    Bg::useDie(dice_, m.die);
    markPlace(m.from);
    markPlace(m.to);
    if (hit) markPlace(Bg::BAR);
    host.playSound(hit ? Sound::Whoosh : m.to == Bg::OFF ? Sound::Coin : Sound::Tap);
    panelStale_ = true;

    if (Bg::won(pos_, toMove_)) {
        finishGame(host);
        return;
    }
    refreshLegal();
    if (byHuman) {
        if (legalCount_ == 0) {
            phase_ = Phase::DoneReady;
            setMessage(Lang::key("Tap Done"));
        } else {
            phase_ = Phase::Moving;
            setMessage(Lang::key("Pick a checker"));
        }
    }
    markDirty();
    saveGame(host);
}

void BackgammonGame::pressDone(AppContext& host) {
    host.playSound(Sound::Select);
    if (mode_ == Mode::Remote) {
        /* Done is when the turn goes on the air: the moves queue here and
         * pollRemote() sends them one per ply, each once the other console
         * has the one before. */
        for (uint8_t i = 0; i < turnCount_ && outboxCount_ < Bg::MAX_DICE; ++i) {
            outbox_[outboxCount_++] = turnMoves_[i];
        }
    }
    startTurn(host, Bg::opponent(toMove_));
}

void BackgammonGame::pressUndo(AppContext& host) {
    if (turnCount_ == 0 || !humanTurn() ||
        (phase_ != Phase::Moving && phase_ != Phase::DoneReady)) {
        host.beepError();
        return;
    }
    select(Bg::NO_POINT);
    --turnCount_;
    const Bg::Move& m = turnMoves_[turnCount_];
    pos_ = undoPos_[turnCount_];
    dice_ = undoDice_[turnCount_];
    markPlace(m.from);
    markPlace(m.to);
    markPlace(Bg::BAR);
    markPlace(Bg::OFF);
    refreshLegal();
    phase_ = Phase::Moving;
    setMessage(Lang::key("Pick a checker"));
    host.playSound(Sound::Tap);
    markDirty();
    saveGame(host);
}

void BackgammonGame::finishGame(AppContext& host) {
    winner_ = toMove_;
    result_ = Bg::result(pos_, winner_);
    phase_ = Phase::Over;
    Heard::finished(mode_ != Mode::Computer ? Heard::What::Finished
                    : humanTurn()           ? Heard::What::Won
                                            : Heard::What::Lost);
    confirmUntilMs_ = 0;   // an End half-pressed is not a New game half-pressed
    if (mode_ == Mode::Remote && humanTurn()) {
        /* The winning moves still have to reach the other console: no Done is
         * needed to finish, so they go to the outbox now. */
        for (uint8_t i = 0; i < turnCount_ && outboxCount_ < Bg::MAX_DICE; ++i) {
            outbox_[outboxCount_++] = turnMoves_[i];
        }
        turnCount_ = 0;
    }
    setPhaseMessage();
    const bool ours = mode_ == Mode::Local || humanTurn();
    if (ours) {
        host.pulseRgb(0, 255, 40, 450);
    }
    host.playSound(ours ? Sound::Victory : Sound::GameOver);
    markDirty();
    saveGame(host);
}

void BackgammonGame::pressAction(AppContext& host, uint32_t now) {
    if (mode_ == Mode::Waiting) {
        /* Taking an invitation back loses nothing, so it is not asked twice. */
        cancelAsk(host, nullptr);
        return;
    }
    if (phase_ == Phase::Over) {
        if (mode_ == Mode::Remote && !closeRemote(host, now)) {
            return;   // the winning moves are still on their way
        }
        /* New game: this one is finished with, wherever it was kept. */
        forgetGame(host);
        host.playSound(Sound::Select);
        enterLobby(host);
        return;
    }
    if (now < confirmUntilMs_) {
        /* End game, pressed and confirmed: the one way a game that is still
         * being played is ended from here. */
        confirmUntilMs_ = 0;
        if (mode_ == Mode::Remote) {
            endRemoteByUs(host);
            return;
        }
        forgetGame(host);
        host.playSound(Sound::Select);
        enterLobby(host);
        return;
    }
    confirmUntilMs_ = now + CONFIRM_MS;
    panelStale_ = true;
    host.playSound(Sound::Tap);
    markDirty();
}

void BackgammonGame::tapBoard(AppContext& host, int16_t x, int16_t y) {
    const uint8_t place = placeAt(x, y);
    if (place == Bg::NO_POINT) {
        return;
    }
    if (selected_ != Bg::NO_POINT && isTarget(place)) {
        Bg::Move m;
        if (Bg::findMove(pos_, toMove_, dice_, selected_, place, m)) {
            playMove(host, m, true);
        }
        return;
    }
    if (place == selected_) {
        select(Bg::NO_POINT);   // tapped again: put it down
        return;
    }
    for (uint8_t i = 0; i < legalCount_; ++i) {
        if (legal_[i].from == place) {
            select(place);
            setMessage(Lang::key("Pick a point"));
            host.playSound(Sound::Tap);
            return;
        }
    }
    host.beepError();   // nothing there that can move
}

void BackgammonGame::updateComputer(AppContext& host, uint32_t now) {
    if (now < timerMs_) {
        return;
    }
    if (!planned_) {
        Bg::choosePlan(pos_, toMove_, dice_, plan_);
        planIndex_ = 0;
        planned_ = true;
        timerMs_ = now + CPU_MOVE_MS;
        return;
    }
    if (planIndex_ < plan_.count) {
        /* Checked, even though the plan came from the same rules: a search cut
         * short by its node limit could in principle plan a weaker sequence,
         * and a move that is not legal must never be played. */
        Bg::Move m;
        const Bg::Move& want = plan_.moves[planIndex_];
        if (!Bg::findMove(pos_, toMove_, dice_, want.from, want.to, m)) {
            if (legalCount_ == 0) {
                planIndex_ = plan_.count;
                return;
            }
            m = legal_[0];
        }
        ++planIndex_;
        playMove(host, m, false);
        timerMs_ = now + CPU_MOVE_MS;
        return;
    }
    if (phase_ == Phase::Computer) {
        startTurn(host, Bg::opponent(toMove_));
    }
}

void BackgammonGame::updateBoard(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (confirmShown_ && now >= confirmUntilMs_) {
        panelStale_ = true;
        markDirty();
    }
    if (phase_ == Phase::Over && confirmUntilMs_ != 0 && now >= confirmUntilMs_) {
        confirmUntilMs_ = 0;   // "Again to leave" was not taken up
        setPhaseMessage();
        markDirty();
    }
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) {
        pollRemote(host, now);
        if (mode_ == Mode::Lobby) {
            return;   // the other console ended it
        }
        /* Are they still there? After the poll, so a move that did arrive is
         * applied first; before any tap, so a press through the card is
         * never a move. */
        if (updatePause(host, touch, now)) {
            return;
        }
    }
    if (phase_ == Phase::Computer) {
        updateComputer(host, now);
    }
    if (!touch.justPressed) {
        return;
    }
    if (actionRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressAction(host, now);
        return;
    }
    if (mode_ == Mode::Waiting) {
        return;   // nothing to play until they answer
    }
    if (rollRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (phase_ == Phase::Opening && mode_ != Mode::Remote) {
            doOpening(host);
        } else if (phase_ == Phase::Roll && humanTurn()) {
            doRoll(host);
        } else if (phase_ == Phase::DoneReady) {
            pressDone(host);
        } else {
            host.beepError();
        }
        return;
    }
    if (undoRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressUndo(host);
        return;
    }
    if (phase_ == Phase::Moving && humanTurn()) {
        tapBoard(host, touch.x, touch.y);
    }
}

void BackgammonGame::update(AppContext& host, const TouchPoint& touch) {
    /* The player pressed this console's invitation on the launcher and said
     * Join: take it as a press on this lobby's Accept, wherever the game
     * opened (AppContext::nearbyTakeJoin()). */
    {
        NearbySeat join;
        if (host.nearbyTakeJoin(join)) {
            host.nearbyStop();
            host.playSound(Sound::Select);
            startRemote(host, join, join.session, join.weMoveFirst, false);
            markFullDirty();
            return;
        }
    }
    takeCanvas(host.display());
    if (mode_ == Mode::Lobby) {
        Ui::clearBoardStops();
        updateLobby(host, touch);
        return;
    }
    updateBoard(host, touch, millis());
    /* The points, the bar and the tray stay drawn on everybody's turn, so the
     * d-pad's selector is told each frame whether they take a press. The
     * panel's buttons are outside the rectangle and are stops throughout. */
    if (mode_ == Mode::Lobby) {
        Ui::clearBoardStops();
    } else {
        /* The other side's turn keeps the points stops, taking no press
         * (issue 180); our own Roll and Opening do not, for the ring to
         * find Roll. */
        const bool waits = (phase_ == Phase::Computer || phase_ == Phase::Remote) &&
                           mode_ != Mode::Waiting && !watch_.cardShown();
        Ui::setBoardStops(stopsRect(), Ui::boardNow(boardLive(), waits));
    }
}
