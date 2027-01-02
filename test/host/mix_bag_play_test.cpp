// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Mix Bag's own screen, played: src/games/MixBagGame.cpp and what it draws
 * with, over a panel that keeps every word on it.
 *
 *   - Every explanation of every quiz is whole after an answer, inside the
 *     panel and clear of the question, in the six languages, lying down and
 *     upright. It is collected from the quizzes themselves, so a new one is in
 *     here by itself.
 *   - The best score is stored with the answer that makes it, not on the last
 *     screen; the worst is stored when a game ends.
 *   - When Timed goes on by itself, a press meant for "go on" answers nothing.
 *
 * Words are as wide as the boards' small font draws them, a Devanagari shape
 * as wide as tools/gen_lang.py measured it; the PC build draws no wider.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O1 -Wall -Wextra -Wno-missing-field-initializers -Wno-format-truncation -ffunction-sections -fdata-sections -Wl,--gc-sections -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/mix_bag_play_test.cpp src/games/MixBagGame.cpp src/games/MixBagDraw.cpp src/games/MixBagResult.cpp src/games/LevelGoal.cpp src/catalog/GameListings.cpp src/engine/QuizProviders.cpp src/games/ColorMixQuiz.cpp src/games/CountryDataTable.cpp src/games/FingersQuiz.cpp src/games/NumberLineQuiz.cpp src/games/CountingQuiz.cpp src/games/PieArt.cpp src/games/ShapeArithQuiz.cpp src/games/TimeQuiz.cpp src/games/ElementData.cpp src/games/ElementDataTable.cpp src/games/GreWordTable.cpp src/games/StateData.cpp src/ui/Lang.cpp src/ui/LangText.cpp src/ui/ModeCards.cpp src/ui/WrapLines.cpp host/src/HostLangStrings.cpp host/src/HostLangGlyphs.cpp -o /tmp/mix_bag_play_test && /tmp/mix_bag_play_test
 */
// Covers: mixbag

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "engine/AppRegistry.h"
#include "engine/QuizProviders.h"
#include "games/FlagQuiz.h"
#include "games/MixBagGame.h"
#include "games/MixBagLayout.h"
#include "games/StateImageQuiz.h"
#include "hal/Clock.h"
#include "engine/PracticeLog.h"
#include "ui/LangTable.h"
#include "ui/LangText.h"
#include "ui/Stops.h"

namespace {

int failures = 0;
void check(bool ok, const char* what, const std::string& where = "") {
    if (ok) return;
    ++failures;
    static int said = 0;
    if (said++ < 40) std::printf("FAIL: %s %s\n", what, where.c_str());
}

uint32_t now = 1000;
uint32_t rng = 0x2468ACE;

/* ---- a panel that keeps the words on it ---- */

int16_t advance(uint16_t code, uint8_t font) {
    const int16_t cell = font == 1 ? 6 : font == 2 ? 8 : 14;
    if (code < 0x80) return cell;
    const uint8_t at = font == 1 ? 0 : font == 2 ? 1 : 2;
    if (code >= LangText::PRIVATE) {
        const uint16_t i = static_cast<uint16_t>(code - LangText::PRIVATE);
        return i < LANG_PRIVATE_COUNT ? LANG_GLYPHS[at][LANG_CODE_COUNT + i].advance : 0;
    }
    const uint16_t* end = LANG_CODES + LANG_CODE_COUNT;
    const uint16_t* it = std::lower_bound(LANG_CODES, end, code);
    if (it == end || *it != code) return cell;
    const LangGlyph& g = LANG_GLYPHS[at][it - LANG_CODES];
    return g.alias != 0 ? cell : g.advance;
}

struct Words {
    std::string text;
    uint8_t font;
    int32_t x0, y0, x1, y1;     // the last two are past the end
};

/* What starts over this row is the header's, whose rows are closer than
 * Hindi's tallest letters. */
constexpr int32_t HEADER = 50;

class Panel final : public Ui::Renderer {
public:
    int16_t w = 320, h = 240;
    std::vector<Words> words;

