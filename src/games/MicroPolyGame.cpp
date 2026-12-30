// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MicroPolyGame.h"
#include "engine/Heard.h"
#include "engine/AppRegistry.h"
#include "engine/PeerNames.h"
#include "engine/Entropy.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

#include <time.h>

/* Turn flow, input, the computer's pacing and the hopping token. Drawing is
 * in MicroPolyDraw, the nearby session in MicroPolyNet, saving in
 * MicroPolySave; the rules and the computer's choices in MicroPolyRules. */

namespace {

/* The id is "micropoly", from the game's first name, and stays so: it keys
 * every player's saved game, level and visibility. Players see Vepoly. */

/* The computer waits between choices, and a token walks a square at a time,
 * so a young player can follow what happened rather than find it done. */
constexpr uint32_t CPU_MS = 750;
constexpr uint32_t HOP_MS = 150;
/* Moves from the other console are shown at the computer's pace. */
constexpr uint32_t REMOTE_MS = 450;

const char* const COLOUR_NAMES[Mp::MAX_PLAYERS] = {Lang::key("Red"), Lang::key("Blue"),
                                                   Lang::key("Green"), Lang::key("Gold")};

}   // namespace

const char* MicroPolyGame::title() const {
    return microPolyAppMetadata().title;
}

/* The clock's offset from UTC with any summer hour taken off: the time zone
 * the streets are named for (Mp::namesForOffset()). Read from the C
 * library, which the boards and the Linux and Android builds all set from
 * their own time zone; an unset clock reads 0, and keeps Vepoly's names. */
static int16_t standardOffsetMinutes() {
    const time_t now = time(nullptr);
    if (now < 1600000000) return 0;   // never set
    struct tm local;
    struct tm utc;
    localtime_r(&now, &local);
    gmtime_r(&now, &utc);
    int minutes = (local.tm_hour - utc.tm_hour) * 60 + (local.tm_min - utc.tm_min);
    const int dayShift = local.tm_yday - utc.tm_yday;
    if (dayShift == 1 || dayShift < -1) minutes += 24 * 60;
    if (dayShift == -1 || dayShift > 1) minutes -= 24 * 60;
    if (local.tm_isdst > 0) minutes -= 60;
    return static_cast<int16_t>(minutes);
}

void MicroPolyGame::begin(AppContext& host) {
    Mp::useNames(Mp::namesForOffset(standardOffsetMinutes()));
    dealOpen_ = false;
    loadTemper(host);
    confirmUntilMs_ = 0;
    confirmShown_ = false;
    openGame(host);   // the nearby game, else the player's own, else the lobby
    lobbyStale_ = true;
    markFullDirty();
}

void MicroPolyGame::end(AppContext& host) {
    if (dealOpen_) {
        dealOpen_ = false;   // a haggle does not outlive the screen
        focus_ = Mp::NO_SQUARE;
    }
    if (mode_ == Mode::Waiting) {
        /* An invitation stands while somebody is here to see it answered. */
        host.nearbyStop();
        mode_ = Mode::Lobby;
        return;
    }
    /* A hop in flight is only the picture catching up: the rules already
     * have the move, and it is saved. */
    if (hopping_) finishHop(host);
    saveGame(host);
    if (mode_ == Mode::Remote) {
        /* Leaving the screen never ends a game across consoles: our last
         * choice stays on the air for the other console to hear. */
        if (state_.phase == Mp::Phase::Over) host.nearbyStopLater();
        return;
    }
    if (!lastWordStanding()) host.nearbyStop();
}

// ---- who is who ------------------------------------------------------------------

bool MicroPolyGame::isComputer(uint8_t seat) const {
    return mode_ == Mode::Local && seat < Mp::MAX_PLAYERS &&
           seatKindOf_[seat] == static_cast<uint8_t>(SeatKind::Computer);
}

bool MicroPolyGame::humanHere(uint8_t seat) const {
    if (mode_ == Mode::Remote) return seat == mySeat_;
    if (mode_ == Mode::Local) return !isComputer(seat);
    return false;
}

