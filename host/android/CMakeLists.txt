# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Braino! on Android -- the Meta Portal+ first: src/ compiled unchanged, as
# every host build compiles it, into libbraino.so for the system's own
# android.app.NativeActivity. host/android/build.ps1 packs this library,
# AndroidManifest.xml and one small Java class (Bluetooth's callbacks) into an
# APK.
#
#   cmake -S host/android -B build/android -G Ninja \
#     -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
#     -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24
#
# One APK for every Android device from 7.0 (API 24) up: build.ps1 builds this
# once per processor (arm64-v8a, armeabi-v7a) and packs both libraries, and
# Android installs the one the device runs. Nothing differs per device at
# build time -- whether a battery is fitted is asked at run time
# (PowerProbe::batteryFitted()).
#   cmake --build build/android
#
# What this build replaces from host/src/, and with what:
#   HostPlatform.cpp (SDL window, mouse, gamepad) -> src/HostPlatformAndroid.cpp
#   HostI2s.cpp      (SDL audio queue)            -> src/HostI2sOpenSLES.cpp
#   HostMain.cpp's main()                         -> src/AndroidMain.cpp's
#                                                    android_main(), which
#                                                    calls the same hostMain()
#   HostDrm.cpp      (kernel display driver)      -> not built: the window is
#                                                    the panel here
#   HostNimBLE.cpp   (raw HCI socket)             -> src/HostNimBLEAndroid.cpp,
#                                                    Android's Bluetooth API
#                                                    over JNI; its callbacks
#                                                    are the one Java class,
#                                                    java/.../BrainoBle.java,
#                                                    which build.ps1 compiles
#   HostScreenPower.cpp (kernel backlight)        -> src/HostScreenPowerAndroid.cpp,
#                                                    which hands the screen to
#                                                    Android while Braino sleeps
#                                                    (java/.../BrainoScreen.java)
#   HostConsoleDetect.cpp (device tree, and       -> src/HostConsoleDetectAndroid.cpp,
#   /etc/braino/consoles)                            the device's own name against
#                                                    consoles/*.conf, compiled in
#   HostCardFolders.cpp ($BRAINO_APPS)            -> src/HostCardFoldersAndroid.cpp,
#                                                    apps/ on each removable
#                                                    volume Android has mounted
#                                                    (java/.../BrainoCards.java)
# Everything else in host/src/ is the desktop's own file.

cmake_minimum_required(VERSION 3.20)
project(braino_android CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)   # gnu++17, as on the device
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(NOT ANDROID)
  message(FATAL_ERROR "host/android builds with the NDK's toolchain file; see the top of this file")
endif()

include(../cmake/BrainoSources.cmake)

list(FILTER HOST_SOURCES EXCLUDE REGEX "/host/src/(HostPlatform|HostI2s|HostDrm|HostDevicePose|HostLauncherText|HostWifiOs|HostNimBLE|HostScreenPower|HostDeviceIdentity|HostEvdevKeys|HostHotspot|HostConsoleDetect|HostCardFolders|HostTypeZoom|HostLevelReach|HostScreenPin|HostHearNearby)\\.cpp$")

