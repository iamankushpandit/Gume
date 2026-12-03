// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "CoinFlipGame.h"
#include "engine/AppRegistry.h"
#include "engine/Entropy.h"

#include <math.h>

namespace {
constexpr AppMetadata COIN_FLIP_METADATA = {
    "coinflip",
    "Coin Flip",
    nullptr,
    "Heads or tails.",
    "Coin Flip",
    "Spin a coin, best of 1, 3 or 5.",
    nullptr,
    LauncherIcon::CoinFlip,
    29,
    true,
};

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number, and portrait uses the turned
 * canvas's height for bigger best-of buttons, a bigger coin and bigger result
 * pips. Every draw and every hit test asks layoutFor() with the canvas it has
 * now, so a device pivoted mid-sequence redraws the same coins the other way
 * up -- the sequence itself runs on the clock, not on the layout. */
struct Layout {
    int16_t choiceX, choiceY, choiceW, choiceH, choiceStep;   // best of 1 / 3 / 5
    Rect flip;
    int16_t coinCy, coinR;          // the coin, centred across the canvas
    int16_t pipY, pipR, pipPitch;   // one pip per flip of the round
    uint8_t pipFont;
    int16_t verdictY;               // the centre of the line under the pips
    int16_t bandY, bandH;           // coin, pips and verdict
};

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{static_cast<int16_t>((w - (3 * 56 + 2 * 12)) / 2), 46, 56, 32, 68,
                 Rect{static_cast<int16_t>((w - 160) / 2), 278, 160, 36},
                 148, 50,
                 226, 13, 36, 2,
                 256,
                 86, 186}
        : Layout{86, 46, 44, 26, 52,
                 Rect{85, 198, 150, 34},
                 116, 34,
                 166, 10, 28, 1,
                 187,
                 78, 118};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
constexpr bool fits(const Layout& l, int16_t w, int16_t h) {
    return l.choiceX >= 8 && l.choiceX + 2 * l.choiceStep + l.choiceW <= w - 8 &&
           l.choiceY + l.choiceH + Ui::BUTTON_SHADOW_DY < l.bandY &&
           l.coinCy - l.coinR - 1 >= l.bandY &&
           l.coinCy + l.coinR < l.pipY - l.pipR &&
           (5 - 1) * l.pipPitch + 2 * l.pipR <= w - 16 && l.pipPitch > 2 * l.pipR &&
           l.pipY + l.pipR < l.verdictY - 8 &&           // font 2 is 16px about its centre
           l.verdictY + 8 <= l.bandY + l.bandH &&
           l.bandY + l.bandH <= l.flip.y && l.flip.y + l.flip.h + Ui::BUTTON_SHADOW_DY <= h;
}
static_assert(fits(LAND, GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT),
              "the landscape coin, pips or buttons overlap or leave the canvas");
static_assert(fits(PORT, GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH),
              "the portrait coin, pips or buttons overlap or leave the canvas");

uint16_t coinFace() { return Ui::rgb(226, 182, 72); }
uint16_t coinEdge() { return Ui::rgb(150, 116, 34); }
}   // namespace

const AppMetadata& coinFlipAppMetadata() {
    return COIN_FLIP_METADATA;
}

const char* CoinFlipGame::title() const {
    return coinFlipAppMetadata().screenTitle != nullptr
        ? coinFlipAppMetadata().screenTitle
        : coinFlipAppMetadata().title;
}

void CoinFlipGame::begin(AppContext& host) {
    (void)host;
    choice_ = 1;
    for (uint8_t i = 0; i < MAX_FLIPS; ++i) {
        heads_[i] = false;
    }
    revealed_ = 0;
    busy_ = false;
    spinning_ = false;
    finished_ = false;
    spinFrame_ = 0;
    phaseUntilMs_ = 0;
    nextSpinStepMs_ = 0;
    markFullDirty();
}

/* A sequence under way, or the verdict it reached, may have settled
 * something, so it comes back -- with no question, because Flip and the
 * best-of buttons are always there to start again once a sequence ends, and
 * one that is running ends on its own. Before the first Flip, or after the
 * choice cleared the result, there is nothing to come back to. */
Game::Keep CoinFlipGame::keepsGame() const {
    return (busy_ || finished_) ? Keep::Quietly : Keep::No;
}

/* A sequence left part-way carries on from the coin it had reached, with
 * that coin's spin or hold given back the time it was away. Outside a
 * sequence the stamps are not read until the next Flip sets them. */
void CoinFlipGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (busy_) {
        movedOn(phaseUntilMs_, awayMs);
        movedOn(nextSpinStepMs_, awayMs);
    }
}

Rect CoinFlipGame::choiceRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{static_cast<int16_t>(l.choiceX + index * l.choiceStep), l.choiceY,
                l.choiceW, l.choiceH};
}

Rect CoinFlipGame::flipRect(int16_t w, int16_t h) const {
    return layoutFor(w, h).flip;
}

Rect CoinFlipGame::activeBand(int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    return Rect{0, l.bandY, w, l.bandH};
}

