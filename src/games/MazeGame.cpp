// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "MazeGame.h"
#include "MazeData.h"
#include "engine/AppRegistry.h"

namespace {
constexpr uint8_t MAZE_COLS = MazeData::COLS;
constexpr uint8_t MAZE_ROWS = MazeData::ROWS;
constexpr int16_t CELL = 22;
constexpr int16_t MAZE_X = (GAME_CANVAS_WIDTH - MAZE_COLS * CELL) / 2;
constexpr int16_t MAZE_Y = TOP_BAR_HEIGHT + 28;
constexpr uint16_t WALL = 0x4A49;
constexpr uint16_t PATH = 0xFFFF;
constexpr uint16_t PLAYER = 0xE8E4;
constexpr uint16_t EXIT = 0x05D1;

/* Two layouts, one per canvas (Game::playsInPortrait()): landscape is the one
 * this screen always had, number for number. A maze is twelve squares wide
 * and eight tall, and drawn upright on the turned canvas it would be 18px
 * squares in a band across the middle with a third of the screen empty under
 * it. Portrait shows it TURNED instead -- a quarter turn clockwise, eight wide
 * and twelve tall, 20px squares filling the height. It is the same maze, as a
 * sheet of paper turned on the table is the same maze: no wall moves, the dot
 * stays on its square, and the way to the exit is the same way, turned.
 *
 * Every draw and every hit test asks layoutFor() with the canvas it has now
 * and goes through toScreen()/toMaze(), so a device pivoted mid-maze redraws
 * the same maze with the dot where it was. The game's own state -- the maze,
 * the dot's square, the moves -- never knows which way up it is. */
struct Layout {
    int16_t cell;
    int16_t mazeY;
    bool turned;                    // maze column c, row r drawn at column ROWS-1-r, row c
    int16_t labelX, labelW;         // "Drag the red dot to the green exit"
    int16_t panelX, panelY, panelW, panelH;   // "Maze solved!"
    int16_t titleY, lineY;
    int16_t hudY;                   // the top of the HUD's 18px band
    constexpr int16_t across() const { return turned ? MAZE_ROWS : MAZE_COLS; }
    constexpr int16_t down() const { return turned ? MAZE_COLS : MAZE_ROWS; }
};

constexpr int16_t PORT_CELL = 20;
constexpr int16_t PORT_MAZE_Y = 70;

constexpr Layout layoutFor(int16_t w, int16_t h) {
    return h > w
        ? Layout{PORT_CELL, PORT_MAZE_Y, true,
                 10, static_cast<int16_t>(w - 20),
                 static_cast<int16_t>((w - 204) / 2),
                 static_cast<int16_t>(PORT_MAZE_Y + MAZE_COLS * PORT_CELL / 2 - 29), 204, 58,
                 static_cast<int16_t>(PORT_MAZE_Y + MAZE_COLS * PORT_CELL / 2 - 9),
                 static_cast<int16_t>(PORT_MAZE_Y + MAZE_COLS * PORT_CELL / 2 + 17),
                 50}
        : Layout{CELL, MAZE_Y, false,
                 12, 296,
                 58, 86, 204, 58,
                 106, 132,
                 42};
}

constexpr Layout LAND = layoutFor(GAME_CANVAS_WIDTH, GAME_CANVAS_HEIGHT);
constexpr Layout PORT = layoutFor(GAME_CANVAS_HEIGHT, GAME_CANVAS_WIDTH);
static_assert((GAME_CANVAS_WIDTH - LAND.across() * LAND.cell) / 2 == MAZE_X, "landscape's maze would move");
static_assert(LAND.mazeY + LAND.down() * LAND.cell <= GAME_CANVAS_HEIGHT &&
                  PORT.mazeY + PORT.down() * PORT.cell <= GAME_CANVAS_WIDTH,
              "the maze would leave the canvas");
static_assert(LAND.across() * LAND.cell <= GAME_CANVAS_WIDTH && PORT.across() * PORT.cell <= GAME_CANVAS_HEIGHT,
              "the maze is wider than the canvas");
/* Landscape's HUD band (42..60) has always started inside the label line
 * (32..48) and is drawn after it, clipping the label's descenders, and it
 * ends two rows into the maze's top wall; landscape keeps that, number for
 * number. Portrait has the height to keep all three apart. */
static_assert(PORT.hudY >= 32 + 16 && PORT.mazeY >= PORT.hudY + 18,
              "the portrait HUD would reach the label or the maze");
/* The dot is a circle of radius 8 in the middle of its square. */
static_assert(LAND.cell >= 18 && PORT.cell >= 18, "a square is too small for the dot");
/* "Drag the red dot to the green exit" is 217px at font 2, the HUD's longest
 * line ("Level 10/10  Moves 999  Best 999") 192px at font 1, "Maze solved!"
 * 148px at font 4. */
static_assert(LAND.labelW >= 217 && PORT.labelW >= 217, "the label line is narrower than its text");
static_assert(GAME_CANVAS_HEIGHT >= 192 + 2 * 10, "the HUD line is wider than the portrait canvas");
static_assert(LAND.panelW - 12 >= 148 && PORT.panelW - 12 >= 148, "the solved panel is narrower than its title");
static_assert(PORT.panelX >= 0 && PORT.panelX + PORT.panelW <= GAME_CANVAS_HEIGHT,
              "the solved panel would leave the portrait canvas");

/* A maze square's top-left corner on the canvas, and back. */
struct Spot {
    int16_t x, y;
};
Spot toScreen(const Layout& l, int16_t w, int8_t col, int8_t row) {
    const int16_t x0 = static_cast<int16_t>((w - l.across() * l.cell) / 2);
    const int16_t sc = l.turned ? static_cast<int16_t>(MAZE_ROWS - 1 - row) : col;
    const int16_t sr = l.turned ? col : row;
    return Spot{static_cast<int16_t>(x0 + sc * l.cell), static_cast<int16_t>(l.mazeY + sr * l.cell)};
}

constexpr AppScoreInfo MAZE_SCORE = {
    "maze", "Maze", "mazeLevel", "lvl", false
};

constexpr AppMetadata MAZE_METADATA = {
    "maze",
    "Maze",
    nullptr,
    "Drag dot.",
    "Maze",
    "Drag the dot to the exit.",
    &MAZE_SCORE,
    LauncherIcon::Maze,
    16,
    true,
};
}

