#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Braino's Android app in Google's emulator, for tools/driver_android.py. On a
# Linux machine with the Android SDK and NDK and with KVM, as a GitHub runner
# is.
#
#   tools/android_emulator.sh build <folder>  # <folder>/braino-test.apk
#   tools/android_emulator.sh boot            # a tablet, until Android is up
#
# The APK is a test build for the emulator's processor (x86_64), which no
# device Braino is put on has, signed with a key made here and thrown away
# with the folder. It is never kept and never published.
# host/android/build.ps1 builds the one for devices.
set -euo pipefail
SDK="${ANDROID_HOME:?no Android SDK: set ANDROID_HOME}"
REPO="$(cd "$(dirname "$0")/.." && pwd)"
LEVEL=30          # Android 11: x86_64 with a debuggable system, and quick to start
SYSTEM="system-images/android-$LEVEL/aosp_atd/x86_64"
# The emulator, its adb and the Android it runs: one version each, from
# Google's own server and held to its SHA-256, as the ESP32's QEMU is
# (tools/esp32_qemu.py). sdkmanager gives the newest there is, so a release
# could be stopped by an emulator nobody here had seen. To take a newer one,
# change the file and the sum together and let android.yml play.
# What: the file, where it is unpacked to, its SHA-256.
GOOGLE="https://dl.google.com/android/repository"
PINNED="
emulator-linux_x64-16970787.zip . a4405349d8a9c52136ab7861e5331dc40e85574bd91cb8889a298a2ff4c52e26
platform-tools_r37.0.3-linux.zip . 214548146cadb2ca3508143d8a1d4be4c59de5bb837253e3ede89ed74cf450d1
sys-img/aosp_atd/x86_64-30_r02.zip $(dirname "$SYSTEM") d202df40dd89d4da054e6278a5c010760827619fb8fb7043969f98908b468979
"

newest() { ls -d "$SDK"/$1 | sort -V | tail -n 1; }

build() {
    local out="$1" ndk tools jar
    ndk="${ANDROID_NDK_LATEST_HOME:-${ANDROID_NDK_ROOT:-$(newest 'ndk/*')}}"
    tools="$(newest 'build-tools/*')"
    jar="$(newest 'platforms/android-*')/android.jar"
    mkdir -p "$out/classes" "$out/stage/lib/x86_64"
    cmake -S "$REPO/host/android" -B "$out/lib" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=x86_64 -DANDROID_PLATFORM=android-24 -DCMAKE_BUILD_TYPE=Release \
        -DBRAINO_TEST_HOOKS=ON
    cmake --build "$out/lib"
    cp "$out/lib/libbraino.so" "$out/stage/lib/x86_64/"
    "$ndk"/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip --strip-unneeded \
        "$out/stage/lib/x86_64/libbraino.so"
    find "$REPO/host/android/java" -name '*.java' -print0 |
        xargs -0 javac --release 8 -nowarn -Xlint:-options -cp "$jar" -d "$out/classes"
    find "$out/classes" -name '*.class' -print0 |
        xargs -0 "$tools/d8" --release --min-api 24 --lib "$jar" --output "$out/stage"
    "$tools/aapt2" compile --dir "$REPO/host/android/res" -o "$out/res.zip"
    # --debug-mode is what lets the test into the app's own folder (run-as).
    "$tools/aapt2" link --debug-mode -o "$out/unsigned.apk" -I "$jar" \
        --manifest "$REPO/host/android/AndroidManifest.xml" \
        --min-sdk-version 24 --target-sdk-version 28 --version-name test "$out/res.zip"
    (cd "$out/stage" && zip -q -r ../unsigned.apk lib classes.dex)
    "$tools/zipalign" -f -p 4 "$out/unsigned.apk" "$out/aligned.apk"
    [ -f "$out/test.keystore" ] || keytool -genkeypair -keystore "$out/test.keystore" \
        -storepass android -keypass android -alias test -keyalg RSA -keysize 2048 \
        -validity 30 -dname "CN=Braino test"
    "$tools/apksigner" sign --ks "$out/test.keystore" --ks-pass pass:android \
        --out "$out/braino-test.apk" "$out/aligned.apk"
    ls -l "$out/braino-test.apk"
}

# Every file of PINNED, into an SDK of the test's own: the machine's is left as it is.
fetch() {
    local file to sum zip
    zip="$(mktemp)"
    while read -r file to sum; do
        [ -n "$file" ] || continue
        curl -fsSL --retry 5 --retry-all-errors -o "$zip" "$GOOGLE/$file"
        echo "$sum  $zip" | sha256sum -c --quiet - ||
            { echo "$file is not the file it was"; return 1; }
        mkdir -p "$1/$to"
        unzip -q -o "$zip" -d "$1/$to"
    done <<<"$PINNED"
    rm -f "$zip"
}

boot() {
    local own="${RUNNER_TEMP:-/tmp}/braino-android" adb i
    rm -rf "$own"
    mkdir -p "$own/sdk/platforms" "$own/avd/braino.avd"
    fetch "$own/sdk"
    # Said, because the emulator would look in the machine's own SDK.
    export ANDROID_HOME="$own/sdk" ANDROID_SDK_ROOT="$own/sdk" ANDROID_AVD_HOME="$own/avd"
    # A tablet, held sideways: what avdmanager writes for a Pixel C.
    printf '%s\n' "path=$own/avd/braino.avd" "target=android-$LEVEL" >"$own/avd/braino.ini"
    cat >"$own/avd/braino.avd/config.ini" <<CONFIG
AvdId=braino
abi.type=x86_64
hw.cpu.arch=x86_64
hw.lcd.width=2560
hw.lcd.height=1800
hw.lcd.density=320
hw.initialOrientation=landscape
hw.accelerometer=yes
hw.sensors.orientation=yes
hw.keyboard=yes
hw.mainKeys=no
hw.battery=yes
image.sysdir.1=$SYSTEM/
tag.id=aosp_atd
CONFIG
    "$own/sdk/emulator/emulator" -avd braino -no-window -no-audio -no-boot-anim -no-snapshot \
        -gpu swiftshader_indirect -camera-back none -camera-front none \
        >"$own/emulator.log" 2>&1 &
    adb="$own/sdk/platform-tools/adb"
    for i in $(seq 1 240); do
        kill -0 $! 2>/dev/null || break
        [ "$(timeout 10 "$adb" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ] && break
        sleep 1
    done
    if ! timeout 10 "$adb" shell wm size; then
        echo "the emulator did not start:"
        "$adb" devices
        tail -n 60 "$own/emulator.log"
        return 1
    fi
    # The test talks to it with the adb it was started with.
    if [ -n "${GITHUB_PATH:-}" ]; then echo "$own/sdk/platform-tools" >>"$GITHUB_PATH"
    else echo "adb is in $own/sdk/platform-tools"; fi
}

case "${1:-}" in
    build) build "$(mkdir -p "${2:?a folder to build in}" && cd "$2" && pwd)" ;;
    boot) boot ;;
    *) sed -n '11,/^set /p' "$0" | sed '$d;s/^# \{0,1\}//'; exit 2 ;;
esac
