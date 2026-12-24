// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* gen_lang.py's rasteriser, as a program: FreeType 2.13.2 built from source
 * without HarfBuzz, as Ubuntu builds it, so that the glyphs it draws are
 * Ubuntu's to the pixel on any computer. Built with Emscripten and run under
 * Node by tools/game_maker (CMakeLists.txt beside this file).
 *
 *   node ftraster.js FONT
 *   stdin:  "i <code>"            ->  "<glyph index>"
 *           "g <index> <pixels>"  ->  "<w> <h> <left> <top> <advance> <bits>"
 *
 * Exactly the calls Raster in gen_lang.py makes, with the same flags; the
 * bits are the bitmap's rows, 0 and 1, read the way gen_lang reads them. */

#include <ft2build.h>
#include FT_FREETYPE_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* RENDER, NO_BITMAP, FORCE_AUTOHINT, TARGET_MONO: gen_lang's Raster.FLAGS. */
#define FLAGS (4 | 8 | 0x20 | (2 << 16))

int main(int argc, char** argv) {
    FT_Library lib;
    FT_Face face;
    if (argc < 2 || FT_Init_FreeType(&lib) || FT_New_Face(lib, argv[1], 0, &face)) {
        fprintf(stderr, "ftraster: cannot open %s\n", argc > 1 ? argv[1] : "(no font)");
        return 1;
    }
    char line[128];
    while (fgets(line, sizeof line, stdin)) {
        unsigned long code;
        unsigned index;
        double pixels;
        if (sscanf(line, "i %lu", &code) == 1) {
            printf("%u\n", FT_Get_Char_Index(face, code));
        } else if (sscanf(line, "g %u %lf", &index, &pixels) == 2) {
            /* Python's round() is half to even; lround is half away. The
             * sizes are 64ths of whole or half pixels, so both agree. */
            FT_Set_Char_Size(face, 0, (FT_F26Dot6)lround(pixels * 64), 72, 72);
            if (FT_Load_Glyph(face, index, FLAGS)) {
                printf("err\n");
            } else {
                FT_GlyphSlot s = face->glyph;
                FT_Bitmap* b = &s->bitmap;
                printf("%u %u %d %d %ld ", b->width, b->rows, s->bitmap_left, s->bitmap_top,
                       (long)lround(s->advance.x / 64.0));
                for (unsigned y = 0; y < b->rows; ++y)
                    for (unsigned x = 0; x < b->width; ++x)
                        putchar('0' + ((b->buffer[y * b->pitch + (x >> 3)] >> (7 - (x & 7))) & 1));
                putchar('\n');
            }
        } else {
            printf("err\n");
        }
        fflush(stdout);
    }
    return 0;
}
