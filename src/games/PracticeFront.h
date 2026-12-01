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

#include "engine/Game.h"
#include "hal/TouchTypes.h"
#include "ui/Ui.h"

/* The way into a game that can be practised: Play or Practice, and for
 * Practice, which level.
 *
 * A game with levels climbs a ladder (engine/Course.h): Play is that, as it
 * always was. Practice is the other way, Kumon's: pick any level, and do it
 * again for as long as you like, the ladder standing still. Each answer goes
 * into the player's practice record (AppContext::practiceAnswer()), which the
 * Scores app charts.
 *
 * A game owns one of these and hands it the screen while it is choosing:
 *
 *   begin():   front_.open(LEVEL_COUNT, levelName, ladder level) -- the card is up
 *   update():  if (front_.choosing()) { if (front_.update(host, touch)) markFullDirty(); return; }
 *   render:    if (front_.choosing()) { front_.render(host, title()); return; }
 *   playing:   front_.practising() ? fixed front_.level(), host.practiceAnswer(...)
 *                                  : the ladder, as before
 *   in a practice round, a "Levels" button (levelsRect()) takes the player
 *   back to the picker: front_.backToLevels(host).
 *
 * Laid out against the live canvas, both orientations, like every screen of
 * a game that plays in portrait. Drawn whole on a full repaint and not again
 * until a touch changes it: nothing here runs per frame. */
class PracticeFront {
public:
    using NameFn = const char* (*)(uint8_t level);

    /* The card: Play at the ladder's level `ladderLevel`, or Practice. */
    void open(uint8_t levelCount, NameFn name, uint8_t ladderLevel);
    bool choosing() const { return stage_ != Stage::Decided; }
    bool practising() const { return practising_; }
    /* The level chosen for practice (1-based); meaningless while playing. */
    uint8_t level() const { return level_; }

    /* A touch while choosing. True when the screen must be drawn again. */
    bool update(AppContext& host, const TouchPoint& touch);
    void render(AppContext& host, const char* title);

    /* From a practice round: back to the picker, the visit still open. */
    void backToLevels();
    /* Where a practice round draws its "Levels" button: the top-right of the
     * canvas, under the top bar. A game that has other things there moves
     * its own, not this, so the button is in the same place in every game. */
    static Rect levelsRect(int16_t w, int16_t h);
    /* The practice badge a round draws beside its counters: "Practice -
     * Level 3", in the space left of levelsRect(). */
    static void drawLevelsButton(Ui::Renderer& tft, int16_t w, int16_t h);

    /* The game is being left: close the practice visit (the runtime would too). */
    void end(AppContext& host);

private:
    enum class Stage : uint8_t { Card, Levels, Decided };
    Rect playRect(int16_t w, int16_t h) const;
    Rect practiceRect(int16_t w, int16_t h) const;
    Rect backRect(int16_t w, int16_t h) const;
    Rect levelRect(uint8_t level, int16_t w, int16_t h) const;
    void renderCard(Ui::Renderer& tft);
    void renderLevels(AppContext& host, Ui::Renderer& tft);

    Stage stage_ = Stage::Card;
    uint8_t levels_ = 1;
    uint8_t ladder_ = 1;
    uint8_t level_ = 1;
    bool practising_ = false;
    bool visitOpen_ = false;
    NameFn name_ = nullptr;
};
