// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "LetterTracer.h"
#include "LetterTracerLayout.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

#include <math.h>

/* Everything LetterTracer paints. The tracing logic -- resampling and hit
 * testing -- is in LetterTracer.cpp, where the arrows go is decided in
 * LetterTracerArrows.cpp, printed words are spelled in
 * LetterTracerWords.cpp, and the copy of the letter, the ball and the
 * question which hand are drawn in LetterTracerCopy.cpp; this file only reads the state those leave behind.
 * Split out when the engine passed 700 lines, per CLAUDE.md's modularity
 * rule. */

using namespace LetterTracerLayout;
using Lang::tr;

/* The numbered arrows, all of them, where planArrows() put them.
 *
 * They are the PLAN for the letter -- which stroke starts where and sets off
 * which way -- so a young player can see the whole of it before starting, numbered,
 * the way a workbook shows it. They never move and they are all muted; what is
 * happening now is said by the two things in the highlight colour, the start
 * ring and the guide arrow that follows the finger.
 *
 * IDEMPOTENT, like drawGhost() and drawAllDots(): it paints each arrow's exact
 * pixels, so it can be re-run to repair whatever an erase took. */
void LetterTracer::drawArrows(Ui::Renderer& tft) {
    if (aids_ >= 1) return;   // a stage without arrows
    tft.setTextDatum(MC_DATUM);
    for (uint8_t i = 0; i < arrowCount_; ++i) {
        /* All of them muted, including the stroke being traced. They are the
         * plan for the letter; what is happening NOW is the guide arrow and
         * the ring, and those are the two things in the highlight colour. When
         * every arrow competed for that colour a young player had no way to tell the
         * one that mattered from the four that did not. */
        drawArrow(tft, arrows_[i], Ui::muted());
    }
}

/* One arrow: a two-pixel shaft, a filled head, and -- for a stroke's own
 * arrow -- its number beside the tail. */
void LetterTracer::drawArrow(Ui::Renderer& tft, const Arrow& a, uint16_t col) {
    const float dx = static_cast<float>(a.tipX - a.tailX);
    const float dy = static_cast<float>(a.tipY - a.tailY);
    const float len = sqrtf(dx * dx + dy * dy);
    if (len >= 0.5f) {
        const float ux = dx / len;
        const float uy = dy / len;
        const int16_t hx = static_cast<int16_t>(lroundf(a.tipX - ux * ARROW_HEAD));
        const int16_t hy = static_cast<int16_t>(lroundf(a.tipY - uy * ARROW_HEAD));
        /* A two-pixel shaft: a one-pixel line vanishes on a resistive panel
         * viewed at arm's length, which is how a young player holds it. Wide
         * rather than three lines, so a stretched canvas draws it solid:
         * three lines came apart there. Its band is the tail's and the
         * neck's 2x2 cells, inside arrowBox() at every scale. */
        tft.drawWideLine(a.tailX, a.tailY, hx, hy, true, col);
        const int16_t lx = static_cast<int16_t>(lroundf(hx - uy * ARROW_HALF));
        const int16_t ly = static_cast<int16_t>(lroundf(hy + ux * ARROW_HALF));
        const int16_t rx = static_cast<int16_t>(lroundf(hx + uy * ARROW_HALF));
        const int16_t ry = static_cast<int16_t>(lroundf(hy - ux * ARROW_HALF));
        tft.fillTriangle(a.tipX, a.tipY, lx, ly, rx, ry, col);
    }
    /* With no length it is a number alone: there was no room for its arrow. */
    if (a.numbered) {
        char num[2] = {static_cast<char>('1' + a.stroke), 0};
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::readOn(col, Ui::bg()), Ui::bg());
        tft.drawString(num, a.labelX, a.labelY, 1);
    }
}

/* The box an arrow covers, derived from the arrow itself plus the head's
 * half-width and a pixel of daylight -- never a typed-in rectangle, which is
 * the mistake CLAUDE.md's rendering rule is most emphatic about. */
