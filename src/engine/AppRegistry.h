// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <Arduino.h>
#include "engine/AppCapabilities.h"
#include "engine/Game.h"
#include "hal/GameVisibility.h"
#include "ui/LauncherIcons.h"

class Board;
struct GameInstances;

struct AppScoreInfo {
    const char* gameId;
    const char* label;
    const char* bestKey;
    const char* unit;
    bool lowerIsBetter;
};

struct AppMetadata {
    const char* id;
    const char* title;
    const char* screenTitle;
    const char* subtitle;
    const char* label;
    const char* blurb;
    const AppScoreInfo* score;
    LauncherIcon icon;
    uint8_t launcherIndex;
    bool defaultVisible;
    /* The game's own version, a whole number from 1 (issue 191). It goes up
     * when the way the game is played or looks changes so that a player
     * notices, never for a mended fault; docs/GAME-VERSIONS.md says what
     * each one changed, and check_catalog.py holds the two together. Shown
     * on the game's opening card and in About's list, and nowhere else: it
     * is not the product's version, and nothing sends it. 0 is a game from
     * a card that states none. */
    uint8_t version;
    /* The game is a first version: its opening card says so in place of the
     * number, and check_catalog.py holds its blurb to saying it too. Take the
     * word out of the listing when the game is finished. */
    bool firstVersion = false;
};

struct AppDefinition {
    const AppMetadata* metadata;
    const char* systemId;
    const char* systemTitle;
    const char* systemSubtitle;
    /* These four in one word: a row for every app. */
    bool alwaysVisible;
    bool followsLayout;
    LauncherIcon systemIcon;
    uint8_t capabilities;       // AppCapability's bits up to APP_CAP_ADMIN_ONLY
    Game& (*instance)(GameInstances&);

    const char* id() const;
    const char* title() const;
    const char* subtitle() const;
    const char* label() const;
    const char* blurb() const;
    const AppScoreInfo* score() const;
    LauncherIcon icon() const;
    uint8_t launcherIndex() const;
    /** The game's own version (AppMetadata::version); 0 for none. */
    uint8_t version() const;
    bool firstVersion() const { return metadata != nullptr && metadata->firstVersion; }
    /** What the game's visibility is stored under: its id, never its index. */
    GameVisibility::Key visibilityKey() const { return GameVisibility::keyFor(id()); }
    bool defaultVisible() const;
    bool hasCapability(uint32_t capability) const;
    bool isCatalogApp() const;
    /** Opened only while the admin profile is active (APP_CAP_ADMIN_ONLY). */
    bool adminOnly() const;
    /** Whether the active player may open this app at all. False hides it
     *  from the launcher and makes launch() refuse it. */
    bool availableTo(Board& board) const;
    /** Whether this platform gives what the game needs (GameNeeds.h). A
     *  system app always is. A game that is not played here keeps its tile,
     *  dimmed -- or has none, where the administrator hides those games
     *  (Board::unplayableShown()) -- and its tick in a player's list; opening it shows the
     *  Compatibility screen instead of the game. About and Scores list the
     *  games that are played here. */
    bool playableHere() const;
    /** What it cannot be played without, in PlayAbilities' bits: a built-in
     * game's from GameNeeds, a card game's from its listing. */
    uint8_t needs() const;
    /** Why it cannot be run on any console as it stands, in English -- a
     * card game whose listing is damaged or made for a newer Braino -- or
     * nullptr. Always nullptr for a built-in game. What only the
     * administrator is told (CardSign.h) is a plain sentence for anybody
     * else. */
    const char* refusal(bool administrator = true) const;
    /** Whether this image carries the app's code (include/GameBuild.h). A
     *  game left out is still listed, and refusal() says why it cannot be
     *  opened. */
    bool built() const;
    bool visible(Board& board) const;
    /* The screen to enter. For the Profiles picker, the same instance every
     * time; for Settings, Wi-Fi, Scores, Progress, About, System Info and Nearby, a
     * screen built just now in their arena -- so call it once per visit, from
     * BrainoApp::enterApp(), and nowhere else; for a game, the one in the
     * games' arena if it is this game, or this game built in place of the
     * last one -- so call it through BrainoApp::gameFor(), which forgets the
     * game that was replaced. */
    Game& game(GameInstances& games) const;
};

constexpr uint8_t PLAYABLE_APP_COUNT = 56;
/* Where games from a card run (GUME_CARD_GAMES: every ESP32 board and the
 * Linux card images, and the Android build), two more: Expansions, which
 * lists what the card brought, and the entry with no tile that a card's game
 * is played in. */
#if GUME_CARD_GAMES
#define GUME_SPIKE_SYSTEM_APPS 2
#else
#define GUME_SPIKE_SYSTEM_APPS 0
#endif
constexpr uint8_t SYSTEM_APP_COUNT = 8 + GUME_SPIKE_SYSTEM_APPS;
constexpr uint8_t APP_REGISTRY_COUNT = PLAYABLE_APP_COUNT + SYSTEM_APP_COUNT;

extern const AppDefinition APP_REGISTRY[APP_REGISTRY_COUNT];

constexpr uint8_t playableAppCount() { return PLAYABLE_APP_COUNT; }
const AppDefinition& playableAppAt(uint8_t index);
uint8_t appVisibleCount(Board& board);
/* The games this platform plays well, in registry order: every game on a
 * board with a touchscreen, fewer on a console whose controls cannot draw,
 * drag, tap quickly or type (hal/PlayAbilities.h). */
uint8_t playableHereCount();
const AppDefinition& playableHereAt(uint8_t index);
/* Whether there is any game this console cannot play, built in or on the
 * card: where there is none, Settings has nothing to show or hide. */
bool anyUnplayable();
/* What the admin can tick for a player in Profiles: every game, played here
 * or not, in registry order, then the system apps that are not the admin's
 * alone (About, Nearby, Profiles, Scores), then the games from a card that may
 * be given (WasmShelf::givable()). */
uint8_t playerChoosableCount();
/* An entry with no tile, which nobody is given and no list shows: where a
 * game from a card is played, and Expansions on a console that takes no
 * cards. */
bool neverATile(const AppDefinition& app);
const AppDefinition& playerChoosableAt(uint8_t index);
/* The launcher's apps in the order it shows them: by title, A to Z, skipping
 * any this player does not see, and the games this console cannot play where
 * those are hidden. */
const AppDefinition& appVisibleAt(Board& board, uint8_t filteredIndex);