# libcurl for HostNet.cpp's HTTPClient, built here because Android ships none.
# HTTP only: the time zone lookup (ip-api.com) is plain HTTP, and the update
# check, which is HTTPS, fails cleanly rather than leaving the device by a
# route the desktop build does not take. Giving it TLS is a decision about
# which library to trust with it, not something to slip in here.
include(FetchContent)
set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_LIBCURL_DOCS OFF CACHE BOOL "" FORCE)
set(BUILD_MISC_DOCS OFF CACHE BOOL "" FORCE)
set(ENABLE_CURL_MANUAL OFF CACHE BOOL "" FORCE)
set(HTTP_ONLY ON CACHE BOOL "" FORCE)
set(CURL_ENABLE_SSL OFF CACHE BOOL "" FORCE)
set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
set(CURL_USE_LIBSSH2 OFF CACHE BOOL "" FORCE)
set(CURL_ZLIB OFF CACHE STRING "" FORCE)
set(CURL_BROTLI OFF CACHE STRING "" FORCE)
set(CURL_ZSTD OFF CACHE STRING "" FORCE)
set(USE_NGHTTP2 OFF CACHE BOOL "" FORCE)
set(USE_LIBIDN2 OFF CACHE BOOL "" FORCE)
set(ENABLE_ARES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(curl
  GIT_REPOSITORY https://github.com/curl/curl.git
  GIT_TAG curl-8_11_1
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(curl)

# The system's NativeActivity calls into this; the glue turns its callbacks
# into the looper android_main() pumps (src/HostAndroid.h).
add_library(native_app_glue STATIC
  "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c")
target_include_directories(native_app_glue PUBLIC
  "${ANDROID_NDK}/sources/android/native_app_glue")

file(GLOB ANDROID_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
# Sound is OpenSL ES, on every version. AAudio arrived in Android 8, and a
# library linked against libaaudio.so does not even load on Android 7, so one
# APK for both cannot use it; OpenSL ES is on every Android this runs on.

add_library(braino SHARED
  ${FIRMWARE_SOURCES} ${HOST_SOURCES} ${MAP_N_FLAG_SOURCES} ${ANDROID_SOURCES})
# This build's own files, then host/src/ for the interfaces they implement
# (HostPlatform.h, HostI2s.h, HostMain.h), then the shared roots.
braino_firmware_target(braino "Android"
  "${CMAKE_CURRENT_SOURCE_DIR}/src" "${BRAINO_HOST_DIR}/src")

# A test build, for an emulator and for nothing else: it takes the variables
# a test sets from a file in the app's own folder and its console from two
# pipes there (src/AndroidMain.cpp, tools/driver_android.py). It is refused for
# the processors of the devices Braino is put on, so no APK anybody is given
# can be one.
option(BRAINO_TEST_HOOKS "Read the variables a test sets (emulator only)" OFF)
if(BRAINO_TEST_HOOKS)
  if(NOT ANDROID_ABI STREQUAL "x86_64")
    message(FATAL_ERROR "BRAINO_TEST_HOOKS is for the emulator's x86_64; ${ANDROID_ABI} is a device's")
  endif()
  target_compile_definitions(braino PRIVATE GUME_HOST_TEST_HOOKS=1)
endif()

# The device part of the version (include/FirmwareVersion.h). The sealing
# key for the Wi-Fi network and the admin PIN comes from the app's private
# storage, since an app can read no processor serial (host/src/HostSecret.cpp).
target_compile_definitions(braino PRIVATE
  GUME_VERSION_TAG="android"
  GUME_HOST_SANDBOXED_KEY=1)
# The battery, read through Linux's power-supply driver as on a handheld
# (host/src/HostBattery.h), on every device. Whether one is fitted is asked
# at run time: a tablet lets an app read its battery supply, and the Portal+,
# on the mains, lets an app read none, which Board::batterySensed() takes as
# no battery -- no badge, no warnings, "None" in System Info.
target_compile_definitions(braino PRIVATE GUME_HOST_BATTERY=1)
target_compile_options(braino PRIVATE -Wall)
# NativeActivity finds the entry point by name; keep it through the link.
target_link_options(braino PRIVATE "-u" "ANativeActivity_onCreate")
# Android's seccomp filter kills an app that calls these, and Braino would
# restart into the same call forever; src/HostSandboxAndroid.cpp answers them
# as a desktop does instead (-1, EPERM). See that file.
target_link_options(braino PRIVATE "-Wl,--wrap=settimeofday" "-Wl,--wrap=mount")
# Android 7's C library gives up on a format that is not UTF-8, which every
# translated format with a Hindi or Russian letter is, and the line came out
# empty; src/HostFormatAndroid.cpp reads such a format a byte at a time.
target_link_options(braino PRIVATE "-Wl,--wrap=snprintf" "-Wl,--wrap=vsnprintf"
  "-Wl,--wrap=__snprintf_chk" "-Wl,--wrap=__vsnprintf_chk")

# Games from a card, on every Android device: the same runtime as the card
# images (braino_card_games(), cmake/BrainoSources.cmake). Where they come
# from is the device's: apps/ on a removable volume -- a microSD card, a USB
# stick -- and a device with none has no card games (src/HostCardFoldersAndroid.cpp).
braino_card_games(braino)

# The console profiles an Android device may match (consoles/*.conf; today
# the Meta Portal+, which takes no cards), compiled in: an app has no
# /etc/braino/consoles. Each file becomes one string, parsed at start-up by
# the same HostConsole::parse() the Linux images use.
file(GLOB ANDROID_CONSOLES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/consoles/*.conf")
list(SORT ANDROID_CONSOLES)
set(ANDROID_CONSOLES_H "// Generated from host/android/consoles/*.conf by CMakeLists.txt.\n#pragma once\n")
string(APPEND ANDROID_CONSOLES_H "static const char* const BRAINO_ANDROID_CONSOLES[] = {\n")
foreach(conf ${ANDROID_CONSOLES})
  file(READ "${conf}" CONF_TEXT)
  string(FIND "${CONF_TEXT}" ")braino\"" CONF_CLASH)
  if(NOT CONF_CLASH EQUAL -1)
    message(FATAL_ERROR "${conf} holds )braino\", which ends the string it is compiled into")
  endif()
  string(APPEND ANDROID_CONSOLES_H "R\"braino(${CONF_TEXT})braino\",\n")
endforeach()
string(APPEND ANDROID_CONSOLES_H "nullptr};\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/consoles/BrainoAndroidConsoles.h.new" "${ANDROID_CONSOLES_H}")
configure_file("${CMAKE_CURRENT_BINARY_DIR}/consoles/BrainoAndroidConsoles.h.new"
               "${CMAKE_CURRENT_BINARY_DIR}/consoles/BrainoAndroidConsoles.h" COPYONLY)
target_include_directories(braino PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/consoles")
target_link_libraries(braino PRIVATE native_app_glue CURL::libcurl android log OpenSLES m)
