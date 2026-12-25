// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Android's answer to ScreenPin (src/hal/ScreenPin.h): screen pinning, and
 * the full kiosk when Braino is the device owner, through
 * java/.../BrainoKiosk.java. Replaces host/src/HostScreenPin.cpp, which
 * answers no on Linux. docs/ANDROID-KIOSK.md is the owner's guide.
 *
 * Every call comes from the firmware's own thread, which android_main() runs
 * on and which is attached to the VM already. The class is loaded once,
 * through the activity's class loader (FindClass() on a native thread sees
 * only the system's), and kept as a global reference.
 *
 * pinned() is asked when Settings draws its Admin tab, and it is a call
 * across to Android's activity service, so the answer is kept for a second;
 * owned() changes only through giveBack(), so it is asked once. */

#include "hal/ScreenPin.h"

#include <Arduino.h>

#include "HostAndroid.h"
#include "HostKioskWords.h"

#include <android_native_app_glue.h>
#include <jni.h>

#include <cstdio>

namespace {

constexpr const char* KIOSK_CLASS = "io.github.iamankushpandit.braino.BrainoKiosk";
constexpr uint32_t PINNED_FRESH_MS = 1000;

jclass kiosk = nullptr;
bool looked = false;
int ownedKnown = -1;   // -1 not asked yet
bool pinnedCached = false;
uint32_t pinnedAt = 0;
bool pinnedEver = false;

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

jobject activity() {
    android_app* app = HostAndroid::app();
    return app && app->activity ? app->activity->clazz : nullptr;
}

/* The APK's class, loaded once. Null if it is missing, which leaves the
 * tablet as it is and Braino saying it cannot keep it. */
jclass kioskClass(JNIEnv* e) {
    if (looked) return kiosk;
    looked = true;
    jobject act = activity();
    if (!act) return nullptr;
    jclass ctx = e->FindClass("android/content/Context");
    jobject loader = e->CallObjectMethod(
        act, e->GetMethodID(ctx, "getClassLoader", "()Ljava/lang/ClassLoader;"));
    e->DeleteLocalRef(ctx);
    if (cleared(e) || !loader) return nullptr;
    jclass loaderClass = e->GetObjectClass(loader);
    jstring name = e->NewStringUTF(KIOSK_CLASS);
    auto* cls = static_cast<jclass>(e->CallObjectMethod(
        loader, e->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"),
        name));
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(loaderClass);
    e->DeleteLocalRef(loader);
    if (cleared(e) || !cls) {
        std::printf("[kiosk] android: BrainoKiosk is missing; the tablet cannot be kept on Braino\n");
        std::fflush(stdout);
        return nullptr;
    }
    kiosk = static_cast<jclass>(e->NewGlobalRef(cls));
    e->DeleteLocalRef(cls);
    return kiosk;
}

/* A static boolean method taking the activity. False on any failure. */
bool askBool(const char* method) {
    JNIEnv* e = env();
    jclass cls = e ? kioskClass(e) : nullptr;
    if (!cls) return false;
    jmethodID m = e->GetStaticMethodID(cls, method, "(Landroid/app/Activity;)Z");
    if (cleared(e) || !m) return false;
    const jboolean answer = e->CallStaticBooleanMethod(cls, m, activity());
    if (cleared(e)) return false;
    return answer == JNI_TRUE;
}

}   // namespace

bool ScreenPin::available() {
    JNIEnv* e = env();
    return e && kioskClass(e);
}

bool ScreenPin::owned() {
    if (ownedKnown < 0) {
        ownedKnown = askBool("owned") ? 1 : 0;
        std::printf("[kiosk] android: %s\n",
                    ownedKnown ? "Braino is the device owner" : "Braino is not the device owner");
        std::fflush(stdout);
    }
    return ownedKnown == 1;
}

void ScreenPin::pin(bool on) {
    JNIEnv* e = env();
    jclass cls = e ? kioskClass(e) : nullptr;
    if (!cls) return;
    jmethodID m = e->GetStaticMethodID(cls, "pin", "(Landroid/app/Activity;Z)V");
    if (cleared(e) || !m) return;
    e->CallStaticVoidMethod(cls, m, activity(), on ? JNI_TRUE : JNI_FALSE);
    cleared(e);
    pinnedEver = true;
    pinnedAt = millis() - PINNED_FRESH_MS;   // asked again at the next look
    std::printf("[kiosk] android: %s\n", on ? "pin asked for" : "unpin asked for");
    std::fflush(stdout);
}

bool ScreenPin::pinned() {
    const uint32_t now = millis();
    if (!pinnedEver || now - pinnedAt >= PINNED_FRESH_MS) {
        pinnedCached = askBool("pinned");
        pinnedAt = now;
        pinnedEver = true;
    }
    return pinnedCached;
}

const char* ScreenPin::words(Words w) { return HostKioskWords::of(w); }

bool ScreenPin::giveBack() {
    if (!owned()) return false;
    const bool done = askBool("giveBack");
    if (done) ownedKnown = 0;
    pinnedAt = millis() - PINNED_FRESH_MS;
    return done;
}
