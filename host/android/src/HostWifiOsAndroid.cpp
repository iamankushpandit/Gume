// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* HostWifiOs on Android (host/src/HostWifiOs.h): the radio belongs to
 * Android, so the firmware's Wi-Fi is answered by asking Android's own
 * WifiManager, over JNI -- the same contract the desktop build answers by
 * asking NetworkManager or wpa_supplicant. It replaces host/src/HostWifiOs.cpp
 * for this build.
 *
 * Nothing here originates a request: link() reads what Android already
 * knows, scan() asks the radio to look when the firmware's Wi-Fi app asks,
 * and join() hands Android the network the owner typed in that app. Traffic
 * still leaves only by the firmware's own three flows, through the same
 * sockets every host build uses (HostNet.cpp).
 *
 * Android 9 tells an app the name of the network it is on, and what a scan
 * found, only if it holds the location permission and location is on. Braino
 * never asks where the device is -- the permission is what Android puts in
 * front of Wi-Fi names, and nothing more. build.ps1 -Install grants it.
 * Without it the link is still up and the clock still syncs; the name reads
 * empty and a scan finds nothing.
 *
 * Threads: the link is refreshed once a second on its own attached thread,
 * because the firmware asks status() every frame and must never wait on the
 * JVM. scan() runs on the caller's thread (the firmware's, which shows
 * "Scanning..." for it, as on a board); join() runs on a thread of its own. */

#include "HostAndroid.h"
#include "HostHotspot.h"
#include "HostWifiOs.h"
#include "HotspotPolicy.h"

#include <android_native_app_glue.h>
#include <jni.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

/* Somebody has just said yes to a join, and the phones have been told: that
 * join waits until they have had the time to read it. */
std::atomic<bool> saidYes{false};       // ownerSaysYes()
std::atomic<int64_t> tellUntilMs{0};    // tellFirst()
int64_t nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

std::mutex stateMutex;
HostWifiOs::Link current;
HostWifiOs::JoinState joining = HostWifiOs::JoinState::Idle;
std::string target;
std::once_flag started;
/* When a join failed. The failure is told for FAILED_HOLD_MS -- long enough
 * for the Wi-Fi screen, which asks every frame, to see it -- and then the
 * join is forgotten, so status() answers for the network Android is on again.
 * Before this, one failed join to another network left Braino reporting
 * "failed" for good while Android was still connected: the top bar showed
 * no Wi-Fi and the clock stopped syncing until a restart. */
std::chrono::steady_clock::time_point failedAt;
constexpr auto FAILED_HOLD = std::chrono::seconds(5);

/* Forget a join that failed long enough ago. Called with stateMutex held. */
void expireFailure() {
    if (joining == HostWifiOs::JoinState::Failed &&
        std::chrono::steady_clock::now() - failedAt > FAILED_HOLD) {
        joining = HostWifiOs::JoinState::Idle;
        target.clear();
    }
}

/* ------------------------------------------------------------ JNI */

JavaVM* vm() {
    android_app* app = HostAndroid::app();
    return app && app->activity ? app->activity->vm : nullptr;
}

/* The calling thread's env, attaching it if it is not yet. A thread that
 * attaches here stays attached: the poller and the firmware's thread live as
 * long as the process. */
JNIEnv* env() {
    JavaVM* v = vm();
    if (!v) return nullptr;
    JNIEnv* e = nullptr;
    if (v->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) == JNI_OK) return e;
    if (v->AttachCurrentThread(&e, nullptr) != JNI_OK) return nullptr;
    return e;
}

/* A Java exception -- a SecurityException without the permission, above all
 * -- is cleared and reported as failure, never left pending. */
bool failed(JNIEnv* e) {
    if (!e->ExceptionCheck()) return false;
    e->ExceptionClear();
    return true;
}

std::string str(JNIEnv* e, jstring s) {
    if (!s) return std::string();
    const char* c = e->GetStringUTFChars(s, nullptr);
    std::string out = c ? c : "";
    if (c) e->ReleaseStringUTFChars(s, c);
    return out;
}

