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
/* Laid out against the surface it is given, top down under the top bar: the
 * headline, a row for each thing the game needs with this console's answer
 * at the right-hand end, the consoles that do play it -- a line each, under
 * their heading -- and OK. A game needs two things at most today and two
 * kinds of console at most play what a third does not; there is room for
 * three needs and two kinds of console on the 320x240 canvas. */
constexpr int16_t MARGIN = 14;
constexpr int16_t HEADLINE_Y = TOP_BAR_HEIGHT + 6;
constexpr int16_t HEADLINE_H = 20;
constexpr int16_t ROWS_Y = HEADLINE_Y + HEADLINE_H + 6;
constexpr int16_t ROW_H = 20;
constexpr uint8_t MAX_ROWS = 3;
constexpr int16_t ANSWER_W = 64;
constexpr int16_t LINE_H = 16;          // font 2
constexpr uint8_t MAX_PLATFORMS = 2;
constexpr int16_t PLAYS_H = (1 + MAX_PLATFORMS) * LINE_H;
constexpr int16_t BUTTON_W = 120;
constexpr int16_t BUTTON_H = 36;
constexpr int16_t BOTTOM = 8;

static_assert(ROWS_Y + MAX_ROWS * ROW_H + 4 + PLAYS_H + 4 + BUTTON_H + Ui::BUTTON_SHADOW_DY + BOTTOM <=
                  GAME_CANVAS_HEIGHT,
              "the rows, the consoles and OK must fit the game canvas");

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

    const uint8_t needs = app_ != nullptr ? app_->needs() : 0;
    const uint8_t gives = PlayAbilities::provided();

    const Rect headline{0, HEADLINE_Y, w, HEADLINE_H};
    const bool plays = app_ != nullptr && app_->playableHere();
    Ui::drawLabel(tft, headline,
                  plays ? tr("This console plays this game") : tr("This console cannot play this game"),
                  Ui::text(), Ui::Type::Text, Align::Center);

    const Rect button = buttonRect(w, h);
    const uint16_t fill = Ui::accent();
    /* A game no console can run as it stands -- a card game with a damaged
     * listing, or one made for a newer Braino -- has no needs to answer and
     * nowhere to send the player: it says why, and that is all. */
    if (const char* why = app_ != nullptr ? app_->refusal() : nullptr) {
        Ui::drawLabel(tft, Rect{MARGIN, ROWS_Y, static_cast<int16_t>(w - 2 * MARGIN), ROW_H}, tr(why),
                      Ui::muted(), Ui::Type::Text, Align::Center);
        Ui::drawButton(tft, button, tr("OK"), fill, Ui::outline(), Ui::onFill(fill), false, Ui::Type::Text);
        return;
    }

    /* What the game needs, and this console's answer to each. The answer is
     * a word and a colour, never the colour alone. */
    const uint8_t rows = Compatibility::needCount(needs) < MAX_ROWS
                             ? Compatibility::needCount(needs)
                             : MAX_ROWS;
    for (uint8_t i = 0; i < rows; ++i) {
        const Compatibility::Need* need = Compatibility::needAt(needs, i);
        const int16_t y = static_cast<int16_t>(ROWS_Y + i * ROW_H);
        const bool given = (gives & need->bit) != 0;
        const Rect label{MARGIN, y, static_cast<int16_t>(w - 2 * MARGIN - ANSWER_W), ROW_H};
        Ui::drawLabel(tft, label, tr(need->label), Ui::text(), Ui::Type::Text, Align::Left);
        tft.setTextColor(Ui::readOn(given ? Ui::success() : Ui::error(), Ui::bg()), Ui::bg());
        tft.setTextDatum(MR_DATUM);
        tft.drawString(given ? tr("Yes") : tr("No"), static_cast<int16_t>(w - MARGIN),
                       static_cast<int16_t>(y + ROW_H / 2), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
        tft.drawFastHLine(MARGIN, static_cast<int16_t>(y + ROW_H - 1),
                          static_cast<int16_t>(w - 2 * MARGIN), Ui::outline());
    }

    /* Where it does play: every kind of console that gives all of it, a
     * line each, the block ending 4 above the button. */
    uint8_t platforms = 0;
    while (platforms < MAX_PLATFORMS && Compatibility::platformAt(needs, platforms) != nullptr) {
        ++platforms;
    }
    /* A game every kind plays has no list worth reading, and the list has
     * room for two: it says so in a line. */
    const bool everywhere = Compatibility::platformAt(needs, Compatibility::PLATFORM_COUNT - 1) != nullptr;
    if (everywhere) platforms = 1;
    int16_t y = static_cast<int16_t>(button.y - 4 - (1 + platforms) * LINE_H);
    Ui::drawLabel(tft, Rect{0, y, w, LINE_H}, tr("It plays on:"), Ui::muted(), Ui::Type::Text, Align::Center);
    if (everywhere) {
        Ui::drawLabel(tft, Rect{0, static_cast<int16_t>(y + LINE_H), w, LINE_H}, tr("Every kind of console"),
                      Ui::text(), Ui::Type::Text, Align::Center);
        platforms = 0;
    }
    for (uint8_t i = 0; i < platforms; ++i) {
        y = static_cast<int16_t>(y + LINE_H);
        Ui::drawLabel(tft, Rect{0, y, w, LINE_H}, tr(Compatibility::platformAt(needs, i)->name),
                      Ui::text(), Ui::Type::Text, Align::Center);
    }

    Ui::drawButton(tft, button, tr("OK"), fill, Ui::outline(), Ui::onFill(fill), false, Ui::Type::Text);
}
