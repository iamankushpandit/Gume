// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The catalogue: every game's listing -- its id, title, subtitle, blurb,
 * score, launcher icon, place and default visibility -- in one place and
 * apart from the game's code.
 *
 * The launcher, the splash, the Compatibility screen, About, Scores, a
 * player's games list and the search are all made of a listing and nothing
 * else, so a build can list every game there is and carry the code of only
 * the games it plays (the owner's decision, 2026-12-21). A game's own code
 * reads its listing through the accessor here, like everybody else.
 *
 * One accessor a game, in launcher order. The listings are in
 * GameListings.cpp; tools/app_registry_parser.py reads them there.
 */

struct AppMetadata;

/* A listing's address is known to the linker, so an accessor is a constant:
 * the table of apps made of them (engine/AppRegistry.cpp) stays in flash. As
 * calls they had it built in RAM as the console starts. */
#define LISTING(accessor, listing)      \
    extern const AppMetadata listing;   \
    constexpr const AppMetadata& accessor() { return listing; }

LISTING(memoryAppMetadata, MEMORY_METADATA)
LISTING(moneyAppMetadata, MONEY_METADATA)
LISTING(flagAppMetadata, FLAG_METADATA)
LISTING(microkuAppMetadata, MICROKU_METADATA)
LISTING(numberLineAppMetadata, NUMBER_LINE_METADATA)
LISTING(greWordsAppMetadata, GRE_WORDS_METADATA)
LISTING(traceAppMetadata, TRACE_METADATA)
LISTING(countingAppMetadata, COUNTING_METADATA)
LISTING(ticTacToeAppMetadata, TIC_TAC_TOE_METADATA)
LISTING(mathAppMetadata, MATH_METADATA)
LISTING(multiplicationAppMetadata, MULTIPLICATION_METADATA)
LISTING(timeGameAppMetadata, TIME_GAME_METADATA)
LISTING(whackAMoleAppMetadata, WHACK_A_MOLE_METADATA)
LISTING(cinnamonAppMetadata, CINNAMON_METADATA)
LISTING(shapeColorAppMetadata, SHAPE_COLOR_METADATA)
LISTING(fractionAppMetadata, FRACTION_METADATA)
LISTING(mazeAppMetadata, MAZE_METADATA)
LISTING(sortAppMetadata, SORT_METADATA)
LISTING(colorMixAppMetadata, COLOR_MIX_METADATA)
LISTING(slidingPuzzleAppMetadata, SLIDING_PUZZLE_METADATA)
LISTING(oddOneOutAppMetadata, ODD_ONE_OUT_METADATA)
LISTING(objectAddAppMetadata, OBJECT_ADD_METADATA)
LISTING(fingerCountAppMetadata, FINGER_COUNT_METADATA)
LISTING(sequenceAppMetadata, SEQUENCE_METADATA)
LISTING(statesAppMetadata, STATES_METADATA)
LISTING(stateFlagAppMetadata, STATE_FLAG_METADATA)
LISTING(stateMapAppMetadata, STATE_MAP_METADATA)
LISTING(percentCircleAppMetadata, PERCENT_METADATA)
LISTING(diceAppMetadata, DICE_METADATA)
LISTING(coinFlipAppMetadata, COIN_FLIP_METADATA)
LISTING(elementsAppMetadata, ELEMENTS_METADATA)
LISTING(pianoAppMetadata, PIANO_METADATA)
LISTING(chessAppMetadata, CHESS_METADATA)
LISTING(seaBattleAppMetadata, SEA_BATTLE_METADATA)
LISTING(cursiveAppMetadata, CURSIVE_METADATA)
LISTING(ludoAppMetadata, LUDO_METADATA)
LISTING(backgammonAppMetadata, BACKGAMMON_METADATA)
LISTING(goAppMetadata, GO_METADATA)
LISTING(spaceAppMetadata, SPACE_METADATA)
LISTING(romanAppMetadata, ROMAN_METADATA)
LISTING(pencilMathAppMetadata, PENCIL_MATH_METADATA)
LISTING(signAppMetadata, SIGN_METADATA)
LISTING(circuitsAppMetadata, CIRCUITS_METADATA)
LISTING(wordSearchAppMetadata, WORD_SEARCH_METADATA)
LISTING(mancalaAppMetadata, MANCALA_METADATA)
LISTING(mosaicAppMetadata, MOSAIC_METADATA)
LISTING(mirabbleAppMetadata, MIRABBLE_METADATA)
LISTING(microPolyAppMetadata, MICROPOLY_METADATA)
LISTING(spanishAppMetadata, SPANISH_METADATA)
LISTING(crosswordAppMetadata, CROSSWORD_METADATA)
LISTING(botanyAppMetadata, BOTANY_METADATA)
LISTING(humanBodyAppMetadata, HUMANBODY_METADATA)
LISTING(animalsAppMetadata, ANIMALS_METADATA)
LISTING(mixBagAppMetadata, MIXBAG_METADATA)
LISTING(bodySystemsAppMetadata, BODYSYSTEMS_METADATA)
LISTING(likhoAppMetadata, LIKHO_METADATA)

#undef LISTING
