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
#include "HostFrameTaps.h"
#include "HostLed.h"
#include "HostPhones.h"
#include "HostRuntime.h"
#include "HostSwipe.h"
#include "HostTestEnv.h"
#include "hal/Watchdog.h"
#include "ui/RingColour.h"
#include "ui/StopPlacement.h"
#include "ui/Stops.h"
#include "ui/Ui.h"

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
/* How long a control a screen named is waited for before the selector goes
 * to the first control instead, and how long a new screen is waited for at
 * all: a game's splash has nothing of its own to go to for a second and a
 * half. */
constexpr uint32_t PLACE_WAIT_MS = 400;
constexpr uint32_t PLACE_GIVE_UP_MS = 4000;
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
 * the window. "ms:x,y>x2,y2,hold" is a finger dragged in a straight line
 * from the one point to the other over `hold` ms, then lifted: it goes
 * through the swipe recogniser as the mouse does, so a quick one across a
 * pager turns the page. */
struct ScriptedTap {
    uint32_t atMs;
    int16_t x;
    int16_t y;
    uint32_t holdMs;
    bool drag = false;
    int16_t x2 = 0;
    int16_t y2 = 0;
};
constexpr int MAX_SCRIPT = 64;
ScriptedTap taps[MAX_SCRIPT];
int tapCount = 0;

/* The page keys -- X and Y on a pad, PageUp and PageDown on a keyboard --
 * press the screen's own Prev or Next button, exactly as a finger would; so
 * do Back and Tab. The panel shim knows where those
 * buttons are because it drew them (TFT_eSPI::pagerTarget()); on a screen
 * with no pager the keys do nothing, rather than pressing whatever happens
 * to sit in that corner. Each tap is down for a whole frame of the
 * firmware's and up for one, and at least TAP_DOWN_MS and TAP_UP_MS
 * (HostFrameTaps.h): by the clock alone, a slow frame swallowed it. */
HostFrameTaps::Taps controlTaps;
/* Every press in controlTaps, homeTaps, aButton and phoneOk, numbered as it
 * is made: they go down in this order (frameBegins()). */
uint32_t pressOrder = 0;
/* The firmware's frames so far: frameBegins() counts one before each loop(). */
uint32_t frameNo = 0;

/* The finger -- the mouse, or a scripted drag -- goes through this on its way
 * to the firmware: on a screen with a Prev and a Next, a quick swipe across
 * presses one of them instead (HostSwipe.h). */
HostSwipe::Recogniser swipe;
int swipeTurnsLogged = 0;

/* BRAINO_TAPS can press keys too: "ms:prev" and "ms:next" are the page keys,
 * "ms:up", "ms:down", "ms:left" and "ms:right" hold the d-pad (for 1000 ms,
 * or ",hold"), "ms:a" holds A (for 120 ms unless given), and "ms:menu",
 * "ms:mute" and "ms:lock" are M, L2 and R2. */
enum class Key : uint8_t { Prev, Next, Up, Down, Left, Right, Menu, Mute, Lock, A, Back, Home };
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

/* A key's name in BRAINO_TAPS and @key. */
bool keyNamed(const char* word, Key& k) {
    static const struct { const char* name; Key key; } NAMES[] = {
        {"prev", Key::Prev}, {"next", Key::Next}, {"up", Key::Up},     {"down", Key::Down},
        {"left", Key::Left}, {"right", Key::Right}, {"menu", Key::Menu}, {"mute", Key::Mute},
        {"lock", Key::Lock}, {"a", Key::A},         {"back", Key::Back}, {"home", Key::Home},
    };
    for (const auto& n : NAMES) {
        if (std::strcmp(word, n.name) == 0) {
            k = n.key;
            return true;
        }
    }
    return false;
}

/* A is a press (120 ms); everything else is held for a second unless told. */
uint32_t defaultHold(Key k) { return k == Key::A ? 120 : 1000; }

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
/* How the selected control was drawn (radius, fill, outline), when the panel
 * saw it drawn; `drawn` false for a tab, a header icon or a party
 * game's button, whose colours are read off the frame instead. */
TFT_eSPI::FocusBox focusLook{};
/* Each arrow press is one step, and a held arrow repeats by time and by
 * frames (HostFrameTaps.h). */
HostFrameTaps::Arrows arrows;
/* Whose key is being worked on, and whose the last arrow was: a phone's
 * press is judged as it lands (HostPhones::mayPress()). */
bool byPhone = false;
bool arrowByPhone = false;
uint32_t focusEmptySinceMs = 0;
/* When the d-pad last turned a page or scrolled a list: what that changes
 * on the screen is the selector's own doing, not a new question. */
uint32_t pagedAtMs = 0;
/* The selector was put away for a new question; the next press brings it
 * back on the first of the screen's controls, not where the last answer was. */
bool freshContent = false;
/* Keys were the last thing used: an arrow, or OK with the selector up, and
 * no finger, mouse or stick since. Then a new screen, or a screen naming a
 * new place to go (Ui::setNextStop()), has the selector on it already, so
 * OK goes straight on (issue 157). After a finger no ring comes up by
 * itself. */
bool keysInUse = false;
/* A screen came up, or named another control, and the selector is to be put
 * there once the screen is drawn and nothing is pressed. */
bool placeWanted = false;
uint32_t placeWantedAtMs = 0;
uint32_t placeWantedFrame = 0;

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
/* A stick pushed well over is somebody using the console, and asks the light
 * ring for the battery. Well past the cursor's deadzone, and once per push with
 * hysteresis, because a stick drifts and a console in a bag must not stay awake
 * or keep lighting up. */
constexpr int16_t STICK_OVER_ON = 16000;
constexpr int16_t STICK_OVER_OFF = 8000;
bool stickOver[4] = {false, false, false, false};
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
HostFrameTaps::Pulse wakePulse;
void wakePulseFrom(uint32_t now) { wakePulse.start(now, frameNo, WAKE_PULSE_MS); }
/* A remote's Back on a screen with no Back, or Home: a BOOT press each,
 * queued, so two inside one frame are two. One whole frame is all it needs:
 * held longer by the clock, a second Home soon after waited for the first. */
HostFrameTaps::Taps homeTaps(0, 0);
void pressHome() { homeTaps.push(0, 0, 0, ++pressOrder); }

/* Home itself -- the pad's button, a keyboard's or a remote's key -- is that
 * press as it goes down, and holds it while it is down. Read as a level, a
 * press let go inside one slow frame was never seen. */
bool homeWasHeld = false;
void homeChanged() {
    const bool held = padHome || keyHomeHeld;
    if (held && !homeWasHeld) pressHome();
    homeTaps.hold(held);
    homeWasHeld = held;
}

