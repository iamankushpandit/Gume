# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Builds Braino! for Android and packs it into build/android/braino.apk -- one
# APK for every Android device from 7.0 up, on 64-bit and 32-bit ARM:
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
    # Which device -Install goes to; with none named, every device on adb.
    [string]$Serial = ""
)

# The same APK goes on every device, so nothing here varies by device: both
# processors' libraries are packed and Android installs the one it runs, and a
# battery is looked for at run time (PowerProbe::batteryFitted()). Android 7.0
# (API 24) is the floor: the Galaxy Tab A runs 7.1, and nothing older has been
# tried.
$Abis = @("arm64-v8a", "armeabi-v7a")
$MinSdk = 24

$ErrorActionPreference = "Stop"
$repo = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$build = Join-Path $repo "build\android"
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

$stage = Join-Path $build "apk"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
foreach ($Abi in $Abis) {
    # Each processor builds in its own directory, so building one never
    # throws the other's objects away.
    $abiBuild = Join-Path $build $Abi
    Invoke-Step "configure $Abi" {
        & "$cmakeBin\cmake.exe" -S (Join-Path $repo "host\android") -B $abiBuild -G Ninja `
            "-DCMAKE_MAKE_PROGRAM=$cmakeBin\ninja.exe" `
            "-DCMAKE_TOOLCHAIN_FILE=$ndkDir\build\cmake\android.toolchain.cmake" `
            "-DANDROID_ABI=$Abi" "-DANDROID_PLATFORM=android-$MinSdk" -DCMAKE_BUILD_TYPE=Release | Out-Null
    }
    Invoke-Step "build libbraino.so for $Abi" { & "$cmakeBin\cmake.exe" --build $abiBuild }
    New-Item -ItemType Directory -Force (Join-Path $stage "lib\$Abi") | Out-Null
    Copy-Item (Join-Path $abiBuild "libbraino.so") (Join-Path $stage "lib\$Abi\libbraino.so")
    # The NDK's own strip: the debug symbols stay in build/android/<abi>/.
    & (Join-Path $ndkDir "toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-strip.exe") `
        --strip-unneeded (Join-Path $stage "lib\$Abi\libbraino.so")
}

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
$version = [regex]::Match((Get-Content -Raw (Join-Path $repo "include\AppVersion.h")),
    '#define\s+BRAINO_VERSION\s+"([^"]+)"').Groups[1].Value
if (-not $version) { throw "no BRAINO_VERSION in include/AppVersion.h" }
# res/ holds one file, xml/device_admin.xml, which Android reads to accept
# BrainoAdmin as the device owner (docs/ANDROID-KIOSK.md).
$resZip = Join-Path $build "res.zip"
Invoke-Step "compile the resources" {
    & (Join-Path $bt "aapt2.exe") compile --dir (Join-Path $PSScriptRoot "res") -o $resZip
}
Invoke-Step "pack the manifest ($version)" {
    & (Join-Path $bt "aapt2.exe") link -o $unsigned -I $androidJar `
        --manifest (Join-Path $PSScriptRoot "AndroidManifest.xml") `
        --min-sdk-version $MinSdk --target-sdk-version 28 --version-name $version `
        $resZip
}
Invoke-Step "add the library and the dex" {
    Push-Location $stage
    $libs = @($Abis | ForEach-Object { "lib/$_/libbraino.so" })
    try { & jar uf $unsigned @libs classes.dex } finally { Pop-Location }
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
    $targets = if ($Serial) { @($Serial) } else {
        @(& adb devices | Select-Object -Skip 1 | Where-Object { $_ -match "\tdevice$" } |
          ForEach-Object { ($_ -split "\t")[0] })
    }
    if ($targets.Count -eq 0) { throw "no device on adb" }
    foreach ($t in $targets) {
        $to = @("-s", $t)
        Invoke-Step "install on $t" { & adb @to install -r $apk }
        # Android shows an app Wi-Fi names, and Bluetooth scan results, only
        # behind the location permission. Braino asks for it in Android's
        # own dialog when Nearby is switched on; a console set up over the
        # cable has it already. It never asks where the device is; see
        # HostWifiOsAndroid.cpp and BrainoHear.java.
        Invoke-Step "grant the Wi-Fi names and Bluetooth scan permission on $t" {
            & adb @to shell pm grant io.github.iamankushpandit.braino android.permission.ACCESS_FINE_LOCATION
        }
        # And Android gives an app neither while the device's location is
        # switched off (issue 437). A kind the device has: a Portal+ stood on
        # "GPS only", has no GPS, and heard nobody for six days. From Android
        # 10 there is one switch and no kinds.
        $api = [int]("$(& adb @to shell getprop ro.build.version.sdk)".Trim())
        if ($api -ge 29) {
            Invoke-Step "switch location on on $t" {
                & adb @to shell cmd location set-location-enabled true
            }
        } else {
            $features = @(& adb @to shell pm list features) -replace "\s", ""
            $kind = @("network", "gps") |
                Where-Object { $features -contains "feature:android.hardware.location.$_" } |
                Select-Object -First 1
            if ($kind) {
                Invoke-Step "switch location on ($kind) on $t" {
                    & adb @to shell settings put secure location_providers_allowed "+$kind"
                }
            } else {
                "[android] $t has no kind of location to switch on: Nearby may hear nobody there"
            }
        }
        # Braino's brightness slider is the device's brightness, so Android's
        # own slider and the keyguard agree with it (BrainoScreen.java). A
        # special permission, granted through appops, not pm grant.
        Invoke-Step "let Braino set the system brightness on $t" {
            & adb @to shell appops set io.github.iamankushpandit.braino WRITE_SETTINGS allow
        }
        # Games from a card are read from apps/ on a removable volume
        # (BrainoCards.java), which Android shows an app only behind this
        # permission. Granted on the Portal+ too, where nothing asks for it:
        # its profile takes no cards (consoles/meta-portal-plus.conf).
        Invoke-Step "let Braino read games from a card on $t" {
            & adb @to shell pm grant io.github.iamankushpandit.braino android.permission.READ_EXTERNAL_STORAGE
        }
        if ($api -ge 29 -or $kind) {
            "[android] $t`: location is now switched on, so that Android lets Braino listen for"
            "[android]   other consoles and list Wi-Fi networks. Braino never reads where it is."
            "[android]   Nearby and its beacon stay off until they are switched on in Braino."
        }
    }
}
