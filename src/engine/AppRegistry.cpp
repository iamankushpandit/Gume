// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "engine/AppRegistry.h"
#include "GameBuild.h"
#include "engine/GameNeeds.h"
#include "engine/UnplayableGames.h"
#include "engine/GroupGames.h"

#include "games/GameInstances.h"
#include "hal/Board.h"
#include "hal/PlayAbilities.h"
#include "ui/Lang.h"
#include "ui/LetterRail.h"
#if GUME_CARD_GAMES
#include <string.h>

#include "wasm/ExpansionsApp.h"
#include "wasm/WasmApp.h"
#include "wasm/WasmFiles.h"
#include "wasm/WasmShelf.h"
#endif

namespace {

/* What stands where a game's code was left out of this image. Nothing opens
 * it: such a game is refused before it is entered (AppDefinition::refusal()). */
class AbsentGame final : public Game {
public:
    const char* title() const override { return ""; }
    void begin(GameHost&) override {}
    void update(GameHost&, const TouchPoint&) override {}
};
/* One for all of them: a static inside Seat<> is one for each game left out,
 * sixteen bytes of RAM apiece on a board. */
inline Game& absentGame() {
    static AbsentGame absent;
    return absent;
}

/* A game's place in the arena -- or, for a game this image leaves out, none:
 * the second form never names the game's constructor, so nothing of the game
 * is linked. */
template <class T, bool Built> struct Seat {
    static Game& in(GameInstances& games) { return games.playable.use<T>(); }
};
template <class T> struct Seat<T, false> {
    static Game& in(GameInstances&) { return absentGame(); }
};

Game& ticTacToe(GameInstances& games) { return Seat<TicTacToeGame, GameBuild::has("tictactoe")>::in(games); }
Game& memory(GameInstances& games) { return Seat<MemoryGame, GameBuild::has("memory")>::in(games); }
Game& math(GameInstances& games) { return Seat<MathGame, GameBuild::has("math")>::in(games); }
Game& multiplication(GameInstances& games) { return Seat<MultiplicationGame, GameBuild::has("multiply")>::in(games); }
Game& time(GameInstances& games) { return Seat<TimeGame, GameBuild::has("time")>::in(games); }
Game& whackAMole(GameInstances& games) { return Seat<WhackAMoleGame, GameBuild::has("whack")>::in(games); }
Game& cinnamon(GameInstances& games) { return Seat<CinnamonGame, GameBuild::has("cinnamon")>::in(games); }
Game& microku(GameInstances& games) { return Seat<MicrokuGame, GameBuild::has("microku")>::in(games); }
Game& shapeColor(GameInstances& games) { return Seat<ShapeColorGame, GameBuild::has("shapecolor")>::in(games); }
Game& counting(GameInstances& games) { return Seat<CountingGame, GameBuild::has("counting")>::in(games); }
Game& money(GameInstances& games) { return Seat<MoneyGame, GameBuild::has("money")>::in(games); }
Game& fractions(GameInstances& games) { return Seat<FractionGame, GameBuild::has("fractions")>::in(games); }
Game& maze(GameInstances& games) { return Seat<MazeGame, GameBuild::has("maze")>::in(games); }
Game& sort(GameInstances& games) { return Seat<SortGame, GameBuild::has("sort")>::in(games); }
Game& colorMix(GameInstances& games) { return Seat<ColorMixGame, GameBuild::has("colormix")>::in(games); }
Game& slidingPuzzle(GameInstances& games) { return Seat<SlidingPuzzleGame, GameBuild::has("slide")>::in(games); }
Game& oddOneOut(GameInstances& games) { return Seat<OddOneOutGame, GameBuild::has("oddone")>::in(games); }
Game& objectAdd(GameInstances& games) { return Seat<ObjectAddGame, GameBuild::has("shapearith")>::in(games); }
Game& fingerCount(GameInstances& games) { return Seat<FingerCountGame, GameBuild::has("fingers")>::in(games); }
Game& sequence(GameInstances& games) { return Seat<SequenceGame, GameBuild::has("calendar")>::in(games); }
Game& numberLine(GameInstances& games) { return Seat<NumberLineGame, GameBuild::has("numberline")>::in(games); }
Game& flag(GameInstances& games) { return Seat<FlagGame, GameBuild::has("flags")>::in(games); }
Game& states(GameInstances& games) { return Seat<StatesGame, GameBuild::has("states")>::in(games); }
Game& trace(GameInstances& games) { return Seat<TraceGame, GameBuild::has("trace")>::in(games); }
Game& stateFlag(GameInstances& games) { return Seat<StateFlagGame, GameBuild::has("stateflags")>::in(games); }
Game& stateMap(GameInstances& games) { return Seat<StateMapGame, GameBuild::has("statemaps")>::in(games); }
Game& percent(GameInstances& games) { return Seat<PercentCircleGame, GameBuild::has("percent")>::in(games); }
Game& greWords(GameInstances& games) { return Seat<GreWordsGame, GameBuild::has("grewords")>::in(games); }
Game& dice(GameInstances& games) { return Seat<DiceGame, GameBuild::has("dice")>::in(games); }
Game& coinFlip(GameInstances& games) { return Seat<CoinFlipGame, GameBuild::has("coinflip")>::in(games); }
Game& elements(GameInstances& games) { return Seat<ElementsGame, GameBuild::has("elements")>::in(games); }
Game& piano(GameInstances& games) { return Seat<PianoGame, GameBuild::has("piano")>::in(games); }
Game& chess(GameInstances& games) { return Seat<ChessGame, GameBuild::has("chess")>::in(games); }
Game& seaBattle(GameInstances& games) { return Seat<SeaBattleGame, GameBuild::has("seabattle")>::in(games); }
Game& cursive(GameInstances& games) { return Seat<CursiveGame, GameBuild::has("cursive")>::in(games); }
Game& ludo(GameInstances& games) { return Seat<LudoGame, GameBuild::has("ludo")>::in(games); }
Game& backgammon(GameInstances& games) { return Seat<BackgammonGame, GameBuild::has("backgammon")>::in(games); }
Game& go(GameInstances& games) { return Seat<GoGame, GameBuild::has("go")>::in(games); }
Game& space(GameInstances& games) { return Seat<SpaceGame, GameBuild::has("space")>::in(games); }
Game& roman(GameInstances& games) { return Seat<RomanGame, GameBuild::has("roman")>::in(games); }
Game& pencilMath(GameInstances& games) { return Seat<PencilMathGame, GameBuild::has("pencilmath")>::in(games); }
Game& signs(GameInstances& games) { return Seat<SignGame, GameBuild::has("signs")>::in(games); }
Game& circuits(GameInstances& games) { return Seat<CircuitsGame, GameBuild::has("circuits")>::in(games); }
Game& wordSearch(GameInstances& games) { return Seat<WordSearchGame, GameBuild::has("wordsearch")>::in(games); }
Game& mancala(GameInstances& games) { return Seat<MancalaGame, GameBuild::has("mancala")>::in(games); }
Game& mosaic(GameInstances& games) { return Seat<MosaicGame, GameBuild::has("mosaic")>::in(games); }
Game& mirabble(GameInstances& games) { return Seat<MirabbleGame, GameBuild::has("mirabble")>::in(games); }
Game& microPoly(GameInstances& games) { return Seat<MicroPolyGame, GameBuild::has("micropoly")>::in(games); }
Game& spanish(GameInstances& games) { return Seat<SpanishGame, GameBuild::has("spanish")>::in(games); }
Game& crossword(GameInstances& games) { return Seat<CrosswordGame, GameBuild::has("crossword")>::in(games); }
Game& botany(GameInstances& games) { return Seat<BotanyGame, GameBuild::has("botany")>::in(games); }
Game& humanBody(GameInstances& games) { return Seat<HumanBodyGame, GameBuild::has("humanbody")>::in(games); }
Game& animals(GameInstances& games) { return Seat<AnimalsGame, GameBuild::has("animals")>::in(games); }
Game& mixBag(GameInstances& games) { return Seat<MixBagGame, GameBuild::has("mixbag")>::in(games); }
Game& bodySystems(GameInstances& games) { return Seat<BodySystemsGame, GameBuild::has("bodysystems")>::in(games); }
Game& likho(GameInstances& games) { return Seat<LikhoGame, GameBuild::has("likho")>::in(games); }
/* All but Profiles are built in the arena as they are opened (engine/ScreenArena.h),
 * so for them game() constructs a fresh screen: it is called once per visit,
 * by BrainoApp::enterApp(), and leaveActiveGame() destroys it. */
Game& scores(GameInstances& games) { return games.systemScreens.open<ScoresApp>(); }
Game& progress(GameInstances& games) { return games.systemScreens.open<ProgressApp>(); }
Game& profiles(GameInstances& games) { return games.profile; }
Game& settings(GameInstances& games) { return games.systemScreens.open<SettingsApp>(); }
Game& wifi(GameInstances& games) { return games.systemScreens.open<WifiApp>(); }
Game& about(GameInstances& games) { return games.systemScreens.open<AboutApp>(); }
Game& systemInfo(GameInstances& games) { return games.systemScreens.open<SystemInfoApp>(); }
Game& nearby(GameInstances& games) { return games.systemScreens.open<NearbyApp>(); }
#if GUME_CARD_GAMES
Game& wasmApps(GameInstances&) { return wasmApp(); }
Game& expansions(GameInstances&) { return expansionsApp(); }
#endif

constexpr AppDefinition metadataCatalogApp(const AppMetadata& metadata, Game& (*instance)(GameInstances&),
                                 bool followsLayout = false) {
    return AppDefinition{&metadata, nullptr, nullptr, nullptr,
                         false, followsLayout, LauncherIcon::About, APP_CAP_NONE, instance};
}

static_assert(APP_CAP_ADMIN_ONLY <= 0xFF, "an app's capabilities are kept in a byte");

constexpr AppDefinition systemApp(const char* id, const char* title, const char* subtitle,
                        LauncherIcon icon, Game& (*instance)(GameInstances&),
                        uint8_t capabilities, bool followsLayout = false) {
    return AppDefinition{nullptr, id, title, subtitle,
                         true, followsLayout, icon, capabilities, instance};
}

}

