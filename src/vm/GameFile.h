// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <cstddef>
#include <cstring>

#include "vm/Pages.h"
#include "vm/Picture.h"
#include "vm/Vm.h"
#include "vm/Window.h"

/* game.rv: ONE FILE HOLDS A WHOLE GAME, the same on every console.
 *
 *   header        512 bytes, GameHead below
 *   program       code and everything it only reads
 *   first values  what its memory starts as
 *   pictures      a list, then the pictures
 *   sums          a CRC-32 for every 512 bytes before them
 *
 * Each part begins at a multiple of 512, filled with zeros to the next one.
 * A place in the file is a place in the game, up to the end of the program;
 * what comes after is the console's to read and the game cannot reach it.
 *
 * OPENING one is a single pass over all of it (open()): the bytes go to
 * whoever works out the SHA-256 an approval is for, and in the same pass the
 * sums of the program are kept. So what runs is what was approved, and a card
 * changed in the middle of a game is seen at the next piece. What is not kept
 * whole, the sums of the pictures, is held to sums that are.
 *
 * Pure; test/host/vm_game_file_test.cpp. tools/pack_rv.py writes the file. */

namespace Vm {

struct GameHead {
    static constexpr uint32_t MAGIC = 0x31565242;   // BRV1
    static constexpr uint16_t LAYOUT = 1;
    uint32_t magic;
    uint16_t layout, api;                  // api: the lowest it needs
    uint32_t bytes;                        // the whole file
    uint32_t program, data;                // where the program ends; bytes of first values, there
    uint32_t changes, stack;               // its memory, and the stack above
    uint32_t init, frame, redraw;          // addresses; init and redraw may be 0
    uint32_t pictures, count;              // where the list is, and its rows
    uint32_t sums, sumOfSums;
    uint32_t pack, packFormat, packParts;  // a game maker's; nothing here reads them
    uint32_t sumOfHead;
};
static_assert(sizeof(GameHead) == 72, "as the packer writes it");

struct PictureRow {
    uint16_t number, w, h;
    uint8_t form, zero;
    uint32_t at, bytes;
};
static_assert(sizeof(PictureRow) == 16, "as the packer writes it");

/* Is given every byte of the file, in order. */
struct Hasher {
    virtual ~Hasher() = default;
    virtual void more(const uint8_t* bytes, uint32_t n) = 0;
};

class GameFile : public Album {
public:
    static constexpr uint32_t FILE_MAX = 4 * 1024 * 1024, PICTURES_MAX = 4096, STACK_LEAST = 512;

    enum class Is : uint8_t { Good, NotAGame, Newer, Damaged, Unread, NoMemory, Stopped };

    ~GameFile() { close(); }

    /* What the first piece says, before anything else of the file is read.
     * `size`: the file's own; `api`: the newest this console has. */
    static Is judge(const uint8_t (&piece)[PIECE], uint32_t size, uint16_t api, GameHead& h) {
        memcpy(&h, piece, sizeof(h));
        if (h.magic != GameHead::MAGIC) return Is::NotAGame;
        if (h.layout > GameHead::LAYOUT) return Is::Newer;   // its head may be another one
        if (h.layout != GameHead::LAYOUT || sumOf(piece, offsetof(GameHead, sumOfHead)) != h.sumOfHead) return Is::Damaged;
        if (h.api > api) return Is::Newer;
        const auto even = [](uint32_t v, uint32_t to) { return v % to == 0; };
        const auto starts = [&](uint32_t at) { return at >= PROGRAM_AT + PIECE && at - PROGRAM_AT < h.program && even(at, 4); };
        if (h.bytes != size || size > FILE_MAX || !even(h.program, PIECE) || h.program <= PIECE || h.program > PROGRAM_MAX) return Is::Damaged;
        if (!even(h.changes, 16) || !even(h.stack, 16) || h.stack < STACK_LEAST || h.stack > MEMORY_MAX || h.changes > MEMORY_MAX - h.stack) return Is::Damaged;
        if (h.data > h.changes || !starts(h.frame) || (h.init && !starts(h.init)) || (h.redraw && !starts(h.redraw))) return Is::Damaged;
        if (!even(h.sums, PIECE) || h.sums > size) return Is::Damaged;
        /* Below every sum is of numbers held to a limit above, so none wraps. */
        const uint32_t dataEnds = h.program + filled(h.data);
        if (h.count > PICTURES_MAX || (h.pictures == 0) != (h.count == 0)) return Is::Damaged;
        if (h.count && (!even(h.pictures, PIECE) || h.pictures < dataEnds || h.pictures > h.sums || h.sums - h.pictures < filled(h.count * sizeof(PictureRow)))) return Is::Damaged;
        if (h.sums < dataEnds || size - h.sums != filled(h.sums / PIECE * 4)) return Is::Damaged;
        return Is::Good;
    }

