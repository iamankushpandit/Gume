// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include <string.h>
#include "hal/LauncherText.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/LauncherIconArt.h"
#include "ui/LauncherIcons.h"
#include "ui/ScaledRenderer.h"
#include "ui/TileText.h"
#if GUME_CARD_GAMES
#include "wasm/SdMark.h"
#include "wasm/WasmShelf.h"
#endif

/* What goes inside one launcher tile: its icon, title and subtitle, in either
 * orientation. Split out of AppRuntimeLauncher.cpp, which keeps the grid, the
 * paging and the input; this file only decides how one entry is laid out in
 * the rect it is given, and draws over a fill the caller has already put down. */

namespace {
constexpr size_t LABEL_MAX = 64;   // bytes: a Hindi subtitle's are about twice its letters

/* Break `source` at a space into two lines that each fit `maxW`, keeping the
 * first line as long as it can be. False when there is no such break -- a
 * single word too wide for the tile, or text that needs three lines. */
bool splitIntoTwoLines(Ui::Renderer& tft, const char* source, char* first, char* second,
                       size_t cap, int16_t maxW, uint8_t font) {
    if (cap == 0 || source == nullptr) {
        return false;
    }
    LangText::copy(first, cap, source);
    for (size_t i = strlen(first); i-- > 1;) {
        if (first[i] != ' ') {
            continue;
        }
        first[i] = '\0';
        if (tft.textWidth(first, font) > maxW) {
            first[i] = ' ';
            continue;
        }
        // The shortest second line there can be; if this misses, all do.
        LangText::copy(second, cap, first + i + 1);
        return tft.textWidth(second, font) <= maxW;
    }
    return false;
}
}

bool LauncherApp::subtitleFits(Ui::Renderer& tft, const char* text, int16_t textW, bool wrap,
                               uint8_t font) {
    if (text == nullptr || tft.textWidth(text, font) <= textW) {
        return true;
    }
    char first[LABEL_MAX];
    char second[LABEL_MAX];
    return wrap && strlen(text) < sizeof(first) &&
           splitIntoTwoLines(tft, text, first, second, sizeof(first), textW, font);
}