/* A, Enter or the stick pressed in, and a phone's OK, hold the finger down
 * for as long as they are held, and for at least the whole frame after they
 * went down, so a press and its release read in one service still reach the
 * screen. It lands on what the selector is on, so it waits for the arrows
 * pressed before it, and an arrow pressed after it waits for it
 * (HostFrameTaps.h). A phone's is a button of its own, so that one it is
 * refused leaves the console's A as it was. */
HostFrameTaps::Button aButton;
HostFrameTaps::Button phoneOk;
void holdA(HostFrameTaps::Button& button, bool held) {
    if (held && focusOn) keysInUse = true;
    if (button.hold(held, arrows.pushed(), pressOrder + 1)) ++pressOrder;
}
void aChanged(bool held) { holdA(aButton, held); }
/* The keys A is on, apart from the scripted one. */
bool aKeysHeld() { return padTouch || padStickClick || keyTouchHeld; }

/* Presses of both so far, and how many of them a whole frame has seen: an
 * arrow waits for those before it, whoever pressed them. */
uint32_t aPushed() { return aButton.pushed() + phoneOk.pushed(); }
uint32_t aSeen() { return aButton.seen() + phoneOk.seen(); }

/* An arrow went down, after every A pressed before it. */
void arrowPressed(int dx, int dy) { arrows.pressed(dx, dy, aPushed()); }

bool panelAsleep() { return panel && panel->asleep(); }

/* The stick an axis belongs to, or ControlCount for a trigger. */
HostControls::Control stickOf(uint8_t axis) {
    if (axis <= 1) return HostControls::LStick;
    if (axis <= 3) return HostControls::RStick;
    return HostControls::ControlCount;
}

/* A push of a stick is use of the console, said here because nothing but the
 * host knows of one: the crosshair is drawn over the screen, not on it.
 *
 * While the screen is on the crosshair's stick is the cursor, and showing the
 * battery every time it moved would take the ring away from everything else.
 * So that stick asks only in the dark, and a second stick, which does nothing
 * else, asks at any time. An axis this console has no stick on is not read at
 * all: with nothing wired to it, it reads whatever it likes. */
void watchStick(uint8_t axis, int16_t value) {
    const HostControls::Control stick = stickOf(axis);
    if (stick == HostControls::ControlCount) return;
    const bool isCursor = assigned.is(HostControls::Cursor, stick);
    const bool asksAnyTime = assigned.is(HostControls::AskBattery, stick);
    if (!isCursor && !asksAnyTime) return;
    bool& over = stickOver[axis];
    if (!over && std::abs(value) > STICK_OVER_ON) {
        over = true;
        if (!panelAsleep()) HostPhones::noteLocalUse();
        if (asksAnyTime || panelAsleep()) HostLed::showBattery();
    } else if (over && std::abs(value) < STICK_OVER_OFF) {
        over = false;
    }
}

/* Press the panel at (x, y), after every tap still waiting or running. */
void tapAt(int16_t x, int16_t y) {
    if (!controlTaps.push(x, y, 0, ++pressOrder, byPhone)) std::printf("[host] taps waiting: dropped one\n");
}

/* The finger A holds down: from the frame after it was pressed, for as long
 * as it is held and at least that whole frame. */
bool pressingNow() { return aButton.down() || phoneOk.down(); }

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
    pagedAtMs = now;
    drag.y -= static_cast<float>(dir) * SCROLL_SPEED * uiScale * dt;
    if (drag.y < lo || drag.y > hi) {
        drag.active = false;
        drag.liftedUntilMs = now + SCROLL_REGRAB_MS;
    }
}

/* BRAINO_WALK_LOG=1, for tools/walk_test.py and only in a test build
 * (HostTestEnv.h), because a name on the screen is in it: one line of JSON whenever the
 * screen's name, its controls or the selected one changes -- each control's
 * box, its words, and where each arrow goes from it (-1 for nowhere), worked
 * out by the arithmetic the selector moves by. `back` says whether the screen
 * has a Back of its own. A level's bar is no stop: its minus and plus are
 * (Ui::drawLevel()), and Left and Right go between them as anywhere else. */
void logWalk(const HostFocus::Box* boxes, const char* const* labels, int count, bool stage) {
    int sel = -1;
    for (int i = 0; i < count && focusOn; ++i) {
        if (boxes[i].same(focusBox)) sel = i;
    }
    int16_t bx = 0, by = 0;
    TFT_eSPI::ScrollArea area;
    const bool lists = panel && panel->scrollArea(area);
    std::string line = "[walk] {\"screen\":\"";
    /* A translated label is in the language's own encoding, not UTF-8, so
     * each byte past ASCII goes out as \u00XX: dropped, every Cyrillic or
     * Hindi label read as "" and the walker took two pages for one. */
    auto put = [&line](const char* s) {
        static const char DIGITS[] = "0123456789abcdef";
        for (; *s; ++s) {
            const unsigned char c = static_cast<unsigned char>(*s);
            if (c >= 0x80) {
                line += "\\u00";
                line += DIGITS[c >> 4];
                line += DIGITS[c & 15];
                continue;
            }
            if (*s == '"' || *s == '\\') line += '\\';
            if (c >= 0x20 && c < 0x7f) line += *s;
        }
    };
    put(Watchdog::context());
    line += "\",\"stage\":" + std::to_string(stage) + ",\"sel\":" + std::to_string(sel) +
            ",\"placing\":" + std::to_string(placeWanted) +
            ",\"back\":" + std::to_string(panel && panel->backTarget(bx, by)) +
            ",\"more\":[" + std::to_string(lists && area.moreAbove) + "," +
            std::to_string(lists && area.moreBelow) + "],\"boxes\":[";
    for (int i = 0; i < count; ++i) {
        const HostFocus::Box& b = boxes[i];
        auto vertical = [&](int dy) {
            const int n = HostFocus::stepOrRound(boxes, count, b, 0, dy, Ui::wrapStops());
            return n >= 0 ? n : HostFocus::stepBeyond(boxes, count, b, dy);
        };
        auto across = [&](int dx) { return HostFocus::stepOrRound(boxes, count, b, dx, 0, Ui::wrapStops()); };
        if (i) line += ',';
        line += "{\"b\":[" + std::to_string(b.x0) + "," + std::to_string(b.y0) + "," +
                std::to_string(b.x1) + "," + std::to_string(b.y1) + "],\"h\":" + std::to_string(b.header) +
                ",\"n\":\"";
        put(labels[i]);
        line += "\",\"to\":[" + std::to_string(vertical(-1)) + "," + std::to_string(vertical(1)) + "," +
                std::to_string(across(-1)) + "," + std::to_string(across(1)) + "]}";
    }
    line += "]}";
    static std::string last;
    if (line == last) return;
    last = line;
    std::printf("%s\n", line.c_str());
}

