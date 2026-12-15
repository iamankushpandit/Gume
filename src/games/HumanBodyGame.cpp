// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HumanBodyGame.h"
#include "engine/AppRegistry.h"

namespace {
/* The lit part. Fixed, because it is art: an orange reads on the body's tone
 * in every theme, light or dark. Everything else on the screen is a theme
 * role, as in Spanish. */
constexpr uint16_t LIT = 0xFBE0;

constexpr AppScoreInfo HUMANBODY_SCORE = {
    "humanbody", "Human Body", "humanbodyBest", "pts", false
};

constexpr AppMetadata HUMANBODY_METADATA = {
    "humanbody",
    "Human Body",
    nullptr,
    "Organs & bones.",
    "Human Body",
    "Organs, bones, senses and staying well.",
    &HUMANBODY_SCORE,
    LauncherIcon::HumanBody,
    51,
    true,
};

/* The canvas, once. The body stands in a column on the left; the quiz is
 * the four-button family's (SpaceGame) narrowed to the right of it. */
constexpr int16_t FIG_X = 6, FIG_Y = 34, FIG_W = 84, FIG_H = 202;
constexpr int16_t QUIZ_X = 96, QUIZ_W = 218;                 // the quiz column
constexpr int16_t HEADER_W = 104;                    // each half of the counters
constexpr int16_t PANEL_Y = 64, PANEL_H = 56;
constexpr int16_t NOTE_Y = PANEL_Y + PANEL_H + 1;
constexpr int16_t BTN_TOP = 146, BTN_W = 106, BTN_H = 38, BTN_COL = 112, BTN_ROW = 46;
constexpr int16_t NOTE_H = BTN_TOP - NOTE_Y - 1;
/* The body's own origin inside its column. */
constexpr int16_t OX = FIG_X, OY = FIG_Y + 2;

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
/* The body, grown by two for the lit skin, stays inside its column. */
static_assert(OY + 195 + 2 <= FIG_Y + FIG_H && OX + 75 + 2 <= FIG_X + FIG_W, "the body leaves its column");

namespace HB = HumanBodyCourse;

/* The body as the shapes it is drawn from: a rounded rect (r > 0 or w > 0)
 * or a circle (w == 0, r its radius). Coordinates from OX, OY. */
struct Piece {
    uint8_t x, y, w, h, r;
};
constexpr Piece BODY[] = {
    {42, 19, 0, 0, 13},     // head
    {37, 30, 10, 10, 2},    // neck
    {22, 38, 40, 80, 10},   // body
    {11, 41, 11, 42, 5},    // upper arms
    {62, 41, 11, 42, 5},
    {9, 81, 10, 40, 5},     // forearms
    {65, 81, 10, 40, 5},
    {14, 126, 0, 0, 6},     // hands
    {70, 126, 0, 0, 6},
    {24, 112, 17, 80, 7},   // legs
    {43, 112, 17, 80, 7},
    {19, 186, 22, 9, 4},    // feet
    {43, 186, 22, 9, 4},
};

void fillPiece(Ui::Renderer& tft, const Piece& p, int16_t grow, uint16_t c) {
    if (p.w == 0) {
        tft.fillCircle(OX + p.x, OY + p.y, p.r + grow, c);
    } else {
        tft.fillRoundRect(OX + p.x - grow, OY + p.y - grow, p.w + 2 * grow, p.h + 2 * grow,
                          p.r + grow, c);
    }
}
}  // namespace

const AppMetadata& humanBodyAppMetadata() {
    return HUMANBODY_METADATA;
}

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
    return Rect{static_cast<int16_t>(QUIZ_X + (index % 2) * BTN_COL),
                static_cast<int16_t>(BTN_TOP + (index / 2) * BTN_ROW), BTN_W, BTN_H};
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
    HB::make(level(), item_, esp_random(), q_);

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

void HumanBodyGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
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
    for (const Piece& p : BODY) fillPiece(tft, p, skin ? 2 : 1, skin ? LIT : Ui::muted());
    for (const Piece& p : BODY) fillPiece(tft, p, 0, bodyFill);
    if (skeleton) drawSkeleton(tft, bodyFill);
    if (part != HB::NONE && !skin) drawPart(tft, part, bodyFill);
}

