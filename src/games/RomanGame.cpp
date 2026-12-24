// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "RomanGame.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t YELLOW = 0xFEC0;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number. Portrait is narrower than
 * the longest key line and the longest numeral, so it is arranged for them:
 * the key wraps onto as many as four lines, the working shown after an
 * answer onto three, and the four answers stack as full-width rows, where
 * MMMDCCCLXXXVIII still fits at font 2 and most numerals at font 4. Every
 * draw and every hit test asks layoutFor() with the canvas it has now, so a
 * device pivoted mid-question redraws the same question the other way up. */
struct Layout {
    int16_t leftW, rightW;                  // the header's two clears
    Rect key;
    uint8_t keyLines;                       // 0: a line each, unwrapped (landscape)
    Rect question;
    int16_t buttonX, buttonTop, buttonW, buttonH, colStep, rowStep;
    uint8_t cols;
    uint8_t noteLines;                      // the working's lines of font 1
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{60, 160,
                 Rect{10, 52, static_cast<int16_t>(w - 20), 42}, 4,
                 Rect{12, 96, static_cast<int16_t>(w - 24), 50},
                 12, 179, static_cast<int16_t>(w - 24), 32, 0, 35, 1,
                 3}
        : Layout{120, 190,
                 Rect{10, 50, static_cast<int16_t>(w - 20), 22}, 0,
                 Rect{20, 74, 280, 50},
                 18, 144, 132, 38, 152, 46, 2,
                 2};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);

/* Where landscape's two key lines stand. The rule ends above the question's
 * box: a line is painted from y - above() to y + its cell + below() (Lang.h),
 * and Hindi's room above and below its letters makes its line twice
 * English's, so set where English's goes it ran 6px into the box, which
 * covered the lower half of the hint (issue 158). The symbols, ASCII in font
 * 1's 8px cell, end where the rule's room above begins -- one row higher
 * than the key's rect in the PC build's Hindi, where the two need 25 of its
 * 24 rows -- and the header's clear stops above them. English is where it
 * always was: the symbols at the key's top, the rule 11px under them. */
struct KeyRows {
    int16_t symbols, rule;
};
KeyRows keyRows(const Layout& l) {
    constexpr int16_t SYMBOLS_H = 8;
    const uint8_t caption = Ui::Type::Caption;
    const int16_t rule = min<int16_t>(
        static_cast<int16_t>(l.key.y + max<int16_t>(11, Lang::lineHeight(caption))),
        static_cast<int16_t>(l.question.y - (Lang::lineHeight(caption) - Lang::above(caption))));
    const int16_t symbols =
        min<int16_t>(l.key.y, static_cast<int16_t>(rule - Lang::above(caption) - SYMBOLS_H));
    return KeyRows{symbols, rule};
}
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* Portrait, top to bottom: the header (32..50), the key, the question, the
 * working and the four rows, none over its neighbour or off the canvas. */