/* The drawn control, not the header's, holding the centre of the one the
 * screen names to go on with (Ui::setNextStop()); -1 if it names none or
 * it is not drawn yet. `named` says whether it names one. */
int namedStop(const HostFocus::Box* boxes, int count, bool& named) {
    int16_t fx = 0, fy = 0;
    named = panel->nextStopTarget(fx, fy);
    for (int i = 0; named && i < count; ++i) {
        if (!boxes[i].header && fx >= boxes[i].x0 && fx <= boxes[i].x1 && fy >= boxes[i].y0 &&
            fy <= boxes[i].y1) {
            return i;
        }
    }
    return -1;
}

/* Where the screen's own controls are, as one number: a new question keeps
 * its buttons where they were, a new page of the same screen moves them. */
uint32_t layoutHash(const HostFocus::Box* boxes, int count) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < count; ++i) {
        if (boxes[i].header) continue;
        const int v[4] = {boxes[i].x0, boxes[i].y0, boxes[i].x1, boxes[i].y1};
        for (int k = 0; k < 4; ++k) h = (h ^ static_cast<uint32_t>(v[k])) * 16777619u;
    }
    return h;
}

uint32_t labelHash(const char* s) {
    uint32_t h = 2166136261u;
    for (; s && *s; ++s) h = (h ^ static_cast<uint8_t>(*s)) * 16777619u;
    return h;
}

/* The menus ask no questions: a language or a theme chosen in Settings changes
 * every word and colour on it, and the selector stays on the control that did
 * it, as on a board; so does a letter typed in a name, which turns every
 * capital on the keyboard small. */
bool asksQuestions(const char* screen) {
    for (const char* menu : {"Launcher", "Settings", "Wi-Fi", "Profiles", "Nearby", "Setup"}) {
        if (std::strcmp(screen, menu) == 0) return false;
    }
    return true;
}

/* A new question on the same screen puts the selector away. The owner found
 * it left on the third answer when the next question came, where it pointed
 * at an answer nobody had chosen yet. A question is new when the control
 * the selector is on changed its words and so did at least half of the
 * others, none of it by the d-pad's own paging or scrolling: a switch that
 * says On or Off, a tab pressed, the launcher's pages, a list scrolled and a
 * keyboard's case all leave it where it is. */
void noticeNewContent(const HostFocus::Box* boxes, const TFT_eSPI::FocusBox* raw, int count, int owned,
                      uint32_t now) {
    static char lastScreen[48] = "";
    static uint32_t was[TFT_eSPI::MAX_FOCUS];
    static int wasCount = 0;
    static uint32_t wasSelected = 0;
    if (owned > 0) return;
    uint32_t is[TFT_eSPI::MAX_FOCUS];
    int isCount = 0;
    uint32_t selected = 0;
    for (int i = 0; i < count; ++i) {
        if (boxes[i].header || !raw[i].label || !raw[i].label[0]) continue;
        is[isCount++] = labelHash(raw[i].label);
        if (focusOn && boxes[i].same(focusBox)) selected = is[isCount - 1];
    }
    const char* screen = Watchdog::context();
    if (!screen) screen = "";
    const bool sameScreen = lastScreen[0] && std::strncmp(lastScreen, screen, sizeof lastScreen - 1) == 0;
    int gone = 0;
    for (int i = 0; i < wasCount; ++i) {
        bool found = false;
        for (int j = 0; j < isCount && !found; ++j) found = is[j] == was[i];
        if (!found) ++gone;
    }
    bool selectedStays = false;
    for (int j = 0; j < isCount && !selectedStays; ++j) selectedStays = wasSelected != 0 && is[j] == wasSelected;
    if (sameScreen && focusOn && !focusBox.header && wasSelected != 0 && !selectedStays && wasCount >= 2 &&
        gone >= 2 && gone * 2 >= wasCount && now - pagedAtMs > 1500 && asksQuestions(screen)) {
        focusOn = false;
        focusShown = false;
        freshContent = true;
    }
    std::snprintf(lastScreen, sizeof lastScreen, "%s", screen);
    std::memcpy(was, is, sizeof(uint32_t) * static_cast<size_t>(isCount));
    wasCount = isCount;
    if (selected != 0 || !focusOn) wasSelected = selected;
}

/* OK on one of the screen's buttons, then the next question: the selector is
 * put away, as for new words above, because a question asked with the same
 * four answers (Human Body's senses) changes no words at all. The next
 * question shows as the pressed button turning another colour -- right or
 * wrong -- and then back to its own, or as the screen repainting whole. A
 * switch that stays its new colour, a tab or the header does
 * neither, and keeps the selector where it is. */
void noticeAnswered(const HostFocus::Box* boxes, const TFT_eSPI::FocusBox* raw, int count, int owned,
                    uint32_t now) {
    static bool wasPressing = false;
    static bool armed = false, recoloured = false;
    static uint32_t armedAtMs = 0, armedClears = 0, armedLayout = 0;
    static uint16_t armedFill = 0;
    static HostFocus::Box armedBox;
    static char armedScreen[48] = "";
    const bool pressing = pressingNow();
    const char* screen = Watchdog::context();
    if (!screen) screen = "";
    /* A game that shows right or wrong until the next press (Human Body)
     * asks the next question on that second press: the button is still
     * green or red then, so the colour to come back to is the first one. */
    if (pressing && !wasPressing && owned == 0 && panel && focusOn && !focusBox.header && focusLook.drawn) {
        const bool second = armed && recoloured && focusBox.same(armedBox);
        armed = true;
        armedAtMs = now;
        armedClears = panel->screenClears();
        armedLayout = layoutHash(boxes, count);
        if (!second) {
            recoloured = false;
            armedFill = focusLook.fill;
            armedBox = focusBox;
        }
        std::snprintf(armedScreen, sizeof armedScreen, "%s", screen);
    }
    wasPressing = pressing;
    if (!armed) return;
    if (now - armedAtMs > 15000 || std::strncmp(armedScreen, screen, sizeof armedScreen - 1) != 0) {
        armed = false;
        return;
    }
    bool backToOwn = false;
    for (int i = 0; i < count && owned == 0; ++i) {
        if (!boxes[i].same(armedBox) || !raw[i].drawn) continue;
        if (raw[i].fill != armedFill) recoloured = true;
        else if (recoloured && !pressing) backToOwn = true;
    }
    const bool repainted = panel && panel->screenClears() != armedClears;
    if (repainted && !pressing && layoutHash(boxes, count) != armedLayout) {
        armed = false;   // a new page of the same screen, not a new question
        return;
    }
    if (!pressing && panel && (backToOwn || repainted)) {
        armed = false;
        if (focusOn && asksQuestions(screen)) {
            focusOn = false;
            focusShown = false;
            freshContent = true;
        }
    }
}

