// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "WhackAMoleGame.h"
#include "engine/AppRegistry.h"

namespace {
constexpr uint8_t GRID = 9;
constexpr int16_t CELL = 20;
constexpr int16_t GRID_X = (GAME_CANVAS_WIDTH - GRID * CELL) / 2;
constexpr int16_t GRID_Y = TOP_BAR_HEIGHT + 28;
constexpr uint16_t CELL_FILL = 0x1085;
constexpr uint16_t SMILE = 0xFFE6;
constexpr uint16_t SMILE_FACE = 0x0843;
constexpr uint16_t HIT = 0x37F0;
constexpr uint16_t MISS = 0xF9EA;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number. Portrait gives the field the
 * full width of the turned canvas -- 24px holes, where landscape has 20, the
 * mole drawn to match -- in the room under the counters, whose two clear
 * boxes are narrowed to sit side by side in 240px. Every draw and every hit
 * test asks layoutFor() with the canvas it has now, so a device pivoted
 * mid-run redraws the same mole in the same hole. */
struct Layout {
    int16_t cell, gridY;
    int16_t leftW, rightW;              // the counters' two clear boxes
    int16_t panelX, panelY, panelW, panelH;   // "Game over"
    int16_t titleY, lineY;
};

constexpr int16_t PORT_CELL = 24;
constexpr int16_t PORT_GRID_Y = 76;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{PORT_CELL, PORT_GRID_Y,
                 118, 98,
                 static_cast<int16_t>((w - 228) / 2),
                 static_cast<int16_t>(PORT_GRID_Y + GRID * PORT_CELL / 2 - 36), 228, 72,
                 static_cast<int16_t>(PORT_GRID_Y + GRID * PORT_CELL / 2 - 14),
                 static_cast<int16_t>(PORT_GRID_Y + GRID * PORT_CELL / 2 + 16)}
        : Layout{CELL, GRID_Y,
                 150, 150,
                 46, 88, 228, 72,
                 110, 140};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert(LAND.gridY + GRID * LAND.cell <= GAME_CANVAS_HEIGHT &&
                  PORT.gridY + GRID * PORT.cell <= GAME_CANVAS_WIDTH,
              "the field would leave the canvas");
static_assert((GAME_CANVAS_WIDTH - GRID * LAND.cell) / 2 == GRID_X, "landscape's field would move");
static_assert(GRID * PORT.cell <= GAME_CANVAS_HEIGHT - 2 * 8, "the portrait field is wider than the canvas");
/* The counters' boxes are 33..57; the field starts below them. */
static_assert(LAND.gridY >= 57 && PORT.gridY >= 57, "the field would reach the counters");
/* Widest lines: "Score 999" 66px at font 2 and "Level 10 Miss 10/10" 114px at
 * font 1 on the left, "Best 999" 56px and "Speed 1180ms" 72px on the right;
 * "Game over" 123px at font 4. The two boxes must not meet. */
static_assert(LAND.leftW >= 114 && PORT.leftW >= 114 && LAND.rightW >= 72 && PORT.rightW >= 72,
              "a counter box is narrower than its lines");
static_assert(8 + PORT.leftW <= GAME_CANVAS_HEIGHT - 8 - PORT.rightW,
              "the portrait counter boxes would erase each other");
static_assert(LAND.panelW - 12 >= 123 && PORT.panelW - 12 >= 123, "the game-over panel is narrower than its title");
static_assert(PORT.panelX >= 0 && PORT.panelX + PORT.panelW <= GAME_CANVAS_HEIGHT,
              "the game-over panel would leave the portrait canvas");

constexpr AppScoreInfo WHACK_A_MOLE_SCORE = {
    "whack", "Whack", "whackBest", "pts", false
};

constexpr AppMetadata WHACK_A_MOLE_METADATA = {
    "whack",
    "Whack",
    "Whack A Mole",
    "Hit targets.",
    "Whack",
    "Tap the mole before it escapes.",
    &WHACK_A_MOLE_SCORE,
    LauncherIcon::WhackAMole,
    12,
    true,
};
}

const AppMetadata& whackAMoleAppMetadata() {
    return WHACK_A_MOLE_METADATA;
}

const char* WhackAMoleGame::title() const {
    return whackAMoleAppMetadata().screenTitle != nullptr
        ? whackAMoleAppMetadata().screenTitle
        : whackAMoleAppMetadata().title;
}

