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

namespace {
namespace OC = OddOneCourse;
constexpr uint16_t YELLOW = 0xFEC0;
constexpr uint32_t RIGHT_HOLD_MS = 700;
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

constexpr AppScoreInfo ODD_ONE_OUT_SCORE = {
    "oddone", "Odd One", "oddRun", "right", false
};

constexpr AppMetadata ODD_ONE_OUT_METADATA = {
    "oddone",
    "Odd One",
    "Odd One Out",
    "Find different.",
    "Odd One",
    "Beat the others; 5 wrong in a row ends it.",
    &ODD_ONE_OUT_SCORE,
    LauncherIcon::OddOneOut,
    20,
    true,
};

const char* ordinal(uint8_t n) {
    switch (n) {
        case 1: return "st";
        case 2: return "nd";
        case 3: return "rd";
        default: return "th";
    }
}
}

const AppMetadata& oddOneOutAppMetadata() {
    return ODD_ONE_OUT_METADATA;
}

const char* OddOneOutGame::title() const {
    return oddOneOutAppMetadata().screenTitle != nullptr
        ? oddOneOutAppMetadata().screenTitle
        : oddOneOutAppMetadata().title;
}

/* A new visit, Play again, or New game from the Carry on card: a new run.
 * The level does not start over. */
void OddOneOutGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    misses_ = 0;
    over_ = false;
    sumUs_ = 0;
    fastestUs_ = 0;
    loadRivals(host);
    ladder_.start(OC::LEVEL_COUNT, host.courseLevel());
    recent_.reset();
    announce_ = false;
    newRound();
    markDirty();
}

/* A run under way is something to come back to; a finished one is not. */
Game::Keep OddOneOutGame::keepsGame() const {
    return rounds_ > 0 && !over_ ? Keep::Ask : Keep::No;
}

/* The answer stays shown for the rest of its time. */
void OddOneOutGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(feedbackUntil_, awayMs);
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

Rect OddOneOutGame::againRect() {
    return Rect{24, 208, 132, 28};
}

Rect OddOneOutGame::homeRect() {
    return Rect{164, 208, 132, 28};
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
}

int8_t OddOneOutGame::touchedItem(int16_t x, int16_t y) const {
    for (uint8_t i = 0; i < 9; ++i) {
        if (itemRect(i).contains(x, y, TOUCH_HIT_SLOP)) {
            return i;
        }
    }
    return -1;
}

/* One card, from its own colour, shape, size and turn. */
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
}