/* The firmware's screen is there to be pressed: no party game or join card
 * over it. Every way of reaching one of its controls other than the selector's
 * stops asks this -- an arrow past the end of the party games' list pressed the
 * launcher's Next underneath, which is where the list's End is. */
bool screenUp() { return panel && !HostPhones::covers(); }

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
    /* A press is taken even if it was let go before this step, and taken
     * once however many steps come in one millisecond; a held arrow repeats
     * by its time and by frames, so one slow frame cannot make it two. */
    const HostFrameTaps::ArrowStep arrow =
        arrows.step(dx, dy, now, frameNo, FOCUS_REPEAT_AFTER_MS, FOCUS_REPEAT_MS, aSeen(), aPushed());
    if (arrow.any() || arrow.waiting) {   // waiting: nothing moves or scrolls yet
        dx = arrow.dx;
        dy = arrow.dy;
    }
    const bool newPress = arrow.fresh;
    const bool repeat = arrow.repeat;
    if (newPress) keysInUse = true;
    /* When it is put somewhere, by the rule every console shares
     * (ui/StopPlacement.h). The saver and the lock screen are drawn over a
     * screen that is still there: the selector is let go for them, placed on
     * the lock's button, and put back where it was. */
    static Ui::StopPlacement placement;
    static std::string coveredBy;
    static bool held = false, owed = false, putBack = false;
    static HostFocus::Box heldBox;
    {
        using Do = Ui::StopPlacement::Do;
        const bool away = Ui::screenAway();
        const Do what = placement.frame(Ui::screenEpoch(), Ui::nextStopEpoch(), away);
        bool want = what == Do::Fresh || what == Do::Move;
        if (what == Do::Away) {
            /* Not on the padlock that locked it, nor anywhere else in the
             * header: the first OK would press that again. */
            held = focusOn && !focusBox.header;
            owed = placeWanted || (focusOn && focusBox.header);
            heldBox = focusBox;
            coveredBy.clear();
        }
        if (what == Do::Fresh || what == Do::Away || what == Do::Back) {
            focusOn = false;
            focusShown = false;
        }
        const char* ctx = Watchdog::context();
        if (away && coveredBy != (ctx ? ctx : "")) {
            coveredBy = ctx ? ctx : "";
            want = true;
        }
        if (what == Do::Back) want = held || owed;
        if (what != Do::Nothing) putBack = what == Do::Back && held && !owed;
        if (want) {
            placeWanted = true;
            placeWantedAtMs = now;
            placeWantedFrame = frameNo;
        }
        if (!keysInUse) placeWanted = false;
    }
    static const bool walkLog = HostTestEnv::get("BRAINO_WALK_LOG") != nullptr;
    if (!focusOn && dx == 0 && dy == 0 && !walkLog && !placeWanted) return 0;

    TFT_eSPI::FocusBox raw[TFT_eSPI::MAX_FOCUS];
    HostFocus::Box boxes[TFT_eSPI::MAX_FOCUS];
    /* A party game or the join card over the picture owns the stops. */
    int16_t sx0[16], sy0[16], sx1[16], sy1[16];
    const int owned = HostPhones::stops(sx0, sy0, sx1, sy1, 16);
    int count = owned > 0 ? owned : panel ? panel->focusTargets(raw, TFT_eSPI::MAX_FOCUS) : 0;
    /* A pager is a Prev AND a Next, as below: the setup has a Next alone. */
    int16_t prevX = 0, prevY = 0, nextX = 0, nextY = 0;
    const bool paged = owned <= 0 && panel && panel->pagerTarget(false, prevX, prevY) &&
                       panel->pagerTarget(true, nextX, nextY);
    auto holds = [](const HostFocus::Box& b, int16_t x, int16_t y) {
        return x >= b.x0 && x <= b.x1 && y >= b.y0 && y <= b.y1;
    };
    for (int i = 0; i < count; ++i) {
        boxes[i] = HostFocus::Box{};
        boxes[i].x0 = owned ? sx0[i] : raw[i].x0;
        boxes[i].y0 = owned ? sy0[i] : raw[i].y0;
        boxes[i].x1 = owned ? sx1[i] : raw[i].x1;
        boxes[i].y1 = owned ? sy1[i] : raw[i].y1;
        boxes[i].header = owned ? false : raw[i].header;
        boxes[i].tab = !owned && raw[i].label && std::strcmp(raw[i].label, "tab") == 0;
        boxes[i].pager = paged && (holds(boxes[i], prevX, prevY) || holds(boxes[i], nextX, nextY));
    }
    if (walkLog) {
        const char* labels[TFT_eSPI::MAX_FOCUS];
        for (int i = 0; i < count; ++i) labels[i] = owned ? "" : raw[i].label;
        logWalk(boxes, labels, count, owned > 0);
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
    /* A new screen starts on its own controls, never on the header: the card
     * a game opens with has nothing else to stop on, and left there the first
     * OK in every game pressed the speaker or the gear. Until an arrow is
     * pressed, so a player who goes to the header stays on it. */
    static std::string screenName;
    static uint32_t screenSeen = 0;
    static bool arrived = true;
    if (screenName != Watchdog::context() || screenSeen != Ui::screenEpoch()) {
        screenName = Watchdog::context();
        screenSeen = Ui::screenEpoch();
        arrived = false;
    }
    if (newPress) arrived = true;
    noticeNewContent(boxes, raw, count, owned, now);
    noticeAnswered(boxes, raw, count, owned, now);
    /* Where the screen says a person goes next, or its first control. Not
     * while OK is held -- the press that brought this screen up is not its
     * own -- nor on the frame an arrow moves the selector, nor over a group
     * game, which keeps its own stops. Once a frame has drawn the screen;
     * a control named and not drawn yet is waited for a moment. */
    if (placeWanted && (owned > 0 || now - placeWantedAtMs > PLACE_GIVE_UP_MS)) placeWanted = false;
    if (placeWanted && !newPress && !pressingNow() && screenUp() && frameNo > placeWantedFrame) {
        bool named = false;
        int to = -1;
        if (putBack) {
            for (int i = 0; i < count && to < 0; ++i) {
                if (boxes[i].same(heldBox)) to = i;
            }
            if (to < 0) to = HostFocus::follow(boxes, count, heldBox);
        } else {
            to = namedStop(boxes, count, named);
        }
        if (to < 0 && (!named || now - placeWantedAtMs > PLACE_WAIT_MS)) to = HostFocus::firstToGoOn(boxes, count);
        if (to >= 0) {
            placeWanted = false;
            putBack = false;
            focusOn = true;
            focusShown = true;
            freshContent = false;
            focusBox = boxes[to];
            arrived = true;
            cursorX = static_cast<float>(focusBox.cx());
            cursorY = static_cast<float>(focusBox.cy());
            focusLook = raw[to];
            return 0;
        }
    }
    if (!focusOn && !newPress) return 0;

    /* The first press only brings the selector up, on what the crosshair was
     * nearest: nobody has seen where it is yet, so it must not move or turn a
     * page. Otherwise, the same control if it is still there, or the nearest
     * to where it was, which is how a scrolled list or a new page is followed. */
    int at = -1;
    const bool arriving = !focusOn;
    if (arriving && freshContent) {
        /* What the screen names, as on a board, else its first control. */
        bool named = false;
        at = namedStop(boxes, count, named);
        if (at < 0) at = HostFocus::firstToGoOn(boxes, count);
        if (at < 0) at = HostFocus::nearest(boxes, count, static_cast<int>(cursorX), static_cast<int>(cursorY));
    } else if (arriving) {
        /* What the screen names, if it is drawn: the first key on a screen
         * nobody has pressed a key on yet goes there too (issue 157). */
        bool named = false;
        at = namedStop(boxes, count, named);
        if (at < 0) at = HostFocus::nearest(boxes, count, static_cast<int>(cursorX), static_cast<int>(cursorY));
    } else {
        for (int i = 0; i < count && at < 0; ++i) {
            if (boxes[i].same(focusBox)) at = i;
        }
        if (at < 0) at = HostFocus::follow(boxes, count, focusBox);
        if (!arrived && boxes[at].header) {
            const int own = HostFocus::nearestOwn(boxes, count, focusBox.cx(), focusBox.cy());
            if (own >= 0) at = own;
        }
    }
    focusOn = true;
    focusShown = true;
    freshContent = false;
    focusBox = boxes[at];

    int scroll = 0;
    if (!arriving && (dx != 0 || dy != 0)) {
        int next = HostFocus::stepOrRound(boxes, count, focusBox, dx, dy, Ui::wrapStops());
        /* Up from the top of a list that has more above is the list, not the
         * header over it: the header is there when the list has run out. */
        TFT_eSPI::ScrollArea area;
        if (next >= 0 && dy < 0 && boxes[next].header && !focusBox.header && screenUp() &&
            panel->scrollArea(area) && area.moreAbove) {
            next = -1;
        }
        /* Nothing in the cone above or below, and no list to scroll that way:
         * the nearest control that way, wherever it sits along the row. The
         * firmware's selector does the same (AppRuntimeSelector.cpp). */
        if (next < 0 && dy != 0) {
            const bool listMoves = screenUp() && panel->scrollArea(area) &&
                                   (dy > 0 ? area.moreBelow : area.moreAbove);
            if (!listMoves) next = HostFocus::stepBeyond(boxes, count, focusBox, dy);
        }
        if (next < 0) scroll = dy;
        if (newPress || repeat) {
            /* A player's own move stands: a control the screen named, and is
             * still waited for, does not take the selector back (issue 368). */
            const HostFocus::Box was = focusBox;
            if (next >= 0) {
                focusBox = boxes[next];
            } else if (dx != 0 && !focusBox.header) {
                /* Nothing further along the row: the page after, arriving at
                 * the near end of the same row. Not from the header, whose row
                 * is not what the pages are made of. A pager is a Prev AND a
                 * Next: the first-time setup has a Next of its own, and a held
                 * d-pad would run through the questions. Nor in a game,
                 * whose Prev and Next are not pages. */
                int16_t px = 0, py = 0;
                if (screenUp() && !HostRuntime::gameUp() && panel->pagerTarget(dx < 0, px, py) &&
                    panel->pagerTarget(dx > 0, px, py)) {
                    pressPager(dx > 0, now);
                    const int end = HostFocus::rowEnd(boxes, count, focusBox, dx > 0);
                    if (end >= 0) focusBox = boxes[end];
                }
            }
            if (!focusBox.same(was)) placeWanted = false;
        }
    }
    cursorX = static_cast<float>(focusBox.cx());
    cursorY = static_cast<float>(focusBox.cy());
    focusLook = TFT_eSPI::FocusBox{};
    focusLook.header = focusBox.header;
    for (int i = 0; i < count && owned == 0; ++i) {
        if (boxes[i].same(focusBox)) {
            focusLook = raw[i];
            break;
        }
    }
    return scroll;
}