Rect LetterTracer::arrowBox(const Arrow& a) const {
    const int16_t pad = ARROW_HALF + 2;
    const int16_t x0 = (a.tailX < a.tipX ? a.tailX : a.tipX) - pad;
    const int16_t y0 = (a.tailY < a.tipY ? a.tailY : a.tipY) - pad;
    const int16_t x1 = (a.tailX > a.tipX ? a.tailX : a.tipX) + pad;
    const int16_t y1 = (a.tailY > a.tipY ? a.tailY : a.tipY) + pad;
    return Rect{x0, y0, static_cast<int16_t>(x1 - x0), static_cast<int16_t>(y1 - y0)};
}

/* Move the guide arrow WITHOUT clearing the screen.
 *
 * It moves every time a dot is claimed -- a couple of times a second while a
 * young player is tracing -- so a full repaint here would be the screen flashing
 * continuously, which is the failure the rendering rule in CLAUDE.md was
 * written about. Instead its old box is painted out and the letter repainted
 * inside that box: drawGhost() and drawAllDots() paint exactly what is already
 * there, so running them clipped to the box restores what the erase took and
 * touches nothing else. */
bool LetterTracer::moveGuide(Ui::Renderer& tft) {
    const bool same = guideOnPanel_ && guideShown_ &&
                      guideDrawn_.tailX == guide_.tailX &&
                      guideDrawn_.tailY == guide_.tailY &&
                      guideDrawn_.tipX == guide_.tipX &&
                      guideDrawn_.tipY == guide_.tipY;
    if (same) return false;
    const bool wasOnPanel = guideOnPanel_;

    if (guideOnPanel_) {
        const Rect r = within(arrowBox(guideDrawn_), strip());
        tft.setViewport(r.x, r.y, r.w, r.h, false);
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        drawGhost(tft);
        drawAllDots(tft);
        drawArrows(tft);
        drawStartRing(tft);
        tft.resetViewport();
        guideOnPanel_ = false;
    }
    if (guideShown_) {
        clipToStrip(tft);
        drawArrow(tft, guide_, Ui::warning());
        tft.resetViewport();
        guideDrawn_ = guide_;
        guideOnPanel_ = true;
    }
    return wasOnPanel || guideOnPanel_;
}

/* Half the stop's side: 13px across, the smallest the selector takes. */
constexpr int16_t STOP_HALF = 6;

bool LetterTracer::stopBox(Rect& out) const {
    if (complete_ || activeStroke_ >= strokeCount_ || nextPoint_ >= strokeLen_[activeStroke_]) {
        return false;
    }
    const Pt& p = pts_[strokeStart_[activeStroke_] + nextPoint_];
    /* Whole, and with room for the erase a pixel wider: beside the edge of
     * the strip it is moved in, and still has the dot in it. */
    const Rect in = strip();
    const int16_t x = constrain(static_cast<int16_t>(p.x - STOP_HALF), static_cast<int16_t>(in.x + 1),
                                static_cast<int16_t>(in.x + in.w - 2 * STOP_HALF - 2));
    out = Rect{x, static_cast<int16_t>(p.y - STOP_HALF),
               static_cast<int16_t>(2 * STOP_HALF + 1), static_cast<int16_t>(2 * STOP_HALF + 1)};
    return true;
}

Rect LetterTracer::strip() const { return lay().strip(canvasW_, canvasH_); }

void LetterTracer::clipToStrip(Ui::Renderer& tft) const {
    const Rect s = strip();
    tft.setViewport(s.x, s.y, s.w, s.h, false);
}

/* Everything the canvas shows inside r, painted over the background. Each of
 * these is idempotent, so clipped to r they restore exactly what was there. */
void LetterTracer::repaintCanvasIn(Ui::Renderer& tft, const Rect& r) {
    tft.setViewport(r.x, r.y, r.w, r.h, false);
    drawGhost(tft);
    drawAllDots(tft);
    drawArrows(tft);
    drawStartRing(tft);
    if (guideOnPanel_) drawArrow(tft, guideDrawn_, Ui::warning());
    tft.resetViewport();
}

