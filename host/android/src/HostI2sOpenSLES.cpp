// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* i2s_write() into an OpenSL ES buffer queue, on every Android. AAudio
 * arrived in Android 8, and a library linked against libaaudio.so does not
 * load on Android 7, so the one APK for both uses what both have.
 *
 * The queue holds BUFFERS slices of SLICE_MS each, 96 ms in all -- as deep as
 * the codec board's DMA ring. A write copies into the next free slice and
 * enqueues it; with every slice queued it waits for the player to finish one,
 * up to the caller's timeout. That is the same back-pressure the codec
 * board's DMA ring gives, which paces the braino-audio
 * task and keeps a cue from being queued so far ahead that Mute, or a newer
 * cue, takes a quarter of a second to be heard. The firmware's 16 kHz is
 * resampled by the system mixer. */

#include "HostAndroid.h"
#include "HostI2s.h"

#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>
#include <driver/i2s.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>

namespace {

constexpr int CHANNELS = 2;
constexpr int SLICE_MS = 16;
constexpr int BUFFERS = 6;   // 6 x 16 ms = 96 ms
constexpr int MAX_RATE = 48000;
constexpr int SLICE_MAX = MAX_RATE * SLICE_MS / 1000 * CHANNELS;   // samples

std::mutex deviceLock;
/* Guards `queued`, which the player's callback lowers on its own thread. */
std::mutex queueLock;
std::condition_variable slotFree;
int queued = 0;

SLObjectItf engineObj = nullptr;
SLEngineItf engine = nullptr;
SLObjectItf mixObj = nullptr;
SLObjectItf playerObj = nullptr;
SLPlayItf play = nullptr;
SLAndroidSimpleBufferQueueItf bq = nullptr;

/* The slices themselves: static, so nothing is allocated per write. */
int16_t slices[BUFFERS][SLICE_MAX];
int next = 0;
size_t sliceSamples = 0;

bool available = false;   // the first open worked, so a reopen is worth trying
std::atomic<bool> released{false};
std::atomic<uint32_t> opens{0};
int sampleRate = 16000;
std::atomic<uint8_t> volumePercent{100};

void onDone(SLAndroidSimpleBufferQueueItf, void*) {
    {
        std::lock_guard<std::mutex> lock(queueLock);
        if (queued > 0) --queued;
    }
    slotFree.notify_one();
}

void closeDevice() {
    if (playerObj) (*playerObj)->Destroy(playerObj);
    if (mixObj) (*mixObj)->Destroy(mixObj);
    if (engineObj) (*engineObj)->Destroy(engineObj);
    playerObj = mixObj = engineObj = nullptr;
    engine = nullptr;
    play = nullptr;
    bq = nullptr;
    std::lock_guard<std::mutex> lock(queueLock);
    queued = 0;
}

/* With deviceLock held. */
bool openDevice() {
    if (sampleRate <= 0 || sampleRate > MAX_RATE) return false;
    sliceSamples = static_cast<size_t>(sampleRate * SLICE_MS / 1000 * CHANNELS);
    const char* failed = nullptr;
    if (slCreateEngine(&engineObj, 0, nullptr, 0, nullptr, nullptr) != SL_RESULT_SUCCESS) {
        failed = "engine";
    } else if ((*engineObj)->Realize(engineObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS ||
               (*engineObj)->GetInterface(engineObj, SL_IID_ENGINE, &engine) != SL_RESULT_SUCCESS) {
        failed = "engine interface";
    } else if ((*engine)->CreateOutputMix(engine, &mixObj, 0, nullptr, nullptr) != SL_RESULT_SUCCESS ||
               (*mixObj)->Realize(mixObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) {
        failed = "output mix";
    } else {
        SLDataLocator_AndroidSimpleBufferQueue loc = {SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE,
                                                      BUFFERS};
        SLDataFormat_PCM pcm = {SL_DATAFORMAT_PCM,
                                CHANNELS,
                                static_cast<SLuint32>(sampleRate) * 1000,   // milliHz
                                SL_PCMSAMPLEFORMAT_FIXED_16,
                                SL_PCMSAMPLEFORMAT_FIXED_16,
                                SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT,
                                SL_BYTEORDER_LITTLEENDIAN};
        SLDataSource src = {&loc, &pcm};
        SLDataLocator_OutputMix out = {SL_DATALOCATOR_OUTPUTMIX, mixObj};
        SLDataSink sink = {&out, nullptr};
        const SLInterfaceID ids[] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE};
        const SLboolean req[] = {SL_BOOLEAN_TRUE};
        if ((*engine)->CreateAudioPlayer(engine, &playerObj, &src, &sink, 1, ids, req) !=
                SL_RESULT_SUCCESS ||
            (*playerObj)->Realize(playerObj, SL_BOOLEAN_FALSE) != SL_RESULT_SUCCESS) {
            failed = "player";
        } else if ((*playerObj)->GetInterface(playerObj, SL_IID_PLAY, &play) != SL_RESULT_SUCCESS ||
                   (*playerObj)->GetInterface(playerObj, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &bq) !=
                       SL_RESULT_SUCCESS ||
                   (*bq)->RegisterCallback(bq, onDone, nullptr) != SL_RESULT_SUCCESS ||
                   (*play)->SetPlayState(play, SL_PLAYSTATE_PLAYING) != SL_RESULT_SUCCESS) {
            failed = "player interface";
        }
    }
    if (failed) {
        std::fprintf(stderr, "[audio] OpenSL ES: the %s would not start\n", failed);
        closeDevice();
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(queueLock);
        queued = 0;
    }
    next = 0;
    ++opens;
    return true;
}

}   // namespace

namespace HostI2s {

bool open(int rate) {
    std::lock_guard<std::mutex> lock(deviceLock);
    sampleRate = rate;
    available = openDevice();
    return available;
}

/* Android's media volume carries the level where it will
 * (HostSystemVolumeAndroid.cpp); the percentage below is only the fallback
 * for a device that will not let an app set it. */
void setVolume(uint8_t percent, uint8_t ceiling) {
    volumePercent = percent > 100 ? 100 : percent;
    HostAndroidVolume::set(percent, ceiling);
}

bool takeOutsideVolume(uint8_t& percent) { return HostAndroidVolume::takeOutside(percent); }

void release() {
    if (released.exchange(true)) return;
    std::thread([] {
        std::lock_guard<std::mutex> lock(deviceLock);
        if (!released) return;
        closeDevice();
    }).detach();
}

void hold() { released = false; }

uint32_t openCount() { return opens; }

}   // namespace HostI2s

esp_err_t i2s_write(i2s_port_t, const void* src, size_t size, size_t* written, TickType_t ticks) {
    *written = 0;
    std::lock_guard<std::mutex> lock(deviceLock);
    HostI2s::hold();
    if (!playerObj && (!available || !openDevice())) return ESP_FAIL;

    const auto* in = static_cast<const int16_t*>(src);
    const size_t samples = size / sizeof(int16_t);
    const int32_t vol = HostAndroidVolume::control() ? 100 : volumePercent.load();
    /* The whole write waits at most `ticks` milliseconds, as the stream did. */
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ticks);
    for (size_t done = 0; done < samples;) {
        size_t n = samples - done < sliceSamples ? samples - done : sliceSamples;
        n -= n % CHANNELS;
        if (n == 0) break;
        {
            std::unique_lock<std::mutex> lock(queueLock);
            if (!slotFree.wait_until(lock, deadline, [] { return queued < BUFFERS; })) {
                break;   // full until the timeout: the rest is dropped, as before
            }
            ++queued;
        }
        int16_t* slice = slices[next];
        for (size_t i = 0; i < n; ++i) {
            slice[i] = static_cast<int16_t>(static_cast<int32_t>(in[done + i]) * vol / 100);
        }
        if ((*bq)->Enqueue(bq, slice, static_cast<SLuint32>(n * sizeof(int16_t))) !=
            SL_RESULT_SUCCESS) {
            /* The output went away under us (a route change): drop the
             * player; the next write opens a new one. */
            closeDevice();
            return ESP_FAIL;
        }
        next = (next + 1) % BUFFERS;
        done += n;
        *written = done * sizeof(int16_t);
    }
    return ESP_OK;
}

esp_err_t i2s_zero_dma_buffer(i2s_port_t) {
    std::lock_guard<std::mutex> lock(deviceLock);
    if (bq) {
        /* What is queued is dropped: Clear() returns no callbacks, so the
         * count goes back to empty with it. */
        (*bq)->Clear(bq);
        {
            std::lock_guard<std::mutex> lock(queueLock);
            queued = 0;
        }
        slotFree.notify_all();
    }
    return ESP_OK;
}