static_assert(32 + 18 <= PORT.key.y && PORT.keyLines * 10 + 2 <= PORT.key.h &&
                  PORT.key.y + PORT.key.h <= PORT.question.y &&
                  PORT.question.y + PORT.question.h + 1 + PORT.noteLines * 10 < PORT.buttonTop &&
                  PORT.buttonTop + 3 * PORT.rowStep + PORT.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait stack overlaps itself, or leaves the canvas");
/* "Correct 999   Best 999" is 151px of font 2, "Level 8" 50. */
static_assert(10 + PORT.leftW <= GAME_CANVAS_HEIGHT - 10 - PORT.rightW && PORT.rightW >= 151 && PORT.leftW >= 50,
              "the portrait header's two clears would overlap, or cut its text");
/* MMMDCCCLXXXVIII, the longest option (RomanCourse::OPTION_MAX), is 113px of
 * font 2, and drawButton() leaves a label 12px less than its button. Font 4
 * is used where the label measures inside the button. */
static_assert(113 <= PORT.buttonW - 12, "the longest numeral would not fit a portrait row");
static_assert(PORT.buttonH >= 28, "a portrait row is too short to tap");
/* The note's unanswered line is font 2, the level line at most
 * LEVEL_LINE_MAX characters ("Level 7: The whole notation", 175px). */
static_assert(175 <= PORT.question.w, "a level line would not fit the portrait note");

/* The notation lives in RomanCourse.h, once: the course builds the
 * questions from it and this screen takes numerals apart with the same
 * table, so a numeral and its explanation cannot disagree. */
namespace RC = RomanCourse;
using RomanCourse::toRoman;
constexpr const RC::Piece* PIECES = RC::PIECES;
constexpr uint8_t PIECE_COUNT = 13;

/* "XIV = X + IV = 10 + 4". Returns false when the number has too many pieces
 * for the line to be worth reading -- MMMDCCCLXXXVIII taken apart is fourteen
 * terms, which teaches nobody anything. */
bool explain(uint16_t value, char* out, size_t outLen) {
    char roman[24];
    const char* symbols[8];
    uint16_t values[8];
    uint8_t used = 0;

    uint16_t left = value;
    for (uint8_t i = 0; i < PIECE_COUNT; ++i) {
        while (left >= PIECES[i].value) {
            if (used >= 8) return false;
            symbols[used] = PIECES[i].symbol;
            values[used] = PIECES[i].value;
            ++used;
            left = static_cast<uint16_t>(left - PIECES[i].value);
        }
    }
    if (used == 0 || used > 6) return false;

    toRoman(value, roman, sizeof(roman));
    int at = snprintf(out, outLen, "%s = ", roman);
    if (at < 0 || static_cast<size_t>(at) >= outLen) return false;
    for (uint8_t i = 0; i < used; ++i) {
        at += snprintf(out + at, outLen - at, "%s%s", i == 0 ? "" : " + ", symbols[i]);
        if (static_cast<size_t>(at) >= outLen) return false;
    }
    at += snprintf(out + at, outLen - at, " = ");
    if (static_cast<size_t>(at) >= outLen) return false;
    for (uint8_t i = 0; i < used; ++i) {
        at += snprintf(out + at, outLen - at, "%s%u",
                       i == 0 ? "" : " + ", static_cast<unsigned>(values[i]));
        if (static_cast<size_t>(at) >= outLen) return false;
    }
    if (used > 1) {
        snprintf(out + at, outLen - at, " = %u", static_cast<unsigned>(value));
    }
    return true;
}

/* The symbols in play at each level, and the one rule that matters there.
 * Both lines are on the screen for as long as the level is, because looking a
 * symbol up is the skill at this stage, not remembering it. The symbols are
 * the notation and the same in every language; the rule is translated. */
struct LevelKey {
    const char* symbols;
    const char* rule;
};

const LevelKey LEVEL_KEYS[RC::LEVEL_COUNT] = {
    {"I=1   V=5   X=10",
     Lang::key("Count up: I, II, III. Then IV is one before V.")},
    {"I=1   V=5   X=10",
     Lang::key("A smaller sign BEFORE a bigger one is taken away.")},
    {"I=1   V=5   X=10   L=50",
     Lang::key("XL is 10 before 50 = 40. LX is 50 and 10 = 60.")},
    {"I=1  V=5  X=10  L=50  C=100",
     Lang::key("Only I, X and C are ever put in front to subtract.")},
    {"I=1  V=5  X=10  L=50  C=100  D=500",
     Lang::key("CD is 100 before 500 = 400. DC is 600.")},
    {"I=1 V=5 X=10 L=50 C=100 D=500 M=1000",
     Lang::key("CM is 100 before 1000 = 900. MC is 1100.")},
    {"I=1 V=5 X=10 L=50 C=100 D=500 M=1000",
     Lang::key("Biggest first; never four of one sign in a row.")},
    {"I=1 V=5 X=10 L=50 C=100 D=500 M=1000",
     Lang::key("I before V, X; X before L, C; C before D, M.")},
};
}

