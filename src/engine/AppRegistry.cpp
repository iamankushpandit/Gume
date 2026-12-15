// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "engine/AppRegistry.h"

#include "games/GameInstances.h"
#include "hal/Board.h"
#include "ui/Lang.h"
#include "ui/LetterRail.h"

namespace {

Game& ticTacToe(GameInstances& games) { return games.ticTacToe; }
Game& memory(GameInstances& games) { return games.memory; }
Game& math(GameInstances& games) { return games.math; }
Game& multiplication(GameInstances& games) { return games.multiplication; }
Game& time(GameInstances& games) { return games.time; }
Game& whackAMole(GameInstances& games) { return games.whackAMole; }
Game& cinnamon(GameInstances& games) { return games.cinnamon; }
Game& microku(GameInstances& games) { return games.microku; }
Game& shapeColor(GameInstances& games) { return games.shapeColor; }
Game& counting(GameInstances& games) { return games.counting; }
Game& money(GameInstances& games) { return games.money; }
Game& fractions(GameInstances& games) { return games.fractions; }
Game& maze(GameInstances& games) { return games.maze; }
Game& sort(GameInstances& games) { return games.sort; }
Game& colorMix(GameInstances& games) { return games.colorMix; }
Game& slidingPuzzle(GameInstances& games) { return games.slidingPuzzle; }
Game& oddOneOut(GameInstances& games) { return games.oddOneOut; }
Game& objectAdd(GameInstances& games) { return games.objectAdd; }
Game& fingerCount(GameInstances& games) { return games.fingerCount; }
Game& sequence(GameInstances& games) { return games.sequence; }
Game& numberLine(GameInstances& games) { return games.numberLine; }
Game& flag(GameInstances& games) { return games.flag; }
Game& states(GameInstances& games) { return games.states; }
Game& trace(GameInstances& games) { return games.trace; }
Game& stateFlag(GameInstances& games) { return games.stateFlag; }
Game& stateMap(GameInstances& games) { return games.stateMap; }
Game& percent(GameInstances& games) { return games.percent; }
Game& greWords(GameInstances& games) { return games.greWords; }
Game& dice(GameInstances& games) { return games.dice; }
Game& coinFlip(GameInstances& games) { return games.coinFlip; }
Game& elements(GameInstances& games) { return games.elements; }
Game& piano(GameInstances& games) { return games.piano; }
Game& chess(GameInstances& games) { return games.chess; }
Game& seaBattle(GameInstances& games) { return games.seaBattle; }
Game& cursive(GameInstances& games) { return games.cursive; }
Game& ludo(GameInstances& games) { return games.ludo; }
Game& backgammon(GameInstances& games) { return games.backgammon; }
Game& go(GameInstances& games) { return games.go; }
Game& space(GameInstances& games) { return games.space; }
Game& roman(GameInstances& games) { return games.roman; }
Game& pencilMath(GameInstances& games) { return games.pencilMath; }
Game& signs(GameInstances& games) { return games.signs; }
Game& circuits(GameInstances& games) { return games.circuits; }
Game& wordSearch(GameInstances& games) { return games.wordSearch; }
Game& mancala(GameInstances& games) { return games.mancala; }
Game& mosaic(GameInstances& games) { return games.mosaic; }
Game& mirabble(GameInstances& games) { return games.mirabble; }
Game& microPoly(GameInstances& games) { return games.microPoly; }
Game& spanish(GameInstances& games) { return games.spanish; }
Game& crossword(GameInstances& games) { return games.crossword; }
Game& botany(GameInstances& games) { return games.botany; }
Game& humanBody(GameInstances& games) { return games.humanBody; }
Game& animals(GameInstances& games) { return games.animals; }
Game& scores(GameInstances& games) { return games.scores; }
Game& profiles(GameInstances& games) { return games.profile; }
Game& settings(GameInstances& games) { return games.settings; }
Game& wifi(GameInstances& games) { return games.wifi; }
Game& about(GameInstances& games) { return games.about; }
Game& systemInfo(GameInstances& games) { return games.systemInfo; }
Game& nearby(GameInstances& games) { return games.nearby; }

AppDefinition metadataCatalogApp(const AppMetadata& metadata, Game& (*instance)(GameInstances&),
                                 bool followsLayout = false) {
    return AppDefinition{&metadata, nullptr, nullptr, nullptr,
                         false, followsLayout, LauncherIcon::About, APP_CAP_NONE, instance};
}

AppDefinition systemApp(const char* id, const char* title, const char* subtitle,
                        LauncherIcon icon, Game& (*instance)(GameInstances&),
                        uint32_t capabilities, bool followsLayout = false) {
    return AppDefinition{nullptr, id, title, subtitle,
                         true, followsLayout, icon, capabilities, instance};
}

}

