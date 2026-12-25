// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

/* The outlines PanelArt::drawPicture() fills (HostPictureArt.cpp), each
 * written by the generator that made the same picture's one-bit mask, in
 * that mask's own coordinates: tools/gen_chess_sprites.py writes
 * HostChessArt.cpp, tools/gen_body_art.py HostBodyArt.cpp. Never typed in. */
namespace HostPictureArt {

/* Fixed point: this many steps to one mask pixel (tools/host_shape_art.py). */
constexpr int UNIT = 32;

struct Shape {
    const int16_t* xy;      // x, y pairs, every outline one after another
    const uint16_t* ends;   // where each outline ends, in points
    uint16_t outlines;
    uint16_t unitsW;        // the mask's size, in UNITs
    uint16_t unitsH;
    bool mirror;            // the mask is symmetrical: average with the mirror
};

}   // namespace HostPictureArt

/* Indexed by piece kind - 1, as ChessSprites::MASK is. */
extern const HostPictureArt::Shape CHESS_SHAPES[6];
extern const HostPictureArt::Shape BODY_SHAPE[1];
/* The organs' silhouettes, in HumanBodyArt::Organ's order, then the folds
 * of those that have them; ORGAN_FOLDS says which, or -1. */
extern const HostPictureArt::Shape ORGAN_SHAPES[];
extern const int8_t ORGAN_FOLDS[];
extern const uint8_t ORGAN_SHAPES_PARTS;
/* The bones, in HumanBodyArt::Bone's order, then their shading, likewise. */
extern const HostPictureArt::Shape BONE_SHAPES[];
extern const int8_t BONE_FOLDS[];
extern const uint8_t BONE_SHAPES_PARTS;
