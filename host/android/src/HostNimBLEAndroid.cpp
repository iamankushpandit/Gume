// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* NimBLE's advertiser and scanner (host/shim/NimBLEDevice.h) on Android's own
 * Bluetooth API, over JNI. It replaces host/src/HostNimBLE.cpp for this build:
 * that file opens a raw HCI socket, which Android refuses an app.
 *
 * BleBeacon and BleScanner run unchanged above it. What goes on the air is
 * BleBeacon's payload, and what comes off it is handed to BleScanner's own
 * onResult(), so BleBeacon::decode() reads Android's peers as it reads a
 * board's.
 *
 * Android takes no raw advertising bytes. An app describes an advertisement
 * as fields and the stack lays them out, so start() reads the AD structures
 * out of BleBeacon's buffer and asks for each one:
 *
 *   0x01 Flags              the stack writes its own
 *   0x09 Complete name      only the adapter's own name can be sent, so the
 *                           adapter is renamed to Braino-<id> while the beacon
 *                           is on, and its old name put back two seconds after
 *                           the beacon stops
 *   0xFF Manufacturer data  addManufacturerData(), byte for byte
 *
 * Anything else in the buffer cannot be sent, and start() refuses rather than
 * put a different advertisement on the air than System Info shows. The
 * flags, name and manufacturer block fill 31 bytes, legacy advertising's
 * whole allowance, which Android accepts: it counts its own flags against
 * that limit, as the board does.
 *
 * Android's callbacks are objects of abstract classes, which native code
 * cannot make, so the APK carries one small Java class for them
 * (host/android/java/.../BrainoBle.java). It holds no logic: each callback is a
 * native method registered below. Android calls them on the activity's main
 * thread, never the firmware's, so nothing here waits on the firmware and the
 * firmware waits on Android only for the answer to a start.
 *
 * Where Android does not declare android.hardware.bluetooth_le (the Meta
 * Portal+), its advertiser and scanner have no GATT service behind them, and
 * this talks to the Bluetooth stack's GattService directly instead, through
 * BrainoBle.Direct; host/android/CLAUDE.md explains the gap it covers.
 *
 * The address. Android advertises from a private address it makes and
 * rotates itself, and does not tell an app what it is. System Info says so
 * ("Private (Android)") rather than show an address that is not on the air. */

#include <NimBLEDevice.h>

#include "HostAndroid.h"
#include "HostPlatform.h"

#include <android/native_activity.h>
#include <android_native_app_glue.h>
#include <jni.h>

#include <chrono>
#include <cstdarg>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>

