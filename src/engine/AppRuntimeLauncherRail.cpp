// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include "hal/LauncherText.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/LauncherLayout.h"
#include "ui/PanelArt.h"

/* The launcher's A-Z rail, and the one text size it writes in. Split out of
 * AppRuntimeLauncher.cpp, which keeps the grid, the paging and the header.
 * The rail's arithmetic is ui/LetterRail.h, pure and host-tested. */

void LauncherApp::buildLetters(GameHost& host) {
    const uint8_t total = host.launcherEntryCount();
    letters_.build(total, [&](uint8_t i) {
        const AppDefinition& e = host.launcherEntry(i);
        if (!e.isCatalogApp()) return static_cast<uint16_t>(LetterRail::SYSTEM);
        uint16_t letter;
        return Lang::sortRank(e.title(), letter) >= 0
            ? letter : static_cast<uint16_t>(LetterRail::keyOf(e.title()));
    });
    firstSystem_ = total;
    if (letters_.count > 0 && letters_.letter[letters_.count - 1] == LetterRail::SYSTEM) {
        firstSystem_ = letters_.first[letters_.count - 1];
        /* The gear's first app is in the first slot of the system page. */
        letters_.first[letters_.count - 1] = systemFrom(host.launcherPageSize());
    }
    /* The search stop goes above the letters, where there is anything to
     * search and a slot left for it. */
    if (total > 0 && letters_.count > 0 && letters_.count < LetterRail::MAX_LETTERS) {
        for (uint8_t i = letters_.count; i > 0; --i) {
            letters_.letter[i] = letters_.letter[i - 1];
            letters_.first[i] = letters_.first[i - 1];
        }
        letters_.letter[0] = LetterRail::SEARCH;
        letters_.first[0] = 0;
        ++letters_.count;
    }
}

/* Whether a press is on the search stop. Asked before the scrub starts: a
 * finger that slides onto it from a letter is still scrubbing. */
bool LauncherApp::onSearchStop(GameHost& host, const TouchPoint& touch) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Board::LayoutMode mode = host.board().layoutMode();
    buildLetters(host);
    const int16_t railW = LauncherLayout::railWidth(mode, w, h, letters_.count);
    if (railW <= 0) return false;
    const int slot = railGeometry(host, railW).letterAt(touch.x, touch.y, 2);
    return slot >= 0 && letters_.letter[slot] == LetterRail::SEARCH;
}

/* The slot the system apps start in: the first slot of the page after the
 * games' last, or where they are if there are no games to follow. */
uint8_t LauncherApp::systemFrom(uint8_t pageSize) const {
    if (pageSize == 0 || firstSystem_ == 0) return firstSystem_;
    return static_cast<uint8_t>((firstSystem_ + pageSize - 1) / pageSize * pageSize);
}

int LauncherApp::slotEntry(uint8_t slot, uint8_t total, uint8_t pageSize) const {
    const uint8_t games = firstSystem_ < total ? firstSystem_ : total;
    if (slot < games) return slot;
    const uint8_t from = firstSystem_ < total ? systemFrom(pageSize) : total;
    if (slot < from) return -1;
    const int index = slot - from + games;
    return index < total ? index : -1;
}

uint8_t LauncherApp::slotCount(uint8_t total, uint8_t pageSize) const {
    if (firstSystem_ >= total) return total;
    return static_cast<uint8_t>(systemFrom(pageSize) + (total - firstSystem_));
}

LetterRail::Geometry LauncherApp::railGeometry(GameHost& host, int16_t railW) const {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Board::LayoutMode mode = host.board().layoutMode();
    const Rect area = LauncherLayout::railArea(mode, w, h, railW);
    return LetterRail::Geometry::fit(area.x, area.y, area.h, LauncherLayout::railCellW(w, h),
                                     letters_.count);
}

/* A box a letter, the letters on the page up now lit. Each box has the
 * theme's corners, as the tiles beside it do -- square in a square theme
 * (Silver, the period ones), rounded in a rounded one -- and is a fill and
 * an outline of the same rectangle, which is what the d-pad's selector takes
 * for a control (ui/FocusRecorder.cpp, host/src/HostTftFocus.cpp): on a
 * console with keys the rail is reached and pressed like any button, with
 * nothing here that knows keys exist. Repainted whole with the grid -- it is
 * a strip a few dozen pixels wide, and which letters are lit changes with
 * every page. */