/* Move the stop to the dot being aimed at. The old one is taken away by a
 * fill a pixel wider than it, which is what tells the selector it has gone
 * (a fill inside a control is the control repainting itself). force: the
 * guide's erase may have been over the stop, so paint it again regardless. */
void LetterTracer::placeStop(Ui::Renderer& tft, bool force) {
    Rect want{};
    const bool has = stopBox(want);
    const bool same = has && stopOnPanel_ && want.x == stopDrawn_.x && want.y == stopDrawn_.y;
    if (stopOnPanel_ && (!same || force)) {
        const Rect wide{static_cast<int16_t>(stopDrawn_.x - 1), static_cast<int16_t>(stopDrawn_.y - 1),
                        static_cast<int16_t>(stopDrawn_.w + 2), static_cast<int16_t>(stopDrawn_.h + 2)};
        tft.setViewport(wide.x, wide.y, wide.w, wide.h, false);
        tft.fillRect(wide.x, wide.y, wide.w, wide.h, Ui::bg());
        tft.resetViewport();
        repaintCanvasIn(tft, wide);
        stopOnPanel_ = false;
    }
    if (has && !stopOnPanel_) {
        tft.setViewport(want.x, want.y, want.w, want.h, false);
        tft.fillRect(want.x, want.y, want.w, want.h, Ui::bg());
        tft.drawRect(want.x, want.y, want.w, want.h, Ui::bg());
        tft.resetViewport();
        repaintCanvasIn(tft, want);
        stopDrawn_ = want;
        stopOnPanel_ = true;
    }
    /* The d-pad starts on the dot being aimed at, and follows it as it is
     * traced, not on the first letter tab, which starts the set again from
     * its first letter and loses the place kept for the player (issue 176). */
    if (has) Ui::setNextStop(tft, want);
}

/* "Start here": a ring on the first dot of the stroke being traced.
 *
 * A ring rather than the filled, numbered badge that used to sit there. The
 * number moved to the arrow beside the stroke, where the workbook puts it, and
 * a filled disc covered the very dot the young player is meant to put a finger on. */
void LetterTracer::drawStartRing(Ui::Renderer& tft) {
    if (complete_ || activeStroke_ >= strokeCount_) return;
    const Pt& p = pts_[strokeStart_[activeStroke_]];
    tft.drawCircle(p.x, p.y, START_RING_R, Ui::warning());
    tft.drawCircle(p.x, p.y, START_RING_R - 1, Ui::warning());
}

/* A tab's letters, as strokes: finer than a canvas pixel where the platform
 * can, and as plain lines where the canvas is the panel. */
void LetterTracer::drawTabPicture(Ui::Renderer& tft, const Rect& r, const Glyph& g,
                                  uint16_t ink) const {
    const float cx = r.x + r.w * 0.5f;
    const float cy = r.y + r.h * 0.5f;
    for (uint8_t s = 0; s < g.strokeCount; ++s) {
        const int16_t* p = g.strokes[s].pts;
        const uint8_t n = g.strokes[s].count;
        for (uint8_t i = 0; i + 1 < n; ++i, p += 2) {
            const float piece[5] = {cx + p[0] * 0.1f, cy + p[1] * 0.1f,
                                    cx + p[2] * 0.1f, cy + p[3] * 0.1f, 0.65f};
            if (tft.drawCapsulesArt(piece, 1, ink)) continue;
            tft.drawLine(lroundf(piece[0]), lroundf(piece[1]), lroundf(piece[2]), lroundf(piece[3]), ink);
        }
    }
}

