// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "AppRuntime.h"

#include <stdlib.h>
#include <string.h>

#include "AppVersion.h"
#include "hal/Clock.h"
#include "hal/ScreenTurns.h"
#include "hal/Watchdog.h"
#include "ui/Lang.h"
#include "ui/LangText.h"
#include "ui/LauncherLayout.h"
#include "ui/Stops.h"

namespace {
void drawCenteredFitted(Ui::Renderer& tft, const char* text, int16_t cx,
                        int16_t y, int16_t maxW, uint8_t font) {
    tft.drawString(Ui::fitted(tft, text != nullptr ? text : "", maxW, font),
                   cx, y, font);
}

/* The footer sentence, in descending lengths.
 *
 * Two different things chop a line here, and they look different on the panel,
 * which is what makes them worth separating:
 *
 *  - Ui::fitted() truncates and ends in a '.'. Right for a name in a row,
 *    wrong for a sentence -- it reads as a shorter, half-finished statement.
 *  - TFT_eSPI drops characters outright once x reaches the viewport's right
 *    edge (drawChar: `if (xd >= _vpW) return`). No mark, no ellipsis, cut
 *    mid-word. **The mock-up generator cannot reproduce this**: it draws with
 *    PIL, which has no clip and no shared font metrics, so docs/screens shows
 *    the sentence whole while the device shows it cut.
 *
 * So the footer never trusts a width: it takes the longest wording that
 * measures whole against the live panel, and drawSentence() below wraps and
 * clamps whatever it is given. */
const char* const LOCK_FOOTERS[] = {
    Lang::key("Nothing under here can be touched yet"),
    Lang::key("Nothing under here can be touched"),
    Lang::key("Nothing below can be touched"),
    Lang::key("Nothing below is live"),
};

/* In English: the caller translates it, and logs it as it is. */
const char* lockFooterText(Ui::Renderer& tft, int16_t maxW, uint8_t font) {
    const size_t count = sizeof(LOCK_FOOTERS) / sizeof(LOCK_FOOTERS[0]);
    for (size_t i = 0; i < count; ++i) {
        if (tft.textWidth(Lang::tr(LOCK_FOOTERS[i]), font) <= maxW) {
            return LOCK_FOOTERS[i];
        }
    }
    return LOCK_FOOTERS[count - 1];
}

constexpr int16_t GLCD_FONT_H = 8;

/* Inset of the battery badge from the panel's right edge. */
constexpr int16_t HEADER_PAD = 10;

int16_t lockFooterY(Ui::Renderer& tft) {
    constexpr int16_t BOTTOM_PAD = 8;
    return static_cast<int16_t>(tft.height() - BOTTOM_PAD - GLCD_FONT_H);
}

/* Draw a whole sentence centred on cx, wrapped onto a second line at a word
 * break if it does not fit, with both lines clamped inside the panel. Nothing
 * is ever truncated and nothing is ever handed to the driver wider than the
 * space it has, so neither of the two chops above can happen. */
void drawSentence(Ui::Renderer& tft, const char* text, int16_t cx, int16_t y,
                  int16_t maxW, uint8_t font) {
    if (text == nullptr || text[0] == '\0') {
        return;
    }
    const int16_t panelW = static_cast<int16_t>(tft.width());
    tft.setTextDatum(TL_DATUM);

    auto drawClamped = [&](const char* line, int16_t lineY) {
        const int16_t w = tft.textWidth(line, font);
        int16_t x = static_cast<int16_t>(cx - w / 2);
        if (x < 2) x = 2;
        if (x + w > panelW - 2) x = static_cast<int16_t>(max<int16_t>(2, panelW - 2 - w));
        tft.drawString(line, x, lineY, font);
    };

    if (tft.textWidth(text, font) <= maxW) {
        drawClamped(text, y);
        return;
    }

    /* Split at the word break closest to the middle, so neither line is a
     * stub. If there is no break at all -- a single long word -- it is drawn
     * clamped and left alone: hyphenating a word is a bigger lie than a
     * narrow margin. */
    const size_t len = strlen(text);
    size_t best = 0;
    for (size_t i = 0; i < len; ++i) {
        if (text[i] == ' ' &&
            (best == 0 || labs(static_cast<long>(i) - static_cast<long>(len / 2)) <
                          labs(static_cast<long>(best) - static_cast<long>(len / 2)))) {
            best = i;
        }
    }
    if (best == 0) {
        drawClamped(text, y);
        return;
    }

    char first[64];
    char second[64];
    LangText::copy(first, min<size_t>(best + 1, sizeof(first)), text);
    LangText::copy(second, sizeof(second), text + best + 1);

    drawClamped(first, static_cast<int16_t>(y - Lang::lineHeight(font) - 2));
    drawClamped(second, y);
}

/* THE WHOLE STACK, IN ONE PLACE, EVENLY SPACED.
 *
 * Top down: the mark, the clock, "Locked" (with the hint under it on a panel
 * 300 or more tall), the button (with its bar under it), and the footer 8px
 * from the bottom edge. The gap above the mark and every gap between those
 * five is the same, so nothing on the screen sits closer to one neighbour
 * than another.
 *
 * The mark is the largest that leaves those gaps at least MIN_GAP: the whole
 * badge on a tall panel, the mid-size one on the 2.8- and 4-inch boards, the
 * wordmark only where neither fits. The clock is sized from the mark -- no
 * wider than twice it, never under 150 -- because a six-card clock is several
 * times a mark's area at the same height. Measured for the tight case,
 * landscape at 240 tall: gaps of 9, mid-size badge 9..73, clock 82..110,
 * "Locked" 119..145, button 154..194, bar 202..212, footer 224. */
struct LockLayout {
    Ui::Logo mark;
    int16_t markCy;
    int16_t clockTop;
    int16_t clockW;
    int16_t lockedY;
    int16_t hintY;        // -1: not drawn
    Rect button;
    Rect bar;
    int16_t footerY;
};

LockLayout lockLayout(int16_t w, int16_t h) {
    constexpr int16_t MIN_GAP = 6;
    constexpr int16_t CLOCK_FLOOR_W = 150;
    LockLayout l{};
    const bool tall = h >= 300;
    l.footerY = static_cast<int16_t>(h - 8 - GLCD_FONT_H);
    const int16_t bw = min<int16_t>(200, static_cast<int16_t>(w - 48));
    const int16_t bh = tall ? 58 : 40;
    const int16_t lockedH = static_cast<int16_t>(26 + (tall ? 16 : 0));
    const int16_t buttonH = static_cast<int16_t>(bh + 8 + 10);
    int16_t markH = 0, clockH = 0, gap = MIN_GAP;
    static const Ui::Logo MARKS[] = {Ui::Logo::Badge, Ui::Logo::BadgeMid, Ui::Logo::Word};
    for (Ui::Logo m : MARKS) {
        l.mark = m;
        markH = Ui::logoHeight(m);
        l.clockW = max<int16_t>(CLOCK_FLOOR_W, min<int16_t>(
            static_cast<int16_t>(Ui::logoWidth(m) * 2), min<int16_t>(static_cast<int16_t>(w - 40), 300)));
        clockH = static_cast<int16_t>(l.clockW * 100 / 540);   // FlipClock: 5.4 heights wide
        const int16_t content = static_cast<int16_t>(markH + clockH + lockedH + buttonH + GLCD_FONT_H);
        gap = static_cast<int16_t>((h - 8 - content) / 5);
        if (gap >= MIN_GAP) break;
    }
    if (gap < MIN_GAP) gap = MIN_GAP;
    int16_t y = gap;
    l.markCy = static_cast<int16_t>(y + markH / 2);
    y = static_cast<int16_t>(y + markH + gap);
    l.clockTop = y;
    y = static_cast<int16_t>(y + clockH + gap);
    l.lockedY = y;
    l.hintY = tall ? static_cast<int16_t>(y + 28) : static_cast<int16_t>(-1);
    y = static_cast<int16_t>(y + lockedH + gap);
    l.button = Rect{static_cast<int16_t>((w - bw) / 2), y, bw, bh};
    l.bar = Rect{l.button.x, static_cast<int16_t>(y + bh + 8), bw, 10};
    return l;
}
}