bool MicroPolyGame::ourMove() const {
    return (mode_ == Mode::Local || mode_ == Mode::Remote) && !hopping_ &&
           state_.phase != Mp::Phase::Over && humanHere(state_.turn) && !watch_.cardShown();
}

const char* MicroPolyGame::seatName(uint8_t seat) const {
    if (seat >= Mp::MAX_PLAYERS) return "";   // nobody: an event with no player
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) {
        if (seat == mySeat_) return Lang::key("You");
        return PeerNames::of(opponentName_, opponent_);
    }
    return COLOUR_NAMES[colour_[seat] % Mp::MAX_PLAYERS];
}

bool MicroPolyGame::isYou(uint8_t seat) const {
    return (mode_ == Mode::Remote || mode_ == Mode::Waiting) && seat == mySeat_;
}

/* The other console's own name is the one seat name never translated. */
static bool namesAConsole(bool remote, bool you) { return remote && !you; }

const char* MicroPolyGame::seatLabel(uint8_t seat) const {
    const bool remote = mode_ == Mode::Remote || mode_ == Mode::Waiting;
    return namesAConsole(remote, isYou(seat)) ? seatName(seat) : Lang::tr(seatName(seat));
}

MpSaid& MicroPolyGame::withSeat(MpSaid& said, uint8_t seat) const {
    const bool remote = mode_ == Mode::Remote || mode_ == Mode::Waiting;
    return namesAConsole(remote, isYou(seat)) ? said.name(seatName(seat)) : said.word(seatName(seat));
}

void MicroPolyGame::setMessage(const char* english) {
    message_.set(english);
    newsStale_ = true;
}

MpSaid& MicroPolyGame::sayNews(const char* englishFormat) {
    newsStale_ = true;
    return message_.set(englishFormat);
}

/* Every sentence about "You" is its own: a language agrees its verb with
 * the person, which "%s %s" with "are" or "is" put in could not say. */
void MicroPolyGame::setPhaseMessage() {
    const uint8_t p = state_.turn;
    const bool you = isYou(p);
    switch (state_.phase) {
        case Mp::Phase::Over:
            if (isYou(state_.winner)) {
                setMessage(Lang::key("You win!"));
            } else {
                withSeat(sayNews(Lang::key("%s wins!")), state_.winner);
            }
            break;
        case Mp::Phase::Buy: {
            const Mp::Square& sq = Mp::square(state_.pos[p]);
            if (state_.cash[p] < sq.price && humanHere(p)) {
                /* Offered because the bank would lend enough: say how. */
                sayNews(Lang::key("%s costs $%s: $%s short. Tap your street, then Loan."))
                    .word(sq.shortName)
                    .number(sq.price)
                    .number(static_cast<long>(sq.price - state_.cash[p]));
            } else {
                sayNews(Lang::key("Buy %s for $%s?")).word(sq.name).number(sq.price);
            }
            break;
        }
        case Mp::Phase::After:
            if (state_.again) {
                if (you) {
                    setMessage(Lang::key("Doubles! You roll again."));
                } else {
                    withSeat(sayNews(Lang::key("Doubles! %s rolls again.")), p);
                }
            } else if (humanHere(p)) {
                setMessage(Lang::key("Tap a street to see it, or End turn."));
            } else {
                withSeat(sayNews(Lang::key("%s is thinking...")), p);
            }
            break;
        default:
            if (state_.jail[p] > 0) {
                if (you) {
                    sayNews(Lang::key("You are in Jail: roll doubles or pay $%s.")).number(Mp::FINE);
                } else {
                    withSeat(sayNews(Lang::key("%s is in Jail: roll doubles or pay $%s.")), p)
                        .number(Mp::FINE);
                }
            } else if (mode_ == Mode::Remote && p != mySeat_) {
                withSeat(sayNews(Lang::key("Waiting for %s...")), p);
            } else if (you) {
                setMessage(Lang::key("You: tap Roll!"));
            } else {
                withSeat(sayNews(Lang::key("%s: tap Roll!")), p);
            }
            break;
    }
}

