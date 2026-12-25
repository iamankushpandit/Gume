// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Board.h"
#include "DevicePose.h"
#include "ScreenOrientation.h"
#include "ScreenTurns.h"

#include "ui/Ui.h"

namespace {
uint16_t read16(File& file) {
    uint16_t result = file.read();
    result |= static_cast<uint16_t>(file.read()) << 8;
    return result;
}

uint32_t read32(File& file) {
    uint32_t result = file.read();
    result |= static_cast<uint32_t>(file.read()) << 8;
    result |= static_cast<uint32_t>(file.read()) << 16;
    result |= static_cast<uint32_t>(file.read()) << 24;
    return result;
}
}

TFT_eSPI& Board::display() {
    return tft_;
}

void Board::setDisplayRotation(uint8_t rotation) {
    displayRotation_ = rotation;
    tft_.setRotation(rotation);
    lastTouch_ = TouchPoint{};
}

uint8_t Board::displayRotation() const {
    return displayRotation_;
}

bool Board::drawBmp(const char* path, int16_t x, int16_t y, int16_t maxW, int16_t maxH) {
    if (!sdHold()) {
        return false;
    }
    /* One answer to every way out of here: the card is given back. */
    struct LetGo { ~LetGo() { Board::sdLetGo(); } } letGo;
    File bmp = SD.open(path, FILE_READ);
    if (!bmp) {
        return false;
    }

    if (read16(bmp) != 0x4D42) {
        bmp.close();
        return false;
    }
    (void)read32(bmp);
    (void)read32(bmp);
    const uint32_t imageOffset = read32(bmp);
    const uint32_t headerSize = read32(bmp);
    if (headerSize < 40) {
        bmp.close();
        return false;
    }

    int32_t bmpW = static_cast<int32_t>(read32(bmp));
    int32_t bmpH = static_cast<int32_t>(read32(bmp));
    if (read16(bmp) != 1) {
        bmp.close();
        return false;
    }
    const uint16_t depth = read16(bmp);
    const uint32_t compression = read32(bmp);
    if ((depth != 24 && depth != 16) || compression != 0 || bmpW <= 0 || bmpH == 0) {
        bmp.close();
        return false;
    }

    const bool flip = bmpH > 0;
    if (bmpH < 0) {
        bmpH = -bmpH;
    }
    const int16_t drawW = min<int32_t>(bmpW, maxW);
    const int16_t drawH = min<int32_t>(bmpH, maxH);
    const uint32_t rowSize = ((static_cast<uint32_t>(bmpW) * depth + 31) / 32) * 4;

    for (int16_t row = 0; row < drawH; ++row) {
        const uint32_t sourceRow = flip ? (bmpH - 1 - row) : row;
        bmp.seek(imageOffset + sourceRow * rowSize);
        for (int16_t col = 0; col < drawW; ++col) {
            uint16_t color = TFT_BLACK;
            if (depth == 24) {
                const uint8_t b = bmp.read();
                const uint8_t g = bmp.read();
                const uint8_t r = bmp.read();
                color = Ui::rgb(r, g, b);
            } else {
                color = read16(bmp);
            }
            const int16_t px = x + col;
            const int16_t py = y + row;
            if (px >= 0 && px < tft_.width() && py >= 0 && py < tft_.height()) {
                tft_.drawPixel(px, py, color);
            }
        }
    }

    bmp.close();
    return true;
}

/* The layout and the half-turn: how the panel is read. With the display's
 * other settings, kept here rather than in Board.cpp.
 *
 * With Auto on and a pose settled (autoRotating()), both answer from the
 * device's pose instead of the stored choice; the stored choice is left as it
 * was, for when Auto is turned off. Where the screen cannot turn at all
 * (ScreenTurns::possible() false: a television), both answer unflipped
 * landscape, and again the stored choice is left alone -- a Raspberry Pi
 * that kept Portrait from before its Settings lost the control is drawn
 * landscape without anything being written. ScreenOrientation::seen() is
 * the rule, pure and host-tested. */
namespace {
ScreenOrientation::Reading poseReading() {
    const DevicePose::Pose p = DevicePose::current();
    return {p == DevicePose::Pose::Portrait || p == DevicePose::Pose::PortraitFlipped,
            p == DevicePose::Pose::LandscapeFlipped || p == DevicePose::Pose::PortraitFlipped};
}
}  // namespace

bool Board::autoRotate() {
    if (!autoRotCached_) {
        cachedAutoRot_ = prefs_.getBool("autoRotate", true);
        autoRotCached_ = true;
    }
    return cachedAutoRot_;
}

/* Turning Auto off while the pose is deciding keeps the screen where it is:
 * the way the device is held now becomes the stored choice. That is what the
 * header's rotation lock means by "stop turning", and it is the same for
 * Settings (which then stores the position picked over it) and the serial
 * console, so the three cannot disagree about what Auto off leaves behind. */
void Board::setAutoRotate(bool on) {
    if (!on && autoRotating()) {
        const ScreenOrientation::Reading held = poseReading();
        setLayoutMode(held.portrait ? LayoutMode::Vertical : LayoutMode::Horizontal);
        setScreenFlipped(held.flipped);
    }
    prefs_.putBool("autoRotate", on);
    cachedAutoRot_ = on;
    autoRotCached_ = true;
}

bool Board::autoRotating() {
    return DevicePose::available() && autoRotate() &&
           DevicePose::current() != DevicePose::Pose::Unknown;
}

bool Board::storedPortrait() {
    if (!layoutCached_) {
        cachedLayout_ = prefs_.getUChar("layoutMode", static_cast<uint8_t>(LayoutMode::Horizontal));
        layoutCached_ = true;
    }
    return cachedLayout_ == static_cast<uint8_t>(LayoutMode::Vertical);
}

bool Board::storedFlipped() {
    if (!flipCached_) {
        cachedFlip_ = prefs_.getBool("screenFlip", false);
        flipCached_ = true;
    }
    return cachedFlip_;
}

Board::LayoutMode Board::layoutMode() {
    const bool pose = autoRotating();
    const ScreenOrientation::Reading seen = ScreenOrientation::seen(
        ScreenTurns::possible(), pose, pose ? poseReading() : ScreenOrientation::Reading{false, false},
        {storedPortrait(), false});
    return seen.portrait ? LayoutMode::Vertical : LayoutMode::Horizontal;
}

void Board::setLayoutMode(LayoutMode mode) {
    prefs_.putUChar("layoutMode", static_cast<uint8_t>(mode));
    cachedLayout_ = static_cast<uint8_t>(mode);
    layoutCached_ = true;
}

bool Board::screenFlipped() {
    const bool pose = autoRotating();
    return ScreenOrientation::seen(
               ScreenTurns::possible(), pose,
               pose ? poseReading() : ScreenOrientation::Reading{false, false},
               {false, storedFlipped()})
        .flipped;
}

void Board::setScreenFlipped(bool flipped) {
    prefs_.putBool("screenFlip", flipped);
    cachedFlip_ = flipped;
    flipCached_ = true;
}
