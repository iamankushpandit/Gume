// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* HostPlatform for the web build (host/web/CMakeLists.txt): no window, no
 * SDL. The firmware runs on a worker thread and draws into the shim's frame
 * buffer exactly as on the PC build; present() turns it into RGBA that the
 * page copies to a canvas, and the page's pointer and its serial lines come
 * back through the braino_web_* calls below. Under Node the same code runs
 * headless: nothing reads the RGBA, and pictures are saved as BMP files with
 * "@shot", as the PC build saves them.
 *
 * Everything the firmware sees -- the panel size, the UI scale, a contact,
 * the selector -- is worked out here as HostPlatform.cpp works it out, from
 * the same environment variables (BRAINO_PANEL, BRAINO_UI_SCALE,
 * BRAINO_DATA_DIR, BRAINO_SHOTS), so a picture taken here is the picture the
 * PC build takes. */

#include "HostCommands.h"
#include "HostInput.h"
#include "HostMain.h"
#include "HostPlatform.h"
#include "HostTestEnv.h"
#include "BoardConfig.h"

#include <emscripten/emscripten.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

#include <TFT_eSPI.h>

namespace HostPlatform {
namespace {

int FRAME_W = 320;
int FRAME_H = 240;
int density = 2;
int PHYS_W = 640;
int PHYS_H = 480;
int uiScale = 1;
constexpr uint32_t PRESENT_INTERVAL_MS = 16;

TFT_eSPI* panel = nullptr;
std::thread::id mainThread;
bool quit = false;
uint32_t lastPresentMs = 0;
std::atomic<uint32_t> presents{0};
float backlight = 1.0f;
uint32_t shownGen = 0;
bool shownOnce = false;

/* What the page reads: the panel's picture as RGBA, and how many times it
 * has changed. Written only by present(), on the firmware's thread. */
std::vector<uint8_t> rgba;
std::atomic<uint32_t> frameCount{0};

/* The page's pointer and its keys, queued from its thread and taken by
 * service(). `key` is -1 for the pointer, else as braino_web_key() has it. */
struct Pointer {
    bool down;
    int x;
    int y;
    int key;
};
std::mutex pointerLock;
std::deque<Pointer> pointers;

constexpr int MAX_SHOTS = 64;
uint32_t shotTimes[MAX_SHOTS];
int shotCount = 0;
int shotNext = 0;

const auto startedAt = std::chrono::steady_clock::now();

uint32_t now() {
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now() - startedAt)
                                     .count());
}

void rgb565(uint16_t c, uint8_t& r, uint8_t& g, uint8_t& b) {
    r = static_cast<uint8_t>(((c >> 11) & 0x1f) * 255 / 31);
    g = static_cast<uint8_t>(((c >> 5) & 0x3f) * 255 / 63);
    b = static_cast<uint8_t>((c & 0x1f) * 255 / 31);
}

/* The selector's ring, as HostInput cuts it into spans of physical pixels, one
 * colour each: painted over a finished picture, as the SDL build does. */
int ringSpans(HostRing::Span* out, uint32_t t) {
    const HostInput::Overlay o = HostInput::overlay(t);
    return o.selector ? HostInput::selectorSpans(o, density, out, HostInput::MAX_RING_SPANS) : 0;
}
HostRing::Span ring[HostInput::MAX_RING_SPANS];

/* The panel's picture with the ring over it, in the panel's own colours. */
void pictureInto(std::vector<uint16_t>& out, int rings) {
    out.assign(panel->frame(), panel->frame() + static_cast<size_t>(PHYS_W) * PHYS_H);
    for (int i = 0; i < rings; ++i) {
        const HostRing::Span& s = ring[i];
        for (int y = std::max<int>(0, s.y); y < std::min<int>(PHYS_H, s.y + s.h); ++y) {
            for (int x = std::max<int>(0, s.x); x < std::min<int>(PHYS_W, s.x + s.w); ++x) {
                out[static_cast<size_t>(y) * PHYS_W + x] = s.colour;
            }
        }
    }
}
std::vector<uint16_t> picture;

