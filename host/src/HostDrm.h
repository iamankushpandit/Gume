// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The panel without a window system: two dumb buffers on the kernel's own
 * display driver, flipped on vertical blank. Built only with BRAINO_HOST_DRM,
 * for a whole-device image that has no GPU driver, no Mesa and no X or
 * Wayland -- the RG40XX V's Buildroot image (host/rg40xxv). Braino draws at
 * the panel's own mode (HostPlatform's findPanel()), so on the panel the
 * frame is copied 1:1; a television that came along later gets it at a whole
 * scale. Either is a few hundred thousand pixel writes a frame, which a
 * Cortex-A53 does without noticing.
 *
 * Only the kernel's DRM ioctls are used, not libdrm, so the image carries no
 * library for it. */

#include <cstdint>

namespace HostDrm {

/* Opens the first DRM card with a connected output and shows a black frame on
 * it: an HDMI screen if one is plugged in, otherwise the built-in panel. False
 * if there is none; the caller then has no screen at all.
 *
 * With BRAINO_DISPLAY=none in the environment it opens nothing: the frames
 * are drawn into memory at 640x480, as if a television had that mode, and no
 * output ever changes. Only the Raspberry Pis' boot check in QEMU sets it
 * (tools/pi_qemu_smoke.sh), where there is no display the kernel can drive. */
bool begin();
void shutdown();

/* The current output's mode, in pixels. */
int width();
int height();

/* The built-in panel's mode, whatever is showing: the size the firmware is
 * laid out on for the whole run. A television plugged in before power-on
 * does not change it, so unplugging one finds the frame the panel's size. */
int panelWidth();
int panelHeight();

/* Whether the built-in panel is what is showing -- false while a television
 * has the picture. HostScreenPower keeps the panel's lamp off meanwhile. */
bool panelShown();

/* True when a screen was plugged in or unplugged since the last call and the
 * picture has moved: width() and height() may differ, and both buffers are
 * black. The caller redraws everything. Cheap enough to ask every frame.
 * A television is used in its preferred mode up to 1920x1080 (the largest
 * progressive mode under that otherwise), and only if that mode holds the
 * panel's frame; anything else stays on the panel. */
bool outputChanged();

/* The buffer to draw the next frame into, XRGB8888, `stride` pixels a row.
 * It is the one not on the screen, and the previous flip has completed. */
uint32_t* backBuffer(int& stride);

/* Puts the back buffer on the screen at the next vertical blank. */
void flip();

/* Switches the output off -- the CRTC, and with it the panel and the display
 * engine -- while Braino sleeps, and back on with the newest frame. Frames
 * drawn while it is off are kept, not shown, and a screen plugged in or out
 * meanwhile is noticed once it is back on. */
void setPower(bool on);

}   // namespace HostDrm
