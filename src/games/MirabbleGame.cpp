// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MirabbleGame.h"
#include "engine/Heard.h"
#include "engine/AppRegistry.h"
#include "engine/PeerNames.h"
#include "engine/Entropy.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

#include <stdio.h>
#include <string.h>

using Lang::tr;

/* Turn flow, input and the computer's pacing. Drawing is in MirabbleDraw,
 * the nearby session in MirabbleNet, saving in MirabbleSave; the rules, the
 * word list and the computer's search in MirabbleRules. */

namespace {

/* The computer waits a moment before it plays, so its turn is something a
 * young player sees happen rather than a board that changed. */
constexpr uint32_t CPU_THINK_MS = 900;
/* Its search runs in slices of the frame, never all at once. */
constexpr uint32_t CPU_SLICE_US = 8000;

/* What is wrong with a play, in the news strip: 106px, so sixteen characters
 * at font 1. Each names the one rule the play breaks. */
const char* faultText(Mb::Fault f) {
    switch (f) {
        case Mb::Fault::NotInLine: return Lang::key("One row or column");
        case Mb::Fault::Gap: return Lang::key("Gap in the word");
        case Mb::Fault::Star: return Lang::key("Cover the star");
        case Mb::Fault::Alone: return Lang::key("Touch a word");
        case Mb::Fault::OneLetter: return Lang::key("Add another tile");
        case Mb::Fault::Taken: return Lang::key("Square is taken");
        case Mb::Fault::NotInRack: return Lang::key("Not your tile");
        default: return "";
    }
}

/* The news line for a word the list does not have: the word itself, so the
 * player knows which -- a crossing word, not only the one they meant. */
void unknownText(const char* word, char* out, size_t size) {
    const size_t len = strlen(word);
    if (len > Mb::MAX_WORD_LEN) {
        snprintf(out, size, "%s?", word);          // longer than the list holds
    } else if (len + 12 <= 17) {
        snprintf(out, size, tr("%s not a word"), word);   // the word is the game's, as typed
    } else {
        snprintf(out, size, "%s?", word);
    }
}

}   // namespace

const char* MirabbleGame::title() const {
    return mirabbleAppMetadata().title;
}

const char* MirabbleGame::levelName(Mb::Level level) {
    switch (level) {
        case Mb::Level::Easy: return tr("Easy");
        case Mb::Level::Hard: return tr("Hard");
        default: return tr("Medium");
    }
}

void MirabbleGame::loadLevel(AppContext& host) {
    uint8_t stored = static_cast<uint8_t>(Mb::Level::Medium);
    host.loadBlob(LEVEL_KEY, &stored, sizeof(stored));
    level_ = stored < Mb::LEVELS ? static_cast<Mb::Level>(stored) : Mb::Level::Medium;
}

void MirabbleGame::begin(AppContext& host) {
    confirmUntilMs_ = 0;
    confirmShown_ = false;
    sureUntilMs_ = 0;
    levelStale_ = false;
    loadLevel(host);
    openGame(host);
    if (messageIn_ != Lang::current()) setPhaseMessage();
    lobbyStale_ = true;
    markFullDirty();
}

void MirabbleGame::end(AppContext& host) {
    if (mode_ == Mode::Waiting) {
        host.nearbyStop();   // an invitation is taken back with the screen
        mode_ = Mode::Lobby;
        return;
    }
    saveGame(host);
    if (mode_ == Mode::Remote) {
        if (phase_ == Phase::Over) host.nearbyStopLater();
        return;
    }
    if (!lastWordStanding()) host.nearbyStop();
}

void MirabbleGame::setMessage(const char* text, uint8_t tone) {
    snprintf(message_, sizeof(message_), "%s", text);
    messageIn_ = Lang::current();
    tone_ = tone;
}

uint8_t MirabbleGame::rackSeat() const {
    switch (mode_) {
        case Mode::Local: return st_.toMove;
        case Mode::Computer: return humanSeat_;
        default: return ourSeat_;
    }
}

bool MirabbleGame::humanTurn() const {
    if (st_.over) return false;
    switch (mode_) {
        case Mode::Local: return true;
        case Mode::Computer: return st_.toMove == humanSeat_;
        case Mode::Remote: return st_.toMove == ourSeat_;
        default: return false;
    }
}

const char* MirabbleGame::seatName(uint8_t seat) const {
    switch (mode_) {
        case Mode::Computer: return seat == humanSeat_ ? tr("You") : tr("CPU");
        case Mode::Remote:
        case Mode::Waiting:
            if (seat == ourSeat_) return tr("You");
            return PeerNames::of(opponentName_, opponent_);
        default: return seat == 0 ? tr("Player 1") : tr("Player 2");
    }
}