/* Android's WifiManager, a global reference, found once. */
jobject wifiManager(JNIEnv* e) {
    static jobject wm = nullptr;
    if (wm) return wm;
    android_app* app = HostAndroid::app();
    if (!app || !app->activity) return nullptr;
    jobject activity = app->activity->clazz;
    jclass ctxClass = e->FindClass("android/content/Context");
    jmethodID getApp = e->GetMethodID(ctxClass, "getApplicationContext", "()Landroid/content/Context;");
    jobject appCtx = e->CallObjectMethod(activity, getApp);
    if (failed(e) || !appCtx) return nullptr;
    jmethodID getService = e->GetMethodID(ctxClass, "getSystemService",
                                          "(Ljava/lang/String;)Ljava/lang/Object;");
    jstring name = e->NewStringUTF("wifi");
    jobject local = e->CallObjectMethod(appCtx, getService, name);
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(appCtx);
    if (failed(e) || !local) return nullptr;
    wm = e->NewGlobalRef(local);
    e->DeleteLocalRef(local);
    return wm;
}

int channelOf(int mhz) {
    if (mhz >= 2412 && mhz <= 2484) return mhz == 2484 ? 14 : (mhz - 2407) / 5;
    if (mhz >= 5000 && mhz <= 5900) return (mhz - 5000) / 5;
    return 0;
}

/* WifiInfo.getSSID() quotes a name it can show and answers "<unknown ssid>"
 * for one it may not. */
std::string unquote(const std::string& s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') return s.substr(1, s.size() - 2);
    if (s == "<unknown ssid>") return std::string();
    return s;
}

int configuredId(JNIEnv* e, jobject wm, const std::string& ssid);
std::string configuredSsid(JNIEnv* e, jobject wm, int netId);

/* The link as Android has it now. IPv4 addresses come back as an int whose
 * bytes, little-endian, are already in network order -- what in_addr holds. */
HostWifiOs::Link readLink(JNIEnv* e) {
    HostWifiOs::Link l;
    jobject wm = wifiManager(e);
    if (!wm) return l;
    l.radio = true;   // a Wi-Fi manager exists: the radio is there, on or off
    jclass wmClass = e->GetObjectClass(wm);
    jobject info = e->CallObjectMethod(
        wm, e->GetMethodID(wmClass, "getConnectionInfo", "()Landroid/net/wifi/WifiInfo;"));
    if (!failed(e) && info) {
        jclass ic = e->GetObjectClass(info);
        const int netId = e->CallIntMethod(info, e->GetMethodID(ic, "getNetworkId", "()I"));
        const int ip = e->CallIntMethod(info, e->GetMethodID(ic, "getIpAddress", "()I"));
        l.rssi = e->CallIntMethod(info, e->GetMethodID(ic, "getRssi", "()I"));
        l.channel = channelOf(e->CallIntMethod(info, e->GetMethodID(ic, "getFrequency", "()I")));
        auto* ssid = static_cast<jstring>(
            e->CallObjectMethod(info, e->GetMethodID(ic, "getSSID", "()Ljava/lang/String;")));
        l.ssid = unquote(str(e, ssid));
        auto* bssid = static_cast<jstring>(
            e->CallObjectMethod(info, e->GetMethodID(ic, "getBSSID", "()Ljava/lang/String;")));
        l.bssid = str(e, bssid);
        if (l.bssid == "02:00:00:00:00:00") l.bssid.clear();   // hidden from this app
        if (failed(e)) l = HostWifiOs::Link{true};
        l.associated = netId != -1 || ip != 0;
        l.ip = static_cast<uint32_t>(ip);
        l.hasAddress = ip != 0;
        /* Android hides the name from getSSID() while location is off --
         * the usual state of a device kept as a kiosk -- but still lists
         * the networks the device has saved, and the one it is on is one of
         * them. Without the name, the Wi-Fi screen called a connected
         * console "No saved network", could not mark the network it was on,
         * and a join to that network was taken for a join to another one. */
        if (l.ssid.empty() && netId != -1) {
            static int lastId = -1;
            static std::string lastName;
            if (netId != lastId) {
                lastName = configuredSsid(e, wm, netId);
                lastId = netId;
            }
            l.ssid = lastName;
        }
        if (ssid) e->DeleteLocalRef(ssid);
        if (bssid) e->DeleteLocalRef(bssid);
        e->DeleteLocalRef(ic);
        e->DeleteLocalRef(info);
    }
    jobject dhcp = e->CallObjectMethod(
        wm, e->GetMethodID(wmClass, "getDhcpInfo", "()Landroid/net/DhcpInfo;"));
    if (!failed(e) && dhcp) {
        jclass dc = e->GetObjectClass(dhcp);
        l.gateway = static_cast<uint32_t>(e->GetIntField(dhcp, e->GetFieldID(dc, "gateway", "I")));
        l.netmask = static_cast<uint32_t>(e->GetIntField(dhcp, e->GetFieldID(dc, "netmask", "I")));
        l.dns = static_cast<uint32_t>(e->GetIntField(dhcp, e->GetFieldID(dc, "dns1", "I")));
        failed(e);
        e->DeleteLocalRef(dc);
        e->DeleteLocalRef(dhcp);
    }
    e->DeleteLocalRef(wmClass);
    return l;
}

