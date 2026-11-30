// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "DiceGame.h"
#include "engine/AppRegistry.h"
#include "engine/Entropy.h"

namespace {
constexpr AppMetadata DICE_METADATA = {
    "dice",
    "Dice",
    nullptr,
    "Roll the dice.",
    "Dice",
    "Throw one, two or three dice.",
    nullptr,
    LauncherIcon::Dice,
    28,
    true,
};

// Die faces are laid out on the usual 3x3 grid; a pip is on when its bit is
// set, indexed left to right, top to bottom.
constexpr uint16_t PIP_MASK[7] = {
    0,          // unused: faces run 1..6
    0b000010000,
    0b100000001,
    0b100010001,
    0b101000101,
    0b101010101,
    0b101101101,
};

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number -- the dice in a row -- and
 * portrait uses the turned canvas's height: bigger count buttons, bigger
 * dice, and three of them as two over one, since three in a row would have
 * to shrink to fit 240px. Every draw and every hit test asks layoutFor()
 * with the canvas it has now, so a device pivoted between throws (or during
 * one) redraws the same faces the other way up. */
struct Layout {
    int16_t countX, countY, countW, countH, countStep;   // the 1 / 2 / 3 buttons
    Rect roll;
    int16_t die, gap;          // a die's side, and the space between two
    int16_t dieAlone;          // a die's side when the dice make one row
    int16_t perRow;            // dice in a row before the next row starts
    int16_t diceTop, diceH;    // the box the dice are centred in
    int16_t bandY, bandH;      // the band repainted between throws
    int16_t totalY;            // the centre of the line under the dice
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{static_cast<int16_t>((w - (3 * 56 + 2 * 12)) / 2), 46, 56, 32, 68,
                 Rect{static_cast<int16_t>((w - 160) / 2), 278, 160, 36},
                 62, 14, 88, 2, 88, 152, 84, 188, 256}
        : Layout{86, 46, 44, 26, 52,
                 Rect{85, 198, 150, 34},
                 68, 14, 68, 3, 88, 68, 84, 112, 178};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    return l.countX >= 8 && l.countX + 2 * l.countStep + l.countW <= w - 8 &&
           l.countY + l.countH + Ui::BUTTON_SHADOW_DY < l.bandY &&
           /* the widest row of dice, and the rows stacked, inside the box */
           l.perRow * l.die + (l.perRow - 1) * l.gap <= w - 16 &&
           l.perRow * l.dieAlone + (l.perRow - 1) * l.gap <= w - 16 && l.dieAlone <= l.diceH &&
           ((3 + l.perRow - 1) / l.perRow) * (l.die + l.gap) - l.gap <= l.diceH &&
           l.bandY <= l.diceTop && l.diceTop + l.diceH <= l.bandY + l.bandH &&
           /* font 4's "Total 18" is 26px tall about its centre */
           l.totalY - 13 >= l.diceTop + l.diceH && l.totalY + 13 <= l.bandY + l.bandH &&
           l.bandY + l.bandH <= l.roll.y && l.roll.y + l.roll.h + Ui::BUTTON_SHADOW_DY <= h;
}
static_assert(fits(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape dice, band or buttons overlap or leave the canvas");
static_assert(fits(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait dice, band or buttons overlap or leave the canvas");
}   // namespace

const AppMetadata& diceAppMetadata() {
    return DICE_METADATA;
}

const char* DiceGame::title() const {
    return diceAppMetadata().screenTitle != nullptr
        ? diceAppMetadata().screenTitle
        : diceAppMetadata().title;
}

void DiceGame::begin(AppContext& host) {
    (void)host;
    count_ = 2;
    for (uint8_t i = 0; i < MAX_DICE; ++i) {
        faces_[i] = 1;
    }
    rolling_ = false;
    thrown_ = false;
    rollUntilMs_ = 0;
    nextTumbleMs_ = 0;
    markFullDirty();
}

/* A throw on the screen can be somebody's turn in a board game, so it comes
 * back -- with no question, because Roll and the count buttons are always
 * there to move on, and a card in front of a dice roller costs more than a
 * throw. Before the first throw there is nothing to come back to. */
Game::Keep DiceGame::keepsGame() const {
    return thrown_ ? Keep::Quietly : Keep::No;
}

/* Dice left in the air finish the tumble they had left, rather than landing
 * the instant the screen is back. Once they have landed the stamps are not
 * read again until the next Roll sets them, so they are left alone. */
void DiceGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (rolling_) {
        movedOn(rollUntilMs_, awayMs);
        movedOn(nextTumbleMs_, awayMs);
    }
}

Rect DiceGame::countRect(uint8_t index, int16_t w, int16_t h) const {
    // Three buttons on a gap, centred: 44px on 8 across the landscape canvas.
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.countX + index * l.countStep), l.countY, l.countW, l.countH};
}

Rect DiceGame::rollRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).roll;
}

