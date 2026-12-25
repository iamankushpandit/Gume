// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The one way out of the host program once the window is up. The main loop
 * reaches it when the user quits between frames, and delay() reaches it when
 * they quit while the firmware is waiting -- which is most of the time, since
 * the loop spends its spare frame time in delay(). Both used to tear down on
 * their own, and delay()'s copy forgot the Bluetooth reader: a std::thread
 * still joinable when statics are destroyed calls std::terminate, so closing
 * the window mid-wait ended in "terminate called without an active exception"
 * with the beacon left on the air. */
[[noreturn]] void hostExit(int code);

/* Serial input from somewhere other than standard input, a line or part of
 * one at a time, read exactly as typed bytes would be ("@..." lines included).
 * The web build's page and Node driver feed it; with BRAINO_STDIN=0 nothing
 * reads stdin at all. Defined in HostArduino.cpp. */
void hostSerialFeed(const char* text);

/* The whole program after the operating system has started it: the self
 * test, the window, the boot splash and the firmware's setup() and loop().
 * main() is only this on a desktop or a handheld; on Android the system
 * calls android_main() instead (host/android/src/AndroidMain.cpp), which
 * waits for its window and then calls the same function. */
int hostMain(int argc, char** argv);
