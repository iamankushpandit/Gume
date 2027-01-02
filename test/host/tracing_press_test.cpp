// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The tracing screen itself, pressed and drawn (issue 388): the real
// LetterTracer behind Trace, Cursive and Likho, on a panel kept in memory.
//
// The press that answers "Which hand?" traces nothing and presses nothing
// under its card for as long as the finger stays, also where a resistive
// panel loses the finger for a read, where turning the panel makes the board
// forget it, and where the screen was away meanwhile; the next press traces.
// Nor does the press that asks again answer the question it brought up.
// And the copy of the letter, painted a piece at a time as dots are reached,
// is the same picture as one painted whole, for every letter, hand, way up
// and amount of help. Nothing the letter draws or erases reaches a button or
// the copy beside it. In Likho every stroke of a letter has its number, inside
// the same strip, and a tab's picture stays inside its tab.
// And each letter finished is one game finished to Progress, in all three, and
// Likho opens where the player's stage begins: the matras are three stages.
// Likho's third level is played from the letters to a row that is written: what
// was skipped comes up before the row is done, and whoever leaves in the middle
// comes back to that sign.
//
// Built as the 2.8-inch board, whose panel is resistive.
//
//   g++ -std=c++17 -O2 "-DGUME_BOARD_HEADER=\"boards/e32r28t1.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/tracing_press_test.cpp src/games/LetterTracer.cpp src/games/LetterTracerArrows.cpp src/games/LetterTracerCopy.cpp src/games/LetterTracerDraw.cpp src/games/LetterTracerWords.cpp src/games/TraceGame.cpp src/games/CursiveGame.cpp src/games/LikhoGame.cpp src/games/LikhoRowScreens.cpp src/games/LikhoGlyphData.cpp src/games/CursiveGlyphData.cpp src/games/TraceGlyphData.cpp -o tracing_press_test

#include <Arduino.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

/* Where the next dot is and how many are reached are the tracer's own
 * business; a test has to know both. */
#define private public
#include "games/CursiveGame.h"
#include "games/LetterTracer.h"
#include "games/LetterTracerLayout.h"
#include "games/LikhoGame.h"
#include "games/LikhoGlyphData.h"
#include "games/LikhoRowLayout.h"
#include "games/TraceGame.h"
#undef private
#include "engine/AppRegistry.h"
#include "engine/Heard.h"
#include "ui/Stops.h"

namespace {
uint32_t clockMs = 1000;
int failures = 0;

void check(bool ok, const std::string& what) {
    if (ok) return;
    if (++failures <= 20) printf("FAIL %s\n", what.c_str());
}
}   // namespace

uint32_t millis() { return clockMs; }
uint32_t esp_random() { return 0; }

/* A colour each, so that two of them are never taken for one. */
namespace Ui {
uint16_t bg() { return 1; }
uint16_t panel() { return 2; }
uint16_t outline() { return 3; }
uint16_t text() { return 4; }
uint16_t muted() { return 5; }
uint16_t success() { return 6; }
uint16_t warning() { return 7; }
uint16_t onFill(uint16_t) { return 8; }
uint16_t inkFor(uint16_t) { return 8; }
uint16_t readOn(uint16_t c, uint16_t) { return c; }
void clear(Renderer& tft) { tft.fillScreen(1); }
void setNextStop(const Rect&) {}
void setNextStop(Renderer&, const Rect&) {}
void drawButton(Renderer& tft, const Rect& r, const char*, bool, uint8_t) { tft.fillRect(r.x, r.y, r.w, r.h, 3); }
void drawButton(Renderer& tft, const Rect& r, const String&, uint16_t, uint16_t, uint16_t, bool, uint8_t) { tft.fillRect(r.x, r.y, r.w, r.h, 3); }
/* Ui.cpp's, as far as a caption needs it. */
uint8_t wrapLines(Renderer& tft, const char* text, int16_t maxW, uint8_t font, char (*lines)[WRAP_LINE_MAX], uint8_t maxLines) {
    std::vector<std::string> out;
    std::string all(text), word;
    for (size_t i = 0; i <= all.size(); ++i) {
        if (i < all.size() && all[i] != ' ') { word += all[i]; continue; }
        if (word.empty()) continue;
        if (!out.empty() && tft.textWidth((out.back() + " " + word).c_str(), font) <= maxW) out.back() += " " + word;
        else out.push_back(word);
        word.clear();
    }
    for (size_t i = 0; i < out.size() && i < maxLines; ++i) snprintf(lines[i], WRAP_LINE_MAX, "%s", out[i].c_str());
    return static_cast<uint8_t>(out.size());
}
}   // namespace Ui
namespace Lang {
const char* tr(const char* s) { return s; }
const char* trc(const char*, const char* s) { return s; }
}

