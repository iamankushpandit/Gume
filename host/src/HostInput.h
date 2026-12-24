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
#include "HostRingSpans.h"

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
/* Press the panel at frame (logical) pixels from `now`, for holdMs, as a
 * BRAINO_TAPS entry would: the host's @tap command (HostCommands.h). */
void scriptTap(int x, int y, uint32_t holdMs, uint32_t now);
/* Hold a key from `now`, as a BRAINO_TAPS key entry would and through the
 * same table: "up", "down", "left", "right", "a", "prev", "next", "menu",
 * "mute", "lock", "back", "home". holdMs 0 is that key's BRAINO_TAPS
 * default. The host's @key command (HostCommands.h). False for a name it
 * does not know. */
bool scriptKey(const char* name, uint32_t holdMs, uint32_t now);

/* The panel is asleep: a press only wakes it. Starts the wake pulse and
 * answers true when that is what this press is for. */
bool wakeInstead(uint32_t now);

/* A press on the console itself is the phones' join card's first, while one
 * is up (HostPhones::noteLocalInput()). `worksCard`: an arrow, the press or
 * Back, which the card's own buttons are worked with. True when putting the
 * card away was all the press did, and the caller does nothing else with it.
 * control(), dpad() and the scripted keys ask it themselves; a platform asks
 * it for its keyboard, whose keys a phone's share. With the panel asleep the
 * card goes and the press still wakes the panel. */
bool forTheCard(bool worksCard);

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
/* The keys handed over from here on are a phone's, until told otherwise: the
 * press one becomes is judged as it lands (HostPhones::mayPress()). */
void fromPhone(bool phone);
/* The pad or keyboard was used: show the crosshair for a while. */
void showCursor(uint32_t now);

/* A stick axis (0 left X, 1 left Y, 2 right X, 3 right Y) or a trigger. A
 * stick pushed well over is use of the console (HostPhones::noteLocalUse()). */
void stickAxis(uint8_t axis, int16_t value, uint32_t now);
void trigger(bool left, int16_t value, uint32_t now);

/* The mouse, in frame pixels: a finger on the glass. */
void mouseButton(bool down, int x, int y);
void mouseMove(int x, int y);

/* The screen's own buttons, pressed as a finger would. */
void pressPager(bool next, uint32_t now);
void pressMenu(uint32_t now);
/* Back: the screen's own Back or Cancel where it has one, else Home. */
void pressBack(uint32_t now);
void pressIcon(TFT_eSPI::Icon icon, uint32_t now);

/* A frame of the firmware's is about to begin: called once before each
 * loop(). The taps the host makes up (Back, Tab, a page key, a slider's
 * arrow), the BOOT press, a press of A and an arrow's repeat are all held for
 * whole frames, so a frame slower than their time cannot go past them
 * (HostFrameTaps.h). So is what phones type, answer and touch, which takes its
 * turn with them (HostPhones::frameBegins()). */
void frameBegins(uint32_t now);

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
    /* The ring's look: the control's own corner radius (logical pixels),
     * whether it goes round the outside (a header glyph, which has no
     * outline of its own to take) rather than on the control's outline and
     * the row inside it, and its two tones, measured as the firmware's are
     * (ui/RingColour.h). */
    int16_t radius = 0;
    bool around = false;
    uint16_t ring = 0, keyline = 0;   // RGB565
    bool cursor = false;      // the crosshair, at cursorX, cursorY
    int16_t cursorX = 0, cursorY = 0;

    bool sameRing(const Overlay& o) const {
        return selector == o.selector && pressing == o.pressing && box.same(o.box) &&
               radius == o.radius && around == o.around && ring == o.ring && keyline == o.keyline;
    }
};
Overlay overlay(uint32_t now);
/* The cursor where it is now, whether or not it is shown. */
void cursorAt(int& x, int& y);

/* The selector's ring as rectangles of real pixels (`density` real pixels a
 * logical one), each in one colour, cut to the field the selector may be
 * drawn in -- the whole frame, or with a notice up, all of it but the
 * notice's strip. Every renderer fills these and nothing else, so the
 * window, the DRM screen and a screenshot show the same ring. */
constexpr int MAX_RING_SPANS = 1024;
int selectorSpans(const Overlay& o, int density, HostRing::Span* out, int max);

}   // namespace HostInput
