// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include <string.h>

#include "engine/NearbyPlay.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"
#if GUME_CARD_GAMES
#include "wasm/WasmApp.h"
#include "wasm/WasmShelf.h"
#endif

/* What the console keeps for a player between two visits to a game: the game
 * itself, until another is opened or the console is switched off, and the level
 * they have reached in it, for good.
 *
 * Both live here rather than in the games because both are one rule for
 * forty games. A game says only whether it has something worth coming back
 * to (Game::keepsGame()) and what level its player is on
 * (AppContext::courseLevel()); who the player is, whether they are the one
 * who left the game, and where a byte goes in storage are not a game's
 * business, and a game that had to know would get it wrong forty ways. */

namespace {

/* ---- the level a player has reached in each game ------------------------
 *
 * One blob per player holds every game's level: COURSE_SLOTS entries of a
 * two-byte key and a level. One blob and not a stored number per game
 * because the 20 KB of storage is shared by five players and forty games --
 * a number each would be two hundred entries of the five hundred there are,
 * where this is ten per player.
 *
 * The key is a hash of the game's id and not its place in the launcher: a
 * game added in the middle of the list moves every index after it, and each
 * player's levels would slide onto the next game along. tools/check_catalog.py
 * refuses two ids with the same key. */
constexpr char COURSE_KEY[] = "course";

}   // namespace

uint16_t BrainoApp::courseKey(const char* id, uint8_t track) {
    /* The id takes the bits the track leaves. Fewer than eight would leave
     * the forty games too few keys to stay apart. */
    constexpr uint8_t ID_BITS = 16 - COURSE_TRACK_BITS;
    static_assert(ID_BITS >= 8, "the track must leave the game's id most of the key");
    constexpr uint32_t ID_MASK = (1UL << ID_BITS) - 1U;
    uint32_t h = 2166136261UL;                 // FNV-1a
    for (const char* p = id; *p != '\0'; ++p) {
        h ^= static_cast<uint8_t>(*p);
        h *= 16777619UL;
    }
    uint16_t key = static_cast<uint16_t>(((h >> 16) ^ (h & 0xFFFFU)) & ID_MASK);
    if (key == 0) {
        key = 1;                               // 0 is an empty entry
    }
    return static_cast<uint16_t>(key | (static_cast<uint16_t>(track) << ID_BITS));
}

/* The levels in memory are the active player's. Read once per change of
 * player, never per question: Preferences is flash-backed, and a getter that
 * reads it on a path a game calls each round is how a frame gets lost. */
void BrainoApp::syncCourse() {
    const uint8_t profile = board_.activeProfile();
    const uint8_t epoch = board_.playersEpoch();
    if (courseLoaded_ && profile == courseProfile_ && epoch == courseEpoch_) {
        return;
    }
    memset(course_, 0, sizeof(course_));
    board_.loadBlob(COURSE_KEY, course_, sizeof(course_));
    courseProfile_ = profile;
    courseEpoch_ = epoch;
    courseLoaded_ = true;
    courseKept_ = true;
}

/* A game asks about itself; the console asks about any game by its id. Both
 * end in the same two functions below, so a level set from a cable is the
 * one the game reads, and not a second copy of it. */
uint8_t BrainoApp::courseLevel(uint8_t track) {
    if (activeApp_ == nullptr || !activeApp_->isCatalogApp()) {
        return 0;
    }
    return courseLevelOf(activeApp_->id(), track);
}

void BrainoApp::setCourseLevel(uint8_t level, uint8_t track) {
    if (activeApp_ == nullptr || !activeApp_->isCatalogApp()) {
        return;
    }
    storeCourseLevel(activeApp_->id(), track, level);
}

