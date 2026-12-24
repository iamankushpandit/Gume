// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Profiles -> a player -> Theme and saver: the administrator gives a player a
 * theme and a screen saver of their own, or leaves them on the console's.
 *
 * Two rows of < name >, and the saver running in a box under them. Every
 * step is stored at once (Board::setPlayerLook()), as a tick in the games
 * list is. The theme being picked is put on the panel and the whole screen
 * repainted in it, so the administrator sees what the player will see; Back
 * puts the console's back, which the rest of this screen is drawn in
 * (theme()). A saver step repaints the rows and starts the preview over,
 * nothing else. Laid out against the live panel. */

#include "ProfileApp.h"

#include "hal/Board.h"
#include "ui/Lang.h"

namespace {
constexpr int16_t MARGIN = 8;
constexpr int16_t ARROW_W = 40;
constexpr int16_t ROW_H = 28;
constexpr int16_t CAPTION_Y = 40;      // under the name and Back
constexpr int16_t ROW_PITCH = 44;
constexpr int16_t CAPTION_TO_ROW = 10;

constexpr uint8_t THEME_COUNT = static_cast<uint8_t>(Board::ThemeMode::Count);
constexpr uint8_t SAVER_COUNT = static_cast<uint8_t>(Savers::Style::Count);
}

bool ProfileApp::lookOffered(Board& board) const {
    return board.isAdminProfile(board.activeProfile()) &&
           PlayerLook::hasOwn(menuFor_, Board::GUEST_INDEX, board.adminProfileIndex());
}

/* Asked by the runtime (BrainoApp::applyPlayerLook()) and by this page as a
 * theme is picked. Nobody but the administrator gives a look, so the one being
 * picked goes when their session does. */
uint8_t ProfileApp::theme(Board& board) const {
    return PlayerLook::onPicker(phase_ == Phase::Look && lookOffered(board), lookDraft_.theme,
                                static_cast<uint8_t>(board.themeMode()), THEME_COUNT);
}

Rect ProfileApp::lookNameRect(uint8_t row, int16_t screenW, int16_t screenH) const {
    (void)screenH;
    return Rect{static_cast<int16_t>(MARGIN + ARROW_W + 4),
                static_cast<int16_t>(CAPTION_Y + row * ROW_PITCH + CAPTION_TO_ROW),
                static_cast<int16_t>(screenW - 2 * (MARGIN + ARROW_W + 4)), ROW_H};
}

Rect ProfileApp::lookArrowRect(uint8_t row, bool next, int16_t screenW, int16_t screenH) const {
    (void)screenH;
    return Rect{static_cast<int16_t>(next ? screenW - MARGIN - ARROW_W : MARGIN),
                static_cast<int16_t>(CAPTION_Y + row * ROW_PITCH + CAPTION_TO_ROW),
                ARROW_W, ROW_H};
}

Rect ProfileApp::lookPreviewRect(int16_t screenW, int16_t screenH) const {
    const int16_t top = static_cast<int16_t>(CAPTION_Y + ROW_PITCH + CAPTION_TO_ROW + ROW_H + 10);
    const int16_t h = static_cast<int16_t>(screenH - MARGIN - top);
    int16_t w = static_cast<int16_t>(screenW - 2 * MARGIN);
    if (w > h * 4 / 3) w = static_cast<int16_t>(h * 4 / 3);   // a panel's shape, not a strip
    return Rect{static_cast<int16_t>((screenW - w) / 2), top, w, h};
}

void ProfileApp::openLook(GameHost& host) {
    Board& board = host.board();
    lookDraft_ = board.playerLook(menuFor_);
    lookPreviewRunning_ = false;
    lookPreviewOnly_ = false;
    phase_ = Phase::Look;
    Ui::setTheme(static_cast<Ui::Theme>(theme(board)));
    markFullDirty();
}

