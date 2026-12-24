// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* What the d-pad's selector can land on, read off the panel as it is drawn
 * (see focusTargets() in TFT_eSPI.h). No screen knows about it: every control
 * worth selecting was drawn with a fill and an outline of one rectangle, which
 * is what Ui::drawButton() ends in. */

#include <TFT_eSPI.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "ui/LauncherLayout.h"   // how the button with the player's name looks
#include "ui/Stops.h"            // what the screen says about its board, and its page key

namespace {
/* Ui::BUTTON_SHADOW_DX and DY, the offset of the fill drawn before the button.
 * Not read from Ui.h: a little slack costs nothing, and a theme may change it. */
constexpr int32_t SHADOW_REACH = 4;
constexpr int32_t SMALLEST_CONTROL = 12;
constexpr int MIN_CARD_CONTROLS = 4;
constexpr int32_t ROUND_NAME_REACH = 24;   // from a round control to the middle of its name
}   // namespace

void TFT_eSPI::noteFocusFill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
    if (vpDatum_) {
        x += vpX_;
        y += vpY_;
    }
    const int32_t dx = focusFill_.x - x;
    const int32_t dy = focusFill_.y - y;
    const bool shadowed = focusFill_.w == w && focusFill_.h == h && dx > 0 && dx <= SHADOW_REACH &&
                          dy >= 0 && dy <= SHADOW_REACH;
    focusFill_ = FocusFill{x, y, w, h, shadowed, color};
}

void TFT_eSPI::noteFocusOutline(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t color) {
    if (vpDatum_) {
        x += vpX_;
        y += vpY_;
    }
    if (focusFill_.x != x || focusFill_.y != y || focusFill_.w != w || focusFill_.h != h) return;
    if (w < SMALLEST_CONTROL || h < SMALLEST_CONTROL) return;

    /* The part inside the clip: a row half scrolled out of its list can still
     * be chosen, and is pressed where it can be seen. */
    const int32_t ax0 = std::max(x, vpX_);
    const int32_t ay0 = std::max(y, vpY_);
    const int32_t ax1 = std::min(x + w - 1, vpX_ + vpW_ - 1);
    const int32_t ay1 = std::min(y + h - 1, vpY_ + vpH_ - 1);
    if (ax0 > ax1 || ay0 > ay1) return;
    const int32_t origin = vpDatum_ ? vpX_ : 0;
    const int32_t originY = vpDatum_ ? vpY_ : 0;
    int32_t fx0 = 0, fy0 = 0, fx1 = 0, fy1 = 0;
    if (!toFrame(ax0 - origin, ay0 - originY, fx0, fy0)) return;
    if (!toFrame(ax1 - origin, ay1 - originY, fx1, fy1)) return;

    FocusMark* slot = nullptr;
    for (FocusMark& m : focus_) {
        if (m.valid && m.x == x && m.y == y && m.w == w && m.h == h) {
            slot = &m;
            break;
        }
        if (!slot && !m.valid) slot = &m;
    }
    if (!slot) return;
    *slot = FocusMark{true, focusFill_.shadowed, x, y, w, h,
                      static_cast<int16_t>(std::min(fx0, fx1)), static_cast<int16_t>(std::min(fy0, fy1)),
                      static_cast<int16_t>(std::max(fx0, fx1)), static_cast<int16_t>(std::max(fy0, fy1))};
    /* How it looks, for the ring drawn round it (HostInput::selectorSpans()). */
    slot->radius = static_cast<int16_t>(r);
    slot->fill = focusFill_.color;
    slot->outline = color;
}

/* What a control says: the first words drawn inside it. For BRAINO_WALK_LOG,
 * and for the phone's remote, which types by pressing the key that says the
 * letter (HostPhonesType.cpp) and so needs it on every build. */
void TFT_eSPI::noteFocusLabel(const char* text, int32_t cx, int32_t cy) {
    if (vpDatum_) {
        cx += vpX_;
        cy += vpY_;
    }
    /* Words under the middle of a round control are its name, whatever is
     * inside it: a player's bubble holds one letter, and the name is below. */
    for (FocusMark& m : focus_) {
        if (!m.valid || m.w != m.h || 2 * m.radius + 1 < m.w) continue;
        const int32_t below = cy - (m.y + m.h);
        if (below <= 0 || below > ROUND_NAME_REACH || std::abs(cx - (m.x + m.w / 2)) > 2) continue;
        std::snprintf(m.label, sizeof(m.label), "%s", text);
        return;
    }
    FocusMark* in = nullptr;
    for (FocusMark& m : focus_) {
        if (!m.valid || cx < m.x || cx >= m.x + m.w || cy < m.y || cy >= m.y + m.h) continue;
        if (!in || m.w * m.h < in->w * in->h) in = &m;
    }
    if (in && in->label[0] == 0) std::snprintf(in->label, sizeof(in->label), "%s", text);
}

