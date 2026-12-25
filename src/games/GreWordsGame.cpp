// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "GreWordsGame.h"
#include "GreWordTable.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

#include <cstdio>
#include <cstring>

namespace {
constexpr uint32_t REVEAL_MS = 900;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the one
 * this screen always had, number for number. Portrait uses the extra height:
 * Study's card is half as tall again, its face and its back each one block
 * centred on it (the back: the word at font 4, the meaning, the example),
 * with the three buttons under it; Quiz has the word or the line to recall
 * over four taller options, a gloss on one at font 2 where it fits. The wrapped text is wrapped for the canvas it is drawn on -- 44
 * columns of font 1 in landscape, 32 on the portrait card and 36 above the
 * portrait options -- and wrapped again when the canvas turns. Every draw and
 * hit test asks layoutFor() with the canvas it has now, so a device pivoted
 * mid-word redraws the same word the other way up. */
struct Layout {
    int16_t cardX, cardY, cardW, cardH;     // Study's card
    int16_t wordDy, posDy, hintDy;          // its face: the word, part of speech, the hint
    int16_t backWordDy;                     // its back: the word (font 2), and where the
    int16_t meaningDy, exampleDy;           // meaning and the example start, left-aligned;
    int16_t backGap;                        // or, when this is not 0, the word at font 4,
                                            // the meaning and the example as one block,
                                            // centred both ways, this far apart
    uint8_t cardCols;                       // columns of font 1 on the card
    int16_t studyX, studyTop, studyW, studyH, studyStep;   // Knew it / Didn't / Next
    int16_t quizY;                          // Quiz: centre of the word, or of one line
    int16_t quizTwoTop;                     // or the first of two lines
    uint8_t quizCols;                       // columns of font 1 above the options
    int16_t quizTextW;                      // the widest single line drawn at font 2
    int16_t optionX, optionTop, optionW, optionH, optionStep, optionInset;
    bool glossFont2;                        // a gloss that fits drawn at font 2, not 1
    int16_t footerY;                        // points and level, font 1
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{12, 58, static_cast<int16_t>(w - 24), 196,
                 80, 112, 170,
                 0, 0, 0, 10, static_cast<uint8_t>((w - 24 - 20) / 6),
                 12, 264, 64, 34, 76,
                 88, 82, static_cast<uint8_t>((w - 20) / 6), static_cast<int16_t>(w - 20),
                 8, 120, static_cast<int16_t>(w - 16), 40, 46, 7, true,
                 static_cast<int16_t>(h - 14)}
        : Layout{12, 58, 296, 130,
                 48, 78, 110,
                 18, 36, 82, 0, 44,
                 12, 192, 92, 30, 102,
                 70, 64, 44, 300,
                 10, 88, 300, 30, 34, 8, false,
                 226};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.cardCols <= GreWordsGame::WRAP_COLS && LAND.quizCols <= GreWordsGame::WRAP_COLS &&
                  PORT.cardCols <= GreWordsGame::WRAP_COLS && PORT.quizCols <= GreWordsGame::WRAP_COLS,
              "a layout wraps wider than the line buffers");
static_assert(PORT.cardX + 10 + PORT.cardCols * 6 <= PORT.cardX + PORT.cardW - 10 &&
                  PORT.quizCols * 6 <= GAME_CANVAS_HEIGHT - 20,
              "the portrait wrap is wider than the room it is drawn in");
/* Font 1 is six pixels a column. The widest gloss on an option is 35
 * columns, 210px ("accept reluctantly, without protest"): inside a portrait
 * option with its inset each side, so the font 1 fallback always fits. At
 * font 2, which portrait tries first, the widest is 222px and the room 210,
 * so the few that do not fit drop to font 1, each on its own. The widest
 * word, commensurate, is 170px at font 4, inside the portrait card and
 * canvas. */
static_assert(PORT.optionW - 2 * PORT.optionInset >= 35 * 6 && LAND.optionW - 2 * LAND.optionInset >= 35 * 6,
              "an option is narrower than the widest gloss");
static_assert(PORT.cardW >= 170 + 16, "the portrait card is narrower than the widest word");
/* The back of the portrait card is one block centred in it: the word at
 * font 4 (26px), the meaning and then the example in lines of font 1 14px
 * apart, backGap between them. Four lines of each must fit, though every
 * gloss and example in the table wraps to two at 32 columns. */
constexpr int16_t backBlockH(int16_t meaningLines, int16_t exampleLines, int16_t gap) {
    return static_cast<int16_t>(26 + gap + (meaningLines * 14 - 6) + gap + (exampleLines * 14 - 6));
}
static_assert(PORT.backGap > 0 && backBlockH(4, 4, PORT.backGap) + 16 <= PORT.cardH,
              "the portrait card's back would leave the card");
static_assert(PORT.cardY + PORT.cardH + 2 < PORT.studyTop &&
                  PORT.studyTop + PORT.studyH + Ui::BUTTON_SHADOW_DY < PORT.footerY &&
                  PORT.studyX + 2 * PORT.studyStep + PORT.studyW <= GAME_CANVAS_HEIGHT - 12,
              "the portrait Study buttons would overlap the card, the footer or the edge");
static_assert(PORT.quizY + 13 < PORT.optionTop &&
                  PORT.optionTop + 3 * PORT.optionStep + PORT.optionH < PORT.footerY &&
                  PORT.footerY + 8 <= GAME_CANVAS_WIDTH,
              "the portrait Quiz would overlap its options, the footer or the canvas edge");

}

