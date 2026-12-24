// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "FingerCountGame.h"
#include <esp_system.h>   // esp_random(), for the deck and the options
#include "engine/AppRegistry.h"
#include "games/PracticeGames.h"
#include "ui/Lang.h"

using Lang::tr;
using Lang::trc;

namespace {
constexpr uint16_t SKIN_UP   = 0xFDB6;   // warm skin tone, raised
constexpr uint16_t SKIN_DOWN = 0x9CD3;   // dimmed, folded down
constexpr uint16_t NAIL      = 0xFEDA;

}

const char* FingerCountGame::title() const {
    return fingerCountAppMetadata().screenTitle != nullptr
        ? fingerCountAppMetadata().screenTitle
        : fingerCountAppMetadata().title;
}

namespace {
using FingersCourse::Ask;

/* Rows of the screen, top to bottom, each cleared on its own. The hint ends
 * above the tallest fingertip's erase box. */
constexpr int16_t HEADER_Y = TOP_BAR_HEIGHT;
constexpr int16_t HEADER_H = 18;
constexpr int16_t PROMPT_Y = HEADER_Y + HEADER_H;
constexpr int16_t PROMPT_H = 28;
constexpr int16_t HINT_Y = PROMPT_Y + PROMPT_H + 1;
constexpr int16_t HINT_H = 20;

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number: the two hands side by side
 * over a row of four answers. The portrait canvas is too narrow for two hands
 * abreast at any size a small finger can tap, so there the left hand stands
 * over the right, each wider-fingered than in landscape and only a little
 * shorter, the thumbs still mirrored, over a row of four taller answers.
 * Every draw and hit test asks layoutFor() with the canvas it has now, so a
 * device pivoted mid-question redraws the same fingers the other way up. */
struct Layout {
    int16_t handX[2];               // each hand's first finger column, from the left
    int16_t palmTop[2];             // each hand's palm, under its fingers
    int16_t palmH;
    int16_t fingerW, fingerPitch;
    /* Finger lengths, thumb -> little. The middle finger is tallest, which
     * makes the hand read as a hand and separates the tips much further
     * apart than the old flat row of circles ever did. */
    int16_t len[5];
    int16_t stub;                   // a folded-down finger
    int16_t labelDy;                // the hand's name, down from its palm top
    int16_t buttonY, buttonH;
    int16_t answerX, answerW, answerStep;
    int16_t doneX, doneW;

    constexpr int16_t tallest() const { return len[2]; }
    constexpr int16_t palmBottom(uint8_t hand) const {
        return static_cast<int16_t>(palmTop[hand] + palmH);
    }
    constexpr int16_t palmW() const { return static_cast<int16_t>(4 * fingerPitch + fingerW + 8); }
    /* What drawHand() clears above a palm before painting the fingers. */
    constexpr int16_t clearTop(uint8_t hand) const {
        return static_cast<int16_t>(palmTop[hand] - tallest() - 1);
    }
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{{static_cast<int16_t>((w - (4 * 34 + 28 + 8)) / 2 + 4),
                  static_cast<int16_t>((w - (4 * 34 + 28 + 8)) / 2 + 4)},
                 {145, 229}, 30,
                 28, 34,
                 {30, 40, 46, 40, 32}, 10, 17,
                 266, 44,
                 12, 48, 56,
                 static_cast<int16_t>((w - 160) / 2), 160}
        : Layout{{22, 172}, {152, 152}, 30,
                 22, 26,
                 {34, 46, 52, 46, 36}, 12, 17,
                 196, 34,
                 12, 68, 76,
                 88, 144};
}

/* Both layouts against the canvas: GAME_CANVAS_* appear here alone. */
constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    return HINT_Y + HINT_H < l.clearTop(0) && HINT_Y + HINT_H < l.clearTop(1) &&
           l.len[0] < l.tallest() && l.len[1] <= l.tallest() && l.len[3] <= l.tallest() &&
           l.len[4] < l.tallest() && l.stub < l.len[0] &&
           l.handX[0] - 4 >= 0 && l.handX[0] - 4 + l.palmW() <= w &&
           l.handX[1] - 4 >= 0 && l.handX[1] - 4 + l.palmW() <= w &&
           l.palmBottom(0) < l.buttonY && l.palmBottom(1) < l.buttonY &&
           3 * l.answerStep + l.answerX + l.answerW <= w &&
           l.doneX >= 0 && l.doneX + l.doneW <= w &&
           l.buttonY + l.buttonH + Ui::BUTTON_SHADOW_DY <= h &&
           l.fingerW + 4 <= l.fingerPitch;
}
static_assert(fits(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT), "the landscape hands do not fit");
static_assert(fits(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH), "the portrait hands do not fit");
/* Side by side, the two hands must not touch; stacked, the lower hand's
 * clear must not reach the upper hand's palm. */
