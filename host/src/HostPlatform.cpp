// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The window and the input. See HostPlatform.h.
 *
 * What a press MEANS -- the selector, the crosshair, each control's job, the
 * scripted taps -- is HostInput.cpp, which has no SDL in it so that a
 * platform without SDL runs the same selector. This file turns SDL's events
 * into HostInput's calls and draws what HostInput says to draw over the
 * frame. With every control present, which is a PC's gamepad and the
 * RG40XX V, the controls come to what follows.
 *
 * B (Escape, Backspace) is the BOOT key, which the runtime treats as Home.
 * L1 (PageUp) and R1 (PageDown) press the screen's own Prev and Next buttons
 * -- the launcher's pages, and every other pager drawn the same way, and so
 * does pushing the cursor against the left or right side.
 * Pushing the cursor against the end of a scrolling list scrolls it. M (the M
 * key) is the next tab, or Settings where there are none; R2 (L) is Lock and
 * L2 (K) is mute, by the header's own buttons. While the screen is asleep
 * any button only wakes it.
 * Holding Select + Start for three seconds quits -- long enough that
 * a young player mashing buttons does not leave Braino by accident, which
 * matters on a handheld where Braino is the only thing meant to be running.
 * F10 or closing the window quits at once.
 *
 * The cursor is drawn over the window, never into the panel frame. The
 * firmware repaints only what it knows changed, so anything drawn into its
 * frame from outside would be smeared across the screen by the next partial
 * repaint. Kept out of the frame, the cursor costs the firmware nothing. */

#include "HostControls.h"
#include "HostDrm.h"
#include "HostInput.h"
#include "HostPlatform.h"
#include "HostScreenPower.h"
#include "BoardConfig.h"

#include <SDL.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <thread>
#include <vector>

#include <TFT_eSPI.h>

namespace HostPlatform {
namespace {

/* The panel, found by begin() (findPanel()) and fixed from then on, in two
 * sizes. PHYS_W x PHYS_H is what is drawn: real pixels, the panel's own
 * resolution, the size of the shim's pixel buffer. FRAME_W x FRAME_H is what
 * the firmware lays out on, in the landscape frame: the physical size divided
 * by `density`, the UI scale -- 2 on a 640x480 panel, so the screens are
 * laid out as on the 2.8-inch board and every logical pixel is drawn as a
 * 2x2 block, with text rasterised smooth at that size. Everything the
 * firmware sees -- the cursor, taps, the selector, a contact -- is in FRAME
 * (logical) coordinates; only drawing multiplies by density. */
int FRAME_W = 320;
int FRAME_H = 240;
int density = 2;
int PHYS_W = 640;
int PHYS_H = 480;
/* How many 320x240 canvases the LOGICAL frame holds (HostInput's uiScale). */
int uiScale = 1;
constexpr uint32_t PRESENT_INTERVAL_MS = 16;

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;
SDL_Texture* texture = nullptr;
TFT_eSPI* panel = nullptr;
std::thread::id mainThread;
char** savedArgv = nullptr;
bool quit = false;
uint32_t lastPresentMs = 0;
std::atomic<uint32_t> presents{0};
float backlight = 1.0f;

/* BRAINO_SHOTS="ms,ms,..." saves the panel frame as <data dir>/shot-<ms>.bmp
 * at those times since start, and F12 saves one on demand. BRAINO_TAPS, which
 * presses the panel and the keys, is HostInput's. */
constexpr int MAX_SHOTS = 64;
uint32_t shotTimes[MAX_SHOTS];
int shotCount = 0;
int shotNext = 0;
bool shotRequested = false;

uint32_t unmappedSeen = 0;
bool presentedAsleep = false;


/* Everything the window shows, reduced to what can change it. A frame that
 * would look like the last one is not sent: each is a texture upload and a
 * page flip, which at 60 a second over a launcher nobody touches was the
 * handheld's biggest cost while awake. */
struct Shown {
    uint32_t frameGen = 0;
    uint8_t lamp = 0;
    bool displayOn = false;
    HostInput::Overlay overlay;