void pollLink() {
    JNIEnv* e = env();
    if (!e) return;
    bool announced = false;
    for (;;) {
        const HostWifiOs::Link l = readLink(e);
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            current = l;
        }
        if (!announced) {
            std::printf("[wifi] host radio: Android's%s\n",
                        l.radio ? (l.ssid.empty() && l.associated
                                       ? " (connected; the name needs the location permission)"
                                       : "")
                                : " -- not available");
            announced = true;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

/* -------------------------------------------------------------- join */

/* An existing configuration for `ssid`, or -1. Android keeps the networks
 * the device has joined before -- the Portal's own setup among them -- and an
 * app cannot overwrite one another app saved, but it may enable it. */
int configuredId(JNIEnv* e, jobject wm, const std::string& ssid) {
    jclass wmClass = e->GetObjectClass(wm);
    jobject list = e->CallObjectMethod(
        wm, e->GetMethodID(wmClass, "getConfiguredNetworks", "()Ljava/util/List;"));
    e->DeleteLocalRef(wmClass);
    if (failed(e) || !list) return -1;
    jclass listClass = e->GetObjectClass(list);
    const int n = e->CallIntMethod(list, e->GetMethodID(listClass, "size", "()I"));
    jmethodID get = e->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
    int found = -1;
    const std::string quoted = "\"" + ssid + "\"";
    for (int i = 0; i < n && found < 0; ++i) {
        jobject conf = e->CallObjectMethod(list, get, i);
        if (!conf) continue;
        jclass cc = e->GetObjectClass(conf);
        auto* s = static_cast<jstring>(
            e->GetObjectField(conf, e->GetFieldID(cc, "SSID", "Ljava/lang/String;")));
        if (str(e, s) == quoted) found = e->GetIntField(conf, e->GetFieldID(cc, "networkId", "I"));
        if (s) e->DeleteLocalRef(s);
        e->DeleteLocalRef(cc);
        e->DeleteLocalRef(conf);
    }
    failed(e);
    e->DeleteLocalRef(listClass);
    e->DeleteLocalRef(list);
    return found;
}

/* The name of the saved network `netId`, unquoted, or empty. */
std::string configuredSsid(JNIEnv* e, jobject wm, int netId) {
    jclass wmClass = e->GetObjectClass(wm);
    jobject list = e->CallObjectMethod(
        wm, e->GetMethodID(wmClass, "getConfiguredNetworks", "()Ljava/util/List;"));
    e->DeleteLocalRef(wmClass);
    if (failed(e) || !list) return std::string();
    jclass listClass = e->GetObjectClass(list);
    const int n = e->CallIntMethod(list, e->GetMethodID(listClass, "size", "()I"));
    jmethodID get = e->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
    std::string found;
    for (int i = 0; i < n && found.empty(); ++i) {
        jobject conf = e->CallObjectMethod(list, get, i);
        if (!conf) continue;
        jclass cc = e->GetObjectClass(conf);
        if (e->GetIntField(conf, e->GetFieldID(cc, "networkId", "I")) == netId) {
            auto* s = static_cast<jstring>(
                e->GetObjectField(conf, e->GetFieldID(cc, "SSID", "Ljava/lang/String;")));
            found = unquote(str(e, s));
            if (s) e->DeleteLocalRef(s);
        }
        e->DeleteLocalRef(cc);
        e->DeleteLocalRef(conf);
    }
    failed(e);
    e->DeleteLocalRef(listClass);
    e->DeleteLocalRef(list);
    return found;
}

/* Every saved network enabled again, without preferring any. Android 7
 * disables every other network for enableNetwork(id, true); left so, a
 * device whose new network then failed, or later went away, had nothing to
 * fall back on. Android 8 and later only remember the choice, and this
 * changes nothing there. A network another app saved may refuse; that is
 * Android's to decide. */
void enableAll(JNIEnv* e, jobject wm) {
    jclass wmClass = e->GetObjectClass(wm);
    jobject list = e->CallObjectMethod(
        wm, e->GetMethodID(wmClass, "getConfiguredNetworks", "()Ljava/util/List;"));
    if (failed(e) || !list) {
        e->DeleteLocalRef(wmClass);
        return;
    }
    jmethodID enable = e->GetMethodID(wmClass, "enableNetwork", "(IZ)Z");
    jclass listClass = e->GetObjectClass(list);
    const int n = e->CallIntMethod(list, e->GetMethodID(listClass, "size", "()I"));
    jmethodID get = e->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
    for (int i = 0; i < n; ++i) {
        jobject conf = e->CallObjectMethod(list, get, i);
        if (!conf) continue;
        jclass cc = e->GetObjectClass(conf);
        const int id = e->GetIntField(conf, e->GetFieldID(cc, "networkId", "I"));
        e->CallBooleanMethod(wm, enable, id, JNI_FALSE);
        failed(e);
        e->DeleteLocalRef(cc);
        e->DeleteLocalRef(conf);
    }
    e->DeleteLocalRef(listClass);
    e->DeleteLocalRef(list);
    e->DeleteLocalRef(wmClass);
}

/* The join of `ssid` failed, unless another network was asked for since. */
void joinFailed(const std::string& ssid) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if (target != ssid) return;
    joining = HostWifiOs::JoinState::Failed;
    failedAt = std::chrono::steady_clock::now();
}

/* The firmware's retry is not made while phones are on the network. */
void sayJoinWaits() {
    std::printf("[wifi] android: a join waits: phones are on the console's own network\n");
    std::fflush(stdout);
}

void runJoin(std::string ssid, std::string password) {
    JNIEnv* e = env();
    jobject wm = e ? wifiManager(e) : nullptr;
    if (!wm) return joinFailed(ssid);

    /* The network Android was on, to go back to if this one fails. */
    int previousId = -1;
    {
        jclass wmc = e->GetObjectClass(wm);
        jobject info = e->CallObjectMethod(
            wm, e->GetMethodID(wmc, "getConnectionInfo", "()Landroid/net/wifi/WifiInfo;"));
        if (!failed(e) && info) {
            jclass ic = e->GetObjectClass(info);
            previousId = e->CallIntMethod(info, e->GetMethodID(ic, "getNetworkId", "()I"));
            failed(e);
            e->DeleteLocalRef(ic);
            e->DeleteLocalRef(info);
        }
        e->DeleteLocalRef(wmc);
    }

    jclass confClass = e->FindClass("android/net/wifi/WifiConfiguration");
    jobject conf = e->NewObject(confClass, e->GetMethodID(confClass, "<init>", "()V"));
    jstring quotedSsid = e->NewStringUTF(("\"" + ssid + "\"").c_str());
    e->SetObjectField(conf, e->GetFieldID(confClass, "SSID", "Ljava/lang/String;"), quotedSsid);
    if (!password.empty()) {
        jstring psk = e->NewStringUTF(("\"" + password + "\"").c_str());
        e->SetObjectField(conf, e->GetFieldID(confClass, "preSharedKey", "Ljava/lang/String;"), psk);
        e->DeleteLocalRef(psk);
    } else {
        jobject keyMgmt = e->GetObjectField(
            conf, e->GetFieldID(confClass, "allowedKeyManagement", "Ljava/util/BitSet;"));
        jclass bits = e->GetObjectClass(keyMgmt);
        e->CallVoidMethod(keyMgmt, e->GetMethodID(bits, "set", "(I)V"), 0);   // KeyMgmt.NONE
        e->DeleteLocalRef(bits);
        e->DeleteLocalRef(keyMgmt);
    }
    jclass wmClass = e->GetObjectClass(wm);
    int id = e->CallIntMethod(wm, e->GetMethodID(wmClass, "addNetwork",
                                                 "(Landroid/net/wifi/WifiConfiguration;)I"), conf);
    if (failed(e)) id = -1;
    const bool ours = id != -1;   // a configuration this join made, and must not leave behind
    if (id == -1) id = configuredId(e, wm, ssid);
    e->DeleteLocalRef(quotedSsid);
    e->DeleteLocalRef(conf);
    e->DeleteLocalRef(confClass);
    if (id == -1) {
        e->DeleteLocalRef(wmClass);
        std::printf("[wifi] Android would not take the network\n");
        return joinFailed(ssid);
    }
    const bool enabled =
        e->CallBooleanMethod(wm, e->GetMethodID(wmClass, "enableNetwork", "(IZ)Z"), id, JNI_TRUE);
    e->CallBooleanMethod(wm, e->GetMethodID(wmClass, "reconnect", "()Z"));
    failed(e);
    if (!enabled) std::printf("[wifi] Android would not switch to the network\n");

    /* Android associates and asks DHCP on its own; watch the link for the
     * named network with an address, as the desktop build watches its
     * manager. Fourteen seconds: the Wi-Fi screen gives up at fifteen, and
     * the answer should be this one's, not a timeout's. */
    bool joined = false;
    for (int i = 0; i < 28 && enabled && !joined; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        std::lock_guard<std::mutex> lock(stateMutex);
        if (target != ssid) break;   // asked for another meanwhile
        joined = current.ssid == ssid && current.hasAddress;
    }
    enableAll(e, wm);
    if (!joined) {
        /* Leave the device as it was: a password typed wrong is not kept
         * for Android to retry, and the network it was on comes back. */
        if (ours) {
            e->CallBooleanMethod(wm, e->GetMethodID(wmClass, "removeNetwork", "(I)Z"), id);
            failed(e);
        }
        if (previousId != -1 && previousId != id) {
            e->CallBooleanMethod(wm, e->GetMethodID(wmClass, "enableNetwork", "(IZ)Z"),
                                 previousId, JNI_TRUE);
            e->CallBooleanMethod(wm, e->GetMethodID(wmClass, "reconnect", "()Z"));
            failed(e);
            std::printf("[wifi] join failed; back to the network Android was on\n");
        }
    }
    e->DeleteLocalRef(wmClass);
    if (joined) {
        std::lock_guard<std::mutex> lock(stateMutex);
        if (target == ssid) joining = HostWifiOs::JoinState::Idle;
        std::printf("[wifi] joined through Android\n");
        return;
    }
    joinFailed(ssid);
}

}   // namespace

