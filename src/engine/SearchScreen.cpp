// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SearchScreen.h"

#include <stdio.h>
#include <string.h>

#include "BoardConfig.h"
#include "engine/GroupGames.h"
#include "engine/AppRegistry.h"
#include "hal/Board.h"
#include "ui/GreyRenderer.h"
#include "ui/Keypad.h"
#include "ui/Lang.h"
#include "ui/Stops.h"

using Lang::tr;

namespace {
constexpr int16_t MARGIN = 8;
constexpr int16_t FIELD_Y = TOP_BAR_HEIGHT + 4;
constexpr int16_t FIELD_H = 24;
constexpr int16_t GAP = 4;
constexpr int16_t CHIP_H = 24;
constexpr int16_t CHIP_MIN_W = 96;      // "Finger Counting" at font 2, and its margins
constexpr int16_t FOOT_H = 30;          // the Keyboard button's row, with the list up
constexpr int16_t FOOT_BUTTON_W = 110;
}   // namespace

const char* SearchScreen::title() const {
    return Lang::key("Search");
}

SearchScreen::Layout SearchScreen::layoutFor(int16_t w, int16_t h) const {
    Layout l{};
    l.field = Rect{MARGIN, FIELD_Y, static_cast<int16_t>(w - 2 * MARGIN), FIELD_H};
    const int16_t top = static_cast<int16_t>(FIELD_Y + FIELD_H + GAP);
    const int16_t bottom = listOnly_
                               ? static_cast<int16_t>(h - FOOT_H - GAP)
                               : static_cast<int16_t>(
                                     Ui::Keypad::topY(w, h, Ui::Keypad::FOOTER_NONE) - GAP);
    l.results = Rect{MARGIN, top, static_cast<int16_t>(w - 2 * MARGIN),
                     static_cast<int16_t>(bottom > top ? bottom - top : 0)};
    l.cols = static_cast<uint8_t>((l.results.w + GAP) / (CHIP_MIN_W + GAP));
    if (l.cols == 0) l.cols = 1;
    l.rows = static_cast<uint8_t>((l.results.h + GAP) / (CHIP_H + GAP));
    l.chipW = static_cast<int16_t>((l.results.w - (l.cols - 1) * GAP) / l.cols);
    if (listOnly_) {
        l.keyboard = Rect{static_cast<int16_t>((w - FOOT_BUTTON_W) / 2),
                          static_cast<int16_t>(h - FOOT_H), FOOT_BUTTON_W,
                          static_cast<int16_t>(FOOT_H - 6)};
    }
    return l;
}

Rect SearchScreen::chipRect(const Layout& l, uint8_t i) const {
    const uint8_t col = static_cast<uint8_t>(i % l.cols);
    const uint8_t row = static_cast<uint8_t>(i / l.cols);
    return Rect{static_cast<int16_t>(l.results.x + col * (l.chipW + GAP)),
                static_cast<int16_t>(l.results.y + row * (CHIP_H + GAP)), l.chipW, CHIP_H};
}

/* What the launcher shows this player, best match first and A to Z within
 * a kind of match -- the launcher's own order -- as many as there is room
 * to draw. Run when a letter changes, never per frame. */
void SearchScreen::find(GameHost& host, uint8_t room) {
    if (room > MAX_SHOWN) room = MAX_SHOWN;
    shownCount_ = 0;
    matches_ = 0;
    const uint8_t total = host.launcherEntryCount();
    for (uint8_t want = GameSearch::TitleStart; want >= GameSearch::Described; --want) {
        for (uint8_t i = 0; i < total; ++i) {
            const AppDefinition& app = host.launcherEntry(i);
            /* Its subtitle and its blurb, as drawn and in English. */
            const bool described = GameSearch::describes(tr(app.subtitle()), query_) ||
                                   GameSearch::describes(app.subtitle(), query_) ||
                                   GameSearch::describes(tr(app.blurb()), query_) ||
                                   GameSearch::describes(app.blurb(), query_) ||
                                   (&app == GroupGames::tile() && GroupGames::holds(query_));
            if (GameSearch::rank(tr(app.title()), app.title(), query_, described) != want) continue;
            ++matches_;
            if (shownCount_ < room) shown_[shownCount_++] = i;
        }
    }
}

void SearchScreen::begin(GameHost& host) {
    (void)host;
    query_[0] = '\0';
    length_ = 0;
    shownCount_ = 0;
    matches_ = 0;
    listOnly_ = false;
    lower_ = false;
    markFullDirty();
}

void SearchScreen::applyKey(GameHost& host, char key) {
    if (key == Ui::Keypad::SHIFT) {
        lower_ = !lower_;
        markFullDirty();
        return;
    }
    if (key == Ui::Keypad::ACCEPT) {
        /* The keypad has done its work: its room goes to the list. */
        listOnly_ = true;
        markFullDirty();
        return;
    }
    if (key == Ui::Keypad::BACKSPACE) {
        if (length_ == 0) return;
        query_[--length_] = '\0';
    } else {
        if (length_ >= GameSearch::QUERY_MAX || (key == ' ' && length_ == 0)) {
            host.board().beepError();
            return;
        }
        query_[length_++] = key;
        query_[length_] = '\0';
    }
    markDirty();
}