    bool operator==(const Shown& o) const {
        const HostInput::Overlay& a = overlay;
        const HostInput::Overlay& b = o.overlay;
        return frameGen == o.frameGen && lamp == o.lamp && displayOn == o.displayOn &&
               a.pressing == b.pressing && a.selector == b.selector && a.box.same(b.box) &&
               a.cursor == b.cursor && a.cursorX == b.cursorX && a.cursorY == b.cursorY;
    }
};
Shown lastShown;
bool shownOnce = false;

SDL_Rect sdl(const HostInput::Rect& r) { return SDL_Rect{r.x, r.y, r.w, r.h}; }

void openController(int index) {
    if (!SDL_IsGameController(index)) return;
    SDL_GameController* pad = SDL_GameControllerOpen(index);
    if (pad) std::printf("[host] gamepad: %s\n", SDL_GameControllerName(pad));
}

void onButton(uint8_t button, bool down) {
    using namespace HostControls;
    const uint32_t now = SDL_GetTicks();
    Control control = ControlCount;
    switch (button) {
        case SDL_CONTROLLER_BUTTON_A: control = A; break;
        case SDL_CONTROLLER_BUTTON_B: control = B; break;
        case SDL_CONTROLLER_BUTTON_X: control = X; break;
        case SDL_CONTROLLER_BUTTON_Y: control = Y; break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: control = L1; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: control = R1; break;
        case SDL_CONTROLLER_BUTTON_BACK: control = Select; break;
        case SDL_CONTROLLER_BUTTON_START: control = Start; break;
        case SDL_CONTROLLER_BUTTON_GUIDE: control = Menu; break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: control = L3; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: control = R3; break;
        /* The d-pad is one control with four ways to push it. */
        case SDL_CONTROLLER_BUTTON_DPAD_UP: HostInput::dpad(HostInput::Dir::Up, down, now); return;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: HostInput::dpad(HostInput::Dir::Down, down, now); return;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: HostInput::dpad(HostInput::Dir::Left, down, now); return;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: HostInput::dpad(HostInput::Dir::Right, down, now); return;
        default:
            /* Said once per button, so a handheld whose buttons SDL names
             * differently can be mapped from its log. */
            if (down && HostInput::wakeInstead(now)) return;
            if (down && button < 32 && !(unmappedSeen & (1u << button))) {
                unmappedSeen |= 1u << button;
                std::printf("[host] button %u is not mapped\n", static_cast<unsigned>(button));
            }
            return;
    }
    HostInput::control(control, down, now);
}

void onKey(SDL_Keycode key, bool down) {
    const uint32_t now = SDL_GetTicks();
    if (down && key != SDLK_F10 && key != SDLK_F12 && HostInput::wakeInstead(now)) return;
    switch (key) {
        case SDLK_RETURN:
        case SDLK_SPACE:
        case SDLK_z: HostInput::keyTouch(down); break;
        case SDLK_ESCAPE:
        case SDLK_BACKSPACE:
        case SDLK_x: HostInput::keyHome(down); break;
        case SDLK_UP: HostInput::key(HostInput::Dir::Up, down); break;
        case SDLK_DOWN: HostInput::key(HostInput::Dir::Down, down); break;
        case SDLK_LEFT: HostInput::key(HostInput::Dir::Left, down); break;
        case SDLK_RIGHT: HostInput::key(HostInput::Dir::Right, down); break;
        case SDLK_PAGEUP: if (down) HostInput::pressPager(false, now); return;
        case SDLK_PAGEDOWN: if (down) HostInput::pressPager(true, now); return;
        case SDLK_m: if (down) HostInput::pressMenu(now); return;
        case SDLK_l: if (down) HostInput::pressIcon(TFT_eSPI::Icon::Lock, now); return;
        case SDLK_k: if (down) HostInput::pressIcon(TFT_eSPI::Icon::Mute, now); return;
        case SDLK_F10: if (down) quit = true; return;
        case SDLK_F12: if (down) shotRequested = true; return;
        default: return;
    }
    HostInput::showCursor(now);
}

void pumpEvents() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_QUIT:
                std::printf("[host] window closed\n");
                quit = true;
                break;
            /* A window uncovered or resized has lost its picture, changed or not. */
            case SDL_WINDOWEVENT: shownOnce = false; break;
            case SDL_KEYDOWN:
                if (!e.key.repeat) onKey(e.key.keysym.sym, true);
                break;
            case SDL_KEYUP: onKey(e.key.keysym.sym, false); break;
            /* With a logical size set, SDL has already mapped mouse
             * coordinates into the panel's pixels, letterbox and all; one
             * UI-scale division puts them in the frame the firmware sees. */
            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button == SDL_BUTTON_LEFT) {
                    HostInput::mouseButton(true, e.button.x / density, e.button.y / density);
                }
                break;
            case SDL_MOUSEBUTTONUP:
                if (e.button.button == SDL_BUTTON_LEFT) HostInput::mouseButton(false, 0, 0);
                break;
            case SDL_MOUSEMOTION:
                HostInput::mouseMove(e.motion.x / density, e.motion.y / density);
                break;
            case SDL_CONTROLLERDEVICEADDED: openController(e.cdevice.which); break;
            case SDL_CONTROLLERBUTTONDOWN: onButton(e.cbutton.button, true); break;
            case SDL_CONTROLLERBUTTONUP: onButton(e.cbutton.button, false); break;
            case SDL_CONTROLLERAXISMOTION:
                if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ||
                    e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
                    HostInput::trigger(e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT,
                                       e.caxis.value, SDL_GetTicks());
                    break;
                }
                HostInput::stickAxis(e.caxis.axis, e.caxis.value, SDL_GetTicks());
                break;
            default: break;
        }
    }
}