uint8_t BrainoApp::courseLevelOf(const char* id, uint8_t track) {
    if (track >= COURSE_TRACKS) {
        return 0;
    }
    syncCourse();
    const uint16_t key = courseKey(id, track);
    for (uint8_t i = 0; i < COURSE_SLOTS; ++i) {
        const uint8_t* entry = &course_[i * COURSE_ENTRY];
        if ((entry[0] | (entry[1] << 8)) == key) {
            return entry[2];
        }
    }
    return 0;
}

bool BrainoApp::storeCourseLevel(const char* id, uint8_t track, uint8_t level) {
    if (track >= COURSE_TRACKS) {
        return false;
    }
    syncCourse();
    const uint16_t key = courseKey(id, track);
    uint8_t* slot = nullptr;
    for (uint8_t i = 0; i < COURSE_SLOTS; ++i) {
        uint8_t* entry = &course_[i * COURSE_ENTRY];
        const uint16_t have = static_cast<uint16_t>(entry[0] | (entry[1] << 8));
        if (have == key) {
            slot = entry;
            break;
        }
        if (have == 0 && slot == nullptr) {
            slot = entry;       // first free one, if the key is not found
        }
    }
    if (slot == nullptr) {
        return false;           // every entry taken: the level lasts the visit
    }
    if ((slot[0] | (slot[1] << 8)) == key && slot[2] == level && courseKept_) {
        return true;            // nothing changed, so nothing is written
    }
    slot[0] = static_cast<uint8_t>(key & 0xFF);
    slot[1] = static_cast<uint8_t>(key >> 8);
    slot[2] = level;
    /* Dropped for Guest by Board::saveBlob(), like every write of Guest's;
     * the copy in memory still serves until another player takes over. So
     * it does where the storage takes no change, and the next level stored
     * takes this one with it. */
    courseKept_ = board_.saveBlob(COURSE_KEY, course_, sizeof(course_));
    return true;
}

/* ---- the game a player left ---------------------------------------------
 *
 * Every read and write of kept_ goes through an index from keptIndex(), and
 * KeptGames::Table ignores any index outside it. A card game's listing has
 * metadata, so it is a "catalog app", but its launcher index is 0xFF: it
 * used to be made the arena's game, and opening a built-in game after it
 * then wrote kept_[255], far past the table. Asking whether app IS the
 * registry's playable entry at its index -- not only whether the index is in
 * range -- keeps any other definition, whatever index it carries, out. */
uint8_t BrainoApp::keptIndex(const AppDefinition& app) {
    if (!app.isCatalogApp()) return 0xFF;
    const uint8_t i = app.launcherIndex();
    if (i >= PLAYABLE_APP_COUNT || &playableAppAt(i) != &app) return 0xFF;
    return i;
}

/* Asked as the screen is left, before end(): end() is where a game hands
 * things back, and the answer is about the game as it stood. */
void BrainoApp::noteGameLeft() {
    if (activeApp_ == nullptr || activeGame_ == &carryOn_ ||
        activeGame_ == &splash_ || activeGame_ == &compat_) {
        return;
    }
    /* Nothing is kept of an app with no entry: a system app or a game from
     * a card. */
    kept_.left(keptIndex(*activeApp_),
               pressedInGame_ ? activeGame_->keepsGame() : Game::Keep::No,
               board_.activeProfile(), board_.playersEpoch(), millis());
}

/* A kept game is its player's. Another player opening the same game gets a
 * new one -- and that begin() is what ends the kept one, since there is one
 * instance of each game. The epoch is for a player removed in between: the
 * players after them move down a slot, and a slot number alone would hand
 * the game to whoever now sits in it. */
Game::Keep BrainoApp::keptHow(const AppDefinition& app) {
    return kept_.keptFor(keptIndex(app), board_.activeProfile(), board_.playersEpoch());
}

/* Straight back into a game that asked for no question. */
void BrainoApp::resumeKept(const AppDefinition& app) {
    const uint32_t awayMs = kept_.take(keptIndex(app), millis());
    enterApp(app, true, awayMs);
}

