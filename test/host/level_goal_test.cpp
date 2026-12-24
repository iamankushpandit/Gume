// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// The dots every quiz shows beside its level (src/games/LevelGoal.h) against
// the ladder that decides the level: full dots and "n more" are the meter's
// after every answer, and a player who gives n right answers in a row moves
// up on the n-th and not before.
//
// Then what is drawn, on a stand-in for the panel whose letters are 8 wide in
// Text and 6 in Caption, in rooms of every width: a whole row of dots or
// none, all of the words or none of them, and nothing outside the room.
//
//   g++ -std=c++17 -Wall -Wextra "-DGUME_BOARD_HEADER=\"boards/host.h\"" -Ihost/shim -Ihost/src -Ihost -Isrc -Iinclude test/host/level_goal_test.cpp src/games/LevelGoal.cpp -o level_goal_test

#include "games/LevelGoal.h"
#include "ui/Lang.h"
#include "ui/Renderer.h"
#include "ui/Type.h"
#include "ui/Ui.h"

#include <stdio.h>
#include <string.h>
#include <string>

/* What LevelGoal.cpp asks of the rest of the firmware. The words come out
 * long when `longWords` is set, as a translation's do. */
static bool longWords = false;
const char* Lang::tr(const char* english) {
    if (!longWords) return english;
    if (strcmp(english, "%u more to Level %u") == 0) return "Encore %u avant le niveau %u";
    if (strcmp(english, "Top level") == 0) return "Niveau le plus haut";
    return english;
}
namespace Ui {
uint16_t bg() { return 0; }
uint16_t text() { return 1; }
uint16_t muted() { return 2; }
uint16_t success() { return 3; }
uint16_t warning() { return 4; }
uint16_t readOn(uint16_t ink, uint16_t) { return ink; }
uint8_t wrapLines(Renderer& tft, const char* text, int16_t maxW, uint8_t font,
                  char (*lines)[WRAP_LINE_MAX], uint8_t maxLines) {
    std::string line, all = text;
    uint8_t n = 0;
    auto put = [&] {
        if (n < maxLines) snprintf(lines[n], WRAP_LINE_MAX, "%s", line.c_str());
        ++n;
    };
    for (size_t at = 0; at < all.size();) {
        const size_t end = std::min(all.find(' ', at), all.size());
        const std::string word = all.substr(at, end - at);
        const std::string longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && tft.textWidth(longer.c_str(), font) > maxW) {
            put();
            line = word;
        } else {
            line = longer;
        }
        at = end + 1;
    }
    put();
    return n;
}
}  // namespace Ui

static int failures = 0;
static void check(bool ok, const char* what, int a, int b) {
    if (ok) return;
    ++failures;
    printf("FAIL %s (%d, %d)\n", what, a, b);
}

class Panel final : public Ui::Renderer {
public:
    using Renderer::drawString;
    using Renderer::textWidth;
    Rect room{};
    int dots = 0, full = 0, outside = 0;
    std::string words;
    void start(const Rect& r) { room = r; dots = full = outside = 0; words.clear(); }
    void in(int x0, int x1, int y) {
        if (x0 < room.x || x1 > room.x + room.w || y < room.y || y > room.y + room.h) ++outside;
    }

    int16_t width() override { return 320; }
    int16_t height() override { return 240; }
    void fillCircle(int32_t x, int32_t y, int32_t r, uint16_t colour) override {
        if (r != LevelGoal::DOT_R) return;            // the hole in a ring
        ++dots;
        if (colour == Ui::success()) ++full;
        in(x - r, x + r + 1, y);
    }
    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t) override {
        in(x, x + w, y);
        in(x, x + w, y + h);
    }
    void setTextDatum(uint8_t datum) override { datum_ = datum; }
    int16_t textWidth(const char* text, uint8_t font) override {
        return static_cast<int16_t>(strlen(text) * (font == Ui::Type::Text ? 8 : 6));
    }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font) override {
        const int w = textWidth(text, font);
        const int left = datum_ == MC_DATUM ? x - w / 2 : x;
        in(left, left + w, y);
        if (!words.empty()) words += ' ';
        words += text;
        return static_cast<int16_t>(w);
    }

    void fillScreen(uint16_t) override {}
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastHLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastVLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawPixel(int32_t, int32_t, uint16_t) override {}
    void drawCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    void setViewport(int32_t, int32_t, int32_t, int32_t, bool) override {}
    void resetViewport() override {}
    void startWrite() override {}
    void endWrite() override {}
    void setAddrWindow(int32_t, int32_t, int32_t, int32_t) override {}
    bool getSwapBytes() override { return false; }
    void setSwapBytes(bool) override {}
    void pushPixels(uint16_t*, uint32_t) override {}

private:
    uint8_t datum_ = TL_DATUM;
};

