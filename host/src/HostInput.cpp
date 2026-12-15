// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What a press means. See HostInput.h.
 *
 * Input is a pointer, because the firmware is a touch console and every
 * screen takes one TouchPoint. Two things can drive it:
 *
 *   - a mouse: the left button is a finger on the glass, where the mouse is;
 *   - a gamepad or the keyboard: the left stick moves a crosshair, the d-pad or
 *     the arrow keys move a selector from control to control, and A (Enter,
 *     Space) holds a finger down under whichever of the two is showing.
 *
 * Which gamepad control does which job is not written here. HostConsole
 * finds out which console this is, and HostControls gives each control it
 * has one job, in the order the jobs are missed; a control left over does
 * nothing. With every control present, which is a PC's gamepad and the
 * RG40XX V, that comes to what HostPlatform.cpp's header says. */

#include "HostInput.h"

#include "HostConsole.h"
#include "HostLed.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace HostInput {
namespace {

/* The d-pad: one control per press, then repeating once it has been held long
 * enough that the hold cannot have been a slow press. */
constexpr uint32_t FOCUS_REPEAT_AFTER_MS = 350;
constexpr uint32_t FOCUS_REPEAT_MS = 130;
/* A screen change clears the panel before it draws the next screen, so an empty
 * list means nothing until it has stayed empty for longer than a repaint. */
constexpr uint32_t FOCUS_LOST_MS = 500;
constexpr uint32_t QUIT_HOLD_MS = 3000;
constexpr int STICK_DEADZONE = 8000;
/* The stick at full push, in canvas pixels per second. */
constexpr float CURSOR_FAST = 300.0f;
/* How long the cursor stays drawn after the pad or keyboard last moved it,
 * so a mouse user never sees it. */
constexpr uint32_t CURSOR_SHOW_MS = 4000;

TFT_eSPI* panel = nullptr;
int FRAME_W = 320;
int FRAME_H = 240;
/* How many 320x240 canvases the LOGICAL frame holds, as a whole number: the
 * cursor, its speed and a list's scrolling are stated per canvas pixel and
 * multiplied by this, so they feel the same whatever the UI scale. */
int uiScale = 1;
uint32_t lastStepMs = 0;

bool mouseDown = false;
int mouseX = 0, mouseY = 0;

/* BRAINO_TAPS="ms:x,y,hold;..." ("ms:next", "ms:prev" for the page keys)
 * presses the panel at frame coordinates (x, y) at that time for `hold` ms
 * (default 120): a screen can be walked to and photographed with no one at
 * the window. */
struct ScriptedTap {
    uint32_t atMs;
    int16_t x;
    int16_t y;
    uint32_t holdMs;
};
constexpr int MAX_SCRIPT = 64;
ScriptedTap taps[MAX_SCRIPT];
int tapCount = 0;

/* The page keys -- X and Y on a pad, PageUp and PageDown on a keyboard --
 * press the screen's own Prev or Next button for PAGE_TAP_MS, exactly as a
 * finger would. The panel shim knows where those buttons are because it drew
 * their labels (TFT_eSPI::pagerTarget()); on a screen with no pager the keys
 * do nothing, rather than pressing whatever happens to sit in that corner. */
constexpr uint32_t PAGE_TAP_MS = 100;
constexpr uint32_t PAGE_TAP_GAP_MS = 60;   // lifted between taps, or the second is not a press
ScriptedTap pageTap{0, 0, 0, 0};

/* BRAINO_TAPS can press keys too: "ms:prev" and "ms:next" are the page keys,
 * "ms:up", "ms:down", "ms:left" and "ms:right" hold the d-pad (for 1000 ms,
 * or ",hold"), "ms:a" holds A (for 120 ms unless given), and "ms:menu",
 * "ms:mute" and "ms:lock" are M, L2 and R2. */
enum class Key : uint8_t { Prev, Next, Up, Down, Left, Right, Menu, Mute, Lock, A };
struct ScriptKey {
    uint32_t atMs;
    uint32_t holdMs;
    Key key;
};
ScriptKey scriptKeys[MAX_SCRIPT];
int scriptKeyCount = 0;
int scriptKeyNext = 0;
bool scriptUp = false, scriptDown = false, scriptLeft = false, scriptRight = false;
bool scriptA = false;

/* Pushing the cursor against the top or bottom of a list that has more to
 * show scrolls it: the cursor stays put and an invisible finger drags the
 * list's scroll track, exactly as a finger on the glass would, so every list
 * scrolls the way it already does and no screen needs to know. The finger
 * starts at the far end of the track so a whole list height passes before it
 * has to lift and grab again. Only RowList lists have a scroll bar, and the
 * panel shim finds it (TFT_eSPI::scrollArea()). */
constexpr float SCROLL_SPEED = 160.0f;        // list pixels per second
constexpr int16_t SCROLL_EDGE = 3;            // how close to the edge counts as against it
constexpr uint32_t SCROLL_REGRAB_MS = 60;     // lifted long enough for a frame to see it
constexpr int16_t SCROLL_INSET = 20;          // the grab's distance from the list's ends
struct Drag {
    bool active = false;
    int16_t x = 0;
    float y = 0.0f;
    uint32_t liftedUntilMs = 0;
};
Drag drag;

/* Pushing the cursor against the left or right side turns the page. */
constexpr uint32_t EDGE_DWELL_MS = 250;
constexpr uint32_t EDGE_REPEAT_MS = 700;
int edgeSide = 0;          // -1 left, +1 right, 0 neither
uint32_t edgeNextMs = 0;

float cursorX = FRAME_W / 2.0f;
float cursorY = FRAME_H / 2.0f;
uint32_t cursorShownAtMs = 0;

/* The d-pad's selector. While it is on, the cursor sits at the middle of the
 * selected control, so A presses it through the same path as the crosshair. The
 * box is kept rather than an index, because the list is read again every frame
 * and a screen may draw the same control in a different slot. */
bool focusOn = false;
bool focusShown = false;
HostFocus::Box focusBox;
int focusDx = 0, focusDy = 0;
uint32_t focusRepeatAtMs = 0;
uint32_t focusEmptySinceMs = 0;

bool padTouch = false;
bool padStickClick = false;
bool keyTouchHeld = false;
bool padHome = false;
bool keyHomeHeld = false;
/* The two buttons of the restart hold (HostControls::RestartA and RestartB). */
bool padRestartA = false;
bool padRestartB = false;
uint32_t quitHeldSinceMs = 0;
/* Which control does which job on this console. Until adoptConsole() has
 * asked HostConsole which console it is, a gamepad with everything. */
HostControls::Assignment assigned = HostControls::assign(HostControls::ALL);
bool keyUp = false, keyDown = false, keyLeft = false, keyRight = false;
bool padUp = false, padDown = false, padLeft = false, padRight = false;
int16_t stickX = 0, stickY = 0;
/* Pushing a stick well over asks the light ring for the battery. Well past the
 * cursor's deadzone, and once per push with hysteresis, because a stick drifts
 * and a console in a bag must not keep lighting up. */
constexpr int16_t STICK_ASK_ON = 16000;
constexpr int16_t STICK_ASK_OFF = 8000;
bool stickAsking[4] = {false, false, false, false};
/* L2 mutes, R2 locks. Hysteresis, so a trigger resting half in does not
 * fire twice. */
constexpr int16_t TRIGGER_ON = 16000;
constexpr int16_t TRIGGER_OFF = 8000;
bool leftTriggerHeld = false, rightTriggerHeld = false;

/* While the panel sleeps, any button wakes it and does nothing else: the
 * press becomes a short BOOT press, which View::Asleep takes exactly as it
 * takes a touch, and nothing reaches the screen underneath -- a page key
 * pressed in the dark must not turn a page the player cannot see. Longer than
 * the firmware's 100ms sleep poll, so one poll always sees it. The stick does
 * not wake it: a stick drifts, and a console in a bag would never stay dark. */
constexpr uint32_t WAKE_PULSE_MS = 200;
uint32_t wakePulseUntilMs = 0;

bool panelAsleep() { return panel && panel->asleep(); }

/* The stick an axis belongs to, or ControlCount for a trigger. */
HostControls::Control stickOf(uint8_t axis) {
    if (axis <= 1) return HostControls::LStick;
    if (axis <= 3) return HostControls::RStick;
    return HostControls::ControlCount;
}

/* While the screen is on the crosshair's stick is the cursor, and showing the
 * battery every time it moved would take the ring away from everything else.
 * So that stick asks only in the dark, and a second stick, which does nothing
 * else, asks at any time. An axis this console has no stick on is not read at
 * all: with nothing wired to it, it reads whatever it likes. */
void watchStickForBattery(uint8_t axis, int16_t value) {
    const HostControls::Control stick = stickOf(axis);
    if (stick == HostControls::ControlCount) return;
    const bool isCursor = assigned.is(HostControls::Cursor, stick);
    const bool asksAnyTime = assigned.is(HostControls::AskBattery, stick);
    if (!isCursor && !asksAnyTime) return;
    bool& asking = stickAsking[axis];
    if (!asking && std::abs(value) > STICK_ASK_ON) {
        asking = true;
        if (asksAnyTime || panelAsleep()) HostLed::showBattery();
    } else if (asking && std::abs(value) < STICK_ASK_OFF) {
        asking = false;
    }
}

/* Press the panel at (x, y) for PAGE_TAP_MS, after any press still running. */
void tapAt(int16_t x, int16_t y, uint32_t now) {
    const uint32_t freeAt = pageTap.atMs + pageTap.holdMs + PAGE_TAP_GAP_MS;
    pageTap = ScriptedTap{now > freeAt ? now : freeAt, x, y, PAGE_TAP_MS};
}

bool pressingNow() { return padTouch || padStickClick || keyTouchHeld; }

/* Drag the list one step in `dir` (+1 shows more of what is below), or let
 * go when dir is 0. */
void stepDrag(int dir, const TFT_eSPI::ScrollArea& area, float dt, uint32_t now) {
    if (dir == 0) {
        drag.active = false;
        return;
    }
    if (now < drag.liftedUntilMs) return;
    /* Kept well inside the list: a touch lands within TOUCH_HIT_SLOP of what
     * is next to it, and a grab just under a tab strip pressed the tab. */
    const float lo = static_cast<float>(area.y0 + SCROLL_INSET * uiScale);
    const float hi = static_cast<float>(area.y1 - SCROLL_INSET * uiScale);
    if (hi - lo < 8.0f * uiScale) return;
    if (!drag.active) {
        /* The finger moves against the direction of travel, as on glass:
         * to see further down, it pushes the list up. */
        drag.active = true;
        drag.x = area.grabX;
        drag.y = dir > 0 ? hi : lo;
        return;
    }
    drag.y -= static_cast<float>(dir) * SCROLL_SPEED * uiScale * dt;
    if (drag.y < lo || drag.y > hi) {
        drag.active = false;
        drag.liftedUntilMs = now + SCROLL_REGRAB_MS;
    }
}

/* The selector for this frame: follow the control it was on, take a d-pad press
 * or repeat, and put the cursor under it. Answers how a list should scroll, for
 * a d-pad held towards where there is no control left to go to. */
int stepFocus(uint32_t now) {
    int dx = 0, dy = 0;
    if (padUp || keyUp || scriptUp) dy -= 1;
    if (padDown || keyDown || scriptDown) dy += 1;
    if (dy == 0) {
        if (padLeft || keyLeft || scriptLeft) dx -= 1;
        if (padRight || keyRight || scriptRight) dx += 1;
    }
    const bool newPress = (dx != 0 || dy != 0) && (dx != focusDx || dy != focusDy);
    const bool repeat = !newPress && (dx != 0 || dy != 0) && now >= focusRepeatAtMs;
    focusDx = dx;
    focusDy = dy;
    if (!focusOn && dx == 0 && dy == 0) return 0;

    TFT_eSPI::FocusBox raw[TFT_eSPI::MAX_FOCUS];
    HostFocus::Box boxes[TFT_eSPI::MAX_FOCUS];
    const int count = panel ? panel->focusTargets(raw, TFT_eSPI::MAX_FOCUS) : 0;
    for (int i = 0; i < count; ++i) {
        boxes[i].x0 = raw[i].x0;
        boxes[i].y0 = raw[i].y0;
        boxes[i].x1 = raw[i].x1;
        boxes[i].y1 = raw[i].y1;
        boxes[i].header = raw[i].header;
    }
    if (count == 0) {
        focusShown = false;
        if (focusEmptySinceMs == 0) focusEmptySinceMs = now;
        if (now - focusEmptySinceMs >= FOCUS_LOST_MS) focusOn = false;
        return dy;   // nothing to select, but a list like System Info's still scrolls
    }
    focusEmptySinceMs = 0;
    /* BRAINO_FOCUS_LOG=1: log the selector's list whenever it changes, so a
     * control the d-pad cannot reach on the device shows up in its log. */
    static const bool focusLog = std::getenv("BRAINO_FOCUS_LOG") != nullptr;
    if (focusLog) {
        static uint32_t lastHash = 0;
        uint32_t hash = 2166136261u;
        for (int i = 0; i < count; ++i) {
            for (int v : {int(boxes[i].x0), int(boxes[i].y0), int(boxes[i].x1), int(boxes[i].y1)}) {
                hash = (hash ^ static_cast<uint32_t>(v)) * 16777619u;
            }
        }
        if (hash != lastHash) {
            lastHash = hash;
            std::printf("[focus] %d controls:", count);
            for (int i = 0; i < count; ++i) {
                std::printf(" %d,%d-%d,%d%s", boxes[i].x0, boxes[i].y0, boxes[i].x1, boxes[i].y1,
                            boxes[i].header ? "h" : "");
            }
            std::printf("\n");
        }
    }
    if (!focusOn && !newPress) return 0;

    /* The first press only brings the selector up, on what the crosshair was
     * nearest: nobody has seen where it is yet, so it must not move or turn a
     * page. Otherwise, the same control if it is still there, or the nearest
     * to where it was, which is how a scrolled list or a new page is followed. */
    int at = -1;
    const bool arriving = !focusOn;
    if (arriving) {
        at = HostFocus::nearest(boxes, count, static_cast<int>(cursorX), static_cast<int>(cursorY));
    } else {
        for (int i = 0; i < count && at < 0; ++i) {
            if (boxes[i].same(focusBox)) at = i;
        }
        if (at < 0) at = HostFocus::nearest(boxes, count, focusBox.cx(), focusBox.cy());
    }
    focusOn = true;
    focusShown = true;
    focusBox = boxes[at];

    int scroll = 0;
    if (!arriving && (dx != 0 || dy != 0)) {
        int next = HostFocus::step(boxes, count, focusBox, dx, dy);
        /* Up from the top of a list that has more above is the list, not the
         * header over it: the header is there when the list has run out. */
        TFT_eSPI::ScrollArea area;
        if (next >= 0 && dy < 0 && boxes[next].header && !focusBox.header && panel &&
            panel->scrollArea(area) && area.moreAbove) {
            next = -1;
        }
        /* Nothing in the cone above or below, and no list to scroll that way:
         * the nearest control that way, wherever it sits along the row. The
         * firmware's selector does the same (AppRuntimeSelector.cpp). */
        if (next < 0 && dy != 0) {
            const bool listMoves = panel && panel->scrollArea(area) &&
                                   (dy > 0 ? area.moreBelow : area.moreAbove);
            if (!listMoves) next = HostFocus::stepBeyond(boxes, count, focusBox, dy);
        }
        if (next < 0) scroll = dy;
        if (newPress || repeat) {
            if (next >= 0) {
                focusBox = boxes[next];
            } else if (dx != 0 && !focusBox.header) {
                /* Nothing further along the row: the page after, arriving at
                 * the near end of the same row. Not from the header, whose row
                 * is not what the pages are made of. A pager is a Prev AND a
                 * Next: the first-time setup has a Next of its own, and a held
                 * d-pad would run through the questions. */
                int16_t px = 0, py = 0;
                if (panel && panel->pagerTarget(dx < 0, px, py) &&
                    panel->pagerTarget(dx > 0, px, py)) {
                    pressPager(dx > 0, now);
                    const int end = HostFocus::rowEnd(boxes, count, focusBox, dx > 0);
                    if (end >= 0) focusBox = boxes[end];
                }
            }
        }
    }
    if (newPress) focusRepeatAtMs = now + FOCUS_REPEAT_AFTER_MS;
    else if (repeat) focusRepeatAtMs = now + FOCUS_REPEAT_MS;

    cursorX = static_cast<float>(focusBox.cx());
    cursorY = static_cast<float>(focusBox.cy());
    return scroll;
}

/* Move the cursor for the time since the last step. */
void stepCursor(uint32_t now) {
    const float dt = lastStepMs ? (now - lastStepMs) / 1000.0f : 0.0f;
    lastStepMs = now;
    if (dt <= 0.0f || dt > 0.25f) return;
    /* Nothing the cursor does in the dark may press anything: a stick
     * resting against an edge would turn pages and wake the panel. */
    if (panelAsleep()) {
        drag.active = false;
        edgeSide = 0;
        return;
    }
    const float startY = cursorY;

    /* The stick takes over from the selector the moment it is pushed. */
    if (std::abs(stickX) > STICK_DEADZONE || std::abs(stickY) > STICK_DEADZONE) focusOn = false;
    const int padScroll = stepFocus(now);

    auto axis = [](int16_t v) {
        if (std::abs(v) <= STICK_DEADZONE) return 0.0f;
        const float sign = v < 0 ? -1.0f : 1.0f;
        return sign * (std::abs(v) - STICK_DEADZONE) / (32767.0f - STICK_DEADZONE);
    };
    cursorX += axis(stickX) * CURSOR_FAST * uiScale * dt;
    cursorY += axis(stickY) * CURSOR_FAST * uiScale * dt;

    if (cursorX < 0) cursorX = 0;
    if (cursorY < 0) cursorY = 0;
    if (cursorX > FRAME_W - 1) cursorX = FRAME_W - 1;
    if (cursorY > FRAME_H - 1) cursorY = FRAME_H - 1;

    /* Against the edge of a list with more beyond it: scroll instead. Not
     * while a finger is already down, which would make the drag a second
     * finger. */
    const float push = axis(stickY);
    TFT_eSPI::ScrollArea area;
    int dir = 0;
    const bool pressing = mouseDown || pressingNow();
    if (!pressing && padScroll != 0 && panel && panel->scrollArea(area)) {
        /* The d-pad, with no control left that way: wherever the selector is. */
        if (padScroll > 0 && area.moreBelow) dir = 1;
        if (padScroll < 0 && area.moreAbove) dir = -1;
    } else if (!pressing && push != 0.0f && panel && panel->scrollArea(area) &&
        cursorX >= area.x0 && cursorX <= area.x1 && startY >= area.y0 - 1 &&
        startY <= area.y1) {
        const int edge = SCROLL_EDGE * uiScale;
        if (push > 0.0f && cursorY >= area.y1 - edge && area.moreBelow) {
            dir = 1;
            cursorY = static_cast<float>(area.y1 - edge);
        } else if (push < 0.0f && cursorY <= area.y0 + edge && area.moreAbove) {
            dir = -1;
            cursorY = static_cast<float>(area.y0 + edge);
        }
    }
    stepDrag(dir, area, dt, now);

    /* Against the left or right side of the screen: the page before or the
     * page after, through the same Prev and Next buttons as Y/L1 and X/R1.
     * A short dwell first, so a cursor swept across to a tile by the edge
     * does not turn the page under it; then again while it is held there. */
    const float pushX = axis(stickX);
    int side = 0;
    if (!pressing && pushX < 0.0f && cursorX <= 0.0f) side = -1;
    if (!pressing && pushX > 0.0f && cursorX >= FRAME_W - 1) side = 1;
    if (side != edgeSide) {
        edgeSide = side;
        edgeNextMs = now + EDGE_DWELL_MS;
    } else if (side != 0 && now >= edgeNextMs) {
        pressPager(side > 0, now);
        edgeNextMs = now + EDGE_REPEAT_MS;
    }
}

/* The scripted tap in progress at `now`, if any. */
const ScriptedTap* scriptedTap(uint32_t now) {
    for (int i = 0; i < tapCount; ++i) {
        if (now >= taps[i].atMs && now < taps[i].atMs + taps[i].holdMs) return &taps[i];
    }
    return nullptr;
}

/* Where the selector may be drawn: the whole frame, or with a notice up, all
 * of it but the notice's strip. The runtime keeps every painter out of that
 * strip through the panel's paint clip, and the selector is the one thing
 * drawn over the frame rather than through the panel, so it asks. Drawn across
 * a notice it hid the words; cut off at the strip's edge, it still shows which
 * control it is on. */
Rect selectorField() {
    int16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    if (panel && panel->paintClipFrame(x0, y0, x1, y1)) {
        return Rect{x0, y0, x1 - x0 + 1, y1 - y0 + 1};
    }
    return Rect{0, 0, FRAME_W, FRAME_H};
}

bool intersect(const Rect& a, const Rect& b, Rect& out) {
    const int x0 = a.x > b.x ? a.x : b.x;
    const int y0 = a.y > b.y ? a.y : b.y;
    const int x1 = (a.x + a.w) < (b.x + b.w) ? (a.x + a.w) : (b.x + b.w);
    const int y1 = (a.y + a.h) < (b.y + b.h) ? (a.y + a.h) : (b.y + b.h);
    if (a.w <= 0 || a.h <= 0 || b.w <= 0 || b.h <= 0 || x1 <= x0 || y1 <= y0) return false;
    out = Rect{x0, y0, x1 - x0, y1 - y0};
    return true;
}

}   // namespace