/*
 * The wake lock: an accidental-touch guard between the screen saver or panel
 * sleep and whatever screen was underneath.
 *
 * The problem it solves is not security. A console in a bag or a coat pocket
 * gets pressed constantly, and a single stray press used to dismiss the saver
 * and land straight on a live screen -- mid-game, or on Settings.
 * The runtime suppressed the *next* press after that, which never helped:
 * the press that dismissed the saver was itself the unintended one.
 *
 * It is deliberately NOT a PIN. The admin PIN guards the admin profile and is
 * asked every time; this screen neither grants nor revokes admin, and unlocking
 * returns to exactly the screen and profile that were up before.
 *
 * No rotation is applied on the way in. The lock lays itself out against the
 * live tft.width()/height(), so it is correct in whichever orientation the
 * panel already happens to be in, and resumeUnderlyingScreen() applies the
 * screen's own rotation on the way out. Rotating twice for a screen that is
 * up for a second would cost two full repaints and a visible flash.
 */

Rect BrainoApp::activeLockRect() {
    /* The launcher draws no top bar, so it carries the button on its own
     * header instead. Both rects come from LauncherLayout, which is also where
     * the drawing reads them from. */
    if (activeGame_ == &launcher_) {
        return LauncherLayout::lockRect(board_.layoutMode(), renderer_.width());
    }
    Rect lock{}, speaker{};
    if (activeGame_ != nullptr && activeGame_->headerControls(static_cast<int16_t>(renderer_.width()),
                                                              static_cast<int16_t>(renderer_.height()),
                                                              lock, speaker)) {
        return lock;
    }
    return LauncherLayout::topBarLockRect(static_cast<int16_t>(renderer_.width()));
}

