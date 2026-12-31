// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HumanBodyGame.h"
#include "HumanBodyArt.h"
#include "HumanBodyFigure.h"
#include "TallNote.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/PanelArt.h"

using Lang::tr;
using namespace HumanBodyFigure;

namespace {
/* The lit part. Fixed, because it is art: an orange reads on the body's tone
 * in every theme, light or dark. Everything else on the screen is a theme
 * role, as in Spanish. */
constexpr uint16_t LIT = 0xFBE0;

/* The canvas, once. The body stands in a column on the left; the quiz is
 * the four-button family's (SpaceGame) narrowed to the right of it. */
constexpr int16_t FIG_X = 6, FIG_Y = 34, FIG_W = 84, FIG_H = 202;
constexpr int16_t QUIZ_X = 96, QUIZ_W = 218;                 // the quiz column
constexpr int16_t HEADER_W = 104;                    // each half of the counters
constexpr int16_t PANEL_Y = 64, PANEL_H = 56;
constexpr int16_t NOTE_Y = PANEL_Y + PANEL_H + 1;
constexpr int16_t BTN_TOP = 146, BTN_W = 106, BTN_H = 38, BTN_COL = 112, BTN_ROW = 46;
constexpr int16_t NOTE_H = BTN_TOP - NOTE_Y - 1;
/* The rows of the note, and the answers' first row and step, in the language
 * of now: see TallNote.h. */
constexpr int16_t TALL_NOTE_H = TallNote::BODY_TOP - NOTE_Y - 1;
int16_t noteRows() { return Lang::tall() ? TALL_NOTE_H : NOTE_H; }
/* The body's own origin inside its column: the figure (HumanBodyArt, W x H)
 * centred in it. Every part below is placed from here, against that drawing:
 * its middle is x = 39.5, so a pair is mirrored to 80 - x - w (a rect) or
 * 79 - x (a circle). */
constexpr int16_t OX = FIG_X + (FIG_W - HumanBodyArt::W) / 2;
constexpr int16_t OY = FIG_Y + (FIG_H - HumanBodyArt::H) / 2;
constexpr int16_t MIRROR = HumanBodyArt::W - 1;

static_assert(FIG_X + FIG_W < QUIZ_X, "the body would run into the quiz");
static_assert(QUIZ_X + BTN_COL + BTN_W + Ui::BUTTON_SHADOW_DX <= GAME_CANVAS_WIDTH, "the answers leave the canvas");
static_assert(BTN_TOP + BTN_ROW + BTN_H + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT, "the answers leave the canvas");
static_assert(FIG_Y + FIG_H <= GAME_CANVAS_HEIGHT, "the body leaves the canvas");
static_assert(PANEL_H >= 3 * 18, "the question panel cannot hold three lines of font 2");
/* What humanbody_course_test.cpp holds the course to, against these: a
 * question in three lines of 25 characters (font 2's widest common advance,
 * 8px), an option in 16 (font 1's 6px, when font 2 will not fit), a fact in
 * two lines of 36 (font 1, 10px apart). */
static_assert(QUIZ_W - 16 >= 25 * 8, "the panel is narrower than the course test allows for");
static_assert(BTN_W - 10 >= 16 * 6, "an option of 16 characters would not fit a button");
static_assert(QUIZ_W >= 36 * 6 && NOTE_H >= 10 + 8, "the strip cannot hold two lines of fact");
static_assert(TALL_NOTE_H >= TallNote::rows(2), "a tall language's fact would run over the question or the answers");
static_assert(TallNote::BODY_STEP >= BTN_H + Ui::BUTTON_SHADOW_DY &&
                  TallNote::BODY_TOP + TallNote::BODY_STEP + BTN_H + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT,
              "a tall language's answers would leave the canvas or meet");
/* The body, grown by two for the lit skin, stays inside its column: the
 * column's fill is all that clears it. */
static_assert(OX - 2 >= FIG_X && OX + HumanBodyArt::W + 2 <= FIG_X + FIG_W &&
              OY - 2 >= FIG_Y && OY + HumanBodyArt::H + 2 <= FIG_Y + FIG_H,
              "the body leaves its column");

namespace HB = HumanBodyCourse;
static_assert(HB::FOOT - HB::SKULL + 1 == HumanBodyArt::BONE_COUNT,
              "HumanBodyArt's bones are the course's, in its order");

/* A joint, on both sides: a ring round where the bones meet. */
void drawJoint(Ui::Renderer& tft, const HumanBodyArt::Joint& j, uint16_t c) {
    tft.fillCircle(OX + j.x, OY + j.y, j.r, c);
    tft.fillCircle(OX + MIRROR - j.x, OY + j.y, j.r, c);
}

/* The colour every bone is drawn in, lit or not. */
uint16_t boneColour() {
    return Ui::mix(Ui::panel(), Ui::text(), 70);
}
}  // namespace