void HumanBodyGame::drawPart(Ui::Renderer& tft, uint8_t part, uint16_t bodyFill) {
    auto R = [&](int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
        tft.fillRoundRect(OX + x, OY + y, w, h, r, c);
    };
    auto C = [&](int16_t x, int16_t y, int16_t r, uint16_t c) { tft.fillCircle(OX + x, OY + y, r, c); };
    switch (part) {
        case HB::BRAIN:
            R(31, 8, 22, 13, 6, LIT);
            tft.drawFastVLine(OX + 42, OY + 9, 11, bodyFill);
            break;
        case HB::EYES: C(37, 19, 3, LIT); C(47, 19, 3, LIT); break;
        case HB::EARS: C(28, 20, 3, LIT); C(56, 20, 3, LIT); break;
        case HB::NOSE: tft.fillTriangle(OX + 42, OY + 17, OX + 39, OY + 26, OX + 45, OY + 26, LIT); break;
        case HB::TONGUE: R(37, 26, 10, 5, 2, LIT); break;
        case HB::HEART:
            /* On the body's left, which is the viewer's right. */
            C(45, 57, 4, LIT);
            C(51, 57, 4, LIT);
            tft.fillTriangle(OX + 41, OY + 58, OX + 55, OY + 58, OX + 48, OY + 67, LIT);
            break;
        case HB::LUNGS: R(27, 45, 13, 28, 6, LIT); R(46, 45, 12, 28, 6, LIT); break;
        case HB::WINDPIPE:
            R(40, 26, 4, 22, 2, LIT);
            R(34, 46, 8, 3, 1, LIT);
            R(42, 46, 8, 3, 1, LIT);
            break;
        case HB::FOOD_PIPE: R(44, 28, 3, 47, 1, LIT); break;     // behind the windpipe, down to the stomach
        case HB::SPINAL_CORD: R(41, 28, 2, 80, 1, LIT); break;   // down the middle of the back
        case HB::STOMACH: R(44, 74, 14, 12, 5, LIT); break;
        case HB::LIVER: R(25, 71, 21, 11, 4, LIT); break;
        case HB::KIDNEYS: R(25, 86, 7, 11, 3, LIT); R(52, 86, 7, 11, 3, LIT); break;
        case HB::INTESTINES:
            R(31, 88, 22, 20, 6, LIT);
            tft.drawFastHLine(OX + 34, OY + 94, 16, bodyFill);
            tft.drawFastHLine(OX + 34, OY + 100, 16, bodyFill);
            break;
        case HB::BLADDER: C(42, 113, 4, LIT); break;
        default:
            /* A bone is lit where the skeleton draws it. */
            if (HB::PARTS[part].kind == HB::BONE) drawBone(tft, part, LIT, bodyFill);
            break;
        case HB::BICEPS: R(13, 50, 7, 22, 3, LIT); break;
        case HB::DIAPHRAGM: R(25, 73, 34, 4, 2, LIT); break;     // under the lungs
        case HB::QUADRICEPS: R(26, 118, 13, 30, 5, LIT); break;  // the front of the thigh
        case HB::CALF: R(25, 158, 7, 22, 3, LIT); break;         // below the knee
        case HB::SHOULDER: C(22, 45, 5, LIT); break;
        case HB::ELBOW: C(15, 82, 4, LIT); break;
        case HB::HIP: C(32, 114, 5, LIT); break;
        case HB::KNEE: C(32, 152, 5, LIT); break;
        case HB::ANKLE: C(32, 186, 4, LIT); break;
    }
}

/* One bone of the skeleton, in `colour`. The body is symmetrical about
 * x = 42 of its own 84, so a bone that comes in a pair is drawn once and
 * mirrored: a rect at x of width w also at 84 - x - w, a circle at cx also
 * at 84 - cx. The lit bone is drawn by the same code in orange, so it lands
 * exactly on the bone it names. */
void HumanBodyGame::drawBone(Ui::Renderer& tft, uint8_t part, uint16_t colour, uint16_t bodyFill) {
    auto R = [&](int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
        tft.fillRoundRect(OX + x, OY + y, w, h, r, c);
    };
    auto R2 = [&](int16_t x, int16_t y, int16_t w, int16_t h, int16_t r) {
        R(x, y, w, h, r, colour);
        R(static_cast<int16_t>(84 - x - w), y, w, h, r, colour);
    };
    auto C = [&](int16_t x, int16_t y, int16_t r, uint16_t c) { tft.fillCircle(OX + x, OY + y, r, c); };
    auto C2 = [&](int16_t x, int16_t y, int16_t r) {
        C(x, y, r, colour);
        C(static_cast<int16_t>(84 - x), y, r, colour);
    };
    switch (part) {
        case HB::SKULL:
            C(42, 18, 9, colour);
            C(38, 17, 2, bodyFill);   // the eye sockets
            C(46, 17, 2, bodyFill);
            break;
        case HB::JAWBONE: R(36, 28, 12, 4, 2, colour); break;
        case HB::COLLARBONE: R2(25, 40, 15, 2, 1); break;
        case HB::SHOULDER_BLADE: R2(24, 44, 6, 12, 2); break;
        case HB::BREASTBONE: R(40, 45, 4, 26, 1, colour); break;   // over the spine
        case HB::RIBS:
            for (int16_t i = 0; i < 5; ++i) R(28, static_cast<int16_t>(47 + i * 6), 28, 2, 1, colour);
            break;
        case HB::SPINE:
            for (int16_t i = 0; i < 12; ++i) R(40, static_cast<int16_t>(30 + i * 7), 4, 5, 1, colour);
            break;
        case HB::HUMERUS: R2(15, 43, 3, 36, 1); break;
        case HB::FOREARM: R2(11, 83, 2, 34, 1); R2(15, 83, 2, 34, 1); break;
        case HB::PELVIS: R(28, 103, 28, 10, 4, colour); C(42, 108, 3, bodyFill); break;
        case HB::HAND:
            C2(14, 125, 3);
            R2(11, 128, 2, 6, 1);
            R2(14, 129, 2, 6, 1);
            R2(17, 128, 2, 5, 1);
            break;
        case HB::FEMUR: R2(31, 116, 3, 33, 1); C2(32, 116, 3); break;
        case HB::KNEECAP: C2(32, 152, 3); break;
        case HB::SHIN: R2(34, 156, 3, 29, 1); break;     // the tibia, on the inside
        case HB::FIBULA: R2(28, 157, 2, 27, 1); break;   // thin, on the outside
        case HB::FOOT: R2(23, 186, 15, 4, 2); break;
        default: break;
    }
}