void setFrame(int frameW, int frameH, int scale) {
    FRAME_W = frameW;
    FRAME_H = frameH;
    uiScale = scale < 1 ? 1 : scale;
    cursorX = FRAME_W / 2.0f;
    cursorY = FRAME_H / 2.0f;
}

void attachPanel(TFT_eSPI* p) { panel = p; }

/* Ask which console this is and give its controls their jobs. What it
 * decided goes to the log once, because "this button does nothing" is
 * otherwise indistinguishable from a button that is broken. */
void adoptConsole() {
    using namespace HostControls;
    const HostConsole::Profile& console = HostConsole::detect();
    assigned = assign(console.controls);
    if (HostConsole::source() == HostConsole::Source::Computer) return;
    useControls(console.controls);
}

void useControls(uint32_t controls) {
    using namespace HostControls;
    assigned = assign(controls);
    std::string line;
    for (uint8_t t = 0; t < TaskCount; ++t) {
        if (t == RestartB) continue;
        const Task task = static_cast<Task>(t);
        line += std::string(" ") + name(task) + "=";
        line += assigned.has(task) ? name(static_cast<Control>(assigned.control[t])) : "none";
        if (t == RestartA && assigned.has(RestartB)) {
            line += std::string("+") + name(static_cast<Control>(assigned.control[RestartB]));
        }
    }
    std::printf("[console] jobs:%s\n", line.c_str());
    line.clear();
    for (uint8_t c = 0; c < ControlCount; ++c) {
        if (assigned.unassigned & (1u << c)) line += std::string(" ") + name(static_cast<Control>(c));
    }
    if (!line.empty()) std::printf("[console] no job:%s\n", line.c_str());
}