void WhackAMoleGame::begin(AppContext& host) {
    score_ = 0;
    bestScore_ = static_cast<uint16_t>(host.getScore(whackAMoleAppMetadata().score->bestKey, 0));
    activeCell_ = -1;
    flashCell_ = -1;
    missStreak_ = 0;
    flashUntil_ = 0;
    nextSpawnAt_ = 0;
    gameOver_ = false;
    spawnMole();
    /* A layout change, not a content one -- the game-over panel has to go, both
     * counters reset, and every cell returns to its idle fill. One full repaint
     * rather than a special case for each. */
    markFullDirty();
}

/* A run with a hit in it. Before the first hit there is no score to lose, and
 * after the tenth miss the run is over -- its best is already stored. */
Game::Keep WhackAMoleGame::keepsGame() const {
    return !gameOver_ && score_ > 0 ? Keep::Ask : Keep::No;
}

/* The mole that is up gets its whole window again rather than what was left
 * of it: at level 10 that could be a few milliseconds, gone before the player
 * has found the board, and left alone it would already have expired -- a miss
 * on the first frame back, the end of a run on a streak of nine. The gap
 * after a hit moves on by the time away, and any flash is over. */
void WhackAMoleGame::resume(AppContext& host, uint32_t awayMs) {
    (void)host;
    if (activeCell_ >= 0) {
        expiresAt_ = millis() + visibleMs();
        warned_ = false;
    }
    movedOn(nextSpawnAt_, awayMs);
    flashCell_ = -1;
}

uint8_t WhackAMoleGame::level() const {
    return min<uint8_t>(10, 1 + score_ / 5);
}

uint16_t WhackAMoleGame::visibleMs() const {
    const uint16_t speed = static_cast<uint16_t>(1180 - (level() - 1) * 90);
    return max<uint16_t>(360, speed);
}

Rect WhackAMoleGame::cellRect(uint8_t index, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t gridX = static_cast<int16_t>((w - GRID * l.cell) / 2);
    return Rect{
        static_cast<int16_t>(gridX + (index % GRID) * l.cell),
        static_cast<int16_t>(l.gridY + (index / GRID) * l.cell),
        l.cell,
        l.cell
    };
}

int8_t WhackAMoleGame::touchedCell(int16_t x, int16_t y, int16_t w, int16_t h) const {
    const Layout l = layoutFor(w, h);
    const int16_t gridX = static_cast<int16_t>((w - GRID * l.cell) / 2);
    if (x < gridX || y < l.gridY || x >= gridX + GRID * l.cell || y >= l.gridY + GRID * l.cell) {
        return -1;
    }
    const uint8_t col = static_cast<uint8_t>((x - gridX) / l.cell);
    const uint8_t row = static_cast<uint8_t>((y - l.gridY) / l.cell);
    return static_cast<int8_t>(row * GRID + col);
}

void WhackAMoleGame::spawnMole() {
    int8_t next = activeCell_;
    while (next == activeCell_) {
        next = static_cast<int8_t>(random(GRID * GRID));
    }
    activeCell_ = next;
    expiresAt_ = millis() + visibleMs();
    nextSpawnAt_ = 0;
    warned_ = false;
}

void WhackAMoleGame::recordMiss() {
    if (missStreak_ < 10) {
        ++missStreak_;
    }
    if (missStreak_ >= 10) {
        gameOver_ = true;
        activeCell_ = -1;
        nextSpawnAt_ = 0;
    }
}

