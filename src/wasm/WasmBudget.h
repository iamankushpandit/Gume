// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "wasm/WasmDepth.h"

/* What a game from a card takes of a console's memory, and what a console has
 * to give: the numbers once, and the sum done with them. Pure and header-only,
 * so test/host/wasm_budget_test.cpp compiles it as it is. tools/wasm_budget.py
 * reads the same numbers from here for whoever packs a game
 * (tools/pack_card_games.py) or makes one (tools/game_maker/card.py). Never
 * write one of them anywhere else.
 *
 * There are two sums, because a game that fits must never be refused. fits()
 * rounds up, and is for whoever makes a game: what it allows, fits. The console
 * goes by cannotFit(), the least a game can take, before it loads one, and then
 * by what is really left (WasmApp.cpp, compileJob() and load()).
 *
 * Free memory here is what an allocation can be given: heap_caps_get_free_size(
 * MALLOC_CAP_8BIT). ESP.getFreeHeap() counts more, see NOT_USABLE. On an
 * ESP32-S3 that includes megabytes of extra memory, which a game can have; what
 * must stay free for the radio and the console is the chip's own
 * (WasmMemory.h), and with the extra counted in it was never found missing.
 *
 * Where the costs are from: the log's `heap after ...` lines for five games in
 * Espressif's QEMU (wasm/stuck/on_chip.py, 29 December 2026), and for the one
 * of them that ran on a 2.8-inch board (docs/wasm-spike/) the same figures
 * there to within 20 bytes a stage. What a console has free is another matter:
 * see START_FREE. */
namespace WasmBudget {

/* The most any console takes, whatever it has: the largest file it reads, and
 * the largest memory it gives a game of the 64 KB page every game declares. */
constexpr uint32_t FILE_MAX = 64 * 1024;
constexpr uint32_t MEMORY_MAX = 48 * 1024;

/* What ESP.getFreeHeap() counts and nothing can be put in: the rest of the
 * chip's instruction memory after the program's own (6,788 bytes in this
 * version), which takes whole words only. Every figure in the older logs and in
 * WasmDepth.h has it in. */
constexpr uint32_t NOT_USABLE = 7 * 1024;

/* What the smallest consoles have free as a game opens: the ESP32 boards
 * without extra memory, with a Wi-Fi network set up, once the station is
 * stopped for the game. NOT MEASURED ON A BOARD with this version:
 * getFreeHeap() said 41 to 49 KB on the 4-inch, and this version's own static
 * RAM is 2 KB more, so 39 at the least. Every board with this chip is taken
 * for one of these. With no network set up a 2.8-inch board had 97 KB. */
constexpr uint32_t START_FREE = 32 * 1024;
static_assert(START_FREE + NOT_USABLE == 39 * 1024, "the least getFreeHeap() is expected to say");

/* What a game must leave free for as long as it is open, for the radio and the
 * console. On the 4-inch board the radio found no memory and restarted the
 * console with 7 KB left by getFreeHeap(), so next to nothing; 8.7 KB, so 2 KB,
 * was enough. */
constexpr uint32_t KEEP_FREE = 2 * 1024;

/* And for the tenth of a second it takes to load, while the file is still held
 * beside what is made of it. */
constexpr uint32_t KEEP_LOADING = 1 * 1024;

/* What opening the card takes, given back as it is closed: a game's file is
 * read with it open, so for that moment both are held. Nearly all of it is one
 * block, CARD_BLOCK: 6,248 bytes and 4,136 for each of the two files that may
 * be open (esp_vfs_fat_register() in the core's libfatfs.a). WORKED OUT, NOT
 * MEASURED ON A BOARD, so whether a game is too big goes by it in the careful
 * sum alone. The files are read with open() and not as the core's File, which
 * takes 4 KB more for each (WasmFilesEsp32.cpp). */
constexpr uint32_t CARD = 15 * 1024;
constexpr uint32_t CARD_BLOCK = 14520;
static_assert(CARD_BLOCK < CARD, "the block is most of what the card takes, not all");

/* Whether the card can be opened with `free` bytes left, `largest` of them in
 * one piece, and leave `keep`: KEEP_FREE while a game is open. Asked before a
 * game's data file or save is touched, because opening the card with less
 * takes what the radio needs. */
constexpr bool cardFits(uint32_t free, uint32_t largest, uint32_t keep) {
    return free >= CARD + keep && largest >= CARD_BLOCK;
}

/* wasm3's environment and runtime, its 1 KB of values among them. */
constexpr uint32_t RUNTIME = 2360;
/* What wasm3 keeps of a game besides its code: for every function, the
 * console's calls it uses included, and once. */
constexpr uint32_t EACH_FUNCTION = 88;
constexpr uint32_t FUNCTIONS = 600;
/* The least of it: wasm3's record of one, which WasmApp.cpp holds to its size. */
constexpr uint32_t LEAST_FUNCTION = 64;
/* Beside the game's own memory: its header and the page its first values are
 * worked out in. */
constexpr uint32_t MEMORY = 1080;
/* The code, made ready to run: 2.4 to 3.1 bytes for one of the file's, in
 * pages. */
constexpr uint32_t CODE_TENTHS = 31;
constexpr uint32_t CODE_PAGE = 1040;

/* What of a .wasm decides it. */
struct Parts {
    uint32_t file = 0;        // the whole file
    uint32_t functions = 0;   // its own and the console's it calls
    uint32_t code = 0;        // the code section
};

/* The memory a game is given: what it says it uses (its __heap_base), in whole
 * KB, and never more than `most`: MEMORY_MAX, or less where its listing asks
 * for less. One that does not say gets the most. */
constexpr uint32_t memoryFor(uint32_t says, uint32_t most) {
    return says == 0 || says > most || ((says + 1023u) & ~1023u) > most ? most : (says + 1023u) & ~1023u;
}

/* What it holds for as long as it is open, the interpreter's stack apart. */
constexpr uint32_t playing(const Parts& p, uint32_t memory) {
    return RUNTIME + FUNCTIONS + p.functions * EACH_FUNCTION + memory + MEMORY +
           (p.code * CODE_TENTHS / 10 + CODE_PAGE - 1) / CODE_PAGE * CODE_PAGE;
}

/* The least it can hold while it loads, its file with it. Its code is taken for
 * no more than it is in the file; the least measured was 2.4 times that. */
constexpr uint32_t atLeast(const Parts& p, uint32_t memory) {
    return RUNTIME + p.functions * LEAST_FUNCTION + memory + p.code + p.file;
}

/* Whether `free` bytes, counted as for fits(), are too few whatever happens. */
constexpr bool cannotFit(const Parts& p, uint32_t memory, uint32_t free) {
    return atLeast(p, memory) > free;
}

/* Whether it surely fits in `free` bytes, counted with the stack already taken
 * and the file not yet read: it can be read from the card and loaded, and
 * leaves what a console needs.
 * No for a game that may fit all the same, by an eighth at the most. */
constexpr bool fits(const Parts& p, uint32_t memory, uint32_t free) {
    return playing(p, memory) + KEEP_FREE <= free && playing(p, memory) + p.file + KEEP_LOADING <= free &&
           p.file + CARD + KEEP_LOADING <= free;
}

/* What `fits` is given on the smallest console. */
constexpr uint32_t SMALLEST_FREE = START_FREE - (WasmDepth::GAME_DEPTH + WasmDepth::KEEP_BACK);

namespace detail {

struct Reader {
    const uint8_t* p;
    const uint8_t* end;
    bool ok = true;