void ProfileApp::updateLook(GameHost& host, const TouchPoint& touch) {
    Board& board = host.board();
    if (!lookOffered(board)) {          // never a player's own control
        phase_ = Phase::Pick;
        Ui::setTheme(static_cast<Ui::Theme>(theme(board)));
        markFullDirty();
        return;
    }
    const int16_t W = static_cast<int16_t>(host.display().width());
    const int16_t H = static_cast<int16_t>(host.display().height());

    if (touch.justPressed) {
        if (gamesBackRect(W).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            phase_ = Phase::Menu;
            Ui::setTheme(static_cast<Ui::Theme>(theme(board)));
            markFullDirty();
            return;
        }
        for (uint8_t row = 0; row < 2; ++row) {
            const bool back = lookArrowRect(row, false, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP);
            const bool on = !back && (lookArrowRect(row, true, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP) ||
                                      lookNameRect(row, W, H).contains(touch.x, touch.y, TOUCH_HIT_SLOP));
            if (!back && !on) continue;
            if (row == 0) {
                lookDraft_.theme = PlayerLook::step(lookDraft_.theme, THEME_COUNT, back);
            } else {
                lookDraft_.saver = PlayerLook::step(lookDraft_.saver, SAVER_COUNT, back);
            }
            board.setPlayerLook(menuFor_, lookDraft_);
            board.beepOk();
            if (row == 0) {
                Ui::setTheme(static_cast<Ui::Theme>(theme(board)));
                markFullDirty();
            } else {
                lookPreviewRunning_ = false;   // the rows, and the preview from the start
                markDirty();
            }
            return;
        }
    }
    /* Nothing changed: the preview moves on, and that alone is drawn. */
    if (!needsRender()) {
        lookPreviewOnly_ = true;
        markDirty();
    }
}

void ProfileApp::renderLook(GameHost& host) {
    Board& board = host.board();
    Ui::Renderer& tft = host.display();
    const int16_t W = static_cast<int16_t>(tft.width());
    const int16_t H = static_cast<int16_t>(tft.height());
    const Rect box = lookPreviewRect(W, H);

    const bool previewOnly = lookPreviewOnly_;
    lookPreviewOnly_ = false;
    if (previewOnly && lookPreviewRunning_ && !needsFullRender()) {
        Savers::previewFrame(lookPreview_, tft, millis());
        return;
    }

    if (needsFullRender()) {
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        tft.drawString(board.profileName(menuFor_), W / 2, 8, Ui::Type::Display);
        Ui::drawButton(tft, gamesBackRect(W), Lang::tr("Back"), Ui::panel(), Ui::outline(),
                       Ui::text(), false, Ui::Type::Text);
    }

    const uint8_t consoleTheme = static_cast<uint8_t>(board.themeMode());
    const uint8_t consoleSaver = static_cast<uint8_t>(Savers::fromStored(board.saverStyle()));
    for (uint8_t row = 0; row < 2; ++row) {
        const bool theme = row == 0;
        const uint8_t own = theme ? lookDraft_.theme : lookDraft_.saver;
        const uint8_t count = theme ? THEME_COUNT : SAVER_COUNT;
        const bool given = own != PlayerLook::NONE && own < count;
        const uint8_t shown = given ? own : (theme ? consoleTheme : consoleSaver);

        /* The caption says whose it is; its strip is cleared, since the
         * wording changes length with it. */
        const int16_t capY = static_cast<int16_t>(CAPTION_Y + row * ROW_PITCH);
        tft.fillRect(MARGIN, capY, static_cast<int16_t>(W - 2 * MARGIN), CAPTION_TO_ROW, Ui::bg());
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.setTextDatum(TC_DATUM);
        const char* caption = theme ? (given ? Lang::tr("Theme") : Lang::tr("Theme: the console's"))
                                    : (given ? Lang::tr("Screen saver")
                                             : Lang::tr("Screen saver: the console's"));
        tft.drawString(caption, W / 2, capY, Ui::Type::Caption);

        Ui::drawButton(tft, lookArrowRect(row, false, W, H), "<", Ui::panel(), Ui::outline(),
                       Ui::text(), false, Ui::Type::Text);
        Ui::drawButton(tft, lookArrowRect(row, true, W, H), ">", Ui::panel(), Ui::outline(),
                       Ui::text(), false, Ui::Type::Text);
        const Rect r = lookNameRect(row, W, H);
        tft.fillRect(r.x, r.y, r.w, r.h, Ui::surface());
        tft.drawRect(r.x, r.y, r.w, r.h, Ui::outline());
        tft.setTextColor(given ? Ui::text() : Ui::muted(), Ui::surface());
        tft.setTextDatum(MC_DATUM);
        const char* name = theme ? Ui::themeName(static_cast<Ui::Theme>(shown))
                                 : Savers::name(static_cast<Savers::Style>(shown));
        tft.drawString(Lang::tr(name), static_cast<int16_t>(r.x + r.w / 2),
                       static_cast<int16_t>(r.y + r.h / 2), Ui::Type::Text);
    }
    tft.setTextDatum(TL_DATUM);

    if (box.w > 20 && box.h > 20) {
        const uint8_t saver = PlayerLook::effective(lookDraft_.saver, consoleSaver, SAVER_COUNT);
        Savers::previewBegin(lookPreview_, tft, box, static_cast<Savers::Style>(saver), millis());
        lookPreviewRunning_ = true;
    }
}
