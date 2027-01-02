// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostCommands.h. */

#include "HostCommands.h"

#include "HostTestEnv.h"

#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>

namespace HostCommands {

namespace {
std::mutex lock;
std::deque<std::string> duringFrame;
std::deque<std::string> betweenFrames;

bool take(std::deque<std::string>& queue, char* out, size_t cap) {
    std::lock_guard<std::mutex> guard(lock);
    if (queue.empty() || cap == 0) return false;
    std::strncpy(out, queue.front().c_str(), cap - 1);
    out[cap - 1] = '\0';
    queue.pop_front();
    return true;
}
}   // namespace

bool enabled() {
    static const bool on = [] {
        const char* v = HostTestEnv::get("BRAINO_HOST_COMMANDS");
        return v && *v && std::strcmp(v, "0") != 0;
    }();
    return on;
}

void push(const char* line) {
    std::string s(line);
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back();
    if (s.empty()) return;
    std::lock_guard<std::mutex> guard(lock);
    /* Opening an app runs the runtime's own code, which must not happen in
     * the middle of one of its frames; HostPlatform::service() is called from
     * delay(), inside a frame. */
    if (s.compare(0, 5, "open ") == 0 || s.compare(0, 6, "later ") == 0) {
        betweenFrames.push_back(s);
    } else {
        duringFrame.push_back(s);
    }
}

bool takeDuringFrame(char* out, size_t cap) { return take(duringFrame, out, cap); }
bool takeBetweenFrames(char* out, size_t cap) { return take(betweenFrames, out, cap); }

}   // namespace HostCommands