const HostControls::Assignment& jobs() { return assigned; }

bool wakeInstead(uint32_t now) {
    if (!panelAsleep()) return false;
    wakePulseUntilMs = now + WAKE_PULSE_MS;
    return true;
}

/* M, R2 and L2: the header's gear, padlock and speaker, wherever the screen
 * has drawn them -- top bar or launcher header -- and nothing where it has
 * not (TFT_eSPI::iconTarget()). */
void pressIcon(TFT_eSPI::Icon icon, uint32_t now) {
    int16_t x = 0, y = 0;
    if (panel && panel->iconTarget(icon, x, y)) tapAt(x, y, now);
}

/* M: the next tab on a screen that has tabs, wrapping round; Settings on one
 * that does not. */
void pressMenu(uint32_t now) {
    int16_t x = 0, y = 0;
    if (panel && panel->nextTabTarget(x, y)) {
        tapAt(x, y, now);
        return;
    }
    pressIcon(TFT_eSPI::Icon::Settings, now);
}

void pressPager(bool next, uint32_t now) {
    int16_t x = 0, y = 0;
    if (panel && panel->pagerTarget(next, x, y)) tapAt(x, y, now);
}

/* A control went down or up: do the job this console gives it
 * (HostControls.h). One with no job does nothing -- but it still wakes a
 * sleeping panel, as any press does. */