Rect BrainoApp::activeSpeakerRect() {
    if (activeGame_ == &launcher_) {
        return LauncherLayout::speakerRect(board_.layoutMode(), renderer_.width());
    }
    Rect lock{}, speaker{};
    if (activeGame_ != nullptr && activeGame_->headerControls(static_cast<int16_t>(renderer_.width()),
                                                              static_cast<int16_t>(renderer_.height()),
                                                              lock, speaker)) {
        return speaker;
    }
    return LauncherLayout::topBarSpeakerRect(static_cast<int16_t>(renderer_.width()));
}

Rect BrainoApp::activePhoneRect() {
    const int16_t w = static_cast<int16_t>(renderer_.width());
    if (activeGame_ == &launcher_) return LauncherLayout::phoneRect(board_.layoutMode(), w);
    Rect lock{}, speaker{};
    if (activeGame_ != nullptr &&
        activeGame_->headerControls(w, static_cast<int16_t>(renderer_.height()), lock, speaker)) {
        Rect phone{};
        activeGame_->headerPhone(w, static_cast<int16_t>(renderer_.height()), phone);
        return phone;
    }
    return LauncherLayout::topBarPhoneRect(w);
}

Rect BrainoApp::activeRotateRect() {
    const int16_t w = static_cast<int16_t>(renderer_.width());
    if (activeGame_ == &launcher_) return LauncherLayout::rotateRect(board_.layoutMode(), w);
    Rect lock{}, speaker{};
    if (activeGame_ != nullptr &&
        activeGame_->headerControls(w, static_cast<int16_t>(renderer_.height()), lock, speaker)) {
        Rect rotate{};
        activeGame_->headerRotate(w, static_cast<int16_t>(renderer_.height()), rotate);
        return rotate;
    }
    return LauncherLayout::topBarRotateRect(w);
}

/* THE ROTATION LOCK IS AUTO, NOT A SECOND SETTING, and like Mute it is not
 * the administrator's alone: which way up a tablet stays is a question for
 * whoever is holding it, and it is no more than Settings' Auto, which the
 * lock turns off and on. Off holds the screen where it is now
 * (Board::setAutoRotate()); on hands it back to the pose, and followPose()
 * turns it on the next frame if the device has been turned meanwhile.
 *
 * Nothing on the screen moves on a lock, so only the header is asked for:
 * the glyph is all that changed. */
void BrainoApp::toggleRotationLock() {
    const bool on = !board_.autoRotate();
    board_.setAutoRotate(on);
    board_.playSound(Sound::Select);
    requestChromeRender();
}

/* MUTE IS NOT ADMIN-ONLY, and that is deliberate.
 *
 * Every other route to this setting is: Settings is the admin's alone
 * (APP_CAP_ADMIN_ONLY). But the reason sound is a device setting rather
 * than a per-profile one is already written down -- "the speaker belongs to
 * whoever is in the room" -- and the room is exactly who needs this. A parent
 * on a phone call, a young player on a bus, a sibling asleep: none of them has the
 * PIN to hand, and the alternative to a tap is taking the console away.
 *
 * It is also the safest thing on the device to give away. It changes nothing
 * a player could not change by turning the volume down to nothing, it is
 * instantly and obviously reversible by the same tap, and its state is on
 * screen. Do not gate it later without saying what threat that answers. */
