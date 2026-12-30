// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "HumanBodyFigure.h"

#include "ui/PanelArt.h"
#include "ui/Ui.h"

namespace HumanBodyFigure {
namespace {
constexpr int16_t MIRROR = HumanBodyArt::W - 1;

/* One row of the figure, grown by `grow` (0..2) pixels each way, into
 * `out`: element x+2 is column x, from -2 to W+1 (W+4 of them -- wider than
 * any machine word, so a byte each). The mask holds the left half; the
 * right is its mirror. */
constexpr int16_t ROW_CELLS = HumanBodyArt::W + 4;

void bodyRow(int16_t y, int16_t grow, uint8_t (&out)[ROW_CELLS]) {
    constexpr int16_t HALF = HumanBodyArt::W / 2;
    uint8_t row[ROW_CELLS] = {};
    for (int16_t yy = static_cast<int16_t>(y - grow); yy <= y + grow; ++yy) {
        if (yy < 0 || yy >= HumanBodyArt::H) continue;
        const uint8_t* bytes = HumanBodyArt::MASK[yy];
        for (int16_t x = 0; x < HALF; ++x) {
            if ((bytes[x >> 3] >> (7 - (x & 7))) & 1u) {
                row[x + 2] = 1;
                row[MIRROR - x + 2] = 1;
            }
        }
    }
    for (int16_t i = 0; i < ROW_CELLS; ++i) {
        uint8_t on = 0;
        for (int16_t g = static_cast<int16_t>(-grow); g <= grow && !on; ++g) {
            const int16_t j = static_cast<int16_t>(i + g);
            on = (j >= 0 && j < ROW_CELLS) ? row[j] : 0;
        }
        out[i] = on;
    }
}

/* One part -- an organ, a muscle or a bone -- in `c`, from HumanBodyArt:
 * its silhouette traced from the drawing it came from, in its own box on the
 * figure. A platform that draws finer than the canvas fills the outline the
 * mask was made from, and then the part's folds or shading in a darker
 * shade of `c` (`folds`, the same part's PICTURE_..._FOLDS picture); a board
 * draws the mask's runs, and a mirrored part again about the figure's
 * middle, as the body is. */
void drawArt(Ui::Renderer& tft, int16_t ox, int16_t oy, const HumanBodyArt::PartArt& a, int picture, int folds, uint16_t c) {
    const uint16_t dark = Ui::mix(c, 0x0000, 38);
    if (a.mirror) {
        if (tft.drawPictureArt(static_cast<uint8_t>(picture), ox, oy, HumanBodyArt::W,
                               HumanBodyArt::H, 0.0f, c)) {
            tft.drawPictureArt(static_cast<uint8_t>(folds), ox, oy, HumanBodyArt::W,
                               HumanBodyArt::H, 0.0f, dark);
            return;
        }
    } else if (tft.drawPictureArt(static_cast<uint8_t>(picture), ox + a.x, oy + a.y, a.w, a.h,
                                  0.0f, c)) {
        tft.drawPictureArt(static_cast<uint8_t>(folds), ox + a.x, oy + a.y, a.w, a.h, 0.0f, dark);
        return;
    }
    const uint8_t stride = static_cast<uint8_t>((a.w + 7) / 8);
    for (uint8_t y = 0; y < a.h; ++y) {
        const uint8_t* row = &HumanBodyArt::BITS[a.offset + y * stride];
        int16_t start = -1;
        for (int16_t x = 0; x <= a.w; ++x) {
            const bool on = x < a.w && ((row[x >> 3] >> (7 - (x & 7))) & 1u);
            if (on && start < 0) {
                start = x;
            } else if (!on && start >= 0) {
                const int16_t len = static_cast<int16_t>(x - start);
                tft.fillCells(ox + a.x + start, oy + a.y + y, len, 1, c);
                if (a.mirror) tft.fillCells(ox + MIRROR - (a.x + x - 1), oy + a.y + y, len, 1, c);
                start = -1;
            }
        }
    }
}
}  // namespace

/* The figure in `c`, grown by `grow` for an outline drawn under it. A
 * platform that draws finer than the canvas fills it from the outline the
 * mask was made from (PanelArt::drawPicture); a board draws the mask's runs. */
void drawBody(Ui::Renderer& tft, int16_t ox, int16_t oy, int16_t grow, uint16_t c) {
    if (tft.drawPictureArt(PanelArt::PICTURE_BODY, ox, oy, HumanBodyArt::W, HumanBodyArt::H,
                           grow, c)) {
        return;
    }
    for (int16_t y = static_cast<int16_t>(-grow); y < HumanBodyArt::H + grow; ++y) {
        uint8_t row[ROW_CELLS];
        bodyRow(y, grow, row);
        constexpr int16_t NO_RUN = -100;
        int16_t start = NO_RUN;
        for (int16_t x = -2; x <= HumanBodyArt::W + 2; ++x) {
            const bool on = x <= HumanBodyArt::W + 1 && row[x + 2];
            if (on && start == NO_RUN) {
                start = x;
            } else if (!on && start != NO_RUN) {
                tft.fillCells(ox + start, oy + y, x - start, 1, c);
                start = NO_RUN;
            }
        }
    }
}

void drawOrgan(Ui::Renderer& tft, int16_t ox, int16_t oy, HumanBodyArt::Organ organ, uint16_t c) {
    const int n = static_cast<int>(organ);
    drawArt(tft, ox, oy, HumanBodyArt::ORGANS[organ], static_cast<int>(PanelArt::PICTURE_ORGAN) + n,
            static_cast<int>(PanelArt::PICTURE_ORGAN_FOLDS) + n, c);
}

void drawBoneArt(Ui::Renderer& tft, int16_t ox, int16_t oy, uint8_t bone, uint16_t c) {
    drawArt(tft, ox, oy, HumanBodyArt::BONES[bone], static_cast<int>(PanelArt::PICTURE_BONE) + bone,
            static_cast<int>(PanelArt::PICTURE_BONE_FOLDS) + bone, c);
}

/* Every bone, from DBCLS's skeleton (HumanBodyArt::BONES), back to front:
 * what sits behind the ribs first. */
void drawSkeleton(Ui::Renderer& tft, int16_t ox, int16_t oy, uint16_t c) {
    using namespace HumanBodyArt;
    static constexpr uint8_t ORDER[] = {
        BONE_SHOULDER_BLADE, BONE_SPINE, BONE_RIBS, BONE_BREASTBONE, BONE_COLLARBONE, BONE_PELVIS,
        BONE_SKULL, BONE_JAWBONE, BONE_HUMERUS, BONE_FOREARM, BONE_HAND, BONE_FEMUR,
        BONE_SHIN, BONE_FIBULA, BONE_KNEECAP, BONE_FOOT};
    static_assert(sizeof(ORDER) == BONE_COUNT, "every bone of the skeleton, once");
    for (uint8_t bone : ORDER) drawBoneArt(tft, ox, oy, bone, c);
}

}  // namespace HumanBodyFigure
