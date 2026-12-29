// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "StateMapGame.h"
#include "map_n_flag.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

const char* StateMapGame::title() const {
    return stateMapAppMetadata().screenTitle != nullptr
        ? stateMapAppMetadata().screenTitle
        : stateMapAppMetadata().title;
}

/* Two layouts, one per canvas (Game::playsInPortrait()), in the frame Flags
 * and State Flags share. In both the outline's frame stands clear of the
 * Level button above it (issue 415). Portrait centres the 96x96
 * outline in the same 160x120 picture zone the flag games use, so the prompt
 * and the four full-width answer rows below it land where theirs do. The two
 * prompts share one line either way. Every draw and hit test asks layoutFor()
 * with the canvas it has now, so a device pivoted mid-round redraws the same
 * round the other way up. */
namespace {
struct Layout {
    int16_t imageX, imageY;        // the 96x96 outline's corner (its frame is 2px outside)
    int16_t promptY;               // the centre of "Which state?" / a level's name
    int16_t capitalPromptY;        // and of "Capital of ...?"
    int16_t buttonX, buttonTop, buttonW, buttonH;
    uint8_t cols;                  // answers per row
    int16_t colStep, rowStep;
};

constexpr int16_t IMAGE_SIZE = 96;

/* The capitals' counter, right of the dots: "+99" in Text. */
constexpr int16_t BONUS_W = 27;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{static_cast<int16_t>((w - IMAGE_SIZE) / 2), 52 + (120 - IMAGE_SIZE) / 2, 186, 186,
                 12, 198, static_cast<int16_t>(w - 24), 28, 1, 0, 30}
        : Layout{112, 52, 176, 176,
                 6, 186, 150, 25, 2, 158, 27};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(PORT.buttonTop + 3 * PORT.rowStep + PORT.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH &&
                  LAND.buttonTop + LAND.rowStep + LAND.buttonH <= GAME_CANVAS_HEIGHT,
              "the answers would leave the canvas");
/* One line of font 2, 16px tall; its widest, "Bonus! Capital of South
 * Carolina?", is 213px, inside the 240px canvas. */
static_assert(PORT.imageY + IMAGE_SIZE + 2 <= PORT.promptY - 8 && PORT.promptY + 8 <= PORT.buttonTop &&
                  PORT.capitalPromptY == PORT.promptY,
              "the portrait prompt would overlap the outline or the first answer");
static_assert(PORT.imageY - 2 > 31 + 16 && PORT.imageX >= 10,
              "the portrait outline would cover the counters row or crowd the edge");
static_assert(LAND.imageY - 2 >= 31 + 16 + Ui::BUTTON_SHADOW_DY &&
                  LAND.imageY + IMAGE_SIZE + 2 <= LAND.promptY - 8 && LAND.promptY + 8 <= LAND.buttonTop &&
                  LAND.capitalPromptY == LAND.promptY,
              "lying down, the outline would cover the Level button or a prompt");
}  // namespace

Rect StateMapGame::imageRect(int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{l.imageX, l.imageY, IMAGE_SIZE, IMAGE_SIZE};
}
Rect StateMapGame::tierRect(int16_t w) const {
    return Rect{static_cast<int16_t>(w / 2 - 28), 31, 56, 16};
}

Rect StateMapGame::answerRect(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = i % l.cols;
    const int16_t row = i / l.cols;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

namespace SIC = StateImageCourse;

/* The states of the ladder's level, in table order; the deck deals
 * positions in this list. */
void StateMapGame::startLevel() {
    poolSize_ = 0;
    for (uint8_t i = 0; i < STATE_COUNT && poolSize_ < sizeof(pool_); ++i) {
        if (SIC::asks(ladder_.level(), STATE_FACTS[i].tier)) pool_[poolSize_++] = i;
    }
    deck_.reset(poolSize_);
}

bool StateMapGame::canOffer(const StateFact* cand) const {
    if (cand == nullptr || cand == current_) return false;
    if (!SIC::offers(ladder_.level(), cand->tier)) return false;
    if (SIC::outlineLookalike(cand->code, current_->code)) return false;
    // Capitals must be distinct too, since the bonus round reuses these.
    if (strcmp(cand->capital, current_->capital) == 0) return false;
    for (uint8_t j = 0; j < OPTION_COUNT; ++j) {
        if (options_[j] == cand) return false;
    }
    return true;
}

void StateMapGame::makeOptions() {
    correctBtn_ = static_cast<uint8_t>(random(OPTION_COUNT));
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) options_[i] = current_;
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        if (i == correctBtn_) continue;
        for (uint8_t attempt = 0; attempt < 60; ++attempt) {
            const StateFact* cand = &STATE_FACTS[random(STATE_COUNT)];
            if (!canOffer(cand)) continue;
            options_[i] = cand;
            break;
        }
        /* Every question of every level has three to find:
         * test/host/state_image_course_test.cpp. */
        if (options_[i] == current_) {
            const uint8_t start = static_cast<uint8_t>(random(STATE_COUNT));
            for (uint8_t k = 0; k < STATE_COUNT; ++k) {
                const StateFact* cand = &STATE_FACTS[(start + k) % STATE_COUNT];
                if (!canOffer(cand)) continue;
                options_[i] = cand;
                break;
            }
        }
    }
}

