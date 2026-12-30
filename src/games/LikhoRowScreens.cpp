// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "LikhoGame.h"

#include "LikhoGlyphData.h"
#include "LikhoRowLayout.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;
using namespace LikhoRowLayout;

namespace {

/* What a glyph covers of its box. */
struct Extent {
    int16_t left = INT16_MAX, right = INT16_MIN, top = INT16_MAX, bottom = INT16_MIN;
    explicit Extent(const LetterTracer::Glyph& g) {
        for (uint8_t s = 0; s < g.strokeCount; ++s) {
            const int16_t* p = g.strokes[s].pts;
            for (uint8_t i = 0; i < g.strokes[s].count; ++i, p += 2) {
                if (p[0] < left) left = p[0];
                if (p[0] > right) right = p[0];
                if (p[1] < top) top = p[1];
                if (p[1] > bottom) bottom = p[1];
            }
        }
    }
};

/* `count` glyphs as large as all of them can be in a box w x h: one scale, so
 * that the line on top is at one height in every box. */
class Small {
public:
    Small(const LetterTracer::Glyph* g, uint8_t count, int16_t w, int16_t h) {
        int16_t wide = 1, top = INT16_MAX, bottom = INT16_MIN;
        for (uint8_t i = 0; i < count; ++i) {
            const Extent e(g[i]);
            if (e.right - e.left > wide) wide = static_cast<int16_t>(e.right - e.left);
            if (e.top < top) top = e.top;
            if (e.bottom > bottom) bottom = e.bottom;
        }
        const float kx = static_cast<float>(w - 2 * INSIDE - 2) / wide;
        const float ky = static_cast<float>(h - 2 * INSIDE - 2) / (bottom - top);
        k_ = kx < ky ? kx : ky;
        midY_ = (top + bottom) * 0.5f;
    }
    void draw(Ui::Renderer& tft, const LetterTracer::Glyph& g, const Rect& r, uint16_t ink) const {
        const Extent e(g);
        LetterTracer::drawSmall(tft, g, r.x + r.w * 0.5f, r.y + r.h * 0.5f, k_,
                                (e.left + e.right) * 0.5f, midY_, 0.9f, ink);
    }

private:
    float k_ = 0, midY_ = 0;
};

const LetterTracer::Glyph& letterOf(uint8_t row) {
    return LIKHO_GLYPHS[LIKHO_CONSONANT_FIRST + LIKHO_ROWS[row].letter];
}

void box(Ui::Renderer& tft, const Rect& r, uint16_t fill, uint16_t outline) {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, outline);
}

void heading(Ui::Renderer& tft, const Rect& r, const char* words) {
    char lines[2][Ui::WRAP_LINE_MAX];
    const uint8_t room = r.h >= 36 ? 2 : 1;
    uint8_t type = Ui::Type::Text;
    uint8_t n = Ui::wrapLines(tft, words, r.w, type, lines, room);
    if (n > room) {
        type = Ui::Type::Caption;
        n = Ui::wrapLines(tft, words, r.w, type, lines, 2);
        if (n > 2) n = 2;
    }
    const int16_t step = type == Ui::Type::Text ? 20 : 10;
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], r.x + r.w / 2, r.y + r.h / 2 - (n - 1) * step / 2 + i * step, type);
    }
}

}   // namespace