namespace {
AppScoreInfo score{};
AppMetadata listing() {
    AppMetadata m{};
    m.title = "T";
    score.bestKey = "best";
    m.score = &score;
    return m;
}
}   // namespace
/* In place of catalog/GameListings.cpp's three. */
extern const AppMetadata TRACE_METADATA = listing();
extern const AppMetadata CURSIVE_METADATA = listing();
extern const AppMetadata LIKHO_METADATA = listing();

namespace {

struct Picture : Ui::Renderer {
    int16_t w, h;
    std::vector<uint8_t> p;
    std::vector<Rect> fills;   // since somebody last cleared it
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    Picture(int16_t wide, int16_t high) : w(wide), h(high), p(static_cast<size_t>(wide) * high, 0) { resetViewport(); }
    void px(int x, int y, uint16_t c) {
        if (x < x0 || y < y0 || x >= x1 || y >= y1) return;
        p[static_cast<size_t>(y) * w + x] = static_cast<uint8_t>(c);
    }
    uint8_t at(int x, int y) const { return p[static_cast<size_t>(y) * w + x]; }
    int16_t width() override { return w; }
    int16_t height() override { return h; }
    void fillScreen(uint16_t c) override { fillRect(0, 0, w, h, c); }
    void fillRect(int32_t x, int32_t y, int32_t rw, int32_t rh, uint16_t c) override {
        if (rw > 12 && rh > 12) fills.push_back(Rect{static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(rw), static_cast<int16_t>(rh)});
        for (int j = y; j < y + rh; ++j) for (int i = x; i < x + rw; ++i) px(i, j, c);
    }
    void drawRect(int32_t x, int32_t y, int32_t rw, int32_t rh, uint16_t c) override {
        fillRect(x, y, rw, 1, c);
        fillRect(x, y + rh - 1, rw, 1, c);
        fillRect(x, y, 1, rh, c);
        fillRect(x + rw - 1, y, 1, rh, c);
    }
    void fillRoundRect(int32_t x, int32_t y, int32_t rw, int32_t rh, int32_t, uint16_t c) override { fillRect(x, y, rw, rh, c); }
    void drawRoundRect(int32_t x, int32_t y, int32_t rw, int32_t rh, int32_t, uint16_t c) override { drawRect(x, y, rw, rh, c); }
    void drawFastHLine(int32_t x, int32_t y, int32_t n, uint16_t c) override { fillRect(x, y, n, 1, c); }
    void drawFastVLine(int32_t x, int32_t y, int32_t n, uint16_t c) override { fillRect(x, y, 1, n, c); }
    void drawLine(int32_t ax, int32_t ay, int32_t bx, int32_t by, uint16_t c) override {
        const int dx = std::abs(bx - ax), dy = -std::abs(by - ay), sx = ax < bx ? 1 : -1, sy = ay < by ? 1 : -1;
        int e = dx + dy;
        for (;;) {
            px(ax, ay, c);
            if (ax == bx && ay == by) break;
            const int e2 = 2 * e;
            if (e2 >= dy) { e += dy; ax += sx; }
            if (e2 <= dx) { e += dx; ay += sy; }
        }
    }
    void drawPixel(int32_t x, int32_t y, uint16_t c) override { px(x, y, c); }
    void drawCircle(int32_t x, int32_t y, int32_t r, uint16_t c) override {
        for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) if (std::lround(std::sqrt(i * i + j * j)) == r) px(x + i, y + j, c);
    }
    void fillCircle(int32_t x, int32_t y, int32_t r, uint16_t c) override {
        for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) if (i * i + j * j <= r * r + r) px(x + i, y + j, c);
    }
    void drawTriangle(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, uint16_t k) override {
        drawLine(a, b, c, d, k);
        drawLine(c, d, e, f, k);
        drawLine(e, f, a, b, k);
    }
    void fillTriangle(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e, int32_t f, uint16_t k) override {
        const auto side = [](long x, long y, long ax, long ay, long bx, long by) { return (bx - ax) * (y - ay) - (by - ay) * (x - ax); };
        for (int y = std::min({b, d, f}); y <= std::max({b, d, f}); ++y) {
            for (int x = std::min({a, c, e}); x <= std::max({a, c, e}); ++x) {
                const long p1 = side(x, y, a, b, c, d), p2 = side(x, y, c, d, e, f), p3 = side(x, y, e, f, a, b);
                if ((p1 >= 0 && p2 >= 0 && p3 >= 0) || (p1 <= 0 && p2 <= 0 && p3 <= 0)) px(x, y, k);
            }
        }
    }
    void setTextDatum(uint8_t) override {}
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    struct Words { std::string said; int32_t x, y; uint8_t font; };
    std::vector<Words> words;   // since somebody last cleared it
    int16_t drawString(const char* s, int32_t x, int32_t y, uint8_t font) override {
        if (words.size() < 100) words.push_back({s, x, y, font});
        return 0;
    }
    int16_t textWidth(const char* s, uint8_t font) override { return static_cast<int16_t>((font == 1 ? 6 : 7) * strlen(s)); }
    void setViewport(int32_t x, int32_t y, int32_t rw, int32_t rh, bool) override {
        x0 = std::max<int>(0, x);
        y0 = std::max<int>(0, y);
        x1 = std::min<int>(w, x + rw);
        y1 = std::min<int>(h, y + rh);
    }
    void resetViewport() override { x0 = y0 = 0; x1 = w; y1 = h; }
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}
};

