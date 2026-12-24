// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "FlagGame.h"
#include "map_n_flag.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t FLAG_BG = 0xFFFF;   // white card behind the flag

/* Shrink a label until it fits the given width, adding an ellipsis. Country
 * names like "United Arab Emirates" do not fit a half-width button at font 2. */
String fitLabel(Ui::Renderer& tft, const String& in, int16_t maxW, uint8_t font) {
    /* Ui::fitted() ends between characters, which a translated name needs:
     * cutting a byte at a time split a two-byte letter in half. */
    return Ui::fitted(tft, in, maxW, font);
}

}

const char* FlagGame::title() const {
    return flagAppMetadata().screenTitle != nullptr
        ? flagAppMetadata().screenTitle
        : flagAppMetadata().title;
}

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the one
 * this screen always had, number for number: the flag in the middle and a 2x2
 * of answers under the prompt. Portrait keeps the flag card at the same size --
 * it is artwork at a whole multiple, and a smaller card would drop it to 1x on
 * a board whose canvas is its panel -- and stacks the four answers as
 * full-width rows, which on a 240-wide canvas are WIDER than landscape's
 * half-width buttons: no country name is cut there (the widest, Saint Vincent
 * and the Grenadines, is 206px at font 2, against 206 of label room).
 *
 * State Flags and State Maps use the same frame, so the three name-it-then-
 * its-capital games look alike whichever way up. Every draw and hit test asks
 * layoutFor() with the canvas it has now, so a device pivoted mid-round
 * redraws the same round the other way up. */
namespace {
struct Layout {
    int16_t flagX, flagY;          // the 160x120 flag's corner (its card is 2px outside)
    int16_t promptTop, promptH;    // the strip the prompt is cleared in
    int16_t promptY;               // and the centre of its line
    uint8_t promptLines;           // lines of font 1 a prompt too wide for one may take
    int16_t buttonX, buttonTop, buttonW, buttonH;
    uint8_t cols;                  // answers per row
    int16_t colStep, rowStep;
    int16_t tallyW, tallyH;        // each end of the counters row, as cleared
};

constexpr int16_t FLAG_W = 160;
constexpr int16_t FLAG_H = 120;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{static_cast<int16_t>((w - FLAG_W) / 2), 52,
                 176, 21, 186, 2,
                 12, 198, static_cast<int16_t>(w - 24), 28,
                 1, 0, 30,
                 static_cast<int16_t>(w / 2 - 28 - 8 - 4), 18}
        : Layout{80, 48,
                 166, 18, 176, 1,
                 6, 186, 150, 25,
                 2, 158, 27,
                 static_cast<int16_t>(80 - 2 - 8 - 2), 20};
}

/* The capitals' counter, at the right end of the row: as wide as "+99" at
 * Text. The dots stand between it and the level button. */
constexpr int16_t BONUS_W = 27;

/* The level button sits centred in the counters row in both; the counters'
 * clear rects must stop short of it, because the button is repainted only
 * when the level changes and a score change would otherwise wipe its ends. */
constexpr Rect tierRectFor(int16_t w) {
    return Rect{static_cast<int16_t>(w / 2 - 28), 31, 56, 16};
}

/* The dots: right of the level button, clear of its shadow. */
constexpr Rect goalRectFor(int16_t w) {
    const Rect t = tierRectFor(w);
    const int16_t x = static_cast<int16_t>(t.x + t.w + Ui::BUTTON_SHADOW_DX + 3);
    return Rect{x, static_cast<int16_t>(t.y + 2), static_cast<int16_t>(w - 8 - BONUS_W - x), 12};
}

/* And in words, in the empty column right of the flag's card. The portrait
 * canvas has no such column, so there the dots say it alone. */