void saveShot(uint32_t t, const char* name = nullptr) {
    if (!panel) return;
    char path[512];
    if (name) {
        std::snprintf(path, sizeof(path), "%s/%s.bmp", dataDir().c_str(), name);
    } else {
        std::snprintf(path, sizeof(path), "%s/shot-%06u.bmp", dataDir().c_str(),
                      static_cast<unsigned>(t));
    }
    FILE* f = std::fopen(path, "wb");
    if (!f) return;
    /* 24-bit BMP, bottom row first, rows padded to four bytes. */
    const int rowBytes = (PHYS_W * 3 + 3) & ~3;
    const uint32_t imageBytes = static_cast<uint32_t>(rowBytes * PHYS_H);
    uint8_t header[54] = {'B', 'M'};
    auto put32 = [&](int at, uint32_t v) {
        for (int i = 0; i < 4; ++i) header[at + i] = static_cast<uint8_t>(v >> (8 * i));
    };
    put32(2, 54 + imageBytes);
    put32(10, 54);
    put32(14, 40);
    put32(18, static_cast<uint32_t>(PHYS_W));
    put32(22, static_cast<uint32_t>(PHYS_H));
    header[26] = 1;
    header[28] = 24;
    put32(34, imageBytes);
    std::fwrite(header, 1, sizeof(header), f);
    pictureInto(picture, ringSpans(ring, t));
    const uint16_t* src = picture.data();
    std::vector<uint8_t> row(static_cast<size_t>(rowBytes), 0);
    for (int y = PHYS_H - 1; y >= 0; --y) {
        for (int x = 0; x < PHYS_W; ++x) {
            uint8_t r, g, b;
            rgb565(src[y * PHYS_W + x], r, g, b);
            row[x * 3] = b;
            row[x * 3 + 1] = g;
            row[x * 3 + 2] = r;
        }
        std::fwrite(row.data(), 1, row.size(), f);
    }
    std::fclose(f);
    TFT_eSPI::FocusBox boxes[TFT_eSPI::MAX_FOCUS];
    std::printf("[host] saved %s, %d controls\n", path,
                panel->focusTargets(boxes, TFT_eSPI::MAX_FOCUS));
}

void parseShots() {
    const char* shots = HostTestEnv::get("BRAINO_SHOTS");
    if (!shots) return;
    const char* p = shots;
    while (*p && shotCount < MAX_SHOTS) {
        char* end = nullptr;
        const unsigned long ms = std::strtoul(p, &end, 10);
        if (end == p) break;
        shotTimes[shotCount++] = static_cast<uint32_t>(ms);
        p = (*end == ',') ? end + 1 : end;
    }
}

void present(uint32_t t) {
    if (!panel) return;
    while (shotNext < shotCount && t >= shotTimes[shotNext]) {
        saveShot(t);
        ++shotNext;
    }
    const int rings = ringSpans(ring, t);
    const uint32_t gen = panel->frameGeneration() ^ (static_cast<uint32_t>(rings) << 28) ^
                         (panel->displayOn() ? 0 : 0x80000000u) ^
                         static_cast<uint32_t>(backlight * 255.0f) << 20;
    lastPresentMs = t;
    if (shownOnce && gen == shownGen && !rings) return;
    shownGen = gen;
    shownOnce = true;
    const float level = panel->displayOn() ? std::min(1.0f, std::max(0.0f, backlight)) : 0.0f;
    pictureInto(picture, rings);
    const uint16_t* src = picture.data();
    for (int y = 0; y < PHYS_H; ++y) {
        for (int x = 0; x < PHYS_W; ++x) {
            uint8_t* d = &rgba[static_cast<size_t>(y * PHYS_W + x) * 4];
            uint8_t r, g, b;
            rgb565(src[y * PHYS_W + x], r, g, b);
            d[0] = static_cast<uint8_t>(r * level);
            d[1] = static_cast<uint8_t>(g * level);
            d[2] = static_cast<uint8_t>(b * level);
            d[3] = 255;
        }
    }
    ++presents;
    frameCount.fetch_add(1);
}

bool makeDir(const std::string& path) {
    for (size_t at = 1; at <= path.size(); ++at) {
        if (at == path.size() || path[at] == '/') {
            const std::string part = path.substr(0, at);
            struct stat st;
            if (::stat(part.c_str(), &st) == 0) continue;   // "C:" on Windows, under Node
            if (::mkdir(part.c_str(), 0755) != 0 && errno != EEXIST) return false;
        }
    }
    return true;
}