/* A player whose answer is `hand`; everything else a game may ask says no. */
struct Player : AppContext {
    Picture& picture;
    uint32_t hand = 0;
    uint8_t level = 1;
    explicit Player(Picture& p) : picture(p) {}
    Ui::Renderer& display() override { return picture; }
    ContentLoader& content() override { abort(); }
    uint32_t getScore(const char* key, uint32_t otherwise) override { return strcmp(key, TracingHand::KEY) ? otherwise : hand; }
    void setScore(const char*, uint32_t) override {}
    bool saveBestScore(const char*, uint32_t, bool) override { return false; }
    std::map<std::string, std::string> kept;
    void loadBlob(const char* key, void* to, size_t n) override {
        if (kept.count(key) && kept[key].size() == n) memcpy(to, kept[key].data(), n);
    }
    void saveBlob(const char* key, const void* from, size_t n) override { kept[key].assign(static_cast<const char*>(from), n); }
    void beepOk() override {}
    void beepError() override {}
    void playSound(Sound) override {}
    bool batteryLow() override { return false; }
    void pulseRgb(uint8_t, uint8_t, uint8_t, uint16_t) override {}
    void drawTopBar(const char*) override {}
    bool drawTopBarClock() override { return true; }
    void goHome() override {}
    void relaunchActiveGame() override {}
    uint8_t courseLevel(uint8_t) override { return level; }
    uint8_t courseLevelOf(const char*, uint8_t) override { return 1; }
    bool quizAt(uint8_t, Quiz::Source&) override { return false; }
    uint8_t practiceDays(uint8_t, uint16_t*, Practice::Summary*) override { return 0; }
    void setCourseLevel(uint8_t, uint8_t) override {}
    uint8_t consolePlayerCount() override { return 0; }
    uint8_t consolePlayerActive() override { return 0; }
    void consolePlayerName(uint8_t, char*, size_t) override {}
    bool consolePlayerScore(uint8_t, const char*, uint32_t&) override { return false; }
    void practiceBegin(uint8_t) override {}
    void practiceAnswer(uint8_t, bool, uint32_t) override {}
    void practiceEnd() override {}
    Practice::Summary practiceSummary(uint8_t) override { return {}; }
    uint8_t nearbySeatCount() override { return 0; }
    bool nearbySeatAt(uint8_t, NearbySeat&) override { return false; }
    bool nearbyInvite(const char*, uint8_t, bool&) override { return false; }
    bool nearbyInviteForUs(NearbySeat&) override { return false; }
    bool nearbyTakeJoin(NearbySeat&) override { return false; }
    bool nearbyPublish(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) override { return false; }
    bool nearbyEnd(uint8_t, uint8_t, uint8_t) override { return false; }
    void nearbyStop() override {}
    void nearbyStopLater() override {}
    void loadConsoleBlob(const char*, void*, size_t) override {}
    void saveConsoleBlob(const char*, const void*, size_t) override {}
    void clearConsoleBlob(const char*) override {}
    bool nearbyTurnFrom(const char*, uint8_t, NearbyTurn&) override { return false; }
    uint32_t nearbyPeerSilentMs(const char*) override { return 0; }
    uint32_t nearbyPeerAwayMs(const char*) override { return 0; }
    const char* nearbySelfId() override { return ""; }
    uint8_t nearbyFreshSession(uint8_t, uint8_t) override { return 0; }
};

/* The board's edges: a press is a finger where the last read found none. */
struct Panel {
    TouchPoint last;
    TouchPoint read(bool down, int x = 0, int y = 0) {
        TouchPoint t;
        t.down = down;
        t.justPressed = down && !last.down;
        t.justReleased = !down && last.down;
        t.x = static_cast<int16_t>(down ? x : last.x);
        t.y = static_cast<int16_t>(down ? y : last.y);
        last = t;
        return t;
    }
    void forget() { last = TouchPoint{}; }
};

