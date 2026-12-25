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
 * Where the host's random numbers start.
 *
 * BRAINO_SEED=<n> is meant to make a run repeat: the same games dealt, the
 * same questions asked, so two builds' pictures can be compared and
 * tools/gen_tv_screens.py takes the same pictures twice. The firmware's
 * random() always took it (HostArduino.cpp), but the group games kept a
 * generator of their own seeded by the OS, so with the seed set their
 * questions still changed from run to run.
 *
 * So every generator whose draws decide what a run SHOWS starts from
 * HostSeed::of(), each on its own stream: the firmware's is stream 0, which is
 * exactly the seed as it always was, and the group games' is stream 1, so
 * neither moves the other's draws. Unset, each stream is the OS's.
 *
 * A generator whose draws must not be guessed never does: the phones'
 * pairing code, their keys and their join tokens stay the OS's whatever
 * the seed (HostPhones.cpp).
 */
#include <cstdint>

namespace HostSeed {

constexpr uint32_t FIRMWARE = 0;
constexpr uint32_t GROUP_GAMES = 1;

uint32_t of(uint32_t stream);

}   // namespace HostSeed