void control(HostControls::Control c, bool down, uint32_t now) {
    using namespace HostControls;
    if (down && wakeInstead(now)) return;
    switch (assigned.taskOf(c)) {
        case Tab: if (down) pressMenu(now); return;
        case PageNext: if (down) pressPager(true, now); return;
        case PagePrev: if (down) pressPager(false, now); return;
        case Lock: if (down) pressIcon(TFT_eSPI::Icon::Lock, now); return;
        case Mute: if (down) pressIcon(TFT_eSPI::Icon::Mute, now); return;
        /* The button, or pressing the stick in -- the click a mouse-shaped
         * control invites. Both hold the finger down for as long as they are
         * held. */
        case Press: padTouch = down; break;
        case CursorPress: padStickClick = down; break;
        case Home: padHome = down; break;
        case RestartA: padRestartA = down; break;
        case RestartB: padRestartB = down; break;
        default: return;
    }
    cursorShownAtMs = now;
    if (padRestartA && padRestartB) {
        if (quitHeldSinceMs == 0) quitHeldSinceMs = now;
    } else {
        quitHeldSinceMs = 0;
    }
}

/* The d-pad is one control with four ways to push it. */
void dpad(Dir dir, bool down, uint32_t now) {
    if (down && wakeInstead(now)) return;
    if (!assigned.is(HostControls::Move, HostControls::DPad)) return;
    if (dir == Dir::Up) padUp = down;
    if (dir == Dir::Down) padDown = down;
    if (dir == Dir::Left) padLeft = down;
    if (dir == Dir::Right) padRight = down;
    cursorShownAtMs = now;
}