const char* GreWordsGame::title() const {
    return greWordsAppMetadata().screenTitle != nullptr
        ? greWordsAppMetadata().screenTitle
        : greWordsAppMetadata().title;
}

Rect GreWordsGame::flipTabRect(int16_t w) const {
    return Rect{0, 30, static_cast<int16_t>(w / 2), 22};
}
Rect GreWordsGame::quizTabRect(int16_t w) const {
    return Rect{static_cast<int16_t>(w / 2), 30, static_cast<int16_t>(w - w / 2), 22};
}
Rect GreWordsGame::cardRect(int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{l.cardX, l.cardY, l.cardW, l.cardH};
}
Rect GreWordsGame::optionRect(uint8_t i, int16_t w, int16_t h) const {
    // Below the word, which is font 4 centred at y=70 (landscape) and so reaches ~83.
    const Layout l = layoutFor(w, h);
    return Rect{l.optionX, static_cast<int16_t>(l.optionTop + i * l.optionStep), l.optionW, l.optionH};
}
/* Knew it, Didn't and Next, left to right. */
Rect GreWordsGame::studyRect(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.studyX + i * l.studyStep), l.studyTop, l.studyW, l.studyH};
}

void GreWordsGame::begin(AppContext& host) {
    ladder_.start(GreCourse::LEVEL_COUNT, host.courseLevel());
    deck_.reset(GRE_WORD_COUNT);
    announce_ = false;
    score_  = 0;
    streak_ = 0;
    mode_   = Mode::Flip;
    nextWord();
    markFullDirty();
}

/* Points scored are a quiz under way, and worth the question. Without them
 * the screen holds only a place -- the Quiz tab, or a card turned over to be
 * read -- and the tabs and Next move on from either. An unturned card on
 * Study is nothing begin() would not hand back. */
Game::Keep GreWordsGame::keepsGame() const {
    if (score_ > 0) return Keep::Ask;
    if (mode_ == Mode::Quiz || cardFlipped_) return Keep::Quietly;
    return Keep::No;
}

/* The answer held on screen finishes its moment after the repaint, rather
 * than the next word arriving before the player has seen what they chose. */
void GreWordsGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    movedOn(revealUntilMs_, awayMs);
}

void GreWordsGame::nextWord() {
    /* Every word comes up before any comes back, and a missed one -- a
     * wrong answer or a "Didn't" -- returns after three others. */
    currentWord_ = deck_.next(esp_random());
    kind_ = GreCourse::kindFor(ladder_.level(), currentWord_, esp_random());
    cardFlipped_ = false;
    chosenOption_ = -1;
    revealUntilMs_ = 0;
    wrapStale_ = true;
    buildOptions();
}

void GreWordsGame::buildOptions() {
    /* The wrong options are the level's: another part of speech first, then
     * the same part of speech, then the words beside it in the alphabet. */
    GreCourse::options(ladder_.level(), currentWord_, esp_random(), optionIndices_, correctOption_);
}

void GreWordsGame::wrapInto(const char* src, char dst[WRAP_LINES][WRAP_COLS + 1],
                            uint8_t& lineCount, uint8_t cols) {
    lineCount = 0;
    for (uint8_t i = 0; i < WRAP_LINES; ++i) dst[i][0] = '\0';
    if (src == nullptr) return;

    uint16_t pos = 0;
    const uint16_t len = static_cast<uint16_t>(strlen(src));
    while (pos < len && lineCount < WRAP_LINES) {
        uint16_t take = cols;
        if (pos + take >= len) {
            take = static_cast<uint16_t>(len - pos);
        } else {
            // Break on the last space that fits, so words stay whole.
            uint16_t brk = take;
            while (brk > 0 && src[pos + brk] != ' ') --brk;
            if (brk > 0) take = brk;
        }
        memcpy(dst[lineCount], src + pos, take);
        dst[lineCount][take] = '\0';
        ++lineCount;
        pos = static_cast<uint16_t>(pos + take);
        while (pos < len && src[pos] == ' ') ++pos;
    }
}