void LikhoGame::pressScreen(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) return;
    Ui::Renderer& tft = host.display();
    const Screen s = screenFor(tft.width(), tft.height(), tracer_.hand());
    const int8_t tab = tracer_.tabAt(touch.x, touch.y);
    if (tab == ROWS_SET) {
        if (phase_ != Phase::Pick) pickLetter(host);
        return;
    }
    if (tab >= 0) {
        phase_ = Phase::Trace;
        tracer_.open(static_cast<uint8_t>(tab), 0);
        markFullDirty();
        return;
    }
    if (phase_ == Phase::Pick) {
        for (uint8_t i = 0; i < LIKHO_ROW_COUNT; ++i) {
            if (!letterBox(s, i).contains(touch.x, touch.y, 0)) continue;
            openRow(host, i);
            return;
        }
        return;
    }
    if (s.next.contains(touch.x, touch.y, 0)) {
        openRow(host, LikhoRows::after(place_, place_.row, LIKHO_ROW_COUNT));
    } else if (s.letters.contains(touch.x, touch.y, 0)) {
        pickLetter(host);
    } else if (s.again.contains(touch.x, touch.y, 0)) {
        openRow(host, place_.row);
    } else {
        /* A sign of the row, to write it once more. */
        for (uint8_t i = 0; i < signs(); ++i) {
            if (!signBox(s, i).contains(touch.x, touch.y, 0)) continue;
            showRow(host, i);
            return;
        }
    }
}

void LikhoGame::drawScreen(AppContext& host) {
    if (!needsFullRender()) return;   // nothing on these two moves
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    tracer_.drawTabs(tft);
    const Screen s = screenFor(tft.width(), tft.height(), tracer_.hand());
    if (phase_ == Phase::Pick) {
        heading(tft, s.heading, tr("Pick a letter"));
        const uint8_t next = LikhoRows::offered(place_, LIKHO_ROW_COUNT, signs());
        const Small small(&LIKHO_GLYPHS[LIKHO_CONSONANT_FIRST], LIKHO_CONSONANT_COUNT, s.w, s.h - MARK);
        for (uint8_t i = 0; i < LIKHO_ROW_COUNT; ++i) {
            const Rect r = letterBox(s, i);
            const bool done = LikhoRows::isDone(place_, i);
            const uint16_t fill = i == next ? Ui::warning() : Ui::panel();
            box(tft, r, fill, done ? Ui::success() : Ui::outline());
            small.draw(tft, letterOf(i), Rect{r.x, r.y, r.w, static_cast<int16_t>(r.h - MARK)}, i == next ? Ui::inkFor(fill) : Ui::text());
            /* A bar under the letter as well: a colour alone tells some nothing. */
            if (done) tft.fillRect(r.x + 6, r.y + r.h - 7, r.w - 12, 2, Ui::readOn(Ui::success(), fill));
        }
        Ui::setNextStop(tft, letterBox(s, next));
        return;
    }

    const LetterTracer::Glyph* row = &LIKHO_ROW_GLYPHS[LIKHO_ROWS[place_.row].first];
    heading(tft, s.heading, tr("The whole row!"));
    const Small small(row, signs(), s.signW, s.signH);
    for (uint8_t i = 0; i < signs(); ++i) {
        const Rect r = signBox(s, i);
        box(tft, r, Ui::panel(), Ui::outline());
        small.draw(tft, row[i], r, Ui::readOn(Ui::success(), Ui::panel()));
    }
    const uint16_t fill = Ui::success(), ink = Ui::onFill(fill);
    box(tft, s.next, fill, Ui::outline());
    const char* words = tr("Next letter");
    const LetterTracer::Glyph& letter = letterOf(LikhoRows::after(place_, place_.row, LIKHO_ROW_COUNT));
    const int16_t side = s.next.h, wide = tft.textWidth(words, Ui::Type::Text);
    const int16_t x = static_cast<int16_t>(s.next.x + (s.next.w - wide - 6 - side) / 2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(ink, fill);
    tft.drawString(words, x, s.next.y + s.next.h / 2, Ui::Type::Text);
    const Rect place{static_cast<int16_t>(x + wide + 6), s.next.y, side, side};
    Small(&letter, 1, side, side).draw(tft, letter, place, ink);
    Ui::drawButton(tft, s.letters, tr("Letters"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Caption);
    Ui::drawButton(tft, s.again, tr("Again"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Caption);
    Ui::setNextStop(tft, s.next);
}
