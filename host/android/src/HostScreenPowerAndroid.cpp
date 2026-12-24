// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* HostScreenPower on Android: the screen itself goes off while the firmware's
 * panel sleeps. It replaces host/src/HostScreenPower.cpp for this build.
 *
 * A handheld build switches its backlight off through the kernel. An Android
 * app may not -- /sys/class/backlight is closed to it -- and the window kept
 * the screen on (FLAG_KEEP_SCREEN_ON) so that Android's own timeout could not
 * blank it before Braino's. So "asleep" used to mean black frames under a lit
 * lamp on a device that never slept: measured on the Galaxy Tab A, about
 * 80 mA more than Android's own screen-off.
 *
 * Now Sleep In hands the screen back to Android (BrainoScreen.release()), which
 * turns it off as it would for any idle app, and Sleep Out takes it again
 * (BrainoScreen.hold()), turning it on if Android had switched it off. Waking
 * is Android's: the power button on the tablet, a tap on the Portal+, whose
 * touch controller sends a wake key. When the screen comes back with the
 * firmware still asleep, HostPlatformAndroid.cpp presses BOOT once, so the
 * firmware wakes exactly as a board does for that key -- to the hold-to-unlock
 * screen, if the owner keeps it on. */

#include "HostAndroid.h"
#include "HostBattery.h"
#include "HostScreenPower.h"

#include <android_native_app_glue.h>
#include <jni.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace {

constexpr const char* SCREEN_CLASS = "io.github.iamankushpandit.braino.BrainoScreen";

jclass screenClass = nullptr;
jmethodID releaseMethod = nullptr;
jmethodID holdMethod = nullptr;
jmethodID interactiveMethod = nullptr;
jmethodID brightnessMethod = nullptr;
jmethodID systemBrightnessMethod = nullptr;
bool released = false;
/* Since release(): whether Android has been seen with the screen off. The
 * screen stays on for a few seconds after release(), and that is not it
 * coming back. */
bool sawOff = false;
uint32_t lastAskMs = 0;
constexpr uint32_t ASK_EVERY_MS = 200;

/* The firmware's thread, attached once; it lives as long as the process. */
JNIEnv* env() {
    android_app* app = HostAndroid::app();
    if (!app || !app->activity || !app->activity->vm) return nullptr;
    JavaVM* vm = app->activity->vm;
    JNIEnv* e = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) == JNI_OK) return e;
    if (vm->AttachCurrentThread(&e, nullptr) != JNI_OK) return nullptr;
    return e;
}

bool cleared(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionDescribe();
    e->ExceptionClear();
    return true;
}

/* The APK's own class, through the activity's class loader: FindClass() on a
 * native thread searches only the system's. */
jclass loadScreenClass(JNIEnv* e, jobject activity) {
    jclass ctx = e->FindClass("android/content/Context");
    jobject loader = e->CallObjectMethod(
        activity, e->GetMethodID(ctx, "getClassLoader", "()Ljava/lang/ClassLoader;"));
    e->DeleteLocalRef(ctx);
    if (cleared(e) || !loader) return nullptr;
    jclass loaderClass = e->GetObjectClass(loader);
    jstring name = e->NewStringUTF(SCREEN_CLASS);
    auto* cls = static_cast<jclass>(e->CallObjectMethod(
        loader, e->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"),
        name));
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(loaderClass);
    e->DeleteLocalRef(loader);
    if (cleared(e) || !cls) return nullptr;
    jclass global = static_cast<jclass>(e->NewGlobalRef(cls));
    e->DeleteLocalRef(cls);
    return global;
}

jobject activity() {
    android_app* app = HostAndroid::app();
    return app && app->activity ? app->activity->clazz : nullptr;
}

/* Set on the activity's main thread by BrainoActivity.onNewIntent(), taken on
 * the firmware's. */
std::atomic<bool> homeRequested{false};

void JNICALL nativeHomePressed(JNIEnv*, jclass) { homeRequested = true; }

/* Android's own word on the charger, from BrainoActivity's battery receiver
 * (on the main thread); HostBattery keeps it in an atomic. */
void JNICALL nativeBatteryPlugged(JNIEnv*, jclass, jboolean plugged) {
    HostBattery::setPluggedBySystem(plugged == JNI_TRUE);
}

/* BrainoActivity.homePressed() and batteryPlugged(), bound to the activity's
 * own class: it is the object the system started, so no class loader is
 * needed to find it. Then BrainoActivity.watchBattery() starts the receiver,
 * which answers at once with the current state (the broadcast is sticky). */
void bindHome(JNIEnv* e, jobject a) {
    jclass cls = e->GetObjectClass(a);
    static const JNINativeMethod methods[] = {
        {"homePressed", "()V", reinterpret_cast<void*>(nativeHomePressed)},
        {"batteryPlugged", "(Z)V", reinterpret_cast<void*>(nativeBatteryPlugged)},
    };
    const bool ok = e->RegisterNatives(cls, methods, 2) == JNI_OK;
    if (cleared(e) || !ok) {
        std::printf("[display] host: the Home key is not wired (not BrainoActivity?)\n");
        e->DeleteLocalRef(cls);
        return;
    }
    const jmethodID watch = e->GetStaticMethodID(cls, "watchBattery", "(Landroid/app/Activity;)V");
    if (!cleared(e) && watch) {
        e->CallStaticVoidMethod(cls, watch, a);
        if (cleared(e)) std::printf("[battery] host: the battery receiver did not start\n");
    }
    e->DeleteLocalRef(cls);
}

}   // namespace