/* Every bone, back to front: what sits behind the ribs first. */
void HumanBodyGame::drawSkeleton(Ui::Renderer& tft, uint16_t bodyFill) {
    static constexpr uint8_t ORDER[] = {
        HB::SHOULDER_BLADE, HB::SPINE, HB::RIBS, HB::BREASTBONE, HB::COLLARBONE, HB::PELVIS,
        HB::SKULL, HB::JAWBONE, HB::HUMERUS, HB::FOREARM, HB::HAND, HB::FEMUR,
        HB::SHIN, HB::FIBULA, HB::KNEECAP, HB::FOOT};
    static_assert(sizeof(ORDER) == 16, "every bone of the skeleton, once");
    const uint16_t bone = Ui::mix(Ui::panel(), Ui::text(), 62);
    for (uint8_t part : ORDER) drawBone(tft, part, bone, bodyFill);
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
    const int16_t lineH = font == 2 ? 18 : 11;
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
    tft.fillRect(QUIZ_X, NOTE_Y, QUIZ_W, NOTE_H, Ui::bg());
    tft.setTextDatum(TC_DATUM);
    const int16_t cx = static_cast<int16_t>(QUIZ_X + QUIZ_W / 2);

    if (!answered_) {
        char prompt[HB::LEVEL_LINE_MAX + 1];
        if (announce_) {
            HB::levelLine(level(), prompt, sizeof(prompt));
            tft.setTextColor(Ui::success(), Ui::bg());
        } else {
            snprintf(prompt, sizeof(prompt), "Tap the answer");
            tft.setTextColor(Ui::muted(), Ui::bg());
        }
        tft.drawString(prompt, cx, static_cast<int16_t>(NOTE_Y + (NOTE_H - 16) / 2), 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    char lines[2][Ui::WRAP_LINE_MAX];
    const uint8_t needed = Ui::wrapLines(tft, q_.fact, QUIZ_W, 1, lines, 2);
    const uint8_t shown = min<uint8_t>(needed, 2);
    tft.setTextColor(selected_ == correctButton_ ? Ui::success() : Ui::error(), Ui::bg());
    const int16_t top = static_cast<int16_t>(NOTE_Y + (NOTE_H - (shown - 1) * 10 - 8) / 2);
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], cx, static_cast<int16_t>(top + i * 10), 1);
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
        char buf[24];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), "Level %u", static_cast<unsigned>(level()));
        tft.drawString(buf, QUIZ_X + 2, 35, 2);
        snprintf(buf, sizeof(buf), "Correct %u", static_cast<unsigned>(score_));
        tft.drawString(buf, QUIZ_X + 2, 52, 1);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), "Streak %u", static_cast<unsigned>(streak_));
        tft.drawString(buf, static_cast<int16_t>(QUIZ_X + QUIZ_W - 2), 35, 2);
        if (best_ > 0) {
            snprintf(buf, sizeof(buf), "Best %u", static_cast<unsigned>(best_));
        } else {
            snprintf(buf, sizeof(buf), "Best --");
        }
        tft.drawString(buf, static_cast<int16_t>(QUIZ_X + QUIZ_W - 2), 52, 1);
        tft.setTextDatum(TL_DATUM);
        drawnScore_ = score_;
        drawnStreak_ = streak_;
        drawnHeader_ = true;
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
            const char* label = q_.options[order_[i]];
            const uint8_t font = tft.textWidth(label, 2) <= r.w - 10 ? 2 : 1;
            Ui::drawButton(tft, r, label, fill, Ui::outline(), ink, false, font);
        }
        drawnButton_[i] = state;
    }

    const uint8_t note = answered_ ? (selected_ == correctButton_ ? 1 : 2) : (announce_ ? 3 : 0);
    if (note != drawnNote_) {
        drawNote(tft);
        drawnNote_ = note;
    }
}
