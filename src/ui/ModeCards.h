// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once
#include "Ui.h"

/* The ways to play a game, asked as it opens: a card for each, with a
 * picture of that way of playing, its name, one short line and, where there
 * is something to say, a note (the player's level in it). The picture is the
 * game's own and it draws it, in modeCardPicture(); everything else about a
 * card is here, so that every game asks alike.
 *
 * A card taller than it is wide has the picture over the words, any other
 * beside them. The names are one step of the type scale over the lines,
 * Display over Text or Text over Caption, and one screen's cards all take
 * the same step: modeCardsLarge() measures them, in the language of now.
 *
 * A card is drawn as a button is -- shadow, fill, bevel and outline of one
 * box, nothing between the shadow and the fill -- so the d-pad stops on it. The
 * way played last has a second line round it, OUTSIDE that box: the
 * selector's ring is drawn inside one, and neither can wipe out the other. */
namespace Ui {
struct ModeCard {
    const char* name;       // all in English: translated as they are drawn
    const char* line;
    uint8_t level;          // "Level 5" under them, 0 for none
    bool last;
};
/* Where a picture w by h goes in a card. */
constexpr Rect modeCardPicture(const Rect& card, int16_t w, int16_t h) {
    return card.h > card.w ? Rect{static_cast<int16_t>(card.x + (card.w - w) / 2), static_cast<int16_t>(card.y + 9), w, h}
                           : Rect{static_cast<int16_t>(card.x + 9), static_cast<int16_t>(card.y + (card.h - h) / 2), w, h};
}
bool modeCardsLarge(Renderer& tft, const ModeCard* cards, uint8_t count, const Rect& card, const Rect& picture);
void drawModeCard(Renderer& tft, const Rect& card, const ModeCard& mode, const Rect& picture, bool large);
}  // namespace Ui
