// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "BodySystemsGame.h"

#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

namespace BC = BodySystemsCourse;
namespace BL = BodySystemsLayout;

namespace {
Rect rect(const BL::Box& b) { return Rect{b.x, b.y, b.w, b.h}; }
void wipe(Ui::Renderer& tft, const BL::Box& b) { tft.fillRect(b.x, b.y, b.w, b.h, Ui::bg()); }

void cross(Ui::Renderer& tft, int16_t cx, int16_t cy, uint16_t c) {
    for (int16_t i = 0; i < 2; ++i) {
        tft.drawLine(cx - 3 + i, cy - 3, cx + 2 + i, cy + 2, c);
        tft.drawLine(cx - 3 + i, cy + 2, cx + 2 + i, cy - 3, c);
    }
}

/* Words from a box's top, in Text, or in Caption where a language needs more
 * lines than there are; centred up and down when `middle`. */
void paragraph(Ui::Renderer& tft, const char* text, const BL::Box& b, uint16_t ink, bool middle) {
    constexpr uint8_t MOST = 9;
    char lines[MOST][Ui::WRAP_LINE_MAX];
    uint8_t font = Ui::Type::Text;
    int16_t step = max<int16_t>(BL::LINE, Lang::lineHeight(font));
    uint8_t room = static_cast<uint8_t>(b.h / step);
    uint8_t n = Ui::wrapLines(tft, text, b.w, font, lines, min(room, MOST));
    if (n > room) {
        font = Ui::Type::Caption;
        step = max<int16_t>(10, Lang::lineHeight(font));
        room = static_cast<uint8_t>(b.h / step);
        n = Ui::wrapLines(tft, text, b.w, font, lines, min(room, MOST));
    }
    n = min(n, min(room, MOST));
    int16_t y = static_cast<int16_t>(b.y + (middle ? (b.h - n * step) / 2 : 0));
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(ink, Ui::bg());
    for (uint8_t i = 0; i < n; ++i, y = static_cast<int16_t>(y + step)) tft.drawString(lines[i], b.x, y, font);
}
}  // namespace

void BodySystemsGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    L_ = tft.width() < tft.height() ? &BL::PORTRAIT : &BL::LANDSCAPE;
    Ui::clear(tft);
    host.drawTopBar(title());
    askAgain();
    drawnHeader_ = false;
}

void BodySystemsGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    if (phase_ == Phase::Open) {
        if (!drawnWords_) drawOpening(tft);
        drawnWords_ = true;
    } else {
        if (!drawnHeader_) drawHeader(tft);
        char streak[32];
        snprintf(streak, sizeof(streak), tr("Streak %u"), static_cast<unsigned>(streak_));
        goal_.beside(tft, ladder_, climbed_, L_->head.x, ladder_.level(),
                     static_cast<int16_t>(L_->head.x + L_->head.w), streak, L_->head.y);
    }
    if (!drawnFigure_) {
        paintBody(tft, L_->body);
        drawnBeat_ = beat_;
        drawnFigure_ = true;
        if (lamp_ != BC::NO_SYSTEM) drawLamp(tft);
        if (onBody() && phase_ != Phase::Open) {
            for (uint8_t& d : drawnState_) d = UNDRAWN;     // the letters stand on it
        }
    } else if (drawnBeat_ != beat_) {
        paintTravellers(tft);
    }
    if (phase_ == Phase::Open) return;
    const bool asked = !drawnWords_ && phase_ == Phase::Ask;
    if (!drawnWords_) {
        drawWords(tft);
        drawnWords_ = true;
    }
    if (!onBody()) {
        for (uint8_t i = 0; i < 4; ++i) {
            if (drawnState_[i] != state_[i]) drawAnswer(tft, i);
        }
    } else {
        for (uint8_t i = 0; i < 4; ++i) {
            if (drawnState_[i] != state_[i]) drawPin(tft, i);
        }
    }
    for (uint8_t i = 0; i < 4 && asked; ++i) {
        if (onBody() ? pin_[i].letter == 'A' : i == 0) Ui::setNextStop(tft, answerRect(i));
    }
    if (!drawnFoot_) {
        drawFoot(tft);
        drawnFoot_ = true;
    }
}

