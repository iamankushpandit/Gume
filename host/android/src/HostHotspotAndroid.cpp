// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* HostHotspot on Android (host/src/HostHotspot.h; the Linux one runs the
 * image's braino-hotspot script, which an app has no right to).
 *
 * Android 8 and later let an app start a "local-only hotspot" for itself
 * (java/.../BrainoHotspot.java): a network with a name and password Android
 * makes up afresh each time, WPA2, and no way out to the internet. Braino
 * asks for one when HotspotPolicy says so -- a device with an HDMI socket,
 * not on Wi-Fi after the grace -- exactly as the Linux consoles make theirs;
 * if Android says no -- an older Android, location off, the device already
 * sharing its connection, a tablet that has no such hotspot -- phones join
 * over the network the tablet is on, as before.
 *
 * Android keeps saved networks of its own that Braino cannot see, and joins
 * them by itself, so a tablet is always given the grace before a hotspot.
 *
 * Android's hotspot answers no DNS of Braino's, so a phone that joins it is
 * not taken to the page by itself: the join card shows two codes, the
 * network and then the page (Network::portal is false). */
#include "HostHotspot.h"

#include "HostAndroid.h"
#include "HostWifiOs.h"
#include "HotspotPolicy.h"

#include <android_native_app_glue.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <jni.h>
#include <net/if.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

namespace HostHotspot {
namespace {

std::atomic<bool> isUp{false};
std::atomic<bool> hdmiOffered{false};
std::atomic<unsigned> phones{0};
/* Android is being asked for its hotspot, which takes up to ten seconds, and
 * the lock that is held meanwhile: a join asked for in those seconds waits
 * for the answer (yieldRadio()) rather than begin under a hotspot that is
 * about to come up. Never taken by the frame loop. */
std::mutex askLock;
std::atomic<bool> asking{false};
struct Asking {
    std::lock_guard<std::mutex> held{askLock};
    Asking() { asking = true; }
    ~Asking() { asking = false; }
};
/* The hotspot that is up, handed back if start() is asked again; cleared
 * the moment it goes, so its password outlives it nowhere. Under ownLock,
 * and so is the time phones have waited for a network: kept across start()
 * calls, and started again after stop(). */
std::mutex ownLock;
Network ownNet;
HotspotPolicy::Unjoined unjoined;

uint32_t nowMs() {
    return static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now().time_since_epoch())
                                     .count());
}

bool stationJoined() {
    const HostWifiOs::Link l = HostWifiOs::link();
    return l.associated && l.hasAddress;
}

/* The calling thread's env; a thread attached here is detached again on
 * the way out, since a thread that ends still attached aborts the app. */
struct Jni {
    JavaVM* vm = nullptr;
    JNIEnv* e = nullptr;
    bool attached = false;
    Jni() {
        android_app* app = HostAndroid::app();
        vm = app && app->activity ? app->activity->vm : nullptr;
        if (!vm) return;
        if (vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) == JNI_OK) return;
        attached = vm->AttachCurrentThread(&e, nullptr) == JNI_OK;
        if (!attached) e = nullptr;
    }
    ~Jni() {
        if (attached) vm->DetachCurrentThread();
    }
};

bool cleared(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionClear();
    return true;
}

/* BrainoHotspot, through the activity's class loader: FindClass() on a
 * thread of our own looks only in the system's. */
