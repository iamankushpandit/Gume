// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MixBagGame.h"

#include "MixBagLayout.h"
#include "engine/AppRegistry.h"
#include "ui/ModeCards.h"

/* Mix Bag's choice of mode, and the question: the header, the panel with its
 * picture, words and note, and the four answers. The graph and the days are
 * MixBagResult.cpp. */

using Lang::tr;
using MixBag::Mode;
namespace ML = MixBagLayout;

namespace {

static_assert(MixBag::RULES[1].clockMs == 120000 && !MixBag::RULES[1].eachQuestion,
              "Timed's card says two minutes: say what the clock is now");

/* A wrong answer used up is a solid square with a cross cut in it, one still
 * left an empty square: told apart by shape, not only by colour, and neither
 * is round, which the dots to the next level are. */
constexpr int16_t MARK = 9;
constexpr int16_t MARK_STEP = 12;
void drawMisses(Ui::Renderer& tft, int16_t right, int16_t y, uint8_t used, uint8_t of) {
    for (uint8_t i = 0; i < of; ++i) {
        const int16_t x = static_cast<int16_t>(right - (of - i) * MARK_STEP + MARK_STEP - MARK);
        if (i < used) {
            tft.fillRect(x, y, MARK, MARK, Ui::error());
            MixBagLayout::drawCross(tft, x + MARK / 2, y + MARK / 2, 5, Ui::inkFor(Ui::error()));
        } else {
            tft.drawRect(x, y, MARK, MARK, Ui::muted());
        }
    }
}

/* A way to play, in ML::MODE_W by ML::MODE_H: a question over four answers,
 * the right one ticked -- and over Timed's a stopwatch, a quarter run. Fills
 * only, so that no d-pad stops on a part of it. */
void drawWay(Ui::Renderer& tft, Mode mode, const Rect& r) {
    const uint16_t slip = Ui::surface();
    tft.fillRoundRect(r.x, r.y, r.w, 32, 5, slip);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), slip);
    const int16_t cx = static_cast<int16_t>(mode == Mode::Timed ? r.x + r.w / 4 : r.x + r.w / 2);
    tft.drawString("?", cx, r.y + 16, Ui::Type::Display);
    tft.setTextDatum(TL_DATUM);
    const int16_t bw = static_cast<int16_t>((r.w - 4) / 2);
    for (uint8_t i = 0; i < 4; ++i) {
        const int16_t x = static_cast<int16_t>(r.x + (i % 2) * (bw + 4)), y = static_cast<int16_t>(r.y + 36 + (i / 2) * 16);
        const uint16_t fill = i == 1 ? Ui::success() : Ui::accent();
        tft.fillRoundRect(x, y, bw, 13, 3, fill);
        if (i == 1) Ui::drawTick(tft, static_cast<int16_t>(x + bw / 2), static_cast<int16_t>(y + 6), Ui::onFill(fill));
    }
    if (mode != Mode::Timed) return;
    const int16_t wx = static_cast<int16_t>(r.x + r.w - 21), wy = static_cast<int16_t>(r.y + 17);
    const uint16_t rim = Ui::seenOn(Ui::warning(), slip);
    const uint16_t face = Ui::rgb(236, 243, 250);
    tft.fillRect(wx - 2, wy - 17, 5, 5, rim);
    tft.fillCircle(wx, wy, 13, rim);
    tft.fillCircle(wx, wy, 10, face);
    tft.fillRect(wx - 1, wy - 8, 2, 9, Ui::inkFor(face));
    tft.fillRect(wx, wy - 1, 7, 2, Ui::inkFor(face));
}

/* The largest way of saying the question that fits its box whole: the words
 * at Text with the sum or the word at Display, and down from there. */
struct Fit {
    uint8_t text;
    uint8_t large;
};
constexpr Fit FITS[] = {
    {Ui::Type::Text, Ui::Type::Display},
    {Ui::Type::Text, Ui::Type::Text},
    {Ui::Type::Caption, Ui::Type::Text},
    {Ui::Type::Caption, Ui::Type::Caption},
};
constexpr uint8_t LINES = 5;

int16_t pitchOf(uint8_t type) {
    const int16_t own = static_cast<int16_t>(Ui::Type::height(type) + (type == Ui::Type::Caption ? 2 : 0));
    return max<int16_t>(own, Lang::lineHeight(type));
}

}   // namespace

