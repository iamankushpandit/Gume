// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* HostCardFolders on Android (host/src/HostCardFolders.h): apps/ at the top
 * of each removable volume Android has mounted -- a microSD card in the
 * tablet's slot, a USB stick on its port -- the same place every console
 * reads a card's games from (docs/WASM_SPIKE.md).
 *
 * Android knows which volumes there are and an app may not mount anything,
 * so the list is Android's, asked of java/.../BrainoCards.java: once here,
 * on the firmware's thread, the first time the folders are wanted, and again
 * every time Android says a volume was mounted, ejected, unmounted or pulled
 * out -- a broadcast on the activity's main thread, which hands the new list
 * to cardsChanged() below. That is the RG40XX V's second slot again: the
 * folder comes and goes with the card, and the loop's two-second look
 * (HostWasmFiles.cpp) sees what is in it. A device with no removable volume
 * -- no slot, or nothing in it -- has no folder, and so no card games: that
 * is decided from the device, never from a list of models.
 *
 * A console whose profile takes no cards (the Meta Portal+) never asks: no
 * receiver, no look at storage at all.
 *
 * The log says how many volumes there are, never their paths: a removable
 * volume's path carries its file system's serial number, which names that
 * card. */

#if GUME_CARD_GAMES

#include "HostCardFolders.h"

#include "HostAndroid.h"
#include "HostConsole.h"

#include <android_native_app_glue.h>
#include <jni.h>

#include <atomic>
#include <cstdio>
#include <mutex>

namespace {

constexpr const char* CARDS_CLASS = "io.github.iamankushpandit.braino.BrainoCards";

std::mutex guard;
std::vector<std::string> now;        // under guard
std::vector<HostCardFolders::Volume> volumes;   // under guard: now's, with where each saves
std::atomic<uint32_t> moved{1};
std::once_flag started;

bool cleared(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionDescribe();
    e->ExceptionClear();
    return true;
}

/* A new list of volume roots, one a line, each with Braino's own folder on
 * it after a tab (BrainoCards.java). From the main thread (a broadcast) or
 * the firmware's (start()). */
void take(JNIEnv* e, jstring roots) {
    std::string text;
    if (roots != nullptr) {
        if (const char* s = e->GetStringUTFChars(roots, nullptr)) {
            text = s;
            e->ReleaseStringUTFChars(roots, s);
        }
    }
    std::vector<HostCardFolders::Volume> nextVolumes = HostCardFolders::volumesIn(text);
    std::vector<std::string> next;
    unsigned saving = 0;
    for (const HostCardFolders::Volume& v : nextVolumes) {
        next.push_back(v.apps);
        if (!v.saves.empty()) ++saving;
    }
    const unsigned count = static_cast<unsigned>(next.size());
    {
        std::lock_guard<std::mutex> hold(guard);
        bool same = next == now;
        for (size_t i = 0; same && i < volumes.size(); ++i) same = volumes[i].saves == nextVolumes[i].saves;
        if (same) return;
        now.swap(next);
        volumes.swap(nextVolumes);
    }
    moved.fetch_add(1);
    /* How many can keep a game's saves, never where: the folder is on the
     * card, under a path that carries its serial number. */
    std::printf("[cards] android: %u removable volume%s, %u with a folder for saves\n", count,
                count == 1 ? "" : "s", saving);
    std::fflush(stdout);
}

void JNICALL nativeCardsChanged(JNIEnv* e, jclass, jstring roots) { take(e, roots); }

/* The APK's own class, through the activity's class loader: FindClass() on a
 * native thread searches only the system's. */
jclass loadCardsClass(JNIEnv* e, jobject activity) {
    jclass ctx = e->FindClass("android/content/Context");
    jobject loader = e->CallObjectMethod(
        activity, e->GetMethodID(ctx, "getClassLoader", "()Ljava/lang/ClassLoader;"));
    e->DeleteLocalRef(ctx);
    if (cleared(e) || !loader) return nullptr;
    jclass loaderClass = e->GetObjectClass(loader);
    jstring name = e->NewStringUTF(CARDS_CLASS);
    auto* cls = static_cast<jclass>(e->CallObjectMethod(
        loader, e->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"),
        name));
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(loaderClass);
    e->DeleteLocalRef(loader);
    if (cleared(e) || !cls) return nullptr;
    return cls;
}

void start() {
    if (HostConsole::detect().cards == HostConsole::Cards::None) {
        std::printf("[cards] android: this console takes no cards\n");
        return;
    }
    android_app* app = HostAndroid::app();
    if (!app || !app->activity || !app->activity->vm) return;
    JavaVM* vm = app->activity->vm;
    JNIEnv* e = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) != JNI_OK &&
        (vm->AttachCurrentThread(&e, nullptr) != JNI_OK || !e)) {
        return;
    }
    jobject activity = app->activity->clazz;
    jclass cls = loadCardsClass(e, activity);
    if (!cls) {
        std::printf("[cards] android: BrainoCards is missing; no card games\n");
        return;
    }
    static const JNINativeMethod methods[] = {
        {"cardsChanged", "(Ljava/lang/String;)V", reinterpret_cast<void*>(nativeCardsChanged)},
    };
    const bool bound = e->RegisterNatives(cls, methods, 1) == JNI_OK;
    if (cleared(e) || !bound) {
        std::printf("[cards] android: cardsChanged is not wired; no card games\n");
        e->DeleteLocalRef(cls);
        return;
    }
    const jmethodID watch = e->GetStaticMethodID(cls, "watch", "(Landroid/app/Activity;)Ljava/lang/String;");
    auto* roots = !cleared(e) && watch
                      ? static_cast<jstring>(e->CallStaticObjectMethod(cls, watch, activity))
                      : nullptr;
    if (cleared(e)) {
        std::printf("[cards] android: removable volumes cannot be listed; no card games\n");
    } else {
        take(e, roots);
        /* Said once even with no volume, so the log answers "was a card
         * looked for at all". */
        std::lock_guard<std::mutex> hold(guard);
        if (now.empty()) std::printf("[cards] android: no removable volume\n");
    }
    if (roots) e->DeleteLocalRef(roots);
    e->DeleteLocalRef(cls);
    std::fflush(stdout);
}

}   // namespace

namespace HostCardFolders {

void current(std::vector<std::string>& out) {
    std::call_once(started, start);
    std::lock_guard<std::mutex> hold(guard);
    out = now;
}

uint32_t generation() {
    std::call_once(started, start);
    return moved.load();
}

bool cardIn() {
    generation();   // the first question of either starts the watch
    std::lock_guard<std::mutex> hold(guard);
    return !now.empty();
}

std::string spoken(const std::string& folder) {
    if (folder.empty()) return folder;
    std::lock_guard<std::mutex> hold(guard);
    for (size_t i = 0; i < now.size(); ++i) {
        if (now[i] == folder) return "removable volume " + std::to_string(i + 1) + ", apps";
    }
    return "a removable volume taken out";
}

/* Braino's own folder on that volume, Android/data/<package>/apps, as
 * Android named it; empty for a card taken out or one Android gives Braino
 * no folder on. Never a folder on another volume (volumesIn()). */
std::string savesRoot(const std::string& folder) {
    std::lock_guard<std::mutex> hold(guard);
    return savesOnVolumes(volumes, folder);
}

}   // namespace HostCardFolders

#endif  // GUME_CARD_GAMES
