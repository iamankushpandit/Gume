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
 * out. That card stays until a phone uses the console or something on the
 * console itself is pressed -- a pad, a keyboard, the TV's remote -- because
 * until then a phone may be the only way in, and for half an hour at the most
 * it keeps the console awake as well (PhoneJoinCard.h). The page stays
 * up for as long as the device runs. On a PC, BRAINO_PHONES=listen does the
 * same, in a test build (HostTestEnv.h).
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
 * can be added at any time, in any game. While the console is still looking
 * for a network to meet phones on, the card says that, and its time starts
 * once there is a code on it.
 */

#include <cstdint>

#include "hal/PhoneLink.h"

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
 *   onDemand   listen only once somebody asks -- the phone button or the
 *              Group games tile -- and stop again after IDLE_MS with no
 *              phone and no card, whatever is on the screen (PhoneIdle.h):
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

/* What phones have done with the console since the last call, and forget it:
 * the room's moves and the hands on its controls apart (PhoneActivity.h), with
 * the console's own presses, which the firmware does not hear all of
 * (noteLocalUse()). Opening the page or joining is neither. The join card that
 * waits for a first phone says `room` while it keeps the console awake
 * (PhoneJoinCard::Card). */
PhoneLink::Use takeUse();

/* Once a frame: phones' messages, party rounds. */
void tick(uint32_t now, TFT_eSPI* panel);

/* A frame of the firmware's is about to begin (HostInput::frameBegins()): what
 * phones typed, answered and touched goes down, stays down and comes up in
 * whole frames, one press at a time. `consoleBusy` while a key of the
 * console's, or of a phone's remote, is pressed or waiting to be: then no new
 * one of these goes down. True while one is down or only just up, and no key
 * may. */
bool frameBegins(uint32_t now, bool consoleBusy);

/* The press of those that is down, in logical pixels: a finger on a phone's
 * touch pad, a typed key, or a group's answer to a quiz. One it may not make
 * just now is not given (mayPress()), nor kept for later. */
bool tap(uint32_t now, int16_t& x, int16_t& y);

/* A key that Setup::keys was given by a phone is about to press at (x, y),
 * in logical pixels: whether it may. The platform asks as the press lands,
 * which can be frames after the key; tap() has asked already. */
bool mayPress(uint32_t now, int16_t x, int16_t y);

/* The press that is down is a finger on a phone's touch pad, at x, y in
 * logical pixels: the television shows a pointer there, because the pad shows
 * nothing of the screen and the player has to see where the finger is. */
bool padFinger(int16_t& x, int16_t& y);

/* Shows the join card: the header's phone control was pressed
 * (src/hal/PhoneLink.h). */
void openCard();
/* The group games' tile was pressed (HostGroupGames.cpp). */
void openGroupGames();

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
 * the join card or a party game has the screen and takes it. Never while the
 * console is asleep: nobody can see what they would be pressing, so the
 * firmware is given the touch, wakes for it, and it presses nothing. */
bool claims(uint32_t now, bool down, int16_t x, int16_t y);

/* Somebody is at the console's own controls. The firmware hears of a touch and
 * of BOOT and of nothing else: an arrow only moves the host's selector and a
 * stick its crosshair, and a player who did nothing else for the idle time got
 * the screen saver over what they were choosing. A platform says it for the
 * stick; for a press noteLocalInput() does. */
void noteLocalUse();

/* Something on the console itself was pressed, not a phone. A card the
 * console raised for a phone goes: there is something here to press with. One
 * somebody asked for is worked with an arrow, the press or Back (`worksCard`),
 * and goes for any other press. True when putting the card away was all the
 * press did -- nobody can see what is under it -- and the caller does nothing
 * else with it. */
bool noteLocalInput(bool worksCard);

/* What to draw over the picture, in real pixels of a panel physW x physH,
 * as premultiplied-free ARGB8888 rows of w. False when there is nothing. */
struct Overlay {
    int x = 0, y = 0, w = 0, h = 0;
    const uint32_t* argb = nullptr;
    uint32_t generation = 0;
};
bool overlay(Overlay& out, int physW, int physH, int uiScale);

}   // namespace HostPhones
