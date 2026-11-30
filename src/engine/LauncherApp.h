// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "engine/Game.h"

struct Rect;

class LauncherApp : public Game {
public:
    const char* title() const override;
    void begin(GameHost& host) override;
    void update(GameHost& host, const TouchPoint& touch) override;
    /* Two-phase: the header is static, the tile grid and pager are dynamic.
     * Paging calls markDirty(), so next/previous repaints the grid alone. */
    void renderStatic(GameHost& host) override;
    void renderDynamic(GameHost& host) override;

    /* The launcher draws no top bar -- it carries its own header, with the
     * wordmark, the profile name and the status badges -- so the base class's
     * strip would be wrong here. Repaints that header instead. */
    bool renderChrome(GameHost& host) override;
    bool renderClock(GameHost& host) override;

private:
    void clampPage(GameHost& host);

    /* Everything above the tile grid, in both orientations. Shared by render()
     * and renderChrome() so the two cannot drift; it paints its own background
     * and assumes nothing about what was underneath. */
    void drawHeader(GameHost& host);

    /* One tile's icon and labels, over a fill already painted. In
     * AppRuntimeLauncherTiles.cpp. */
    void drawTileContents(Ui::Renderer& tft, const AppDefinition& entry,
                          const Rect& r, uint16_t fill, bool tall,
                          uint8_t titleScale, uint8_t subScale, bool wrapSubtitles);

    /* Whether a subtitle is drawn whole in `textW` at the renderer's current
     * text size: on one line, or -- with wrapping on -- on two broken at a
     * space. The same test drawTileContents() draws by, so the size chosen
     * for the launcher is one at which nothing is cut. */
    static bool subtitleFits(Ui::Renderer& tft, const char* text, int16_t textW, bool wrap);

    /* A page turned: repaint the grid and the pager. */
    void requestGridPaint() { markDirty(); }

    /* Where drawHeader() last put the clock, so the minute can redraw the
     * time alone (renderClock()). */
    int16_t clockScreenW_ = 0;
    int16_t clockX_ = 0;
    int16_t clockY_ = 0;
    int16_t clockW_ = -1;
    uint8_t clockDatum_ = 0;

    uint8_t page_ = 0;
    /* The layout the 1x fallback was last logged for, so it is said once. */
    uint32_t loggedScaleKey_ = 0;

    /* Whether each slot currently has a tile BUTTON painted in it, as opposed
     * to bare background. renderDynamic() skips the button chrome on a content
     * change because a tile's frame is identical from page to page -- but that
     * is only true of a slot that already has one. A slot that was empty on the
     * previous page has no frame to reuse, and drawing only its interior leaves
     * a bare rectangle with no rounded edge, border or shadow.
     *
     * Six tiles in landscape, four in portrait, nine in portrait on the
     * 4-inch panel. Must be at least LauncherLayout::MAX_PAGE_SIZE, which
     * renderStatic() static_asserts. */
    static constexpr uint8_t MAX_TILES = 9;
    bool slotHasButton_[MAX_TILES] = {};
};
