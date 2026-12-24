// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SequenceGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
namespace CC = CalendarCourse;
constexpr uint16_t YELLOW = 0xFEC0;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number, and portrait stacks the same
 * pieces on the turned canvas -- the two track buttons, then the level and
 * the tally on a row of their own, since beside the buttons there is no room
 * left, then the question and the tiles as a taller two-by-two. Every draw
 * and every hit test asks layoutFor() with the canvas it has now, so a device
 * pivoted mid-question redraws the same question the other way up.
 *
 * The question, top to bottom: the prompt line, the subject's box, and under
 * the box a line that names a new level over its first question. */
struct Layout {
    int16_t modeX, modeY, modeW, modeH, modeStep;   // Days and Months
    Rect tally;               // the level and the tally, cleared together
    bool tallyBeside;         // right of the track buttons; else a row under them
    int16_t promptTop, promptH;
    Rect box;
    int16_t bannerH;          // the line under the box
    int16_t tileX, tileTop, tileW, tileH, colStep, rowStep;
    constexpr int16_t bannerTop() const { return static_cast<int16_t>(box.y + box.h); }
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{8, 32, static_cast<int16_t>((w - 16 - 8) / 2), 28,
                 static_cast<int16_t>((w - 16 - 8) / 2 + 8),
                 Rect{0, 64, w, 18}, false,
                 88, 16,
                 Rect{12, 110, static_cast<int16_t>(w - 24), 58},
                 16,
                 8, 194, static_cast<int16_t>((w - 16 - 8) / 2), 52,
                 static_cast<int16_t>((w - 16 - 8) / 2 + 8), 60}
        : Layout{8, 32, 120, 26, 124,
                 Rect{256, 32, static_cast<int16_t>(w - 256), 26}, true,
                 62, 16,
                 Rect{60, 84, 200, 52},
                 16,
                 8, 152, 152, 40, 159, 48};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool stacks(const Layout& l, int16_t w, int16_t h) {
    return l.modeX + l.modeStep + l.modeW <= (l.tallyBeside ? l.tally.x : w - 8) &&
           (l.tallyBeside || l.modeY + l.modeH + Ui::BUTTON_SHADOW_DY <= l.tally.y) &&
           l.tally.y + l.tally.h <= l.promptTop &&                      // tally and prompt
           l.promptTop + l.promptH <= l.box.y &&                        // prompt and box
           l.box.x + l.box.w <= w &&
           l.bannerTop() + l.bannerH <= l.tileTop &&                    // banner and tiles
           /* The landscape tiles were drawn to the canvas's last column and row
            * long before this; they stay where they are. */
           l.tileX + l.colStep + l.tileW <= w && l.tileW < l.colStep &&
           l.tileH + Ui::BUTTON_SHADOW_DY < l.rowStep &&
           l.tileTop + l.rowStep + l.tileH <= h;
}
static_assert(stacks(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape question and tiles overlap or leave the canvas");
static_assert(stacks(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait question and tiles overlap or leave the canvas");
/* The text, measured in TFT_eSPI's font 2 (CalendarCourse's own comments name
 * the longest): "How many months have" is 141px, "Level 3: Two or three days"
 * 171px across the canvas; "February, leap year" is 122px, which the box
 * holds in font 2 when font 4 does not fit; "Wednesday" is 65px on a tile. */
static_assert(PORT.box.w - 20 >= 122 && LAND.box.w - 20 >= 122,
              "the subject box is narrower than the longest subject in font 2");
static_assert(PORT.tileW - 12 >= 65 && LAND.tileW - 12 >= 65,
              "a tile is narrower than the longest name on one");
static_assert(PORT.modeW - 12 >= 43, "a portrait track button is narrower than Months");
}

const char* SequenceGame::title() const {
    return sequenceAppMetadata().screenTitle != nullptr
        ? sequenceAppMetadata().screenTitle
        : sequenceAppMetadata().title;
}

Rect SequenceGame::modeBtn(uint8_t m, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.modeX + m * l.modeStep), l.modeY, l.modeW, l.modeH};
}

Rect SequenceGame::answerTile(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const uint8_t col = i % 2;
    const uint8_t row = i / 2;
    return Rect{static_cast<int16_t>(l.tileX + col * l.colStep),
                static_cast<int16_t>(l.tileTop + row * l.rowStep), l.tileW, l.tileH};
}

void SequenceGame::startTrack(uint8_t track) {
    track_ = track;
    deck_.reset(CC::poolSize(track_, ladders_[track_].level()));
    announce_ = false;
    newQuestion();
}

void SequenceGame::newQuestion() {
    const uint8_t level = ladders_[track_].level();
    item_ = deck_.next(esp_random());
    rnd_ = esp_random();
    CC::make(track_, level, item_, rnd_, q_);
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    answered_ = false;
    feedbackUntil_ = 0;
    drawnQuestion_ = false;
    drawnTiles_ = 0xFF;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * and each track's level is the player's, kept by the runtime. */
void SequenceGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    ladders_[CC::DAYS].start(CC::DAY_LEVELS, host.courseLevel(CC::DAYS));
    ladders_[CC::MONTHS].start(CC::MONTH_LEVELS, host.courseLevel(CC::MONTHS));
    startTrack(CC::DAYS);
    markDirty();
}

/* A score is worth coming back to. With no answer given yet there is nothing
 * to lose but a choice of Days or Months, which is one tap to make again. */
Game::Keep SequenceGame::keepsGame() const {
    return rounds_ > 0 ? Keep::Ask : Keep::No;
}

/* The last answer stays coloured for the rest of its moment rather than
 * vanishing the instant the game is back. */
void SequenceGame::resume(AppContext&, uint32_t awayMs) {
    movedOn(feedbackUntil_, awayMs);
}

void SequenceGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();

    if (answered_ && now >= feedbackUntil_) {
        newQuestion();
        markDirty();
        return;
    }

    if (!touch.justPressed) return;
    const int16_t w = host.display().width(), h = host.display().height();

    // Track buttons (always live)
    for (uint8_t m = 0; m < CC::TRACKS; ++m) {
        if (modeBtn(m, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            if (track_ != m) {
                startTrack(m);
                markDirty();
            }
            return;
        }
    }

    if (answered_) return;

    for (uint8_t i = 0; i < 4; ++i) {
        if (!answerTile(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        selected_ = static_cast<int8_t>(i);
        answered_ = true;
        ++rounds_;
        const bool right = i == q_.correct;
        if (right) {
            ++score_;
        } else {
            /* Before the ladder moves: a step resets the deck. */
            deck_.missed(item_);
        }
        /* One try, so the first press is the only one the ladder hears. */
        Course::Ladder& ladder = ladders_[track_];
        const Course::Ladder::Step step = ladder.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder.level(), track_);
            deck_.reset(CC::poolSize(track_, ladder.level()));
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
        feedbackUntil_ = now + 1400UL;
        markDirty();
        return;
    }
}

void SequenceGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnHeader_ = false;
    drawnQuestion_ = false;
    drawnTiles_ = 0xFF;
}

void SequenceGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    /* Three times the English, for a translation. */
    char buf[3 * 32];
    const uint8_t level = q_.level;

    /* The two track buttons, and right of them the level and the tally. */
    if (!drawnHeader_ || track_ != drawnTrack_ || level != drawnLevel_ ||
        score_ != drawnScore_ || rounds_ != drawnRounds_) {
        for (uint8_t m = 0; m < CC::TRACKS; ++m) {
            const bool active = track_ == m;
            Ui::drawButton(tft, modeBtn(m, w, h), m == CC::DAYS ? tr("Days") : tr("Months"),
                           active ? Ui::rgb(36, 132, 204) : Ui::panel(), Ui::outline(),
                           active ? TFT_WHITE : Ui::text());
        }
        tft.fillRect(l.tally.x, l.tally.y, l.tally.w, l.tally.h, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), "%u/%u", static_cast<unsigned>(score_),
                 static_cast<unsigned>(rounds_));
        tft.drawString(buf, static_cast<int16_t>(w - 8), static_cast<int16_t>(l.tally.y + 1), 2);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(level));
        if (l.tallyBeside) {
            /* Under the tally, small, in the corner the buttons leave. */
            tft.drawString(buf, static_cast<int16_t>(w - 8), static_cast<int16_t>(l.tally.y + 18), 1);
        } else {
            /* Its own row has room for both at one size: the level left. */
            tft.setTextDatum(TL_DATUM);
            tft.drawString(buf, 8, static_cast<int16_t>(l.tally.y + 1), 2);
        }
        tft.setTextDatum(TL_DATUM);
        drawnHeader_ = true;
        drawnTrack_ = track_;
        drawnLevel_ = level;
        drawnScore_ = score_;
        drawnRounds_ = rounds_;
    }

    if (!drawnQuestion_) {
        const int16_t cx = static_cast<int16_t>(w / 2);
        const Rect& box = l.box;
        /* q_ holds the question in English; the words drawn are made again
         * here, in the language that is current, from the same item. */
        CC::Question shown;
        CC::make(track_, level, item_, rnd_, shown, Lang::tr);
        tft.fillRect(0, l.promptTop, w, l.promptH, Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(shown.prompt, cx, static_cast<int16_t>(l.promptTop + l.promptH / 2), 2);

        tft.fillRoundRect(box.x, box.y, box.w, box.h, 8, Ui::surface());
        tft.drawRoundRect(box.x, box.y, box.w, box.h, 8, Ui::rgb(36, 132, 204));
        tft.setTextColor(Ui::text(), Ui::surface());
        const uint8_t subjectFont = tft.textWidth(shown.subject, 4) > box.w - 20 ? 2 : 4;
        tft.drawString(shown.subject, cx, box.y + box.h / 2, subjectFont);

        tft.fillRect(0, l.bannerTop(), w, l.bannerH, Ui::bg());
        if (banner_) {
            CC::levelLine(track_, level, buf, sizeof(buf), Lang::tr);
            tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
            tft.drawString(buf, cx, static_cast<int16_t>(l.bannerTop() + l.bannerH / 2), 2);
        }
        tft.setTextDatum(TL_DATUM);
        drawnQuestion_ = true;
        goal_.forget();
    }
    /* The header's corner has no place for the dots, so the line under the
     * box holds them and the words; a new level's name has it first. */
    if (!banner_) {
        goal_.row(tft, ladders_[track_], announce_,
                  Rect{0, l.bannerTop(), w, l.bannerH});
    }

    const uint8_t tiles = answered_ ? 1 : 0;
    if (tiles != drawnTiles_) {
        for (uint8_t i = 0; i < 4; ++i) {
            uint16_t fill = Ui::panel();
            uint16_t tc   = Ui::text();
            if (answered_) {
                if (i == q_.correct)                           { fill = Ui::success(); tc = Ui::inkFor(fill); }
                else if (i == static_cast<uint8_t>(selected_)) { fill = Ui::error();   tc = Ui::inkFor(fill); }
            }
            CC::format(q_.label, q_.options[i], buf, sizeof(buf), Lang::tr);
            Ui::drawButton(tft, answerTile(i, w, h), buf, fill, Ui::outline(), tc, false, 2);
        }
        drawnTiles_ = tiles;
    }
}
