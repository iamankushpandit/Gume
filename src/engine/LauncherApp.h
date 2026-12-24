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
#include "ui/Lang.h"
#include "ui/LetterRail.h"
#include "ui/NoticePlace.h"
#include "ui/TileText.h"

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

    /* Where a notice goes on the launcher, which NoticePlace::launcher()
     * decides: the header's empty space, the middle of the pager row, or the
     * mark's row. Measured from what the header draws, so it moves with the
     * player's name, and one answer for whoever asks: the header, the page
     * number, the runtime and the press. */
    bool noticeRect(GameHost& host, Rect& place) override;
    void drawNotice(GameHost& host) override;

    /* For the administrator's tour (engine/SetupTour.cpp), which shows the
     * launcher and points at parts of it: a page painted on the panel (the
     * first, unless the tour asks for the one an app is on), the box the A-Z
     * rail is laid out in, and the slot an app's tile is in. */
    void drawAsPicture(GameHost& host, uint8_t page = 0);
    Rect railBox(GameHost& host) const;
    int slotOf(GameHost& host, const char* id);
    /* The app left on the way back Home, whose tile is where the d-pad goes
     * on coming back (Ui::setNextStop(), issue 157): told by goHome() before
     * begin(), none for a start. Its id is a listing's, which lasts. */
    /* The game just left, named for the selector on the page Home shows
     * and no other (issue 157). */
    void cameFrom(const char* id) {
        cameFrom_ = id;
        cameFromPage_ = NO_PAGE;
    }

    /* The player's name in the header, which is a button and opens the player
     * picker (LauncherLayout::nameButton()): its box as last drawn, for the
     * press, the selector's ring and the tour's. */
    Rect nameButton() const;

    /* The rule under the mark in portrait. The selector draws it again after
     * its ring, which crosses it round the name and the gear. */
    void drawRule(GameHost& host);

private:
    void placeNotice(GameHost& host);
    static void drawMarkRow(Ui::Renderer& tft, int16_t from);
    /* As the header last measured it. */
    NoticePlace::Launcher notice_{NoticePlace::On::Header, Rect{}};
    /* In the tour's picture there is no notice: it is on the tour's card. */
    bool picture_ = false;
    const char* noticeWords(GameHost& host) const {
        return picture_ ? nullptr : host.headerNotice();
    }
    void drawName(GameHost& host);
    int16_t nameX_ = 0, nameY_ = 0, nameW_ = 0, nameH_ = 0;

public:

private:
    void clampPage(GameHost& host);

    /* Everything above the tile grid, in both orientations. Shared by render()
     * and renderChrome() so the two cannot drift; it paints its own background
     * and assumes nothing about what was underneath. */
    void drawHeader(GameHost& host);

    /* One tile's icon and labels, over a fill already painted. In
     * AppRuntimeLauncherTiles.cpp. */
public:
    /* A text size the launcher can draw: one of the firmware's fonts at a
     * whole multiple. Heights are the fonts' own -- 8, 16 and 26 px, and
     * more where the language's letters stand taller. */
    struct TextStyle {
        uint8_t font = 2;
        uint8_t size = 1;
        int16_t height() const {
            return static_cast<int16_t>(Lang::lineHeight(font) * size);
        }
        /* The same height as TileText reckons it: the cell and the room the
         * language's letters take above and below it. */
        TileText::Line line() const {
            const int16_t above = Lang::above(font);
            const int16_t below = Lang::below(font);
            return TileText::Line{static_cast<int16_t>((Lang::lineHeight(font) - above - below) * size),
                                  static_cast<int16_t>(above * size),
                                  static_cast<int16_t>(below * size)};
        }
    };