void drawCursor(const HostInput::Overlay& o) {
    /* A plain crosshair in a contrasting pair, so it reads on every theme:
     * arms of six canvas pixels, a canvas pixel thick, whatever the panel --
     * drawn in real pixels, so everything is multiplied by the UI scale. */
    const int k = uiScale * density, arm = 6 * k;
    const int x = o.cursorX * density;
    const int y = o.cursorY * density;
    const SDL_Rect shadow[2] = {{x - arm, y + k, 2 * arm + k, k}, {x + k, y - arm, k, 2 * arm + k}};
    const SDL_Rect light[2] = {{x - arm, y, 2 * arm + k, k}, {x, y - arm, k, 2 * arm + k}};
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderFillRects(renderer, shadow, 2);
    if (o.pressing) {
        SDL_SetRenderDrawColor(renderer, 255, 210, 0, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    }
    SDL_RenderFillRects(renderer, light, 2);
}

/* A rectangle in the frame the firmware sees, in real pixels. */
SDL_Rect toPhys(const HostInput::Rect& r) {
    return SDL_Rect{r.x * density, r.y * density, r.w * density, r.h * density};
}

void renderOutline(const HostInput::Rect& r) {
    HostInput::Rect edges[4];
    const int n = HostInput::outlineInField(r, edges);
    SDL_Rect phys[4];
    for (int i = 0; i < n; ++i) phys[i] = toPhys(edges[i]);
    if (n > 0) SDL_RenderFillRects(renderer, phys, n);
}

/* A ring two pixels thick, just outside the control and in a contrasting pair,
 * so it reads on every theme and over every fill. It turns the colour the
 * crosshair turns while A is held. */
void drawSelector(const HostInput::Overlay& o) {
    const HostInput::Rect outer = HostInput::selectorRect();
    const HostInput::Rect middle{outer.x + 1, outer.y + 1, outer.w - 2, outer.h - 2};
    const HostInput::Rect inner{outer.x + 2, outer.y + 2, outer.w - 4, outer.h - 4};
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    renderOutline(inner);
    if (o.pressing) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 255, 210, 0, 255);
    }
    renderOutline(outer);
    renderOutline(middle);
}

