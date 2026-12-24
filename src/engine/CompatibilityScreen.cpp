// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CompatibilityScreen.h"

#include "BoardConfig.h"
#include "engine/AppRegistry.h"
#include "engine/Compatibility.h"
#include "engine/GameNeeds.h"
#include "hal/PlayAbilities.h"
#include "ui/Lang.h"

using Lang::tr;

namespace {
/* Laid out against the surface it is given, top down under the top bar: that
 * the game cannot be played here, by its name; a table of what it needs, each
 * with this console's answer; the consoles that do play it, a line each under
 * their heading; and OK. The table has a heading over each column, because a
 * Yes or a No by itself does not say what it answers (the owner, 2026-12-24).
 * Compatibility::layout() shares the height out. A game this image was built
 * without has no table: that it is not here, that there was no room, and
 * where it is. */
constexpr int16_t MARGIN = 14;
constexpr int16_t TOP = TOP_BAR_HEIGHT + 4;
constexpr uint8_t MAX_HEADLINE = 2;     // a long title takes a second line
constexpr uint8_t MAX_PLATFORMS = 2;
constexpr int16_t MARK_W = 9;           // the tick or the cross
constexpr int16_t MARK_GAP = 5;
constexpr int16_t COLUMN_GAP = 8;
constexpr int16_t BUTTON_W = 120;
constexpr int16_t BUTTON_H = 36;
constexpr int16_t BOTTOM = 8;
constexpr int16_t LEFT_OUT_GAP = 14;    // most between the parts for a game left out

/* A stroke three pixels wide, as two triangles rather than lines side by
 * side: a canvas stretched by a fraction leaves gaps between lines. */
void stroke(Ui::Renderer& tft, int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t colour) {
    tft.fillTriangle(x0 - 1, y0, x0 + 1, y0, x1 - 1, y1, colour);
    tft.fillTriangle(x0 + 1, y0, x1 - 1, y1, x1 + 1, y1, colour);
}

/* The answer's mark, MARK_W square with its left edge at x: a tick for what
 * is here, a cross for what is not, so the answer is never a colour alone. */
void drawMark(Ui::Renderer& tft, int16_t x, int16_t midY, bool given, uint16_t colour) {
    const int16_t l = static_cast<int16_t>(x + 1), r = static_cast<int16_t>(x + MARK_W - 2);
    const int16_t t = static_cast<int16_t>(midY - 4), b = static_cast<int16_t>(midY + 4);
    if (given) {
        const int16_t foot = static_cast<int16_t>(x + 3);
        stroke(tft, l, midY, foot, static_cast<int16_t>(b - 1), colour);
        stroke(tft, foot, static_cast<int16_t>(b - 1), r, t, colour);
    } else {
        stroke(tft, l, t, r, b, colour);
        stroke(tft, r, t, l, b, colour);
    }
}

Rect buttonRect(int16_t w, int16_t h) {
    return Rect{static_cast<int16_t>((w - BUTTON_W) / 2),
                static_cast<int16_t>(h - BOTTOM - Ui::BUTTON_SHADOW_DY - BUTTON_H), BUTTON_W,
                BUTTON_H};
}
}   // namespace

const char* CompatibilityScreen::title() const {
    return app_ != nullptr ? app_->title() : "";
}

void CompatibilityScreen::begin(GameHost& host) {
    (void)host;
    done_ = false;
    markFullDirty();
}

void CompatibilityScreen::update(GameHost& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }
    Ui::Renderer& tft = host.display();
    if (buttonRect(tft.width(), tft.height()).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        done_ = true;
    }
}