void LetterTracer::drawModeTabs(Ui::Renderer& tft) {
    const uint16_t activeBg = Ui::warning();
    const uint16_t activeTxt = Ui::inkFor(activeBg);
    const uint16_t inactiveBg = Ui::panel();
    const uint16_t inactiveTxt = Ui::text();

    auto tab = [&](Rect r, const char* label, bool active) {
        tft.fillRoundRect(r.x, r.y, r.w, r.h, 4, active ? activeBg : inactiveBg);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
        tft.setTextColor(active ? activeTxt : inactiveTxt,
                         active ? activeBg : inactiveBg);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(label, r.x + r.w / 2, r.y + r.h / 2, 1);
    };

    const Layout l = lay();
    for (uint8_t i = 0; i < setCount_; ++i) {
        /* "Words" is translated; "ABC", "abc" and "123" are what is traced
         * and have no translation, so tr() gives them back as they are. */
        const bool active = i == setIndex_;
        const Glyph* picture = sets_[i].tab;
        tab(setTabRect(l, i), picture != nullptr ? "" : tr(sets_[i].label), active);
        if (picture != nullptr) {
            drawTabPicture(tft, setTabRect(l, i), *picture, active ? activeTxt : inactiveTxt);
        }
    }
    tab(l.retry, tr("Again"), false);
    tab(l.next, tr("Next"), false);
    tab(l.prev, tr("Prev"), false);
    if (swapsColumns()) {
        tab(HANDS_BUTTON, "", false);
        drawHands(tft, HANDS_BUTTON.x + 18, HANDS_BUTTON.y + 12, Ui::text());
    }
}

