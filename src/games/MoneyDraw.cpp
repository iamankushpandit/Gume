// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MoneyGame.h"
#include "MoneyArt.h"
#include "MoneyLayout.h"
#include "ui/ClockArt.h"
#include "ui/Lang.h"
#include "ui/LangText.h"

#include <string.h>

using Lang::tr;

using namespace MoneyLayout;

/* Money's drawing: coins and notes, piles of them, amounts with their sign,
 * the picker, and the screen itself. The flow and the input are in
 * MoneyGame.cpp. */

namespace {

/* ---- amounts ---------------------------------------------------------
 *
 * An amount is its sign, drawn (ClockArt's stroked figures: the panel fonts
 * have none but the dollar), and its number in the font. "35c" and "40p"
 * carry their letter and no sign. */

/* The height of the font's figures, and a line as light as theirs. */
int16_t signHeight(uint8_t font) {
    return font >= 4 ? 17 : (font == 2 ? 10 : 7);
}
int16_t signWidth(uint8_t font) {
    return static_cast<int16_t>(signHeight(font) * 0.62f + 0.5f);
}

void drawSign(Ui::Renderer& tft, int16_t x, int16_t cy, uint8_t cur, uint8_t font, uint16_t ink,
              uint16_t bg) {
    const int16_t h = signHeight(font);
    const float weight = h * 0.105f > 1.1f ? h * 0.105f : 1.1f;
    const int16_t y = static_cast<int16_t>(cy - h / 2);
    ClockArt::drawGlyph(tft, x, y, signWidth(font), h, MC::currency(cur).sign, ink, bg, bg,
                        static_cast<int16_t>(y + h), weight);
}

/* A run of words and amounts on one line. `amount` < 0 is words alone. */
struct Part {
    const char* text;
    int32_t amount;
};

int16_t partWidth(Ui::Renderer& tft, uint8_t cur, const Part& p, uint8_t font) {
    if (p.amount < 0) return static_cast<int16_t>(tft.textWidth(p.text, font));
    char buf[16];
    const bool sign = MC::amountText(cur, static_cast<uint32_t>(p.amount), buf, sizeof(buf));
    return static_cast<int16_t>(tft.textWidth(buf, font) + (sign ? signWidth(font) + 2 : 0));
}

int16_t partsWidth(Ui::Renderer& tft, uint8_t cur, const Part* parts, uint8_t n, uint8_t font) {
    int16_t w = 0;
    for (uint8_t i = 0; i < n; ++i) w = static_cast<int16_t>(w + partWidth(tft, cur, parts[i], font));
    return w;
}

/* Centred on (cx, cy). */
void drawParts(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t cur, const Part* parts, uint8_t n,
               uint8_t font, uint16_t ink, uint16_t bg) {
    int16_t x = static_cast<int16_t>(cx - partsWidth(tft, cur, parts, n, font) / 2);
    ink = Ui::readOn(ink, bg);   // the answer's green, red and yellow, on any theme's ground
    tft.setTextColor(ink, bg);
    tft.setTextDatum(ML_DATUM);
    for (uint8_t i = 0; i < n; ++i) {
        if (parts[i].amount < 0) {
            tft.drawString(parts[i].text, x, cy, font);
            x = static_cast<int16_t>(x + tft.textWidth(parts[i].text, font));
            continue;
        }
        char buf[16];
        if (MC::amountText(cur, static_cast<uint32_t>(parts[i].amount), buf, sizeof(buf))) {
            drawSign(tft, x, cy, cur, font, ink, bg);
            x = static_cast<int16_t>(x + signWidth(font) + 2);
        }
        tft.setTextColor(ink, bg);
        tft.setTextDatum(ML_DATUM);
        tft.drawString(buf, x, cy, font);
        x = static_cast<int16_t>(x + tft.textWidth(buf, font));
    }
    tft.setTextDatum(TL_DATUM);
}

/* A translated sentence with amounts in it, as Parts: the format has one %s
 * where each drawn amount goes, so a translation puts the amount where its own
 * word order wants it rather than where English's pieces had it. */
struct Sentence {
    static constexpr uint8_t MAX_AMOUNTS = 2;
    char text[MAX_AMOUNTS + 1][96];
    Part parts[2 * MAX_AMOUNTS + 1];
    uint8_t n = 0;
};

void compose(Sentence& s, const char* format, const int32_t* amounts, uint8_t count) {
    s.n = 0;
    uint8_t texts = 0;
    uint8_t used = 0;
    const char* from = format;
    auto piece = [&](const char* to) {
        const size_t span = static_cast<size_t>(to - from);
        if (span == 0 || texts > Sentence::MAX_AMOUNTS) return;
        char* out = s.text[texts++];
        /* Cut short, a piece still ends between characters. */
        const size_t n = span < sizeof(s.text[0]) ? span : LangText::safeLength(from, sizeof(s.text[0]) - 1);
        memcpy(out, from, n);
        out[n] = '\0';
        s.parts[s.n++] = Part{out, -1};
    };
    const char* c = format;
    for (; *c != '\0'; ++c) {
        if (c[0] == '%' && c[1] == 's' && used < count && used < Sentence::MAX_AMOUNTS) {
            piece(c);
            s.parts[s.n++] = Part{nullptr, amounts[used++]};
            from = c + 2;
            ++c;
        }
    }
    piece(c);
}

void drawAmount(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t cur, uint32_t v, uint8_t font,
                uint16_t ink, uint16_t bg) {
    const Part p{nullptr, static_cast<int32_t>(v)};
    drawParts(tft, cx, cy, cur, &p, 1, font, ink, bg);
}

/* ---- coins and notes ------------------------------------------------- */

/* The largest font of the two that writes `text` within `room`. */
uint8_t fitFont(Ui::Renderer& tft, const char* text, int16_t room, uint8_t font) {
    return font > 1 && tft.textWidth(text, font) > room ? 1 : font;
}

void drawCoin(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t cur, uint8_t index, int16_t r,
              uint8_t font) {
    const MoneyArt::Piece& a = MoneyArt::piece(cur, index);
    tft.fillCircle(cx, cy, r, a.body);
    if (a.centre != 0) {
        tft.fillCircle(cx, cy, static_cast<int16_t>(r * 0.66f), a.centre);
    } else if (r > 8) {
        tft.drawCircle(cx, cy, static_cast<int16_t>(r - 3), MoneyArt::darker(a.body));
    }
    tft.drawCircle(cx, cy, r, MoneyArt::EDGE);
    char label[8];
    MC::pieceText(cur, index, label, sizeof(label));
    const uint16_t ground = a.centre != 0 ? a.centre : a.body;
    tft.setTextColor(MoneyArt::inkOn(ground), ground);
    tft.setTextDatum(MC_DATUM);
    if (a.hole) {
        /* The hole, and the value under it. */
        tft.fillCircle(cx, static_cast<int16_t>(cy - r / 4), static_cast<int16_t>(r / 4 > 2 ? r / 4 : 2),
                       Ui::surface());
        tft.drawString(label, cx, static_cast<int16_t>(cy + r / 2), 1);
    } else {
        tft.drawString(label, cx, cy, fitFont(tft, label, static_cast<int16_t>(2 * r - 4), font));
    }
    tft.setTextDatum(TL_DATUM);
}

/* A plain card in the note's colour, a frame inside it, a blank oval where
 * a portrait would be, and the value. */
void drawNote(Ui::Renderer& tft, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t cur, uint8_t index,
              uint8_t font) {
    const uint16_t fill = MoneyArt::piece(cur, index).body;
    tft.fillRoundRect(x, y, w, h, 3, fill);
    tft.drawRoundRect(x, y, w, h, 3, MoneyArt::EDGE);
    if (h > 14) {
        tft.drawRoundRect(static_cast<int16_t>(x + 2), static_cast<int16_t>(y + 2), static_cast<int16_t>(w - 4),
                          static_cast<int16_t>(h - 4), 2, MoneyArt::darker(fill));
    }
    const int16_t ovalW = w >= 50 ? 9 : 6;
    const int16_t ovalH = static_cast<int16_t>(h - 10);
    if (ovalH > 4) {
        const int16_t ox = static_cast<int16_t>(x + w - ovalW - 5);
        tft.fillRoundRect(ox, static_cast<int16_t>(y + 5), ovalW, ovalH, ovalW / 2, MoneyArt::lighter(fill));
        tft.drawRoundRect(ox, static_cast<int16_t>(y + 5), ovalW, ovalH, ovalW / 2, MoneyArt::darker(fill));
    }
    char label[8];
    MC::pieceText(cur, index, label, sizeof(label));
    tft.setTextColor(MoneyArt::inkOn(fill), fill);
    tft.setTextDatum(ML_DATUM);
    tft.drawString(label, static_cast<int16_t>(x + 5), static_cast<int16_t>(y + h / 2),
                   fitFont(tft, label, static_cast<int16_t>(w - ovalW - 12), font));
    tft.setTextDatum(TL_DATUM);
}

/* ---- piles ------------------------------------------------------------ */

struct PileStyle {
    int16_t r, pitch, rowPitch, noteW, noteH, gap;
    uint8_t font;
};

/* The box's own size, and a smaller one for a pile that does not fit it. */
PileStyle styleFor(int16_t radius, int16_t pitch, int16_t rowPitch, uint8_t font) {
    const int16_t noteW = static_cast<int16_t>(4 * radius + 14 < 62 ? 4 * radius + 14 : 62);
    const int16_t noteH = static_cast<int16_t>(2 * radius + 4 < 30 ? 2 * radius + 4 : 30);
    return PileStyle{radius, pitch, rowPitch, noteW, noteH, 6, font};
}
constexpr PileStyle COMPACT = {11, 28, 24, 40, 22, 4, 1};

struct PileShape {
    uint8_t notesPerRow, coinsPerRow, noteRows, coinRows;
    int16_t height;
};

PileShape shapeOf(const PileStyle& s, const Rect& box, uint8_t notes, uint8_t coins) {
    PileShape p{};
    p.notesPerRow = static_cast<uint8_t>((box.w - 8 + s.gap) / (s.noteW + s.gap));
    p.coinsPerRow = static_cast<uint8_t>(box.w / s.pitch);
    if (p.notesPerRow == 0) p.notesPerRow = 1;
    if (p.coinsPerRow == 0) p.coinsPerRow = 1;
    p.noteRows = static_cast<uint8_t>((notes + p.notesPerRow - 1) / p.notesPerRow);
    p.coinRows = static_cast<uint8_t>((coins + p.coinsPerRow - 1) / p.coinsPerRow);
    p.height = 0;
    if (p.noteRows > 0) p.height = static_cast<int16_t>(p.noteRows * s.noteH + (p.noteRows - 1) * s.gap);
    if (p.noteRows > 0 && p.coinRows > 0) p.height = static_cast<int16_t>(p.height + s.gap);
    if (p.coinRows > 0) p.height = static_cast<int16_t>(p.height + (p.coinRows - 1) * s.rowPitch + 2 * s.r);
    return p;
}

}   // namespace

