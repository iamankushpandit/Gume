// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "OddOneOutGame.h"
#include "engine/AppRegistry.h"
#include "hal/PlayAbilities.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

namespace {
namespace OC = OddOneCourse;
constexpr uint16_t YELLOW = 0xFEC0;
/* Timed: a right answer holds for the chart (OddOneOutModes.cpp), a wrong
 * one this long, with both rings up. Practice holds until Next. */
constexpr uint32_t WRONG_HOLD_MS = 1600;
/* A ring round a card sits 2 and 3 px outside it; the cards stand 20px
 * apart across and 10px down, so neither reaches the next card. */
constexpr int16_t RING = 3;

/* A player's best run: its right answers (the score the Scores screen
 * ranks), and that run's average reaction time beside it. */
constexpr const char* RUN_KEY = "oddRun";
constexpr const char* RUN_AVG_KEY = "oddRunUs";

/* Under the grid: who to beat next. The cards and their rings end at 213. */
constexpr Rect TARGET_LINE = {8, 217, 304, 18};

}

const char* OddOneOutGame::title() const {
    return oddOneOutAppMetadata().screenTitle != nullptr
        ? oddOneOutAppMetadata().screenTitle
        : oddOneOutAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the choice of mode,
 * with the one this player chose last drawn first. The level does not
 * start over. */
void OddOneOutGame::begin(AppContext& host) {
    save_ = OddOneTimes::Save{};
    host.loadBlob(OddOneTimes::SAVE_KEY, &save_, sizeof(save_));
    OddOneTimes::sanitise(save_);
    mode_ = OddOneTimes::modeOf(save_);
    phase_ = Phase::Choose;
    over_ = false;
    rounds_ = 0;
    ladder_.start(OC::LEVEL_COUNT, host.courseLevel());
    markFullDirty();
}

/* A run in the chosen mode; Play again starts one in the same mode. */
void OddOneOutGame::startRun(AppContext& host) {
    phase_ = Phase::Play;
    score_ = 0;
    rounds_ = 0;
    misses_ = 0;
    over_ = false;
    sumUs_ = 0;
    fastestUs_ = 0;
    loadRivals(host);
    recent_.reset();
    announce_ = false;
    newRound();
    markDirty();
}

/* A run under way, timed or practice, is something to come back to; a
 * finished one is not, and neither is the choice of mode. */
Game::Keep OddOneOutGame::keepsGame() const {
    if (phase_ == Phase::Choose) return Keep::No;
    return rounds_ > 0 && !over_ ? Keep::Ask : Keep::No;
}

/* Timed: the answer, and the chart after it, stay shown for the rest of
 * their time. Practice has no clock; both stamps are 0 there. The reaction
 * clock needs nothing: the full repaint that follows starts it again. */
void OddOneOutGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(feedbackUntil_, awayMs);
    movedOn(chartAt_, awayMs);
}

/* Every other player's best run, and this player's own. Players who have
 * never finished a run have nothing to beat and are left out. */
void OddOneOutGame::loadRivals(AppContext& host) {
    rivalCount_ = 0;
    hasOwnBest_ = false;
    const uint8_t count = host.consolePlayerCount();
    const uint8_t active = host.consolePlayerActive();
    for (uint8_t slot = 0; slot < count && slot < MAX_RIVALS; ++slot) {
        uint32_t right = 0;
        if (!host.consolePlayerScore(slot, RUN_KEY, right) || right == 0) continue;
        uint32_t avg = 0;
        host.consolePlayerScore(slot, RUN_AVG_KEY, avg);
        if (slot == active) {
            hasOwnBest_ = true;
            ownBestRight_ = static_cast<uint16_t>(right);
            ownBestAvgUs_ = avg;
            continue;
        }
        Standing& s = rivals_[rivalCount_++];
        host.consolePlayerName(slot, s.name, sizeof(s.name));
        s.right = static_cast<uint16_t>(right);
        s.avgUs = avg;
        s.you = false;
    }
}

uint32_t OddOneOutGame::averageUs() const {
    return score_ > 0 ? static_cast<uint32_t>(sumUs_ / score_) : 0;
}

/* More right answers wins; between equal counts, the faster average. An
 * average of 0 is one not recorded, and loses the tie. */
