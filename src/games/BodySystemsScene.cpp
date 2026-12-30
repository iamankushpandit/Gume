// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Body Systems' body: the systems over it, what travels in them, and the
 * places a player taps. The words and the answers are BodySystemsDraw.cpp's. */

#include "BodySystemsGame.h"

#include <math.h>

#include "HumanBodyFigure.h"
#include "ui/Lang.h"

namespace BC = BodySystemsCourse;
namespace BL = BodySystemsLayout;
namespace A = HumanBodyArt;

namespace {
/* The part a question is about, as Human Body lights one: art, not a role. */
constexpr uint16_t LIT = 0xFBE0;
/* Blood on its way back, beside the red of the way out. */
constexpr uint16_t BACK = 0x647F;
constexpr int16_t MIRROR = A::W - 1;

/* A point of a line over the body: `x2` in halves of the figure's pixels, so
 * that an artery and its vein fit side by side in an arm, and `y` in whole
 * ones. A line is a smooth curve through its points. */
struct Pt {
    uint8_t x2, y;
};
constexpr uint8_t LINE_MOST = 20;       // points in one line

constexpr uint16_t set(uint8_t a) { return static_cast<uint16_t>(1u << a); }
constexpr uint16_t set(uint8_t a, uint8_t b) { return static_cast<uint16_t>(set(a) | set(b)); }

/* The vessels, the nerves, the tubes, and the muscles HumanBodyArt has no
 * drawing of. */
constexpr Pt TUBE_POINTS[] = {
    {82, 47}, {85, 42}, {89, 44}, {86, 54}, {84, 68}, {83, 82},                 // 0 aorta
    {83, 81}, {68, 91}, {60, 108}, {59, 126}, {57, 146}, {56, 166},             // 6 leg artery
    {82, 42}, {66, 38}, {52, 40}, {40, 51}, {31, 67}, {22, 86}, {15, 103},      // 12 arm artery
    {80, 43}, {75, 34}, {74, 24}, {71, 13},                                     // 19 neck artery
    {76, 48}, {76, 60}, {77, 72}, {77, 83},                                     // 23 great vein
    {77, 82}, {74, 92}, {67, 108}, {65, 126}, {62, 146}, {60, 166},             // 27 leg vein
    {77, 45}, {66, 42}, {55, 45}, {46, 54}, {37, 69}, {28, 86}, {20, 102},      // 33 arm vein
    {79, 34}, {64, 37}, {50, 43}, {38, 53}, {29, 69}, {20, 88}, {13, 105},      // 40 arm nerve
    {34, 62}, {34, 72}, {27, 84}, {21, 97},                                     // 47 its branch
    {79, 80}, {70, 88}, {62, 104}, {61, 122}, {56, 146}, {54, 168},             // 51 leg nerve
    {61, 122}, {66, 134}, {64, 150}, {59, 164},                                 // 57 its branch
    {79, 47}, {68, 49}, {56, 56},                                               // 61 between the ribs
    {79, 57}, {68, 59}, {57, 66},                                               // 64
    {79, 68}, {69, 70}, {60, 76},                                               // 67
    {80, 14}, {80, 20}, {80, 27},                                               // 70 nose to windpipe
    {80, 40}, {72, 44}, {64, 49}, {59, 56},                                     // 73 air tubes
    {72, 44}, {66, 43}, {60, 41},                                               // 77
    {64, 49}, {57, 49},                                                         // 80
    {80, 17}, {81, 23}, {82, 28},                                               // 82 mouth to food pipe
    {67, 68}, {72, 76}, {76, 85}, {78, 91},                                     // 85 ureters
    {80, 96}, {80, 102},                                                        // 89 out
    {16, 103}, {28, 78}, {42, 54}, {50, 44}, {64, 39}, {78, 44},                // 91 arm lymph
    {56, 164}, {63, 130}, {66, 104}, {66, 92}, {75, 78}, {78, 60}, {79, 46},    // 97 leg lymph
    {68, 23}, {70, 32}, {76, 42},                                               // 104 neck lymph
    {50, 38}, {43, 41}, {39, 48},                                               // 107 shoulder
    {74, 43}, {63, 43}, {54, 46},                                               // 110 chest
    {35, 67}, {29, 76}, {23, 88},                                               // 113 forearm
    {73, 58}, {73, 61}, {73, 66}, {73, 69}, {73, 74}, {73, 78},                 // 116 belly
    {66, 134}, {64, 146}, {60, 158},                                            // 122 shin
    {68, 97}, {67, 110},                                                        // 125 inner thigh
};
/* A line as wide as `r0` at its start and `r1` at its end, in tenths of a
 * pixel each side of its middle. It has the colour of the system `whose`,
 * unless it is a vein, and is drawn in the systems `with`. */
struct Tube {
    uint8_t first, count, r0, r1;
    bool mirror, vein;
    uint8_t whose;
    uint16_t with;
};
constexpr Tube TUBES[] = {
    {107, 3, 30, 14, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {110, 3, 34, 16, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {113, 3, 26, 10, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {116, 2, 22, 22, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {118, 2, 22, 22, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {120, 2, 21, 17, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {122, 3, 15, 7, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {125, 2, 14, 9, true, false, BC::MUSCLES, set(BC::MUSCLES)},
    {23, 4, 14, 13, false, true, BC::BLOOD, set(BC::BLOOD, BC::WATER)},
    {27, 6, 11, 6, true, true, BC::BLOOD, set(BC::BLOOD)},
    {33, 7, 9, 5, true, true, BC::BLOOD, set(BC::BLOOD)},
    {0, 6, 16, 13, false, false, BC::BLOOD, set(BC::BLOOD, BC::WATER)},
    {6, 6, 11, 6, true, false, BC::BLOOD, set(BC::BLOOD)},
    {12, 7, 9, 5, true, false, BC::BLOOD, set(BC::BLOOD)},
    {19, 4, 8, 5, true, false, BC::BLOOD, set(BC::BLOOD, BC::HORMONES)},
    {40, 7, 10, 5, true, false, BC::NERVES, static_cast<uint16_t>(set(BC::NERVES, BC::SENSES) | set(BC::MUSCLES))},
    {47, 4, 6, 4, true, false, BC::NERVES, set(BC::NERVES)},
    {51, 6, 11, 5, true, false, BC::NERVES, set(BC::NERVES)},
    {57, 4, 6, 4, true, false, BC::NERVES, set(BC::NERVES)},
    {61, 3, 6, 4, true, false, BC::NERVES, set(BC::NERVES)},
    {64, 3, 6, 4, true, false, BC::NERVES, set(BC::NERVES)},
    {67, 3, 6, 4, true, false, BC::NERVES, set(BC::NERVES)},
    {70, 3, 16, 16, false, false, BC::BREATHING, set(BC::BREATHING)},
    {73, 4, 13, 7, true, false, BC::BREATHING, set(BC::BREATHING)},
    {77, 3, 9, 6, true, false, BC::BREATHING, set(BC::BREATHING)},
    {80, 2, 7, 5, true, false, BC::BREATHING, set(BC::BREATHING)},
    {82, 3, 17, 14, false, false, BC::DIGESTION, set(BC::DIGESTION)},
    {85, 4, 10, 9, true, false, BC::WATER, set(BC::WATER)},
    {89, 2, 11, 9, false, false, BC::WATER, set(BC::WATER)},
    {91, 6, 6, 9, true, false, BC::DEFENCES, set(BC::DEFENCES)},
    {97, 7, 6, 9, true, false, BC::DEFENCES, set(BC::DEFENCES)},
    {104, 3, 6, 8, true, false, BC::DEFENCES, set(BC::DEFENCES)},
};
static_assert(sizeof(TUBE_POINTS) / sizeof(Pt) == 127, "the lines begin at counted points: count them again");

/* The way of what travels in each system: down its tubes, through its organs
 * or down the bones. */
constexpr Pt ROUTE_POINTS[] = {
    {79, 7}, {79, 36}, {79, 62}, {78, 79}, {63, 87}, {58, 108}, {62, 128}, {62, 146}, {58, 164}, {52, 173},  // 0 weight
    {80, 8}, {80, 20}, {79, 34}, {64, 37}, {52, 41}, {42, 53}, {36, 64}, {29, 80},                           // 10 bend!
    {80, 15}, {80, 24}, {80, 40}, {72, 44}, {64, 49}, {59, 56},                                              // 18 air
    {60, 166}, {62, 146}, {65, 126}, {67, 108}, {74, 92}, {77, 82}, {76, 60}, {77, 48}, {62, 46},            // 24 blood,
    {80, 48}, {85, 42}, {88, 46}, {85, 68}, {84, 82}, {92, 92}, {98, 108}, {99, 126}, {101, 146}, {104, 170},  // back out
    {80, 18}, {82, 38}, {83, 54}, {93, 62}, {88, 70}, {66, 77}, {92, 82}, {68, 86}, {60, 74}, {80, 67},      // 43 food
    {102, 74}, {98, 87}, {82, 94},
    {13, 105}, {20, 88}, {29, 69}, {38, 53}, {50, 43}, {64, 37}, {79, 34}, {80, 9},                          // 56 a touch,
    {79, 34}, {79, 60}, {79, 80}, {88, 88}, {96, 104}, {97, 122}, {102, 146}, {104, 168},                    // and its answer
    {82, 48}, {84, 60}, {68, 65}, {72, 76}, {76, 85}, {79, 92}, {80, 103},                                   // 72 waste
    {16, 103}, {28, 78}, {42, 54}, {50, 44}, {64, 39}, {80, 44},                                             // 79 lymph
    {80, 13}, {80, 27}, {82, 50}, {90, 67}, {68, 60},                                                        // 85 gland to gland
};
struct Route {
    uint8_t first, count;
    uint8_t turn;           // blood is blue before this point, which is in the lungs
};
constexpr Route ROUTES[BC::SYSTEM_COUNT] = {
    {0, 10, 0},  {10, 8, 0}, {18, 6, 0}, {24, 19, 8}, {43, 13, 0},
    {56, 16, 0}, {56, 8, 0}, {72, 7, 0}, {79, 6, 0},  {85, 5, 0},
};
static_assert(sizeof(ROUTE_POINTS) / sizeof(Pt) == 90, "the ways begin at counted points: count them again");
static_assert(ROUTES[BC::BLOOD].count <= LINE_MOST, "a line longer than a Curve holds");

constexpr float ROUND_STEP = 2.0f, TO_STEP = 3.0f;      // pixels of the figure in a beat
constexpr uint8_t REST = 12;                            // beats at the end of a round
/* The ones on the move while all the systems are on show. */
constexpr uint8_t TEAM[] = {BC::BLOOD, BC::NERVES, BC::DIGESTION, BC::BREATHING};
constexpr uint8_t LAMP_BEATS = 44;                      // how long each is lit then

struct Dot {
    uint8_t x2, y, r;       // the radius in tenths
    bool mirror;
};
constexpr Dot DOTS[] = {
    {72, 11, 16, true}, {62, 13, 17, true}, {80, 16, 17, false}, {80, 21, 18, false},   // eyes, ears, nose, tongue
    {69, 27, 19, true}, {49, 44, 23, true}, {66, 92, 22, true}, {63, 129, 16, true},    // lymph nodes
    {102, 61, 34, false},                                                               // spleen
    {80, 13, 21, false}, {75, 28, 23, true}, {68, 60, 25, true}, {91, 68, 30, false},   // glands
};
constexpr uint16_t organ(uint8_t o) { return static_cast<uint16_t>(1u << o); }
struct Look {
    uint16_t hue;
    uint16_t organs;
    uint8_t dot, dots;
    uint8_t depth;          // how strong its organs are: less where lines cross them
};
constexpr Look LOOKS[BC::SYSTEM_COUNT] = {
    {0xEF5A, 0, 0, 0, 92},
    {0xF3CD, organ(A::ORGAN_BICEPS) | organ(A::ORGAN_QUADRICEPS) | organ(A::ORGAN_CALF), 0, 0, 92},
    {0x6E3F, organ(A::ORGAN_WINDPIPE) | organ(A::ORGAN_LUNGS) | organ(A::ORGAN_DIAPHRAGM), 0, 0, 58},
    {0xFA49, organ(A::ORGAN_HEART), 0, 0, 80},
    {0x6E8C, organ(A::ORGAN_FOOD_PIPE) | organ(A::ORGAN_LIVER) | organ(A::ORGAN_STOMACH) | organ(A::ORGAN_INTESTINES),
     0, 0, 80},
    {0xFEC8, organ(A::ORGAN_BRAIN) | organ(A::ORGAN_SPINAL_CORD), 0, 0, 88},
    {0xFCE8, organ(A::ORGAN_BRAIN), 0, 4, 50},
    {0x547F, organ(A::ORGAN_KIDNEYS) | organ(A::ORGAN_BLADDER), 0, 0, 90},
    {0xC43F, 0, 4, 5, 90},
    {0xFBF9, 0, 9, 4, 90},
};
/* Back to front, and the order they are lit in, with all of them on show. */
constexpr uint8_t LAYERS[BC::SYSTEM_COUNT] = {BC::BONES,    BC::MUSCLES, BC::BREATHING, BC::DIGESTION, BC::WATER,
                                              BC::DEFENCES, BC::BLOOD,   BC::NERVES,    BC::SENSES,    BC::HORMONES};
constexpr uint8_t FIRST_LIT = 6;    // the blood: the bones first would hide the rest
static_assert(LAYERS[FIRST_LIT] == BC::BLOOD, "the first to be lit has moved");
constexpr bool grownSkin(uint8_t system) { return system == BC::SENSES || system == BC::DEFENCES; }

/* A smooth line through some of the points above: a Catmull-Rom curve cut
 * into short straight pieces. */
struct Curve {
    static constexpr uint8_t CUTS = 5;
    static constexpr uint8_t MOST = (LINE_MOST - 1) * CUTS + 2;
    float x[MOST], y[MOST];
    uint8_t n = 0;

    static float blend(float a, float b, float c, float d, float t) {
        return 0.5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t +
                       (3 * b - a - 3 * c + d) * t * t * t);
    }
    void through(const Pt* p, int count) {
        n = 0;
        const auto px = [&](int i) { return p[i < 0 ? 0 : i >= count ? count - 1 : i].x2 * 0.5f; };
        const auto py = [&](int i) { return static_cast<float>(p[i < 0 ? 0 : i >= count ? count - 1 : i].y); };
        for (int i = 0; i + 1 < count; ++i) {
            for (uint8_t k = 0; k < CUTS; ++k) {
                const float t = static_cast<float>(k) / CUTS;
                x[n] = blend(px(i - 1), px(i), px(i + 1), px(i + 2), t);
                y[n++] = blend(py(i - 1), py(i), py(i + 1), py(i + 2), t);
            }
        }
        x[n] = px(count - 1);
        y[n++] = py(count - 1);
    }
    float step(uint8_t i) const {
        const float dx = x[i + 1] - x[i], dy = y[i + 1] - y[i];
        return sqrtf(dx * dx + dy * dy);
    }
    float length() const {
        float all = 0;
        for (uint8_t i = 0; i + 1 < n; ++i) all += step(i);
        return all;
    }
    /* The place `d` along it, and the piece that is on. */
    uint8_t at(float d, float& ox, float& oy) const {
        for (uint8_t i = 0; i + 1 < n; ++i) {
            const float s = step(i);
            if (s > 0 && d <= s) {
                ox = x[i] + (x[i + 1] - x[i]) * d / s;
                oy = y[i] + (y[i + 1] - y[i]) * d / s;
                return i;
            }
            d -= s;
        }
        ox = x[n - 1];
        oy = y[n - 1];
        return static_cast<uint8_t>(n - 1);
    }
    /* The point of it nearest to `s`, from point `from` on; -1 with none near. */
    int near(const BC::Spot& s, int from) const {
        constexpr float REACH = 7.0f;
        float best = REACH * REACH;
        int found = -1;
        for (int i = from; i < n; ++i) {
            const float dx = x[i] - s.x, dy = y[i] - s.y, d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                found = i;
            }
        }
        return found;
    }
    /* Only the part of it between two places of a way, or straight across
     * where it does not pass by them both. */
    void between(const BC::Spot& a, const BC::Spot& b) {
        const int i = near(a, 0), k = i < 0 ? -1 : near(b, i + 1);
        uint8_t m = 0;
        for (int j = i + 1; j < k; ++j, ++m) {
            x[m + 1] = x[j];
            y[m + 1] = y[j];
        }
        x[0] = a.x;
        y[0] = a.y;
        x[m + 1] = b.x;
        y[m + 1] = b.y;
        n = static_cast<uint8_t>(m + 2);
    }
};

/* What is being painted on, where the figure stands on it, and the part of it
 * that can be seen: the rest need not be drawn. */
struct Canvas {
    Ui::Renderer& tft;
    int16_t ox, oy;
    BL::Box clip;
    bool shows(float x0, float y0, float x1, float y1) const {      // in the figure's pixels
        return ox + x1 + 2 >= clip.x && ox + x0 - 2 <= clip.x + clip.w && oy + y1 + 2 >= clip.y &&
               oy + y0 - 2 <= clip.y + clip.h;
    }
};

/* Round-ended strokes {x0, y0, x1, y1, radius} on the figure, where `p` is
 * written over. Smooth where the platform draws finer than the canvas, and
 * whole pixels where it does not. */
void strokes(const Canvas& c, float (*p)[5], uint8_t n, uint16_t colour) {
    uint8_t kept = 0;
    for (uint8_t i = 0; i < n; ++i) {
        const float r = p[i][4];
        if (!c.shows(min(p[i][0], p[i][2]) - r, min(p[i][1], p[i][3]) - r, max(p[i][0], p[i][2]) + r,
                     max(p[i][1], p[i][3]) + r)) {
            continue;
        }
        for (uint8_t k = 0; k < 4; ++k) p[kept][k] = p[i][k] + 0.5f + (k & 1 ? c.oy : c.ox);
        p[kept++][4] = r;
    }
    if (kept == 0 || c.tft.drawCapsulesArt(p[0], kept, colour)) return;
    for (uint8_t i = 0; i < kept; ++i) {
        const int16_t x0 = static_cast<int16_t>(p[i][0]), y0 = static_cast<int16_t>(p[i][1]);
        const int16_t x1 = static_cast<int16_t>(p[i][2]), y1 = static_cast<int16_t>(p[i][3]);
        const int16_t r = static_cast<int16_t>(p[i][4] + 0.4f);
        c.tft.drawLine(x0, y0, x1, y1, colour);
        for (int16_t k = 0; r > 0 && k <= 4; ++k) {
            c.tft.fillCircle(x0 + (x1 - x0) * k / 4, y0 + (y1 - y0) * k / 4, r, colour);
        }
    }
}
void disc(const Canvas& c, float x, float y, float r, uint16_t colour) {
    float p[1][5] = {{x, y, x, y, r}};
    strokes(c, p, 1, colour);
}

uint16_t flesh() { return Ui::mix(Ui::panel(), Ui::text(), 14); }

/* `colour` where it is seen on the body, and otherwise the nearest step
 * towards the ink that is. Ui::seenOn() goes straight to the ink: on this
 * ground every theme had the blood going out and coming back alike, in white. */
uint16_t onFlesh(uint16_t colour) {
    const uint16_t ground = flesh(), ink = Ui::inkFor(ground);
    for (uint8_t pct = 0; pct < 100; pct = static_cast<uint8_t>(pct + 10)) {
        const uint16_t c = Ui::mix(colour, ink, pct);
        if (Ui::seenOn(c, ground) == c) return c;
    }
    return ink;
}
uint16_t hueOf(uint8_t system) { return onFlesh(system < BC::SYSTEM_COUNT ? LOOKS[system].hue : LIT); }

void drawTube(const Canvas& c, const Tube& t, float grow, uint16_t colour) {
    Curve line;
    line.through(&TUBE_POINTS[t.first], t.count);
    float p[Curve::MOST][5];
    const uint8_t n = static_cast<uint8_t>(line.n - 1);
    for (uint8_t side = 0; side < (t.mirror ? 2 : 1); ++side) {
        for (uint8_t i = 0; i < n; ++i) {
            p[i][0] = side ? MIRROR - line.x[i] : line.x[i];
            p[i][1] = line.y[i];
            p[i][2] = side ? MIRROR - line.x[i + 1] : line.x[i + 1];
            p[i][3] = line.y[i + 1];
            p[i][4] = (t.r0 + (t.r1 - t.r0) * (i + 0.5f) / n) * 0.1f + grow;
        }
        strokes(c, p, n, colour);
    }
}

bool showsArt(const Canvas& c, const A::PartArt& a) {
    return c.shows(a.x, a.y, a.x + a.w, a.y + a.h) ||
           (a.mirror && c.shows(MIRROR - a.x - a.w, a.y, MIRROR - a.x, a.y + a.h));
}
void drawSpotArt(const Canvas& c, const BC::Spot& s, uint16_t colour) {
    if (s.art == BC::NO_ART) return;
    if (s.art >= BC::BONE_ART) {
        const uint8_t bone = static_cast<uint8_t>(s.art - BC::BONE_ART);
        if (showsArt(c, A::BONES[bone])) HumanBodyFigure::drawBoneArt(c.tft, c.ox, c.oy, bone, colour);
    } else if (showsArt(c, A::ORGANS[s.art])) {
        HumanBodyFigure::drawOrgan(c.tft, c.ox, c.oy, static_cast<A::Organ>(s.art), colour);
    }
}

/* One system over the body, `strong` of a hundred: its bones or organs, its
 * lines with a dark edge that keeps two apart, and its glands or nodes. */
void drawSystem(const Canvas& c, uint8_t s, uint8_t strong) {
    const Look& look = LOOKS[s];
    const uint16_t ground = flesh(), edge = Ui::mix(ground, 0x0000, 40);
    const auto shade = [&](uint16_t hue, uint8_t depth) {
        return Ui::mix(ground, hue, static_cast<uint8_t>(depth * strong / 100));
    };
    const uint16_t solid = shade(hueOf(s), look.depth);
    if (s == BC::BONES) HumanBodyFigure::drawSkeleton(c.tft, c.ox, c.oy, solid);
    for (uint8_t o = 0; o < A::ORGAN_COUNT; ++o) {
        if ((look.organs & organ(o)) && showsArt(c, A::ORGANS[o])) {
            HumanBodyFigure::drawOrgan(c.tft, c.ox, c.oy, static_cast<A::Organ>(o), solid);
        }
    }
    for (uint8_t pass = strong < 60 ? 1 : 0; pass < 2; ++pass) {
        for (const Tube& t : TUBES) {
            if (!(t.with & set(s))) continue;
            const uint16_t hue = t.vein ? onFlesh(BACK) : hueOf(t.whose);
            const uint8_t depth = t.whose != s ? 60 : s == BC::MUSCLES ? look.depth : 100;
            drawTube(c, t, pass ? 0.0f : 0.5f, pass ? shade(hue, depth) : edge);
        }
        for (uint8_t d = look.dot; d < look.dot + look.dots; ++d) {
            const float x = DOTS[d].x2 * 0.5f, r = DOTS[d].r * 0.1f + (pass ? 0.0f : 0.5f);
            const uint16_t colour = pass ? shade(hueOf(s), 100) : edge;
            disc(c, x, DOTS[d].y, r, colour);
            if (DOTS[d].mirror) disc(c, MIRROR - x, DOTS[d].y, r, colour);
        }
    }
}

/* What travels, large enough to be followed from a sofa: a disc with a rim,
 * and a sign on it for what it is, so that not only its colour says so. */
constexpr float RIM = 4.8f, CORE = 3.8f;
void drawTraveller(const Canvas& c, uint8_t system, float x, float y, uint16_t rim, uint16_t core) {
    disc(c, x, y, RIM, rim);
    disc(c, x, y, CORE, core);
    const uint16_t ink = Ui::inkFor(core);
    switch (system) {
        case BC::BONES: {                               // weight, going down
            float p[][5] = {{x, y - 2, x, y + 2, 0.5f},
                            {x - 1.6f, y + 0.5f, x, y + 2.1f, 0.5f},
                            {x + 1.6f, y + 0.5f, x, y + 2.1f, 0.5f}};
            strokes(c, p, 3, ink);
            break;
        }
        case BC::BREATHING: {                           // air: bubbles
            float p[][5] = {{x - 1.3f, y + 0.9f, x - 1.3f, y + 0.9f, 1.1f},
                            {x + 1.5f, y + 0.5f, x + 1.5f, y + 0.5f, 0.8f},
                            {x + 0.2f, y - 1.6f, x + 0.2f, y - 1.6f, 0.9f}};
            strokes(c, p, 3, ink);
            break;
        }
        case BC::BLOOD:                                 // a red cell, thin in the middle
            disc(c, x, y, 1.7f, Ui::mix(core, 0x0000, 45));
            break;
        case BC::DIGESTION: {                           // an apple
            float p[][5] = {{x - 0.8f, y + 0.6f, x + 0.8f, y + 0.6f, 1.7f}, {x, y - 1, x + 0.9f, y - 2.5f, 0.4f}};
            strokes(c, p, 2, ink);
            break;
        }
        case BC::WATER: {                               // a drop
            float p[][5] = {{x, y + 0.8f, x, y + 0.8f, 1.7f},
                            {x, y - 0.6f, x, y + 0.4f, 1.0f},
                            {x, y - 2.2f, x, y - 0.8f, 0.4f}};
            strokes(c, p, 3, ink);
            break;
        }
        case BC::DEFENCES: {                            // help on its way
            float p[][5] = {{x - 1.9f, y, x + 1.9f, y, 0.6f}, {x, y - 1.9f, x, y + 1.9f, 0.6f}};
            strokes(c, p, 2, ink);
            break;
        }
        case BC::HORMONES: {                            // a letter in an envelope
            float p[][5] = {{x - 2, y - 1.3f, x + 2, y - 1.3f, 0.4f}, {x - 2, y + 1.5f, x + 2, y + 1.5f, 0.4f},
                            {x - 2, y - 1.3f, x - 2, y + 1.5f, 0.4f}, {x + 2, y - 1.3f, x + 2, y + 1.5f, 0.4f},
                            {x - 2, y - 1.3f, x, y + 0.4f, 0.4f},     {x + 2, y - 1.3f, x, y + 0.4f, 0.4f}};
            strokes(c, p, 6, ink);
            break;
        }
        case BC::NO_SYSTEM:                             // a whole team's: no one system's sign
            disc(c, x, y, 1.9f, ink);
            break;
        default: {                                      // a message in a nerve: a spark
            float p[][5] = {{x + 1, y - 2.3f, x - 1.1f, y + 0.2f, 0.5f},
                            {x - 1.1f, y + 0.2f, x + 1.1f, y - 0.1f, 0.5f},
                            {x + 1.1f, y - 0.1f, x - 1, y + 2.4f, 0.5f}};
            strokes(c, p, 3, ink);
            break;
        }
    }
}
}  // namespace

/* What is over the body, and what is on the move. */
void BodySystemsGame::setFigure() {
    const bool open = phase_ == Phase::Open;
    shown_ = open ? BC::systemOf(ladder_.level()) : phase_ == Phase::Done ? q_.after : q_.system;
    lit_ = !open && !onBody() && BC::somewhere(q_.lit) && (q_.litFirst || phase_ == Phase::Done);
    lamp_ = open && shown_ == BC::NO_SYSTEM ? LAYERS[FIRST_LIT] : static_cast<uint8_t>(BC::NO_SYSTEM);
    beat_ = drawnBeat_ = 0;
    if (lit_) {
        go_ = Go::None;
    } else if (!open && onBody()) {
        const BC::Journey& j = BC::JOURNEYS[q_.journey];
        from_ = j.steps[q_.reached].spot;
        to_ = phase_ == Phase::Done ? j.steps[q_.reached + 1].spot : from_;
        go_ = Go::To;
    } else {
        /* Going round would give an order away: there it goes where the
         * player has been (goTo()). */
        const bool order = !open && q_.kind == BC::Kind::Order && BC::somewhere(q_.spot[0]);
        go_ = order ? Go::None : Go::Round;
    }
}

/* The right tap of an order takes what travels on to that step. */
void BodySystemsGame::goTo(const BC::Spot& spot) {
    if (q_.kind != BC::Kind::Order || !BC::somewhere(spot)) return;
    from_ = go_ == Go::To ? to_ : spot;
    to_ = spot;
    go_ = Go::To;
    beat_ = drawnBeat_ = 0;
    drawnFigure_ = false;
}

/* A beat: whether there is anything on the body to paint for it. */
bool BodySystemsGame::nextBeat() {
    if (go_ == Go::None && lamp_ == BC::NO_SYSTEM) return false;
    ++beat_;
    if (lamp_ != BC::NO_SYSTEM && beat_ % LAMP_BEATS == 0) {
        lamp_ = LAYERS[(FIRST_LIT + beat_ / LAMP_BEATS) % BC::SYSTEM_COUNT];
        drawnFigure_ = false;
    }
    return true;
}

/* Where the traveller of `system` is at `beat`; false while there is none. */
bool BodySystemsGame::travellerAt(uint8_t system, uint16_t beat, float& x, float& y, bool& back) const {
    if (go_ == Go::None || (go_ == Go::Round && system >= BC::SYSTEM_COUNT)) return false;
    Curve line;
    /* A team's way crosses from system to system: straight, on no one's line. */
    const Route r = system < BC::SYSTEM_COUNT ? ROUTES[system] : Route{0, 0, 0};
    if (r.count > 0) line.through(&ROUTE_POINTS[r.first], r.count);
    back = false;
    if (go_ == Go::To) {
        line.between(from_, to_);
        line.at(beat * TO_STEP, x, y);
        return true;
    }
    const uint16_t beats = static_cast<uint16_t>(line.length() / ROUND_STEP) + REST;
    back = line.at((beat % beats) * ROUND_STEP, x, y) < r.turn * Curve::CUTS;
    return true;
}
/* A team's body has one in each of four systems, but one alone on a way. */
uint8_t BodySystemsGame::travellers() const {
    return shown_ == BC::NO_SYSTEM && go_ == Go::Round ? sizeof(TEAM) : 1;
}
uint8_t BodySystemsGame::traveller(uint8_t k) const { return travellers() > 1 ? TEAM[k] : shown_; }

/* The body's column inside `clip`, from the ground up. Any part of it comes
 * out as it does in the whole, so when something moves only the place it left
 * and the place it came to are painted. */
void BodySystemsGame::paintBody(Ui::Renderer& tft, const BL::Box& clip) {
    const Canvas c{tft, L_->bodyX(), L_->bodyY(), clip};
    const bool alone = lit_ && phase_ == Phase::Ask;
    const bool map = onBody() && phase_ != Phase::Open;
    tft.setViewport(clip.x, clip.y, clip.w, clip.h, false);
    if (clip.h == L_->body.h) {
        tft.fillRoundRect(L_->body.x, L_->body.y, L_->body.w, L_->body.h, 8, Ui::panel());
    } else {
        tft.fillRect(clip.x - 1, clip.y - 1, clip.w + 2, clip.h + 2, Ui::panel());
    }
    const uint8_t skinOf = lamp_ != BC::NO_SYSTEM ? lamp_ : shown_;
    const bool skin = !alone && grownSkin(skinOf);
    HumanBodyFigure::drawBody(tft, c.ox, c.oy, skin ? 2 : 1, skin ? hueOf(skinOf) : Ui::muted());
    HumanBodyFigure::drawBody(tft, c.ox, c.oy, 0, flesh());

    if (shown_ != BC::NO_SYSTEM && !alone) {
        drawSystem(c, shown_, map ? 60 : 100);
    } else if (!alone) {
        for (uint8_t s : LAYERS) {
            if (s != lamp_) drawSystem(c, s, lamp_ == BC::NO_SYSTEM ? 58 : 42);
        }
        if (lamp_ != BC::NO_SYSTEM) drawSystem(c, lamp_, 100);
    }
    if (map) {
        /* The four places to tap, each on a line from its letter, and what
         * stands where the way has reached and, once found, at the next. */
        const BC::Journey& j = BC::JOURNEYS[q_.journey];
        const uint16_t hue = hueOf(q_.system);
        for (const BC::Spot& s : q_.spot) drawSpotArt(c, s, Ui::mix(flesh(), hue, 50));
        drawSpotArt(c, j.steps[q_.reached].spot, hue);
        if (phase_ == Phase::Done) drawSpotArt(c, j.steps[q_.reached + 1].spot, hue);
        for (uint8_t i = 0; i < 4; ++i) {
            const float x = q_.spot[i].x, y = q_.spot[i].y;
            const float px = static_cast<float>(pin_[i].x < 0 ? pin_[i].x + BL::PIN : pin_[i].x);
            const float py = static_cast<float>(pin_[i].y + BL::PIN / 2);
            float wide[][5] = {{px, py, x, y, 1.0f}, {x, y, x, y, 3.1f}};
            strokes(c, wide, 2, Ui::bg());
            float thin[][5] = {{px, py, x, y, 0.5f}, {x, y, x, y, 2.1f}};
            strokes(c, thin, 2, Ui::text());
        }
    }
    if (lit_) {
        const uint16_t colour = onFlesh(LIT);
        drawSpotArt(c, q_.lit, colour);
        if (q_.lit.art == BC::NO_ART) {
            disc(c, q_.lit.x, q_.lit.y, 6.0f, Ui::inkFor(flesh()));
            disc(c, q_.lit.x, q_.lit.y, 4.8f, colour);
        }
    }
    for (uint8_t k = 0; k < travellers(); ++k) {
        const uint8_t s = traveller(k);
        float x, y;
        bool back;
        if (!travellerAt(s, beat_, x, y, back)) break;
        /* One that stands blinks slowly: its rim's colour does, not its size. */
        const bool blink = go_ == Go::To && ((beat_ >> 3) & 1);
        drawTraveller(c, s, x, y, blink ? Ui::accent() : Ui::inkFor(flesh()), back ? BACK : s < BC::SYSTEM_COUNT ? LOOKS[s].hue : Ui::accent());
    }
    tft.resetViewport();
}

/* Only what the beats since the last painting moved. */
void BodySystemsGame::paintTravellers(Ui::Renderer& tft) {
    /* Never over the letters at the sides, which are controls. */
    const int16_t side = onBody() && phase_ != Phase::Open ? -2 : 6;
    for (uint8_t k = 0; k < travellers(); ++k) {
        float x0, y0, x1, y1;
        bool was, is;
        if (!travellerAt(traveller(k), drawnBeat_, x0, y0, was)) break;
        travellerAt(traveller(k), beat_, x1, y1, is);
        const bool blink = go_ == Go::To && (drawnBeat_ >> 3) != (beat_ >> 3);
        if (x0 == x1 && y0 == y1 && was == is && !blink) continue;
        constexpr float ROUND = RIM + 1.5f;
        const int16_t left = max<int16_t>(static_cast<int16_t>(floorf(min(x0, x1) - ROUND)), -side);
        const int16_t right = min<int16_t>(static_cast<int16_t>(ceilf(max(x0, x1) + ROUND) + 1), A::W + side);
        const int16_t top = max<int16_t>(static_cast<int16_t>(floorf(min(y0, y1) - ROUND)), -2);
        const int16_t bottom = min<int16_t>(static_cast<int16_t>(ceilf(max(y0, y1) + ROUND) + 1), A::H + 2);
        paintBody(tft, BL::Box{static_cast<int16_t>(L_->bodyX() + left), static_cast<int16_t>(L_->bodyY() + top),
                               static_cast<int16_t>(right - left), static_cast<int16_t>(bottom - top)});
    }
    drawnBeat_ = beat_;
}

/* With all the systems on show, the name of the one that is lit. */
void BodySystemsGame::drawLamp(Ui::Renderer& tft) {
    const BL::Box& b = L_->lamp;
    tft.fillRect(b.x, b.y, b.w, b.h, Ui::bg());
    const int16_t cy = static_cast<int16_t>(b.y + b.h / 2);
    tft.fillCircle(b.x + 7, cy, 7, Ui::text());
    tft.fillCircle(b.x + 7, cy, 5, LOOKS[lamp_].hue);
    const char* name = Lang::tr(BC::systemName(lamp_));
    const bool fits = tft.textWidth(name, Ui::Type::Text) <= b.w - 20;
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(Ui::text(), Ui::bg());
    tft.drawString(name, b.x + 20, cy, fits ? Ui::Type::Text : Ui::Type::Caption);
    tft.setTextDatum(TL_DATUM);
}