const char* RomanGame::title() const {
    return romanAppMetadata().screenTitle != nullptr
        ? romanAppMetadata().screenTitle
        : romanAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * the level does not. It used to be the visit's score, so every visit began
 * with I, V and X. */
void RomanGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    best_ = static_cast<uint16_t>(host.getScore(romanAppMetadata().score->bestKey, 0));
    ladder_.start(RC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newQuestion();
    markDirty();
}

/* An answered question is something to come back to. No resume(): nothing
 * here runs on a clock. */
Game::Keep RomanGame::keepsGame() const {
    return score_ > 0 || streak_ > 0 || answered_ ? Keep::Ask : Keep::No;
}

void RomanGame::startLevel() {
    deck_.reset(RC::poolSize(ladder_.level()));
    recent_.reset();
}

Rect RomanGame::answerRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % l.cols;
    const int16_t row = index / l.cols;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

Rect RomanGame::keyRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).key;
}

Rect RomanGame::questionRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).question;
}

Rect RomanGame::noteRect(int16_t w, int16_t h) const {
    const Rect q = questionRect(w, h);
    const int16_t top = static_cast<int16_t>(q.y + q.h + 1);
    const int16_t inset = static_cast<int16_t>(h > w ? q.x : 14);
    return Rect{inset, top, static_cast<int16_t>(w - 2 * inset),
                static_cast<int16_t>(answerRect(0, w, h).y - top - 1)};
}

void RomanGame::newQuestion() {
    const uint8_t lvl = ladder_.level();
    if (RC::numbered(lvl)) {
        item_ = deck_.next(esp_random());
        RC::make(lvl, item_, esp_random(), q_);
    } else {
        for (uint8_t tries = 0; tries < 20; ++tries) {
            RC::makeDrawn(lvl, esp_random(), q_);
            if (!recent_.recentlyUsed(RC::token(q_))) break;
        }
        recent_.remember(RC::token(q_));
    }
    value_ = q_.value;
    askNumber_ = q_.askNumber;
    snprintf(subject_, sizeof(subject_), "%s", q_.subject);
    for (uint8_t i = 0; i < 4; ++i) {
        snprintf(options_[i], TEXT_MAX, "%s", q_.options[i]);
    }
    correctButton_ = q_.correct;
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    answered_ = false;

    /* Everything a new question changes. The button trackers are in here
     * because a button that was never highlighted goes from state 0 to state 0
     * and would otherwise keep the previous question's label -- the trap
     * docs/RENDER_AUDIT.md warns about. The key strip belongs to the level and
     * is repainted when the level the question was dealt from changes. */
    drawnQuestion_ = false;
    drawnHeader_ = false;
    drawnNote_ = 0xFF;
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
}

void RomanGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (answered_) {
        newQuestion();
        markDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    for (uint8_t i = 0; i < 4; ++i) {
        if (!answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        selected_ = static_cast<int8_t>(i);
        answered_ = true;
        const bool right = i == correctButton_;
        if (right) {
            ++score_;
            ++streak_;
            if (host.saveBestScore(romanAppMetadata().score->bestKey, score_, false)) {
                best_ = score_;
            }
        } else {
            streak_ = 0;
            if (RC::numbered(q_.level)) deck_.missed(item_);
        }
        /* One try, so the first press is the only one the ladder hears. */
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
        markDirty();
        return;
    }
}

void RomanGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnHeader_ = false;
    drawnQuestion_ = false;
    drawnKeyLevel_ = 0xFF;
    drawnNote_ = 0xFF;
}