void saveShot(uint32_t now) {
    if (!panel) return;
    SDL_Surface* frame = SDL_CreateRGBSurfaceWithFormatFrom(
        const_cast<uint16_t*>(panel->frame()), PHYS_W, PHYS_H, 16, PHYS_W * 2,
        SDL_PIXELFORMAT_RGB565);
    if (!frame) return;
    /* A copy, so that the selector can be in the picture and stay out of the
     * panel's frame. */
    SDL_Surface* s = SDL_ConvertSurface(frame, frame->format, 0);
    SDL_FreeSurface(frame);
    if (!s) return;
    if (HostInput::overlay(now).selector) {
        const Uint32 ring = SDL_MapRGB(s->format, 255, 210, 0);
        const HostInput::Rect r = HostInput::selectorRect();
        const int x = r.x, y = r.y, w = r.w, h = r.h;
        const HostInput::Rect edges[4] = {{x, y, w, 2}, {x, y + h - 2, w, 2}, {x, y, 2, h}, {x + w - 2, y, 2, h}};
        HostInput::Rect shown[4];
        const int n = HostInput::inSelectorField(edges, 4, shown);
        SDL_Rect phys[4];
        for (int i = 0; i < n; ++i) phys[i] = toPhys(shown[i]);
        if (n > 0) SDL_FillRects(s, phys, n, ring);
    }
    char path[512];
    std::snprintf(path, sizeof(path), "%s/shot-%06u.bmp", dataDir().c_str(),
                  static_cast<unsigned>(now));
    if (SDL_SaveBMP(s, path) == 0) {
        TFT_eSPI::FocusBox boxes[TFT_eSPI::MAX_FOCUS];
        std::printf("[host] saved %s, %d controls\n", path,
                    panel->focusTargets(boxes, TFT_eSPI::MAX_FOCUS));
    }
    SDL_FreeSurface(s);
}

