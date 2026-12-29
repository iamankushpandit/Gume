// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Phones as controllers: whether this device offers them, and the press that
 * asks for the join card.
 *
 * The header's phone control is the firmware's -- laid out, drawn and pressed
 * beside the padlock and the speaker (LauncherLayout, Ui::drawPhoneIcon(),
 * BrainoApp::activePhoneRect()) -- so it can never sit apart from them or on
 * top of something. What it opens is the platform's: hal/PhoneLinkEsp32.cpp
 * offers nothing, so a board has no such control and its header is laid out
 * as if there were none; host/src/HostPhoneLink.cpp opens the page phones
 * join (HostPhones). */
#include <stdint.h>

namespace PhoneLink {

/* Constant for the run, and settled before setup(). */
bool offered();

/* The control was pressed: show how a phone joins. */
void open();

/* Whether the page phones open is being served just now, and how many
 * phones have it open. About reads both for its phones page; neither is
 * kept anywhere, and neither says which phone. */
bool serving();
unsigned phonesJoined();

/* The phones are on a Wi-Fi network this console made for them, because it
 * had none of its own to be on (host/src/HotspotPolicy.h). Never on a board. */
bool ownNetwork();

/* The radio is that network, or is just being made into it, or was left so by
 * a run that ended before this one. ownNetwork() is what phones are on; this
 * is what a join has to stop before it can begin, which takes seconds that are
 * not the join's. Never on a board. */
bool holdsRadio();

/* The code a phone types before its remote keys are taken: digits, written
 * NUL-ended into out. False where there are no phones. It is made when the
 * program starts and is held in RAM only: never stored, never logged, and
 * shown only on the screen (the join card, About's phones page). */
bool pairingCode(char* out, unsigned size);

/* The administrator asked for a new code. Every phone paired with the old
 * one has to type the new one before its keys are taken again. */
void newPairingCode();

/* A PIN pad on the screen has just judged an entry of the administrator's
 * PIN. The platform counts it against the console's shared three tries
 * (engine/PinTries.h) when a phone typed it, and leaves it alone when the
 * glass did: whoever holds the console is not who the limit is for. */
void pinJudged(bool right);

/* What phones have done with the console since the last call, and what its own
 * controls have that the platform does not hand on. The runtime asks once a
 * loop and gives it to engine/IdleClock.h, which keeps the two kinds of use
 * apart. Opening the page, joining and typing the code are neither: any phone
 * on the network can do those. The rule is the platform's
 * (host/src/PhoneActivity.h); a board has no phones, hears every key itself
 * and answers nothing. */
struct Use {
    /* The room is playing: a move in a group game, or a buzz or an answer in a
     * quiz its group is playing, from any phone with a seat; or a press of the
     * console's own controls that the group game took. It keeps the picture
     * up. It is not the administrator at the console: a seat needs no code.
     * The card that shows a first phone how to join says it too, for half an
     * hour at the most: a panel that slept would take the card with it. */
    bool room = false;
    /* Somebody is at the controls: the remote of a phone that typed the code,
     * or the console's own where the platform keeps them to itself -- a press
     * that a group game or the join card took, an arrow that moves the
     * selector, a stick that moves the crosshair. */
    bool controls = false;
    /* The touch the panel reports just now is a group's answer to a quiz,
     * pressed for a phone that needed no code for it. */
    bool answer = false;
};
Use takeActivity();

/* The console is about to change its Wi-Fi with phones on the one it has
 * (issue 413): `network` is the one it is to join, "" when the one it is on
 * is to be forgotten. False when no phone loses anything, and always on a
 * board. True puts the question to the phones that typed the code as well,
 * until questionOver(); `out`, unless null, gets the words, which stay the
 * same however often it is asked for them. */
struct Question {
    char title[64];
    char text[480];
};
bool question(const char* network, Question* out);
void questionOver();
/* What such a phone has answered since the question was put; told once. */
enum class Answer : uint8_t { None, Yes, No };
Answer takeAnswer();

/* A group game has the screen: the serial console changes no network under
 * it. Never on a board. */
bool groupGameUp();

/* It is changed now, somebody at the console having said so: every phone is
 * told what to do before the connection goes. Called right before the network
 * is joined (`network`) or forgotten (""), whether or not there are phones.
 * How much longer the join takes for it, in milliseconds. */
uint32_t leaving(const char* network);
/* What the screen that is joining says of those phones; "" if there are none. */
const char* leavingNote();

}  // namespace PhoneLink