void key(Dir dir, bool down) {
    if (dir == Dir::Up) keyUp = down;
    if (dir == Dir::Down) keyDown = down;
    if (dir == Dir::Left) keyLeft = down;
    if (dir == Dir::Right) keyRight = down;
}

void keyTouch(bool down) { keyTouchHeld = down; }
void keyHome(bool down) { keyHomeHeld = down; }
void showCursor(uint32_t now) { cursorShownAtMs = now; }

void stickAxis(uint8_t axis, int16_t value, uint32_t now) {
    watchStickForBattery(axis, value);
    /* Only the stick this console's crosshair is on moves it. */
    if (assigned.has(HostControls::Cursor) && assigned.is(HostControls::Cursor, stickOf(axis))) {
        const bool isX = axis == 0 || axis == 2;
        (isX ? stickX : stickY) = value;
        if (std::abs(value) > STICK_DEADZONE) cursorShownAtMs = now;
    }
}

/* L2 and R2 are triggers, which SDL reports as axes: they are down past one
 * level and up below another, so a trigger resting half in is one press and
 * not several. */
void trigger(bool left, int16_t value, uint32_t now) {
    bool& held = left ? leftTriggerHeld : rightTriggerHeld;
    if (!held && value > TRIGGER_ON) {
        held = true;
        control(left ? HostControls::L2 : HostControls::R2, true, now);
    } else if (held && value < TRIGGER_OFF) {
        held = false;
        control(left ? HostControls::L2 : HostControls::R2, false, now);
    }
}

