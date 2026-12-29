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
 * What party mode's games paint the television with: one opaque picture the
 * size of the screen, at its real resolution, drawn over the firmware's
 * frame while a party game is up (HostParty.cpp).
 *
 * Everything is placed in logical pixels -- the firmware's layout over the
 * UI scale, 480x270 at 1080p and 426x240 at 4K -- and drawn at the real
 * resolution, `unit` real pixels to one logical, so a game laid out once is
 * as sharp on a 4K television as on 720p. Text is FreeSans (HostText), the
 * size its capital letters stand in logical pixels; shapes have smooth
 * edges. Nothing reads the picture back: a game repaints what it changed.
 */

#include <cstdint>
#include <string>
#include <vector>

namespace HostStage {

/* Colours, ARGB. The dark theme's, so the stage looks like Braino. */
constexpr uint32_t GROUND = 0xFF10141C;
constexpr uint32_t BAND = 0xFF1B2230;
constexpr uint32_t CARD = 0xFF2A3446;
constexpr uint32_t INK = 0xFFEEF2F8;
constexpr uint32_t DIM = 0xFF9AA6B8;
constexpr uint32_t ACCENT = 0xFFF5B82E;
constexpr uint32_t GOOD = 0xFF3CC46A;
constexpr uint32_t BAD = 0xFFD8433A;
constexpr uint32_t NEXT = 0xFF4A9BF0;   // the clock while it runs to what comes next
constexpr uint32_t SEA = 0xFF173A5E;
constexpr uint32_t LAND = 0xFF4E8A4A;
constexpr uint32_t COAST = 0xFF2F5C2E;

/* One colour per seat, for pins, names and teams. */
uint32_t seatColour(int seat);

enum class Align : uint8_t { Left, Centre, Right };

/* Words as they were wrapped, and the size they came out at. */
struct Paragraph {
    std::vector<std::string> lines;
    float cap = 0, lead = 0;
    /* From the first line's baseline to the last's. */
    float depth() const { return lines.empty() ? 0 : (lines.size() - 1) * lead; }
};

class Canvas {
public:
    /* Sized in real pixels; `unit` real pixels to a logical one. */
    void resize(int realW, int realH, int unit);
    int realW() const { return w_; }
    int realH() const { return h_; }
    int unit() const { return unit_; }
    /* The logical size: what a game lays itself out against. */
    float width() const { return static_cast<float>(w_) / unit_; }
    float height() const { return static_cast<float>(h_) / unit_; }
    const uint32_t* pixels() const { return px_.data(); }
    std::vector<uint32_t>& raw() { return px_; }

    void clear(uint32_t c);
    void rect(float x, float y, float w, float h, uint32_t c);
    void roundRect(float x, float y, float w, float h, float r, uint32_t c);
    void disc(float cx, float cy, float r, uint32_t c);
    void ring(float cx, float cy, float r, float thick, uint32_t c);
    /* The part of that ring from twelve o'clock on, clockwise, `share` of it
     * (0..1), with round ends. */
    void arc(float cx, float cy, float r, float thick, float share, uint32_t c);
    /* A line `thick` logical pixels wide, with round ends. */
    void line(float x0, float y0, float x1, float y1, float thick, uint32_t c);
    /* A filled polygon, even-odd, from points in logical pixels. */
    void polygon(const float* xy, int points, uint32_t c);
    /* An outline round the same points. */
    void outline(const float* xy, int points, float thick, uint32_t c);

    /* Text with its baseline at y. `cap` is the capital's height in logical
     * pixels; text wider than maxW (when it is above 0) is made smaller
     * until it fits. Returns the width drawn, logical. */
    float text(float x, float y, const std::string& s, float cap, uint32_t c, Align align = Align::Left,
               float maxW = 0);
    float textWidth(const std::string& s, float cap) const;
    /* Words wrapped into lines no wider than maxW, from the baseline y, each
     * line `lead` logical pixels below the last.
     *
     * `maxLines` is how much room there is, and never how many words are
     * drawn: text that would need more lines is made smaller, lines and all,
     * until the whole of it stands in the height those lines had. It used to
     * stop at the last line, and a translation longer than the English lost
     * the end of a game's instructions. What is drawn under a paragraph is
     * placed from what this returns. */
    Paragraph paragraph(float x, float y, float maxW, const std::string& s, float cap, float lead, uint32_t c,
                        Align align = Align::Left, int maxLines = 0);
    /* The same, measured and not drawn. */
    Paragraph fit(const std::string& s, float maxW, float cap, float lead, int maxLines) const;

    /* A button: a filled rounded box with its label centred. */
    void button(float x, float y, float w, float h, const std::string& label, bool primary);

    /* A QR code's modules, dark on light, in a box of side `side`. */
    void qr(float x, float y, float side, int modules, const uint8_t* dark);

private:
    void blend(int x, int y, uint32_t c, int a);
    int capPx(float cap) const;
    std::vector<std::string> wrap(const std::string& s, float maxW, float cap) const;

    std::vector<uint32_t> px_;
    int w_ = 0, h_ = 0, unit_ = 1;
};

}   // namespace HostStage
