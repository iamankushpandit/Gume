// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MoneyGame.h"
#include "engine/AppRegistry.h"

namespace {
namespace MC = MoneyCourse;
constexpr uint16_t YELLOW = 0xFEC0;
constexpr uint16_t BLUE = 0x24BD;
constexpr uint16_t GREEN = 0x05D1;
constexpr uint16_t RED = 0xE8E4;
constexpr uint16_t COIN_OUTLINE = 0x0843;

uint16_t coinFill(uint8_t value) {
    switch (value) {
        case 1:
            return Ui::rgb(184, 96, 52);
        case 5:
            return Ui::rgb(160, 170, 176);
        case 10:
            return Ui::rgb(210, 218, 224);
        case 25:
            return Ui::rgb(128, 146, 166);
        default:
            return Ui::rgb(222, 184, 82);
    }
}

uint16_t coinText(uint8_t value) {
    return value == 1 || value == 25 ? TFT_WHITE : TFT_BLACK;
}

/* Coins: a radius, how far apart they stand, and the font their value is
 * written in. */
struct CoinStyle {
    int16_t radius, pitch;
    bool centred;
    uint8_t font;
};

/* Two layouts, one per canvas (Game::playsInPortrait()). Landscape is the
 * one this screen always had, number for number. Portrait spends the turned
 * canvas's height on the coins: each pile in its own taller box, the coins
 * bigger and centred in it with their values in font 2 -- a pile to count
 * biggest of all, four across -- the tray of coins to build with bigger and
 * centred, and the answers taller, in font 4.
 * Every draw and every hit test asks layoutFor() with the canvas it has now,
 * so a device pivoted mid-round redraws the same round the other way up. */
struct Layout {
    int16_t lineY;                                  // the line under the header
    Rect totalBox;                                  // How much is this?
    int16_t totalRowPitch;
    CoinStyle totalCoins;
    int16_t optX, optTop, optW, optH, optCol, optRow;   // the four amounts
    uint8_t optFont;
    int16_t makeLineY;                              // Make: "Make 40c   Built 25c"
    uint8_t makeLineFont;
    int16_t builtY;                                 // ... "Built 25c" a line of its own; 0, not
    Rect makeBox;                                   // ... the coins built
    int16_t makeRowPitch;
    CoinStyle makeCoins;
    int16_t trayX, trayY, trayW, trayH, trayStep;   // ... the coins to build with
    bool trayCentred;
    CoinStyle trayCoins;
    Rect clear, done;
    Rect moreLeft, moreRight;                       // Which is worth more?
    int16_t moreRowPitch;
    CoinStyle moreCoins;
    Rect moreButtonLeft, moreButtonRight;
    uint8_t moreFont;
    Rect card;                                      // How much change?
    int16_t priceY, payY;
    uint8_t cardFont;
};

constexpr CoinStyle LAND_COINS = {12, 34, false, 1};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{66,
                 Rect{12, 80, static_cast<int16_t>(w - 24), 116}, 48, CoinStyle{20, 48, true, 2},
                 12, 210, static_cast<int16_t>((w - 36) / 2), 44, static_cast<int16_t>((w - 36) / 2 + 12), 54,
                 4,
                 90, 4, 116,
                 Rect{12, 128, static_cast<int16_t>(w - 24), 94}, 31, CoinStyle{14, 36, true, 2},
                 0, 230, 42, 42, 46, true, CoinStyle{16, 0, false, 2},
                 Rect{12, 280, static_cast<int16_t>((w - 36) / 2), 34},
                 Rect{static_cast<int16_t>(w / 2 + 6), 280, static_cast<int16_t>((w - 36) / 2), 34},
                 Rect{12, 84, static_cast<int16_t>((w - 36) / 2), 140},
                 Rect{static_cast<int16_t>(w / 2 + 6), 84, static_cast<int16_t>((w - 36) / 2), 140},
                 34, CoinStyle{14, 34, true, 2},
                 Rect{12, 240, static_cast<int16_t>((w - 36) / 2), 52},
                 Rect{static_cast<int16_t>(w / 2 + 6), 240, static_cast<int16_t>((w - 36) / 2), 52},
                 4,
                 Rect{12, 84, static_cast<int16_t>(w - 24), 108}, 116, 160, 4}
        : Layout{62,
                 Rect{18, 78, 284, 70}, 30, LAND_COINS,
                 18, 160, 132, 30, 152, 36,
                 2,
                 75, 2, 0,
                 Rect{18, 84, 284, 54}, 25, LAND_COINS,
                 14, 146, 52, 34, 59, false, LAND_COINS,
                 Rect{36, 198, 96, 30}, Rect{188, 198, 96, 30},
                 Rect{14, 72, 140, 88}, Rect{166, 72, 140, 88}, 28, LAND_COINS,
                 Rect{32, 176, 110, 34}, Rect{178, 176, 110, 34},
                 2,
                 Rect{32, 82, 256, 56}, 99, 123, 2};
}