void mouseButton(bool down, int x, int y) {
    mouseDown = down;
    if (down) {
        mouseX = x;
        mouseY = y;
        cursorShownAtMs = 0;
        focusOn = false;
    }
}

void mouseMove(int x, int y) {
    mouseX = x;
    mouseY = y;
}

void parseScript() {
    const char* script = std::getenv("BRAINO_TAPS");
    if (!script) return;
    const char* p = script;
    while (*p && tapCount < MAX_SCRIPT) {
        /* "ms:prev", "ms:next", "ms:up[,hold]", "ms:down[,hold]": a key
         * instead of a point. */
        unsigned long keyMs = 0;
        char word[6] = {0};
        int keyUsed = 0;
        if (std::sscanf(p, "%lu:%5[a-z]%n", &keyMs, word, &keyUsed) == 2) {
            Key k;
            if (std::strcmp(word, "prev") == 0) k = Key::Prev;
            else if (std::strcmp(word, "next") == 0) k = Key::Next;
            else if (std::strcmp(word, "up") == 0) k = Key::Up;
            else if (std::strcmp(word, "down") == 0) k = Key::Down;
            else if (std::strcmp(word, "left") == 0) k = Key::Left;
            else if (std::strcmp(word, "right") == 0) k = Key::Right;
            else if (std::strcmp(word, "menu") == 0) k = Key::Menu;
            else if (std::strcmp(word, "mute") == 0) k = Key::Mute;
            else if (std::strcmp(word, "lock") == 0) k = Key::Lock;
            else if (std::strcmp(word, "a") == 0) k = Key::A;
            else break;
            p += keyUsed;
            unsigned long keyHold = k == Key::A ? 120 : 1000;
            if (*p == ',') {
                ++p;
                keyHold = std::strtoul(p, const_cast<char**>(&p), 10);
            }
            if (scriptKeyCount < MAX_SCRIPT) {
                scriptKeys[scriptKeyCount++] =
                    ScriptKey{static_cast<uint32_t>(keyMs), static_cast<uint32_t>(keyHold), k};
            }
            if (*p == ';') ++p;
            continue;
        }
        ScriptedTap t{0, 0, 0, 120};
        unsigned long ms = 0, hold = 120;
        int x = 0, y = 0, used = 0;
        const int n = std::sscanf(p, "%lu:%d,%d%n", &ms, &x, &y, &used);
        if (n < 3) break;
        p += used;
        if (*p == ',') {
            ++p;
            hold = std::strtoul(p, const_cast<char**>(&p), 10);
        }
        t.atMs = static_cast<uint32_t>(ms);
        t.x = static_cast<int16_t>(x);
        t.y = static_cast<int16_t>(y);
        t.holdMs = static_cast<uint32_t>(hold);
        taps[tapCount++] = t;
        if (*p == ';') ++p;
    }
}

