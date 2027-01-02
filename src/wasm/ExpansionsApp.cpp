// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#if GUME_CARD_GAMES

#include "wasm/ExpansionsApp.h"

#include <stdio.h>

#include "BoardConfig.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/Lang.h"
#include "wasm/WasmShelf.h"

using Lang::tr;

namespace {

constexpr int16_t MARGIN = 8;
constexpr int16_t LIST_Y = TOP_BAR_HEIGHT + 6;
constexpr int16_t ROW_GAP = 4;
constexpr int16_t PAGER_H = 26;
constexpr int16_t PAGER_W = 74;
constexpr int16_t STATE_W = 96;

/* Two lines: a game's name, and who signed it. Four to a page on the smallest
 * panel, and fewer in a language whose lines are taller. */
int16_t rowH() {
    const int16_t tall = static_cast<int16_t>(2 * Lang::lineHeight(Ui::Type::Text) + 3);
    return tall > 37 ? tall : 37;
}

/* How many rows fit above the pager on a panel this tall. */
uint8_t rowsPerPage(int16_t h) {
    const int16_t room = static_cast<int16_t>(h - LIST_Y - PAGER_H - 2 * MARGIN);
    const int16_t n = static_cast<int16_t>((room + ROW_GAP) / (rowH() + ROW_GAP));
    return static_cast<uint8_t>(n < 1 ? 1 : n);
}

Rect rowRect(int16_t w, uint8_t row) {
    return Rect{MARGIN, static_cast<int16_t>(LIST_Y + row * (rowH() + ROW_GAP)),
                static_cast<int16_t>(w - 2 * MARGIN), rowH()};
}

Rect prevRect(int16_t h) {
    return Rect{MARGIN, static_cast<int16_t>(h - MARGIN - PAGER_H), PAGER_W, PAGER_H};
}

Rect nextRect(int16_t w, int16_t h) {
    return Rect{static_cast<int16_t>(w - MARGIN - PAGER_W), static_cast<int16_t>(h - MARGIN - PAGER_H),
                PAGER_W, PAGER_H};
}

/* The card's games this player has: every one for the administrator, who
 * is shown what the card brought; for anybody else only the games given to
 * them (WasmShelf::givenTo()), so the list names nothing they may not play.
 * A walk over at most WasmShelf::MAX entries of RAM mirrors. */
uint8_t shownCount(Board& board) {
    uint8_t n = 0;
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        if (WasmShelf::givenTo(board, WasmShelf::at(i))) ++n;
    }
    return n;
}

const AppDefinition& shownAt(Board& board, uint8_t index) {
    uint8_t k = 0;
    for (uint8_t i = 0; i < WasmShelf::count(); ++i) {
        if (!WasmShelf::givenTo(board, WasmShelf::at(i))) continue;
        if (k++ == index) return WasmShelf::at(i);
    }
    return WasmShelf::at(0);
}

uint8_t pageCount(uint8_t n, uint8_t perPage) {
    return static_cast<uint8_t>(n == 0 ? 1 : (n + perPage - 1) / perPage);
}

}   // namespace

ExpansionsApp& expansionsApp() {
    static ExpansionsApp app;
    return app;
}

void ExpansionsApp::begin(GameHost& host) {
    (void)host;
    seen_ = WasmShelf::generation();
    markFullDirty();
}