const char* HumanBodyGame::title() const {
    return humanBodyAppMetadata().title;
}

void HumanBodyGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    best_ = static_cast<uint16_t>(host.getScore(humanBodyAppMetadata().score->bestKey, 0));
    ladder_.start(HB::LEVEL_COUNT, host.courseLevel());
    deck_.reset(HB::poolSize(ladder_.level()));
    announce_ = false;
    newQuestion();
    markDirty();
}

Rect HumanBodyGame::answerRect(uint8_t index) const {
    const bool tall = Lang::tall();
    const int16_t top = tall ? TallNote::BODY_TOP : BTN_TOP, step = tall ? TallNote::BODY_STEP : BTN_ROW;
    return Rect{static_cast<int16_t>(QUIZ_X + (index % 2) * BTN_COL),
                static_cast<int16_t>(top + (index / 2) * step), BTN_W, BTN_H};
}

uint8_t HumanBodyGame::shownPart() const {
    return (answered_ || q_.showFirst) ? q_.part : static_cast<uint8_t>(HB::NONE);
}

/* What the figure shows: the lit part, and in the top bit whether the
 * skeleton is drawn, so either changing repaints the column. */
uint8_t HumanBodyGame::figureState() const {
    return static_cast<uint8_t>(shownPart() | (q_.skeleton ? 0x80 : 0));
}

void HumanBodyGame::newQuestion() {
    item_ = deck_.next(esp_random());
    madeLevel_ = level();
    madeSeed_ = esp_random();
    makeQuestion();

    const uint8_t n = q_.count;
    for (uint8_t i = 0; i < 4; ++i) order_[i] = i;
    for (uint8_t i = static_cast<uint8_t>(n - 1); i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>(random(i + 1));
        const uint8_t tmp = order_[i];
        order_[i] = order_[j];
        order_[j] = tmp;
    }
    for (uint8_t i = 0; i < n; ++i) {
        if (order_[i] == 0) correctButton_ = i;
    }

    selected_ = -1;
    answered_ = false;

    /* Everything a new question changes, invalidated together -- the button
     * trackers included, or the two never highlighted keep the old labels. */
    drawnQuestion_ = false;
    drawnHeader_ = false;
    drawnNote_ = 0xFF;
    for (uint8_t i = 0; i < 4; ++i) drawnButton_[i] = 0xFF;
}

void HumanBodyGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;

    if (answered_) {
        newQuestion();
        markDirty();
        return;
    }

    /* A button the press is really inside wins before the slop is tried. */
    int8_t hit = -1;
    for (uint8_t i = 0; i < q_.count && hit < 0; ++i) {
        if (answerRect(i).contains(touch.x, touch.y, 0)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < q_.count && hit < 0; ++i) {
        if (answerRect(i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) hit = static_cast<int8_t>(i);
    }
    if (hit < 0) return;

    selected_ = hit;
    answered_ = true;
    const bool right = (static_cast<uint8_t>(hit) == correctButton_);
    announce_ = false;
    if (right) {
        ++score_;
        ++streak_;
        if (host.saveBestScore(humanBodyAppMetadata().score->bestKey, score_, false)) {
            best_ = score_;
        }
    } else {
        streak_ = 0;
        deck_.missed(item_);   // before the ladder moves
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        deck_.reset(HB::poolSize(ladder_.level()));
    }
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;   // named over the next question
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else {
        right ? host.beepOk() : host.beepError();
    }
    markDirty();
}

void HumanBodyGame::makeQuestion() {
    HB::make(madeLevel_, item_, madeSeed_, q_, Lang::tr);
    madeIn_ = Lang::current();
}

void HumanBodyGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    /* The question was written in the language that was current when it
     * was made. A change of language reaches a game as a full repaint --
     * kept and come back to, or changed from the serial console while it
     * is up -- so the same question is written again here, from the same
     * level, item and seed, before anything of it is drawn. */
    if (madeIn_ != Lang::current()) makeQuestion();
    Ui::clear(tft);
    host.drawTopBar(title());

    for (uint8_t i = 0; i < 4; ++i) drawnButton_[i] = 0xFF;
    drawnScore_ = 0xFFFF;
    drawnStreak_ = 0xFFFF;
    drawnHeader_ = false;
    drawnQuestion_ = false;
    drawnNote_ = 0xFF;
    drawnPart_ = 0xFF;
}

/* The whole column, every time: its own fill first, so a part lit before is
 * gone, then the outline (the body grown by one in the outline colour, or by
 * two in the lit colour when the part is the skin), the body, the skeleton
 * when the question is about bones or joints, and the part.
 * The column's fill is not outlined, so it is not a stop for the d-pad. */
void HumanBodyGame::drawFigure(Ui::Renderer& tft, uint8_t part, bool skeleton) {
    tft.fillRoundRect(FIG_X, FIG_Y, FIG_W, FIG_H, 8, Ui::panel());
    const uint16_t bodyFill = Ui::mix(Ui::panel(), Ui::text(), 22);
    const bool skin = part == HB::SKIN;
    drawBody(tft, OX, OY, skin ? 2 : 1, skin ? LIT : Ui::muted());
    drawBody(tft, OX, OY, 0, bodyFill);
    if (skeleton) drawSkeleton(tft, OX, OY, boneColour());
    if (part != HB::NONE && !skin) drawPart(tft, part);
}

/* Every part is placed against the figure in HumanBodyArt (W x H, its middle
 * at x = 39.5): the head is y 0..26, the shoulders y 36, the armpits y 59,
 * the waist y 78, the hips y 100, the knees y 150, the ankles y 172. Body
 * left is the viewer's right. */
void HumanBodyGame::drawPart(Ui::Renderer& tft, uint8_t part) {
    auto R = [&](int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
        tft.fillRoundRect(OX + x, OY + y, w, h, r, c);
    };
    auto C = [&](int16_t x, int16_t y, int16_t r, uint16_t c) { tft.fillCircle(OX + x, OY + y, r, c); };
    switch (part) {
        case HB::BRAIN: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_BRAIN, LIT); break;
        case HB::EYES: C(36, 12, 2, LIT); C(MIRROR - 36, 12, 2, LIT); break;
        case HB::EARS: C(31, 13, 2, LIT); C(MIRROR - 31, 13, 2, LIT); break;
        case HB::NOSE: tft.fillTriangle(OX + 39, OY + 12, OX + 37, OY + 18, OX + 42, OY + 18, LIT); break;
        case HB::TONGUE: R(36, 19, 8, 3, 1, LIT); break;
        /* The heart is on the body's left, which is the viewer's right, and
         * the liver on its right: as drawn. */
        case HB::HEART: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_HEART, LIT); break;
        case HB::LUNGS: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_LUNGS, LIT); break;   // with the windpipe and bronchi
        case HB::WINDPIPE: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_WINDPIPE, LIT); break;
        case HB::FOOD_PIPE: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_FOOD_PIPE, LIT); break;
        case HB::SPINAL_CORD:
            /* Inside the spine: the vertebrae round it, then the cord. */
            drawBoneArt(tft, OX, OY, HumanBodyArt::BONE_SPINE, boneColour());
            drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_SPINAL_CORD, LIT);
            break;
        case HB::STOMACH: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_STOMACH, LIT); break;
        case HB::LIVER: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_LIVER, LIT); break;
        case HB::KIDNEYS: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_KIDNEYS, LIT); break;   // behind the gut
        case HB::INTESTINES: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_INTESTINES, LIT); break;
        case HB::BLADDER: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_BLADDER, LIT); break;
        default:
            /* A bone is lit where the skeleton draws it. */
            if (HB::PARTS[part].kind == HB::BONE) {
                drawBoneArt(tft, OX, OY, static_cast<uint8_t>(part - HB::SKULL), LIT);
            }
            break;
        case HB::BICEPS: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_BICEPS, LIT); break;
        case HB::DIAPHRAGM: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_DIAPHRAGM, LIT); break;
        case HB::QUADRICEPS: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_QUADRICEPS, LIT); break;
        case HB::CALF: drawOrgan(tft, OX, OY, HumanBodyArt::ORGAN_CALF, LIT); break;
        case HB::SHOULDER: drawJoint(tft, HumanBodyArt::JOINT_SHOULDER, LIT); break;
        case HB::ELBOW: drawJoint(tft, HumanBodyArt::JOINT_ELBOW, LIT); break;
        case HB::HIP: drawJoint(tft, HumanBodyArt::JOINT_HIP, LIT); break;
        case HB::KNEE: drawJoint(tft, HumanBodyArt::JOINT_KNEE, LIT); break;
        case HB::ANKLE: drawJoint(tft, HumanBodyArt::JOINT_ANKLE, LIT); break;
    }
}