void BrainoApp::toggleMute() {
    const bool on = !board_.soundEnabled();
    board_.setSoundEnabled(on);
    /* Unmuting says so out loud -- the same reasoning as the Settings switch:
     * a silence control whose only feedback is its own glyph leaves you
     * pressing it twice to find out which way round it is. Muting is silent,
     * obviously, and the RGB pulse is not gated so it still answers. */
    if (on) {
        board_.playSound(Sound::Select);
    } else {
        board_.pulseRgb(120, 120, 130, 220);
    }
    /* The glyph changed and nothing else did: an eighth of the panel, not all
     * of it. This is the invalidation rule's whole point. */
    requestChromeRender();
}

/* The deliberate way in. Everything else here is reached by a timeout; this is
 * reached by a young player, a parent or a bag being packed. */
void BrainoApp::lockAndSleepNow() {
    board_.beepOk();
    lockOnWake_ = true;
#if GUME_HAS_NAV_KEYS
    sel_.lockPressed = sel_.on && sel_.sel.header;
#endif
    /* The finger that pressed Lock is still on the panel. Without this the
     * Asleep branch takes that same contact as the press that wakes it, and
     * the screen lights again before it has gone dark. Cleared on release. */
    touchSwallow_.change();
    enterSleep();
}

/* Both rects come from lockLayout(), which states the whole stack. */
Rect BrainoApp::lockButtonRect() {
    return lockLayout(static_cast<int16_t>(renderer_.width()),
                      static_cast<int16_t>(renderer_.height())).button;
}

Rect BrainoApp::lockProgressRect() {
    return lockLayout(static_cast<int16_t>(renderer_.width()),
                      static_cast<int16_t>(renderer_.height())).bar;
}

/* A screen that cannot turn is a television's (hal/ScreenTurns.h). */
uint32_t BrainoApp::lockHoldMs() { return ScreenTurns::possible() ? LOCK_HOLD_MS : 0; }

uint8_t BrainoApp::lockProgressPercent(uint32_t nowMs) const {
    if (!lockHolding_) return 0;
    const uint32_t held = nowMs - lockHoldStartMs_;
    if (held >= lockHoldMs()) return 100;
    return static_cast<uint8_t>(held * 100UL / LOCK_HOLD_MS);
}

void BrainoApp::enterLock() {
    Ui::setScreenAway(true);   // first: see enterScreenSaver()
    board_.settleLevels();
    noticeOffPanel();
    board_.setRgbColor(0, 0, 0);
    Watchdog::setContext("Locked");
    view_ = View::Locked;
    lockHolding_ = false;
    lockHoldStartMs_ = 0;
    lockContactMs_ = 0;
    lockActivityMs_ = millis();
    lockFullPaint_ = true;
    lockPaintedPct_ = -1;
    /* The press that got us here is the one we do not trust. Swallowing it
     * means the hold cannot start until the finger has come off, so a press
     * held through a bag can never complete the gesture however long it
     * lasts. */
    touchSwallow_.change();
    Ui::setLockStops(lockButtonRect());
    renderLock();
}

void BrainoApp::updateLock(const TouchPoint& touch, uint32_t nowMs) {
    if (touch.down || touch.justPressed || touch.justReleased) {
        lockActivityMs_ = nowMs;
    }

    const Rect target = lockButtonRect();
    const bool onTarget = touch.down && target.contains(touch.x, touch.y, TOUCH_HIT_SLOP);

    if (onTarget) {
        if (!lockHolding_) {
            lockHolding_ = true;
            lockHoldStartMs_ = nowMs;
        }
        lockContactMs_ = nowMs;
    } else if (lockHolding_) {
        /* A held press on a resistive panel drops below
         * TOUCH_PRESSURE_THRESHOLD intermittently -- that is how the hardware
         * behaves, not a fault. Resetting on the first gap made the gesture
         * feel broken while looking perfectly correct in code, so short gaps
         * are forgiven. A press that moves off the target is a different
         * thing and is not: it cancels once the grace has run out too. */
        if (nowMs - lockContactMs_ > LOCK_CONTACT_GRACE_MS) {
            lockHolding_ = false;
            lockHoldStartMs_ = 0;
        }
    }

    if (lockHolding_ && nowMs - lockHoldStartMs_ >= lockHoldMs()) {
        board_.beepOk();
        lockHolding_ = false;
        idle_.start(nowMs);
        resumeUnderlyingScreen();
        return;
    }

    /* Nobody unlocked. Go back the way we came rather than sitting lit: a
     * lock screen burning the battery for the rest of the afternoon is the
     * failure the saver and sleep exist to prevent. SaverOnly says the panel
     * must never blank, so that policy gets the saver back instead.
     *
     * Not while a room plays a group game drawn over this screen, which takes
     * every press: nobody can hold the button, and the game would go dark. */
    if (nowMs - lockActivityMs_ > LOCK_TIMEOUT_MS && !idle_.playing(nowMs, idleAfterMs())) {
        if (board_.idleAction() == Board::IdleAction::SaverOnly) {
            enterScreenSaver();
        } else {
            enterSleep();
        }
        return;
    }

    renderLock();
}

