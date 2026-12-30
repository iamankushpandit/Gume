// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BotanyGame.h"
#include "engine/AppRegistry.h"
#include "TallNote.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t YELLOW = 0xFEC0;

/* The plant's own colours. It is drawn on its own patch of sky and soil, so
 * it reads the same on every theme's panel, and the arrow is black with a
 * white edge, which stands out on the sky, the soil and the plant alike --
 * the part is named by where the arrow points, never by a colour. */
uint16_t skyColour() { return Ui::rgb(178, 220, 244); }
uint16_t soilColour() { return Ui::rgb(122, 78, 40); }
uint16_t greenColour() { return Ui::rgb(40, 150, 60); }
uint16_t rootColour() { return Ui::rgb(238, 220, 178); }
uint16_t petalColour() { return Ui::rgb(226, 60, 110); }
uint16_t centreColour() { return Ui::rgb(250, 210, 40); }

/* The questions, their levels and the two generators are in BotanyCourse.h,
 * where test/host/botany_course_test.cpp checks every one fits the screen. */
}

const char* BotanyGame::title() const {
    return botanyAppMetadata().screenTitle != nullptr
        ? botanyAppMetadata().screenTitle
        : botanyAppMetadata().title;
}

namespace BoC = BotanyCourse;

void BotanyGame::begin(AppContext& host) {
    score_ = 0;
    streak_ = 0;
    best_ = static_cast<uint16_t>(host.getScore(botanyAppMetadata().score->bestKey, 0));
    ladder_.start(BoC::LEVEL_COUNT, host.courseLevel());
    deck_.reset(BoC::poolSize(ladder_.level()));
    announce_ = false;
    newQuestion();
    markDirty();
}

uint8_t BotanyGame::level() const {
    return ladder_.level();
}

/* Two layouts, one per canvas (Game::playsInPortrait()), and both are
 * Space's, number for number: the knowledge quizzes share one frame, so two
 * screens with the same shape do not put their buttons in two
 * nearly-identical places. Landscape answers are Math's four rects; portrait
 * answers are four full-width rows, because an option such as "Hooking onto
 * fur" will not fit half a portrait row at font 2, and the fact after an
 * answer gets a third line there. Every draw and hit test asks layoutFor()
 * with the canvas it has now, so a device pivoted mid-question redraws it the
 * other way up. */
namespace {
struct Layout {
    int16_t panelX, panelY, panelW, panelH;   // the question panel
    int16_t buttonX, buttonTop, buttonW, buttonH;
    uint8_t cols;                             // answers per row
    int16_t colStep, rowStep;
    int16_t noteX;                            // the strip between panel and answers
    uint8_t factLines;                        // lines of font 1 the fact may take there
    int16_t headerW;                          // each half of the counters
    bool centreNote;                          // the note centred in its strip, or at its top
};

constexpr Layout layoutFor(int16_t w, int16_t h, bool tall = false) {
    Layout l = h > w
        ? Layout{12, 66, static_cast<int16_t>(w - 24), 62,
                 12, 168, static_cast<int16_t>(w - 24), 34, 1, 0, 38,
                 12, 3, static_cast<int16_t>(w / 2 - 10), true}
        : Layout{20, 66, 280, 58,
                 18, 144, 132, 38, 2, 152, 46,
                 14, 2, 150, false};
    if (!tall) return l;
    if (h > w) {            // see TallNote.h
        l.buttonTop = TallNote::PORT_TOP;
        l.buttonH = TallNote::PORT_H;
        l.rowStep = TallNote::PORT_STEP;
    } else {
        l.panelH = TallNote::LAND_PANEL_H;
        l.buttonTop = TallNote::LAND_TOP;
        l.rowStep = TallNote::LAND_STEP;
        l.centreNote = true;
    }
    return l;
}

/* The layout for the language of now. */
Layout layoutNow(int16_t w, int16_t h) { return layoutFor(w, h, Lang::tall()); }

/* The note strip runs from the panel's bottom edge to the first answer, so
 * the panel may not grow downwards without the strip moving -- which is why
 * it is derived rather than typed in twice. */
/* The counters' clear rect ends two rows above the question panel. It was
 * a typed-in 36 rows from y=33, which reached y=68 while the panel starts
 * at y=66: every answer redrew the counters and took the top of the panel
 * with them, so the question looked cut off under the header. Level is
 * font 2 at y=35 and Correct font 1 at y=52, 8 rows tall. */
constexpr int16_t HEADER_Y = 33;
constexpr int16_t headerH(const Layout& l) { return static_cast<int16_t>(l.panelY - 2 - HEADER_Y); }
static_assert(HEADER_Y + headerH(layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT)) >= 52 + 8 &&
                  HEADER_Y + headerH(layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH)) >= 52 + 8,
              "the counters' clear rect does not cover Correct and Best");