void LauncherApp::drawRail(GameHost& host, int16_t railW, uint8_t pageSize, uint8_t total) {
    if (railW <= 0) return;
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Board::LayoutMode mode = host.board().layoutMode();
    const Rect area = LauncherLayout::railArea(mode, w, h, railW);
    tft.fillRect(area.x, area.y, area.w, area.h, Ui::bg());

    const LetterRail::Geometry g = railGeometry(host, railW);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    for (uint8_t i = 0; i < letters_.count; ++i) {
        int16_t x, y, cw, ch;
        g.cell(i, x, y, cw, ch);
        Rect box{static_cast<int16_t>(x + 1), static_cast<int16_t>(y + 1),
                 static_cast<int16_t>(cw - 2), static_cast<int16_t>(ch - 2)};
        const uint8_t font = (box.h >= 18 && box.w >= 14) ? 2 : 1;
        /* A capital is 7 rows of font 1 and 10 of font 2, so it sits exactly
         * in the middle of a box only of the same parity: a row off it is
         * half a pixel high or low, which at three real pixels a logical one
         * (a television) reads as a letter sitting low. The box gives up its
         * bottom row instead -- or, where that would take it under the 12
         * pixels the d-pad's selector stops on, takes one of the gap's. The
         * bitmap fonts' capitals also leave a column
         * or two blank at the right of their advance, so on a board the box
         * is made odd and the letter is centred on its ink; a platform that
         * draws its own typeface (PanelArt::drawsEveryLetter()) centres it
         * on the advance, as that typeface's side bearings are even. */
        const bool bitmapText = !PanelArt::drawsEveryLetter();
        const bool glyph = letters_.letter[i] == LetterRail::SYSTEM ||
                           letters_.letter[i] == LetterRail::SEARCH;
        if (!glyph) {
            constexpr int16_t SMALLEST_STOP = LetterRail::MIN_PITCH - 1;
            if ((box.h & 1) != (font == 1 ? 1 : 0)) box.h += box.h - 1 >= SMALLEST_STOP ? -1 : 1;
            if (bitmapText && font == 1 && (box.w & 1) == 0) box.w += box.w - 1 >= SMALLEST_STOP ? -1 : 1;
        }
        const bool lit = letters_.letter[i] != LetterRail::SEARCH &&
                         letters_.onPage(i, page_, pageSize, total);
        const uint16_t fill = lit ? Ui::accent() : Ui::surface();
        /* The tiles' radius, held to a third of the box's short side: a stop
         * is a fraction of a tile's size, and the tiles' 6px on a 13px box
         * would make it a pill. */
        const int16_t shortSide = box.w < box.h ? box.w : box.h;
        const int16_t radius = static_cast<int16_t>(Ui::cornerRadius() < shortSide / 3 ? Ui::cornerRadius()
                                                                                       : shortSide / 3);
        tft.fillRoundRect(box.x, box.y, box.w, box.h, radius, fill);
        tft.drawRoundRect(box.x, box.y, box.w, box.h, radius, Ui::outline());
        const uint16_t ink = lit ? Ui::onFill(fill) : Ui::text();
        if (letters_.letter[i] == LetterRail::SEARCH) {
            /* The search stop: a magnifier -- a ring and its handle down to
             * the right -- in the letters' ink, sized to the box. */
            const int16_t side = static_cast<int16_t>((box.w < box.h ? box.w : box.h) - 4);
            const int16_t r = static_cast<int16_t>(side / 3);
            const int16_t cx = static_cast<int16_t>(box.x + box.w / 2 - side / 2 + r);
            const int16_t cy = static_cast<int16_t>(box.y + box.h / 2 - side / 2 + r);
            tft.drawCircle(cx, cy, r, ink);
            if (side >= 18) tft.drawCircle(cx, cy, static_cast<int16_t>(r - 1), ink);
            const int16_t from = static_cast<int16_t>(r * 7 / 10 + 1);
            const int16_t to = static_cast<int16_t>(side - r - 1);
            tft.drawLine(cx + from, cy + from, cx + to, cy + to, ink);
            if (side >= 18) tft.drawLine(cx + from + 1, cy + from, cx + to + 1, cy + to, ink);
            continue;
        }
        if (letters_.letter[i] == LetterRail::SYSTEM) {
            /* The system apps' stop: a computer -- a screen on a stand -- in
             * the letters' ink, sized to the box. */
            const int16_t side = static_cast<int16_t>((box.w < box.h ? box.w : box.h) - 4);
            const int16_t sw = side;
            const int16_t sh = static_cast<int16_t>(side * 2 / 3);
            const int16_t sx = static_cast<int16_t>(box.x + (box.w - sw) / 2);
            const int16_t sy = static_cast<int16_t>(box.y + (box.h - side) / 2);
            const int16_t t = side >= 18 ? 2 : 1;   // stroke
            for (int16_t k = 0; k < t; ++k) {
                tft.drawRect(sx + k, sy + k, sw - 2 * k, sh - 2 * k, ink);
            }
            const int16_t neckW = static_cast<int16_t>(t + 1);
            const int16_t neckH = static_cast<int16_t>(side - sh - t);
            tft.fillRect(sx + (sw - neckW) / 2, sy + sh, neckW, neckH > 1 ? neckH : 1, ink);
            const int16_t baseW = static_cast<int16_t>(sw / 2);
            tft.fillRect(sx + (sw - baseW) / 2, sy + side - t, baseW, t, ink);
            continue;
        }
        char text[4];
        LangText::encode(letters_.letter[i], text);
        tft.setTextColor(ink, fill);
        /* The middle datum puts the cell's middle at y: font 1's capitals
         * are rows 0..6 of its 8, so their middle is a row above the cell's;
         * font 2's are rows 3..12 of its 16, half a row above. */
        const int16_t cy = font == 1 ? static_cast<int16_t>(box.y + (box.h + 1) / 2)
                                     : static_cast<int16_t>(box.y + box.h / 2);
        const int16_t cx = static_cast<int16_t>(bitmapText ? box.x + (box.w - 1) / 2 + 1 : box.x + box.w / 2);
        tft.drawString(text, cx, cy, font);
    }
    tft.setTextDatum(TL_DATUM);
}