void BrainoApp::renderLock() {
    Ui::Renderer& tft = renderer_;
    /* The lock screen owns the whole panel, so it must not inherit anybody
     * else's clip. RowList sets a viewport around its scrolling rows and
     * resets it, but a viewport left set anywhere would silently crop this
     * screen at that rect's edge rather than fail visibly -- and the cheapest
     * defence against a silent clip is not to depend on someone else's
     * bookkeeping. */
    tft.resetViewport();
    const int16_t W = static_cast<int16_t>(tft.width());
    const Rect btn = lockButtonRect();
    const Rect bar = lockProgressRect();
    const uint8_t pct = lockProgressPercent(millis());
    const int16_t textMaxW = static_cast<int16_t>(W - 16);

    if (lockFullPaint_) {
        lockFullPaint_ = false;
        Ui::clear(tft);

        /* THE BRAND, CENTRED, AND NO PADLOCK GLYPH ABOVE IT.
         *
         * This screen used to open with a left-aligned wordmark, a copyright
         * under it, a hairline, and then a 30px padlock on its own line -- four
         * stacked things before the word "Locked", none of them the brand.
         *
         * The mark is centred now, at two thirds of the badge's full size:
         * this is what a device shows while it sits on a table, and it should
         * say what it is. THE PADLOCK STAYS -- it is the glyph that says what
         * state the thing is in, and a heading alone does not carry that
         * across a room -- but it moves onto the "Locked" line beside the
         * word, which is where it reads as a label rather than as a fourth
         * stacked object. Everything below still hangs off lockButtonRect(). */
        const int16_t H = static_cast<int16_t>(tft.height());
        const LockLayout l = lockLayout(W, H);

        /* THE BATTERY IS TOP RIGHT, beside the mark (drawn below with the
         * clock, so a charger pulled out while the lock is up shows). */
        lockClock_.layout(static_cast<int16_t>(W / 2), l.clockTop, l.clockW, 80);
        lockBattDrawn_ = -2;   // drawn below, whenever it changes

        /* THE MARK, AT THE TOP, in the theme's text colour. No copyright line
         * on this screen: the mark carries its trade mark sign, and the
         * launcher, Profiles and About carry the copyright in full. */
        Ui::drawLogo(tft, static_cast<int16_t>(W / 2), l.markCy, Ui::text(), l.mark);

        /* The padlock and the word as ONE centred group, measured rather than
         * placed: the glyph sits to the left of the text and the pair is
         * centred together, so neither drifts when the font or the panel
         * changes. THE PADLOCK STAYS: it is the glyph that says what state
         * the thing is in, and a heading alone does not carry that across a
         * room. */
        constexpr int16_t GLYPH = 24;
        constexpr int16_t GLYPH_GAP = 8;
        const int16_t lockedW = static_cast<int16_t>(tft.textWidth(Lang::tr("Locked"), Ui::Type::Display));
        const int16_t groupW = static_cast<int16_t>(GLYPH + GLYPH_GAP + lockedW);
        const int16_t groupX = static_cast<int16_t>(W / 2 - groupW / 2);
        const int16_t lockedY = l.lockedY;
        Ui::drawLockIcon(tft, Rect{groupX, lockedY, GLYPH, GLYPH},
                         Ui::muted(), Ui::bg());
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(Ui::text(), Ui::bg());
        tft.drawString(Lang::tr("Locked"),
                       static_cast<int16_t>(groupX + GLYPH + GLYPH_GAP),
                       lockedY, Ui::Type::Display);
        const bool hold = lockHoldMs() > 0;
        if (l.hintY >= 0 && hold) {
            tft.setTextDatum(TC_DATUM);
            tft.setTextColor(Ui::muted(), Ui::bg());
            drawCenteredFitted(tft, Lang::tr("Press and hold the button"), W / 2, l.hintY, textMaxW, 1);
        }

        Ui::drawButton(tft, btn, hold ? Lang::tr("Hold to unlock") : Lang::tr("Press OK to unlock"), Ui::accent(), Ui::outline(),
                       Ui::onFill(Ui::accent()), false, Ui::Type::Text);

        if (hold) tft.drawRoundRect(bar.x, bar.y, bar.w, bar.h, 4, Ui::outline());
        tft.setTextColor(Ui::muted(), Ui::bg());
        const char* footer = lockFooterText(tft, textMaxW, 1);
        drawSentence(tft, Lang::tr(footer), static_cast<int16_t>(W / 2), lockFooterY(tft),
                     textMaxW, 1);
        /* One line per lock paint, and the only way to tell from off the
         * device which of the two chops was happening: it reports what the
         * panel says it is and what the string actually measures on it. The
         * mock-ups cannot answer either question. */
        Serial.printf("[lock] panel=%dx%d footer=%dpx of %dpx '%s'\n",
                      static_cast<int>(W), static_cast<int>(tft.height()),
                      static_cast<int>(tft.textWidth(Lang::tr(footer), Ui::Type::Caption)),
                      static_cast<int>(textMaxW), footer);
        tft.setTextDatum(TL_DATUM);
        lockPaintedPct_ = -1;
    }

    /* The clock: only a card whose value changed is repainted, and only its
     * halves -- see ClockArt::FlipClock. */
    {
        uint8_t hour = 0, minute = 0, second = 0;
        Clock::now(hour, minute, second);
        lockClock_.tick(tft, hour, minute, second, millis(),
                        ClockArt::Colours{Ui::bg(), Ui::panel(), Ui::text(), Ui::muted()});
    }

    /* The battery badge, whenever its reading or the charger changes. It was
     * painted once with the screen, so a charger pulled out while the lock was
     * up left the bolt on it until the next full paint. Both reads are of the
     * published snapshot, never the gauge. */
    {
        const int8_t battPct = board_.getBatteryPercent();
        const int8_t chg = board_.batteryCharger();
        const int8_t drawn = static_cast<int8_t>(chg == 1 ? battPct | 0x80 : battPct);
        if (drawn != lockBattDrawn_) {
            const int16_t battW = Ui::batteryBadgeWidth(tft, battPct);
            if (battW > 0) {
                const int16_t cy = 16;   // the top right corner, beside the mark
                tft.fillRect(static_cast<int16_t>(W - HEADER_PAD - battW - 4),
                             static_cast<int16_t>(cy - 11), static_cast<int16_t>(battW + 8), 22,
                             Ui::bg());
                Ui::drawBatteryBadge(tft, static_cast<int16_t>(W - HEADER_PAD - battW / 2), cy,
                                     battPct, Ui::bg(), chg == 1);
            }
            lockBattDrawn_ = drawn;
        }
    }

    /* The bar is repainted only when its width actually changes. Repainting the button and its label at frame
     * rate would spend milliseconds a frame redrawing text that has not moved
     * -- and the whole frame allowance is 20ms. */
    if (lockHoldMs() == 0) return;   // nothing to fill: one press unlocks
    if (lockPaintedPct_ == static_cast<int16_t>(pct)) {
        return;
    }
    lockPaintedPct_ = static_cast<int16_t>(pct);

    const int16_t innerX = static_cast<int16_t>(bar.x + 2);
    const int16_t innerW = static_cast<int16_t>(bar.w - 4);
    const int16_t fillW = static_cast<int16_t>(innerW * pct / 100);
    tft.fillRect(innerX, static_cast<int16_t>(bar.y + 2), innerW,
                 static_cast<int16_t>(bar.h - 4), Ui::surface());
    if (fillW > 0) {
        tft.fillRect(innerX, static_cast<int16_t>(bar.y + 2), fillW,
                     static_cast<int16_t>(bar.h - 4), Ui::success());
    }
}