    /* The whole file once, from the start. `whole` may be null: then no
     * approval is asked for and only the file's own sums are looked at.
     * Anything but Good, and nothing is held. */
    Is open(PieceSource& file, uint32_t size, uint16_t api, Env& env, Hasher* whole) {
        close();
        file_ = &file;
        env_ = &env;
        const Is is = pass(size, api, whole);
        if (is != Is::Good) close();
        return is;
    }

    void close() {
        if (!env_) return;
        for (void* p : {static_cast<void*>(kept_), static_cast<void*>(sumsPiece_), static_cast<void*>(rows_)})
            if (p) env_->give(p);
        kept_ = nullptr;
        sumsPiece_ = nullptr;
        rows_ = nullptr;
        env_ = nullptr;
        file_ = nullptr;
        head_ = {};
    }

    const GameHead& head() const { return head_; }
    Room room() const { return {head_.changes + head_.stack, head_.program}; }
    const uint32_t* sums() const { return kept_; }   // of the program, for Pages
    bool isOpen() const { return env_ != nullptr; }

    /* The game's memory as it begins. `memory` has room().memory bytes. */
    bool firstValues(uint8_t* memory) {
        memset(memory, 0, head_.changes + head_.stack);
        uint8_t* const piece = static_cast<uint8_t*>(env_->take(PIECE));
        bool all = piece != nullptr;
        for (uint32_t done = 0; all && done < head_.data; done += PIECE) {
            all = read(head_.program + done, piece, PIECE);
            if (all) memcpy(memory + done, piece, head_.data - done < PIECE ? head_.data - done : PIECE);
        }
        if (piece) env_->give(piece);
        return all;
    }

    /* ---- the pictures ---- */

    Env& env() override { return *env_; }

    /* The one of exactly this size, or else the drawing. The list is sorted by
     * number, width and height. */
    uint32_t find(int32_t number, int32_t w, int32_t h) override {
        if (number < 1 || number > 0xFFFF || !head_.count) return 0;
        uint32_t low = 0, high = head_.count;
        while (low < high) {                      // the first with this number
            const uint32_t mid = (low + high) / 2;
            const PictureRow* r = row(mid);
            if (!r) return LOST;
            if (r->number < number) low = mid + 1;
            else high = mid;
        }
        uint32_t drawing = 0;
        for (; low < head_.count; ++low) {
            const PictureRow* r = row(low);
            if (!r) return LOST;
            if (r->number != number) break;
            const bool exact = r->form == PICTURE_PACKED && r->w == w && r->h == h;
            if (!exact && r->form != PICTURE_DRAWING) continue;
            const uint32_t from = head_.pictures + filled(head_.count * sizeof(PictureRow));
            if (r->at % PIECE || r->at < from || r->at >= head_.sums || r->bytes > head_.sums - r->at) return LOST;
            if (exact) return r->at;
            drawing = r->at;
        }
        return drawing;
    }

    /* Pieces of what comes before the sums, each held to its own. */
    bool read(uint32_t at, uint8_t* dst, uint32_t bytes) override {
        if (!env_ || at % PIECE || bytes % PIECE || at >= head_.sums || bytes > head_.sums - at) return false;
        for (int tries = 0; tries < 2; ++tries) {
            if (!file_->read(at, dst, bytes)) return false;
            bool right = true;
            for (uint32_t k = 0; right && k < bytes; k += PIECE) {
                uint32_t sum = 0;
                if (!sumFor((at + k) / PIECE, sum)) return false;
                right = sumOf(dst + k, PIECE) == sum;
            }
            if (right) return true;
        }
        return false;
    }

    static constexpr uint32_t filled(uint32_t n) { return (n + PIECE - 1) / PIECE * PIECE; }

private:
    static constexpr uint32_t IN_PIECE = PIECE / 4, NOTHING = 0xFFFFFFFFu;

    uint32_t programPieces() const { return head_.program / PIECE; }

