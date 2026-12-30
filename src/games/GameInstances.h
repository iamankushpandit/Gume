// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "games/AboutApp.h"
#include "games/CinnamonGame.h"
#include "games/ColorMixGame.h"
#include "games/CoinFlipGame.h"
#include "games/CountingGame.h"
#include "games/DiceGame.h"
#include "games/ElementsGame.h"
#include "games/FingerCountGame.h"
#include "games/FlagGame.h"
#include "games/FractionGame.h"
#include "games/GreWordsGame.h"
#include "games/MathGame.h"
#include "games/MazeGame.h"
#include "games/MemoryGame.h"
#include "games/MicrokuGame.h"
#include "games/MoneyGame.h"
#include "games/MultiplicationGame.h"
#include "games/NearbyApp.h"
#include "games/NumberLineGame.h"
#include "games/ObjectAddGame.h"
#include "games/OddOneOutGame.h"
#include "games/PianoGame.h"
#include "games/ChessGame.h"
#include "games/SeaBattleGame.h"
#include "games/CursiveGame.h"
#include "games/LikhoGame.h"
#include "games/LudoGame.h"
#include "games/MancalaGame.h"
#include "games/BackgammonGame.h"
#include "games/GoGame.h"
#include "games/MosaicGame.h"
#include "games/PercentCircleGame.h"
#include "games/RomanGame.h"
#include "games/PencilMathGame.h"
#include "games/MirabbleGame.h"
#include "games/MicroPolyGame.h"
#include "games/ProfileApp.h"
#include "games/ProgressApp.h"
#include "games/ScoresApp.h"
#include "games/SequenceGame.h"
#include "games/SettingsApp.h"
#include "games/ShapeColorGame.h"
#include "games/SignGame.h"
#include "games/CircuitsGame.h"
#include "games/WordSearchGame.h"
#include "games/SlidingPuzzleGame.h"
#include "games/SortGame.h"
#include "games/BotanyGame.h"
#include "games/SpaceGame.h"
#include "games/SpanishGame.h"
#include "games/CrosswordGame.h"
#include "games/HumanBodyGame.h"
#include "games/AnimalsGame.h"
#include "games/MixBagGame.h"
#include "games/BodySystemsGame.h"
#include "games/StateFlagGame.h"
#include "games/StateMapGame.h"
#include "games/StatesGame.h"
#include "games/SystemInfoApp.h"
#include "games/TicTacToeGame.h"
#include "games/TimeGame.h"
#include "games/TraceGame.h"
#include "games/WifiApp.h"
#include "games/WhackAMoleGame.h"
#include "engine/ScreenArena.h"

/* The system screens that live in the SystemScreens arena while open, and only
 * then: see engine/ScreenArena.h. The launcher, the player picker (ProfileApp)
 * and the lock screen stay resident. */
namespace SystemScreens {
template <class T> constexpr size_t biggest() { return sizeof(T); }
/* The rest is worked out once and kept: asked for twice a level, 55 games
 * are 2^53 calls, which GCC remembers its way out of and Clang -- the
 * Android build -- gives up on. */
template <class T, class U, class... R> constexpr size_t biggest() {
    const size_t rest = biggest<U, R...>();
    return sizeof(T) > rest ? sizeof(T) : rest;
}
template <class T> constexpr size_t strictest() { return alignof(T); }
template <class T, class U, class... R> constexpr size_t strictest() {
    const size_t rest = strictest<U, R...>();
    return alignof(T) > rest ? alignof(T) : rest;
}
#define BRAINO_SYSTEM_SCREENS SettingsApp, WifiApp, ScoresApp, ProgressApp, AboutApp, SystemInfoApp, NearbyApp
constexpr size_t SIZE = biggest<BRAINO_SYSTEM_SCREENS>();
constexpr size_t ALIGN = strictest<BRAINO_SYSTEM_SCREENS>();
#undef BRAINO_SYSTEM_SCREENS
using Arena = ScreenArena<Game, SIZE, ALIGN>;
}  // namespace SystemScreens

/* Every playable game, in an arena of its own: only the game open, or the
 * last one left, takes RAM. See engine/ScreenArena.h. */
namespace PlayableGames {
#define BRAINO_PLAYABLE_GAMES \
    TicTacToeGame, MemoryGame, MathGame, MultiplicationGame, \
    TimeGame, WhackAMoleGame, CinnamonGame, MicrokuGame, \
    ShapeColorGame, CountingGame, MoneyGame, FractionGame, \
    MazeGame, SortGame, ColorMixGame, SlidingPuzzleGame, \
    OddOneOutGame, ObjectAddGame, FingerCountGame, SequenceGame, \
    NumberLineGame, FlagGame, StatesGame, TraceGame, \
    StateFlagGame, StateMapGame, PercentCircleGame, GreWordsGame, \
    DiceGame, CoinFlipGame, ElementsGame, PianoGame, \
    ChessGame, SeaBattleGame, CursiveGame, LudoGame, \
    BackgammonGame, GoGame, SpaceGame, RomanGame, \
    PencilMathGame, SignGame, CircuitsGame, WordSearchGame, \
    MancalaGame, MosaicGame, MirabbleGame, MicroPolyGame, \
    SpanishGame, CrosswordGame, BotanyGame, HumanBodyGame, \
    AnimalsGame, \
    MixBagGame, BodySystemsGame, LikhoGame
constexpr size_t SIZE = SystemScreens::biggest<BRAINO_PLAYABLE_GAMES>();
constexpr size_t ALIGN = SystemScreens::strictest<BRAINO_PLAYABLE_GAMES>();
#undef BRAINO_PLAYABLE_GAMES
using Arena = ScreenArena<Game, SIZE, ALIGN>;
}  // namespace PlayableGames

struct GameInstances {
    /* The game open, or the last one left; see AppRuntimeKeep.cpp. */
    PlayableGames::Arena playable;
    ProfileApp profile;
    /* Settings, Wi-Fi, Scores, Progress, About, System Info or Nearby -- whichever is
     * open, or nothing. */
    SystemScreens::Arena systemScreens;
};