enum class Frame { Nothing, Partial, Full };

Frame step(LetterTracer& t, Player& who, const TouchPoint& touch) {
    clockMs += 20;
    t.update(who, touch);
    const bool full = t.takeFullDirty();
    const bool some = t.takeDirty();
    return full ? Frame::Full : some ? Frame::Partial : Frame::Nothing;
}

enum Held { Steady, Dropped, Forgotten, Away, Tap, HELD_COUNT };
const char* const HELD[HELD_COUNT] = {"held", "held through a dropped read", "held while the panel turned", "held while the screen was away", "a tap"};

/* The answer, on a grid over every card, first over every letter. */
template <class G>
void answering(const char* name) {
    static G game;
    LetterTracer& t = game.tracer_;
    long presses = 0;
    for (int up = 0; up < 2; ++up) for (uint8_t set = 0; set < 8; ++set) {
        Picture picture(up ? 240 : 320, up ? 320 : 240);
        Player who(picture);
        game.begin(who);
        if (set >= t.setCount_) break;
        t.begin(who, set, 0);
        const int first = t.setFirstIndex(), last = t.setLastIndex();
        for (int glyph = first; glyph <= last; ++glyph) {
            t.begin(who, set, 0);
            t.glyphIndex_ = static_cast<uint8_t>(glyph);
            t.loadGlyph();
            /* Each press starts from here: planning the arrows again for every one took most of the test's time. */
            const LetterTracer opened = t;
            for (uint8_t card = 0; card < 3; ++card) for (int how = 0; how < HELD_COUNT; ++how) {
                const Rect r = LetterTracerLayout::handCard(card, up != 0);
                /* The grid moves on with the letter: together they cover the card. */
                for (int y = r.y + 4 + glyph % 4 * 7; y < r.y + r.h; y += 28) for (int x = r.x + 4 + glyph / 4 % 4 * 7; x < r.x + r.w; x += 28) {
                    t = opened;
                    Panel panel;
                    step(t, who, panel.read(true, x, y));
                    if (t.asking()) { check(false, std::string(name) + ": a card did not take its press"); continue; }
                    ++presses;
                    for (int k = 0; how != Tap && k < 8; ++k) {
                        if (how == Dropped && k == 4) step(t, who, panel.read(false));
                        if (how == Forgotten && k == 4) panel.forget();
                        if (how == Away && k == 4) t.resume();
                        step(t, who, panel.read(true, x, y));
                    }
                    const std::string where = std::string(name) + ", " + HELD[how] + ", card " + std::to_string(card) + " at " + std::to_string(x) + "," + std::to_string(y);
                    check(t.nextPoint_ == 0 && t.activeStroke_ == 0, where + ": the answer traced a dot");
                    check(!t.asking() && t.glyphIndex_ == glyph && t.setIndex_ == set, where + ": the answer pressed what is under the card");
                    for (int k = 0; k < 5; ++k) step(t, who, panel.read(false));
                    const auto& dot = t.pts_[t.strokeStart_[0]];
                    step(t, who, panel.read(true, dot.x, dot.y));
                    check(t.nextPoint_ > 0 || t.activeStroke_ > 0 || t.complete_, where + ": the next press does not trace");
                }
            }
        }
    }
    check(presses > 1000, std::string(name) + ": hardly any answer was tried");
    printf("%s: %ld answers\n", name, presses);
}

/* The press that asks again which hand it is, held: it answers nothing. */
template <class G>
void askingAgain(const char* name) {
    static G game;
    LetterTracer& t = game.tracer_;
    for (int up = 0; up < 2; ++up) for (uint32_t hand = 1; hand <= 3; ++hand) for (int how = 0; how < Tap; ++how) {
        Picture picture(up ? 240 : 320, up ? 320 : 240);
        Player who(picture);
        who.hand = hand;
        game.begin(who);
        const Rect r = t.swapsColumns() ? LetterTracerLayout::HANDS_BUTTON : t.lay().copy;
        for (int y = r.y + 2; y < r.y + r.h; y += 6) for (int x = r.x + 2; x < r.x + r.w; x += 6) {
            t.begin(who, 0, 0);
            Panel panel;
            step(t, who, panel.read(true, x, y));
            const std::string where = std::string(name) + ", " + HELD[how] + ", hand " + std::to_string(hand) + (up ? ", upright" : "") + " at " + std::to_string(x) + "," + std::to_string(y);
            if (!t.asking()) { check(false, where + ": the press did not ask"); continue; }
            for (int k = 0; k < 8; ++k) {
                if (how == Dropped && k == 4) step(t, who, panel.read(false));
                if (how == Forgotten && k == 4) panel.forget();
                if (how == Away && k == 4) t.resume();
                step(t, who, panel.read(true, x, y));
            }
            check(t.asking(), where + ": the press that asked has answered");
            for (int k = 0; k < 5; ++k) step(t, who, panel.read(false));
            const Rect card = LetterTracerLayout::handCard(1, up != 0);
            step(t, who, panel.read(true, card.x + card.w / 2, card.y + card.h / 2));
            check(!t.asking(), where + ": the next press does not answer");
        }
    }
}

