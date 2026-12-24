// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Which phones the phone page answers: one on a private network, a
 * link-local address or this machine, and nobody else. Built against
 * host/src/HostPhoneServer.h's inRoom() (constexpr, no socket needed):
 *
 *   g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ihost/src test/host/phone_room_test.cpp -o phone_room_test && ./phone_room_test
 */

#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "HostPhoneServer.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAILED line %d: %s\n", __LINE__, #cond);       \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

namespace {

constexpr uint32_t ip(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    return a << 24 | b << 16 | c << 8 | d;
}

}  // namespace

int main() {
    using HostPhoneServer::inRoom;

    /* The room: the console's own hotspot, home routers, a PC's loopback,
     * WSL's and Android tethering's private ranges, link-local. */
    CHECK(inRoom(ip(192, 168, 4, 23)));
    CHECK(inRoom(ip(192, 168, 0, 1)));
    CHECK(inRoom(ip(192, 168, 255, 255)));
    CHECK(inRoom(ip(10, 0, 0, 7)));
    CHECK(inRoom(ip(10, 255, 255, 254)));
    CHECK(inRoom(ip(172, 16, 0, 1)));
    CHECK(inRoom(ip(172, 31, 255, 254)));
    CHECK(inRoom(ip(169, 254, 10, 20)));
    CHECK(inRoom(ip(127, 0, 0, 1)));

    /* Just outside each range. */
    CHECK(!inRoom(ip(172, 15, 255, 255)));
    CHECK(!inRoom(ip(172, 32, 0, 0)));
    CHECK(!inRoom(ip(192, 167, 1, 1)));
    CHECK(!inRoom(ip(192, 169, 1, 1)));
    CHECK(!inRoom(ip(169, 253, 1, 1)));
    CHECK(!inRoom(ip(169, 255, 1, 1)));
    CHECK(!inRoom(ip(11, 0, 0, 1)));
    CHECK(!inRoom(ip(9, 255, 255, 255)));
    CHECK(!inRoom(ip(126, 255, 255, 255)));
    CHECK(!inRoom(ip(128, 0, 0, 1)));

    /* The internet, a carrier's shared range and nothing at all. */
    CHECK(!inRoom(ip(8, 8, 8, 8)));
    CHECK(!inRoom(ip(100, 64, 0, 1)));
    CHECK(!inRoom(ip(203, 0, 113, 9)));
    CHECK(!inRoom(ip(0, 0, 0, 0)));
    CHECK(!inRoom(ip(255, 255, 255, 255)));

    std::printf("phone_room_test: all checks passed\n");
    return 0;
}