const AppMetadata& mazeAppMetadata() {
    return MAZE_METADATA;
}

const char* MazeGame::title() const {
    return mazeAppMetadata().screenTitle != nullptr
        ? mazeAppMetadata().screenTitle
        : mazeAppMetadata().title;
}

void MazeGame::begin(AppContext& host) {
    levelIndex_ = static_cast<uint8_t>(min<uint32_t>(
        host.getScore(mazeAppMetadata().score->bestKey, 0), MazeData::COUNT - 1));
    loadBestForLevel(host);
    chooseMaze();
    reset();
    markFullDirty();
}

/* A maze part walked is worth coming back to. One not started, or solved, is
 * not: the level is stored the moment the exit is reached, so begin() opens
 * the next maze anyway. The step throttle needs no moving -- time away only
 * makes it pass. */
Game::Keep MazeGame::keepsGame() const {
    return !won_ && moves_ > 0 ? Keep::Ask : Keep::No;
}

void MazeGame::chooseMaze() {
    maze_ = MazeData::MAZES[levelIndex_];
    if (!isActiveMazeSolvable()) {
        maze_ = MazeData::FALLBACK_MAZE;
    }
}

void MazeGame::loadBestForLevel(AppContext& host) {
    char key[12];
    snprintf(key, sizeof(key), "mazeB%u", levelIndex_);
    bestMoves_ = static_cast<uint16_t>(host.getScore(key, 0));
}

bool MazeGame::saveProgress(AppContext& host) {
    char key[12];
    snprintf(key, sizeof(key), "mazeB%u", levelIndex_);
    if (host.saveBestScore(key, moves_, true)) {
        bestMoves_ = moves_;
        return true;
    }
    return false;
}

