# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# Braino! compiled to WebAssembly with Emscripten: the firmware under src/
# and the host platform under host/src/, unchanged, with the few parts that
# talk to a Linux system swapped for host/web/src/. One set of objects, linked
# twice:
#
#   braino-web.js   for a browser page (tools/game_maker plays it there)
#   braino-node.js  for Node, headless, with the real file system: the game
#                   maker's previews, pictures and checks
#
#   emcmake cmake -S host/web -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/web
#
# -DBRAINO_CARD_GAMES=ON puts games from a card in, which the game maker needs.
# -DBRAINO_TEST_HOOKS=ON makes it a test build, which is what a driver needs:
# only that one reads BRAINO_HOST_COMMANDS, BRAINO_SHOTS and BRAINO_TAPS
# (host/src/HostTestEnv.h). It is published nowhere either way.
#
# Both run the firmware on a worker thread (PROXY_TO_PTHREAD), because its
# loop paces itself with delay() and a browser's main thread may not block.
# The firmware draws into the shim's frame buffer as on the PC build; the page
# copies that to a canvas (host/web/src/HostPlatformWeb.cpp). There is no
# network here at all: curl is a stub whose every request fails, so nothing
# this build does reaches the internet. No Bluetooth, no Wi-Fi, no sound yet.

cmake_minimum_required(VERSION 3.20)
project(braino_web CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)   # gnu++17, as on the device
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "host/web builds with emcmake; see the top of this file")
endif()

include(../cmake/BrainoSources.cmake)

# What a Linux system answers, the web build answers itself (or not at all).
list(FILTER HOST_SOURCES EXCLUDE REGEX
  "/host/src/(HostPlatform|HostI2s|HostDrm|HostEvdevKeys)\\.cpp$")
file(GLOB WEB_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(braino_objects OBJECT
  ${FIRMWARE_SOURCES} ${HOST_SOURCES} ${MAP_N_FLAG_SOURCES} ${WEB_SOURCES})
braino_firmware_target(braino_objects "Host-Web"
  "${CMAKE_CURRENT_SOURCE_DIR}/shim" "${BRAINO_HOST_DIR}/src")
target_compile_definitions(braino_objects PRIVATE GUME_VERSION_TAG="web")
option(BRAINO_TEST_HOOKS "Read the variables a test sets (BRAINO_HOST_COMMANDS, BRAINO_SHOTS, ...)" OFF)
if(BRAINO_TEST_HOOKS)
  target_compile_definitions(braino_objects PRIVATE GUME_HOST_TEST_HOOKS=1)
endif()
# Games from a card, as the card images have them: the game maker's page plays
# the very game.wasm a card gets in this console (tools/game_maker/web/console-frame.js).
# wasm3 goes from one instruction to the next by a call in tail position, which
# is a jump on a board and on a PC; without -mtail-call it would be a call here
# and a long game would run out of stack.
option(BRAINO_CARD_GAMES "Run games from a card (wasm3)" OFF)
if(BRAINO_CARD_GAMES)
  braino_card_games(braino_objects)
  target_compile_options(braino_objects PRIVATE -mtail-call)
endif()
target_compile_options(braino_objects PRIVATE -pthread -Wall
  "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/shim/WebPrelude.h")

set(WEB_LINK
  -pthread
  -sPROXY_TO_PTHREAD=1
  -sPTHREAD_POOL_SIZE=12
  # Fixed, not growing: the page reads the frame straight out of the heap,
  # and a heap that grows behind it would leave it reading a stale view.
  -sINITIAL_MEMORY=256MB
  -sSTACK_SIZE=1MB
  -sDEFAULT_PTHREAD_STACK_SIZE=1MB
  -sEXIT_RUNTIME=1
  "-sEXPORTED_FUNCTIONS=_main,_braino_web_input,_braino_web_frame,_braino_web_frame_size,_braino_web_frame_count,_braino_web_pointer,_braino_web_key"
  "-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAPU8,ENV,FS,stringToNewUTF8")
if(BRAINO_CARD_GAMES)
  list(APPEND WEB_LINK -mtail-call)
endif()

foreach(flavour IN ITEMS web node)
  add_executable(braino-${flavour} $<TARGET_OBJECTS:braino_objects>)
  target_link_options(braino-${flavour} PRIVATE ${WEB_LINK}
    "--pre-js=${CMAKE_CURRENT_SOURCE_DIR}/pre-${flavour}.js")
  set_target_properties(braino-${flavour} PROPERTIES SUFFIX ".js")
endforeach()
target_link_options(braino-web PRIVATE -sENVIRONMENT=web,worker)
target_link_options(braino-node PRIVATE -sENVIRONMENT=node -sNODERAWFS=1)