bool step(uint32_t now) {
    stepCursor(now);
    scriptUp = scriptDown = scriptLeft = scriptRight = scriptA = false;
    for (int i = 0; i < scriptKeyCount; ++i) {
        const ScriptKey& k = scriptKeys[i];
        const bool held = now >= k.atMs && now < k.atMs + k.holdMs;
        if (k.key == Key::Up && held) scriptUp = true;
        if (k.key == Key::Down && held) scriptDown = true;
        if (k.key == Key::Left && held) scriptLeft = true;
        if (k.key == Key::Right && held) scriptRight = true;
        if (k.key == Key::A && held) scriptA = true;
    }
    while (scriptKeyNext < scriptKeyCount && now >= scriptKeys[scriptKeyNext].atMs) {
        const Key k = scriptKeys[scriptKeyNext++].key;
        if (wakeInstead(now)) continue;
        if (k == Key::Prev || k == Key::Next) pressPager(k == Key::Next, now);
        if (k == Key::Menu) pressMenu(now);
        if (k == Key::Mute) pressIcon(TFT_eSPI::Icon::Mute, now);
        if (k == Key::Lock) pressIcon(TFT_eSPI::Icon::Lock, now);
    }
    return quitHeldSinceMs != 0 && now - quitHeldSinceMs >= QUIT_HOLD_MS;
}