void MazeGame::reset() {
    int8_t startCol = 1;
    int8_t startRow = 1;
    if (findCell('S', startCol, startRow)) {
        playerCol_ = startCol;
        playerRow_ = startRow;
    } else {
        playerCol_ = 1;
        playerRow_ = 1;
    }
    moves_ = 0;
    won_ = false;
    prevPlayerCol_ = playerCol_;
    prevPlayerRow_ = playerRow_;
    playerMoved_ = false;
    lastMoveAt_ = 0;
}

bool MazeGame::canMoveTo(int8_t col, int8_t row) const {
    if (col < 0 || row < 0 || col >= MAZE_COLS || row >= MAZE_ROWS) {
        return false;
    }
    return maze_ != nullptr && maze_[row][col] != '#';
}

bool MazeGame::findCell(char target, int8_t& col, int8_t& row) const {
    if (maze_ == nullptr) {
        return false;
    }
    for (int8_t y = 0; y < MAZE_ROWS; ++y) {
        for (int8_t x = 0; x < MAZE_COLS; ++x) {
            if (maze_[y][x] == target) {
                col = x;
                row = y;
                return true;
            }
        }
    }
    return false;
}

bool MazeGame::isActiveMazeSolvable() const {
    int8_t startCol = 0;
    int8_t startRow = 0;
    int8_t exitCol = 0;
    int8_t exitRow = 0;
    if (!findCell('S', startCol, startRow) || !findCell('E', exitCol, exitRow)) {
        return false;
    }

    bool visited[MAZE_ROWS][MAZE_COLS] = {};
    int8_t queueCol[MAZE_ROWS * MAZE_COLS] = {};
    int8_t queueRow[MAZE_ROWS * MAZE_COLS] = {};
    uint8_t head = 0;
    uint8_t tail = 0;
    queueCol[tail] = startCol;
    queueRow[tail] = startRow;
    ++tail;
    visited[startRow][startCol] = true;

    while (head < tail) {
        const int8_t col = queueCol[head];
        const int8_t row = queueRow[head];
        ++head;
        if (col == exitCol && row == exitRow) {
            return true;
        }
        static constexpr int8_t DC[4] = {1, -1, 0, 0};
        static constexpr int8_t DR[4] = {0, 0, 1, -1};
        for (uint8_t i = 0; i < 4; ++i) {
            const int8_t nextCol = col + DC[i];
            const int8_t nextRow = row + DR[i];
            if (nextCol < 0 || nextRow < 0 || nextCol >= MAZE_COLS || nextRow >= MAZE_ROWS) {
                continue;
            }
            if (visited[nextRow][nextCol] || maze_[nextRow][nextCol] == '#') {
                continue;
            }
            visited[nextRow][nextCol] = true;
            queueCol[tail] = nextCol;
            queueRow[tail] = nextRow;
            ++tail;
        }
    }
    return false;
}

bool MazeGame::touchToCell(int16_t x, int16_t y, int16_t w, int16_t h, int8_t& col, int8_t& row) const {
    const Layout l = layoutFor(w, h);
    const Spot origin = toScreen(l, w, 0, l.turned ? MAZE_ROWS - 1 : 0);   // the drawn maze's top-left
    if (x < origin.x || y < origin.y || x >= origin.x + l.across() * l.cell ||
        y >= origin.y + l.down() * l.cell) {
        return false;
    }
    const int8_t sc = static_cast<int8_t>((x - origin.x) / l.cell);
    const int8_t sr = static_cast<int8_t>((y - origin.y) / l.cell);
    col = l.turned ? sr : sc;
    row = l.turned ? static_cast<int8_t>(MAZE_ROWS - 1 - sc) : sr;
    return true;
}

