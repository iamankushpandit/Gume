// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Keyboards and television remotes, without a window system.
 *
 * On a whole-device image (BRAINO_HOST_DRM) SDL is started without video, and
 * SDL delivers keys only to a window -- so a USB keyboard plugged into the
 * Raspberry Pi Zero 2 W, or a television's remote arriving over HDMI-CEC,
 * would reach nothing. This reads them from the kernel's input devices
 * instead and hands each key to the same handler the desktop's SDL keys go
 * to, translated to the SDL key it is, so there is one keyboard map.
 *
 * Which devices: any that can send Enter or OK and the four arrows -- a
 * keyboard, a remote, a keypad. That leaves out a handheld's power key, its
 * volume keys and its joypad (which SDL already reads as a gamepad), so the
 * RG40XX V is unchanged. Devices are looked for again every two seconds, so
 * one plugged in later is found. Nothing is grabbed: acpid still sees the
 * power key.
 *
 * A remote over HDMI-CEC appears here only once the kernel's CEC adapter has
 * been told to follow (the image's init does it with cec-ctl); see
 * host/rpizero2w/README.md. */

#include <SDL.h>

namespace HostEvdevKeys {

/* Reads every key that arrived since the last call and passes each to
 * `onKey`. Cheap when nothing did. */
void poll(void (*onKey)(SDL_Keycode key, bool down));

/* The kernel key code's SDL key, or SDLK_UNKNOWN for one Braino has no use
 * for. A remote's OK, Back and Home are the keyboard's Enter, Escape and
 * Escape (Home is the BOOT key, which goes Home). */
SDL_Keycode translate(unsigned code);

}   // namespace HostEvdevKeys