void ExpansionsApp::update(GameHost& host, const TouchPoint& touch) {
    /* A card put in or taken out while the list is up: the list is new. */
    if (seen_ != WasmShelf::generation()) {
        seen_ = WasmShelf::generation();
        page_ = 0;
        markFullDirty();
    }
    if (!touch.justPressed) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    const uint8_t count = shownCount(host.board());
    const uint8_t perPage = rowsPerPage(h);
    const uint8_t pages = pageCount(count, perPage);
    if (pages > 1) {
        if (page_ > 0 && prevRect(h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            --page_;
            markFullDirty();
            return;
        }
        if (page_ + 1 < pages && nextRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            ++page_;
            markFullDirty();
            return;
        }
    }
    for (uint8_t row = 0; row < perPage; ++row) {
        const uint8_t i = static_cast<uint8_t>(page_ * perPage + row);
        if (i >= count) break;
        if (rowRect(w, row).contains(touch.x, touch.y, 0)) {
            host.showCompatibilityFrom(shownAt(host.board(), i));
            return;
        }
    }
}

void ExpansionsApp::renderStatic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    Ui::clear(tft);
    host.drawTopBar(tr(title()));

    const uint8_t count = shownCount(host.board());
    if (count == 0) {
        /* A player's list is empty with no card in, with a card whose games
         * wait for the administrator, and always for Guest. Nothing here
         * knows which, so the words are true of all three. */
        const bool forAdmin = host.board().isAdminProfile(host.board().activeProfile());
        Ui::drawLabel(tft, Rect{MARGIN, static_cast<int16_t>(h / 2 - 20), static_cast<int16_t>(w - 2 * MARGIN), 20},
                      forAdmin ? tr("No games from a card") : tr("No games to show here"), Ui::text(), 2, Align::Center);
        Ui::drawLabel(tft, Rect{MARGIN, static_cast<int16_t>(h / 2 + 2), static_cast<int16_t>(w - 2 * MARGIN), 16},
                      forAdmin ? tr("Put a card with games in.") : tr("Is the card in? Ask the administrator."),
                      Ui::muted(), 2, Align::Center);
        return;
    }

    const uint8_t perPage = rowsPerPage(h);
    const uint8_t pages = pageCount(count, perPage);
    const bool admin = host.board().isAdminProfile(host.board().activeProfile());
    if (page_ >= pages) page_ = static_cast<uint8_t>(pages - 1);
    for (uint8_t row = 0; row < perPage; ++row) {
        const uint8_t i = static_cast<uint8_t>(page_ * perPage + row);
        if (i >= count) break;
        const AppDefinition& app = shownAt(host.board(), i);
        const Rect r = rowRect(w, row);
        /* A fill and an outline of one rectangle: a stop for the d-pad's
         * selector, like any button. */
        tft.fillRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::panel());
        tft.drawRoundRect(r.x, r.y, r.w, r.h, Ui::cornerRadius(), Ui::outline());
        /* A card game's title is the maker's own word, not the console's:
         * it is drawn as written. */
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.setTextDatum(ML_DATUM);
        /* Who signed it stands under the name for as long as the game is on the
         * card, and for the administrator alone (CardSign.h). */
        const int16_t nameY = static_cast<int16_t>(admin ? r.y + r.h / 4 + 1 : r.y + r.h / 2);
        tft.drawString(app.title(), static_cast<int16_t>(r.x + 8), nameY, 2);
        if (admin) {
            tft.setTextColor(Ui::readOn(Ui::muted(), Ui::panel()), Ui::panel());
            tft.drawString(tr(CardSign::words(WasmShelf::markOf(app))), static_cast<int16_t>(r.x + 8),
                           static_cast<int16_t>(r.y + 3 * r.h / 4), 2);
        }
        /* The administrator sees every game the card brought, and which of
         * them wait to be given: a new one, or one whose file changed since
         * it was given (CardGrant::Approvals), which is new again. */
        const bool plays = app.playableHere();
        const bool waits = plays && admin && WasmShelf::waiting(app);
        tft.setTextColor(Ui::readOn(!plays ? Ui::error() : waits ? Ui::warning() : Ui::success(), Ui::panel()), Ui::panel());
        tft.setTextDatum(MR_DATUM);
        tft.drawString(!plays ? tr("Not here") : waits ? tr("Waiting") : tr("Plays here"),
                       static_cast<int16_t>(r.x + r.w - 8), nameY, 2);
        tft.setTextDatum(TL_DATUM);
    }

    if (pages > 1) {
        const Rect prev = prevRect(h);
        const Rect next = nextRect(w, h);
        Ui::drawPagerButton(tft, prev, tr("Prev"), page_ > 0);
        Ui::drawPagerButton(tft, next, tr("Next"), page_ + 1 < pages);
        char where[12];
        snprintf(where, sizeof(where), "%u/%u", static_cast<unsigned>(page_ + 1), static_cast<unsigned>(pages));
        Ui::drawLabel(tft, Rect{static_cast<int16_t>(prev.x + prev.w), prev.y,
                                static_cast<int16_t>(next.x - prev.x - prev.w), prev.h},
                      where, Ui::muted(), 2, Align::Center);
    }
}

#endif  // GUME_CARD_GAMES