uint8_t CoinFlipGame::headsCount() const {
    uint8_t n = 0;
    for (uint8_t i = 0; i < revealed_; ++i) {
        if (heads_[i]) {
            ++n;
        }
    }
    return n;
}

void CoinFlipGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();

    if (busy_) {
        if (spinning_) {
            if (now >= phaseUntilMs_) {
                // Settle this coin. Only this draw decides the result; the
                // spin frames before it carry no state.
                // A fair coin from hardware entropy -- see engine/Entropy.h.
                heads_[revealed_] = Entropy::coin();
                ++revealed_;
                spinning_ = false;
                phaseUntilMs_ = now + HOLD_MS;
                /* A coin coming down. Reveal, not the "correct answer" beep
                 * -- nothing here is right or wrong, a hidden thing has just
                 * become visible, and with five coins in a row the old two
                 * rising notes five times over sounded like five right
                 * answers to a question nobody asked. */
                host.playSound(Sound::Reveal);
                markDirty();
            } else if (now >= nextSpinStepMs_) {
                nextSpinStepMs_ = now + SPIN_STEP_MS;
                ++spinFrame_;
                markDirty();
            }
        } else if (now >= phaseUntilMs_) {
            if (revealed_ >= flipsFor(choice_)) {
                busy_ = false;
                finished_ = true;
                host.pulseRgb(90, 200, 120, 300);
            } else {
                spinning_ = true;
                spinFrame_ = 0;
                phaseUntilMs_ = now + SPIN_MS;
                nextSpinStepMs_ = 0;
            }
            markDirty();
        }
        return;   // no input mid-sequence
    }

    if (!touch.justPressed) {
        return;
    }

    const int16_t w = host.display().width(), h = host.display().height();
    for (uint8_t i = 0; i < CHOICES; ++i) {
        if (!choiceRect(i, w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
            continue;
        }
        if (i != choice_) {
            choice_ = i;
            revealed_ = 0;
            finished_ = false;
            host.playSound(Sound::Select);
            markFullDirty();
        }
        return;
    }

    if (flipRect(w, h).contains(touch.x, touch.y, TOUCH_HIT_SLOP)) {
        revealed_ = 0;
        finished_ = false;
        busy_ = true;
        spinning_ = true;
        spinFrame_ = 0;
        phaseUntilMs_ = now + SPIN_MS;
        nextSpinStepMs_ = 0;
        /* The throw. It is the one moment the coin is in the air and the
         * screen is showing frames that carry no state, so it is also the
         * only thing here worth a noise of its own. */
        host.playSound(Sound::Whoosh);
        markDirty();
    }
}

/* Draw the coin as an ellipse squashed to `halfWidth`, which is how a spinning
 * coin reads without any 3D: full width face-on, a bright line edge-on. There
 * is no fillEllipse in the renderer, so it is filled as vertical chords. */
void CoinFlipGame::drawCoin(Ui::Renderer& tft, int16_t cx, int16_t cy, int16_t r,
                            int16_t halfWidth, bool heads, bool edgeOn) const {
    if (halfWidth < 1) {
        halfWidth = 1;
    }
    for (int16_t dx = -halfWidth; dx <= halfWidth; ++dx) {
        const float ratio = static_cast<float>(dx) / static_cast<float>(halfWidth);
        const float scale = sqrtf(1.0f - ratio * ratio);
        const int16_t halfH = static_cast<int16_t>(r * scale);
        if (halfH <= 0) {
            continue;
        }
        const bool rim = (dx == -halfWidth || dx == halfWidth);
        tft.drawFastVLine(cx + dx, cy - halfH, static_cast<int16_t>(2 * halfH + 1),
                          rim ? coinEdge() : coinFace());
    }
    tft.drawFastVLine(cx - halfWidth, cy - 4, 9, coinEdge());
    tft.drawFastVLine(cx + halfWidth, cy - 4, 9, coinEdge());

    // Only label the coin when there is a face wide enough to hold a letter.
    if (!edgeOn && halfWidth > r / 2) {
        tft.setTextColor(coinEdge(), coinFace());
        tft.setTextDatum(MC_DATUM);
        tft.drawString(heads ? "H" : "T", cx, cy, 4);
        tft.setTextDatum(TL_DATUM);
    }
}

void CoinFlipGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const uint8_t flips = flipsFor(choice_);
    (void)flips;
    Ui::clear(tft);
    host.drawTopBar(title());

    tft.setTextColor(Ui::muted(), Ui::bg());
    tft.setTextDatum(TC_DATUM);
    tft.drawString("Best of how many?", static_cast<int16_t>(w / 2), 34, 1);

    for (uint8_t i = 0; i < CHOICES; ++i) {
        const bool on = (i == choice_);
        char label[2] = {static_cast<char>('0' + flipsFor(i)), '\0'};
        Ui::drawButton(tft, choiceRect(i, w, h), label,
                       on ? Ui::rgb(36, 132, 204) : Ui::panel(),
                       Ui::outline(), on ? TFT_WHITE : Ui::text(), false, 2);
    }

    Ui::drawButton(tft, flipRect(w, h), "Flip", Ui::rgb(45, 154, 96),
                   Ui::outline(), TFT_WHITE, false, 4);
    drawnSpinning_ = false;
    drawnRevealed_ = 0xFF;
}

void CoinFlipGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width(), h = tft.height();
    const Layout l = layoutFor(w, h);
    const int16_t coinCx = static_cast<int16_t>(w / 2);
    const uint8_t flips = flipsFor(choice_);

    /* A spin frame that follows another spin frame with no new coin landed
     * changes ONE thing: the squashed ellipse. The pips below it are fixed
     * until a flip lands, and "Spin n of m" says the same n throughout. So
     * that case clears the coin alone -- about a seventh of the band -- and
     * returns. Every other case takes the whole band. */
    const bool coinOnly = busy_ && spinning_ && drawnSpinning_ &&
                          revealed_ == drawnRevealed_;
    if (coinOnly) {
        tft.fillRect(static_cast<int16_t>(coinCx - l.coinR - 1),
                     static_cast<int16_t>(l.coinCy - l.coinR - 1),
                     static_cast<int16_t>(l.coinR * 2 + 2),
                     static_cast<int16_t>(l.coinR * 2 + 2), Ui::bg());
        const float angle = static_cast<float>(spinFrame_) * 0.55f;
        const float squash = fabsf(cosf(angle));
        const int16_t halfWidth = static_cast<int16_t>(l.coinR * squash);
        const bool edgeOn = halfWidth <= l.coinR / 2;
        drawCoin(tft, coinCx, l.coinCy, l.coinR, halfWidth, (spinFrame_ % 2) == 0, edgeOn);
        return;
    }

    const Rect band = activeBand(w, h);
    tft.fillRect(band.x, band.y, band.w, band.h, Ui::bg());

    // ---- the coin ----
    if (busy_ && spinning_) {
        // |cos| of a steadily advancing angle: wide, edge-on, wide again.
        const float angle = static_cast<float>(spinFrame_) * 0.55f;
        const float squash = fabsf(cosf(angle));
        const int16_t halfWidth = static_cast<int16_t>(l.coinR * squash);
        const bool edgeOn = halfWidth <= l.coinR / 2;
        drawCoin(tft, coinCx, l.coinCy, l.coinR, halfWidth, (spinFrame_ % 2) == 0, edgeOn);
    } else if (revealed_ > 0) {
        drawCoin(tft, coinCx, l.coinCy, l.coinR, l.coinR, heads_[revealed_ - 1], false);
    } else {
        drawCoin(tft, coinCx, l.coinCy, l.coinR, l.coinR, true, false);
    }

    // ---- one pip per flip in the round, filled as each lands ----
    const int16_t pitch = l.pipPitch;
    const int16_t span = static_cast<int16_t>((flips - 1) * pitch);
    const int16_t px0 = static_cast<int16_t>((w - span) / 2);
    tft.setTextDatum(MC_DATUM);
    for (uint8_t i = 0; i < flips; ++i) {
        const int16_t px = static_cast<int16_t>(px0 + i * pitch);
        if (i < revealed_) {
            tft.fillCircle(px, l.pipY, l.pipR, coinFace());
            tft.drawCircle(px, l.pipY, l.pipR, coinEdge());
            tft.setTextColor(coinEdge(), coinFace());
            tft.drawString(heads_[i] ? "H" : "T", px, l.pipY, l.pipFont);
        } else {
            tft.drawCircle(px, l.pipY, l.pipR, Ui::outline());
        }
    }

    // ---- verdict ----
    char line[28];
    const uint8_t heads = headsCount();
    const uint8_t tails = static_cast<uint8_t>(revealed_ - heads);
    if (busy_) {
        snprintf(line, sizeof(line), "Spin %u of %u",
                 static_cast<unsigned>(revealed_ + (spinning_ ? 1 : 0)),
                 static_cast<unsigned>(flips));
        tft.setTextColor(Ui::muted(), Ui::bg());
    } else if (finished_) {
        if (flips == 1) {
            snprintf(line, sizeof(line), "%s!", heads > 0 ? "Heads" : "Tails");
        } else {
            snprintf(line, sizeof(line), "%s wins %u-%u",
                     heads > tails ? "Heads" : "Tails",
                     static_cast<unsigned>(heads > tails ? heads : tails),
                     static_cast<unsigned>(heads > tails ? tails : heads));
        }
        tft.setTextColor(Ui::text(), Ui::bg());
    } else {
        snprintf(line, sizeof(line), "Tap Flip to spin");
        tft.setTextColor(Ui::muted(), Ui::bg());
    }
    tft.drawString(line, coinCx, l.verdictY, 2);
    tft.setTextDatum(TL_DATUM);
    drawnSpinning_ = busy_ && spinning_;
    drawnRevealed_ = revealed_;
}