static_assert(LAND.handX[0] - 4 + LAND.palmW() < LAND.handX[1] - 4, "the hands overlap");
static_assert(PORT.clearTop(1) >= PORT.palmBottom(0), "clearing the right hand erases the left");

/* Course finger i: 0..4 the left hand from the thumb, 5..9 the right hand
 * from the thumb. The left thumb is drawn at the left end of its hand and
 * the right thumb at the right end of its, so the two hands mirror. */
int16_t fingerX(const Layout& l, uint8_t idx) {
    if (idx < 5) return static_cast<int16_t>(l.handX[0] + idx * l.fingerPitch);
    return static_cast<int16_t>(l.handX[1] + (4 - (idx - 5)) * l.fingerPitch);
}

int16_t fingerTop(const Layout& l, uint8_t idx, bool up) {
    const int16_t len = up ? l.len[idx % 5] : l.stub;
    return static_cast<int16_t>(l.palmTop[idx / 5] - len);
}

Rect fingerRect(const Layout& l, uint8_t idx) {
    // The touch target always spans the full possible finger height, so a
    // folded-down finger is just as easy to tap back up as a raised one.
    const uint8_t hand = idx / 5;
    const int16_t top = static_cast<int16_t>(l.palmTop[hand] - l.tallest());
    return Rect{fingerX(l, idx), top, l.fingerW, static_cast<int16_t>(l.palmBottom(hand) - top)};
}
}   // namespace

Rect FingerCountGame::answerRect(uint8_t i, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.answerX + i * l.answerStep), l.buttonY, l.answerW,
                l.buttonH};
}

Rect FingerCountGame::doneRect(int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{l.doneX, l.buttonY, l.doneW, l.buttonH};
}

/* A new game is a new score, not a new start: the level is the player's. */
void FingerCountGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    ladder_.start(FingersCourse::LEVEL_COUNT, host.courseLevel());
    /* Play or Practice first. Nothing is dealt until the player chooses:
     * the card covers the whole canvas, and dealing once, in startRound(),
     * keeps Play's questions the ones it always drew. */
    front_.open(FingersCourse::LEVEL_COUNT, practiceGame(fingerCountAppMetadata().id)->name,
                ladder_.level());
    announce_ = false;
    selected_ = -1;
    markFullDirty();
}

void FingerCountGame::startRound() {
    score_ = 0;
    rounds_ = 0;
    deck_.reset(FingersCourse::poolSize(level()));
    announce_ = false;
    newQuestion();
    markFullDirty();
}

void FingerCountGame::end(AppContext& host) {
    front_.end(host);
}

int16_t FingerCountGame::rowSpan(int16_t w, int16_t h) const {
    return front_.practising() ? static_cast<int16_t>(PracticeFront::levelsRect(w, h).x - 4) : w;
}

Game::Keep FingerCountGame::keepsGame() const {
    return score_ > 0 ? Keep::Ask : Keep::No;
}

void FingerCountGame::newQuestion() {
    item_ = deck_.next(esp_random());
    FingersCourse::make(level(), item_, esp_random(), q_);
    raised_ = q_.raised;
    showLevel_ = announce_;
    announce_ = false;
    selected_ = -1;
    lastCorrect_ = false;
    drawnQuestion_ = false;
    questionAt_ = millis();
}

void FingerCountGame::judge(AppContext& host, bool right) {
    ++rounds_;
    lastCorrect_ = right;
    if (right) {
        ++score_;
    } else {
        deck_.missed(item_);            // before the ladder can reset the deck
    }
    /* Practice stands still: the answer goes into the practice record and
     * the ladder does not hear it. Judged here, on the number or on Done,
     * so a finger raised and lowered on the way is not an answer. */
    if (front_.practising()) {
        host.practiceAnswer(level(), right, millis() - questionAt_);
        if (right) host.beepOk();
        else host.beepError();
        markDirty();
        return;
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        deck_.reset(FingersCourse::poolSize(ladder_.level()));
    }
    if (step == Course::Ladder::Step::Up) {
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
        announce_ = true;
    } else if (right) {
        host.beepOk();
    } else {
        host.beepError();
    }
    markDirty();
}