/* Move the cursor for the time since the last step. Every step runs, however
 * soon or late it comes: one in the same millisecond as the last moves the
 * crosshair nowhere, one after a long frame moves it LONGEST_STEP_MS' worth,
 * and either way the selector takes its arrow. Skipping them lost the arrow. */
void stepCursor(uint32_t now) {
    const float dt = HostFrameTaps::stepSeconds(now, lastStepMs);
    lastStepMs = now;
    /* Nothing the cursor does in the dark may press anything: a stick
     * resting against an edge would turn pages and wake the panel. */
    if (panelAsleep()) {
        arrows.clear();   // an arrow pressed in the dark only woke it
        static const bool walkLog = HostTestEnv::get("BRAINO_WALK_LOG") != nullptr;
        if (walkLog) logWalk(nullptr, nullptr, 0, false);
        drag.active = false;
        edgeSide = 0;
        return;
    }
    const float startY = cursorY;

    /* The stick takes over from the selector the moment it is pushed. */
    if (std::abs(stickX) > STICK_DEADZONE || std::abs(stickY) > STICK_DEADZONE) {
        focusOn = false;
        keysInUse = false;
    }
    byPhone = arrowByPhone;   // a page the arrow turns
    const int padScroll = stepFocus(now);
    byPhone = false;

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
    if (!pressing && padScroll != 0 && screenUp() && panel->scrollArea(area)) {
        /* The d-pad, with no control left that way: wherever the selector is. */
        if (padScroll > 0 && area.moreBelow) dir = 1;
        if (padScroll < 0 && area.moreAbove) dir = -1;
    } else if (!pressing && push != 0.0f && screenUp() && panel->scrollArea(area) &&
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
     * does not turn the page under it; then again while it is held there.
     * Not in a game, whose Prev and Next are not pages. */
    const float pushX = axis(stickX);
    int side = 0;
    if (!pressing && pushX < 0.0f && cursorX <= 0.0f) side = -1;
    if (!pressing && pushX > 0.0f && cursorX >= FRAME_W - 1) side = 1;
    if (side != edgeSide) {
        edgeSide = side;
        edgeNextMs = now + EDGE_DWELL_MS;
    } else if (side != 0 && now >= edgeNextMs) {
        if (!HostRuntime::gameUp()) pressPager(side > 0, now);
        edgeNextMs = now + EDGE_REPEAT_MS;
    }
}

/* The scripted tap in progress at `now`, if any. */
const ScriptedTap* scriptedTap(uint32_t now) {
    for (int i = 0; i < tapCount; ++i) {
        if (taps[i].drag) continue;
        if (now >= taps[i].atMs && now < taps[i].atMs + taps[i].holdMs) return &taps[i];
    }
    return nullptr;
}

/* The finger on the glass: a scripted drag in progress, else the mouse. */
HostSwipe::Point finger(uint32_t now) {
    HostSwipe::Point f;
    for (int i = 0; i < tapCount; ++i) {
        const ScriptedTap& t = taps[i];
        if (!t.drag || now < t.atMs || now >= t.atMs + t.holdMs) continue;
        const long along = static_cast<long>(now - t.atMs);
        const long span = t.holdMs > 1 ? static_cast<long>(t.holdMs - 1) : 1;
        f.down = true;
        f.x = static_cast<int16_t>(t.x + (t.x2 - t.x) * along / span);
        f.y = static_cast<int16_t>(t.y + (t.y2 - t.y) * along / span);
        return f;
    }
    if (mouseDown) {
        f.down = true;
        f.x = static_cast<int16_t>(mouseX < 0 ? 0 : (mouseX >= FRAME_W ? FRAME_W - 1 : mouseX));
        f.y = static_cast<int16_t>(mouseY < 0 ? 0 : (mouseY >= FRAME_H ? FRAME_H - 1 : mouseY));
    }
    return f;
}

/* Where the screen's Prev and Next are, if it has both and is awake, and is
 * not a game. */
HostSwipe::Pager pagerNow() {
    HostSwipe::Pager p;
    if (!panel || panel->asleep()) return p;
    p.shown = panel->pagerTarget(false, p.prevX, p.prevY) &&
              panel->pagerTarget(true, p.nextX, p.nextY);
    return HostSwipe::outsideGames(HostRuntime::gameUp(), p);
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

/* A logical pixel of the panel's frame, as drawn. */
uint16_t framePixel(int x, int y) {
    if (!panel) return 0;
    const int d = panel->frameScale() < 1 ? 1 : panel->frameScale();
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= FRAME_W) x = FRAME_W - 1;
    if (y >= FRAME_H) y = FRAME_H - 1;
    return panel->frame()[static_cast<size_t>(y) * d * FRAME_W * d + static_cast<size_t>(x) * d];
}

/* The ring's corners and tones for the selected control, by the firmware's
 * rules (AppRuntimeSelector.cpp's ringTones()): a control against its fill,
 * its outline and either ground; a glyph against the ground it sits on and
 * its ink. Worked out again only when what it depends on changed. */
void ringLook(Overlay& o) {
    struct Key {
        HostFocus::Box box;
        int16_t radius;
        uint16_t fill, outline, sampled;
        bool drawn, header;
        uint8_t theme;
        bool operator==(const Key& k) const {
            return box.same(k.box) && radius == k.radius && fill == k.fill && outline == k.outline &&
                   sampled == k.sampled && drawn == k.drawn && header == k.header && theme == k.theme;
        }
    };
    static Key last{};
    static bool known = false;
    static Overlay cached;
    const HostFocus::Box& b = o.box;
    const bool header = focusLook.header;
    /* The ground under a header glyph's ring, or a tab's own fill: read off
     * the frame where the ring will sit, or just inside. */
    const uint16_t sampled = focusLook.drawn ? 0
                             : header        ? framePixel(b.x0 - 1, b.y0 - 1)
                                             : framePixel(b.x0 + 2, (b.y0 + b.y1) / 2);
    const Key key{b, focusLook.radius, focusLook.fill, focusLook.outline, sampled, focusLook.drawn, header,
                  static_cast<uint8_t>(Ui::currentTheme())};
    if (!(known && key == last)) {
        const RingColour::Theme theme{Ui::accent(), Ui::warning(), Ui::success(), Ui::error(),
                                      Ui::text(),   Ui::barText(), Ui::bg()};
        RingColour::Tones tones{};
        const bool rounds = Ui::cornerRadius() > 0;
        cached.around = false;
        if (focusLook.drawn) {
            tones = RingColour::forControl(theme, focusLook.fill, focusLook.outline, Ui::bg(), Ui::surface());
            cached.radius = focusLook.radius;
        } else if (header) {
            /* The glyph is drawn in whichever ink the header's ground takes;
             * the player's name is a button, and the ring runs beside its
             * outline with its corners. */
            const uint16_t ink = focusLook.edged ? focusLook.outline
                                 : RingColour::contrast(Ui::text(), sampled) >= RingColour::contrast(Ui::barText(), sampled)
                                     ? Ui::text()
                                     : Ui::barText();
            tones = RingColour::forGlyph(theme, sampled, ink);
            cached.radius = focusLook.edged ? focusLook.radius : rounds ? 4 : 0;
            cached.around = true;
        } else {
            tones = RingColour::forGlyph(theme, sampled, Ui::text());
            cached.radius = rounds ? Ui::cornerRadius() : 0;
        }
        cached.ring = tones.ring;
        cached.keyline = tones.keyline;
        last = key;
        known = true;
    }
    o.radius = cached.radius;
    o.around = cached.around;
    o.ring = cached.ring;
    o.keyline = cached.keyline;
}

}   // namespace

