// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The card the phone link puts over the picture: a title, a QR code, and
 * lines of text under it, painted at the real resolution in FreeSans
 * (HostText), so it is as sharp on a 4K television as the rest of the
 * screen. Each line is made smaller until it fits rather than cut, since
 * the address and the password on it have to be read whole.
 */

#include "HostQr.h"

#include <cstdint>
#include <string>
#include <vector>

namespace HostPhonesCard {

/* Paints a card of w x h into px (resized to it). `unit` is the panel's UI
 * scale: text and margins are sized in logical pixels times it. Returns the
 * height actually used, so a caller can shrink the card to its contents.
 * `buttons`, if any, are a row along the bottom, the first the accent's;
 * their boxes go in `rects`, for the selector and for presses. A `second`
 * code goes beside the first, each captioned: the network, then the page,
 * for a hotspot that does not send phones to the page by itself. */
struct Rect { int x0, y0, x1, y1; };   // real pixels, from the card's top left

int paint(std::vector<uint32_t>& px, int w, int h, int unit, const std::string& title,
          const HostQr::Code* qr, const std::vector<std::string>& lines,
          const std::vector<std::string>& buttons = {}, std::vector<Rect>* rects = nullptr,
          const HostQr::Code* second = nullptr);

/* One line in a strip of w x h, for the party's state while a question is
 * up: the text as large as the strip's height allows, made smaller until
 * it fits its width. */
void badge(std::vector<uint32_t>& px, int w, int h, int unit, const std::string& line);


}   // namespace HostPhonesCard