const AppDefinition APP_REGISTRY[APP_REGISTRY_COUNT] = {
    metadataCatalogApp(memoryAppMetadata(), memory),
    metadataCatalogApp(moneyAppMetadata(), money),
    metadataCatalogApp(flagAppMetadata(), flag),
    metadataCatalogApp(microkuAppMetadata(), microku),
    metadataCatalogApp(numberLineAppMetadata(), numberLine),
    metadataCatalogApp(greWordsAppMetadata(), greWords),
    metadataCatalogApp(traceAppMetadata(), trace),
    metadataCatalogApp(countingAppMetadata(), counting),
    metadataCatalogApp(ticTacToeAppMetadata(), ticTacToe),
    metadataCatalogApp(mathAppMetadata(), math),
    metadataCatalogApp(multiplicationAppMetadata(), multiplication),
    metadataCatalogApp(timeGameAppMetadata(), time),
    metadataCatalogApp(whackAMoleAppMetadata(), whackAMole),
    metadataCatalogApp(cinnamonAppMetadata(), cinnamon),
    metadataCatalogApp(shapeColorAppMetadata(), shapeColor),
    metadataCatalogApp(fractionAppMetadata(), fractions),
    metadataCatalogApp(mazeAppMetadata(), maze),
    metadataCatalogApp(sortAppMetadata(), sort),
    metadataCatalogApp(colorMixAppMetadata(), colorMix),
    metadataCatalogApp(slidingPuzzleAppMetadata(), slidingPuzzle),
    metadataCatalogApp(oddOneOutAppMetadata(), oddOneOut),
    metadataCatalogApp(objectAddAppMetadata(), objectAdd),
    metadataCatalogApp(fingerCountAppMetadata(), fingerCount),
    metadataCatalogApp(sequenceAppMetadata(), sequence),
    metadataCatalogApp(statesAppMetadata(), states),
    metadataCatalogApp(stateFlagAppMetadata(), stateFlag),
    metadataCatalogApp(stateMapAppMetadata(), stateMap),
    metadataCatalogApp(percentCircleAppMetadata(), percent),
    metadataCatalogApp(diceAppMetadata(), dice),
    metadataCatalogApp(coinFlipAppMetadata(), coinFlip),
    metadataCatalogApp(elementsAppMetadata(), elements),
    /* Appended, never inserted: per-profile game visibility is stored by
     * launcher position, so putting a new game anywhere but the end reassigns
     * everyone's hidden-game choices. `true` is followsLayout -- the first
     * playable app to honour the owner's orientation, which also gives it the
     * raw renderer instead of the fixed 320x240 canvas. */
    metadataCatalogApp(pianoAppMetadata(), piano, true),
    metadataCatalogApp(chessAppMetadata(), chess, true),
    /* No followsLayout on these four: they keep the fixed canvas, which
     * upscales on a bigger panel, and play in portrait on its turned twin
     * (Game::playsInPortrait()) -- the panel beside the board moves under it. */
    metadataCatalogApp(seaBattleAppMetadata(), seaBattle),
    metadataCatalogApp(cursiveAppMetadata(), cursive),
    metadataCatalogApp(ludoAppMetadata(), ludo),
    metadataCatalogApp(backgammonAppMetadata(), backgammon),
    metadataCatalogApp(goAppMetadata(), go),
    /* Appended, as everything after Elements has been: per-profile game
     * visibility is stored by launcher position, so inserting one anywhere but
     * the end silently reassigns every player's hidden-game choices. */
    metadataCatalogApp(spaceAppMetadata(), space),
    metadataCatalogApp(romanAppMetadata(), roman),
    metadataCatalogApp(pencilMathAppMetadata(), pencilMath),
    metadataCatalogApp(signAppMetadata(), signs),
    metadataCatalogApp(circuitsAppMetadata(), circuits),
    metadataCatalogApp(wordSearchAppMetadata(), wordSearch),
    /* Landscape only: a mancala board is two long rows. */
    metadataCatalogApp(mancalaAppMetadata(), mancala),
    metadataCatalogApp(mosaicAppMetadata(), mosaic),
    /* Landscape only, like Ludo: a square board and a panel beside it. */
    metadataCatalogApp(mirabbleAppMetadata(), mirabble),
    /* Landscape only, like Ludo: a square board and a panel beside it. */
    metadataCatalogApp(microPolyAppMetadata(), microPoly),
    metadataCatalogApp(spanishAppMetadata(), spanish),
    /* Landscape only: the grid, the clue beside it and the tiles under both. */
    metadataCatalogApp(crosswordAppMetadata(), crossword),
    metadataCatalogApp(botanyAppMetadata(), botany),
    metadataCatalogApp(humanBodyAppMetadata(), humanBody),
    metadataCatalogApp(animalsAppMetadata(), animals),
    /* Follows layout: every rect is measured against the live panel, and the
     * practice chart is the one screen here that is better tall. */
    systemApp("scores", "Scores", "Best & worst.", LauncherIcon::Scores, scores,
              APP_CAP_SCORES, true),
    systemApp("settings", "Settings", "Device prefs.", LauncherIcon::Settings, settings,
              APP_CAP_DEVICE_STATUS | APP_CAP_DEVICE_SETTINGS | APP_CAP_FACTORY_RESET |
              APP_CAP_ADMIN_ONLY),
    systemApp("wifi", "Wi-Fi", "Network & time.", LauncherIcon::WiFi, wifi,
              APP_CAP_DEVICE_STATUS | APP_CAP_NETWORK | APP_CAP_ADMIN_ONLY),
    systemApp("profiles", "Profiles", "Switch player.", LauncherIcon::Profiles, profiles,
              APP_CAP_PROFILES, true),
    systemApp("systeminfo", "System Info", "Device status.", LauncherIcon::SystemInfo, systemInfo,
              APP_CAP_DEVICE_STATUS | APP_CAP_DIAGNOSTICS | APP_CAP_ADMIN_ONLY, true),
    systemApp("about", "About", "Company info.", LauncherIcon::About, about,
              APP_CAP_DEVICE_STATUS),
    systemApp("nearby", "Nearby", "Who else is here.", LauncherIcon::Nearby, nearby,
              APP_CAP_DEVICE_STATUS | APP_CAP_DEVICE_SETTINGS, true),
};

