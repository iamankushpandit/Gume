// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The host's answer to DevicePose (src/hal/DevicePose.h): a PC and the
 * RG40XX V have no motion sensor, so there is none -- unless BRAINO_POSE
 * names one, which lets the desktop build show what a device with a sensor
 * does: Settings offers Auto, and with it chosen the layout follows the pose.
 *
 *   BRAINO_POSE=landscape | landscape-180 | portrait | portrait-180
 *
 * or a schedule, each pose from the millisecond after its @ (the first from
 * start), which turns the device in the middle of a run the way a hand does --
 * what checks that a game redraws the same round the other way up:
 *
 *   BRAINO_POSE=landscape,portrait@9000,landscape@12000
 *
 * The Portal's build replaces this file with one that reads its
 * accelerometer (host/android/src/HostDevicePoseAndroid.cpp). */

#include "hal/DevicePose.h"

#include <Arduino.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

constexpr int MAX_STEPS = 8;
struct Step {
    uint32_t atMs;
    DevicePose::Pose pose;
};
Step steps[MAX_STEPS];
int stepCount = -1;   // -1: not read yet

DevicePose::Pose named(const char* s, size_t n) {
    auto is = [&](const char* w) { return std::strlen(w) == n && std::strncmp(s, w, n) == 0; };
    if (is("landscape")) return DevicePose::Pose::Landscape;
    if (is("landscape-180")) return DevicePose::Pose::LandscapeFlipped;
    if (is("portrait")) return DevicePose::Pose::Portrait;
    if (is("portrait-180")) return DevicePose::Pose::PortraitFlipped;
    return DevicePose::Pose::Unknown;
}

void readEnvironment() {
    stepCount = 0;
    const char* env = std::getenv("BRAINO_POSE");
    if (env == nullptr || *env == 0) return;
    for (const char* at = env; *at != 0 && stepCount < MAX_STEPS;) {
        const char* end = std::strchr(at, ',');
        const size_t len = end ? static_cast<size_t>(end - at) : std::strlen(at);
        const char* mark = static_cast<const char*>(std::memchr(at, '@', len));
        const size_t nameLen = mark ? static_cast<size_t>(mark - at) : len;
        const DevicePose::Pose p = named(at, nameLen);
        if (p == DevicePose::Pose::Unknown) {
            std::fprintf(stderr, "[host] BRAINO_POSE=%s is not a pose or schedule; ignored\n", env);
            stepCount = 0;
            return;
        }
        steps[stepCount++] = Step{mark ? static_cast<uint32_t>(std::strtoul(mark + 1, nullptr, 10)) : 0u, p};
        if (!end) break;
        at = end + 1;
    }
}

DevicePose::Pose pose() {
    if (stepCount < 0) readEnvironment();
    if (stepCount == 0) return DevicePose::Pose::Unknown;
    const uint32_t now = millis();
    DevicePose::Pose p = steps[0].pose;
    for (int i = 1; i < stepCount; ++i) {
        if (now >= steps[i].atMs) p = steps[i].pose;
    }
    return p;
}

}   // namespace

bool DevicePose::available() {
    if (stepCount < 0) readEnvironment();
    return stepCount > 0;
}
DevicePose::Pose DevicePose::current() { return pose(); }