void setFrame(int frameW, int frameH, int scale) {
    FRAME_W = frameW;
    FRAME_H = frameH;
    uiScale = scale < 1 ? 1 : scale;
    swipe.setFrame(FRAME_W, FRAME_H);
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
    wakePulseFrom(now);
    return true;
}

bool forTheCard(bool worksCard) { return HostPhones::noteLocalInput(worksCard) && !panelAsleep(); }

/* M, R2 and L2: the header's gear, padlock and speaker, wherever the screen
 * has drawn them -- top bar or launcher header -- and nothing where it has
 * not (TFT_eSPI::iconTarget()). */
void pressIcon(TFT_eSPI::Icon icon, uint32_t now) {
    int16_t x = 0, y = 0;
    if (screenUp() && panel->iconTarget(icon, x, y)) tapAt(x, y);
}

/* M: the next tab on a screen that has tabs, wrapping round; Settings on one
 * that does not. */
void pressMenu(uint32_t now) {
    int16_t x = 0, y = 0;
    if (screenUp() && panel->nextTabTarget(x, y)) {
        tapAt(x, y);
        return;
    }
    pressIcon(TFT_eSPI::Icon::Settings, now);
}

void pressBack(uint32_t now) {
    int16_t x = 0, y = 0;
    if (HostPhones::back()) return;
    if (screenUp() && panel->backTarget(x, y)) {
        tapAt(x, y);
        return;
    }
    pressHome();   // a BOOT press, which is Home
}