/* The first dot pressed while the ball that shows the way is on it: the stop
 * the d-pad stood on is taken away by a fill wider than it, or the selector
 * goes on finding it there, answering nothing (issue 419). */
template <class G>
void underTheBall(const char* name) {
    static G game;
    LetterTracer& t = game.tracer_;
    long pressed = 0;
    for (uint32_t hand = 1; hand <= 3; ++hand) for (uint8_t set = 0; set < t.setCount_ || set == 0; ++set) {
        Picture picture(320, 240);
        Player who(picture);
        who.hand = hand;
        game.begin(who);
        t.begin(who, set, 0);
        const int first = t.setFirstIndex(), last = t.setLastIndex();
        for (int glyph = first; glyph <= last; ++glyph) {
            t.glyphIndex_ = static_cast<uint8_t>(glyph);
            t.loadGlyph();
            t.takeDirty();
            t.takeFullDirty();
            Panel panel;
            t.render(who, "", true);
            const Rect stop = t.stopDrawn_;
            const auto over = [&] {
                const Rect& b = t.ball_;
                return t.ballOnPanel_ && b.x < stop.x + stop.w && stop.x < b.x + b.w && b.y < stop.y + stop.h && stop.y < b.y + b.h;
            };
            for (int k = 0; k < 60 && !over(); ++k) if (step(t, who, panel.read(false)) != Frame::Nothing) t.render(who, "", false);
            if (!over()) continue;
            ++pressed;
            const auto dot = t.pts_[t.strokeStart_[0]];
            picture.fills.clear();
            const Frame f = step(t, who, panel.read(true, dot.x, dot.y));
            t.render(who, "", f == Frame::Full);
            bool gone = false;
            for (const Rect& r : picture.fills) gone = gone || (r.x < stop.x && r.y < stop.y && r.x + r.w > stop.x + stop.w && r.y + r.h > stop.y + stop.h);
            const std::string where = std::string(name) + ", hand " + std::to_string(hand) + ", letter " + std::to_string(glyph);
            check(t.nextPoint_ > 0 || t.activeStroke_ > 0, where + ": a press under the ball traces nothing");
            check(gone, where + ": the old stop is still there after a press under the ball");
        }
    }
    check(pressed > 50, std::string(name) + ": hardly any ball was met");
    printf("%s: %ld presses under the ball\n", name, pressed);
}

/* Every letter traced, and the copy held against one painted whole. */
template <class G>
void copying(const char* name) {
    static G game;
    LetterTracer& t = game.tracer_;
    long frames = 0;
    for (uint8_t aids = 0; aids < 3; ++aids) for (int up = 0; up < 2; ++up) for (uint32_t hand = 1; hand <= 3; ++hand) for (uint8_t set = 0; set < 8; ++set) {
        Picture picture(up ? 240 : 320, up ? 320 : 240);
        Player who(picture);
        who.hand = hand;
        game.begin(who);
        if (set >= t.setCount_) break;
        t.begin(who, set, aids);
        const int first = t.setFirstIndex(), last = t.setLastIndex();
        Panel panel;
        for (int glyph = first; glyph <= last; ++glyph) {
            t.glyphIndex_ = static_cast<uint8_t>(glyph);
            t.loadGlyph();
            t.takeDirty();
            t.takeFullDirty();
            t.render(who, "", true);
            const std::string where = std::string(name) + ", help " + std::to_string(aids) + (up ? ", upright" : "") + ", hand " + std::to_string(hand) + ", set " + std::to_string(set) + ", letter " + std::to_string(glyph);
            int guard = 0, slow = 0;
            bool same = true, beside = true;
            while (!t.complete_ && guard++ < 2000) {
                const auto& dot = t.pts_[t.strokeStart_[t.activeStroke_] + t.nextPoint_];
                const Frame f = step(t, who, panel.read(true, dot.x, dot.y));
                /* Every fifth paint comes a dot late, as a slow frame's does. */
                if ((slow += 7) % 5 == 0 && f == Frame::Partial) { t.markDirty(); continue; }
                if (f != Frame::Nothing) t.render(who, "", f == Frame::Full);
                if (f != Frame::Partial || (t.swapsColumns() && !t.copiesUp_)) continue;
                ++frames;
                LetterTracer whole = t;
                Picture other = picture;
                whole.drawCopies(other, true);
                same = same && other.p == picture.p;
                /* And beside the canvas everything is as a full paint leaves
                 * it: no erase in the letter reaches a button or the copy. */
                if (frames % 4) continue;   // slow, and what is wiped stays so
                Picture fresh(picture.w, picture.h);
                Player reader(fresh);
                LetterTracer(t).render(reader, "", true);
                const LetterTracerLayout::Layout l = t.lay();
                for (int y = l.drawY - 6; y < picture.h; ++y) for (int x = 0; x < picture.w; ++x) {
                    if (x >= l.strip(picture.w, picture.h).x && x < l.strip(picture.w, picture.h).x + l.strip(picture.w, picture.h).w && y < l.barY + LetterTracerLayout::BAR_H) continue;
                    if (fresh.at(x, y) != picture.at(x, y)) beside = false;
                }
            }
            check(t.complete_, where + ": never finished");
            check(beside, where + ": tracing wiped something beside the letter");
            check(same, where + ": the copy is not what one painted whole is");
            for (int k = 0; k < 40; ++k) step(t, who, panel.read(false));
        }
    }
    check(frames > 1000, std::string(name) + ": hardly any copy was looked at");
    printf("%s: %ld copies\n", name, frames);
}