/* The dice in rows of perRow, each row centred, the rows centred in the
 * dice box: in landscape one row of up to three, always at the box's top. */
Rect DiceGame::dieRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t rows = static_cast<int16_t>((count_ + l.perRow - 1) / l.perRow);
    const int16_t row = static_cast<int16_t>(index / l.perRow);
    const int16_t inRow = static_cast<int16_t>(
        row < rows - 1 ? l.perRow : count_ - (rows - 1) * l.perRow);
    /* One row of dice has the box's whole height, so it can be bigger. */
    const int16_t die = rows == 1 ? l.dieAlone : l.die;
    const int16_t span = static_cast<int16_t>(inRow * die + (inRow - 1) * l.gap);
    const int16_t x0 = static_cast<int16_t>((w - span) / 2);
    const int16_t stack = static_cast<int16_t>(rows * die + (rows - 1) * l.gap);
    const int16_t y0 = static_cast<int16_t>(
        l.perRow >= MAX_DICE ? l.diceTop : l.diceTop + (l.diceH - stack) / 2);
    return Rect{static_cast<int16_t>(x0 + (index % l.perRow) * (die + l.gap)),
                static_cast<int16_t>(y0 + row * (die + l.gap)), die, die};
}

Rect DiceGame::activeBand(int16_t w, int16_t h) const {
    // The dice plus the total line below them, but not the Roll button.
    const Layout l = layoutFor(w, h);
    return Rect{0, l.bandY, w, l.bandH};
}

/* Hardware entropy, not Arduino random(): on a dice game the draw is the
 * product, and Entropy::inRange cannot be switched to a software PRNG from
 * elsewhere in the tree the way random() could. */
void DiceGame::reroll() {
    for (uint8_t i = 0; i < count_; ++i) {
        faces_[i] = static_cast<uint8_t>(Entropy::inRange(1, 6));
    }
}