private:
    void drawTileContents(Ui::Renderer& tft, const AppDefinition& entry,
                          const Rect& r, uint16_t fill, bool tall,
                          TextStyle title, TextStyle sub, bool wrapSubtitles,
                          uint8_t wideLines);

    /* The titles' size and the subtitles', for the whole launcher and for
     * BOTH orientations of this panel: the largest of each that every label
     * fits at, measured against the tiles of the layout up now and of the
     * one turned a quarter. The writing is then the same size whichever way
     * up the console is held. AppRuntimeLauncherRail.cpp. */
    struct Styles {
        TextStyle title;
        TextStyle sub;
        /* Lines of subtitle in a landscape tile: two, or for a tall language
         * on a short tile one, or none (TileText::wideLines()). */
        uint8_t wideLines = 2;
    };
    Styles chooseStyles(GameHost& host, uint8_t total);

    /* The A-Z rail (AppRuntimeLauncherRail.cpp, arithmetic in
     * ui/LetterRail.h). buildLetters() files the visible apps by first
     * letter; drawRail() paints a box a letter, lit for the letters on the
     * page up now, each a fill and an outline of one rectangle so the
     * d-pad's selector stops on it; scrubRail() turns to the page of the
     * letter under a finger and says whether there was one. */
    void buildLetters(GameHost& host);
    LetterRail::Geometry railGeometry(GameHost& host, int16_t railW) const;
    void drawRail(GameHost& host, int16_t railW, uint8_t pageSize, uint8_t total);
    bool scrubRail(GameHost& host, const TouchPoint& touch);
    bool onSearchStop(GameHost& host, const TouchPoint& touch);

    /* The system apps start a page of their own, so the gear opens on them
     * and on nothing else. The grid is laid out in SLOTS: the games' slots,
     * then empty ones to the end of the games' last page, then the system
     * apps'. slotEntry() is the app in a slot, or -1 for an empty one;
     * slotCount() is how many slots there are. */
    int slotEntry(uint8_t slot, uint8_t total, uint8_t pageSize) const;
    uint8_t slotCount(uint8_t total, uint8_t pageSize) const;
    uint8_t systemFrom(uint8_t pageSize) const;

    /* Whether a subtitle is drawn whole in `textW` at the renderer's current
     * text size: on one line, or -- with wrapping on -- on two broken at a
     * space. The same test drawTileContents() draws by, so the size chosen
     * for the launcher is one at which nothing is cut. */
    static bool subtitleFits(Ui::Renderer& tft, const char* text, int16_t textW, bool wrap,
                             uint8_t font);

    /* A page turned: repaint the grid and the pager. */
    void requestGridPaint() {
        markDirty();
    }
    /* The pager row's middle: the page number, or a notice in its place.
     * AppRuntimeLauncher.cpp. */
    void drawPagerMiddle(GameHost& host);

    /* Where drawHeader() last put the clock, so the minute can redraw the
     * time alone (renderClock()). */
    int16_t clockScreenW_ = 0;
    int16_t clockX_ = 0;
    int16_t clockY_ = 0;
    int16_t clockW_ = -1;
    uint8_t clockDatum_ = 0;

    uint8_t page_ = 0;
    const char* cameFrom_ = nullptr;
    static constexpr uint8_t NO_PAGE = 0xFF;
    uint8_t cameFromPage_ = NO_PAGE;   // the page it was named on
    LetterRail::Index letters_;
    uint8_t firstSystem_ = 0;   // the entry index of the first system app, or the count
    bool railDown_ = false;
    /* The layout the 1x fallback was last logged for, so it is said once. */
    uint32_t loggedScaleKey_ = 0;
    /* chooseStyles()'s last answer and what it was worked out from: the
     * panel, the language, which apps the launcher shows and whether sizes
     * are per orientation. Measuring every title and every subtitle's
     * two-line split in both orientations is too much to do on every
     * repaint, and the answer only changes with those. */
    uint32_t stylesKey_ = 0;
    Styles styles_;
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
    bool slotDimmed_[MAX_TILES] = {};      // that frame is a dimmed tile's
};