void RomanGame::drawKey(Ui::Renderer& tft) {
    const Layout l = layoutFor(tft.width(), tft.height());
    const Rect r = l.key;
    /* Cleared whole: the symbol line grows a term per level and the rule line
     * is a different length at each of the five, so neither can be relied on
     * to paint over its predecessor. */
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    const LevelKey& key = LEVEL_KEYS[level() - 1];
    tft.setTextDatum(TC_DATUM);
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    const char* rule = tr(key.rule);
    if (l.keyLines == 0) {
        const KeyRows k = keyRows(l);
        const int16_t ruleY = k.rule, symbolsY = k.symbols;
        const uint8_t caption = Ui::Type::Caption;
        /* What the two lines take outside the key's rect is cleared with it,
         * or a longer rule of the last level would leave its marks there. */
        const int16_t ruleEnd = static_cast<int16_t>(ruleY + Lang::lineHeight(caption) - Lang::above(caption));
        if (symbolsY < r.y) tft.fillRect(r.x, symbolsY, r.w, static_cast<int16_t>(r.y - symbolsY), Ui::bg());
        if (ruleEnd > r.y + r.h) {
            tft.fillRect(r.x, static_cast<int16_t>(r.y + r.h), r.w, static_cast<int16_t>(ruleEnd - r.y - r.h), Ui::bg());
        }
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(key.symbols, cx, symbolsY, 1);
        tft.setTextColor(Ui::muted(), Ui::bg());
        /* One line in landscape: a translation longer than the canvas is cut
         * between letters, never by the driver mid-letter. The canvas, not
         * the key's rect: the longest English rule is a few pixels wider than
         * the rect and has always been drawn whole. */
        char fit[3 * Ui::WRAP_LINE_MAX];
        Ui::fitInto(tft, rule, fit, sizeof(fit), static_cast<int16_t>(tft.width() - 4), Ui::Type::Caption);
        tft.drawString(fit, cx, ruleY, Ui::Type::Caption);
    } else {
        /* Portrait: the seven symbols are 222px and the longest rule 294, so
         * each wraps -- the symbols first, the rule in what is left. */
        char lines[4][Ui::WRAP_LINE_MAX];
        const uint8_t symbols = min<uint8_t>(Ui::wrapLines(tft, key.symbols, r.w, 1, lines, 2), 2);
        const uint8_t ruleLines = min<uint8_t>(
            Ui::wrapLines(tft, rule, r.w, Ui::Type::Caption, lines + symbols, static_cast<uint8_t>(l.keyLines - symbols)),
            static_cast<uint8_t>(l.keyLines - symbols));
        const int16_t step = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
        for (uint8_t i = 0; i < symbols + ruleLines; ++i) {
            tft.setTextColor(i < symbols ? Ui::text() : Ui::muted(), Ui::bg());
            tft.drawString(lines[i], cx, static_cast<int16_t>(r.y + i * step + (i >= symbols ? 1 : 0)), Ui::Type::Caption);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

void RomanGame::drawQuestion(Ui::Renderer& tft) {
    const Rect r = questionRect(tft.width(), tft.height());
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, Ui::panel());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::outline());

    tft.setTextDatum(TC_DATUM);
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);
    tft.setTextColor(Ui::muted(), Ui::panel());
    char ask[96];
    Ui::fitInto(tft, askNumber_ ? tr("What number is this?") : tr("Write this in Roman numerals"),
                ask, sizeof(ask), static_cast<int16_t>(r.w - 4), Ui::Type::Text);
    tft.drawString(ask, cx, static_cast<int16_t>(r.y + 3), Ui::Type::Text);
    tft.setTextColor(Ui::text(), Ui::panel());
    /* MMMDCCCLXXXVIII at font 4 is wider than the panel, so the subject drops
     * a font rather than being cut mid-numeral by the driver -- which would
     * leave a numeral that is a different number. */
    const uint8_t font = tft.textWidth(subject_, 4) <= r.w - 16 ? 4 : 2;
    tft.drawString(subject_, cx, static_cast<int16_t>(r.y + (font == 4 ? 21 : 26)), font);
    tft.setTextDatum(TL_DATUM);
}