bool MirabbleGame::boardLive() const {
    return phase_ == Phase::Play && humanTurn() && mode_ != Mode::Waiting && !watch_.cardShown();
}

bool MirabbleGame::undelivered() const {
    /* The turn that ended it was ours and has not all reached them. */
    return mode_ == Mode::Remote && phase_ == Phase::Over &&
           static_cast<uint8_t>(1 - st_.toMove) == ourSeat_ && (outboxCount_ > 0 || !lastAcked_);
}

bool MirabbleGame::slotPending(uint8_t i) const {
    for (uint8_t k = 0; k < pending_.count; ++k) {
        if (pendingSlot_[k] == i) return true;
    }
    return false;
}

void MirabbleGame::setPhaseMessage() {
    switch (phase_) {
        case Phase::Play:
            if (swapMode_) {
                setMessage(Lang::key("Tap tiles to swap"));
            } else if (mode_ == Mode::Waiting) {
                setMessage(Lang::key("Asking..."));
            } else {
                setMessage(st_.turn == 0 ? Lang::key("Start on the star") : Lang::key("Your turn"));
            }
            break;
        case Phase::Handover: {
            char line[96];
            snprintf(line, sizeof(line), tr("%s's turn"), seatName(st_.toMove));
            setMessage(line);
            break;
        }
        case Phase::Computer: setMessage(Lang::key("Thinking...")); break;
        case Phase::Remote: setMessage(Lang::key("Their turn")); break;
        case Phase::Over: {
            char line[96];
            if (st_.winner == Mb::DRAW) {
                snprintf(line, sizeof(line), "%s", Lang::key("A draw!"));
            } else if (mode_ == Mode::Local) {
                snprintf(line, sizeof(line), tr("%s wins!"), seatName(st_.winner));
            } else {
                snprintf(line, sizeof(line), "%s",
                         st_.winner == rackSeat() ? Lang::key("You win!") : Lang::key("Good game!"));
            }
            setMessage(line, 1);
            break;
        }
    }
}

void MirabbleGame::newGame(Mode mode) {
    mode_ = mode;
    watch_.reset();
    pausePainted_ = false;
    if (mode != Mode::Remote && mode != Mode::Waiting) {
        /* Hardware entropy, as Dice uses. A nearby game deals from the
         * table's seed instead, so both consoles hold the same bag. */
        seed_ = Entropy::below(0xFFFFFFFFU);
        humanSeat_ = static_cast<uint8_t>(Entropy::below(2));
        Mb::deal(st_, seed_);
    }
    pending_ = Mb::Move{};
    selected_ = NO_SLOT;
    swapMode_ = false;
    swapMarks_ = 0;
    preview_ = Mb::Result{};
    lastCount_ = 0;
    searching_ = false;
    outboxCount_ = 0;
    rx_ = Mb::Move{};
    rxSwapCount_ = 0;
    ended_ = false;
    confirmUntilMs_ = 0;
    sureUntilMs_ = 0;
    resultShown_ = false;
    phase_ = Phase::Play;
    markAllCells();
    markFullDirty();
}

void MirabbleGame::startTurn(AppContext& host) {
    pending_ = Mb::Move{};
    selected_ = NO_SLOT;
    swapMode_ = false;
    swapMarks_ = 0;
    preview_ = Mb::Result{};
    sureUntilMs_ = 0;
    if (st_.over) {
        finishGame(host);
        return;
    }
    if (mode_ == Mode::Local) {
        /* Two people, one console: the rack waits, face down, for the next
         * one to say they are holding it. */
        phase_ = Phase::Handover;
    } else if (humanTurn()) {
        phase_ = Phase::Play;
        if (st_.turn > 0) host.playSound(Sound::YourTurn);
    } else if (mode_ == Mode::Computer) {
        phase_ = Phase::Computer;
        searching_ = false;
        timerMs_ = millis() + CPU_THINK_MS;
    } else {
        phase_ = Phase::Remote;
    }
    markDirty();
    saveGame(host);
}

void MirabbleGame::markLast(const Mb::Move& m) {
    for (uint8_t i = 0; i < lastCount_; ++i) markCell(lastCells_[i]);
    lastCount_ = m.count;
    for (uint8_t i = 0; i < m.count; ++i) {
        lastCells_[i] = m.p[i].cell;
        markCell(m.p[i].cell);
    }
}