constexpr int16_t noteTop(const Layout& l) { return static_cast<int16_t>(l.panelY + l.panelH + 1); }
constexpr int16_t noteH(const Layout& l) { return static_cast<int16_t>(l.buttonTop - noteTop(l) - 1); }

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.buttonTop + LAND.rowStep + LAND.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_HEIGHT &&
                  PORT.buttonTop + 3 * PORT.rowStep + PORT.buttonH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the answers would leave the canvas");
static_assert(LAND.panelH >= 3 * 18 && PORT.panelH >= 3 * 18,
              "the question panel cannot hold three lines of font 2");
/* Fact lines are 10px apart and font 1 is 8px tall. */
static_assert(noteH(LAND) >= (LAND.factLines - 1) * 10 + 8 && noteH(PORT) >= (PORT.factLines - 1) * 10 + 8 &&
                  noteH(LAND) >= 16 && noteH(PORT) >= 16,
              "the note strip cannot hold its prompt or its fact");
/* The drawn plant sits at the left of the question panel, PLANT_W wide, and
 * a picture question is wrapped in what is left. */
constexpr int16_t PLANT_W = 50;
constexpr int16_t PLANT_H = 50;
constexpr int16_t PLANT_INSET = 6;
constexpr int16_t pictureTextW(const Layout& l) {
    return static_cast<int16_t>(l.panelW - PLANT_INSET - PLANT_W - 6 - 8);
}
static_assert(LAND.panelH >= PLANT_H + 4 && PORT.panelH >= PLANT_H + 4, "the plant does not fit the panel");
/* botany_course_test.cpp holds a picture question to three lines of 17
 * characters at font 2's 8px; landscape has room for 25. */
static_assert(pictureTextW(PORT) >= 17 * 8 && pictureTextW(LAND) >= 25 * 8,
              "a picture question will not wrap into the room beside the plant");
/* What botany_course_test.cpp holds the course to, against these: a question
 * in three lines of 36 characters (landscape) or 25 (portrait: 200px at
 * font 2's widest common advance, 8px), a fact in two lines of 48 (288px at
 * font 1's 6px) or three of 36 (216px), an option in 20 characters (160px
 * at 8px, inside a 206px portrait row). */
static_assert(PORT.panelW - 16 >= 25 * 8 && PORT.noteX + 36 * 6 <= GAME_CANVAS_HEIGHT - PORT.noteX &&
                  PORT.buttonW - 10 >= 20 * 8,
              "the portrait layout is narrower than botany_course_test allows for");
static_assert(LAND.factLines <= 3 && PORT.factLines <= 3, "drawNote() wraps into three lines at most");
/* The same in a tall language, whose fact takes TallNote::rows(). */
constexpr Layout TALL_LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT, true);
constexpr Layout TALL_PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH, true);
static_assert(noteH(TALL_LAND) >= TallNote::rows(TALL_LAND.factLines) &&
                  noteH(TALL_PORT) >= TallNote::rows(TALL_PORT.factLines),
              "a tall language's fact would run over the question or the answers");
static_assert(TALL_LAND.buttonTop + TALL_LAND.rowStep + TALL_LAND.buttonH + Ui::BUTTON_SHADOW_DY <=
                      GAME_CANVAS_HEIGHT &&
                  TALL_PORT.buttonTop + 3 * TALL_PORT.rowStep + TALL_PORT.buttonH + Ui::BUTTON_SHADOW_DY <=
                      GAME_CANVAS_WIDTH &&
                  TALL_LAND.rowStep >= TALL_LAND.buttonH + Ui::BUTTON_SHADOW_DY &&
                  TALL_PORT.rowStep >= TALL_PORT.buttonH + Ui::BUTTON_SHADOW_DY && TALL_LAND.panelH >= 3 * 18,
              "a tall language's answers would leave the canvas or meet");
}  // namespace

Rect BotanyGame::answerRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutNow(w, h);
    const int16_t col = index % l.cols;
    const int16_t row = index / l.cols;
    return Rect{static_cast<int16_t>(l.buttonX + col * l.colStep),
                static_cast<int16_t>(l.buttonTop + row * l.rowStep), l.buttonW, l.buttonH};
}

Rect BotanyGame::questionRect(int16_t w, int16_t h) const {
    const Layout l = layoutNow(w, h);
    return Rect{l.panelX, l.panelY, l.panelW, l.panelH};
}

