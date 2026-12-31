// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Reads a pack as the engine does and says what is in it, as JSON: test_pack.py
 * holds that against the description it was made from. The structs are
 * wasm/engine/pack.h's own, so a field pack.py puts elsewhere is found out.
 *
 *     cc -std=c17 -I wasm/engine read_pack.c -o read_pack && ./read_pack < pack
 */
#include <stdio.h>
#include <string.h>

#include "pack.h"

static _Alignas(16) uint8_t bytes[65536];
static const bge_pack* P;

static const uint8_t* find(int kind) {
    for (int i = 0; i < P->sections; i++)
        if (P->section[i].kind == kind) return bytes + P->section[i].offset;
    return 0;
}

static void words(bge_ref r) {
    const uint8_t* s = find(BGE_S_STRINGS) + r;
    printf("\"");
    for (int i = 1; i <= s[0]; i++)
        printf(s[i] < 32 || s[i] > 126 || s[i] == '"' || s[i] == '\\' ? "\\u%04x" : "%c", s[i]);
    printf("\"");
}

static void pic(int n) {
    const uint16_t* t = (const uint16_t*)find(BGE_S_PICS);
    if (n == BGE_NO_PIC) { printf("null"); return; }
    if (n >= t[0]) { printf("\"NO SUCH PICTURE\""); return; }
    const uint8_t* p = (const uint8_t*)t + t[1 + n];
    printf("\"");
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16;) {
            int b = *p++, n_ = b >> 4 ? b >> 4 : (b & 15) + 1;
            for (int i = 0; i < n_; i++) printf("%c", b >> 4 ? "0123456789abcdef"[b & 15] : '.');
            x += n_;
        }
    printf("\"");
}

static void glyph(int n) {
    const uint16_t* t = (const uint16_t*)find(BGE_S_GLYPHS);
    const uint8_t* p = (const uint8_t*)t + t[3 + n];
    printf("[");
    for (int s = *p++; s > 0; s--) {
        printf("[");
        for (int k = *p++; k > 0; k--, p += 2) printf("[%d,%d]%s", p[0], p[1], k > 1 ? "," : "");
        printf("]%s", s > 1 ? "," : "");
    }
    printf("]");
}

#define EACH(n) for (int i = 0; i < (n); i++, printf("%s", i < (n) ? "," : ""))