/* The notes in rows over the coins, largest first as the course lays them
 * out. Built pieces come in the order they were pressed, so the two kinds
 * are walked separately. */
void MoneyGame::drawPile(Ui::Renderer& tft, const Rect& r, const uint8_t* pieces, uint8_t count,
                         int16_t rowPitch, int16_t radius, int16_t pitch, bool centred, uint8_t font) const {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::surface());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
    const uint8_t cur = round_.currency;
    uint8_t notes = 0;
    for (uint8_t i = 0; i < count; ++i) notes = static_cast<uint8_t>(notes + (MC::isNote(cur, pieces[i]) ? 1 : 0));
    const uint8_t coins = static_cast<uint8_t>(count - notes);
    PileStyle s = styleFor(radius, pitch, rowPitch, font);
    PileShape shape = shapeOf(s, r, notes, coins);
    if (shape.height > r.h - 6) {
        s = COMPACT;
        shape = shapeOf(s, r, notes, coins);
    }
    int16_t y = static_cast<int16_t>(centred || notes > 0 ? r.y + (r.h - shape.height) / 2 : r.y + 2);
    if (y < r.y + 2) y = static_cast<int16_t>(r.y + 2);

    uint8_t k = 0;
    for (uint8_t i = 0; i < count && notes > 0; ++i) {
        if (!MC::isNote(cur, pieces[i])) continue;
        const uint8_t row = static_cast<uint8_t>(k / shape.notesPerRow);
        const uint8_t col = static_cast<uint8_t>(k % shape.notesPerRow);
        const uint8_t inRow = static_cast<uint8_t>(
            notes - row * shape.notesPerRow < shape.notesPerRow ? notes - row * shape.notesPerRow : shape.notesPerRow);
        const int16_t rowW = static_cast<int16_t>(inRow * s.noteW + (inRow - 1) * s.gap);
        const int16_t left = centred ? static_cast<int16_t>(r.x + (r.w - rowW) / 2) : static_cast<int16_t>(r.x + 6);
        const int16_t ny = static_cast<int16_t>(y + row * (s.noteH + s.gap));
        if (ny + s.noteH <= r.y + r.h) {
            drawNote(tft, static_cast<int16_t>(left + col * (s.noteW + s.gap)), ny, s.noteW, s.noteH, cur, pieces[i],
                     s.noteH >= 24 ? 2 : 1);
        }
        ++k;
    }
    if (shape.noteRows > 0) y = static_cast<int16_t>(y + shape.noteRows * (s.noteH + s.gap));
    const int16_t top = static_cast<int16_t>(y + s.r);
    k = 0;
    for (uint8_t i = 0; i < count; ++i) {
        if (MC::isNote(cur, pieces[i])) continue;
        const uint8_t row = static_cast<uint8_t>(k / shape.coinsPerRow);
        const uint8_t col = static_cast<uint8_t>(k % shape.coinsPerRow);
        const uint8_t inRow = static_cast<uint8_t>(
            coins - row * shape.coinsPerRow < shape.coinsPerRow ? coins - row * shape.coinsPerRow : shape.coinsPerRow);
        const int16_t left = centred ? static_cast<int16_t>(r.x + (r.w - (inRow - 1) * s.pitch) / 2)
                                     : static_cast<int16_t>(r.x + s.pitch / 2 + 1);
        const int16_t cy = static_cast<int16_t>(top + row * s.rowPitch);
        if (cy + s.r <= r.y + r.h) {
            drawCoin(tft, static_cast<int16_t>(left + col * s.pitch), cy, cur, pieces[i], s.r, s.font);
        }
        ++k;
    }
}

