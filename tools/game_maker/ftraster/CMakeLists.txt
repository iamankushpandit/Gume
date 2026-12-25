# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

# gen_lang.py's rasteriser for a computer with no system FreeType: FreeType
# 2.13.2 from source with HarfBuzz, PNG, Brotli and BZip2 off -- the build
# Ubuntu's libfreetype6 is -- compiled with Emscripten. setup.py points
# FREETYPE_SOURCE at the release tarball it fetched; ftraster.c says why.
cmake_minimum_required(VERSION 3.20)
project(ftraster C)

# FreeType 2.13.2 asks for CMake 2.8; the CMake pip installs refuses below 3.5.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(FT_DISABLE_HARFBUZZ ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2 ON CACHE BOOL "" FORCE)
set(FT_DISABLE_ZLIB ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory(${FREETYPE_SOURCE} freetype EXCLUDE_FROM_ALL)

add_executable(ftraster ftraster.c)
target_link_libraries(ftraster PRIVATE freetype)
set_target_properties(ftraster PROPERTIES SUFFIX ".js")
target_link_options(ftraster PRIVATE -sNODERAWFS=1 -sENVIRONMENT=node -sEXIT_RUNTIME=1
  -sALLOW_MEMORY_GROWTH=1)