void SearchScreen::update(GameHost& host, const TouchPoint& touch) {
    /* A keyboard's letter is a second way to press the keys drawn here, and
     * is handled apart from the touch (Game.h, typedChar()). */
    const char typed = hostTypedChar(host);
    if (typed != 0) {
        if (typed == '\b') {
            applyKey(host, Ui::Keypad::BACKSPACE);
        } else if (typed == '\n') {
            applyKey(host, Ui::Keypad::ACCEPT);
        } else if (Ui::Keypad::fromTyped(typed) != 0) {
            applyKey(host, Ui::Keypad::fromTyped(typed));
        }
        return;
    }
    if (!touch.justPressed) {
        return;
    }
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    const Layout l = layoutFor(w, h);

    for (uint8_t i = 0; i < shownCount_; ++i) {
        if (!chipRect(l, i).contains(touch.x, touch.y, GAP / 2)) continue;
        /* The tile's own door: the splash, Carry on?, or the Compatibility
         * screen, exactly as from the launcher. Nothing after this line may
         * touch this screen -- it has been left. */
        host.openApp(host.launcherEntry(shown_[i]));
        return;
    }
    if (listOnly_) {
        if (l.keyboard.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            listOnly_ = false;
            markFullDirty();
        }
        return;
    }
    const char key = Ui::Keypad::hit(touch.x, touch.y, w, h, Ui::Keypad::FOOTER_NONE, lower_);
    if (key != 0) {
        applyKey(host, key);
    }
}

void SearchScreen::renderStatic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    Ui::clear(tft);
    host.drawTopBar(title());
    if (listOnly_) {
        const Layout l = layoutFor(w, h);
        Ui::drawButton(tft, l.keyboard, tr("Keyboard"), Ui::panel(), Ui::outline(), Ui::text(),
                       false, Ui::Type::Text);
    } else {
        Ui::Keypad::draw(tft, w, h, Ui::Keypad::FOOTER_NONE, lower_);
    }
}

/* The field and the matches: all that a letter changes. Each is cleared
 * over its own rectangle from layoutFor(), which ends GAP short of the
 * keypad or the Keyboard button, so neither is touched. */
void SearchScreen::renderDynamic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const int16_t h = tft.height();
    const Layout l = layoutFor(w, h);
    find(host, static_cast<uint8_t>(l.cols * l.rows < 255 ? l.cols * l.rows : 255));

    tft.fillRoundRect(l.field.x, l.field.y, l.field.w, l.field.h, 4, Ui::surface());
    tft.drawRoundRect(l.field.x, l.field.y, l.field.w, l.field.h, 4, Ui::outline());
    /* The count sits at the field's right-hand end; the letters have the rest. */
    char count[12];
    snprintf(count, sizeof(count), "%u", static_cast<unsigned>(matches_));
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(Ui::muted(), Ui::surface());
    const int16_t midY = static_cast<int16_t>(l.field.y + l.field.h / 2);
    tft.drawString(count, static_cast<int16_t>(l.field.x + l.field.w - 8), midY, Ui::Type::Text);
    tft.setTextDatum(ML_DATUM);
    if (length_ > 0) {
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.drawString(query_, static_cast<int16_t>(l.field.x + 8), midY, Ui::Type::Text);
    } else {
        tft.drawString(tr("Type a name"), static_cast<int16_t>(l.field.x + 8), midY, Ui::Type::Text);
    }
    tft.setTextDatum(TL_DATUM);

    tft.fillRect(l.results.x, l.results.y, l.results.w, l.results.h, Ui::bg());
    for (uint8_t i = 0; i < shownCount_; ++i) {
        const AppDefinition& app = host.launcherEntry(shown_[i]);
        const Rect r = chipRect(l, i);
        /* A game this console does not play is found, and drawn as its tile
         * is: in greys. */
        const bool dimmed = !app.playableHere();
        const uint16_t fill = dimmed ? Grey::of(Ui::panel()) : Ui::surface();
        Ui::GreyRenderer greys{tft, Grey::of(Ui::panel())};
        Ui::Renderer& on = dimmed ? static_cast<Ui::Renderer&>(greys) : tft;
        char label[40];
        Ui::fitInto(tft, tr(app.title()), label, sizeof(label), static_cast<int16_t>(r.w - 10), Ui::Type::Text);
        on.fillRoundRect(r.x, r.y, r.w, r.h, 4, fill);
        on.drawRoundRect(r.x, r.y, r.w, r.h, 4, Ui::outline());
        on.setTextDatum(MC_DATUM);
        on.setTextColor(Ui::text(), fill);
        on.drawString(label, static_cast<int16_t>(r.x + r.w / 2),
                      static_cast<int16_t>(r.y + r.h / 2), Ui::Type::Text);
        tft.setTextDatum(TL_DATUM);
    }
    if (shownCount_ == 0) {
        Ui::drawLabel(tft, Rect{l.results.x, l.results.y, l.results.w, CHIP_H},
                      tr("No game by that name"), Ui::muted(), Ui::Type::Text, Align::Center);
    }
    /* Every match is a stop for the d-pad, however few there are, dimmed
     * ones too (they open the Compatibility screen). A match is a fill and
     * an outline with no shadow, which beside the keypad's buttons the
     * selectors take for a picture until there are four of them: one to
     * three matches could not be reached by keys at all. Nothing is named
     * to go on with, because that would take the ring off the keypad while
     * somebody is typing; the keypad's top row is one press from them. */
    Ui::setBoardStops(l.results, true);
}