Rect BotanyGame::noteRect(int16_t w, int16_t h) const {
    const Layout l = layoutNow(w, h);
    return Rect{l.noteX, noteTop(l), static_cast<int16_t>(w - 2 * l.noteX), noteH(l)};
}

void BotanyGame::newQuestion() {
    item_ = deck_.next(esp_random());
    madeLevel_ = level();
    madeSeed_ = esp_random();
    makeQuestion();

    for (uint8_t i = 0; i < 4; ++i) {
        order_[i] = i;
    }
    for (uint8_t i = 3; i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>(random(i + 1));
        const uint8_t tmp = order_[i];
        order_[i] = order_[j];
        order_[j] = tmp;
    }
    for (uint8_t i = 0; i < 4; ++i) {
        if (order_[i] == 0) {
            correctButton_ = i;
            break;
        }
    }

    selected_ = -1;
    answered_ = false;

    /* Everything a new question changes, invalidated together -- and the
     * button trackers are in here for the reason docs/RENDER_AUDIT.md gives:
     * the two buttons that were never highlighted go from state 0 to state 0,
     * so without this they would keep the previous question's labels. */
    drawnQuestion_ = false;
    drawnHeader_ = false;
    drawnNote_ = 0xFF;
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
}

void BotanyGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (answered_) {
        newQuestion();
        /* A new question, four new labels and the prompt back. All of it is
         * content in rects that have not moved, so this is markDirty(): the
         * panel, the strip and the buttons each paint over themselves
         * opaquely. */
        markDirty();
        return;
    }

    /* The portrait rows are 4px apart and the slop is 8: an answer the press
     * is really inside wins before the slop is tried, as in Flags. */
    const int16_t w = host.display().width(), h = host.display().height();
    int8_t hit = -1;
    for (uint8_t i = 0; i < 4 && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, 0)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < 4 && hit < 0; ++i) {
        if (answerRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) hit = static_cast<int8_t>(i);
    }
    for (uint8_t i = 0; i < 4; ++i) {
        if (static_cast<int8_t>(i) != hit) {
            continue;
        }
        selected_ = static_cast<int8_t>(i);
        answered_ = true;
        const bool right = (i == correctButton_);
        announce_ = false;
        if (right) {
            ++score_;
            ++streak_;
            if (host.saveBestScore(botanyAppMetadata().score->bestKey, score_, false)) {
                best_ = score_;
            }
        } else {
            streak_ = 0;
            deck_.missed(item_);   // before the ladder moves
        }
        const Course::Ladder::Step step = ladder_.answer(right);
        if (step != Course::Ladder::Step::Stay) {
            host.setCourseLevel(ladder_.level());
            deck_.reset(BoC::poolSize(ladder_.level()));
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

void BotanyGame::makeQuestion() {
    BoC::make(madeLevel_, item_, madeSeed_, q_, Lang::tr);
    madeIn_ = Lang::current();
}

void BotanyGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    /* The question was written in the language that was current when it
     * was made. A change of language reaches a game as a full repaint --
     * kept and come back to, or changed from the serial console while it
     * is up -- so the same question is written again here, from the same
     * level, item and seed, before anything of it is drawn. */
    if (madeIn_ != Lang::current()) makeQuestion();
    Ui::clear(tft);
    host.drawTopBar(title());

    /* Nothing below here is painted yet, so every tracker says "unknown"
     * rather than "unchanged". */
    for (uint8_t i = 0; i < 4; ++i) {
        drawnButton_[i] = 0xFF;
    }
    drawnScore_ = 0xFFFF;
    drawnStreak_ = 0xFFFF;
    drawnHeader_ = false;
    drawnQuestion_ = false;
    drawnNote_ = 0xFF;
}

/* The panel fills itself opaquely before the text goes down, so a short
 * question cannot leave the tail of a long one behind it. */
void BotanyGame::drawQuestion(Ui::Renderer& tft) {
    const Rect r = questionRect(tft.width(), tft.height());
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, Ui::panel());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, Ui::outline());

    const bool picture = q_.picture >= 0;
    if (picture) {
        drawPlant(tft, r);
    }
    const int16_t textX = picture ? static_cast<int16_t>(r.x + PLANT_INSET + PLANT_W + 6) : r.x;
    const int16_t textW = picture
        ? pictureTextW(layoutNow(tft.width(), tft.height()))
        : static_cast<int16_t>(r.w - 16);
    const int16_t textCx = picture ? static_cast<int16_t>(textX + (textW + 8) / 2)
                                   : static_cast<int16_t>(r.x + r.w / 2);
    char lines[3][Ui::WRAP_LINE_MAX];
    uint8_t font = 2;
    uint8_t needed = Ui::wrapLines(tft, q_.text, textW, font, lines, 3);
    if (needed > 3) {
        /* Font 2 could not say it in three lines. Nothing is cut: it is asked
         * again at font 1, which fits four lines in the same panel. */
        font = 1;
        needed = Ui::wrapLines(tft, q_.text, textW, font, lines, 3);
    }
    const uint8_t shown = min<uint8_t>(needed, 3);
    const int16_t lineH = max<int16_t>(font == 2 ? 18 : 11, Lang::lineHeight(font));
    int16_t y = static_cast<int16_t>(r.y + (r.h - shown * lineH) / 2);

    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(TC_DATUM);
    for (uint8_t i = 0; i < shown; ++i) {
        tft.drawString(lines[i], textCx, y, font);
        y = static_cast<int16_t>(y + lineH);
    }
    tft.setTextDatum(TL_DATUM);
}

