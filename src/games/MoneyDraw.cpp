// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.


#include "MoneyGame.h"
#include "MoneyLayout.h"

using namespace MoneyLayout;

/* Money's drawing: coins, piles, the four amounts, Make and More, and the
 * screen itself. The flow and the input are in MoneyGame.cpp. */

void MoneyGame::drawCoin(Ui::Renderer& tft, int16_t cx, int16_t cy, uint8_t value, int16_t radius,
                         uint8_t font) const {
    char label[8];
    MC::cents(value, label, sizeof(label));
    tft.fillCircle(cx, cy, radius, coinFill(value));
    tft.drawCircle(cx, cy, radius, COIN_OUTLINE);
    tft.setTextColor(coinText(value), coinFill(value));
    tft.setTextDatum(MC_DATUM);
    tft.drawString(label, cx, cy, font);
    tft.setTextDatum(TL_DATUM);
}

/* A row is drawn only if its coins fit inside the box: the Make box used to
 * show the first eight coins built and hide the rest. Landscape's grid starts
 * hard against the box's top left; portrait's is centred in the box, across
 * by the columns the box holds and down by the rows this pile needs. */
void MoneyGame::drawCoinGroup(Ui::Renderer& tft, const Rect& r, const uint8_t* coins,
                              uint8_t count, int16_t rowPitch, int16_t radius, int16_t pitch,
                              bool centred, uint8_t font) const {
    tft.fillRoundRect(r.x, r.y, r.w, r.h, 6, Ui::surface());
    tft.drawRoundRect(r.x, r.y, r.w, r.h, 6, Ui::outline());
    const uint8_t cols = max<uint8_t>(1, r.w / pitch);
    int16_t left = static_cast<int16_t>(r.x + pitch / 2 + 1);
    int16_t top = static_cast<int16_t>(r.y + radius + 2);
    if (centred && count > 0) {
        const uint8_t across = min<uint8_t>(cols, count);
        const uint8_t rows = static_cast<uint8_t>((count + cols - 1) / cols);
        left = static_cast<int16_t>(r.x + (r.w - (across - 1) * pitch) / 2);
        top = static_cast<int16_t>(max<int16_t>(top, r.y + (r.h - (rows - 1) * rowPitch) / 2));
    }
    for (uint8_t i = 0; i < count; ++i) {
        const int16_t x = static_cast<int16_t>(left + (i % cols) * pitch);
        const int16_t y = static_cast<int16_t>(top + (i / cols) * rowPitch);
        if (y + radius <= r.y + r.h) {
            drawCoin(tft, x, y, coins[i], radius, font);
        }
    }
}

void MoneyGame::drawOptions(Ui::Renderer& tft) const {
    char label[12];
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
        MC::cents(round_.options[i], label, sizeof(label));
        Ui::drawButton(tft, optionRect(i, tft.width(), tft.height()), label, fill, Ui::outline(), text,
                       false, layoutFor(tft.width(), tft.height()).optFont);
    }
}

void MoneyGame::drawMake(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    /* Landscape: two rows of eight, the box 54 tall and the rows 25 apart.
     * Portrait: three rows of six. */
    const CoinStyle& c = l.makeCoins;
    drawCoinGroup(tft, l.makeBox, makeCoins_, makeCount_, l.makeRowPitch, c.radius, c.pitch, c.centred,
                  c.font);
    char want[12];
    char have[12];
    char line[40];
    MC::cents(round_.target, want, sizeof(want));
    MC::cents(built_, have, sizeof(have));
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    if (l.builtY == 0) {
        snprintf(line, sizeof(line), "Make %s   Built %s", want, have);
        tft.drawString(line, static_cast<int16_t>(w / 2), l.makeLineY, l.makeLineFont);
    } else {
        /* Portrait: the target large, what is built so far under it. One
         * line of font 4 does not hold both once the coins pass a dollar. */
        snprintf(line, sizeof(line), "Make %s", want);
        tft.drawString(line, static_cast<int16_t>(w / 2), l.makeLineY, l.makeLineFont);
        snprintf(line, sizeof(line), "Built %s", have);
        tft.setTextColor(Ui::muted(), Ui::bg());
        tft.drawString(line, static_cast<int16_t>(w / 2), l.builtY, 2);
    }

    const uint8_t kinds = MC::levelOf(round_.level).coinKinds;
    for (uint8_t i = 0; i < kinds; ++i) {
        const Rect r = trayRect(i, w, h);
        Ui::drawButton(tft, r, "", Ui::panel(), Ui::outline(), Ui::text(), false, 1);
        drawCoin(tft, r.x + r.w / 2, r.y + r.h / 2, MC::COINS[i], l.trayCoins.radius, l.trayCoins.font);
    }
    Ui::drawButton(tft, l.clear, "Clear", Ui::surface(), Ui::outline(), Ui::text(), false, 2);
    const bool done = roundComplete_;
    Ui::drawButton(tft, l.done, "Done", done ? GREEN : BLUE, Ui::outline(),
                   done ? TFT_BLACK : TFT_WHITE, false, 2);
}

