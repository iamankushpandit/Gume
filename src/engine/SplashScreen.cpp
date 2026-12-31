// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "SplashScreen.h"

#include <string.h>

#include "AppVersion.h"
#include "BoardConfig.h"
#include "engine/AppRegistry.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/Stops.h"
#include "ui/LauncherIcons.h"
#include "ui/ScaledRenderer.h"

namespace {
/* The stack, top down under the top bar: the icon on its tile, the title,
 * the subtitle, the bar, the hint, the footer -- with the same gap above the
 * tile, between the tile and the title, the subtitle and the bar, the bar
 * and the hint, the hint and the footer, and below the footer. Laid out against the surface it is given: the
 * 320x240 game canvas for most games, the panel itself for one that follows
 * the owner's orientation. */
constexpr int16_t ICON_SPAN = 36;      // a launcher icon is drawn within +/-18
constexpr int16_t TILE_PER_SCALE = 44; // the icon plus 4px of tile each side, per scale
constexpr int16_t TITLE_H = 26;        // font 4
constexpr int16_t TITLE_SUB_GAP = 6;
constexpr int16_t SUB_H = 16;          // font 2
constexpr int16_t BAR_H = 6;
constexpr int16_t HINT_H = 8;          // font 1
constexpr int16_t FOOT_H = 16;         // the small wordmark (Ui::Logo::WordSmall)
constexpr int16_t GAPS = 6;
constexpr int16_t MIN_GAP = 6;
constexpr int16_t TEXT_H = TITLE_H + TITLE_SUB_GAP + SUB_H + BAR_H + HINT_H + FOOT_H;
static_assert(ICON_SPAN < TILE_PER_SCALE, "the icon must sit inside its tile");

struct Layout {
    uint8_t scale;      // the icon's, whole numbers only (see the launcher's tiles)
    int16_t cx;         // a multiple of scale, so the icon centres exactly
    int16_t tileY, tile;
    int16_t titleY, subY, barY, hintY, footY;
    int16_t barX, barW;
};

Layout layoutFor(int16_t w, int16_t h) {
    const int16_t top = TOP_BAR_HEIGHT;
    const int16_t room = static_cast<int16_t>(h - top);
    Layout l{};
    l.scale = 1;
    for (uint8_t s = 4; s > 1; --s) {
        const int16_t tile = static_cast<int16_t>(TILE_PER_SCALE * s);
        if (tile + TEXT_H + GAPS * MIN_GAP <= room && tile + 2 * MIN_GAP <= w) {
            l.scale = s;
            break;
        }
    }
    l.tile = static_cast<int16_t>(TILE_PER_SCALE * l.scale);
    const int16_t gap = static_cast<int16_t>(
        max<int16_t>(4, (room - l.tile - TEXT_H) / GAPS));
    l.cx = static_cast<int16_t>((w / 2) / l.scale * l.scale);
    l.tileY = static_cast<int16_t>(top + gap);
    l.titleY = static_cast<int16_t>(l.tileY + l.tile + gap);
    l.subY = static_cast<int16_t>(l.titleY + TITLE_H + TITLE_SUB_GAP);
    l.barY = static_cast<int16_t>(l.subY + SUB_H + gap);
    l.hintY = static_cast<int16_t>(l.barY + BAR_H + gap);
    l.footY = static_cast<int16_t>(l.hintY + HINT_H + gap);
    l.barW = static_cast<int16_t>(min<int16_t>(200, w - 80));
    l.barX = static_cast<int16_t>((w - l.barW) / 2);
    return l;
}

/* The canvas is the smallest surface this is drawn on: the icon at twice its
 * launcher size must fit there with every gap at its minimum. */
static_assert(TILE_PER_SCALE * 2 + TEXT_H + GAPS * MIN_GAP <= GAME_CANVAS_HEIGHT - TOP_BAR_HEIGHT,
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
/* The hint, and the game's own version before it on the same row (issue
 * 191): "Version 2 . Tap to start", centred as one, both in the muted
 * Caption, with a dot between them. The canvas has no room for a row more --
 * the static_assert above holds every other row to it -- and the hint's row
 * is the only one with room beside it. A game from a card that states no
 * version has the hint alone. Where the two do not fit side by side, the
 * hint gives way first. */
constexpr int16_t VERSION_GAP = 12;   // the dot and the air either side of it
void drawHintRow(Ui::Renderer& tft, uint8_t version, bool firstVersion, int16_t cx, int16_t y, int16_t w) {
    const char* hint = Lang::tr("Tap to start");
    const uint16_t ink = Ui::muted();
    tft.setTextColor(ink, Ui::bg());
    if (version == 0) {
        tft.setTextDatum(TC_DATUM);
        tft.drawString(hint, cx, y, Ui::Type::Caption);
        tft.setTextDatum(TL_DATUM);
        return;
    }
    char number[4];
    snprintf(number, sizeof(number), "%u", static_cast<unsigned>(version));
    char said[32];
    if (firstVersion) {
        LangText::copy(said, sizeof(said), Lang::tr("First version"));
    } else {
        snprintf(said, sizeof(said), Lang::tr("Version %s"), number);
    }
    const int16_t vw = static_cast<int16_t>(tft.textWidth(said, Ui::Type::Caption));
    const int16_t room = static_cast<int16_t>(w - vw - VERSION_GAP);
    char shown[64];
    Ui::fitInto(tft, hint, shown, sizeof(shown), room, Ui::Type::Caption);
    const int16_t hw = static_cast<int16_t>(tft.textWidth(shown, Ui::Type::Caption));
    const int16_t x0 = static_cast<int16_t>(cx - (vw + VERSION_GAP + hw) / 2);
    tft.setTextDatum(TL_DATUM);
    tft.drawString(said, x0, y, Ui::Type::Caption);
    tft.fillCircle(static_cast<int16_t>(x0 + vw + VERSION_GAP / 2),
                   static_cast<int16_t>(y + Ui::Type::height(Ui::Type::Caption) / 2 - 1), 1, ink);
    tft.drawString(shown, static_cast<int16_t>(x0 + vw + VERSION_GAP), y, Ui::Type::Caption);
}

/* The trade mark sign, drawn: the panel's smallest font is eight pixels,
 * which made a "TM" as tall as the name it qualifies. Five rows, small and
 * raised as the sign is set in print. tools/gen_screens.py draws the same
 * bits (SPLASH_TM). The copyright sign is Ui::drawCopyright()'s. */
constexpr int16_t TM_W = 9, TM_H = 5;
constexpr uint8_t TM_BITS[TM_H][2] = {
    {0xE8, 0x80}, {0x4D, 0x80}, {0x4A, 0x80}, {0x48, 0x80}, {0x48, 0x80},
};

/* The product's mark with its trade mark sign, then the copyright, as one
 * centred row in the muted ink. The small wordmark is too small for the
 * generator's own sign (gen_logo_mask.py leaves it off under TM_MIN_PX), so
 * the sign is drawn here, level with the top of the mark. The sign is on
 * the product's name and never on a game's: most game names are words
 * anyone may use. */
void drawFooter(Ui::Renderer& tft, int16_t cx, int16_t y) {
    const int16_t markW = Ui::logoWidth(Ui::Logo::WordSmall);
    const int16_t markH = Ui::logoHeight(Ui::Logo::WordSmall);
    const int16_t x0 = static_cast<int16_t>(cx - (markW + 1 + TM_W + 8 + Ui::copyrightWidth(tft)) / 2);
    const uint16_t ink = Ui::muted();
    Ui::drawLogo(tft, static_cast<int16_t>(x0 + Ui::logoCentre(Ui::Logo::WordSmall)),
                 static_cast<int16_t>(y + markH / 2), ink, Ui::Logo::WordSmall);
    /* The signs in the platform's typeface where it has one (the Linux
     * build), so on a tablet they are as smooth as the name beside them;
     * the masks on a board, where they are drawn for those very pixels. */
    const int16_t tmX = static_cast<int16_t>(x0 + markW + 1);
    if (!tft.drawLettersArt("TM", tmX, static_cast<float>(y + 1), TM_H, ink)) {
        tft.drawMask(tmX, static_cast<int16_t>(y + 1), &TM_BITS[0][0], TM_W, TM_H, 2, ink);
    }
    const int16_t textY = static_cast<int16_t>(y + (markH - 8) / 2 + 1);
    Ui::drawCopyright(tft, static_cast<int16_t>(x0 + markW + 1 + TM_W + 8), textY, ink, Ui::bg());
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
    const Rect tile{tileX, l.tileY, l.tile, l.tile};
    tft.fillRoundRect(tile.x, tile.y, tile.w, tile.h, static_cast<int16_t>(l.tile / 8), fill);
    /* The tile is the card's one stop for the d-pad (issue 179): outlined in
     * its own colour, so nothing changes on the panel, and named, so with
     * keys the ring comes up on it. OK on it is a press on the card, which
     * starts the game. With nothing of its own the ring was on the header's
     * first control, and OK opened Settings or went Home. */
    tft.drawRoundRect(tile.x, tile.y, tile.w, tile.h, static_cast<int16_t>(l.tile / 8), fill);
    Ui::setNextStop(tft, tile);
    Ui::ScaledRenderer icon{tft};
    icon.setScale(static_cast<float>(l.scale), static_cast<float>(l.scale));
    const int16_t cy = static_cast<int16_t>((l.tileY + l.tile / 2) / l.scale);
    drawLauncherIcon(icon, app_->icon(), Rect{}, fill, static_cast<int16_t>(l.cx / l.scale), cy);

    const int16_t textW = static_cast<int16_t>(w - 16);
    drawCentred(tft, Lang::tr(app_->title()), l.cx, l.titleY, textW, 4, 2, Ui::text());
    drawCentred(tft, Lang::tr(app_->subtitle()), l.cx, l.subY, textW, 2, 1, Ui::muted());
    drawHintRow(tft, app_->version(), app_->firstVersion(), l.cx, l.hintY, textW);
    drawFooter(tft, l.cx, l.footY);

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