void pressPager(bool next, uint32_t now) {
    int16_t x = 0, y = 0;
    pagedAtMs = now;
    if (!screenUp()) return;
    if (panel->pagerTarget(next, x, y) || (next && panel->pageOnTarget(x, y))) tapAt(x, y);
}

/* A control went down or up: do the job this console gives it
 * (HostControls.h). One with no job does nothing -- but it still wakes a
 * sleeping panel, as any press does. */
/* One of the four ways of an arrow went down or up. A press is told to the
 * selector as it happens, so it is one step even if it is let go before the
 * next service looks. */
static void holdArrow(Dir dir, bool down, bool& up, bool& downward, bool& left, bool& right) {
    bool& held = dir == Dir::Up ? up : dir == Dir::Down ? downward : dir == Dir::Left ? left : right;
    if (down) arrowByPhone = byPhone;
    if (down && !held) {
        arrowPressed(dir == Dir::Left ? -1 : dir == Dir::Right ? 1 : 0,
                     dir == Dir::Up ? -1 : dir == Dir::Down ? 1 : 0);
    }
    held = down;
}

void control(HostControls::Control c, bool down, uint32_t now) {
    using namespace HostControls;
    const Task task = assigned.taskOf(c);
    if (down && forTheCard(task == Press || task == CursorPress)) return;
    if (down && wakeInstead(now)) return;
    switch (task) {
        case Tab: if (down) pressMenu(now); return;
        case PageNext: if (down) pressPager(true, now); return;
        case PagePrev: if (down) pressPager(false, now); return;
        case Lock: if (down) pressIcon(TFT_eSPI::Icon::Lock, now); return;
        case Mute: if (down) pressIcon(TFT_eSPI::Icon::Mute, now); return;
        /* The button, or pressing the stick in -- the click a mouse-shaped
         * control invites. Both hold the finger down for as long as they are
         * held. */
        case Press: padTouch = down; aChanged(aKeysHeld() || scriptA); break;
        case CursorPress: padStickClick = down; aChanged(aKeysHeld() || scriptA); break;
        case Home: padHome = down; homeChanged(); break;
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
    if (down && forTheCard(true)) return;
    if (down && wakeInstead(now)) return;
    if (!assigned.is(HostControls::Move, HostControls::DPad)) return;
    holdArrow(dir, down, padUp, padDown, padLeft, padRight);
    cursorShownAtMs = now;
}

void key(Dir dir, bool down) { holdArrow(dir, down, keyUp, keyDown, keyLeft, keyRight); }

void fromPhone(bool phone) { byPhone = phone; }

void keyTouch(bool down) {
    if (byPhone) {
        holdA(phoneOk, down);
        return;
    }
    keyTouchHeld = down;
    aChanged(aKeysHeld() || scriptA);
}
void keyHome(bool down) {
    keyHomeHeld = down;
    homeChanged();
}
void showCursor(uint32_t now) { cursorShownAtMs = now; }

void stickAxis(uint8_t axis, int16_t value, uint32_t now) {
    watchStick(axis, value);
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
        keysInUse = false;
    }
}

void mouseMove(int x, int y) {
    mouseX = x;
    mouseY = y;
}

