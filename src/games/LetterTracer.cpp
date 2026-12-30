// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "LetterTracer.h"

#include <esp_system.h>   // esp_random(), for a set that opens at random
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "LetterTracerLayout.h"
#include "ui/Lang.h"

using namespace LetterTracerLayout;

void LetterTracer::configure(const Glyph* glyphs, const Set* sets,
                             uint8_t setCount, int16_t coordW, int16_t coordH) {
    glyphs_ = glyphs;
    sets_ = sets;
    setCount_ = setCount > MAX_SETS ? MAX_SETS : setCount;
    coordW_ = coordW > 0 ? coordW : 200;
    coordH_ = coordH > 0 ? coordH : 200;
}

/* THE ONE SCALE, AND WHY THERE HAS TO BE ONE.
 *
 * This used to be two: x scaled by DRAW_W / 200 and y by DRAW_H / 200. When
 * the canvas was 164x160 those were 0.82 and 0.80 and nobody noticed. Widening
 * it to 200x156 made them 1.00 and 0.78 -- every letter drawn 22% shorter than
 * it is, which was reported from the device as words looking flat, and it was
 * not the word list's fault at all. A short word like 'six' has no ascender
 * and no descender, so the squash is all there is to see.
 *
 * So one scale for both axes, and the box is letterboxed inside the canvas
 * rather than stretched to it. A table authored square gets margins left and
 * right; a table authored to the canvas's own shape fills it.
 *
 * A printed word goes through the same letterbox, from the box it was spelled
 * in (WORD_FRAME_*), which in landscape is the canvas itself: scale 1, the
 * identity mapping it always had. */
namespace {

void fitInto(const Layout& l, int16_t cw, int16_t ch, float& scale, int16_t& x, int16_t& y) {
    const float sx = static_cast<float>(l.drawW) / static_cast<float>(cw);
    const float sy = static_cast<float>(l.drawH) / static_cast<float>(ch);
    scale = sx < sy ? sx : sy;
    x = static_cast<int16_t>(l.drawX + (l.drawW - static_cast<int16_t>(cw * scale)) / 2);
    y = static_cast<int16_t>(l.drawY + (l.drawH - static_cast<int16_t>(ch * scale)) / 2);
}

}   // namespace

Layout LetterTracer::lay() const {
    return layoutFor(canvasW_, canvasH_, hand_);
}

uint8_t LetterTracer::dotCount() const {
    return strokeCount_ == 0 ? 0
        : static_cast<uint8_t>(strokeStart_[strokeCount_ - 1] + strokeLen_[strokeCount_ - 1]);
}

/* A ball that runs the whole way once, before the finger comes: every stroke
 * in its order, as a hand would write it. The press that opened the letter is
 * still down when it begins and does not end it; a new press does. Not from
 * memory, where the way is what the player is asked for. */
void LetterTracer::startShow() {
    showing_ = aids_ < 2 && !asking() && dotCount() > 1;
    showHeld_ = true;
    showStep_ = 0;
    showNext_ = millis() + 450;
}

/* Three steps from a dot to the next inside a stroke; from the end of one
 * stroke the ball is simply at the start of the next. */
bool LetterTracer::showAt(int16_t& x, int16_t& y) const {
    uint16_t left = showStep_;
    for (uint8_t s = 0; s < strokeCount_; ++s) {
        if (strokeLen_[s] == 0) continue;
        const uint16_t steps = static_cast<uint16_t>((strokeLen_[s] - 1) * 3 + 1);
        if (left < steps) {
            const Pt& p = pts_[strokeStart_[s] + left / 3];
            const int16_t n = static_cast<int16_t>(left % 3);
            const Pt& q = n == 0 ? p : *(&p + 1);
            x = static_cast<int16_t>(p.x + (q.x - p.x) * n / 3);
            y = static_cast<int16_t>(p.y + (q.y - p.y) * n / 3);
            return true;
        }
        left = static_cast<uint16_t>(left - steps);
    }
    return false;
}

