// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* What a press on the console means, with no window system in it: the d-pad's
 * selector, the crosshair, the job each control has on this console, the
 * scripted taps, and the one touch point all of it becomes for the firmware.
 *
 * It was the middle of HostPlatform.cpp, written against SDL's clock. Moved
 * here so that a platform with no SDL can run the same selector rather than
 * a copy of it. A platform translates its own events into the
 * calls below, calls step() once per service, reads contact() and
 * homeHeld(), and draws overlay() over the frame however it draws.
 *
 * Every time is the caller's milliseconds since start (SDL_GetTicks() on the
 * SDL build), passed in, so nothing here reads a clock of its own. Main
 * thread only. */

#include "HostControls.h"
#include "HostFocus.h"
#include "HostPlatform.h"

#include <cstdint>

#include <TFT_eSPI.h>

namespace HostInput {

/* A rectangle in the firmware's (logical) frame. */
struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
};

/* The frame the firmware lays out on, and the whole number of 320x240
 * canvases it holds (the cursor's speed and a list's scrolling are stated per
 * canvas pixel). Puts the cursor in the middle. */
void setFrame(int frameW, int frameH, int uiScale);
void attachPanel(TFT_eSPI* panel);

/* Ask which console this is (HostConsole) and give its controls their jobs,
 * saying so in the log. useControls() gives the jobs for a set of controls
 * named outright instead, for a platform that knows its own buttons. */
void adoptConsole();
void useControls(uint32_t controls);
const HostControls::Assignment& jobs();

/* Read BRAINO_TAPS. */
void parseScript();

/* The panel is asleep: a press only wakes it. Starts the wake pulse and
 * answers true when that is what this press is for. */
bool wakeInstead(uint32_t now);

/* A control on the case went down or up: do the job this console gives it. */
void control(HostControls::Control control, bool down, uint32_t now);

/* The two places a direction, a press and Home come from: the gamepad, whose
 * controls have jobs (dpad() checks the d-pad has the Move job), and the
 * keyboard's fixed keys. They are held separately and OR'd. */
enum class Source : uint8_t { Pad, Key };
enum class Dir : uint8_t { Up, Down, Left, Right };
void dpad(Dir dir, bool down, uint32_t now);
void key(Dir dir, bool down);
void keyTouch(bool down);
void keyHome(bool down);
/* The pad or keyboard was used: show the crosshair for a while. */
void showCursor(uint32_t now);

/* A stick axis (0 left X, 1 left Y, 2 right X, 3 right Y) or a trigger. */
void stickAxis(uint8_t axis, int16_t value, uint32_t now);
void trigger(bool left, int16_t value, uint32_t now);

/* The mouse, in frame pixels: a finger on the glass. */
void mouseButton(bool down, int x, int y);
void mouseMove(int x, int y);

/* The screen's own buttons, pressed as a finger would. */
void pressPager(bool next, uint32_t now);
void pressMenu(uint32_t now);
void pressIcon(TFT_eSPI::Icon icon, uint32_t now);

/* Once per service: the cursor, the selector, a list being dragged, the
 * scripted keys. True once the restart hold has been held long enough. */
bool step(uint32_t now);

HostPlatform::Contact contact(uint32_t now);
bool homeHeld(uint32_t now);

/* What to draw over the frame. */
struct Overlay {
    bool pressing = false;
    bool selector = false;    // the ring, round `box`
    HostFocus::Box box;
    bool cursor = false;      // the crosshair, at cursorX, cursorY
    int16_t cursorX = 0, cursorY = 0;
};
Overlay overlay(uint32_t now);
/* The cursor where it is now, whether or not it is shown. */
void cursorAt(int& x, int& y);

/* The ring's outer rectangle, kept on the screen. */
Rect selectorRect();
/* The parts of `in` inside the field the selector may be drawn in -- the
 * whole frame, or with a notice up, all of it but the notice's strip. */
int inSelectorField(const Rect* in, int count, Rect* out);
/* An outline one pixel thick, as its four edges, cut to that field. */
int outlineInField(const Rect& r, Rect out[4]);

}   // namespace HostInput