void FingerCountGame::update(AppContext& host, const TouchPoint& touch) {
    if (front_.choosing()) {
        if (front_.update(host, touch)) {
            if (front_.choosing()) markFullDirty();
            else startRound();
        }
        return;
    }
    if (!touch.justPressed) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    if (front_.practising() &&
        PracticeFront::levelsRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        front_.backToLevels();
        markFullDirty();
        return;
    }
    if (answered()) {
        newQuestion();
        markDirty();
        return;
    }
    if (!FingersCourse::showsWithHands(q_.ask)) {
        for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
            if (!answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
            selected_ = static_cast<int8_t>(i);
            judge(host, i == q_.correct);
            return;
        }
        return;
    }
    /* Showing with the hands: fingers go up and down until Done says this
     * is the answer. Only Done is judged, so a finger tapped past the number
     * and back costs nothing. */
    if (doneRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        selected_ = OPTION_COUNT;
        judge(host, FingersCourse::countUp(raised_) == q_.answer);
        return;
    }
    for (uint8_t i = 0; i < FINGER_COUNT; ++i) {
        if (!fingerRect(layoutFor(w, h), i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        raised_ = static_cast<uint16_t>(raised_ ^ (1U << i));
        markDirty();
        return;
    }
}

/* One hand whole: what was above its palm cleared, then the palm, the five
 * fingers and its label. Idempotent, so a finger tapped repaints its hand
 * and nothing else. */
void FingerCountGame::drawHand(Ui::Renderer& tft, uint8_t hand) const {
    const Layout l = layoutFor(tft.width(), tft.height());
    const int16_t palmTop = l.palmTop[hand];
    const int16_t x0 = l.handX[hand];
    const int16_t palmX = static_cast<int16_t>(x0 - 4);
    const int16_t palmW = l.palmW();
    const int16_t palmH = static_cast<int16_t>(l.palmH + 6);
    tft.fillRect(palmX, l.clearTop(hand), palmW, static_cast<int16_t>(l.tallest() - 5), Ui::bg());
    tft.fillRoundRect(palmX, static_cast<int16_t>(palmTop - 6), palmW, palmH, 8, SKIN_UP);
    tft.drawRoundRect(palmX, static_cast<int16_t>(palmTop - 6), palmW, palmH, 8, Ui::outline());

    for (uint8_t d = 0; d < 5; ++d) {
        const uint8_t idx = static_cast<uint8_t>(hand * 5 + d);
        const int16_t x = fingerX(l, idx);
        const int16_t top = fingerTop(l, idx, isUp(idx));
        const int16_t h = static_cast<int16_t>(palmTop + 4 - top);
        const uint16_t col = isUp(idx) ? SKIN_UP : SKIN_DOWN;
        tft.fillRoundRect(x, top, l.fingerW, h, 9, col);
        tft.drawRoundRect(x, top, l.fingerW, h, 9, Ui::outline());
        if (isUp(idx)) {
            // A nail on the tip reads as "up" at a glance.
            tft.fillRoundRect(static_cast<int16_t>(x + 5), static_cast<int16_t>(top + 5),
                              static_cast<int16_t>(l.fingerW - 10), 8, 3, NAIL);
        }
    }
    /* Labels sit ON the palms. Above the hands they collided with the middle
     * fingertip. */
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::rgb(150, 90, 88), SKIN_UP);
    tft.drawString(hand == 0 ? trc("a hand", "Left") : trc("a hand", "Right"),
                   static_cast<int16_t>(x0 + 2 * l.fingerPitch + l.fingerW / 2),
                   static_cast<int16_t>(palmTop + l.labelDy), 2);
    tft.setTextDatum(TL_DATUM);
}

void FingerCountGame::drawPrompt(Ui::Renderer& tft) const {
    const int16_t w = rowSpan(tft.width(), tft.height());
    tft.fillRect(0, PROMPT_Y, w, PROMPT_H, Ui::bg());
    char text[96];
    switch (q_.ask) {
        case Ask::ShowMe:
            /* Two whole sentences, not a number and a plural put together. */
            if (q_.answer == 1) snprintf(text, sizeof(text), "%s", tr("Show me 1 finger"));
            else snprintf(text, sizeof(text), tr("Show me %u fingers"), static_cast<unsigned>(q_.answer));
            break;
        case Ask::HowManyDown: snprintf(text, sizeof(text), "%s", tr("How many are down?")); break;
        case Ask::InAll: snprintf(text, sizeof(text), "%s", tr("How many in all?")); break;
        case Ask::MakeIt:
            snprintf(text, sizeof(text), tr("Make it %u"), static_cast<unsigned>(q_.answer));
            break;
        case Ask::HowMany:
        default: snprintf(text, sizeof(text), "%s", tr("How many fingers?")); break;
    }
    const uint8_t font = tft.textWidth(text, 4) <= w - 16 ? 4 : 2;
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(text, static_cast<int16_t>(w / 2), PROMPT_Y + PROMPT_H / 2, font);
    tft.setTextDatum(TL_DATUM);
}

/* The line under the prompt: how to answer, the level just reached, the
 * running count on the first two levels, or whether the answer was right. */
void FingerCountGame::drawHint(Ui::Renderer& tft) const {
    const int16_t w = tft.width();
    tft.fillRect(0, HINT_Y, w, HINT_H, Ui::bg());
    char text[144];
    uint16_t colour = Ui::muted();
    const uint8_t up = FingersCourse::countUp(raised_);
    if (answered()) {
        colour = lastCorrect_ ? Ui::success() : Ui::error();
        if (lastCorrect_) {
            snprintf(text, sizeof(text), tr("Yes! %u - tap for next"), static_cast<unsigned>(q_.answer));
        } else if (FingersCourse::showsWithHands(q_.ask)) {
            snprintf(text, sizeof(text), tr("That is %u. It was %u - tap for next"),
                     static_cast<unsigned>(up), static_cast<unsigned>(q_.answer));
        } else {
            snprintf(text, sizeof(text), tr("It was %u - tap for next"), static_cast<unsigned>(q_.answer));
        }
    } else if (showLevel_) {
        FingersCourse::levelLine(level(), text, sizeof(text), Lang::tr);
        colour = Ui::accent();
    } else {
        switch (q_.ask) {
            case Ask::ShowMe:
                if (q_.countsAloud) {
                    snprintf(text, sizeof(text), tr("Up: %u, then tap Done"), static_cast<unsigned>(up));
                    if (up == q_.answer) colour = Ui::success();
                } else {
                    snprintf(text, sizeof(text), "%s", tr("Raise the fingers, then tap Done"));
                }
                break;
            case Ask::HowManyDown: snprintf(text, sizeof(text), "%s", tr("Count the fingers folded down")); break;
            case Ask::InAll:
                snprintf(text, sizeof(text), tr("%u on the left, %u on the right"),
                         static_cast<unsigned>(q_.left), static_cast<unsigned>(q_.right));
                break;
            case Ask::MakeIt: snprintf(text, sizeof(text), "%s", tr("Change the fingers, then tap Done")); break;
            case Ask::HowMany:
            default: snprintf(text, sizeof(text), "%s", tr("Count them, then tap the number")); break;
        }
    }
    /* Every hint fits font 2 on either canvas -- the longest, "That is 10.
     * It was 10 - tap for next", is 228px against portrait's 228 -- but one
     * that did not would drop to font 1 rather than lose its ends. */
    const uint8_t font = tft.textWidth(text, 2) <= w - 12 ? 2 : 1;
    tft.setTextColor(Ui::readOn(colour, Ui::bg()), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(text, static_cast<int16_t>(w / 2), HINT_Y + HINT_H / 2, font);
    tft.setTextDatum(TL_DATUM);
}

void FingerCountGame::renderStatic(AppContext& host) {
    if (front_.choosing()) {
        front_.render(host, title());
        return;
    }
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    drawnQuestion_ = false;
    drawnScore_ = 0xFFFF;
    drawnRounds_ = 0xFFFF;
    drawnLevel_ = 0xFF;
}

void FingerCountGame::renderDynamic(AppContext& host) {
    if (front_.choosing()) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const bool hands = FingersCourse::showsWithHands(q_.ask);

    if (!drawnQuestion_) {
        drawPrompt(tft);
        if (front_.practising()) PracticeFront::drawLevelsButton(tft, w, h);
        /* Both hands, whatever they show: comparing against a "nothing
         * drawn" value would miss a hand that starts with all five up. */
        drawHand(tft, 0);
        drawHand(tft, 1);
        drawnRaised_ = raised_;
        drawnHint_ = 0xFF;
        drawnUp_ = 0xFF;
        /* The button row: four numbers, or one Done. Cleared whole, since a
         * question of the other kind leaves the other row behind. Portrait
         * clears the shadows' last row as well; landscape keeps the rows it
         * always cleared. */
        tft.fillRect(0, l.buttonY, w, static_cast<int16_t>(l.buttonH + (h > w ? Ui::BUTTON_SHADOW_DY + 1 : 2)),
                     Ui::bg());
        for (uint8_t i = 0; i <= OPTION_COUNT; ++i) drawnButton_[i] = 0xFF;
        drawnQuestion_ = true;
    }

    if (score_ != drawnScore_ || rounds_ != drawnRounds_ || level() != drawnLevel_) {
        /* Practising, the row stops short of the Levels button, and the
         * score sits against it rather than against the edge. */
        const int16_t span = rowSpan(w, h);
        tft.fillRect(0, HEADER_Y, span, HEADER_H, Ui::bg());
        char text[48];
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(text, sizeof(text), front_.practising() ? tr("Practice L%u") : tr("Level %u"),
                 static_cast<unsigned>(level()));
        tft.drawString(text, 8, HEADER_Y + 2, 2);
        snprintf(text, sizeof(text), "%u/%u", static_cast<unsigned>(score_),
                 static_cast<unsigned>(rounds_));
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        tft.drawString(text, static_cast<int16_t>(span - 8), HEADER_Y + 2, 2);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnRounds_ = rounds_;
        drawnLevel_ = level();
        goal_.forget();
    }

    if (!front_.practising()) {
        char tally[16];
        snprintf(tally, sizeof(tally), "%u/%u", static_cast<unsigned>(score_), static_cast<unsigned>(rounds_));
        goal_.beside(tft, ladder_, announce_, 8, level(), static_cast<int16_t>(w - 8), tally, HEADER_Y + 2);
    }

    /* A hand is repainted when any of its five fingers changed. */
    if (raised_ != drawnRaised_) {
        const uint16_t changed = static_cast<uint16_t>(raised_ ^ drawnRaised_);
        if ((changed & 0x1F) != 0) drawHand(tft, 0);
        if ((changed & 0x3E0) != 0) drawHand(tft, 1);
        drawnRaised_ = raised_;
    }

    /* The hint changes with the answer, and on the first two levels with
     * every finger. */
    const uint8_t up = FingersCourse::countUp(raised_);
    const uint8_t hint = answered() ? (lastCorrect_ ? 1 : 2) : (showLevel_ ? 3 : 0);
    if (hint != drawnHint_ || (q_.countsAloud && up != drawnUp_)) {
        drawHint(tft);
        drawnHint_ = hint;
        drawnUp_ = up;
    }

    if (hands) {
        uint8_t state = 0;
        if (answered()) state = lastCorrect_ ? 1 : 2;
        if (state != drawnButton_[OPTION_COUNT]) {
            const uint16_t fill = state == 1 ? Ui::success() : (state == 2 ? Ui::error() : Ui::panel());
            const uint16_t tc = state == 0 ? Ui::text() : Ui::inkFor(fill);
            Ui::drawButton(tft, doneRect(w, h), tr("Done"), fill, Ui::outline(), tc, false, 4);
            drawnButton_[OPTION_COUNT] = state;
        }
        return;
    }
    for (uint8_t i = 0; i < OPTION_COUNT; ++i) {
        uint8_t state = 0;
        if (answered()) {
            if (i == q_.correct) state = 1;
            else if (i == static_cast<uint8_t>(selected_)) state = 2;
        }
        if (state == drawnButton_[i]) continue;
        const uint16_t fill = state == 1 ? Ui::success() : (state == 2 ? Ui::error() : Ui::panel());
        const uint16_t tc = state == 0 ? Ui::text() : Ui::inkFor(fill);
        char label[4];
        snprintf(label, sizeof(label), "%u", static_cast<unsigned>(q_.options[i]));
        Ui::drawButton(tft, answerRect(i, w, h), label, fill, Ui::outline(), tc, false, 4);
        drawnButton_[i] = state;
    }
}