void MoneyGame::drawOptions(Ui::Renderer& tft) const {
    const uint8_t font = layoutFor(tft.width(), tft.height()).optFont;
    for (uint8_t i = 0; i < 4; ++i) {
        uint16_t fill = BLUE;
        uint16_t text = TFT_WHITE;
        if (roundComplete_ && i == round_.correct) {
            fill = GREEN;
            text = TFT_BLACK;
        } else if (roundComplete_ && i == selected_) {
            fill = RED;
            text = TFT_BLACK;
        }
        const Rect r = optionRect(i, tft.width(), tft.height());
        Ui::drawButton(tft, r, "", fill, Ui::outline(), text, false, font);
        drawAmount(tft, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2), round_.currency,
                   round_.options[i], font, text, fill);
    }
}

void MoneyGame::drawMake(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const CoinStyle& c = l.makeCoins;
    drawPile(tft, l.makeBox, makeCoins_, makeCount_, l.makeRowPitch, c.radius, c.pitch, c.centred, c.font);
    const uint8_t cur = round_.currency;
    if (l.builtY == 0) {
        Sentence line;
        const int32_t amounts[2] = {round_.target, built_};
        compose(line, tr("Make %s   Built %s"), amounts, 2);
        drawParts(tft, static_cast<int16_t>(w / 2), l.makeLineY, cur, line.parts, line.n, l.makeLineFont, Ui::text(),
                  Ui::bg());
    } else {
        /* Portrait: the target large, what is built so far under it. */
        Sentence make;
        const int32_t target = round_.target;
        compose(make, tr("Make %s"), &target, 1);
        drawParts(tft, static_cast<int16_t>(w / 2), l.makeLineY, cur, make.parts, make.n, l.makeLineFont, Ui::text(),
                  Ui::bg());
        Sentence built;
        const int32_t sofar = built_;
        compose(built, tr("Built %s"), &sofar, 1);
        drawParts(tft, static_cast<int16_t>(w / 2), l.builtY, cur, built.parts, built.n, 2, Ui::muted(), Ui::bg());
    }

    const MC::Level& lv = MC::levelOf(cur, round_.level);
    for (uint8_t i = 0; i < lv.kinds; ++i) {
        const Rect r = trayRect(i, w, h);
        const uint8_t piece = static_cast<uint8_t>(lv.from + i);
        Ui::drawButton(tft, r, "", Ui::panel(), Ui::outline(), Ui::text(), false, 1);
        if (MC::isNote(cur, piece)) {
            const int16_t nh = static_cast<int16_t>(r.h - 12 < 26 ? r.h - 12 : 26);
            drawNote(tft, static_cast<int16_t>(r.x + 4), static_cast<int16_t>(r.y + (r.h - nh) / 2),
                     static_cast<int16_t>(r.w - 8), nh, cur, piece, 1);
        } else {
            drawCoin(tft, static_cast<int16_t>(r.x + r.w / 2), static_cast<int16_t>(r.y + r.h / 2), cur, piece,
                     l.trayCoins.radius, l.trayCoins.font);
        }
    }
    Ui::drawButton(tft, l.clear, tr("Clear"), Ui::surface(), Ui::outline(), Ui::text(), false, 2);
    const bool done = roundComplete_;
    Ui::drawButton(tft, l.done, tr("Done"), done ? GREEN : BLUE, Ui::outline(), done ? TFT_BLACK : TFT_WHITE, false, 2);
}

