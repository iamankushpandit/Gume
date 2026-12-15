// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The subject each game is in, for giving a player a set of games in one
 * press. Every playable game is in exactly one, which tools/check_catalog.py
 * holds GameSubjects.cpp to; it is a way of choosing, and stores nothing --
 * what a player sees is still one setting a game (hal/GameVisibility.h). */
namespace GameSubjects {

enum class Subject : uint8_t { Numbers, Words, World, Puzzles, Boards, Count };
constexpr uint8_t COUNT = static_cast<uint8_t>(Subject::Count);

/** The subject's name, in English: draw it through Lang::tr(). */
const char* name(Subject subject);

/** The game with this id. A game in no list is a puzzle, never nothing. */
Subject of(const char* gameId);

}   // namespace GameSubjects
