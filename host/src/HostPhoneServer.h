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
 * The web server phones talk to: one page, and a WebSocket per phone.
 *
 * It answers; it never asks. Nothing here opens a connection, resolves a
 * name or sends a byte that a phone on the console's own network did not
 * ask for, so the closed list of outbound flows is unchanged by it. Every
 * path but the page and the socket is answered with a redirect to the page,
 * which is what makes a phone that joins the console's hotspot open the
 * page by itself (the captive-portal check every phone makes on joining).
 *
 * One thread, poll() over the listening socket and at most MAX_CONNECTIONS
 * clients. Messages are short text frames both ways (MAX_MESSAGE bytes);
 * anything larger, binary, or not masked as RFC 6455 requires of a client
 * closes that connection. Events are queued for the main loop with the time
 * the server received them, which is how party mode ranks a buzz by the
 * console's clock rather than the phone's.
 */

#include <cstdint>
#include <string>

namespace HostPhoneServer {

constexpr int MAX_CONNECTIONS = 12;
constexpr int MAX_MESSAGE = 512;

struct Event {
    enum Kind : uint8_t { Open, Text, Close } kind = Text;
    int conn = -1;          // stable for the life of the connection
    uint32_t atMs = 0;      // nowMs() when the server read it
    std::string text;
};

/* Whether a phone at IPv4 address `a` (host byte order) may be answered:
 * one on a private network (10/8, 172.16/12, 192.168/16), a link-local
 * address (169.254/16) or this machine (127/8). Every other connection is
 * closed as it is accepted, so the page answers the room even on a console
 * that has been given a public address. tools/check_privacy.py holds the
 * server to calling it. */
constexpr bool inRoom(uint32_t a) {
    return (a >> 24) == 10u || (a >> 20) == 0xAC1u || (a >> 16) == 0xC0A8u
        || (a >> 16) == 0xA9FEu || (a >> 24) == 127u;
}

/* Listen on `port` (every IPv4 address), answering only a phone inRoom().
 * False if it cannot. */
bool start(int port);
void stop();
bool running();
int port();

/* Where a redirect sends a phone: "http://192.168.4.1/" or similar. */
void setHome(const std::string& url);

/* One more file to serve as it is, at `path` ("/map.svg"): what a party
 * game's page needs beside the page itself. */
void addFile(const std::string& path, const std::string& type, const std::string& body);

/* The next event, oldest first. */
bool next(Event& out);

void send(int conn, const std::string& text);
void sendAll(const std::string& text);

/* The clock events are stamped with, in milliseconds. */
uint32_t nowMs();

/* For the test: the Sec-WebSocket-Accept value for a key. */
std::string acceptFor(const std::string& key);

}   // namespace HostPhoneServer
