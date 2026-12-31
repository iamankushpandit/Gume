// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SpanishGame.h"
#include "engine/AppRegistry.h"
#include "TallNote.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {

namespace Es = SpanishCourse;

/* Where a mark goes, per font, in rows from the top of the glyph cell. Read
 * off the fonts themselves: font 1's lower case starts at row 2 with the i's
 * dot at row 0; font 2's at row 6 with the dot at row 4; font 4's at row 6
 * with the dot at rows 1-3. The rows above the lower case are painted over
 * first, which takes the i's dot away so an i with an accent is not an i
 * with a dot and an accent. */
struct MarkRows {
    uint8_t height;   // the font's cell height, for centring
    uint8_t top;      // first row of the mark
    uint8_t rows;     // how many rows it takes
    uint8_t clear;    // rows from 0 to clear before it is drawn
    uint8_t thick;    // 2 on the big font, so it reads at that size
};

MarkRows markRows(uint8_t font) {
    switch (font) {
        case 4: return {26, 1, 4, 6, 2};
        case 2: return {16, 2, 3, 6, 1};
        default: return {8, 0, 2, 2, 1};
    }
}

/* A Spanish word, centred on `cx` with its cell's middle at `cy`: the ASCII
 * letters, then each mark over its letter. The prefix of the word up to the
 * marked letter is measured, so the mark lands on the letter the panel
 * actually drew rather than a guessed advance. */
void drawWord(Ui::Renderer& tft, const char* utf8, int16_t cx, int16_t cy, uint8_t font,
              uint16_t ink, uint16_t bg) {
    Es::Folded f;
    Es::fold(utf8, f);
    const MarkRows m = markRows(font);
    const int16_t left = static_cast<int16_t>(cx - tft.textWidth(f.text, font) / 2);
    const int16_t top = static_cast<int16_t>(cy - m.height / 2);
    tft.setTextColor(ink, bg);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(f.text, left, top, font);

    for (uint8_t i = 0; i < f.marks; ++i) {
        char prefix[Es::FOLD_MAX];
        memcpy(prefix, f.text, f.at[i]);
        prefix[f.at[i]] = '\0';
        const char one[2] = {f.text[f.at[i]], '\0'};
        const int16_t x0 = static_cast<int16_t>(left + tft.textWidth(prefix, font));
        const int16_t cw = static_cast<int16_t>(tft.textWidth(one, font));
        const int16_t mid = static_cast<int16_t>(x0 + cw / 2);
        const int16_t t = static_cast<int16_t>(top + m.top);
        const int16_t b = static_cast<int16_t>(t + m.rows - 1);

        tft.fillRect(x0, top, cw, m.clear, bg);
        for (uint8_t k = 0; k < m.thick; ++k) {
            switch (f.mark[i]) {
                case Es::Mark::Acute:
                    tft.drawLine(mid - 1 + k, b, mid + 1 + k, t, ink);
                    break;
                case Es::Mark::Tilde: {
                    const int16_t l = static_cast<int16_t>(x0 + 1);
                    const int16_t r = static_cast<int16_t>(x0 + cw - 2);
                    const int16_t q = static_cast<int16_t>((r - l) / 4);
                    const int16_t y = static_cast<int16_t>(t + k);
                    const int16_t yb = static_cast<int16_t>(b - (m.thick - 1) + k);
                    tft.drawLine(l, yb, l + q, y, ink);
                    tft.drawLine(l + q, y, r - q, yb, ink);
                    tft.drawLine(r - q, yb, r, y, ink);
                    break;
                }
                case Es::Mark::Diaeresis:
                    tft.fillRect(x0 + cw / 4, b - m.thick + 1, m.thick, m.thick, ink);
                    tft.fillRect(x0 + cw - cw / 4 - m.thick, b - m.thick + 1, m.thick, m.thick, ink);
                    break;
            }
        }
    }
}

int16_t wordWidth(Ui::Renderer& tft, const char* utf8, uint8_t font) {
    Es::Folded f;
    Es::fold(utf8, f);
    return static_cast<int16_t>(tft.textWidth(f.text, font));
}

}  // namespace

const char* SpanishGame::title() const {
    return spanishAppMetadata().screenTitle != nullptr
        ? spanishAppMetadata().screenTitle
        : spanishAppMetadata().title;
}

void SpanishGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    best_ = static_cast<uint16_t>(host.getScore(spanishAppMetadata().score->bestKey, 0));
    ladder_.start(Es::LEVEL_COUNT, host.courseLevel());
    deck_.reset(Es::poolSize(ladder_.level()));
    announce_ = false;
    newQuestion();
    markDirty();
}

/* The same four rects Math, Space and Roman use; in a language with tall
 * letters, Space's there (TallNote.h), or the tip runs onto the answers. */
Rect SpanishGame::answerRect(uint8_t index) const {
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(18 + col * 152),
                static_cast<int16_t>(Lang::tall() ? TallNote::LAND_TOP + row * TallNote::LAND_STEP : 144 + row * 46),
                132, 38};
}

/* A line of prompt at font 2 over the word at font 4. */
Rect SpanishGame::questionRect() const {
    return Rect{20, 66, 280, Lang::tall() ? TallNote::LAND_PANEL_H : int16_t{58}};
}

/* Derived from the panel above and the buttons below, never typed in. */
Rect SpanishGame::noteRect() const {
    const Rect q = questionRect();
    const int16_t top = static_cast<int16_t>(q.y + q.h + 1);
    return Rect{14, top, static_cast<int16_t>(GAME_CANVAS_WIDTH - 28),
                static_cast<int16_t>(answerRect(0).y - top - 1)};
}

void SpanishGame::newQuestion() {
    item_ = deck_.next(esp_random());
    Es::make(ladder_.level(), item_, esp_random(), q_);
    selected_ = -1;
    answered_ = false;

    /* The button trackers too: the two buttons never highlighted go from 0
     * to 0, and without this they would keep the last question's words. */
    drawnQuestion_ = false;
    drawnHeader_ = false;
    drawnNote_ = 0xFF;
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
}

void SpanishGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (answered_) {
        newQuestion();
        markDirty();   // content in rects that have not moved
        return;
    }

    for (uint8_t i = 0; i < 4; ++i) {
        if (!answerRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        selected_ = static_cast<int8_t>(i);
        answered_ = true;
        const bool right = (i == q_.correct);
        announce_ = false;
        if (right) {
            ++score_;
            ++streak_;
            if (host.saveBestScore(spanishAppMetadata().score->bestKey, score_, false)) {
                best_ = score_;
            }
        } else {
            streak_ = 0;
            deck_.missed(item_);   // before the ladder moves
        }
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            deck_.reset(Es::poolSize(ladder_.level()));
        }
        if (step == Course::Ladder::Step::Up) {
            announce_ = true;   // named over the next question
            host.pulseRgb(0, 255, 40, 450);
            host.playSound(Sound::LevelUp);
        } else {
            right ? host.beepOk() : host.beepError();
        }
        markDirty();
        return;
    }
}

void SpanishGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnStreak_ = 0xFFFF;
    drawnHeader_ = false;
    drawnQuestion_ = false;
    drawnNote_ = 0xFF;
}

/* The panel fills itself opaquely before the text goes down, so a short word
 * cannot leave the tail of a long one behind it. */
void SpanishGame::drawQuestion(Ui::Renderer& tft) {
    const Rect r = questionRect();
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, Ui::panel());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::outline());
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);

    tft.setTextColor(Ui::muted(), Ui::panel());
    tft.setTextDatum(TC_DATUM);
    tft.drawString(Es::prompt(q_.ask, Lang::tr), cx, static_cast<int16_t>(r.y + 5), Ui::Type::Text);
    drawWord(tft, Es::subject(q_), cx, static_cast<int16_t>(r.y + 39), 4, Ui::text(),
             Ui::panel());
    tft.setTextDatum(TL_DATUM);
}

/* One line of prompt before an answer; the pair and the topic's tip after
 * one. Cleared whole first, since the two are different heights. */
