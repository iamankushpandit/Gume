// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "../../src/hal/PlayAbilities.h"

/* Which console this is, and what is on its case.
 *
 * One card image serves a family of consoles that share a processor and
 * differ in what surrounds it: how many sticks, mostly. The kernel already
 * knows which one it booted on -- the device tree says so -- and each console
 * the image supports has a profile, a few lines of text in host/consoles/
 * that the image installs under /etc/braino/consoles/. This reads the one and
 * finds the other. HostControls.h then decides what each control is for.
 *
 * It is the handheld's counterpart of a board profile under include/boards/,
 * with one difference that matters: a board profile is chosen when the
 * firmware is compiled, and this is chosen when the console is switched on,
 * because the same image is on every card.
 *
 * Nothing here identifies a console beyond its model. The device tree's
 * `compatible` is the same on every unit of that model ever made, which is
 * what makes it fit to print in a log that may be pasted into an issue. */
namespace HostConsole {

/* Where the picture goes. A handheld has a panel of its own and a
 * television on HDMI borrows the picture; a box like the Raspberry Pi Zero 2 W
 * has nothing but HDMI, so the television IS the panel, and the firmware is
 * laid out on its mode. */
enum class Display { Panel, Hdmi };

/* Whether the Wi-Fi station stays joined. Always: the ESP32 boards' and the
 * handheld's behaviour. OnDemand: the station is started for the firmware's
 * own network work -- the time at start-up, the resync, the daily update
 * check -- and stopped again once that is done (src/hal/RadioDuty.h). */
enum class Wifi { Always, OnDemand };

/* `cards`: when games on a card are looked for (the owner's decisions of
 * 2026-12-21). Watch: while the launcher is up, so a card put in or taken
 * out is seen -- a handheld with a slot of its own for them. Start: once,
 * as Braino starts -- a console whose one card is the system's, which is
 * never taken out while it runs. None: never; this console takes no games
 * from outside. */
enum class Cards { Watch, Start, None };

struct Profile {
    std::string name;                   // "Anbernic RG40XX V"
    std::vector<std::string> match;     // device-tree compatible strings
    uint32_t controls = 0;              // HostControls::maskOf() of each control on the case
    /* `controls = attached`: nothing on the case. What is plugged in -- a USB
     * or Bluetooth gamepad, a keyboard, a TV remote -- brings the controls,
     * so every control a gamepad can have is given a job, as on a PC. */
    bool attached = false;
    Display display = Display::Panel;
    /* The largest mode used on HDMI. 1920x1080 by default -- the RG40XX V's
     * reason is two buffers of contiguous memory -- and a device's own
     * hardware limit where it has one. A box that can drive 3840x2160 says so
     * here and draws native 4K; nothing else changes. */
    uint16_t displayMaxW = 1920;
    uint16_t displayMaxH = 1080;
    Wifi wifi = Wifi::Always;
    /* Whether the radio can be an access point, for party mode's hotspot.
     * Said by the profile rather than probed, because probing means taking
     * the station down. */
    bool hotspot = false;
    /* `plays`: what the console's own controls do comfortably, for the games
     * that need it (PlayAbilities.h): drawing, dragging, quick-taps, typing,
     * or nothing after the `=`. Unsaid means all of them, as on a PC. A
     * console claims only what is practical: a handheld whose stick could
     * trace a letter does not claim drawing. */
    uint8_t plays = PlayAbilities::ALL;
    /* Unsaid means Watch, as on a PC, where the folder standing in for the
     * card is written to while Braino runs. */
    Cards cards = Cards::Watch;
};

enum class Source {
    Computer,   // no device tree, or a package that ships no profiles: every control
    Matched,    // this console's own profile
    Family,     // only its processor family's: the buttons the family shares, no stick
    Unknown,    // profiles exist and none fits: the least a console can have
};

/* Parse one profile. False, with `error` saying why, if it names a control
 * that does not exist, has a line that is not `key = value`, or lacks a name,
 * a match or any controls. A profile that is wrong must fail loudly: a typo
 * that quietly dropped a button would look like a console with fewer
 * buttons. */
bool parse(const std::string& text, Profile& out, std::string& error);

/* Choose among `profiles` for a console whose device tree lists
 * `compatible`, most specific first. The first of the console's strings that
 * any profile matches wins, as the kernel itself reads that list. Returns the
 * index, or -1. */
int choose(const std::vector<Profile>& profiles, const std::vector<std::string>& compatible);

/* The NUL-separated strings of /proc/device-tree/compatible. */
std::vector<std::string> splitCompatible(const std::string& blob);

/* Find this console's profile, once, and say which in the log.
 *   BRAINO_CONSOLE_PROFILE  a profile file to use outright, for trying one
 *                           console's controls on another or on a PC
 *   BRAINO_CONSOLE_DIR      where profiles are (default /etc/braino/consoles)
 *   BRAINO_DT_COMPATIBLE    the file to read in place of
 *                           /proc/device-tree/compatible */
const Profile& detect();
Source source();

}   // namespace HostConsole
