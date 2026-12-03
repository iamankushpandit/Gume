// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MoneyGame.h"
#include "engine/AppRegistry.h"

#include "MoneyLayout.h"

using namespace MoneyLayout;

namespace {
constexpr AppScoreInfo MONEY_SCORE = {
    "money", "Money", "moneyBest", "pts", false
};

constexpr AppMetadata MONEY_METADATA = {
    "money",
    "Money",
    nullptr,
    "Coins and notes.",
    "Money",
    "Coins, notes and change in six currencies.",
    &MONEY_SCORE,
    LauncherIcon::Money,
    1,
    true,
};

/* The player's money, stored as its index plus one: 0 is "not chosen yet",
 * which is what a player who has never opened the game reads back. */
constexpr const char* CURRENCY_KEY = "moneyCur";
}

const AppMetadata& moneyAppMetadata() {
    return MONEY_METADATA;
}

const char* MoneyGame::title() const {
    return moneyAppMetadata().screenTitle != nullptr
        ? moneyAppMetadata().screenTitle
        : moneyAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * the level does not. A player who has not chosen their money yet is asked
 * first; one who has goes straight to a question in it. */
void MoneyGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(moneyAppMetadata().score->bestKey, 0));
    const uint32_t stored = host.getScore(CURRENCY_KEY, 0);
    if (stored >= 1 && stored <= MC::CURRENCY_COUNT) {
        currency_ = static_cast<uint8_t>(stored - 1);
        picking_ = false;
    } else {
        picking_ = !chosen_;
    }
    ladder_.start(MC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newRound();
    markDirty();
}

/* An answered round, or pieces half-built, is something to come back to. */
Game::Keep MoneyGame::keepsGame() const {
    return (rounds_ > 0 || makeCount_ > 0) ? Keep::Ask : Keep::No;
}

/* Nothing here runs on a clock: an answer stays until the next tap. */
void MoneyGame::resume(AppContext&, uint32_t) {}

void MoneyGame::chooseCurrency(AppContext& host, uint8_t currency) {
    currency_ = MC::clampCurrency(currency);
    chosen_ = true;
    picking_ = false;
    host.setScore(CURRENCY_KEY, static_cast<uint32_t>(currency_) + 1);
    startLevel();
    newRound();
}

void MoneyGame::startLevel() {
    const uint8_t level = ladder_.level();
    deck_.reset(MC::numbered(currency_, level) ? MC::poolSize(currency_, level) : 0);
    recent_.reset();
}

void MoneyGame::newRound() {
    const uint8_t level = ladder_.level();
    if (MC::numbered(currency_, level)) {
        item_ = deck_.next(esp_random());
        MC::make(currency_, level, item_, esp_random(), round_);
    } else {
        for (uint8_t tries = 0; tries < 20; ++tries) {
            MC::makeDrawn(currency_, level, esp_random(), round_);
            if (!recent_.recentlyUsed(MC::token(round_))) break;
        }
        recent_.remember(MC::token(round_));
    }
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    roundComplete_ = false;
    recorded_ = false;
    line_ = Line::Prompt;
    makeCount_ = 0;
    built_ = 0;
}

void MoneyGame::record(AppContext& host, bool right) {
    if (recorded_) {
        right ? host.beepOk() : host.beepError();
        return;
    }
    recorded_ = true;
    ++rounds_;
    if (right) {
        ++score_;
        ++streak_;
        if (host.saveBestScore(moneyAppMetadata().score->bestKey, streak_, false)) {
            bestStreak_ = streak_;
        }
    } else {
        streak_ = 0;
        if (MC::numbered(round_.currency, round_.level)) deck_.missed(item_);
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        startLevel();
    }
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else if (right) {
        host.beepOk();
    } else {
        host.beepError();
    }
}

Rect MoneyGame::optionRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.optX + col * l.optCol),
                static_cast<int16_t>(l.optTop + row * l.optRow), l.optW, l.optH};
}

/* Landscape's tray starts at the left margin; portrait's is centred on the
 * pieces in play. */
Rect MoneyGame::trayRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    int16_t x = l.trayX;
    if (l.trayCentred) {
        const int16_t kinds = MC::levelOf(round_.currency, round_.level).kinds;
        x = static_cast<int16_t>((w - (kinds * l.trayStep - (l.trayStep - l.trayW))) / 2);
    }
    return Rect{static_cast<int16_t>(x + index * l.trayStep), l.trayY, l.trayW, l.trayH};
}

Rect MoneyGame::clearRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).clear;
}

Rect MoneyGame::doneRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).done;
}

Rect MoneyGame::moreRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return index == 0 ? l.moreButtonLeft : l.moreButtonRight;
}

void MoneyGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();

    if (picking_) {
        for (uint8_t i = 0; i < MC::CURRENCY_COUNT; ++i) {
            if (pickerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                host.beepOk();
                chooseCurrency(host, i);
                markDirty();
                return;
            }
        }
        return;
    }
    /* The chip: choose again. The level stays; the round in hand is put
     * away, and a new one is asked in the money chosen. */
    if (chipRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        picking_ = true;
        markDirty();
        return;
    }

    if (roundComplete_) {
        newRound();
        markDirty();
        return;
    }

    if (round_.mode == MC::Mode::Make) {
        if (clearRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            built_ = 0;
            makeCount_ = 0;
            line_ = Line::Prompt;
            markDirty();
            return;
        }
        if (doneRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            const bool amount = built_ == round_.target;
            const bool fewest = !round_.fewest ||
                                makeCount_ == MC::fewestPieces(round_.currency, round_.level, round_.target);
            /* Only the first Done of a round reaches the ladder; after a miss
             * the pieces can be put right, which teaches, and says nothing. */
            record(host, amount && fewest);
            if (amount && fewest) {
                roundComplete_ = true;
                line_ = Line::Right;
            } else {
                line_ = amount ? Line::MakeFewer : Line::MakeShort;
            }
            markDirty();
            return;
        }
        const MC::Level& l = MC::levelOf(round_.currency, round_.level);
        for (uint8_t i = 0; i < l.kinds; ++i) {
            if (trayRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && makeCount_ < MC::MAX_BUILT) {
                const uint8_t piece = static_cast<uint8_t>(l.from + i);
                makeCoins_[makeCount_++] = piece;
                built_ = static_cast<uint16_t>(built_ + MC::denom(round_.currency, piece));
                markDirty();
                return;
            }
        }
        return;
    }

    /* Total, More and Change: one try. The right answer is shown either way. */
    const uint8_t buttons = round_.mode == MC::Mode::More ? 2 : 4;
    for (uint8_t i = 0; i < buttons; ++i) {
        const Rect r = round_.mode == MC::Mode::More ? moreRect(i, w, h) : optionRect(i, w, h);
        if (!r.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        selected_ = static_cast<int8_t>(i);
        const bool right = i == (round_.mode == MC::Mode::More ? round_.more : round_.correct);
        record(host, right);
        roundComplete_ = true;
        line_ = right ? Line::Right : Line::Wrong;
        markDirty();
        return;
    }
}