/* What the administrator reads in Progress is made of these notes. */
template <class G>
void finishing(const char* name) {
    static G game;
    LetterTracer& t = game.tracer_;
    Picture picture(320, 240);
    Player who(picture);
    who.hand = 1;
    game.begin(who);
    Heard::take();
    Panel panel;
    for (int letter = 0; letter < 3; ++letter) {
        t.glyphIndex_ = static_cast<uint8_t>(t.setFirstIndex() + letter);
        t.loadGlyph();
        int notes = 0, guard = 0;
        const auto frame = [&](const TouchPoint& touch) {
            clockMs += 20;
            game.update(who, touch);
            if (Heard::take().what == Heard::What::Finished) ++notes;
        };
        while (!t.complete_ && guard++ < 2000) {
            const auto dot = t.pts_[t.strokeStart_[t.activeStroke_] + t.nextPoint_];
            frame(panel.read(true, dot.x, dot.y));
        }
        for (int k = 0; k < 10; ++k) frame(panel.read(false));
        check(t.complete_ && notes == 1, std::string(name) + ", letter " + std::to_string(letter) + ": Progress heard " + std::to_string(notes) + " finished, not 1");
    }
}

/* Every stage of Likho opens its own tab, and a stage of matras its own part. */
void opening() {
    static LikhoGame game;
    for (uint8_t level = 1; level <= TracingCourse::LIKHO_STAGE_COUNT; ++level) {
        const TracingCourse::Stage& s = TracingCourse::LIKHO_STAGES[level - 1];
        Picture picture(320, 240);
        Player who(picture);
        who.hand = 1;
        who.level = level;
        game.begin(who);
        const LetterTracer& t = game.tracer_;
        const bool letters = game.phase_ == LikhoGame::Phase::Pick;
        check(letters == (s.set == LikhoGame::ROWS_SET), "Likho, stage " + std::to_string(level) + ": the letters to pick from");
        check(t.setIndex_ == (s.set == TracingCourse::ANY_SET ? 0 : s.set) && t.glyphIndex_ == t.setFirstIndex() + s.from,
              "Likho, stage " + std::to_string(level) + " opens at letter " + std::to_string(t.glyphIndex_));
    }
}

/* The barakhadi by its own screens: a letter picked, its row written with one
 * sign passed by, left in the middle, taken up, finished, and the next one. */