constexpr Rect goalWordsFor(int16_t w, int16_t h) {
    const Layout l = layoutFor(w, h);
    const int16_t x = static_cast<int16_t>(l.flagX + FLAG_W + 2 + 5);
    return h > w ? Rect{} : Rect{x, 56, static_cast<int16_t>(w - 4 - x), 72};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr int16_t lastRowBottom(const Layout& l) {
    return static_cast<int16_t>(l.buttonTop + (4 / l.cols - 1) * l.rowStep + l.buttonH +
                                Ui::BUTTON_SHADOW_DY);
}
/* Landscape's last row ends at 238 and its shadow one row past the canvas, as
 * it always has; the portrait rows, shadow and all, are inside it. */
static_assert(lastRowBottom(LAND) - Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT &&
                  lastRowBottom(PORT) <= GAME_CANVAS_WIDTH,
              "the answers would leave the canvas");
static_assert(PORT.flagY + FLAG_H + 2 <= PORT.promptTop &&
                  PORT.promptTop + PORT.promptH <= PORT.buttonTop,
              "the portrait prompt strip would erase the flag card or the first answer");
static_assert(PORT.promptH >= 2 * 8 + 2, "the portrait prompt strip cannot hold two lines of font 1");
static_assert(PORT.flagY - 2 > 31 + 16 && PORT.flagX >= 10,
              "the portrait flag card would cover the counters row or crowd the edge");
static_assert(8 + LAND.tallyW <= tierRectFor(GAME_CANVAS_WIDTH).x &&
                  8 + PORT.tallyW <= tierRectFor(GAME_CANVAS_HEIGHT).x,
              "a counter's clear rect would erase the level button");
static_assert(goalRectFor(GAME_CANVAS_WIDTH).w >= LevelGoal::ROW_W &&
                  goalRectFor(GAME_CANVAS_HEIGHT).w >= LevelGoal::ROW_W,
              "the dots would run into the capitals' counter");
/* A counter repaints its own box when the score changes, and the flag card
 * is not repainted with it: the box must stop short of the card, which sits
 * 2px outside the flag. Landscape's was 90 wide and took a 20x5 notch out of
 * each top corner of the card at every score; portrait's took its top row. */
constexpr bool tallyClearsCard(const Layout& l, int16_t w) {
    return 31 + l.tallyH <= l.flagY - 2 ||
           (8 + l.tallyW <= l.flagX - 2 && w - 8 - l.tallyW >= l.flagX + FLAG_W + 2);
}
static_assert(tallyClearsCard(LAND, GAME_CANVAS_WIDTH) && tallyClearsCard(PORT, GAME_CANVAS_HEIGHT),
              "a counter's clear rect would erase the flag card");
static_assert(LAND.tallyH >= 18 && PORT.tallyH >= 18, "a counter's clear rect is shorter than its font 2 text");
static_assert(PORT.buttonW - 10 >= 206, "a portrait answer is narrower than the widest country name");
}  // namespace

Rect FlagGame::flagRect(int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{l.flagX, l.flagY, FLAG_W, FLAG_H};
}
Rect FlagGame::tierRect(int16_t w) const { return tierRectFor(w); }

/* Landscape is a 2x2 grid of wide buttons: four across the bottom would only
 * be 72px each, which truncates most country names into uselessness. */