namespace HostScreenPower {

void begin() {
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a) return;
    bindHome(e, a);
    screenClass = loadScreenClass(e, a);
    if (screenClass) {
        releaseMethod = e->GetStaticMethodID(screenClass, "release", "(Landroid/app/Activity;)Z");
        holdMethod = e->GetStaticMethodID(screenClass, "hold", "(Landroid/app/Activity;)V");
        interactiveMethod =
            e->GetStaticMethodID(screenClass, "interactive", "(Landroid/app/Activity;)Z");
        if (cleared(e)) releaseMethod = holdMethod = interactiveMethod = nullptr;
        brightnessMethod =
            e->GetStaticMethodID(screenClass, "brightness", "(Landroid/app/Activity;F)V");
        if (cleared(e)) brightnessMethod = nullptr;
        systemBrightnessMethod =
            e->GetStaticMethodID(screenClass, "systemBrightness", "(Landroid/app/Activity;)Z");
        if (cleared(e)) systemBrightnessMethod = nullptr;
    }
    if (releaseMethod && holdMethod && interactiveMethod) {
        std::printf("[display] host: the screen goes off through Android while Braino sleeps\n");
    } else {
        std::printf("[display] host: no screen control; asleep draws black under a lit screen\n");
    }
    std::fflush(stdout);
}

void setAwake(bool awake) {
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a || !releaseMethod || !holdMethod || !interactiveMethod) return;
    if (!awake) {
        const bool now = e->CallStaticBooleanMethod(screenClass, releaseMethod, a) == JNI_TRUE;
        if (cleared(e)) return;
        released = true;
        sawOff = false;
        std::printf("[display] host: screen handed to Android, off %s\n",
                    now ? "now" : "at Android's own timeout");
    } else {
        e->CallStaticVoidMethod(screenClass, holdMethod, a);
        if (cleared(e)) return;
        if (released) std::printf("[display] host: screen held on again\n");
        released = false;
    }
    std::fflush(stdout);
}

/* No HDMI here: the window is the only picture. */
void setPanelShown(bool) {}

/* The window goes with the process; nothing to put back. */
void restore() {}

/* Android does not tell an app how bright the lamp is. */
int16_t lampPercent() { return -1; }

}   // namespace HostScreenPower

namespace HostAndroidScreen {

bool systemInsets(int out[4]) {
    out[0] = out[1] = out[2] = out[3] = 0;
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a) return false;
    if (!screenClass) screenClass = loadScreenClass(e, a);
    if (!screenClass) return false;
    const jmethodID insets =
        e->GetStaticMethodID(screenClass, "insets", "(Landroid/app/Activity;)[I");
    if (cleared(e) || !insets) return false;
    auto* arr = static_cast<jintArray>(e->CallStaticObjectMethod(screenClass, insets, a));
    if (cleared(e) || !arr) return false;
    jint v[4] = {0, 0, 0, 0};
    if (e->GetArrayLength(arr) == 4) e->GetIntArrayRegion(arr, 0, 4, v);
    e->DeleteLocalRef(arr);
    if (cleared(e)) return false;
    for (int i = 0; i < 4; ++i) out[i] = v[i] > 0 ? static_cast<int>(v[i]) : 0;
    return true;
}

bool windowSize(int& w, int& h) {
    w = h = 0;
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a) return false;
    if (!screenClass) screenClass = loadScreenClass(e, a);
    if (!screenClass) return false;
    const jmethodID size =
        e->GetStaticMethodID(screenClass, "windowSize", "(Landroid/app/Activity;)[I");
    if (cleared(e) || !size) return false;
    auto* arr = static_cast<jintArray>(e->CallStaticObjectMethod(screenClass, size, a));
    if (cleared(e) || !arr) return false;
    jint v[2] = {0, 0};
    if (e->GetArrayLength(arr) == 2) e->GetIntArrayRegion(arr, 0, 2, v);
    e->DeleteLocalRef(arr);
    if (cleared(e)) return false;
    w = v[0] > 0 ? static_cast<int>(v[0]) : 0;
    h = v[1] > 0 ? static_cast<int>(v[1]) : 0;
    return w > 0 && h > 0;
}

bool takeHomePress() { return homeRequested.exchange(false); }

void setBrightness(float level) {
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a || !brightnessMethod) return;
    e->CallStaticVoidMethod(screenClass, brightnessMethod, a, static_cast<jfloat>(level));
    if (cleared(e)) return;
    std::printf("[display] host: screen brightness %d%%\n", static_cast<int>(level * 100.0f + 0.5f));
    std::fflush(stdout);
}

bool brightnessIsSystems() {
    static bool known = false;
    static bool answer = true;
    static std::chrono::steady_clock::time_point asked;
    const auto now = std::chrono::steady_clock::now();
    if (known && now - asked < std::chrono::seconds(2)) return answer;
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a || !systemBrightnessMethod) return answer;
    const bool may = e->CallStaticBooleanMethod(screenClass, systemBrightnessMethod, a) == JNI_TRUE;
    if (cleared(e)) return answer;
    known = true;
    answer = may;
    asked = now;
    return answer;
}

bool cameBackOn(uint32_t nowMs) {
    if (!released || !interactiveMethod) return false;
    if (nowMs - lastAskMs < ASK_EVERY_MS) return false;
    lastAskMs = nowMs;
    JNIEnv* e = env();
    jobject a = activity();
    if (!e || !a) return false;
    const bool on = e->CallStaticBooleanMethod(screenClass, interactiveMethod, a) == JNI_TRUE;
    if (cleared(e)) return false;
    if (!on) {
        sawOff = true;
        return false;
    }
    if (!sawOff) return false;
    sawOff = false;
    std::printf("[display] host: Android turned the screen back on; waking\n");
    std::fflush(stdout);
    return true;
}

}   // namespace HostAndroidScreen