/* Wrapped for the columns the canvas has now, so a turned device wraps the
 * same word again for the other layout -- the round is not changed by it. */
void GreWordsGame::rewrapIfStale(uint8_t cardCols, uint8_t quizCols) {
    if (!wrapStale_ && cardCols == wrappedCardCols_ && quizCols == wrappedQuizCols_) return;
    const GreWord& w = GRE_WORDS[currentWord_];
    wrapInto(w.meaning, meaningLines_, meaningLineCount_, cardCols);
    wrapInto(w.example, exampleLines_, exampleLineCount_, cardCols);

    /* The quiz's top line when it is not the word: the meaning to recall,
     * or the sentence with its gap, in two lines at most. */
    quizLineCount_ = 0;
    if (kind_ != GreCourse::Kind::Meaning) {
        char text[160];
        if (kind_ == GreCourse::Kind::Sentence) {
            GreCourse::blank(w.example, w.word, text, sizeof(text));
        } else {
            snprintf(text, sizeof(text), "%s", w.meaning);
        }
        char lines[WRAP_LINES][WRAP_COLS + 1];
        wrapInto(text, lines, quizLineCount_, quizCols);
        if (quizLineCount_ > 2) quizLineCount_ = 2;
        for (uint8_t i = 0; i < quizLineCount_; ++i) memcpy(quizLines_[i], lines[i], WRAP_COLS + 1);
    }
    wrappedCardCols_ = cardCols;
    wrappedQuizCols_ = quizCols;
    wrapStale_ = false;
}

void GreWordsGame::answer(AppContext& host, bool correct) {
    announce_ = false;
    if (correct) {
        score_ += 10;
        ++streak_;
    } else {
        streak_ = 0;
        deck_.missed(currentWord_);   // before the ladder moves
    }
    const Course::Ladder::Step step = ladder_.answer(correct);
    if (step != Course::Ladder::Step::Stay) host.setCourseLevel(ladder_.level());
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else {
        correct ? host.beepOk() : host.beepError();
    }
    host.saveBestScore(greWordsAppMetadata().score->bestKey, score_, false);
}

