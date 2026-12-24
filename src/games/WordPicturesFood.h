// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/* Word Search's pictures: things to eat and drink. */

#include "WordPictures.h"

namespace WordPictures {

constexpr uint8_t W_APPLE[] = {
    ELL, RED | M, 36, 58, 24, 30, 175,  ELL, RED | N, 50, 59, 24, 25, 0,
    NEXT,
    ELL, DRED | N, 50, 34, 9, 4, 0,  CAP, BROWN, 50, 34, 54, 14, 2,
    NEXT,
    ELL, GREEN, 69, 17, 14, 7, 168,  CAP, DGREEN | N, 60, 21, 77, 13, 0,
    NEXT,
    ELL, WHITE | N, 26, 48, 4, 10, 8,
    END};

constexpr uint8_t W_PEAR[] = {
    ELL, LIME, 50, 66, 27, 26, 0,  ELL, LIME, 50, 38, 15, 20, 0,  ELL, LIME | N, 50, 56, 20, 28, 0,
    NEXT,
    CAP, BROWN, 50, 20, 54, 7, 2,
    NEXT,
    ELL, GREEN, 66, 14, 12, 6, 170,  CAP, DGREEN | N, 58, 16, 74, 12, 0,
    NEXT,
    ELL, WHITE | N, 34, 60, 4, 10, 10,  ELL, GREEN | N, 60, 74, 1, 1, 0,  ELL, GREEN | N, 66, 66, 1, 1, 0,  ELL, GREEN | N, 58, 62, 1, 1, 0,
    END};

constexpr uint8_t W_LIME[] = {
    ELL, GREEN, 36, 40, 27, 24, 170,  ELL, GREEN, 60, 22, 6, 4, 160,  ELL, GREEN | N, 38, 39, 24, 21, 170,  ELL, LIME | N, 26, 32, 7, 4, 160,
    NEXT,
    ELL, DGREEN, 64, 64, 28, 28, 0,  ELL, CREAM | N, 64, 64, 25, 25, 0,
    NEXT,
    TRI, LIME, 64, 60, 55, 43, 73, 43,  TRI, LIME, 68, 62, 78, 46, 86, 62,  TRI, LIME, 68, 66, 86, 67, 78, 82,
    TRI, LIME, 64, 68, 55, 85, 73, 85,  TRI, LIME, 60, 62, 50, 46, 42, 62,  TRI, LIME, 60, 66, 42, 67, 50, 82,
    NEXT,
    ELL, SKY, 18, 80, 4, 6, 0,  ELL, SKY, 28, 90, 3, 5, 0,
    END};

constexpr uint8_t W_PLUM[] = {
    ELL, PURPLE, 50, 58, 32, 34, 0,
    NEXT,
    ARC, NAVY | N, 74, 54, 28, 70, 110, 1,
    NEXT,
    CAP, BROWN, 50, 26, 47, 10, 2,  ELL, GREEN, 63, 13, 14, 6, 170,  CAP, DGREEN | N, 54, 16, 72, 11, 0,
    NEXT,
    ELL, WHITE | N, 32, 46, 4, 9, 10,  ELL, PINK | N, 70, 72, 6, 9, 20,
    END};

constexpr uint8_t W_FIG[] = {
    ELL, PURPLE, 38, 66, 25, 25, 0,  TRI, PURPLE, 20, 48, 56, 48, 40, 12,  CAP, GREEN, 40, 14, 42, 6, 2,  ELL, PURPLE | N, 38, 62, 22, 25, 0,
    NEXT,
    CAP, PINK | N, 30, 44, 24, 64, 0,  CAP, PINK | N, 39, 36, 38, 82, 0,  CAP, PINK | N, 48, 44, 52, 64, 0,
    NEXT,
    ELL, GREEN, 72, 74, 20, 20, 0,  TRI, GREEN, 58, 60, 86, 60, 72, 38,  ELL, GREEN | N, 72, 72, 18, 20, 0,  ELL, CREAM | N, 72, 74, 17, 17, 0,
    NEXT,
    ELL, RED | N, 72, 74, 12, 12, 0,  ELL, CREAM | N, 68, 70, 1, 2, 0,  ELL, CREAM | N, 76, 70, 1, 2, 0,
    ELL, CREAM | N, 66, 78, 1, 2, 0,  ELL, CREAM | N, 78, 78, 1, 2, 0,  ELL, CREAM | N, 72, 80, 1, 2, 0,
    END};

constexpr uint8_t W_GRAPE[] = {
    CAP, BROWN, 50, 26, 54, 6, 2,  ELL, GREEN, 32, 16, 16, 10, 10,  ELL, GREEN, 72, 18, 14, 9, 168,
    NEXT,
    ELL, PURPLE, 24, 38, 11, 11, 0,  ELL, PURPLE, 42, 38, 11, 11, 0,  ELL, PURPLE, 60, 38, 11, 11, 0,  ELL, PURPLE, 78, 38, 11, 11, 0,
    NEXT,
    ELL, PURPLE, 33, 53, 11, 11, 0,  ELL, PURPLE, 51, 53, 11, 11, 0,  ELL, PURPLE, 69, 53, 11, 11, 0,
    NEXT,
    ELL, PURPLE, 42, 68, 11, 11, 0,  ELL, PURPLE, 60, 68, 11, 11, 0,  ELL, PURPLE, 51, 83, 11, 11, 0,
    NEXT,
    ELL, WHITE | N, 20, 34, 2, 2, 0,  ELL, WHITE | N, 38, 34, 2, 2, 0,  ELL, WHITE | N, 56, 34, 2, 2, 0,  ELL, WHITE | N, 74, 34, 2, 2, 0,
    ELL, WHITE | N, 47, 49, 2, 2, 0,  ELL, WHITE | N, 38, 64, 2, 2, 0,  ELL, WHITE | N, 47, 79, 2, 2, 0,
    END};

constexpr uint8_t W_LEMON[] = {
    ELL, YELLOW, 84, 40, 9, 6, 165,  ELL, YELLOW, 14, 62, 8, 6, 165,  ELL, YELLOW, 48, 52, 36, 25, 170,  ELL, YELLOW | N, 78, 42, 10, 5, 165,
    ELL, YELLOW | N, 20, 60, 10, 5, 165,
    NEXT,
    ELL, GREEN, 78, 22, 15, 7, 165,  CAP, DGREEN | N, 68, 27, 88, 17, 0,
    NEXT,
    ELL, WHITE | N, 34, 42, 9, 4, 165,
    ELL, GOLD | N, 52, 66, 1, 1, 0,  ELL, GOLD | N, 62, 58, 1, 1, 0,  ELL, GOLD | N, 40, 64, 1, 1, 0,  ELL, GOLD | N, 58, 48, 1, 1, 0,
    END};

constexpr uint8_t W_MANGO[] = {
    ELL, ORANGE, 48, 58, 34, 28, 160,  ELL, YELLOW | N, 40, 64, 22, 16, 160,  ELL, RED | N, 66, 44, 11, 9, 160,
    NEXT,
    CAP, BROWN, 72, 28, 76, 14, 2,
    NEXT,
    ELL, GREEN, 54, 16, 22, 7, 5,  CAP, DGREEN | N, 36, 14, 72, 19, 0,
    NEXT,
    ELL, WHITE | N, 30, 56, 4, 8, 20,
    END};

constexpr uint8_t W_ORANGE[] = {
    ELL, ORANGE, 50, 58, 34, 34, 0,
    NEXT,
    ELL, DGREEN | N, 50, 28, 6, 3, 0,  CAP, BROWN, 50, 27, 50, 18, 2,  ELL, GREEN, 67, 16, 15, 7, 168,  CAP, DGREEN | N, 56, 20, 78, 12, 0,
    NEXT,
    ELL, CREAM | N, 34, 44, 5, 8, 20,
    ELL, RED | N, 58, 52, 1, 1, 0,  ELL, RED | N, 68, 62, 1, 1, 0,  ELL, RED | N, 52, 68, 1, 1, 0,  ELL, RED | N, 62, 78, 1, 1, 0,
    ELL, RED | N, 40, 78, 1, 1, 0,  ELL, RED | N, 36, 64, 1, 1, 0,  ELL, RED | N, 72, 48, 1, 1, 0,
    END};

constexpr uint8_t W_TOMATO[] = {
    ELL, RED | M, 34, 60, 24, 28, 0,  ELL, RED, 50, 60, 28, 30, 0,  ELL, RED | N, 50, 60, 38, 24, 0,
    NEXT,
    TRI, GREEN, 46, 30, 54, 30, 24, 40,  TRI, GREEN, 46, 30, 54, 30, 76, 40,  TRI, GREEN, 44, 28, 56, 28, 50, 52,
    TRI, GREEN, 48, 32, 52, 26, 30, 18,  TRI, GREEN, 48, 26, 52, 32, 70, 18,  ELL, GREEN | N, 50, 30, 6, 4, 0,
    NEXT,
    CAP, DGREEN, 50, 28, 54, 12, 2,
    NEXT,
    ELL, WHITE | N, 24, 54, 4, 8, 10,
    END};

constexpr uint8_t W_BANANA[] = {
    ARC, YELLOW, 50, 20, 46, 14, 74, 10,  ARC, YELLOW, 50, 24, 46, 24, 64, 10,  ARC, YELLOW | N, 50, 20, 46, 14, 74, 10,
    NEXT,
    ARC, GOLD | N, 50, 18, 52, 14, 74, 1,
    NEXT,
    CAP, BROWN, 92, 42, 94, 32, 3,  CAP, DBROWN | N, 7, 41, 9, 45, 3,
    NEXT,
    CAP, BROWN | N, 40, 70, 44, 71, 1,  CAP, BROWN | N, 56, 74, 58, 74, 1,  CAP, BROWN | N, 66, 64, 70, 62, 1,
    END};

constexpr uint8_t W_EGG[] = {
    ELL, GREY | N, 50, 91, 26, 4, 0,  ELL, CREAM, 50, 60, 27, 30, 0,  ELL, CREAM, 50, 48, 21, 34, 0,  ELL, CREAM | N, 50, 58, 26, 30, 0,  ELL, CREAM | N, 50, 42, 21, 28, 0,
    NEXT,
    ELL, TAN | N, 58, 74, 3, 2, 0,  ELL, TAN | N, 66, 62, 2, 2, 0,  ELL, TAN | N, 40, 78, 2, 2, 0,  ELL, TAN | N, 60, 38, 2, 2, 0,  ELL, TAN | N, 48, 60, 2, 2, 0,
    NEXT,
    ELL, WHITE | N, 38, 40, 5, 10, 8,
    END};

constexpr uint8_t W_PEANUT[] = {
    ELL, TAN, 34, 66, 24, 20, 155,  ELL, TAN, 64, 36, 21, 18, 155,  CAP, TAN | N, 40, 60, 60, 40, 14,
    NEXT,
    ARC, BROWN | N, 80, 86, 50, 98, 122, 1,  ARC, BROWN | N, 26, 20, 50, 10, 35, 1,  CAP, BROWN | N, 26, 72, 70, 30, 1,
    NEXT,
    CAP, BROWN | N, 24, 60, 30, 66, 0,  CAP, BROWN | N, 34, 50, 40, 57, 0,  CAP, BROWN | N, 56, 32, 62, 38, 0,  CAP, BROWN | N, 64, 23, 71, 30, 0,
    CAP, BROWN | N, 34, 66, 41, 74, 0,  CAP, BROWN | N, 44, 56, 50, 64, 0,  CAP, BROWN | N, 64, 38, 71, 46, 0,
    NEXT,
    ELL, DSKIN, 76, 78, 10, 8, 160,  ELL, DSKIN, 88, 64, 8, 7, 160,  ELL, WHITE | N, 72, 74, 2, 1, 160,
    END};

constexpr uint8_t W_NUT[] = {
    TRI, BROWN, 24, 46, 76, 46, 50, 92,  ELL, BROWN, 50, 58, 27, 28, 0,  TRI, BROWN | N, 26, 58, 74, 58, 50, 90,
    NEXT,
    ELL, DBROWN, 50, 38, 33, 16, 0,
    NEXT,
    CAP, DBROWN, 50, 24, 55, 8, 3,
    NEXT,
    CAP, BROWN | N, 30, 30, 42, 46, 0,  CAP, BROWN | N, 44, 26, 58, 48, 0,  CAP, BROWN | N, 60, 26, 72, 44, 0,
    CAP, BROWN | N, 70, 30, 58, 46, 0,  CAP, BROWN | N, 56, 26, 42, 48, 0,  CAP, BROWN | N, 40, 26, 28, 44, 0,
    ELL, TAN | N, 36, 64, 4, 8, 170,
    END};

constexpr uint8_t W_HONEY[] = {
    BOX, GOLD, 22, 32, 56, 60, 16,  BOX, YELLOW | N, 26, 46, 8, 32, 4,
    NEXT,
    BOX, CREAM, 18, 24, 64, 14, 5,
    NEXT,
    ELL, WHITE, 50, 64, 20, 15, 0,  ELL, YELLOW | N, 48, 66, 10, 7, 0,  CAP, BLACK | N, 46, 61, 46, 71, 1,  CAP, BLACK | N, 52, 61, 52, 71, 1,
    ELL, SKY | N, 46, 57, 4, 4, 0,  ELL, SKY | N, 53, 57, 4, 4, 0,  ELL, BLACK | N, 60, 66, 3, 3, 0,
    NEXT,
    CAP, BROWN, 62, 26, 78, 6, 2,  ELL, BROWN, 58, 26, 9, 7, 155,  CAP, GOLD | N, 70, 36, 70, 44, 3,
    END};

constexpr uint8_t W_CAKE[] = {
    ELL, SKY, 50, 88, 44, 7, 0,  BOX, TAN, 18, 50, 64, 38, 5,
    NEXT,
    BOX, PINK, 16, 44, 68, 12, 6,  ELL, PINK | N, 26, 58, 6, 8, 0,  ELL, PINK | N, 44, 60, 6, 9, 0,  ELL, PINK | N, 60, 57, 6, 8, 0,  ELL, PINK | N, 75, 60, 6, 9, 0,
    BOX, RED | N, 19, 74, 62, 4, 0,
    NEXT,
    BOX, BLUE, 32, 24, 5, 20, 0,  BOX, YELLOW, 48, 24, 5, 20, 0,  BOX, GREEN, 64, 24, 5, 20, 0,
    NEXT,
    ELL, ORANGE, 34, 15, 4, 7, 0,  ELL, ORANGE, 50, 15, 4, 7, 0,  ELL, ORANGE, 66, 15, 4, 7, 0,
    ELL, YELLOW | N, 34, 17, 2, 4, 0,  ELL, YELLOW | N, 50, 17, 2, 4, 0,  ELL, YELLOW | N, 66, 17, 2, 4, 0,
    END};

constexpr uint8_t W_MILK[] = {
    BOX, WHITE, 24, 38, 44, 54, 2,  QUAD, SKY, 24, 38, 34, 20, 58, 20, 68, 38,  BOX, SKY, 34, 10, 24, 10, 1,
    NEXT,
    BOX, BLUE | N, 25, 76, 42, 15, 0,  CAP, GREY | N, 46, 11, 46, 19, 0,
    NEXT,
    ELL, WHITE, 46, 56, 9, 8, 0,  ELL, BLACK | N, 40, 53, 4, 4, 0,  ELL, PINK, 46, 62, 8, 5, 0,  ELL, BLACK, 33, 52, 4, 2, 10,  ELL, BLACK, 59, 52, 4, 2, 170,
    ELL, BLACK | N, 50, 54, 1, 1, 0,
    NEXT,
    QUAD, SKY, 72, 58, 94, 58, 91, 92, 75, 92,  QUAD, WHITE | N, 74, 68, 92, 68, 90, 91, 76, 91,
    END};

constexpr uint8_t W_JAM[] = {
    BOX, RED, 22, 32, 56, 58, 12,
    NEXT,
    QUAD, WHITE, 18, 14, 82, 14, 88, 36, 12, 36,  BOX, RED | N, 26, 14, 8, 21, 0,  BOX, RED | N, 46, 14, 8, 21, 0,  BOX, RED | N, 66, 14, 8, 21, 0,
    BOX, RED | N, 15, 22, 70, 6, 0,
    NEXT,
    BOX, CREAM, 30, 48, 40, 32, 4,
    NEXT,
    ELL, RED, 50, 65, 9, 11, 0,  TRI, GREEN | N, 42, 56, 58, 56, 50, 62,  CAP, GREEN | N, 50, 56, 50, 52, 1,
    ELL, YELLOW | N, 46, 65, 1, 1, 0,  ELL, YELLOW | N, 54, 65, 1, 1, 0,  ELL, YELLOW | N, 50, 71, 1, 1, 0,
    END};

constexpr uint8_t W_JAR[] = {
    BOX, SKY, 22, 28, 56, 64, 14,
    NEXT,
    BOX, GREY, 26, 14, 48, 14, 3,  CAP, DGREY | N, 34, 18, 34, 24, 1,  CAP, DGREY | N, 44, 18, 44, 24, 1,  CAP, DGREY | N, 55, 18, 55, 24, 1,  CAP, DGREY | N, 66, 18, 66, 24, 1,
    NEXT,
    ELL, RED, 36, 80, 8, 8, 0,  ELL, YELLOW, 52, 81, 8, 8, 0,  ELL, GREEN, 66, 78, 8, 8, 0,
    NEXT,
    ELL, PURPLE, 42, 66, 8, 8, 0,  ELL, ORANGE, 59, 65, 8, 8, 0,  ELL, PINK, 48, 52, 8, 8, 0,
    CAP, WHITE | N, 30, 42, 30, 62, 2,
    END};

constexpr uint8_t W_CUP[] = {
    ARC, BLUE, 72, 56, 14, 140, 45, 4,
    QUAD, BLUE, 16, 38, 72, 38, 64, 88, 24, 88,
    NEXT,
    ELL, BLUE, 44, 38, 28, 8, 0,  ELL, BROWN | N, 44, 39, 24, 5, 0,
    NEXT,
    ELL, YELLOW | N, 42, 66, 5, 5, 0,  ELL, WHITE | N, 42, 57, 4, 4, 0,  ELL, WHITE | N, 42, 75, 4, 4, 0,  ELL, WHITE | N, 33, 66, 4, 4, 0,  ELL, WHITE | N, 51, 66, 4, 4, 0,
    NEXT,
    CAP, GREY | N, 32, 24, 36, 17, 1,  CAP, GREY | N, 36, 17, 32, 9, 1,  CAP, GREY | N, 52, 24, 56, 17, 1,  CAP, GREY | N, 56, 17, 52, 9, 1,
    END};

constexpr uint8_t W_RICE[] = {
    ELL, WHITE, 50, 42, 34, 24, 0,
    NEXT,
    ELL, RED, 50, 54, 42, 38, 0,  BOX, GROUND | N, 4, 10, 92, 44, 0,  ELL, WHITE, 50, 38, 34, 18, 0,  BOX, RED, 8, 50, 84, 8, 3,  BOX, RED, 36, 88, 28, 6, 1,
    NEXT,
    ELL, GREY | N, 34, 40, 4, 2, 10,  ELL, GREY | N, 48, 32, 4, 2, 165,  ELL, GREY | N, 62, 38, 4, 2, 20,  ELL, GREY | N, 46, 44, 4, 2, 0,
    ELL, GREY | N, 70, 45, 4, 2, 165,  ELL, GREY | N, 28, 46, 3, 2, 165,
    NEXT,
    CAP, BROWN, 64, 34, 88, 6, 1,  CAP, BROWN, 72, 38, 96, 12, 1,  ARC, YELLOW | N, 30, 68, 6, 20, 90, 1,  ARC, YELLOW | N, 50, 70, 6, 20, 90, 1,  ARC, YELLOW | N, 70, 68, 6, 20, 90, 1,
    END};

constexpr uint8_t W_PAN[] = {
    CAP, DBROWN, 66, 40, 92, 14, 4,
    NEXT,
    ELL, DGREY, 42, 60, 36, 32, 0,  ELL, BLACK | N, 42, 60, 30, 26, 0,
    NEXT,
    ELL, WHITE | N, 40, 62, 21, 16, 0,  ELL, WHITE | N, 30, 54, 10, 9, 0,  ELL, WHITE | N, 54, 68, 10, 8, 0,
    NEXT,
    ELL, YELLOW, 40, 60, 9, 9, 0,  ELL, WHITE | N, 37, 57, 2, 2, 0,
    END};

constexpr uint8_t W_BREAD[] = {
    BOX, BROWN, 12, 44, 72, 42, 6,  ELL, BROWN, 26, 42, 17, 15, 0,  ELL, BROWN, 48, 40, 18, 15, 0,  ELL, BROWN, 70, 42, 17, 15, 0,  BOX, BROWN | N, 14, 42, 68, 36, 6,
    NEXT,
    CAP, TAN | N, 26, 34, 32, 46, 2,  CAP, TAN | N, 46, 32, 52, 44, 2,  CAP, TAN | N, 66, 34, 72, 46, 2,
    NEXT,
    BOX, BROWN, 60, 60, 32, 32, 5,  ELL, BROWN, 68, 60, 11, 9, 0,  ELL, BROWN, 84, 60, 11, 9, 0,  BOX, BROWN | N, 62, 60, 28, 22, 4,
    NEXT,
    BOX, CREAM | N, 64, 63, 24, 25, 3,  ELL, CREAM | N, 69, 62, 7, 5, 0,  ELL, CREAM | N, 83, 62, 7, 5, 0,
    END};

constexpr uint8_t W_PLATE[] = {
    ELL, WHITE, 50, 52, 30, 30, 0,
    NEXT,
    ELL, SKY | N, 50, 52, 25, 25, 0,  ELL, WHITE | N, 50, 52, 21, 21, 0,
    NEXT,
    CAP, GREY, 10, 46, 10, 84, 2,  BOX, GREY, 4, 34, 12, 8, 2,  CAP, GREY, 5, 20, 5, 35, 1,  CAP, GREY, 10, 20, 10, 35, 1,  CAP, GREY, 15, 20, 15, 35, 1,
    NEXT,
    CAP, GREY, 90, 56, 90, 84, 2,  BOX, GREY, 86, 18, 9, 38, 4,
    END};

constexpr uint8_t W_CORN[] = {
    CAP, GREEN, 50, 84, 50, 95, 3,  ELL, YELLOW, 50, 44, 18, 39, 0,
    NEXT,
    CAP, GOLD | N, 40, 14, 40, 76, 0,  CAP, GOLD | N, 50, 7, 50, 80, 0,  CAP, GOLD | N, 60, 14, 60, 76, 0,
    CAP, GOLD | N, 38, 18, 62, 18, 0,  CAP, GOLD | N, 34, 28, 66, 28, 0,  CAP, GOLD | N, 33, 38, 67, 38, 0,  CAP, GOLD | N, 33, 48, 67, 48, 0,
    CAP, GOLD | N, 34, 58, 66, 58, 0,
    NEXT,
    ELL, GREEN, 30, 64, 10, 28, 170,  ELL, GREEN, 70, 64, 10, 28, 10,
    NEXT,
    ELL, LIME, 50, 78, 12, 16, 0,  CAP, DGREEN | N, 28, 46, 34, 84, 0,  CAP, DGREEN | N, 72, 46, 66, 84, 0,  CAP, DGREEN | N, 50, 66, 50, 90, 0,
    END};

constexpr uint8_t W_CARROT[] = {
    TRI, ORANGE, 30, 38, 70, 38, 50, 95,  ELL, ORANGE, 50, 38, 20, 9, 0,  TRI, ORANGE | N, 31, 40, 69, 40, 50, 94,
    NEXT,
    CAP, RED | N, 34, 48, 44, 49, 1,  CAP, RED | N, 54, 58, 62, 57, 1,  CAP, RED | N, 42, 68, 48, 69, 1,  CAP, RED | N, 50, 80, 54, 79, 1,
    NEXT,
    ELL, GREEN, 34, 20, 7, 17, 165,  ELL, GREEN, 66, 20, 7, 17, 15,  ELL, GREEN, 50, 17, 8, 18, 0,
    NEXT,
    CAP, LIME | N, 50, 8, 50, 30, 0,  CAP, LIME | N, 30, 12, 38, 28, 0,  CAP, LIME | N, 70, 12, 62, 28, 0,
    END};

}  // namespace WordPictures
