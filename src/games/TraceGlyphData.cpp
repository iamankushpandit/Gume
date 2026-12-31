// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#include "TraceGlyphData.h"

/* WHERE EACH LETTER BEGINS, AND THE ORDER OF ITS STROKES (issue 387).
 *
 * As two published school guides write them: the formation charts of Learning
 * Without Tears (2018; capitals, lowercase and digits) and the letter
 * formation page of the University of Utah Reading Clinic (letters). An
 * upright is drawn from the top down, and first; the players learn exactly
 * the order the arrows show. Where the guides differ, the choice and the
 * reason are in src/games/CLAUDE.md, "Tracing games", and
 * test/host/trace_order_test.cpp holds every line of this table to the list. */

// --- Uppercase A-Z ---
static const int16_t A_s0[] = {100,10, 20,200};
static const int16_t A_s1[] = {100,10, 180,200};
static const int16_t A_s2[] = {55,120, 145,120};
static const TraceGame::Stroke A_strokes[] = {{A_s0,2},{A_s1,2},{A_s2,2}};

static const int16_t B_s0[] = {30,10, 30,200};
static const int16_t B_s1[] = {30,10, 130,10, 160,30, 160,60, 130,100, 30,100};
static const int16_t B_s2[] = {30,100, 140,100, 170,130, 170,170, 140,200, 30,200};
static const TraceGame::Stroke B_strokes[] = {{B_s0,2},{B_s1,6},{B_s2,6}};

static const int16_t C_s0[] = {170,40, 130,10, 70,10, 30,50, 30,160, 70,200, 130,200, 170,170};
static const TraceGame::Stroke C_strokes[] = {{C_s0,8}};

static const int16_t D_s0[] = {30,10, 30,200};
static const int16_t D_s1[] = {30,10, 110,10, 160,50, 170,100, 160,160, 110,200, 30,200};
static const TraceGame::Stroke D_strokes[] = {{D_s0,2},{D_s1,7}};

static const int16_t E_s0[] = {30,10, 30,200};
static const int16_t E_s1[] = {30,10, 160,10};
static const int16_t E_s2[] = {30,105, 130,105};
static const int16_t E_s3[] = {30,200, 160,200};
static const TraceGame::Stroke E_strokes[] = {{E_s0,2},{E_s1,2},{E_s2,2},{E_s3,2}};

static const int16_t F_s0[] = {30,10, 30,200};
static const int16_t F_s1[] = {30,10, 160,10};
static const int16_t F_s2[] = {30,105, 130,105};
static const TraceGame::Stroke F_strokes[] = {{F_s0,2},{F_s1,2},{F_s2,2}};

static const int16_t G_s0[] = {170,40, 130,10, 70,10, 30,50, 30,160, 70,200, 130,200, 170,170, 170,110, 120,110};
static const TraceGame::Stroke G_strokes[] = {{G_s0,10}};

static const int16_t H_s0[] = {30,10, 30,200};
static const int16_t H_s1[] = {170,10, 170,200};
static const int16_t H_s2[] = {30,105, 170,105};
static const TraceGame::Stroke H_strokes[] = {{H_s0,2},{H_s1,2},{H_s2,2}};

static const int16_t I_s0[] = {100,10, 100,200};
static const int16_t I_s1[] = {60,10, 140,10};
static const int16_t I_s2[] = {60,200, 140,200};
static const TraceGame::Stroke I_strokes[] = {{I_s0,2},{I_s1,2},{I_s2,2}};

static const int16_t J_s0[] = {130,10, 130,160, 100,200, 60,200, 30,170};
static const int16_t J_s1[] = {60,10, 160,10};
static const TraceGame::Stroke J_strokes[] = {{J_s0,5},{J_s1,2}};

static const int16_t K_s0[] = {40,10, 40,200};
static const int16_t K_s1[] = {170,10, 40,110, 170,200};
static const TraceGame::Stroke K_strokes[] = {{K_s0,2},{K_s1,3}};