/* The one way onto a game's screen: begun, or taken up where it was left. */
Game& BrainoApp::gameFor(const AppDefinition& app) {
    /* One game at a time lives in the games' arena (engine/ScreenArena.h).
     * Opening another builds it in place of the last one, so the last one can
     * no longer be carried on: its instance is gone. Only the last game left
     * is held in RAM -- the owner's decision of 2026-12-21. A game that saves
     * itself (the board games) is read back by its begin() as after a power
     * cut; any other starts afresh.
     *
     * Only a game built in the arena takes it. A game from a card runs in an
     * instance of its own (WasmApp), so it replaces nothing there: the game
     * left before it can still be carried on after it. */
    kept_.built(keptIndex(app));
    return app.game(games_);
}

void BrainoApp::enterApp(const AppDefinition& app, bool carryOn, uint32_t awayMs) {
    activeGame_ = &gameFor(app);
    view_ = View::Game;
    activeApp_ = &app;
    /* Only playable games are announced. Opening Settings or System Info is
     * nobody else's business, and a system screen has no score to share. */
    bool announced = app.isCatalogApp();
#if GUME_CARD_GAMES
    /* SPIKE: an app from the card is a game too, known on the air by the
     * index NearbyPlay::setSpikeGameIndex() gave it. */
    announced = announced || WasmShelf::runsWasm(app);
#endif
    NearbyPlay::setActiveApp(board_, announced ? &app : nullptr);
    Watchdog::setContext(app.title());
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    /* Somebody is asking this console for a game of this very app. The notice
     * that said so is how the player got here, and the game's lobby is where
     * it can be answered -- so the screen is begun, not taken up: begin() is
     * where each nearby game puts its lobby in front of the player's own game
     * (which it reads back from the save) and carries on with a nearby game
     * still in the instance. resume() knows nothing of invitations. Asked
     * after setActiveApp(), because that is what "this game" is read from.
     *
     * Not for Guest: Guest's saves are dropped, so the game kept in the
     * instance is the only copy there is, and begin() would read back nothing
     * and lose it. Guest is taken back into that game, whose own End game
     * leads to the lobby where the invitation still stands. */
    NearbySeat invitation;
    if (carryOn && app.isCatalogApp() && !board_.isGuest() &&
        NearbyPlay::inviteForUs(board_, invitation) &&
        invitation.forThisGame) {
        carryOn = false;
    }
    if (carryOn) {
        activeGame_->resume(*this, awayMs);
    } else {
        activeGame_->begin(*this);
    }
    /* A game taken up again has a press in it already, or it would not have
     * been kept: leaving it a second time keeps it a second time. */
    pressedInGame_ = carryOn;
    /* The player picker is in the console's theme, and leaveActiveGame() has
     * just put the last player's on. After begin(), so that the picker is on
     * its first page and not one of the last visit's. */
    applyPlayerLook();
    /* A SCREEN TRANSITION IS ALWAYS A WHOLE-SCREEN REPAINT.
     *
     * Every screen is a static instance reused for the life of the device, so
     * it arrives here carrying the dirty flags the LAST visit left behind --
     * and the last thing that visit did was clearDirty(). Without this, a
     * screen whose begin() happens to call only markDirty() renders without
     * its renderStatic(), which is where both Ui::clear() and the top bar
     * live: no chrome, and the previous screen still showing underneath it.
     *
     * It belongs here rather than in each begin(). Fourteen screens would each
     * have to remember, and the one that forgot would be found by eye on a
     * panel rather than by any build. Partial repaint is an optimisation
     * WITHIN a screen's lifetime; entering one is not the place to be greedy.
     * It matters twice over for a game taken up again: resume() draws
     * nothing, and every tracker of what is on the panel is a visit old. */
    activeGame_->requestRender();
    activeGame_->render(*this);
    activeGame_->clearDirty();
}