/* Every way of drawing it, in a room of every width. */
static void drawn(const Course::Ladder& ladder) {
    Panel panel;
    char more[96];
    snprintf(more, sizeof(more), Lang::tr("%u more to Level %u"), LevelGoal::toGo(ladder), ladder.level() + 1);
    const std::string top = Lang::tr("Top level"), say = ladder.atTop() ? "" : more;
    const int full = LevelGoal::full(ladder, false);
    for (int w = 0; w <= 320; ++w) {
        const Rect room{5, 40, static_cast<int16_t>(w), 72};
        LevelGoal goal;

        panel.start(room);
        goal.draw(panel, ladder, false, room);
        if (ladder.atTop()) {
            const bool fits = static_cast<int>(top.size()) * 6 <= w;
            check(panel.words == (fits ? top : ""), "Top level whole, or not at all", w, 0);
            check(panel.dots == (!fits && w >= LevelGoal::ROW_W ? LevelGoal::DOTS : 0) && panel.full == panel.dots,
                  "a full row where Top level does not fit", w, panel.dots);
        } else {
            check(panel.dots == (w >= LevelGoal::ROW_W ? LevelGoal::DOTS : 0), "a whole row or none", w, panel.dots);
            check(panel.full == (panel.dots ? full : 0), "with the meter's dots full", w, panel.full);
        }
        check(panel.outside == 0, "the row stays in its room", w, panel.outside);
        panel.start(room);
        goal.draw(panel, ladder, false, room);
        check(panel.dots == 0 && panel.words.empty(), "nothing is drawn twice", w, panel.dots);

        char out[96];
        const bool whole = LevelGoal::words(panel, ladder, static_cast<int16_t>(w), out, sizeof(out));
        check(whole == (!say.empty() && static_cast<int>(say.size()) * 8 <= w), "words() only where they fit", w, whole);
        check(!whole || say == out, "and then all of them", w, 0);
        check(!LevelGoal::words(panel, ladder, 320, out, 8), "never cut by a short buffer", w, 0);

        panel.start(room);
        LevelGoal::line(panel, ladder, room, Ui::Type::Text);
        check(panel.words.empty() || panel.words == say, "line() is whole or empty", w, 0);
        check(say.empty() || (panel.words == say) == (static_cast<int>(say.size()) * 6 <= w), "line() falls to Caption", w, 0);
        check(panel.outside == 0, "line() stays in its room", w, panel.outside);

        panel.start(room);
        LevelGoal::column(panel, ladder, false, room);
        check(panel.words.empty() || panel.words == say, "column() is whole or empty", w, 0);
        check(panel.outside == 0, "column() stays in its room", w, panel.outside);

        if (w < LevelGoal::ROW_W) continue;          // row() has a line of its own
        for (const char* banner : {static_cast<const char*>(nullptr), "Level 2: Days before"}) {
            const std::string words = banner ? banner : ladder.atTop() ? top : say;
            goal.forget();
            panel.start(room);
            goal.row(panel, ladder, false, room, banner);
            check(panel.dots == (ladder.atTop() ? 0 : LevelGoal::DOTS), "row() has every dot", w, panel.dots);
            check(panel.words.empty() || panel.words == words, "row() is whole or empty", w, 0);
            check(w < 300 || panel.words == words, "and there where the line is wide", w, 0);
            check(panel.outside == 0, "row() stays in its room", w, panel.outside);
        }
    }
}

int main() {
    using Course::Ladder;
    unsigned seed = 161;
    Ladder ladder;
    ladder.start(5, 0);
    check(LevelGoal::full(ladder, false) == 0, "a visit starts with no dot full", 0, 0);
    check(LevelGoal::toGo(ladder) == LevelGoal::DOTS, "and a whole row to go", LevelGoal::toGo(ladder), 0);

    for (int i = 0; i < 20000; ++i) {
        seed = seed * 1103515245u + 12345u;
        const bool right = ((seed >> 16) & 7) < 5;
        const uint8_t before = LevelGoal::full(ladder, false);
        const uint8_t levelBefore = ladder.level();
        const Ladder::Step step = ladder.answer(right);
        const int full = LevelGoal::full(ladder, false), toGo = LevelGoal::toGo(ladder);
        check(full >= 0 && full <= LevelGoal::DOTS, "never more dots than the row has", full, i);
        check(full == (ladder.meter() > 0 ? ladder.meter() : 0), "the full dots are the meter", full, ladder.meter());
        check(LevelGoal::full(ladder, step == Ladder::Step::Up) == LevelGoal::DOTS || step != Ladder::Step::Up,
              "a step up shows a whole row", full, i);
        if (step == Ladder::Step::Stay && right && ladder.meter() > 0 && before < LevelGoal::DOTS) {
            check(full == before + 1, "a right answer fills one", before, full);
        }
        if (step == Ladder::Step::Stay && !right) {
            check(full == (before > 2 ? before - 2 : 0), "a miss empties two", before, full);
        }
        /* "n more to Level m": exactly n, whatever came before. */
        if (!ladder.atTop()) {
            Ladder ahead = ladder;
            for (int n = 1; n <= toGo; ++n) {
                const Ladder::Step s = ahead.answer(true);
                check((s == Ladder::Step::Up) == (n == toGo), "n more right answers move up on the n-th", n, toGo);
            }
            check(ahead.level() == ladder.level() + 1, "to the level the words name", ahead.level(), levelBefore);
        } else if (((seed >> 20) & 31) == 0) {
            ladder.setLevel(1);   // and climb again
        }
    }
    for (const bool lengthened : {false, true}) {
        longWords = lengthened;
        for (uint8_t level = 1; level <= 5; ++level) {
            ladder.start(5, level);
            for (const bool right : {true, true, true, false, false, false}) {
                drawn(ladder);
                ladder.answer(right);
            }
        }
    }
    printf(failures ? "%d failed\n" : "level goal: ok\n", failures);
    return failures ? 1 : 0;
}