void parseScript() {
    const char* script = HostTestEnv::get("BRAINO_TAPS");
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
            if (!keyNamed(word, k)) break;
            p += keyUsed;
            unsigned long keyHold = defaultHold(k);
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
        int x2 = 0, y2 = 0;
        if (*p == '>') {
            int used2 = 0;
            if (std::sscanf(p + 1, "%d,%d%n", &x2, &y2, &used2) < 2) break;
            p += 1 + used2;
            t.drag = true;
            t.x2 = static_cast<int16_t>(x2);
            t.y2 = static_cast<int16_t>(y2);
        }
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

void scriptTap(int x, int y, uint32_t holdMs, uint32_t now) {
    /* Reuse a finished slot first, so a long-running driver never runs out. */
    int slot = -1;
    for (int i = 0; i < tapCount; ++i) {
        if (now >= taps[i].atMs + taps[i].holdMs) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (tapCount >= MAX_SCRIPT) return;
        slot = tapCount++;
    }
    taps[slot] = ScriptedTap{now, static_cast<int16_t>(x), static_cast<int16_t>(y), holdMs};
}

bool scriptKey(const char* name, uint32_t holdMs, uint32_t now) {
    Key k;
    if (!keyNamed(name, k)) return false;
    /* Keys already acted on and let go are dropped first, so a long-running
     * driver never runs out; scriptKeyNext moves back by as many. */
    int kept = 0;
    for (int i = 0; i < scriptKeyCount; ++i) {
        const ScriptKey& s = scriptKeys[i];
        if (i < scriptKeyNext && now >= s.atMs + s.holdMs) continue;
        scriptKeys[kept++] = s;
    }
    scriptKeyNext -= scriptKeyCount - kept;
    if (scriptKeyNext < 0) scriptKeyNext = 0;
    scriptKeyCount = kept;
    if (scriptKeyCount >= MAX_SCRIPT) return false;
    /* In time order among the keys still to come: step() acts on them by
     * walking the table from scriptKeyNext. */
    int at = scriptKeyCount;
    while (at > scriptKeyNext && scriptKeys[at - 1].atMs > now) {
        scriptKeys[at] = scriptKeys[at - 1];
        --at;
    }
    scriptKeys[at] = ScriptKey{now, holdMs ? holdMs : defaultHold(k), k};
    ++scriptKeyCount;
    return true;
}

void frameBegins(uint32_t now) {
    ++frameNo;
    /* A tap, Home and A go down one at a time, in the order they were made. */
    const HostFrameTaps::Taps* const queues[] = {&controlTaps, &homeTaps, &aButton, &phoneOk};
    /* What phones typed, answered or touched never goes down with one of
     * them: it waits while there are any, and they wait for one that is down
     * already. */
    bool pressed = false;
    for (const HostFrameTaps::Taps* q : queues) pressed = pressed || !q->idle();
    const bool phonesPress = HostPhones::frameBegins(now, pressed);
    const auto turn = [&queues, phonesPress](const HostFrameTaps::Taps& mine) {
        if (mine.waiting() == 0) return true;
        if (phonesPress) return false;
        for (const HostFrameTaps::Taps* other : queues) {
            if (other != &mine && other->unfinishedBefore(mine.nextOrder())) return false;
        }
        return true;
    };
    controlTaps.frameBegins(now, 0, turn(controlTaps));
    homeTaps.frameBegins(now, 0, turn(homeTaps));
    aButton.frameBegins(now, arrows.taken(), turn(aButton));
    phoneOk.frameBegins(now, arrows.taken(), turn(phoneOk));
}

bool step(uint32_t now) {
    stepCursor(now);
    while (scriptKeyNext < scriptKeyCount && now >= scriptKeys[scriptKeyNext].atMs) {
        ScriptKey& pressed = scriptKeys[scriptKeyNext++];
        const Key k = pressed.key;
        if (forTheCard(k == Key::Up || k == Key::Down || k == Key::Left || k == Key::Right || k == Key::A ||
                       k == Key::Back)) {
            pressed.holdMs = 0;   // nor is it held for anything below
            continue;
        }
        if (wakeInstead(now)) continue;
        /* An arrow and A are a press as their time comes, held or not by the
         * next step, and in the order the script has them. */
        if (k == Key::Up) arrowPressed(0, -1);
        if (k == Key::Down) arrowPressed(0, 1);
        if (k == Key::Left) arrowPressed(-1, 0);
        if (k == Key::Right) arrowPressed(1, 0);
        if (k == Key::A) {
            aChanged(aKeysHeld());   // the scripted A before it is let go
            aChanged(true);
        }
        if (k == Key::Prev || k == Key::Next) pressPager(k == Key::Next, now);
        if (k == Key::Menu) pressMenu(now);
        if (k == Key::Back) pressBack(now);
        if (k == Key::Home) pressHome();
        if (k == Key::Mute) pressIcon(TFT_eSPI::Icon::Mute, now);
        if (k == Key::Lock) pressIcon(TFT_eSPI::Icon::Lock, now);
    }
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
    aChanged(aKeysHeld() || scriptA);
    return quitHeldSinceMs != 0 && now - quitHeldSinceMs >= QUIT_HOLD_MS;
}

HostPlatform::Contact contact(uint32_t now) {
    HostPlatform::Contact c;
    /* Every poll, whatever else is pressing: the recogniser is told when the
     * finger lands and lifts, and answers the same when asked twice. */
    const HostSwipe::Point f = swipe.update(now, finger(now), pagerNow());
    if (swipe.turns() != swipeTurnsLogged) {
        swipeTurnsLogged = swipe.turns();
        std::printf("[host] swipe: %s page\n", swipe.lastTurn() > 0 ? "next" : "previous");
    }
    if (const ScriptedTap* t = scriptedTap(now)) {
        c.down = true;
        c.x = t->x;
        c.y = t->y;
    } else if (HostPhones::tap(now, c.x, c.y)) {
        c.down = true;   // typed, answered or touched on a phone: HostPhonesPress.cpp
        int16_t fx = 0, fy = 0;
        if (HostPhones::padFinger(fx, fy)) {
            /* The phone's touch pad: show where the finger is, as the
             * crosshair, so a player tracing on the television can see it.
             * The selector gives way, as it does to a real finger. */
            focusOn = false;
            focusShown = false;
            keysInUse = false;
            cursorX = fx;
            cursorY = fy;
            cursorShownAtMs = now;
        }
    } else if (controlTaps.down(c.x, c.y) &&
               (!controlTaps.fromPhone() || HostPhones::mayPress(now, c.x, c.y))) {
        c.down = true;   // Back, Tab, a page key: HostFrameTaps.h
    } else if (drag.active) {
        c.down = true;
        c.x = drag.x;
        c.y = static_cast<int16_t>(drag.y);
    } else if (f.down) {
        c.down = true;
        c.x = f.x;
        c.y = f.y;
    } else if (aButton.down() ||
               (phoneOk.down() && HostPhones::mayPress(now, static_cast<int16_t>(cursorX),
                                                       static_cast<int16_t>(cursorY)))) {
        c.down = true;
        c.x = static_cast<int16_t>(cursorX);
        c.y = static_cast<int16_t>(cursorY);
    }
    /* While the join card or a party game is up the press is theirs. */
    if (HostPhones::claims(now, c.down, c.x, c.y)) c.down = false;
    return c;
}

/* Whichever button this console gives Home (HostControls.h). A button pressed
 * while the panel sleeps is a BOOT press too (wakeInstead()). */
bool homeHeld(uint32_t now) { return wakePulse.on(now, frameNo) || homeTaps.down(); }

Overlay overlay(uint32_t now) {
    Overlay o;
    o.pressing = pressingNow();
    o.selector = focusOn && focusShown;
    if (o.selector) {
        o.box = focusBox;
        ringLook(o);
    }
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

/* The ring, as the firmware's selector draws it (AppRuntimeSelector.cpp's
 * selectorPaintRing()), at the real resolution:
 *  - on a control, the outline and the row inside it in the ring's colour and
 *    a keyline on the row inside that (on a very small control the outline
 *    alone and the keyline: RingColour::rows()), with its own corners. All of
 *    it inside the control, so a button keeps its shadow -- the old ring went
 *    two pixels outside, which is where Ui::drawButton() puts the shadow, and
 *    a selected button lost it.
 *  - round a header glyph, which has no outline of its own, two rows in the
 *    gap the header leaves round it; inside instead where that would run off
 *    the frame (Home, in the corner). */
int selectorSpans(const Overlay& o, int density, HostRing::Span* out, int max) {
    if (!o.selector) return 0;
    const int d = density < 1 ? 1 : density;
    const Rect field = selectorField();
    const int cx0 = field.x * d, cy0 = field.y * d;
    const int cx1 = (field.x + field.w) * d - 1, cy1 = (field.y + field.h) * d - 1;
    const uint16_t ring = o.pressing ? o.keyline : o.ring;
    const uint16_t key = o.pressing ? o.ring : o.keyline;
    const int x = o.box.x0, y = o.box.y0;
    const int w = o.box.x1 - o.box.x0 + 1, h = o.box.y1 - o.box.y0 + 1;
    const bool around = o.around && x >= 2 && y >= 2 && o.box.x1 + 2 < FRAME_W && o.box.y1 + 2 < FRAME_H;
    int n = 0;
    if (around) {
        const int r = o.radius > 0 ? o.radius + 2 : 0;
        return HostRing::outline((x - 2) * d, (y - 2) * d, (w + 4) * d, (h + 4) * d, r * d, 2 * d, ring,
                                 cx0, cy0, cx1, cy1, out, n, max);
    }
    const int in = RingColour::rows(w, h);   // the ring's rows, the keyline after them
    n = HostRing::outline(x * d, y * d, w * d, h * d, o.radius * d, in * d, ring, cx0, cy0, cx1, cy1, out, n,
                          max);
    if (w > 8 && h > 8) {
        const int r = o.radius > in ? o.radius - in : 0;
        n = HostRing::outline((x + in) * d, (y + in) * d, (w - 2 * in) * d, (h - 2 * in) * d, r * d, d, key, cx0,
                              cy0, cx1, cy1, out, n, max);
    }
    return n;
}

}   // namespace HostInput