void MoneyGame::drawMore(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const CoinStyle& c = l.moreCoins;
    drawPile(tft, l.moreLeft, round_.a, round_.aCount, l.moreRowPitch, c.radius, c.pitch, c.centred, c.font);
    drawPile(tft, l.moreRight, round_.b, round_.bCount, l.moreRowPitch, c.radius, c.pitch, c.centred, c.font);
    for (uint8_t i = 0; i < 2; ++i) {
        uint16_t fill = BLUE;
        uint16_t text = TFT_WHITE;
        if (roundComplete_ && i == round_.more) {
            fill = GREEN;
            text = TFT_BLACK;
        } else if (roundComplete_ && i == selected_) {
            fill = RED;
            text = TFT_BLACK;
        }
        Ui::drawButton(tft, moreRect(i, w, h), i == 0 ? Lang::trc("a side", "Left") : Lang::trc("a side", "Right"), fill, Ui::outline(), text, false,
                       l.moreFont);
    }
}

/* How much change: the price on a tag, and what is paid as the pieces a
 * player hands over -- side by side in landscape, the tag over the pieces in
 * portrait. */
void MoneyGame::drawChange(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Rect card = layoutFor(w, h).card;
    const uint8_t cur = round_.currency;
    tft.fillRoundRect(card.x, card.y, card.w, card.h, 6, Ui::surface());
    tft.drawRoundRect(card.x, card.y, card.w, card.h, 6, Ui::outline());
    const bool side = card.w >= 240;
    const Rect tag = side ? Rect{static_cast<int16_t>(card.x + 10), static_cast<int16_t>(card.y + 12),
                                 static_cast<int16_t>(card.w / 2 - 20), 30}
                          : Rect{static_cast<int16_t>(card.x + (card.w - 150) / 2), static_cast<int16_t>(card.y + 8),
                                 150, 30};
    /* A tag: a point at the left with a hole in it. */
    const uint16_t paper = MoneyArt::rgb565(236, 226, 196);
    const int16_t mid = static_cast<int16_t>(tag.y + tag.h / 2);
    tft.fillRect(static_cast<int16_t>(tag.x + 12), tag.y, static_cast<int16_t>(tag.w - 12), tag.h, paper);
    tft.fillTriangle(tag.x, mid, static_cast<int16_t>(tag.x + 12), tag.y, static_cast<int16_t>(tag.x + 12),
                     static_cast<int16_t>(tag.y + tag.h - 1), paper);
    tft.fillCircle(static_cast<int16_t>(tag.x + 9), mid, 3, Ui::surface());
    const uint16_t ink = MoneyArt::inkOn(paper);
    if (round_.price2 > 0) {
        const Part parts[3] = {{nullptr, round_.price}, {" + ", -1}, {nullptr, round_.price2}};
        const uint8_t font = partsWidth(tft, cur, parts, 3, 2) <= tag.w - 22 ? 2 : 1;
        drawParts(tft, static_cast<int16_t>(tag.x + 8 + tag.w / 2), mid, cur, parts, 3, font, ink, paper);
    } else {
        drawAmount(tft, static_cast<int16_t>(tag.x + 8 + tag.w / 2), mid, cur, round_.price, 2, ink, paper);
    }
    tft.setTextColor(Ui::muted(), Ui::surface());
    tft.setTextDatum(TL_DATUM);
    tft.drawString(tr("Price"), static_cast<int16_t>(tag.x + 2), static_cast<int16_t>(tag.y + tag.h + 4), 1);

    uint8_t paid[MC::MAX_PILE];
    const uint8_t n = MC::paidPieces(cur, round_.paid, paid, MC::MAX_PILE);
    const Rect pay = side ? Rect{static_cast<int16_t>(card.x + card.w / 2), static_cast<int16_t>(card.y + 4),
                                 static_cast<int16_t>(card.w / 2 - 6), static_cast<int16_t>(card.h - 20)}
                          : Rect{static_cast<int16_t>(card.x + 6), static_cast<int16_t>(card.y + 52),
                                 static_cast<int16_t>(card.w - 12), static_cast<int16_t>(card.h - 66)};
    drawPile(tft, pay, paid, n <= MC::MAX_PILE ? n : MC::MAX_PILE, 26, 12, 30, true, 1);
    /* The pile's own box is part of the card: draw it in the card's colour. */
    tft.drawRoundRect(pay.x, pay.y, pay.w, pay.h, 6, Ui::surface());
    tft.setTextColor(Ui::muted(), Ui::surface());
    tft.drawString(tr("You pay"), static_cast<int16_t>(pay.x + 4), static_cast<int16_t>(pay.y + pay.h + 2), 1);
}

