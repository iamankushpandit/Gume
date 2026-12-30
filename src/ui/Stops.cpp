// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "Stops.h"
#include "ScaledRenderer.h"

namespace Ui {
namespace {

Rect board_{0, 0, 0, 0};
Rect also_{0, 0, 0, 0};
bool boardLive_ = false;
Rect overlay_{0, 0, 0, 0};
Rect lock_{0, 0, 0, 0};
Rect pageOn_{0, 0, 0, 0};
Rect nextStop_{0, 0, 0, 0};
uint32_t nextStopEpoch_ = 0;
uint32_t screenEpoch_ = 0;
bool screenAway_ = false;
bool wrapStops_ = false;
const ScaledRenderer* canvas_ = nullptr;

bool empty(const Rect& r) { return r.w <= 0 || r.h <= 0; }

}   // namespace

void setBoardStops(const Rect& board, bool live, const Rect& also) {
    board_ = board;
    also_ = also;
    boardLive_ = live;
}

void setBoardStops(const Rect& board, BoardNow now, const Rect& also) {
    setBoardStops(board, now != BoardNow::Quiet, also);
}

void clearBoardStops() {
    board_ = Rect{0, 0, 0, 0};
    also_ = Rect{0, 0, 0, 0};
}

void setOverlayStops(const Rect& overlay) { overlay_ = overlay; }

void clearOverlayStops() { overlay_ = Rect{0, 0, 0, 0}; }

void setLockStops(const Rect& button) { lock_ = button; }

void setStopsCanvas(const ScaledRenderer* canvas) { canvas_ = canvas; }

void setPageOn(const Rect& button) { pageOn_ = button; }

bool pageOn(Rect& button) {
    button = pageOn_;
    return !empty(pageOn_);
}

void setNextStop(const Rect& control) {
    if (empty(control)) {
        nextStop_ = Rect{0, 0, 0, 0};
        return;
    }
    const bool same = nextStop_.x == control.x && nextStop_.y == control.y &&
                      nextStop_.w == control.w && nextStop_.h == control.h;
    if (same) return;
    nextStop_ = control;
    ++nextStopEpoch_;
}

void setNextStop(Renderer& drawnWith, const Rect& control) {
    Rect r = control;
    if (!empty(r)) drawnWith.toPanel(r.x, r.y, r.w, r.h);
    setNextStop(r);
}

void placeNextStop(const Rect& control) {
    setNextStop(Rect{0, 0, 0, 0});
    setNextStop(control);
}

bool nextStop(Rect& control) {
    control = nextStop_;
    return !empty(nextStop_);
}

uint32_t nextStopEpoch() { return nextStopEpoch_; }

void screenChanged() { ++screenEpoch_; }
uint32_t screenEpoch() { return screenEpoch_; }

void setScreenAway(bool away) { screenAway_ = away; }
bool screenAway() { return screenAway_; }

void setWrapStops(bool round) { wrapStops_ = round; }
bool wrapStops() { return wrapStops_; }

StopRule stopRuleAt(int16_t cx, int16_t cy) {
    if (!empty(lock_)) {
        return lock_.contains(cx, cy) ? StopRule::Unstated : StopRule::Quiet;
    }
    if (canvas_ != nullptr) {
        cx = canvas_->toCanvasX(cx);
        cy = canvas_->toCanvasY(cy);
    }
    if (!empty(overlay_)) {
        return overlay_.contains(cx, cy) ? StopRule::Unstated : StopRule::Quiet;
    }
    if ((!empty(board_) && board_.contains(cx, cy)) || (!empty(also_) && also_.contains(cx, cy))) {
        return boardLive_ ? StopRule::Live : StopRule::Quiet;
    }
    return StopRule::Unstated;
}

}   // namespace Ui
