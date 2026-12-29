// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The Linux and Android builds' answer to PhoneLink (src/hal/PhoneLink.h):
 * offered wherever the phone link is on. */

#include "HostHotspot.h"
#include "HostPhones.h"
#include "hal/PhoneLink.h"

bool PhoneLink::offered() { return HostPhones::enabled(); }

void PhoneLink::open() { HostPhones::openCard(); }

bool PhoneLink::serving() { return HostPhones::serving(); }

unsigned PhoneLink::phonesJoined() { return HostPhones::phoneCount(); }

bool PhoneLink::ownNetwork() { return HostPhones::serving() && HostHotspot::up(); }

bool PhoneLink::holdsRadio() { return HostHotspot::holdsRadio(); }

bool PhoneLink::pairingCode(char* out, unsigned size) { return HostPhones::pairingCode(out, size); }

void PhoneLink::newPairingCode() { HostPhones::newPairingCode(); }

void PhoneLink::pinJudged(bool right) { HostPhones::pinJudged(right); }

PhoneLink::Use PhoneLink::takeActivity() { return HostPhones::takeUse(); }

/* The rest is HostPhonesMove.cpp's. */
