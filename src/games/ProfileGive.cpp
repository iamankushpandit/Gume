// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "games/ProfileApp.h"

#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/NoticePlace.h"
#include "wasm/CardSign.h"

using Lang::tr;

/* Giving a player a game that is listed for them, and the question before a
 * game from a card that Braino has not signed (wasm/CardSign.h): its name, what
 * the administrator answers for, and Not now beside Give it. A press that
 * means nothing else -- Home, sleep, the card taken out -- gives nothing. */

namespace {
constexpr int16_t MARGIN = 8;
constexpr int16_t BUTTON_H = 34;
constexpr int16_t WORDS_Y = 42;
}   // namespace

Rect ProfileApp::giveRect(bool give, int16_t screenW, int16_t screenH) const {
    const int16_t w = static_cast<int16_t>((screenW - 3 * MARGIN) / 2);
    return Rect{static_cast<int16_t>(give ? 2 * MARGIN + w : MARGIN),
                static_cast<int16_t>(screenH - MARGIN - BUTTON_H), w, BUTTON_H};
}

/* A game given to the player or taken back, by whoever may edit a player
 * (PickerEdit.h). */
void ProfileApp::tickGame(GameHost& host, const AppDefinition& app, bool show) {
    Board& board = host.board();
    if (!editAllowed(board)) return;
    const Giving may = show ? host.mayGive(app) : Giving::Yes;
    if (may == Giving::No) {   // a notice says why
        board.beepError();
        return;
    }
    if (may == Giving::Ask) {
        phase_ = Phase::Give;
    } else if (!board.setGameVisibleFor(app.visibilityKey(), menuFor_, show)) {
        board.beepError();
    }
    markFullDirty();
}

/* True when the question is gone: answered, or its file is not here now. */
bool ProfileApp::updateGive(GameHost& host, const TouchPoint& touch) {
    const AppDefinition* app = host.askedToGive();
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());
    if (app != nullptr) {
        if (!touch.justPressed) return false;
        const bool give = giveRect(true, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP);
        if (!give && !giveRect(false, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) return false;
        phase_ = Phase::Games;
        host.answerGive(give);
        /* Given, and not turned over: the cable may have given it meanwhile. */
        if (give) tickGame(host, *app, true);
    } else {
        phase_ = Phase::Games;
    }
    markFullDirty();
    return true;
}

void ProfileApp::renderGive(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    const Rect no = giveRect(false, W, H), yes = giveRect(true, W, H);
    drawTitle(host);
    char lines[10][Ui::WRAP_LINE_MAX];
    constexpr uint8_t MOST = sizeof(lines) / sizeof(lines[0]);
    const uint8_t n = min<uint8_t>(MOST, Ui::wrapLines(tft, tr(CardSign::warning()), static_cast<int16_t>(W - 2 * MARGIN),
                                                      Ui::Type::Text, lines, MOST));
    const int16_t pitch = max<int16_t>(18, static_cast<int16_t>(Lang::lineHeight(Ui::Type::Text) + 1));
    int16_t y = static_cast<int16_t>(WORDS_Y + max<int16_t>(0, static_cast<int16_t>((no.y - MARGIN - WORDS_Y - n * pitch) / 3)));
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    for (uint8_t i = 0; i < n; ++i) {
        tft.drawString(lines[i], W / 2, y, Ui::Type::Text);
        y = static_cast<int16_t>(y + pitch);
    }
    tft.setTextDatum(TL_DATUM);
    Ui::drawButton(tft, no, tr("Not now"), Ui::accent(), Ui::outline(), Ui::onFill(Ui::accent()), false, Ui::Type::Text);
    Ui::drawButton(tft, yes, tr("Give it"), Ui::panel(), Ui::outline(), Ui::text(), false, Ui::Type::Text);
}