/* A fill over a control's middle has taken it away, unless the fill sits inside
 * the control: that is the control repainting its own contents. A launcher tile
 * does that on every page turn, and a label's background does it all the time. */
void TFT_eSPI::forgetFocusUnder(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (x <= slider_.x && y <= slider_.y && x + w >= slider_.x + slider_.w && y + h >= slider_.y + 8 && h > 8) {
        slider_ = SliderMark{};
    }
    for (FocusMark& m : focus_) {
        if (!m.valid) continue;
        const int32_t cx = m.x + m.w / 2;
        const int32_t cy = m.y + m.h / 2;
        if (cx < x || cx >= x + w || cy < y || cy >= y + h) continue;
        const bool inside = x >= m.x && y >= m.y && x + w <= m.x + m.w && y + h <= m.y + m.h;
        if (!inside) m.valid = false;
        else if (2 * w * h >= m.w * m.h) m.label[0] = 0;   // repainted whole: what it says comes next
    }
}

/* Ui::drawSlider()'s track, and the shorter fill over it that says how far. */
void TFT_eSPI::noteSliderFill(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r) {
    if (h != 8 || r != 4 || w < 1) return;
    if (vpDatum_) {
        x += vpX_;
        y += vpY_;
    }
    if (slider_.pending && x == slider_.x && y == slider_.y && w <= slider_.w) return;
    if (w < 60) return;
    slider_ = SliderMark{true, false, rotation_, x, y, w, 0};
}

void TFT_eSPI::noteSliderHandle(int32_t x, int32_t y, int32_t r) {
    if (vpDatum_) {
        x += vpX_;
        y += vpY_;
    }
    if (!slider_.pending || r != 10 || y != slider_.y + 4 || x < slider_.x || x > slider_.x + slider_.w) return;
    slider_.pending = false;
    slider_.valid = true;
    slider_.handle = x;
}

bool TFT_eSPI::slider(Slider& out) const {
    if (!slider_.valid || slider_.rot != rotation_ || (rotation_ & 1) == 0) return false;
    int16_t ax = 0, ay = 0, bx = 0, by = 0, hx = 0, hy = 0, fx = 0, tx = 0;
    logicalToFrame(slider_.x - 11, slider_.y + 4 - 13, ax, ay);
    logicalToFrame(slider_.x + slider_.w + 11, slider_.y + 4 + 13, bx, by);
    logicalToFrame(slider_.handle, slider_.y + 4, hx, hy);
    logicalToFrame(slider_.x, slider_.y, fx, hy);
    logicalToFrame(slider_.x + slider_.w, slider_.y, tx, hy);
    out = Slider{std::min(ax, bx), std::min(ay, by), std::max(ax, bx), std::max(ay, by),
                 std::min(fx, tx), std::max(fx, tx), hx};
    return true;
}

void TFT_eSPI::forgetFocus() {
    slider_ = SliderMark{};
    for (FocusMark& m : focus_) m.valid = false;
    focusFill_ = FocusFill{};
}

static const char* iconName(TFT_eSPI::Icon icon) {
    switch (icon) {
        case TFT_eSPI::Icon::Home: return "home";
        case TFT_eSPI::Icon::Profile: return "name";
        case TFT_eSPI::Icon::Lock: return "lock";
        case TFT_eSPI::Icon::Mute: return "speaker";
        case TFT_eSPI::Icon::Phone: return "phone";
        case TFT_eSPI::Icon::Rotate: return "rotate";
        case TFT_eSPI::Icon::Settings: return "gear";
    }
    return "";
}