void WhackAMoleGame::update(AppContext& host, const TouchPoint& touch) {
    const uint32_t now = millis();
    if (flashCell_ >= 0 && now >= flashUntil_) {
        flashCell_ = -1;
        markDirty();
    }

    if (gameOver_) {
        if (touch.justPressed) {
            begin(host);
        }
        return;
    }

    if (activeCell_ < 0 && nextSpawnAt_ > 0 && now >= nextSpawnAt_) {
        spawnMole();
        markDirty();
    } else if (activeCell_ >= 0 && now >= expiresAt_) {
        recordMiss();
        if (gameOver_) {
            host.pulseRgb(255, 0, 0, 450);
            host.playSound(Sound::GameOver);
        } else {
            spawnMole();
        }
        markDirty();
    } else if (activeCell_ >= 0 && !warned_ && now + WARN_MS >= expiresAt_) {
        /* The mole is about to leave. At level 10 it is only visible for
         * 360ms, and the miss that ends the run is otherwise the first thing
         * the player hears about it -- a tick that says "now" is the
         * difference between a game of reflexes and a game of luck. Once per
         * mole: `warned_` is cleared by spawnMole(). */
        warned_ = true;
        host.playSound(Sound::Countdown);
    }

    if (!touch.justPressed) {
        return;
    }

    Ui::Renderer& tft = host.display();
    const int8_t cell = touchedCell(touch.x, touch.y, tft.width(), tft.height());
    if (cell < 0) {
        return;
    }

    if (cell == activeCell_) {
        ++score_;
        missStreak_ = 0;
        if (host.saveBestScore(whackAMoleAppMetadata().score->bestKey, score_, false)) {
            bestScore_ = score_;
        }
        flashCell_ = cell;
        flashSuccess_ = true;
        flashUntil_ = millis() + 160UL;
        activeCell_ = -1;
        nextSpawnAt_ = millis() + 180UL;
        /* Coin, not the "correct answer" beep. A hit here is a point scored
         * rather than a question marked, and a player racking up thirty of
         * them a minute should not be hearing the same two notes that mean
         * "yes, 7 x 8 is 56". The green pulse is beepOk()'s and is kept by
         * hand: on a board with no codec the LED is the whole of the
         * feedback. */
        host.pulseRgb(0, 255, 40, 220);
        host.playSound(Sound::Coin);
    } else {
        flashCell_ = cell;
        flashSuccess_ = false;
        flashUntil_ = millis() + 180UL;
        recordMiss();
        if (gameOver_) {
            host.pulseRgb(255, 0, 0, 450);
            host.playSound(Sound::GameOver);
        } else {
            host.beepError();
        }
    }
    markDirty();
}

void WhackAMoleGame::drawSmile(Ui::Renderer& tft, const Rect& r) const {
    const int16_t cx = r.x + r.w / 2;
    const int16_t cy = r.y + r.h / 2;
    const int16_t radius = static_cast<int16_t>(r.w * 2 / 5);   // 8 in a 20px hole, as it always was
    tft.fillCircle(cx, cy, radius, SMILE);
    tft.drawCircle(cx, cy, radius, SMILE_FACE);
    tft.fillCircle(cx - 3, cy - 2, 1, SMILE_FACE);
    tft.fillCircle(cx + 3, cy - 2, 1, SMILE_FACE);
    tft.drawLine(cx - 4, cy + 3, cx - 2, cy + 5, SMILE_FACE);
    tft.drawLine(cx - 2, cy + 5, cx + 2, cy + 5, SMILE_FACE);
    tft.drawLine(cx + 2, cy + 5, cx + 4, cy + 3, SMILE_FACE);
}

/* One cell's interior. The fill is inset by a pixel, so this can never touch
 * the cell's own outline -- which is why the outline is static and this is not.
 * The fill also covers the whole interior, so it erases whatever smile or flash
 * colour was there and the mole simply goes back on top. */
void WhackAMoleGame::drawCell(Ui::Renderer& tft, uint8_t index, uint8_t state) {
    const Rect r = cellRect(index, tft.width(), tft.height());
    const uint8_t kind = static_cast<uint8_t>((state >> 1) & 0x3);
    const uint16_t fill = kind == 1 ? HIT : (kind == 2 ? MISS : CELL_FILL);
    tft.fillRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, fill);
    if (state & 0x1) {
        drawSmile(tft, r);
    }
}

void WhackAMoleGame::renderStatic(AppContext& host) {
    /* Inside a member, because GRID is local to this file and CELL_COUNT is
     * private to the class -- neither can see the other at file scope. */
    static_assert(CELL_COUNT == GRID * GRID,
                  "drawnCell_ must have one byte per cell");
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());

    /* All eighty-one outlines, once. Their rects come from cellRect() and their
     * colour is the theme's -- neither depends on where the mole is. */
    for (uint8_t i = 0; i < GRID * GRID; ++i) {
        const Rect r = cellRect(i, tft.width(), tft.height());
        /* Filled first, so each cell is a fill and an outline of one
         * rectangle: that pair is what the d-pad's selector stops at. */
        tft.fillRect(r.x, r.y, r.w, r.h, CELL_FILL);
        tft.drawRect(r.x, r.y, r.w, r.h, Ui::outline());
    }

    for (uint8_t i = 0; i < CELL_COUNT; ++i) {
        drawnCell_[i] = CELL_NONE;
    }
    drawnScore_ = 0xFFFF;
    drawnBest_ = 0xFFFF;
    drawnLevel_ = 0xFF;
    drawnMiss_ = 0xFF;
    drawnOver_ = false;
}

void WhackAMoleGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());

    for (uint8_t i = 0; i < GRID * GRID; ++i) {
        uint8_t state = 0;
        if (flashCell_ == static_cast<int8_t>(i)) {
            state |= static_cast<uint8_t>((flashSuccess_ ? 1 : 2) << 1);
        }
        if (activeCell_ == static_cast<int8_t>(i)) {
            state |= 0x1;
        }
        if (state == drawnCell_[i]) {
            continue;
        }
        drawCell(tft, i, state);
        drawnCell_[i] = state;
    }

    /* Both blocks are cleared before they are written, and both erase rects
     * stop above GRID_Y so they can never reach the grid.
     *
     * The right-hand pair needs more care than the left. They are TR_DATUM, so
     * they grow LEFTWARDS -- when one shrinks the stale characters are left at
     * the left end, not the right. "Speed" shrinks every time the level rises,
     * because the mole gets faster: "Speed 1000ms" -> "Speed 900ms". So the
     * rect is measured leftward from the right margin rather than sized around
     * where the text starts. */
    char buf[28];
    if (score_ != drawnScore_ || level() != drawnLevel_ || missStreak_ != drawnMiss_) {
        tft.fillRect(8, 33, l.leftW, 24, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        snprintf(buf, sizeof(buf), "Score %u", score_);
        tft.drawString(buf, 8, 35, 2);
        snprintf(buf, sizeof(buf), "Level %u Miss %u/10", level(), missStreak_);
        tft.drawString(buf, 8, 51, 1);
        drawnScore_ = score_;
        drawnLevel_ = level();
        drawnMiss_ = missStreak_;
    }

    if (bestScore_ != drawnBest_ || level() != drawnLevel_) {
        tft.fillRect(static_cast<int16_t>(w - 8 - l.rightW), 33, l.rightW, 24, Ui::bg());
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.setTextDatum(TR_DATUM);
        snprintf(buf, sizeof(buf), "Best %u", bestScore_);
        tft.drawString(buf, static_cast<int16_t>(w - 8), 35, 2);
        snprintf(buf, sizeof(buf), "Speed %ums", visibleMs());
        tft.drawString(buf, static_cast<int16_t>(w - 8), 51, 1);
        tft.setTextDatum(TL_DATUM);
        drawnBest_ = bestScore_;
    }

    /* Painted once when the run ends. It never needs erasing here: the only way
     * off it is a tap, which calls begin(), which asks for a full repaint. */
    if (gameOver_ && !drawnOver_) {
        tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
        tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::error());
        tft.setTextColor(Ui::error(), Ui::panel());
        tft.setTextDatum(MC_DATUM);
        tft.drawString("Game over", static_cast<int16_t>(w / 2), l.titleY, 4);
        tft.setTextColor(Ui::text(), Ui::panel());
        tft.drawString("Tap to restart", static_cast<int16_t>(w / 2), l.lineY, 2);
        tft.setTextDatum(TL_DATUM);
        drawnOver_ = true;
    }
}

#if GUME_HAS_NAV_KEYS
/* The ring's inner line crosses the mole, and a hit or a miss is not the
 * resting fill: the cell's outline and inside are drawn again. */
bool WhackAMoleGame::repaintUnderRing(AppContext& host, const Rect& box) {
    Ui::Renderer& tft = host.display();
    for (uint8_t i = 0; i < CELL_COUNT; ++i) {
        const Rect r = cellRect(i, tft.width(), tft.height());
        if (r.x != box.x || r.y != box.y) continue;
        tft.drawRect(r.x, r.y, r.w, r.h, Ui::outline());
        drawCell(tft, i, drawnCell_[i]);
        return true;
    }
    return false;
}
#endif