void LetterTracer::fitBox() {
    const bool words = spelled();
    const int16_t cw = words ? WORD_FRAME_W : coordW_;
    const int16_t ch = words ? WORD_FRAME_H : coordH_;
    fitInto(lay(), cw, ch, boxScale_, boxX_, boxY_);
    /* Landscape is the longer side across, whichever way the canvas is now,
     * and its canvas is one size to the resampler whichever hand traces. */
    const int16_t landW = canvasW_ > canvasH_ ? canvasW_ : canvasH_;
    const int16_t landH = canvasW_ > canvasH_ ? canvasH_ : canvasW_;
    fitInto(layoutFor(landW, landH, Hand::Both), cw, ch, refScale_, refX_, refY_);
}

bool LetterTracer::fitCanvas(int16_t w, int16_t h) {
    if (w == canvasW_ && h == canvasH_) return false;
    canvasW_ = w;
    canvasH_ = h;
    if (glyphs_ == nullptr || sets_ == nullptr || setCount_ == 0) return true;
    placeGlyph();
    copiesUp_ = false;
    guideOnPanel_ = false;   // whatever is on the panel was drawn the other way up
    stopOnPanel_ = false;
    markFullDirty();
    return true;
}

bool LetterTracer::takeDirty() {
    const bool d = dirty_;
    dirty_ = false;
    return d;
}

bool LetterTracer::takeFullDirty() {
    const bool d = fullDirty_;
    fullDirty_ = false;
    return d;
}

bool LetterTracer::takeCompleted() {
    const bool d = justCompleted_;
    justCompleted_ = false;
    return d;
}

LetterTracer::Asked LetterTracer::takeAsked() {
    const Asked a = asked_;
    asked_ = Asked::Nothing;
    return a;
}

void LetterTracer::open(uint8_t set, uint8_t entry) {
    answered_.change();
    tracing_.reset();
    asked_ = Asked::Nothing;
    selectSet(set, entry);
}

bool LetterTracer::behind(Ui::Renderer& tft, const TouchPoint& touch) {
    answered_.read(touch.down, millis());
    return fitCanvas(tft.width(), tft.height());
}

int8_t LetterTracer::tabAt(int16_t x, int16_t y) const {
    const Layout l = lay();
    for (uint8_t i = 0; i < setCount_; ++i) {
        if (setTabRect(l, i).contains(x, y, TOUCH_HIT_SLOP)) return static_cast<int8_t>(i);
    }
    return -1;
}

/* Where a set opens. Random for the word sets, its first entry otherwise --
 * see Set::randomStart. */
uint8_t LetterTracer::setStartIndex() const {
    const uint8_t first = setFirstIndex();
    if (sets_ == nullptr || setCount_ == 0) return first;
    const Set& s = sets_[setIndex_];
    if (!s.randomStart || s.count == 0) return first;
    return static_cast<uint8_t>(first + (esp_random() % s.count));
}

void LetterTracer::begin(AppContext& host, uint8_t set, uint8_t aids, uint8_t from) {
    canvasW_ = host.display().width();
    canvasH_ = host.display().height();
    hand_ = TracingHand::fromStored(host.getScore(TracingHand::KEY));
    answered_ = TouchSwallow{TOUCH_DROPOUT_MS};
    aids_ = aids;
    copiesUp_ = false;
    tracing_.reset();
    selectSet(set, from);
}

void LetterTracer::resume() {
    copiesUp_ = false;
    tracing_.reset();
    if (untouched()) startShow();
}

/* A card pressed. The letter is laid out again for that hand, with what was
 * traced of it: the question may have come in the middle of one. */