/* constexpr, so that a row that is not a constant does not compile: one such
 * row and the whole table is in RAM again. */
constexpr const AppDefinition APP_REGISTRY[APP_REGISTRY_COUNT] = {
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
    metadataCatalogApp(mixBagAppMetadata(), mixBag),
    metadataCatalogApp(bodySystemsAppMetadata(), bodySystems),
    metadataCatalogApp(likhoAppMetadata(), likho),
    /* Follows layout: every rect is measured against the live panel, and the
     * practice chart is the one screen here that is better tall. */
    systemApp("scores", "Scores", "Best & worst.", LauncherIcon::Scores, scores,
              APP_CAP_SCORES, true),
    /* How each player is getting on: the administrator's alone, so no tile,
     * no search result and no way in for anybody else. */
    systemApp("progress", "Progress", "Only for you.", LauncherIcon::Progress, progress,
              APP_CAP_SCORES | APP_CAP_ADMIN_ONLY),
    systemApp("settings", "Settings", "Device prefs.", LauncherIcon::Settings, settings,
              APP_CAP_DEVICE_STATUS | APP_CAP_DEVICE_SETTINGS | APP_CAP_FACTORY_RESET |
              APP_CAP_ADMIN_ONLY),
    systemApp("wifi", "Wi-Fi", "Network & time.", LauncherIcon::WiFi, wifi,
              APP_CAP_DEVICE_STATUS | APP_CAP_NETWORK | APP_CAP_ADMIN_ONLY),
    systemApp("profiles", "Profiles", "Change profile.", LauncherIcon::Profiles, profiles,
              APP_CAP_PROFILES, true),
    systemApp("systeminfo", "System Info", "Device status.", LauncherIcon::SystemInfo, systemInfo,
              APP_CAP_DEVICE_STATUS | APP_CAP_DIAGNOSTICS | APP_CAP_ADMIN_ONLY, true),
    systemApp("about", "About", "What Braino! is.", LauncherIcon::About, about,
              APP_CAP_DEVICE_STATUS),
    systemApp("nearby", "Nearby", "Who else is here.", LauncherIcon::Nearby, nearby,
              APP_CAP_DEVICE_STATUS | APP_CAP_DEVICE_SETTINGS, true),
#if GUME_CARD_GAMES
    /* SPIKE: the same id as the console's `wasm` command launches, which is
     * what NearbyPlay recognises. */
    systemApp("wasm", "Apps", "From the card.", LauncherIcon::About, wasmApps, APP_CAP_DEVICE_STATUS),
    /* What the card brought: a list, which launches nothing. The
     * administrator's until given, like About and Scores. Its subtitle is
     * marked for translation here, as its title is on the screen itself:
     * the catalogue of strings reads this table without the entries that
     * only some images have. */
    systemApp("expansions", "Expansions", Lang::key("Games from a card."), LauncherIcon::Expansions,
              expansions, APP_CAP_NONE, true),
#endif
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

uint8_t AppDefinition::version() const {
    return metadata != nullptr ? metadata->version : 0;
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

bool AppDefinition::playableHere() const {
    if (refusal() != nullptr) return false;
    return (needs() & ~PlayAbilities::provided()) == 0;
}

uint8_t AppDefinition::needs() const {
#if GUME_CARD_GAMES
    if (WasmShelf::holds(*this)) return WasmShelf::needsOf(*this);
#endif
    return metadata == nullptr ? 0 : GameNeeds::of(id());
}

const char* AppDefinition::refusal([[maybe_unused]] bool administrator) const {
#if GUME_CARD_GAMES
    if (WasmShelf::holds(*this)) return WasmShelf::refusalOf(*this, administrator);
#endif
    if (!built()) return Lang::key("It was removed to optimize this console.");
    return nullptr;
}

bool AppDefinition::built() const {
#if GUME_CARD_GAMES
    /* A card game's code is its own file's, whatever its folder is called. */
    if (WasmShelf::holds(*this)) return true;
#endif
    return metadata == nullptr || GameBuild::has(id());
}

uint8_t playableHereCount() {
    uint8_t n = 0;
    for (uint8_t i = 0; i < PLAYABLE_APP_COUNT; ++i) {
        if (APP_REGISTRY[i].playableHere()) ++n;
    }
    return n;
}

const AppDefinition& playableHereAt(uint8_t index) {
    uint8_t k = 0;
    for (uint8_t i = 0; i < PLAYABLE_APP_COUNT; ++i) {
        if (!APP_REGISTRY[i].playableHere()) continue;
        if (k == index) return APP_REGISTRY[i];
        ++k;
    }
    return APP_REGISTRY[0];
}

/* Who sees what on the launcher. The admin sees every system app; Settings,
 * Wi-Fi and System Info are the admin's alone (availableTo()); and About,
 * Nearby, Profiles and Scores are hidden from every other player until the
 * admin ticks them in that player's games list, the way a game is. A player
 * still reaches Profiles without its tile -- the name in the launcher's
 * header opens it -- because that is the way to change who is playing. */
bool AppDefinition::visible(Board& board) const {
    if (!availableTo(board)) return false;
#if GUME_CARD_GAMES
    /* SPIKE: no tile. Each app has a tile of its own (WasmShelf); the `wasm`
     * entry is what the serial console's `wasm <name>` opens. And what the
     * card brought, on a console that takes none: nothing to list. */
    if (neverATile(*this)) return false;
    /* A game from a card is the administrator's until the administrator
     * gives it to a player (the owner's decision, 2026-12-21): nobody else
     * sees it before that, and Guest, who can be given nothing, never does.
     * The rule is CardGrant's, and opening the game asks the same one. */
    if (WasmShelf::holds(*this)) return WasmShelf::givenTo(board, *this);
#endif
    if (metadata == nullptr && (adminOnly() || board.isAdminProfile(board.activeProfile()))) {
        return true;
    }
    /* Guest sees every game (Board::gameVisible()), but no system app: its
     * ticks are dropped like every Guest write, so none could be given. */
    if (metadata == nullptr && board.isGuest()) return false;
    return board.gameVisible(visibilityKey(), defaultVisible());
}

/* An entry that is never a tile and so is nobody's to be given: the one the
 * serial console's `wasm <name>` opens, and Expansions on a console that
 * takes no cards (WasmFiles::takesCards(), constant for the run), so the
 * tour's page of apps and every player's games list leave it out as the
 * launcher does. */
bool neverATile(const AppDefinition& app) {
#if GUME_CARD_GAMES
    if (app.systemId == nullptr) return false;
    if (strcmp(app.systemId, "wasm") == 0) return true;
    return strcmp(app.systemId, "expansions") == 0 && !WasmFiles::takesCards();
#else
    (void)app;
    return false;
#endif
}

uint8_t playerChoosableCount() {
    uint8_t n = PLAYABLE_APP_COUNT;
    for (uint8_t i = PLAYABLE_APP_COUNT; i < APP_REGISTRY_COUNT; ++i) {
        if (!APP_REGISTRY[i].adminOnly() && !neverATile(APP_REGISTRY[i])) ++n;
    }
#if GUME_CARD_GAMES
    /* The card's games after everything of the console's, so no index of
     * the console's own moves when a card comes or goes. Only one that may
     * be given: a tick for a game the console refuses would be a tick for
     * whatever its file is later. */
    n = static_cast<uint8_t>(n + WasmShelf::givableCount());
#endif
    return n;
}

const AppDefinition& playerChoosableAt(uint8_t index) {
    const uint8_t games = PLAYABLE_APP_COUNT;
    if (index < games) return APP_REGISTRY[index];
    uint8_t k = games;
    for (uint8_t i = PLAYABLE_APP_COUNT; i < APP_REGISTRY_COUNT; ++i) {
        if (APP_REGISTRY[i].adminOnly() || neverATile(APP_REGISTRY[i])) continue;
        if (k == index) return APP_REGISTRY[i];
        ++k;
    }
#if GUME_CARD_GAMES
    if (index >= k && index - k < WasmShelf::givableCount()) {
        return WasmShelf::givableAt(static_cast<uint8_t>(index - k));
    }
#endif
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

#if GUME_CARD_GAMES
namespace {
/* SPIKE: the registry's order with the apps discovery found merged in by
 * title -- a game from the card sits among the firmware's games where its
 * name puts it. Built again when the language or the shelf changes. */
constexpr uint8_t ALL_MAX = APP_REGISTRY_COUNT + WasmShelf::MAX;
const AppDefinition** s_all = nullptr;   // WasmShelf's: static RAM has no room
uint8_t s_allCount = 0;
Lang::Id s_allIn = Lang::Id::Count;
uint32_t s_allGen = 0xFFFFFFFFu;

bool titleBefore(const AppDefinition& a, const AppDefinition& b) {
    const bool game = a.isCatalogApp();
    if (game != b.isCatalogApp()) return game;
    uint16_t letter;
    const int16_t ra = Lang::sortRank(a.title(), letter);
    const int16_t rb = Lang::sortRank(b.title(), letter);
    if (ra >= 0 && rb >= 0) return ra < rb;
    return LetterRail::compareTitles(a.title(), b.title()) < 0;
}

void orderAll() {
    const uint8_t* order = byTitle();
    if (s_all == nullptr) s_all = WasmShelf::orderBuffer(ALL_MAX);
    if (s_all == nullptr) return;
    if (s_allIn == Lang::current() && s_allGen == WasmShelf::generation()) return;
    s_allIn = Lang::current();
    s_allGen = WasmShelf::generation();
    s_allCount = 0;
    for (uint8_t k = 0; k < APP_REGISTRY_COUNT; ++k) s_all[s_allCount++] = &APP_REGISTRY[order[k]];
    for (uint8_t i = 0; i < WasmShelf::count() && s_allCount < ALL_MAX; ++i) {
        const AppDefinition* app = &WasmShelf::at(i);
        uint8_t j = s_allCount++;
        while (j > 0 && titleBefore(*app, *s_all[j - 1])) {
            s_all[j] = s_all[j - 1];
            --j;
        }
        s_all[j] = app;
    }
}
}  // namespace
#endif

namespace {
UnplayableGames::Known<APP_REGISTRY_COUNT> s_unplayable;

const UnplayableGames::Known<APP_REGISTRY_COUNT>& unplayable() {
    s_unplayable.learn([](uint8_t i) { return APP_REGISTRY[i].playableHere(); });
    return s_unplayable;
}

/* What the launcher lists for the active player: what they see, less the
 * games this console cannot play where the administrator hides those. */
bool onLauncher(Board& board, const AppDefinition& app) {
    const bool builtIn = &app >= APP_REGISTRY && &app < APP_REGISTRY + APP_REGISTRY_COUNT;
    const bool played = builtIn ? !unplayable().holds(static_cast<uint8_t>(&app - APP_REGISTRY))
                                : app.playableHere();
    return UnplayableGames::listed(played, board.unplayableShown()) && app.visible(board);
}
}  // namespace

bool anyUnplayable() {
    if (unplayable().any()) return true;
#if GUME_CARD_GAMES
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        if (!WasmShelf::at(i).playableHere()) return true;
    }
#endif
    return false;
}

/* The group games' tile is before them all, whoever is playing. */
uint8_t appVisibleCount(Board& board) {
    uint8_t count = GroupGames::tile() != nullptr ? 1 : 0;
#if GUME_CARD_GAMES
    orderAll();
    if (s_all != nullptr) {
        for (uint8_t k = 0; k < s_allCount; ++k) {
            if (onLauncher(board, *s_all[k])) ++count;
        }
        return count;
    }
#endif
    for (uint8_t i = 0; i < APP_REGISTRY_COUNT; ++i) {
        if (onLauncher(board, APP_REGISTRY[i])) {
            ++count;
        }
    }
    return count;
}

const AppDefinition& appVisibleAt(Board& board, uint8_t filteredIndex) {
    if (const AppDefinition* group = GroupGames::tile()) {
        if (filteredIndex == 0) return *group;
        --filteredIndex;
    }
#if GUME_CARD_GAMES
    orderAll();
    uint8_t seen = 0;
    for (uint8_t k = 0; s_all != nullptr && k < s_allCount; ++k) {
        if (!onLauncher(board, *s_all[k])) continue;
        if (seen == filteredIndex) return *s_all[k];
        ++seen;
    }
#endif
    const uint8_t* order = byTitle();
    uint8_t visibleIndex = 0;
    for (uint8_t k = 0; k < APP_REGISTRY_COUNT; ++k) {
        const AppDefinition& app = APP_REGISTRY[order[k]];
        if (!onLauncher(board, app)) {
            continue;
        }
        if (visibleIndex == filteredIndex) {
            return app;
        }
        ++visibleIndex;
    }
    return APP_REGISTRY[APP_REGISTRY_COUNT - 1];
}
