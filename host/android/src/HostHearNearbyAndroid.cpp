// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Android's answer to HearNearby (src/hal/HearNearby.h): the location
 * permission and the device's location switch stand between an app and what
 * is on the air. Through java/.../BrainoHear.java, which asks whether they
 * are on and never where the device is. Replaces host/src/HostHearNearby.cpp.
 *
 * Every call comes from the firmware's own thread, but bluetoothHeard(),
 * which comes from Android's. What Android says is kept for a second: it is
 * asked for every frame by the scanner. */

#include "hal/HearNearby.h"

#include <Arduino.h>

#include "HostAndroid.h"
#include "HostHearWords.h"

#include <android_native_app_glue.h>
#include <jni.h>

#include <atomic>
#include <cstdio>

namespace {

constexpr const char* HEAR_CLASS = "io.github.iamankushpandit.braino.BrainoHear";
constexpr uint32_t FRESH_MS = 1000;
/* Longer than any gap between two Bluetooth devices in a home, and short
 * enough that a scan gone deaf is said within a minute. */
constexpr uint32_t HEARD_MS = 30000;
/* BrainoHear.look()'s bits. */
constexpr int PERMISSION = 1, LOCATION_ON = 2, MISSING_KIND = 4, SCREEN_ON = 8, PAUSES = 16;

jclass hear = nullptr;
bool looked = false;
HearNearby::Facts facts;
uint32_t factsAt = 0;
bool factsEver = false;
int saidLast = -1;
std::atomic<uint32_t> heardAt{0};   // 0: never

bool cleared(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionClear();
    return true;
}

JNIEnv* env() {
    android_app* app = HostAndroid::app();
    if (!app || !app->activity || !app->activity->vm) return nullptr;
    JNIEnv* e = nullptr;
    JavaVM* vm = app->activity->vm;
    if (vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) != JNI_OK &&
        (vm->AttachCurrentThread(&e, nullptr) != JNI_OK || !e)) {
        return nullptr;
    }
    return e;
}

/* The APK's class, loaded once through the activity's class loader. */
jclass hearClass(JNIEnv* e) {
    if (looked) return hear;
    jobject act = HostAndroid::app()->activity->clazz;
    if (!act) return nullptr;
    looked = true;
    jclass ctx = e->FindClass("android/content/Context");
    jobject loader = e->CallObjectMethod(
        act, e->GetMethodID(ctx, "getClassLoader", "()Ljava/lang/ClassLoader;"));
    e->DeleteLocalRef(ctx);
    if (cleared(e) || !loader) return nullptr;
    jclass loaderClass = e->GetObjectClass(loader);
    jstring name = e->NewStringUTF(HEAR_CLASS);
    auto* cls = static_cast<jclass>(e->CallObjectMethod(
        loader, e->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"),
        name));
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(loaderClass);
    e->DeleteLocalRef(loader);
    if (cleared(e) || !cls) return nullptr;
    hear = static_cast<jclass>(e->NewGlobalRef(cls));
    e->DeleteLocalRef(cls);
    return hear;
}

/* Where Android cannot be asked, nothing is claimed to be in the way: the
 * default Facts hear. */
const HearNearby::Facts& look() {
    const uint32_t now = millis();
    if (!factsEver || now - factsAt >= FRESH_MS) {
        factsEver = true;
        factsAt = now;
        HearNearby::Facts f;
        JNIEnv* e = env();
        jclass cls = e ? hearClass(e) : nullptr;
        jmethodID m = cls ? e->GetStaticMethodID(cls, "look", "(Landroid/app/Activity;)I") : nullptr;
        if (m) {
            const int bits = e->CallStaticIntMethod(cls, m, HostAndroid::app()->activity->clazz);
            if (!cleared(e)) {
                f.asks = true;
                f.permission = (bits & PERMISSION) != 0;
                f.locationOn = (bits & LOCATION_ON) != 0;
                f.missingKind = (bits & MISSING_KIND) != 0;
                f.screenOn = (bits & SCREEN_ON) != 0;
                f.pauses = (bits & PAUSES) != 0;
            }
        } else if (e) {
            cleared(e);
        }
        facts = f;
    }
    /* Only an Android that leaves the scan running can show that it delivers
     * with location off; where it is stopped, what was heard is from before. */
    const uint32_t heard = heardAt.load();
    facts.heardLately = !facts.pauses && heard != 0 && now - heard < HEARD_MS;
    const int says = static_cast<int>(HearNearby::decide(facts));
    if (says != saidLast) {
        saidLast = says;
        static const char* const TEXT[] = {"may listen", "no location permission",
                                           "location is off", "location is on a kind it lacks"};
        std::printf("[hear] android: %s\n", TEXT[says]);
        std::fflush(stdout);
    }
    return facts;
}

/* A static method that takes the activity, and a flag where `sig` says so. */
void tell(const char* method, const char* sig, bool flag) {
    JNIEnv* e = env();
    jclass cls = e ? hearClass(e) : nullptr;
    if (!cls) return;
    jmethodID m = e->GetStaticMethodID(cls, method, sig);
    if (cleared(e) || !m) return;
    e->CallStaticVoidMethod(cls, m, HostAndroid::app()->activity->clazz, flag ? JNI_TRUE : JNI_FALSE);
    cleared(e);
}

void askPermission(bool pressed) { tell("askPermission", "(Landroid/app/Activity;Z)V", pressed); }

}   // namespace

void HostAndroid::bluetoothHeard() {
    const uint32_t now = millis();
    heardAt = now == 0 ? 1 : now;
}

HearNearby::Can HearNearby::now() { return decide(look()); }
bool HearNearby::mayListenNow() { return mayListen(look()); }
const char* HearNearby::words(Words w) { return HostHearWords::of(w, now()); }

void HearNearby::switchedOn() {
    if (now() == Can::NoPermission) askPermission(false);
}

void HearNearby::fix() {
    const Can can = now();
    if (can == Can::NoPermission) {
        askPermission(true);
    } else if (can != Can::Hear) {
        tell("openLocation", "(Landroid/app/Activity;)V", false);
    }
}
