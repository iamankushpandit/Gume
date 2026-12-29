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
IMAGE="system-images;android-$LEVEL;aosp_atd;x86_64"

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

boot() {
    local cli; cli="$(newest 'cmdline-tools/*')/bin"
    # Said, because the two tools below look in different places by themselves.
    export ANDROID_AVD_HOME="${RUNNER_TEMP:-/tmp}/avd"
    mkdir -p "$ANDROID_AVD_HOME"
    # `yes` ends on a closed pipe, which pipefail would take for a failure.
    (yes || true) | "$cli/sdkmanager" --install "$IMAGE" emulator platform-tools >/dev/null
    echo no | "$cli/avdmanager" create avd --force --name braino --package "$IMAGE" --device pixel_c
    "$SDK/emulator/emulator" -avd braino -no-window -no-audio -no-boot-anim -no-snapshot \
        -gpu swiftshader_indirect -camera-back none -camera-front none \
        >"${RUNNER_TEMP:-/tmp}/android-emulator.log" 2>&1 &
    local adb="$SDK/platform-tools/adb" i
    for i in $(seq 1 240); do
        kill -0 $! 2>/dev/null || break
        [ "$(timeout 10 "$adb" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ] && break
        sleep 1
    done
    if ! timeout 10 "$adb" shell wm size; then
        echo "the emulator did not start:"
        "$adb" devices
        tail -n 60 "${RUNNER_TEMP:-/tmp}/android-emulator.log"
        return 1
    fi
}

case "${1:-}" in
    build) build "$(mkdir -p "${2:?a folder to build in}" && cd "$2" && pwd)" ;;
    boot) boot ;;
    *) sed -n '11,/^set /p' "$0" | sed '$d;s/^# \{0,1\}//'; exit 2 ;;
esac
