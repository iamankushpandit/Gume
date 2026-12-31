// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "ModeCards.h"
#include "Lang.h"
#include "Type.h"

#include <stdio.h>

namespace Ui {
namespace {
constexpr int16_t ROUND = 6;                // the bevel starts 4 in, clear of the corner
constexpr int16_t EDGE = 5;                // from the words to the card's side
constexpr uint8_t LINES = 2;               // the most the short line is wrapped to
/* Where a card's words go: under its picture, or right of it. */
Rect wordsRect(const Rect& card, const Rect& picture) {
    if (card.h > card.w) {
        const int16_t y = static_cast<int16_t>(picture.y + picture.h + 4);
        return Rect{static_cast<int16_t>(card.x + EDGE), y, static_cast<int16_t>(card.w - 2 * EDGE),
                    static_cast<int16_t>(card.y + card.h - 4 - y)};
    }
    const int16_t x = static_cast<int16_t>(picture.x + picture.w + 9);
    return Rect{x, static_cast<int16_t>(card.y + 4), static_cast<int16_t>(card.x + card.w - EDGE - x),
                static_cast<int16_t>(card.h - 8)};
}
}  // namespace

bool modeCardsLarge(Renderer& tft, const ModeCard* cards, uint8_t count, const Rect& card, const Rect& picture) {
    const int16_t w = wordsRect(card, picture).w;
    for (uint8_t i = 0; i < count; ++i) {
        if (tft.textWidth(Lang::tr(cards[i].name), Type::Display) > w ||
            tft.textWidth(Lang::tr(cards[i].line), Type::Text) > w) return false;
    }
    return true;
}

void drawModeCard(Renderer& tft, const Rect& card, const ModeCard& mode, const Rect& picture, bool large) {
    const uint16_t fill = panel();
    const uint16_t edge = mode.last ? seenOn(accent(), bg()) : outline();
    /* Drawn as drawButton() draws, because that is how the selectors know a
     * button (ui/FocusRecorder.cpp, host/src/HostTftFocus.cpp): its shadow is
     * the fill just before its own, its size and a little down and right, and
     * its bevel is painted back when the ring leaves. The frame of the way
     * played last therefore goes first, and that card's shadow is in the
     * frame's colour, inside it. With the frame between the shadow and the
     * card, the card was no stop, and no key could choose that way again. */
    if (mode.last) tft.fillRoundRect(card.x - 2, card.y - 2, card.w + 4, card.h + 4, ROUND + 2, edge);
    if (mode.last) tft.fillRoundRect(card.x + 1, card.y + 1, card.w, card.h, ROUND, edge);
    else tft.fillRoundRect(card.x + 2, card.y + 3, card.w, card.h, ROUND, shade(bg(), 55));
    tft.fillRoundRect(card.x, card.y, card.w, card.h, ROUND, fill);
    tft.drawFastHLine(card.x + 4, card.y + 1, card.w - 8, shade(fill, 138));
    tft.drawFastHLine(card.x + 4, card.y + card.h - 2, card.w - 8, shade(fill, 68));
    tft.drawRoundRect(card.x, card.y, card.w, card.h, ROUND, edge);

    const Rect r = wordsRect(card, picture);
    const uint8_t nameRole = large ? Type::Display : Type::Text;
    const uint8_t lineRole = large ? Type::Text : Type::Caption;
    /* A tall language's lines carry their own air, and are twice as tall as a
     * Caption's cell: Hindi's two stood on each other at 10 rows apart. */
    const int16_t gap = Lang::tall() ? 0 : 2;
    const int16_t nameH = static_cast<int16_t>(Lang::lineHeight(nameRole) + gap);
    const int16_t step = static_cast<int16_t>(Lang::lineHeight(lineRole) + gap);
    const int16_t small = Lang::lineHeight(Type::Caption);
    char lines[LINES][WRAP_LINE_MAX];
    uint8_t n = wrapLines(tft, Lang::tr(mode.line), r.w, lineRole, lines, LINES);
    if (n > LINES) n = LINES;
    const bool centred = card.h > card.w;
    /* Under a picture the words start at one height on every card, and the
     * note comes after room for two lines, so that they stand level and the
     * room left over is at the foot. Beside one they are in the middle, and
     * the note is at the foot. */
    const int16_t noteH = static_cast<int16_t>(small + (Lang::tall() ? 0 : 5));
    const int16_t tall = static_cast<int16_t>(nameH + n * step + noteH);
    int16_t y = static_cast<int16_t>(centred ? r.y + (Lang::tall() ? 0 : 3) : r.y + (r.h > tall ? (r.h - tall) / 2 : 0));
    const int16_t foot = static_cast<int16_t>(r.y + r.h - small / 2 - 2);
    const int16_t after = static_cast<int16_t>(y + nameH + LINES * step + noteH / 2);
    const int16_t noteY = centred && after < foot ? after : foot;
    const int16_t x = centred ? static_cast<int16_t>(r.x + r.w / 2) : r.x;

    char text[WRAP_LINE_MAX];
    tft.setTextDatum(centred ? MC_DATUM : ML_DATUM);
    tft.setTextColor(Ui::text(), fill);
    fitInto(tft, Lang::tr(mode.name), text, sizeof(text), r.w, nameRole);
    tft.drawString(text, x, y + (nameH - gap) / 2, nameRole);
    y = static_cast<int16_t>(y + nameH);
    tft.setTextColor(onFillSoft(fill), fill);
    for (uint8_t i = 0; i < n; ++i) {
        fitInto(tft, lines[i], text, sizeof(text), r.w, lineRole);
        tft.drawString(text, x, y + i * step + step / 2, lineRole);
    }
    if (mode.level != 0) {
        snprintf(lines[0], sizeof(lines[0]), Lang::tr("Level %u"), static_cast<unsigned>(mode.level));
        fitInto(tft, lines[0], text, sizeof(text), r.w, Type::Caption);
        tft.setTextColor(Ui::text(), fill);
        tft.drawString(text, x, noteY, Type::Caption);
    }
    tft.setTextDatum(TL_DATUM);
}
}  // namespace Ui
