# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Builds Braino! for Android and packs it into build/android/braino.apk:
#
#   powershell -File host/android/build.ps1            # build the APK
#   powershell -File host/android/build.ps1 -Install   # and install it over ADB
#
# Needs the Android SDK with the NDK, CMake and build-tools (host/android/
# CLAUDE.md says which), and a JDK for javac and apksigner. Nothing here is
# Gradle: the APK is a manifest, one native library and one small Java class
# (Bluetooth's callbacks), so the SDK's own tools pack it directly -- javac and
# d8 for the class, aapt2 for the manifest, zip for the rest, zipalign and
# apksigner to finish.
#
# The APK is signed with a per-machine debug key kept outside the tree
# ($env:LOCALAPPDATA\braino\android-debug.keystore). It is never committed:
# a signing key in a public repository signs for anyone. Keeping the same key
# across builds is what lets `adb install -r` replace the installed Braino
# with its profiles and scores intact.

param(
    [switch]$Install,
    [string]$Sdk = $(if ($env:ANDROID_HOME) { $env:ANDROID_HOME } else { "$env:LOCALAPPDATA\Android\Sdk" }),
    [string]$Ndk = "29.0.14206865",
    [string]$CMake = "3.31.6",
    [string]$BuildTools = "36.1.0",
    [string]$Platform = "android-36",
    # The processor and the oldest Android the APK runs on. The defaults are
    # the Portal+'s; a 32-bit Android 7 tablet (a Galaxy Tab A SM-T350) is
    # -Abi armeabi-v7a -MinSdk 24. Below 26 the sound is OpenSL ES rather
    # than AAudio (CMakeLists.txt). Each ABI builds in its own directory, so
    # building one never throws away the other.
    [ValidateSet("arm64-v8a", "armeabi-v7a")][string]$Abi = "arm64-v8a",
    [ValidateRange(24, 36)][int]$MinSdk = 28,
    # With more than one device on adb, which one -Install goes to.
    [string]$Serial = "",
    # Read the device's battery (a tablet). Off for the Portal+, which has
    # none: see BRAINO_HOST_BATTERY in CMakeLists.txt.
    [switch]$Battery
)

$ErrorActionPreference = "Stop"
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$build = Join-Path $repo $(if ($Abi -eq "arm64-v8a") { "build\android" } else { "build\android-$Abi" })
$cmakeBin = Join-Path $Sdk "cmake\$CMake\bin"
$ndkDir = Join-Path $Sdk "ndk\$Ndk"
$bt = Join-Path $Sdk "build-tools\$BuildTools"
$androidJar = Join-Path $Sdk "platforms\$Platform\android.jar"
foreach ($need in @($cmakeBin, $ndkDir, $bt, $androidJar)) {
    if (-not (Test-Path $need)) { throw "missing $need -- see host/android/CLAUDE.md" }
}
$env:PATH = "$cmakeBin;$env:PATH"

function Invoke-Step([string]$what, [scriptblock]$cmd) {
    Write-Host "[android] $what"
    # The tools report progress on stderr, which Windows PowerShell turns into
    # a terminating error under "Stop". Success is the exit code.
    $saved = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    try { & $cmd } finally { $ErrorActionPreference = $saved }
    if ($LASTEXITCODE -ne 0) { throw "$what failed ($LASTEXITCODE)" }
}

Invoke-Step "configure" {
    & "$cmakeBin\cmake.exe" -S (Join-Path $repo "host\android") -B $build -G Ninja `
        "-DCMAKE_MAKE_PROGRAM=$cmakeBin\ninja.exe" `
        "-DCMAKE_TOOLCHAIN_FILE=$ndkDir\build\cmake\android.toolchain.cmake" `
        "-DANDROID_ABI=$Abi" "-DANDROID_PLATFORM=android-$MinSdk" -DCMAKE_BUILD_TYPE=Release `
        "-DBRAINO_HOST_BATTERY=$(if ($Battery) { 'ON' } else { 'OFF' })" | Out-Null
}
Invoke-Step "build libbraino.so" { & "$cmakeBin\cmake.exe" --build $build }