/* A plant in a patch of sky over a patch of soil: a flower on a stem, two
 * leaves, three roots, and an arrow from the right at the part asked about.
 * All fills, no outline over a fill of the same rectangle, so the d-pad's
 * selector never mistakes the picture for a control. Every coordinate hangs
 * off the box's corner and the ground line; the arrow's targets are the
 * points the parts were drawn through. */
void BotanyGame::drawPlant(Ui::Renderer& tft, const Rect& panel) {
    const int16_t sx = static_cast<int16_t>(panel.x + PLANT_INSET);
    const int16_t sy = static_cast<int16_t>(panel.y + (panel.h - PLANT_H) / 2);
    const int16_t gy = static_cast<int16_t>(sy + 30);        // the ground line
    const int16_t cx = static_cast<int16_t>(sx + 18);        // the stem
    tft.fillRect(sx, sy, PLANT_W, gy - sy, skyColour());
    tft.fillRect(sx, gy, PLANT_W, sy + PLANT_H - gy, soilColour());

    // Roots: three, two pixels thick, fanning down from the foot of the stem.
    for (int8_t k = 0; k < 2; ++k) {
        tft.drawLine(cx + k, gy, cx - 8 + k, gy + 15, rootColour());
        tft.drawLine(cx + k, gy, cx + k, gy + 18, rootColour());
        tft.drawLine(cx + k, gy, cx + 8 + k, gy + 14, rootColour());
    }
    // The stem, from the ground up to the flower.
    tft.fillRect(cx - 1, sy + 9, 3, gy - (sy + 9), greenColour());
    // Two leaves, each a pair of triangles: the left a little higher.
    tft.fillTriangle(cx, sy + 21, cx - 13, sy + 13, cx - 5, sy + 15, greenColour());
    tft.fillTriangle(cx, sy + 21, cx - 13, sy + 13, cx - 9, sy + 21, greenColour());
    tft.fillTriangle(cx, sy + 25, cx + 14, sy + 18, cx + 6, sy + 18, greenColour());
    tft.fillTriangle(cx, sy + 25, cx + 14, sy + 18, cx + 10, sy + 25, greenColour());
    // The flower.
    tft.fillCircle(cx, sy + 7, 6, petalColour());
    tft.fillCircle(cx, sy + 7, 2, centreColour());

    /* The arrow: the point the part was drawn through, then a shaft out to
     * the right edge of the box. Order: Flower, Leaf, Stem, Root, as
     * BotanyCourse::PICTURE_NAMES. */
    static constexpr int8_t TIP_X[BoC::PICTURE_PARTS] = {7, 15, 3, 7};
    static constexpr int8_t TIP_Y[BoC::PICTURE_PARTS] = {7, 18, 27, 40};
    const uint8_t part = static_cast<uint8_t>(q_.picture) < BoC::PICTURE_PARTS
        ? static_cast<uint8_t>(q_.picture) : 0;
    const int16_t hx = static_cast<int16_t>(cx + TIP_X[part]);
    const int16_t hy = static_cast<int16_t>(sy + TIP_Y[part]);
    const int16_t tail = static_cast<int16_t>(sx + PLANT_W - 2);
    tft.fillTriangle(hx - 1, hy, hx + 7, hy - 6, hx + 7, hy + 6, TFT_WHITE);
    tft.fillRect(hx + 6, hy - 2, tail - hx - 5, 5, TFT_WHITE);
    tft.fillTriangle(hx + 1, hy, hx + 6, hy - 4, hx + 6, hy + 4, TFT_BLACK);
    tft.fillRect(hx + 6, hy - 1, tail - hx - 6, 3, TFT_BLACK);
}