/* The letter under the finger, and its page. On the press that starts a
 * scrub the finger has to be on the rail; once scrubbing, a finger that
 * drifts sideways off it keeps the scrub, since nobody draws a straight
 * line down a strip twenty pixels wide. */
bool LauncherApp::scrubRail(GameHost& host, const TouchPoint& touch) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const Board::LayoutMode mode = host.board().layoutMode();
    buildLetters(host);
    const int16_t railW = LauncherLayout::railWidth(mode, w, h, letters_.count);
    if (railW <= 0) return false;
    const LetterRail::Geometry g = railGeometry(host, railW);
    const int16_t slop = railDown_ ? static_cast<int16_t>(g.cellW * 3) : 2;
    const int slot = g.letterAt(touch.x, touch.y, slop);
    if (slot < 0) return false;
    /* Not a page: a scrub that reaches it stays on the page it had. */
    if (letters_.letter[slot] == LetterRail::SEARCH) return true;
    const uint8_t pageSize = host.launcherPageSize();
    const uint8_t page = letters_.pageOf(static_cast<uint8_t>(slot), pageSize);
    if (page != page_) {
        page_ = page;
        host.playSound(Sound::Tap);
        requestGridPaint();
    }
    return true;
}

/* ONE title size and ONE subtitle size, whichever way up the console is --
 * except where LauncherText::perOrientation() says otherwise (the Android
 * tablets), which measure against the tiles up now alone.
 *
 * The launcher used to pick its sizes from the tiles of the layout up now,
 * which on the Portal+ meant 32px titles in landscape and 16px in portrait:
 * the same console, held two ways, looked like two products. Now every label
 * is measured against the tiles of both orientations -- the panel as it is
 * and turned a quarter -- and each kind of label takes the largest size at
 * which all of its kind fit in both. Uniform across the grid, across the
 * pages and across a turn of the console; complete rather than large.
 *
 * Two sizes for a title (font 4, font 2 -- font 2 doubled read as shouting on
 * the Portal+ in landscape, so 26px is the top) and two for a
 * subtitle (font 2, font 1), largest first. A subtitle may take two lines in
 * either orientation. The log says, once per layout, what held
 * each kind below its largest size. */