    int16_t width() override { return w; }
    int16_t height() override { return h; }
    void fillScreen(uint16_t) override { words.clear(); }
    void fillRect(int32_t x, int32_t y, int32_t rw, int32_t rh, uint16_t) override {
        for (size_t i = 0; i < words.size();) {
            const Words& t = words[i];
            const bool clear = t.x1 <= x || t.x0 >= x + rw || t.y1 <= y || t.y0 >= y + rh;
            const bool gone = t.x0 >= x && t.x1 <= x + rw && t.y0 >= y && t.y1 <= y + rh;
            check(clear || gone || t.y0 < HEADER, "a fill cut words in two:", t.text);
            if (clear) ++i;
            else words.erase(words.begin() + static_cast<long>(i));
        }
    }
    void drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillRoundRect(int32_t x, int32_t y, int32_t rw, int32_t rh, int32_t, uint16_t c) override { fillRect(x, y, rw, rh, c); }
    void drawRoundRect(int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastHLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawFastVLine(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void drawPixel(int32_t, int32_t, uint16_t) override {}
    void drawCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void fillCircle(int32_t, int32_t, int32_t, uint16_t) override {}
    void drawTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void fillTriangle(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, uint16_t) override {}
    void setTextDatum(uint8_t d) override { datum_ = d; }
    void setTextColor(uint16_t) override {}
    void setTextColor(uint16_t, uint16_t, bool) override {}
    void setTextSize(uint8_t) override {}
    int16_t textWidth(const char* text, uint8_t font) override {
        int32_t sum = 0;
        while (*text != '\0') sum += advance(LangText::next(text), font);
        return static_cast<int16_t>(sum);
    }
    int16_t drawString(const char* text, int32_t x, int32_t y, uint8_t font) override {
        const int32_t tw = textWidth(text, font), cell = Ui::Type::height(font);
        const uint8_t across = static_cast<uint8_t>(datum_ % 3), down = static_cast<uint8_t>(datum_ / 3);
        x -= across == 1 ? tw / 2 : across == 2 ? tw : 0;
        y -= down == 1 ? cell / 2 : down == 2 ? cell : 0;
        if (tw > 0) words.push_back({text, font, x, y - Lang::above(font), x + tw, y + cell + Lang::below(font)});
        return static_cast<int16_t>(tw);
    }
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

/* ---- a console with one quiz, which asks what it is told ---- */

Quiz::Question asked;
bool replay(uint8_t, uint8_t, uint32_t, Quiz::Question& q, const Quiz::Speech&) {
    q = asked;
    return true;
}
void noPicture(Ui::Renderer&, const Quiz::Question&, const Rect&) {}
const Quiz::Provider REPLAY = {"replay", Quiz::Subject::Living, 1, Quiz::levels<3>, replay, noPicture};

class Console final : public AppContext {
public:
    Panel panel;
    std::map<std::string, uint32_t> scores;
    std::map<std::string, uint32_t> worst;
    uint8_t player = 0;
    int home = 0;

    Ui::Renderer& display() override { return panel; }
    uint32_t getScore(const char* key, uint32_t fallback) override {
        const auto it = scores.find(key);
        return it == scores.end() ? fallback : it->second;
    }
    void setScore(const char* key, uint32_t value) override { if (player != 0xFF) scores[key] = value; }
    /* As Board::saveBestScore() keeps the two. */
    bool saveBestScore(const char* key, uint32_t value, bool) override {
        if (player == 0xFF) return false;
        if (!worst.count(key) || value < worst[key]) worst[key] = value;
        if (value <= getScore(key, 0)) return false;
        scores[key] = value;
        return true;
    }
    void playSound(Sound) override {}
    void goHome() override { ++home; }
    uint8_t courseLevel(uint8_t) override { return 1; }
    uint8_t courseLevelOf(const char*, uint8_t) override { return 1; }
    void setCourseLevel(uint8_t, uint8_t) override {}
    bool quizAt(uint8_t index, Quiz::Source& out) override {
        if (index > 0) return false;
        out.provider = &REPLAY;
        out.offered = true;
        return true;
    }
    uint8_t consolePlayerActive() override { return player; }
    ContentLoader& content() override { std::abort(); }
    void loadBlob(const char*, void*, size_t) override {}
    void saveBlob(const char*, const void*, size_t) override {}
    void beepOk() override {}
    void beepError() override {}
    bool batteryLow() override { return {}; }
    void pulseRgb(uint8_t, uint8_t, uint8_t, uint16_t) override {}
    void drawTopBar(const char*) override {}
    bool drawTopBarClock() override { return {}; }
    void relaunchActiveGame() override {}
    uint8_t consolePlayerCount() override { return {}; }
    void consolePlayerName(uint8_t, char*, size_t) override {}
    bool consolePlayerScore(uint8_t, const char*, uint32_t&) override { return {}; }
    void practiceBegin(uint8_t) override {}
    void practiceAnswer(uint8_t, bool, uint32_t) override {}
    void practiceEnd() override {}
    Practice::Summary practiceSummary(uint8_t) override { return {}; }
    uint8_t practiceDays(uint8_t, uint16_t [Practice::DAYS], Practice::Summary [Practice::DAYS]) override { return {}; }
    uint8_t nearbySeatCount() override { return {}; }
    bool nearbySeatAt(uint8_t, NearbySeat&) override { return {}; }
    bool nearbyInvite(const char*, uint8_t, bool&) override { return {}; }
    bool nearbyInviteForUs(NearbySeat&) override { return {}; }
    bool nearbyTakeJoin(NearbySeat&) override { return {}; }
    bool nearbyPublish(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) override { return false; }
    bool nearbyEnd(uint8_t, uint8_t, uint8_t) override { return false; }
    void nearbyStop() override {}
    void nearbyStopLater() override {}
    void loadConsoleBlob(const char*, void*, size_t) override {}
    void saveConsoleBlob(const char*, const void*, size_t) override {}
    void clearConsoleBlob(const char*) override {}
    bool nearbyTurnFrom(const char*, uint8_t, NearbyTurn&) override { return {}; }
    uint32_t nearbyPeerSilentMs(const char*) override { return {}; }
    uint32_t nearbyPeerAwayMs(const char*) override { return {}; }
    const char* nearbySelfId() override { return ""; }
    uint8_t nearbyFreshSession(uint8_t, uint8_t) override { return {}; }
};

/* ---- playing it ---- */

struct Play {
    Console host;
    MixBagGame game;

    void draw() {
        if (!game.needsRender()) return;
        game.render(host);
        game.clearDirty();
    }
    void idle(uint32_t ms) {
        now += ms;
        game.update(host, TouchPoint{});
        draw();
    }
    void press(const Rect& r) {
        TouchPoint t;
        t.down = t.justPressed = true;
        t.x = static_cast<int16_t>(r.x + r.w / 2);
        t.y = static_cast<int16_t>(r.y + r.h / 2);
        now += 20;
        game.update(host, t);
        draw();
    }
    void start(bool timed) {
        game.requestRender();
        game.begin(host);
        draw();
        press(MixBagLayout::modeRect(host.panel.w, host.panel.h, timed ? 1 : 0));
    }
    /* The button that shows the answer, or one that does not. */
    Rect button(bool right) {
        const MixBagLayout::Layout l = MixBagLayout::layoutFor(host.panel.w, host.panel.h);
        for (uint8_t i = 0; i < 4; ++i) {
            const Rect r = MixBagLayout::answerRect(l, i);
            for (const Words& t : host.panel.words) {
                if (r.contains(static_cast<int16_t>((t.x0 + t.x1) / 2), static_cast<int16_t>((t.y0 + t.y1) / 2)) &&
                    (t.text == asked.options[0]) == right) return r;
            }
        }
        check(false, "no such answer on the screen:", asked.options[0]);
        return Rect{0, 0, 1, 1};
    }
};

void askSomething() {
    std::memset(&asked, 0, sizeof(asked));
    Quiz::put(asked.text, "Which one is it?");
    const char* const FOUR[] = {"one", "two", "three", "four"};
    for (uint8_t i = 0; i < 4; ++i) Quiz::put(asked.options[i], FOUR[i]);
}

std::string spaced(const std::string& s) {
    std::string out;
    for (const char c : s) {
        if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += c;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

/* ---- every explanation ---- */

void explanations() {
    /* What was asked, by its explanation, from a seed: the longest question
     * each one is said under. */
    struct From { const Quiz::Provider* quiz; uint8_t track, level; uint32_t seed; size_t length; };
    std::map<std::string, From> all;
    std::map<std::string, int> each;
    static Quiz::Question q;
    Lang::setCurrent(Lang::Id::English);
    for (uint8_t i = 0; Quiz::at(i) != nullptr; ++i) {
        const Quiz::Provider* p = Quiz::at(i);
        if (p->id == nullptr) continue;
        for (uint8_t track = 0; track < p->tracks; ++track) {
            for (uint8_t level = 1; level <= p->levels(track); ++level) {
                for (int n = 0; n < 3000; ++n) {
                    const uint32_t seed = Quiz::stir(rng);
                    if (!Quiz::ask(*p, track, level, seed, q, Quiz::speech())) continue;
                    if (q.fact[0] == '\0') { if (n > 60) break; continue; }
                    check(std::strlen(q.fact) < Quiz::FACT_SIZE - 1, "an explanation cut in its question:", q.fact);
                    const size_t length = std::strlen(q.text) + std::strlen(q.large);
                    const auto it = all.find(q.fact);
                    if (it == all.end()) ++each[p->id];
                    if (it == all.end() || it->second.length < length) all[q.fact] = From{p, track, level, seed, length};
                }
            }
        }
    }
    check(all.size() > 900, "hardly any explanations were found");
    for (const auto& e : each) std::printf("%s: %d explanations\n", e.first.c_str(), e.second);

    static Play play;
    for (uint8_t lang = 0; lang < static_cast<uint8_t>(Lang::Id::Count); ++lang) {
        for (const bool upright : {false, true}) {
            Lang::setCurrent(static_cast<Lang::Id>(lang));
            const std::string where = std::string(Lang::englishName(Lang::current())) + (upright ? ", upright: " : ", lying down: ");
            play.host.panel.w = upright ? 240 : 320;
            play.host.panel.h = upright ? 320 : 240;
            const Rect panel = MixBagLayout::layoutFor(play.host.panel.w, play.host.panel.h).panel;
            int alone = 0, most = 0, unsaid = 0;
            for (const auto& one : all) {
                From f = one.second;
                Quiz::ask(*f.quiz, f.track, f.level, f.seed, asked, Quiz::speech());
                /* Animals asks about a baby only where the language has a name
                 * for it, so the seed may be another animal here: look for one
                 * with this explanation. None is an explanation never said. */
                uint32_t again = f.seed;
                for (int n = 0; one.first != asked.fact && n < 3000; ++n) {
                    f.seed = Quiz::stir(again);
                    Quiz::ask(*f.quiz, f.track, f.level, f.seed, asked, Quiz::speech());
                }
                if (one.first != asked.fact) {
                    check(std::strcmp(f.quiz->id, "animals") == 0 && lang != 0, "an explanation never said,", where + one.first);
                    ++unsaid;
                    continue;
                }
                play.start(false);
                play.press(play.button(false));
                std::vector<Words> in;
                for (const Words& t : play.host.panel.words) {
                    if (t.y0 < HEADER || t.y1 <= panel.y || t.y0 >= panel.y + panel.h) continue;
                    check(t.x0 >= panel.x && t.x1 <= panel.x + panel.w && t.y0 >= panel.y && t.y1 <= panel.y + panel.h,
                          "words over the panel's edge,", where + t.text);
                    for (const Words& u : in) {
                        check(t.x1 <= u.x0 || t.x0 >= u.x1 || t.y1 <= u.y0 || t.y0 >= u.y1, "words over words,", where + one.first);
                    }
                    in.push_back(t);
                }
                std::sort(in.begin(), in.end(), [](const Words& a, const Words& b) { return a.y0 < b.y0; });
                std::string said;
                for (const Words& t : in) said += t.text + " ";
                said = spaced(said);
                const std::string why = spaced(Lang::tr(one.first.c_str()));
                const std::string both = spaced(std::string(asked.text) + " " + std::string(asked.large) + " " + why);
                check(said == why || said == both, "an explanation or its question is cut,", where + one.first);
                if (said == why) {
                    ++alone;
                    most = std::max<int>(most, static_cast<int>(in.size()));
                }
            }
            std::printf("%s%d explanations laid out, %d never said there, %d of them without the question (%d lines at most)\n",
                        where.c_str(), static_cast<int>(all.size()) - unsaid, unsaid, alone, most);
        }
    }
    Lang::setCurrent(Lang::Id::English);
}

/* ---- the best score ---- */

void bestKept() {
    askSomething();
    for (const bool timed : {false, true}) {
        const std::string way = timed ? "Timed" : "Practice";
        const char* key = timed ? mixBagAppMetadata().score->bestKey : "mixPracBest";
        static Play play;
        play.host.scores.clear();
        play.host.worst.clear();
        play.start(timed);
        const auto goOn = [&]() {
            if (timed) play.idle(5000), play.idle(1000);
            else play.idle(100), play.press(Rect{100, 60, 2, 2});
        };
        for (uint32_t right = 1; right <= 3; ++right) {
            play.press(play.button(true));
            check(play.host.getScore(key, 0) == right, "a right answer did not store the best score,", way);
            check(play.host.worst.empty(), "a game under way was stored as the worst,", way);
            goOn();
        }
        for (int miss = 1; miss <= 5; ++miss) {
            play.press(play.button(false));
            if (miss < 5) goOn();
        }
        /* Home here, with the last answer still on show. */
        play.game.end(play.host);
        check(play.host.getScore(key, 0) == 3 && play.host.worst[key] == 3, "a finished game was not stored before its chart,", way);
        /* A poorer game takes nothing away, and Guest leaves nothing. */
        play.start(timed);
        play.press(play.button(true));
        check(play.host.getScore(key, 0) == 3, "a poorer game replaced the best,", way);
        play.host.scores.clear();
        play.host.player = 0xFF;
        play.start(timed);
        play.press(play.button(true));
        check(play.host.scores.empty(), "Guest's score was stored,", way);
        play.host.player = 0;
    }
}

/* ---- Timed going on by itself ---- */

void pressTooLate() {
    askSomething();
    static Play play;
    const char* key = mixBagAppMetadata().score->bestKey;
    const auto restart = [&]() {
        play.host.scores.clear();
        play.start(true);
        play.press(play.button(true));
        check(play.host.getScore(key, 0) == 1, "the first answer was not taken");
    };
    restart();
    play.idle(1000);                       // the next question is up
    play.idle(80);
    play.press(play.button(true));
    check(play.host.getScore(key, 0) == 1, "a press meant for the last answer answered the next question");
    play.idle(500);
    play.press(play.button(true));
    check(play.host.getScore(key, 0) == 2, "a press a moment later is not taken");
    /* A player who goes on by a press is waiting for nothing. */
    play.idle(100);
    play.press(play.button(true));
    play.press(play.button(true));
    check(play.host.getScore(key, 0) == 3, "a press after going on by a press is not taken");
    /* Slept through: the wait is not over by the time that passed. */
    restart();
    play.idle(1000);
    now += 60000;
    play.game.resume(play.host, 60000);
    play.press(play.button(true));
    check(play.host.getScore(key, 0) == 1, "time away ended the wait");
}

}   // namespace

/* ---- what the screen asks of the rest of the firmware ---- */

uint32_t millis() { return now; }
uint32_t esp_random() { return Quiz::stir(rng); }
const char* FlagQuiz::countryName(const char* iso2) { return iso2; }
void FlagQuiz::draw(Ui::Renderer&, const Quiz::Question&, const Rect&) {}
void StateImageQuiz::drawFlag(Ui::Renderer&, const Quiz::Question&, const Rect&) {}
void StateImageQuiz::drawMap(Ui::Renderer&, const Quiz::Question&, const Rect&) {}
void Clock::monthDay(uint8_t, uint8_t, char* out, size_t) { *out = '\0'; }
void Practice::dateOf(uint16_t, int&, int&, int&) {}
void drawLauncherIcon(Ui::Renderer&, LauncherIcon, const Rect&, uint16_t, int16_t, int16_t) {}

namespace Ui {
uint16_t bg() { return 0; }
uint16_t panel() { return 0; }
uint16_t surface() { return 0; }
uint16_t outline() { return 0; }
uint16_t text() { return 0; }
uint16_t muted() { return 0; }
uint16_t accent() { return 0; }
uint16_t success() { return 0; }
uint16_t error() { return 0; }
uint16_t warning() { return 0; }
uint16_t tileFill(uint8_t) { return 0; }
uint16_t rgb(uint8_t, uint8_t, uint8_t) { return 0; }
uint16_t shade(uint16_t c, uint8_t) { return c; }
uint16_t inkFor(uint16_t c) { return c; }
uint16_t onFill(uint16_t c) { return c; }
uint16_t onFillSoft(uint16_t c) { return c; }
uint16_t readOn(uint16_t c, uint16_t) { return c; }
uint16_t seenOn(uint16_t c, uint16_t) { return c; }
void clear(Renderer& tft) { tft.fillScreen(0); }
void setBoardStops(const Rect&, bool, const Rect&) {}
void clearBoardStops() {}
void drawTick(Renderer&, int16_t, int16_t, uint16_t) {}
void drawHopArc(Renderer&, int16_t, int16_t, int16_t, int16_t, uint16_t, bool) {}
void drawStarShape(Renderer&, int16_t, int16_t, int16_t, uint16_t, bool) {}
void drawTriangleShape(Renderer&, int16_t, int16_t, int16_t, uint16_t, bool) {}
void fitInto(Renderer&, const char* s, char* out, size_t size, int16_t, uint8_t) { LangText::copy(out, size, s); }
/* How a label is laid in a button is answers_whole_test.cpp's to hold. */
void drawButtonLabel(Renderer& tft, const Rect& r, const char* label, uint16_t, uint16_t, uint8_t) {
    if (label[0] != '\0') static_cast<Panel&>(tft).words.push_back({label, 2, r.x + 4, r.y + 4, r.x + r.w - 4, r.y + r.h - 4});
}
void drawButton(Renderer& tft, const Rect& r, const String& label, uint16_t, uint16_t, uint16_t, bool, uint8_t) {
    tft.fillRect(r.x, r.y, r.w, r.h, 0);
    drawButtonLabel(tft, r, label.c_str(), 0, 0, 2);
}
}   // namespace Ui

int main() {
    explanations();
    bestKept();
    pressTooLate();
    if (failures) {
        std::printf("mix bag, played: %d FAILED\n", failures);
        return 1;
    }
    std::printf("mix bag, played: passed\n");
    return 0;
}