static const int16_t L_s0[] = {40,10, 40,200, 170,200};
static const TraceGame::Stroke L_strokes[] = {{L_s0,3}};

static const int16_t M_s0[] = {20,10, 20,200};
static const int16_t M_s1[] = {20,10, 100,120, 180,10, 180,200};
static const TraceGame::Stroke M_strokes[] = {{M_s0,2},{M_s1,4}};

static const int16_t N_s0[] = {30,10, 30,200};
static const int16_t N_s1[] = {30,10, 170,200, 170,10};
static const TraceGame::Stroke N_strokes[] = {{N_s0,2},{N_s1,3}};

static const int16_t O_s0[] = {100,10, 50,10, 20,50, 20,160, 50,200, 150,200, 180,160, 180,50, 150,10, 100,10};
static const TraceGame::Stroke O_strokes[] = {{O_s0,10}};

static const int16_t P_s0[] = {30,10, 30,200};
static const int16_t P_s1[] = {30,10, 130,10, 170,40, 170,70, 130,105, 30,105};
static const TraceGame::Stroke P_strokes[] = {{P_s0,2},{P_s1,6}};

static const int16_t Q_s0[] = {100,10, 50,10, 20,50, 20,160, 50,200, 150,200, 180,160, 180,50, 150,10, 100,10};
static const int16_t Q_s1[] = {130,150, 190,210};
static const TraceGame::Stroke Q_strokes[] = {{Q_s0,10},{Q_s1,2}};

static const int16_t R_s0[] = {30,10, 30,200};
static const int16_t R_s1[] = {30,10, 130,10, 160,40, 160,70, 130,105, 30,105};
static const int16_t R_s2[] = {100,105, 170,200};
static const TraceGame::Stroke R_strokes[] = {{R_s0,2},{R_s1,6},{R_s2,2}};

static const int16_t S_s0[] = {160,40, 130,10, 70,10, 30,40, 30,70, 70,105, 130,105, 170,140, 170,170, 130,200, 70,200, 40,170};
static const TraceGame::Stroke S_strokes[] = {{S_s0,12}};

static const int16_t T_s0[] = {100,10, 100,200};
static const int16_t T_s1[] = {10,10, 190,10};
static const TraceGame::Stroke T_strokes[] = {{T_s0,2},{T_s1,2}};

static const int16_t U_s0[] = {30,10, 30,160, 60,200, 140,200, 170,160, 170,10};
static const TraceGame::Stroke U_strokes[] = {{U_s0,6}};

static const int16_t V_s0[] = {20,10, 100,200, 180,10};
static const TraceGame::Stroke V_strokes[] = {{V_s0,3}};

static const int16_t W_s0[] = {10,10, 50,200, 100,80, 150,200, 190,10};
static const TraceGame::Stroke W_strokes[] = {{W_s0,5}};

static const int16_t X_s0[] = {20,10, 180,200};
static const int16_t X_s1[] = {180,10, 20,200};
static const TraceGame::Stroke X_strokes[] = {{X_s0,2},{X_s1,2}};

static const int16_t Y_s0[] = {20,10, 100,110};
static const int16_t Y_s1[] = {180,10, 100,110, 100,200};
static const TraceGame::Stroke Y_strokes[] = {{Y_s0,2},{Y_s1,3}};

static const int16_t Z_s0[] = {20,10, 180,10, 20,200, 180,200};
static const TraceGame::Stroke Z_strokes[] = {{Z_s0,4}};

// --- Lowercase a-z ---
// Guides: y=10 ascender top, y=70 x-height top, y=160 baseline, y=200 descender bottom
static const int16_t a_s0[] = {130,95, 100,70, 60,90, 55,130, 80,160, 130,140};
static const int16_t a_s1[] = {130,70, 130,160};
static const TraceGame::Stroke a_strokes[] = {{a_s0,6},{a_s1,2}};

static const int16_t b_s0[] = {50,10, 50,160};
static const int16_t b_s1[] = {50,100, 80,50, 130,50, 160,80, 160,130, 130,160, 80,160, 50,130};
static const TraceGame::Stroke b_strokes[] = {{b_s0,2},{b_s1,8}};