void MazeGame::tryMove(AppContext& host, int8_t targetCol, int8_t targetRow) {
    if (won_ || millis() - lastMoveAt_ < 90) {
        return;
    }

    int8_t nextCol = playerCol_;
    int8_t nextRow = playerRow_;
    const int8_t dx = targetCol - playerCol_;
    const int8_t dy = targetRow - playerRow_;
    if (abs(dx) > abs(dy)) {
        nextCol += dx > 0 ? 1 : -1;
    } else if (dy != 0) {
        nextRow += dy > 0 ? 1 : -1;
    }

    if (nextCol == playerCol_ && nextRow == playerRow_) {
        return;
    }

    if (!canMoveTo(nextCol, nextRow)) {
        host.beepError();
        lastMoveAt_ = millis();
        return;
    }

    prevPlayerCol_ = playerCol_;
    prevPlayerRow_ = playerRow_;
    playerCol_ = nextCol;
    playerRow_ = nextRow;
    playerMoved_ = true;
    ++moves_;
    lastMoveAt_ = millis();
    if (maze_[playerRow_][playerCol_] == 'E') {
        won_ = true;
        /* HighScore when the level was walked in fewer steps than ever
         * before, Victory when it was merely finished. The pulse is
         * beepOk()'s, kept because on a codec-less board it is all there is. */
        const bool best = saveProgress(host);
        if (levelIndex_ + 1 < MazeData::COUNT) {
            host.setScore(mazeAppMetadata().score->bestKey, levelIndex_ + 1);
        }
        host.pulseRgb(0, 255, 40, 450);
        host.playSound(best ? Sound::HighScore : Sound::Victory);
    } else {
        /* Every step. Tap rather than Whoosh: a step is one cell, the moves
         * come in quick succession while a finger is dragged, and anything
         * longer than a click starts overlapping itself. */
        host.playSound(Sound::Tap);
    }
    markDirty();
}

void MazeGame::update(AppContext& host, const TouchPoint& touch) {
    if (won_ && touch.justPressed) {
        if (levelIndex_ + 1 < MazeData::COUNT) {
            ++levelIndex_;
            host.setScore(mazeAppMetadata().score->bestKey, levelIndex_);
            loadBestForLevel(host);
            chooseMaze();
        }
        reset();
        markFullDirty();
        return;
    }
    if (!touch.down) {
        return;
    }
    int8_t col = 0;
    int8_t row = 0;
    Ui::Renderer& tft = host.display();
    if (touchToCell(touch.x, touch.y, tft.width(), tft.height(), col, row)) {
        tryMove(host, col, row);
    }
}

void MazeGame::drawHud(Ui::Renderer& tft) const {
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());
    tft.fillRect(0, l.hudY, w, 18, Ui::bg());
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.setTextDatum(MC_DATUM);
    char hud[48];
    if (bestMoves_ > 0) {
        snprintf(hud, sizeof(hud), "Level %u/%u  Moves %u  Best %u",
                 static_cast<unsigned>(levelIndex_ + 1), static_cast<unsigned>(MazeData::COUNT),
                 static_cast<unsigned>(moves_), static_cast<unsigned>(bestMoves_));
    } else {
        snprintf(hud, sizeof(hud), "Level %u/%u  Moves %u",
                 static_cast<unsigned>(levelIndex_ + 1), static_cast<unsigned>(MazeData::COUNT),
                 static_cast<unsigned>(moves_));
    }
    tft.drawString(hud, static_cast<int16_t>(w / 2), static_cast<int16_t>(l.hudY + 8), 1);
}

void MazeGame::drawMazeCell(Ui::Renderer& tft, uint8_t col, uint8_t row) const {
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());
    const Spot at = toScreen(l, w, static_cast<int8_t>(col), static_cast<int8_t>(row));
    const int16_t x = at.x;
    const int16_t y = at.y;
    const char cell = maze_[row][col];
    uint16_t fill = PATH;
    if (cell == '#') {
        fill = WALL;
    } else if (cell == 'E') {
        fill = EXIT;
    }
    /* A path cell is a fill and an outline of one rectangle, so the d-pad's
     * selector stops on it and A steps the dot towards it. A wall's fill stops
     * a pixel inside its outline, which covers that pixel anyway, so a wall is
     * never a stop -- and the board stays under the selector's limit. */
    if (cell == '#') {
        tft.fillRect(x + 1, y + 1, l.cell - 2, l.cell - 2, fill);
    } else {
        tft.fillRect(x, y, l.cell, l.cell, fill);
    }
    tft.drawRect(x, y, l.cell, l.cell, Ui::rgb(210, 210, 210));
}

void MazeGame::drawMaze(Ui::Renderer& tft) const {
    for (uint8_t row = 0; row < MAZE_ROWS; ++row) {
        for (uint8_t col = 0; col < MAZE_COLS; ++col) {
            drawMazeCell(tft, col, row);
        }
    }
}