/* As HostPlatform.cpp's findPanel(): BRAINO_PANEL=WxH, else 640x480. */
void findPanel() {
    int w = 640, h = 480;
    const char* from = "default";
    if (const char* env = std::getenv("BRAINO_PANEL")) {
        int ew = 0, eh = 0;
        if (std::sscanf(env, "%dx%d", &ew, &eh) == 2 && ew > 0 && eh > 0) {
            w = ew;
            h = eh;
            from = "BRAINO_PANEL";
        }
    }
    if (h > w) std::swap(w, h);
    if (w < GAME_CANVAS_WIDTH) w = GAME_CANVAS_WIDTH;
    if (h < GAME_CANVAS_HEIGHT) h = GAME_CANVAS_HEIGHT;
    int d = std::min(w / GAME_CANVAS_WIDTH, h / GAME_CANVAS_HEIGHT);
    if (const char* env = std::getenv("BRAINO_UI_SCALE")) {
        const int asked = std::atoi(env);
        if (asked >= 1 && asked <= d) d = asked;
    }
    if (d < 1) d = 1;
    density = d;
    FRAME_W = w / d;
    FRAME_H = h / d;
    PHYS_W = FRAME_W * d;
    PHYS_H = FRAME_H * d;
    uiScale = std::max(1, std::min(FRAME_W / GAME_CANVAS_WIDTH, FRAME_H / GAME_CANVAS_HEIGHT));
    HostInput::setFrame(FRAME_W, FRAME_H, uiScale);
    rgba.assign(static_cast<size_t>(PHYS_W * PHYS_H) * 4, 0);
    std::printf("[host] panel %dx%d (%s), ui scale %d: laid out on %dx%d\n", w, h, from, density,
                FRAME_W, FRAME_H);
}

void runHostCommands(uint32_t t) {
    char line[160];
    while (HostCommands::takeDuringFrame(line, sizeof(line))) {
        char name[128] = {0};
        int x = 0, y = 0;
        unsigned hold = 120;
        if (std::sscanf(line, "shot %127[A-Za-z0-9_.-]", name) == 1) {
            saveShot(t, name);
            std::printf("[host] @shot %s\n", name);
        } else if (std::sscanf(line, "tap %d %d %u", &x, &y, &hold) >= 2) {
            HostInput::scriptTap(x, y, hold, t);
            std::printf("[host] @tap %d %d %u\n", x, y, hold);
        } else if (std::strcmp(line, "stops") == 0) {
            TFT_eSPI::FocusBox boxes[TFT_eSPI::MAX_FOCUS];
            const int n = panel ? panel->focusTargets(boxes, TFT_eSPI::MAX_FOCUS) : 0;
            std::printf("[host] @stops %d", n);
            for (int i = 0; i < n; ++i) {
                std::printf(" %d,%d,%d,%d,%c", boxes[i].x0, boxes[i].y0, boxes[i].x1, boxes[i].y1,
                            boxes[i].header ? 'h' : 's');
            }
            std::printf("\n");
        } else if (std::strcmp(line, "quit") == 0) {
            std::printf("[host] @quit\n");
            quit = true;
        } else {
            std::printf("[host] @? %s\n", line);
        }
    }
}

}   // namespace

int panelWidth() { return FRAME_W; }
int panelHeight() { return FRAME_H; }
int panelScale() { return density; }

bool begin(int, char**) {
    mainThread = std::this_thread::get_id();
    HostInput::adoptConsole();
    findPanel();
    parseShots();
    HostInput::parseScript();
    return true;
}

void outputSize(int& w, int& h) {
    w = PHYS_W;
    h = PHYS_H;
}

/* The boot splash: drawn at outputSize(), centred if it is not. */
bool presentImage(const uint8_t* rgb, int w, int h) {
    const int ox = (PHYS_W - w) / 2, oy = (PHYS_H - h) / 2;
    for (int y = 0; y < PHYS_H; ++y) {
        for (int x = 0; x < PHYS_W; ++x) {
            uint8_t* d = &rgba[static_cast<size_t>(y * PHYS_W + x) * 4];
            const int ix = x - ox, iy = y - oy;
            if (ix < 0 || iy < 0 || ix >= w || iy >= h) {
                d[0] = d[1] = d[2] = 0;
            } else {
                const uint8_t* p = rgb + (iy * w + ix) * 3;
                d[0] = p[0], d[1] = p[1], d[2] = p[2];
            }
            d[3] = 255;
        }
    }
    shownOnce = false;
    frameCount.fetch_add(1);
    return !quit;
}

void shutdown() {}