jclass hotspotClass(JNIEnv* e) {
    android_app* app = HostAndroid::app();
    if (!app || !app->activity) return nullptr;
    jobject act = app->activity->clazz;
    jclass ctx = e->FindClass("android/content/Context");
    jobject loader = e->CallObjectMethod(act, e->GetMethodID(ctx, "getClassLoader", "()Ljava/lang/ClassLoader;"));
    e->DeleteLocalRef(ctx);
    if (cleared(e) || !loader) return nullptr;
    jclass lc = e->GetObjectClass(loader);
    jstring name = e->NewStringUTF("io.github.iamankushpandit.braino.BrainoHotspot");
    auto* cls = static_cast<jclass>(
        e->CallObjectMethod(loader, e->GetMethodID(lc, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"), name));
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(lc);
    e->DeleteLocalRef(loader);
    return cleared(e) ? nullptr : cls;
}

/* Android's hotspot goes. */
void takeDown() {
    Jni jni;
    JNIEnv* e = jni.e;
    jclass cls = e ? hotspotClass(e) : nullptr;
    if (cls) {
        const jmethodID m = e->GetStaticMethodID(cls, "stop", "()V");
        if (m) e->CallStaticVoidMethod(cls, m);
        cleared(e);
        e->DeleteLocalRef(cls);
    }
    if (isUp) {
        std::printf("[hotspot] down\n");
        std::fflush(stdout);
    }
    isUp = false;
    std::lock_guard<std::mutex> g(ownLock);
    ownNet = Network();
}

/* The platform's half of HotspotPolicy::mayMakeOne(): Android 8 is the first
 * that lets an app ask for one. */
bool canMake() {
    android_app* app = HostAndroid::app();
    return app && app->activity && app->activity->sdkVersion >= 26;
}

/* Every up IPv4 address but loopback, by interface. */
struct Addr { std::string iface, text; };
std::vector<Addr> addresses() {
    std::vector<Addr> out;
    ifaddrs* list = nullptr;
    if (::getifaddrs(&list) != 0) return out;
    for (ifaddrs* i = list; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
        if (!(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
        char text[INET_ADDRSTRLEN] = {};
        ::inet_ntop(AF_INET, &reinterpret_cast<const sockaddr_in*>(i->ifa_addr)->sin_addr, text, sizeof text);
        out.push_back(Addr{i->ifa_name, text});
    }
    ::freeifaddrs(list);
    return out;
}

}   // namespace

void offer(bool hdmi) { hdmiOffered = hdmi; }

/* A fallback for a tablet with an HDMI socket (the owner's decision of
 * 2026-12-22, which replaced "no console makes one of its own"). */
bool available() { return HotspotPolicy::mayMakeOne(hdmiOffered, canMake()); }

/* Android keeps the tablet on its network; nothing here to manage. */
bool managesNetwork() { return available(); }

std::string lanAddress() {
    std::string best;
    for (const Addr& a : addresses()) {
        if (a.iface.rfind("wlan", 0) == 0) return a.text;
        if (best.empty() && a.iface.rfind("rmnet", 0) != 0) best = a.text;
    }
    return best;
}

namespace {

/* Android's own local-only hotspot, or an empty Network. */
Network askAndroid() {
    Network n;
    {
        const std::vector<Addr> before = addresses();
        Jni jni;
        JNIEnv* e = jni.e;
        jclass cls = e ? hotspotClass(e) : nullptr;
        if (cls) {
            std::printf("[hotspot] asking Android for a local-only hotspot\n");
            std::fflush(stdout);
            const jmethodID start = e->GetStaticMethodID(cls, "start", "(Landroid/content/Context;)Ljava/lang/String;");
            auto* answer = start ? static_cast<jstring>(e->CallStaticObjectMethod(cls, start, HostAndroid::app()->activity->clazz))
                                 : nullptr;
            if (cleared(e)) answer = nullptr;
            if (answer) {
                const char* c = e->GetStringUTFChars(answer, nullptr);
                const std::string text = c ? c : "";
                if (c) e->ReleaseStringUTFChars(answer, c);
                e->DeleteLocalRef(answer);
                const size_t nl = text.find('\n');
                /* The hotspot's own address: an interface that was not up
                 * before, else the usual names Android gives one. */
                for (const Addr& a : addresses()) {
                    bool fresh = true;
                    for (const Addr& b : before) fresh = fresh && !(a.iface == b.iface && a.text == b.text);
                    const bool apName = a.iface.rfind("swlan", 0) == 0 || a.iface.rfind("ap", 0) == 0 ||
                                        a.iface.rfind("softap", 0) == 0 || a.iface == "wlan1";
                    if (fresh || (n.address.empty() && apName)) n.address = a.text;
                    if (fresh) break;
                }
                if (nl != std::string::npos && !n.address.empty()) {
                    n.own = true;
                    n.portal = false;
                    n.ssid = text.substr(0, nl);
                    n.password = text.substr(nl + 1);
                    isUp = true;
                    {
                        std::lock_guard<std::mutex> g(ownLock);
                        ownNet = n;
                    }
                    std::printf("[hotspot] Android's hotspot is up, at %s\n", n.address.c_str());
                    std::fflush(stdout);
                    e->DeleteLocalRef(cls);
                    return n;
                }
                std::printf("[hotspot] Android's hotspot came up with no address to give phones\n");
                takeDown();
                n = Network();
            }
            e->DeleteLocalRef(cls);
        }
    }
    return Network();
}

}   // namespace

Network start(const std::atomic<bool>& cancelled) {
    Network n;
    bool saidWaiting = false;
    while (available()) {
        if (cancelled) return Network();
        HotspotPolicy::Inputs in;
        in.hdmi = hdmiOffered;
        in.canMake = canMake();
        in.saved = true;   // Android's own saved networks are not Braino's to see
        in.joined = stationJoined();
        in.stationBusy = HostWifiOs::joinState() == HostWifiOs::JoinState::Joining;
        in.hotspotUp = isUp;
        uint32_t unjoinedMs = 0;
        {
            std::lock_guard<std::mutex> g(ownLock);
            unjoinedMs = unjoined.update(nowMs(), in.joined);
        }
        const HotspotPolicy::Choice c = HotspotPolicy::decide(in, unjoinedMs);
        if (c == HotspotPolicy::Choice::Lan) {
            if (isUp) takeDown();
            break;
        }
        if (c == HotspotPolicy::Choice::Hotspot) {
            if (isUp) {
                std::lock_guard<std::mutex> g(ownLock);
                return ownNet;
            }
            const Asking now;
            /* Asked again with the lock held, as on Linux: a join that began
             * while this thread waited for it has the radio. */
            if (HostWifiOs::joinState() != HostWifiOs::JoinState::Joining) {
                n = askAndroid();
                if (n.own) return n;
                break;
            }
        }
        if (!saidWaiting) {
            saidWaiting = true;
            std::printf("[hotspot] waiting up to %u s for a Wi-Fi network\n", HotspotPolicy::JOIN_GRACE_MS / 1000u);
            std::fflush(stdout);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    n = Network();
    n.address = lanAddress();
    std::printf("[hotspot] none: phones use this network, at %s\n", n.address.empty() ? "(no address)" : n.address.c_str());
    std::fflush(stdout);
    return n;
}

void stop() {
    takeDown();
    std::lock_guard<std::mutex> g(ownLock);
    unjoined.reset();
}

bool up() { return isUp; }

/* A tablet that can be a station and a hotspot at once: once it is on
 * Wi-Fi, the hotspot is no longer wanted. */
bool joinedElsewhere() { return isUp && stationJoined(); }

void notePhones(unsigned count) { phones = count; }
unsigned phonesOnPage() { return phones; }

Yield yieldRadio(const char* why, bool evenWithPhones) {
    std::lock_guard<std::mutex> g(askLock);
    if (!isUp) return Yield::NotUp;
    if (!HotspotPolicy::joinTakesRadio(evenWithPhones, phones)) return Yield::Kept;
    std::printf("[hotspot] %s: Android's hotspot goes\n", why);
    std::fflush(stdout);
    takeDown();
    return Yield::Down;
}

/* This run's alone: there is no mark here of one an earlier run left up, as
 * the Linux images' script leaves. `asking` first: it ends only once isUp has
 * the answer. */
bool holdsRadio() { return asking || isUp; }

}   // namespace HostHotspot
