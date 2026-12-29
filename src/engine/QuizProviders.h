// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/QuizQuestion.h"
#include "ui/LauncherIcons.h"

/* Every game's quiz provider, or the reason it has none, a line a game in
 * QuizProviders.cpp. tools/check_catalog.py fails on a game with neither. */
namespace Quiz {

/** The provider of the game with this id, or null: it has none, or this
 *  image does not carry the game. */
const Provider* of(const char* gameId);

/** Every provider in this image, in no order that means anything; null past
 *  the last. A quiz left out of the image is one with a null `id`. */
const Provider* at(uint8_t index);

/** How a provider's words are said on this console, in its language. */
const Speech& speech();

/** One playable game as a source of questions, as Mix Bag sees it
 *  (AppContext::quizAt()). */
struct Source {
    const Provider* provider = nullptr;     // null: the game is not a quiz
    const char* title = "";                 // English
    LauncherIcon icon = LauncherIcon::About;
    bool offered = false;                   // this player sees it and this console plays it
};

}   // namespace Quiz