int main(void) {
    size_t got = fread(bytes, 1, sizeof bytes, stdin);
    P = (const bge_pack*)bytes;
    if (memcmp(P->magic, "BGP1", 4) || P->format != BGE_FORMAT || P->total != got || got % 4) return 1;
    for (int i = 0; i < P->sections; i++)
        if (P->section[i].offset % 4 || P->section[i].offset + P->section[i].bytes > got || P->section[i].zero) return 2;
    const bge_meta* m = (const bge_meta*)find(BGE_S_META);
    printf("{\"parts_bits\":%d,\"flags\":%d,\"page\":%d,\"item\":%d,\"arena\":%d,\"title\":", P->parts, P->flags, P->page, P->item,
           P->arena);
    words(m->title);
    printf(",\"look\":[%d,%d,%d],\"parts\":[", m->ground, m->ink, m->accent);
    EACH(m->parts) printf("%d", m->part[i]);
    printf("],\"pages\":[");
    const uint8_t* g = find(BGE_S_PAGES);
    const bge_page* page = (const bge_page*)(g + 2);
    EACH(*(const uint16_t*)g) {
        printf("{\"kind\":%d,\"picture\":", page[i].kind);
        pic(page[i].pic);
        printf(",\"words\":[");
        for (int j = 0; j < 3; j++) { words(page[i].words[j]); printf(j < 2 ? "," : "],\"buttons\":["); }
        for (int j = 0; j < 2; j++) {
            words(page[i].button[j].label);
            printf(",%d%s", page[i].button[j].goes, j ? "]}" : ",");
        }
    }
    const bge_numbers* n = (const bge_numbers*)find(BGE_S_NUMBERS);
    const bge_sounds* c = (const bge_sounds*)find(BGE_S_SOUNDS);
    printf("],\"numbers\":[%d,%d,%d,%d,%d,%d],\"sounds\":[%d,%d,%d,%d]", n->lives, n->seconds, n->goal, n->stages, n->speed,
           n->harder, c->good, c->bad, c->win, c->lose);
    for (int part = 0; part < BGE_PARTS; part++) {
        const void* v = find(BGE_S_PART + part);
        if (!v) continue;
        printf(",\"part%d\":[", part);
        if (part == BGE_P_CHOOSE) {
            const bge_choose* b = v;
            printf("%d", b->mixed);
            for (int i = 0; i < b->count; i++) {
                const bge_choose_item* t = &b->item[i];
                printf(",["); words(t->ask); printf(","); words(t->answer);
                for (int j = 0; j < 3; j++) { printf(","); words(t->wrong[j]); }
                printf(","); pic(t->pic); printf(",%d]", t->count);
            }
        } else if (part == BGE_P_TRACE) {
            const bge_trace* b = v;
            const uint16_t* box = (const uint16_t*)find(BGE_S_GLYPHS);
            printf("%d,%d,%d,[%d,%d]", b->guide, b->care, b->round, box[0], box[1]);
            for (int i = 0; i < b->count; i++) {
                printf(",["); words(b->item[i].label); printf(","); words(b->item[i].word); printf(","); pic(b->item[i].pic);
                printf(","); glyph(b->item[i].glyph); printf("]");
            }
        } else if (part == BGE_P_MOVE) {
            const bge_move* b = v;
            printf("%d,", b->steer); pic(b->throw_pic);
            printf(",%d,%d,%d,%d,%d", b->throw_way, b->throws, b->power, b->lasts, ((const uint8_t*)b)[7]);
            for (int i = 0; i < b->count; i++) {
                const bge_thing* t = &b->thing[i];
                printf(",["); pic(t->pic);
                printf(",%d,%d,%d,%d,%d,%d,%d]", t->moves, t->touch, t->many, t->big, t->hit, t->away, t->rare);
            }
        } else if (part == BGE_P_BOARD) {
            const bge_board* b = v;
            printf("%d,%d,[", b->rows, b->cols);
            EACH(6) { printf("["); pic(b->legend[i].pic); printf(",%d]", b->legend[i].is); }
            printf("],[");
            EACH(b->rows * b->cols) printf("%d", b->cell[i]);
            printf("]");
        } else if (part == BGE_P_CARDS) {
            const bge_cards* b = v;
            EACH(b->count) {
                printf("["); words(b->pair[i].a); printf(","); words(b->pair[i].b); printf(",");
                pic(b->pair[i].a_pic); printf(","); pic(b->pair[i].b_pic); printf("]");
            }
        } else if (part == BGE_P_STORY) {
            const bge_story* b = v;
            EACH(b->count) {
                printf("["); words(b->scene[i].text); printf(","); pic(b->scene[i].pic); printf(",%d", b->scene[i].choices);
                for (int j = 0; j < 2; j++) { printf(","); words(b->scene[i].choice[j].say); printf(",%d", b->scene[i].choice[j].to); }
                printf("]");
            }
        } else if (part == BGE_P_BEAT) {
            const bge_beat* b = v;
            printf("%d,%d,\"", b->tempo, b->quicken);
            for (int i = 0; i < b->steps; i++) printf("%c", b->hit[i / 8] >> i % 8 & 1 ? 'x' : '.');
            printf("\"");
        } else {
            const bge_sort* b = v;
            printf("%d", b->bins);
            for (int i = 0; i < b->bins + b->count; i++) {
                printf(",["); words(b->row[i].name); printf(","); pic(b->row[i].pic); printf(",%d]", b->row[i].bin);
            }
        }
        printf("]");
    }
    printf("}\n");
    return 0;
}