void MicroPolyGame::focus(uint8_t square) {
    if (focus_ == square) return;
    if (focus_ != Mp::NO_SQUARE) markSquare(focus_);
    focus_ = square;
    if (focus_ != Mp::NO_SQUARE) markSquare(focus_);
    middleStale_ = true;
    markDirty();
}

// ---- starting --------------------------------------------------------------------

void MicroPolyGame::startLocal(AppContext& host) {
    uint8_t n = 0;
    for (uint8_t c = 0; c < Mp::MAX_PLAYERS; ++c) {
        if (kind_[c] == SeatKind::Empty) continue;
        colour_[n] = c;
        seatKindOf_[n] = static_cast<uint8_t>(kind_[c]);
        ++n;
    }
    mode_ = Mode::Local;
    seed_ = Entropy::below(0xFFFFFFFFU);
    Mp::reset(state_, n, static_cast<uint8_t>(Mp::mix(seed_) % n), shortGame_ ? Mp::SHORT_ROUNDS : 0);
    view_ = state_;
    hopping_ = false;
    focus_ = Mp::NO_SQUARE;
    card_ = -1;
    confirmUntilMs_ = 0;
    timerMs_ = millis() + CPU_MS;
    setPhaseMessage();
    host.playSound(Sound::Select);
    saveGame(host);
    markFullDirty();
}

// ---- choices -------------------------------------------------------------------------

bool MicroPolyGame::choose(AppContext& host, Mp::Act act, uint8_t square, bool here) {
    const Mp::State before = state_;
    Mp::Event ev;
    if (!Mp::apply(state_, seed_, act, square, ev)) {
        if (here && humanHere(before.turn)) host.beepError();
        return false;
    }
    if (mode_ == Mode::Remote && here) {
        if (outboxCount_ < OUTBOX) {
            outAct_[outboxCount_] = static_cast<uint8_t>(act);
            outSq_[outboxCount_] = square;
            ++outboxCount_;
        }
        lastByUs_ = true;
    } else if (mode_ == Mode::Remote) {
        lastByUs_ = false;
    }
    confirmUntilMs_ = 0;
    show(host, ev, before);
    saveGame(host);
    return true;
}

void MicroPolyGame::show(AppContext& host, const Mp::Event& ev, const Mp::State& before) {
    if (ev.steps > 0) {
        /* The token walks from where it was; everything else the move did
         * (rent, a card, a trip to Jail) appears when it arrives. */
        view_ = before;
        view_.dice[0] = ev.dice[0];
        view_.dice[1] = ev.dice[1];
        hopPlayer_ = ev.player;
        hopLeft_ = ev.steps;
        hopping_ = true;
        hopAtMs_ = millis() + HOP_MS;
        pending_ = ev;
        focus(Mp::NO_SQUARE);
        if (card_ >= 0) {
            card_ = -1;
            middleStale_ = true;
        }
        diceStale_ = true;
        host.playSound(Sound::Tap);
        withSeat(sayNews(Lang::key("%s rolled %s + %s")), ev.player).number(ev.dice[0]).number(ev.dice[1]);
        markDirty();
        return;
    }
    pending_ = ev;
    finishHop(host);
}

void MicroPolyGame::stepHop(AppContext& host, uint32_t now) {
    if (!hopping_ || now < hopAtMs_) return;
    const uint8_t p = hopPlayer_;
    markSquare(view_.pos[p]);
    view_.pos[p] = static_cast<uint8_t>((view_.pos[p] + 1) % Mp::SQUARES);
    markSquare(view_.pos[p]);
    host.playSound(Sound::Step);
    if (--hopLeft_ == 0) {
        finishHop(host);
        return;
    }
    hopAtMs_ = now + HOP_MS;
    markDirty();
}