static const int16_t c_s0[] = {150,70, 100,50, 60,50, 50,80, 50,140, 60,160, 100,160, 150,140};
static const TraceGame::Stroke c_strokes[] = {{c_s0,8}};

static const int16_t d_s0[] = {150,80, 120,50, 70,50, 40,80, 40,130, 70,160, 120,160, 150,130};
static const int16_t d_s1[] = {150,10, 150,160};
static const TraceGame::Stroke d_strokes[] = {{d_s0,8},{d_s1,2}};

static const int16_t e_s0[] = {50,100, 130,100, 140,80, 130,50, 80,50, 50,70, 60,160, 100,160, 150,140};
static const TraceGame::Stroke e_strokes[] = {{e_s0,9}};

static const int16_t f_s0[] = {140,18, 118,10, 98,22, 92,50, 92,160};
static const int16_t f_s1[] = {62,78, 132,78};
static const TraceGame::Stroke f_strokes[] = {{f_s0,5},{f_s1,2}};

static const int16_t g_s0[] = {138,76, 112,56, 72,62, 48,96, 50,136, 80,160, 122,152, 142,118, 138,76};
static const int16_t g_s1[] = {142,78, 142,165, 126,194, 86,198, 55,178};
static const TraceGame::Stroke g_strokes[] = {{g_s0,9},{g_s1,5}};

static const int16_t h_s0[] = {50,10, 50,160};
static const int16_t h_s1[] = {50,100, 80,50, 130,50, 150,80, 150,160};
static const TraceGame::Stroke h_strokes[] = {{h_s0,2},{h_s1,5}};

static const int16_t i_s0[] = {80,50, 80,160};
static const int16_t i_s1[] = {80,20, 80,25};
static const TraceGame::Stroke i_strokes[] = {{i_s0,2},{i_s1,2}};

static const int16_t j_s0[] = {110,50, 110,160, 80,200, 50,200, 40,180};
static const int16_t j_s1[] = {110,20, 110,25};
static const TraceGame::Stroke j_strokes[] = {{j_s0,5},{j_s1,2}};

static const int16_t k_s0[] = {50,10, 50,160};
static const int16_t k_s1[] = {150,50, 50,100, 140,160};
static const TraceGame::Stroke k_strokes[] = {{k_s0,2},{k_s1,3}};

static const int16_t l_s0[] = {80,10, 80,160};
static const TraceGame::Stroke l_strokes[] = {{l_s0,2}};

static const int16_t m_s0[] = {50,50, 50,160};
static const int16_t m_s1[] = {50,80, 80,50, 120,50, 130,80, 130,160};
static const int16_t m_s2[] = {130,80, 150,50, 180,50, 190,80, 190,160};
static const TraceGame::Stroke m_strokes[] = {{m_s0,2},{m_s1,5},{m_s2,5}};

static const int16_t n_s0[] = {50,50, 50,160};
static const int16_t n_s1[] = {50,80, 80,50, 130,50, 150,80, 150,160};
static const TraceGame::Stroke n_strokes[] = {{n_s0,2},{n_s1,5}};

static const int16_t o_s0[] = {100,50, 60,50, 40,80, 40,130, 60,160, 100,160, 140,130, 140,80, 100,50};
static const TraceGame::Stroke o_strokes[] = {{o_s0,9}};

static const int16_t p_s0[] = {50,50, 50,200};
static const int16_t p_s1[] = {50,100, 80,50, 130,50, 160,80, 160,130, 130,160, 80,160, 50,130};
static const TraceGame::Stroke p_strokes[] = {{p_s0,2},{p_s1,8}};

static const int16_t q_s0[] = {150,80, 120,50, 70,50, 40,80, 40,130, 70,160, 120,160, 150,130};
static const int16_t q_s1[] = {150,50, 150,200};
static const TraceGame::Stroke q_strokes[] = {{q_s0,8},{q_s1,2}};