/* A screen in front of a game comes up the way the game will: a game played
 * upright is asked about upright (issue 168). Only a game already built is
 * asked as it stands -- the one the arena holds, or a game from a card, which
 * has an instance of its own. Any other game is built to be asked, as its
 * splash builds it, unless that would end a game kept in the arena: then the
 * question is asked lying down, and the game turns when it is opened. That
 * is only an invitation to a game other than the one kept; Carry on? is
 * always in front of the game the arena holds. */
bool BrainoApp::playsUpright(const AppDefinition& app) {
#if GUME_CARD_GAMES
    if (WasmShelf::runsWasm(app)) return app.game(games_).playsInPortrait();
#endif
    const uint8_t i = keptIndex(app);
    if (i == 0xFF) return false;        // no game in the arena: a system app
    if (kept_.arena() == i) return app.game(games_).playsInPortrait();
    if (kept_.keepsAnother(i)) return false;
    return gameFor(app).playsInPortrait();
}

/* The question, in front of the game it is about. The game is the active
 * app already -- its title is in the top bar, its canvas and rotation are
 * the ones in force -- but it has not been touched: neither begin() nor
 * resume() runs until the player has answered. */
void BrainoApp::askCarryOn(const AppDefinition& app) {
    carryOn_.offer(app, playsUpright(app));
    activeGame_ = &carryOn_;
    view_ = View::Game;
    activeApp_ = &app;
    NearbyPlay::setActiveApp(board_, &app);
    Watchdog::setContext(app.title());
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    activeGame_->begin(*this);
    pressedInGame_ = false;
    activeGame_->requestRender();
    activeGame_->render(*this);
    activeGame_->clearDirty();
}

/* The game's splash, in front of it the same way as the question: the game
 * is the active app, untouched until the splash is done. */
void BrainoApp::showSplash(const AppDefinition& app) {
    leaveActiveGame();
    splash_.offer(app, gameFor(app));
    activeGame_ = &splash_;
    view_ = View::Game;
    activeApp_ = &app;
    NearbyPlay::setActiveApp(board_, &app);
    Watchdog::setContext(app.title());
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    activeGame_->begin(*this);
    pressedInGame_ = false;
    activeGame_->requestRender();
    activeGame_->render(*this);
    activeGame_->clearDirty();
}

/* Read after every update() of the splash. Home, the padlock and the speaker
 * are taken above it, as on any screen with a top bar. */
void BrainoApp::settleSplash() {
    if (activeGame_ != &splash_ || activeApp_ == nullptr || !splash_.done()) {
        return;
    }
    const AppDefinition* app = activeApp_;
#if GUME_CARD_GAMES
    /* A game from a card is asked about again, by its name: it may have been
     * taken from this player since its tile was pressed, and its entry on
     * the shelf may be another game's by now. */
    if (WasmShelf::runsWasm(*app)) {
        app = openCardGameRefused() ? nullptr : WasmShelf::forFile(wasmApp().chosen());
    }
#endif
    leaveActiveGame();      // the splash is a screen like any other
    if (app == nullptr) {
        goHome();
        return;
    }
    proceedInto(*app);
}

/* In the game's place, when this console does not play it. The game is the
 * active app -- its title is in the top bar, and a wake from sleep comes
 * back here through launch() -- but it is never built, so the games' arena
 * and whatever game a player left in it are not touched. It is not on the
 * air as the game being played: nobody is playing it. */
void BrainoApp::showCompatibilityFrom(const AppDefinition& app) {
    const AppDefinition* back = activeApp_;
    showCompatibility(app);
    compatBack_ = back;
}

void BrainoApp::showCompatibility(const AppDefinition& app) {
    compatBack_ = nullptr;
    leaveActiveGame();
    compat_.offer(app);
    NearbyPlay::setActiveApp(board_, nullptr);
#if GUME_CARD_GAMES
    /* Not opened, but the game this page is about, for the question asked of
     * a card game on the way back from an idle (openCardGameRefused()). */
    if (WasmShelf::holds(app)) wasmApp().choose(WasmShelf::fileOf(app));
#endif
    activeGame_ = &compat_;
    view_ = View::Game;
    activeApp_ = &app;
    Watchdog::setContext(app.title());
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    activeGame_->begin(*this);
    pressedInGame_ = false;
    activeGame_->requestRender();
    activeGame_->render(*this);
    activeGame_->clearDirty();
}