bool service() {
    const uint32_t t = now();
    {
        std::lock_guard<std::mutex> guard(pointerLock);
        while (!pointers.empty()) {
            const Pointer p = pointers.front();
            pointers.pop_front();
            if (p.key >= 0) {
                if (p.down && (HostInput::wakeInstead(t) || HostInput::forTheCard(p.key != 5))) continue;
                if (p.key < 4) HostInput::key(static_cast<HostInput::Dir>(p.key), p.down);
                else if (p.key == 4) HostInput::keyTouch(p.down);
                else HostInput::keyHome(p.down);
                continue;
            }
            const int fx = p.x / density, fy = p.y / density;
            HostInput::mouseMove(fx, fy);
            HostInput::mouseButton(p.down, fx, fy);
        }
    }
    if (HostCommands::enabled()) runHostCommands(t);
    if (HostInput::step(t) && !quit) quit = true;
    if (t - lastPresentMs >= PRESENT_INTERVAL_MS) present(t);
    return !quit;
}

bool quitRequested() { return quit; }

void attachPanel(TFT_eSPI* p) {
    panel = p;
    HostInput::attachPanel(p);
}

Contact contact() { return HostInput::contact(now()); }

bool homeHeld() { return HostInput::homeHeld(now()); }

void setBacklight(float level) { backlight = level; }

uint32_t presentCount() { return presents; }

bool screenAsleep() { return panel && panel->asleep(); }

const std::string& dataDir() {
    static std::string dir;
    if (dir.empty()) {
        const char* env = std::getenv("BRAINO_DATA_DIR");
        dir = env && *env ? env : "/braino";
        if (!makeDir(dir)) std::fprintf(stderr, "[host] cannot create %s\n", dir.c_str());
    }
    return dir;
}

void radioId(uint8_t out[6]) {
    static uint8_t id[6];
    static bool have = false;
    if (!have) {
        const std::string path = dataDir() + "/radio-id";
        unsigned v[6];
        FILE* f = std::fopen(path.c_str(), "r");
        if (f && std::fscanf(f, "%2x%2x%2x%2x%2x%2x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) == 6) {
            for (int i = 0; i < 6; ++i) id[i] = static_cast<uint8_t>(v[i]);
        } else {
            std::random_device rd;
            for (int i = 0; i < 6; ++i) id[i] = static_cast<uint8_t>(rd());
            if (FILE* w = std::fopen(path.c_str(), "w")) {
                std::fprintf(w, "%02x%02x%02x%02x%02x%02x\n", id[0], id[1], id[2], id[3], id[4], id[5]);
                std::fclose(w);
            }
        }
        if (f) std::fclose(f);
        have = true;
    }
    std::memcpy(out, id, 6);
}

/* Nothing to start again into: the page reloads to do that. */
void restart() {
    std::printf("[host] restart asked for: the web build stops instead\n");
    hostExit(0);
}

bool onMainThread() { return std::this_thread::get_id() == mainThread; }

}   // namespace HostPlatform

/* What the page and the Node driver call, from their own thread. */
extern "C" {

EMSCRIPTEN_KEEPALIVE void braino_web_input(const char* text) { hostSerialFeed(text); }

EMSCRIPTEN_KEEPALIVE uint8_t* braino_web_frame() { return HostPlatform::rgba.data(); }

EMSCRIPTEN_KEEPALIVE int braino_web_frame_size(int which) {
    return which == 0 ? HostPlatform::PHYS_W : HostPlatform::PHYS_H;
}

EMSCRIPTEN_KEEPALIVE uint32_t braino_web_frame_count() { return HostPlatform::frameCount.load(); }

/* A press, a drag or a lift at (x, y) in the panel's physical pixels. */
EMSCRIPTEN_KEEPALIVE void braino_web_pointer(int down, int x, int y) {
    std::lock_guard<std::mutex> guard(HostPlatform::pointerLock);
    HostPlatform::pointers.push_back({down != 0, x, y, -1});
}

/* A key of the page's: 0 up, 1 down, 2 left, 3 right, 4 OK, 5 Home. */
EMSCRIPTEN_KEEPALIVE void braino_web_key(int key, int down) {
    if (key < 0 || key > 5) return;
    std::lock_guard<std::mutex> guard(HostPlatform::pointerLock);
    HostPlatform::pointers.push_back({down != 0, 0, 0, key});
}

}   // extern "C"