void MirabbleGame::finishTurn(AppContext& host, const Mb::Move& m, const Turn& turn, bool byUs) {
    /* What was just played, in a line: the main word and its score, or a
     * swap or a pass. Kept on the news line through the next turn. */
    char line[96];   // the news line shows what fits
    const uint8_t mover = static_cast<uint8_t>(1 - st_.toMove);
    const char* who = seatName(mover);
    const bool you = mode_ != Mode::Local && mover == rackSeat();
    uint8_t tone = 0;
    if (m.count == 0) {
        if (turn.swapped == 0) {
            snprintf(line, sizeof(line), tr("%s passed"), who);
        } else {
            snprintf(line, sizeof(line), tr("%s swapped %u"), who, static_cast<unsigned>(turn.swapped));
        }
    } else {
        if (m.count == Mb::RACK) {
            snprintf(line, sizeof(line), "MIRABBLE! +%u", static_cast<unsigned>(turn.score));
            tone = 3;
            host.pulseRgb(255, 200, 40, 600);
            host.playSound(Sound::LevelUp);
        } else {
            if (you) {
                snprintf(line, sizeof(line), "%s +%u", turn.word, static_cast<unsigned>(turn.score));
            } else {
                snprintf(line, sizeof(line), "%s: %s +%u", who, turn.word,
                         static_cast<unsigned>(turn.score));
            }
            tone = 1;
            if (byUs) host.pulseRgb(0, 255, 40, 300);
            host.playSound(Sound::Coin);
        }
        markLast(m);
    }
    for (uint8_t i = 0; i < pending_.count; ++i) markCell(pending_.p[i].cell);
    startTurn(host);
    if (phase_ != Phase::Over) setMessage(line, tone);
}

MirabbleGame::Turn MirabbleGame::describe(const Mb::Move& m) const {
    Turn t;
    const Mb::Result r = Mb::evaluate(st_, m);
    t.score = r.score;
    if (r.wordCount > 0) Mb::wordText(st_, m, r.words[0], t.word);
    return t;
}

void MirabbleGame::finishGame(AppContext& host) {
    phase_ = Phase::Over;
    Heard::finished(mode_ != Mode::Computer || st_.winner == Mb::DRAW ? Heard::What::Finished
                    : st_.winner == rackSeat()                        ? Heard::What::Won
                                                                      : Heard::What::Lost);
    confirmUntilMs_ = 0;
    resultShown_ = false;
    setPhaseMessage();
    const bool ours = mode_ == Mode::Local || st_.winner == rackSeat() || st_.winner == Mb::DRAW;
    if (ours) host.pulseRgb(0, 255, 40, 450);
    host.playSound(ours ? Sound::Victory : Sound::GameOver);
    markDirty();
    saveGame(host);
}

// ---- a person's turn ------------------------------------------------------------------

void MirabbleGame::refreshPreview() {
    sureUntilMs_ = 0;
    if (pending_.count == 0) {
        preview_ = Mb::Result{};
        setPhaseMessage();
        markDirty();
        return;
    }
    preview_ = Mb::evaluate(st_, pending_);
    if (!preview_.ok()) {
        setMessage(faultText(preview_.fault), 2);
    } else {
        char word[Mb::SIZE + 1];
        Mb::wordText(st_, pending_, preview_.words[0], word);
        char line[96];
        if (preview_.unknown != Mb::MAX_WORDS) {
            char odd[Mb::SIZE + 1];
            Mb::wordText(st_, pending_, preview_.words[preview_.unknown], odd);
            unknownText(odd, line, sizeof(line));
            setMessage(line, 2);
        } else {
            snprintf(line, sizeof(line), "%s", word);
            setMessage(line, 1);
        }
    }
    markDirty();
}

void MirabbleGame::tapRack(AppContext& host, uint8_t slot) {
    const uint8_t letter = st_.rack[rackSeat()][slot];
    if (letter == Mb::EMPTY || slotPending(slot)) {
        return;   // a gap on the rack: its tile is on the board, tap it there
    }
    if (swapMode_) {
        swapMarks_ ^= static_cast<uint8_t>(1U << slot);
        host.playSound(Sound::Tap);
        markDirty();
        return;
    }
    selected_ = selected_ == slot ? NO_SLOT : slot;
    host.playSound(Sound::Tap);
    if (selected_ != NO_SLOT && pending_.count == 0) setMessage(Lang::key("Now tap a square"));
    markDirty();
}