/* A plain shuffle. State Flags used to force the capital off the button
 * that had just been right, which gave one of the four away; State Maps did
 * not shuffle at all, so the capital was always on that button. */
void StateMapGame::shuffleOptionsForBonus() {
    for (int8_t i = static_cast<int8_t>(OPTION_COUNT - 1); i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>(random(i + 1));
        const StateFact* tmp = options_[i];
        options_[i] = options_[j];
        options_[j] = tmp;
    }
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        if (options_[i] == current_) {
            correctBtn_ = i;
            break;
        }
    }
}

void StateMapGame::newQuestion() {
    if (poolSize_ == 0) { current_ = nullptr; return; }
    item_ = deck_.next(esp_random());
    current_ = &STATE_FACTS[pool_[item_ % poolSize_]];
    selected_ = -1;
    phase_ = Phase::State;
    feedbackUntil_ = 0;
    makeOptions();
    markFullDirty();
}

void StateMapGame::begin(AppContext& host) {
    uint8_t stored = host.courseLevel();
    if (stored == 0) {
        /* A player who climbed the old tiers starts where they were. */
        const uint8_t tier = static_cast<uint8_t>(host.getScore("smapTier", 1));
        stored = tier >= 3 ? 3 : (tier == 2 ? 2 : 1);
    }
    ladder_.start(SIC::LEVEL_COUNT, stored);
    announce_ = false;
    score_ = 0; rounds_ = 0; capBonus_ = 0;
    startLevel();
    newQuestion();
}

/* One answer to the ladder. True on a step up, which is announced in place
 * of the beep. */
bool StateMapGame::climb(AppContext& host, bool right) {
    if (!right) deck_.missed(item_);   // before the ladder moves
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step == Course::Ladder::Step::Stay) return false;
    host.setCourseLevel(ladder_.level());
    startLevel();
    if (step != Course::Ladder::Step::Up) return false;
    announce_ = true;
    host.pulseRgb(0, 255, 40, 450);
    host.playSound(Sound::LevelUp);
    return true;
}

/* The feedback pause is the only clock: moved on, so the right answer is
 * still on show when the player comes back. */
void StateMapGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (phase_ == Phase::FeedbackState || phase_ == Phase::FeedbackCapital) {
        movedOn(feedbackUntil_, awayMs);
    }
}

void StateMapGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();

    if ((phase_ == Phase::FeedbackState || phase_ == Phase::FeedbackCapital) &&
        now >= feedbackUntil_) {
        if (phase_ == Phase::FeedbackState && lastCorrect_) {
            shuffleOptionsForBonus();
            selected_ = -1;
            phase_ = Phase::CapitalBonus;
        } else {
            newQuestion();
            return;
        }
        markFullDirty();
        return;
    }

    if (!touch.justPressed) return;
    if (phase_ != Phase::State && phase_ != Phase::CapitalBonus) return;

    /* The level button steps up one and wraps, as the tier button did. After
     * the phase test, so a tap during feedback does not throw it away. */
    const int16_t w = host.display().width(), h = host.display().height();
    if (tierRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        ladder_.setLevel(ladder_.atTop() ? 1 : static_cast<uint8_t>(ladder_.level() + 1));
        host.setCourseLevel(ladder_.level());
        host.playSound(Sound::Select);
        startLevel();
        announce_ = true;
        newQuestion();
        return;
    }

    if (current_ == nullptr) return;

    /* The rows are 2px apart and the slop is 8: a button the press is really
     * inside wins before the slop is tried. */
    int8_t hit = -1;
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, 0)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) hit = static_cast<int8_t>(i);
    }
    if (hit < 0) return;
    {
        const uint8_t i = static_cast<uint8_t>(hit);

        selected_ = static_cast<int8_t>(i);
        lastCorrect_ = (i == correctBtn_);

        if (phase_ == Phase::State) {
            announce_ = false;   // the level's name has stood over its first picture
            ++rounds_;
            if (lastCorrect_) ++score_;
            /* The picture is the question, on every level: it alone moves
             * the ladder. The capital after a right picture is a bonus and
             * can only add (to capBonus_). */
            const bool up = climb(host, lastCorrect_);
            if (!up) lastCorrect_ ? host.beepOk() : host.beepError();
            host.saveBestScore(stateMapAppMetadata().score->bestKey, score_, false);
            feedbackUntil_ = now + 1500UL;
            phase_ = Phase::FeedbackState;
        } else {
            if (lastCorrect_) ++capBonus_;    // a bonus: never the ladder, never the score
            lastCorrect_ ? host.beepOk() : host.beepError();
            feedbackUntil_ = now + 1600UL;
            phase_ = Phase::FeedbackCapital;
        }
        markFullDirty();
        return;
    }
}