/* One line of prompt before an answer, up to two of fact after one. The two
 * are different heights as well as different lengths, so the strip is cleared
 * whole before either is written rather than relying on an opaque background
 * colour behind the glyphs. */
void BotanyGame::drawNote(Ui::Renderer& tft) {
    const Layout l = layoutNow(tft.width(), tft.height());
    const Rect r = noteRect(tft.width(), tft.height());
    tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
    tft.setTextDatum(TC_DATUM);
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2);

    if (!answered_) {
        /* A step up names the new level over its first question. */
        char prompt[BoC::LEVEL_LINE_ROOM + 1];
        if (announce_) {
            BoC::levelLine(level(), prompt, sizeof(prompt), Lang::tr);
        } else if (!LevelGoal::words(tft, ladder_, r.w, prompt, sizeof(prompt))) {
            snprintf(prompt, sizeof(prompt), "%s", tr("Tap the answer"));
        }
        tft.setTextColor(Ui::readOn(YELLOW, Ui::bg()), Ui::bg());
        tft.drawString(prompt, cx,
                       static_cast<int16_t>(l.centreNote ? r.y + (r.h - 16) / 2 : r.y + 1), 2);
        tft.setTextDatum(TL_DATUM);
        return;
    }

    char lines[3][Ui::WRAP_LINE_MAX];
    const uint8_t needed = Ui::wrapLines(tft, tr(q_.fact), r.w, Ui::Type::Caption, lines, l.factLines);
    const int16_t step = max<int16_t>(10, Lang::lineHeight(Ui::Type::Caption));
    const uint8_t shown = min<uint8_t>(needed, l.factLines);
    tft.setTextColor(Ui::readOn(selected_ == correctButton_ ? GREEN : RED, Ui::bg()), Ui::bg());
    for (uint8_t i = 0; i < shown; ++i) {
        const int16_t top = l.centreNote ? static_cast<int16_t>(r.y + (r.h - (shown - 1) * step - 8) / 2) : r.y;
        tft.drawString(lines[i], cx, static_cast<int16_t>(top + i * step), Ui::Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}

void BotanyGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutNow(w, h);

    if (!drawnQuestion_) {
        drawQuestion(tft);
        drawnQuestion_ = true;
    }

    /* Level and Best only move with a new question or a new record, but Score
     * and Streak move on every answer and Streak RESETS -- the largest shrink
     * this screen does -- so both ends are cleared before either is written,
     * and the right-hand rect is measured leftward from the margin. */
    if (!drawnHeader_ || score_ != drawnScore_ || streak_ != drawnStreak_) {
        tft.fillRect(10, HEADER_Y, l.headerW, headerH(l), Ui::bg());
        tft.fillRect(static_cast<int16_t>(w - 10 - l.headerW), HEADER_Y, l.headerW, headerH(l), Ui::bg());
        char buf[96];
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(level()));
        tft.drawString(buf, 10, 35, 2);
        snprintf(buf, sizeof(buf), tr("Correct %u"), static_cast<unsigned>(score_));
        tft.drawString(buf, 10, 52, 1);
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
        tft.drawString(buf, static_cast<int16_t>(w - 10), 35, 2);
        if (best_ > 0) {
            snprintf(buf, sizeof(buf), tr("Best %u"), static_cast<unsigned>(best_));
        } else {
            snprintf(buf, sizeof(buf), "%s", tr("Best --"));
        }
        tft.drawString(buf, static_cast<int16_t>(w - 10), 52, 1);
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
        goal_.beside(tft, ladder_, answered_ && announce_, 10, level(), static_cast<int16_t>(w - 10), streak, 35);
    }

    /* Only the buttons whose colour changed. Ui::drawButton fills its rect
     * opaquely, so a recolour erases what was under it. */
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
        const char* label = tr(q_.options[order_[i]]);
        /* An option like "Carbon dioxide" is wider than the button at font 2.
         * drawButton() takes it onto two lines or into Caption, by the one
         * rule in ui/ButtonText.h: a game never measures its answers itself
         * (issue 194). */
        Ui::drawButton(tft, r, label, fill, TFT_DARKGREY, ink, false, Ui::Type::Text);
        drawnButton_[i] = state;
    }

    const uint8_t note = answered_ ? (selected_ == correctButton_ ? 1 : 2) : 0;
    if (note != drawnNote_) {
        drawNote(tft);
        drawnNote_ = note;
    }
}