$lib = Join-Path $build "libbraino.so"
$stage = Join-Path $build "apk"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force (Join-Path $stage "lib\$Abi") | Out-Null
Copy-Item $lib (Join-Path $stage "lib\$Abi\libbraino.so")
# The NDK's own strip: the debug symbols stay in build/android/libbraino.so.
& (Join-Path $ndkDir "toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-strip.exe") `
    --strip-unneeded (Join-Path $stage "lib\$Abi\libbraino.so")

# Bluetooth's callbacks (java/.../BrainoBle.java) into classes.dex. Compiled
# against the same android.jar, for the same oldest Android as the library.
$classes = Join-Path $build "classes"
if (Test-Path $classes) { Remove-Item $classes -Recurse -Force }
New-Item -ItemType Directory -Force $classes | Out-Null
$javaSources = @(Get-ChildItem (Join-Path $PSScriptRoot "java") -Recurse -Filter *.java | ForEach-Object { $_.FullName })
Invoke-Step "compile the Java" {
    & javac --release 8 -nowarn -Xlint:-options -cp $androidJar -d $classes @javaSources
}
$classFiles = @(Get-ChildItem $classes -Recurse -Filter *.class | ForEach-Object { $_.FullName })
Invoke-Step "dex it" {
    & (Join-Path $bt "d8.bat") --release --min-api $MinSdk --lib $androidJar --output $stage @classFiles
}

$unsigned = Join-Path $build "braino-unsigned.apk"
$aligned = Join-Path $build "braino-aligned.apk"
$apk = Join-Path $build "braino.apk"
Invoke-Step "pack the manifest" {
    & (Join-Path $bt "aapt2.exe") link -o $unsigned -I $androidJar `
        --manifest (Join-Path $PSScriptRoot "AndroidManifest.xml") `
        --min-sdk-version $MinSdk --target-sdk-version 28
}
Invoke-Step "add the library and the dex" {
    Push-Location $stage
    try { & jar uf $unsigned "lib/$Abi/libbraino.so" classes.dex } finally { Pop-Location }
}
Invoke-Step "zipalign" { & (Join-Path $bt "zipalign.exe") -f -p 4 $unsigned $aligned }

$keyDir = Join-Path $env:LOCALAPPDATA "braino"
$ks = Join-Path $keyDir "android-debug.keystore"
if (-not (Test-Path $ks)) {
    New-Item -ItemType Directory -Force $keyDir | Out-Null
    Invoke-Step "make this machine's debug key" {
        & keytool -genkeypair -keystore $ks -storepass android -keypass android `
            -alias braino -keyalg RSA -keysize 2048 -validity 10000 `
            -dname "CN=Braino debug, O=Braino" | Out-Null
    }
}
Invoke-Step "sign" {
    & (Join-Path $bt "apksigner.bat") sign --ks $ks --ks-pass pass:android `
        --key-pass pass:android --out $apk $aligned
}
"[android] built {0} ({1:N1} MB)" -f $apk, ((Get-Item $apk).Length / 1MB)

if ($Install) {
    $to = if ($Serial) { @("-s", $Serial) } else { @() }
    Invoke-Step "install" { & adb @to install -r $apk }
    # Android shows an app Wi-Fi names, and Bluetooth scan results, only
    # behind the location permission. An app normally asks for it in one of
    # Android's dialogs, which Braino, as the whole device, never shows. It never
    # asks where the device is; see HostWifiOsAndroid.cpp and
    # HostNimBLEAndroid.cpp.
    Invoke-Step "grant the Wi-Fi names and Bluetooth scan permission" {
        & adb @to shell pm grant io.github.iamankushpandit.braino android.permission.ACCESS_FINE_LOCATION
    }
}