ML::Look MixBagGame::lookOf() const {
    if (!q_.pictured || source_.provider->draw == nullptr) return ML::Look::Plain;
    return q_.wide ? ML::Look::Wide : ML::Look::Square;
}

void MixBagGame::renderChoose(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(tr("How do you want to play?"), w / 2, 48, Ui::Type::Text);
    const uint8_t level = ladder_.level();
    const Ui::ModeCard ways[2] = {
        {Lang::key("Practice"), Lang::key("No clock"), level, mode_ == Mode::Practice},
        {Lang::key("Timed"), Lang::key("Two minutes"), level, mode_ == Mode::Timed},
    };
    const Rect first = Ui::modeCardPicture(ML::modeRect(w, h, 0), ML::MODE_W, ML::MODE_H);
    const bool large = Ui::modeCardsLarge(tft, ways, 2, ML::modeRect(w, h, 0), first);
    for (uint8_t i = 0; i < 2; ++i) {
        const Rect card = ML::modeRect(w, h, i);
        const Rect picture = Ui::modeCardPicture(card, ML::MODE_W, ML::MODE_H);
        Ui::drawModeCard(tft, card, ways[i], picture, large);
        drawWay(tft, static_cast<Mode>(i), picture);
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(tr("Five wrong answers end the game"), w / 2, h - 11, Ui::Type::Caption);
    static_assert(MixBag::RULES[0].misses == 5 && MixBag::RULES[1].misses == 5, "the line above says five, for both");
    tft.setTextDatum(TL_DATUM);
}

/* How wide the score is with the wrong answers under it: the same however
 * many are right, so the clock beside it does not move as the score grows. */
int16_t MixBagGame::scoreWidth(Ui::Renderer& tft) const {
    char line[64];
    snprintf(line, sizeof(line), tr("Correct %u"), 88u);
    return max<int16_t>(tft.textWidth(line, Ui::Type::Caption), static_cast<int16_t>(run_.rules().misses * MARK_STEP));
}

/* Left: the quiz the question is from, then Mix Bag's level over the dots to
 * the next one; upright those stand in a row under the name. Right: the score
 * over the wrong answers used up. The clock has its own box. */
void MixBagGame::drawHeader(Ui::Renderer& tft) {
    const int16_t w = tft.width();
    const bool upright = tft.height() > w;
    tft.fillRect(8, ML::HEADER_Y, static_cast<int16_t>(w - 16), ML::HEADER_H, Ui::bg());
    char line[64];
    const int16_t right = static_cast<int16_t>(w - 10);
    snprintf(line, sizeof(line), tr("Correct %u"), static_cast<unsigned>(run_.score()));
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TR_DATUM);
    tft.drawString(line, right, ML::HEADER_Y, Ui::Type::Caption);
    const uint8_t of = run_.rules().misses;
    drawMisses(tft, right, ML::DOTS_Y, static_cast<uint8_t>(min<uint16_t>(run_.misses(), of)), of);

    const int16_t end = static_cast<int16_t>(right - scoreWidth(tft) - (run_.clocked() ? 50 : 8));
    tft.setTextDatum(TL_DATUM);
    snprintf(line, sizeof(line), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
    const int16_t levelW = tft.textWidth(line, Ui::Type::Caption);
    char name[64];
    int16_t dotsX = 10;
    if (upright) {
        Ui::fitInto(tft, tr(source_.title), name, sizeof(name), static_cast<int16_t>(end - 10), Ui::Type::Caption);
        tft.drawString(name, 10, ML::HEADER_Y, Ui::Type::Caption);
        if (10 + LevelGoal::ROW_W + 5 + levelW <= end) {
            tft.setTextColor(Ui::muted(), Ui::bg());
            tft.drawString(line, 10 + LevelGoal::ROW_W + 5, ML::DOTS_Y + 1, Ui::Type::Caption);
        }
    } else {
        const int16_t column = max<int16_t>(levelW, LevelGoal::ROW_W);
        const int16_t room = static_cast<int16_t>(end - 10 - 8 - column);
        const char* title = tr(source_.title);
        const uint8_t type = tft.textWidth(title, Ui::Type::Text) <= room ? Ui::Type::Text : Ui::Type::Caption;
        Ui::fitInto(tft, title, name, sizeof(name), room, type);
        tft.drawString(name, 10, ML::HEADER_Y + (type == Ui::Type::Text ? 1 : 5), type);
        dotsX = static_cast<int16_t>(10 + tft.textWidth(name, type) + 8);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(line, dotsX, ML::HEADER_Y, Ui::Type::Caption);
    }
    goal_.forget();
    goal_.draw(tft, ladder_, justUp_, Rect{dotsX, ML::DOTS_Y, LevelGoal::ROW_W, ML::DOTS_H});
    drawnHeader_ = true;
    drawnSecond_ = 0xFFFF;
}

/* The time left, beside the score: only its own box, once a second. */
void MixBagGame::drawClock(Ui::Renderer& tft) {
    if (!run_.clocked()) return;
    const uint16_t second = MixBag::seconds(run_.leftMs(millis()));
    if (second == drawnSecond_) return;
    drawnSecond_ = second;
    char line[24];
    const int16_t right = static_cast<int16_t>(tft.width() - 10 - scoreWidth(tft) - 8);
    snprintf(line, sizeof(line), "%u:%02u", static_cast<unsigned>(second / 60), static_cast<unsigned>(second % 60));
    tft.fillRect(right - 38, ML::HEADER_Y, 38, ML::HEADER_H, Ui::bg());
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(Ui::readOn(second <= 10 ? Ui::warning() : Ui::text(), Ui::bg()), Ui::bg());
    tft.drawString(line, right, ML::HEADER_Y + 1, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
}

/* Filled opaquely, so a question cannot show through the next. Its outline
 * is a pixel outside the fill: the panel is not pressed, so it must not be a
 * stop for the d-pad's selector. */
void MixBagGame::drawPanel(Ui::Renderer& tft) {
    const ML::Layout l = ML::layoutFor(tft.width(), tft.height());
    const Rect& p = l.panel;
    tft.fillRoundRect(p.x, p.y, p.w, p.h, 8, Ui::panel());
    tft.drawRoundRect(p.x - 1, p.y - 1, p.w + 2, p.h + 2, 9, Ui::outline());
    drawnPanel_ = true;
    char lines[LINES][Ui::WRAP_LINE_MAX];
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), Ui::panel());
    if (none_) {
        const uint8_t n = min<uint8_t>(Ui::wrapLines(tft, tr("There are no quizzes here to ask from."),
                                                     static_cast<int16_t>(p.w - 20), Ui::Type::Text, lines, LINES), LINES);
        for (uint8_t i = 0; i < n; ++i) {
            tft.drawString(lines[i], p.x + p.w / 2, p.y + 20 + i * pitchOf(Ui::Type::Text), Ui::Type::Text);
        }
        Ui::drawButton(tft, ML::answerRect(l, 0), tr("Home"), Ui::surface(), Ui::outline(), Ui::text());
        tft.setTextDatum(TL_DATUM);
        return;
    }

    const ML::Look look = lookOf();
    bool grown = false;
    int16_t top = 0;
    if (answered_) {
        char note[NOTE_LINES][Ui::WRAP_LINE_MAX];
        const uint8_t needed = noteLines(tft, ML::noteBox(l, look).w, note);
        grown = ML::noteGrows(l, look, needed, ML::notePitch());
        top = ML::noteTop(l, look, needed, ML::notePitch());
    }
    if (look != ML::Look::Plain) {
        source_.provider->draw(tft, q_, ML::pictureBox(l, look));
    } else if (l.cols != 1 && (!grown || ML::iconStays(l, look, top))) {
        const Rect r = ML::iconBox(l);
        const uint16_t fill = Ui::tileFill(subject_[ticket_.quiz]);
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, fill);
        drawLauncherIcon(tft, source_.icon, r, fill, static_cast<int16_t>(r.x + r.w / 2),
                         static_cast<int16_t>(r.y + r.h / 2));
    }

    const Rect box = grown ? ML::textOver(l, look, top) : ML::textBox(l, look);
    bool whole = false;
    Fit fit = FITS[0];
    uint8_t n = 0;
    int16_t largeH = 0, tall = 0;
    for (const Fit& f : FITS) {
        fit = f;
        n = Ui::wrapLines(tft, q_.text, box.w, f.text, lines, LINES);
        largeH = q_.large[0] ? pitchOf(f.large) : 0;
        tall = static_cast<int16_t>(n * pitchOf(f.text) + largeH);
        if (n <= LINES && tall <= box.h && (largeH == 0 || tft.textWidth(q_.large, f.large) <= box.w)) {
            whole = true;
            break;
        }
    }
    drawnNote_ = false;
    /* Both do not fit: the question has been read, so why is what stays. */
    questionGone_ = grown && !whole;
    if (questionGone_) {
        tft.fillRect(l.panel.x + 4, l.panel.y + 4, l.panel.w - 8, l.panel.h - 8, Ui::panel());
        return;
    }
    n = min<uint8_t>(n, LINES);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), Ui::panel());
    const int16_t cx = static_cast<int16_t>(box.x + box.w / 2);
    int16_t y = static_cast<int16_t>(box.y + max<int16_t>(0, static_cast<int16_t>((box.h - tall) / 2)));
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], cx, y, fit.text);
        y = static_cast<int16_t>(y + pitchOf(fit.text));
    }
    if (largeH) tft.drawString(q_.large, cx, y, fit.large);
    tft.setTextDatum(TL_DATUM);
}