void MazeGame::drawPlayer(Ui::Renderer& tft) const {
    const int16_t w = tft.width();
    const Layout l = layoutFor(w, tft.height());
    const Spot at = toScreen(l, w, playerCol_, playerRow_);
    const int16_t px = static_cast<int16_t>(at.x + l.cell / 2);
    const int16_t py = static_cast<int16_t>(at.y + l.cell / 2);
    tft.fillCircle(px, py, 8, PLAYER);
    tft.drawCircle(px, py, 8, TFT_BLACK);
}

void MazeGame::renderStatic(AppContext& host) {
    Ui::Renderer& tft = host.display();
    Ui::clear(tft);
    host.drawTopBar(title());
    const Layout l = layoutFor(tft.width(), tft.height());
    Ui::drawLabel(tft, Rect{l.labelX, 32, l.labelW, 16}, "Drag the red dot to the green exit",
                  Ui::text(), 2, Align::Center);
    drawMaze(tft);

    /* The panel has been wiped, so nothing on it is what we last drew. */
    drawnMoves_ = 0xFFFF;
    drawnBest_ = 0xFFFF;
    drawnLevel_ = 0xFF;
    drawnWon_ = false;
}

void MazeGame::renderDynamic(AppContext& host) {
    Ui::Renderer& tft = host.display();

    /* Only when the line actually changed. drawHud() opens by wiping a
     * full-width 18px band, and the old code called it on every repaint --
     * including the ones driven by the drag timer, where nothing in it had
     * moved. */
    if (moves_ != drawnMoves_ || bestMoves_ != drawnBest_ || levelIndex_ != drawnLevel_) {
        drawHud(tft);
        drawnMoves_ = moves_;
        drawnBest_ = bestMoves_;
        drawnLevel_ = levelIndex_;
    }

    /* The dot's own erase: repaint the cell it left and the cell it arrived in,
     * then draw it at the new position. prevPlayerCol_/Row_ is the previous
     * position this needs -- the same idea as the screen saver tracking
     * ssav_textCy_, and it was already here. */
    if (playerMoved_) {
        drawMazeCell(tft, static_cast<uint8_t>(prevPlayerCol_), static_cast<uint8_t>(prevPlayerRow_));
        drawMazeCell(tft, static_cast<uint8_t>(playerCol_), static_cast<uint8_t>(playerRow_));
    }
    drawPlayer(tft);
    playerMoved_ = false;

    /* Painted once. It never needs erasing here: the only way off a solved
     * maze is a tap, which advances the level and asks for a full repaint. */
    if (won_ && !drawnWon_) {
        const int16_t w = tft.width();
        const Layout l = layoutFor(w, tft.height());
        tft.fillRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::panel());
        tft.drawRoundRect(l.panelX, l.panelY, l.panelW, l.panelH, 8, Ui::success());
        tft.setTextColor(Ui::success(), Ui::panel());
        tft.setTextDatum(MC_DATUM);
        tft.drawString("Maze solved!", static_cast<int16_t>(w / 2), l.titleY, 4);
        tft.drawString(levelIndex_ + 1 < MazeData::COUNT ? "Tap for next maze" : "Tap to play again",
                       static_cast<int16_t>(w / 2), l.lineY, 2);
        tft.setTextDatum(TL_DATUM);
        drawnWon_ = true;
    }
}

#if GUME_HAS_NAV_KEYS
/* The dot reaches to within three pixels of its square's edge, inside the
 * ring's inner line, so the square is drawn again with the dot on it. */
bool MazeGame::repaintUnderRing(AppContext& host, const Rect& box) {
    int8_t col = 0;
    int8_t row = 0;
    Ui::Renderer& tft = host.display();
    if (!touchToCell(static_cast<int16_t>(box.x + box.w / 2), static_cast<int16_t>(box.y + box.h / 2),
                     tft.width(), tft.height(), col, row)) {
        return false;
    }
    drawMazeCell(tft, static_cast<uint8_t>(col), static_cast<uint8_t>(row));
    if (col == playerCol_ && row == playerRow_) drawPlayer(tft);
    return true;
}
#endif
