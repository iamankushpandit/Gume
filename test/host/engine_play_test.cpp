// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Host-side test of the game maker's engine (wasm/engine/), played on a pack
// this file writes byte by byte from wasm/engine/pack.h: the packer is Python
// and has its own tests, so here nothing but that header says what a game is.
// A quiz of two questions: the one that was missed comes again, a heart goes,
// the last page counts only right answers. A story: its ways lead where the
// pack says and a scene with none ends it. A board: one square a press, a wall
// stops, a point is taken once, the goal ends the round. The example games are
// played by tools/game_maker/engine/test_engine.py.
//
// The engine is C and is compiled here as C++, which is all this line can ask
// for; test_engine.py compiles it as what it is, with every warning on.
//
//   g++ -std=c++17 -w -fpermissive -D_Static_assert=static_assert -D_Alignas=alignas -fsanitize=undefined -fno-sanitize-recover=all test/host/engine_play_test.cpp tools/game_maker/engine/rig.c wasm/engine/core.c wasm/engine/text.c wasm/engine/pic.c wasm/engine/deck.c wasm/engine/m_choose.c wasm/engine/m_story.c wasm/engine/m_board.c -o /tmp/engine_play && /tmp/engine_play

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../../wasm/engine/engine.h"
#include "../../wasm/engine/pack.h"
extern uint8_t __heap_base[65536];
const bge_part* const bge_parts[BGE_PARTS] = {&bge_choose_part, nullptr, nullptr, &bge_board_part,
                                              nullptr, &bge_story_part, nullptr, nullptr};
struct rig_button { int32_t x, y, w, h, fill; };
struct rig_text { int32_t x, y, len; char s[64]; int32_t bg; };
extern rig_button rig_buttons[256];
extern rig_text rig_texts[512];
extern int32_t rig_button_count, rig_text_count, rig_outside, rig_best;
void rig_finger(int32_t down, int32_t x, int32_t y);
void init(void);
void frame(int32_t now);

static int checks = 0, failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            ++failures;                                                 \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);         \
        }                                                               \
    } while (0)

// ---- a pack, by hand

using Bytes = std::vector<uint8_t>;
static Bytes strings;
static std::vector<std::pair<int, Bytes>> sections;

static uint16_t say(const std::string& s) {
    const uint16_t at = static_cast<uint16_t>(strings.size());
    strings.push_back(static_cast<uint8_t>(s.size()));
    strings.insert(strings.end(), s.begin(), s.end());
    return at;
}

template <typename T>
static void put(Bytes& out, const T& v) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
    out.insert(out.end(), p, p + sizeof v);
}

static bge_page page(int kind, const char* words, const char* label = nullptr, int goes = BGE_GO_PLAY) {
    bge_page p = {};
    p.kind = static_cast<uint8_t>(kind);
    p.pic = BGE_NO_PIC;
    p.words[0] = say(words);
    if (label) {
        p.button[0].label = say(label);
        p.button[0].goes = static_cast<uint8_t>(goes);
    }
    return p;
}

static int32_t now;

static void open(int part, const Bytes& of_part, uint8_t lives, uint8_t goal) {
    bge_meta meta = {say("A game"), 0, 2, 3, 1, {static_cast<uint8_t>(part), 0, 0}, 0};
    bge_numbers numbers = {lives, goal, 1, 1, 0, 0, 0};
    bge_sounds sounds = {0, 1, 2, 3};
    Bytes pages, m, n, s;
    put(pages, uint16_t{4});
    put(pages, page(BGE_START, "Ready?", "Start"));
    put(pages, page(BGE_PLAY, "\x01 points"));
    put(pages, page(BGE_END, "\x01 right", "Again", BGE_GO_AGAIN));
    put(pages, page(BGE_LOST, "No hearts", "Again", BGE_GO_AGAIN));
    put(m, meta);
    put(n, numbers);
    put(s, sounds);
    sections = {{BGE_S_META, m}, {BGE_S_PAGES, pages}, {BGE_S_NUMBERS, n}, {BGE_S_SOUNDS, s},
                {BGE_S_STRINGS, strings}, {BGE_S_PART + part, of_part}};
    Bytes body, head;
    const size_t first = sizeof(bge_pack) + sections.size() * sizeof(bge_section);
    size_t at = (first + 3) & ~size_t{3};
    body.resize(at - first);
    Bytes table;
    for (auto& [kind, bytes] : sections) {
        bge_section e = {static_cast<uint8_t>(kind), 0, static_cast<uint16_t>(at), static_cast<uint16_t>(bytes.size())};
        put(table, e);
        while (bytes.size() % 4) bytes.push_back(0);
        body.insert(body.end(), bytes.begin(), bytes.end());
        at += bytes.size();
    }
    struct { uint8_t magic[4]; uint16_t format, total, arena; uint8_t parts, flags, page, item; uint16_t sections; }
        h = {{'B', 'G', 'P', '1'}, BGE_FORMAT, static_cast<uint16_t>(at), 0, static_cast<uint8_t>(1 << part), 0, 0, 0,
             static_cast<uint16_t>(sections.size())};
    static_assert(sizeof h == sizeof(bge_pack), "the header");
    put(head, h);
    head.insert(head.end(), table.begin(), table.end());
    head.insert(head.end(), body.begin(), body.end());
    std::memcpy(__heap_base, head.data(), head.size());
    rig_best = 0;
    now += 1000;
    init();
}

static void start_strings() { strings.assign(1, 0); }