/* The launcher's search, from the magnifier on its rail. Nobody's app: like
 * the launcher it stands in front of, it follows the owner's layout. A
 * result is opened by the screen itself, through openApp(). */
void BrainoApp::openSearch() {
    if (setupOpen_) return;
    leaveActiveGame();
    NearbyPlay::setActiveApp(board_, nullptr);
    Watchdog::setContext("Search");
    activeGame_ = &search_;
    activeApp_ = nullptr;
    view_ = View::Game;
    applyRotation(rotationForActiveScreen());
    heapAtLaunch_ = Watchdog::screenHeap();
    activeGame_->begin(*this);
    pressedInGame_ = false;
    activeGame_->requestRender();
    activeGame_->render(*this);
    activeGame_->clearDirty();
}

/* Read after every update() of the Compatibility screen. */
void BrainoApp::settleCompatibility() {
    if (activeGame_ != &compat_ || !compat_.done()) {
        return;
    }
    if (const AppDefinition* back = compatBack_) {
        compatBack_ = nullptr;
        launch(*back);
        return;
    }
    goHome();
}

/* "Play Chess? -- ANNA wants to play." in front of the game, on the same
 * screen as Carry on?. The game is not opened until it is answered. */
void BrainoApp::askJoin(const AppDefinition& app, const char* deviceId) {
    leaveActiveGame();
    char sentence[96];
    snprintf(sentence, sizeof(sentence), Lang::tr("%s wants to play with you."),
             NearbyPlay::nameOf(board_, deviceId));
    char headline[64];
    snprintf(headline, sizeof(headline), Lang::tr("Play %s?"), Lang::tr(app.title()));
    askCarryOn(app);
    carryOn_.ask(headline, sentence, Lang::tr("Join"), Lang::tr("Not now"));
    carryOn_.requestRender();
    carryOn_.render(*this);
    carryOn_.clearDirty();
    asking_join_ = true;
    snprintf(joinFrom_, sizeof(joinFrom_), "%s", deviceId);
}

/* Read after every update() of the question. Leaving it by Home, the gear or
 * the padlock answers nothing, and the game goes on waiting. */
void BrainoApp::settleCarryOn() {
    if (activeGame_ != &carryOn_ || activeApp_ == nullptr) {
        return;
    }
    const CarryOnScreen::Choice choice = carryOn_.take();
    if (choice == CarryOnScreen::Choice::None) {
        return;
    }
    if (asking_join_) {
        /* Join: open the game fresh -- a game kept from before is left as it
         * was for another time -- with the seat to accept waiting for its
         * lobby. Not now: back to the launcher; the invitation is not
         * answered, and stays on the other console until it is withdrawn. */
        const AppDefinition& app = *activeApp_;
        char from[5];
        snprintf(from, sizeof(from), "%s", joinFrom_);
        asking_join_ = false;
        joinFrom_[0] = '\0';
        board_.playSound(Sound::Select);
        leaveActiveGame();
        if (choice == CarryOnScreen::Choice::CarryOn) {
            snprintf(joinFrom_, sizeof(joinFrom_), "%s", from);
            joinApp_ = &app;
            Serial.printf("[nearby] join %s in %s\n", from, app.id());
            enterApp(app, false, 0);
        } else {
            goHome();
        }
        return;
    }
    const AppDefinition& app = *activeApp_;
    const uint32_t awayMs = kept_.take(keptIndex(app), millis());
    board_.playSound(Sound::Select);
    leaveActiveGame();      // the question is a screen like any other
    enterApp(app, choice == CarryOnScreen::Choice::CarryOn, awayMs);
}