void StateMapGame::render(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    Ui::clear(tft);
    host.drawTopBar(title());

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    char scoreBuf[16];
    snprintf(scoreBuf, sizeof(scoreBuf), "%u/%u", score_, rounds_);
    tft.drawString(scoreBuf, 8, 33, 2);

    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(Ui::readOn(Ui::rgb(255, 200, 0), Ui::bg()), Ui::bg());
    char bonusBuf[8];
    snprintf(bonusBuf, sizeof(bonusBuf), "+%u", capBonus_);
    /* The dots stand between the level and this, which is small from "+100". */
    const bool narrow = tft.textWidth(bonusBuf, Ui::Type::Text) > BONUS_W;
    tft.drawString(bonusBuf, static_cast<int16_t>(w - 8), narrow ? 37 : 33,
                   narrow ? Ui::Type::Caption : Ui::Type::Text);

    char lv[48];
    snprintf(lv, sizeof(lv), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
    Ui::drawButton(tft, tierRect(w), lv, Ui::panel(), Ui::outline(), Ui::text(), false, 1);
    /* A step up keeps the row full until the next state, through the capital. */
    const bool justUp = announce_ && phase_ != Phase::State;
    goal_.forget();
    goal_.draw(tft, ladder_, justUp,
               LevelGoal::besideButton(tierRect(w), static_cast<int16_t>(w - 8 - BONUS_W)));

    if (current_ == nullptr) {
        Ui::drawLabel(tft, Rect{20, 110, static_cast<int16_t>(w - 40), 20}, tr("No states available"),
                      Ui::error(), 2, Align::Center);
        return;
    }

    const Rect ir = imageRect(w, h);
    tft.fillRect(ir.x - 2, ir.y - 2, ir.w + 4, ir.h + 4, Ui::bg());
    tft.drawRect(ir.x - 2, ir.y - 2, ir.w + 4, ir.h + 4, Ui::outline());
    Ui::drawCountryImageTinted(tft, mnf_state_map(current_->code), ir,
                               Ui::bg(), Ui::rgb(36, 132, 204));

    const bool capitalRound = (phase_ == Phase::CapitalBonus || phase_ == Phase::FeedbackCapital);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::readOn(capitalRound ? Ui::rgb(255, 200, 0) : Ui::text(), Ui::bg()), Ui::bg());

    char prompt[144];
    if (capitalRound) {
        snprintf(prompt, sizeof(prompt), tr("Bonus! Capital of %s?"), current_->name);
        tft.drawString(prompt, static_cast<int16_t>(w / 2), l.capitalPromptY, 2);
    } else {
        if (announce_) {
            SIC::levelLine(ladder_.level(), prompt, sizeof(prompt), Lang::tr);   // a step up
            tft.setTextColor(Ui::readOn(Ui::rgb(255, 200, 0), Ui::bg()), Ui::bg());
        } else {
            snprintf(prompt, sizeof(prompt), "%s", tr("Which state?"));
        }
        tft.drawString(prompt, static_cast<int16_t>(w / 2), l.promptY, 2);
    }

    /* And in words, in the empty column right of the picture; upright there
     * is none, and the dots say it alone. */
    if (w > h) {
        const int16_t x = static_cast<int16_t>(l.imageX + IMAGE_SIZE + 2 + 5);
        LevelGoal::column(tft, ladder_, justUp, Rect{x, 56, static_cast<int16_t>(w - 4 - x), 72});
    }

    const bool showingFeedback =
        (phase_ == Phase::FeedbackState || phase_ == Phase::FeedbackCapital);

    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        const StateFact* opt = options_[i];
        if (opt == nullptr) continue;

        uint16_t fill = Ui::panel();
        uint16_t tc   = Ui::text();
        if (showingFeedback) {
            if (i == correctBtn_) { fill = Ui::success(); tc = Ui::inkFor(fill); }
            else if (i == static_cast<uint8_t>(selected_)) { fill = Ui::error(); tc = Ui::inkFor(fill); }
        }

        const char* label = capitalRound ? opt->capital : opt->name;
        const Rect r = answerRect(i, w, h);
        Ui::drawButton(tft, r, label, fill, Ui::outline(), tc, false, 2);
    }
    /* The d-pad starts on the first answer, not on Level, where one OK too
     * many moved the player to another level, which is kept (issue 176).
     * The same rect for every question, so a new one leaves the ring where
     * the player put it. */
    Ui::setNextStop(tft, answerRect(0, w, h));

    tft.setTextDatum(TL_DATUM);
}