int TFT_eSPI::focusTargets(FocusBox* out, int max) const {
    int count = 0;
    const int32_t quarter = frameW_ * frameH_ / 4;
    int buttons = 0, cards = 0;
    for (const FocusMark& m : focus_) {
        if (m.valid) ++(m.button ? buttons : cards);
    }
    /* A card is a fill and an outline with no button's shadow. It might be a
     * control -- Memory's cards, Cinnamon's pads, Ludo's seats -- or something
     * to look at, like a quiz's question box or Color Mix's two colours. Beside
     * buttons, one to three of them have always been the second kind, and a stop
     * on them would make the player press past the question to reach an answer.
     * Measured across every screen: the fourth card is where they become a grid
     * of controls. */
    const bool cardsAreControls = buttons == 0 || cards >= MIN_CARD_CONTROLS;
    for (const FocusMark& m : focus_) {
        if (!m.valid || count >= max) continue;
        /* The screen's own word about its board comes first: a quiet board
         * has no stops, whatever is drawn on it, and on a live one every
         * square is a stop however few are left. */
        const Ui::StopRule rule = Ui::stopRuleAt(static_cast<int16_t>(m.x + m.w / 2),
                                                 static_cast<int16_t>(m.y + m.h / 2));
        if (rule == Ui::StopRule::Quiet) continue;
        if (!m.button) {
            if (!cardsAreControls && rule != Ui::StopRule::Live) continue;
            /* Too big, or with a control inside it, it is the panel under them. */
            if (m.w * m.h > quarter) continue;
            bool holdsAnother = false;
            for (const FocusMark& o : focus_) {
                if (!o.valid || &o == &m) continue;
                /* Only a smaller card is held: of two drawn one inside the
                 * other -- a game's icon on its tile on the splash -- each has
                 * the other's centre, and neither was a stop (issue 179). */
                if (static_cast<int32_t>(o.w) * o.h >= static_cast<int32_t>(m.w) * m.h) continue;
                const int32_t cx = o.x + o.w / 2;
                const int32_t cy = o.y + o.h / 2;
                if (cx >= m.x && cx < m.x + m.w && cy >= m.y && cy < m.y + m.h) holdsAnother = true;
            }
            if (holdsAnother) continue;
        }
        out[count++] = FocusBox{m.fx0, m.fy0, m.fx1, m.fy1, false, m.label, m.radius, m.fill, m.outline, true};
    }
    /* Tabs are not drawn as a fill and an outline of one rectangle (see
     * Ui::drawTab: a rounded fill, a square foot, three edges), so they are
     * taken from the tab strip noteTabSquare() already follows for the M key.
     * Without this the d-pad could reach every control on Settings, Wi-Fi,
     * System Info and About but never the strip that moves between them. */
    for (const TabMark& t : tabs_) {
        if (!t.valid || t.rot != rotation_ || count >= max) continue;
        int16_t ax = 0, ay = 0, bx = 0, by = 0;
        logicalToFrame(t.x, t.top, ax, ay);
        logicalToFrame(t.x + t.w - 1, t.bottom - 1, bx, by);
        out[count++] = FocusBox{std::min(ax, bx), std::min(ay, by), std::max(ax, bx), std::max(ay, by), false, "tab"};
    }
    Slider s;
    if (count < max && slider(s)) out[count++] = FocusBox{s.x0, s.y0, s.x1, s.y1, false, "slider"};
    for (const Icon icon : {Icon::Home, Icon::Profile, Icon::Lock, Icon::Mute, Icon::Phone, Icon::Rotate, Icon::Settings}) {
        const IconTrack* t = iconTrack(icon);
        if (!t || count >= max) continue;
        /* The player's name is a button as wide as the name, not as the room
         * it may fill. */
        const bool button = icon == Icon::Profile;
        const int32_t x0 = button ? t->bx0 : t->x, y0 = button ? t->by0 : t->y;
        const int32_t x1 = button ? t->bx1 : t->x + t->w - 1, y1 = button ? t->by1 : t->y + t->h - 1;
        int16_t ax = 0, ay = 0, bx = 0, by = 0;
        logicalToFrame(x0, y0, ax, ay);
        logicalToFrame(x1, y1, bx, by);
        FocusBox& box = out[count++];
        box = FocusBox{std::min(ax, bx), std::min(ay, by), std::max(ax, bx), std::max(ay, by), true, iconName(icon)};
        if (button) {
            box.edged = true;
            box.radius = LauncherLayout::nameRadius();
            box.outline = LauncherLayout::nameOutline();
        }
    }
    return count;
}

bool TFT_eSPI::pageOnTarget(int16_t& fx, int16_t& fy) const {
    Rect r;
    if (!Ui::pageOn(r)) return false;
    logicalToFrame(r.x + r.w / 2, r.y + r.h / 2, fx, fy);
    return true;
}

bool TFT_eSPI::nextStopTarget(int16_t& fx, int16_t& fy) const {
    Rect r;
    if (!Ui::nextStop(r)) return false;
    logicalToFrame(r.x + r.w / 2, r.y + r.h / 2, fx, fy);
    return true;
}
