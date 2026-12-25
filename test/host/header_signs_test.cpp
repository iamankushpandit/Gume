// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The signs of a header are one family, held to it by their pixels.
 *
 * The rule is in src/ui/Ui.h (SIGN_H, SIGN_LINE, inkFor()) and the drawings
 * are src/ui/HeaderSigns.cpp. This draws every one of them, in every state,
 * on a panel that lights the pixels the boards' driver lights, and fails on
 *
 *   - a sign that is not SIGN_H rows tall, first row to last, or that is
 *     wider than the box (Wi-Fi, Bluetooth and the battery have a width of
 *     their own), or that is not in the middle of its slot
 *   - a line thinner than SIGN_LINE, or a second colour
 *   - an "off" that is another size than its "on", or looks the same
 *   - a sign that ought to be even and is not: Wi-Fi's fan was drawn about
 *     one column and its dot about another
 *
 * and, for a platform that draws the strokes itself, on a stroke that leaves
 * the box. What the ink is worth on each theme's grounds is
 * tools/check_contrast.py's.
 *
 * With `show` it prints the signs, and with `write` it writes them to
 * tools/header_signs.txt, which the mock-ups are drawn from. A picture there
 * that is not the one drawn here fails too: write it again, and run
 * tools/gen_screens.py.
 *
 * Build and run from the repository root:
 *   g++ -std=c++17 -O2 -Wall -Wextra -I src -I include -I host -I host/shim -DGUME_BOARD_HEADER='"boards/host.h"' test/host/header_signs_test.cpp src/ui/HeaderSigns.cpp src/ui/LauncherIcons.cpp src/ui/LauncherIconArt.cpp -o /tmp/header_signs_test && /tmp/header_signs_test
 */

#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>

#include "ui/HeaderSigns.h"
#include "ui/LauncherIcons.h"

#include "PanelPixels.h"

namespace {
constexpr uint16_t GROUND = 0x0843, INK = 0xF7BE, UNLIT = 0x5AEB;
}

/* Standing in for Ui.cpp, which would bring the whole firmware with it. */
namespace Ui {
uint16_t inkFor(uint16_t ground) { return ground == GROUND ? INK : 0xF81F; }
uint16_t signUnlit(uint16_t ground) { return ground == GROUND ? UNLIT : 0xF81F; }
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
uint16_t shade(uint16_t colour, uint8_t) { return colour; }
void drawTriangleShape(Ui::Renderer&, int16_t, int16_t, int16_t, uint16_t, bool) {}
}   // namespace Ui

namespace {

int failures = 0;
void fail(const std::string& sign, const char* what) {
    std::printf("FAIL %-18s %s\n", sign.c_str(), what);
    ++failures;
}

constexpr int16_t CX = 30, CY = 20;   // the middle of the slot
const Rect SLOT{CX - Ui::CONTROL_H / 2, CY - Ui::CONTROL_H / 2, Ui::CONTROL_H, Ui::CONTROL_H};

enum Rules : unsigned {
    OwnWidth = 1,    // a shape wider or narrower than the box may be
    EvenSides = 2,   // left and right are each other's mirror
    EvenEnds = 4,    // top and bottom are
    EvenTurn = 32,   // turned upside down it is itself
    ThinLine = 8,    // has a line of one pixel, for the reason in HeaderSigns.cpp
    HasUnlit = 16,   // may show the unlit colour
    Struck = 64,     // under the slash, which cuts its lines: they are measured without it
};

struct Sign {
    const char* name;
    unsigned rules;
    std::function<void(Ui::Renderer&)> draw;
};

struct Shape {
    int x0 = 99, y0 = 99, x1 = -1, y1 = -1;
    int w() const { return x1 - x0 + 1; }
    int h() const { return y1 - y0 + 1; }
};

Shape shapeOf(const PanelPixels& p) {
    Shape s;
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 60; ++x) {
            if (p.at(x, y) == GROUND) continue;
            s.x0 = std::min(s.x0, x); s.x1 = std::max(s.x1, x);
            s.y0 = std::min(s.y0, y); s.y1 = std::max(s.y1, y);
        }
    }
    return s;
}

/* The longest piece of the sign that is thinner than SIGN_LINE: drawn pixels
 * with fewer than that many in their row or in their column, counted along
 * their neighbours. A point -- a roof's ridge, the end of an arc -- is one or
 * two of them; a line is more. */