/* "Which money do you use?" and the six, each with one of its notes behind
 * one of its coins, its name and its code. */
void MoneyGame::drawPicker(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const bool tall = h > w;
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(tr("Which money do you use?"), static_cast<int16_t>(w / 2), PICK_TITLE_Y, 2);
    for (uint8_t i = 0; i < MC::CURRENCY_COUNT; ++i) {
        const Rect r = pickerRect(i, w, h);
        const MC::Currency& c = MC::currency(i);
        Ui::drawButton(tft, r, "", Ui::panel(), Ui::outline(), Ui::text(), false, 2);
        const uint8_t noteIndex = static_cast<uint8_t>(c.firstNote + (c.count - c.firstNote) / 2);
        const uint8_t coinIndex = static_cast<uint8_t>(c.firstNote - 1);
        const int16_t iconY = static_cast<int16_t>(r.y + r.h / 2);
        drawNote(tft, static_cast<int16_t>(r.x + 8), static_cast<int16_t>(iconY - 13), 30, 18, i, noteIndex, 1);
        /* The coin wears the sign rather than its value. */
        const MoneyArt::Piece& a = MoneyArt::piece(i, coinIndex);
        const int16_t cx = static_cast<int16_t>(r.x + 36), cy = static_cast<int16_t>(iconY + 5), cr = 11;
        tft.fillCircle(cx, cy, cr, a.body);
        if (a.centre != 0) tft.fillCircle(cx, cy, 7, a.centre);
        tft.drawCircle(cx, cy, cr, MoneyArt::EDGE);
        const uint16_t ground = a.centre != 0 ? a.centre : a.body;
        drawSign(tft, static_cast<int16_t>(cx - signWidth(2) / 2), cy, i, 2, MoneyArt::inkOn(ground), ground);
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.setTextDatum(ML_DATUM);
        const int16_t tx = static_cast<int16_t>(r.x + 54);
        /* A translated name can be wider than the button the English was
         * laid out for: font 1 where font 2 does not fit, cut where neither
         * does. In portrait the code on the right keeps its room. */
        const int16_t room = static_cast<int16_t>(r.x + r.w - (tall ? 40 : 6) - tx);
        const uint8_t nameFont = tft.textWidth(tr(c.name), 2) <= room ? 2 : 1;
        char name[64];
        Ui::fitInto(tft, tr(c.name), name, sizeof(name), room, nameFont);
        if (tall) {
            tft.drawString(name, tx, iconY, nameFont);
            tft.setTextColor(Ui::muted(), Ui::panel());
            tft.setTextDatum(MR_DATUM);
            tft.drawString(c.code, static_cast<int16_t>(r.x + r.w - 10), iconY, 1);
        } else {
            tft.drawString(name, tx, static_cast<int16_t>(iconY - 7), nameFont);
            tft.setTextColor(Ui::muted(), Ui::panel());
            tft.drawString(c.code, tx, static_cast<int16_t>(iconY + 11), 1);
        }
    }
    tft.setTextDatum(TL_DATUM);
}

