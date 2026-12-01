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
    "Count coins.",
    "Money",
    "Count coins and make change.",
    &MONEY_SCORE,
    LauncherIcon::Money,
    1,
    true,
};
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
 * the level does not. It used to be the visit's score, and the kind of
 * question too, so every visit began with ones and fives. */
void MoneyGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(moneyAppMetadata().score->bestKey, 0));
    ladder_.start(MC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newRound();
    markDirty();
}

/* An answered round, or coins half-built, is something to come back to. */
Game::Keep MoneyGame::keepsGame() const {
    return (rounds_ > 0 || makeCount_ > 0) ? Keep::Ask : Keep::No;
}

/* Nothing here runs on a clock any more: an answer stays until the next
 * tap. */
void MoneyGame::resume(AppContext&, uint32_t) {}

void MoneyGame::startLevel() {
    deck_.reset(MC::numbered(ladder_.level()) ? MC::poolSize(ladder_.level()) : 0);
    recent_.reset();
}

void MoneyGame::newRound() {
    const uint8_t level = ladder_.level();
    if (MC::numbered(level)) {
        item_ = deck_.next(esp_random());
        MC::make(level, item_, esp_random(), round_);
    } else {
        for (uint8_t tries = 0; tries < 20; ++tries) {
            MC::makeDrawn(level, esp_random(), round_);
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
        if (MC::numbered(round_.level)) deck_.missed(item_);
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
 * coins in play, two at level 1 and five from level 4. */
Rect MoneyGame::trayRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    int16_t x = l.trayX;
    if (l.trayCentred) {
        const int16_t kinds = MC::levelOf(round_.level).coinKinds;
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

    if (roundComplete_) {
        newRound();
        markDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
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
            const bool fewest = !round_.fewest || makeCount_ == MC::fewestCoins(round_.target);
            /* Only the first Done of a round reaches the ladder; after a miss
             * the coins can be put right, which teaches, and says nothing. */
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
        const uint8_t kinds = MC::levelOf(round_.level).coinKinds;
        for (uint8_t i = 0; i < kinds; ++i) {
            if (trayRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && makeCount_ < MC::MAX_BUILT) {
                makeCoins_[makeCount_++] = MC::COINS[i];
                built_ = static_cast<uint16_t>(built_ + MC::COINS[i]);
                markDirty();
                return;
            }
        }
        return;
    }

    /* Total, More and Change: one try. The right answer is shown either way;
     * any number of taps used to find it. */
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
