# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Braino! as a desktop program: the firmware under src/, compiled unchanged
# against the shims in host/shim/ and the SDL platform in host/src/.
#
#   cmake -S host -B build/host -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/host -j
#   ./build/host/braino
#
# The libraries are fetched at the exact versions platformio.ini pins, so the
# fonts and the flag artwork are the ones the device draws. TFT_eSPI's driver
# code is never compiled -- only its font tables are included, by
# host/src/HostTft.cpp. NimBLE is not fetched: host/shim/NimBLEDevice.h answers
# the few calls the beacon and scanner make, over Linux's HCI socket.

cmake_minimum_required(VERSION 3.20)
project(braino_host CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)   # gnu++17, as on the device
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(CURL REQUIRED IMPORTED_TARGET libcurl)
find_package(Threads REQUIRED)

# The pinned libraries, the firmware's sources, the generated headers and the
# include roots -- shared with host/android/ (cmake/BrainoSources.cmake).
include(cmake/BrainoSources.cmake)

add_executable(braino ${FIRMWARE_SOURCES} ${HOST_SOURCES} ${MAP_N_FLAG_SOURCES})
braino_firmware_target(braino "Host-SDL")

# A handheld reads its battery through Linux's power-supply driver; a desktop
# build reports none (see boards/host.h). Cross-compiled builds are handhelds.
option(BRAINO_HOST_BATTERY "Read the battery from /sys/class/power_supply" ${CMAKE_CROSSCOMPILING})
if(BRAINO_HOST_BATTERY)
  target_compile_definitions(braino PRIVATE GUME_HOST_BATTERY=1)
endif()

# The Wi-Fi network and the admin PIN are sealed before they reach nvs.txt
# (host/src/HostSecret.h). A handheld keeps that file on a card any laptop
# reads, so its key must come from the processor and nothing else; a desktop
# build may fall back to the OS's machine id.
option(BRAINO_HOST_STRICT_SECRETS "Seal settings only with a processor-bound key" ${CMAKE_CROSSCOMPILING})
if(BRAINO_HOST_STRICT_SECRETS)
  target_compile_definitions(braino PRIVATE GUME_HOST_STRICT_SECRETS=1)
endif()

# A handheld's backlight is switched off while the firmware's panel sleeps
# (host/src/HostScreenPower.h). A desktop build leaves the computer's own
# screen alone.
option(BRAINO_HOST_SCREEN_POWER "Switch the real backlight off in sleep" ${CMAKE_CROSSCOMPILING})
if(BRAINO_HOST_SCREEN_POWER)
  target_compile_definitions(braino PRIVATE GUME_HOST_SCREEN_POWER=1)
endif()

# A whole-device image with no window system draws straight to the kernel's
# display driver (host/src/HostDrm.h) and uses SDL only for the gamepad and
# sound. Off for desktops, where SDL's window is the screen.
option(BRAINO_HOST_DRM "Draw to the panel through DRM instead of an SDL window" OFF)
if(BRAINO_HOST_DRM)
  target_compile_definitions(braino PRIVATE GUME_HOST_DRM=1)
endif()

# Games from a card: the WebAssembly runtime (wasm3) and src/wasm/, which run
# the games in $BRAINO_APPS (several folders with ':' between them) or
# <data dir>/apps (host/src/HostCardFolders.cpp). The card images turn it on
# (host/buildroot/); a desktop build asks for it. The Android build always
# has it (host/android/CMakeLists.txt), and a console there takes games only
# from a removable card. docs/WASM_SPIKE.md; the runtime itself is
# braino_card_games() in cmake/BrainoSources.cmake.
option(BRAINO_CARD_GAMES "Run games from a card (wasm3)" OFF)
# A bench rather than a product (src/wasm/CardBench.h): lists and runs a
# bare <name>.wasm, takes one over `wasm-put`, keeps a log of each run.
# Never in an image anybody is given.
option(BRAINO_CARD_BENCH "Card games as a bench: bare files, wasm-put, the log" OFF)
if(BRAINO_CARD_GAMES)
  braino_card_games(braino)
  if(BRAINO_CARD_BENCH)
    target_compile_definitions(braino PRIVATE GUME_CARD_BENCH=1)
  endif()