void MoneyGame::drawMore(Ui::Renderer& tft) const {
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const CoinStyle& c = l.moreCoins;
    drawCoinGroup(tft, l.moreLeft, round_.a, round_.aCount, l.moreRowPitch, c.radius, c.pitch, c.centred,
                  c.font);
    drawCoinGroup(tft, l.moreRight, round_.b, round_.bCount, l.moreRowPitch, c.radius, c.pitch, c.centred,
                  c.font);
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
        Ui::drawButton(tft, moreRect(i, w, h), i == 0 ? "Left" : "Right", fill, Ui::outline(), text, false,
                       l.moreFont);
    }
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
     * repaints the coins, the line and the tray. */
    tft.fillRect(0, TOP_BAR_HEIGHT, w, static_cast<int16_t>(h - TOP_BAR_HEIGHT), Ui::bg());

    char buf[40];
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(TL_DATUM);
    snprintf(buf, sizeof(buf), "Level %u", static_cast<unsigned>(round_.level));
    tft.drawString(buf, 8, 35, 2);
    snprintf(buf, sizeof(buf), "Score %u", static_cast<unsigned>(score_));
    tft.drawString(buf, 8, 51, 1);
    tft.setTextDatum(TR_DATUM);
    snprintf(buf, sizeof(buf), "Streak %u", static_cast<unsigned>(streak_));
    tft.drawString(buf, static_cast<int16_t>(w - 8), 35, 2);
    snprintf(buf, sizeof(buf), "Best %u", static_cast<unsigned>(bestStreak_));
    tft.drawString(buf, static_cast<int16_t>(w - 8), 51, 1);

    /* The line under the header: the question, a new level's name over its
     * first question, or how the answer went. It replaces the panel that
     * used to cover the top of the answer buttons. */
    uint16_t colour = Ui::muted();
    const char* text = MC::prompt(round_);
    switch (line_) {
        case Line::Right:
            text = "Correct - tap for the next";
            colour = GREEN;
            break;
        case Line::Wrong: {
            char amount[12];
            if (round_.mode == MC::Mode::More) {
                snprintf(buf, sizeof(buf), "The %s pile is worth more - tap",
                         round_.more == 0 ? "left" : "right");
            } else {
                MC::cents(round_.target, amount, sizeof(amount));
                snprintf(buf, sizeof(buf), "It is %s - tap for the next", amount);
            }
            text = buf;
            colour = RED;
            break;
        }
        case Line::MakeShort:
            text = "Not that amount - try again";
            colour = RED;
            break;
        case Line::MakeFewer:
            text = "Right amount - now with fewer coins";
            colour = RED;
            break;
        case Line::Prompt:
        default:
            if (banner_) {
                MC::levelLine(round_.level, buf, sizeof(buf));
                text = buf;
                colour = YELLOW;
            }
            break;
    }
    tft.setTextColor(colour, Ui::bg());
    tft.setTextDatum(MC_DATUM);
    tft.drawString(text, static_cast<int16_t>(w / 2), l.lineY, 1);

    if (round_.mode == MC::Mode::Total) {
        const CoinStyle& c = l.totalCoins;
        drawCoinGroup(tft, l.totalBox, round_.a, round_.aCount, l.totalRowPitch, c.radius, c.pitch, c.centred,
                      c.font);
        drawOptions(tft);
    } else if (round_.mode == MC::Mode::Make) {
        drawMake(tft);
    } else if (round_.mode == MC::Mode::More) {
        drawMore(tft);
    } else {
        char price[12];
        char price2[12];
        char paid[12];
        MC::cents(round_.price, price, sizeof(price));
        MC::cents(round_.paid, paid, sizeof(paid));
        if (round_.price2 > 0) {
            MC::cents(round_.price2, price2, sizeof(price2));
            snprintf(buf, sizeof(buf), "Price %s + %s", price, price2);
        } else {
            snprintf(buf, sizeof(buf), "Price %s", price);
        }
        const Rect& card = l.card;
        tft.fillRoundRect(card.x, card.y, card.w, card.h, 6, Ui::surface());
        tft.drawRoundRect(card.x, card.y, card.w, card.h, 6, Ui::outline());
        tft.setTextColor(Ui::text(), Ui::surface());
        tft.setTextDatum(MC_DATUM);
        /* Portrait asks for font 4 and is measured: two prices may not fit
         * it, and drop to font 2. */
        const int16_t room = static_cast<int16_t>(card.w - 16);
        const uint8_t priceFont = l.cardFont == 2 || tft.textWidth(buf, l.cardFont) <= room ? l.cardFont : 2;
        tft.drawString(buf, static_cast<int16_t>(w / 2), l.priceY, priceFont);
        snprintf(buf, sizeof(buf), "Pay %s", paid);
        const uint8_t payFont = l.cardFont == 2 || tft.textWidth(buf, l.cardFont) <= room ? l.cardFont : 2;
        tft.drawString(buf, static_cast<int16_t>(w / 2), l.payY, payFont);
        drawOptions(tft);
    }
    tft.setTextDatum(TL_DATUM);
}