bool OddOneOutGame::ahead(uint16_t aRight, uint32_t aAvgUs, uint16_t bRight, uint32_t bAvgUs) {
    if (aRight != bRight) return aRight > bRight;
    if (aRight == 0 || aAvgUs == 0) return false;
    return bAvgUs == 0 || aAvgUs < bAvgUs;
}

int8_t OddOneOutGame::targetRival() const {
    const uint32_t avg = averageUs();
    int8_t best = -1;
    for (uint8_t i = 0; i < rivalCount_; ++i) {
        const Standing& r = rivals_[i];
        if (!ahead(r.right, r.avgUs, score_, avg)) continue;
        if (best < 0 || ahead(rivals_[best].right, rivals_[best].avgUs, r.right, r.avgUs)) {
            best = static_cast<int8_t>(i);
        }
    }
    return best;
}

/* Five wrong in a row: keep the run if it is this player's best, and rank
 * it against everyone else's. Guest's run is ranked but, as with everything
 * of Guest's, not kept. */
void OddOneOutGame::endRun(AppContext& host) {
    const uint32_t avg = averageUs();
    newBest_ = false;
    if (score_ > 0 && (!hasOwnBest_ || ahead(score_, avg, ownBestRight_, ownBestAvgUs_))) {
        newBest_ = host.consolePlayerActive() != 0xFF;
        host.setScore(RUN_AVG_KEY, avg);
        host.saveBestScore(RUN_KEY, score_, false);
    }

    tableCount_ = 0;
    for (uint8_t i = 0; i < rivalCount_; ++i) {
        table_[tableCount_++] = rivals_[i];
    }
    Standing& you = table_[tableCount_++];
    /* English, and drawn through tr() with every name: the table outlives a
     * change of language. */
    snprintf(you.name, sizeof(you.name), "%s", "You");
    you.right = score_;
    you.avgUs = avg;
    you.you = true;
    /* Insertion sort, best first; an equal run stays behind the one already
     * there, so the others keep their place against a tie. Six lines at most. */
    for (uint8_t i = 1; i < tableCount_; ++i) {
        const Standing s = table_[i];
        uint8_t j = i;
        while (j > 0 && ahead(s.right, s.avgUs, table_[j - 1].right, table_[j - 1].avgUs)) {
            table_[j] = table_[j - 1];
            --j;
        }
        table_[j] = s;
    }
    place_ = 1;
    for (uint8_t i = 0; i < tableCount_; ++i) {
        if (table_[i].you) place_ = static_cast<uint8_t>(i + 1);
    }

    over_ = true;
    host.playSound(newBest_ ? Sound::HighScore : Sound::GameOver);
    markFullDirty();
}

Rect OddOneOutGame::itemRect(uint8_t index) const {
    const uint8_t col = index % 3;
    const uint8_t row = index / 3;
    return Rect{static_cast<int16_t>(36 + col * 86), static_cast<int16_t>(70 + row * 50), 66, 40};
}

void OddOneOutGame::newRound() {
    /* Nine new cards and a new odd one out. A layout change, and it lives here
     * so no caller can deal a round and forget. */
    markFullDirty();
    for (uint8_t tries = 0; tries < 20; ++tries) {
        OC::deal(ladder_.level(), esp_random(), round_);
        if (!recent_.recentlyUsed(OC::token(round_))) break;
    }
    recent_.remember(OC::token(round_));
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    answered_ = false;
    feedbackUntil_ = 0;
    chartDue_ = false;
    chartUp_ = false;
    chartAt_ = 0;
}

int8_t OddOneOutGame::touchedItem(int16_t x, int16_t y) const {
    for (uint8_t i = 0; i < 9; ++i) {
        if (itemRect(i).contains(x, y, TOUCH_HIT_SLOP)) {
            return i;
        }
    }
    return -1;
}

namespace {
/* The radius of a marked card's hole. A triangle of BASE_SIZE holds a circle
 * of about 0.6 of it, so a third leaves colour all round the hole. */
constexpr int16_t MARK_R = 4;
static_assert(MARK_R * 3 <= OC::BASE_SIZE, "the mark must leave the shape's colour round it");
}   // namespace

/* One card, from its own colour, shape, size and turn, and its mark where
 * colour is not enough (OddOneCourse::holeDrawn()). */