/* What to write, in ordinary type, above the canvas. */
void LetterTracer::drawCaption(Ui::Renderer& tft) {
    char buf[CAPTION_MAX];
    const Layout l = lay();
    tft.fillRect(l.captionX, l.captionY, l.captionW, l.captionH, Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    const char* words = caption(buf, sizeof(buf));
    const int16_t x = static_cast<int16_t>(l.captionX + l.captionW / 2);
    const int16_t y = static_cast<int16_t>(l.captionY + l.captionH / 2);
    if (tft.textWidth(words, Ui::Type::Text) <= l.captionW) {
        tft.drawString(words, x, y, Ui::Type::Text);
        return;
    }
    /* "ka + aa = kaa" beside the copy of a console held upright in two hands
     * has 52 pixels: two small lines, and never a line cut at both ends. */
    char lines[2][Ui::WRAP_LINE_MAX];
    const uint8_t need = Ui::wrapLines(tft, words, l.captionW, Ui::Type::Caption, lines, 2);
    if (need > 2 && set().meanings != nullptr) {
        /* "patang: cerf-volant" does not go in there. How the word is read is
         * the half that is about the letters, so it is the half that stays. */
        words = Lang::tr(set().names[glyphIndex_ - setFirstIndex()]);
    }
    if (need != 2) {
        tft.drawString(words, x, y, Ui::Type::Caption);
        return;
    }
    tft.drawString(lines[0], x, static_cast<int16_t>(y - 5), Ui::Type::Caption);
    tft.drawString(lines[1], x, static_cast<int16_t>(y + 5), Ui::Type::Caption);
}

/* The finished shape, faintly, under everything else.
 *
 * This is the answer to "what am I aiming at?" -- a young player can see the whole
 * letter or word before starting and check their own line against it as they
 * go, which is what a handwriting workbook's grey letter does. It costs no
 * screen space. The copy beside the canvas (LetterTracerCopy.cpp) answers
 * another question, where to go now, for the part a hand covers.
 *
 * Drawn from the RAW glyph polyline rather than from the resampled waypoints,
 * because the waypoints are 12 to 20 pixels apart and a polyline through them
 * visibly corners on the tight curves -- which is exactly where a young player needs
 * the target to be accurate. */
void LetterTracer::drawGhost(Ui::Renderer& tft) {
    if (glyphs_ == nullptr) return;
    /* A letter that stands there already is a pen's width, where the ghost is
     * a hairline: it is not to be written. It stays from memory too. */
    if (const Glyph* p = paleGlyph()) {
        for (uint8_t st = 0; st < p->strokeCount; ++st) {
            const Stroke& s = p->strokes[st];
            if (s.count == 1) tft.fillCircle(scaleX(s.pts[0]), scaleY(s.pts[1]), LONE_DOT_R, Ui::outline());
            for (uint8_t i = 0; i + 1 < s.count; ++i) {
                tft.drawWideLine(scaleX(s.pts[i * 2]), scaleY(s.pts[i * 2 + 1]), scaleX(s.pts[i * 2 + 2]),
                                 scaleY(s.pts[i * 2 + 3]), false, Ui::outline());
            }
        }
    }
    if (aids_ >= 2) return;   // from memory: no ghost
    const Glyph& g = glyph();
    for (uint8_t st = 0; st < g.strokeCount && st < MAX_STROKES; ++st) {
        const Stroke& s = g.strokes[st];
        for (uint8_t i = 0; i + 1 < s.count; ++i) {
            tft.drawLine(scaleX(s.pts[i * 2]), scaleY(s.pts[i * 2 + 1]),
                         scaleX(s.pts[(i + 1) * 2]), scaleY(s.pts[(i + 1) * 2 + 1]),
                         Ui::outline());
        }
    }
}

void LetterTracer::drawTracedSegment(Ui::Renderer& tft, uint8_t from, uint8_t to) {
    /* Two pixels wide, as one band: on a stretched canvas two lines a pixel
     * apart came apart with a gap down the middle. Each piece's band ends on
     * the whole cell of its dot, so it meets the piece before it. */
    tft.drawWideLine(pts_[from].x, pts_[from].y, pts_[to].x, pts_[to].y, false, Ui::success());
}

/* Every dot of every stroke. On a full repaint, and when a stroke finishes --
 * see render(). Idempotent, which is what makes the second use safe. */
void LetterTracer::drawAllDots(Ui::Renderer& tft) {
    for (uint8_t st = 0; st < strokeCount_; ++st) {
        const uint8_t start = strokeStart_[st];
        const uint8_t len = strokeLen_[st];
        const bool done = st < activeStroke_;
        const bool active = st == activeStroke_;
        const uint8_t inked = active ? min(nextPoint_, (uint8_t)len)
                                     : (done ? len : 0);

        for (uint8_t i = 0; i + 1 < inked && start + i + 1 < MAX_POINTS; ++i) {
            drawTracedSegment(tft, static_cast<uint8_t>(start + i),
                              static_cast<uint8_t>(start + i + 1));
        }
        /* A stroke that is one dot is part of the letter, not a step on the
         * way, and is drawn as large as a pen makes it. */
        const int16_t dotR = len == 1 ? max<int16_t>(dotRadius(), LONE_DOT_R) : dotRadius();
        for (uint8_t i = 0; i < len && start + i < MAX_POINTS; ++i) {
            const uint8_t idx = static_cast<uint8_t>(start + i);
            if (i < inked) {
                tft.fillCircle(pts_[idx].x, pts_[idx].y, dotR, Ui::success());
            } else if (active && i == inked) {
                tft.fillCircle(pts_[idx].x, pts_[idx].y, NEXT_R,
                               pulseState_ ? Ui::text() : Ui::warning());
            } else if (aids_ < 2) {
                /* From memory, a dot not yet reached is not drawn: the
                 * player writes towards the one next dot. Nothing drawn,
                 * so nothing has to be erased. */
                tft.fillCircle(pts_[idx].x, pts_[idx].y, dotR, Ui::muted());
            }
        }
    }
}

void LetterTracer::drawProgress(Ui::Renderer& tft) {
    uint16_t totalPoints = 0;
    uint16_t claimedPoints = 0;

    for (uint8_t s = 0; s < strokeCount_; ++s) {
        totalPoints = static_cast<uint16_t>(totalPoints + strokeLen_[s]);
        if (s < activeStroke_) {
            claimedPoints = static_cast<uint16_t>(claimedPoints + strokeLen_[s]);
        } else if (s == activeStroke_) {
            claimedPoints = static_cast<uint16_t>(claimedPoints + nextPoint_);
        }
    }

    const uint8_t pct = totalPoints > 0
        ? static_cast<uint8_t>((uint32_t)claimedPoints * 100 / totalPoints)
        : 0;
    const Layout l = lay();
    const int16_t barW = l.barW;
    const int16_t barX = static_cast<int16_t>(l.drawX + (l.drawW - barW) / 2);

    tft.fillRoundRect(barX, l.barY, barW, BAR_H, 4, Ui::panel());
    tft.drawRoundRect(barX, l.barY, barW, BAR_H, 4, Ui::outline());

    const int16_t fillW = static_cast<int16_t>((int32_t)barW * pct / 100);
    if (fillW > 0) {
        tft.fillRoundRect(barX, l.barY, fillW, BAR_H, 4, Ui::success());
    }
}

void LetterTracer::drawCompleteStatus(Ui::Renderer& tft) {
    /* Under the letter, over the progress bar, which is full by now: over the
     * bottom of the canvas it hid the line just written. Painted only on the
     * repaint completion triggers, and wiped by the next one. */
    char note[TracingCourse::NOTE_MAX];
    const char* words = tr("Great job");
    if (note_ != nullptr) {
        TracingCourse::note(*note_, note, sizeof(note), Lang::tr);
        words = note;
    }
    const Layout l = lay();
    /* A stage's name in another language may be wider than the canvas. */
    const uint8_t type = tft.textWidth(words, Ui::Type::Text) + 16 > l.drawW ? Ui::Type::Caption : Ui::Type::Text;
    const int16_t wide = static_cast<int16_t>(tft.textWidth(words, type) + 16);
    const int16_t w = wide > l.badgeMinW ? (wide > l.drawW ? l.drawW : wide) : l.badgeMinW;
    const int16_t h = 21;
    const int16_t x = static_cast<int16_t>(l.drawX + (l.drawW - w) / 2);
    const int16_t y = static_cast<int16_t>(l.drawY + l.drawH + 5);
    tft.fillRoundRect(x, y, w, h, 6, Ui::success());
    tft.drawRoundRect(x, y, w, h, 6, Ui::outline());
    /* Black is right on a bright green and wrong on Pocket's dark one, so the
     * ink comes from the fill rather than from an assumption about it. */
    tft.setTextColor(Ui::onFill(Ui::success()), Ui::success());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(words, static_cast<int16_t>(x + w / 2),
                   static_cast<int16_t>(y + h / 2), type);
    /* With keys: on to the next letter, not to whichever button is nearest to
     * the last dot, which was a tab that starts another alphabet. */
    Ui::setNextStop(tft, l.next);
}

/* WHY THIS IS NOT ONE FULL REPAINT PER FRAME.
 *
 * It used to be: every dirty frame wiped the whole canvas and redrew the
 * ghost, every dot and the stroke badge. Claiming one dot changed about forty pixels
 * and cost a 200x162 wipe plus a hundred and fifty circles, and the pulse made
 * that happen twice a second whether or not anybody was tracing. On a panel
 * where a full-screen repaint is 30ms of visible blanking that is both a waste
 * and a flicker.
 *
 * What actually changes between frames is small and additive: a dot goes from
 * grey to green, a short line appears behind it, and the next dot changes
 * colour. None of that needs anything erased -- which is the whole reason the
 * pulse changes colour instead of size. So a partial frame overdraws the few
 * dots that moved and the progress bar, and touches nothing else.
 *
 * A full repaint is kept for the cases where the picture genuinely changes:
 * a new glyph, a new alphabet, and completion. Those are events, not frames.
 *
 * A stroke finishing is NOT one of them any more, though it used to be. It
 * moves the start ring and recolours two strokes' arrows, and a printed word
 * has up to eight strokes -- eight screen clears to trace "kit" would be the
 * flashing the rendering rule in CLAUDE.md describes. So the old ring is
 * painted out in the background colour and the ghost and dots are painted
 * back over it, both idempotent, then the arrows recolour in place.
 */
void LetterTracer::render(AppContext& host, const char* title, bool fullRender) {
    Ui::Renderer& tft = host.display();
    if (glyphs_ == nullptr) return;
    /* Turned since the last frame: the glyph is laid out again, and nothing
     * on the panel is where it was, so this frame is a whole one. */
    if (fitCanvas(tft.width(), tft.height())) fullRender = true;
    if (asking()) {
        if (!fullRender) return;
        Ui::clear(tft);
        host.drawTopBar(title);
        drawQuestion(tft);
        return;
    }

    if (fullRender) {
        const Layout l = lay();
        Ui::clear(tft);
        host.drawTopBar(title);
        if (!copiesUp_) drawModeTabs(tft);
        columnsStale_ = false;
        ballOnPanel_ = false;   // the clear took it
        drawCaption(tft);
        tft.fillRect(l.drawX, l.drawY, l.drawW, l.drawH, Ui::bg());
        clipToStrip(tft);
        drawGhost(tft);
        drawAllDots(tft);
        drawArrows(tft);
        drawStartRing(tft);
        tft.resetViewport();
        guideOnPanel_ = false;
        moveGuide(tft);
        stopOnPanel_ = false;   // the clear took it
        placeStop(tft, false);
        drawProgress(tft);
        if (complete_) drawCompleteStatus(tft);
        drawCopies(tft, true);
        paintedStroke_ = activeStroke_;
        paintedPoint_ = nextPoint_;
        tft.setTextDatum(TL_DATUM);
        return;
    }

    if (columnsStale_) {
        columnsStale_ = false;
        for (const Rect& c : {COPY_LEFT, COPY_RIGHT}) {
            const Rect r = around(c);
            tft.fillRect(r.x, r.y, r.w, r.h, Ui::bg());
        }
        if (copiesUp_) drawCopies(tft, true);
        else drawModeTabs(tft);
    }
    if (showing_ || ballOnPanel_) moveBall(tft);

    clipToStrip(tft);
    if (paintedStroke_ != activeStroke_) {
        if (paintedStroke_ < strokeCount_) {
            const Pt& old = pts_[strokeStart_[paintedStroke_]];
            tft.drawCircle(old.x, old.y, START_RING_R, Ui::bg());
            tft.drawCircle(old.x, old.y, START_RING_R - 1, Ui::bg());
        }
        drawGhost(tft);
        drawAllDots(tft);
        drawArrows(tft);
        drawStartRing(tft);
        paintedStroke_ = activeStroke_;
        paintedPoint_ = nextPoint_;
    }

    if (activeStroke_ < strokeCount_) {
        const uint8_t start = strokeStart_[activeStroke_];
        const uint8_t len = strokeLen_[activeStroke_];

        /* Dots claimed since the last paint, and the line into each. */
        for (uint8_t i = paintedPoint_; i < nextPoint_ && i < len; ++i) {
            const uint8_t idx = static_cast<uint8_t>(start + i);
            if (i > 0) {
                drawTracedSegment(tft, static_cast<uint8_t>(idx - 1), idx);
            }
            tft.fillCircle(pts_[idx].x, pts_[idx].y, dotRadius(), Ui::success());
        }
        /* The next dot, in whichever half of the pulse we are in. Same radius
         * every time, so this is an overdraw and never an erase. */
        if (nextPoint_ < len) {
            const uint8_t idx = static_cast<uint8_t>(start + nextPoint_);
            tft.fillCircle(pts_[idx].x, pts_[idx].y, NEXT_R,
                           pulseState_ ? Ui::text() : Ui::warning());
        }
        paintedPoint_ = nextPoint_;
    }

    tft.resetViewport();
    const bool guideMoved = moveGuide(tft);
    placeStop(tft, guideMoved);
    if (!complete_) drawProgress(tft);   // the badge is over it
    drawCopies(tft, false);
    tft.setTextDatum(TL_DATUM);
}

#if GUME_HAS_NAV_KEYS
/* The stop is the background with the letter painted over it, so the ring
 * comes off by painting both back. */
bool LetterTracer::repaintUnderRing(Ui::Renderer& tft, const Rect& box) {
    if (!stopOnPanel_ || box.x != stopDrawn_.x || box.y != stopDrawn_.y) return false;
    tft.setViewport(box.x, box.y, box.w, box.h, false);
    tft.fillRect(box.x, box.y, box.w, box.h, Ui::bg());
    tft.drawRect(box.x, box.y, box.w, box.h, Ui::bg());
    tft.resetViewport();
    repaintCanvasIn(tft, box);
    return true;
}
#endif
