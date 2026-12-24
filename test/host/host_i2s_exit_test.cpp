// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* The sound device at the end of the program (issue 108): closed once, by
 * one of the threads that may, and never opened again.
 *
 * Two seconds after a sound HostI2s closes the device on a thread of its
 * own. SDL_Quit() closes any device still open too, and two closes of one
 * device wait on each other for ever. HostI2s::shutdown() is what the exit
 * calls first, so SDL_Quit() has to find nothing open and nobody closing.
 * SDL is a stand-in here (fake_sdl/) whose close takes a while, as the real
 * one's does while the last buffer plays.
 *
 * Build and run:
 *   g++ -std=c++17 -O2 -Wall -Wextra -pthread -I test/host/fake_sdl -I host/src -I host/shim test/host/host_i2s_exit_test.cpp host/src/HostI2s.cpp -o host_i2s_exit_test && ./host_i2s_exit_test
 */

#include <SDL.h>
#include <driver/i2s.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

#include "HostI2s.h"

namespace {

std::atomic<int> opened{0}, closed{0}, closing{0};
std::atomic<uint32_t> queued{0};
int failures = 0;

void check(bool ok, const char* what) {
    if (ok) return;
    std::printf("FAIL %s\n", what);
    ++failures;
}

void ms(int n) { std::this_thread::sleep_for(std::chrono::milliseconds(n)); }

bool write(uint32_t ticks = 0) {
    const int16_t samples[256] = {};
    size_t written = 0;
    return i2s_write(I2S_NUM_0, samples, sizeof(samples), &written, ticks) == ESP_OK;
}

}   // namespace

SDL_AudioDeviceID SDL_OpenAudioDevice(const char*, int, const SDL_AudioSpec*, SDL_AudioSpec*, int) {
    return static_cast<SDL_AudioDeviceID>(++opened);
}
void SDL_CloseAudioDevice(SDL_AudioDeviceID) {
    ++closing;
    ms(20);
    ++closed;
    --closing;
}
void SDL_PauseAudioDevice(SDL_AudioDeviceID, int) {}
uint32_t SDL_GetQueuedAudioSize(SDL_AudioDeviceID) { return queued; }
int SDL_QueueAudio(SDL_AudioDeviceID, const void*, uint32_t) { return 0; }
void SDL_ClearQueuedAudio(SDL_AudioDeviceID) {}
void SDL_Log(const char*, ...) {}
const char* SDL_GetError() { return ""; }

int main() {
    /* What the program does all day: closed after a sound, open for the next. */
    check(HostI2s::open(16000), "the device opens");
    HostI2s::release();
    ms(200);
    check(closed == 1, "a release closes the device");
    check(write() && opened == 2, "the next sound opens it again");

    /* The exit comes while a write waits for room that never comes, and the
     * amplifier's own close is under way behind it. */
    queued = 16000 * 4;   // a second of sound, in the device for good
    std::thread writer([] { write(60000); });
    ms(50);
    HostI2s::release();
    const auto began = std::chrono::steady_clock::now();
    HostI2s::shutdown();
    const auto took = std::chrono::steady_clock::now() - began;
    check(closing == 0, "nobody is closing the device when SDL_Quit() is called");
    check(closed == opened, "no device is open when SDL_Quit() is called");
    writer.join();
    check(took < std::chrono::seconds(10), "the exit does not wait for a sound to end");

    /* The audio task and that thread may still run until the process ends. */
    queued = 0;
    check(!write(), "a sound after the exit is not played");
    HostI2s::release();
    ms(100);
    check(opened == 2 && closed == 2, "nothing opens or closes a device after the exit");

    std::printf(failures ? "%d failure(s)\n" : "host_i2s_exit_test: all passed\n", failures);
    return failures ? 1 : 0;
}