/* The move has arrived: the picture becomes the rules state, and the news
 * says what happened -- the one most worth knowing first. */
void MicroPolyGame::finishHop(AppContext& host) {
    hopping_ = false;
    const Mp::Event ev = pending_;
    pending_ = Mp::Event{};
    markChanges(view_, state_);
    view_ = state_;
    timerMs_ = millis() + (mode_ == Mode::Remote ? REMOTE_MS : CPU_MS);

    /* What happened, as English and its pieces: see MpSaid. */
    MpSaid line;
    const uint8_t who = ev.player;
    const bool you = who != Mp::NOBODY && isYou(who);
    if (ev.card >= 0) {
        card_ = ev.card;
        focus(Mp::NO_SQUARE);
        middleStale_ = true;
        host.playSound(Sound::Reveal);
    } else if (ev.landed != Mp::NO_SQUARE && !ev.jailed &&
               Mp::square(ev.landed).kind == Mp::Kind::Street) {
        card_ = -1;
        focus(ev.landed);
    }

    if (ev.over) {
        const bool ours = mode_ == Mode::Local ? !isComputer(state_.winner) : state_.winner == mySeat_;
        uint8_t people = 0;
        for (uint8_t s = 0; s < state_.players; ++s) people = static_cast<uint8_t>(people + (isComputer(s) ? 0 : 1));
        Heard::finished(mode_ != Mode::Local || people != 1 ? Heard::What::Finished
                        : ours                              ? Heard::What::Won
                                                            : Heard::What::Lost);
        if (isYou(state_.winner)) {
            line.set(Lang::key("You win the game!"));
        } else {
            withSeat(line.set(Lang::key("%s wins the game!")), state_.winner);
        }
        if (ours) host.pulseRgb(0, 255, 40, 450);
        host.playSound(ours ? Sound::Victory : Sound::GameOver);
        card_ = -1;
        focus(Mp::NO_SQUARE);
        middleStale_ = true;
    } else if (ev.outPlayer != Mp::NOBODY) {
        /* Why, in the three lines the news has: what was owed, to whom, and
         * how short the player still was after the bank had sold every house
         * and lent on every street. */
        const bool youOut = isYou(ev.outPlayer);
        if (ev.outOwedTo != Mp::NOBODY) {
            if (youOut) {
                line.set(Lang::key("You are out: owed %s $%s, $%s short after loans."));
            } else {
                withSeat(line.set(Lang::key("%s is out: owed %s $%s, $%s short after loans.")),
                         ev.outPlayer);
            }
            withSeat(line, ev.outOwedTo).number(static_cast<long>(ev.outOwed)).number(
                static_cast<long>(ev.outShort));
        } else {
            if (youOut) {
                line.set(Lang::key("You are out: owed the bank $%s, $%s short after loans."));
            } else {
                withSeat(line.set(Lang::key("%s is out: owed the bank $%s, $%s short after loans.")),
                         ev.outPlayer);
            }
            line.number(static_cast<long>(ev.outOwed)).number(static_cast<long>(ev.outShort));
        }
        /* And the whole of it on a card in the middle, which stays until the
         * next roll or a tap: what they had, what they owed, how short. */
        card_ = static_cast<int8_t>(OUT_CARD + ev.outPlayer);
        outOwed_ = ev.outOwed;
        outOwedTo_ = ev.outOwedTo;
        outShort_ = ev.outShort;
        focus(Mp::NO_SQUARE);
        middleStale_ = true;
        host.playSound(Sound::GameOver);
    } else if (ev.jailed) {
        if (you) {
            line.set(Lang::key("You go off to Jail!"));
        } else {
            withSeat(line.set(Lang::key("%s goes off to Jail!")), who);
        }
        host.playSound(Sound::Wrong);
    } else if (ev.bought) {
        withSeat(line.set(Lang::key("%s bought %s!")), who).word(Mp::square(ev.landed).name);
        host.playSound(Sound::Coin);
        host.pulseRgb(0, 200, 255, 250);
    } else if (ev.mortgaged) {
        withSeat(line.set(Lang::key("%s borrowed $%s on %s.")), who)
            .number(static_cast<long>(ev.got))
            .word(Mp::square(ev.landed).shortName);
        host.playSound(Sound::Coin);
    } else if (ev.unmortgaged) {
        withSeat(line.set(Lang::key("%s repaid the loan on %s.")), who)
            .word(Mp::square(ev.landed).shortName);
        host.playSound(Sound::Pop);
    } else if (ev.built) {
        withSeat(line.set(Lang::key("%s built on %s.")), who).word(Mp::square(ev.landed).name);
        host.playSound(Sound::Pop);
    } else if (ev.paidTo != Mp::NOBODY && ev.paid > 0) {
        if (ev.raised > 0 && ev.raisedFor == ev.player) {
            /* The rent took a loan or a house to pay: say so, so a street
             * turning grey is not a mystery. */
            withSeat(withSeat(line.set(Lang::key("%s paid $%s rent to %s; the bank raised $%s.")), who)
                         .number(static_cast<long>(ev.paid)),
                     ev.paidTo)
                .number(static_cast<long>(ev.raised));
        } else {
            withSeat(withSeat(line.set(Lang::key("%s paid $%s rent to %s.")), who)
                         .number(static_cast<long>(ev.paid)),
                     ev.paidTo);
        }
        host.playSound(Sound::Whoosh);
    } else if (ev.got > 0 && ev.landed == Mp::REST) {
        withSeat(line.set(Lang::key("%s collected the $%s pot!")), who).number(static_cast<long>(ev.got));
        host.playSound(Sound::HighScore);
    } else if (ev.freed && ev.steps == 0) {
        if (you) {
            line.set(Lang::key("You paid $%s and are free.")).number(Mp::FINE);
        } else {
            withSeat(line.set(Lang::key("%s paid $%s and is free.")), who).number(Mp::FINE);
        }
        host.playSound(Sound::Coin);
    } else if (ev.paid > 0 && ev.landed != Mp::NO_SQUARE &&
               Mp::square(ev.landed).kind == Mp::Kind::Toll) {
        withSeat(line.set(Lang::key("%s paid the $%s toll.")), who).number(static_cast<long>(ev.paid));
        host.playSound(Sound::Whoosh);
    } else if (ev.passedStart) {
        withSeat(line.set(Lang::key("%s passed Start: +$%s")), who)
            .number(static_cast<long>(Mp::PASS_START));
        host.playSound(Sound::Coin);
    } else if (ev.dice[0] != 0 && ev.steps == 0 && ev.player != Mp::NOBODY && state_.jail[ev.player] > 0) {
        /* A roll for doubles in Jail that missed: the dice say why nothing moved. */
        withSeat(line.set(Lang::key("%s rolled %s + %s: no doubles, still in Jail.")), who)
            .number(ev.dice[0])
            .number(ev.dice[1]);
        host.playSound(Sound::Wrong);
        diceStale_ = true;
    }

    if (line.empty() || (!ev.over && ev.outPlayer == Mp::NOBODY && state_.phase == Mp::Phase::Buy)) {
        setPhaseMessage();
    } else {
        /* Measured in English, as it always was: a short line has room. */
        char english[96];
        line.compose(english, sizeof(english));
        line.again = !ev.over && state_.again && strlen(english) < 40;
        message_ = line;
        newsStale_ = true;
    }
    if (ev.sold) {
        playersStale_ = true;
    }
    /* Play has come round to a person on this console. */
    const bool outShown = card_ >= OUT_CARD;
    if (!ev.over && state_.turn != ev.player && humanHere(state_.turn)) {
        host.playSound(Sound::YourTurn);
        if (!outShown) card_ = -1;
        focus(Mp::NO_SQUARE);
        middleStale_ = true;
        setPhaseMessage();
    } else if (!ev.over && state_.turn != ev.player) {
        if (!outShown) card_ = -1;
        focus(Mp::NO_SQUARE);
        middleStale_ = true;
    }
    playersStale_ = true;
    diceStale_ = true;
    markDirty();
}