void LetterTracer::answerHand(AppContext& host, const TouchPoint& touch) {
    for (uint8_t i = 0; touch.justPressed && i < 3; ++i) {
        if (!handCard(i, upright()).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        hand_ = TracingHand::CARDS[i];
        answered_.change();
        host.setScore(TracingHand::KEY, static_cast<uint32_t>(hand_));
        host.beepOk();
        placeGlyph();
        copyMid_ = INT16_MIN;
        if (untouched()) startShow();
        markFullDirty();
        return;
    }
}

void LetterTracer::setAids(uint8_t aids) {
    if (aids == aids_) return;
    aids_ = aids;
    updateGuide();
    markFullDirty();
}

/* Switch alphabet. A spelled set works out its one word scale here, once,
 * rather than per word -- see fitSpelledSet(). */
void LetterTracer::selectSet(uint8_t i, uint8_t from) {
    setIndex_ = i < setCount_ ? i : 0;
    if (spelled()) fitSpelledSet();
    glyphIndex_ = static_cast<uint8_t>(setStartIndex() + from);
    loadGlyph();
}

bool LetterTracer::spelled() const {
    return sets_ != nullptr && setCount_ > 0 && glyphs_ != nullptr &&
           set().alphabet != NO_ALPHABET && set().names != nullptr;
}

const LetterTracer::Glyph& LetterTracer::glyph() const {
    if (spelled()) return spelled_;
    const Glyph* own = setCount_ > 0 ? set().own : nullptr;
    return (own != nullptr ? own : glyphs_)[glyphIndex_];
}

const LetterTracer::Glyph* LetterTracer::paleGlyph() const {
    if (sets_ == nullptr || setCount_ == 0 || set().pale == nullptr) return nullptr;
    const Glyph& g = set().pale[glyphIndex_ - setFirstIndex()];
    return g.strokeCount != 0 ? &g : nullptr;
}

/* What the young player is being asked to write, as a string.
 *
 * A letter set can answer from Glyph::label, which is one char and is all a
 * letter needs. A word set cannot -- its glyphs each hold a whole word, and
 * Glyph::label carries only the first letter -- so it supplies its own names
 * and this reads them. Falling back to the label rather than to nothing means
 * a set that forgets its names shows something wrong rather than nothing at
 * all, which is easier to notice. */
/* A letter with the ri sign may be read as another letter with i is, ta and tra
 * for one, and Hindi spells the two apart. */
const char* LetterTracer::syllable(uint8_t n) const {
    const Set& s = set();
    return strcmp(s.adds[n], "ri") == 0 ? Lang::trc("a Hindi syllable with ri", s.names[n])
                                        : Lang::trc("a Hindi syllable", s.names[n]);
}

const char* LetterTracer::caption(char* buf, size_t len) const {
    if (sets_ != nullptr && setCount_ > 0 && sets_[setIndex_].names != nullptr) {
        const uint8_t n = static_cast<uint8_t>(glyphIndex_ - setFirstIndex());
        const Set& s = sets_[setIndex_];
        if (n < s.count && s.meanings != nullptr) {
            /* In Hindi most of these words are their own meaning. */
            const char* said = Lang::tr(s.names[n]);
            const char* means = Lang::trc("a word to write", s.meanings[n]);
            if (strcmp(said, means) == 0) return said;
            snprintf(buf, len, "%s: %s", said, means);
            return buf;
        }
        if (n < s.count && s.adds != nullptr && s.adds[n] != nullptr) {
            snprintf(buf, len, "%s + %s = %s", Lang::tr(s.names[0]), Lang::tr(s.adds[n]), syllable(n));
            return buf;
        }
        /* How a letter is read is spelled as the player's language spells;
         * a word to be traced is itself in every language. */
        if (n < s.count) return s.lettersOnly ? Lang::tr(s.names[n]) : s.names[n];
    }
    if (glyphs_ == nullptr || len < 2) return "";
    buf[0] = glyph().label;
    buf[1] = 0;
    return buf;
}

/* The active set's dot spacing, or the default. A word is a third of a
 * letter's height, so the same number would put two dots on each letter and
 * make the guide useless. */
int16_t LetterTracer::waypointSpacing() const {
    if (sets_ == nullptr || setCount_ == 0) return DEFAULT_SPACING;
    const uint8_t s = sets_[setIndex_].spacing;
    return s != 0 ? s : DEFAULT_SPACING;
}

/* The plain dots' radius: the set's, or the default. */
int16_t LetterTracer::dotRadius() const {
    if (sets_ == nullptr || setCount_ == 0) return DOT_R;
    const uint8_t r = set().dotRadius;
    return r != 0 ? static_cast<int16_t>(r) : DOT_R;
}

uint8_t LetterTracer::setFirstIndex() const {
    if (sets_ == nullptr || setCount_ == 0) return 0;
    return sets_[setIndex_].first;
}

uint8_t LetterTracer::setLastIndex() const {
    if (sets_ == nullptr || setCount_ == 0) return 0;
    const Set& s = sets_[setIndex_];
    return static_cast<uint8_t>(s.first + (s.count > 0 ? s.count - 1 : 0));
}

void LetterTracer::loadGlyph() {
    glyphIndex_ = constrain(glyphIndex_, setFirstIndex(), setLastIndex());
    note_ = nullptr;
    complete_ = false;
    copiesUp_ = false;
    copyMid_ = INT16_MIN;
    activeStroke_ = 0;
    nextPoint_ = 0;
    lastPulseChange_ = millis();
    pulseState_ = false;
    /* A spelled word is laid out in its frame's pixels, once, whichever way
     * up the device is; placeGlyph() then draws it through the letterbox, as
     * it does a table. */
    if (spelled()) spellWord();
    placeGlyph();
    guideOnPanel_ = false;   // whatever is on the panel belongs to the old glyph
    stopOnPanel_ = false;
    startShow();
    markFullDirty();
}

void LetterTracer::placeGlyph() {
    fitBox();
    resampleWaypoints();
    planArrows();
    updateGuide();
}

void LetterTracer::previousGlyph() {
    if (set().run && glyphIndex_ == setFirstIndex()) {
        asked_ = Asked::Before;
        return;
    }
    glyphIndex_ = (glyphIndex_ == setFirstIndex())
        ? setLastIndex()
        : static_cast<uint8_t>(glyphIndex_ - 1);
    loadGlyph();
}

void LetterTracer::nextGlyph() {
    /* A run that is written whole has nothing left to turn to. */
    if (set().run && (glyphIndex_ == setLastIndex() || written_ == (1u << set().count) - 1)) {
        asked_ = Asked::After;
        return;
    }
    glyphIndex_ = (glyphIndex_ == setLastIndex())
        ? setFirstIndex()
        : static_cast<uint8_t>(glyphIndex_ + 1);
    loadGlyph();
}

/* Walk each stroke at a constant spacing, so the dots a young player chases are
 * evenly spread however long or curved the stroke is. A cursive letter is one
 * long curve where a printed one is two straight lines, and this is the code
 * that makes both feel the same to follow. */
void LetterTracer::resampleWaypoints() {
    if (glyphs_ == nullptr) {
        strokeCount_ = 0;
        return;
    }
    const Glyph& g = glyph();
    uint8_t totalPts = 0;

    for (uint8_t s = 0; s < g.strokeCount && s < MAX_STROKES; ++s) {
        const Stroke& st = g.strokes[s];
        strokeStart_[s] = totalPts;
        if (st.count == 0 || totalPts >= MAX_POINTS) {
            strokeLen_[s] = 0;
            continue;
        }

        pts_[totalPts].x = scaleX(st.pts[0]);
        pts_[totalPts].y = scaleY(st.pts[1]);
        ++totalPts;
        /* The last dot placed, in the table's own units -- see below. */
        int16_t lastNx = st.pts[0];
        int16_t lastNy = st.pts[1];

        const int16_t spacing = waypointSpacing();
        float distanceToNext = spacing;
        for (uint8_t i = 0; i + 1 < st.count && totalPts < MAX_POINTS; ++i) {
            const int16_t x1 = st.pts[i * 2];
            const int16_t y1 = st.pts[i * 2 + 1];
            const int16_t x2 = st.pts[(i + 1) * 2];
            const int16_t y2 = st.pts[(i + 1) * 2 + 1];
            const float dx = x2 - x1;
            const float dy = y2 - y1;
            const float segLen = sqrtf(dx * dx + dy * dy);
            if (segLen < 0.0001f) {
                continue;
            }

            float walked = 0.0f;
            while (walked + distanceToNext <= segLen && totalPts < MAX_POINTS) {
                walked += distanceToNext;
                const float ratio = walked / segLen;
                lastNx = static_cast<int16_t>(x1 + dx * ratio);
                lastNy = static_cast<int16_t>(y1 + dy * ratio);
                pts_[totalPts].x = scaleX(lastNx);
                pts_[totalPts].y = scaleY(lastNy);
                ++totalPts;
                distanceToNext = spacing;
            }
            distanceToNext -= (segLen - walked);
        }

        const int16_t endNx = st.pts[(st.count - 1) * 2];
        const int16_t endNy = st.pts[(st.count - 1) * 2 + 1];
        const int16_t endX = scaleX(endNx);
        const int16_t endY = scaleY(endNy);
        /* Whether the last dot already sits on the end is asked on the
         * landscape letterbox, not on this one: every other step above is in
         * the table's units and so is the same at any scale, and this is the
         * one that is not. Asked here, a letter has the same dots whichever
         * way up it is, so the stroke and the dot a turned device was on are
         * still the stroke and the dot. In landscape it is the same question
         * it always was. */
        auto refX = [&](int16_t n) { return static_cast<int16_t>(refX_ + n * refScale_); };
        auto refY = [&](int16_t n) { return static_cast<int16_t>(refY_ + n * refScale_); };
        const bool duplicateEnd = totalPts > strokeStart_[s] &&
            refX(lastNx) == refX(endNx) && refY(lastNy) == refY(endNy);
        if (totalPts < MAX_POINTS && !duplicateEnd) {
            pts_[totalPts].x = endX;
            pts_[totalPts].y = endY;
            ++totalPts;
        }

        strokeLen_[s] = static_cast<uint8_t>(totalPts - strokeStart_[s]);
    }
    strokeCount_ = g.strokeCount > MAX_STROKES ? MAX_STROKES : g.strokeCount;
}

int16_t LetterTracer::scaleX(int16_t nx) const {
    return static_cast<int16_t>(boxX_ + nx * boxScale_);
}

int16_t LetterTracer::scaleY(int16_t ny) const {
    return static_cast<int16_t>(boxY_ + ny * boxScale_);
}

void LetterTracer::updatePulsePhase() {
    const uint32_t now = millis();
    if (now - lastPulseChange_ >= PULSE_PERIOD_MS / 2) {
        pulseState_ = !pulseState_;
        lastPulseChange_ = now;
        markDirty();
    }
}

void LetterTracer::update(AppContext& host, const TouchPoint& panel) {
    /* A touch is in the canvas it was read on: if the device turned since the
     * last frame, the dots are moved to it before anything is hit-tested. */
    Ui::Renderer& tft = host.display();
    fitCanvas(tft.width(), tft.height());
    /* The cards lie over the letter and over buttons, and one over its first
     * dot: the finger that answered presses nothing here until it is off, a
     * gap in a resistive panel's reads bridged. Nor does the one that asked
     * again press a card. */
    const bool withheld = answered_.read(panel.down, millis());
    const TouchPoint touch = withheld ? TouchPoint{} : panel;
    if (asking()) {
        answerHand(host, touch);
        return;
    }
    const Layout l = lay();
    const uint32_t now = millis();
    /* The buttons sleep while somebody traces: a hand resting on them must
     * not turn the page. As the last frame had it, so that the press which
     * begins a stroke is judged awake. */
    const bool asleep = tracing_.active(now);
    const Rect letter{l.drawX, l.drawY, l.drawW, static_cast<int16_t>(l.drawH + 8)};
    tracing_.touch(touch.down && !complete_, letter.contains(touch.x, touch.y, 0), now);
    if (swapsColumns() && copiesUp_ != tracing_.active(now)) {
        copiesUp_ = !copiesUp_;
        columnsStale_ = true;
        markDirty();
    }
    if (showing_) {
        if (!touch.down) showHeld_ = false;
        int16_t x = 0, y = 0;
        if ((touch.down && !showHeld_) || !showAt(x, y)) {
            showing_ = false;
            markDirty();
        } else if (now >= showNext_) {
            /* A letter takes about two seconds, a long word four, also where
             * a frame takes longer than a step: then the ball takes several,
             * a dot at a time at most. */
            const uint32_t step = constrain(2000 / (dotCount() * 3), 12, 40);
            const uint32_t late = (now - showNext_) / step;
            showStep_ = static_cast<uint16_t>(showStep_ + 1 + (late > 2 ? 2 : late));
            showNext_ = now + step;
            markDirty();
        }
    }
    if (touch.justPressed && !asleep && !copiesUp_) {
        /* The copy asks again which hand it is, and so does the button of
         * two hands where there is no copy to press. */
        if ((swapsColumns() ? HANDS_BUTTON : l.copy).contains(touch.x, touch.y, 0)) {
            hand_ = Hand::Ask;
            answered_.change();
            showing_ = false;
            markFullDirty();
            return;
        }
        for (uint8_t i = 0; i < setCount_; ++i) {
            if (!setTabRect(l, i).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
                continue;
            }
            if (sets_[i].run) asked_ = Asked::Tab;
            else selectSet(i);
            return;
        }
        if (l.retry.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            loadGlyph();
            return;
        }
        if (l.prev.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            previousGlyph();
            return;
        }
        if (l.next.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            nextGlyph();
            return;
        }
    }

    if (complete_) {
        return;
    }

    updatePulsePhase();

    if (!touch.down) {
        lastPulseChange_ = millis();
        pulseState_ = false;
    }

    if (touch.down && activeStroke_ < strokeCount_) {
        const uint8_t startIdx = strokeStart_[activeStroke_];
        const uint8_t nextPtIdx = static_cast<uint8_t>(startIdx + nextPoint_);

        if (nextPtIdx < MAX_POINTS && nextPoint_ < strokeLen_[activeStroke_]) {
            const int16_t dx = static_cast<int16_t>(touch.x - pts_[nextPtIdx].x);
            const int16_t dy = static_cast<int16_t>(touch.y - pts_[nextPtIdx].y);
            const int32_t d2 = (int32_t)dx * dx + (int32_t)dy * dy;

            if (d2 < (int32_t)HIT_RADIUS * HIT_RADIUS) {
                ++nextPoint_;
                tracing_.claimed(now);
                markDirty();
                /* The guide moves with the finger. Not a full repaint: it is
                 * erased and redrawn in its own box -- see moveGuide(). */
                updateGuide();

                if (nextPoint_ >= strokeLen_[activeStroke_]) {
                    host.beepOk();
                    ++activeStroke_;
                    nextPoint_ = 0;
                    /* NOT a full repaint, though the picture does change:
                     * the start ring moves to the next stroke and two sets
                     * of arrows swap colour. A printed word is up to eight
                     * strokes, and clearing the screen between each is the
                     * flashing CLAUDE.md's rendering rule is about. render()
                     * moves the ring in place instead. */

                    if (activeStroke_ >= strokeCount_) {
                        complete_ = true;
                        justCompleted_ = true;
                        host.beepOk();
                        markFullDirty();
                    }
                }
            }
        }
    }
}