static const int16_t r_s0[] = {50,50, 50,160};
static const int16_t r_s1[] = {50,80, 80,50, 130,50, 150,70};
static const TraceGame::Stroke r_strokes[] = {{r_s0,2},{r_s1,4}};

static const int16_t s_s0[] = {150,70, 130,50, 80,50, 50,70, 50,90, 80,110, 120,110, 150,130, 150,150, 120,160, 70,160, 50,150};
static const TraceGame::Stroke s_strokes[] = {{s_s0,12}};

static const int16_t t_s0[] = {100,30, 100,150, 110,165, 130,170};
static const int16_t t_s1[] = {60,50, 140,50};
static const TraceGame::Stroke t_strokes[] = {{t_s0,4},{t_s1,2}};

static const int16_t u_s0[] = {50,50, 50,130, 80,160, 130,160, 150,130, 150,50};
static const int16_t u_s1[] = {150,50, 150,160};
static const TraceGame::Stroke u_strokes[] = {{u_s0,6},{u_s1,2}};

static const int16_t v_s0[] = {40,50, 100,160, 160,50};
static const TraceGame::Stroke v_strokes[] = {{v_s0,3}};

static const int16_t w_s0[] = {30,50, 60,160, 100,90, 140,160, 170,50};
static const TraceGame::Stroke w_strokes[] = {{w_s0,5}};

static const int16_t x_s0[] = {40,50, 150,160};
static const int16_t x_s1[] = {150,50, 40,160};
static const TraceGame::Stroke x_strokes[] = {{x_s0,2},{x_s1,2}};

static const int16_t y_s0[] = {40,50, 100,140};
static const int16_t y_s1[] = {150,50, 100,140, 80,190, 50,200};
static const TraceGame::Stroke y_strokes[] = {{y_s0,2},{y_s1,4}};

static const int16_t z_s0[] = {40,50, 150,50, 40,160, 150,160};
static const TraceGame::Stroke z_strokes[] = {{z_s0,4}};

// --- Digits 0-9 ---
/* THE DIGIT ZERO IS A PLAIN NARROW OVAL, NOT A SLASHED ONE.
 *
 * It used to be O_s0 exactly -- the same points, the same width -- with a
 * diagonal stroke added through it. That is the programmer's zero, and it is
 * the wrong thing to put in front of a young player learning to form letters: nobody
 * is taught to draw a line through a nought, and a tracing game teaches the
 * shape it draws.
 *
 * Handwriting separates them by WIDTH instead. A letter O is round and fills
 * its space; a digit zero is a narrow ellipse. So this is O's outline pulled
 * in to x 50..150 against O's 20..180, over the same height, which is the
 * distinction a young player is actually taught to make. */
static const int16_t D0_s0[] = {100,10, 75,15, 50,60, 50,150, 75,195, 125,195, 150,150, 150,60, 125,15, 100,10};
static const TraceGame::Stroke D0_strokes[] = {{D0_s0,10}};

static const int16_t D1_s0[] = {60,50, 100,10, 100,200};
static const int16_t D1_s1[] = {60,200, 140,200};
static const TraceGame::Stroke D1_strokes[] = {{D1_s0,3},{D1_s1,2}};

static const int16_t D2_s0[] = {30,50, 50,20, 100,10, 150,20, 170,50, 170,80, 30,200, 170,200};
static const TraceGame::Stroke D2_strokes[] = {{D2_s0,8}};

static const int16_t D3_s0[] = {40,30, 70,10, 130,10, 160,40, 160,70, 130,100, 100,105, 140,110, 170,140, 170,170, 140,200, 70,200, 40,180};
static const TraceGame::Stroke D3_strokes[] = {{D3_s0,13}};

static const int16_t D4_s0[] = {140,10, 20,140, 180,140};
static const int16_t D4_s1[] = {140,10, 140,200};
static const TraceGame::Stroke D4_strokes[] = {{D4_s0,3},{D4_s1,2}};