HostPlatform::Contact contact(uint32_t now) {
    HostPlatform::Contact c;
    if (const ScriptedTap* t = scriptedTap(now)) {
        c.down = true;
        c.x = t->x;
        c.y = t->y;
    } else if (now >= pageTap.atMs && now < pageTap.atMs + pageTap.holdMs) {
        c.down = true;
        c.x = pageTap.x;
        c.y = pageTap.y;
    } else if (drag.active) {
        c.down = true;
        c.x = drag.x;
        c.y = static_cast<int16_t>(drag.y);
    } else if (mouseDown) {
        c.down = true;
        c.x = static_cast<int16_t>(mouseX < 0 ? 0 : (mouseX >= FRAME_W ? FRAME_W - 1 : mouseX));
        c.y = static_cast<int16_t>(mouseY < 0 ? 0 : (mouseY >= FRAME_H ? FRAME_H - 1 : mouseY));
    } else if (pressingNow() || scriptA) {
        c.down = true;
        c.x = static_cast<int16_t>(cursorX);
        c.y = static_cast<int16_t>(cursorY);
    }
    return c;
}

/* Whichever button this console gives Home (HostControls.h). A button pressed
 * while the panel sleeps is a BOOT press too (wakeInstead()). */
bool homeHeld(uint32_t now) { return padHome || keyHomeHeld || now < wakePulseUntilMs; }

Overlay overlay(uint32_t now) {
    Overlay o;
    o.pressing = pressingNow();
    o.selector = focusOn && focusShown;
    if (o.selector) o.box = focusBox;
    o.cursor = !focusOn && cursorShownAtMs != 0 && now - cursorShownAtMs < CURSOR_SHOW_MS;
    if (o.cursor) {
        o.cursorX = static_cast<int16_t>(cursorX);
        o.cursorY = static_cast<int16_t>(cursorY);
    }
    return o;
}

void cursorAt(int& x, int& y) {
    x = static_cast<int>(cursorX);
    y = static_cast<int>(cursorY);
}

/* A ring two pixels thick, just outside the control. Kept on the screen: Home
 * sits in the corner, and a ring just outside it would lose two whole sides. */
Rect selectorRect() {
    const int x0 = focusBox.x0 - 2 < 0 ? 0 : focusBox.x0 - 2;
    const int y0 = focusBox.y0 - 2 < 0 ? 0 : focusBox.y0 - 2;
    const int x1 = focusBox.x1 + 2 > FRAME_W - 1 ? FRAME_W - 1 : focusBox.x1 + 2;
    const int y1 = focusBox.y1 + 2 > FRAME_H - 1 ? FRAME_H - 1 : focusBox.y1 + 2;
    return Rect{x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

int inSelectorField(const Rect* in, int count, Rect* out) {
    const Rect field = selectorField();
    int n = 0;
    for (int i = 0; i < count; ++i) {
        if (intersect(in[i], field, out[n])) ++n;
    }
    return n;
}

int outlineInField(const Rect& r, Rect out[4]) {
    const Rect edges[4] = {{r.x, r.y, r.w, 1},
                           {r.x, r.y + r.h - 1, r.w, 1},
                           {r.x, r.y, 1, r.h},
                           {r.x + r.w - 1, r.y, 1, r.h}};
    return inSelectorField(edges, 4, out);
}

}   // namespace HostInput