void MoneyGame::drawHeader(Ui::Renderer& tft) {
    const int16_t w = tft.width();
    char buf[72];
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    snprintf(buf, sizeof(buf), tr("Level %u"), static_cast<unsigned>(round_.level));
    tft.drawString(buf, 8, 35, 2);
    /* The dots stand between the level and the chip. Upright, and where a
     * translated level is too long for that, they take the streak's place. */
    const int16_t from = static_cast<int16_t>(8 + tft.textWidth(buf, Ui::Type::Text) + 7);
    const int16_t to = static_cast<int16_t>(chipRect(w).x - 3);
    const bool besideLevel = to - from >= LevelGoal::ROW_W;
    goal_.forget();
    if (besideLevel) {
        goal_.between(tft, ladder_, announce_, from, to, 35);
    } else {
        const int16_t dots = static_cast<int16_t>(w - 8 - LevelGoal::ROW_W);
        goal_.between(tft, ladder_, announce_, dots, static_cast<int16_t>(w - 6), 35);
    }
    snprintf(buf, sizeof(buf), tr("Score %u"), static_cast<unsigned>(score_));
    tft.drawString(buf, 8, 51, 1);
    tft.setTextDatum(TR_DATUM);
    snprintf(buf, sizeof(buf), tr("Streak %u"), static_cast<unsigned>(streak_));
    if (besideLevel) tft.drawString(buf, static_cast<int16_t>(w - 8), 35, 2);
    snprintf(buf, sizeof(buf), tr("Best %u"), static_cast<unsigned>(bestStreak_));
    tft.drawString(buf, static_cast<int16_t>(w - 8), 51, 1);
    /* The chip: the sign and the code, pressed to choose again. */
    const Rect chip = chipRect(w);
    Ui::drawButton(tft, chip, "", Ui::panel(), Ui::outline(), Ui::text(), false, 2);
    const MC::Currency& c = MC::currency(currency_);
    const int16_t textW = static_cast<int16_t>(tft.textWidth(c.code, 2));
    const int16_t x = static_cast<int16_t>(chip.x + (chip.w - (signWidth(2) + 4 + textW)) / 2);
    const int16_t cy = static_cast<int16_t>(chip.y + chip.h / 2);
    drawSign(tft, x, cy, currency_, 2, Ui::text(), Ui::panel());
    tft.setTextColor(Ui::text(), Ui::panel());
    tft.setTextDatum(ML_DATUM);
    tft.drawString(c.code, static_cast<int16_t>(x + signWidth(2) + 4), cy, 2);
    tft.setTextDatum(TL_DATUM);
}

void MoneyGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
}

void MoneyGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    /* Still the whole content area on every change, as before: a tray tap
     * repaints the pieces, the line and the tray. */
    tft.fillRect(0, TOP_BAR_HEIGHT, w, static_cast<int16_t>(h - TOP_BAR_HEIGHT), Ui::bg());
    if (picking_) {
        drawPicker(tft);
        return;
    }
    drawHeader(tft);

    /* The line under the header: the question, a new level's name over its
     * first question, or how the answer went. */
    const int16_t cx = static_cast<int16_t>(w / 2);
    char buf[3 * (MC::LEVEL_LINE_MAX + 12)];
    switch (line_) {
        case Line::Right: {
            const Part p{tr("Correct - tap for the next"), -1};
            drawParts(tft, cx, l.lineY, currency_, &p, 1, 1, GREEN, Ui::bg());
            break;
        }
        case Line::Wrong:
            if (round_.mode == MC::Mode::More) {
                const Part p{round_.more == 0 ? tr("The left pile is worth more - tap")
                                              : tr("The right pile is worth more - tap"),
                             -1};
                drawParts(tft, cx, l.lineY, currency_, &p, 1, 1, RED, Ui::bg());
            } else {
                Sentence line;
                const int32_t target = round_.target;
                compose(line, tr("It is %s - tap for the next"), &target, 1);
                drawParts(tft, cx, l.lineY, currency_, line.parts, line.n, 1, RED, Ui::bg());
            }
            break;
        case Line::MakeShort: {
            const Part p{tr("Not that amount - try again"), -1};
            drawParts(tft, cx, l.lineY, currency_, &p, 1, 1, RED, Ui::bg());
            break;
        }
        case Line::MakeFewer: {
            const Part p{tr("Right amount - now use fewer"), -1};
            drawParts(tft, cx, l.lineY, currency_, &p, 1, 1, RED, Ui::bg());
            break;
        }
        case Line::Prompt:
        default:
            if (banner_) {
                MC::levelLine(currency_, round_.level, buf, sizeof(buf), Lang::tr);
                const Part p{buf, -1};
                drawParts(tft, cx, l.lineY, currency_, &p, 1, 1, YELLOW, Ui::bg());
            } else {
                const Part p{MC::prompt(round_, Lang::tr), -1};
                drawParts(tft, cx, l.lineY, currency_, &p, 1, 1, Ui::muted(), Ui::bg());
            }
            break;
    }

    if (round_.mode == MC::Mode::Total) {
        const CoinStyle& c = l.totalCoins;
        drawPile(tft, l.totalBox, round_.a, round_.aCount, l.totalRowPitch, c.radius, c.pitch, c.centred, c.font);
        drawOptions(tft);
    } else if (round_.mode == MC::Mode::Make) {
        drawMake(tft);
    } else if (round_.mode == MC::Mode::More) {
        drawMore(tft);
    } else {
        drawChange(tft);
        drawOptions(tft);
    }
    tft.setTextDatum(TL_DATUM);
}