/* How many rows of `style` coins a box holds, and how many across. */
constexpr int16_t coinCols(const Rect& r, const CoinStyle& c) { return static_cast<int16_t>(r.w / c.pitch); }
constexpr int16_t coinRows(const Rect& r, int16_t rowPitch, const CoinStyle& c) {
    return static_cast<int16_t>((r.h - 2 * (c.radius + 2)) / rowPitch + 1);
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
/* Every pile fits its box in portrait -- a total of up to 8 coins, a pile to
 * compare of up to 9, the coins built up to MAX_BUILT -- so none is dropped,
 * and nothing leaves the canvas or reaches its neighbour. */
static_assert(coinCols(PORT.totalBox, PORT.totalCoins) * coinRows(PORT.totalBox, PORT.totalRowPitch, PORT.totalCoins) >= 8,
              "a total's coins would not all fit the portrait box");
static_assert(coinCols(PORT.moreLeft, PORT.moreCoins) * coinRows(PORT.moreLeft, PORT.moreRowPitch, PORT.moreCoins) >= 9,
              "a pile to compare would not fit the portrait box");
static_assert(coinCols(PORT.makeBox, PORT.makeCoins) * coinRows(PORT.makeBox, PORT.makeRowPitch, PORT.makeCoins) >=
                  MoneyCourse::MAX_BUILT,
              "the coins built would not fit the portrait box");
static_assert(PORT.totalBox.y + PORT.totalBox.h < PORT.optTop &&
                  PORT.card.y + PORT.card.h < PORT.optTop &&
                  PORT.optTop + PORT.optRow + PORT.optH + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait amounts would reach the box above them, or leave the canvas");
static_assert(PORT.makeBox.y + PORT.makeBox.h < PORT.trayY &&
                  PORT.trayY + PORT.trayH + Ui::BUTTON_SHADOW_DY < PORT.clear.y &&
                  PORT.clear.y + PORT.clear.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait Make screen is stacked over itself, or leaves the canvas");
static_assert(5 * PORT.trayStep - (PORT.trayStep - PORT.trayW) <= GAME_CANVAS_HEIGHT - 8 &&
                  2 * (PORT.trayCoins.radius + 2) <= PORT.trayW,
              "five coins to build with would not fit across the portrait canvas");
static_assert(PORT.moreLeft.y + PORT.moreLeft.h < PORT.moreButtonLeft.y &&
                  PORT.moreButtonLeft.y + PORT.moreButtonLeft.h + Ui::BUTTON_SHADOW_DY <= GAME_CANVAS_WIDTH,
              "the portrait Left and Right would reach the piles, or leave the canvas");
static_assert(PORT.makeLineY + 13 < PORT.builtY - 8 && PORT.builtY + 8 < PORT.makeBox.y,
              "the portrait Make and Built lines would touch each other or the box");
/* "Make $1.00", the widest target, is 129px of font 4. */
static_assert(129 <= GAME_CANVAS_HEIGHT - 16, "the portrait target would not fit at font 4");
static_assert(PORT.totalBox.y > PORT.lineY + 4 && PORT.makeLineY > PORT.lineY + 12 &&
                  PORT.moreLeft.y > PORT.lineY + 4 && PORT.card.y > PORT.lineY + 4,
              "the line under the header would touch what is below it");
/* The line is font 1, 6px a character; its longest, "Right amount - now with
 * fewer coins" and "The right pile is worth more - tap", are 35 and 34
 * characters: 210px of the 240 the portrait canvas has. An amount on a
 * button is held to 6 characters by MoneyCourse's test ("$1.95"), at most
 * 14px a character in font 4. */
static_assert(35 * 6 <= GAME_CANVAS_HEIGHT - 16, "the longest line does not fit the portrait canvas");
static_assert(6 * 14 <= PORT.optW - 12, "an amount would not fit its portrait button at font 4");

constexpr AppScoreInfo MONEY_SCORE = {
    "money", "Money", "moneyBest", "pts", false
};

constexpr AppMetadata MONEY_METADATA = {
    "money",
    "Money",
    nullptr,
    "Count coins.",
    "Money",
    "Count coins and make change.",
    &MONEY_SCORE,
    LauncherIcon::Money,
    1,
    true,
};
}

const AppMetadata& moneyAppMetadata() {
    return MONEY_METADATA;
}

const char* MoneyGame::title() const {
    return moneyAppMetadata().screenTitle != nullptr
        ? moneyAppMetadata().screenTitle
        : moneyAppMetadata().title;
}

/* A new visit, or New game from the Carry on card: the tally starts over,
 * the level does not. It used to be the visit's score, and the kind of
 * question too, so every visit began with ones and fives. */
void MoneyGame::begin(AppContext& host) {
    score_ = 0;
    rounds_ = 0;
    streak_ = 0;
    bestStreak_ = static_cast<uint16_t>(host.getScore(moneyAppMetadata().score->bestKey, 0));
    ladder_.start(MC::LEVEL_COUNT, host.courseLevel());
    startLevel();
    announce_ = false;
    newRound();
    markDirty();
}

/* An answered round, or coins half-built, is something to come back to. */
Game::Keep MoneyGame::keepsGame() const {
    return (rounds_ > 0 || makeCount_ > 0) ? Keep::Ask : Keep::No;
}

/* Nothing here runs on a clock any more: an answer stays until the next
 * tap. */
void MoneyGame::resume(AppContext&, uint32_t) {}

void MoneyGame::startLevel() {
    deck_.reset(MC::numbered(ladder_.level()) ? MC::poolSize(ladder_.level()) : 0);
    recent_.reset();
}

void MoneyGame::newRound() {
    const uint8_t level = ladder_.level();
    if (MC::numbered(level)) {
        item_ = deck_.next(esp_random());
        MC::make(level, item_, esp_random(), round_);
    } else {
        for (uint8_t tries = 0; tries < 20; ++tries) {
            MC::makeDrawn(level, esp_random(), round_);
            if (!recent_.recentlyUsed(MC::token(round_))) break;
        }
        recent_.remember(MC::token(round_));
    }
    banner_ = announce_;
    announce_ = false;
    selected_ = -1;
    roundComplete_ = false;
    recorded_ = false;
    line_ = Line::Prompt;
    makeCount_ = 0;
    built_ = 0;
}

void MoneyGame::record(AppContext& host, bool right) {
    if (recorded_) {
        right ? host.beepOk() : host.beepError();
        return;
    }
    recorded_ = true;
    ++rounds_;
    if (right) {
        ++score_;
        ++streak_;
        if (host.saveBestScore(moneyAppMetadata().score->bestKey, streak_, false)) {
            bestStreak_ = streak_;
        }
    } else {
        streak_ = 0;
        if (MC::numbered(round_.level)) deck_.missed(item_);
    }
    const Course::Ladder::Step step = ladder_.answer(right);
    if (step != Course::Ladder::Step::Stay) {
        host.setCourseLevel(ladder_.level());
        startLevel();
    }
    if (step == Course::Ladder::Step::Up) {
        announce_ = true;
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(Sound::LevelUp);
    } else if (right) {
        host.beepOk();
    } else {
        host.beepError();
    }
}

Rect MoneyGame::optionRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t col = index % 2;
    const int16_t row = index / 2;
    return Rect{static_cast<int16_t>(l.optX + col * l.optCol),
                static_cast<int16_t>(l.optTop + row * l.optRow), l.optW, l.optH};
}

/* Landscape's tray starts at the left margin; portrait's is centred on the
 * coins in play, two at level 1 and five from level 4. */
Rect MoneyGame::trayRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    int16_t x = l.trayX;
    if (l.trayCentred) {
        const int16_t kinds = MC::levelOf(round_.level).coinKinds;
        x = static_cast<int16_t>((w - (kinds * l.trayStep - (l.trayStep - l.trayW))) / 2);
    }
    return Rect{static_cast<int16_t>(x + index * l.trayStep), l.trayY, l.trayW, l.trayH};
}