void OddOneOutGame::drawItem(Ui::Renderer& tft, uint8_t index) const {
    const Rect r = itemRect(index);
    const OC::Card& card = round_.cards[index];
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::surface());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
    const int16_t size = card.size;
    switch (card.shape) {
        case OC::Shape::Circle:
            tft.fillCircle(cx, cy, size, card.colour);
            tft.drawCircle(cx, cy, size, Ui::outline());
            break;
        case OC::Shape::Square:
            /* The fill a pixel inside its outline, which covers that pixel
             * anyway: a fill and an outline of one rectangle is what the
             * d-pad's selector stops at, and a square in a card would make the
             * card a panel with a control in it rather than the control. */
            tft.fillRoundRect(cx - size + 1, cy - size + 1, size * 2 - 2, size * 2 - 2, 2, card.colour);
            tft.drawRoundRect(cx - size, cy - size, size * 2, size * 2, 3, Ui::outline());
            break;
        case OC::Shape::Triangle:
            if (card.upsideDown) {
                tft.fillTriangle(cx, cy + size, cx - size, cy - size, cx + size, cy - size, card.colour);
                tft.drawTriangle(cx, cy + size, cx - size, cy - size, cx + size, cy - size, Ui::outline());
            } else {
                Ui::drawTriangleShape(tft, cx, cy, size, card.colour, true);
                Ui::drawTriangleShape(tft, cx, cy, size, Ui::outline(), false);
            }
            break;
    }
    if (OC::holeDrawn(card, (PlayAbilities::provided() & PlayAbilities::COLOUR) != 0,
                      Ui::currentTheme() == Ui::Theme::ColourSafe)) {
        /* A hole the card's own ground shows through, at the middle of the
         * shape's mass: a triangle's is a third of the way in from its base.
         * A colour round never changes a card's size, so the shape is
         * BASE_SIZE and MARK_R leaves its colour all round the hole. */
        int16_t my = cy;
        if (card.shape == OC::Shape::Triangle) {
            my = static_cast<int16_t>(card.upsideDown ? cy - size / 3 : cy + size / 3);
        }
        tft.fillCircle(cx, my, MARK_R, Ui::surface());
        tft.drawCircle(cx, my, MARK_R, Ui::outline());
    }
}