const char* AppDefinition::id() const {
    if (metadata != nullptr) {
        return metadata->id;
    }
    return metadata != nullptr ? metadata->id : systemId;
}

const char* AppDefinition::title() const {
    return metadata != nullptr ? metadata->title : systemTitle;
}

const char* AppDefinition::subtitle() const {
    return metadata != nullptr ? metadata->subtitle : systemSubtitle;
}

const char* AppDefinition::label() const {
    return metadata != nullptr ? metadata->label : systemTitle;
}

const char* AppDefinition::blurb() const {
    return metadata != nullptr ? metadata->blurb : systemSubtitle;
}

const AppScoreInfo* AppDefinition::score() const {
    return metadata != nullptr ? metadata->score : nullptr;
}

LauncherIcon AppDefinition::icon() const {
    return metadata != nullptr ? metadata->icon : systemIcon;
}

uint8_t AppDefinition::launcherIndex() const {
    return metadata != nullptr ? metadata->launcherIndex : 0xFF;
}

/* A system app is off by default: a player sees About, Nearby, Profiles or
 * Scores only once the admin has ticked it for them. See visible(). */
bool AppDefinition::defaultVisible() const {
    return metadata != nullptr && metadata->defaultVisible;
}

bool AppDefinition::hasCapability(uint32_t capability) const {
    return capability == APP_CAP_NONE || (capabilities & capability) == capability;
}

bool AppDefinition::isCatalogApp() const {
    return metadata != nullptr;
}

bool AppDefinition::adminOnly() const {
    return (capabilities & APP_CAP_ADMIN_ONLY) != 0;
}

/* Both reads are RAM mirrors in Board, so this is cheap enough for the
 * runtime to ask every frame (it does, for the gear: Ui::setSettingsShown). */
bool AppDefinition::availableTo(Board& board) const {
    return !adminOnly() || board.isAdminProfile(board.activeProfile());
}

/* Who sees what on the launcher. The admin sees every system app; Settings,
 * Wi-Fi and System Info are the admin's alone (availableTo()); and About,
 * Nearby, Profiles and Scores are hidden from every other player until the
 * admin ticks them in that player's games list, the way a game is. A player
 * still reaches Profiles without its tile -- the name in the launcher's
 * header opens it -- because that is the way to change who is playing. */