void HumanBodyGame::drawQuestion(Ui::Renderer& tft) {
    tft.fillRoundRect(QUIZ_X, PANEL_Y, QUIZ_W, PANEL_H, 8, Ui::panel());
    tft.drawRoundRect(QUIZ_X, PANEL_Y, QUIZ_W, PANEL_H, 8, Ui::outline());

    const int16_t textW = static_cast<int16_t>(QUIZ_W - 16);
    char lines[3][Ui::WRAP_LINE_MAX];
    uint8_t font = 2;
    uint8_t needed = Ui::wrapLines(tft, q_.text, textW, font, lines, 3);
    if (needed > 3) {
        font = 1;
        needed = Ui::wrapLines(tft, q_.text, textW, font, lines, 3);
    }
    const uint8_t shown = min<uint8_t>(needed, 3);
    const int16_t lineH = max<int16_t>(font == 2 ? 18 : 11, Lang::lineHeight(font));
    int16_t y = static_cast<int16_t>(PANEL_Y + (PANEL_H - shown * lineH) / 2);
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(TC_DATUM);
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], static_cast<int16_t>(QUIZ_X + QUIZ_W / 2), y, font);
        y = static_cast<int16_t>(y + lineH);
    }
    tft.setTextDatum(TL_DATUM);
}

/* One line of prompt before an answer, up to two of fact after one; the
 * strip is cleared whole before either. */