void MicroPolyGame::markChanges(const Mp::State& was, const Mp::State& next) {
    for (uint8_t q = 0; q < Mp::SQUARES; ++q) {
        if (was.owner[q] != next.owner[q] || was.level[q] != next.level[q] ||
            Mp::isMortgaged(was, q) != Mp::isMortgaged(next, q)) {
            markSquare(q);
        }
    }
    for (uint8_t p = 0; p < Mp::MAX_PLAYERS; ++p) {
        if (was.pos[p] != next.pos[p] || ((was.alive ^ next.alive) & (1U << p))) {
            markSquare(was.pos[p]);
            markSquare(next.pos[p]);
        }
    }
    if (was.pot != next.pot || was.turn != next.turn || was.round != next.round ||
        was.phase != next.phase) {
        middleStale_ = true;
    }
}

// ---- the computer -----------------------------------------------------------------------

void MicroPolyGame::updateComputer(AppContext& host, uint32_t now) {
    if (mode_ != Mode::Local || hopping_ || state_.phase == Mp::Phase::Over ||
        !isComputer(state_.turn) || now < timerMs_) {
        return;
    }
    uint8_t sq = Mp::NO_SQUARE;
    const Mp::Act act = Mp::botChoose(state_, seed_, sq);
    if (act == Mp::Act::None || !choose(host, act, sq, true)) {
        /* Never stuck: the rules always leave a legal way on. */
        if (!choose(host, Mp::Act::End, Mp::NO_SQUARE, true)) {
            choose(host, Mp::Act::Roll, Mp::NO_SQUARE, true);
        }
    }
    timerMs_ = now + CPU_MS;
}

