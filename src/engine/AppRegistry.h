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
};

struct AppDefinition {
    const AppMetadata* metadata;
    const char* systemId;
    const char* systemTitle;
    const char* systemSubtitle;
    bool alwaysVisible;
    bool followsLayout;
    LauncherIcon systemIcon;
    uint32_t capabilities;
    Game& (*instance)(GameInstances&);

    const char* id() const;
    const char* title() const;
    const char* subtitle() const;
    const char* label() const;
    const char* blurb() const;
    const AppScoreInfo* score() const;
    LauncherIcon icon() const;
    uint8_t launcherIndex() const;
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
    bool visible(Board& board) const;
    Game& game(GameInstances& games) const;
};

constexpr uint8_t PLAYABLE_APP_COUNT = 49;
constexpr uint8_t SYSTEM_APP_COUNT = 7;
constexpr uint8_t APP_REGISTRY_COUNT = PLAYABLE_APP_COUNT + SYSTEM_APP_COUNT;

extern const AppDefinition APP_REGISTRY[APP_REGISTRY_COUNT];

constexpr uint8_t playableAppCount() { return PLAYABLE_APP_COUNT; }
const AppDefinition& playableAppAt(uint8_t index);
uint8_t appVisibleCount(Board& board);
/* What the admin can tick for a player in Profiles: every game, then the
 * system apps that are not the admin's alone (About, Nearby, Profiles,
 * Scores). */
uint8_t playerChoosableCount();
const AppDefinition& playerChoosableAt(uint8_t index);
/* The launcher's apps in the order it shows them: by title, A to Z, skipping
 * any this player does not see. */
const AppDefinition& appVisibleAt(Board& board, uint8_t filteredIndex);