void HumanBodyGame::drawNote(Ui::Renderer& tft) {
    const int16_t noteH = noteRows();
    tft.fillRect(QUIZ_X, NOTE_Y, QUIZ_W, noteH, Ui::bg());
    tft.setTextDatum(TC_DATUM);
    const int16_t cx = static_cast<int16_t>(QUIZ_X + QUIZ_W / 2);

    if (!answered_) {
        char prompt[HB::LEVEL_LINE_ROOM + 1];
        if (announce_) {
            HB::levelLine(level(), prompt, sizeof(prompt), Lang::tr);
            tft.setTextColor(Ui::readOn(Ui::success(), Ui::bg()), Ui::bg());
        } else {
            if (!LevelGoal::words(tft, ladder_, QUIZ_W, prompt, sizeof(prompt))) {
                snprintf(prompt, sizeof(prompt), "%s", tr("Tap the answer"));
            }
            tft.setTextColor(Ui::muted(), Ui::bg());
        }
        tft.drawString(prompt, cx, static_cast<int16_t>(NOTE_Y + (noteH - 16) / 2), 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    char lines[2][Ui::WRAP_LINE_MAX];
    const uint8_t needed = Ui::wrapLines(tft, tr(q_.fact), QUIZ_W, Ui::Type::Caption, lines, 2);
    const int16_t step = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
    const uint8_t shown = min<uint8_t>(needed, 2);
    tft.setTextColor(Ui::readOn(selected_ == correctButton_ ? Ui::success() : Ui::error(), Ui::bg()), Ui::bg());
    const int16_t top = static_cast<int16_t>(NOTE_Y + (noteH - (shown - 1) * step - 8) / 2);
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], cx, static_cast<int16_t>(top + i * step), Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}

void HumanBodyGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    const uint8_t figure = figureState();
    if (figure != drawnPart_) {
        drawFigure(tft, shownPart(), q_.skeleton);
        drawnPart_ = figure;
    }

    if (!drawnQuestion_) {
        drawQuestion(tft);
        drawnQuestion_ = true;
    }

    /* Score and Streak move on every answer and Streak resets, so both ends
     * are cleared before either is written. */
    if (!drawnHeader_ || score_ != drawnScore_ || streak_ != drawnStreak_) {
        tft.fillRect(QUIZ_X, 33, HEADER_W, 30, Ui::bg());
        tft.fillRect(static_cast<int16_t>(QUIZ_X + QUIZ_W - HEADER_W), 33, HEADER_W, 30, Ui::bg());
        char buf[96];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(level()));
        tft.drawString(buf, QUIZ_X + 2, 35, 2);
        snprintf(buf, sizeof(buf), tr("Correct %u"), static_cast<unsigned>(score_));
        tft.drawString(buf, QUIZ_X + 2, 52, 1);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
        tft.drawString(buf, static_cast<int16_t>(QUIZ_X + QUIZ_W - 2), 35, 2);
        if (best_ > 0) {
            snprintf(buf, sizeof(buf), tr("Best %u"), static_cast<unsigned>(best_));
        } else {
            snprintf(buf, sizeof(buf), "%s", tr("Best --"));
        }
        tft.drawString(buf, static_cast<int16_t>(QUIZ_X + QUIZ_W - 2), 52, 1);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnStreak_ = streak_;
        drawnHeader_ = true;
        goal_.forget();
    }

    /* The dots stand between Level and Streak, and move with every answer:
     * a miss with no streak to lose changes nothing else up here. */
    {
        char buf[48];
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(level()));
        const int16_t left = static_cast<int16_t>(QUIZ_X + 2 + tft.textWidth(buf, Ui::Type::Text) + 7);
        snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
        const int16_t right = static_cast<int16_t>(QUIZ_X + QUIZ_W - 2 - tft.textWidth(buf, Ui::Type::Text) - 4);
        goal_.draw(tft, ladder_, answered_ && announce_, Rect{left, 38, static_cast<int16_t>(right - left), 10});
    }

    for (uint8_t i = 0; i < 4; ++i) {
        uint8_t state = 0;
        if (i >= q_.count) {
            state = 3;
        } else if (answered_) {
            if (i == correctButton_) state = 1;
            else if (static_cast<int8_t>(i) == selected_) state = 2;
        }
        if (state == drawnButton_[i]) continue;
        const Rect r = answerRect(i);
        if (state == 3) {
            /* A true-or-false question has two buttons: the row below is
             * cleared, shadow and all, rather than left showing old ones. */
            tft.fillRect(r.x, r.y, r.w + Ui::BUTTON_SHADOW_DX, r.h + Ui::BUTTON_SHADOW_DY, Ui::bg());
        } else {
            const uint16_t fill = state == 1 ? Ui::success() : (state == 2 ? Ui::error() : Ui::accent());
            const uint16_t ink = Ui::onFill(fill);
            const char* label = tr(q_.options[order_[i]]);
            Ui::drawButton(tft, r, label, fill, Ui::outline(), ink, false, Ui::Type::Text);
        }
        drawnButton_[i] = state;
    }

    const uint8_t note = answered_ ? (selected_ == correctButton_ ? 1 : 2) : (announce_ ? 3 : 0);
    if (note != drawnNote_) {
        drawNote(tft);
        drawnNote_ = note;
    }
}