void RomanGame::drawNote(Ui::Renderer& tft) {
    const int16_t w = tft.width(), h = tft.height();
    const Rect r = noteRect(w, h);
    const uint8_t maxLines = layoutFor(w, h).noteLines;
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    tft.setTextDatum(TC_DATUM);
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);

    if (!answered_) {
        char line[RC::LEVEL_LINE_SIZE];
        if (banner_) {
            RC::levelLine(q_.level, line, sizeof(line), Lang::tr);
        } else if (q_.level == 8 || !LevelGoal::words(tft, ladder_, r.w, line, sizeof(line))) {
            snprintf(line, sizeof(line), "%s",
                     q_.level == 8 ? tr("Which is written right?") : tr("Tap the answer"));
        }
        char fit[RC::LEVEL_LINE_SIZE];
        Ui::fitInto(tft, line, fit, sizeof(fit), r.w, Ui::Type::Text);
        tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
        tft.drawString(fit, cx, static_cast<int16_t>(r.y + 1), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    char working[80];
    if (!explain(value_, working, sizeof(working))) {
        char roman[TEXT_MAX];
        toRoman(value_, roman, sizeof(roman));
        snprintf(working, sizeof(working), "%s = %u", roman, static_cast<unsigned>(value_));
    }
    char lines[3][Ui::WRAP_LINE_MAX];
    const uint8_t needed = Ui::wrapLines(tft, working, r.w, 1, lines, maxLines);
    const uint8_t shown = min<uint8_t>(needed, maxLines);
    tft.setTextColor(Ui::readOn(selected_ == correctButton_ ? GREEN : RED, Ui::bg()), Ui::bg());
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], cx, static_cast<int16_t>(r.y + i * 10), 1);
    }
    tft.setTextDatum(TL_DATUM);
}

void RomanGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    if (drawnKeyLevel_ != level()) {
        drawKey(tft);
        drawnKeyLevel_ = level();
    }

    if (!drawnQuestion_) {
        drawQuestion(tft);
        drawnQuestion_ = true;
    }

    /* One header row, cleared at both ends before either is written: Correct
     * grows and Level is redrawn beside it, and a right-aligned string that
     * gets narrower leaves its tail at the LEFT. */
    if (!drawnHeader_ || score_ != drawnScore_ || drawnKeyLevel_ != level()) {
        /* Down to the key's first line, which in landscape may stand a row
         * above the key's rect (keyRows()). */
        const int16_t clearH = l.keyLines == 0 ? min<int16_t>(18, static_cast<int16_t>(keyRows(l).symbols - 32)) : 18;
        tft.fillRect(10, 32, l.leftW, clearH, Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - 10 - l.rightW), 32, l.rightW, clearH, Ui::bg());
        char buf[120];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(level()));
        tft.drawString(buf, 10, 33, 2);
        tft.setTextDatum(TR_DATUM);
        if (best_ > 0) {
            snprintf(buf, sizeof(buf), tr("Correct %u   Best %u"),
                     static_cast<unsigned>(score_), static_cast<unsigned>(best_));
        } else {
            snprintf(buf, sizeof(buf), tr("Correct %u"), static_cast<unsigned>(score_));
        }
        tft.drawString(buf, static_cast<int16_t>(w - 10), 33, 2);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnHeader_ = true;
        goal_.forget();
    }

    {
        char right[120];
        snprintf(right, sizeof(right), best_ > 0 ? tr("Correct %u   Best %u") : tr("Correct %u"),
                 static_cast<unsigned>(score_), static_cast<unsigned>(best_));
        goal_.beside(tft, ladder_, announce_, 10, level(), static_cast<int16_t>(w - 10), right, 33);
    }

    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t state = 0;
        if (answered_) {
            if (i == correctButton_) state = 1;
            else if (i == selected_) state = 2;
        }
        if (state == drawnButton_[i]) {
            continue;
        }
        const uint16_t fill = state == 1 ? GREEN : (state == 2 ? RED : BLUE);
        const uint16_t ink = state == 0 ? TFT_WHITE : TFT_BLACK;
        const Rect r = answerRect(i, w, h);
        const uint8_t font = tft.textWidth(options_[i], 4) <= r.w - 10 ? 4 : 2;
        Ui::drawButton(tft, r, options_[i], fill, TFT_DARKGREY, ink, false, font);
        drawnButton_[i] = state;
    }

    const uint8_t note = answered_ ? (selected_ == correctButton_ ? 1 : 2) : 0;
    if (note != drawnNote_) {
        drawNote(tft);
        drawnNote_ = note;
    }
}