void barakhadi() {
    using Phase = LikhoGame::Phase;
    for (int up = 0; up < 2; ++up) for (uint32_t hand = 1; hand <= 3; ++hand) {
        const std::string where = std::string("Likho's rows, hand ") + std::to_string(hand) + (up ? ", upright" : "");
        Picture picture(up ? 240 : 320, up ? 320 : 240);
        Player who(picture);
        who.hand = hand;
        static LikhoGame game;
        LetterTracer& t = game.tracer_;
        for (uint8_t level = 1; level <= TracingCourse::LIKHO_STAGE_COUNT; ++level) {
            if (TracingCourse::LIKHO_STAGES[level - 1].set == LikhoGame::ROWS_SET) who.level = level;
        }
        game.begin(who);
        Panel panel;
        const auto frame = [&](const TouchPoint& touch) {
            clockMs += 20;
            game.update(who, touch);
            if (game.needsRender()) { game.render(who); game.clearDirty(); }
        };
        const auto off = [&] { for (int k = 0; k < 50; ++k) frame(panel.read(false)); };
        const auto press = [&](const Rect& r) { frame(panel.read(true, r.x + r.w / 2, r.y + r.h / 2)); };
        const auto write = [&] {
            for (int guard = 0; !t.complete_ && guard < 2000; ++guard) {
                const auto dot = t.pts_[t.strokeStart_[t.activeStroke_] + t.nextPoint_];
                frame(panel.read(true, dot.x, dot.y));
            }
            off();
        };
        off();
        const LikhoRowLayout::Screen s = LikhoRowLayout::screenFor(picture.w, picture.h, t.hand());
        check(game.phase_ == Phase::Pick, where + ": does not open on the letters");

        /* Held on, wherever the box is, the press that picks traces nothing. */
        for (uint8_t i = 0; i < LIKHO_ROW_COUNT; ++i) {
            press(LikhoRowLayout::letterBox(s, i));
            check(game.phase_ == Phase::Trace && game.place_.row == i && t.set().count == LIKHO_ROWS[i].count, where + ": letter " + std::to_string(i) + " does not open its row");
            for (int k = 0; k < 4; ++k) press(LikhoRowLayout::letterBox(s, i));
            check(t.untouched(), where + ": the press that picked letter " + std::to_string(i) + " traced");
            off();
            press(t.lay().prev);   // before the first sign are the letters
            check(game.phase_ == Phase::Pick, where + ": Prev does not lead back to the letters");
            off();
        }

        press(LikhoRowLayout::letterBox(s, 1));
        off();
        const uint8_t signs = LIKHO_ROWS[1].count;
        for (uint8_t i = 0; i < 4; ++i) {
            if (i != 2) write();   // the third is passed by
            press(t.lay().next);
            off();
        }
        check(t.entry() == 4 && game.place_.written[1] == 0xB, where + ": four signs on");
        /* The console is switched off here. In another stage, too. */
        const uint8_t was = who.level;
        who.level = 1;
        game.begin(who);
        off();
        check(game.phase_ == Phase::Trace && t.setIndex() == LikhoGame::ROWS_SET && game.place_.row == 1 && t.entry() == 4, where + ": does not come back to the sign");
        who.level = was;
        game.begin(who);
        off();
        for (uint8_t i = 4; i < signs; ++i) {
            write();
            press(t.lay().next);
            off();
        }
        check(game.phase_ == Phase::Trace && t.entry() == 2 && !LikhoRows::isDone(game.place_, 1), where + ": the sign passed by does not come up");
        const auto rows = game.course_.done();
        write();
        check(LikhoRows::isDone(game.place_, 1), where + ": the row is not done");
        check(game.course_.done() == rows + 1, where + ": the stage does not count the row");
        press(t.lay().next);
        off();
        check(game.phase_ == Phase::RowDone, where + ": the row is not shown whole");
        press(LikhoRowLayout::signBox(s, 5));
        off();
        check(game.phase_ == Phase::Trace && t.entry() == 5, where + ": a sign of the row does not open");
        press(t.lay().next);
        off();
        check(game.phase_ == Phase::RowDone, where + ": a sign written again does not lead back to the row");
        press(s.next);
        off();
        check(game.phase_ == Phase::Trace && game.place_.row == 2 && t.entry() == 0, where + ": the next letter does not open");
        /* Another tab lets the row go: the next visit opens at the stage. */
        press(LetterTracerLayout::setTabRect(t.lay(), 0));
        off();
        check(t.setIndex() == 0 && game.place_.open == 0, where + ": the row is still open behind another tab");
        press(LetterTracerLayout::setTabRect(t.lay(), 2));
        off();
        check(game.phase_ == Phase::Pick, where + ": the tab does not show the letters");
        press(LetterTracerLayout::setTabRect(t.lay(), 3));
        off();
        check(game.phase_ == Phase::Trace && t.setIndex() == 3, where + ": a tab does not leave the letters");
    }
}