void parseShots() {
    const char* shots = std::getenv("BRAINO_SHOTS");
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

#if GUME_HOST_DRM
/* The same picture without SDL video: the frame is converted, dimmed by the
 * emulated backlight and scaled by a whole number into a DRM buffer, centred,
 * and the cursor and selector are drawn over it in canvas pixels exactly as
 * the SDL renderer draws them at its logical size. */
int drmScale = 1, drmOffX = 0, drmOffY = 0;
int drmBordersDirty = 0;   // buffers holding a full-screen picture outside the canvas
uint8_t lutMod = 0;
bool lutValid = false;
uint32_t lutR[32], lutG[64], lutB[32];

/* The largest whole-number scale that fits the current output, centred. */
void drmLayout() {
    drmScale = HostDrm::width() / PHYS_W;
    if (HostDrm::height() / PHYS_H < drmScale) drmScale = HostDrm::height() / PHYS_H;
    if (drmScale < 1) drmScale = 1;
    drmOffX = (HostDrm::width() - PHYS_W * drmScale) / 2;
    drmOffY = (HostDrm::height() - PHYS_H * drmScale) / 2;
}

void drmBuildLut(uint8_t mod) {
    for (int v = 0; v < 32; ++v) {
        const uint32_t c = static_cast<uint32_t>(((v << 3) | (v >> 2)) * mod / 255);
        lutR[v] = c << 16;
        lutB[v] = c;
    }
    for (int v = 0; v < 64; ++v) {
        const uint32_t c = static_cast<uint32_t>(((v << 2) | (v >> 4)) * mod / 255);
        lutG[v] = c << 8;
    }
    lutMod = mod;
    lutValid = true;
}

/* A rectangle in the firmware's (logical) frame, clipped to it, drawn at the
 * UI scale times the output's whole scale. */
void drmFill(uint32_t* buf, int stride, int x, int y, int w, int h, uint32_t color) {
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > FRAME_W ? FRAME_W : x + w, y1 = y + h > FRAME_H ? FRAME_H : y + h;
    if (x0 >= x1 || y0 >= y1) return;
    const int k = drmScale * density;
    for (int sy = drmOffY + y0 * k; sy < drmOffY + y1 * k; ++sy) {
        uint32_t* row = buf + sy * stride;
        for (int sx = drmOffX + x0 * k; sx < drmOffX + x1 * k; ++sx) row[sx] = color;
    }
}

/* The selector's outlines, and nothing else: each edge is cut to the field
 * the selector may be drawn in. */
void drmOutline(uint32_t* buf, int stride, const HostInput::Rect& r, uint32_t color) {
    HostInput::Rect edges[4];
    const int n = HostInput::outlineInField(r, edges);
    for (int i = 0; i < n; ++i) {
        drmFill(buf, stride, edges[i].x, edges[i].y, edges[i].w, edges[i].h, color);
    }
}

constexpr uint32_t DRM_BLACK = 0x000000, DRM_WHITE = 0xffffff, DRM_YELLOW = 0xffd200;

void drmCursor(uint32_t* buf, int stride, const HostInput::Overlay& o) {
    const int x = o.cursorX;
    const int y = o.cursorY;
    const int k = uiScale, arm = 6 * k;
    drmFill(buf, stride, x - arm, y + k, 2 * arm + k, k, DRM_BLACK);
    drmFill(buf, stride, x + k, y - arm, k, 2 * arm + k, DRM_BLACK);
    const uint32_t c = o.pressing ? DRM_YELLOW : DRM_WHITE;
    drmFill(buf, stride, x - arm, y, 2 * arm + k, k, c);
    drmFill(buf, stride, x, y - arm, k, 2 * arm + k, c);
}

void drmSelector(uint32_t* buf, int stride, const HostInput::Overlay& o) {
    const HostInput::Rect outer = HostInput::selectorRect();
    const HostInput::Rect middle{outer.x + 1, outer.y + 1, outer.w - 2, outer.h - 2};
    const HostInput::Rect inner{outer.x + 2, outer.y + 2, outer.w - 4, outer.h - 4};
    drmOutline(buf, stride, inner, DRM_BLACK);
    const uint32_t c = o.pressing ? DRM_WHITE : DRM_YELLOW;
    drmOutline(buf, stride, outer, c);
    drmOutline(buf, stride, middle, c);
}

void drmPresent(const HostInput::Overlay& o) {
    int stride = 0;
    uint32_t* buf = HostDrm::backBuffer(stride);
    if (!buf) return;
    const int screenW = HostDrm::width(), screenH = HostDrm::height();
    /* The frame is the size of the panel found at start-up. An output that
     * came along later and is smaller than it (a television in a mode below
     * the panel's) cannot hold it, so it stays dark rather than be written
     * past its edge. */
    if (screenW < PHYS_W || screenH < PHYS_H) return;
    if (drmBordersDirty > 0) {
        for (int y = 0; y < screenH; ++y) {
            const bool inRows = y >= drmOffY && y < drmOffY + PHYS_H * drmScale;
            uint32_t* row = buf + y * stride;
            if (!inRows) {
                std::memset(row, 0, screenW * sizeof(uint32_t));
            } else {
                std::memset(row, 0, drmOffX * sizeof(uint32_t));
                const int right = drmOffX + PHYS_W * drmScale;
                std::memset(row + right, 0, (screenW - right) * sizeof(uint32_t));
            }
        }
        --drmBordersDirty;
    }
    float level = panel->displayOn() ? backlight : 0.0f;
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    const uint8_t mod = static_cast<uint8_t>(level * 255.0f + 0.5f);
    if (!lutValid || mod != lutMod) drmBuildLut(mod);

    const uint16_t* src = panel->frame();
    static std::vector<uint32_t> lineBuf;
    lineBuf.resize(PHYS_W);
    uint32_t* line = lineBuf.data();
    for (int y = 0; y < PHYS_H; ++y) {
        const uint16_t* s = src + y * PHYS_W;
        for (int x = 0; x < PHYS_W; ++x) {
            const uint16_t p = s[x];
            line[x] = lutR[p >> 11] | lutG[(p >> 5) & 63] | lutB[p & 31];
        }
        for (int k = 0; k < drmScale; ++k) {
            uint32_t* d = buf + (drmOffY + y * drmScale + k) * stride + drmOffX;
            if (drmScale == 2) {
                for (int x = 0; x < PHYS_W; ++x) d[2 * x] = d[2 * x + 1] = line[x];
            } else {
                for (int x = 0; x < PHYS_W; ++x) {
                    for (int j = 0; j < drmScale; ++j) d[x * drmScale + j] = line[x];
                }
            }
        }
    }
    if (o.selector) {
        drmSelector(buf, stride, o);
    } else if (o.cursor) {
        drmCursor(buf, stride, o);
    }
    HostDrm::flip();
}
#endif

void present(uint32_t now) {
    if (!panel) return;
#if GUME_HOST_DRM
    /* A TV plugged in or unplugged: the picture has moved to new, black
     * buffers of another size, so lay it out again and draw it whole. */
    if (HostDrm::outputChanged()) {
        drmLayout();
        drmBordersDirty = 0;
        shownOnce = false;
        presentedAsleep = false;
    }
    /* The panel's lamp is lit only while the panel has the picture. */
    HostScreenPower::setPanelShown(HostDrm::panelShown());
#endif
    if (shotRequested) {
        shotRequested = false;
        saveShot(now);
    }
    while (shotNext < shotCount && now >= shotTimes[shotNext]) {
        saveShot(now);
        ++shotNext;
    }
    /* Asleep: one black frame, then nothing until it wakes. The lamp is off
     * (HostScreenPower), and drawing black sixty times a second would only
     * spend the battery the lamp just saved. */
    const bool asleep = panel->asleep();
    if (asleep && presentedAsleep) {
        lastPresentMs = now;
        return;
    }
    float level = backlight;
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    Shown shown;
    shown.frameGen = panel->frameGeneration();
    shown.lamp = static_cast<uint8_t>(level * 255.0f + 0.5f);
    shown.displayOn = panel->displayOn();
    shown.overlay = HostInput::overlay(now);
    if (shownOnce && asleep == presentedAsleep && shown == lastShown) return;
    lastShown = shown;
    shownOnce = true;

    presentedAsleep = asleep;
#if GUME_HOST_DRM
    drmPresent(shown.overlay);
    lastPresentMs = now;
    ++presents;
    return;
#endif
    SDL_UpdateTexture(texture, nullptr, panel->frame(), PHYS_W * sizeof(uint16_t));
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (panel->displayOn()) {
        SDL_SetTextureColorMod(texture, shown.lamp, shown.lamp, shown.lamp);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
    }
    if (shown.overlay.selector) {
        drawSelector(shown.overlay);
    } else if (shown.overlay.cursor) {
        drawCursor(shown.overlay);
    }
    SDL_RenderPresent(renderer);
    lastPresentMs = now;
    ++presents;
}

bool makeDir(const std::string& path) {
    for (size_t at = 1; at <= path.size(); ++at) {
        if (at == path.size() || path[at] == '/') {
            const std::string part = path.substr(0, at);
            if (::mkdir(part.c_str(), 0755) != 0 && errno != EEXIST) return false;
        }
    }
    return true;
}

/* The panel's size, from the first of: BRAINO_PANEL=WxH; the display mode,
 * on a handheld (DRM) or a fullscreen desktop; otherwise 640x480, the
 * RG40XX V's, so a PC window shows what the handheld will. Clamped up to the
 * game canvas, which is the smallest panel src/ accepts. A display reported
 * the other way up is taken as landscape: the frame is landscape at rotation
 * 1 (host/boards/host.h). */
void findPanel(int foundW, int foundH, const char* from) {
    int w = foundW, h = foundH;
    if (const char* env = std::getenv("BRAINO_PANEL")) {
        int ew = 0, eh = 0;
        if (std::sscanf(env, "%dx%d", &ew, &eh) == 2 && ew > 0 && eh > 0) {
            w = ew;
            h = eh;
            from = "BRAINO_PANEL";
        } else {
            std::fprintf(stderr, "[host] BRAINO_PANEL=%s is not WxH; ignored\n", env);
        }
    }
    if (h > w) std::swap(w, h);
    if (w < GAME_CANVAS_WIDTH) w = GAME_CANVAS_WIDTH;
    if (h < GAME_CANVAS_HEIGHT) h = GAME_CANVAS_HEIGHT;
    /* The UI scale: the largest whole number that still leaves the firmware
     * the game canvas to lay out on -- 2 on 640x480, 3 on 1280x720 -- so
     * text and controls are the size they are on the 2.8-inch board, in
     * proportion to the panel, and drawn with the panel's own pixels.
     * BRAINO_UI_SCALE=n asks for another, down to 1: the firmware then lays
     * out on the panel's full resolution, as the 4-inch board does. */
    int d = std::min(w / GAME_CANVAS_WIDTH, h / GAME_CANVAS_HEIGHT);
    if (const char* env = std::getenv("BRAINO_UI_SCALE")) {
        const int asked = std::atoi(env);
        if (asked >= 1 && asked <= d) {
            d = asked;
        } else {
            std::fprintf(stderr, "[host] BRAINO_UI_SCALE=%s: must be 1..%d here; ignored\n", env, d);
        }
    }
    if (d < 1) d = 1;
    density = d;
    FRAME_W = w / d;
    FRAME_H = h / d;
    PHYS_W = FRAME_W * d;
    PHYS_H = FRAME_H * d;
    uiScale = std::min(FRAME_W / GAME_CANVAS_WIDTH, FRAME_H / GAME_CANVAS_HEIGHT);
    if (uiScale < 1) uiScale = 1;
    HostInput::setFrame(FRAME_W, FRAME_H, uiScale);
    std::printf("[host] panel %dx%d (%s), ui scale %d: laid out on %dx%d\n", w, h, from,
                density, FRAME_W, FRAME_H);
}

}   // namespace

