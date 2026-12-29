// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The card slots of the two boards whose profiles left them out until 5.17.
 *
 * And the E32R40T's status light, whose red and green were wrong until then.
 *
 * The profiles themselves, compiled here: each states a whole SPI bus, on the
 * lines its maker's table gives the slot, and shares none of them with what
 * else the firmware drives on that board: the profile's other lines, and the
 * panel's, which platformio.ini gives TFT_eSPI. The FNK0104B's slot is wired for
 * SDMMC, and SPI on it is CMD as MOSI, D0 as MISO and D3 as CS.
 *
 * And looking for a card leaves the status light alone, read in the source:
 * it came on red at every start with no card in, and stayed on.
 *
 *   g++ -std=c++17 -Wall -Wextra -Iinclude test/host/board_slots_test.cpp -o /tmp/board_slots && /tmp/board_slots
 */

#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <vector>

#include "BoardProfile.h"

namespace e32r40t {
#include "boards/e32r40t.h"
}
#undef GUME_TOUCH_CAPACITIVE
#undef GUME_VERSION_TAG
#undef GUME_HAS_AUDIO_CODEC
#undef GUME_HAS_AUDIO_DAC
namespace fnk0104b {
#include "boards/fnk0104b.h"
}

static int checks = 0;
static int failures = 0;

static void check(bool ok, const char* board, const char* what) {
    ++checks;
    if (ok) return;
    ++failures;
    std::printf("FAILED %s: %s\n", board, what);
}

static std::string source(const char* path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

/* The panel's lines: every -D TFT_<line>=<pin> of the board's section. */
static std::vector<int> panelLines(const char* section) {
    static const std::string ini = source("platformio.ini");
    std::vector<int> lines;
    const size_t from = ini.find("\n[" + std::string(section) + "]");
    if (from == std::string::npos) return lines;
    const std::string body = ini.substr(from, ini.find("\n[", from + 2) - from);
    for (const char* line : {"MISO", "MOSI", "SCLK", "CS", "DC", "RST", "BL"}) {
        const std::string flag = std::string("-D TFT_") + line + "=";
        const size_t at = body.find(flag);
        if (at != std::string::npos) lines.push_back(std::stoi(body.substr(at + flag.size())));
    }
    return lines;
}

static void lightLeftAlone() {
    const std::string board = source("src/hal/Board.cpp");
    const size_t from = board.find("bool Board::mountSd() {");
    const size_t to = board.find("\n}", from);
    const bool found = from != std::string::npos && to != std::string::npos;
    check(found, "every board", "mountSd() is in src/hal/Board.cpp");
    if (!found) return;
    const std::string body = board.substr(from, to - from);
    check(body.find("Rgb(") == std::string::npos && body.find("RgbColor(") == std::string::npos,
          "every board", "looking for a card does not touch the status light");
}

static void slot(const char* name, const char* section, const BoardProfile& b, int cs, int mosi, int miso, int sclk) {
    check(b.hasSdSlot(), name, "it has a card slot, so it takes games from a card");
    check(b.sd.cs == cs && b.sd.mosi == mosi && b.sd.miso == miso && b.sd.sclk == sclk, name,
          "the slot is on its maker's pins");
    check(b.sd.spiHz >= 4000000 && b.sd.spiHz <= 25000000, name, "a speed every card takes");
    const int others[] = {
        b.panel.backlightPin, b.touch.mosi, b.touch.miso, b.touch.sclk, b.touch.cs, b.touch.irq,
        b.touch.sda, b.touch.scl, b.touch.reset, b.button.bootPin, b.rgb.r, b.rgb.g, b.rgb.b,
        b.rgb.pixel,
        b.audio.speakerPin, b.audio.i2sMclk, b.audio.i2sBclk, b.audio.i2sWordSelect,
        b.audio.i2sDataOut, b.audio.i2sDataIn, b.audio.ampEnablePin, b.battery.adcPin,
    };
    const std::vector<int> panel = panelLines(section);
    check(panel.size() >= 6, name, "platformio.ini gives the panel's lines");
    for (int line : {cs, mosi, miso, sclk}) {
        for (int other : panel) check(line != other, name, "the panel uses none of the slot's lines");
        for (int other : others) check(line != other, name, "nothing else uses the slot's lines");
    }
}

/* The light's lines as LCDWIKI gives them for every one of its boards here.
 * The E32R40T had green's line as red, so a wrong answer lit green. */
static void light(const char* name, const BoardProfile& b) {
    check(b.rgb.r == 22 && b.rgb.g == 16 && b.rgb.b == 17 && b.rgb.commonAnode, name,
          "the status light is on its maker's pins");
    for (int line : {22, 16, 17}) {
        for (int other : {b.audio.speakerPin, b.audio.ampEnablePin, b.battery.adcPin,
                          b.panel.backlightPin, b.touch.cs, b.touch.irq, b.button.bootPin}) {
            check(line != other, name, "nothing else uses the light's lines");
        }
    }
}

int main() {
    slot("E32R40T", "board_e32r40t", e32r40t::BOARD, 5, 23, 19, 18);
    slot("FNK0104B", "board_fnk0104b", fnk0104b::BOARD, 47, 40, 39, 38);
    light("E32R40T", e32r40t::BOARD);
    lightLeftAlone();
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