int thin(const PanelPixels& p, const Shape& s) {
    auto lit = [&](int x, int y) { return x >= 0 && y >= 0 && x < 60 && y < 40 && p.at(x, y) != GROUND; };
    auto across = [&](int x, int y, int dx, int dy) {
        int n = 1;
        for (int k = 1; lit(x + k * dx, y + k * dy); ++k) ++n;
        for (int k = 1; lit(x - k * dx, y - k * dy); ++k) ++n;
        return n;
    };
    bool lone[40][60] = {};
    for (int y = s.y0; y <= s.y1; ++y) {
        for (int x = s.x0; x <= s.x1; ++x) {
            lone[y][x] = lit(x, y) && std::min(across(x, y, 1, 0), across(x, y, 0, 1)) < Ui::SIGN_LINE;
        }
    }
    std::function<int(int, int)> run = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= 60 || y >= 40 || !lone[y][x]) return 0;
        lone[y][x] = false;
        int n = 1;
        for (int j = -1; j <= 1; ++j) {
            for (int i = -1; i <= 1; ++i) n += run(x + i, y + j);
        }
        return n;
    };
    int most = 0;
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 60; ++x) most = std::max(most, run(x, y));
    }
    return most;
}

int uneven(const PanelPixels& p, const Shape& s, bool sides, bool ends) {
    int n = 0;
    for (int y = s.y0; y <= s.y1; ++y) {
        for (int x = s.x0; x <= s.x1; ++x) {
            n += p.at(x, y) != p.at(sides ? s.x0 + s.x1 - x : x, ends ? s.y0 + s.y1 - y : y);
        }
    }
    return n;
}

/* Every sign as rows of # (the ink), + (unlit) and . (the ground), which is
 * tools/header_signs.txt: the mock-ups' pictures of the signs, so that what
 * tools/gen_screens.py draws in a header is what the console draws. The
 * battery is not in it, having a number. */
std::string g_pictures;

std::string picture(const PanelPixels& p, const Shape& s) {
    std::string out;
    for (int y = s.y0; y <= s.y1; ++y) {
        for (int x = s.x0; x <= s.x1; ++x) {
            const uint16_t c = p.at(x, y);
            out += c == GROUND ? '.' : c == UNLIT ? '+' : '#';
        }
        out += '\n';
    }
    return out;
}

Shape check(const Sign& sign, bool show) {
    PanelPixels p(60, 40, GROUND);
    sign.draw(p);
    const Shape s = shapeOf(p);
    const int t = thin(p, s);
    std::printf("%-18s %2d x %2d, columns %+d..%+d, rows %+d..%+d, thinnest run %d\n", sign.name, s.w(), s.h(),
                s.x0 - CX, s.x1 - CX, s.y0 - CY, s.y1 - CY, t);
    if (show) std::printf("%s", picture(p, s).c_str());
    if (!std::strstr(sign.name, "battery")) {
        g_pictures += std::string(sign.name) + ' ' + std::to_string(s.x0 - CX) + '\n' + picture(p, s) + '\n';
    }
    if (s.h() != Ui::SIGN_H || s.y0 != CY - Ui::SIGN_H / 2) fail(sign.name, "is not the family's height, on its middle row");
    if (!(sign.rules & OwnWidth) && s.w() > Ui::SIGN_H) fail(sign.name, "is wider than the box");
    if (!(sign.rules & OwnWidth) && std::abs((s.x0 + s.x1) - 2 * CX) > 1) fail(sign.name, "is not in the middle of its slot");
    if (!(sign.rules & (ThinLine | Struck)) && t > 2) fail(sign.name, "has a line thinner than SIGN_LINE");
    if ((sign.rules & EvenSides) && uneven(p, s, true, false)) fail(sign.name, "is not the same left and right");
    if ((sign.rules & EvenEnds) && uneven(p, s, false, true)) fail(sign.name, "is not the same top and bottom");
    if ((sign.rules & EvenTurn) && uneven(p, s, true, true)) fail(sign.name, "is not the same turned round");
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 60; ++x) {
            const uint16_t c = p.at(x, y);
            if (c == GROUND || c == INK || (c == UNLIT && (sign.rules & HasUnlit))) continue;
            fail(sign.name, "has a colour that is not the ground's ink");
            return s;
        }
    }

    /* The same sign where the platform draws the strokes. */
    PanelPixels fine(60, 40, GROUND);
    fine.smooth = true;
    sign.draw(fine);
    const float half = Ui::SIGN_H / 2.0f, side = (sign.rules & OwnWidth) ? 9.0f : half;
    for (const auto& k : fine.strokes) {
        if (k.colour == GROUND) continue;   // the cut either side of the slash
        if (k.y0 < CY + 0.5f - half - 0.05f || k.y1 > CY + 0.5f + half + 0.05f ||
            k.x0 < CX + 0.5f - side - 0.05f || k.x1 > CX + 0.5f + side + 0.05f) {
            std::printf("     stroke %.2f %.2f .. %.2f %.2f\n", k.x0 - CX, k.y0 - CY, k.x1 - CX, k.y1 - CY);
            fail(sign.name, "has a stroke that leaves the box");
        }
    }
    return s;
}

