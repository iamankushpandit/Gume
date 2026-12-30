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
#include "ui/Ui.h"

enum class LauncherIcon : uint8_t {
    TicTacToe,
    Memory,
    Math,
    Multiplication,
    Time,
    WhackAMole,
    Cinnamon,
    Microku,
    ShapeColor,
    Counting,
    Money,
    Fractions,
    Maze,
    Sort,
    ColorMix,
    SlidingPuzzle,
    OddOneOut,
    ObjectAdd,
    FingerCount,
    Sequence,
    NumberLine,
    Flag,
    States,
    Trace,
    StateFlag,
    StateMap,
    Percent,
    GreWords,
    Dice,
    CoinFlip,
    Elements,
    Piano,
    Chess,
    SeaBattle,
    Cursive,
    Ludo,
    Backgammon,
    Go,
    Space,
    Roman,
    PencilMath,
    Signs,
    Circuits,
    WordSearch,
    Mancala,
    Mosaic,
    Mirabble,
    MicroPoly,
    Spanish,
    Crossword,
    Botany,
    HumanBody,
    Animals,
    MixBag,
    BodySystems,
    Likho,
    Profiles,
    Scores,
    Settings,
    WiFi,
    About,
    SystemInfo,
    Nearby,
    Expansions,
    Progress,
    GroupGames,     // the tile consoles with HDMI have (engine/GroupGames.h)
};

void drawLauncherIcon(Ui::Renderer& tft, LauncherIcon icon, const Rect& r,
                      uint16_t fill, int16_t cx, int16_t cy);