    uint8_t byte() {
        if (p >= end) {
            ok = false;
            return 0;
        }
        return *p++;
    }
    uint32_t leb() {
        uint32_t v = 0;
        for (int shift = 0; shift < 35; shift += 7) {
            const uint8_t b = byte();
            v |= static_cast<uint32_t>(b & 0x7F) << shift;
            if (!(b & 0x80)) return v;
        }
        ok = false;
        return 0;
    }
    void skip(uint32_t n) {
        if (n > static_cast<size_t>(end - p)) {
            ok = false;
            p = end;
        } else {
            p += n;
        }
    }
};

}  // namespace detail

/* The parts of a .wasm. false for a file that is not one or ends too early:
 * wasm3 says what is wrong with it, and nothing here reads past its end. */
inline bool read(const uint8_t* file, uint32_t bytes, Parts& out) {
    constexpr uint8_t MAGIC[8] = {0, 'a', 's', 'm', 1, 0, 0, 0};
    constexpr uint8_t SECTION_IMPORTS = 2, SECTION_FUNCTIONS = 3, SECTION_CODE = 10;
    out = Parts{};
    out.file = bytes;
    if (bytes < sizeof(MAGIC)) return false;
    for (size_t i = 0; i < sizeof(MAGIC); ++i) {
        if (file[i] != MAGIC[i]) return false;
    }
    detail::Reader r{file + sizeof(MAGIC), file + bytes};
    while (r.p < r.end) {
        const uint8_t id = r.byte();
        const uint32_t size = r.leb();
        if (!r.ok || size > static_cast<size_t>(r.end - r.p)) return false;
        detail::Reader s{r.p, r.p + size};
        if (id == SECTION_FUNCTIONS) {
            const uint32_t n = s.leb();
            if (n > size) return false;   // a function is a byte here at the least
            out.functions += n;
        } else if (id == SECTION_CODE) {
            out.code += size;
        } else if (id == SECTION_IMPORTS) {
            for (uint32_t n = s.leb(); n > 0 && s.ok; --n) {
                s.skip(s.leb());   // the module, and the name
                s.skip(s.leb());
                const uint8_t kind = s.byte();
                if (kind == 0) {
                    ++out.functions;
                    s.leb();
                } else if (kind == 3) {
                    s.skip(2);
                } else {   // a table or a memory: its limits
                    if (kind == 1) s.byte();
                    const uint8_t flags = s.byte();
                    s.leb();
                    if (flags & 1) s.leb();
                }
            }
        }
        if (!s.ok) return false;
        r.p += size;
    }
    return true;
}

}  // namespace WasmBudget