/* A letter of six strokes numbered 1 2 3 4 6 reads as a mistake. */
void numbering() {
    static LikhoGame game;
    LetterTracer& t = game.tracer_;
    long numbers = 0;
    for (int up = 0; up < 2; ++up) for (uint32_t hand = 1; hand <= 3; ++hand) {
        Picture picture(up ? 240 : 320, up ? 320 : 240);
        Player who(picture);
        who.hand = hand;
        game.begin(who);
        const LetterTracerLayout::Layout l = t.lay();
        const Rect in = l.strip(picture.w, picture.h);
        /* The four sets, and after them every row of the barakhadi. */
        for (int part = 0; part < t.setCount_ + LIKHO_ROW_COUNT; ++part) {
            const uint8_t set = part < t.setCount_ ? static_cast<uint8_t>(part) : LikhoGame::ROWS_SET;
            if (part < t.setCount_) t.begin(who, set, 0);
            else game.openRow(who, static_cast<uint8_t>(part - t.setCount_));
            const int first = t.setFirstIndex(), last = t.setLastIndex();
            for (int glyph = first; glyph <= last; ++glyph) {
                t.glyphIndex_ = static_cast<uint8_t>(glyph);
                t.loadGlyph();
                picture.words.clear();
                t.drawCaption(picture);
                std::string said;
                for (const auto& c : picture.words) {
                    const int half = picture.textWidth(c.said.c_str(), c.font) / 2, high = c.font == 1 ? 4 : 8;
                    said += (said.empty() ? "" : " ") + c.said;
                    check(c.x - half >= l.captionX && c.x + half <= l.captionX + l.captionW && c.y - high >= l.captionY && c.y + high <= l.captionY + l.captionH,
                          "Likho, letter " + std::to_string(glyph) + (up ? ", upright" : "") + ", hand " + std::to_string(hand) + ": '" + c.said + "' is wider or taller than the caption's place");
                }
                char buf[LetterTracer::CAPTION_MAX];
                /* "chha + aa" alone is wider than the 52 pixels upright in two
                 * hands: there a sign of a row says how it is read, whole. */
                const bool tight = t.set().run && up && hand == 3 && said == t.set().names[glyph - first] &&
                                   picture.textWidth((std::string(t.set().names[0]) + " + " + (t.set().adds[glyph - first] ? t.set().adds[glyph - first] : "")).c_str(), 1) > l.captionW;
                check(tight || said == t.caption(buf, sizeof(buf)), "Likho, letter " + std::to_string(glyph) + ": the caption says only '" + said + "'");
                if (t.set().guideOnly) {   // a word: no numbers at all
                    check(t.arrowCount_ == 0, "Likho, word " + std::to_string(glyph) + " has a number");
                    continue;
                }
                for (uint8_t s = 0; s < t.strokeCount_; ++s) {
                    if (t.glyph().strokes[s].count < 2) continue;   // a dot has no way to go
                    bool found = false;
                    for (uint8_t a = 0; a < t.arrowCount_; ++a) {
                        const auto& w = t.arrows_[a];
                        if (w.stroke != s || !w.numbered) continue;
                        found = true;
                        ++numbers;
                        check(w.labelX - 3 >= in.x && w.labelX + 3 <= in.x + in.w && w.labelY - 4 >= in.y && w.labelY + 4 <= in.y + in.h,
                              "Likho, letter " + std::to_string(glyph) + ": number " + std::to_string(s + 1) + " is outside the letter's strip");
                    }
                    check(found, "Likho, letter " + std::to_string(glyph) + (up ? ", upright" : "") + ", hand " + std::to_string(hand) + ": stroke " + std::to_string(s + 1) + " has no number");
                }
            }
            /* The picture alone, on an empty panel. */
            Picture empty(picture.w, picture.h);
            const Rect tab = LetterTracerLayout::setTabRect(l, set);
            t.drawTabPicture(empty, tab, *t.sets_[set].tab, 9);
            bool inside = true, any = false;
            for (int y = 0; y < empty.h; ++y) for (int x = 0; x < empty.w; ++x) {
                if (empty.at(x, y) != 9) continue;
                any = true;
                inside = inside && x > tab.x && y > tab.y && x < tab.x + tab.w - 1 && y < tab.y + tab.h - 1;
            }
            check(any && inside, "Likho, tab " + std::to_string(set) + (up ? ", upright" : "") + ", hand " + std::to_string(hand) + ": its picture is not inside it");
        }
    }
    check(numbers > 1000, "Likho: hardly any number was looked at");
    printf("Likho: %ld numbers\n", numbers);
}

}   // namespace

int main() {
    finishing<TraceGame>("Trace");
    finishing<CursiveGame>("Cursive");
    finishing<LikhoGame>("Likho");
    opening();
    barakhadi();
    answering<TraceGame>("Trace");
    answering<CursiveGame>("Cursive");
    answering<LikhoGame>("Likho");
    askingAgain<TraceGame>("Trace");
    askingAgain<CursiveGame>("Cursive");
    askingAgain<LikhoGame>("Likho");
    underTheBall<TraceGame>("Trace");
    underTheBall<CursiveGame>("Cursive");
    underTheBall<LikhoGame>("Likho");
    copying<TraceGame>("Trace");
    copying<CursiveGame>("Cursive");
    copying<LikhoGame>("Likho");
    numbering();
    printf("%s: %d failures\n", failures ? "FAILED" : "ok", failures);
    return failures ? 1 : 0;
}
