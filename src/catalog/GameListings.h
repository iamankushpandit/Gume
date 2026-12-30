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

const AppMetadata& memoryAppMetadata();
const AppMetadata& moneyAppMetadata();
const AppMetadata& flagAppMetadata();
const AppMetadata& microkuAppMetadata();
const AppMetadata& numberLineAppMetadata();
const AppMetadata& greWordsAppMetadata();
const AppMetadata& traceAppMetadata();
const AppMetadata& countingAppMetadata();
const AppMetadata& ticTacToeAppMetadata();
const AppMetadata& mathAppMetadata();
const AppMetadata& multiplicationAppMetadata();
const AppMetadata& timeGameAppMetadata();
const AppMetadata& whackAMoleAppMetadata();
const AppMetadata& cinnamonAppMetadata();
const AppMetadata& shapeColorAppMetadata();
const AppMetadata& fractionAppMetadata();
const AppMetadata& mazeAppMetadata();
const AppMetadata& sortAppMetadata();
const AppMetadata& colorMixAppMetadata();
const AppMetadata& slidingPuzzleAppMetadata();
const AppMetadata& oddOneOutAppMetadata();
const AppMetadata& objectAddAppMetadata();
const AppMetadata& fingerCountAppMetadata();
const AppMetadata& sequenceAppMetadata();
const AppMetadata& statesAppMetadata();
const AppMetadata& stateFlagAppMetadata();
const AppMetadata& stateMapAppMetadata();
const AppMetadata& percentCircleAppMetadata();
const AppMetadata& diceAppMetadata();
const AppMetadata& coinFlipAppMetadata();
const AppMetadata& elementsAppMetadata();
const AppMetadata& pianoAppMetadata();
const AppMetadata& chessAppMetadata();
const AppMetadata& seaBattleAppMetadata();
const AppMetadata& cursiveAppMetadata();
const AppMetadata& ludoAppMetadata();
const AppMetadata& backgammonAppMetadata();
const AppMetadata& goAppMetadata();
const AppMetadata& spaceAppMetadata();
const AppMetadata& romanAppMetadata();
const AppMetadata& pencilMathAppMetadata();
const AppMetadata& signAppMetadata();
const AppMetadata& circuitsAppMetadata();
const AppMetadata& wordSearchAppMetadata();
const AppMetadata& mancalaAppMetadata();
const AppMetadata& mosaicAppMetadata();
const AppMetadata& mirabbleAppMetadata();
const AppMetadata& microPolyAppMetadata();
const AppMetadata& spanishAppMetadata();
const AppMetadata& crosswordAppMetadata();
const AppMetadata& botanyAppMetadata();
const AppMetadata& humanBodyAppMetadata();
const AppMetadata& animalsAppMetadata();
const AppMetadata& mixBagAppMetadata();
const AppMetadata& bodySystemsAppMetadata();