int panelWidth() { return FRAME_W; }
int panelHeight() { return FRAME_H; }
int panelScale() { return density; }

bool begin(int argc, char** argv) {
    (void)argc;
    savedArgv = argv;
    mainThread = std::this_thread::get_id();
    HostInput::adoptConsole();

#if GUME_HOST_DRM
    /* No window system: SDL brings the gamepad, the events and the sound, and
     * the panel is the kernel's (HostDrm). */
    if (SDL_Init(SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    if (!HostDrm::begin()) return false;
    /* The built-in panel's mode, even with a television already showing:
     * the layout is fixed for the run, and the panel is where it returns. */
    findPanel(HostDrm::panelWidth(), HostDrm::panelHeight(), "display mode");
    drmLayout();
    for (int i = 0; i < SDL_NumJoysticks(); ++i) openController(i);
    parseShots();
    HostInput::parseScript();
    return true;
#endif

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "[host] SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    /* A handheld runs without a desktop and wants the whole panel; a PC wants
     * a window. BRAINO_FULLSCREEN=1 forces the first. */
    const char* fs = std::getenv("BRAINO_FULLSCREEN");
    const bool fullscreen = fs && fs[0] == '1';
    SDL_DisplayMode mode;
    if (fullscreen && SDL_GetDesktopDisplayMode(0, &mode) == 0) {
        findPanel(mode.w, mode.h, "desktop");
    } else {
        findPanel(640, 480, "default");
    }
    const uint32_t flags = fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_RESIZABLE;
    /* A canvas-sized panel would be a postage stamp on a desktop, so its
     * window opens at twice the size; any other opens at the panel's own. */
    const int windowScale = PHYS_W <= GAME_CANVAS_WIDTH ? 2 : 1;
    window = SDL_CreateWindow("Braino!", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              PHYS_W * windowScale, PHYS_H * windowScale, flags);
    if (!window) {
        std::fprintf(stderr, "[host] window: %s\n", SDL_GetError());
        return false;
    }
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        std::fprintf(stderr, "[host] renderer: %s\n", SDL_GetError());
        return false;
    }
    /* Whole multiples only: the firmware draws 1px lines and 5x7 glyphs, and
     * a fractional scale smears them. The window letterboxes instead. */
    SDL_RenderSetLogicalSize(renderer, PHYS_W, PHYS_H);
    SDL_RenderSetIntegerScale(renderer, SDL_TRUE);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING,
                                PHYS_W, PHYS_H);
    if (!texture) {
        std::fprintf(stderr, "[host] texture: %s\n", SDL_GetError());
        return false;
    }
    if (fullscreen) SDL_ShowCursor(SDL_DISABLE);

    for (int i = 0; i < SDL_NumJoysticks(); ++i) openController(i);
    parseShots();
    HostInput::parseScript();
    return true;
}

