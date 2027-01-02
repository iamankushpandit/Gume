// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

// Covers: profiles
//
// Editing players is the administrator's alone (issue 188): PickerEdit's rule,
// and that ProfileApp asks it at every door. Build and run:
//
//   g++ -std=c++17 -O2 -Wall -Wextra -Isrc test/host/picker_edit_test.cpp -o picker_edit_test && ./picker_edit_test
//
// The rule is four lines; most of this test is the second half, which reads
// ProfileApp's sources and fails if a door to a change does not ask the rule:
// the pencil and Add Player drawn and pressed, rename and add, the games'
// ticks, Remove, and Theme and saver.

#include "games/PickerEdit.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

namespace {
int checks = 0, failures = 0;
#define CHECK(cond, what)                                   \
    do {                                                    \
        ++checks;                                           \
        if (!(cond)) {                                      \
            ++failures;                                     \
            std::printf("FAILED line %d: %s\n", __LINE__, what); \
        }                                                   \
    } while (0)

std::string read(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

/* The body of the function whose definition starts with `head`. */
std::string body(const std::string& src, const std::string& head) {
    const size_t at = src.find(head);
    if (at == std::string::npos) return "";
    size_t open = src.find('{', at);
    int depth = 0;
    for (size_t i = open; i < src.size(); ++i) {
        if (src[i] == '{') ++depth;
        if (src[i] == '}' && --depth == 0) return src.substr(open, i - open + 1);
    }
    return "";
}

bool has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }

void rule() {
    using namespace PickerEdit;
    Visit v;
    CHECK(!shown(false), "a player or Guest sees a pencil or Add Player");
    CHECK(shown(true), "the administrator sees no pencil");
    CHECK(!allowed(v, false) && !allowed(v, true), "a change allowed before any PIN");
    CHECK(needsPin(v, true), "the administrator's first pencil asks no PIN");
    CHECK(!needsPin(v, false), "a player is offered a PIN pad for a pencil they cannot see");
    v.granted();
    CHECK(allowed(v, true) && !needsPin(v, true), "the PIN is not good for the rest of the visit");
    CHECK(!allowed(v, false), "a PIN given in the administrator's session lets a player edit");
    v.forget();
    CHECK(!allowed(v, true) && needsPin(v, true), "the PIN outlives the visit");
}

void doors() {
    const std::string app = read("src/games/ProfileApp.cpp");
    const std::string draw = read("src/games/ProfileDraw.cpp");
    const std::string pin = read("src/games/ProfilePin.cpp");
    const std::string ren = read("src/games/ProfileRename.cpp");
    const std::string look = read("src/games/ProfileLook.cpp");
    const std::string give = read("src/games/ProfileGive.cpp");
    CHECK(!give.empty() && !app.empty() && !draw.empty() && !pin.empty() && !ren.empty() && !look.empty(),
          "the picker's sources are not where they were (run from the repository's top)");

    const std::string pick = body(app, "void ProfileApp::updatePick(");
    CHECK(has(pick, "editShown("), "updatePick() presses a pencil or Add Player without asking shown()");
    CHECK(has(pick, "openEdit("), "a pencil opens the menu without the PIN");
    const std::string open = body(app, "void ProfileApp::openEdit(");
    CHECK(has(open, "PickerEdit::needsPin(") && has(open, "editAllowed("),
          "openEdit() does not ask for the PIN first");

    const std::string up = body(app, "void ProfileApp::update(");
    CHECK(has(up, "editPhase()") && has(up, "editAllowed("),
          "update() reaches the menu, rename, games or look without asking allowed()");
    CHECK(has(up, "removePlayer") && has(body(app, "bool ProfileApp::mayRemove("), "editAllowed("),
          "Remove does not ask allowed()");
    const std::string turn = body(give, "void ProfileApp::tickGame(");
    const size_t tick = turn.find("setGameVisibleFor");
    CHECK(tick != std::string::npos && turn.rfind("editAllowed(", tick) != std::string::npos,
          "a game's tick changes without asking allowed()");
    CHECK(!has(app, "setGameVisibleFor"), "a tick is changed past tickGame()");

    const std::string accept = body(ren, "void ProfileApp::applyRenameKey(");
    const size_t add = accept.find("addPlayer");
    CHECK(add != std::string::npos && accept.rfind("editAllowed(", add) != std::string::npos,
          "rename or add stores without asking allowed()");
    CHECK(has(body(look, "bool ProfileApp::lookOffered("), "editAllowed("),
          "Theme and saver is offered without asking allowed()");

    const std::string confirm = body(pin, "void ProfileApp::confirmPin(");
    CHECK(has(confirm, "edit_.granted()"), "a right PIN for a pencil is not remembered for the visit");
    CHECK(has(confirm, "edit_.forget()"), "choosing a player keeps the PIN");
    CHECK(has(body(app, "void ProfileApp::begin("), "edit_.forget()"), "a new visit starts with the PIN");
    CHECK(has(body(app, "void ProfileApp::resume("), "edit_.forget()"),
          "coming back from an idle keeps the PIN");
    CHECK(has(body(app, "void ProfileApp::end("), "edit_.forget()"), "leaving the screen keeps the PIN");

    const std::string player = body(draw, "void ProfileApp::drawPlayer(");
    const size_t sign = player.find("drawEditSign");
    CHECK(sign != std::string::npos && player.rfind("editShown(", sign) != std::string::npos,
          "the pencil is drawn for a player who may not edit");
    const std::string pickDraw = body(draw, "void ProfileApp::renderPick(");
    const size_t plus = pickDraw.find("drawAddPlayer(");
    CHECK(plus != std::string::npos && pickDraw.rfind("editShown(", plus) != std::string::npos,
          "Add Player is drawn for a player who may not add one");
}
}  // namespace

int main() {
    rule();
    doors();
    std::printf("picker_edit_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