Rect FlagGame::answerRect(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = i % l.cols;
    const int16_t row = i / l.cols;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

namespace FC = FlagCourse;
static_assert(FC::AFRICA == CONT_AFRICA && FC::ASIA == CONT_ASIA && FC::EUROPE == CONT_EUROPE &&
                  FC::NORTH_AMERICA == CONT_NORTH_AMERICA &&
                  FC::SOUTH_AMERICA == CONT_SOUTH_AMERICA && FC::OCEANIA == CONT_OCEANIA,
              "FlagCourse's continents are CountryData.h's");

/* The countries of the ladder's level, in table order; the deck deals
 * positions in this list. */
void FlagGame::startLevel() {
    const uint8_t level = ladder_.level();
    poolSize_ = 0;
    for (uint16_t i = 0; i < COUNTRY_FACT_COUNT && poolSize_ < MAX_POOL; ++i) {
        if (FC::asks(level, COUNTRY_FACTS[i].tier, COUNTRY_FACTS[i].continent)) {
            pool_[poolSize_++] = static_cast<uint8_t>(i);
        }
    }
    deck_.reset(poolSize_);
}

bool FlagGame::canOffer(const CountryFact* cand) const {
    if (cand == nullptr || cand == current_) return false;
    if (!FC::offers(ladder_.level(), current_->continent, cand->tier, cand->continent)) {
        return false;
    }
    if (FC::lookalike(cand->iso2, current_->iso2)) return false;
    // Capitals must be distinct too, since the bonus round reuses these.
    if (strcmp(cand->capital, current_->capital) == 0) return false;
    for (uint8_t j = 0; j < OPTION_COUNT; ++j) {
        if (options_[j] == cand) return false;
        if (options_[j] != current_ && options_[j] != nullptr &&
            FC::lookalike(cand->iso2, options_[j]->iso2)) {
            return false;
        }
    }
    return true;
}

void FlagGame::makeOptions() {
    correctBtn_ = static_cast<uint8_t>(random(OPTION_COUNT));
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) options_[i] = current_;

    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        if (i == correctBtn_) continue;
        for (uint8_t attempt = 0; attempt < 80; ++attempt) {
            const CountryFact* cand =
                &COUNTRY_FACTS[static_cast<uint16_t>(random(COUNTRY_FACT_COUNT))];
            if (!canOffer(cand)) continue;
            options_[i] = cand;
            break;
        }
        /* Deterministic fallback: random sampling can in principle exhaust its
         * attempts, and leaving the slot as current_ would show the same
         * country on two buttons. host test flag_course_test proves every
         * question of every level has three to find. */
        if (options_[i] == current_) {
            const uint16_t start = static_cast<uint16_t>(random(COUNTRY_FACT_COUNT));
            for (uint16_t k = 0; k < COUNTRY_FACT_COUNT; ++k) {
                const CountryFact* cand = &COUNTRY_FACTS[(start + k) % COUNTRY_FACT_COUNT];
                if (!canOffer(cand)) continue;
                options_[i] = cand;
                break;
            }
        }
    }
}

/* A plain shuffle. It used to force the capital onto a different button from
 * the flag's answer, which gave one of the four away. */
void FlagGame::shuffleOptionsForBonus() {
    for (int8_t i = static_cast<int8_t>(OPTION_COUNT - 1); i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>(random(i + 1));
        const CountryFact* tmp = options_[i];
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

void FlagGame::newQuestion() {
    /* A different country means a different flag, four different options and
     * possibly a different level. All of it is content in fixed rectangles
     * drawn over opaque fills, so this is markDirty().
     *
     * The buttons are not optional. The loop in renderDynamic() repaints one
     * only when its state or the round type changed, and a new country leaves
     * both the same while changing every label. */
    markDirty();
    drawnFlag_ = false;
    drawnPrompt_ = false;
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        drawnBtn_[i] = 0xFF;
    }
    if (poolSize_ == 0) { current_ = nullptr; return; }

    item_ = deck_.next(esp_random());
    current_ = &COUNTRY_FACTS[pool_[item_ % poolSize_]];

    selected_ = -1;
    phase_ = Phase::Country;
    feedbackUntil_ = 0;
    makeOptions();
}

void FlagGame::begin(AppContext& host) {
    uint8_t stored = host.courseLevel();
    if (stored == 0) {
        /* A player who climbed the old tiers starts where they were: Medium
         * on the well-known flags, Hard on the whole world. */
        const uint8_t tier = static_cast<uint8_t>(host.getScore("geoTier", 1));
        stored = tier >= 3 ? 8 : (tier == 2 ? 2 : 1);
    }
    ladder_.start(FC::LEVEL_COUNT, stored);
    announce_ = false;
    score_ = 0; rounds_ = 0; capBonus_ = 0;
    startLevel();
    newQuestion();
    markDirty();
}

/* Only the feedback pause is timed. Moved on rather than left to lapse, so a
 * player coming back still sees which answer was right before the next flag. */
void FlagGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (phase_ == Phase::FeedbackCountry || phase_ == Phase::FeedbackCapital) {
        movedOn(feedbackUntil_, awayMs);
    }
}