void DiceGame::update(AppContext& host, const TouchPoint& touch) {
    if (rolling_) {
        const uint32_t now = millis();
        if (now >= rollUntilMs_) {
            // The settling throw is the one that counts; every tumble before
            // it was only for show.
            reroll();
            rolling_ = false;
            /* The dice settling. Reveal rather than the "correct" beep: a
             * throw is not an answer, and this game had been marking every
             * roll as though the player had got something right. */
            host.playSound(Sound::Reveal);
            markDirty();
        } else if (now >= nextTumbleMs_) {
            nextTumbleMs_ = now + TUMBLE_STEP_MS;
            reroll();
            markDirty();
        }
        return;   // no input while the dice are in the air
    }

    if (!touch.justPressed) {
        return;
    }

    const int16_t w = host.display().width(), h = host.display().height();
    for (uint8_t i = 0; i < MAX_DICE; ++i) {
        if (!countRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        const uint8_t picked = static_cast<uint8_t>(i + 1);
        if (picked != count_) {
            count_ = picked;
            thrown_ = false;   // the old total described a different throw
            host.playSound(Sound::Select);
            markFullDirty();
        }
        return;
    }

    if (rollRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        rolling_ = true;
        thrown_ = true;
        rollUntilMs_ = millis() + TUMBLE_MS;
        nextTumbleMs_ = 0;
        host.pulseRgb(255, 190, 60, 200);
        host.playSound(Sound::Whoosh);   // the dice leaving the hand
        markDirty();
    }
}

void DiceGame::drawDie(Ui::Renderer& tft, const Rect& r, uint8_t face) const {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 10, TFT_WHITE);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 10, Ui::outline());

    if (face < 1 || face > 6) {
        return;
    }
    const int16_t step = static_cast<int16_t>(r.w / 4);
    /* 6px on the 68px landscape die; a bigger die has bigger pips. */
    const int16_t pip = static_cast<int16_t>(r.w * 6 / 68);
    const int16_t x0 = static_cast<int16_t>(r.x + step);
    const int16_t y0 = static_cast<int16_t>(r.y + step);
    const uint16_t mask = PIP_MASK[face];
    for (uint8_t cell = 0; cell < 9; ++cell) {
        if ((mask & (1u << (8 - cell))) == 0) {
            continue;
        }
        tft.fillCircle(static_cast<int16_t>(x0 + (cell % 3) * step),
                       static_cast<int16_t>(y0 + (cell / 3) * step),
                       pip, TFT_BLACK);
    }
}

void DiceGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    Ui::clear(tft);
    host.drawTopBar(title());

    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TC_DATUM);
    tft.drawString("How many dice?", static_cast<int16_t>(w / 2), 34, 1);

    for (uint8_t i = 0; i < MAX_DICE; ++i) {
        const bool on = (i + 1) == count_;
        char label[2] = {static_cast<char>('1' + i), '\0'};
        Ui::drawButton(tft, countRect(i, w, h), label,
                       on ? Ui::rgb(36, 132, 204) : Ui::panel(),
                       Ui::outline(), on ? TFT_WHITE : Ui::text(), false, 2);
    }

    Ui::drawButton(tft, rollRect(w, h), "Roll", Ui::rgb(45, 154, 96),
                   Ui::outline(), TFT_WHITE, false, 4);
    drawnRolling_ = false;
}

void DiceGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    /* The band is wiped because the dice have to be: a three-dice layout leaves
     * stale pips behind when you drop to one.
     *
     * But while the dice are tumbling the line underneath them says
     * "Rolling..." and keeps saying it, so clearing the whole band every frame
     * of the animation repaints that text for nothing. A tumbling frame that
     * follows another tumbling frame clears only the dice. Everything else --
     * the first frame of a roll, the last one, a change of dice count -- takes
     * the full band, which is what puts "Total N" over "Rolling...". */
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const bool tumbling = rolling_ && drawnRolling_;
    const Rect band = activeBand(w, h);
    if (tumbling) {
        /* Down to 4px under the dice box: 84..160 in landscape. */
        tft.fillRect(band.x, band.y, band.w,
                     static_cast<int16_t>(l.diceTop + l.diceH + 4 - band.y), Ui::bg());
    } else {
        tft.fillRect(band.x, band.y, band.w, band.h, Ui::bg());
    }

    uint16_t total = 0;
    for (uint8_t i = 0; i < count_; ++i) {
        drawDie(tft, dieRect(i, w, h), faces_[i]);
        total = static_cast<uint16_t>(total + faces_[i]);
    }

    if (!tumbling) {
        tft.setTextDatum(MC_DATUM);
        if (rolling_) {
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.drawString("Rolling...", static_cast<int16_t>(w / 2), l.totalY, 4);
        } else if (thrown_) {
            char line[16];
            snprintf(line, sizeof(line), "Total %u", static_cast<unsigned>(total));
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(line, static_cast<int16_t>(w / 2), l.totalY, 4);
        } else {
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.drawString("Tap Roll to throw", static_cast<int16_t>(w / 2), l.totalY, 2);
        }
        tft.setTextDatum(TL_DATUM);
    }
    drawnRolling_ = rolling_;
}