    Is pass(uint32_t size, uint16_t api, Hasher* whole) {
        sumsPiece_ = static_cast<uint32_t*>(env_->take(PIECE));
        uint8_t(*piece)[PIECE] = reinterpret_cast<uint8_t(*)[PIECE]>(sumsPiece_);
        if (!piece) return Is::NoMemory;
        sumsAt_ = rowsAt_ = NOTHING;
        if (size < 3 * PIECE) return Is::NotAGame;
        if (!file_->read(0, *piece, PIECE)) return Is::Unread;
        const Is is = judge(*piece, size, api, head_);
        if (is != Is::Good) return is;
        if (whole) whole->more(*piece, PIECE);
        if (head_.count && !(rows_ = static_cast<uint8_t*>(env_->take(PIECE)))) return Is::NoMemory;
        /* A sum for each piece of the program, and for each piece of sums. */
        const uint32_t own = programPieces(), tables = (size - head_.sums) / PIECE;
        kept_ = static_cast<uint32_t*>(env_->take((own + tables) * 4));
        if (!kept_) return Is::NoMemory;
        kept_[0] = 0;   // the header's: no game may run or read it, and 0 is not its sum

        /* More at a time where there is room for the moment: a card gives
         * eight pieces in little more than the time of one. */
        uint32_t lot = 4096;
        uint8_t* big = static_cast<uint8_t*>(env_->take(lot));
        if (!big) { big = *piece; lot = PIECE; }
        const Is read = rest(size, whole, big, lot);
        if (big != *piece) env_->give(big);
        return read;
    }

    Is rest(uint32_t size, Hasher* whole, uint8_t* buf, uint32_t lot) {
        const uint32_t own = programPieces();
        uint32_t sumOfSums = 0xFFFFFFFFu, left = head_.sums / PIECE * 4;
        for (uint32_t at = PIECE; at < size;) {
            if (!env_->keepGoing()) return Is::Stopped;
            const uint32_t n = size - at < lot ? size - at : lot;
            if (!file_->read(at, buf, n)) return Is::Unread;
            if (whole) whole->more(buf, n);
            for (uint32_t k = 0; k < n; k += PIECE, at += PIECE) {
                const uint32_t p = at / PIECE;
                if (p < own) kept_[p] = sumOf(buf + k, PIECE);
                if (at < head_.sums) continue;
                const uint32_t t = (at - head_.sums) / PIECE, here = left < PIECE ? left : PIECE;
                kept_[own + t] = sumOf(buf + k, PIECE);
                sumOfSums = sumMore(sumOfSums, buf + k, here);
                left -= here;
                /* The program is held to the file's own sums here, the rest
                 * as it is read. */
                for (uint32_t i = 0; i < here / 4 && t * IN_PIECE + i < own; ++i) {
                    uint32_t said;
                    memcpy(&said, buf + k + i * 4, 4);
                    if (t * IN_PIECE + i && said != kept_[t * IN_PIECE + i]) return Is::Damaged;
                }
            }
        }
        return ~sumOfSums == head_.sumOfSums ? Is::Good : Is::Damaged;
    }

    bool sumFor(uint32_t piece, uint32_t& sum) {
        if (piece < programPieces()) { sum = kept_[piece]; return true; }
        const uint32_t t = piece / IN_PIECE;
        if (sumsAt_ != t) {
            sumsAt_ = NOTHING;
            bool right = false;
            for (int tries = 0; tries < 2 && !right; ++tries) {
                if (!file_->read(head_.sums + t * PIECE, reinterpret_cast<uint8_t*>(sumsPiece_), PIECE)) return false;
                right = sumOf(sumsPiece_, PIECE) == kept_[programPieces() + t];
            }
            if (!right) return false;
            sumsAt_ = t;
        }
        sum = sumsPiece_[piece % IN_PIECE];
        return true;
    }

    const PictureRow* row(uint32_t i) {
        constexpr uint32_t EACH = PIECE / sizeof(PictureRow);
        if (rowsAt_ != i / EACH) {
            rowsAt_ = NOTHING;
            if (!read(head_.pictures + i / EACH * PIECE, rows_, PIECE)) return nullptr;
            rowsAt_ = i / EACH;
        }
        memcpy(&row_, rows_ + i % EACH * sizeof(PictureRow), sizeof(PictureRow));
        return &row_;
    }

    PieceSource* file_ = nullptr;
    Env* env_ = nullptr;
    GameHead head_ = {};
    uint32_t* kept_ = nullptr;        // sums: the program's, then those of the sums
    uint32_t* sumsPiece_ = nullptr;   // the piece of sums looked at last
    uint8_t* rows_ = nullptr;         // and of the list of pictures
    uint32_t sumsAt_ = NOTHING, rowsAt_ = NOTHING;
    PictureRow row_ = {};
};

}  // namespace Vm