void OddOneOutGame::update(AppContext& host, const TouchPoint& touch) {
    if (over_) {
        if (!touch.justPressed) return;
        if (againRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.beepOk();
            begin(host);
        } else if (homeRect().contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            host.goHome();
        }
        return;
    }
    if (answered_) {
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
    if (right) {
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
    feedbackUntil_ = millis() + (right ? RIGHT_HOLD_MS : WRONG_HOLD_MS);
    markDirty();
}

void OddOneOutGame::renderStatic(AppContext& host) {
    if (over_) {
        renderOver(host);
        return;
    }
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    /* The line under the header: what to do, or over the first grid of a new
     * level, its name. */
    if (banner_) {
        char line[OC::LEVEL_LINE_MAX + 1];
        OC::levelLine(round_.level, line, sizeof(line));
        tft.setTextColor(YELLOW, Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(line, GAME_CANVAS_WIDTH / 2, 60, 2);
        tft.setTextDatum(TL_DATUM);
    } else {
        Ui::drawLabel(tft, Rect{8, 52, 304, 16}, "Tap the one that is different",
                      Ui::muted(), 1, Align::Center);
    }

    /* The nine cards are fixed for the round. */
    for (uint8_t i = 0; i < OC::CARDS; ++i) {
        drawItem(tft, i);
    }

    drawnRings_ = false;
    drawnReaction_ = false;
    drawnTarget_ = false;
    drawnScore_ = 0xFFFF;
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
    char line[64];
    uint16_t colour = Ui::text();
    const int8_t target = targetRival();
    if (target >= 0) {
        const Standing& r = rivals_[target];
        if (r.avgUs > 0) {
            snprintf(line, sizeof(line), "To beat: %s, %u right, avg %lu us", r.name,
                     static_cast<unsigned>(r.right), static_cast<unsigned long>(r.avgUs));
        }
        /* A long name and a long average do not both fit: the count is what
         * ranks, so the average goes. */
        if (r.avgUs == 0 || tft.textWidth(line, 2) > TARGET_LINE.w) {
            snprintf(line, sizeof(line), "To beat: %s, %u right", r.name,
                     static_cast<unsigned>(r.right));
        }
    } else if (rivalCount_ > 0) {
        snprintf(line, sizeof(line), "%s", "Ahead of every other player!");
        colour = Ui::success();
    } else if (hasOwnBest_) {
        snprintf(line, sizeof(line), "Your best: %u right, avg %lu us",
                 static_cast<unsigned>(ownBestRight_), static_cast<unsigned long>(ownBestAvgUs_));
        colour = Ui::muted();
    } else {
        snprintf(line, sizeof(line), "%s", "No other player has a run to beat yet");
        colour = Ui::muted();
    }
    tft.setTextColor(colour, Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(line, GAME_CANVAS_WIDTH / 2, TARGET_LINE.y + TARGET_LINE.h / 2, 2);
    tft.setTextDatum(TL_DATUM);
}

void OddOneOutGame::renderDynamic(AppContext& host) {
    if (over_) {
        return;
    }
    Ui::Renderer& tft = host.display();

    if (score_ != drawnScore_ || misses_ != drawnMisses_) {
        tft.fillRect(10, 33, 150, 18, Ui::bg());
        tft.fillRect(GAME_CANVAS_WIDTH - 8 - 140, 33, 140, 18, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        char buf[32];
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), "Level %u  Right %u", static_cast<unsigned>(round_.level),
                 static_cast<unsigned>(score_));
        tft.drawString(buf, 10, 35, 2);
        /* Wrong in a row, out of the five that end the run: red from three. */
        tft.setTextColor(misses_ >= 3 ? Ui::error() : Ui::text(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), "Wrong %u of %u", static_cast<unsigned>(misses_),
                 static_cast<unsigned>(MISSES_TO_END));
        tft.drawString(buf, GAME_CANVAS_WIDTH - 8, 35, 2);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnMisses_ = misses_;
        drawnTarget_ = false;
    }

    if (!drawnTarget_) {
        renderTarget(tft);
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
     * fastest right answer of the visit. */
    if (answered_ && !drawnReaction_) {
        tft.fillRect(8, 52, 304, 16, Ui::bg());
        char line[48];
        if (fastestUs_ > 0) {
            snprintf(line, sizeof(line), "Reaction %lu us   Fastest %lu us",
                     static_cast<unsigned long>(reactionUs_),
                     static_cast<unsigned long>(fastestUs_));
        } else {
            snprintf(line, sizeof(line), "Reaction %lu us",
                     static_cast<unsigned long>(reactionUs_));
        }
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(line, GAME_CANVAS_WIDTH / 2, 60, 1);
        tft.setTextDatum(TL_DATUM);
        drawnReaction_ = true;
    }
}

/* The run is over: how it went, where it places, and everyone's best. */
void OddOneOutGame::renderOver(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    const int16_t cx = GAME_CANVAS_WIDTH / 2;
    char line[64];

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::error(), Ui::bg());
    tft.drawString("Five wrong in a row", cx, 44, 2);

    tft.setTextColor(Ui::text(), Ui::bg());
    snprintf(line, sizeof(line), "This run: %u right, avg %lu us",
             static_cast<unsigned>(score_), static_cast<unsigned long>(averageUs()));
    tft.drawString(line, cx, 62, 2);

    tft.setTextColor(YELLOW, Ui::bg());
    if (tableCount_ > 1) {
        snprintf(line, sizeof(line), "You placed %u%s of %u", static_cast<unsigned>(place_),
                 ordinal(place_), static_cast<unsigned>(tableCount_));
    } else {
        snprintf(line, sizeof(line), "%s", newBest_ ? "Your best run yet" : "Run over");
    }
    tft.drawString(line, cx, 86, 4);
    if (tableCount_ > 1 && newBest_) {
        tft.setTextColor(Ui::success(), Ui::bg());
        tft.drawString("Your best run yet", cx, 106, 1);
    }

    /* Everyone's best, with this run among them. */
    for (uint8_t i = 0; i < tableCount_; ++i) {
        const Standing& s = table_[i];
        const int16_t y = static_cast<int16_t>(112 + i * 15);
        tft.setTextColor(s.you ? YELLOW : Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(line, sizeof(line), "%u.", static_cast<unsigned>(i + 1));
        tft.drawString(line, 24, y, 2);
        tft.drawString(s.name, 48, y, 2);
        tft.setTextDatum(TR_DATUM);
        snprintf(line, sizeof(line), "%u right", static_cast<unsigned>(s.right));
        tft.drawString(line, 196, y, 2);
        if (s.avgUs > 0) {
            snprintf(line, sizeof(line), "%lu us", static_cast<unsigned long>(s.avgUs));
        } else {
            snprintf(line, sizeof(line), "%s", "-");
        }
        tft.drawString(line, 296, y, 2);
    }
    tft.setTextDatum(TL_DATUM);

    Ui::drawButton(tft, againRect(), "Play again", Ui::success(), Ui::outline(), TFT_BLACK);
    Ui::drawButton(tft, homeRect(), "Home", Ui::panel(), Ui::outline(), Ui::text());
}