namespace HostWifiOs {

void begin() {
    std::call_once(started, [] { std::thread(pollLink).detach(); });
}

Link link() {
    begin();
    std::lock_guard<std::mutex> lock(stateMutex);
    return current;
}

JoinState joinState() {
    std::lock_guard<std::mutex> lock(stateMutex);
    expireFailure();
    return joining;
}

std::string joinTarget() {
    std::lock_guard<std::mutex> lock(stateMutex);
    expireFailure();
    return target;
}

void join(const std::string& ssid, const std::string& password) {
    begin();
    /* The console's own network for phones, on a tablet with one radio,
     * goes for the owner's join, and for Braino's own retry only while no
     * phone is on it (HotspotPolicy::joinTakesRadio()); a tablet that can
     * be both keeps it until the station has joined (joinedElsewhere()). It
     * is closed on the join's own thread: the caller is the frame loop. The
     * rule is asked there again, because Android may only have been asked
     * for the hotspot when the join was. */
    const bool owner = saidYes.exchange(false);
    if (HostHotspot::up()) {
        if (!HotspotPolicy::joinTakesRadio(owner, HostHotspot::phonesOnPage())) {
            sayJoinWaits();
            return;
        }
    }
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        target = ssid;
        if (current.ssid == ssid && current.hasAddress) {
            joining = JoinState::Idle;   // already on it: nothing to do
            return;
        }
        joining = JoinState::Joining;
    }
    std::thread([ssid, password, owner] {
        while (owner && nowMs() < tellUntilMs.load()) std::this_thread::sleep_for(std::chrono::milliseconds(50));
        if (HostHotspot::yieldRadio(owner ? "a network is being joined" : "the saved network is being tried",
                                    owner) == HostHotspot::Yield::Kept) {
            sayJoinWaits();
            joinFailed(ssid);
            return;
        }
        runJoin(ssid, password);
    }).detach();
}