endif()

# Hooks for testing the host itself, never in an image anybody is given:
# BRAINO_SLOW_FRAME_MS=<ms> makes every frame of the firmware's that much
# slower, between the host's last look at the keys and the firmware's read
# of the touch -- the worst place, for proving that no press is lost to a
# slow frame (host/src/HostFrameTaps.h); BRAINO_PHONE_CODE=<four digits>
# fixes the phones' pairing code, so a script can type it
# (host/src/HostPhones.cpp); BRAINO_SEED=<n> fixes the random numbers
# (host/src/HostArduino.cpp), the device id's included; BRAINO_SLOW_CARD_MS=<n>
# makes a card game's saves slow (host/src/HostWasmFiles.cpp);
# BRAINO_ANSWER_AS=board|keyless shows About's words for another console
# (host/src/HostAnswerAs.h); BRAINO_WORDS_LOG=1 logs every text drawn
# (host/src/HostFit.h); and the switches that drive the program or log
# what it shows -- BRAINO_HOST_COMMANDS, BRAINO_TAPS, BRAINO_SHOTS,
# BRAINO_WALK_LOG, BRAINO_FIT_LOG, BRAINO_PHONES, BRAINO_BLE_LOOPBACK,
# BRAINO_FAKE_SUSPEND (host/src/HostTestEnv.h). Off, those variables
# are never read, so no environment -- a start script, a kernel command line
# on a card's boot partition -- can fix the code or the id on a console,
# or have it write players' names to a log (issues 57 and 69). Every card image is cross-compiled, so a cross-compiled build
# refuses them; tools/check_privacy.py holds the rest.
option(BRAINO_TEST_HOOKS "Read the variables a test sets (BRAINO_TAPS, BRAINO_PHONE_CODE, ...)" OFF)
if(BRAINO_TEST_HOOKS)
  if(CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "BRAINO_TEST_HOOKS is for a PC test build; a cross-compiled build is an image somebody is given")
  endif()
  target_compile_definitions(braino PRIVATE GUME_HOST_TEST_HOOKS=1)
  # A list of keys with one everybody has, so that a signed game can be tried,
  # and the check of a signature on its own (test/host/keys/, sign_check.cpp).
  if(BRAINO_CARD_GAMES)
    target_include_directories(braino BEFORE PRIVATE "${REPO_ROOT}/test/host/keys")
    add_executable(sign_check "${REPO_ROOT}/test/host/sign_check.cpp" "${REPO_ROOT}/src/wasm/SignCheck.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/src/HostSha256.cpp" ${BRAINO_MBEDTLS_SOURCES})
    target_include_directories(sign_check PRIVATE "${REPO_ROOT}/test/host/keys" "${CMAKE_CURRENT_SOURCE_DIR}/shim" "${REPO_ROOT}/src"
      "${REPO_ROOT}/include")
    target_compile_definitions(sign_check PRIVATE GUME_CARD_GAMES=1)
    target_link_options(sign_check PRIVATE -Wl,--wrap=calloc)   # memory that runs out, on purpose
  endif()
  message(STATUS "Braino: a test build, which reads the variables a test sets -- never an image")
endif()