void CompatibilityScreen::renderStatic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    Ui::clear(tft);
    host.drawTopBar(title());

    const Rect button = buttonRect(w, h);
    const uint16_t fill = Ui::accent();
    Ui::drawButton(tft, button, tr("OK"), fill, Ui::outline(), Ui::onFill(fill), false, Ui::Type::Text);
    if (app_ == nullptr) return;

    const int16_t lineH = Lang::lineHeight(Ui::Type::Text);
    const int16_t textW = static_cast<int16_t>(w - 2 * MARGIN);
    auto centred = [&](const char* text, int16_t y, uint16_t ink) {
        tft.setTextColor(ink, Ui::bg());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, static_cast<int16_t>(w / 2), static_cast<int16_t>(y + lineH / 2), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
    };

    /* Left out of this image for want of room: nothing is wrong with the game
     * or the console, so it does not read like a refusal. */
    const bool leftOut = !app_->built();
    char sentence[160];
    snprintf(sentence, sizeof(sentence),
             leftOut                ? tr("%s is not on this console.")
             : app_->playableHere() ? tr("You can play %s on this console.")
                                    : tr("%s cannot be played on this console."),
             tr(app_->title()));
    char headline[MAX_HEADLINE][Ui::WRAP_LINE_MAX];
    uint8_t headlines = Ui::wrapLines(tft, sentence, textW, Ui::Type::Text, headline, MAX_HEADLINE);
    if (headlines > MAX_HEADLINE) headlines = MAX_HEADLINE;

    /* A game no console can run as it stands -- a card game with a damaged
     * listing, or one made for a newer Braino -- or one left out of this
     * image has no needs to answer: it says why, and that is all, but for the
     * one left out, which other consoles have. */
    const char* const refusal = app_->refusal();

    /* Where it does play: every kind of console that gives all of it, a line
     * each. A game every kind plays has no list worth reading. */
    const uint8_t needs = app_->needs();
    if (leftOut) {
        uint8_t others = 0;
        while (others < MAX_PLATFORMS && Compatibility::elsewhereAt(needs, others) != nullptr) ++others;
        const int16_t lines = static_cast<int16_t>(headlines + 1 + (others > 0 ? 1 + others : 0));
        const int16_t spare = static_cast<int16_t>(button.y - 4 - TOP - lines * lineH);
        int16_t gap = static_cast<int16_t>(spare / 4);
        if (gap > LEFT_OUT_GAP) gap = LEFT_OUT_GAP;
        if (gap < 0) gap = 0;
        int16_t at = static_cast<int16_t>(TOP + (spare > 2 * gap ? (spare - 2 * gap) / 2 : 0));
        for (uint8_t i = 0; i < headlines; ++i) {
            centred(headline[i], at, Ui::text());
            at = static_cast<int16_t>(at + lineH);
        }
        at = static_cast<int16_t>(at + gap);
        centred(tr(refusal), at, Ui::muted());
        if (others == 0) return;
        at = static_cast<int16_t>(at + lineH + gap);
        centred(tr("You can play it on:"), at, Ui::muted());
        for (uint8_t i = 0; i < others; ++i) {
            at = static_cast<int16_t>(at + lineH);
            centred(tr(Compatibility::elsewhereAt(needs, i)->name), at, Ui::text());
        }
        return;
    }
    const uint8_t gives = PlayAbilities::provided();
    const bool everywhere = Compatibility::platformAt(needs, Compatibility::PLATFORM_COUNT - 1) != nullptr;
    uint8_t platforms = 0;
    while (platforms < MAX_PLATFORMS && Compatibility::platformAt(needs, platforms) != nullptr) ++platforms;
    if (everywhere) platforms = 1;

    const uint8_t count = Compatibility::needCount(needs);
    const int16_t room = static_cast<int16_t>(button.y - 4 - TOP);
    const Compatibility::Layout lay =
        Compatibility::layout(room, static_cast<uint8_t>(headlines + 1 + platforms), count, lineH);

    int16_t y = static_cast<int16_t>(TOP + lay.gap / 2);
    for (uint8_t i = 0; i < headlines; ++i) {
        centred(headline[i], y, Ui::text());
        y = static_cast<int16_t>(y + lineH);
    }
    if (refusal != nullptr) {
        centred(tr(refusal), static_cast<int16_t>(y + lay.gap), Ui::muted());
        return;
    }
    y = static_cast<int16_t>(y + lay.gap / 2);

    if (count > 0) {
        /* The answers' column ends at the margin, as its heading does; the
         * marks stand in a line, whichever word is the longer. */
        const char* const yes = tr("Yes");
        const char* const no = tr("No");
        const int16_t yesW = tft.textWidth(yes, Ui::Type::Text);
        const int16_t noW = tft.textWidth(no, Ui::Type::Text);
        const int16_t right = static_cast<int16_t>(w - MARGIN);
        const int16_t wordX = static_cast<int16_t>(right - (yesW > noW ? yesW : noW));
        const int16_t markX = static_cast<int16_t>(wordX - MARK_GAP - MARK_W);

        int16_t mid = static_cast<int16_t>(y + lay.rowH / 2);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(ML_DATUM);
        tft.drawString(tr("This game needs"), MARGIN, mid, Ui::Type::Text);
        tft.setTextDatum(MR_DATUM);
        tft.drawString(tr("This console has it"), right, mid, Ui::Type::Text);
        y = static_cast<int16_t>(y + lay.rowH);
        tft.fillRect(MARGIN, y - 2, textW, 2, Ui::outline());

        tft.setTextDatum(ML_DATUM);
        for (uint8_t i = 0; i < lay.rows; ++i) {
            const Compatibility::Need* need = Compatibility::needAt(needs, gives, i);
            const bool given = (gives & need->bit) != 0;
            const uint16_t ink = Ui::readOn(given ? Ui::success() : Ui::error(), Ui::bg());
            char label[64];
            Ui::fitInto(tft, tr(need->label), label, sizeof(label),
                        static_cast<int16_t>(markX - COLUMN_GAP - MARGIN), Ui::Type::Text);
            mid = static_cast<int16_t>(y + lay.rowH / 2);
            tft.setTextColor(Ui::text(), Ui::bg());
            tft.drawString(label, MARGIN, mid, Ui::Type::Text);
            drawMark(tft, markX, mid, given, ink);
            tft.setTextColor(ink, Ui::bg());
            tft.drawString(given ? yes : no, wordX, mid, Ui::Type::Text);
            y = static_cast<int16_t>(y + lay.rowH);
            tft.drawFastHLine(MARGIN, y - 1, textW, Ui::outline());
        }
        tft.setTextDatum(TL_DATUM);
    }

    y = static_cast<int16_t>(y + lay.gap);
    centred(tr("You can play it on:"), y, Ui::muted());
    for (uint8_t i = 0; i < platforms; ++i) {
        y = static_cast<int16_t>(y + lineH);
        centred(everywhere ? tr("Every kind of console") : tr(Compatibility::platformAt(needs, i)->name), y,
                Ui::text());
    }
}