/* Two signs, or two states of one, that must not be one picture. */
void pair(const Sign& on, const Sign& off) {
    PanelPixels a(60, 40, GROUND), b(60, 40, GROUND);
    on.draw(a);
    off.draw(b);
    int apart = 0;
    for (int y = 0; y < 40; ++y) {
        for (int x = 0; x < 60; ++x) apart += a.at(x, y) != b.at(x, y);
    }
    if (apart < 20) fail(off.name, (std::string("looks like: ") + on.name).c_str());
}

}   // namespace

int main(int argc, char** argv) {
    const bool show = argc > 1 && std::strcmp(argv[1], "show") == 0;
    using R = Ui::Renderer;
    const int16_t sdX = CX - Ui::SD_W / 2, sdY = CY - Ui::SIGN_H / 2;
    const Sign home{"home", EvenSides, [](R& t) { Ui::drawHomeIcon(t, SLOT, GROUND); }};
    const Sign lock{"padlock", EvenSides, [](R& t) { Ui::drawLockIcon(t, Ui::signBox(SLOT), INK, GROUND); }};
    // The administrator's, which is not a header's but is drawn as tall as one
    // on a small panel (PlayerBubbles.h).
    const Sign admin{"administrator", EvenSides, [](R& t) { Ui::drawAdminSign(t, Ui::signBox(SLOT), INK, GROUND); }};
    // Beside each player on that screen, and as bare.
    const Sign edit{"edit", 0, [](R& t) { Ui::drawEditSign(t, Ui::signBox(SLOT), INK, GROUND); }};
    const Sign gear{"gear", EvenSides | EvenEnds, [](R& t) { Ui::drawGearIcon(t, Ui::signBox(SLOT), INK, GROUND); }};
    const Sign phone{"phone", EvenSides, [](R& t) { Ui::drawPhoneIcon(t, SLOT, GROUND); }};
    const Sign sound{"speaker", EvenEnds, [](R& t) { Ui::drawSpeakerIcon(t, SLOT, false, GROUND); }};
    const Sign mute{"speaker, off", Struck, [](R& t) { Ui::drawSpeakerIcon(t, SLOT, true, GROUND); }};
    const Sign turns{"rotation", EvenTurn, [](R& t) { Ui::drawRotateIcon(t, SLOT, false, GROUND); }};
    const Sign held{"rotation, locked", Struck, [](R& t) { Ui::drawRotateIcon(t, SLOT, true, GROUND); }};
    const Sign synced{"clock set", 0, [](R& t) { Ui::drawSyncBadge(t, CX, CY, true, GROUND); }};
    const Sign unset{"clock not set", EvenSides, [](R& t) { Ui::drawSyncBadge(t, CX, CY, false, GROUND); }};
    const Sign card{"card in", 0, [=](R& t) { Ui::drawSdSign(t, sdX, sdY, true, GROUND); }};
    const Sign empty{"no card", Struck, [=](R& t) { Ui::drawSdSign(t, sdX, sdY, false, GROUND); }};
    const Sign rune{"bluetooth", OwnWidth | EvenEnds, [](R& t) { Ui::drawBleBadge(t, CX, CY, GROUND); }};
    const Sign down{"wifi, none", OwnWidth | HasUnlit | Struck, [](R& t) { Ui::drawWifiSign(t, CX, CY, false, 0, GROUND); }};
    const Sign battery{"battery", OwnWidth | ThinLine, [](R& t) { Ui::drawBatterySign(t, CX, CY, 12, false, false, INK, GROUND); }};
    const Sign charging{"battery, charging", OwnWidth | ThinLine, [](R& t) { Ui::drawBatterySign(t, CX, CY, 12, false, true, INK, GROUND); }};
    // In the ink, as on a bar where no red tells: the shape has to say it.
    const Sign low{"battery, low", OwnWidth | ThinLine, [](R& t) { Ui::drawBatterySign(t, CX, CY, 12, true, false, INK, GROUND); }};

    for (const Sign* s : {&home, &lock, &admin, &edit, &gear, &phone, &sound, &mute, &turns, &held, &synced, &unset, &card,
                          &empty, &rune, &down, &battery, &charging, &low}) {
        check(*s, show);
    }
    pair(lock, admin);
    pair(admin, edit);
    pair(gear, edit);
    pair(sound, mute);
    pair(turns, held);
    pair(synced, unset);
    pair(card, empty);
    pair(battery, low);
    pair(charging, low);

    const Sign* before = &down;
    Sign wifi[4];
    static const char* const NAMES[] = {"wifi, 1 of 4", "wifi, 2 of 4", "wifi, 3 of 4", "wifi, 4 of 4"};
    for (uint8_t lit = 1; lit <= 4; ++lit) {
        Sign& s = wifi[lit - 1];
        s = {NAMES[lit - 1], OwnWidth | EvenSides | HasUnlit,
             [lit](R& t) { Ui::drawWifiSign(t, CX, CY, true, lit, GROUND); }};
        const Shape shape = check(s, show);
        if (shape.x1 - CX != CX - shape.x0) fail(s.name, "is not even about its own centre");
        PanelPixels a(60, 40, GROUND), b(60, 40, GROUND);
        before->draw(a);
        s.draw(b);
        int apart = 0;
        for (int i = 0; i < 60 * 40; ++i) apart += a.at(i % 60, i / 60) != b.at(i % 60, i / 60);
        if (apart < 9) fail(s.name, "looks like one step less");
        before = &s;
    }

    /* On a larger panel, for the mock-ups; and the profile screen marks the
     * administrator with it. That was the padlock, which that screen draws
     * once, in its heading, to turn the screen off (issue 181). */
    {
        PanelPixels p(60, 40, GROUND);
        Ui::drawAdminSign(p, Rect{CX - 12, CY - 12, 25, 25}, INK, GROUND);
        const Shape s = shapeOf(p);
        if (s.h() != 25 || s.x0 + s.x1 != 2 * CX || uneven(p, s, true, false)) fail("administrator, 25", "is not even, or not 25 rows");
        g_pictures += "administrator, 25 " + std::to_string(s.x0 - CX) + '\n' + picture(p, s) + '\n';
        if (show) std::printf("%s", picture(p, s).c_str());

        PanelPixels pencil(60, 40, GROUND);
        Ui::drawEditSign(pencil, Rect{CX - 12, CY - 12, 25, 25}, INK, GROUND);
        const Shape e = shapeOf(pencil);
        if (e.h() != 25 || e.w() != 25 || e.x0 != CX - 12) fail("edit, 25", "is not 25 by 25");
        g_pictures += "edit, 25 " + std::to_string(e.x0 - CX) + '\n' + picture(pencil, e) + '\n';
        if (show) std::printf("%s", picture(pencil, e).c_str());

        /* A pencil is a point, a body and a rubber: the ground shows inside
         * the point, and again between the body and the rubber. */
        for (const int16_t half : {int16_t{7}, int16_t{8}, int16_t{9}, int16_t{10}, int16_t{11}, int16_t{12}}) {
            PanelPixels q(60, 40, GROUND);
            Ui::drawEditSign(q, Rect{static_cast<int16_t>(CX - half), static_cast<int16_t>(CY - half),
                                     static_cast<int16_t>(2 * half + 1), static_cast<int16_t>(2 * half + 1)}, INK, GROUND);
            int parts = 0;
            bool on = false;
            for (int k = half; k >= -half; --k) {   // from the point to the far corner
                const bool lit = q.at(CX - k, CY + k) != GROUND;
                parts += lit && !on;
                on = lit;
            }
            if (parts != 3) fail("edit", "has not a point, a body and a rubber");
        }

        std::ifstream in("src/games/ProfileDraw.cpp", std::ios::binary);
        const std::string code((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const auto calls = [&](const char* what) {
            int n = 0;
            for (size_t at = code.find(what); at != std::string::npos; at = code.find(what, at + 1)) ++n;
            return n;
        };
        if (calls("Ui::drawEditSign(") != 1) fail("ProfileDraw.cpp", "does not draw the pencil once");
        if (calls("Ui::drawAdminSign(") != 1 || calls("Ui::drawLockIcon(") != 1) {
            fail("ProfileDraw.cpp", "does not draw the administrator's sign once and the padlock once");
        }
    }

    /* The two tiles that are a header's subject drawn large, and even. */
    for (const LauncherIcon icon : {LauncherIcon::WiFi, LauncherIcon::Nearby}) {
        PanelPixels tile(60, 40, GROUND);
        drawLauncherIcon(tile, icon, Rect{0, 0, 60, 40}, GROUND, CX, CY);
        const Shape art = shapeOf(tile);
        if (art.x1 - CX != CX - art.x0 || uneven(tile, art, true, false)) {
            fail(icon == LauncherIcon::WiFi ? "Wi-Fi's tile" : "Nearby's tile", "is not even left and right");
        }
    }

    const char* const file = "tools/header_signs.txt";
    if (argc > 1 && std::strcmp(argv[1], "write") == 0) {
        std::ofstream(file, std::ios::binary) << g_pictures;
        std::printf("wrote %s\n", file);
    } else {
        std::ifstream in(file, std::ios::binary);
        std::string kept((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        kept.erase(std::remove(kept.begin(), kept.end(), '\r'), kept.end());
        if (kept != g_pictures) fail(file, "is not these signs: run this test with `write`");
    }

    std::printf("header signs: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