void MirabbleGame::tapBoard(AppContext& host, uint8_t cell) {
    /* A tile laid this turn goes back to its place on the rack. */
    for (uint8_t i = 0; i < pending_.count; ++i) {
        if (pending_.p[i].cell != cell) continue;
        for (uint8_t k = i; k + 1 < pending_.count; ++k) {
            pending_.p[k] = pending_.p[k + 1];
            pendingSlot_[k] = pendingSlot_[k + 1];
        }
        --pending_.count;
        markCell(cell);
        host.playSound(Sound::Whoosh);
        refreshPreview();
        return;
    }
    if (st_.board[cell] != Mb::EMPTY) {
        host.beepError();
        return;
    }
    if (selected_ == NO_SLOT) {
        host.beepError();
        setMessage(Lang::key("Pick a tile first"), 2);
        markDirty();
        return;
    }
    pending_.p[pending_.count] = Mb::Place{cell, st_.rack[rackSeat()][selected_]};
    pendingSlot_[pending_.count] = selected_;
    ++pending_.count;
    selected_ = NO_SLOT;
    markCell(cell);
    host.playSound(Sound::Step);
    refreshPreview();
}

void MirabbleGame::recall(AppContext& host) {
    if (swapMode_) {
        swapMode_ = false;
        swapMarks_ = 0;
        host.playSound(Sound::Tap);
        setPhaseMessage();
        markDirty();
        return;
    }
    if (pending_.count == 0) {
        host.beepError();
        return;
    }
    for (uint8_t i = 0; i < pending_.count; ++i) markCell(pending_.p[i].cell);
    pending_ = Mb::Move{};
    selected_ = NO_SLOT;
    host.playSound(Sound::Whoosh);
    refreshPreview();
}

void MirabbleGame::pressSwap(AppContext& host) {
    if (pending_.count > 0 || swapMode_) {
        host.beepError();
        return;
    }
    swapMode_ = true;
    swapMarks_ = 0;
    selected_ = NO_SLOT;
    host.playSound(Sound::Select);
    setPhaseMessage();
    markDirty();
}

void MirabbleGame::pressPlay(AppContext& host, uint32_t now) {
    const uint8_t me = st_.toMove;
    if (swapMode_) {
        uint8_t give[Mb::RACK];
        uint8_t n = 0;
        for (uint8_t i = 0; i < Mb::RACK; ++i) {
            if ((swapMarks_ & (1U << i)) && st_.rack[me][i] != Mb::EMPTY) give[n++] = st_.rack[me][i];
        }
        if (n > 0 && st_.bagCount < Mb::RACK) {
            host.beepError();
            setMessage(Lang::key("Too few in the bag"), 2);
            markDirty();
            return;
        }
        if (!Mb::swap(st_, give, n)) {
            host.beepError();
            return;
        }
        if (mode_ == Mode::Remote) {
            uint16_t plies[Mb::RACK + 1];
            uint8_t k = 0;
            for (uint8_t i = 0; i < n; ++i) plies[k++] = Mb::Net::encode(Mb::Net::Kind::SwapTile, 0, give[i]);
            plies[k++] = Mb::Net::encode(Mb::Net::Kind::SwapDone, 0, n);
            queueTurn(plies, k);
        }
        host.playSound(Sound::Whoosh);
        Turn t;
        t.swapped = n;
        finishTurn(host, Mb::Move{}, t, true);
        return;
    }
    if (pending_.count == 0 || !preview_.ok()) {
        host.beepError();
        return;
    }
    if (preview_.unknown != Mb::MAX_WORDS && now >= sureUntilMs_) {
        /* Not refused: the list is ENABLE, so a word it lacks is almost
         * always a typo, but the other player is the referee, not the
         * console. It asks once, so a slip is not played by accident. */
        sureUntilMs_ = now + CONFIRM_MS;
        host.playSound(Sound::Tap);
        setMessage(Lang::key("Play it anyway?"), 2);
        markDirty();
        return;
    }
    const Mb::Move m = pending_;
    const Turn turn = describe(m);
    if (!Mb::apply(st_, m)) {
        host.beepError();
        return;
    }
    if (mode_ == Mode::Remote) {
        uint16_t plies[Mb::RACK + 1];
        uint8_t k = 0;
        for (uint8_t i = 0; i < m.count; ++i) {
            plies[k++] = Mb::Net::encode(Mb::Net::Kind::Tile, m.p[i].letter, m.p[i].cell);
        }
        plies[k++] = Mb::Net::encode(Mb::Net::Kind::Play, 0, m.count);
        queueTurn(plies, k);
    }
    pending_ = Mb::Move{};   // on the board now, as played tiles
    finishTurn(host, m, turn, true);
}

