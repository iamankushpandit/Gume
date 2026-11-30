// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include "LetterTracer.h"
#include "TracingCourse.h"
#include "engine/Game.h"
#include "ui/Ui.h"

struct AppMetadata;

const AppMetadata& traceAppMetadata();

/* Trace printed letters and digits: ABC, abc, 123.
 *
 * A shell over LetterTracer, which is where the tracing actually lives. This
 * class is now only three facts: which glyph table, which alphabets, and its
 * own name. Everything that used to be here moved when Cursive needed the
 * same engine -- see LetterTracer.h.
 */
class TraceGame : public AppGame {
public:
#if GUME_HAS_NAV_KEYS
    /* Puts back what the d-pad selector's ring covered (Game.h). */
    bool repaintUnderRing(AppContext& host, const Rect& box) override;
#endif
    const char* title() const override;
    void begin(AppContext& host) override;
    void update(AppContext& host, const TouchPoint& touch) override;
    void render(AppContext& host) override;
    Keep keepsGame() const override;
    bool playsInPortrait() const override { return true; }

    /* The glyph data model, kept here as aliases so TraceGlyphData.cpp -- 260
     * lines of hand-authored letterforms -- did not have to be touched by a
     * refactor that changed no letter in it. */
    using Stroke = LetterTracer::Stroke;
    using Glyph = LetterTracer::Glyph;

private:
    /* A finished glyph counts towards the stage; a stage up is stored. */
    void countFinished(AppContext& host);

    LetterTracer tracer_;
    TracingCourse::Progress course_;
    char note_[TracingCourse::NOTE_MAX] = {};
};