/* Before an answer, what to do; after one, why. A quiz with something to
 * teach says it, right or wrong. Otherwise a wrong answer is told the right
 * one in words, because which button is green must not be all that says it.
 * Returns the lines it takes, all of them in `lines`. */
uint8_t MixBagGame::noteLines(Ui::Renderer& tft, int16_t width, char (*lines)[Ui::WRAP_LINE_MAX]) const {
    const char* say = newLevel_ ? tr("Level up!") : tr("Tap the answer");
    char line[160];
    if (answered_) {
        if (q_.fact[0]) {
            say = tr(q_.fact);
        } else if (selected_ >= 0 && order_[selected_] == 0) {
            say = tr("Correct!");
        } else {
            Quiz::putf(line, tr("It was %s"), q_.options[0]);
            say = line;
        }
    }
    return min<uint8_t>(Ui::wrapLines(tft, say, width, Ui::Type::Caption, lines, NOTE_LINES), NOTE_LINES);
}

void MixBagGame::drawNote(Ui::Renderer& tft) {
    const ML::Layout l = ML::layoutFor(tft.width(), tft.height());
    const Rect r = ML::noteBox(l, lookOf());
    char lines[NOTE_LINES][Ui::WRAP_LINE_MAX];
    const uint8_t n = noteLines(tft, r.w, lines);
    const int16_t pitch = ML::notePitch();
    int16_t y = ML::noteTop(l, lookOf(), n, pitch);
    if (questionGone_) y = static_cast<int16_t>(l.panel.y + (l.panel.h - n * pitch) / 2);
    else tft.fillRect(r.x, r.y, r.w, r.h, Ui::panel());
    y = static_cast<int16_t>(y + Lang::above(Ui::Type::Caption));
    tft.setTextColor(answered_ ? Ui::text() : Ui::muted(), Ui::panel());
    tft.setTextDatum(TC_DATUM);
    for (uint8_t i = 0; i < n; ++i) tft.drawString(lines[i], r.x + r.w / 2, y + i * pitch, Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
    drawnNote_ = true;
}

/* Only the buttons whose look changed. The right answer is marked with a
 * tick and the player's wrong one with a cross. */
void MixBagGame::drawAnswers(Ui::Renderer& tft) {
    const ML::Layout l = ML::layoutFor(tft.width(), tft.height());
    for (uint8_t i = 0; i < 4; ++i) {
        const uint8_t look = !answered_ ? 0 : order_[i] == 0 ? 1 : i == selected_ ? 2 : 3;
        if (look == drawnButton_[i]) continue;
        drawnButton_[i] = look;
        const uint16_t fill = look == 0 ? Ui::accent() : look == 1 ? Ui::success() : look == 2 ? Ui::error() : Ui::surface();
        const uint16_t ink = look == 3 ? Ui::muted() : Ui::inkFor(fill);
        const Rect r = ML::answerRect(l, i);
        const char* label = q_.options[order_[i]];
        const bool marked = look == 1 || look == 2;
        /* Beside its mark the label has the rest of the button, and
         * drawButton()'s own rule keeps it whole there. */
        Ui::drawButton(tft, r, "", fill, Ui::outline(), ink);
        const int16_t from = marked ? ML::MARK_ROOM : 0;
        Ui::drawButtonLabel(tft, Rect{static_cast<int16_t>(r.x + from), r.y, static_cast<int16_t>(r.w - from), r.h}, label,
                            fill, ink);
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        const int16_t mx = static_cast<int16_t>(r.x + ML::MARK_X);
        if (look == 1) Ui::drawTick(tft, mx, cy, ink);
        if (look == 2) MixBagLayout::drawCross(tft, mx, cy, 9, ink);
        tft.setTextDatum(TL_DATUM);
    }
}