# Games whose code this build leaves out: ids with ; or , between them. The
# games stay listed and say why they cannot be opened (include/GameBuild.h);
# tools/game_libs.py is the one definition of which files a game is. Empty in
# every build today.
set(BRAINO_GAMES_OUT "" CACHE STRING "Game ids whose code to leave out of this build")
if(BRAINO_GAMES_OUT)
  string(REPLACE ";" "," BRAINO_GAMES_OUT_IDS "${BRAINO_GAMES_OUT}")
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  execute_process(
    COMMAND ${Python3_EXECUTABLE} "${REPO_ROOT}/tools/game_libs.py" --out "${BRAINO_GAMES_OUT_IDS}"
    WORKING_DIRECTORY "${REPO_ROOT}"
    OUTPUT_VARIABLE BRAINO_GAMES_OUT_FILES
    RESULT_VARIABLE BRAINO_GAMES_OUT_RESULT
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT BRAINO_GAMES_OUT_RESULT EQUAL 0)
    message(FATAL_ERROR "BRAINO_GAMES_OUT names a game tools/game_libs.py does not know: ${BRAINO_GAMES_OUT}")
  endif()
  string(REPLACE "\n" ";" BRAINO_GAMES_OUT_FILES "${BRAINO_GAMES_OUT_FILES}")
  get_target_property(BRAINO_ALL_SOURCES braino SOURCES)
  foreach(left_out IN LISTS BRAINO_GAMES_OUT_FILES)
    list(REMOVE_ITEM BRAINO_ALL_SOURCES "${REPO_ROOT}/${left_out}")
  endforeach()
  set_target_properties(braino PROPERTIES SOURCES "${BRAINO_ALL_SOURCES}")
  target_compile_definitions(braino PRIVATE "GUME_GAMES_OUT=\"${BRAINO_GAMES_OUT_IDS}\"")
  message(STATUS "Braino: without ${BRAINO_GAMES_OUT_IDS}")
endif()

# The device part of the version (include/FirmwareVersion.h): "host" on a
# desktop, the chip family on a handheld image (braino.mk passes h700).
set(BRAINO_VERSION_TAG "host" CACHE STRING "Device part of the version, after the +")
if(NOT BRAINO_VERSION_TAG MATCHES "^[0-9a-z-]+$")
  message(FATAL_ERROR "BRAINO_VERSION_TAG must be lower case [0-9a-z-]: ${BRAINO_VERSION_TAG}")
endif()
target_compile_definitions(braino PRIVATE GUME_VERSION_TAG="${BRAINO_VERSION_TAG}")

target_compile_options(braino PRIVATE -Wall)
target_link_libraries(braino PRIVATE PkgConfig::SDL2 PkgConfig::CURL Threads::Threads m)

# The synthesiser on its own: every cue written to a WAV file, through the
# firmware's own src/hal/AudioSynth.cpp, BoardAudio.cpp and BoardAudioCues.cpp
# and nothing else from src/. braino-sounds generates as the codec path does (16-bit,
# 16 kHz: this program, the Freenove and a bare I2S amplifier);
# braino-sounds-dac as the E32R28T-1's built-in DAC does (24 kHz, of which
# the speaker hears the high byte). host/CLAUDE.md, "Hearing the sounds".
set(SOUND_SOURCES
  "${REPO_ROOT}/src/hal/AudioSynth.cpp"
  "${REPO_ROOT}/src/hal/BoardAudio.cpp"
  "${REPO_ROOT}/src/hal/BoardAudioCues.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/sound/SoundRender.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/sound/SoundStubs.cpp")
foreach(flavour IN ITEMS codec dac)
  if(flavour STREQUAL "codec")
    set(sound_target braino-sounds)
    set(sound_board "boards/host.h")
    set(sound_name "Host-SDL")
  else()
    set(sound_target braino-sounds-dac)
    set(sound_board "boards/e32r28t1.h")
    set(sound_name "E32R28T-1")
  endif()
  add_executable(${sound_target} ${SOUND_SOURCES})
  target_include_directories(${sound_target} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/shim"
    "${REPO_ROOT}/include"
    "${REPO_ROOT}/src"
    "${REPO_ROOT}/src/hal")
  target_compile_definitions(${sound_target} PRIVATE
    GUME_BOARD_HEADER="${sound_board}"
    BOARD_NAME="${sound_name}")
  # The sets beside the console's own are Linux's and Android's alone.
  if(flavour STREQUAL "codec")
    target_sources(${sound_target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/HostSoundSets.cpp")
    target_compile_definitions(${sound_target} PRIVATE GUME_SOUND_SETS=1)
  endif()
  target_compile_options(${sound_target} PRIVATE -Wall)
  target_link_libraries(${sound_target} PRIVATE m)
endforeach()