void outputSize(int& w, int& h) {
    w = PHYS_W;
    h = PHYS_H;
#if GUME_HOST_DRM
    w = HostDrm::width();
    h = HostDrm::height();
    return;
#endif
    if (renderer) SDL_GetRendererOutputSize(renderer, &w, &h);
}

bool presentImage(const uint8_t* rgb, int w, int h) {
    static SDL_Texture* image = nullptr;
    static int imageW = 0, imageH = 0;
    pumpEvents();
#if GUME_HOST_DRM
    /* Drawn at the panel's own size (outputSize()), centred if it is not. */
    (void)image;
    (void)imageW;
    (void)imageH;
    int stride = 0;
    uint32_t* buf = HostDrm::backBuffer(stride);
    if (!buf) return !quit;
    const int sw = HostDrm::width(), sh = HostDrm::height();
    const int ox = (sw - w) / 2, oy = (sh - h) / 2;
    for (int y = 0; y < sh; ++y) {
        uint32_t* row = buf + y * stride;
        const int iy = y - oy;
        for (int x = 0; x < sw; ++x) {
            const int ix = x - ox;
            if (iy < 0 || iy >= h || ix < 0 || ix >= w) {
                row[x] = 0;
                continue;
            }
            const uint8_t* p = rgb + (iy * w + ix) * 3;
            row[x] = (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2];
        }
    }
    HostDrm::flip();
    drmBordersDirty = 2;   // both buffers hold this picture around the canvas now
    shownOnce = false;     // the firmware's frame is no longer what is on screen
    return !quit;
#endif
    if (!renderer) return !quit;
    if (!image || imageW != w || imageH != h) {
        if (image) SDL_DestroyTexture(image);
        image = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, w, h);
        imageW = w;
        imageH = h;
        if (!image) return !quit;
    }
    SDL_UpdateTexture(image, nullptr, rgb, w * 3);
    /* Step out of the panel's logical size for this one picture, and back. */
    SDL_RenderSetLogicalSize(renderer, 0, 0);
    SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
    SDL_RenderSetViewport(renderer, nullptr);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, image, nullptr, nullptr);
    SDL_RenderPresent(renderer);
    SDL_RenderSetLogicalSize(renderer, PHYS_W, PHYS_H);
    SDL_RenderSetIntegerScale(renderer, SDL_TRUE);
    shownOnce = false;   // the firmware's frame is no longer what is on screen
    return !quit;
}

