// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* The part of SDL host/src/HostI2s.cpp uses, for host_i2s_exit_test.cpp,
 * which answers it. Not SDL: nothing here plays anything. */

#include <cstdint>

typedef uint32_t SDL_AudioDeviceID;
struct SDL_AudioSpec {
    int freq;
    uint16_t format;
    uint8_t channels;
    uint16_t samples;
};
constexpr uint16_t AUDIO_S16SYS = 0x8010;

SDL_AudioDeviceID SDL_OpenAudioDevice(const char* name, int capture, const SDL_AudioSpec* want,
                                      SDL_AudioSpec* have, int changes);
void SDL_CloseAudioDevice(SDL_AudioDeviceID device);
void SDL_PauseAudioDevice(SDL_AudioDeviceID device, int pause);
uint32_t SDL_GetQueuedAudioSize(SDL_AudioDeviceID device);
int SDL_QueueAudio(SDL_AudioDeviceID device, const void* data, uint32_t bytes);
void SDL_ClearQueuedAudio(SDL_AudioDeviceID device);
void SDL_Log(const char* format, ...);
const char* SDL_GetError();
