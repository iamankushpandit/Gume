# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# What every build of src/ off the ESP32 shares: the libraries at the versions
# platformio.ini pins, the firmware's sources minus what a host replaces, the
# generated headers, and the include roots and definitions the firmware is
# compiled with. host/CMakeLists.txt (the desktop and the RG40XX V) and
# host/android/CMakeLists.txt (the Portal) both include this, so a pinned
# version or an excluded file is stated once and cannot differ between them.
#
# Sets FIRMWARE_SOURCES, HOST_SOURCES (every host/src/*.cpp; a build filters
# out what it replaces), MAP_N_FLAG_SOURCES and STAMP_DIR, and defines
# braino_firmware_target(<target> <board name>).

get_filename_component(BRAINO_HOST_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
get_filename_component(REPO_ROOT "${BRAINO_HOST_DIR}/.." ABSOLUTE)

include(FetchContent)
# SOURCE_SUBDIR points at nothing on purpose: these are Arduino libraries,
# not CMake projects, and only their sources are wanted.
FetchContent_Declare(tft_espi
  GIT_REPOSITORY https://github.com/Bodmer/TFT_eSPI.git
  GIT_TAG V2.5.43
  GIT_SHALLOW TRUE
  SOURCE_SUBDIR none)
FetchContent_Declare(arduinojson
  GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git
  GIT_TAG v7.4.3
  GIT_SHALLOW TRUE
  SOURCE_SUBDIR none)
FetchContent_Declare(map_n_flag
  GIT_REPOSITORY https://github.com/iamankushpandit/map-n-flag.git
  GIT_TAG 6f516cbfcb87ccd2cacacae5329ffe185ace00ab
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(tft_espi arduinojson map_n_flag)

# The firmware, minus what the host replaces: the hardware
# watchdog, the codec/DAC backend and each ESP32 implementation of a platform
# interface -- the power probe, suspend and the panel's size (see
# host/src/Host*.cpp) -- and every
# standalone bench probe, which has its own setup() and loop().
file(GLOB FIRMWARE_SOURCES CONFIGURE_DEPENDS
  "${REPO_ROOT}/src/engine/*.cpp"
  "${REPO_ROOT}/src/catalog/*.cpp"
  "${REPO_ROOT}/src/games/*.cpp"
  "${REPO_ROOT}/src/ui/*.cpp"
  "${REPO_ROOT}/src/hal/*.cpp"
  "${REPO_ROOT}/src/vm/*.cpp"
  "${REPO_ROOT}/src/wasm/*.cpp")
list(FILTER FIRMWARE_SOURCES EXCLUDE REGEX
  "/src/hal/(Watchdog|BoardAudioBackend|PowerProbeEsp32|SystemSuspendEsp32|PanelSizeEsp32|SleepPowerEsp32|RadioDutyEsp32|DevicePoseEsp32|LauncherTextEsp32|PhoneLinkEsp32|PlayAbilitiesEsp32|DataFilesEsp32|SystemFactsEsp32|CardProbeEsp32|ScreenTurnsEsp32|PanelLampEsp32|LevelReachEsp32|SecretStoreEsp32|ScreenPinEsp32|HearNearbyEsp32)\.cpp$")
list(FILTER FIRMWARE_SOURCES EXCLUDE REGEX "/src/ui/(PanelArtEsp32|TypeZoomEsp32)\\.cpp$")
list(FILTER FIRMWARE_SOURCES EXCLUDE REGEX "/src/engine/GroupGamesEsp32\\.cpp$")
list(FILTER FIRMWARE_SOURCES EXCLUDE REGEX "/src/wasm/WasmFilesEsp32\\.cpp$")
list(FILTER FIRMWARE_SOURCES EXCLUDE REGEX "/src/wasm/WasmStackEsp32\\.cpp$")
# The boards' translations, the system screens only; host/src/HostLang*.cpp
# carry every string, the games' too (tools/gen_lang.py).
list(FILTER FIRMWARE_SOURCES EXCLUDE REGEX "/src/ui/Lang(Strings|Glyphs)\\.cpp$")
list(APPEND FIRMWARE_SOURCES
  "${REPO_ROOT}/src/main.cpp"
  "${REPO_ROOT}/src/BuildStamp.cpp")

file(GLOB HOST_SOURCES CONFIGURE_DEPENDS "${BRAINO_HOST_DIR}/src/*.cpp")
# The large flags, copied into the program by the assembler (HostFlagFile.cpp).
set_source_files_properties("${BRAINO_HOST_DIR}/src/HostFlagFile.cpp" PROPERTIES
  COMPILE_DEFINITIONS "BRAINO_FLAGS_BIN=\"${BRAINO_HOST_DIR}/art/flags.bin\""
  OBJECT_DEPENDS "${BRAINO_HOST_DIR}/art/flags.bin")
file(GLOB_RECURSE MAP_N_FLAG_SOURCES CONFIGURE_DEPENDS
  "${map_n_flag_SOURCE_DIR}/src/*.cpp" "${map_n_flag_SOURCE_DIR}/src/*.c")
list(FILTER MAP_N_FLAG_SOURCES EXCLUDE REGEX "[Ll]vgl")

set(STAMP_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${STAMP_DIR}")
add_custom_target(build_stamp ALL
  COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${REPO_ROOT}
          -DOUTPUT=${STAMP_DIR}/GumeBuildStamp.h
          -P ${BRAINO_HOST_DIR}/cmake/BuildStamp.cmake
  BYPRODUCTS ${STAMP_DIR}/GumeBuildStamp.h
  COMMENT "Build stamp")

add_custom_command(
  OUTPUT ${STAMP_DIR}/BrainoMarkSvg.h
  COMMAND ${CMAKE_COMMAND} -DSVG=${REPO_ROOT}/tools/braino-badge.svg
          -DOUTPUT=${STAMP_DIR}/BrainoMarkSvg.h
          -P ${BRAINO_HOST_DIR}/cmake/EmbedMark.cmake
  DEPENDS ${REPO_ROOT}/tools/braino-badge.svg ${BRAINO_HOST_DIR}/cmake/EmbedMark.cmake
  COMMENT "Embedding the Braino mark")
add_custom_target(embed_mark DEPENDS ${STAMP_DIR}/BrainoMarkSvg.h)

# The typeface the host draws text in (host/fonts/README.md), compiled in so
# no device needs a font directory. Rasterised by host/third_party/stb.
add_custom_command(
  OUTPUT ${STAMP_DIR}/BrainoFontTtf.h
  COMMAND ${CMAKE_COMMAND} -DFONT=${BRAINO_HOST_DIR}/fonts/FreeSans-Braino.ttf
          -DOUTPUT=${STAMP_DIR}/BrainoFontTtf.h
          -P ${BRAINO_HOST_DIR}/cmake/EmbedFont.cmake
  DEPENDS ${BRAINO_HOST_DIR}/fonts/FreeSans-Braino.ttf
          ${BRAINO_HOST_DIR}/cmake/EmbedFont.cmake
  COMMENT "Embedding the font")
add_custom_target(embed_font DEPENDS ${STAMP_DIR}/BrainoFontTtf.h)

# The firmware's include roots and definitions on a target. `extra_include` is
# searched first, so a build can put its own stand-ins ahead of host/'s.
function(braino_firmware_target target board_name)
  add_dependencies(${target} build_stamp embed_mark embed_font)
  # host/ first, so boards/host.h and the shims win; then the firmware's own
  # include roots, as PlatformIO lays them out.
  target_include_directories(${target} PRIVATE
    ${ARGN}
    "${BRAINO_HOST_DIR}"
    "${BRAINO_HOST_DIR}/shim"
    "${STAMP_DIR}"
    "${REPO_ROOT}/include"
    "${REPO_ROOT}/src"
    "${REPO_ROOT}/src/hal"
    "${tft_espi_SOURCE_DIR}"
    "${arduinojson_SOURCE_DIR}/src"
    "${map_n_flag_SOURCE_DIR}/src")
  target_compile_definitions(${target} PRIVATE
    GUME_BOARD_HEADER="boards/host.h"
    GUME_SOUND_SETS=1
    BOARD_NAME="${board_name}"
    LOAD_GLCD=1
    LOAD_FONT2=1
    LOAD_FONT4=1)
endfunction()

# Games from a card on a target: the WebAssembly runtime (wasm3, pinned) and
# GUME_CARD_GAMES, which compiles src/wasm/ and the host's card files in.
# One definition for every build that has them -- the card images
# (host/CMakeLists.txt, BRAINO_CARD_GAMES) and Android (host/android/, always)
# -- so the runtime and its one patch cannot differ between them. Buildroot
# hands its own copy in through FETCHCONTENT_SOURCE_DIR_WASM3.
function(braino_card_games target)
  FetchContent_Declare(wasm3
    GIT_REPOSITORY https://github.com/wasm3/wasm3.git
    GIT_TAG v0.5.0
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(wasm3)
  # A loop, and a big copy, in a game must stop at the three-second limit too: the one change
  # Braino makes to wasm3, made to the source it was given -- fetched here, or
  # Buildroot's braino-wasm3 -- and made once. tools/wasm3_patch.py says why.
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  execute_process(
    COMMAND ${Python3_EXECUTABLE} "${REPO_ROOT}/tools/wasm3_patch.py" "${wasm3_SOURCE_DIR}/source"
    RESULT_VARIABLE WASM3_PATCH_RESULT)
  if(NOT WASM3_PATCH_RESULT EQUAL 0)
    message(FATAL_ERROR "tools/wasm3_patch.py could not patch ${wasm3_SOURCE_DIR}/source")
  endif()
  file(GLOB WASM3_SOURCES "${wasm3_SOURCE_DIR}/source/*.c")
  target_sources(${target} PRIVATE ${WASM3_SOURCES})
  target_include_directories(${target} PRIVATE "${wasm3_SOURCE_DIR}/source")
  # The ESP32's 1 KB code pages, so the load log counts what a board needs.
  target_compile_definitions(${target} PRIVATE GUME_CARD_GAMES=1 d_m3CodePageAlignSize=1024)
  set_source_files_properties(${WASM3_SOURCES} PROPERTIES COMPILE_OPTIONS "-O3;-w")

  # Mbed TLS, which checks whether a card game is signed (src/wasm/SignCheck.h)
  # and does nothing else here: no HTTPS, no hashing. A card image has it
  # already, for curl, and links that one (host/buildroot/package/braino).
  # The PC and Android have none, so they build the same version from its
  # release, pinned by its hash, with the curve P-256 and nothing more
  # (host/mbedtls_config.h). SignCheck.cpp alone sees its headers:
  # host/shim/mbedtls/sha256.h has a name of theirs.
  if(BRAINO_SYSTEM_MBEDTLS)
    find_path(MBEDTLS_HEADERS mbedtls/ecdsa.h REQUIRED)
    find_library(MBEDCRYPTO_LIBRARY mbedcrypto REQUIRED)
    target_link_libraries(${target} PRIVATE "${MBEDCRYPTO_LIBRARY}")
    set(MBEDTLS_SOURCES)
  else()
    if(POLICY CMP0135)
      cmake_policy(SET CMP0135 NEW)    # a file from the archive is as new as its unpacking
    endif()
    FetchContent_Declare(mbedtls
      URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.7/mbedtls-3.6.7.tar.bz2
      URL_HASH SHA256=a7e8bcbec0e6f761b4af24f25677626b35f762f68eef79c08677a363212d11f6
      SOURCE_SUBDIR none)
    FetchContent_MakeAvailable(mbedtls)
    set(MBEDTLS_HEADERS "${mbedtls_SOURCE_DIR}/include")
    set(MBEDTLS_SOURCES)
    foreach(part ecdsa ecp ecp_curves ecp_curves_new bignum bignum_core bignum_mod bignum_mod_raw
                 constant_time platform platform_util asn1parse asn1write)
      list(APPEND MBEDTLS_SOURCES "${mbedtls_SOURCE_DIR}/library/${part}.c")
    endforeach()
    target_sources(${target} PRIVATE ${MBEDTLS_SOURCES})
    set_source_files_properties(${MBEDTLS_SOURCES} PROPERTIES
      INCLUDE_DIRECTORIES "${MBEDTLS_HEADERS};${mbedtls_SOURCE_DIR}/library"
      COMPILE_DEFINITIONS "MBEDTLS_CONFIG_FILE=\"${BRAINO_HOST_DIR}/mbedtls_config.h\""
      COMPILE_OPTIONS "-O2;-w")
    set_source_files_properties("${REPO_ROOT}/src/wasm/SignCheck.cpp" PROPERTIES
      COMPILE_DEFINITIONS "MBEDTLS_CONFIG_FILE=\"${BRAINO_HOST_DIR}/mbedtls_config.h\"")
  endif()
  set_source_files_properties("${REPO_ROOT}/src/wasm/SignCheck.cpp" PROPERTIES
    INCLUDE_DIRECTORIES "${MBEDTLS_HEADERS}")
  set(BRAINO_MBEDTLS_SOURCES "${MBEDTLS_SOURCES}" PARENT_SCOPE)
endfunction()
