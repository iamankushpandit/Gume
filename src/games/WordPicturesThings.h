// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search's pictures: things at home, in the street and in the garden. */

#include "WordPictures.h"

namespace WordPictures {

constexpr uint8_t W_EAR[] = {
    /* the outside of it, and the lobe run into it */
    ELL, SKIN, 57, 40, 28, 33, 0,  ELL, SKIN, 46, 74, 14, 17, 0,  ELL, SKIN | N, 55, 45, 25, 30, 0,
    ELL, SKIN | N, 47, 71, 13, 16, 0,
    NEXT,
    /* the rim folded over, and the fold inside it */
    ARC, DSKIN | N, 57, 38, 19, 105, 20, 2,  ARC, DSKIN | N, 54, 46, 18, 175, 40, 2,
    NEXT,
    /* the way in */
    ELL, DSKIN | N, 52, 50, 10, 13, 0,  ELL, DBROWN | N, 49, 52, 6, 9, 0,
    ELL, SKIN | N, 39, 55, 6, 8, 0,  ARC, DSKIN | N, 38, 55, 7, 150, 30, 0,
    NEXT,
    /* and what it is for */
    ARC, BLUE | N, 30, 52, 12, 72, 108, 2,  ARC, BLUE | N, 30, 52, 20, 72, 108, 2,
    ARC, BLUE | N, 30, 52, 28, 72, 108, 2,
    END};

constexpr uint8_t W_TREE[] = {
    ELL, GREEN, 50, 94, 40, 4, 0,
    NEXT,
    CAP, BROWN, 47, 62, 30, 48, 2,  CAP, BROWN, 53, 60, 70, 46, 2,  QUAD, BROWN, 43, 48, 57, 48, 62, 93, 38, 93,
    CAP, DBROWN | N, 50, 68, 50, 82, 1,
    NEXT,
    ELL, DGREEN, 26, 42, 18, 16, 0,  ELL, DGREEN, 74, 42, 18, 16, 0,  ELL, DGREEN, 50, 48, 18, 12, 0,
    NEXT,
    ELL, GREEN, 37, 27, 19, 17, 0,  ELL, GREEN, 64, 28, 18, 16, 0,  ELL, GREEN, 50, 17, 17, 13, 0,
    ELL, GREEN | N, 50, 30, 22, 14, 0,
    NEXT,
    ARC, LIME | N, 38, 24, 9, 95, 130, 1,  ARC, LIME | N, 64, 26, 8, 95, 130, 1,  ARC, LIME | N, 24, 42, 9, 95, 130, 1,
    ARC, LIME | N, 76, 43, 8, 95, 130, 1,  ARC, LIME | N, 50, 42, 8, 95, 130, 1,
    END};

constexpr uint8_t W_CASTLE[] = {
    BOX, GREY, 26, 48, 48, 44, 0,  BOX, GREY | M, 31, 41, 8, 9, 0,  BOX, GREY, 46, 41, 8, 9, 0,
    BOX, GREY | N, 27, 47, 46, 6, 0,
    NEXT,
    BOX, GREY | M, 10, 32, 19, 60, 0,
    NEXT,
    TRI, RED | M, 6, 32, 19, 9, 33, 32,
    NEXT,
    BOX, DBROWN, 41, 66, 18, 26, 8,  BOX, DBROWN | N, 41, 80, 18, 12, 0,  CAP, GOLD | N, 55, 82, 55, 82, 1,
    BOX, NAVY | N | M, 16, 42, 7, 11, 3,  BOX, NAVY | N | M, 16, 62, 7, 11, 3,
    CAP, DGREY | N | M, 32, 60, 38, 60, 1,  CAP, DGREY | N | M, 30, 78, 36, 78, 1,
    NEXT,
    CAP, INK | N, 50, 41, 50, 12, 1,  TRI, YELLOW, 52, 12, 70, 19, 52, 26,
    END};

constexpr uint8_t W_CAR[] = {
    BOX, RED, 5, 48, 90, 26, 10,
    NEXT,
    QUAD, RED, 34, 24, 64, 24, 78, 49, 22, 49,  BOX, RED | N, 19, 50, 62, 8, 0,
    QUAD, SKY, 37, 30, 47, 30, 47, 48, 29, 48,  QUAD, SKY, 53, 30, 61, 30, 71, 48, 53, 48,
    NEXT,
    ELL, BLACK | M, 25, 74, 12, 12, 0,  ELL, GREY | N | M, 25, 74, 6, 6, 0,
    NEXT,
    ELL, YELLOW, 91, 57, 4, 5, 0,  BOX, DRED | N, 6, 54, 5, 8, 1,  CAP, DRED | N, 54, 57, 60, 57, 1,
    CAP, DRED | N, 50, 50, 50, 68, 0,
    END};

constexpr uint8_t W_LEG[] = {
    QUAD, BLUE, 30, 6, 62, 6, 58, 36, 34, 36,
    NEXT,
    QUAD, SKIN, 36, 36, 56, 36, 54, 72, 40, 72,  ELL, SKIN | N, 46, 44, 11, 9, 0,  ARC, DSKIN | N, 46, 44, 7, 15, 75, 1,
    NEXT,
    BOX, WHITE, 38, 66, 18, 14, 2,  BOX, RED | N, 39, 69, 16, 3, 0,
    NEXT,
    ELL, RED, 58, 86, 22, 8, 0,  BOX, RED, 36, 76, 22, 17, 4,  BOX, WHITE, 34, 90, 48, 5, 2,  CAP, WHITE | N, 52, 80, 58, 78, 1,  CAP, WHITE | N, 58, 83, 63, 80, 1,
    END};

constexpr uint8_t W_ARM[] = {
    CAP, SKIN, 20, 80, 60, 84, 10,  CAP, SKIN, 60, 84, 66, 44, 9,  CAP, SKIN | N, 20, 80, 60, 84, 10,
    NEXT,
    ELL, SKIN, 40, 68, 18, 11, 175,  ELL, SKIN | N, 40, 74, 20, 10, 0,  ARC, DSKIN | N, 40, 68, 10, 110, 160, 1,
    NEXT,
    QUAD, RED, 6, 64, 24, 66, 24, 94, 6, 94,
    NEXT,
    BOX, SKIN, 50, 14, 32, 26, 9,  CAP, SKIN, 52, 34, 66, 34, 5,  CAP, DSKIN | N, 60, 16, 60, 26, 0,  CAP, DSKIN | N, 67, 16, 67, 26, 0,  CAP, DSKIN | N, 74, 16, 74, 26, 0,
    END};

constexpr uint8_t W_SOCK[] = {
    BOX, GREEN, 36, 16, 26, 52, 2,  ELL, GREEN, 42, 78, 28, 12, 172,  ELL, GREEN, 52, 68, 14, 16, 0,  BOX, GREEN | N, 37, 40, 24, 28, 0,
    ELL, GREEN | N, 42, 77, 25, 9, 172,
    NEXT,
    BOX, WHITE | N, 37, 30, 24, 6, 0,  BOX, WHITE | N, 37, 44, 24, 6, 0,
    NEXT,
    BOX, RED, 33, 8, 32, 14, 4,  CAP, DRED | N, 41, 11, 41, 19, 0,  CAP, DRED | N, 49, 11, 49, 19, 0,  CAP, DRED | N, 57, 11, 57, 19, 0,
    NEXT,
    ELL, RED | N, 60, 72, 6, 10, 10,  ELL, RED | N, 22, 82, 8, 7, 0,
    END};

constexpr uint8_t W_SHOE[] = {
    BOX, BLUE, 10, 34, 38, 38, 8,  ELL, BLUE, 66, 64, 27, 16, 5,  QUAD, BLUE | N, 40, 36, 48, 38, 76, 54, 40, 72,  BOX, BLUE | N, 12, 50, 50, 22, 4,
    NEXT,
    BOX, WHITE, 6, 72, 90, 12, 5,  ELL, WHITE | N, 82, 66, 11, 8, 10,
    NEXT,
    ELL, DGREY, 27, 34, 17, 5, 0,  CAP, ORANGE | N, 18, 62, 30, 52, 2,  CAP, ORANGE | N, 30, 52, 42, 60, 2,
    NEXT,
    CAP, WHITE | N, 50, 42, 44, 52, 1,  CAP, WHITE | N, 58, 46, 52, 56, 1,  CAP, WHITE | N, 66, 50, 60, 60, 1,  CAP, WHITE | N, 48, 40, 56, 28, 1,  CAP, WHITE | N, 48, 40, 66, 34, 1,
    END};

constexpr uint8_t W_COAT[] = {
    QUAD, RED, 30, 18, 12, 34, 10, 70, 22, 70,  QUAD, RED, 70, 18, 88, 34, 90, 70, 78, 70,
    QUAD, RED, 32, 12, 68, 12, 80, 92, 20, 92,
    NEXT,
    TRI, DRED, 34, 10, 50, 36, 28, 30,  TRI, DRED, 66, 10, 50, 36, 72, 30,  TRI, WHITE, 38, 10, 62, 10, 50, 32,
    NEXT,
    CAP, DRED | N, 50, 36, 50, 91, 1,  BOX, BLACK, 24, 54, 52, 8, 1,  BOX, YELLOW, 45, 53, 10, 10, 1,
    NEXT,
    ELL, YELLOW, 43, 44, 3, 3, 0,  ELL, YELLOW, 57, 44, 3, 3, 0,  ELL, YELLOW, 43, 74, 3, 3, 0,  ELL, YELLOW, 57, 74, 3, 3, 0,
    CAP, DRED | N | M, 28, 72, 37, 72, 1,
    END};

constexpr uint8_t W_DOOR[] = {
    BOX, BROWN, 18, 4, 64, 90, 2,  BOX, GREEN, 26, 12, 48, 82, 0,
    NEXT,
    BOX, SKY, 32, 18, 16, 18, 1,  BOX, SKY, 52, 18, 16, 18, 1,
    NEXT,
    BOX, DGREEN, 32, 44, 16, 40, 1,  BOX, DGREEN, 52, 44, 16, 40, 1,
    NEXT,
    ELL, YELLOW, 69, 56, 3, 3, 0,  BOX, YELLOW, 43, 38, 14, 4, 1,
    NEXT,
    BOX, RED, 14, 90, 72, 6, 2,
    END};

constexpr uint8_t W_JACKET[] = {
    QUAD, BLUE, 30, 26, 10, 42, 8, 78, 24, 78,  QUAD, BLUE, 70, 26, 90, 42, 92, 78, 76, 78,
    BOX, BLUE, 26, 24, 48, 56, 6,
    NEXT,
    ELL, NAVY, 50, 20, 20, 14, 0,  ELL, BLACK | N, 50, 22, 13, 9, 0,
    NEXT,
    BOX, NAVY, 24, 76, 52, 9, 3,  BOX, NAVY, 6, 74, 18, 8, 3,  BOX, NAVY, 76, 74, 18, 8, 3,  BOX, YELLOW | N, 27, 50, 46, 5, 0,
    NEXT,
    CAP, GREY | N, 50, 32, 50, 83, 1,  BOX, YELLOW, 47, 36, 6, 9, 1,  CAP, NAVY | N | M, 32, 62, 40, 70, 1,
    END};

constexpr uint8_t W_HAT[] = {
    ELL, TAN, 50, 72, 46, 15, 0,
    NEXT,
    BOX, TAN, 26, 28, 48, 44, 18,  BOX, TAN | N, 27, 50, 46, 26, 0,
    NEXT,
    BOX, RED | N, 26, 56, 48, 11, 0,  ELL, TAN | N, 50, 79, 26, 6, 0,
    NEXT,
    ELL, WHITE, 66, 50, 7, 7, 0,  ELL, WHITE, 78, 56, 7, 7, 0,  ELL, WHITE, 68, 64, 7, 7, 0,  ELL, YELLOW, 71, 57, 5, 5, 0,
    END};

constexpr uint8_t W_LOG[] = {
    BOX, BROWN, 14, 38, 62, 36, 2,  ELL, BROWN, 14, 56, 9, 18, 0,  BOX, BROWN | N, 14, 39, 62, 34, 0,
    NEXT,
    ELL, TAN, 78, 56, 13, 19, 0,
    NEXT,
    ELL, BROWN | N, 78, 56, 9, 14, 0,  ELL, TAN | N, 78, 56, 7, 12, 0,  ELL, BROWN | N, 78, 56, 4, 7, 0,  ELL, TAN | N, 78, 56, 2, 5, 0,
    NEXT,
    CAP, DBROWN | N, 18, 48, 40, 48, 1,  CAP, DBROWN | N, 48, 54, 60, 54, 1,  CAP, DBROWN | N, 14, 62, 28, 62, 1,  CAP, DBROWN | N, 38, 66, 58, 66, 1,
    NEXT,
    CAP, BROWN, 36, 38, 30, 24, 3,  ELL, GREEN, 24, 18, 9, 5, 15,  BOX, WHITE, 52, 28, 6, 12, 2,  ELL, RED, 55, 26, 11, 7, 0,  ELL, WHITE | N, 52, 24, 2, 2, 0,  ELL, WHITE | N, 60, 27, 2, 2, 0,
    END};

constexpr uint8_t W_BOX[] = {
    QUAD, TAN, 14, 42, 62, 42, 62, 90, 14, 90,  QUAD, BROWN, 62, 42, 88, 30, 88, 76, 62, 90,
    NEXT,
    QUAD, DBROWN, 14, 42, 40, 30, 88, 30, 62, 42,
    NEXT,
    QUAD, TAN, 14, 42, 62, 42, 54, 56, 6, 56,  QUAD, TAN, 40, 30, 88, 30, 94, 16, 48, 16,
    NEXT,
    BOX, CREAM | N, 34, 58, 9, 32, 0,  CAP, INK | N, 22, 72, 22, 82, 1,  TRI, INK | N, 18, 74, 26, 74, 22, 68,
    END};

constexpr uint8_t W_BOOK[] = {
    QUAD, RED, 4, 24, 50, 32, 50, 90, 4, 82,  QUAD, RED, 96, 24, 50, 32, 50, 90, 96, 82,
    NEXT,
    QUAD, WHITE, 9, 18, 50, 28, 50, 84, 9, 74,  QUAD, WHITE, 91, 18, 50, 28, 50, 84, 91, 74,
    NEXT,
    CAP, GREY | N | M, 16, 32, 42, 38, 1,  CAP, GREY | N, 16, 42, 42, 48, 1,  CAP, GREY | N, 16, 52, 42, 58, 1,  CAP, GREY | N, 16, 62, 34, 66, 1,
    NEXT,
    ELL, YELLOW | N, 70, 56, 9, 9, 0,  CAP, GREEN | N, 58, 72, 84, 66, 2,
    END};

constexpr uint8_t W_BASKET[] = {
    ARC, BROWN, 50, 46, 32, 90, 0, 3,
    NEXT,
    ELL, RED, 32, 44, 11, 11, 0,  ELL, YELLOW, 52, 42, 11, 11, 0,  ELL, GREEN, 70, 44, 11, 11, 0,
    NEXT,
    QUAD, TAN, 12, 50, 88, 50, 76, 90, 24, 90,  BOX, BROWN, 8, 46, 84, 9, 4,
    NEXT,
    CAP, BROWN | N, 17, 65, 83, 65, 1,  CAP, BROWN | N, 20, 77, 80, 77, 1,  CAP, BROWN | N, 28, 58, 34, 88, 1,  CAP, BROWN | N, 43, 58, 45, 88, 1,  CAP, BROWN | N, 57, 58, 55, 88, 1,  CAP, BROWN | N, 72, 58, 66, 88, 1,
    END};

constexpr uint8_t W_DESK[] = {
    BOX, BROWN, 8, 52, 7, 40, 0,  BOX, BROWN, 58, 52, 34, 40, 1,
    NEXT,
    BOX, TAN, 4, 44, 92, 9, 2,
    NEXT,
    BOX, TAN, 62, 57, 26, 9, 1,  BOX, TAN, 62, 69, 26, 9, 1,  BOX, TAN, 62, 81, 26, 9, 1,  ELL, YELLOW | N, 75, 61, 2, 2, 0,  ELL, YELLOW | N, 75, 73, 2, 2, 0,  ELL, YELLOW | N, 75, 85, 2, 2, 0,
    NEXT,
    BOX, RED, 12, 36, 26, 8, 1,  BOX, BLUE, 16, 28, 22, 8, 1,
    NEXT,
    CAP, DGREY, 72, 42, 82, 24, 1,  CAP, DGREY, 82, 24, 66, 14, 1,  TRI, GREEN, 66, 8, 50, 24, 70, 26,  BOX, DGREY, 62, 40, 20, 4, 1,
    END};

constexpr uint8_t W_TABLE[] = {
    QUAD, BROWN, 14, 48, 22, 48, 18, 92, 10, 92,  QUAD, BROWN, 86, 48, 78, 48, 82, 92, 90, 92,  BOX, BROWN, 28, 48, 6, 32, 0,  BOX, BROWN, 66, 48, 6, 32, 0,
    NEXT,
    ELL, TAN, 50, 46, 46, 11, 0,
    NEXT,
    ELL, WHITE | N, 50, 45, 30, 7, 0,
    NEXT,
    QUAD, BLUE, 40, 26, 60, 26, 56, 46, 44, 46,
    NEXT,
    CAP, GREEN | N, 50, 26, 50, 16, 1,  CAP, GREEN | N, 46, 26, 40, 18, 1,  CAP, GREEN | N, 54, 26, 60, 18, 1,  ELL, RED, 50, 12, 6, 6, 0,  ELL, YELLOW, 37, 16, 6, 6, 0,  ELL, PINK, 63, 16, 6, 6, 0,
    END};

constexpr uint8_t W_CHAIR[] = {
    BOX, BROWN, 26, 6, 7, 86, 2,  BOX, BROWN, 60, 6, 7, 62, 2,
    NEXT,
    BOX, TAN, 30, 10, 34, 9, 2,  BOX, TAN, 30, 24, 34, 9, 2,  BOX, TAN, 30, 38, 34, 9, 2,
    NEXT,
    BOX, BROWN, 40, 62, 7, 32, 2,  BOX, BROWN, 74, 62, 7, 32, 2,  BOX, BROWN, 42, 76, 36, 5, 1,
    NEXT,
    QUAD, RED, 26, 54, 66, 54, 84, 64, 38, 64,  BOX, RED, 38, 63, 46, 6, 1,
    END};

constexpr uint8_t W_BALL[] = {
    ELL, WHITE, 50, 50, 40, 40, 0,
    NEXT,
    TRI, RED | N, 50, 50, 34, 14, 66, 14,  ELL, RED | N, 50, 17, 16, 6, 0,  TRI, RED | N, 50, 50, 88, 50, 78, 77,  TRI, RED | N, 50, 50, 12, 50, 22, 77,
    NEXT,
    TRI, BLUE | N, 50, 50, 78, 24, 89, 45,  TRI, YELLOW | N, 50, 50, 22, 24, 11, 45,  TRI, GREEN | N, 50, 50, 38, 87, 62, 87,
    NEXT,
    ELL, WHITE, 50, 50, 7, 7, 0,  ARC, WHITE | N, 50, 50, 32, 100, 120, 2,
    END};

constexpr uint8_t W_TOY[] = {
    ARC, YELLOW, 78, 58, 8, 90, 45, 2,  CAP, YELLOW, 78, 58, 82, 58, 2,
    BOX, RED, 26, 46, 48, 32, 5,  BOX, DRED | M, 30, 78, 14, 14, 2,
    NEXT,
    CAP, GREY | M, 26, 52, 12, 62, 4,  ARC, YELLOW | M, 10, 69, 6, 0, 150, 2,
    NEXT,
    BOX, SKY, 28, 12, 44, 32, 6,  CAP, GREY, 50, 12, 50, 5, 1,  ELL, RED, 50, 5, 4, 4, 0,
    NEXT,
    ELL, WHITE | M, 39, 26, 6, 6, 0,  ELL, BLACK | N | M, 40, 26, 3, 3, 0,  BOX, WHITE, 38, 35, 24, 6, 2,  CAP, BLACK | N | M, 44, 35, 44, 40, 0,
    ELL, YELLOW | N, 40, 58, 4, 4, 0,  ELL, GREEN | N, 52, 58, 4, 4, 0,  CAP, WHITE | N, 36, 70, 62, 70, 1,
    END};

constexpr uint8_t W_BUTTON[] = {
    ELL, BLUE, 50, 50, 40, 40, 0,
    NEXT,
    ELL, SKY | N, 50, 50, 33, 33, 0,  ELL, BLUE | N, 50, 50, 29, 29, 0,
    NEXT,
    ELL, NAVY, 40, 40, 5, 5, 0,  ELL, NAVY, 60, 40, 5, 5, 0,  ELL, NAVY, 40, 60, 5, 5, 0,  ELL, NAVY, 60, 60, 5, 5, 0,
    NEXT,
    CAP, RED | N, 40, 40, 60, 60, 2,  CAP, RED | N, 60, 40, 40, 60, 2,  CAP, RED, 60, 60, 80, 90, 1,
    END};

constexpr uint8_t W_NEST[] = {
    CAP, DBROWN, 4, 88, 96, 82, 4,  ELL, GREEN, 88, 70, 10, 5, 165,
    NEXT,
    ELL, SKY, 34, 46, 11, 15, 170,  ELL, SKY, 66, 46, 11, 15, 10,  ELL, SKY, 50, 42, 11, 15, 0,
    NEXT,
    ELL, BROWN, 50, 66, 38, 19, 0,
    NEXT,
    CAP, TAN | N, 16, 58, 44, 66, 1,  CAP, TAN | N, 34, 56, 64, 60, 1,  CAP, TAN | N, 56, 68, 84, 58, 1,  CAP, TAN | N, 24, 72, 50, 76, 1,  CAP, TAN | N, 52, 80, 76, 70, 1,
    CAP, DBROWN | N, 20, 66, 40, 60, 1,  CAP, DBROWN | N, 44, 72, 70, 66, 1,  CAP, DBROWN | N, 66, 54, 82, 64, 1,
    NEXT,
    ELL, BLUE | N, 34, 40, 1, 1, 0,  ELL, BLUE | N, 52, 34, 1, 1, 0,  ELL, BLUE | N, 47, 40, 1, 1, 0,  ELL, BLUE | N, 67, 40, 1, 1, 0,
    END};

constexpr uint8_t W_PEN[] = {
    QUAD, NAVY, 74, 6, 92, 22, 46, 68, 30, 52,
    NEXT,
    QUAD, GOLD, 34, 48, 50, 64, 44, 70, 28, 54,  CAP, GOLD, 88, 30, 70, 52, 2,
    NEXT,
    TRI, GREY, 28, 54, 44, 70, 16, 82,  CAP, BLACK | N, 34, 64, 20, 78, 0,  ELL, BLACK | N, 34, 64, 2, 2, 0,
    NEXT,
    CAP, BLUE | N, 16, 84, 28, 92, 1,  CAP, BLUE | N, 28, 92, 40, 84, 1,  CAP, BLUE | N, 40, 84, 52, 92, 1,  CAP, BLUE | N, 52, 92, 64, 84, 1,  CAP, BLUE | N, 64, 84, 80, 90, 1,
    END};

constexpr uint8_t W_INK[] = {
    BOX, SKY, 16, 42, 52, 48, 10,
    NEXT,
    BOX, NAVY | N, 18, 60, 48, 28, 8,  BOX, NAVY | N, 18, 60, 48, 10, 0,  BOX, DGREY, 28, 28, 28, 14, 2,
    NEXT,
    BOX, WHITE, 26, 58, 32, 20, 2,  ELL, NAVY | N, 42, 71, 5, 5, 0,  TRI, NAVY | N, 38, 69, 46, 69, 42, 60,
    NEXT,
    ELL, WHITE, 74, 26, 9, 26, 20,  CAP, GREY | N, 84, 6, 52, 52, 0,  CAP, NAVY, 58, 46, 52, 54, 1,
    NEXT,
    ELL, NAVY, 82, 86, 11, 6, 0,  ELL, NAVY, 94, 74, 3, 3, 0,
    END};

constexpr uint8_t W_PENCIL[] = {
    QUAD, YELLOW, 68, 14, 86, 32, 40, 78, 22, 60,
    NEXT,
    QUAD, ORANGE | N, 74, 20, 80, 26, 34, 72, 28, 66,  TRI, CREAM, 22, 60, 40, 78, 10, 90,
    NEXT,
    TRI, BLACK, 15, 78, 22, 85, 10, 90,
    NEXT,
    QUAD, GREY, 64, 18, 72, 10, 90, 28, 82, 36,  QUAD, PINK, 72, 10, 80, 4, 96, 20, 90, 28,
    NEXT,
    CAP, DGREY | N, 14, 94, 40, 94, 1,  CAP, DGREY | N, 40, 94, 54, 86, 1,  CAP, DGREY | N, 54, 86, 70, 94, 1,
    END};

constexpr uint8_t W_BRUSH[] = {
    CAP, BLUE, 90, 10, 52, 48, 4,
    NEXT,
    QUAD, GREY, 46, 42, 58, 54, 46, 66, 34, 54,
    NEXT,
    ELL, TAN, 32, 68, 11, 15, 22,  TRI, TAN, 22, 62, 40, 78, 14, 88,  ELL, TAN | N, 32, 68, 9, 12, 22,
    NEXT,
    TRI, RED, 21, 68, 34, 81, 12, 92,
    NEXT,
    ARC, RED, 58, 74, 16, 25, 80, 3,  CAP, RED, 74, 76, 90, 70, 3,
    END};

constexpr uint8_t W_PAINT[] = {
    ELL, TAN, 48, 54, 42, 34, 0,  ELL, GROUND, 62, 70, 9, 7, 0,
    NEXT,
    ELL, RED, 22, 54, 8, 8, 0,
    NEXT,
    ELL, YELLOW, 32, 36, 8, 8, 0,
    NEXT,
    ELL, GREEN, 52, 30, 8, 8, 0,
    NEXT,
    ELL, BLUE, 72, 40, 8, 8, 0,  ELL, PURPLE, 34, 72, 8, 8, 0,
    NEXT,
    CAP, BROWN, 94, 12, 66, 52, 2,  CAP, GREY, 70, 46, 64, 55, 3,  ELL, BLUE, 60, 60, 4, 7, 20,
    END};

constexpr uint8_t W_RUG[] = {
    CAP, CREAM | N, 6, 30, 6, 74, 2,  QUAD, RED, 12, 26, 88, 26, 88, 78, 12, 78,
    NEXT,
    CAP, CREAM, 6, 30, 12, 30, 1,  CAP, CREAM, 6, 41, 12, 41, 1,  CAP, CREAM, 6, 52, 12, 52, 1,  CAP, CREAM, 6, 63, 12, 63, 1,  CAP, CREAM, 6, 74, 12, 74, 1,
    CAP, CREAM, 94, 30, 88, 30, 1,  CAP, CREAM, 94, 41, 88, 41, 1,  CAP, CREAM, 94, 52, 88, 52, 1,  CAP, CREAM, 94, 63, 88, 63, 1,  CAP, CREAM, 94, 74, 88, 74, 1,
    NEXT,
    BOX, YELLOW | N, 18, 32, 64, 40, 0,  BOX, NAVY | N, 21, 35, 58, 34, 0,
    NEXT,
    QUAD, YELLOW | N, 50, 38, 64, 52, 50, 66, 36, 52,  QUAD, RED | N, 50, 45, 57, 52, 50, 59, 43, 52,  QUAD, SKY | N | M, 28, 46, 34, 52, 28, 58, 22, 52,
    END};

constexpr uint8_t W_MAP[] = {
    QUAD, CREAM, 6, 20, 34, 12, 34, 80, 6, 88,  QUAD, TAN, 34, 12, 66, 20, 66, 88, 34, 80,  QUAD, CREAM, 66, 20, 94, 12, 94, 80, 66, 88,
    NEXT,
    ELL, GREEN | N, 21, 34, 9, 7, 0,  CAP, BLUE | N, 40, 16, 48, 40, 2,  CAP, BLUE | N, 48, 40, 42, 60, 2,  CAP, BLUE | N, 42, 60, 50, 81, 2,
    NEXT,
    CAP, DGREY | N, 14, 74, 18, 70, 1,  CAP, DGREY | N, 24, 64, 28, 62, 1,  CAP, DGREY | N, 35, 58, 40, 56, 1,  CAP, DGREY | N, 52, 52, 57, 50, 1,  CAP, DGREY | N, 64, 48, 68, 46, 1,
    NEXT,
    CAP, RED | N, 74, 68, 86, 58, 2,  CAP, RED | N, 75, 57, 85, 69, 2,
    NEXT,
    TRI, RED, 70, 32, 86, 32, 78, 48,  ELL, RED, 78, 28, 9, 9, 0,  TRI, RED | N, 72, 33, 84, 33, 78, 46,  ELL, WHITE | N, 78, 28, 4, 4, 0,
    END};

constexpr uint8_t W_GEM[] = {
    QUAD, SKY, 26, 24, 74, 24, 94, 46, 6, 46,
    NEXT,
    TRI, BLUE, 6, 46, 94, 46, 50, 92,
    NEXT,
    TRI, WHITE | N, 26, 26, 38, 45, 10, 45,  TRI, WHITE | N, 50, 26, 62, 45, 38, 45,  TRI, SKY | N, 38, 47, 62, 47, 50, 90,
    NEXT,
    CAP, YELLOW | N, 84, 8, 84, 20, 1,  CAP, YELLOW | N, 78, 14, 90, 14, 1,  CAP, YELLOW | N, 14, 66, 14, 76, 1,  CAP, YELLOW | N, 9, 71, 19, 71, 1,
    END};

constexpr uint8_t W_KEY[] = {
    ELL, GOLD, 26, 50, 20, 20, 0,
    NEXT,
    BOX, GOLD, 44, 45, 50, 10, 2,  ELL, GOLD | N, 28, 50, 18, 18, 0,
    NEXT,
    ELL, GROUND, 22, 50, 8, 8, 0,
    NEXT,
    BOX, GOLD, 72, 54, 7, 14, 1,  BOX, GOLD, 85, 54, 7, 18, 1,  BOX, GOLD | N, 70, 47, 23, 7, 0,
    NEXT,
    ARC, YELLOW | N, 26, 50, 15, 100, 125, 1,  CAP, YELLOW | N, 48, 48, 88, 48, 0,
    END};

constexpr uint8_t W_GOLD[] = {
    QUAD, YELLOW, 14, 66, 38, 66, 46, 90, 6, 90,
    NEXT,
    QUAD, YELLOW, 62, 66, 86, 66, 94, 90, 54, 90,
    NEXT,
    QUAD, YELLOW, 38, 36, 62, 36, 70, 60, 30, 60,
    NEXT,
    QUAD, GOLD | N, 36, 54, 64, 54, 68, 59, 32, 59,  QUAD, GOLD | N, 12, 84, 40, 84, 44, 89, 8, 89,  QUAD, GOLD | N, 60, 84, 88, 84, 92, 89, 56, 89,
    NEXT,
    CAP, YELLOW | N, 50, 6, 50, 26, 1,  CAP, YELLOW | N, 22, 20, 30, 34, 1,  CAP, YELLOW | N, 78, 20, 70, 34, 1,  CAP, WHITE | N, 40, 42, 54, 42, 1,
    END};

constexpr uint8_t W_ZIP[] = {
    QUAD, BLUE, 8, 8, 46, 8, 46, 94, 8, 94,  QUAD, BLUE, 92, 8, 54, 8, 54, 94, 92, 94,
    NEXT,
    TRI, GROUND | N, 26, 6, 74, 6, 50, 52,
    NEXT,
    CAP, GREY | M, 27, 10, 48, 50, 1,  BOX, GREY | N | M, 45, 58, 5, 4, 0,  BOX, GREY | N | M, 45, 67, 5, 4, 0,  BOX, GREY | N | M, 45, 76, 5, 4, 0,  BOX, GREY | N | M, 45, 85, 5, 4, 0,
    NEXT,
    BOX, YELLOW, 43, 42, 14, 14, 3,  BOX, YELLOW, 46, 54, 8, 22, 3,  ELL, BLUE | N, 50, 69, 2, 4, 0,
    END};

constexpr uint8_t W_RING[] = {
    ELL, GOLD, 50, 62, 30, 30, 0,  ELL, GROUND, 50, 62, 21, 21, 0,
    NEXT,
    QUAD, GOLD, 38, 28, 62, 28, 56, 38, 44, 38,
    NEXT,
    QUAD, SKY, 38, 8, 62, 8, 70, 18, 30, 18,  TRI, BLUE, 30, 18, 70, 18, 50, 36,
    NEXT,
    TRI, WHITE | N, 44, 10, 56, 10, 50, 17,  CAP, YELLOW | N, 84, 8, 84, 18, 1,  CAP, YELLOW | N, 79, 14, 89, 14, 1,  CAP, YELLOW | N, 16, 8, 16, 18, 1,  CAP, YELLOW | N, 11, 14, 21, 14, 1,
    END};

constexpr uint8_t W_BUS[] = {
    BOX, YELLOW, 4, 22, 92, 56, 8,
    NEXT,
    BOX, SKY, 10, 30, 14, 18, 2,  BOX, SKY, 28, 30, 14, 18, 2,  BOX, SKY, 46, 30, 14, 18, 2,  BOX, SKY, 66, 30, 14, 42, 2,  BOX, SKY, 84, 30, 11, 22, 2,
    NEXT,
    BOX, BLACK | N, 6, 55, 56, 3, 0,  BOX, BLACK | N, 6, 62, 56, 3, 0,  CAP, INK | N, 73, 30, 73, 72, 0,  ELL, RED, 93, 66, 3, 4, 0,
    NEXT,
    ELL, BLACK, 24, 80, 11, 11, 0,  ELL, GREY | N, 24, 80, 5, 5, 0,  ELL, BLACK, 74, 80, 11, 11, 0,  ELL, GREY | N, 74, 80, 5, 5, 0,
    END};

constexpr uint8_t W_VAN[] = {
    BOX, WHITE, 4, 26, 66, 48, 4,  QUAD, WHITE, 60, 26, 78, 26, 95, 52, 60, 52,  BOX, WHITE, 60, 50, 36, 24, 4,  BOX, WHITE | N, 50, 28, 26, 44, 0,
    NEXT,
    QUAD, SKY, 68, 32, 76, 32, 88, 51, 68, 51,
    NEXT,
    ELL, PINK, 34, 40, 10, 10, 0,  TRI, TAN, 24, 44, 44, 44, 34, 66,
    NEXT,
    CAP, GREY | N, 62, 32, 62, 72, 0,  CAP, DGREY | N, 68, 58, 73, 58, 1,  ELL, YELLOW, 94, 60, 3, 4, 0,
    NEXT,
    ELL, BLACK, 24, 76, 11, 11, 0,  ELL, GREY | N, 24, 76, 5, 5, 0,  ELL, BLACK, 78, 76, 11, 11, 0,  ELL, GREY | N, 78, 76, 5, 5, 0,
    END};

constexpr uint8_t W_CAB[] = {
    BOX, YELLOW, 4, 50, 92, 24, 8,  QUAD, YELLOW, 32, 28, 66, 28, 80, 52, 20, 52,  BOX, YELLOW | N, 18, 52, 64, 8, 0,
    NEXT,
    QUAD, SKY, 36, 33, 47, 33, 47, 50, 28, 50,  QUAD, SKY, 53, 33, 63, 33, 73, 50, 53, 50,
    NEXT,
    BOX, BLACK, 36, 12, 28, 14, 3,  BOX, YELLOW | N, 40, 16, 20, 6, 1,
    NEXT,
    BOX, WHITE | N, 6, 59, 88, 8, 0,  BOX, BLACK | N, 8, 59, 6, 4, 0,  BOX, BLACK | N, 20, 59, 6, 4, 0,  BOX, BLACK | N, 32, 59, 6, 4, 0,  BOX, BLACK | N, 44, 59, 6, 4, 0,
    BOX, BLACK | N, 56, 59, 6, 4, 0,  BOX, BLACK | N, 68, 59, 6, 4, 0,  BOX, BLACK | N, 80, 59, 6, 4, 0,
    BOX, BLACK | N, 14, 63, 6, 4, 0,  BOX, BLACK | N, 26, 63, 6, 4, 0,  BOX, BLACK | N, 38, 63, 6, 4, 0,  BOX, BLACK | N, 50, 63, 6, 4, 0,  BOX, BLACK | N, 62, 63, 6, 4, 0,  BOX, BLACK | N, 74, 63, 6, 4, 0,
    NEXT,
    ELL, BLACK | M, 25, 76, 11, 11, 0,  ELL, GREY | N | M, 25, 76, 5, 5, 0,
    END};

constexpr uint8_t W_TRAIN[] = {
    CAP, DGREY, 4, 92, 96, 92, 1,  BOX, RED, 8, 26, 34, 50, 2,  BOX, SKY, 15, 36, 20, 16, 1,  BOX, NAVY, 4, 20, 42, 8, 2,
    NEXT,
    BOX, GREEN, 40, 44, 46, 32, 10,  BOX, GREEN | N, 40, 45, 20, 30, 0,  BOX, YELLOW | N, 56, 45, 4, 30, 0,
    NEXT,
    QUAD, NAVY, 68, 22, 86, 22, 81, 46, 73, 46,  ELL, GOLD, 56, 42, 6, 6, 0,  TRI, GREY, 86, 74, 97, 88, 80, 88,
    NEXT,
    ELL, DGREY, 24, 78, 12, 12, 0,  ELL, YELLOW | N, 24, 78, 5, 5, 0,  ELL, DGREY, 53, 82, 8, 8, 0,  ELL, YELLOW | N, 53, 82, 3, 3, 0,  ELL, DGREY, 72, 82, 8, 8, 0,  ELL, YELLOW | N, 72, 82, 3, 3, 0,
    CAP, GREY, 24, 80, 53, 82, 1,
    NEXT,
    ELL, GREY, 70, 12, 7, 6, 0,  ELL, GREY, 56, 8, 5, 5, 0,
    END};

constexpr uint8_t W_TRUCK[] = {
    BOX, GREY, 4, 24, 58, 50, 2,
    NEXT,
    QUAD, RED, 64, 34, 82, 34, 94, 54, 64, 54,  BOX, RED, 64, 52, 32, 22, 2,  BOX, RED | N, 65, 48, 26, 12, 0,
    NEXT,
    QUAD, SKY, 70, 39, 80, 39, 88, 53, 70, 53,  BOX, DGREY, 58, 68, 38, 7, 1,
    NEXT,
    CAP, DGREY | N, 14, 32, 14, 66, 1,  CAP, DGREY | N, 27, 32, 27, 66, 1,  CAP, DGREY | N, 40, 32, 40, 66, 1,  CAP, DGREY | N, 52, 32, 52, 66, 1,  ELL, YELLOW, 94, 62, 3, 4, 0,
    NEXT,
    ELL, BLACK, 18, 78, 10, 10, 0,  ELL, GREY | N, 18, 78, 4, 4, 0,  ELL, BLACK, 42, 78, 10, 10, 0,  ELL, GREY | N, 42, 78, 4, 4, 0,  ELL, BLACK, 80, 78, 10, 10, 0,  ELL, GREY | N, 80, 78, 4, 4, 0,
    END};

constexpr uint8_t W_ROAD[] = {
    BOX, SKY, 4, 8, 92, 84, 6,  BOX, GREEN | N, 5, 42, 90, 48, 4,
    NEXT,
    QUAD, DGREY | N, 46, 42, 54, 42, 88, 90, 12, 90,
    NEXT,
    QUAD, WHITE | N, 49, 45, 51, 45, 51, 50, 49, 50,  QUAD, WHITE | N, 49, 55, 51, 55, 52, 63, 48, 63,  QUAD, WHITE | N, 48, 69, 52, 69, 53, 82, 47, 82,
    NEXT,
    BOX, BROWN | N, 80, 48, 4, 14, 0,  ELL, DGREEN | N, 82, 42, 8, 10, 0,  BOX, BROWN | N, 24, 42, 3, 10, 0,  ELL, DGREEN | N, 25, 37, 6, 8, 0,
    NEXT,
    ELL, YELLOW | N, 74, 22, 8, 8, 0,  BOX, GREY | N, 11, 58, 3, 24, 0,  QUAD, YELLOW, 12, 46, 23, 57, 12, 68, 4, 58,
    END};

constexpr uint8_t W_BOAT[] = {
    ELL, BLUE, 50, 86, 45, 8, 0,
    NEXT,
    QUAD, BROWN, 10, 66, 90, 66, 76, 86, 24, 86,  BOX, RED | N, 14, 68, 72, 4, 0,
    NEXT,
    CAP, DBROWN, 48, 66, 48, 8, 1,
    NEXT,
    TRI, WHITE, 52, 12, 52, 60, 88, 60,  TRI, ORANGE, 44, 20, 44, 60, 16, 60,
    NEXT,
    TRI, RED, 48, 4, 48, 12, 36, 8,  CAP, SKY | N, 12, 86, 24, 86, 1,  CAP, SKY | N, 38, 90, 56, 90, 1,  CAP, SKY | N, 72, 87, 86, 87, 1,
    END};

constexpr uint8_t W_SHIP[] = {
    BOX, WHITE, 26, 42, 50, 22, 2,  BOX, WHITE, 32, 28, 36, 15, 2,
    NEXT,
    BOX, RED, 38, 8, 10, 20, 0,  BOX, RED, 53, 8, 10, 20, 0,  BOX, BLACK | N, 38, 8, 10, 5, 0,  BOX, BLACK | N, 53, 8, 10, 5, 0,
    NEXT,
    QUAD, NAVY, 4, 60, 96, 60, 84, 88, 18, 88,
    NEXT,
    ELL, SKY, 24, 70, 4, 4, 0,  ELL, SKY, 41, 70, 4, 4, 0,  ELL, SKY, 58, 70, 4, 4, 0,  ELL, SKY, 75, 70, 4, 4, 0,
    BOX, SKY | N, 32, 48, 6, 8, 0,  BOX, SKY | N, 44, 48, 6, 8, 0,  BOX, SKY | N, 56, 48, 6, 8, 0,  BOX, SKY | N, 38, 33, 24, 5, 0,
    NEXT,
    ELL, BLUE, 18, 88, 16, 6, 0,  ELL, BLUE, 50, 88, 18, 6, 0,  ELL, BLUE, 82, 88, 14, 6, 0,  BOX, BLUE | N, 8, 88, 84, 5, 0,
    END};

constexpr uint8_t W_KITE[] = {
    QUAD, RED, 58, 4, 86, 32, 58, 72, 30, 32,
    NEXT,
    TRI, YELLOW | N, 58, 6, 84, 32, 58, 32,  TRI, BLUE | N, 58, 32, 32, 32, 58, 70,
    NEXT,
    CAP, INK | N, 58, 5, 58, 71, 0,  CAP, INK | N, 31, 32, 85, 32, 0,
    NEXT,
    CAP, INK | N, 58, 72, 48, 80, 0,  CAP, INK | N, 48, 80, 36, 76, 0,  CAP, INK | N, 36, 76, 24, 84, 0,  CAP, INK | N, 24, 84, 10, 92, 0,
    NEXT,
    TRI, GREEN, 48, 80, 42, 72, 40, 84,  TRI, GREEN, 48, 80, 56, 86, 46, 90,  TRI, ORANGE, 24, 84, 16, 76, 14, 88,  TRI, ORANGE, 24, 84, 32, 90, 22, 94,
    END};

constexpr uint8_t W_ROCKET[] = {
    TRI, RED | M, 36, 50, 16, 76, 36, 74,
    ELL, WHITE, 50, 42, 17, 37, 0,
    NEXT,
    QUAD, RED | N, 39, 17, 61, 17, 57, 9, 43, 9,  TRI, RED | N, 40, 16, 60, 16, 50, 4,  CAP, RED | N, 41, 18, 59, 18, 1,
    NEXT,
    ELL, SKY, 50, 38, 8, 8, 0,  BOX, DGREY, 40, 74, 20, 6, 1,  BOX, RED, 47, 58, 6, 20, 2,
    NEXT,
    TRI, ORANGE, 40, 82, 60, 82, 50, 97,  TRI, YELLOW | N, 45, 82, 55, 82, 50, 91,
    NEXT,
    ELL, YELLOW | N, 14, 22, 2, 2, 0,  ELL, YELLOW | N, 86, 14, 2, 2, 0,  ELL, YELLOW | N, 84, 48, 2, 2, 0,  ELL, YELLOW | N, 8, 50, 1, 1, 0,
    END};

constexpr uint8_t W_BELL[] = {
    ELL, GOLD, 50, 86, 8, 8, 0,  ELL, YELLOW, 50, 40, 25, 27, 0,  QUAD, YELLOW, 25, 40, 75, 40, 84, 76, 16, 76,  BOX, YELLOW | N, 27, 34, 46, 14, 0,
    NEXT,
    BOX, GOLD, 10, 74, 80, 9, 4,
    NEXT,
    BOX, RED, 46, 5, 8, 10, 2,  ELL, RED, 34, 10, 11, 7, 10,  ELL, RED, 66, 10, 11, 7, 170,  ELL, RED, 50, 12, 5, 5, 0,
    NEXT,
    CAP, WHITE | N, 36, 32, 32, 60, 2,  ARC, INK | N, 80, 34, 8, 155, 25, 1,  ARC, INK | N | M, 82, 34, 14, 160, 20, 1,
    END};

constexpr uint8_t W_DRUM[] = {
    BOX, RED, 14, 44, 72, 42, 2,  ELL, RED, 50, 84, 36, 11, 0,  BOX, RED | N, 15, 46, 70, 38, 0,
    NEXT,
    ELL, CREAM, 50, 44, 36, 14, 0,
    NEXT,
    CAP, YELLOW | N, 16, 58, 30, 90, 1,  CAP, YELLOW | N, 30, 90, 42, 60, 1,  CAP, YELLOW | N, 42, 60, 50, 93, 1,  CAP, YELLOW | N, 50, 93, 58, 60, 1,  CAP, YELLOW | N, 58, 60, 70, 90, 1,  CAP, YELLOW | N, 70, 90, 84, 58, 1,
    NEXT,
    CAP, BROWN, 8, 10, 40, 36, 2,  ELL, TAN, 42, 38, 5, 4, 20,  CAP, BROWN, 92, 10, 60, 36, 2,  ELL, TAN, 58, 38, 5, 4, 160,
    END};

constexpr uint8_t W_LAMP[] = {
    ELL, BROWN, 50, 88, 22, 6, 0,  ELL, BLUE, 50, 72, 15, 16, 0,  CAP, GOLD, 50, 56, 50, 40, 2,
    NEXT,
    QUAD, YELLOW, 34, 10, 66, 10, 84, 46, 16, 46,
    NEXT,
    BOX, ORANGE | N, 17, 42, 66, 4, 0,  QUAD, ORANGE | N, 34, 10, 66, 10, 67, 13, 33, 13,  ELL, SKY | N, 44, 68, 3, 6, 8,
    NEXT,
    CAP, YELLOW | N, 12, 54, 6, 62, 1,  CAP, YELLOW | N, 88, 54, 94, 62, 1,  CAP, YELLOW | N, 26, 56, 22, 66, 1,  CAP, YELLOW | N, 74, 56, 78, 66, 1,
    END};

constexpr uint8_t W_PIANO[] = {
    BOX, DBROWN, 8, 12, 84, 46, 3,  BOX, DBROWN, 12, 60, 10, 34, 1,  BOX, DBROWN, 78, 60, 10, 34, 1,
    NEXT,
    BOX, WHITE, 6, 58, 88, 16, 1,
    NEXT,
    CAP, BLACK | N, 17, 58, 17, 73, 0,  CAP, BLACK | N, 28, 58, 28, 73, 0,  CAP, BLACK | N, 39, 58, 39, 73, 0,  CAP, BLACK | N, 50, 58, 50, 73, 0,  CAP, BLACK | N, 61, 58, 61, 73, 0,
    CAP, BLACK | N, 72, 58, 72, 73, 0,  CAP, BLACK | N, 83, 58, 83, 73, 0,
    NEXT,
    BOX, BLACK | N, 14, 58, 6, 9, 0,  BOX, BLACK | N, 25, 58, 6, 9, 0,  BOX, BLACK | N, 47, 58, 6, 9, 0,  BOX, BLACK | N, 58, 58, 6, 9, 0,  BOX, BLACK | N, 69, 58, 6, 9, 0,
    NEXT,
    BOX, WHITE, 34, 22, 32, 26, 1,  CAP, BLACK | N, 46, 28, 46, 40, 0,  CAP, BLACK | N, 56, 26, 56, 38, 0,  CAP, BLACK | N, 46, 28, 56, 26, 1,  ELL, BLACK | N, 44, 41, 3, 2, 170,  ELL, BLACK | N, 54, 39, 3, 2, 170,
    END};

constexpr uint8_t W_CLOCK[] = {
    CAP, BROWN | M, 28, 80, 22, 92, 3,  ELL, GOLD | M, 26, 14, 13, 9, 160,  CAP, GOLD, 50, 14, 50, 8, 3,
    NEXT,
    ELL, RED, 50, 50, 38, 38, 0,  ELL, WHITE | N, 50, 50, 31, 31, 0,
    NEXT,
    CAP, BLACK | N, 50, 23, 50, 28, 1,  CAP, BLACK | N, 50, 72, 50, 77, 1,  CAP, BLACK | N, 23, 50, 28, 50, 1,  CAP, BLACK | N, 72, 50, 77, 50, 1,
    ELL, GREY | N | M, 36, 27, 1, 1, 0,  ELL, GREY | N | M, 27, 36, 1, 1, 0,  ELL, GREY | N | M, 36, 73, 1, 1, 0,  ELL, GREY | N | M, 27, 64, 1, 1, 0,
    NEXT,
    CAP, BLACK | N, 50, 50, 50, 31, 1,  CAP, BLUE | N, 50, 50, 63, 58, 2,  ELL, RED | N, 50, 50, 3, 3, 0,
    END};

constexpr uint8_t W_BED[] = {
    BOX, BROWN, 4, 26, 9, 62, 3,  BOX, BROWN, 87, 48, 9, 40, 3,  BOX, TAN, 12, 66, 76, 12, 1,
    NEXT,
    BOX, WHITE, 14, 54, 72, 14, 4,
    NEXT,
    ELL, SKY, 26, 48, 14, 8, 175,
    NEXT,
    BOX, RED, 40, 44, 48, 30, 5,  BOX, WHITE, 40, 44, 12, 30, 2,
    NEXT,
    ELL, YELLOW | N, 62, 54, 3, 3, 0,  ELL, YELLOW | N, 76, 54, 3, 3, 0,  ELL, YELLOW | N, 69, 65, 3, 3, 0,  CAP, INK | N, 22, 14, 30, 14, 1,  CAP, INK | N, 30, 14, 22, 24, 1,  CAP, INK | N, 22, 24, 30, 24, 1,
    CAP, INK | N, 38, 4, 44, 4, 1,  CAP, INK | N, 44, 4, 38, 11, 1,  CAP, INK | N, 38, 11, 44, 11, 1,
    END};

constexpr uint8_t W_DEN[] = {
    ELL, GREY, 30, 60, 26, 32, 0,  ELL, GREY, 68, 58, 28, 36, 0,  ELL, GREY, 48, 46, 30, 32, 0,  BOX, GREY | N, 10, 60, 80, 26, 0,
    NEXT,
    ELL, BLACK, 50, 68, 24, 26, 0,  BOX, GREEN, 4, 88, 92, 7, 3,
    NEXT,
    ELL, GREEN | N, 44, 18, 16, 5, 170,  ELL, GREEN | N, 74, 28, 10, 4, 15,  CAP, DGREY | N, 20, 48, 26, 42, 1,  CAP, DGREY | N, 80, 50, 84, 56, 1,
    NEXT,
    TRI, ORANGE | N, 34, 70, 34, 56, 46, 66,  TRI, ORANGE | N, 66, 70, 66, 56, 54, 66,  QUAD, ORANGE | N, 32, 70, 50, 62, 68, 70, 50, 88,  TRI, WHITE | N, 40, 77, 60, 77, 50, 87,  ELL, BLACK | N, 50, 86, 3, 2, 0,
    ELL, YELLOW | N | M, 43, 72, 3, 3, 0,  ELL, BLACK | N | M, 43, 72, 1, 2, 0,
    END};

constexpr uint8_t W_WEB[] = {
    CAP, INK | N, 50, 6, 50, 94, 1,  CAP, INK | N, 6, 50, 94, 50, 1,  CAP, INK | N, 18, 18, 82, 82, 1,  CAP, INK | N, 82, 18, 18, 82, 1,
    NEXT,
    CAP, INK | N | M, 50, 36, 40, 40, 1,  CAP, INK | N | M, 40, 40, 36, 50, 1,  CAP, INK | N | M, 36, 50, 40, 60, 1,  CAP, INK | N | M, 40, 60, 50, 64, 1,
    NEXT,
    CAP, INK | N | M, 50, 24, 31, 31, 1,  CAP, INK | N | M, 31, 31, 24, 50, 1,  CAP, INK | N | M, 24, 50, 31, 69, 1,  CAP, INK | N | M, 31, 69, 50, 76, 1,
    NEXT,
    CAP, INK | N | M, 50, 11, 22, 22, 1,  CAP, INK | N | M, 22, 22, 11, 50, 1,  CAP, INK | N | M, 11, 50, 22, 78, 1,  CAP, INK | N | M, 22, 78, 50, 89, 1,
    NEXT,
    ELL, SKY, 31, 31, 4, 4, 0,  ELL, SKY, 76, 50, 4, 4, 0,  ELL, SKY, 50, 64, 3, 3, 0,  ELL, SKY, 22, 78, 4, 4, 0,  ELL, SKY, 60, 40, 3, 3, 0,
    END};

constexpr uint8_t W_NET[] = {
    CAP, BROWN, 46, 60, 86, 94, 3,
    NEXT,
    ELL, WHITE, 36, 40, 28, 28, 0,
    NEXT,
    CAP, GREY | N, 20, 22, 20, 58, 0,  CAP, GREY | N, 28, 14, 28, 66, 0,  CAP, GREY | N, 36, 12, 36, 68, 0,  CAP, GREY | N, 44, 14, 44, 66, 0,  CAP, GREY | N, 52, 22, 52, 58, 0,
    CAP, GREY | N, 18, 24, 54, 24, 0,  CAP, GREY | N, 10, 32, 62, 32, 0,  CAP, GREY | N, 8, 40, 64, 40, 0,  CAP, GREY | N, 10, 48, 62, 48, 0,  CAP, GREY | N, 18, 56, 54, 56, 0,
    NEXT,
    ARC, BLUE, 36, 40, 29, 90, 88, 2,  CAP, BLUE | N, 7, 40, 7, 42, 2,
    NEXT,
    ELL, ORANGE, 74, 18, 7, 9, 165,  ELL, ORANGE, 90, 18, 7, 9, 15,  ELL, YELLOW, 76, 32, 5, 6, 0,  ELL, YELLOW, 88, 32, 5, 6, 0,  CAP, BLACK, 82, 16, 82, 36, 1,
    END};

constexpr uint8_t W_ELF[] = {
    QUAD, GREEN, 36, 66, 64, 66, 76, 96, 24, 96,  BOX, DBROWN, 27, 84, 46, 6, 1,  BOX, YELLOW, 45, 83, 10, 8, 1,
    NEXT,
    TRI, SKIN | M, 32, 40, 8, 30, 32, 54,  ELL, SKIN, 50, 48, 22, 20, 0,
    NEXT,
    TRI, GREEN, 26, 36, 74, 36, 62, 6,  TRI, GREEN, 62, 6, 72, 34, 84, 14,  TRI, GREEN | N, 30, 34, 72, 34, 62, 8,  BOX, RED, 24, 31, 52, 8, 4,  ELL, YELLOW, 85, 15, 5, 5, 0,
    NEXT,
    TRI, RED | M, 38, 68, 50, 70, 40, 80,
    ELL, BLACK | N | M, 42, 47, 3, 4, 0,  ARC, BLACK | N, 50, 50, 9, 12, 78, 1,  ELL, PINK | N | M, 35, 55, 4, 3, 0,  ELL, DSKIN | N, 50, 53, 2, 2, 0,
    END};

constexpr uint8_t W_PUPPET[] = {
    BOX, BROWN, 14, 4, 72, 6, 2,  CAP, INK | N | M, 20, 9, 18, 54, 0,  CAP, INK | N | M, 42, 9, 42, 24, 0,
    NEXT,
    BOX, BLUE, 36, 48, 28, 26, 4,  CAP, BLUE | M, 38, 54, 20, 58, 3,  ELL, SKIN | M, 17, 58, 5, 5, 0,
    NEXT,
    CAP, RED | M, 42, 76, 38, 88, 3,  ELL, DBROWN | M, 34, 92, 8, 4, 0,
    NEXT,
    ELL, SKIN, 50, 34, 16, 15, 0,  TRI, RED, 34, 26, 66, 26, 50, 10,
    NEXT,
    ELL, BLACK | N | M, 44, 32, 2, 3, 0,  ELL, RED | N, 50, 37, 3, 3, 0,  ARC, BLACK | N, 50, 38, 7, 12, 78, 1,  TRI, YELLOW, 50, 53, 40, 48, 40, 58,  TRI, YELLOW, 50, 53, 60, 48, 60, 58,
    END};

constexpr uint8_t W_OAK[] = {
    ELL, GREEN, 50, 94, 40, 4, 0,  QUAD, BROWN, 40, 52, 60, 52, 66, 93, 34, 93,
    NEXT,
    ELL, DGREEN, 22, 44, 19, 17, 0,  ELL, DGREEN, 78, 44, 19, 17, 0,  ELL, DGREEN, 34, 24, 20, 18, 0,  ELL, DGREEN, 66, 24, 20, 18, 0,  ELL, DGREEN | N, 50, 40, 32, 20, 0,  ELL, DGREEN | N, 50, 24, 20, 17, 0,
    NEXT,
    ELL, BLACK | N, 50, 72, 5, 7, 0,  CAP, DBROWN | N, 42, 62, 41, 84, 0,  CAP, DBROWN | N, 58, 60, 60, 84, 0,
    NEXT,
    ELL, TAN, 24, 48, 5, 7, 0,  ELL, BROWN, 24, 42, 6, 4, 0,  ELL, TAN, 48, 32, 5, 7, 0,  ELL, BROWN, 48, 26, 6, 4, 0,  ELL, TAN, 74, 46, 5, 7, 0,  ELL, BROWN, 74, 40, 6, 4, 0,
    END};

constexpr uint8_t W_MAPLE[] = {
    CAP, DRED, 50, 66, 52, 94, 2,
    NEXT,
    TRI, RED, 34, 62, 66, 62, 50, 6,  TRI, RED, 38, 34, 28, 22, 50, 40,  TRI, RED, 62, 34, 72, 22, 50, 40,
    NEXT,
    TRI, RED, 50, 44, 46, 68, 4, 34,  TRI, RED, 46, 56, 44, 70, 8, 56,  TRI, RED, 48, 58, 50, 72, 20, 76,
    NEXT,
    TRI, RED, 50, 44, 54, 68, 96, 34,  TRI, RED, 54, 56, 56, 70, 92, 56,  TRI, RED, 52, 58, 50, 72, 80, 76,
    QUAD, RED | N, 40, 40, 60, 40, 62, 68, 38, 68,
    NEXT,
    CAP, YELLOW | N, 50, 68, 50, 18, 0,  CAP, YELLOW | N, 50, 66, 16, 42, 0,  CAP, YELLOW | N, 50, 66, 84, 42, 0,
    END};

constexpr uint8_t W_FOREST[] = {
    ELL, GREEN, 50, 92, 46, 6, 0,
    NEXT,
    BOX, BROWN, 18, 78, 7, 13, 0,  TRI, DGREEN, 4, 80, 39, 80, 21, 52,  TRI, DGREEN, 7, 62, 36, 62, 21, 36,  TRI, DGREEN, 10, 46, 32, 46, 21, 22,
    NEXT,
    BOX, BROWN, 76, 78, 7, 13, 0,  TRI, DGREEN, 62, 80, 97, 80, 79, 52,  TRI, DGREEN, 65, 62, 94, 62, 79, 36,  TRI, DGREEN, 68, 46, 90, 46, 79, 22,
    NEXT,
    BOX, BROWN, 46, 82, 8, 13, 0,  TRI, GREEN, 28, 84, 72, 84, 50, 50,  TRI, GREEN, 31, 62, 69, 62, 50, 30,  TRI, GREEN, 35, 40, 65, 40, 50, 6,
    END};

constexpr uint8_t W_LEAF[] = {
    CAP, DGREEN, 28, 76, 12, 92, 2,
    NEXT,
    ELL, GREEN, 54, 46, 40, 23, 156,  TRI, GREEN, 72, 14, 88, 32, 94, 8,  ELL, GREEN | N, 54, 46, 38, 21, 156,
    NEXT,
    CAP, DGREEN | N, 26, 78, 86, 16, 1,
    NEXT,
    CAP, DGREEN | N, 38, 66, 36, 48, 0,  CAP, DGREEN | N, 50, 53, 48, 32, 0,  CAP, DGREEN | N, 62, 41, 62, 22, 0,
    CAP, DGREEN | N, 40, 64, 58, 68, 0,  CAP, DGREEN | N, 52, 51, 72, 54, 0,  CAP, DGREEN | N, 64, 39, 82, 40, 0,
    END};

constexpr uint8_t W_PLANT[] = {
    QUAD, ORANGE, 28, 68, 72, 68, 64, 94, 36, 94,
    NEXT,
    BOX, ORANGE, 24, 60, 52, 10, 2,
    NEXT,
    CAP, GREEN, 50, 58, 50, 24, 1,
    NEXT,
    ELL, GREEN, 34, 44, 17, 8, 15,  ELL, GREEN, 66, 44, 17, 8, 165,
    NEXT,
    ELL, LIME, 36, 24, 15, 7, 20,  ELL, LIME, 64, 24, 15, 7, 160,  ELL, LIME, 50, 14, 6, 11, 0,  CAP, DGREEN | N, 24, 38, 44, 48, 0,  CAP, DGREEN | N, 76, 38, 56, 48, 0,
    END};

constexpr uint8_t W_SEED[] = {
    BOX, BROWN, 4, 50, 92, 44, 5,  CAP, GREEN | N, 6, 50, 94, 50, 2,
    NEXT,
    ELL, TAN, 50, 72, 10, 8, 170,  CAP, DBROWN | N, 45, 72, 54, 69, 0,
    NEXT,
    CAP, CREAM | N, 48, 80, 46, 90, 1,  CAP, CREAM | N, 52, 80, 58, 88, 1,  CAP, CREAM | N, 44, 78, 36, 86, 1,
    NEXT,
    CAP, LIME, 50, 63, 50, 34, 1,
    NEXT,
    ELL, LIME, 38, 28, 13, 6, 20,  ELL, LIME, 62, 28, 13, 6, 160,  ELL, DBROWN | N, 18, 66, 3, 2, 0,  ELL, DBROWN | N, 80, 74, 3, 2, 0,  ELL, DBROWN | N, 22, 84, 3, 2, 0,  ELL, DBROWN | N, 78, 60, 2, 2, 0,
    END};

constexpr uint8_t W_GARDEN[] = {
    BOX, WHITE, 8, 34, 10, 50, 2,  BOX, WHITE, 26, 34, 10, 50, 2,  BOX, WHITE, 45, 34, 10, 50, 2,  BOX, WHITE, 64, 34, 10, 50, 2,  BOX, WHITE, 82, 34, 10, 50, 2,  BOX, WHITE, 4, 46, 92, 6, 1,
    NEXT,
    BOX, GREEN, 4, 80, 92, 14, 4,  CAP, GREEN, 22, 82, 22, 50, 1,  CAP, GREEN, 50, 82, 50, 38, 1,  CAP, GREEN, 78, 82, 78, 52, 1,
    NEXT,
    ELL, RED | M, 15, 44, 7, 7, 0,  ELL, RED, 29, 44, 7, 7, 0,  ELL, RED, 22, 37, 7, 7, 0,  ELL, RED, 22, 52, 7, 7, 0,  ELL, YELLOW, 22, 44, 5, 5, 0,
    NEXT,
    ELL, PURPLE, 42, 28, 8, 8, 0,  ELL, PURPLE, 58, 28, 8, 8, 0,  ELL, PURPLE, 50, 20, 8, 8, 0,  ELL, PURPLE, 50, 36, 8, 8, 0,  ELL, YELLOW, 50, 28, 5, 5, 0,
    NEXT,
    ELL, ORANGE, 71, 46, 7, 7, 0,  ELL, ORANGE, 85, 46, 7, 7, 0,  ELL, ORANGE, 78, 39, 7, 7, 0,  ELL, ORANGE, 78, 54, 7, 7, 0,  ELL, YELLOW, 78, 46, 5, 5, 0,
    END};

constexpr uint8_t W_FARM[] = {
    BOX, GREEN, 4, 82, 92, 12, 4,  ELL, SKY, 82, 26, 9, 10, 0,  BOX, GREY, 74, 26, 16, 58, 1,
    NEXT,
    BOX, RED, 12, 48, 54, 37, 0,  QUAD, RED, 22, 28, 56, 28, 66, 48, 12, 48,  TRI, RED, 22, 28, 56, 28, 39, 14,  QUAD, RED | N, 23, 29, 55, 29, 64, 51, 14, 51,
    NEXT,
    CAP, WHITE, 8, 48, 22, 27, 1,  CAP, WHITE, 22, 27, 39, 12, 1,  CAP, WHITE, 39, 12, 56, 27, 1,  CAP, WHITE, 56, 27, 70, 48, 1,
    NEXT,
    BOX, WHITE, 26, 58, 26, 27, 0,  BOX, DRED | N, 28, 60, 22, 24, 0,  CAP, WHITE | N, 28, 60, 50, 84, 1,  CAP, WHITE | N, 50, 60, 28, 84, 1,  BOX, YELLOW, 33, 32, 12, 12, 0,
    END};

}  // namespace WordPictures