void MirabbleGame::pressAction(AppContext& host, uint32_t now) {
    if (mode_ == Mode::Waiting) {
        cancelAsk(host, nullptr);
        return;
    }
    if (phase_ == Phase::Over) {
        if (mode_ == Mode::Remote && !closeRemote(host, now)) return;
        forgetGame(host);
        host.playSound(Sound::Select);
        enterLobby(host);
        return;
    }
    if (now < confirmUntilMs_) {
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
    host.playSound(Sound::Tap);
    markDirty();
}

// ---- the computer -------------------------------------------------------------------------

void MirabbleGame::updateComputer(AppContext& host, uint32_t now) {
    if (now < timerMs_) return;
    if (!searching_) {
        Mb::beginSearch(search_, st_, seed_ ^ (static_cast<uint32_t>(st_.turn) * 2654435761U),
                        level_);
        searching_ = true;
    }
    const uint32_t t0 = micros();
    if (!Mb::stepSearch(search_, st_, [&] { return micros() - t0 > CPU_SLICE_US; })) {
        return;   // more next frame
    }
    searching_ = false;
    if (search_.found) {
        const Mb::Move m = search_.best;
        const Turn turn = describe(m);
        if (Mb::apply(st_, m)) {
            finishTurn(host, m, turn, false);
            return;
        }
    }
    /* Nothing it can make: change the whole rack while the bag allows,
     * else pass. */
    uint8_t give[Mb::RACK];
    uint8_t n = 0;
    if (st_.bagCount >= Mb::RACK) {
        for (uint8_t i = 0; i < Mb::RACK; ++i) {
            if (st_.rack[st_.toMove][i] != Mb::EMPTY) give[n++] = st_.rack[st_.toMove][i];
        }
    }
    Mb::swap(st_, give, n);
    Turn t;
    t.swapped = n;
    finishTurn(host, Mb::Move{}, t, false);
}

// ---- input --------------------------------------------------------------------------------

void MirabbleGame::updateBoard(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (confirmShown_ && now >= confirmUntilMs_) markDirty();
    if (sureUntilMs_ != 0 && now >= sureUntilMs_) {
        sureUntilMs_ = 0;
        refreshPreview();
    }
    if (phase_ == Phase::Over && confirmUntilMs_ != 0 && now >= confirmUntilMs_) {
        confirmUntilMs_ = 0;
        setPhaseMessage();
        markDirty();
    }
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) {
        pollRemote(host, now);
        if (mode_ == Mode::Lobby) return;   // the other console ended it
        if (updatePause(host, touch, now)) return;
    }
    if (phase_ == Phase::Computer) updateComputer(host, now);
    if (!touch.justPressed) return;

    if (actionRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressAction(host, now);
        return;
    }
    if (mode_ == Mode::Waiting) return;
    if (phase_ == Phase::Handover) {
        if (rackArea().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::Play;
            host.playSound(Sound::Select);
            setPhaseMessage();
            markDirty();
        }
        return;
    }
    if (!boardLive()) return;
    if (playRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressPlay(host, now);
        return;
    }
    if (recallRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        recall(host);
        return;
    }
    if (swapRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressSwap(host);
        return;
    }
    for (uint8_t i = 0; i < Mb::RACK; ++i) {
        if (slotRect(i).contains(touch.x, touch.y, 0)) {
            tapRack(host, i);
            return;
        }
    }
    if (swapMode_) return;
    const uint8_t cell = cellAt(touch.x, touch.y);
    if (cell != Mb::NO_CELL) tapBoard(host, cell);
}

void MirabbleGame::update(AppContext& host, const TouchPoint& touch) {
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
    if (mode_ == Mode::Lobby) {
        Ui::clearBoardStops();
        updateLobby(host, touch);
        return;
    }
    updateBoard(host, touch, millis());
    if (mode_ == Mode::Lobby) {
        Ui::clearBoardStops();
    } else {
        /* The rack is pressed with the board and is live with it. */
        /* The other side's turn: stops that take no press (issue 180). */
        const bool waits = (phase_ == Phase::Computer || phase_ == Phase::Remote) &&
                           mode_ != Mode::Waiting && !watch_.cardShown();
        /* Between two players on one console the rack is a button, Show
         * tiles, and the only way on: it stands apart from the board's rule,
         * or a remote could never press it. */
        const bool handover = phase_ == Phase::Handover && !st_.over;
        Ui::setBoardStops(boardArea(), Ui::boardNow(boardLive(), waits), handover ? Rect{0, 0, 0, 0} : rackArea());
    }
}
