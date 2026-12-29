// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The ESP32 boards' answer to PhoneLink: no phones, so no control for them. */

#include "hal/PhoneLink.h"

bool PhoneLink::offered() { return false; }

void PhoneLink::open() {}

bool PhoneLink::serving() { return false; }

unsigned PhoneLink::phonesJoined() { return 0; }

bool PhoneLink::ownNetwork() { return false; }

bool PhoneLink::holdsRadio() { return false; }

bool PhoneLink::pairingCode(char*, unsigned) { return false; }

void PhoneLink::newPairingCode() {}

void PhoneLink::pinJudged(bool) {}

PhoneLink::Use PhoneLink::takeActivity() { return Use{}; }

bool PhoneLink::question(const char*, Question*) { return false; }

void PhoneLink::questionOver() {}

PhoneLink::Answer PhoneLink::takeAnswer() { return Answer::None; }

bool PhoneLink::groupGameUp() { return false; }

uint32_t PhoneLink::leaving(const char*) { return 0; }

const char* PhoneLink::leavingNote() { return ""; }