#if GUME_HAS_NAV_KEYS
/* The mark of a tap stands on an answer's edge, where the ring was. */
bool BodySystemsGame::repaintUnderRing(AppContext& host, const Rect& box) {
    for (uint8_t i = 0; i < 4 && phase_ != Phase::Open; ++i) {
        const Rect r = answerRect(i);
        if (box.x != r.x || box.y != r.y || box.w != r.w || box.h != r.h) continue;
        onBody() ? drawPin(host.display(), i) : drawAnswer(host.display(), i);
        return true;
    }
    return false;
}
#endif

void BodySystemsGame::drawOpening(Ui::Renderer& tft) {
    char level[24];
    snprintf(level, sizeof(level), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.drawString(level, L_->name.x, L_->name.y, Ui::Type::Text);
    const char* name = tr(BC::levelName(ladder_.level()));
    BL::Box intro = L_->intro;
    tft.setTextColor(Ui::text(), Ui::bg());
    const int16_t top = static_cast<int16_t>(L_->name.y + 20);
    char lines[2][Ui::WRAP_LINE_MAX];
    if (tft.textWidth(name, Ui::Type::Display) <= L_->name.w) {
        tft.drawString(name, L_->name.x, top, Ui::Type::Display);
    } else if (L_ == &BL::LANDSCAPE && lamp_ == BC::NO_SYSTEM &&
               Ui::wrapLines(tft, name, L_->name.w, Ui::Type::Display, lines, 2) == 2) {
        /* Two lines, and what is said under them starts a line lower. */
        constexpr int16_t STEP = 27;
        tft.drawString(lines[0], L_->name.x, top, Ui::Type::Display);
        tft.drawString(lines[1], L_->name.x, static_cast<int16_t>(top + STEP), Ui::Type::Display);
        intro.y = static_cast<int16_t>(intro.y + STEP);
        intro.h = static_cast<int16_t>(intro.h - STEP);
    } else {
        tft.drawString(name, L_->name.x, top, Ui::Type::Text);
    }
    if (lamp_ != BC::NO_SYSTEM) intro.h = min<int16_t>(intro.h, static_cast<int16_t>(L_->lamp.y - intro.y));
    paragraph(tft, tr(BC::LEVELS[ladder_.level() - 1].intro), intro, Ui::text(), false);
    const Rect start = rect(L_->start);
    Ui::drawButton(tft, start, tr("Start"), Ui::accent(), Ui::outline(), Ui::onFill(Ui::accent()), false,
                   Ui::Type::Text);
    Ui::setNextStop(tft, start);
}

void BodySystemsGame::drawHeader(Ui::Renderer& tft) {
    wipe(tft, L_->head);
    char line[32];
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    snprintf(line, sizeof(line), tr("Level %u"), static_cast<unsigned>(ladder_.level()));
    tft.drawString(line, L_->head.x, L_->head.y, Ui::Type::Text);
    snprintf(line, sizeof(line), tr("Streak %u"), static_cast<unsigned>(streak_));
    tft.setTextDatum(TR_DATUM);
    tft.drawString(line, static_cast<int16_t>(L_->head.x + L_->head.w), L_->head.y, Ui::Type::Text);
    tft.setTextDatum(TL_DATUM);
    goal_.forget();
    drawnHeader_ = true;
}

/* The question, and in its place once it is answered what there is to know,
 * with a tick or a cross at its edge. On the body the way so far is under
 * it, where the answers are otherwise. */
void BodySystemsGame::drawWords(Ui::Renderer& tft) {
    wipe(tft, L_->ask);
    if (phase_ == Phase::Ask) {
        if (!onBody()) {
            BL::Box under = L_->answers();
            under.x = static_cast<int16_t>(L_->body.x + L_->body.w);
            under.w = static_cast<int16_t>(L_->w - under.x);
            wipe(tft, under);
        }
        char asked[160];
        if (q_.about) {
            snprintf(asked, sizeof(asked), tr(q_.text), tr(q_.about));
        } else {
            strlcpy(asked, tr(q_.text), sizeof(asked));
        }
        paragraph(tft, asked, L_->ask, Ui::text(), true);
    } else {
        const uint16_t c = Ui::seenOn(slipped_ ? Ui::error() : Ui::success(), Ui::bg());
        const int16_t my = static_cast<int16_t>(L_->ask.y + L_->ask.h / 2);
        tft.fillRect(L_->ask.x, L_->ask.y + 2, 3, L_->ask.h - 4, c);
        slipped_ ? cross(tft, L_->ask.x + 11, my, c) : Ui::drawTick(tft, L_->ask.x + 11, my, c);
        BL::Box b = L_->ask;
        b.x = static_cast<int16_t>(b.x + 21);
        b.w = static_cast<int16_t>(b.w - 21);
        paragraph(tft, tr(q_.fact), b, Ui::text(), true);
    }
    if (onBody()) drawWay(tft);
}

/* Where it has been, a line a step, and "?" for the one to find. */
void BodySystemsGame::drawWay(Ui::Renderer& tft) {
    BL::Box all = L_->answers();
    all.x = static_cast<int16_t>(L_->body.x + L_->body.w);
    all.w = static_cast<int16_t>(L_->w - all.x);
    wipe(tft, all);
    const BC::Journey& j = BC::JOURNEYS[q_.journey];
    for (uint8_t i = 0; i <= q_.reached + 1; ++i) {
        const bool ask = i == q_.reached + 1 && phase_ == Phase::Ask;
        const int16_t y = static_cast<int16_t>(L_->row.y + 2 + i * L_->wayStep());
        const uint16_t c = ask ? Ui::accent() : Ui::success();
        tft.fillCircle(L_->row.x + 8, y + 8, 7, c);
        char n[4];
        snprintf(n, sizeof(n), "%u", static_cast<unsigned>(i + 1));
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(Ui::onFill(c), c);
        tft.drawString(n, L_->row.x + 8, y + 8, Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(Ui::text(), Ui::bg());
        const char* name = ask ? "?" : tr(j.steps[i].name);
        if (tft.textWidth(name, Ui::Type::Text) <= L_->wayWidth()) {
            tft.drawString(name, L_->row.x + 20, y, Ui::Type::Text);
            continue;
        }
        char lines[2][Ui::WRAP_LINE_MAX];
        const uint8_t most = L_->wayStep() > BL::LINE ? 2 : 1;
        const uint8_t rows = min(Ui::wrapLines(tft, name, L_->wayWidth(), Ui::Type::Caption, lines, most), most);
        const int16_t step = max<int16_t>(9, Lang::lineHeight(Ui::Type::Caption));
        for (uint8_t k = 0; k < rows; ++k) {
            tft.drawString(lines[k], L_->row.x + 20, static_cast<int16_t>(y + 8 - rows * step / 2 + k * step),
                           Ui::Type::Caption);
        }
    }
}

/* An answer, and at its left edge the mark of a tap: the number it was in an
 * order, a tick, or a cross. */
void BodySystemsGame::drawAnswer(Ui::Renderer& tft, uint8_t i) {
    const uint8_t s = state_[i];
    const uint16_t fill = s == PLAIN ? Ui::accent() : s == BAD ? Ui::error() : Ui::success();
    const Rect r = answerRect(i);
    /* A mark has room of its own at the left, inside the selector's ring, and
     * the words keep to the rest. */
    const int16_t from = s == PLAIN ? 0 : BL::MARK_ROOM;
    Ui::drawButton(tft, r, "", fill, Ui::outline(), Ui::onFill(fill));
    Ui::drawButtonLabel(tft, Rect{static_cast<int16_t>(r.x + from), r.y, static_cast<int16_t>(r.w - from), r.h},
                        tr(q_.option[i]), fill, Ui::onFill(fill));
    if (s != PLAIN) {
        const int16_t cx = static_cast<int16_t>(r.x + BL::MARK_X);
        const int16_t cy = static_cast<int16_t>(r.y + r.h / 2);
        tft.fillCircle(cx, cy, 7, Ui::text());
        if (s == BAD) {
            cross(tft, cx, cy, Ui::bg());
        } else if (q_.kind == BC::Kind::Order) {
            const char n[2] = {static_cast<char>('0' + s), '\0'};
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(Ui::bg(), Ui::text());
            tft.drawString(n, cx, cy, Ui::Type::Text);
            tft.setTextDatum(TL_DATUM);
        } else {
            Ui::drawTick(tft, cx, cy, Ui::bg());
        }
    }
    drawnState_[i] = s;
}

const char* BodySystemsGame::hint(Ui::Renderer& tft, char* out, size_t size) const {
    if (said_ >= 0) {
        if (onBody()) return tr(q_.option[said_]);
        return q_.kind == BC::Kind::Order ? tr("Not yet") : tr("Not that one");
    }
    if (q_.kind == BC::Kind::Order) return tr("Tap them in order");
    if (onBody()) return tr("Tap where it goes next");
    if (q_.need > 1) {
        snprintf(out, size, tr("%u more to find"), static_cast<unsigned>(q_.need - found_));
        return out;
    }
    return LevelGoal::words(tft, ladder_, L_->foot.w, out, size) ? out : tr("Tap the answer");
}

void BodySystemsGame::drawFoot(Ui::Renderer& tft) {
    BL::Box all = L_->foot;
    all.h = static_cast<int16_t>(L_->h - all.y);
    all.w = static_cast<int16_t>(L_->w - all.x);
    wipe(tft, all);
    const Rect r = rect(L_->foot);
    if (phase_ == Phase::Done) {
        Ui::drawButton(tft, r, tr("Next"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
        Ui::setNextStop(tft, r);
        return;
    }
    char buf[64];
    const char* words = hint(tft, buf, sizeof(buf));
    const uint8_t font = tft.textWidth(words, Ui::Type::Text) <= r.w - 16 ? Ui::Type::Text : Ui::Type::Caption;
    const uint16_t ink = said_ >= 0 ? Ui::readOn(Ui::error(), Ui::bg()) : Ui::muted();
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2), cy = static_cast<int16_t>(r.y + r.h / 2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ink, Ui::bg());
    tft.drawString(words, cx, cy, font);
    if (said_ >= 0) cross(tft, static_cast<int16_t>(cx - tft.textWidth(words, font) / 2 - 9), cy, ink);
    tft.setTextDatum(TL_DATUM);
}

void BodySystemsGame::drawPin(Ui::Renderer& tft, uint8_t i) {
    const uint8_t s = state_[i];
    const uint16_t fill = s == PLAIN ? Ui::accent() : s == BAD ? Ui::error() : Ui::success();
    const uint16_t ink = Ui::onFill(fill);
    const Rect r = answerRect(i);
    const int16_t radius = min<int16_t>(Ui::cornerRadius(), 6);
    tft.fillRoundRect(r.x, r.y, r.w, r.h, radius, fill);
    tft.drawRoundRect(r.x, r.y, r.w, r.h, radius, Ui::outline());
    const int16_t cx = static_cast<int16_t>(r.x + r.w / 2), cy = static_cast<int16_t>(r.y + r.h / 2);
    if (s == PLAIN) {
        const char t[2] = {pin_[i].letter, '\0'};
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(ink, fill);
        tft.drawString(t, cx, cy, Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
    } else if (s == BAD) {
        cross(tft, cx, cy, ink);
    } else {
        Ui::drawTick(tft, cx, cy, ink);
    }
    drawnState_[i] = s;
}