void GreWordsGame::update(AppContext& host, const TouchPoint& touch) {
    const int16_t w = static_cast<int16_t>(host.display().width());
    const int16_t h = static_cast<int16_t>(host.display().height());

    // A wrong answer holds the correct option highlighted for a moment before
    // moving on, so the round still teaches rather than just scoring.
    if (revealUntilMs_ != 0 && millis() > revealUntilMs_) {
        nextWord();
        markFullDirty();
        return;
    }

    if (!touch.justPressed) return;

    if (flipTabRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (mode_ != Mode::Flip) { mode_ = Mode::Flip; markFullDirty(); }
        return;
    }
    if (quizTabRect(w).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        if (mode_ != Mode::Quiz) { mode_ = Mode::Quiz; markFullDirty(); }
        return;
    }

    if (revealUntilMs_ != 0) return;   // mid-reveal: ignore further taps

    if (mode_ == Mode::Flip) {
        if (cardRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            cardFlipped_ = !cardFlipped_;
            markFullDirty();
            return;
        }
        /* Study does not move the ladder, but a "Didn't" brings the word
         * back a few words later, as a wrong answer does. */
        if (studyRect(0, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            nextWord(); markFullDirty(); return;
        }
        if (studyRect(1, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            deck_.missed(currentWord_);
            nextWord(); markFullDirty(); return;
        }
        if (studyRect(2, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            nextWord(); markFullDirty(); return;
        }
        return;
    }

    /* The options are 4px apart in landscape and 6 in portrait, and the
     * slop is 8: an option the press is really inside wins before the slop
     * is tried, as in Flags. */
    int8_t hit = -1;
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (optionRect(i, w, h).contains(touch.x, touch.y, 0)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (optionRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        if (static_cast<int8_t>(i) != hit) continue;
        chosenOption_ = static_cast<int8_t>(i);
        const bool correct = (i == correctOption_);
        answer(host, correct);
        revealUntilMs_ = millis() + REVEAL_MS;
        markFullDirty();
        return;
    }
}

void GreWordsGame::renderFlip(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const GreWord& word = GRE_WORDS[currentWord_];
    const Layout l = layoutFor(tft.width(), tft.height());
    const Rect card = cardRect(tft.width(), tft.height());

    /* A shadow in the background's own colour, which this full repaint has
     * just painted anyway: it makes the card a button to the d-pad's
     * selector, which otherwise reads one card beside three buttons as
     * something to look at, and the card is pressed to turn it over. */
    tft.fillRoundRect(card.x + Ui::BUTTON_SHADOW_DX, card.y + Ui::BUTTON_SHADOW_DY, card.w, card.h, 8,
                      Ui::bg());
    tft.fillRoundRect(card.x, card.y, card.w, card.h, 8, Ui::surface());
    tft.drawRoundRect(card.x, card.y, card.w, card.h, 8, Ui::outline());

    tft.setTextDatum(MC_DATUM);
    if (!cardFlipped_) {
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.drawString(word.word, card.x + card.w / 2, card.y + l.wordDy, 4);
        tft.setTextColor(Ui::muted(), Ui::surface());
        tft.drawString(word.pos, card.x + card.w / 2, card.y + l.posDy, 2);
        tft.drawString(tr("tap to reveal"), card.x + card.w / 2, card.y + l.hintDy, 1);
    } else {
        tft.setTextColor(Ui::text(), Ui::surface());
        if (l.backGap > 0) {
            /* Portrait: the word, its meaning and its example as one block,
             * centred both ways on the card like its face. */
            const int16_t cx = static_cast<int16_t>(card.x + card.w / 2);
            const int16_t block = backBlockH(meaningLineCount_, exampleLineCount_, l.backGap);
            const int16_t top = static_cast<int16_t>(card.y + (card.h - block) / 2);
            tft.drawString(word.word, cx, static_cast<int16_t>(top + 13), 4);
            const int16_t meaningTop = static_cast<int16_t>(top + 26 + l.backGap);
            const int16_t exampleTop =
                static_cast<int16_t>(meaningTop + meaningLineCount_ * 14 - 6 + l.backGap);
            tft.setTextDatum(TC_DATUM);
            tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
            for (uint8_t i = 0; i < meaningLineCount_; ++i) {
                tft.drawString(meaningLines_[i], cx, static_cast<int16_t>(meaningTop + i * 14), 1);
            }
            tft.setTextColor(Ui::muted(), Ui::surface());
            for (uint8_t i = 0; i < exampleLineCount_; ++i) {
                tft.drawString(exampleLines_[i], cx, static_cast<int16_t>(exampleTop + i * 14), 1);
            }
        } else {
            tft.drawString(word.word, card.x + card.w / 2, card.y + l.backWordDy, 2);
            tft.setTextDatum(TL_DATUM);
            tft.setTextColor(Ui::readOn(Ui::success(), Ui::surface()), Ui::surface());
            for (uint8_t i = 0; i < meaningLineCount_; ++i) {
                tft.drawString(meaningLines_[i], card.x + 10,
                               static_cast<int16_t>(card.y + l.meaningDy + i * 14), 1);
            }
            tft.setTextColor(Ui::muted(), Ui::surface());
            for (uint8_t i = 0; i < exampleLineCount_; ++i) {
                tft.drawString(exampleLines_[i], card.x + 10,
                               static_cast<int16_t>(card.y + l.exampleDy + i * 14), 1);
            }
        }
    }
    tft.setTextDatum(TL_DATUM);

    const int16_t w = tft.width(), h = tft.height();
    Ui::drawButton(tft, studyRect(0, w, h), tr("Knew it"), Ui::rgb(45, 154, 96),
                   Ui::outline(), TFT_WHITE, false, 2);
    Ui::drawButton(tft, studyRect(1, w, h), tr("Didn't"), Ui::rgb(178, 58, 58),
                   Ui::outline(), TFT_WHITE, false, 2);
    Ui::drawButton(tft, studyRect(2, w, h), tr("Next"), Ui::panel(),
                   Ui::outline(), Ui::text(), false, 2);
}

void GreWordsGame::renderQuiz(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const GreWord& word = GRE_WORDS[currentWord_];
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    if (kind_ == GreCourse::Kind::Meaning) {
        tft.drawString(word.word, static_cast<int16_t>(w / 2), l.quizY, 4);
    } else {
        /* The meaning to recall, or the sentence with its gap: one line of
         * font 2, or two of font 1, between the tabs and the first option.
         * One line is held to quizTextW at font 2: every one in the table
         * fits landscape's 300px (the widest is 257), but in portrait 44
         * one-line sentences and one gloss are wider than 220 and drop to
         * font 1, and six sentences wrap to two lines of it. */
        const uint8_t font = quizLineCount_ > 1 ? 1
                           : (tft.textWidth(quizLines_[0], 2) <= l.quizTextW ? 2 : 1);
        const int16_t top = quizLineCount_ > 1 ? l.quizTwoTop : l.quizY;
        for (uint8_t i = 0; i < quizLineCount_; ++i) {
            tft.drawString(quizLines_[i], static_cast<int16_t>(w / 2),
                           static_cast<int16_t>(top + i * 12), font);
        }
    }
    tft.setTextDatum(TL_DATUM);
    const bool wordsOnButtons = kind_ != GreCourse::Kind::Meaning;

    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        const Rect r = optionRect(i, w, h);
        uint16_t fill = Ui::panel();
        uint16_t ink  = Ui::text();
        if (revealUntilMs_ != 0) {
            if (i == correctOption_) {
                fill = Ui::success(); ink = Ui::inkFor(fill);
            } else if (i == chosenOption_) {
                fill = Ui::error();   ink = Ui::inkFor(fill);
            }
        }
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 5, fill);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 5, Ui::outline());
        tft.setTextColor(ink, fill);
        tft.setTextDatum(ML_DATUM);
        /* Ui::fitted() takes a String and would allocate; the glosses are
         * authored short enough to fit, so draw the flash pointer directly. */
        if (wordsOnButtons) {
            tft.drawString(GRE_WORDS[optionIndices_[i]].word,
                           r.x + l.optionInset, static_cast<int16_t>(r.y + r.h / 2), 2);
        } else {
            /* Portrait tries font 2 first, per option: most glosses fit the
             * 210px it leaves, and the rest drop to font 1 on their own. */
            const char* gloss = GRE_WORDS[optionIndices_[i]].meaning;
            const uint8_t font =
                (l.glossFont2 && tft.textWidth(gloss, 2) <= r.w - 2 * l.optionInset) ? 2 : 1;
            tft.drawString(gloss, r.x + l.optionInset, static_cast<int16_t>(r.y + r.h / 2), font);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

void GreWordsGame::render(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const Layout l = layoutFor(w, static_cast<int16_t>(tft.height()));

    rewrapIfStale(l.cardCols, l.quizCols);

    if (needsFullRender()) {
        Ui::clear(tft);
        host.drawTopBar(title());
        const Rect fTab = flipTabRect(w);
        const Rect qTab = quizTabRect(w);
        Ui::drawTab(tft, fTab, tr("Study"), mode_ == Mode::Flip);
        Ui::drawTab(tft, qTab, tr("Quiz"), mode_ == Mode::Quiz);
        Ui::drawTabBaseline(tft, 52, 0, w, mode_ == Mode::Flip ? fTab : qTab);
    }

    if (mode_ == Mode::Flip) {
        renderFlip(host);
    } else {
        renderQuiz(host);
    }

    char buf[72];
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    if (announce_) {
        GreCourse::levelLine(ladder_.level(), buf, sizeof(buf), Lang::tr);   // a step up
        tft.setTextColor(Ui::readOn(Ui::success(), Ui::bg()), Ui::bg());
    } else {
        snprintf(buf, sizeof(buf), tr("%u pts  x%u"),
                 static_cast<unsigned>(score_), static_cast<unsigned>(streak_));
    }
    const int16_t leftEnd = static_cast<int16_t>(8 + tft.textWidth(buf, Ui::Type::Caption) + 7);
    tft.fillRect(8, l.footerY, static_cast<int16_t>(w - 16), 12, Ui::bg());
    tft.drawString(buf, 8, l.footerY, 1);

    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TR_DATUM);
    tft.drawString(buf, static_cast<int16_t>(w - 8), l.footerY, 1);
    tft.setTextDatum(TL_DATUM);
    /* The dots against the level; none while a new level's name needs the room. */
    const int16_t to = static_cast<int16_t>(w - 8 - tft.textWidth(buf, Ui::Type::Caption) - 5);
    const int16_t from = max<int16_t>(leftEnd, static_cast<int16_t>(to - LevelGoal::ROW_W));
    goal_.forget();
    goal_.draw(tft, ladder_, announce_ && revealUntilMs_ != 0,
               Rect{from, static_cast<int16_t>(l.footerY - 1), static_cast<int16_t>(to - from), 10});
}
