// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search's pictures: the animals, each by what it is recognised by. */

#include "WordPictures.h"

namespace WordPictures {

constexpr uint8_t W_CRAB[] = {
    ELL, RED, 50, 60, 27, 18, 0,  ELL, ORANGE | N, 50, 54, 17, 8, 0,
    NEXT,
    CAP, DRED | M, 26, 60, 10, 58, 2,  CAP, DRED | M, 10, 58, 5, 68, 2,
    CAP, DRED | M, 27, 68, 13, 70, 2,  CAP, DRED | M, 13, 70, 9, 81, 2,
    CAP, DRED | M, 32, 74, 22, 80, 2,  CAP, DRED | M, 22, 80, 20, 91, 2,
    NEXT,
    CAP, RED | M, 28, 50, 19, 38, 3,  ELL, RED | M, 12, 24, 7, 14, 6,  ELL, RED | M, 27, 25, 5, 11, 170,
    ELL, RED | N | M, 18, 35, 6, 5, 0,
    NEXT,
    CAP, RED | M, 43, 45, 42, 33, 2,  ELL, WHITE | M, 41, 29, 7, 7, 0,  ELL, BLACK | N | M, 43, 29, 3, 3, 0,
    ARC, BLACK | N, 50, 61, 8, 12, 78, 1,
    BLINK,
    ELL, RED | N | M, 41, 29, 7, 7, 0,  CAP, BLACK | N | M, 37, 30, 45, 30, 1,
    END};

constexpr uint8_t W_CAT[] = {
    CAP, ORANGE, 66, 84, 84, 78, 4,  CAP, ORANGE, 84, 78, 86, 58, 4,  CAP, ORANGE | N, 66, 84, 84, 78, 4,
    ELL, ORANGE, 50, 74, 21, 21, 0,  ELL, CREAM | N, 50, 78, 11, 15, 0,
    ELL, ORANGE | M, 40, 93, 8, 5, 0,
    NEXT,
    TRI, ORANGE | M, 27, 34, 29, 7, 47, 22,  TRI, PINK | N | M, 32, 25, 32, 14, 40, 21,
    ELL, ORANGE, 50, 38, 26, 21, 0,
    NEXT,
    CAP, DBROWN | N, 50, 19, 50, 26, 1,  CAP, DBROWN | N | M, 43, 20, 44, 26, 1,
    CAP, INK | N | M, 33, 45, 14, 41, 1,  CAP, INK | N | M, 33, 49, 14, 52, 1,
    TRI, PINK | N, 46, 43, 54, 43, 50, 47,  ARC, BLACK | N | M, 46, 48, 4, 0, 80, 1,
    NEXT,
    ELL, LIME | N | M, 39, 35, 6, 7, 0,  ELL, BLACK | N | M, 39, 35, 2, 6, 0,
    BLINK,
    ELL, ORANGE | N | M, 39, 35, 6, 7, 0,  CAP, BLACK | N | M, 35, 36, 43, 36, 1,
    END};

constexpr uint8_t W_COW[] = {
    CAP, WHITE, 12, 42, 7, 64, 1,  ELL, BLACK, 7, 68, 3, 5, 0,
    BOX, WHITE, 26, 62, 9, 30, 2,  BOX, WHITE, 57, 62, 9, 30, 2,
    BOX, WHITE, 14, 62, 9, 30, 2,  BOX, WHITE, 45, 62, 9, 30, 2,
    BOX, WHITE, 11, 36, 58, 34, 12,
    NEXT,
    ELL, BLACK | N, 27, 46, 11, 8, 10,  ELL, BLACK | N, 53, 60, 9, 7, 170,
    ELL, PINK, 37, 71, 8, 5, 0,
    BOX, BLACK | N, 14, 86, 9, 6, 1,  BOX, BLACK | N, 26, 86, 9, 6, 1,
    BOX, BLACK | N, 45, 86, 9, 6, 1,  BOX, BLACK | N, 57, 86, 9, 6, 1,
    NEXT,
    TRI, CREAM, 66, 20, 63, 7, 72, 17,  TRI, CREAM, 88, 20, 91, 7, 82, 17,
    ELL, BLACK, 59, 25, 8, 4, 10,  ELL, BLACK, 95, 25, 5, 4, 170,
    BOX, WHITE, 64, 15, 26, 37, 10,  ELL, BLACK | N, 70, 27, 6, 8, 0,
    ELL, PINK, 77, 47, 16, 10, 0,
    NEXT,
    ELL, DSKIN | N, 71, 46, 2, 3, 0,  ELL, DSKIN | N, 83, 46, 2, 3, 0,
    ELL, WHITE | N, 70, 28, 4, 4, 0,  ELL, BLACK | N, 71, 28, 2, 2, 0,  ELL, BLACK | N, 84, 28, 2, 2, 0,
    END};

constexpr uint8_t W_LION[] = {
    CAP, GOLD, 68, 90, 86, 88, 2,  CAP, GOLD, 86, 88, 91, 80, 2,  ELL, BROWN, 92, 74, 5, 7, 5,
    ELL, GOLD, 50, 78, 23, 17, 0,  ELL, CREAM | N, 50, 80, 12, 13, 0,
    ELL, GOLD | M, 36, 93, 9, 5, 0,
    NEXT,
    /* the mane, tuft by tuft */
    ELL, BROWN | M, 33, 14, 10, 10, 0,  ELL, BROWN | M, 21, 28, 10, 10, 0,  ELL, BROWN | M, 20, 45, 10, 10, 0,
    ELL, BROWN | M, 29, 60, 10, 10, 0,  ELL, BROWN, 50, 9, 9, 9, 0,  ELL, BROWN | M, 43, 67, 9, 9, 0,
    ELL, BROWN | N, 50, 38, 32, 29, 0,
    NEXT,
    ELL, GOLD | M, 31, 20, 6, 6, 0,  ELL, GOLD, 50, 39, 23, 21, 0,  ELL, CREAM | N | M, 45, 50, 7, 6, 0,
    NEXT,
    TRI, DBROWN | N, 44, 42, 56, 42, 50, 48,  ARC, BLACK | N | M, 45, 49, 5, 0, 80, 1,
    ELL, WHITE | N | M, 41, 35, 5, 5, 0,  ELL, BLACK | N | M, 42, 35, 3, 3, 0,
    BLINK,
    ELL, GOLD | N | M, 41, 35, 5, 5, 0,  CAP, BLACK | N | M, 37, 36, 45, 36, 1,
    END};

constexpr uint8_t W_OWL[] = {
    CAP, DBROWN, 8, 90, 92, 90, 3,
    ELL, BROWN, 50, 54, 28, 34, 0,  TRI, BROWN | M, 25, 34, 25, 9, 44, 23,  ELL, BROWN | N, 50, 50, 26, 28, 0,
    NEXT,
    ELL, CREAM | N, 50, 68, 17, 18, 0,  ARC, BROWN | N | M, 42, 61, 4, 0, 90, 1,
    ARC, BROWN | N, 50, 68, 4, 0, 90, 1,  ARC, BROWN | N | M, 42, 75, 4, 0, 90, 1,
    NEXT,
    ELL, DBROWN | M, 23, 60, 8, 21, 5,
    CAP, ORANGE | M, 40, 87, 40, 92, 2,  CAP, ORANGE | M, 45, 87, 45, 92, 2,
    NEXT,
    ELL, WHITE | M, 38, 36, 12, 12, 0,  ELL, YELLOW | N | M, 38, 36, 9, 9, 0,  ELL, BLACK | N | M, 39, 36, 5, 5, 0,
    TRI, ORANGE, 45, 43, 55, 43, 50, 53,
    BLINK,
    ELL, BROWN | N | M, 38, 36, 12, 12, 0,  ARC, BLACK | N | M, 38, 34, 8, 10, 80, 1,
    TRI, ORANGE, 45, 43, 55, 43, 50, 53,
    END};

constexpr uint8_t W_FISH[] = {
    TRI, ORANGE, 70, 52, 94, 28, 88, 54,  TRI, ORANGE, 70, 52, 88, 50, 94, 76,
    ELL, ORANGE, 44, 52, 35, 22, 0,
    NEXT,
    QUAD, RED, 32, 31, 46, 14, 64, 20, 62, 35,  TRI, RED, 42, 74, 62, 72, 58, 88,
    NEXT,
    ARC, RED | N, 48, 46, 6, 135, 45, 1,  ARC, RED | N, 48, 60, 6, 135, 45, 1,  ARC, RED | N, 62, 53, 6, 135, 45, 1,
    ARC, RED | N, 24, 52, 14, 155, 25, 1,
    NEXT,
    ELL, WHITE, 24, 46, 6, 6, 0,  ELL, BLACK | N, 23, 46, 3, 3, 0,  ARC, BLACK | N, 14, 54, 6, 10, 60, 1,
    ELL, SKY, 9, 28, 5, 5, 0,  ELL, SKY, 17, 12, 4, 4, 0,
    END};

constexpr uint8_t W_FROG[] = {
    ELL, GREEN | M, 21, 70, 13, 19, 170,  ELL, DGREEN | M, 17, 89, 14, 4, 0,
    ELL, GREEN, 50, 66, 28, 25, 0,  ELL, LIME | N, 50, 73, 18, 17, 0,
    NEXT,
    CAP, GREEN | M, 37, 72, 36, 88, 4,  CAP, DGREEN | M, 30, 91, 40, 91, 2,
    NEXT,
    ELL, GREEN | M, 32, 25, 13, 13, 0,  ELL, GREEN, 50, 42, 34, 19, 0,  ELL, GREEN | N | M, 34, 29, 11, 11, 0,
    ARC, BLACK | N, 50, 28, 26, 18, 72, 1,  ELL, DGREEN | N | M, 46, 37, 1, 1, 0,
    NEXT,
    ELL, WHITE | M, 32, 23, 8, 8, 0,  ELL, BLACK | N | M, 33, 23, 4, 4, 0,
    BLINK,
    ELL, GREEN | N | M, 32, 23, 8, 8, 0,  CAP, BLACK | N | M, 26, 24, 38, 24, 1,
    END};

constexpr uint8_t W_DOG[] = {
    CAP, TAN, 70, 82, 88, 66, 4,
    ELL, TAN, 50, 76, 22, 20, 0,  ELL, CREAM | N, 50, 80, 12, 14, 0,  ELL, TAN | M, 38, 93, 10, 5, 0,
    NEXT,
    ELL, TAN, 50, 38, 25, 24, 0,  ELL, BROWN | N, 40, 34, 11, 12, 0,
    ELL, BROWN | M, 22, 40, 8, 20, 8,
    NEXT,
    BOX, RED, 32, 58, 36, 7, 3,  ELL, YELLOW, 50, 67, 5, 5, 0,
    NEXT,
    ELL, CREAM, 50, 48, 14, 10, 0,  ELL, RED, 50, 58, 5, 7, 0,  ELL, CREAM | N, 50, 49, 12, 6, 0,
    ELL, BLACK | N, 50, 42, 6, 4, 0,  ARC, BLACK | N | M, 45, 48, 5, 0, 75, 1,
    ELL, BLACK | N | M, 39, 33, 4, 5, 0,  ELL, WHITE | N, 38, 31, 1, 1, 0,  ELL, WHITE | N, 60, 31, 1, 1, 0,
    END};

constexpr uint8_t W_FOX[] = {
    ELL, ORANGE, 78, 66, 13, 25, 15,  ELL, WHITE, 87, 48, 9, 13, 15,  ELL, ORANGE | N, 80, 63, 10, 12, 15,
    NEXT,
    ELL, ORANGE, 44, 76, 19, 20, 0,  ELL, WHITE | N, 44, 74, 9, 16, 0,
    ELL, DBROWN, 36, 93, 7, 5, 0,  ELL, DBROWN, 52, 93, 7, 5, 0,
    NEXT,
    TRI, ORANGE, 14, 36, 16, 6, 38, 20,  TRI, ORANGE, 74, 36, 72, 6, 50, 20,
    TRI, DBROWN | N, 18, 22, 18, 11, 28, 18,  TRI, DBROWN | N, 70, 22, 70, 11, 60, 18,
    QUAD, ORANGE, 14, 34, 44, 14, 74, 34, 44, 64,
    TRI, WHITE | N, 15, 35, 36, 40, 43, 63,  TRI, WHITE | N, 73, 35, 52, 40, 45, 63,
    NEXT,
    ELL, BLACK | N, 44, 61, 5, 4, 0,  ELL, BLACK | N, 33, 36, 3, 5, 0,  ELL, BLACK | N, 55, 36, 3, 5, 0,
    END};

constexpr uint8_t W_WOLF[] = {
    ELL, YELLOW, 24, 24, 16, 16, 0,  ELL, GOLD | N, 19, 20, 3, 3, 0,  ELL, GOLD | N, 28, 31, 2, 2, 0,
    NEXT,
    ELL, DGREY, 20, 86, 18, 7, 165,  ELL, DGREY, 44, 78, 18, 18, 0,
    QUAD, DGREY, 40, 42, 64, 44, 68, 82, 32, 70,  ELL, DGREY | N, 44, 77, 16, 16, 0,  BOX, DGREY, 56, 62, 11, 33, 4,
    QUAD, GREY | N, 56, 46, 64, 46, 66, 74, 60, 70,
    NEXT,
    TRI, DGREY, 40, 34, 24, 34, 42, 20,  TRI, DRED, 58, 36, 84, 24, 62, 46,  QUAD, DGREY, 48, 18, 76, 4, 82, 12, 62, 38,
    ELL, DGREY, 50, 34, 15, 15, 0,  QUAD, DGREY | N, 50, 20, 75, 5, 81, 12, 60, 38,  QUAD, DGREY | N, 40, 38, 62, 38, 63, 56, 41, 54,
    NEXT,
    ELL, BLACK, 79, 7, 4, 4, 0,  ARC, BLACK | N, 58, 20, 5, 10, 70, 1,
    ARC, SKY | N, 84, 16, 7, 160, 30, 1,  ARC, SKY | N, 82, 18, 15, 165, 25, 1,
    END};

constexpr uint8_t W_BEAR[] = {
    ELL, BROWN | M, 34, 90, 12, 8, 0,  ELL, BROWN, 50, 70, 27, 24, 0,  ELL, TAN | N, 50, 73, 16, 17, 0,
    NEXT,
    ELL, BROWN | M, 22, 62, 8, 17, 12,  CAP, BLACK | N | M, 13, 74, 12, 78, 1,  CAP, BLACK | N | M, 18, 76, 18, 80, 1,
    ELL, TAN | N | M, 34, 91, 6, 4, 0,
    NEXT,
    ELL, BROWN | M, 29, 14, 9, 9, 0,  ELL, TAN | N | M, 29, 14, 5, 5, 0,  ELL, BROWN, 50, 31, 27, 23, 0,
    NEXT,
    ELL, TAN, 50, 40, 13, 10, 0,  ELL, BLACK | N, 50, 35, 6, 4, 0,  CAP, BLACK | N, 50, 37, 50, 42, 0,
    ARC, BLACK | N, 50, 39, 5, 10, 80, 1,  ELL, BLACK | N | M, 38, 27, 3, 4, 0,
    END};

constexpr uint8_t W_PANDA[] = {
    ELL, BLACK | M, 32, 89, 13, 8, 170,  ELL, WHITE, 50, 72, 25, 22, 0,
    NEXT,
    ELL, BLACK | M, 27, 11, 9, 9, 0,  ELL, WHITE, 50, 31, 29, 24, 0,
    NEXT,
    CAP, GREEN, 72, 92, 60, 48, 2,  CAP, DGREEN | N, 65, 70, 69, 69, 1,  ELL, LIME, 52, 55, 8, 3, 15,
    ELL, LIME, 72, 50, 8, 3, 165,
    ELL, BLACK, 28, 66, 7, 14, 165,  CAP, BLACK, 78, 60, 68, 72, 6,
    NEXT,
    ELL, BLACK | N | M, 37, 31, 7, 9, 20,  ELL, WHITE | N | M, 39, 30, 3, 3, 0,  ELL, BLACK | N | M, 40, 30, 1, 1, 0,
    ELL, BLACK | N, 50, 40, 5, 3, 0,  ARC, BLACK | N | M, 46, 43, 4, 0, 75, 1,
    END};

constexpr uint8_t W_KOALA[] = {
    BOX, BROWN, 62, 2, 20, 94, 3,  CAP, DBROWN | N, 72, 12, 72, 24, 1,  CAP, DBROWN | N, 76, 82, 76, 90, 1,
    ELL, GREEN, 88, 18, 11, 5, 165,
    NEXT,
    ELL, GREY, 46, 72, 20, 22, 0,  ELL, WHITE | N, 40, 72, 10, 14, 0,
    NEXT,
    CAP, GREY, 54, 64, 76, 58, 5,  CAP, GREY, 52, 88, 74, 84, 6,
    CAP, BLACK | N, 79, 55, 81, 55, 1,  CAP, BLACK | N, 80, 60, 82, 60, 1,
    NEXT,
    ELL, GREY, 16, 24, 14, 14, 0,  ELL, PINK | N, 16, 25, 8, 8, 0,  ELL, GREY, 70, 24, 14, 14, 0,
    ELL, PINK | N, 70, 25, 8, 8, 0,  ELL, GREY, 43, 35, 25, 22, 0,
    NEXT,
    ELL, BLACK | N, 43, 38, 6, 10, 0,  ELL, BLACK | N, 30, 31, 3, 4, 0,  ELL, BLACK | N, 56, 31, 3, 4, 0,
    ARC, BLACK | N, 43, 46, 6, 15, 75, 1,
    BLINK,
    ELL, GREY | N, 30, 31, 3, 4, 0,  ELL, GREY | N, 56, 31, 3, 4, 0,
    CAP, BLACK | N, 29, 32, 31, 32, 1,  CAP, BLACK | N, 55, 32, 57, 32, 1,
    END};

constexpr uint8_t W_TIGER[] = {
    CAP, ORANGE, 22, 50, 8, 34, 4,  CAP, ORANGE, 8, 34, 12, 18, 4,  CAP, ORANGE | N, 22, 50, 8, 34, 4,
    ELL, BLACK | N, 12, 17, 4, 4, 0,
    BOX, ORANGE, 30, 62, 10, 30, 4,  BOX, ORANGE, 62, 62, 10, 30, 4,
    BOX, ORANGE, 18, 62, 10, 30, 4,  BOX, ORANGE, 51, 62, 10, 30, 4,  BOX, ORANGE, 16, 42, 58, 28, 12,
    NEXT,
    TRI, BLACK | N, 22, 43, 28, 43, 25, 58,  TRI, BLACK | N, 34, 42, 40, 42, 37, 60,
    TRI, BLACK | N, 46, 42, 52, 42, 49, 58,  TRI, BLACK | N, 30, 70, 34, 70, 32, 60,
    TRI, BLACK | N, 42, 70, 46, 70, 44, 60,  CAP, BLACK | N, 20, 76, 25, 76, 1,  CAP, BLACK | N, 53, 76, 58, 76, 1,
    NEXT,
    ELL, ORANGE, 58, 17, 7, 7, 0,  ELL, ORANGE, 90, 17, 7, 7, 0,  ELL, ORANGE, 74, 33, 22, 20, 0,
    ELL, WHITE | N, 74, 44, 14, 8, 0,
    TRI, BLACK | N, 70, 14, 78, 14, 74, 24,  TRI, BLACK | N, 53, 28, 53, 33, 61, 32,  TRI, BLACK | N, 95, 28, 95, 33, 87, 32,
    TRI, BLACK | N, 53, 38, 56, 43, 62, 38,  TRI, BLACK | N, 95, 38, 92, 43, 86, 38,
    NEXT,
    ELL, WHITE | N, 66, 30, 5, 5, 0,  ELL, WHITE | N, 82, 30, 5, 5, 0,
    ELL, BLACK | N, 67, 30, 3, 3, 0,  ELL, BLACK | N, 81, 30, 3, 3, 0,
    TRI, PINK, 71, 38, 77, 38, 74, 42,  ARC, BLACK | N, 74, 42, 5, 10, 80, 1,
    END};

constexpr uint8_t W_KITTEN[] = {
    CAP, GREY, 30, 84, 12, 76, 4,  CAP, GREY, 12, 76, 10, 62, 4,  CAP, GREY | N, 30, 84, 12, 76, 4,
    ELL, GREY, 40, 78, 17, 16, 0,  ELL, GREY, 31, 93, 7, 4, 0,
    NEXT,
    TRI, GREY, 14, 44, 14, 18, 33, 28,  TRI, GREY, 62, 44, 63, 18, 43, 28,
    TRI, PINK | N, 18, 34, 17, 24, 27, 30,  TRI, PINK | N, 58, 34, 59, 24, 49, 30,
    ELL, GREY, 38, 47, 26, 21, 0,  ELL, WHITE | N, 38, 57, 14, 8, 0,
    NEXT,
    ELL, RED, 77, 78, 17, 17, 0,  ARC, PINK | N, 70, 78, 12, 150, 30, 1,  ARC, PINK | N, 84, 84, 14, 95, 135, 1,
    CAP, RED | N, 77, 94, 58, 95, 1,  CAP, GREY, 50, 76, 63, 72, 4,
    NEXT,
    ELL, WHITE | N, 28, 45, 7, 8, 0,  ELL, WHITE | N, 48, 45, 7, 8, 0,  ELL, BLUE | N, 29, 46, 5, 6, 0,
    ELL, BLUE | N, 49, 46, 5, 6, 0,  ELL, BLACK | N, 30, 46, 3, 4, 0,  ELL, BLACK | N, 50, 46, 3, 4, 0,
    TRI, PINK | N, 35, 54, 41, 54, 38, 57,  ARC, BLACK | N, 38, 57, 4, 10, 80, 1,
    END};

constexpr uint8_t W_MOUSE[] = {
    CAP, PINK, 66, 88, 86, 90, 1,  CAP, PINK, 86, 90, 94, 78, 1,
    ELL, GREY, 48, 78, 20, 18, 0,  ELL, WHITE | N, 48, 82, 11, 12, 0,  ELL, PINK, 38, 95, 7, 3, 0,  ELL, PINK, 58, 95, 7, 3, 0,
    NEXT,
    ELL, GREY, 22, 24, 18, 18, 0,  ELL, PINK | N, 22, 24, 12, 12, 0,  ELL, GREY, 74, 24, 18, 18, 0,
    ELL, PINK | N, 74, 24, 12, 12, 0,
    ELL, GREY, 48, 44, 21, 19, 0,
    NEXT,
    TRI, YELLOW, 28, 80, 66, 70, 66, 86,  ELL, GOLD | N, 56, 78, 3, 3, 0,  ELL, GOLD | N, 45, 80, 2, 2, 0,
    CAP, GREY, 28, 72, 34, 78, 3,  CAP, GREY, 70, 72, 64, 76, 3,
    NEXT,
    CAP, INK | N, 38, 52, 16, 50, 0,  CAP, INK | N, 38, 54, 17, 58, 0,  CAP, INK | N, 58, 52, 80, 50, 0,  CAP, INK | N, 58, 54, 79, 58, 0,
    ELL, BLACK | N, 40, 42, 4, 5, 0,  ELL, BLACK | N, 56, 42, 4, 5, 0,  ELL, WHITE | N, 41, 40, 1, 1, 0,
    ELL, WHITE | N, 57, 40, 1, 1, 0,  ELL, PINK, 48, 51, 4, 3, 0,  ARC, BLACK | N, 48, 53, 5, 15, 75, 1,
    END};

constexpr uint8_t W_RAT[] = {
    CAP, PINK, 22, 76, 8, 60, 2,  CAP, PINK, 8, 60, 10, 38, 2,  CAP, PINK, 10, 38, 24, 28, 2,
    ELL, PINK, 34, 86, 9, 3, 0,  ELL, PINK, 60, 86, 8, 3, 0,
    ELL, DGREY, 42, 66, 27, 19, 0,
    NEXT,
    TRI, DGREY, 58, 48, 97, 66, 60, 80,  ELL, DGREY, 64, 62, 14, 16, 0,  TRI, DGREY | N, 60, 50, 96, 66, 60, 78,
    NEXT,
    ELL, DGREY, 58, 44, 9, 10, 0,  ELL, PINK | N, 58, 44, 5, 6, 0,
    ELL, PINK, 95, 66, 3, 3, 0,
    NEXT,
    CAP, INK | N, 86, 66, 82, 50, 0,  CAP, INK | N, 87, 68, 90, 84, 0,  CAP, INK | N, 84, 68, 80, 84, 0,
    BOX, WHITE, 82, 71, 4, 6, 0,
    ELL, BLACK | N, 74, 58, 4, 4, 0,  ELL, WHITE | N, 75, 57, 1, 1, 0,
    END};

constexpr uint8_t W_PIG[] = {
    ARC, PINK, 9, 48, 5, 60, 20, 1,  CAP, PINK, 12, 52, 20, 54, 1,
    BOX, PINK, 32, 66, 11, 26, 3,  BOX, PINK, 60, 66, 11, 26, 3,
    BOX, PINK, 20, 66, 11, 26, 3,  BOX, PINK, 48, 66, 11, 26, 3,  ELL, PINK, 45, 56, 31, 23, 0,
    BOX, DSKIN | N, 20, 87, 11, 5, 0,  BOX, DSKIN | N, 32, 87, 11, 5, 0,  BOX, DSKIN | N, 48, 87, 11, 5, 0,
    BOX, DSKIN | N, 60, 87, 11, 5, 0,
    NEXT,
    TRI, PINK, 54, 32, 52, 12, 70, 22,  TRI, PINK, 92, 32, 94, 12, 76, 22,  ELL, PINK, 73, 41, 23, 21, 0,
    NEXT,
    ELL, SKIN, 73, 47, 12, 9, 0,  ELL, DRED | N, 69, 47, 2, 4, 0,  ELL, DRED | N, 77, 47, 2, 4, 0,
    NEXT,
    ARC, BLACK | N, 73, 53, 7, 15, 75, 1,  ELL, BLACK | N, 63, 34, 3, 4, 0,  ELL, BLACK | N, 83, 34, 3, 4, 0,
    BLINK,
    ELL, PINK | N, 63, 34, 3, 4, 0,  ELL, PINK | N, 83, 34, 3, 4, 0,
    CAP, BLACK | N, 62, 35, 64, 35, 1,  CAP, BLACK | N, 82, 35, 84, 35, 1,
    END};

constexpr uint8_t W_HORSE[] = {
    CAP, DBROWN, 16, 46, 7, 58, 4,  CAP, DBROWN, 7, 58, 8, 74, 3,  CAP, DBROWN | N, 16, 46, 7, 58, 4,
    BOX, BROWN, 27, 56, 7, 36, 1,  BOX, BROWN, 60, 56, 7, 36, 1,  BOX, BROWN, 17, 56, 7, 36, 1,  BOX, BROWN, 50, 56, 7, 36, 1,
    ELL, BROWN, 41, 52, 28, 14, 0,
    NEXT,
    QUAD, BROWN, 50, 44, 64, 12, 78, 20, 68, 56,  QUAD, BROWN, 64, 10, 78, 10, 96, 34, 88, 41,
    QUAD, BROWN | N, 54, 44, 65, 12, 80, 24, 67, 56,
    NEXT,
    CAP, DBROWN, 63, 14, 57, 24, 4,  CAP, DBROWN, 57, 24, 50, 38, 4,  CAP, DBROWN | N, 63, 14, 57, 24, 4,
    TRI, BROWN, 66, 12, 68, 1, 74, 11,  CAP, DBROWN, 69, 10, 74, 13, 2,
    NEXT,
    BOX, BLACK, 17, 88, 8, 5, 1,  BOX, BLACK, 27, 88, 8, 5, 1,  BOX, BLACK, 50, 88, 8, 5, 1,  BOX, BLACK, 60, 88, 8, 5, 1,
    ELL, WHITE | N, 79, 22, 4, 4, 0,  ELL, BLACK | N, 80, 22, 2, 3, 0,  ELL, BLACK | N, 91, 35, 1, 1, 0,
    END};

constexpr uint8_t W_ZEBRA[] = {
    CAP, WHITE, 14, 46, 6, 62, 1,  ELL, BLACK, 6, 66, 3, 5, 0,
    BOX, WHITE, 27, 58, 7, 34, 1,  BOX, WHITE, 60, 58, 7, 34, 1,  BOX, WHITE, 17, 58, 7, 34, 1,  BOX, WHITE, 50, 58, 7, 34, 1,
    ELL, WHITE, 41, 53, 28, 15, 0,
    NEXT,
    QUAD, WHITE, 50, 46, 60, 16, 76, 24, 68, 58,  QUAD, WHITE, 60, 14, 76, 12, 95, 36, 86, 44,
    QUAD, WHITE | N, 54, 46, 62, 16, 79, 28, 67, 58,  TRI, WHITE, 62, 14, 64, 3, 71, 12,
    NEXT,
    TRI, BLACK | N, 20, 43, 24, 41, 24, 62,  TRI, BLACK | N, 29, 39, 34, 39, 33, 64,  TRI, BLACK | N, 39, 39, 44, 39, 42, 64,
    TRI, BLACK | N, 49, 40, 53, 42, 51, 62,  CAP, BLACK | N, 57, 35, 69, 42, 1,  CAP, BLACK | N, 60, 26, 72, 33, 1,
    CAP, BLACK | N, 55, 44, 66, 51, 1,  CAP, BLACK | N, 84, 27, 78, 35, 1,
    CAP, BLACK | N, 18, 70, 23, 70, 1,  CAP, BLACK | N, 18, 78, 23, 78, 1,  CAP, BLACK | N, 51, 70, 56, 70, 1,
    CAP, BLACK | N, 51, 78, 56, 78, 1,  CAP, BLACK | N, 28, 74, 33, 74, 1,  CAP, BLACK | N, 61, 74, 66, 74, 1,
    NEXT,
    CAP, BLACK, 59, 11, 47, 40, 2,  ELL, BLACK, 90, 39, 5, 6, 160,
    BOX, BLACK | N, 17, 87, 7, 5, 0,  BOX, BLACK | N, 27, 87, 7, 5, 0,  BOX, BLACK | N, 50, 87, 7, 5, 0,  BOX, BLACK | N, 60, 87, 7, 5, 0,
    ELL, BLACK | N, 74, 21, 3, 4, 0,  ELL, WHITE | N, 75, 20, 1, 1, 0,
    END};

constexpr uint8_t W_DONKEY[] = {
    CAP, GREY, 14, 50, 7, 68, 1,  ELL, DGREY, 7, 72, 3, 5, 0,
    BOX, GREY, 27, 64, 8, 28, 1,  BOX, GREY, 58, 64, 8, 28, 1,  BOX, GREY, 16, 64, 8, 28, 1,  BOX, GREY, 47, 64, 8, 28, 1,
    ELL, GREY, 40, 60, 28, 16, 0,
    NEXT,
    QUAD, GREY, 48, 54, 60, 30, 78, 38, 68, 66,  ELL, GREY, 76, 42, 20, 12, 15,  ELL, WHITE, 88, 49, 9, 9, 0,
    NEXT,
    ELL, GREY, 54, 18, 5, 15, 172,  ELL, PINK | N, 54, 18, 2, 11, 172,  ELL, GREY, 72, 18, 5, 15, 5,  ELL, PINK | N, 72, 18, 2, 11, 5,
    NEXT,
    CAP, DGREY, 58, 31, 48, 48, 2,  BOX, DGREY | N, 16, 86, 8, 6, 0,  BOX, DGREY | N, 27, 86, 8, 6, 0,
    BOX, DGREY | N, 47, 86, 8, 6, 0,  BOX, DGREY | N, 58, 86, 8, 6, 0,
    ELL, WHITE | N, 73, 37, 5, 5, 0,  ELL, BLACK | N, 74, 37, 3, 3, 0,  ELL, BLACK | N, 91, 45, 1, 2, 0,
    ARC, BLACK | N, 87, 48, 7, 15, 60, 1,
    END};

constexpr uint8_t W_CAMEL[] = {
    CAP, TAN, 10, 48, 6, 66, 1,  ELL, BROWN, 6, 69, 2, 4, 0,
    ELL, TAN, 25, 36, 12, 18, 0,  ELL, TAN, 49, 36, 12, 18, 0,
    NEXT,
    BOX, TAN, 23, 56, 6, 36, 1,  BOX, TAN, 58, 56, 6, 36, 1,  BOX, TAN, 14, 56, 6, 36, 1,  BOX, TAN, 49, 56, 6, 36, 1,
    ELL, TAN, 38, 52, 29, 14, 0,  ELL, TAN | N, 25, 40, 10, 16, 0,  ELL, TAN | N, 49, 40, 10, 16, 0,
    NEXT,
    CAP, TAN, 62, 54, 76, 50, 6,  CAP, TAN, 76, 50, 78, 24, 5,  CAP, TAN | N, 60, 53, 76, 50, 6,
    ELL, TAN, 84, 21, 12, 7, 5,  CAP, TAN, 77, 14, 75, 9, 2,  CAP, TAN | N, 78, 40, 78, 22, 5,
    NEXT,
    ELL, BROWN | N, 25, 22, 8, 5, 0,  ELL, BROWN | N, 49, 22, 8, 5, 0,  ELL, BROWN | N, 79, 14, 5, 2, 0,
    CAP, BLACK | N, 80, 18, 84, 18, 1,  ELL, BLACK | N, 93, 21, 1, 1, 0,  ARC, BLACK | N, 88, 22, 6, 15, 55, 1,
    ELL, BROWN, 17, 92, 6, 3, 0,  ELL, BROWN, 27, 92, 5, 3, 0,  ELL, BROWN, 52, 92, 6, 3, 0,  ELL, BROWN, 62, 92, 5, 3, 0,
    END};

constexpr uint8_t W_DEER[] = {
    ELL, WHITE, 14, 46, 4, 6, 160,
    BOX, BROWN, 26, 56, 5, 36, 1,  BOX, BROWN, 57, 56, 5, 36, 1,  BOX, BROWN, 17, 56, 5, 36, 1,  BOX, BROWN, 48, 56, 5, 36, 1,
    ELL, BROWN, 38, 53, 25, 14, 0,  ELL, CREAM | N, 38, 61, 16, 4, 0,
    NEXT,
    QUAD, BROWN, 48, 48, 62, 28, 74, 32, 62, 60,  ELL, BROWN, 76, 32, 14, 9, 10,  ELL, BROWN, 56, 27, 8, 4, 15,
    NEXT,
    ELL, CREAM | N, 24, 48, 2, 2, 0,  ELL, CREAM | N, 32, 45, 2, 2, 0,  ELL, CREAM | N, 40, 48, 2, 2, 0,
    ELL, CREAM | N, 30, 53, 2, 2, 0,  ELL, CREAM | N, 48, 45, 2, 2, 0,  ELL, CREAM | N, 49, 53, 2, 2, 0,
    NEXT,
    CAP, TAN, 66, 24, 58, 10, 1,  CAP, TAN, 62, 17, 50, 14, 1,  CAP, TAN, 58, 10, 60, 2, 1,
    CAP, TAN, 74, 23, 80, 10, 1,  CAP, TAN, 78, 16, 90, 14, 1,  CAP, TAN, 80, 10, 78, 2, 1,
    NEXT,
    ELL, BLACK | N, 89, 34, 3, 3, 0,  ELL, BLACK | N, 74, 30, 3, 3, 0,  ELL, WHITE | N, 75, 29, 1, 1, 0,
    END};

constexpr uint8_t W_GOAT[] = {
    TRI, WHITE, 18, 46, 6, 34, 22, 38,
    BOX, WHITE, 27, 60, 7, 32, 1,  BOX, WHITE, 58, 60, 7, 32, 1,  BOX, WHITE, 17, 60, 7, 32, 1,  BOX, WHITE, 48, 60, 7, 32, 1,
    BOX, WHITE, 14, 38, 54, 30, 12,
    NEXT,
    QUAD, WHITE, 52, 50, 62, 24, 80, 30, 68, 62,  ELL, WHITE, 78, 34, 16, 10, 15,  QUAD, WHITE | N, 55, 50, 64, 27, 76, 32, 67, 58,
    ELL, WHITE, 60, 34, 9, 4, 160,
    NEXT,
    ARC, TAN, 56, 24, 15, 130, 0, 2,  ARC, TAN, 64, 24, 15, 130, 0, 2,
    NEXT,
    TRI, GREY, 78, 45, 87, 45, 80, 62,
    BOX, DGREY | N, 17, 86, 7, 6, 0,  BOX, DGREY | N, 27, 86, 7, 6, 0,  BOX, DGREY | N, 48, 86, 7, 6, 0,  BOX, DGREY | N, 58, 86, 7, 6, 0,
    ELL, YELLOW | N, 76, 31, 4, 4, 0,  CAP, BLACK | N, 74, 31, 78, 31, 1,  ELL, PINK | N, 92, 39, 2, 2, 0,
    CAP, BLACK | N, 84, 42, 90, 43, 0,
    END};

constexpr uint8_t W_YAK[] = {
    CAP, DBROWN, 10, 40, 6, 58, 3,  ELL, DBROWN, 7, 64, 5, 9, 0,
    BOX, DBROWN, 24, 70, 9, 22, 1,  BOX, DBROWN, 56, 70, 9, 22, 1,  ELL, DBROWN, 40, 46, 32, 24, 0,
    NEXT,
    TRI, BROWN, 10, 54, 22, 54, 14, 84,  TRI, BROWN, 20, 54, 33, 54, 26, 86,  TRI, BROWN, 31, 54, 44, 54, 37, 86,
    TRI, BROWN, 42, 54, 55, 54, 48, 86,  TRI, BROWN, 53, 54, 67, 54, 60, 84,  BOX, BROWN | N, 14, 50, 51, 7, 3,
    NEXT,
    ARC, CREAM, 56, 20, 9, 45, 100, 2,  ARC, CREAM, 90, 20, 9, 170, 45, 2,
    ELL, DBROWN, 73, 40, 17, 19, 0,  ELL, TAN, 73, 53, 11, 8, 0,
    NEXT,
    TRI, BROWN, 60, 24, 72, 20, 66, 40,  TRI, BROWN, 68, 20, 80, 20, 74, 40,  TRI, BROWN, 76, 20, 87, 24, 81, 40,
    ELL, WHITE | N, 64, 42, 4, 4, 0,  ELL, WHITE | N, 83, 42, 4, 4, 0,  ELL, BLACK | N, 64, 43, 2, 2, 0,  ELL, BLACK | N, 83, 43, 2, 2, 0,
    ELL, BLACK | N, 69, 52, 2, 2, 0,  ELL, BLACK | N, 77, 52, 2, 2, 0,
    END};

constexpr uint8_t W_EMU[] = {
    CAP, DGREY, 42, 70, 40, 82, 2,  CAP, DGREY, 40, 82, 44, 93, 2,  CAP, DGREY, 44, 93, 52, 93, 2,
    CAP, DGREY, 30, 70, 28, 82, 2,  CAP, DGREY, 28, 82, 30, 93, 2,  CAP, DGREY, 30, 93, 38, 93, 2,
    NEXT,
    ELL, BROWN, 36, 54, 27, 19, 172,  TRI, DBROWN, 8, 54, 26, 58, 12, 78,  TRI, DBROWN, 18, 58, 36, 60, 24, 80,
    TRI, DBROWN, 30, 60, 48, 60, 38, 80,  ELL, BROWN | N, 36, 53, 25, 16, 172,
    NEXT,
    CAP, SKY, 60, 46, 72, 18, 5,  CAP, BROWN, 56, 50, 62, 40, 6,  ELL, BROWN | N, 48, 52, 12, 10, 0,
    ELL, DBROWN, 74, 14, 10, 8, 0,  TRI, DBROWN, 66, 10, 62, 2, 74, 7,
    NEXT,
    TRI, BLACK, 82, 11, 97, 18, 82, 19,  ELL, ORANGE | N, 76, 14, 4, 4, 0,  ELL, BLACK | N, 77, 14, 2, 2, 0,
    CAP, DBROWN | N, 22, 46, 28, 52, 1,  CAP, DBROWN | N, 34, 44, 40, 50, 1,
    END};

constexpr uint8_t W_RABBIT[] = {
    ELL, WHITE, 76, 84, 7, 7, 0,  ELL, GREY, 50, 78, 22, 18, 0,  ELL, WHITE | N, 50, 82, 12, 12, 0,
    ELL, GREY | M, 35, 94, 12, 4, 0,
    NEXT,
    ELL, GREY | M, 38, 20, 7, 19, 174,  ELL, PINK | N | M, 38, 21, 3, 14, 174,
    ELL, GREY, 50, 48, 22, 18, 0,
    NEXT,
    BOX, WHITE, 46, 60, 8, 8, 1,  CAP, BLACK | N, 50, 60, 50, 67, 0,  ELL, WHITE | N | M, 44, 56, 7, 5, 0,
    TRI, PINK | N, 46, 51, 54, 51, 50, 55,
    NEXT,
    CAP, INK | N | M, 38, 56, 18, 52, 0,  CAP, INK | N | M, 38, 58, 18, 60, 0,
    ELL, BLACK | N | M, 41, 43, 3, 5, 0,  ELL, WHITE | N, 42, 41, 1, 1, 0,  ELL, WHITE | N, 60, 41, 1, 1, 0,
    BLINK,
    ELL, GREY | N | M, 41, 43, 3, 5, 0,  CAP, BLACK | N | M, 40, 44, 42, 44, 1,
    END};

constexpr uint8_t W_MONKEY[] = {
    ARC, BROWN, 78, 68, 12, 130, 60, 3,  CAP, BROWN, 66, 84, 78, 80, 3,
    ELL, BROWN, 46, 78, 19, 17, 0,  ELL, TAN | N, 46, 80, 11, 12, 0,  ELL, TAN, 34, 94, 9, 4, 0,  ELL, TAN, 58, 94, 9, 4, 0,
    NEXT,
    ELL, BROWN, 18, 38, 10, 11, 0,  ELL, TAN | N, 18, 38, 6, 7, 0,  ELL, BROWN, 74, 38, 10, 11, 0,  ELL, TAN | N, 74, 38, 6, 7, 0,
    ELL, BROWN, 46, 34, 26, 25, 0,
    NEXT,
    ELL, TAN | N, 37, 30, 11, 11, 0,  ELL, TAN | N, 55, 30, 11, 11, 0,  ELL, TAN | N, 46, 45, 18, 12, 0,
    NEXT,
    CAP, BROWN, 28, 70, 20, 82, 4,  ARC, YELLOW, 74, 50, 14, 15, 60, 4,  CAP, BROWN, 62, 72, 72, 66, 4,
    ELL, BLACK | N, 38, 31, 4, 5, 0,  ELL, BLACK | N, 54, 31, 4, 5, 0,  ELL, WHITE | N, 39, 29, 1, 1, 0,  ELL, WHITE | N, 55, 29, 1, 1, 0,
    ELL, DBROWN | N, 44, 41, 1, 1, 0,  ELL, DBROWN | N, 48, 41, 1, 1, 0,  ARC, BLACK | N, 46, 42, 10, 12, 78, 1,
    BLINK,
    ELL, TAN | N, 38, 31, 4, 5, 0,  ELL, TAN | N, 54, 31, 4, 5, 0,  CAP, BLACK | N, 36, 32, 40, 32, 1,  CAP, BLACK | N, 52, 32, 56, 32, 1,
    END};

constexpr uint8_t W_OTTER[] = {
    ELL, SKY, 50, 72, 47, 20, 0,  ELL, BLUE | N, 50, 80, 38, 9, 0,
    NEXT,
    ELL, BROWN, 14, 56, 12, 5, 10,  ELL, BROWN, 52, 62, 33, 14, 0,  ELL, TAN | N, 52, 58, 24, 7, 0,
    ELL, DBROWN, 24, 47, 4, 8, 170,  ELL, DBROWN, 34, 46, 4, 8, 5,
    NEXT,
    ELL, BROWN, 64, 32, 5, 5, 0,  ELL, BROWN, 92, 32, 5, 5, 0,  ELL, BROWN, 78, 44, 18, 17, 0,  ELL, CREAM | N, 78, 51, 11, 8, 0,
    NEXT,
    ELL, ORANGE, 50, 43, 9, 8, 0,  CAP, RED | N, 50, 49, 46, 38, 0,  CAP, RED | N, 50, 49, 54, 38, 0,  CAP, RED | N, 50, 49, 50, 37, 0,
    CAP, DBROWN, 40, 54, 44, 47, 3,  CAP, DBROWN, 60, 54, 57, 47, 3,
    NEXT,
    ELL, BLACK | N, 78, 47, 4, 3, 0,  ARC, BLACK | N, 78, 49, 5, 10, 80, 1,  ELL, BLACK | N, 71, 40, 2, 3, 0,  ELL, BLACK | N, 85, 40, 2, 3, 0,
    CAP, WHITE | N, 14, 76, 28, 76, 1,  CAP, WHITE | N, 42, 82, 58, 82, 1,  CAP, WHITE | N, 72, 74, 84, 74, 1,
    END};

constexpr uint8_t W_SEAL[] = {
    ELL, SKY, 50, 90, 45, 7, 0,  ELL, WHITE, 50, 87, 42, 6, 0,
    NEXT,
    ELL, DGREY, 12, 74, 12, 4, 20,  ELL, DGREY, 14, 84, 12, 4, 165,
    ELL, DGREY, 44, 74, 30, 14, 172,  ELL, DGREY, 64, 56, 14, 27, 8,  ELL, DGREY | N, 48, 73, 26, 10, 172,
    NEXT,
    ELL, DGREY, 72, 34, 14, 14, 0,  ELL, DGREY, 48, 85, 14, 4, 10,  ELL, DGREY, 76, 82, 5, 11, 160,  ELL, GREY | N, 70, 62, 6, 14, 8,
    NEXT,
    ELL, RED, 80, 11, 10, 10, 0,  ARC, WHITE | N, 74, 11, 9, 155, 25, 1,  ELL, YELLOW | N, 86, 9, 3, 3, 0,
    NEXT,
    ELL, GREY, 81, 36, 7, 5, 0,  ELL, BLACK | N, 83, 33, 3, 2, 0,  CAP, INK | N, 80, 38, 94, 40, 0,  CAP, INK | N, 80, 39, 92, 45, 0,
    ELL, BLACK | N, 71, 30, 3, 3, 0,  ELL, WHITE | N, 72, 29, 1, 1, 0,
    END};

constexpr uint8_t W_TURTLE[] = {
    ELL, GREEN, 28, 80, 9, 9, 0,  ELL, GREEN, 60, 80, 9, 9, 0,  TRI, GREEN, 4, 76, 20, 64, 20, 74,
    CAP, GREEN, 70, 68, 80, 56, 6,  ELL, GREEN, 82, 50, 14, 12, 0,  CAP, GREEN | N, 70, 68, 80, 56, 6,
    NEXT,
    BOX, DGREEN, 12, 30, 64, 42, 30,  BOX, TAN, 8, 62, 72, 10, 4,
    NEXT,
    QUAD, LIME | N, 35, 36, 53, 36, 58, 46, 30, 46,  QUAD, LIME | N, 30, 49, 58, 49, 55, 58, 33, 58,
    TRI, LIME | N, 27, 46, 31, 35, 19, 44,  TRI, LIME | N, 61, 46, 57, 35, 69, 44,
    QUAD, LIME | N, 17, 48, 27, 49, 30, 58, 15, 58,  QUAD, LIME | N, 71, 48, 61, 49, 58, 58, 73, 58,
    NEXT,
    ELL, WHITE | N, 85, 46, 4, 4, 0,  ELL, BLACK | N, 86, 46, 2, 2, 0,  ARC, BLACK | N, 87, 51, 6, 10, 65, 1,
    BLINK,
    ELL, GREEN | N, 85, 46, 4, 4, 0,  CAP, BLACK | N, 83, 47, 87, 47, 1,
    END};

constexpr uint8_t W_SNAKE[] = {
    CAP, GREEN, 92, 88, 70, 90, 2,  ELL, GREEN, 46, 82, 38, 12, 0,
    NEXT,
    ELL, GREEN, 46, 67, 30, 11, 0,  ELL, GREEN, 46, 54, 21, 9, 0,
    NEXT,
    CAP, GREEN, 46, 50, 38, 34, 6,  CAP, GREEN, 38, 34, 48, 20, 6,  ELL, GREEN, 56, 17, 16, 10, 5,  CAP, GREEN | N, 46, 50, 38, 34, 6,
    CAP, GREEN | N, 38, 34, 48, 20, 6,
    NEXT,
    TRI, YELLOW | N, 14, 80, 22, 80, 18, 88,  TRI, YELLOW | N, 30, 83, 38, 83, 34, 91,  TRI, YELLOW | N, 54, 83, 62, 83, 58, 91,
    TRI, YELLOW | N, 70, 80, 78, 80, 74, 88,  TRI, YELLOW | N, 24, 66, 32, 66, 28, 73,  TRI, YELLOW | N, 42, 68, 50, 68, 46, 75,
    TRI, YELLOW | N, 60, 66, 68, 66, 64, 73,  TRI, YELLOW | N, 42, 55, 50, 55, 46, 61,
    NEXT,
    CAP, RED | N, 72, 19, 84, 21, 1,  CAP, RED | N, 84, 21, 91, 17, 1,  CAP, RED | N, 84, 21, 91, 26, 1,
    ELL, YELLOW | N, 58, 14, 4, 4, 0,  ELL, BLACK | N, 58, 14, 1, 4, 0,
    END};

constexpr uint8_t W_ANT[] = {
    ELL, DRED, 22, 52, 18, 15, 0,  ELL, DRED, 47, 56, 9, 8, 0,  ELL, DRED, 72, 48, 15, 14, 0,
    NEXT,
    CAP, DRED, 42, 62, 30, 72, 1,  CAP, DRED, 30, 72, 24, 90, 1,  CAP, DRED, 47, 64, 46, 76, 1,  CAP, DRED, 46, 76, 42, 90, 1,
    CAP, DRED, 52, 62, 62, 74, 1,  CAP, DRED, 62, 74, 66, 90, 1,
    NEXT,
    CAP, DRED, 70, 35, 66, 20, 1,  CAP, DRED, 66, 20, 76, 10, 1,  CAP, DRED, 78, 36, 82, 22, 1,  CAP, DRED, 82, 22, 93, 16, 1,
    NEXT,
    ELL, RED | N, 17, 45, 7, 4, 165,
    ELL, WHITE | N, 77, 45, 5, 5, 0,  ELL, BLACK | N, 78, 45, 3, 3, 0,  ARC, WHITE | N, 77, 51, 5, 10, 70, 1,
    BLINK,
    ELL, DRED | N, 77, 45, 5, 5, 0,  CAP, WHITE | N, 74, 46, 80, 46, 1,
    END};

constexpr uint8_t W_BUG[] = {
    CAP, BLACK, 28, 34, 14, 26, 1,  CAP, BLACK, 24, 54, 8, 54, 1,  CAP, BLACK, 28, 72, 14, 84, 1,
    CAP, BLACK, 72, 34, 86, 26, 1,  CAP, BLACK, 76, 54, 92, 54, 1,  CAP, BLACK, 72, 72, 86, 84, 1,
    NEXT,
    ELL, BLACK, 50, 25, 17, 14, 0,  ELL, RED, 50, 58, 32, 34, 0,
    NEXT,
    CAP, BLACK | N, 50, 25, 50, 91, 1,  ELL, BLACK | N | M, 35, 46, 6, 6, 0,  ELL, BLACK | N | M, 29, 64, 5, 5, 0,  ELL, BLACK | N | M, 40, 76, 5, 5, 0,
    NEXT,
    CAP, BLACK | M, 43, 12, 36, 4, 1,  ELL, WHITE | N | M, 43, 18, 4, 4, 0,  ELL, BLACK | N | M, 44, 18, 2, 2, 0,
    END};

constexpr uint8_t W_BEE[] = {
    ELL, SKY, 38, 27, 12, 20, 165,  ELL, SKY, 58, 25, 12, 20, 8,
    NEXT,
    TRI, BLACK, 12, 54, 12, 66, 3, 61,  ELL, YELLOW, 44, 60, 34, 22, 0,
    NEXT,
    ELL, BLACK | N, 26, 60, 4, 17, 0,  ELL, BLACK | N, 42, 60, 4, 21, 0,  ELL, BLACK | N, 57, 60, 4, 19, 0,
    NEXT,
    CAP, BLACK, 74, 44, 76, 30, 1,  CAP, BLACK, 82, 46, 90, 34, 1,  ELL, YELLOW, 78, 57, 16, 16, 0,
    ELL, BLACK | N, 75, 54, 3, 4, 0,  ELL, BLACK | N, 86, 54, 3, 4, 0,  ARC, BLACK | N, 80, 58, 6, 10, 80, 1,
    END};

constexpr uint8_t W_MOTH[] = {
    ELL, BROWN | M, 34, 72, 14, 20, 20,
    TRI, TAN | M, 48, 38, 4, 14, 10, 58,  TRI, TAN | M, 48, 38, 10, 58, 48, 62,  TRI, TAN | N | M, 48, 40, 7, 20, 12, 57,
    NEXT,
    ELL, DBROWN | N | M, 21, 38, 8, 8, 0,  ELL, CREAM | N | M, 21, 38, 5, 5, 0,  ELL, BLACK | N | M, 21, 38, 2, 2, 0,
    ELL, CREAM | N | M, 32, 76, 5, 6, 0,
    NEXT,
    ELL, DBROWN, 50, 58, 7, 24, 0,  CAP, TAN | N, 46, 58, 54, 58, 1,  CAP, TAN | N, 46, 66, 54, 66, 1,  CAP, TAN | N, 47, 73, 53, 73, 1,
    ELL, CREAM, 50, 38, 9, 8, 0,
    NEXT,
    CAP, DBROWN | M, 46, 29, 34, 8, 1,  CAP, DBROWN | N | M, 42, 22, 34, 22, 1,  CAP, DBROWN | N | M, 39, 16, 31, 16, 1,
    ELL, BLACK | N | M, 46, 37, 2, 3, 0,
    END};

constexpr uint8_t W_SPIDER[] = {
    CAP, INK | N, 50, 2, 50, 34, 0,
    ELL, PURPLE, 50, 48, 21, 20, 0,
    NEXT,
    CAP, PURPLE | M, 34, 44, 18, 28, 1,  CAP, PURPLE | M, 18, 28, 8, 40, 1,  CAP, PURPLE | M, 31, 52, 14, 46, 1,  CAP, PURPLE | M, 14, 46, 5, 62, 1,
    CAP, PURPLE | M, 33, 60, 18, 62, 1,  CAP, PURPLE | M, 18, 62, 10, 80, 1,  CAP, PURPLE | M, 38, 66, 27, 76, 1,  CAP, PURPLE | M, 27, 76, 26, 92, 1,
    NEXT,
    ELL, PURPLE, 50, 66, 16, 14, 0,
    NEXT,
    ELL, WHITE | N | M, 43, 62, 6, 6, 0,  ELL, BLACK | N | M, 44, 63, 3, 3, 0,  ARC, WHITE | N, 50, 70, 6, 10, 80, 1,
    BLINK,
    ELL, PURPLE | N | M, 43, 62, 6, 6, 0,  CAP, WHITE | N | M, 39, 63, 47, 63, 1,
    END};

constexpr uint8_t W_BAT[] = {
    TRI, DGREY | M, 44, 40, 14, 18, 26, 62,  TRI, DGREY | M, 14, 18, 2, 58, 16, 52,  TRI, DGREY | M, 14, 18, 16, 52, 28, 64,
    TRI, DGREY | M, 44, 40, 28, 64, 46, 66,
    TRI, DGREY | N | M, 45, 41, 14, 20, 27, 62,  TRI, DGREY | N | M, 14, 20, 16, 51, 27, 62,
    NEXT,
    CAP, BLACK | N | M, 14, 20, 16, 50, 0,  CAP, BLACK | N | M, 14, 20, 28, 61, 0,
    NEXT,
    TRI, PURPLE | M, 38, 30, 34, 8, 49, 24,  TRI, PINK | N | M, 40, 25, 37, 14, 45, 23,  ELL, PURPLE, 50, 51, 15, 26, 0,
    ELL, PINK | N, 50, 62, 8, 11, 0,  CAP, PURPLE | M, 46, 77, 46, 82, 1,
    NEXT,
    ELL, YELLOW | N | M, 44, 40, 5, 5, 0,  ELL, BLACK | N | M, 45, 40, 2, 3, 0,  ARC, BLACK | N, 50, 44, 6, 10, 80, 1,
    TRI, WHITE | N | M, 45, 49, 48, 50, 46, 54,
    BLINK,
    ELL, PURPLE | N | M, 44, 40, 5, 5, 0,  CAP, BLACK | N | M, 41, 41, 47, 41, 1,
    END};

constexpr uint8_t W_ROBIN[] = {
    CAP, DBROWN, 6, 88, 94, 84, 2,  ELL, GREEN, 88, 78, 8, 4, 165,
    CAP, DBROWN, 46, 76, 44, 85, 1,  CAP, DBROWN, 56, 76, 56, 84, 1,
    NEXT,
    QUAD, BROWN, 26, 58, 4, 62, 6, 74, 32, 72,  ELL, BROWN, 48, 56, 27, 23, 10,  ELL, BROWN, 64, 30, 18, 17, 0,
    ELL, BROWN | N, 52, 46, 20, 18, 0,
    NEXT,
    ELL, WHITE | N, 50, 70, 16, 7, 10,  ELL, RED, 67, 49, 14, 20, 15,  ELL, RED | N, 71, 36, 10, 10, 0,
    NEXT,
    ELL, DBROWN, 38, 56, 19, 11, 15,
    NEXT,
    TRI, GOLD, 81, 26, 95, 31, 81, 35,  ELL, BLACK | N, 70, 26, 3, 4, 0,  ELL, WHITE | N, 71, 25, 1, 1, 0,
    END};

constexpr uint8_t W_EAGLE[] = {
    QUAD, WHITE, 42, 70, 58, 70, 66, 92, 34, 92,
    TRI, DBROWN | M, 40, 36, 2, 10, 8, 34,  TRI, DBROWN | M, 40, 40, 6, 32, 14, 52,  TRI, DBROWN | M, 40, 46, 14, 50, 26, 66,
    TRI, BROWN | N | M, 41, 38, 6, 16, 12, 36,  TRI, BROWN | N | M, 41, 44, 14, 40, 22, 56,
    NEXT,
    ELL, DBROWN, 50, 54, 17, 24, 0,  ARC, BROWN | N, 50, 52, 6, 5, 85, 1,  ARC, BROWN | N | M, 43, 62, 4, 5, 85, 1,
    CAP, YELLOW | M, 43, 76, 41, 84, 2,
    NEXT,
    ELL, WHITE, 50, 26, 15, 16, 0,  TRI, WHITE, 38, 34, 62, 34, 50, 48,  ELL, WHITE | N, 50, 28, 14, 14, 0,
    NEXT,
    QUAD, YELLOW, 44, 26, 56, 26, 54, 36, 50, 42,
    ELL, BLACK | N | M, 42, 23, 2, 3, 0,  CAP, BLACK | N | M, 37, 18, 45, 21, 1,
    END};

constexpr uint8_t W_GOOSE[] = {
    CAP, ORANGE, 38, 76, 38, 91, 2,  CAP, ORANGE, 38, 92, 47, 92, 2,  CAP, ORANGE, 52, 76, 52, 91, 2,  CAP, ORANGE, 52, 92, 61, 92, 2,
    TRI, GREY, 20, 56, 2, 44, 18, 70,  ELL, GREY, 42, 62, 29, 18, 172,
    NEXT,
    CAP, GREY, 63, 54, 68, 24, 6,  ELL, GREY | N, 56, 58, 14, 12, 0,  ELL, GREY, 72, 17, 12, 10, 0,  CAP, GREY | N, 65, 44, 68, 24, 6,
    NEXT,
    ELL, WHITE | N, 48, 72, 18, 6, 172,  ELL, DGREY, 34, 58, 21, 10, 5,
    CAP, WHITE | N, 22, 58, 34, 61, 1,  CAP, WHITE | N, 28, 53, 42, 57, 1,
    NEXT,
    TRI, ORANGE, 83, 12, 98, 21, 82, 23,  ELL, BLACK | N, 75, 14, 2, 3, 0,
    END};

constexpr uint8_t W_PARROT[] = {
    CAP, BROWN, 14, 76, 92, 76, 3,  QUAD, RED, 34, 66, 48, 68, 32, 97, 22, 95,  CAP, BLUE | N, 40, 72, 29, 92, 2,
    NEXT,
    ELL, RED, 50, 48, 19, 27, 10,  ELL, RED, 60, 24, 17, 17, 0,  ELL, RED | N, 55, 38, 14, 16, 0,
    NEXT,
    ELL, BLUE, 38, 54, 11, 23, 15,  ELL, GREEN | N, 40, 46, 9, 12, 15,  ELL, YELLOW | N, 42, 39, 7, 7, 0,
    NEXT,
    ELL, WHITE | N, 66, 24, 8, 9, 0,  ARC, GOLD, 74, 34, 8, 130, 15, 4,  TRI, DGREY, 72, 36, 78, 36, 75, 42,
    ELL, BLACK | N, 65, 21, 3, 3, 0,  CAP, DGREY, 52, 74, 52, 79, 2,  CAP, DGREY, 60, 74, 60, 79, 2,
    BLINK,
    ELL, WHITE | N, 65, 21, 3, 3, 0,  CAP, BLACK | N, 63, 22, 67, 22, 0,
    END};

constexpr uint8_t W_HEN[] = {
    ELL, GOLD, 48, 90, 34, 7, 0,
    NEXT,
    TRI, WHITE, 24, 60, 4, 28, 30, 38,  TRI, WHITE, 26, 56, 18, 20, 40, 42,  ELL, WHITE, 46, 64, 30, 22, 0,
    QUAD, WHITE, 52, 52, 60, 22, 78, 26, 74, 66,  ELL, WHITE | N, 50, 62, 24, 18, 0,
    NEXT,
    ELL, RED, 61, 14, 5, 6, 0,  ELL, RED, 69, 10, 5, 6, 0,  ELL, RED, 77, 14, 5, 6, 0,  ELL, WHITE, 69, 27, 14, 12, 0,
    ELL, WHITE | N, 66, 38, 9, 10, 0,
    NEXT,
    ELL, CREAM, 38, 62, 17, 10, 10,  ARC, TAN | N, 34, 60, 6, 10, 80, 1,  ARC, TAN | N, 44, 64, 6, 10, 80, 1,
    CAP, DBROWN | N, 20, 88, 34, 84, 1,  CAP, DBROWN | N, 28, 93, 44, 88, 1,  CAP, DBROWN | N, 50, 88, 68, 93, 1,
    NEXT,
    ELL, RED, 80, 42, 3, 6, 0,  TRI, ORANGE, 80, 23, 95, 29, 80, 34,  ELL, BLACK | N, 73, 25, 3, 3, 0,
    END};

constexpr uint8_t W_DUCK[] = {
    ELL, SKY, 50, 84, 46, 10, 0,
    NEXT,
    TRI, YELLOW, 18, 58, 5, 42, 30, 50,  ELL, YELLOW, 44, 66, 30, 18, 0,  ELL, YELLOW, 66, 32, 19, 18, 0,
    ELL, YELLOW | N, 56, 54, 14, 14, 0,
    NEXT,
    ELL, GOLD, 38, 64, 16, 9, 10,
    CAP, BLUE | N, 12, 84, 28, 84, 1,  CAP, BLUE | N, 40, 88, 60, 88, 1,  CAP, BLUE | N, 70, 82, 86, 82, 1,
    NEXT,
    ELL, ORANGE, 88, 38, 10, 4, 5,  ELL, ORANGE, 87, 33, 10, 4, 175,  ELL, BLACK | N, 72, 27, 3, 4, 0,  ELL, WHITE | N, 73, 25, 1, 1, 0,
    END};

constexpr uint8_t W_SWAN[] = {
    ELL, BLUE, 48, 86, 46, 9, 0,
    NEXT,
    TRI, WHITE, 22, 62, 4, 40, 34, 52,  ELL, WHITE, 40, 70, 30, 16, 0,
    NEXT,
    ARC, WHITE, 70, 50, 14, 45, 90, 5,  ARC, WHITE, 70, 36, 14, 90, 165, 5,  ELL, WHITE | N, 56, 66, 14, 9, 0,
    CAP, WHITE | N, 56, 50, 56, 36, 5,  ELL, WHITE, 78, 25, 9, 7, 10,  ELL, WHITE | N, 74, 24, 7, 5, 0,
    NEXT,
    ELL, WHITE, 32, 58, 20, 11, 165,  ARC, GREY | N, 30, 56, 8, 10, 75, 1,  ARC, GREY | N, 40, 53, 8, 10, 75, 1,
    CAP, SKY | N, 12, 86, 28, 86, 1,  CAP, SKY | N, 44, 90, 62, 90, 1,  CAP, SKY | N, 72, 84, 86, 84, 1,
    NEXT,
    TRI, ORANGE, 86, 26, 97, 36, 83, 32,  TRI, BLACK, 80, 21, 88, 27, 83, 31,  ELL, BLACK | N, 77, 23, 1, 2, 0,
    END};

}  // namespace WordPictures
