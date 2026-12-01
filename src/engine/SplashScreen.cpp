// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SplashScreen.h"

#include "BoardConfig.h"
#include "engine/AppRegistry.h"
#include "ui/LauncherIcons.h"
#include "ui/ScaledRenderer.h"

namespace {
/* The stack, top down under the top bar: the icon on its tile, the title,
 * the subtitle, the bar, the hint -- with the same gap above the tile,
 * between the tile and the title, the subtitle and the bar, the bar and the
 * hint, and below the hint. Laid out against the surface it is given: the
 * 320x240 game canvas for most games, the panel itself for one that follows
 * the owner's orientation. */
constexpr int16_t ICON_SPAN = 36;      // a launcher icon is drawn within +/-18
constexpr int16_t TILE_PER_SCALE = 44; // the icon plus 4px of tile each side, per scale
constexpr int16_t TITLE_H = 26;        // font 4
constexpr int16_t TITLE_SUB_GAP = 6;
constexpr int16_t SUB_H = 16;          // font 2
constexpr int16_t BAR_H = 6;
constexpr int16_t HINT_H = 8;          // font 1
constexpr int16_t MIN_GAP = 8;
constexpr int16_t TEXT_H = TITLE_H + TITLE_SUB_GAP + SUB_H + BAR_H + HINT_H;
static_assert(ICON_SPAN < TILE_PER_SCALE, "the icon must sit inside its tile");

struct Layout {
    uint8_t scale;      // the icon's, whole numbers only (see the launcher's tiles)
    int16_t cx;         // a multiple of scale, so the icon centres exactly
    int16_t tileY, tile;
    int16_t titleY, subY, barY, hintY;
    int16_t barX, barW;
};

Layout layoutFor(int16_t w, int16_t h) {
    const int16_t top = TOP_BAR_HEIGHT;
    const int16_t room = static_cast<int16_t>(h - top);
    Layout l{};
    l.scale = 1;
    for (uint8_t s = 4; s > 1; --s) {
        const int16_t tile = static_cast<int16_t>(TILE_PER_SCALE * s);
        if (tile + TEXT_H + 5 * MIN_GAP <= room && tile + 2 * MIN_GAP <= w) {
            l.scale = s;
            break;
        }
    }
    l.tile = static_cast<int16_t>(TILE_PER_SCALE * l.scale);
    const int16_t gap = static_cast<int16_t>(
        max<int16_t>(4, (room - l.tile - TEXT_H) / 5));
    l.cx = static_cast<int16_t>((w / 2) / l.scale * l.scale);
    l.tileY = static_cast<int16_t>(top + gap);
    l.titleY = static_cast<int16_t>(l.tileY + l.tile + gap);
    l.subY = static_cast<int16_t>(l.titleY + TITLE_H + TITLE_SUB_GAP);
    l.barY = static_cast<int16_t>(l.subY + SUB_H + gap);
    l.hintY = static_cast<int16_t>(l.barY + BAR_H + gap);
    l.barW = static_cast<int16_t>(min<int16_t>(200, w - 80));
    l.barX = static_cast<int16_t>((w - l.barW) / 2);
    return l;
}

/* The canvas is the smallest surface this is drawn on: the icon at twice its
 * launcher size must fit there with every gap at its minimum. */
static_assert(TILE_PER_SCALE * 2 + TEXT_H + 5 * MIN_GAP <= GAME_CANVAS_HEIGHT - TOP_BAR_HEIGHT,
              "the splash would not fit the game canvas with the icon doubled");

/* One line, centred, in the largest of two fonts that fits it whole. */
void drawCentred(Ui::Renderer& tft, const char* text, int16_t cx, int16_t y, int16_t w,
                 uint8_t font, uint8_t smaller, uint16_t ink) {
    if (tft.textWidth(text, font) > w) {
        font = smaller;
    }
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(ink, Ui::bg());
    tft.drawString(text, cx, y, font);
    tft.setTextDatum(TL_DATUM);
}
}  // namespace

const char* SplashScreen::title() const {
    return app_ != nullptr ? app_->title() : "";
}

void SplashScreen::begin(GameHost& host) {
    (void)host;
    startMs_ = millis();
    barDrawn_ = 0;
    done_ = false;
    markFullDirty();
}

void SplashScreen::update(GameHost& host, const TouchPoint& touch) {
    (void)host;
    if (touch.justPressed || millis() - startMs_ >= SHOW_MS) {
        done_ = true;
        return;
    }
    markDirty();    // the bar moves on
}

void SplashScreen::renderStatic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = static_cast<int16_t>(tft.width());
    const Layout l = layoutFor(w, static_cast<int16_t>(tft.height()));
    Ui::clear(tft);
    host.drawTopBar(title());
    if (app_ == nullptr) {
        return;
    }

    /* The icon on the colour its tile has in the launcher's first column,
     * scaled by a whole number so its strokes stay even. */
    const uint16_t fill = Ui::tileFill(static_cast<uint8_t>(app_->launcherIndex() % 3));
    const int16_t tileX = static_cast<int16_t>(l.cx - l.tile / 2);
    tft.fillRoundRect(tileX, l.tileY, l.tile, l.tile, static_cast<int16_t>(l.tile / 8), fill);
    Ui::ScaledRenderer icon{tft};
    icon.setScale(static_cast<float>(l.scale), static_cast<float>(l.scale));
    const int16_t cy = static_cast<int16_t>((l.tileY + l.tile / 2) / l.scale);
    drawLauncherIcon(icon, app_->icon(), Rect{}, fill, static_cast<int16_t>(l.cx / l.scale), cy);

    const int16_t textW = static_cast<int16_t>(w - 16);
    drawCentred(tft, app_->title(), l.cx, l.titleY, textW, 4, 2, Ui::text());
    drawCentred(tft, app_->subtitle(), l.cx, l.subY, textW, 2, 1, Ui::muted());
    drawCentred(tft, "Tap to start", l.cx, l.hintY, textW, 1, 1, Ui::muted());

    tft.fillRoundRect(l.barX, l.barY, l.barW, BAR_H, BAR_H / 2, Ui::surface());
    tft.drawRoundRect(l.barX, l.barY, l.barW, BAR_H, BAR_H / 2, Ui::outline());
    barDrawn_ = 0;
}

/* The bar only grows, so each frame overdraws the filled part a little
 * longer: nothing is erased. */
void SplashScreen::renderDynamic(GameHost& host) {
    Ui::Renderer& tft = host.display();
    const Layout l = layoutFor(static_cast<int16_t>(tft.width()), static_cast<int16_t>(tft.height()));
    const uint32_t elapsed = min<uint32_t>(SHOW_MS, millis() - startMs_);
    const int16_t want = static_cast<int16_t>(
        max<int32_t>(BAR_H, static_cast<int32_t>(l.barW) * static_cast<int32_t>(elapsed) / SHOW_MS));
    if (want <= barDrawn_) {
        return;
    }
    tft.fillRoundRect(l.barX, l.barY, want, BAR_H, BAR_H / 2, Ui::accent());
    barDrawn_ = want;
}