Rect MoneyGame::clearRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).clear;
}

Rect MoneyGame::doneRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).done;
}

Rect MoneyGame::moreRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return index == 0 ? l.moreButtonLeft : l.moreButtonRight;
}

void MoneyGame::update(AppContext& host, const TouchPoint& touch) {
    if (!touch.justPressed) {
        return;
    }

    if (roundComplete_) {
        newRound();
        markDirty();
        return;
    }

    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    if (round_.mode == MC::Mode::Make) {
        if (clearRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            built_ = 0;
            makeCount_ = 0;
            line_ = Line::Prompt;
            markDirty();
            return;
        }
        if (doneRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            const bool amount = built_ == round_.target;
            const bool fewest = !round_.fewest || makeCount_ == MC::fewestCoins(round_.target);
            /* Only the first Done of a round reaches the ladder; after a miss
             * the coins can be put right, which teaches, and says nothing. */
            record(host, amount && fewest);
            if (amount && fewest) {
                roundComplete_ = true;
                line_ = Line::Right;
            } else {
                line_ = amount ? Line::MakeFewer : Line::MakeShort;
            }
            markDirty();
            return;
        }
        const uint8_t kinds = MC::levelOf(round_.level).coinKinds;
        for (uint8_t i = 0; i < kinds; ++i) {
            if (trayRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP) && makeCount_ < MC::MAX_BUILT) {
                makeCoins_[makeCount_++] = MC::COINS[i];
                built_ = static_cast<uint16_t>(built_ + MC::COINS[i]);
                markDirty();
                return;
            }
        }
        return;
    }

    /* Total, More and Change: one try. The right answer is shown either way;
     * any number of taps used to find it. */
    const uint8_t buttons = round_.mode == MC::Mode::More ? 2 : 4;
    for (uint8_t i = 0; i < buttons; ++i) {
        const Rect r = round_.mode == MC::Mode::More ? moreRect(i, w, h) : optionRect(i, w, h);
        if (!r.contains(touch.x, touch.y, TOUCH_HIT_SLOP)) continue;
        selected_ = static_cast<int8_t>(i);
        const bool right = i == (round_.mode == MC::Mode::More ? round_.more : round_.correct);
        record(host, right);
        roundComplete_ = true;
        line_ = right ? Line::Right : Line::Wrong;
        markDirty();
        return;
    }
}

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
