// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Braino's volume as Android's media volume (HostAndroid.h,
 * HostAndroidVolume). The firmware's sound is played on the music stream
 * (OpenSL ES's default), and Android scales that stream by its own volume
 * before the speaker. Braino scaled the samples by its slider as well, so the
 * two multiplied: the slider at the top and the tablet's volume at a third was
 * a quiet console, and nothing on either screen said why.
 *
 * So Braino's slider DRIVES the media volume, and the samples leave at full
 * scale. The slider's travel, 0 to the board's ceiling, is the stream's whole
 * range of steps: the top of one is the top of the other. On a kiosk Braino's
 * slider is the only volume control anybody can reach, which is why it is the
 * one that leads. The device's volume keys still work -- the activity sends
 * them to the music stream, not the ringer -- and a change made that way is
 * read back (takeOutside()) and becomes Braino's setting, so the two cannot
 * drift apart in either direction. At start the device's level stands:
 * Android keeps it across a restart, and Braino adopting it means nothing
 * jumps when the app opens. A level set after that is put on the device, and
 * a new console sets one straight away, the medium its first-time setup shows
 * (src/hal/StartLevels.h). AndroidVolumeLevel.h decides which level counts.
 *
 * Where Android will not let an app set the stream -- a device with fixed
 * volume, or no AudioManager -- control() is false and the samples are
 * scaled as before.
 *
 * All the JNI is on this file's own thread, every POLL_MS: set() only stores
 * a number, so the Settings slider never waits on a binder call. */

#include "HostAndroid.h"
#include "SystemLevels.h"

#include "AndroidVolumeLevel.h"

#include <android_native_app_glue.h>
#include <jni.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>

namespace {

constexpr int STREAM_MUSIC = 3;   // AudioManager.STREAM_MUSIC
constexpr auto POLL = std::chrono::milliseconds(300);

std::once_flag started;
std::atomic<bool> controls{false};
std::atomic<uint8_t> ceiling{100};
std::mutex levelLock;
AndroidVolumeLevel level;   // with levelLock held

bool cleared(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionClear();
    return true;
}

/* The slider's travel and the stream's range, both ways: SystemLevels.h,
 * host-tested. */
int toIndex(int percent, int top, int maxIndex) {
    return SystemLevels::volumeIndex(percent, top, maxIndex);
}

int toPercent(int index, int top, int maxIndex) {
    return SystemLevels::volumePercent(index, top, maxIndex);
}

void tabletAt(int index, int maxIndex) {
    std::lock_guard<std::mutex> hold(levelLock);
    level.tabletAt(toPercent(index, ceiling, maxIndex));
}

bool takeWanted(int& percent) {
    std::lock_guard<std::mutex> hold(levelLock);
    return level.takeWanted(percent);
}

void run() {
    android_app* app = HostAndroid::app();
    if (!app || !app->activity || !app->activity->vm) return;
    JNIEnv* e = nullptr;
    if (app->activity->vm->AttachCurrentThread(&e, nullptr) != JNI_OK || !e) return;
    jobject activity = app->activity->clazz;

    jclass ctxClass = e->FindClass("android/content/Context");
    jmethodID getService =
        e->GetMethodID(ctxClass, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
    jstring name = e->NewStringUTF("audio");
    jobject local = e->CallObjectMethod(activity, getService, name);
    e->DeleteLocalRef(name);
    if (cleared(e) || !local) {
        std::printf("[audio] host: no AudioManager; Braino scales its own sound\n");
        return;
    }
    jobject am = e->NewGlobalRef(local);
    e->DeleteLocalRef(local);
    jclass amClass = e->GetObjectClass(am);
    jmethodID getMax = e->GetMethodID(amClass, "getStreamMaxVolume", "(I)I");
    jmethodID getVol = e->GetMethodID(amClass, "getStreamVolume", "(I)I");
    jmethodID setVol = e->GetMethodID(amClass, "setStreamVolume", "(III)V");
    jmethodID isFixed = e->GetMethodID(amClass, "isVolumeFixed", "()Z");
    const int maxIndex = e->CallIntMethod(am, getMax, STREAM_MUSIC);
    const bool fixed = e->CallBooleanMethod(am, isFixed) == JNI_TRUE;
    if (cleared(e) || maxIndex <= 0 || fixed) {
        std::printf("[audio] host: Android's media volume is %s; Braino scales its own sound\n",
                    fixed ? "fixed on this device" : "not available");
        return;
    }

    /* The volume keys turn the media stream while Braino is in front, not
     * the ringer a phone would otherwise give them. */
    jclass actClass = e->GetObjectClass(activity);
    jmethodID keys = e->GetMethodID(actClass, "setVolumeControlStream", "(I)V");
    if (keys) e->CallVoidMethod(activity, keys, STREAM_MUSIC);
    cleared(e);

    int last = e->CallIntMethod(am, getVol, STREAM_MUSIC);
    cleared(e);
    tabletAt(last, maxIndex);   // stands, unless a level has been chosen already
    controls = true;
    std::printf("[audio] host: volume is Android's media volume (%d of %d)\n", last, maxIndex);
    std::fflush(stdout);

    for (;;) {
        std::this_thread::sleep_for(POLL);
        int percent = 0;
        if (takeWanted(percent)) {
            const int index = toIndex(percent, ceiling, maxIndex);
            if (index != last) {
                e->CallVoidMethod(am, setVol, STREAM_MUSIC, index, 0);
                if (!cleared(e)) last = index;
            }
            continue;
        }
        const int now = e->CallIntMethod(am, getVol, STREAM_MUSIC);
        if (cleared(e) || now == last) continue;
        last = now;
        tabletAt(now, maxIndex);
        std::printf("[audio] host: media volume set outside Braino, %d of %d\n", now, maxIndex);
        std::fflush(stdout);
    }
}

}   // namespace

namespace HostAndroidVolume {

void set(uint8_t percent, uint8_t top) {
    ceiling = top ? top : 100;
    {
        std::lock_guard<std::mutex> hold(levelLock);
        level.set(percent);
    }
    std::call_once(started, [] { std::thread(run).detach(); });
}

bool control() { return controls; }

bool takeOutside(uint8_t& percent) {
    int v = 0;
    std::lock_guard<std::mutex> hold(levelLock);
    if (!level.takeOutside(v)) return false;
    percent = static_cast<uint8_t>(v);
    return true;
}

}   // namespace HostAndroidVolume