void shutdown() {
#if GUME_HOST_DRM
    HostDrm::shutdown();
#endif
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    texture = nullptr;
    renderer = nullptr;
    window = nullptr;
    SDL_Quit();
}

bool service() {
    pumpEvents();
    const uint32_t now = SDL_GetTicks();
    if (HostInput::step(now) && !quit) {
        std::printf("[host] restart buttons held: leaving Braino\n");
        quit = true;
    }
    if (now - lastPresentMs >= PRESENT_INTERVAL_MS) present(now);
    return !quit;
}

bool quitRequested() { return quit; }

void attachPanel(TFT_eSPI* p) {
    panel = p;
    HostInput::attachPanel(p);
}

Contact contact() { return HostInput::contact(SDL_GetTicks()); }

bool homeHeld() { return HostInput::homeHeld(SDL_GetTicks()); }

void setBacklight(float level) { backlight = level; }

uint32_t presentCount() { return presents; }

bool screenAsleep() { return panel && panel->asleep(); }

const std::string& dataDir() {
    static std::string dir;
    if (dir.empty()) {
        if (const char* env = std::getenv("BRAINO_DATA_DIR")) {
            dir = env;
        } else if (const char* xdg = std::getenv("XDG_DATA_HOME")) {
            dir = std::string(xdg) + "/braino";
        } else if (const char* home = std::getenv("HOME")) {
            dir = std::string(home) + "/.local/share/braino";
        } else {
            dir = "./braino-data";
        }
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
                std::fflush(w);
                ::fsync(::fileno(w));
                std::fclose(w);
            }
        }
        if (f) std::fclose(f);
        have = true;
    }
    std::memcpy(out, id, 6);
}

void restart() {
    std::fflush(stdout);
    shutdown();
    ::execv("/proc/self/exe", savedArgv);
    std::_Exit(0);
}

bool onMainThread() { return std::this_thread::get_id() == mainThread; }

}   // namespace HostPlatform
