// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* wasm3 loading a game as src/wasm/WasmApp.cpp does, with every allocation
 * failing once by itself, once with all that follow, and with every amount of
 * memory from none to plenty. wasm/stuck/no_memory.py builds it with the
 * sanitizers, which are what judges it, and runs it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include "wasm3.h"
#include "m3_env.h"
#include "m3_compile.h"
void *__real_calloc(size_t, size_t); void *__real_realloc(void *, size_t); void __real_free(void *);
static long room = -1, held, peak, nth, failAt = -1; static int onlyOne, counting;
static int refuse(long more) {
    if (!counting) return 0;
    ++nth;
    if (failAt >= 0 && (onlyOne ? nth == failAt : nth >= failAt)) return 1;
    return room >= 0 && held + more > room;
}
void *__wrap_calloc(size_t n, size_t s) {
    if (refuse((long)(n * s))) return NULL;
    void *p = __real_calloc(n, s);
    if (p && counting) { held += malloc_usable_size(p); if (held > peak) peak = held; }
    return p;
}
void *__wrap_realloc(void *o, size_t s) {
    long was = o ? (long)malloc_usable_size(o) : 0;
    if (refuse((long)s)) return NULL;                 /* both are held for a moment */
    void *p = __real_realloc(o, s);
    if (p && counting) { held += (long)malloc_usable_size(p) - was; if (held > peak) peak = held; }
    return p;
}
void __wrap_free(void *p) { if (p && counting) held -= malloc_usable_size(p); __real_free(p); }
M3Result m3_Yield(void) { return m3Err_none; }
static m3ApiRawFunction(nothing) { (void)runtime; (void)_ctx; (void)_sp; (void)_mem; return m3Err_none; }

#ifndef STEP
#define STEP 64
#endif
static long codePage, other, loaded, wrong;
static const char *load(const uint8_t *file, uint32_t size) {
    M3Result r = NULL; IM3Runtime rt = NULL; IM3Module mod = NULL; IM3Function f = NULL;
    IM3Environment env = m3_NewEnvironment();
    if (!env) return "environment";
    rt = m3_NewRuntime(env, 1024, NULL);
    if (!rt) { r = "runtime"; goto out; }
    r = m3_ParseModule(env, &mod, file, size);
    if (r) { mod = NULL; goto out; }
    rt->memoryLimit = 48 * 1024;
    r = m3_LoadModule(rt, mod);
    if (r) { m3_FreeModule(mod); goto out; }
    for (u32 i = 0; i < mod->numFuncImports; ++i) {
        IM3Function im = &mod->functions[i];
        r = m3_LinkRawFunctionEx(mod, im->import.moduleUtf8, im->import.fieldUtf8, NULL, nothing, NULL);
        if (r) goto out;
    }
    for (u32 i = 0; i < mod->numFunctions && !r; ++i)
        if (mod->functions[i].wasm && !mod->functions[i].compiled) r = CompileFunction(&mod->functions[i]);
    if (r) goto out;
    r = m3_FindFunction(&f, rt, "init"); if (r) goto out;
    r = m3_FindFunction(&f, rt, "frame");
out:
    if (rt) m3_FreeRuntime(rt);
    m3_FreeEnvironment(env);
    return r;
}
static void once(const uint8_t *b, uint32_t n, const char *how, long at) {
    held = nth = 0; counting = 1;
    const char *r = load(b, n);
    counting = 0;
    if (held) { printf("LEFT BEHIND %ld bytes, %s %ld: %s\n", held, how, at, r ? r : "loaded"); exit(1); }
    if (!r) ++loaded; else if (r == m3Err_mallocFailedCodePage) ++codePage;
    else if (r != m3Err_mallocFailed && strcmp(r, "environment") && strcmp(r, "runtime")) {
        ++other; ++wrong; if (other < 6) printf("  another answer, %s %ld: %s\n", how, at, r); }
}
int main(int c, char **v) {
    for (int g = 1; g < c; ++g) {
        FILE *f = fopen(v[g], "rb"); static uint8_t big[1 << 20];
        size_t n = fread(big, 1, sizeof big, f); fclose(f);
        uint8_t *b = malloc(n); memcpy(b, big, n);
        codePage = other = loaded = peak = 0; room = failAt = -1;
        once(b, n, "all of it", 0);
        if (!loaded) { printf("%s does not load at all\n", v[g]); return 1; }
        long most = peak, count = nth, tries = 0;
        for (onlyOne = 0; onlyOne < 2; ++onlyOne)
            for (failAt = 1; failAt <= count; ++failAt, ++tries) once(b, n, onlyOne ? "only allocation" : "from allocation", failAt);
        failAt = -1;
        for (room = 0; room <= most + 4096; room += STEP, ++tries) once(b, n, "room", room);
        room = -1;
        printf("%-28s %6zu B, takes %6ld in %4ld allocations: %6ld tries, %ld loaded, %ld said code page, %ld said something else\n",
               strrchr(v[g], '/') + 1, n, most, count, tries, loaded, codePage, other);
        free(b); fflush(stdout);
    }
    if (wrong) { puts("a load that had no memory said something else"); return 1; }
    puts("no crash, nothing left behind");
}
