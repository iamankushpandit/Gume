// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search's pictures: the weather, the sky, the land and the water. */

#include "WordPictures.h"

namespace WordPictures {

constexpr uint8_t W_RAIN[] = {
    ELL, GREY, 26, 40, 16, 14, 0,  ELL, GREY, 74, 40, 16, 14, 0,  ELL, GREY, 42, 28, 18, 18, 0,  ELL, GREY, 62, 32, 15, 14, 0,  BOX, GREY | N, 26, 34, 48, 20, 6,
    NEXT,
    CAP, BLUE, 24, 64, 20, 74, 2,  CAP, BLUE, 50, 64, 46, 74, 2,  CAP, BLUE, 76, 64, 72, 74, 2,
    NEXT,
    CAP, BLUE, 38, 72, 34, 82, 2,  CAP, BLUE, 64, 72, 60, 82, 2,
    NEXT,
    ELL, SKY, 50, 92, 36, 4, 0,  ELL, BLUE | N, 32, 92, 8, 1, 0,  ELL, BLUE | N, 62, 92, 10, 1, 0,
    END};

constexpr uint8_t W_STORM[] = {
    ELL, DGREY, 24, 36, 18, 16, 0,  ELL, DGREY, 76, 36, 18, 16, 0,  ELL, DGREY, 40, 22, 20, 18, 0,  ELL, DGREY, 62, 24, 17, 16, 0,  BOX, DGREY | N, 24, 28, 52, 24, 6,
    NEXT,
    CAP, BLUE, 18, 62, 10, 80, 1,  CAP, BLUE, 32, 60, 24, 78, 1,  CAP, BLUE, 82, 62, 74, 80, 1,  CAP, BLUE, 94, 60, 86, 78, 1,
    NEXT,
    QUAD, YELLOW, 50, 42, 66, 42, 58, 60, 44, 66,  TRI, YELLOW, 50, 58, 68, 56, 42, 96,  QUAD, YELLOW | N, 50, 42, 66, 42, 60, 60, 47, 64,
    END};

constexpr uint8_t W_SNOW[] = {
    CAP, SKY, 50, 8, 50, 92, 2,
    NEXT,
    CAP, SKY | M, 14, 29, 86, 71, 2,  CAP, SKY | N, 50, 8, 50, 92, 2,
    NEXT,
    CAP, SKY | M, 50, 24, 40, 14, 2,  CAP, SKY | M, 50, 76, 40, 86, 2,
    NEXT,
    CAP, SKY | M, 28, 37, 15, 42, 2,  CAP, SKY | M, 28, 37, 26, 24, 2,  CAP, SKY | M, 28, 63, 15, 58, 2,  CAP, SKY | M, 28, 63, 26, 76, 2,
    ELL, WHITE, 50, 50, 6, 6, 0,
    END};

constexpr uint8_t W_WINTER[] = {
    ELL, WHITE, 50, 92, 46, 6, 0,
    NEXT,
    ELL, WHITE, 40, 74, 22, 20, 0,  ELL, WHITE, 40, 46, 16, 15, 0,  ELL, WHITE, 40, 24, 12, 11, 0,
    NEXT,
    BOX, BLACK, 26, 10, 28, 4, 1,  BOX, BLACK, 31, 2, 18, 9, 1,  BOX, RED, 29, 33, 22, 6, 2,  BOX, RED, 45, 36, 6, 16, 1,
    NEXT,
    ELL, BLACK | N, 35, 22, 2, 2, 0,  ELL, BLACK | N, 45, 22, 2, 2, 0,  TRI, ORANGE, 40, 24, 40, 28, 54, 27,  ELL, BLACK | N, 40, 48, 2, 2, 0,  ELL, BLACK | N, 40, 66, 2, 2, 0,  ELL, BLACK | N, 40, 76, 2, 2, 0,
    CAP, BROWN, 24, 46, 8, 34, 1,
    NEXT,
    CAP, BROWN, 82, 88, 82, 40, 2,  CAP, BROWN, 82, 62, 68, 46, 1,  CAP, BROWN, 82, 54, 94, 40, 1,  ELL, SKY | N, 64, 14, 2, 2, 0,  ELL, SKY | N, 78, 24, 2, 2, 0,  ELL, SKY | N, 92, 14, 2, 2, 0,  ELL, SKY | N, 12, 18, 2, 2, 0,
    END};

constexpr uint8_t W_SUN[] = {
    ELL, YELLOW, 50, 50, 24, 24, 0,
    NEXT,
    TRI, ORANGE, 42, 20, 58, 20, 50, 5,  TRI, ORANGE, 42, 80, 58, 80, 50, 95,  TRI, ORANGE, 20, 42, 20, 58, 5, 50,  TRI, ORANGE, 80, 42, 80, 58, 95, 50,
    NEXT,
    TRI, ORANGE, 23, 34, 34, 23, 18, 18,  TRI, ORANGE, 77, 34, 66, 23, 82, 18,  TRI, ORANGE, 23, 66, 34, 77, 18, 82,  TRI, ORANGE, 77, 66, 66, 77, 82, 82,
    NEXT,
    ELL, BLACK | N | M, 42, 46, 3, 4, 0,  ARC, BLACK | N, 50, 50, 12, 10, 80, 1,  ELL, ORANGE | N | M, 34, 55, 4, 3, 0,
    BLINK,
    ELL, YELLOW | N | M, 42, 46, 3, 4, 0,  CAP, BLACK | N | M, 41, 47, 43, 47, 1,
    END};

constexpr uint8_t W_SUMMER[] = {
    ELL, YELLOW, 22, 22, 14, 14, 0,  CAP, YELLOW | N, 22, 42, 22, 48, 1,  CAP, YELLOW | N, 42, 22, 48, 22, 1,  CAP, YELLOW | N, 36, 36, 41, 41, 1,  CAP, YELLOW | N, 9, 37, 5, 41, 1,  CAP, YELLOW | N, 37, 8, 41, 4, 1,
    NEXT,
    TRI, TAN, 42, 56, 82, 56, 62, 97,
    NEXT,
    CAP, BROWN | N, 50, 60, 68, 82, 0,  CAP, BROWN | N, 62, 58, 74, 70, 0,  CAP, BROWN | N, 74, 60, 56, 82, 0,  CAP, BROWN | N, 62, 58, 50, 70, 0,
    NEXT,
    ELL, PINK, 50, 48, 15, 13, 0,  ELL, CREAM, 74, 48, 15, 13, 0,
    NEXT,
    ELL, GREEN, 62, 32, 15, 14, 0,  ELL, RED, 62, 16, 5, 5, 0,  CAP, RED | N, 44, 44, 47, 42, 0,  CAP, BLUE | N, 72, 42, 76, 44, 0,  CAP, WHITE | N, 56, 26, 60, 24, 1,
    END};

constexpr uint8_t W_STAR[] = {
    TRI, YELLOW, 38, 38, 62, 38, 50, 5,  TRI, YELLOW, 62, 38, 70, 60, 96, 38,  TRI, YELLOW, 70, 60, 50, 74, 78, 94,  TRI, YELLOW, 50, 74, 30, 60, 22, 94,  TRI, YELLOW, 30, 60, 38, 38, 4, 38,
    NEXT,
    QUAD, YELLOW | N, 37, 36, 63, 36, 71, 61, 29, 61,  TRI, YELLOW | N, 28, 59, 72, 59, 50, 76,
    NEXT,
    ELL, BLACK | N | M, 42, 48, 3, 5, 0,  ARC, BLACK | N, 50, 52, 9, 10, 80, 1,  ELL, ORANGE | N | M, 35, 57, 4, 3, 0,
    BLINK,
    ELL, YELLOW | N | M, 42, 48, 3, 5, 0,  CAP, BLACK | N | M, 41, 49, 43, 49, 1,
    END};

constexpr uint8_t W_MOON[] = {
    ELL, YELLOW, 46, 50, 38, 38, 0,
    NEXT,
    ELL, GROUND, 64, 42, 32, 32, 0,  BOX, GROUND | N, 78, 10, 20, 66, 0,  ELL, GROUND | N, 66, 41, 33, 33, 0,
    NEXT,
    ELL, GOLD | N, 20, 48, 4, 5, 0,  ELL, GOLD | N, 30, 68, 5, 4, 0,  ELL, GOLD | N, 52, 81, 3, 2, 0,
    NEXT,
    QUAD, GOLD | N, 64, 20, 67, 30, 64, 40, 61, 30,  QUAD, GOLD | N, 54, 30, 64, 27, 74, 30, 64, 33,  QUAD, GOLD | N, 84, 48, 87, 57, 84, 66, 81, 57,  QUAD, GOLD | N, 75, 57, 84, 54, 93, 57, 84, 60,
    ELL, GOLD | N, 86, 20, 2, 2, 0,
    END};

constexpr uint8_t W_CLOUD[] = {
    ELL, WHITE, 22, 60, 18, 16, 0,  ELL, WHITE, 78, 60, 18, 16, 0,
    NEXT,
    ELL, WHITE, 38, 42, 22, 22, 0,  ELL, WHITE, 64, 46, 18, 17, 0,
    NEXT,
    BOX, WHITE, 18, 54, 64, 23, 11,  ELL, WHITE | N, 40, 50, 24, 20, 0,  ELL, WHITE | N, 64, 54, 22, 18, 0,  ELL, WHITE | N, 24, 61, 16, 14, 0,  ELL, WHITE | N, 77, 61, 16, 14, 0,
    NEXT,
    ELL, BLACK | N, 42, 54, 3, 4, 0,  ELL, BLACK | N, 58, 54, 3, 4, 0,  ARC, BLACK | N, 50, 57, 7, 10, 80, 1,  ELL, PINK | N, 34, 62, 4, 3, 0,  ELL, PINK | N, 66, 62, 4, 3, 0,
    END};

constexpr uint8_t W_SKY[] = {
    BOX, SKY, 4, 8, 92, 84, 8,
    NEXT,
    ARC, RED | N, 50, 80, 38, 90, 0, 3,  ARC, YELLOW | N, 50, 80, 32, 90, 0, 3,  ARC, GREEN | N, 50, 80, 26, 90, 0, 3,  ARC, PURPLE | N, 50, 80, 20, 90, 0, 3,
    NEXT,
    ELL, WHITE, 18, 80, 10, 8, 0,  ELL, WHITE, 30, 78, 10, 9, 0,  ELL, WHITE | N, 24, 82, 14, 6, 0,  ELL, WHITE, 70, 78, 10, 9, 0,  ELL, WHITE, 82, 80, 10, 8, 0,  ELL, WHITE | N, 76, 82, 14, 6, 0,
    NEXT,
    ELL, YELLOW, 80, 24, 9, 9, 0,  ARC, NAVY | N, 26, 28, 6, 100, 170, 1,  ARC, NAVY | N, 38, 28, 6, 100, 170, 1,  ARC, NAVY | N, 50, 20, 4, 100, 170, 1,  ARC, NAVY | N, 58, 20, 4, 100, 170, 1,
    END};

constexpr uint8_t W_WIND[] = {
    ELL, WHITE, 24, 34, 17, 15, 0,  ELL, WHITE, 16, 48, 12, 12, 0,  ELL, WHITE, 36, 46, 15, 14, 0,  ELL, WHITE | N, 26, 44, 18, 14, 0,
    NEXT,
    ELL, BLACK | N, 26, 38, 2, 3, 0,  ELL, BLACK | N, 38, 38, 2, 3, 0,  ELL, PINK, 46, 50, 5, 4, 0,  ELL, DRED | N, 48, 50, 2, 2, 0,
    NEXT,
    CAP, SKY, 58, 48, 78, 48, 1,  ARC, SKY, 78, 38, 10, 95, 45, 1,
    NEXT,
    CAP, SKY, 58, 58, 80, 58, 1,  ARC, SKY, 80, 67, 9, 135, 60, 1,  CAP, SKY, 44, 68, 58, 68, 1,  ARC, SKY, 58, 77, 9, 135, 60, 1,
    NEXT,
    ELL, ORANGE, 88, 88, 7, 4, 160,  ELL, GREEN, 60, 14, 8, 4, 20,  ELL, RED, 28, 84, 7, 4, 15,
    END};

constexpr uint8_t W_EARTH[] = {
    ELL, BLUE, 50, 50, 41, 41, 0,
    NEXT,
    ELL, GREEN | N, 34, 30, 14, 10, 165,  TRI, GREEN | N, 22, 32, 44, 32, 36, 50,  ELL, GREEN | N, 42, 64, 9, 11, 0,  TRI, GREEN | N, 34, 66, 50, 66, 42, 86,
    NEXT,
    ELL, GREEN | N, 70, 34, 13, 8, 10,  ELL, GREEN | N, 72, 54, 9, 13, 0,  TRI, GREEN | N, 64, 58, 80, 58, 72, 78,  ELL, WHITE | N, 50, 12, 14, 3, 0,  ELL, WHITE | N, 50, 88, 14, 3, 0,
    NEXT,
    CAP, WHITE | N, 18, 52, 30, 52, 2,  CAP, WHITE | N, 48, 24, 58, 22, 2,  CAP, WHITE | N, 52, 74, 62, 76, 2,
    END};

constexpr uint8_t W_PLANET[] = {
    ELL, ORANGE, 50, 50, 28, 28, 0,
    NEXT,
    ELL, GOLD | N, 48, 36, 20, 4, 170,  ELL, RED | N, 52, 66, 20, 4, 170,
    NEXT,
    ELL, PURPLE, 50, 50, 46, 12, 170,  ELL, GROUND, 50, 50, 37, 7, 170,
    NEXT,
    ELL, ORANGE | N, 50, 44, 28, 14, 170,  ELL, ORANGE | N, 49, 40, 26, 16, 0,  ELL, GOLD | N, 48, 36, 20, 4, 170,
    NEXT,
    ELL, YELLOW | N, 14, 16, 2, 2, 0,  ELL, YELLOW | N, 86, 82, 2, 2, 0,  ELL, YELLOW | N, 20, 86, 1, 1, 0,  ELL, YELLOW | N, 84, 12, 1, 1, 0,
    END};

constexpr uint8_t W_ROCK[] = {
    QUAD, GREY, 6, 86, 14, 52, 34, 34, 60, 86,  QUAD, GREY, 34, 34, 50, 42, 62, 86, 40, 86,  QUAD, GREY | N, 9, 85, 16, 53, 34, 36, 48, 85,  QUAD, GREY | N, 34, 36, 49, 43, 60, 85, 30, 85,
    NEXT,
    QUAD, DGREY, 46, 88, 56, 58, 82, 56, 94, 88,
    NEXT,
    CAP, DGREY | N, 34, 44, 30, 60, 1,  CAP, DGREY | N, 30, 60, 37, 72, 1,  CAP, WHITE | N, 14, 74, 19, 56, 1,  CAP, GREY | N, 66, 64, 72, 76, 1,  CAP, GREY | N, 72, 76, 80, 78, 1,
    NEXT,
    ELL, GREEN, 14, 90, 10, 4, 0,  ELL, GREEN, 48, 90, 8, 4, 0,  ELL, GREEN, 88, 90, 8, 4, 0,
    END};

constexpr uint8_t W_HILL[] = {
    BOX, SKY, 4, 8, 92, 84, 6,
    NEXT,
    QUAD, DGREEN | N, 58, 88, 66, 64, 82, 64, 94, 88,  ELL, DGREEN | N, 74, 65, 9, 7, 0,  BOX, GREEN | N, 5, 78, 90, 13, 4,  ELL, GREEN | N, 42, 62, 30, 26, 0,  QUAD, GREEN | N, 14, 60, 70, 60, 84, 86, 6, 86,
    NEXT,
    CAP, TAN | N, 28, 86, 46, 78, 3,  CAP, TAN | N, 46, 78, 36, 66, 2,  CAP, TAN | N, 36, 66, 46, 54, 2,  CAP, TAN | N, 46, 54, 43, 42, 1,
    NEXT,
    BOX, BROWN, 42, 28, 4, 10, 0,  ELL, DGREEN, 44, 22, 9, 9, 0,
    NEXT,
    ELL, YELLOW | N, 82, 22, 7, 7, 0,  ELL, WHITE | N, 18, 24, 9, 4, 0,  ELL, WHITE | N, 22, 20, 5, 5, 0,
    END};

constexpr uint8_t W_MUD[] = {
    ELL, BROWN, 50, 80, 44, 14, 0,  ELL, DBROWN | N, 50, 82, 32, 8, 0,
    NEXT,
    BOX, RED, 26, 28, 18, 44, 2,  ELL, RED, 40, 72, 15, 8, 0,  BOX, RED | N, 27, 44, 16, 30, 0,  BOX, RED, 56, 28, 18, 44, 2,  ELL, RED, 70, 72, 15, 8, 0,  BOX, RED | N, 57, 44, 16, 30, 0,
    NEXT,
    BOX, WHITE, 24, 24, 22, 7, 2,  BOX, WHITE, 54, 24, 22, 7, 2,
    NEXT,
    ELL, BROWN | N, 32, 64, 3, 4, 0,  ELL, BROWN | N, 46, 72, 4, 3, 0,  ELL, BROWN | N, 62, 60, 3, 3, 0,  ELL, BROWN | N, 72, 70, 4, 3, 0,
    ELL, BROWN, 10, 54, 4, 6, 160,  ELL, BROWN, 90, 50, 4, 6, 20,  ELL, BROWN, 16, 40, 3, 3, 0,  ELL, BROWN, 86, 34, 3, 3, 0,
    END};

constexpr uint8_t W_SAND[] = {
    ELL, YELLOW, 50, 86, 46, 9, 0,
    NEXT,
    BOX, GOLD, 14, 48, 40, 38, 1,  BOX, GOLD, 12, 40, 9, 10, 0,  BOX, GOLD, 29, 40, 9, 10, 0,  BOX, GOLD, 47, 40, 9, 10, 0,  BOX, GOLD | N, 14, 47, 40, 6, 0,
    NEXT,
    BOX, BROWN, 28, 68, 12, 18, 5,  CAP, INK | N, 34, 40, 34, 18, 0,  TRI, RED, 35, 17, 35, 29, 50, 23,
    NEXT,
    ARC, WHITE, 78, 52, 13, 95, 175, 1,  QUAD, BLUE, 64, 54, 92, 54, 88, 84, 68, 84,  ELL, YELLOW | N, 78, 69, 5, 5, 0,
    END};

constexpr uint8_t W_SEA[] = {
    BOX, SKY, 4, 8, 92, 84, 6,  ELL, YELLOW | N, 80, 24, 8, 8, 0,
    NEXT,
    BOX, BLUE | N, 5, 50, 90, 40, 4,
    NEXT,
    TRI, RED, 62, 40, 76, 28, 76, 54,  ELL, RED, 42, 42, 24, 15, 0,  TRI, RED | N, 60, 41, 72, 33, 72, 50,
    NEXT,
    ARC, YELLOW | N, 34, 42, 11, 150, 30, 1,  ELL, WHITE | N, 28, 38, 4, 4, 0,  ELL, BLACK | N, 27, 38, 2, 2, 0,  CAP, WHITE | N, 52, 34, 52, 50, 1,  CAP, WHITE | N, 58, 36, 58, 48, 1,
    NEXT,
    BOX, BLUE | N, 5, 56, 90, 20, 0,  ARC, WHITE | N, 14, 62, 8, 95, 175, 1,  ARC, WHITE | N, 32, 62, 8, 95, 175, 1,  ARC, WHITE | N, 50, 62, 8, 95, 175, 1,  ARC, WHITE | N, 68, 62, 8, 95, 175, 1,  ARC, WHITE | N, 86, 62, 8, 95, 175, 1,
    ARC, SKY | N, 24, 80, 8, 95, 175, 1,  ARC, SKY | N, 42, 80, 8, 95, 175, 1,  ARC, SKY | N, 60, 80, 8, 95, 175, 1,  ARC, SKY | N, 78, 80, 8, 95, 175, 1,
    END};

constexpr uint8_t W_OCEAN[] = {
    BOX, NAVY, 4, 58, 92, 34, 6,
    NEXT,
    ELL, BLUE, 44, 54, 34, 23, 0,  TRI, BLUE, 72, 52, 86, 32, 90, 58,  TRI, BLUE, 84, 38, 72, 22, 90, 28,  TRI, BLUE, 84, 38, 98, 22, 90, 34,  TRI, BLUE | N, 70, 50, 85, 36, 88, 56,
    NEXT,
    ELL, WHITE | N, 34, 66, 22, 9, 0,  ELL, BLACK | N, 24, 50, 3, 3, 0,  ARC, BLACK | N, 20, 56, 8, 5, 60, 1,
    NEXT,
    BOX, NAVY | N, 5, 70, 90, 20, 5,  CAP, SKY | N, 12, 78, 24, 78, 1,  CAP, SKY | N, 40, 82, 58, 82, 1,  CAP, SKY | N, 74, 77, 88, 77, 1,
    NEXT,
    CAP, SKY, 42, 28, 42, 18, 1,  ARC, SKY, 34, 18, 8, 95, 0, 1,  ARC, SKY, 50, 18, 8, 90, 175, 1,
    END};

constexpr uint8_t W_LAKE[] = {
    BOX, SKY, 4, 8, 92, 84, 6,  TRI, GREY | N, 8, 52, 60, 52, 34, 14,  TRI, WHITE | N, 26, 26, 42, 26, 34, 14,  TRI, GREY | N, 46, 52, 92, 52, 70, 22,  TRI, WHITE | N, 64, 31, 77, 31, 70, 22,
    NEXT,
    BOX, GREEN | N, 5, 50, 90, 40, 4,
    NEXT,
    ELL, BLUE, 50, 70, 38, 14, 0,
    NEXT,
    CAP, SKY | N, 24, 68, 38, 68, 1,  CAP, SKY | N, 56, 76, 74, 76, 1,  QUAD, BROWN, 46, 62, 70, 62, 65, 69, 51, 69,
    NEXT,
    BOX, BROWN | N, 13, 56, 4, 8, 0,  TRI, DGREEN, 6, 58, 24, 58, 15, 34,  BOX, BROWN | N, 85, 56, 4, 8, 0,  TRI, DGREEN, 78, 58, 95, 58, 87, 34,
    END};

constexpr uint8_t W_RIVER[] = {
    BOX, SKY, 4, 8, 92, 84, 6,  BOX, GREEN | N, 5, 34, 90, 56, 4,
    NEXT,
    CAP, BLUE | N, 64, 36, 44, 44, 3,  CAP, BLUE | N, 44, 44, 58, 54, 5,  CAP, BLUE | N, 58, 54, 38, 66, 8,  CAP, BLUE | N, 38, 66, 52, 78, 11,
    NEXT,
    CAP, SKY | N, 56, 41, 48, 44, 1,  CAP, SKY | N, 52, 48, 58, 53, 1,  CAP, SKY | N, 46, 60, 36, 66, 1,  CAP, SKY | N, 42, 72, 52, 80, 1,
    NEXT,
    BOX, BROWN | N, 16, 42, 4, 14, 0,  ELL, DGREEN, 18, 38, 9, 10, 0,  BOX, BROWN | N, 82, 48, 4, 14, 0,  ELL, DGREEN, 84, 44, 9, 10, 0,
    NEXT,
    ELL, YELLOW | N, 80, 20, 6, 6, 0,  ELL, RED | N, 82, 78, 3, 3, 0,  ELL, YELLOW | N, 74, 84, 3, 3, 0,  ELL, RED | N, 16, 74, 3, 3, 0,  ELL, YELLOW | N, 22, 84, 3, 3, 0,
    END};

constexpr uint8_t W_WATER[] = {
    BOX, GREY, 14, 12, 8, 22, 2,  BOX, GREY, 20, 16, 42, 14, 2,  ELL, GREY, 62, 26, 12, 10, 0,  BOX, GREY, 61, 26, 14, 10, 1,  BOX, GREY | N, 21, 17, 40, 12, 1,  ELL, GREY | N, 62, 26, 10, 8, 0,  BOX, GREY, 40, 8, 6, 8, 0,  CAP, RED, 34, 7, 52, 7, 3,
    NEXT,
    QUAD, SKY, 34, 56, 92, 56, 86, 94, 40, 94,
    NEXT,
    BOX, BLUE, 64, 37, 8, 34, 0,
    NEXT,
    QUAD, BLUE | N, 37, 70, 89, 70, 85, 93, 41, 93,  CAP, SKY | N, 48, 78, 56, 78, 1,  CAP, SKY | N, 64, 86, 76, 86, 1,
    NEXT,
    ELL, BLUE, 16, 72, 7, 7, 0,  TRI, BLUE, 10, 69, 22, 69, 16, 54,  ELL, BLUE | N, 16, 71, 7, 7, 0,  ELL, WHITE | N, 14, 72, 1, 2, 0,
    END};

constexpr uint8_t W_BEACH[] = {
    BOX, SKY, 4, 8, 92, 84, 6,  BOX, BLUE | N, 5, 40, 90, 20, 0,
    NEXT,
    BOX, YELLOW | N, 5, 58, 90, 32, 4,  CAP, WHITE | N, 7, 58, 93, 58, 1,
    NEXT,
    CAP, WHITE, 40, 78, 46, 36, 1,  ELL, RED, 47, 38, 28, 18, 5,  BOX, YELLOW | N, 14, 59, 60, 1, 0,  TRI, WHITE | N, 48, 20, 38, 55, 52, 56,
    NEXT,
    QUAD, BLUE, 52, 72, 84, 66, 90, 78, 58, 84,  CAP, WHITE | N, 60, 71, 66, 82, 1,  CAP, WHITE | N, 74, 69, 80, 79, 1,
    NEXT,
    ELL, RED, 20, 80, 8, 8, 0,  ELL, WHITE | N, 20, 80, 4, 4, 0,  ELL, YELLOW, 84, 20, 7, 7, 0,
    END};

constexpr uint8_t W_ICE[] = {
    QUAD, SKY, 32, 14, 62, 8, 72, 20, 42, 28,  QUAD, SKY, 32, 14, 42, 28, 42, 54, 32, 42,  QUAD, SKY, 42, 28, 72, 20, 72, 46, 42, 54,
    NEXT,
    QUAD, SKY, 6, 52, 34, 46, 46, 58, 16, 66,  QUAD, SKY, 6, 52, 16, 66, 16, 92, 6, 78,  QUAD, SKY, 16, 66, 46, 58, 46, 84, 16, 92,
    NEXT,
    QUAD, SKY, 52, 56, 80, 50, 92, 62, 62, 70,  QUAD, SKY, 52, 56, 62, 70, 62, 94, 52, 82,  QUAD, SKY, 62, 70, 92, 62, 92, 86, 62, 94,
    NEXT,
    CAP, WHITE | N, 48, 34, 58, 31, 1,  CAP, WHITE | N, 48, 34, 48, 42, 1,  CAP, WHITE | N, 22, 72, 32, 69, 1,  CAP, WHITE | N, 22, 72, 22, 80, 1,  CAP, WHITE | N, 68, 76, 78, 73, 1,  CAP, WHITE | N, 68, 76, 68, 84, 1,
    END};

}  // namespace WordPictures
