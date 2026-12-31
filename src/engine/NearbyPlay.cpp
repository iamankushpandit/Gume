// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "NearbyPlay.h"
#include "NearbyPlayState.h"

#include <string.h>

#include "engine/AppRegistry.h"
#include "engine/NearbyArrivals.h"
#include "engine/NearbyNews.h"
#include "engine/PeerNames.h"
#include "hal/BleBeacon.h"
#include "hal/Board.h"
#include "hal/HearNearby.h"
#include "ui/Lang.h"
#if GUME_CARD_GAMES
#include "wasm/WasmShelf.h"
#endif

namespace NearbyPlay {

/* The state the session half in NearbySession.cpp shares with this file.
 * Declared in NearbyPlayState.h; see there for why it is not static. */
namespace detail {
bool enabled_ = false;

/* Which playable app is open, as an index into the playable registry. This is
 * the only thing about the current session that reaches the radio, and it is
 * an index into a table both devices compile from the same source -- which is
 * why the payload carries a layout version that peers must match. */
uint8_t activeGameIndex_ = BleBeacon::GAME_NONE;

Known known_[BleScan::MAX_SIGHTINGS];
uint8_t knownCount_ = 0;
}   // namespace detail

using namespace detail;

/* Defined further down, beside dismissAlert(), because the two are one
 * contract: the mute switch this flips is the one that restores. Declared here
 * because evaluatePoke(), below in the anonymous namespace, calls it. */
void beginAlert(Board& board);

namespace {

/* The owner's own label for a console, falling back to the tag it advertises.
 *
 * Every notification and every seat goes through here so that naming a peer
 * changes what the whole device calls it rather than what one screen does. It
 * reads local NVS -- Board mirrors peer names in RAM, so this is a comparison
 * and not a flash lookup -- and it travels one way only: towards the screen.
 * Nothing here can put a label on the air. */
const char* displayName(Board& board, const char* deviceId) {
    return PeerNames::of(board.peerName(deviceId), deviceId);
}

/* Who has been heard and when, and what has been told of it: what decides
 * whether a console is an arrival and when its games and scores are told. */
NearbyNews::Ledger news_;

uint32_t lastScanGeneration_ = 0;
uint32_t peerGeneration_ = 0;

char events_[MAX_EVENTS][BANNER_MAX];
/* Who a queued "wants to play" is from, beside its text; empty for every
 * other notice. An invitation can be answered, or taken back, while its
 * notice is still waiting its turn behind another, and a notice saying
 * somebody wants a game the player has already started with them is wrong
 * by the time it shows. So it is asked again when it reaches the front. */
char eventInviter_[MAX_EVENTS][5];
char bannerInviter_[5] = {0};   // the same, for the notice on screen
/* Beside each queued notice, the first console an arrivals notice names --
 * empty for every other notice. A press on that notice opens Nearby on it. */
char eventArrival_[MAX_EVENTS][5];
char bannerArrival_[5] = {0};   // the same, for the notice on screen

/* ARRIVALS ARE GATHERED, then announced once. The first console heard starts
 * a window of NearbyArrivals::GATHER_MS; every console heard inside it joins,
 * and when it closes one notice names them all. A console that left again
 * before then is not named. What each was playing when it arrived is kept,
 * so a lone arrival still says it. */
struct Arrival {
    char deviceId[5];
    uint8_t game;
    bool shares;
};
Arrival arrivals_[BleScan::MAX_SIGHTINGS];
uint8_t arrivalCount_ = 0;
uint32_t arrivalsSinceMs_ = 0;

/* The console a press on an arrivals notice asked Nearby to open on, until
 * Nearby takes it. */
char focus_[5] = {0};
uint8_t eventHead_ = 0;
uint8_t eventCount_ = 0;

char banner_[BANNER_MAX] = {0};
bool bannerActive_ = false;
uint32_t bannerAtMs_ = 0;
uint32_t bannerGeneration_ = 0;
/* After a banner was pressed away: how long the next one waits its turn. */
constexpr uint32_t BANNER_HOLD_MS = 2500;
bool bannerHeld_ = false;
uint32_t bannerHeldAtMs_ = 0;

/* The find alert. `alertWasMuted_` is the whole of the mute contract: the
 * switch is genuinely flipped when an alert starts, and put back by
 * dismissAlert(), which is the one place an alert can end. Nothing reaches
 * past Board::playSound()'s mute gate -- a muted console really is silent, and
 * this console is briefly not muted. */
bool alertActive_ = false;
bool alertWasMuted_ = false;
uint32_t alertUntilMs_ = 0;
uint32_t alertNextRingMs_ = 0;
uint32_t alertGeneration_ = 0;

const AppDefinition* playableAt(uint8_t index) {
    if (index >= playableAppCount()) {
        return nullptr;
    }
    return &playableAppAt(index);
}

/** Title of a peer's game in this console's language, or nullptr when the index is not one we know. */
const char* gameTitle(uint8_t index) {
    const AppDefinition* app = playableAt(index);
    return app != nullptr ? Lang::tr(app->title()) : nullptr;
}

const AppScoreInfo* gameScore(uint8_t index) {
    const AppDefinition* app = playableAt(index);
    return app != nullptr ? app->score() : nullptr;
}

bool better(uint32_t candidate, uint32_t incumbent, bool lowerIsBetter) {
    return lowerIsBetter ? candidate < incumbent : candidate > incumbent;
}

void pushEvent(const char* text, const char* inviter = nullptr,
               const char* arrival = nullptr) {
    if (eventCount_ == MAX_EVENTS) {
        /* A burst is more interesting at its newest end: drop the oldest
         * rather than refusing the arrival. */
        eventHead_ = static_cast<uint8_t>((eventHead_ + 1) % MAX_EVENTS);
        --eventCount_;
    }
    const uint8_t slot = static_cast<uint8_t>((eventHead_ + eventCount_) % MAX_EVENTS);
    snprintf(events_[slot], BANNER_MAX, "%s", text);
    snprintf(eventInviter_[slot], sizeof(eventInviter_[slot]), "%s",
             inviter != nullptr ? inviter : "");
    snprintf(eventArrival_[slot], sizeof(eventArrival_[slot]), "%s",
             arrival != nullptr ? arrival : "");
    ++eventCount_;
}

Known* findKnown(const char* deviceId) {
    for (uint8_t i = 0; i < knownCount_; ++i) {
        if (strncmp(known_[i].deviceId, deviceId, sizeof(known_[i].deviceId)) == 0) {
            return &known_[i];
        }
    }
    return nullptr;
}

Arrival* pendingArrival(const char* deviceId) {
    for (uint8_t i = 0; i < arrivalCount_; ++i) {
        if (strncmp(arrivals_[i].deviceId, deviceId, sizeof(arrivals_[i].deviceId)) == 0) {
            return &arrivals_[i];
        }
    }
    return nullptr;
}

void noteArrival(const BleScan::Sighting& seen) {
    if (pendingArrival(seen.deviceId) != nullptr ||
        arrivalCount_ >= BleScan::MAX_SIGHTINGS) {
        return;
    }
    if (arrivalCount_ == 0) arrivalsSinceMs_ = millis();
    Arrival& a = arrivals_[arrivalCount_++];
    snprintf(a.deviceId, sizeof(a.deviceId), "%s", seen.deviceId);
    a.game = seen.gameIndex;
    a.shares = seen.sharesActivity;
}

/* The window has closed: one notice for everyone in it who is still here. */
void announceArrivals(Board& board) {
    const char* names[BleScan::MAX_SIGHTINGS];
    const Arrival* here[BleScan::MAX_SIGHTINGS];
    uint8_t count = 0;
    for (uint8_t i = 0; i < arrivalCount_; ++i) {
        if (findKnown(arrivals_[i].deviceId) == nullptr) continue;   // gone again
        here[count] = &arrivals_[i];
        names[count] = displayName(board, arrivals_[i].deviceId);
        ++count;
    }
    arrivalCount_ = 0;
    if (count == 0) return;
    char text[BANNER_MAX];
    const char* title = gameTitle(here[0]->game);
    if (count == 1 && here[0]->shares && title != nullptr && board.nearbyNewsShown()) {
        snprintf(text, sizeof(text), Lang::tr("%s nearby, playing %s"), names[0], title);
    } else {
        const NearbyArrivals::Words words = {
            Lang::tr("%s is nearby"),
            Lang::tr("%s and %s are nearby"),
            Lang::tr("%s, %s and %s are nearby"),
            Lang::tr("%s and %u more are nearby"),
            Lang::tr("%s, %s and %u more are nearby"),
            Lang::tr("%u consoles are nearby"),
        };
        NearbyArrivals::compose(text, Lang::tall() ? sizeof(text) : size_t{ARRIVALS_MAX}, names,
                                count, words);
    }
    pushEvent(text, nullptr, here[0]->deviceId);
}

/* Is `theirs` ahead of what the player who is active now has at that game?
 * Not where there is nothing of theirs to beat yet. */
bool beatsOurs(Board& board, uint8_t gameIndex, uint32_t theirs) {
    const AppScoreInfo* score = gameScore(gameIndex);
    return score != nullptr && board.hasScore(score->bestKey) &&
           better(theirs, board.getScore(score->bestKey), score->lowerIsBetter);
}

/* What the others have been doing, in one message, when one is due
 * (NearbyNews.h): a score of this player's beaten, or who has a new game. */
void announceNews(Board& board, uint32_t now) {
    const NearbyNews::News news = news_.take(
        board.nearbyNewsShown(), now,
        [&board](uint8_t game, uint32_t score) { return beatsOurs(board, game, score); });
    if (news.kind == NearbyNews::News::Kind::None) return;
    char text[BANNER_MAX];
    const char* first = displayName(board, news.first);
    const char* title = gameTitle(news.firstGame);
    if (news.kind == NearbyNews::News::Kind::Beat) {
        if (title == nullptr) return;
        snprintf(text, sizeof(text), Lang::tr("%s beat your %s: %lu"), first, title,
                 static_cast<unsigned long>(news.score));
    } else if (news.count == 1) {
        if (title == nullptr) return;
        snprintf(text, sizeof(text), Lang::tr("%s is playing %s"), first, title);
    } else {
        const char* second = displayName(board, news.second);
        if (news.count == 2 && strlen(first) + strlen(second) <= NEWS_NAMES_MAX) {
            snprintf(text, sizeof(text), Lang::tr("%s and %s are in new games"), first, second);
        } else {
            snprintf(text, sizeof(text), Lang::tr("%s and %u more are in new games"), first,
                     static_cast<unsigned>(news.count - 1));
        }
    }
    pushEvent(text);
}

/* Decide whether this peer's number beats the record on this device and, if
 * it does, have it told: once, and with the rest of the news.
 *
 * The NVS read is the reason this is only reached when a peer's game or score
 * actually changed: a beacon repeats every second, and looking a record up at
 * that rate would put a flash lookup inside the frame budget for no new
 * information. */
void evaluateScore(Board& board, const BleScan::Sighting& seen) {
    if (!seen.sharesActivity || seen.gameIndex == BleBeacon::GAME_NONE) {
        return;
    }
    /* A peer with a move or a poke on the air is sending no score: the
     * number held is not one for this game, and nought would "beat" every
     * lower-is-better record. */
    if (!seen.haveScore) {
        return;
    }
    if (!beatsOurs(board, seen.gameIndex, seen.bestScore)) {
        return;
    }
    news_.beat(seen.deviceId, seen.gameIndex, seen.bestScore);
}

/* A poke aimed at this device, heard from `seen`.
 *
 * Two things are deliberate. The target comparison is against our own
 * advertised device id, so a poke aimed at somebody else is heard and ignored
 * -- an advertisement is a broadcast and every Braino in range sees all of
 * them. And this is the one notification that makes a noise: the rest of what
 * this module raises is ambient news about the room, while a poke is a person
 * asking for your attention, which is the distinction worth a sound. Mute is
 * still honoured, because every cue goes through Board::playSound(). */
/* Copy the session traffic across verbatim. No interpretation: this module
 * does not know a chess move from a backgammon one, and should not. */
void recordSession(Known& entry, const BleScan::Sighting& seen) {
    /* Unconditional and first: a peer that is still here but has nothing new
     * to say is still here, and that is the fact a paused game is waiting on. */
    entry.lastSeenMs = seen.lastSeenMs;
    entry.inviting = seen.inviting;
    if (seen.inviting) {
        strncpy(entry.inviteTarget, seen.inviteTarget, sizeof(entry.inviteTarget) - 1);
        entry.inviteTarget[sizeof(entry.inviteTarget) - 1] = 0;
        entry.inviteSession = seen.inviteSession;
        /* See BleScan's record(): an old game's move under the number now
         * being offered must not be read as the new game's. */
        if (entry.hasTurn && entry.turnSession == (seen.inviteSession & 0x3F)) {
            entry.hasTurn = false;
        }
    }
    if (seen.hasTurn) {
        entry.hasTurn = true;
        entry.turnSession = seen.turnSession;
        entry.turnPly = seen.turnPly;
        entry.turnFrom = seen.turnFrom;
        entry.turnTo = seen.turnTo;
        entry.turnAck = seen.turnAck;
        entry.lastTurnMs = seen.lastTurnMs;
    }
}

/* Somebody in the room is offering us a game.
 *
 * Announced the same way a poke is, and for the same reason: it is a person
 * asking for your attention, and an offer nobody sees is an offer that expires
 * unanswered. Before this, an invitation only appeared if the other player
 * happened to already be sitting in that game's lobby, which made the feature
 * almost impossible to start.
 *
 * The game is named from the peer's advertised game index rather than from
 * anything this module knows, which is what keeps it a service: the day a
 * second two-player game exists, its invitations announce themselves correctly
 * with nothing added here. */
void evaluateInvite(Board& board, Known& entry, const BleScan::Sighting& seen) {
    if (!seen.inviting) {
        /* The invitation is over, so the next one is new whatever its byte:
         * a later one that happened to repeat it used to arrive silently. */
        entry.sawInvite = false;
        return;
    }
    const char* mine = BleBeacon::configured().deviceId;
    if (mine[0] == '\0' ||
        strncmp(seen.inviteTarget, mine, sizeof(seen.inviteTarget)) != 0) {
        /* Aimed at somebody else; a broadcast is heard by everyone. If it was
         * aimed at us a moment ago, ours is over -- withdrawn and put to
         * another console, as a Ludo host does seat by seat -- and a notice
         * still saying it is waiting must go with it. */
        entry.sawInvite = false;
        return;
    }
    if (entry.sawInvite && entry.lastInviteByte == seen.inviteSession) {
        return;   // the same invitation, still on air
    }
    entry.sawInvite = true;
    entry.lastInviteByte = seen.inviteSession;

    const char* title = gameTitle(seen.gameIndex);
    char text[BANNER_MAX];
    if (title != nullptr) {
        snprintf(text, sizeof(text), Lang::tr("%s wants to play %s"),
                 displayName(board, seen.deviceId), title);
    } else {
        snprintf(text, sizeof(text), Lang::tr("%s wants to play"),
                 displayName(board, seen.deviceId));
    }
    pushEvent(text, seen.deviceId);
    board.playSound(Sound::Pop);
}

void evaluatePoke(Board& board, Known& entry, const BleScan::Sighting& seen) {
    if (!seen.poking) {
        return;
    }
    const char* mine = BleBeacon::configured().deviceId;
    if (mine[0] == '\0' || strncmp(seen.pokeTarget, mine, sizeof(seen.pokeTarget)) != 0) {
        return;
    }
    if (entry.sawPoke && entry.lastPokeNonce == seen.pokeNonce) {
        return;   // the same poke, still on air
    }
    entry.sawPoke = true;
    entry.lastPokeNonce = seen.pokeNonce;

    char text[BANNER_MAX];
    if (seen.findMe) {
        /* A find is somebody who cannot see the console asking it to say where
         * it is, so it does not settle for a blip in a header nobody is
         * looking at. The banner is still raised, because whoever picks it up
         * deserves to know what just happened. */
        snprintf(text, sizeof(text), Lang::tr("%s is looking for you"),
                 displayName(board, seen.deviceId));
        pushEvent(text);
        if (board.findAlertEnabled()) {
            beginAlert(board);
        }
        return;
    }
    snprintf(text, sizeof(text), Lang::tr("%s poked you!"), displayName(board, seen.deviceId));
    pushEvent(text);
    board.playSound(Sound::Pop);
}

/* Fold the current sightings into what we already knew. A person asking for
 * this console is told at once; everything else goes to news_, which knows
 * whether a console is new here and when its games are told. */
void reconcile(Board& board) {
    const uint32_t now = millis();
    const uint8_t seenCount = BleScan::count();

    bool stillHere[BleScan::MAX_SIGHTINGS] = {false};

    for (uint8_t i = 0; i < seenCount; ++i) {
        const BleScan::Sighting seen = BleScan::at(i);
        if (seen.deviceId[0] == '\0') {
            continue;
        }
        Known* entry = findKnown(seen.deviceId);
        /* Before the ledger hears of it: one there is no place for yet is an
         * arrival when there is. */
        if (entry == nullptr && knownCount_ >= BleScan::MAX_SIGHTINGS) {
            continue;
        }
        const bool arrives = news_.heard(
            seen.deviceId, seen.sharesActivity && gameTitle(seen.gameIndex) != nullptr
                               ? seen.gameIndex : NearbyNews::NO_GAME, now);
        if (entry == nullptr) {
            entry = &known_[knownCount_++];
            *entry = Known{};
            snprintf(entry->deviceId, sizeof(entry->deviceId), "%s", seen.deviceId);
            entry->lastGame = seen.gameIndex;
            entry->lastScore = seen.bestScore;

            if (arrives) noteArrival(seen);
            evaluateScore(board, seen);
            evaluatePoke(board, *entry, seen);
        } else {
            const bool gameChanged = entry->lastGame != seen.gameIndex;
            const bool scoreChanged = entry->lastScore != seen.bestScore;
            entry->lastGame = seen.gameIndex;
            entry->lastScore = seen.bestScore;

            /* Not about the console this one is playing a game with: its
             * player is across the table, and a console that only went Home
             * and back to the game would otherwise put a notice over the
             * board -- over End game, in Sea Battle and Ludo. */
            const BleBeacon::Advertisement& ours = BleBeacon::configured();
            const bool partner = ours.hasTurn && entry->hasTurn &&
                                 entry->turnSession == ours.turnSession;
            /* A console still waiting in the arrivals window is named
             * there, with what it plays now, rather than in a second
             * notice of its own. */
            Arrival* waiting = pendingArrival(seen.deviceId);
            if (gameChanged && waiting != nullptr) {
                waiting->game = seen.gameIndex;
                waiting->shares = seen.sharesActivity;
                news_.known(seen.deviceId);
            } else if (partner) {
                news_.known(seen.deviceId);
            }
            if (gameChanged || scoreChanged) {
                evaluateScore(board, seen);
            }
            /* Unconditional, unlike the score check above: a poke is not a
             * change to the peer's game or score, so gating it on those would
             * lose a poke from somebody sitting on the same screen -- which
             * is most of the time. The nonce does the de-duplication. */
            evaluatePoke(board, *entry, seen);
        }

        /* OUTSIDE the branch above, for peers we have just met and peers we
         * already knew alike.
         *
         * recordSession() used to sit inside the new-peer branch, which meant
         * a console's turn was copied across exactly once -- on the sighting
         * that first brought it into range -- and every move it made after
         * that was dropped on the floor. Nothing else in the system would have
         * complained: the scanner saw the moves, the payload decoded, and the
         * peer table simply never learned about them. Anything that has to
         * track a peer's live state belongs here, not in either branch. */
        recordSession(*entry, seen);
        evaluateInvite(board, *entry, seen);

        for (uint8_t k = 0; k < knownCount_; ++k) {
            if (&known_[k] == entry) {
                stillHere[k] = true;
                break;
            }
        }
    }

    /* Forget what anyone who has walked away was saying. When they went stays
     * in news_: a console that only missed a few advertisements is no arrival
     * when it is heard again. */
    uint8_t out = 0;
    for (uint8_t i = 0; i < knownCount_; ++i) {
        if (stillHere[i]) {
            if (out != i) {
                known_[out] = known_[i];
            }
            ++out;
        } else {
            news_.left(known_[i].deviceId, now);
        }
    }
    knownCount_ = out;
    ++peerGeneration_;
}

/* Hand the beacon the game and score to advertise, or clear both. Cheap and
 * idempotent -- BleBeacon::setActivity() only touches the radio when the bytes
 * change. */
void publish(Board& board) {
    if (!enabled_) {
        BleBeacon::setActivity(false, BleBeacon::GAME_NONE, 0);
        return;
    }
    const AppDefinition* app = playableAt(activeGameIndex_);
    const AppScoreInfo* score = app != nullptr ? app->score() : nullptr;
    /* WHICH GAME AND WHAT SCORE ARE TWO FACTS, and this used to treat them as
     * one: an app with no score advertised GAME_NONE, so Chess, Piano, Dice
     * and Trace were all invisible -- a peer playing one of them showed as
     * "Choosing a game", and a chess invitation could not name itself. There
     * is no reason for that. The game index is sent whenever there is a game,
     * and the score is zero when there is nothing to be best at. */
    BleBeacon::setActivity(
        true, activeGameIndex_,
        score != nullptr ? board.getScore(score->bestKey) : 0);
}

/* Nearby has gone off: nobody is here any more, and nobody is looking for this
 * console. Its ringing ends here too, because tick() no longer reaches the
 * line that ends it in time: it would light the panel for ever, and leave a
 * muted console unmuted. */
void resetPeers(Board& board) {
    dismissAlert(board);
    news_.everybodyLeft(millis());
    for (uint8_t i = 0; i < arrivalCount_; ++i) {
        news_.untold(arrivals_[i].deviceId);
    }
    knownCount_ = 0;
    arrivalCount_ = 0;
    eventHead_ = 0;
    eventCount_ = 0;
    bannerActive_ = false;
    bannerHeld_ = false;
    banner_[0] = '\0';
    ++bannerGeneration_;
    ++peerGeneration_;
}

}   // namespace

const char* nameOf(Board& board, const char* deviceId) { return displayName(board, deviceId); }

void begin(Board& board) {
    enabled_ = board.nearbyEnabled() && board.bleBeaconEnabled();
    BleScan::setEnabled(enabled_);
    publish(board);
}

void setEnabled(Board& board, bool on) {
    /* The beacon is the master switch. Nothing here listens or shares while
     * the device's radio setting says it is quiet. */
    const bool want = on && board.bleBeaconEnabled();
    board.setNearbyEnabled(on);
    if (want == enabled_) {
        return;
    }
    enabled_ = want;
    BleScan::setEnabled(enabled_);
    if (!enabled_) {
        BleScan::clear();
        resetPeers(board);
        dropTurnsForOff();
    }
    publish(board);
}

bool enabled() { return enabled_; }

bool active() {
    return enabled_ && BleBeacon::active() && BleScan::scanning() &&
           HearNearby::now() == HearNearby::Can::Hear;
}

#if GUME_CARD_GAMES
uint8_t spikeGameIndex_ = BleBeacon::GAME_NONE;
Board* spikeBoard_ = nullptr;   // set while the wasm screen is the open app
void setSpikeGameIndex(uint8_t index) {
    spikeGameIndex_ = index;
    /* Picked on the Apps screen, which is already open: the change is
     * advertised now rather than at the next launch. */
    if (spikeBoard_ != nullptr && activeGameIndex_ != index) {
        activeGameIndex_ = index;
        publish(*spikeBoard_);
    }
}
#endif

void setActiveApp(Board& board, const AppDefinition* app) {
    uint8_t index = BleBeacon::GAME_NONE;
    if (app != nullptr) {
        for (uint8_t i = 0; i < playableAppCount(); ++i) {
            if (&playableAppAt(i) == app) {
                index = i;
                break;
            }
        }
#if GUME_CARD_GAMES
        if (index == BleBeacon::GAME_NONE && WasmShelf::runsWasm(*app)) {
            index = spikeGameIndex_;
        }
#endif
    }
#if GUME_CARD_GAMES
    spikeBoard_ = (app != nullptr && WasmShelf::runsWasm(*app)) ? &board : nullptr;
#endif
    if (index == activeGameIndex_) {
        return;
    }
    activeGameIndex_ = index;
    publish(board);
}

void refreshScore(Board& board) {
    publish(board);
}

bool poke(Board& board, const char* deviceId) {
    /* Same gate as everything else here, re-derived rather than assumed: a
     * poke is a transmission, so it is not available while the feature that
     * authorises transmitting is off. */
    if (!enabled_ || !BleBeacon::active()) {
        return false;
    }
    if (!BleBeacon::poke(deviceId)) {
        return false;
    }
    board.playSound(Sound::Tap);
    return true;
}

bool pokeInFlight() {
    return BleBeacon::poking();
}

bool find(Board& board, const char* deviceId) {
    if (!enabled_ || !BleBeacon::active()) {
        return false;
    }
    if (!BleBeacon::poke(deviceId, true)) {
        return false;
    }
    board.playSound(Sound::Tap);
    return true;
}

bool alertActive() { return alertActive_; }
uint32_t alertGeneration() { return alertGeneration_; }

/* Begin, or extend, the alert this console answers a find with.
 *
 * Unmuting is the part to be careful about. It is not a hole in the mute rule:
 * the setting itself changes, through the same setter the Sound screen uses,
 * and dismissAlert() puts it back. A console that has been deliberately
 * silenced can still be found, which is the entire point of the feature -- and
 * the owner's three protections are elsewhere and all still hold: Nearby is
 * off by default, turning it on is admin-gated, and Alert: Quiet suppresses
 * this whole path. */
void beginAlert(Board& board) {
    const uint32_t now = millis();
    if (!alertActive_) {
        alertWasMuted_ = !board.soundEnabled();
        if (alertWasMuted_) {
            board.setSoundEnabled(true);
        }
        alertActive_ = true;
        alertNextRingMs_ = now;    // ring on this frame, not in 1.5s
        ++alertGeneration_;
    }
    /* A second find restarts the clock rather than queueing: somebody is still
     * looking. */
    alertUntilMs_ = now + ALERT_MS;
}

void dismissAlert(Board& board) {
    if (!alertActive_) {
        return;
    }
    alertActive_ = false;
    if (alertWasMuted_) {
        board.setSoundEnabled(false);
        alertWasMuted_ = false;
    }
    ++alertGeneration_;
}

void tick(Board& board) {
    /* One gate, re-evaluated every frame, rather than an ordering contract
     * between Settings and the radio. The beacon can go down underneath us --
     * turning it off in Settings tears the whole stack down -- and it can come
     * back; either way this feature follows it instead of sitting there
     * claiming a state the radio is not in. Both reads are from RAM. */
    const bool want = board.nearbyEnabled() && BleBeacon::enabled();
    if (want != enabled_) {
        enabled_ = want;
        BleScan::setEnabled(enabled_);
        if (!enabled_) {
            resetPeers(board);
            dropTurnsForOff();
        }
        publish(board);
    }
    BleScan::tick();
    if (!enabled_) {
        return;
    }

    /* Takes our own poke off air once it has had its few seconds. Idempotent
     * and free when there is no poke live. */
    BleBeacon::clearExpiredPoke();
    /* And a finished game's last word, once it has had its minute. */
    tickSessions();

    const uint32_t generation = BleScan::generation();
    if (generation != lastScanGeneration_) {
        lastScanGeneration_ = generation;
        reconcile(board);
    }

    const uint32_t now = millis();
    if (arrivalCount_ > 0 && now - arrivalsSinceMs_ >= NearbyArrivals::GATHER_MS) {
        announceArrivals(board);
    }
    announceNews(board, now);

    /* The alert rings on its own clock, and it rings while the panel is
     * asleep: tick() runs every frame in every view, which is what lets a
     * console that has been put down and forgotten still answer. */
    if (alertActive_) {
        if (static_cast<int32_t>(now - alertUntilMs_) >= 0) {
            dismissAlert(board);
        } else if (static_cast<int32_t>(now - alertNextRingMs_) >= 0) {
            alertNextRingMs_ = now + ALERT_CADENCE_MS;
            board.playSound(Sound::Bell);
            /* Through pulseRgb() rather than setRgbColor(), so it honours the
             * owner's Light setting and tickRgb() clears it between rings.
             * On a muted console with the light off there is still the banner
             * and the lit panel; on one with no speaker at all, this is the
             * whole of the answer. */
            board.pulseRgb(255, 190, 0, 400);
        }
    }

    if (bannerActive_ && now - bannerAtMs_ >= BANNER_MS) {
        bannerActive_ = false;
        banner_[0] = '\0';
        ++bannerGeneration_;
    }
    if (bannerHeld_ && now - bannerHeldAtMs_ >= BANNER_HOLD_MS) {
        bannerHeld_ = false;
    }
    /* An invitation whose notice has waited its turn is shown only if it is
     * still on the air: accepted, or withdrawn, it is dropped unseen -- and
     * one already showing goes as soon as it stops being true. */
    if (bannerActive_ && bannerInviter_[0] != '\0') {
        const Known* from = findKnown(bannerInviter_);
        if (from == nullptr || !from->sawInvite) {
            bannerActive_ = false;
            banner_[0] = '\0';
            bannerInviter_[0] = '\0';
            ++bannerGeneration_;
        }
    }
    while (!bannerActive_ && !bannerHeld_ && eventCount_ > 0 &&
           eventInviter_[eventHead_][0] != '\0') {
        const Known* from = findKnown(eventInviter_[eventHead_]);
        if (from != nullptr && from->sawInvite) break;
        eventHead_ = static_cast<uint8_t>((eventHead_ + 1) % MAX_EVENTS);
        --eventCount_;
    }
    if (!bannerActive_ && !bannerHeld_ && eventCount_ > 0) {
        snprintf(banner_, sizeof(banner_), "%s", events_[eventHead_]);
        snprintf(bannerInviter_, sizeof(bannerInviter_), "%s", eventInviter_[eventHead_]);
        snprintf(bannerArrival_, sizeof(bannerArrival_), "%s", eventArrival_[eventHead_]);
        eventHead_ = static_cast<uint8_t>((eventHead_ + 1) % MAX_EVENTS);
        --eventCount_;
        bannerActive_ = true;
        bannerAtMs_ = now;
        ++bannerGeneration_;
    }
}

const char* banner() {
    return bannerActive_ ? banner_ : nullptr;
}

bool bannerInvitation(char (&deviceId)[5], uint8_t& gameIndex) {
    if (!bannerActive_ || bannerInviter_[0] == '\0') return false;
    const Known* from = findKnown(bannerInviter_);
    if (from == nullptr || !from->sawInvite) return false;
    snprintf(deviceId, sizeof(deviceId), "%s", bannerInviter_);
    gameIndex = from->lastGame;
    return true;
}

bool bannerArrivals(char (&deviceId)[5]) {
    if (!bannerActive_ || bannerArrival_[0] == '\0') return false;
    snprintf(deviceId, sizeof(deviceId), "%s", bannerArrival_);
    return true;
}

void requestFocus(const char* deviceId) {
    snprintf(focus_, sizeof(focus_), "%s", deviceId != nullptr ? deviceId : "");
}

bool takeFocus(char (&deviceId)[5]) {
    if (focus_[0] == '\0') return false;
    snprintf(deviceId, sizeof(deviceId), "%s", focus_);
    focus_[0] = '\0';
    return true;
}

void dismissBanner(uint32_t nowMs) {
    if (!bannerActive_) return;
    bannerActive_ = false;
    banner_[0] = '\0';
    ++bannerGeneration_;
    bannerHeld_ = true;
    bannerHeldAtMs_ = nowMs;
}

void dropNotices() {
    eventCount_ = 0;
    bannerActive_ = false;
    banner_[0] = '\0';
    ++bannerGeneration_;
}

uint32_t bannerGeneration() { return bannerGeneration_; }

uint8_t peerCount() {
    return enabled_ ? BleScan::count() : 0;
}

PeerView peerAt(Board& board, uint8_t index) {
    PeerView view;
    if (!enabled_) {
        return view;
    }
    const BleScan::Sighting seen = BleScan::at(index);
    snprintf(view.deviceId, sizeof(view.deviceId), "%s", seen.deviceId);
    view.sharing = seen.sharesActivity;
    view.rssi = seen.rssi;
    view.theirScore = seen.bestScore;
    view.haveTheirScore = seen.haveScore;
    view.gameTitle = seen.sharesActivity ? gameTitle(seen.gameIndex) : nullptr;

    const AppScoreInfo* score = seen.sharesActivity ? gameScore(seen.gameIndex) : nullptr;
    if (score == nullptr) {
        return view;
    }
    view.unit = score->unit;
    view.haveOwnScore = board.hasScore(score->bestKey);
    if (view.haveOwnScore) {
        view.yourScore = board.getScore(score->bestKey);
        view.beatsYou = seen.haveScore &&
                        better(seen.bestScore, view.yourScore, score->lowerIsBetter);
    }
    return view;
}

uint32_t peerGeneration() { return peerGeneration_; }

}   // namespace NearbyPlay
