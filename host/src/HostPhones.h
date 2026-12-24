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
 * Phones as controllers: the remote every television device has from its
 * first boot, and party mode on top of it.
 *
 * A device with no buttons on it (`display = hdmi` in its console profile)
 * may have nothing to press with on the first day: no gamepad yet, and a
 * television that does not pass its remote's keys over HDMI-CEC. So from
 * the moment Braino starts there, it serves a controller page
 * (HostPhoneServer), makes a network for it where it can (HostHotspot), and
 * puts a card on the screen with a QR code to join and the address spelled
 * out. The card goes the moment anything is pressed -- a pad, a keyboard,
 * the TV's remote, or a phone -- and the page stays up for as long as the
 * device runs. On a PC, BRAINO_PHONES=1 does the same.
 *
 * A phone's remote keys are handed to the same handler as a keyboard's, so
 * the selector, Home and the page keys behave exactly as on a pad -- once
 * that phone has typed the code the television shows (PhonePairing.h).
 * Group games need no code. Three wrong PINs typed from phones make every
 * phone wait thirty seconds before the next, the count the serial console's
 * unlock shares (engine/PinTries.h). What a phone may press, and when that is
 * asked, is PhoneGuard.h.
 *
 * Party mode is the same page's other tab. Started from any phone, it runs
 * buzzer rounds over whatever quiz is on screen: when a game shows four
 * answers in two rows of two, every phone gets a buzzer; the first buzz, by
 * the console's clock, wins, and that phone gets A to D, which press the
 * answer in that corner as a finger would. No game changed for it. Only in a
 * game, which is the runtime's to say (HostRuntime.h): four buttons on any
 * other screen are not a quiz, and no answer presses them. The room's rules
 * are src/engine/PartyRoom.h.
 *
 * The header's phone control, beside the speaker, is the firmware's
 * (src/hal/PhoneLink.h). Pressing it puts the join card back up, so a phone
 * can be added at any time, in any game.
 */

#include <cstdint>

class TFT_eSPI;

namespace HostPhones {

/* The remote's keys, which the platform turns into its own. */
enum class Key { Up, Down, Left, Right, Ok, Home, Tab, Prev, Next, Back };
using KeyFn = void (*)(Key key, bool down);

/* How a platform wants the phone link.
 *   keys       where the remote's keys go; none, and the page has no Remote
 *              tab (a touch screen needs none)
 *   always     on whatever the device; otherwise only on a device with an
 *              HDMI socket (the kernel lists one, or `display = hdmi`) or
 *              with BRAINO_PHONES=1. No platform sets it today
 *   firstCard  the QR card at start, for a device with nothing else to
 *              press with
 *   onDemand   listen only once somebody asks -- the phone button -- and
 *              stop again after IDLE_MS with no phone, no card and no game:
 *              a device with its own controls (a touch screen, a pad) needs
 *              no page listening until a party is wanted. Otherwise the
 *              page listens from start-up, as a television with no other
 *              controls needs it to. */
struct Setup {
    KeyFn keys = nullptr;
    bool always = false;
    bool firstCard = true;
    bool onDemand = false;
};
constexpr uint32_t IDLE_MS = 10u * 60u * 1000u;

/* Starts the page, and the hotspot if there is one, when this device wants
 * them. Cheap and quiet when it does not. */
void begin(const Setup& setup);
void shutdown();
bool enabled();

/* Whether the page is listening just now (an on-demand device stops after
 * IDLE_MS), and how many phones have it open. */
bool serving();
unsigned phoneCount();

/* The code a phone types before its remote is taken (PhonePairing.h): four
 * digits into out. False when phones are not offered. Shown on the join
 * card and About's phones page, and nowhere else: never logged. */
bool pairingCode(char* out, unsigned size);

/* The administrator asked for a new code: every phone has to type it. */
void newPairingCode();

/* A PIN pad on the screen judged an entry. Counted against the console's
 * three tries (engine/PinTries.h) when a phone typed any of it; the glass is
 * not. */
void pinJudged(bool right);

/* Whether somebody used the console through the phones since the last
 * call, and forget it: a move in a group game from a phone seated in it, a
 * paired phone's remote, or a press a group game took from the console
 * (PhoneActivity.h). Opening the page or joining never counts. */
bool takeUse();

/* Once a frame: phones' messages, party rounds. */
void tick(uint32_t now, TFT_eSPI* panel);

/* A press the console made for a phone, in logical pixels: a finger on its
 * touch pad, a typed key, or a group's answer to a quiz. One it may not make
 * just now is not given (mayPress()). */
bool tap(uint32_t now, int16_t& x, int16_t& y);

/* A key that Setup::keys was given by a phone is about to press at (x, y),
 * in logical pixels: whether it may. The platform asks as the press lands,
 * which can be frames after the key; tap() has asked already. */
bool mayPress(uint32_t now, int16_t x, int16_t y);

/* A finger is on a phone's touch pad, at x, y in logical pixels: the
 * television shows a pointer there, because the pad shows nothing of the
 * screen and the player has to see where the finger is. */
bool padFinger(int16_t& x, int16_t& y);

/* Shows the join card: the header's phone control was pressed
 * (src/hal/PhoneLink.h). */
void openCard();

/* Back, while the join card or a party game has the screen: puts the card
 * away, or goes from a game to the list and from the list out. False when
 * neither is up. */
bool back();

/* Controls that own the screen just now -- a party game's, or the join
 * card's -- in logical pixels; the selector stops on these and nothing
 * else. 0 when the firmware's screen is the one being pressed. */
int stops(int16_t* x0, int16_t* y0, int16_t* x1, int16_t* y1, int max);

/* Whether a party game or the join card is over the firmware's screen. What
 * is under it cannot be seen, so nothing there may be pressed. */
bool covers();

/* A contact at (x, y), down or not, before the firmware sees it: true when
 * the join card or a party game has the screen and takes it. */
bool claims(uint32_t now, bool down, int16_t x, int16_t y);

/* Something on the device itself was pressed: the connect card can go. */
void noteLocalInput();

/* What to draw over the picture, in real pixels of a panel physW x physH,
 * as premultiplied-free ARGB8888 rows of w. False when there is nothing. */
struct Overlay {
    int x = 0, y = 0, w = 0, h = 0;
    const uint32_t* argb = nullptr;
    uint32_t generation = 0;
};
bool overlay(Overlay& out, int physW, int physH, int uiScale);

}   // namespace HostPhones