namespace {

constexpr const char* JAVA_CLASS = "io.github.iamankushpandit.braino.BrainoBle";

/* AdvertiseSettings / ScanSettings constants, as android.jar defines them. */
constexpr int ADVERTISE_MODE_LOW_POWER = 0;
constexpr int ADVERTISE_MODE_BALANCED = 1;
constexpr int ADVERTISE_MODE_LOW_LATENCY = 2;
constexpr int ADVERTISE_TX_POWER_MEDIUM = 2;
constexpr int SCAN_MODE_BALANCED = 1;
constexpr int SCAN_MODE_LOW_LATENCY = 2;

constexpr uint8_t AD_FLAGS = 0x01;
constexpr uint8_t AD_NAME_COMPLETE = 0x09;
constexpr uint8_t AD_MANUFACTURER = 0xFF;

bool initialised = false;
bool direct = false;            // BrainoBle.Direct: no LE feature declared
jclass directClass = nullptr;   // global ref
constexpr const char* DIRECT_CLASS = "io.github.iamankushpandit.braino.BrainoBle$Direct";

jobject adapter = nullptr;      // global refs, made once and kept
jobject advertiser = nullptr;   // null: no peripheral mode on this device
jobject scanner = nullptr;
jobject scanCallback = nullptr;
jobject advertiseCallback = nullptr;

std::mutex advertiseMutex;   // the answer to a start, from the main thread
std::condition_variable advertiseCv;
bool advertiseAnswered = false;
bool advertiseStarted = false;
int advertiseError = 0;

/* The adapter's own name, while it is lent out, is kept in the app's private
 * storage rather than only here: a Braino killed mid-beacon -- an install, a
 * crash, Android reclaiming it -- must still give it back, and the next run
 * would otherwise take the lent name for the owner's. The file exists exactly
 * while a name is lent. */
std::mutex nameMutex;
unsigned nameGeneration = 0;

std::string ownerNamePath() { return HostPlatform::dataDir() + "/bt-owner-name"; }

bool readOwnerName(std::string& out) {
    std::ifstream f(ownerNamePath(), std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

void writeOwnerName(const std::string& name) {
    std::ofstream(ownerNamePath(), std::ios::binary | std::ios::trunc) << name;
}

NimBLEAdvertising advertising;
NimBLEScan scan;

/* ------------------------------------------------------------ JNI */

JavaVM* vm() {
    android_app* app = HostAndroid::app();
    return app && app->activity ? app->activity->vm : nullptr;
}

/* The calling thread's env, attaching it if it is not yet. */
JNIEnv* env() {
    JavaVM* v = vm();
    if (!v) return nullptr;
    JNIEnv* e = nullptr;
    if (v->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6) == JNI_OK) return e;
    if (v->AttachCurrentThread(&e, nullptr) != JNI_OK) return nullptr;
    return e;
}

/* A pending Java exception is logged once, cleared and reported as failure. */
bool failed(JNIEnv* e, const char* what) {
    if (!e->ExceptionCheck()) return false;
    jthrowable t = e->ExceptionOccurred();
    e->ExceptionClear();
    std::string text = "exception";
    if (t) {
        jclass tc = e->GetObjectClass(t);
        jmethodID ts = e->GetMethodID(tc, "toString", "()Ljava/lang/String;");
        auto* s = ts ? static_cast<jstring>(e->CallObjectMethod(t, ts)) : nullptr;
        if (e->ExceptionCheck()) e->ExceptionClear();
        if (s) {
            const char* c = e->GetStringUTFChars(s, nullptr);
            if (c) text = c;
            if (c) e->ReleaseStringUTFChars(s, c);
            e->DeleteLocalRef(s);
        }
        e->DeleteLocalRef(tc);
        e->DeleteLocalRef(t);
    }
    std::printf("[ble] host: %s failed: %s\n", what, text.c_str());
    std::fflush(stdout);
    return true;
}

std::string str(JNIEnv* e, jstring s) {
    if (!s) return std::string();
    const char* c = e->GetStringUTFChars(s, nullptr);
    std::string out = c ? c : "";
    if (c) e->ReleaseStringUTFChars(s, c);
    return out;
}

jobject global(JNIEnv* e, jobject local) {
    if (!local) return nullptr;
    jobject g = e->NewGlobalRef(local);
    e->DeleteLocalRef(local);
    return g;
}

/* ------------------------------------------------- the Java callbacks */

void JNICALL nativeScanned(JNIEnv* e, jclass, jbyteArray record, jint rssi) {
    if (!initialised || !scan.isScanning() || record == nullptr) return;
    HostAndroid::bluetoothHeard();   // of any device: HearNearby's witness
    NimBLEAdvertisedDeviceCallbacks* cb = scan.hostCallbacks();
    if (cb == nullptr) return;
    /* Advertising data then the scan response, 62 bytes for a legacy
     * advertisement; BleScanner walks the AD structures and stops at the
     * first zero length, so the padding reads as the end. */
    uint8_t bytes[255];
    jsize n = e->GetArrayLength(record);
    if (n > static_cast<jsize>(sizeof(bytes))) n = sizeof(bytes);
    e->GetByteArrayRegion(record, 0, n, reinterpret_cast<jbyte*>(bytes));
    NimBLEAdvertisedDevice device;
    device.hostSet(bytes, static_cast<size_t>(n), rssi);
    cb->onResult(&device);
}

void JNICALL nativeScanFailed(JNIEnv*, jclass, jint code) {
    /* 1 ALREADY_STARTED, 2 APPLICATION_REGISTRATION_FAILED, 3 INTERNAL_ERROR,
     * 4 FEATURE_UNSUPPORTED. Android also refuses quietly -- no callback at
     * all -- an app that starts more than five scans in thirty seconds. */
    std::printf("[ble] host: Android refused the scan (error %d)\n", static_cast<int>(code));
    std::fflush(stdout);
}

void JNICALL nativeAdvertised(JNIEnv*, jclass, jboolean started, jint code) {
    std::lock_guard<std::mutex> lock(advertiseMutex);
    advertiseAnswered = true;
    advertiseStarted = started == JNI_TRUE;
    advertiseError = code;
    advertiseCv.notify_all();
}

/* The class comes from the APK's own dex, which only the activity's class
 * loader can see: FindClass() on a native thread looks in the system's. */
jclass loadAppClass(JNIEnv* e, const char* dotted) {
    android_app* app = HostAndroid::app();
    if (!app || !app->activity) return nullptr;
    jclass ctx = e->FindClass("android/content/Context");
    jobject loader = e->CallObjectMethod(
        app->activity->clazz,
        e->GetMethodID(ctx, "getClassLoader", "()Ljava/lang/ClassLoader;"));
    e->DeleteLocalRef(ctx);
    if (failed(e, "getClassLoader") || !loader) return nullptr;
    jclass loaderClass = e->GetObjectClass(loader);
    jstring name = e->NewStringUTF(dotted);
    auto* cls = static_cast<jclass>(e->CallObjectMethod(
        loader, e->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;"),
        name));
    e->DeleteLocalRef(name);
    e->DeleteLocalRef(loaderClass);
    e->DeleteLocalRef(loader);
    if (failed(e, dotted)) return nullptr;
    return cls;
}

jobject newAppObject(JNIEnv* e, const char* dotted) {
    jclass cls = loadAppClass(e, dotted);
    if (!cls) return nullptr;
    jobject obj = e->NewObject(cls, e->GetMethodID(cls, "<init>", "()V"));
    e->DeleteLocalRef(cls);
    if (failed(e, dotted)) return nullptr;
    return global(e, obj);
}

/* The Java half, once per process: the natives bound and the two callback
 * objects made. */
bool bindJava(JNIEnv* e) {
    if (scanCallback && advertiseCallback) return true;
    jclass ble = loadAppClass(e, JAVA_CLASS);
    if (!ble) {
        std::printf("[ble] host: the APK carries no %s (built without its dex?)\n", JAVA_CLASS);
        std::fflush(stdout);
        return false;
    }
    const JNINativeMethod natives[] = {
        {"scanned", "([BI)V", reinterpret_cast<void*>(nativeScanned)},
        {"scanFailed", "(I)V", reinterpret_cast<void*>(nativeScanFailed)},
        {"advertised", "(ZI)V", reinterpret_cast<void*>(nativeAdvertised)},
    };
    const bool bound = e->RegisterNatives(ble, natives, 3) == JNI_OK && !failed(e, "RegisterNatives");
    e->DeleteLocalRef(ble);
    if (!bound) return false;
    scanCallback = newAppObject(e, "io.github.iamankushpandit.braino.BrainoBle$Scan");
    advertiseCallback = newAppObject(e, "io.github.iamankushpandit.braino.BrainoBle$Advertise");
    return scanCallback && advertiseCallback;
}

/* ------------------------------------------------------- the adapter */

bool adapterBool(JNIEnv* e, const char* method) {
    jclass c = e->GetObjectClass(adapter);
    const jboolean v = e->CallBooleanMethod(adapter, e->GetMethodID(c, method, "()Z"));
    e->DeleteLocalRef(c);
    return !failed(e, method) && v == JNI_TRUE;
}

std::string adapterName(JNIEnv* e) {
    jclass c = e->GetObjectClass(adapter);
    auto* s = static_cast<jstring>(
        e->CallObjectMethod(adapter, e->GetMethodID(c, "getName", "()Ljava/lang/String;")));
    e->DeleteLocalRef(c);
    std::string out = failed(e, "getName") ? std::string() : str(e, s);
    if (s) e->DeleteLocalRef(s);
    return out;
}

/* setName() returns before the controller has the new name on some stacks;
 * an advertisement started before then carries the old one. So it waits,
 * for a second at most, until the adapter reports it. */
bool setAdapterName(JNIEnv* e, const std::string& name) {
    jclass c = e->GetObjectClass(adapter);
    jstring s = e->NewStringUTF(name.c_str());
    const jboolean ok = e->CallBooleanMethod(
        adapter, e->GetMethodID(c, "setName", "(Ljava/lang/String;)Z"), s);
    e->DeleteLocalRef(s);
    e->DeleteLocalRef(c);
    if (failed(e, "setName") || ok != JNI_TRUE) return false;
    for (int i = 0; i < 20 && adapterName(e) != name; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return adapterName(e) == name;
}

/* The beacon's name on the air is the adapter's name. Lend it out, keeping
 * the owner's to put back. */
bool lendName(JNIEnv* e, const std::string& name) {
    std::lock_guard<std::mutex> lock(nameMutex);
    ++nameGeneration;   // a restore that was waiting is now moot
    const std::string now = adapterName(e);
    std::string owner;
    /* A Braino-<id> name with nothing recorded is one an earlier build lent
     * and lost: it is not the owner's, so it is not kept as theirs. */
    if (!readOwnerName(owner) && now.rfind("Braino-", 0) != 0) {
        owner = now;
        writeOwnerName(owner);
    }
    if (now == name) return true;
    if (!setAdapterName(e, name)) {
        std::printf("[ble] host: Android would not take the name %s\n", name.c_str());
        std::fflush(stdout);
        return false;
    }
    std::printf("[ble] host: Bluetooth name lent to the beacon (%s, was %s)\n", name.c_str(),
                owner.c_str());
    std::fflush(stdout);
    return true;
}

/* Put the owner's name back -- after a pause, because the beacon stops and
 * starts again every time its payload changes, and renaming the adapter twice
 * a move is churn nobody needs. A start inside the pause cancels it. */
void returnNameLater() {
    unsigned generation;
    {
        std::lock_guard<std::mutex> lock(nameMutex);
        std::string owner;
        if (!readOwnerName(owner)) return;
        generation = ++nameGeneration;
    }
    std::thread([generation] {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        JavaVM* v = vm();
        JNIEnv* e = nullptr;
        /* Attached for this alone and detached before the thread ends: ART
         * aborts the process when an attached thread exits. */
        if (!v || v->AttachCurrentThread(&e, nullptr) != JNI_OK) return;
        {
            std::lock_guard<std::mutex> lock(nameMutex);
            std::string owner;
            if (generation == nameGeneration && !advertising.isAdvertising() &&
                readOwnerName(owner) && (owner.empty() || setAdapterName(e, owner))) {
                std::remove(ownerNamePath().c_str());
                std::printf("[ble] host: Bluetooth name returned (%s)\n", owner.c_str());
                std::fflush(stdout);
            }
        }
        v->DetachCurrentThread();
    }).detach();
}

/* ------------------------------------------------- building requests */

jobject call(JNIEnv* e, jobject on, const char* method, const char* sig, ...) {
    jclass c = e->GetObjectClass(on);
    jmethodID m = e->GetMethodID(c, method, sig);
    e->DeleteLocalRef(c);
    if (!m) {
        failed(e, method);
        return nullptr;
    }
    va_list args;
    va_start(args, sig);
    jobject out = e->CallObjectMethodV(on, m, args);
    va_end(args);
    if (failed(e, method)) return nullptr;
    return out;
}

/* Each Builder setter returns the builder itself; drop that extra local. */
void set(JNIEnv* e, jobject builder, const char* method, const char* sig, jint value) {
    jobject self = call(e, builder, method, sig, value);
    if (self) e->DeleteLocalRef(self);
}

jobject newBuilder(JNIEnv* e, const char* cls) {
    jclass c = e->FindClass(cls);
    if (failed(e, cls) || !c) return nullptr;
    jobject b = e->NewObject(c, e->GetMethodID(c, "<init>", "()V"));
    e->DeleteLocalRef(c);
    return failed(e, cls) ? nullptr : b;
}

int advertiseMode(uint16_t units) {
    const uint32_t ms = static_cast<uint32_t>(units) * 625u / 1000u;
    if (ms <= 150) return ADVERTISE_MODE_LOW_LATENCY;   // Android's ~100 ms
    if (ms <= 500) return ADVERTISE_MODE_BALANCED;      // ~250 ms
    return ADVERTISE_MODE_LOW_POWER;                    // ~1 s, the beacon's own
}

/* Whether this Android declares Bluetooth LE. Where it does not, its own
 * advertiser and scanner have no GATT service behind them. */
bool hasLeFeature(JNIEnv* e) {
    android_app* app = HostAndroid::app();
    if (!app || !app->activity) return true;
    jobject pm = call(e, app->activity->clazz, "getPackageManager",
                      "()Landroid/content/pm/PackageManager;");
    if (!pm) return true;
    jclass c = e->GetObjectClass(pm);
    jstring feature = e->NewStringUTF("android.hardware.bluetooth_le");
    const jboolean has = e->CallBooleanMethod(
        pm, e->GetMethodID(c, "hasSystemFeature", "(Ljava/lang/String;)Z"), feature);
    e->DeleteLocalRef(feature);
    e->DeleteLocalRef(c);
    e->DeleteLocalRef(pm);
    return failed(e, "hasSystemFeature") || has == JNI_TRUE;
}

/* A static method of BrainoBle.Direct. */
bool callDirectBool(JNIEnv* e, const char* method, const char* sig, ...) {
    if (!directClass) return false;
    jmethodID m = e->GetStaticMethodID(directClass, method, sig);
    if (!m) {
        failed(e, method);
        return false;
    }
    va_list args;
    va_start(args, sig);
    const jboolean ok = e->CallStaticBooleanMethodV(directClass, m, args);
    va_end(args);
    return !failed(e, method) && ok == JNI_TRUE;
}

void callDirectVoid(JNIEnv* e, const char* method) {
    if (!directClass) return;
    jmethodID m = e->GetStaticMethodID(directClass, method, "()V");
    if (m) e->CallStaticVoidMethod(directClass, m);
    failed(e, method);
}

}   // namespace

/* ------------------------------------------------------------- address */

NimBLEAddress::NimBLEAddress(const uint8_t* bytes) { std::memcpy(b_, bytes, 6); }

std::string NimBLEAddress::toString() const {
    return "Private (Android)";
}

/* ------------------------------------------------------------- device */

void NimBLEDevice::init(const std::string&) {
    if (initialised) return;
    JNIEnv* e = env();
    if (!e) return;

    if (!adapter) {
        jclass c = e->FindClass("android/bluetooth/BluetoothAdapter");
        jobject a = e->CallStaticObjectMethod(
            c, e->GetStaticMethodID(c, "getDefaultAdapter", "()Landroid/bluetooth/BluetoothAdapter;"));
        e->DeleteLocalRef(c);
        if (failed(e, "getDefaultAdapter") || !a) {
            std::printf("[ble] host: this Android has no Bluetooth adapter\n");
            std::fflush(stdout);
            return;
        }
        adapter = global(e, a);
    }

    /* Bluetooth switched off in Android: the owner turned the beacon on, so
     * turn the radio on, as the desktop build powers its controller up.
     *
     * At boot Braino starts while Android is still bringing Bluetooth up
     * itself (STATE_TURNING_ON). Asking again then is not needed, and the
     * Galaxy Tab A took 9 s from there, past its own first enable timeout:
     * a 5 s wait gave up a second before the radio came on, and the beacon
     * stayed off until the next boot. So: no second enable while it is
     * already turning on, and up to 15 s, inside the beacon's
     * Watchdog::Pause. */
    if (!adapterBool(e, "isEnabled")) {
        jclass ac = e->GetObjectClass(adapter);
        const jint state = e->CallIntMethod(adapter, e->GetMethodID(ac, "getState", "()I"));
        e->DeleteLocalRef(ac);
        constexpr jint STATE_TURNING_ON = 11;
        const bool turningOn = !failed(e, "getState") && state == STATE_TURNING_ON;
        std::printf("[ble] host: Android's Bluetooth is %s\n",
                    turningOn ? "still coming on; waiting for it" : "off; turning it on");
        std::fflush(stdout);
        if (!turningOn) adapterBool(e, "enable");
        for (int i = 0; i < 150 && !adapterBool(e, "isEnabled"); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (!adapterBool(e, "isEnabled")) {
            std::printf("[ble] host: Bluetooth would not come on\n");
            std::fflush(stdout);
            return;
        }
    }

    if (!bindJava(e)) return;

    /* No android.hardware.bluetooth_le: Android never hands its advertiser and
     * scanner a GATT service (the Portal+), so talk to the stack's GattService
     * directly (BrainoBle.Direct). */
    direct = !hasLeFeature(e);
    if (direct) {
        if (!directClass) {
            directClass = static_cast<jclass>(global(e, loadAppClass(e, DIRECT_CLASS)));
        }
        android_app* app = HostAndroid::app();
        const bool asked = directClass && app && app->activity &&
                           callDirectBool(e, "connect", "(Landroid/content/Context;)Z",
                                          app->activity->clazz);
        /* The answer is delivered on the activity's main thread, which at
         * start-up waits on this one; pump its events meanwhile, up to 3 s. */
        bool bound = asked && callDirectBool(e, "bound", "()Z");
        for (int i = 0; asked && !bound && i < 60; ++i) {
            HostAndroid::pump(50);
            bound = callDirectBool(e, "bound", "()Z");
        }
        std::printf("[ble] host: Android declares no Bluetooth LE; %s\n",
                    bound   ? "advertising and scanning through its GATT service directly"
                    : asked ? "its GATT service did not answer"
                            : "Android would not bind its GATT service");
        std::fflush(stdout);
        initialised = bound;
        return;
    }

    /* Asked for afresh each time: Android hands back null for both while the
     * radio is off, and new objects after it has been cycled. */
    for (jobject* held : {&advertiser, &scanner}) {
        if (*held) e->DeleteGlobalRef(*held);
        *held = nullptr;
    }
    advertiser = global(e, call(e, adapter, "getBluetoothLeAdvertiser",
                                "()Landroid/bluetooth/le/BluetoothLeAdvertiser;"));
    scanner = global(e, call(e, adapter, "getBluetoothLeScanner",
                             "()Landroid/bluetooth/le/BluetoothLeScanner;"));
    const bool peripheral = adapterBool(e, "isMultipleAdvertisementSupported");
    if (!scanner) {
        std::printf("[ble] host: Android offers no BLE scanner\n");
        std::fflush(stdout);
        return;
    }
    initialised = true;
    std::printf("[ble] host: Android's Bluetooth, %s\n",
                advertiser ? (peripheral ? "advertising and scanning" : "advertising (single) and scanning")
                           : "scanning only -- this device cannot advertise");
    std::fflush(stdout);
}

bool NimBLEDevice::getInitialized() { return initialised; }

void NimBLEDevice::deinit(bool) {
    if (!initialised) return;
    advertising.stop();
    scan.stop();
    initialised = false;
}

NimBLEAdvertising* NimBLEDevice::getAdvertising() { return &advertising; }
NimBLEScan* NimBLEDevice::getScan() { return &scan; }
NimBLEAddress NimBLEDevice::getAddress() { return NimBLEAddress(); }

/* ------------------------------------------------------------- advertising */

bool NimBLEAdvertising::start() {
    if (!initialised || (!advertiser && !direct)) return false;
    JNIEnv* e = env();
    if (!e) return false;
    if (advertising_) stop();

    /* The beacon's buffer, AD structure by AD structure. */
    std::string name;
    bool hasManufacturer = false;
    int company = 0;
    std::string manufacturer;
    const auto* p = reinterpret_cast<const uint8_t*>(payload_.data());
    const size_t total = payload_.size();
    for (size_t i = 0; i < total;) {
        const uint8_t len = p[i];
        if (len == 0 || i + 1 + len > total) break;
        const uint8_t type = p[i + 1];
        const char* data = reinterpret_cast<const char*>(p + i + 2);
        const size_t dataLen = len - 1u;
        if (type == AD_FLAGS) {
            // Android writes its own.
        } else if (type == AD_NAME_COMPLETE) {
            name.assign(data, dataLen);
        } else if (type == AD_MANUFACTURER && dataLen >= 2) {
            hasManufacturer = true;
            company = p[i + 2] | (p[i + 3] << 8);
            manufacturer.assign(data + 2, dataLen - 2);
        } else {
            std::printf("[ble] host: AD type 0x%02x cannot be advertised through Android; "
                        "not advertising\n", type);
            std::fflush(stdout);
            return false;
        }
        i += 1u + len;
    }
    if (!name.empty() && !lendName(e, name)) return false;

    jobject sb = newBuilder(e, "android/bluetooth/le/AdvertiseSettings$Builder");
    jobject db = newBuilder(e, "android/bluetooth/le/AdvertiseData$Builder");
    if (!sb || !db) return false;
    const char* SB = "Landroid/bluetooth/le/AdvertiseSettings$Builder;";
    const char* DB = "Landroid/bluetooth/le/AdvertiseData$Builder;";
    set(e, sb, "setAdvertiseMode", (std::string("(I)") + SB).c_str(), advertiseMode(minUnits_));
    set(e, sb, "setTxPowerLevel", (std::string("(I)") + SB).c_str(), ADVERTISE_TX_POWER_MEDIUM);
    set(e, sb, "setConnectable", (std::string("(Z)") + SB).c_str(),
        type_ == BLE_GAP_CONN_MODE_NON ? JNI_FALSE : JNI_TRUE);
    set(e, sb, "setTimeout", (std::string("(I)") + SB).c_str(), 0);
    set(e, db, "setIncludeDeviceName", (std::string("(Z)") + DB).c_str(),
        name.empty() ? JNI_FALSE : JNI_TRUE);
    set(e, db, "setIncludeTxPowerLevel", (std::string("(Z)") + DB).c_str(), JNI_FALSE);
    if (hasManufacturer) {
        jbyteArray bytes = e->NewByteArray(static_cast<jsize>(manufacturer.size()));
        e->SetByteArrayRegion(bytes, 0, static_cast<jsize>(manufacturer.size()),
                              reinterpret_cast<const jbyte*>(manufacturer.data()));
        jobject self = call(e, db, "addManufacturerData", (std::string("(I[B)") + DB).c_str(),
                            static_cast<jint>(company), bytes);
        if (self) e->DeleteLocalRef(self);
        e->DeleteLocalRef(bytes);
    }
    jobject settings = call(e, sb, "build", "()Landroid/bluetooth/le/AdvertiseSettings;");
    jobject data = call(e, db, "build", "()Landroid/bluetooth/le/AdvertiseData;");
    e->DeleteLocalRef(sb);
    e->DeleteLocalRef(db);
    if (!settings || !data) return false;

    {
        std::lock_guard<std::mutex> lock(advertiseMutex);
        advertiseAnswered = false;
        advertiseStarted = false;
        advertiseError = 0;
    }
    bool asked;
    if (direct) {
        asked = callDirectBool(e, "startAdvertising", "(Landroid/bluetooth/le/AdvertiseData;ZI)Z",
                               data, type_ == BLE_GAP_CONN_MODE_NON ? JNI_FALSE : JNI_TRUE,
                               static_cast<jint>(minUnits_));
    } else {
        jclass ac = e->GetObjectClass(advertiser);
        e->CallVoidMethod(advertiser,
                          e->GetMethodID(ac, "startAdvertising",
                                         "(Landroid/bluetooth/le/AdvertiseSettings;"
                                         "Landroid/bluetooth/le/AdvertiseData;"
                                         "Landroid/bluetooth/le/AdvertiseCallback;)V"),
                          settings, data, advertiseCallback);
        e->DeleteLocalRef(ac);
        asked = !failed(e, "startAdvertising");
    }
    e->DeleteLocalRef(settings);
    e->DeleteLocalRef(data);
    if (!asked) {
        returnNameLater();   // nothing is using the name it was lent for
        return false;
    }

    /* The answer arrives on the main thread, normally within a few tens of
     * milliseconds. The firmware's beacon is waiting on it (BleBeacon holds a
     * Watchdog::Pause around the start). */
    std::unique_lock<std::mutex> lock(advertiseMutex);
    advertiseCv.wait_for(lock, std::chrono::milliseconds(1500), [] { return advertiseAnswered; });
    advertising_ = advertiseAnswered && advertiseStarted;
    if (!advertising_) {
        /* 1 DATA_TOO_LARGE, 2 TOO_MANY_ADVERTISERS, 3 ALREADY_STARTED,
         * 4 INTERNAL_ERROR, 5 FEATURE_UNSUPPORTED. */
        std::printf("[ble] host: Android %s the advertisement (error %d)\n",
                    advertiseAnswered ? "refused" : "did not answer", advertiseError);
        std::fflush(stdout);
    }
    lock.unlock();
    if (!advertising_) returnNameLater();   // nothing is using the name it was lent for
    return advertising_;
}

bool NimBLEAdvertising::stop() {
    if (direct) {
        if (JNIEnv* e = env()) callDirectVoid(e, "stopAdvertising");
    } else if (advertiser && advertiseCallback) {
        if (JNIEnv* e = env()) {
            jclass ac = e->GetObjectClass(advertiser);
            e->CallVoidMethod(advertiser,
                              e->GetMethodID(ac, "stopAdvertising",
                                             "(Landroid/bluetooth/le/AdvertiseCallback;)V"),
                              advertiseCallback);
            e->DeleteLocalRef(ac);
            failed(e, "stopAdvertising");
        }
    }
    const bool was = advertising_;
    advertising_ = false;
    if (was) returnNameLater();
    return true;
}

/* ------------------------------------------------------------- scanning */

bool NimBLEScan::start(uint32_t, void (*)(NimBLEScanResults), bool) {
    if (!initialised || (!scanner && !direct)) return false;
    JNIEnv* e = env();
    if (!e) return false;
    if (scanning_) stop();
    jobject b = newBuilder(e, "android/bluetooth/le/ScanSettings$Builder");
    if (!b) return false;
    /* A window that is most of the interval is a scan that is mostly on:
     * Android's low-latency mode. Otherwise balanced, about a quarter. */
    const int mode = windowMs_ * 2 >= intervalMs_ ? SCAN_MODE_LOW_LATENCY : SCAN_MODE_BALANCED;
    set(e, b, "setScanMode", "(I)Landroid/bluetooth/le/ScanSettings$Builder;", mode);
    jobject settings = call(e, b, "build", "()Landroid/bluetooth/le/ScanSettings;");
    e->DeleteLocalRef(b);
    if (!settings) return false;
    /* No filter: the offloaded filters on some controllers drop what they
     * should pass, and BleScanner already ignores everything that is not a
     * Braino. Android scans passively unless told otherwise -- it sends no
     * scan request, as the firmware asks. */
    if (direct) {
        scanning_ = callDirectBool(e, "startScan", "(Landroid/bluetooth/le/ScanSettings;)Z",
                                   settings);
    } else {
        jclass sc = e->GetObjectClass(scanner);
        e->CallVoidMethod(scanner,
                          e->GetMethodID(sc, "startScan",
                                         "(Ljava/util/List;Landroid/bluetooth/le/ScanSettings;"
                                         "Landroid/bluetooth/le/ScanCallback;)V"),
                          static_cast<jobject>(nullptr), settings, scanCallback);
        e->DeleteLocalRef(sc);
        scanning_ = !failed(e, "startScan");
    }
    e->DeleteLocalRef(settings);
    std::printf("[ble] host: Android scan %s\n", scanning_ ? "running" : "FAILED");
    std::fflush(stdout);
    return scanning_;
}

bool NimBLEScan::stop() {
    if (scanning_ && direct) {
        /* Still running as far as Android knows until the stop has arrived,
         * so BleScanner asks again. BrainoBle logs why it did not. */
        JNIEnv* e = env();
        if (!e || !callDirectBool(e, "stopScan", "()Z")) return false;
        std::printf("[ble] host: Android scan stopped\n");
        std::fflush(stdout);
    } else if (scanning_ && scanner && scanCallback) {
        if (JNIEnv* e = env()) {
            jclass sc = e->GetObjectClass(scanner);
            e->CallVoidMethod(scanner,
                              e->GetMethodID(sc, "stopScan", "(Landroid/bluetooth/le/ScanCallback;)V"),
                              scanCallback);
            e->DeleteLocalRef(sc);
            failed(e, "stopScan");
        }
    }
    scanning_ = false;
    return true;
}