void OddOneOutGame::update(AppContext& host, const TouchPoint& touch) {
    if (phase_ == Phase::Choose) {
        updateChoose(host, touch);
        return;
    }
    if (over_) {
        if (!touch.justPressed) return;
        if (againRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.beepOk();
            startRun(host);
        } else if (homeRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.goHome();
        }
        return;
    }
    if (answered_ && practice()) {
        /* No clock: the next grid when the player asks for it. */
        if (touch.justPressed && nextRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            newRound();
        }
        return;
    }
    if (answered_) {
        if (chartDue_ && !chartUp_ && millis() >= chartAt_) {
            chartUp_ = true;
            markDirty();
        }
        if (millis() >= feedbackUntil_) {
            if (misses_ >= MISSES_TO_END) {
                endRun(host);
            } else {
                newRound();
            }
        }
        /* Nothing else is live while the answer shows: the next grid is
         * dealt before any tap is judged against it. */
        return;
    }
    if (!touch.justPressed) {
        return;
    }
    const int8_t item = touchedItem(touch.x, touch.y);
    if (item < 0) {
        return;
    }
    /* One try: the odd card is shown either way. Tapping round the grid
     * used to find it every time, and climbed with it. */
    reactionUs_ = micros() - shownUs_;
    selected_ = item;
    answered_ = true;
    ++rounds_;
    const bool right = item == round_.odd;
    if (practice()) {
        /* Nothing timed and nothing that ends: a tally, and the level. */
        if (right) ++score_;
    } else if (right) {
        ++score_;
        misses_ = 0;
        sumUs_ += reactionUs_;
        if (fastestUs_ == 0 || reactionUs_ < fastestUs_) {
            fastestUs_ = reactionUs_;
        }
    } else {
        ++misses_;
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        recent_.reset();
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
    if (practice()) {
        drawnTarget_ = false;          // the strip becomes Next
    } else if (right) {
        recordTime(host);              // sets the chart's time and the hold
    } else {
        feedbackUntil_ = millis() + WRONG_HOLD_MS;
    }
    markDirty();
}

void OddOneOutGame::renderStatic(AppContext& host) {
    if (phase_ == Phase::Choose) {
        renderChoose(host);
        return;
    }
    if (over_) {
        renderOver(host);
        return;
    }
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    Ui::setNextStop(Rect{0, 0, 0, 0});   // Next names itself once it is there
    /* The line under the header: what to do, or over the first grid of a new
     * level, its name. */
    if (banner_) {
        char line[OC::LEVEL_LINE_MAX + 1];
        OC::levelLine(round_.level, line, sizeof(line), Lang::tr);
        tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(line, GAME_CANVAS_WIDTH / 2, 60, 2);
        tft.setTextDatum(TL_DATUM);
    } else {
        Ui::drawLabel(tft, Rect{8, 52, 304, 16}, tr("Tap the one that is different"),
                      Ui::muted(), 1, Align::Center);
    }

    /* The nine cards are fixed for the round. */
    for (uint8_t i = 0; i < OC::CARDS; ++i) {
        drawItem(tft, i);
    }

    drawnRings_ = false;
    drawnChart_ = false;
    drawnReaction_ = false;
    drawnTarget_ = false;
    drawnScore_ = 0xFFFF;
    drawnRounds_ = 0xFFFF;
    drawnMisses_ = 0xFF;
    /* The clock starts once the cards are on the glass. Any full repaint
     * before the tap -- coming back to the game, a notice put away -- starts
     * it again, since the cards were just drawn again. */
    if (!answered_) {
        shownUs_ = micros();
    }
}

/* Under the grid: the nearest player still ahead, or that there is none. */
void OddOneOutGame::renderTarget(Ui::Renderer& tft) const {
    tft.fillRect(TARGET_LINE.x, TARGET_LINE.y, TARGET_LINE.w, TARGET_LINE.h, Ui::bg());
    char line[192];
    uint16_t colour = Ui::text();
    const int8_t target = targetRival();
    if (target >= 0) {
        const Standing& r = rivals_[target];
        if (r.avgUs > 0) {
            snprintf(line, sizeof(line), tr("To beat: %s, %u right, avg %lu us"), r.name,
                     static_cast<unsigned>(r.right), static_cast<unsigned long>(r.avgUs));
        }
        /* A long name and a long average do not both fit: the count is what
         * ranks, so the average goes. */
        if (r.avgUs == 0 || tft.textWidth(line, 2) > TARGET_LINE.w) {
            snprintf(line, sizeof(line), tr("To beat: %s, %u right"), r.name,
                     static_cast<unsigned>(r.right));
        }
    } else if (rivalCount_ > 0) {
        snprintf(line, sizeof(line), "%s", tr("Ahead of every other player!"));
        colour = Ui::success();
    } else if (hasOwnBest_) {
        snprintf(line, sizeof(line), tr("Your best: %u right, avg %lu us"),
                 static_cast<unsigned>(ownBestRight_), static_cast<unsigned long>(ownBestAvgUs_));
        colour = Ui::muted();
    } else {
        snprintf(line, sizeof(line), "%s", tr("No other player has a run to beat yet"));
        colour = Ui::muted();
    }
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(line, GAME_CANVAS_WIDTH / 2, TARGET_LINE.y + TARGET_LINE.h / 2, 2);
    tft.setTextDatum(TL_DATUM);
}

void OddOneOutGame::renderDynamic(AppContext& host) {
    if (phase_ == Phase::Choose || over_) {
        return;
    }
    Ui::Renderer& tft = host.display();

    if (practice()) {
        if (score_ != drawnScore_ || rounds_ != drawnRounds_) {
            renderPracticeHeader(tft);
            goal_.forget();
            drawnScore_ = score_;
            drawnRounds_ = rounds_;
        }
    } else if (score_ != drawnScore_ || misses_ != drawnMisses_) {
        tft.fillRect(10, 33, 150, 18, Ui::bg());
        tft.fillRect(GAME_CANVAS_WIDTH - 8 - 140, 33, 140, 18, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        char buf[96];
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u  Right %u"), static_cast<unsigned>(round_.level),
                 static_cast<unsigned>(score_));
        tft.drawString(buf, 10, 35, 2);
        /* Wrong in a row, out of the five that end the run: red from three. */
        tft.setTextColor(Ui::readOn(misses_ >= 3 ? Ui::error() : Ui::text(), Ui::bg()), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("Wrong %u of %u"), static_cast<unsigned>(misses_),
                 static_cast<unsigned>(MISSES_TO_END));
        tft.drawString(buf, GAME_CANVAS_WIDTH - 8, 35, 2);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnMisses_ = misses_;
        drawnTarget_ = false;
        goal_.forget();
    }

    /* The dots stand between the two ends of the row, which Practice words
     * differently; its answers move the level as the others do. */
    {
        char buf[120];
        if (practice()) {
            snprintf(buf, sizeof(buf), tr("Level %u  Right %u of %u"), static_cast<unsigned>(round_.level),
                     static_cast<unsigned>(score_), static_cast<unsigned>(rounds_));
        } else {
            snprintf(buf, sizeof(buf), tr("Level %u  Right %u"), static_cast<unsigned>(round_.level),
                     static_cast<unsigned>(score_));
        }
        const int16_t from = static_cast<int16_t>(10 + tft.textWidth(buf, Ui::Type::Text) + 7);
        if (practice()) {
            snprintf(buf, sizeof(buf), "%s", tr("Practice"));
        } else {
            snprintf(buf, sizeof(buf), tr("Wrong %u of %u"), static_cast<unsigned>(misses_),
                     static_cast<unsigned>(MISSES_TO_END));
        }
        goal_.between(tft, ladder_, announce_, from,
                      static_cast<int16_t>(GAME_CANVAS_WIDTH - 8 - tft.textWidth(buf, Ui::Type::Text) - 4), 35);
    }

    if (!drawnTarget_) {
        if (practice()) {
            renderPracticeStrip(tft);
        } else {
            renderTarget(tft);
        }
        drawnTarget_ = true;
    }

    /* Answered: a green ring round the odd card, and a red one round the card
     * tapped if that was not it. Rings are drawn outside the cards, so the
     * cards are not touched; a new round repaints the whole screen. */
    if (answered_ && !drawnRings_) {
        for (uint8_t i = 0; i < OC::CARDS; ++i) {
            const bool odd = i == round_.odd;
            const bool tapped = i == static_cast<uint8_t>(selected_);
            if (!odd && !tapped) continue;
            const Rect r = itemRect(i);
            const uint16_t colour = odd ? Ui::success() : Ui::error();
            for (int16_t k = 2; k <= RING; ++k) {
                tft.drawRoundRect(r.x - k, r.y - k, r.w + 2 * k, r.h + 2 * k, 6 + k, colour);
            }
        }
        drawnRings_ = true;
    }

    /* Answered: the hint line becomes this round's reaction time, and the
     * fastest right answer of the visit -- or, in Practice, whether it was
     * right, with no time at all. */
    if (answered_ && !drawnReaction_) {
        tft.fillRect(8, 52, 304, 16, Ui::bg());
        char line[144];
        if (practice()) {
            const bool right = selected_ == static_cast<int8_t>(round_.odd);
            snprintf(line, sizeof(line), "%s",
                     right ? tr("Right! Tap Next when you are ready") : tr("Not that one: see the ringed card"));
            tft.setTextColor(Ui::readOn(right ? Ui::success() : Ui::text(), Ui::bg()), Ui::bg());
        } else if (fastestUs_ > 0) {
            snprintf(line, sizeof(line), tr("Reaction %lu us   Fastest %lu us"),
                     static_cast<unsigned long>(reactionUs_),
                     static_cast<unsigned long>(fastestUs_));
        } else {
            snprintf(line, sizeof(line), tr("Reaction %lu us"),
                     static_cast<unsigned long>(reactionUs_));
        }
        if (!practice()) {
            tft.setTextColor(Ui::text(), Ui::bg());
        }
        tft.setTextDatum(MC_DATUM);
        tft.drawString(line, GAME_CANVAS_WIDTH / 2, 60, 1);
        tft.setTextDatum(TL_DATUM);
        drawnReaction_ = true;
    }

    /* Timed, a right answer, once the ring has had its moment: this time
     * against the fastest. Drawn over the middle of the grid, which the next
     * round repaints whole anyway. */
    if (chartUp_ && !drawnChart_) {
        renderChart(tft);
        drawnChart_ = true;
    }
}