void SpanishGame::drawNote(Ui::Renderer& tft) {
    const Rect r = noteRect();
    /* To the answers' first row: a tablet's letters are larger, and the tail
     * of a tip's g or comma reaches the row the strip leaves free there. */
    tft.fillRect(r.x, r.y, r.w, r.h + 1, Ui::bg());
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);

    if (!answered_) {
        char prompt[96];
        if (announce_) {
            Es::levelLine(ladder_.level(), prompt, sizeof(prompt), Lang::tr);
            tft.setTextColor(Ui::readOn(Ui::success(), Ui::bg()), Ui::bg());
        } else {
            if (!LevelGoal::words(tft, ladder_, r.w, prompt, sizeof(prompt))) {
                snprintf(prompt, sizeof(prompt), "%s", tr("Tap the answer"));
            }
            tft.setTextColor(Ui::muted(), Ui::bg());
        }
        tft.setTextDatum(TC_DATUM);
        tft.drawString(prompt, cx, static_cast<int16_t>(r.y + (Lang::tall() ? 9 : 1)), 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    char pair[64];
    Es::pairLine(q_.word, pair, sizeof(pair));
    const uint16_t ink = Ui::readOn(selected_ == q_.correct ? Ui::success() : Ui::error(), Ui::bg());
    /* A tall tip stands under the pair with its marks: 34 rows for the two. */
    const bool tall = Lang::tall();
    drawWord(tft, pair, cx, static_cast<int16_t>(r.y + (tall ? 6 : 4)), 1, ink, Ui::bg());
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TC_DATUM);
    /* The tip is written to fit one line in English; a translation is
     * fitted to the same room. */
    char tip[160];
    Ui::fitInto(tft, tr(Es::tipFor(q_.word)), tip, sizeof(tip), static_cast<int16_t>(r.w - 4), Ui::Type::Caption);
    tft.drawString(tip, cx, static_cast<int16_t>(r.y + (tall ? 17 : 10)), Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}

void SpanishGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    if (!drawnQuestion_) {
        drawQuestion(tft);
        drawnQuestion_ = true;
    }

    /* Score and Streak move on every answer and Streak resets, so both ends
     * are cleared before either is written. */
    if (!drawnHeader_ || score_ != drawnScore_ || streak_ != drawnStreak_) {
        tft.fillRect(10, 33, 150, 32, Ui::bg());
        tft.fillRect(GAME_CANVAS_WIDTH - 10 - 150, 33, 150, 32, Ui::bg());
        char buf[96];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
        tft.drawString(buf, 10, 35, 2);
        snprintf(buf, sizeof(buf), tr("Correct %u"), static_cast<unsigned>(score_));
        tft.drawString(buf, 10, 52, 1);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
        tft.drawString(buf, GAME_CANVAS_WIDTH - 10, 35, 2);
        if (best_ > 0) {
            snprintf(buf, sizeof(buf), tr("Best %u"), static_cast<unsigned>(best_));
        } else {
            snprintf(buf, sizeof(buf), "%s", tr("Best --"));
        }
        tft.drawString(buf, GAME_CANVAS_WIDTH - 10, 52, 1);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnStreak_ = streak_;
        drawnHeader_ = true;
        goal_.forget();
    }

    /* The dots move with every answer: a miss with no streak to lose changes
     * nothing else up here. */
    {
        char streak[48];
        snprintf(streak, sizeof(streak), tr("Streak %u"), static_cast<unsigned>(streak_));
        goal_.beside(tft, ladder_, answered_ && announce_, 10, ladder_.level(), GAME_CANVAS_WIDTH - 10, streak, 35);
    }

    /* Only the buttons whose colour changed. drawButton fills its rect
     * opaquely, and the word is drawn over it here so its marks can be. */
    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t state = 0;
        if (answered_) {
            if (i == q_.correct) state = 1;
            else if (i == selected_) state = 2;
        }
        if (state == drawnButton_[i]) {
            continue;
        }
        const uint16_t fill = state == 1 ? Ui::success() : (state == 2 ? Ui::error() : Ui::accent());
        const Rect r = answerRect(i);
        const char* label = Es::optionText(q_, i);
        /* Measured: TFT_eSPI cuts an overlong string at the edge with no
         * mark, and the mock-ups cannot show that. */
        const uint8_t font = wordWidth(tft, label, 2) <= r.w - 12 ? 2 : 1;
        Ui::drawButton(tft, r, "", fill, Ui::outline(), Ui::onFill(fill), false, font);
        drawWord(tft, label, static_cast<int16_t>(r.x + r.w / 2),
                 static_cast<int16_t>(r.y + r.h / 2), font, Ui::onFill(fill), fill);
        drawnButton_[i] = state;
    }

    const uint8_t note = answered_ ? (selected_ == q_.correct ? 1 : 2) : 0;
    if (note != drawnNote_) {
        drawNote(tft);
        drawnNote_ = note;
    }
}