// ---- somebody at the screen

static void wait_ms(int32_t ms) {
    for (; ms > 0; ms -= 20) frame(now += 20);
}

static void press(int32_t x, int32_t y) {
    rig_finger(1, x, y);
    wait_ms(20);
    rig_finger(0, x, y);
    wait_ms(40);
}

static bool shown(const std::string& words) {
    for (int i = 0; i < rig_text_count; ++i) {
        if (rig_texts[i].s == words) return true;
    }
    return false;
}

static bool press_button(const std::string& words) {
    for (int i = 0; i < rig_button_count; ++i) {
        const rig_button b = rig_buttons[i];
        for (int t = 0; t < rig_text_count; ++t) {
            const rig_text& w = rig_texts[t];
            if (w.s == words && w.x >= b.x && w.x < b.x + b.w && w.y >= b.y && w.y < b.y + b.h) {
                press(b.x + b.w / 2, b.y + b.h / 2);
                return true;
            }
        }
    }
    return false;
}

// ---- the parts

static void quiz(uint8_t lives, bool well) {
    start_strings();
    Bytes part;
    const uint16_t ask[2] = {say("One?"), say("Two?")}, yes[2] = {say("uno"), say("dos")}, no = say("tres");
    put(part, uint8_t{2});
    put(part, uint8_t{0});                          // as written
    for (int i = 0; i < 2; ++i) put(part, bge_choose_item{ask[i], yes[i], {no, 0, 0}, BGE_NO_PIC, 0});
    open(BGE_P_CHOOSE, part, lives, 0);
    wait_ms(40);
    CHECK(shown("Ready?"));
    CHECK(press_button("Start"));
    CHECK(shown("One?") && !shown("Two?"));
    CHECK(press_button("tres"));                    // missed: a heart, and it comes again
    CHECK(!lives || bge.lives == lives - 1);
    wait_ms(3000);
    if (lives == 1) {
        CHECK(shown("No hearts") && !shown("Two?"));
        return;
    }
    CHECK(shown("Two?"));
    CHECK(press_button(well ? "dos" : "tres"));
    wait_ms(3000);
    CHECK(shown("One?"));
    CHECK(press_button("uno"));
    wait_ms(3000);
    if (!well) {
        CHECK(shown("Two?"));
        CHECK(press_button("dos"));
        wait_ms(3000);
    }
    CHECK(shown("2 right"));
    CHECK(rig_best == 2);
    CHECK(press_button("Again"));
    CHECK(shown("One?") && shown("0 points"));
}

static void story() {
    start_strings();
    Bytes part;
    put(part, uint8_t{3});
    put(part, uint8_t{0});
    bge_scene a = {say("A door."), BGE_NO_PIC, 2, {{say("Open"), 2, 0}, {say("Knock"), 1, 0}}};
    bge_scene b = {say("Nobody."), BGE_NO_PIC, 1, {{say("Back"), 0, 0}, {0, 0, 0}}};
    bge_scene c = {say("A garden."), BGE_NO_PIC, 0, {}};
    put(part, a);
    put(part, b);
    put(part, c);
    open(BGE_P_STORY, part, 0, 0);
    wait_ms(40);
    CHECK(press_button("Start"));
    CHECK(shown("A door."));
    CHECK(press_button("Knock"));
    CHECK(shown("Nobody.") && !shown("A door."));
    CHECK(press_button("Back"));
    CHECK(shown("A door."));
    CHECK(press_button("Open"));
    CHECK(shown("A garden."));
    wait_ms(5000);
    CHECK(shown("A garden."));                      // the ending stands until it is pressed
    const rig_button on = rig_buttons[rig_button_count - 1];
    press(on.x + on.w / 2, on.y + on.h / 2);
    wait_ms(100);
    CHECK(shown("0 right"));
}

// A row over a row:  player, point, goal  /  wall, floor, floor
static void board() {
    start_strings();
    Bytes part = {2, 3};
    const uint8_t is[6] = {BGE_IS_PLAYER, BGE_IS_POINT, BGE_IS_GOAL, 0, 0, 0};
    for (uint8_t what : is) put(part, bge_legend{BGE_NO_PIC, what});
    for (uint8_t cell : {2, 3, 4, 1, 0, 0}) part.push_back(cell);
    open(BGE_P_BOARD, part, 3, 0);
    wait_ms(40);
    CHECK(press_button("Start"));
    const bge_box f = bge.field;
    const int32_t size = f.w / 3 < f.h / 2 ? f.w / 3 : f.h / 2;
    const auto at = [&](int32_t col, int32_t row) {
        press(f.x + (f.w - 3 * size) / 2 + col * size + size / 2, f.y + (f.h - 2 * size) / 2 + row * size + size / 2);
    };
    at(0, 1);                                       // a wall: nobody moves
    CHECK(bge.score == 0 && shown("0 points"));
    at(2, 0);                                       // one square only, onto the point
    CHECK(bge.score == 1 && shown("1 points"));
    at(0, 0);
    at(1, 0);                                       // back on it: it was taken
    CHECK(bge.score == 1);
    at(1, 1);
    CHECK(bge.lives == 3);
    at(2, 1);
    at(2, 0);                                       // the goal
    wait_ms(100);
    CHECK(shown("2 right"));
}

int main() {
    quiz(0, true);
    quiz(3, false);
    quiz(1, true);
    story();
    board();
    CHECK(rig_outside == 0);
    std::printf("engine_play_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