static const int16_t D5_s0[] = {40,10, 30,100, 120,90, 160,120, 160,160, 130,200, 60,200, 30,180};
static const int16_t D5_s1[] = {40,10, 160,10};
static const TraceGame::Stroke D5_strokes[] = {{D5_s0,8},{D5_s1,2}};

static const int16_t D6_s0[] = {150,20, 120,10, 70,10, 30,50, 30,160, 60,200, 140,200, 170,170, 170,130, 140,100, 60,100, 30,120};
static const TraceGame::Stroke D6_strokes[] = {{D6_s0,12}};

static const int16_t D7_s0[] = {30,10, 170,10, 80,200};
static const TraceGame::Stroke D7_strokes[] = {{D7_s0,3}};

static const int16_t D8_s0[] = {170,40, 140,10, 60,10, 30,40, 30,70, 55,92, 100,105, 150,120, 180,145, 180,170, 150,200, 50,200, 20,170, 20,145, 50,120, 100,105, 145,92, 170,70, 170,40};
static const TraceGame::Stroke D8_strokes[] = {{D8_s0,19}};

static const int16_t D9_s0[] = {170,40, 140,10, 60,10, 30,40, 30,70, 60,105, 140,105, 170,80, 170,40, 170,160, 140,200, 70,200, 40,180};
static const TraceGame::Stroke D9_strokes[] = {{D9_s0,13}};

const TraceGame::Glyph TRACE_GLYPHS[] = {
    // Uppercase
    {'A', A_strokes, 3}, {'B', B_strokes, 3}, {'C', C_strokes, 1},
    {'D', D_strokes, 2}, {'E', E_strokes, 4}, {'F', F_strokes, 3},
    {'G', G_strokes, 1}, {'H', H_strokes, 3}, {'I', I_strokes, 3},
    {'J', J_strokes, 2}, {'K', K_strokes, 2}, {'L', L_strokes, 1},
    {'M', M_strokes, 2}, {'N', N_strokes, 2}, {'O', O_strokes, 1},
    {'P', P_strokes, 2}, {'Q', Q_strokes, 2}, {'R', R_strokes, 3},
    {'S', S_strokes, 1}, {'T', T_strokes, 2}, {'U', U_strokes, 1},
    {'V', V_strokes, 1}, {'W', W_strokes, 1}, {'X', X_strokes, 2},
    {'Y', Y_strokes, 2}, {'Z', Z_strokes, 1},
    // Lowercase
    {'a', a_strokes, 2}, {'b', b_strokes, 2}, {'c', c_strokes, 1},
    {'d', d_strokes, 2}, {'e', e_strokes, 1}, {'f', f_strokes, 2},
    {'g', g_strokes, 2}, {'h', h_strokes, 2}, {'i', i_strokes, 2},
    {'j', j_strokes, 2}, {'k', k_strokes, 2}, {'l', l_strokes, 1},
    {'m', m_strokes, 3}, {'n', n_strokes, 2}, {'o', o_strokes, 1},
    {'p', p_strokes, 2}, {'q', q_strokes, 2}, {'r', r_strokes, 2},
    {'s', s_strokes, 1}, {'t', t_strokes, 2}, {'u', u_strokes, 2},
    {'v', v_strokes, 1}, {'w', w_strokes, 1}, {'x', x_strokes, 2},
    {'y', y_strokes, 2}, {'z', z_strokes, 1},
    // Digits
    {'0', D0_strokes, 1}, {'1', D1_strokes, 2}, {'2', D2_strokes, 1},
    {'3', D3_strokes, 1}, {'4', D4_strokes, 2}, {'5', D5_strokes, 2},
    {'6', D6_strokes, 1}, {'7', D7_strokes, 1}, {'8', D8_strokes, 1},
    {'9', D9_strokes, 1},
};

static_assert(sizeof(TRACE_GLYPHS) / sizeof(TRACE_GLYPHS[0]) == 62, "TRACE_GLYPHS must have 62 entries");

const uint8_t TRACE_GLYPH_COUNT = sizeof(TRACE_GLYPHS) / sizeof(TRACE_GLYPHS[0]);