// ---- presses ---------------------------------------------------------------------------

void MicroPolyGame::pressPrimary(AppContext& host) {
    if (!ourMove()) {
        host.beepError();
        return;
    }
    switch (state_.phase) {
        case Mp::Phase::Roll: choose(host, Mp::Act::Roll, Mp::NO_SQUARE, true); break;
        case Mp::Phase::Buy: choose(host, Mp::Act::Buy, Mp::NO_SQUARE, true); break;
        case Mp::Phase::After:
            choose(host, state_.again ? Mp::Act::Roll : Mp::Act::End, Mp::NO_SQUARE, true);
            break;
        default: host.beepError(); break;
    }
}

void MicroPolyGame::pressSecondary(AppContext& host) {
    if (!ourMove()) {
        host.beepError();
        return;
    }
    if (state_.phase == Mp::Phase::Buy) {
        choose(host, Mp::Act::Pass, Mp::NO_SQUARE, true);
        return;
    }
    if (focus_ != Mp::NO_SQUARE && Mp::canBuild(state_, focus_)) {
        choose(host, Mp::Act::Build, focus_, true);
        return;
    }
    if (canDeal(focus_)) {
        openDeal(host, focus_);
        return;
    }
    if (state_.phase == Mp::Phase::Roll && Mp::legal(state_, Mp::Act::PayFine)) {
        choose(host, Mp::Act::PayFine, Mp::NO_SQUARE, true);
        return;
    }
    host.beepError();
}

/* Borrow on the street in the middle, or repay its loan: the bank, on a
 * game on this console only -- neither goes on the air. */
void MicroPolyGame::pressBank(AppContext& host) {
    if (!ourMove() || mode_ != Mode::Local || focus_ == Mp::NO_SQUARE) {
        host.beepError();
        return;
    }
    if (Mp::canMortgage(state_, focus_)) {
        choose(host, Mp::Act::Mortgage, focus_, true);
    } else if (Mp::canUnmortgage(state_, focus_)) {
        choose(host, Mp::Act::Unmortgage, focus_, true);
    } else {
        host.beepError();
    }
}