void LauncherApp::drawTileContents(Ui::Renderer& tft, const AppDefinition& entry,
                                   const Rect& r, uint16_t fill, bool tall,
                                   TextStyle title, TextStyle sub, bool wrapSubtitles,
                                   uint8_t wideLines) {
    /* Place the contents as fractions of the tile, and scale them with it.
     *
     * These offsets used to be constants -- icon at r.x + 24, title at
     * r.y + 17 -- which described the old 145x46 tile and nothing else.
     * Once the grid started dividing the real panel, the tiles grew and
     * their contents stayed put in the top-left corner of them, which
     * looked worse than the un-scaled grid had: a big empty box with small
     * writing in it. The fractions below are the old constants divided by
     * the old tile size, so the 2.8-inch board gets what it always got.
     *
     * The text scale is the whole reason this board is here. A larger
     * panel that renders the same small label is no easier for the players
     * this is meant to serve; the tile has to carry bigger writing, not
     * just more space around it. */
    const float sx = static_cast<float>(r.w) / (tall ? 108.0f : 145.0f);
    const float sy = static_cast<float>(r.h) / (tall ? 96.0f : 46.0f);
    const float s = sx < sy ? sx : sy;

    /* Two sizes, each the same on every tile and in both orientations
     * (chooseStyles()). */

    /* Icons scale by WHOLE numbers only, or not at all.
     *
     * The tile grows by a fraction -- about 1.37 in portrait here -- and
     * feeding that to the icon art was wrong. These are drawn shapes, not
     * bitmaps, but they are built from small integers: 1px strokes, a 17px
     * radius, triangle vertices a dozen pixels from centre. Multiply those
     * by 1.37 and each rounds independently: strokes land on 1px in one
     * place and 2px in another, outlines lose corners, and any lettering
     * inside stays 1x while its box grows. Tic-Tac-Toe came through it
     * intact because its features are coarse -- a 34px plate and 30px
     * strokes have room to absorb a rounding error -- which is exactly why
     * it looked fixed while the detailed icons did not.
     *
     * So: an integer multiple when one fits, otherwise native size, and
     * centred in the tile either way. The same rule the flags follow. A
     * crisp icon in a roomy tile reads better than a smeared one that
     * fills it. */
    /* And in proportion to the writing: doubled only beside a title of 24px
     * or more, so an icon is never twice its title's weight on one screen
     * and half of it on the next. Both follow chooseStyles(), which is the
     * same in both orientations, so the icon is too. */
    /* Where the writing is sized to the orientation up now (the Android
     * tablets) a landscape icon is NOT doubled to go with the larger title:
     * tried on the Portal+, a doubled icon filled its tile edge to edge and
     * the owner found the whole tile too big. The writing one step up beside
     * the icon as it was is the proportion wanted. */
    const bool keepIcon = !tall && LauncherText::perOrientation();
    const uint8_t iconScale = (title.height() >= 24 && s >= 1.6f && !keepIcon) ? 2 : 1;
    Ui::ScaledRenderer icon{tft};
    icon.setScale(static_cast<float>(iconScale), static_cast<float>(iconScale));

    /* Room for the longest subtitle whole. At 24 a 29-character subtitle
     * was cut before it was measured, and the split then put its first 23
     * characters on one line and nothing on the other. */
    char label[LABEL_MAX];
    const char* const titleText = Lang::tr(entry.title());
    const char* const subtitle = Lang::tr(entry.subtitle());
    if (tall) {
        const int16_t cxT = static_cast<int16_t>(r.x + r.w / 2);
        /* With wrapping on, the title sits one subtitle line higher on
         * EVERY tile, whether its own subtitle wraps or not. A grid
         * implies its cells are alike -- titles at two heights on one page
         * would read as a fault, and would jump as pages turn. */
        const int16_t textW = static_cast<int16_t>(r.w - 6);   // chooseStyles() measures against the same
        /* The rows are TileText's, which the host test holds to every panel
         * and every language. A Hindi line already carries room above and
         * below it for its vowel signs; two pixels more a line is two the
         * title needs. */
        const TileText::Line titleLine = title.line();
        const TileText::Line subLine = sub.line();
        const int16_t subPitch = TileText::pitch(subLine, sub.size);
        const TileText::UprightRows rows = TileText::uprightRows(
            titleLine, subLine, sub.size, r.y, r.h,
            static_cast<int16_t>(LauncherIconArt::ICON_HALF * iconScale));
        const int16_t subY = rows.sub2;
        const int16_t titleY = static_cast<int16_t>(rows.title + (wrapSubtitles ? 0 : subPitch));
        const int16_t iconY = rows.icon;
        drawLauncherIcon(icon, entry.icon(), r, fill,
                         static_cast<int16_t>(cxT / iconScale),
                         static_cast<int16_t>(iconY / iconScale));
        /* THE INK FOLLOWS THE FILL, which the theme chose. A fixed
         * white here is how Classic drew white labels on light grey tiles
         * at 1.3:1 and Pocket on pale green at 2.6:1 -- unreadable, and
         * unreadable only on the themes nobody screenshots. */
        tft.setTextColor(Ui::onFill(fill), fill);
        tft.setTextDatum(MC_DATUM);
        tft.setTextSize(title.size);
        Ui::shortenInto(tft, titleText, label, sizeof(label), textW, title.font);
        tft.drawString(label, cxT, titleY, title.font);
        tft.setTextSize(sub.size);
        tft.setTextColor(Ui::onFillSoft(fill), fill);
        char second[sizeof(label)];
        if (!wrapSubtitles) {
            Ui::shortenInto(tft, subtitle, label, sizeof(label), textW, sub.font);
            tft.drawString(label, cxT, subY, sub.font);
        } else if (tft.textWidth(subtitle, sub.font) > textW &&
                   splitIntoTwoLines(tft, subtitle, label, second,
                                     sizeof(label), textW, sub.font)) {
            tft.drawString(label, cxT, static_cast<int16_t>(subY - subPitch), sub.font);
            tft.drawString(second, cxT, subY, sub.font);
        } else {
            /* One line, centred in the two-line block. Cut with a dot if
             * even wrapping could not save it, so a clipped word never
             * passes for a whole one. */
            Ui::shortenInto(tft, subtitle, label, sizeof(label), textW, sub.font);
            const size_t kept = strlen(label);
            if (kept > 1 && kept < strlen(subtitle)) {
                strcpy(label + LangText::safeLength(label, kept - 1), ".");
            }
            tft.drawString(label, cxT, static_cast<int16_t>(subY - subPitch / 2), sub.font);
        }
        tft.setTextSize(1);
    } else {
        /* Everything hangs off the tile's own centre line.
         *
         * The first version kept the old proportions -- icon at 0.478 of
         * the height, title at 0.37, subtitle at 0.74 -- which were fine
         * in a 46px tile and drift visibly in a 69px one: the pair sits
         * low, and the icon a shade above it, so nothing lines up with
         * anything. Measuring the text block from the middle outwards
         * keeps it centred at any tile height, and puts the icon on the
         * same line rather than near it. */
        const int16_t midY = static_cast<int16_t>(r.y + r.h / 2);
        const int16_t iconX = static_cast<int16_t>(r.x + r.w * 0.18f);
        drawLauncherIcon(icon, entry.icon(), r, fill,
                         static_cast<int16_t>(iconX / iconScale),
                         static_cast<int16_t>(midY / iconScale));

        /* The title, 4px, then the subtitle's two lines, as one block
         * centred on the tile's middle, so the gap between them does not
         * grow with the tile. Like portrait, the block is laid out for two
         * lines on EVERY tile -- titles at two heights on one page would
         * read as a fault -- and a one-line subtitle sits in the middle of
         * its two. */
        /* Where a tall language's block of two is taller than the tile --
         * Hindi on a 240px panel -- the whole launcher takes one line of
         * subtitle, and where even that is, the title alone
         * (TileText::wideLines(), asked once by chooseStyles()). */
        const TileText::Line titleLine = title.line();
        const TileText::Line subLine = sub.line();
        const int16_t subPitch = TileText::pitch(subLine, sub.size);
        const TileText::WideRows rows = TileText::wideRows(titleLine, subLine, sub.size, wideLines, r.h);
        const int16_t titleY = static_cast<int16_t>(r.y + rows.title);
        const int16_t firstY = static_cast<int16_t>(r.y + rows.sub1);
        const int16_t textX = static_cast<int16_t>(r.x + r.w * 0.34f);
        const int16_t textW = static_cast<int16_t>(r.w - (r.x + r.w * 0.34f - r.x) - 4);
#if GUME_CARD_GAMES
        /* The card mark sits in the top right corner, at the title's height:
         * a title from the card stops short of it. */
        const int16_t titleW = WasmShelf::onCard(entry)
            ? static_cast<int16_t>(textW - SdMark::W - 6) : textW;
#else
        const int16_t titleW = textW;
#endif

        /* THE INK FOLLOWS THE FILL, which the theme chose. A fixed
         * white here is how Classic drew white labels on light grey tiles
         * at 1.3:1 and Pocket on pale green at 2.6:1 -- unreadable, and
         * unreadable only on the themes nobody screenshots. */
        tft.setTextColor(Ui::onFill(fill), fill);
        tft.setTextDatum(ML_DATUM);
        tft.setTextSize(title.size);
        Ui::shortenInto(tft, titleText, label, sizeof(label), titleW, title.font);
        tft.drawString(label, textX, titleY, title.font);
        tft.setTextSize(sub.size);
        tft.setTextColor(Ui::onFillSoft(fill), fill);
        char second[sizeof(label)];
        if (wideLines == 0) {
            // The title alone: nothing of the subtitle fits.
        } else if (wideLines == 2 && wrapSubtitles && tft.textWidth(subtitle, sub.font) > textW &&
                   splitIntoTwoLines(tft, subtitle, label, second, sizeof(label), textW, sub.font)) {
            tft.drawString(label, textX, firstY, sub.font);
            tft.drawString(second, textX, static_cast<int16_t>(firstY + subPitch), sub.font);
        } else {
            Ui::shortenInto(tft, subtitle, label, sizeof(label), textW, sub.font);
            const size_t kept = strlen(label);
            if (kept > 1 && kept < strlen(subtitle)) {
                strcpy(label + LangText::safeLength(label, kept - 1), ".");
            }
            /* In a block laid out for two, a line of one sits in the middle
             * of the two; in a block of one it is that line. */
            tft.drawString(label, textX,
                           static_cast<int16_t>(wideLines == 2 ? firstY + subPitch / 2 : firstY),
                           sub.font);
        }
        tft.setTextSize(1);
    }
#if GUME_CARD_GAMES
    /* SPIKE: what this tile opens comes from the card, not the firmware. */
    if (WasmShelf::onCard(entry)) {
        SdMark::draw(tft, static_cast<int16_t>(r.x + r.w - SdMark::W - 5), static_cast<int16_t>(r.y + 5),
                     Ui::onFill(fill), fill, true, false);
    }
#endif
}