/* One answer to the ladder. Returns true on a step up, which is announced in
 * place of the beep. */
bool FlagGame::climb(AppContext& host, bool right) {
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

void FlagGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();

    if ((phase_ == Phase::FeedbackCountry || phase_ == Phase::FeedbackCapital) &&
        now >= feedbackUntil_) {
        if (phase_ == Phase::FeedbackCountry && lastCorrect_) {
            // Earned the capital bonus round for this same country.
            shuffleOptionsForBonus();
            selected_ = -1;
            phase_ = Phase::CapitalBonus;
        } else {
            newQuestion();
        }
        markDirty();
        return;
    }

    if (!touch.justPressed) return;
    if (phase_ != Phase::Country && phase_ != Phase::CapitalBonus) return;

    /* The level button steps up one and wraps, as the tier button did. It is
     * tested after the phase, so a tap during feedback no longer throws the
     * feedback away. */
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

    /* The rows are 2px apart and the slop is 8, so a press near the top of a
     * lower button also fell inside the one above it, and the first match
     * won. A button the press is really inside wins now. */
    int8_t hit = -1;
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, 0)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < OPTION_COUNT && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) hit = static_cast<int8_t>(i);
    }
    if (hit < 0) return;

    const uint8_t i = static_cast<uint8_t>(hit);
    selected_ = static_cast<int8_t>(i);
    lastCorrect_ = (i == correctBtn_);

    if (phase_ == Phase::Country) {
        announce_ = false;   // the level's name has stood over its first flag
        ++rounds_;
        if (lastCorrect_) ++score_;
        /* The flag is the question, on every level: it alone moves the
         * ladder. The capital after a right flag is a bonus and can only add
         * (to capBonus_). On the last level a wrong capital used to count as
         * a wrong answer, taking back the right flag's credit. */
        const bool up = climb(host, lastCorrect_);
        if (!up) lastCorrect_ ? host.beepOk() : host.beepError();
        feedbackUntil_ = now + 1500UL;
        phase_ = Phase::FeedbackCountry;
    } else {
        if (lastCorrect_) ++capBonus_;    // a bonus: never the ladder, never the score
        lastCorrect_ ? host.beepOk() : host.beepError();
        feedbackUntil_ = now + 1600UL;
        phase_ = Phase::FeedbackCapital;
    }
    markDirty();
}

void FlagGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        drawnBtn_[i] = 0xFF;
    }
    drawnCapital_ = !(phase_ == Phase::CapitalBonus || phase_ == Phase::FeedbackCapital);
    drawnPrompt_ = false;
    drawnScore_ = 0xFFFF;
    drawnRounds_ = 0xFFFF;
    drawnCapBonus_ = 0xFFFF;
    drawnFlag_ = false;
    drawnLevel_ = 0xFF;
    goal_.forget();
    drawnToGo_ = 0xFF;
}

void FlagGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);

    if (score_ != drawnScore_ || rounds_ != drawnRounds_ || capBonus_ != drawnCapBonus_) {
        tft.fillRect(8, 31, l.tallyW, l.tallyH, Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - 8 - BONUS_W), 31, BONUS_W, l.tallyH, Ui::bg());
        char buf[16];
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(Ui::text(), Ui::bg());
        snprintf(buf, sizeof(buf), "%u/%u", score_, rounds_);
        tft.drawString(buf, 8, 33, 2);
        tft.setTextDatum(TR_DATUM);
        tft.setTextColor(Ui::readOn(Ui::rgb(255, 200, 0), Ui::bg()), Ui::bg());
        snprintf(buf, sizeof(buf), "+%u", capBonus_);
        const bool narrow = tft.textWidth(buf, Ui::Type::Text) > BONUS_W;   // from "+100"
        tft.drawString(buf, static_cast<int16_t>(w - 8), narrow ? 37 : 33, narrow ? Ui::Type::Caption : Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnRounds_ = rounds_;
        drawnCapBonus_ = capBonus_;
    }

    /* The difficulty button. Gated on the tier itself rather than on a bool,
     * because the tier also changes on its own -- six correct in a row
     * auto-promotes -- and that used to show the old label until the next full
     * repaint. drawButton fills its fixed rect opaquely, so "Medium" over
     * "Easy" leaves nothing behind. */
    if (drawnLevel_ != ladder_.level()) {
        char lv[48];
        snprintf(lv, sizeof(lv), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
        Ui::drawButton(tft, tierRect(w), lv, Ui::panel(), Ui::outline(), Ui::text(), false, 1);
        drawnLevel_ = ladder_.level();
        drawnToGo_ = 0xFF;             // the words name the level after it
    }

    /* How far the next level is. A step up keeps the row full until the next
     * flag, through the capital the right answer earned. */
    const bool justUp = announce_ && phase_ != Phase::Country;
    goal_.draw(tft, ladder_, justUp, goalRectFor(w));
    const uint8_t toGo = justUp ? 0 : LevelGoal::toGo(ladder_);
    const Rect words = goalWordsFor(w, h);
    if (words.w > 0 && toGo != drawnToGo_) {
        tft.fillRect(words.x, words.y, words.w, words.h, Ui::bg());
        char line[96];
        if (justUp) {
            snprintf(line, sizeof(line), "%s", tr("Level up!"));
        } else if (!LevelGoal::words(ladder_, line, sizeof(line))) {
            line[0] = '\0';           // the row above says "Top level"
        }
        constexpr uint8_t ROWS = 4;
        char lines[ROWS][Ui::WRAP_LINE_MAX];
        const uint8_t rows = min<uint8_t>(
            line[0] == '\0' ? 0 : Ui::wrapLines(tft, line, words.w, Ui::Type::Text, lines, ROWS), ROWS);
        tft.setTextColor(Ui::text(), Ui::bg());
        for (uint8_t i = 0; i < rows; ++i) {
            tft.drawString(lines[i], words.x, static_cast<int16_t>(words.y + i * 18), Ui::Type::Text);
        }
        drawnToGo_ = toGo;
    }

    /* The flag card: drawCountryImageScaled at 2x paints 160x120 and is the
     * single most expensive thing on this screen. It stays put for the whole
     * question INCLUDING the capital bonus, which asks about the same country
     * -- so it is gated. It is dynamic rather than static because a new
     * country must not cost a wipe of the screen.
     *
     * The card is filled before the image goes into it, and the image fills it
     * exactly, so no part of the previous flag survives. The nullptr branch
     * fills the card back to background: without it a flag would be left
     * stranded under the "No countries available" message. */
    if (!drawnFlag_) {
        const Rect fr = flagRect(w, h);
        if (current_ != nullptr) {
            tft.fillRect(fr.x - 2, fr.y - 2, fr.w + 4, fr.h + 4, FLAG_BG);
            tft.drawRect(fr.x - 2, fr.y - 2, fr.w + 4, fr.h + 4, Ui::outline());
            // 80x60 source drawn at 2x fills the 160x120 card exactly.
            Ui::drawCountryImageScaled(tft, mnf_flag(current_->iso2), fr, FLAG_BG, 2);
        } else {
            tft.fillRect(fr.x - 2, fr.y - 2, fr.w + 4, fr.h + 4, Ui::bg());
        }
        drawnFlag_ = true;
    }

    if (current_ == nullptr) {
        Ui::drawLabel(tft, Rect{20, 110, static_cast<int16_t>(w - 40), 20}, tr("No countries available"),
                      Ui::error(), 2, Align::Center);
        return;
    }

    const bool capitalRound = (phase_ == Phase::CapitalBonus || phase_ == Phase::FeedbackCapital);

    /* "Which country?" against "Bonus! Capital of <name>?" -- wildly different
     * lengths, so the line is cleared. In landscape it stops at 184, two rows
     * above answerRect(0) at 186; in portrait at 197, above 198. */
    if (!drawnPrompt_ || capitalRound != drawnCapital_) {
        tft.fillRect(6, l.promptTop, static_cast<int16_t>(w - 12), l.promptH, Ui::bg());
        const char* countryName = mnf_name(current_->iso2);
        char prompt[192];
        bool named = false;
        if (capitalRound) {
            /* A country's name is the map-n-flag library's English, translated
             * here as it is drawn; so is a capital's. */
            snprintf(prompt, sizeof(prompt), tr("Bonus! Capital of %s?"),
                     countryName ? tr(countryName) : current_->iso2);
        } else if (announce_) {
            /* A step up names the new level over its first flag. */
            FC::levelLine(ladder_.level(), prompt, sizeof(prompt), Lang::tr);
            named = true;
        } else {
            snprintf(prompt, sizeof(prompt), "%s", tr("Which country?"));
        }
        /* Saint Vincent and the Grenadines is wider than the strip at font
         * 2, and was cut short in a 48-byte buffer. On the narrow portrait
         * strip eight bonus prompts are too wide even at font 1 (that one
         * is 306px against 226), so there it wraps onto a second line of
         * font 1 rather than running off both edges. */
        const int16_t promptW = static_cast<int16_t>(w - 14);
        const uint8_t font = tft.textWidth(prompt, 2) <= promptW ? 2 : 1;
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::readOn((capitalRound || named) ? Ui::rgb(255, 200, 0) : Ui::text(), Ui::bg()), Ui::bg());
        char lines[2][Ui::WRAP_LINE_MAX];
        const uint8_t needed = (font == 1 && l.promptLines > 1 && tft.textWidth(prompt, 1) > promptW)
            ? Ui::wrapLines(tft, prompt, promptW, 1, lines, 2)
            : 1;
        if (needed == 2) {
            tft.drawString(lines[0], static_cast<int16_t>(w / 2), static_cast<int16_t>(l.promptY - 5), 1);
            tft.drawString(lines[1], static_cast<int16_t>(w / 2), static_cast<int16_t>(l.promptY + 5), 1);
        } else {
            tft.drawString(prompt, static_cast<int16_t>(w / 2), l.promptY, font);
        }
        tft.setTextDatum(TL_DATUM);
        drawnPrompt_ = true;
    }

    const bool showingFeedback =
        (phase_ == Phase::FeedbackCountry || phase_ == Phase::FeedbackCapital);

    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        const CountryFact* opt = options_[i];
        if (opt == nullptr) continue;

        uint8_t state = 0;
        if (showingFeedback) {
            if (i == correctBtn_) state = 1;
            else if (i == static_cast<uint8_t>(selected_)) state = 2;
        }
        /* The label changes with the round even when the colour does not, so a
         * switch to the capital bonus repaints all four. */
        if (state == drawnBtn_[i] && capitalRound == drawnCapital_) {
            continue;
        }
        const uint16_t fill = state == 1 ? Ui::success()
                            : (state == 2 ? Ui::error() : Ui::panel());
        const uint16_t tc = state == 0 ? Ui::text() : Ui::inkFor(fill);
        const char* raw = capitalRound ? opt->capital : mnf_name(opt->iso2);
        const Rect r = answerRect(i, w, h);
        Ui::drawButton(tft, r, fitLabel(tft, raw ? tr(raw) : opt->iso2, r.w - 10, 2),
                       fill, Ui::outline(), tc, false, 2);
        drawnBtn_[i] = state;
    }
    drawnCapital_ = capitalRound;
    tft.setTextDatum(TL_DATUM);
}