bool AppDefinition::visible(Board& board) const {
    if (!availableTo(board)) return false;
    if (metadata == nullptr && (adminOnly() || board.isAdminProfile(board.activeProfile()))) {
        return true;
    }
    /* Guest sees every game (Board::gameVisible()), but no system app: its
     * ticks are dropped like every Guest write, so none could be given. */
    if (metadata == nullptr && board.isGuest()) return false;
    return board.gameVisible(visibilityKey(), defaultVisible());
}

uint8_t playerChoosableCount() {
    uint8_t n = PLAYABLE_APP_COUNT;
    for (uint8_t i = PLAYABLE_APP_COUNT; i < APP_REGISTRY_COUNT; ++i) {
        if (!APP_REGISTRY[i].adminOnly()) ++n;
    }
    return n;
}

const AppDefinition& playerChoosableAt(uint8_t index) {
    if (index < PLAYABLE_APP_COUNT) return APP_REGISTRY[index];
    uint8_t k = PLAYABLE_APP_COUNT;
    for (uint8_t i = PLAYABLE_APP_COUNT; i < APP_REGISTRY_COUNT; ++i) {
        if (APP_REGISTRY[i].adminOnly()) continue;
        if (k == index) return APP_REGISTRY[i];
        ++k;
    }
    return APP_REGISTRY[APP_REGISTRY_COUNT - 1];
}

Game& AppDefinition::game(GameInstances& games) const {
    return instance(games);
}

const AppDefinition& playableAppAt(uint8_t index) {
    return APP_REGISTRY[index];
}

namespace {
/* The launcher's order: the games by title, A to Z, and then the system
 * apps by title -- About, Settings and the rest are reached from the gear at
 * the foot of the A-Z rail, and a launcher that opened on About opened on the
 * wrong thing. The registry's own order
 * -- each game's launcher index -- is the game's identity (kept games, the
 * catalogue checks) and no longer where its tile is; with fifty games, and
 * more to come off a card, a list in the order the games were written is a
 * list nobody can find anything in. A to Z in the language the screens are
 * in: the translated titles' order is worked out when the firmware is built
 * (Lang::sortRank()), because no board knows how Hindi sorts. Titles change
 * only with the language, so the order is worked out once for each, in
 * place, with no allocation. */
uint8_t s_byTitle[APP_REGISTRY_COUNT];
Lang::Id s_byTitleIn = Lang::Id::Count;   // the language it was worked out in

const uint8_t* byTitle() {
    if (s_byTitleIn == Lang::current()) return s_byTitle;
    s_byTitleIn = Lang::current();
    int16_t rank[APP_REGISTRY_COUNT];
    uint16_t letter;
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        rank[i] = Lang::sortRank(APP_REGISTRY[i].title(), letter);
    }
    const auto before = [&rank](uint8_t a, uint8_t b) {
        const bool game = APP_REGISTRY[a].isCatalogApp();
        if (game != APP_REGISTRY[b].isCatalogApp()) return game;
        if (rank[a] >= 0 && rank[b] >= 0) return rank[a] < rank[b];
        return LetterRail::compareTitles(APP_REGISTRY[a].title(), APP_REGISTRY[b].title()) < 0;
    };
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        uint8_t j = i;
        while (j > 0 && before(i, s_byTitle[j - 1])) {
            s_byTitle[j] = s_byTitle[j - 1];
            --j;
        }
        s_byTitle[j] = i;
    }
    return s_byTitle;
}
}  // namespace

uint8_t appVisibleCount(Board& board) {
    uint8_t count = 0;
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        if (APP_REGISTRY[i].visible(board)) {
            ++count;
        }
    }
    return count;
}

const AppDefinition& appVisibleAt(Board& board, uint8_t filteredIndex) {
    const uint8_t* order = byTitle();
    uint8_t visibleIndex = 0;
    for (uint8_t k = 0; k < APP_REGISTRY_COUNT; ++k) {
        const AppDefinition& app = APP_REGISTRY[order[k]];
        if (!app.visible(board)) {
            continue;
        }
        if (visibleIndex == filteredIndex) {
            return app;
        }
        ++visibleIndex;
    }
    return APP_REGISTRY[APP_REGISTRY_COUNT - 1];
}