void MicroPolyGame::pressAction(AppContext& host, uint32_t now) {
    if (mode_ == Mode::Waiting) {
        cancelAsk(host, nullptr);
        return;
    }
    if (state_.phase == Mp::Phase::Over) {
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

void MicroPolyGame::tapSquare(AppContext& host, uint8_t square) {
    host.playSound(Sound::Tap);
    if (focus_ == square) {
        focus(Mp::NO_SQUARE);   // tapped again: put the card away
        return;
    }
    if (card_ >= 0) card_ = -1;
    focus(square);
    /* The player's own street: what the bank would lend on it, or what its
     * loan costs to repay -- the buttons have room for a word, not a sum. */
    if (mode_ == Mode::Local && ourMove() && state_.owner[square] == state_.turn) {
        const Mp::Square& sq = Mp::square(square);
        if (Mp::isMortgaged(state_, square)) {
            sayNews(Lang::key("%s has a loan. Repay $%s."))
                .word(sq.shortName)
                .number(static_cast<long>(Mp::liftCost(square)));
        } else if (Mp::canMortgage(state_, square)) {
            sayNews(Lang::key("Loan on %s: get $%s, repay $%s."))
                .word(sq.shortName)
                .number(static_cast<long>(Mp::mortgageValue(square)))
                .number(static_cast<long>(Mp::liftCost(square)));
        }
    }
}

void MicroPolyGame::updatePlay(AppContext& host, const TouchPoint& touch, uint32_t now) {
    if (confirmShown_ && now >= confirmUntilMs_) markDirty();
    if (mode_ == Mode::Remote && state_.phase == Mp::Phase::Over && confirmUntilMs_ != 0 &&
        now >= confirmUntilMs_) {
        confirmUntilMs_ = 0;   // "Again to leave" was not taken up
        setPhaseMessage();
        markDirty();
    }
    if (mode_ == Mode::Remote || mode_ == Mode::Waiting) {
        pollRemote(host, now);
        if (mode_ == Mode::Lobby) return;   // the other console ended it
        if (updatePause(host, touch, now)) return;
    }
    stepHop(host, now);
    updateComputer(host, now);
    if (!touch.justPressed) return;

    if (actionRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressAction(host, now);
        return;
    }
    if (mode_ == Mode::Waiting) return;
    if (primaryRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        pressPrimary(host);
        return;
    }
    if (secondaryRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (buttons().split && touch.x >= bankRect().x) {
            pressBank(host);
        } else {
            pressSecondary(host);
        }
        return;
    }
    const uint8_t sq = squareAt(touch.x, touch.y);
    if (sq != Mp::NO_SQUARE) {
        if (hopping_) return;   // the hop owns the board until it lands
        tapSquare(host, sq);
        return;
    }
    if (middleRect().contains(touch.x, touch.y) && (focus_ != Mp::NO_SQUARE || card_ >= 0)) {
        /* A tap on the card puts it away. */
        card_ = -1;
        focus(Mp::NO_SQUARE);
        middleStale_ = true;
    }
}

void MicroPolyGame::update(AppContext& host, const TouchPoint& touch) {
    if (dealOpen_) {
        Ui::clearBoardStops();
        if (mode_ != Mode::Local || !ourMove()) {
            closeDeal();
            return;
        }
        updateDeal(host, touch);
        if (dealParts_ != 0) markDirty();   // a part of the sheet changed
        return;
    }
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
    updatePlay(host, touch, millis());
    if (mode_ == Mode::Lobby) {
        Ui::clearBoardStops();
    } else {
        /* Any square can be tapped to read its card, on anybody's turn. A
         * hop keeps the squares stops that take no press, so the ring stays
         * where the player left it (issue 180). */
        const bool open = !watch_.cardShown() && mode_ != Mode::Waiting;
        Ui::setBoardStops(boardRect(), Ui::boardNow(open && !hopping_, open && hopping_));
    }
}