int scan(ScanEntry* out, int capacity) {
    JNIEnv* e = env();
    jobject wm = e ? wifiManager(e) : nullptr;
    if (!wm || capacity <= 0) return 0;
    jclass wmClass = e->GetObjectClass(wm);
    e->CallBooleanMethod(wm, e->GetMethodID(wmClass, "startScan", "()Z"));
    failed(e);
    /* A board's scan takes about four seconds and the firmware shows
     * "Scanning..." for it; Android's radio is quicker, and three seconds
     * is enough for its results to land. Under the five Android allows a
     * window before it calls the app unresponsive. */
    std::this_thread::sleep_for(std::chrono::seconds(3));
    jobject list = e->CallObjectMethod(
        wm, e->GetMethodID(wmClass, "getScanResults", "()Ljava/util/List;"));
    e->DeleteLocalRef(wmClass);
    if (failed(e) || !list) return 0;

    std::vector<ScanEntry> found;
    jclass listClass = e->GetObjectClass(list);
    const int n = e->CallIntMethod(list, e->GetMethodID(listClass, "size", "()I"));
    jmethodID get = e->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
    for (int i = 0; i < n; ++i) {
        jobject r = e->CallObjectMethod(list, get, i);
        if (!r) continue;
        jclass rc = e->GetObjectClass(r);
        ScanEntry s;
        auto* ssid = static_cast<jstring>(e->GetObjectField(r, e->GetFieldID(rc, "SSID", "Ljava/lang/String;")));
        auto* bssid = static_cast<jstring>(e->GetObjectField(r, e->GetFieldID(rc, "BSSID", "Ljava/lang/String;")));
        auto* caps = static_cast<jstring>(e->GetObjectField(r, e->GetFieldID(rc, "capabilities", "Ljava/lang/String;")));
        s.ssid = str(e, ssid);
        s.bssid = str(e, bssid);
        const std::string c = str(e, caps);
        s.secured = c.find("WEP") != std::string::npos || c.find("PSK") != std::string::npos ||
                    c.find("EAP") != std::string::npos || c.find("SAE") != std::string::npos;
        s.rssi = e->GetIntField(r, e->GetFieldID(rc, "level", "I"));
        s.channel = channelOf(e->GetIntField(r, e->GetFieldID(rc, "frequency", "I")));
        for (jobject o : {static_cast<jobject>(ssid), static_cast<jobject>(bssid), static_cast<jobject>(caps)}) {
            if (o) e->DeleteLocalRef(o);
        }
        e->DeleteLocalRef(rc);
        e->DeleteLocalRef(r);
        if (failed(e) || s.ssid.empty()) continue;   // a hidden network has no name to offer
        /* One row a network, at its strongest access point. */
        auto same = std::find_if(found.begin(), found.end(),
                                 [&](const ScanEntry& f) { return f.ssid == s.ssid; });
        if (same == found.end()) {
            found.push_back(s);
        } else if (s.rssi > same->rssi) {
            *same = s;
        }
    }
    e->DeleteLocalRef(listClass);
    e->DeleteLocalRef(list);
    /* The network the device is on is always in the list. With location
     * off, Android 8.1 and later hand an app no scan results at all, and
     * the screen said "No networks found" on a connected console. */
    const size_t heard = found.size();
    HostWifiOs::Link now;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        now = current;
    }
    if (now.associated && !now.ssid.empty() &&
        std::none_of(found.begin(), found.end(),
                     [&](const ScanEntry& f) { return f.ssid == now.ssid; })) {
        ScanEntry s;
        s.ssid = now.ssid;
        s.rssi = now.rssi;
        s.channel = now.channel;
        s.bssid = now.bssid;
        s.secured = true;   // not known from the link; only shown as a mark
        found.push_back(s);
    }
    std::printf("[wifi] scan: Android listed %u network(s)%s\n", static_cast<unsigned>(heard),
                heard == 0 ? " -- with location off it lists none, but for the one it is on"
                           : "");
    std::sort(found.begin(), found.end(),
              [](const ScanEntry& a, const ScanEntry& b) { return a.rssi > b.rssi; });
    const int count = std::min(capacity, static_cast<int>(found.size()));
    for (int i = 0; i < count; ++i) out[i] = found[static_cast<size_t>(i)];
    return count;
}

const char* backendName() { return "Android"; }

/* Android keeps its own radio power: the firmware's sleep has nothing to
 * take down here, and taking the interface down would be taking Android's. */
void sleepRadio(bool) {}

bool leavesWhenForgotten() { return false; }   // the network is Android's

void ownerSaysYes() { saidYes = true; }

void tellFirst(uint32_t ms) { tellUntilMs = nowMs() + static_cast<int64_t>(ms); }

/* The network the device is on is Android's, and stays. A join still under way
 * is given up on: runJoin() sees that within half a second, takes out what it
 * gave Android and goes back to the network before it. */
void forget() {
    std::lock_guard<std::mutex> lock(stateMutex);
    target.clear();
    joining = JoinState::Idle;
}

}   // namespace HostWifiOs