LauncherApp::Styles LauncherApp::chooseStyles(GameHost& host, uint8_t total) {
    static constexpr TextStyle TITLES[] = {{4, 1}, {2, 1}};
    static constexpr TextStyle SUBS[] = {{2, 1}, {1, 1}};
    constexpr uint8_t TITLE_COUNT = sizeof(TITLES) / sizeof(TITLES[0]);
    constexpr uint8_t SUB_COUNT = sizeof(SUBS) / sizeof(SUBS[0]);

    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const int16_t h = static_cast<int16_t>(tft.height());
    const int16_t longSide = w > h ? w : h;
    const int16_t shortSide = w > h ? h : w;

    struct Room {
        bool tall;
        int16_t textW;
        int16_t tileH;
    };
    /* Both orientations, or on a tablet only the one up now. */
    const bool own = LauncherText::perOrientation();
    const bool tallNow = host.board().layoutMode() == Board::LayoutMode::Vertical;

    /* The same answer as last time unless something it depends on moved:
     * FNV-1a over the panel, the language, the apps in order (their
     * definitions are static, so an address is an identity) and, per
     * orientation, which way up. */
    uint32_t key = 2166136261u;
    auto mix = [&key](uint32_t v) {
        for (uint8_t b = 0; b < 4; ++b) {
            key = (key ^ ((v >> (8 * b)) & 0xFFu)) * 16777619u;
        }
    };
    mix(static_cast<uint32_t>(w) << 16 | static_cast<uint16_t>(h));
    mix(static_cast<uint32_t>(Lang::current()) << 8 | total);
    mix(own ? (tallNow ? 3u : 2u) : 1u);
    for (uint8_t i = 0; i < total; ++i) {
        mix(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&host.launcherEntry(i))));
    }
    if (key != 0 && key == stylesKey_) return styles_;
    Room rooms[2];
    uint8_t roomCount = 0;
    for (uint8_t k = 0; k < 2; ++k) {
        const bool tall = k == 1;
        if (own && tall != tallNow) continue;
        const Board::LayoutMode m = tall ? Board::LayoutMode::Vertical : Board::LayoutMode::Horizontal;
        const int16_t rw = tall ? shortSide : longSide;
        const int16_t rh = tall ? longSide : shortSide;
        const int16_t railW = LauncherLayout::railWidth(m, rw, rh, letters_.count);
        const Rect t = LauncherLayout::tileRect(0, m, rw, rh, railW);
        rooms[roomCount++] = Room{tall, static_cast<int16_t>(tall ? t.w - 6 : t.w * 0.66f - 4), t.h};
    }

    Styles out;
    const char* titleHeldBy = nullptr;
    uint8_t ti = 0;
    for (; ti < TITLE_COUNT; ++ti) {
        const TextStyle s = TITLES[ti];
        if (ti + 1 == TITLE_COUNT) break;   // the smallest is the floor
        bool fits = true;
        for (uint8_t k = 0; k < roomCount; ++k) {
            const Room& r = rooms[k];
            /* Room for the subtitle under it in landscape; in portrait the
             * icon above and two subtitle lines below share the tile. */
            if (r.tall ? s.height() > r.tileH / 4 : s.height() + 8 + 12 > r.tileH) fits = false;
        }
        tft.setTextSize(s.size);
        for (uint8_t i = 0; fits && i < total; ++i) {
            const AppDefinition& e = host.launcherEntry(i);
            for (uint8_t k = 0; k < roomCount; ++k) {
                const Room& r = rooms[k];
                if (tft.textWidth(Lang::tr(e.title()), s.font) > r.textW) {
                    fits = false;
                    titleHeldBy = e.id();
                    break;
                }
            }
        }
        if (fits) break;
    }
    out.title = TITLES[ti < TITLE_COUNT ? ti : TITLE_COUNT - 1];

    const char* subHeldBy = nullptr;
    uint8_t si = 0;
    for (; si < SUB_COUNT; ++si) {
        const TextStyle s = SUBS[si];
        if (si + 1 == SUB_COUNT) break;
        bool fits = true;
        for (uint8_t k = 0; k < roomCount; ++k) {
            const Room& r = rooms[k];
            /* The title and two subtitle lines; in landscape 4px between
             * them and 8px clear of the tile's edges, as drawn. */
            const int16_t need = r.tall ? static_cast<int16_t>(out.title.height() + 2 * (s.height() + 2))
                                        : static_cast<int16_t>(out.title.height() + 4 +
                                                               2 * s.height() + 2 * s.size + 8);
            if (r.tall ? need > r.tileH * 52 / 100 : need > r.tileH) fits = false;
        }
        tft.setTextSize(s.size);
        for (uint8_t i = 0; fits && i < total; ++i) {
            const AppDefinition& e = host.launcherEntry(i);
            for (uint8_t k = 0; k < roomCount; ++k) {
                const Room& r = rooms[k];
                if (!subtitleFits(tft, Lang::tr(e.subtitle()), r.textW, true, s.font)) {
                    fits = false;
                    subHeldBy = e.id();
                    break;
                }
            }
        }
        if (fits) break;
    }
    out.sub = SUBS[si < SUB_COUNT ? si : SUB_COUNT - 1];
    tft.setTextSize(1);

    stylesKey_ = key;
    styles_ = out;
    const uint32_t logKey = (static_cast<uint32_t>(w) << 16) ^ static_cast<uint32_t>(h) ^ total ^ (own ? 0x8000U : 0U) ^
                            (static_cast<uint32_t>(Lang::current()) << 12);
    if (logKey != loggedScaleKey_) {
        loggedScaleKey_ = logKey;
        Serial.printf("[launcher] %dx%d%s: titles font %u x%u%s%s, subtitles font %u x%u%s%s\n",
                      static_cast<int>(w), static_cast<int>(h), own ? " (this way up only)" : "",
                      static_cast<unsigned>(out.title.font), static_cast<unsigned>(out.title.size),
                      titleHeldBy ? ", held by " : "", titleHeldBy ? titleHeldBy : "",
                      static_cast<unsigned>(out.sub.font), static_cast<unsigned>(out.sub.size),
                      subHeldBy ? ", held by " : "", subHeldBy ? subHeldBy : "");
    }
    return out;
}
